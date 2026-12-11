/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.keyboard.virtualkeyboard.components

/**
 * Handle at the top of the floating KeyboardPanel for moving it around.
 */
Item {
    id: root

    required property KeyboardPanel panel

    visible: panel.isFloating
    height: visible ? Kirigami.Units.gridUnit : 0

    Rectangle {
        anchors.centerIn: parent
        width: Kirigami.Units.gridUnit * 2
        height: Kirigami.Units.smallSpacing
        radius: height / 2
        color: BreezeConstants.keyTextColor
        opacity: moveHandler.active ? 0.6 : 0.3
    }

    DragHandler {
        id: moveHandler
        target: null

        property point startPosition

        onActiveChanged: {
            if (active) {
                startPosition = Qt.point(root.panel.x, root.panel.y);
            } else {
                root.panel.saveFloatingGeometry();
            }
        }

        onActiveTranslationChanged: {
            if (active) {
                root.panel.moveFloatingTo(startPosition.x + activeTranslation.x, startPosition.y + activeTranslation.y);
            }
        }
    }
}
