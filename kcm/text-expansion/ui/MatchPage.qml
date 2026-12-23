/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import org.kde.ki18n
import org.kde.kirigami as Kirigami

/*!
 * Editor for the Trigger and Replacement of a single Match.
 *
 * Edits are a draft held by the page, reported through `kcm.editorDirty`. They only reach the
 * model when the module emits `applyEditor`, and stay a draft if the model refuses them.
 */
Kirigami.ScrollablePage {
    id: root

    /*! Identifier of the edited Match, or -1 for a new one. */
    required property int matchId

    /*! The Trigger as last applied, or empty for a new Match. */
    required property string originalTrigger

    /*! The Replacement as last applied, or empty for a new Match. */
    required property string initialReplacement

    /*! Why the draft could not be applied, or empty if there is nothing to report. */
    property string errorMessage: ""

    /*! Whether the page has finished loading, so changes from now on are the user's. */
    property bool ready: false

    /*! Whether the draft differs from what was last applied. */
    readonly property bool dirty: triggerField.text !== originalTrigger || replacementField.text !== initialReplacement

    title: matchId < 0 ? _tr.i18nc("@title:window", "Add Match") : _tr.i18nc("@title:window", "Edit Match")

    onDirtyChanged: {
        if (root.ready) {
            kcm.editorDirty = root.dirty;
            root.errorMessage = "";
        }
    }
    Component.onCompleted: root.ready = true

    Connections {
        target: kcm

        function onApplyEditor() {
            if (triggerField.text.trim() === "" || replacementField.text === "") {
                root.errorMessage = _tr.i18nc("@info", "Enter a trigger and replacement.");
                return;
            }

            if (root.matchId < 0) {
                const id = kcm.matchesModel.addMatch(triggerField.text, replacementField.text);
                if (id < 0) {
                    root.errorMessage = _tr.i18nc("@info", "A match with this trigger already exists.");
                    return;
                }
                root.matchId = id;
            } else {
                const row = kcm.matchesModel.rowForId(root.matchId);
                if (row < 0) {
                    root.errorMessage = _tr.i18nc("@info", "This match no longer exists.");
                    return;
                }
                if (!kcm.matchesModel.updateMatch(row, triggerField.text, replacementField.text)) {
                    root.errorMessage = _tr.i18nc("@info", "A match with this trigger already exists.");
                    return;
                }
            }

            const saved = kcm.matchesModel.matchAt(kcm.matchesModel.rowForId(root.matchId));
            triggerField.text = saved.trigger;
            root.originalTrigger = saved.trigger;
            root.initialReplacement = replacementField.text;
            root.errorMessage = "";
            kcm.editorDirty = root.dirty;
        }
    }

    KI18nContext {
        id: _tr
        translationDomain: "kcm_plasmakeyboard"
    }

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        SaveStateMessages {
            Layout.fillWidth: true
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: root.errorMessage !== ""
            type: Kirigami.MessageType.Error
            text: root.errorMessage
        }

        Kirigami.Form {
            Layout.fillWidth: true

            Kirigami.FormGroup {
                Kirigami.FormEntry {
                    title: _tr.i18nc("@label:textbox", "Trigger")
                    contentItem: TextField {
                        id: triggerField
                        objectName: "triggerField"
                        text: root.originalTrigger
                        placeholderText: _tr.i18nc("@info:placeholder", "For example :email")
                        Layout.fillWidth: true
                        onTextChanged: {
                            if (root.ready) {
                                root.errorMessage = "";
                            }
                        }
                    }
                }

                Kirigami.FormEntry {
                    title: _tr.i18nc("@label:textbox", "Replacement")
                    contentItem: TextArea {
                        id: replacementField
                        objectName: "replacementField"
                        text: root.initialReplacement
                        placeholderText: _tr.i18nc("@info:placeholder", "Text to insert")
                        wrapMode: TextEdit.Wrap

                        FontMetrics {
                            id: fontMetrics
                            font: replacementField.font
                        }

                        // Calculates the implicit height of the TextArea based on its content and
                        // font metrics.
                        //
                        // This lets us start the TextArea with multiple lines in order to hint to
                        // the user that it can accept multiple lines of input, while still
                        // allowing the TextArea to grow as needed.
                        function calculateImplicitHeight(): int {
                            return Math.max(
                                (fontMetrics.lineSpacing * 2) + replacementField.topPadding + replacementField.bottomPadding,
                                contentHeight + replacementField.topPadding + replacementField.bottomPadding
                            );
                        }

                        implicitHeight: calculateImplicitHeight();

                        Layout.fillWidth: true

                        onTextChanged: {
                            if (root.ready) {
                                root.errorMessage = "";
                            }
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter

            Label {
                text: _tr.i18nc("@label", "Variables")
                wrapMode: Text.Wrap
            }

            Label {
                text: _tr.i18nc("@info", "Replacement text supports variables:\n{{date}}, {{time}}, {{datetime}}")
                color: Kirigami.Theme.disabledTextColor
                wrapMode: Text.Wrap
            }
        }
    }
}
