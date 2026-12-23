/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents

/*!
The contents of the Suggestion list overlay: the Matches that could complete a partly typed Trigger.

Each row shows a Trigger above a one-line preview of its Replacement. The list does not scroll; the
model holds only the rows to show, plus a count of those left out. Selection is owned by the caller,
since the keys that move and accept it are handled outside this view.
*/
Item {
    id: root

    /*!
     * The Suggestions, with the Trigger in the "display" role and the Replacement in "insertText".
     */
    required property var suggestions

    /*!
     * How many further Matches did not fit in the list.
     */
    property int overflowCount: 0

    /*!
     * The highlighted row, or -1 if none is.
     */
    property int selectedIndex: -1

    /*!
     * Emitted when the user taps or clicks a row.
     *
     * @param index The row that was chosen.
     */
    signal suggestionChosen(int index)

    implicitWidth: column.implicitWidth
    implicitHeight: column.implicitHeight

    FontMetrics {
        id: triggerMetrics
        font: Kirigami.Theme.defaultFont
    }

    FontMetrics {
        id: previewMetrics
        font: Kirigami.Theme.smallFont
    }

    Column {
        id: column
        anchors.centerIn: parent

        // Fixed, so the overlay does not change width as the user types.
        width: Kirigami.Units.gridUnit * 16

        Repeater {
            model: root.suggestions

            delegate: PlasmaComponents.ItemDelegate {
                id: delegate

                required property int index
                required property var model

                readonly property string trigger: delegate.model.display
                // A Replacement may span several lines, but a row is only ever one line tall.
                readonly property string preview: delegate.model.insertText.replace(/\r\n|[\r\n\u2028\u2029]/g, "↵")

                width: column.width
                focusPolicy: Qt.NoFocus
                // A hover highlight would look like a selection that Tab and Enter could accept.
                hoverEnabled: false
                highlighted: delegate.index === root.selectedIndex

                Accessible.name: delegate.trigger
                Accessible.description: delegate.preview
                Accessible.selectable: true
                Accessible.selected: delegate.highlighted

                onClicked: root.suggestionChosen(delegate.index)

                contentItem: Column {
                    PlasmaComponents.Label {
                        width: parent.width
                        // Fallback fonts (emoji, for one) must not make a row taller.
                        height: triggerMetrics.height
                        verticalAlignment: Text.AlignVCenter
                        text: delegate.trigger
                        textFormat: Text.PlainText
                        font: triggerMetrics.font
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }

                    PlasmaComponents.Label {
                        width: parent.width
                        height: previewMetrics.height
                        verticalAlignment: Text.AlignVCenter
                        text: delegate.preview
                        textFormat: Text.PlainText
                        font: previewMetrics.font
                        color: Kirigami.Theme.disabledTextColor
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }
            }
        }

        PlasmaComponents.Label {
            width: column.width
            visible: root.overflowCount > 0
            padding: Kirigami.Units.smallSpacing
            horizontalAlignment: Text.AlignHCenter
            text: i18ncp("@label number of further text expansion Suggestions that are not shown", "+%1 more", "+%1 more", root.overflowCount)
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.disabledTextColor
        }
    }
}
