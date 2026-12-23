/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import org.kde.kcmutils as KCM
import org.kde.ki18n
import org.kde.kirigami as Kirigami

KCM.ScrollViewKCM {
    id: root

    KI18nContext {
        id: _tr
        translationDomain: "kcm_plasmakeyboard"
    }

    function openMatchPage(index) {
        if (kcm.depth > 1) {
            kcm.pop();
        }
        const match = index < 0 ? null : kcm.matchesModel.matchAt(index);
        kcm.push("MatchPage.qml", {
            matchId: match ? match.id : -1,
            originalTrigger: match ? match.trigger : "",
            initialReplacement: match ? match.replacement : ""
        });
    }

    Connections {
        target: kcm

        function onCurrentIndexChanged() {
            if (kcm.currentIndex === 0 && kcm.depth > 1) {
                kcm.pop();
            }
        }
    }

    header: SaveStateMessages {
    }

    actions: [
        Kirigami.Action {
            icon.name: "list-add"
            text: _tr.i18nc("@action:button", "Add match")
            onTriggered: root.openMatchPage(-1)
        }
    ]

    view: ListView {
        clip: true
        model: kcm.matchesModel
        spacing: Kirigami.Units.smallSpacing

        delegate: ItemDelegate {
            id: itemDelegate

            required property int index
            required property string trigger
            required property string replacement

            Kirigami.StyleHints.useAlternateBackgroundColor: true
            width: parent?.width

            onClicked: root.openMatchPage(itemDelegate.index)

            contentItem: Kirigami.TitleSubtitleWithActions {
                title: itemDelegate.trigger
                // A Replacement may span several lines, but a row only previews it on one.
                subtitle: itemDelegate.replacement.replace(/\r\n|[\r\n\u2028\u2029]/g, "↵")
                // Triggers and Replacements are shown exactly as typed, never as markup.
                textFormat: Text.PlainText
                // The text is still used for the tooltip and by screen readers.
                displayHint: Button.IconOnly

                actions: [
                    Kirigami.Action {
                        icon.name: "document-edit"
                        text: _tr.i18nc("@action:button", "Edit match")
                        onTriggered: root.openMatchPage(itemDelegate.index)
                    },
                    Kirigami.Action {
                        icon.name: "edit-delete"
                        text: _tr.i18nc("@action:button", "Delete match")
                        onTriggered: kcm.matchesModel.removeMatch(itemDelegate.index)
                    }
                ]
            }
        }
        Label {
            anchors.centerIn: parent
            visible: kcm.matchesModel.count === 0
            text: _tr.i18nc("@info:status", "No matches configured")
            color: Kirigami.Theme.disabledTextColor
        }
    }

}
