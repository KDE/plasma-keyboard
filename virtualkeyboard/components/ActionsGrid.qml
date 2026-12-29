/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

/*!
 * Grid of keyboard actions.
 */
Item {
    id: root

    property list<Kirigami.Action> actions

    readonly property real minimumTileWidth: Math.max(Math.round(220 * BreezeConstants.scaleHint), Kirigami.Units.gridUnit * 5)
    readonly property real buttonHeight: Math.max(Math.round(150 * BreezeConstants.scaleHint), Kirigami.Units.gridUnit * 2)

    function resetView(): void {
        flickable.contentY = 0;
    }

    Flickable {
        id: flickable

        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: flow.height

        QQC2.ScrollBar.vertical: QQC2.ScrollBar {}

        Flow {
            id: flow

            readonly property int columnCount: Math.max(1, Math.floor(width / root.minimumTileWidth))

            width: flickable.width

            Repeater {
                model: root.actions

                delegate: ColumnLayout {
                    id: tile

                    required property Kirigami.Action modelData

                    width: Math.floor(flow.width / flow.columnCount)
                    visible: modelData.visible
                    enabled: modelData.enabled
                    opacity: enabled ? 1 : 0.4
                    spacing: 0

                    ActionKey {
                        Layout.minimumHeight: root.buttonHeight
                        Layout.maximumHeight: root.buttonHeight

                        iconName: tile.modelData.icon.name
                        functionKey: true
                        onClicked: tile.modelData.trigger()
                        onNavigationActiveChanged: {
                            if (navigationActive) {
                                flickable.positionViewAtChild(tile, Flickable.Contain);
                            }
                        }

                        Accessible.role: Accessible.Button
                        Accessible.name: tile.modelData.text
                        Accessible.onPressAction: trigger()
                    }

                    QQC2.Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: BreezeConstants.keyBackgroundHorizontalMargin
                        Layout.rightMargin: BreezeConstants.keyBackgroundHorizontalMargin
                        Layout.bottomMargin: BreezeConstants.keyBackgroundVerticalMargin

                        text: tile.modelData.text
                        color: BreezeConstants.keyTextColor
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideRight
                        font.family: BreezeConstants.fontFamily

                        Accessible.ignored: true
                    }
                }
            }
        }
    }
}
