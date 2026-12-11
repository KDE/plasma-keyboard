/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

/*!
 * Dragging edge or corner of the floating KeyboardPanel for resizing.
 */
MouseArea {
    id: resizeArea

    required property int edges
    required property KeyboardPanel panel

    // -1 for left/top, 1 for right/bottom, 0 for neither
    readonly property int horizontalEdge: (edges & Qt.LeftEdge) ? -1 : ((edges & Qt.RightEdge) ? 1 : 0)
    readonly property int verticalEdge: (edges & Qt.TopEdge) ? -1 : ((edges & Qt.BottomEdge) ? 1 : 0)

    readonly property real reach: panel.resizeMargin

    visible: panel.isFloating
    x: horizontalEdge < 0 ? -reach : (horizontalEdge > 0 ? panel.width - reach : reach)
    y: verticalEdge < 0 ? -reach : (verticalEdge > 0 ? panel.height - reach : reach)
    width: horizontalEdge === 0 ? Math.max(0, panel.width - reach * 2) : reach * 2
    height: verticalEdge === 0 ? Math.max(0, panel.height - reach * 2) : reach * 2

    hoverEnabled: true
    preventStealing: true
    cursorShape: {
        if (horizontalEdge === 0) {
            return Qt.SizeVerCursor;
        }
        if (verticalEdge === 0) {
            return Qt.SizeHorCursor;
        }
        return horizontalEdge === verticalEdge ? Qt.SizeFDiagCursor : Qt.SizeBDiagCursor;
    }

    property point startPosition
    property real startWidth: 1
    property real startHeight: 1
    property real startInputAreaHeight: 1

    property real targetWidth: 1
    property real targetInputAreaHeight: 1

    onPressed: mouse => {
        startPosition = mapToItem(null, mouse.x, mouse.y);
        startWidth = Math.max(1, panel.width);
        startHeight = Math.max(1, panel.height);
        startInputAreaHeight = panel.inputPanel.inputAreaHeight;
        targetWidth = startWidth;
        targetInputAreaHeight = startInputAreaHeight;

        panel.resizeTransform.origin.x = horizontalEdge < 0 ? panel.width : 0;
        panel.resizeTransform.origin.y = verticalEdge < 0 ? panel.height : 0;
    }

    onPositionChanged: mouse => {
        if (!pressed) {
            return;
        }
        const position = mapToItem(null, mouse.x, mouse.y);

        if (horizontalEdge !== 0) {
            const width = startWidth + horizontalEdge * (position.x - startPosition.x);
            targetWidth = panel.boundFloatingWidth(width);
            panel.resizeTransform.xScale = targetWidth / startWidth;
        }
        if (verticalEdge !== 0) {
            const height = startHeight + verticalEdge * (position.y - startPosition.y);
            // The move handle and padding don't scale with the keys
            const fixedHeight = startHeight - panel.inputPanel.__contentHeight;
            targetInputAreaHeight = panel.boundFloatingHeight(startInputAreaHeight * (height - fixedHeight) / (startHeight - fixedHeight));
            // Preview the exact height the panel gets on release, so that it doesn't jump
            const handleHeight = startHeight - panel.inputPanel.height;
            panel.resizeTransform.yScale = (handleHeight + panel.inputPanel.heightForInputAreaHeight(targetInputAreaHeight)) / startHeight;
        }
    }

    onReleased: {
        const left = panel.x;
        const top = panel.y;
        const right = left + panel.width;
        const bottom = top + panel.height;

        panel.floatingWidth = targetWidth;
        panel.floatingHeight = targetInputAreaHeight;
        resetPreview();

        panel.moveFloatingTo(horizontalEdge < 0 ? right - panel.width : left,
                               verticalEdge < 0 ? bottom - panel.height : top);
        panel.saveFloatingGeometry();
    }
    onCanceled: resetPreview()

    function resetPreview(): void {
        panel.resizeTransform.xScale = 1;
        panel.resizeTransform.yScale = 1;
    }
}
