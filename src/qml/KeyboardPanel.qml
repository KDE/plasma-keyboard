/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

Kirigami.ShadowedRectangle {
    id: root

    property var hostWindow: null
    property var virtualKeyboardContext: null
    property alias inputPanel: inputPanel
    property alias languagePopup: languagePopup
    property alias alternativeKeysPopup: alternativeKeysPopup
    property alias characterPopup: characterPopup
    property alias flickPreviewPopup: flickPreviewPopup
    readonly property var keyboardController: virtualKeyboardContext ? virtualKeyboardContext.keyboardController : null
    readonly property EmojiController emojiController: virtualKeyboardContext ? virtualKeyboardContext.emojiController : null

    property bool isFloating: false
    property bool isFloatingAllowed: false
    readonly property bool isFullScreenWidth: !isFloating && PlasmaKeyboardSettings.panelFillScreenWidth

    // Floating position, as a fraction of the free space in the parent
    property real floatingX: PlasmaKeyboardSettings.floatingPanelX
    property real floatingY: PlasmaKeyboardSettings.floatingPanelY
    readonly property real __maxFloatingX: parent ? Math.max(0, parent.width - width) : 0
    readonly property real __maxFloatingY: parent ? Math.max(0, parent.height - height) : 0

    readonly property real defaultFloatingWidth: Screen.width * 0.9
    readonly property real defaultFloatingHeight: Screen.height * 0.25

    // Floating width of the panel and height of its keys area, or 0 to use the default
    property real floatingWidth: PlasmaKeyboardSettings.floatingPanelWidth
    property real floatingHeight: PlasmaKeyboardSettings.floatingPanelHeight

    // How far the resize areas reach past the panel's edges
    readonly property real resizeMargin: isFloating ? Kirigami.Units.largeSpacing : 0
    property alias resizeTransform: resizePreview

    // How far above the panel its popups and shadow can reach
    readonly property real popupOverflowHeight: Math.ceil(Math.max(
        alternativeKeysPopup.itemHeight + alternativeKeysPopup.popupMargin * 2 + alternativeKeysPopup.bottomMargin, // alternative keys popup
        // These popups are as tall as a key, and layouts have at least 4 rows
        inputPanel.__keyboardInputAreaHeight / 4 + Math.max(characterPopup.popupMargin, flickPreviewPopup.popupMargin), // character popover popup
        preeditBubble.reach,
        shadow.size))

    signal showSettingsRequested()
    signal toggleFloatingRequested()

    // Set min and max floating panel width
    function boundFloatingWidth(width: real): real {
        const minWidth = 300;
        const maxWidth = Screen.width;
        return Math.min(maxWidth, Math.max(minWidth, width));
    }

    // Set min and max floating panel height
    function boundFloatingHeight(height: real): real {
        const minHeight = 150;
        const maxHeight = Screen.height * 0.45;
        return Math.max(150, Math.min(maxHeight, height));
    }

    // Moves the floating panel to a position in the parent, without saving it
    function moveFloatingTo(left: real, top: real): void {
        floatingX = __maxFloatingX > 0 ? Math.max(0, Math.min(1, left / __maxFloatingX)) : 0.5;
        floatingY = __maxFloatingY > 0 ? Math.max(0, Math.min(1, top / __maxFloatingY)) : 0.5;
    }

    // Saves the floating position and size to the config
    function saveFloatingGeometry(): void {
        PlasmaKeyboardSettings.floatingPanelX = floatingX;
        PlasmaKeyboardSettings.floatingPanelY = floatingY;
        PlasmaKeyboardSettings.floatingPanelWidth = floatingWidth;
        PlasmaKeyboardSettings.floatingPanelHeight = floatingHeight;
        PlasmaKeyboardSettings.save();
    }

    color: BreezeConstants.keyboardBackgroundColor

    corners {
        bottomLeftRadius: isFloating ? Kirigami.Units.cornerRadius : 0
        bottomRightRadius: isFloating ? Kirigami.Units.cornerRadius : 0
        topLeftRadius: isFullScreenWidth ? 0 : Kirigami.Units.cornerRadius
        topRightRadius: isFullScreenWidth ? 0 : Kirigami.Units.cornerRadius
    }

    shadow {
        size: isFullScreenWidth ? 0 : 16
        color: Qt.rgba(0, 0, 0, 0.3)
    }

    x: {
        if (!parent) {
            return 0;
        }
        return isFloating ? Math.round(floatingX * __maxFloatingX) : Math.round((parent.width - width) / 2);
    }
    y: {
        if (!parent) {
            return 0;
        }
        return isFloating ? Math.round(floatingY * __maxFloatingY) : parent.height - height;
    }
    transform: Scale {
        id: resizePreview
    }
    width: inputPanel.width > 0 ? inputPanel.width : 100
    height: inputPanel.height > 0 ? inputPanel.height + moveHandle.height : 100

    LanguagePopup {
        id: languagePopup
        keyboardPanel: inputPanel
        keyboardController: root.keyboardController
        emojiController: root.emojiController
        onShowSettings: root.showSettingsRequested()
    }

    AlternativeKeysPopup {
        id: alternativeKeysPopup
        keyboardPanel: inputPanel
    }

    CharacterPopup {
        id: characterPopup
        enabled: PlasmaKeyboardSettings.characterPopupEnabled
    }

    FlickPreviewPopup {
        id: flickPreviewPopup
    }

    PreeditBubble {
        id: preeditBubble

        // How far the bubble reaches above the keyboard
        readonly property real reach: implicitHeight + Math.round(8 * BreezeConstants.scaleHint)

        anchors.left: inputPanel.left
        // Show it below the panel if it would be cut off by the top of the screen
        y: root.isFloating && root.y + inputPanel.y < reach ? root.height + Kirigami.Units.smallSpacing : inputPanel.y - reach
        inputEngine: root.virtualKeyboardContext ? root.virtualKeyboardContext.inputEngine : null
        z: 2
    }

    Rectangle {
        id: topSeparator
        height: 1
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        opacity: 0.5
        color: BreezeConstants.keyboardTopSeparatorColor
        visible: !isFloating && isFullScreenWidth
    }

    MoveHandle {
        id: moveHandle
        panel: root
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
    }

    Keyboard {
        id: inputPanel
        languagePopup: languagePopup
        virtualKeyboardContext: root.virtualKeyboardContext
        inputAreaHeight: root.isFloating ? root.boundFloatingHeight(root.floatingHeight || root.defaultFloatingHeight) : inputPanel.defaultInputAreaHeight
        availableWidth: root.isFloating ? root.boundFloatingWidth(root.floatingWidth || root.defaultFloatingWidth) : Screen.width
        fillWidth: root.isFullScreenWidth || (root.isFloating && root.floatingWidth > 0)
        // The floating size is chosen by the user
        limitToLayoutRatio: !root.isFloating

        stripTrailingActions: [
            Kirigami.Action {
                icon.name: root.isFloating ? "window-pin-symbolic" : "window-unpin-symbolic"
                text: root.isFloating ? i18nc("@action:button", "Dock Keyboard") : i18nc("@action:button", "Float Keyboard")
                visible: root.isFloatingAllowed && !inputPanel.stripHasCandidates
                onTriggered: root.toggleFloatingRequested()
            }
        ]

        padding: (!isFloating && isFullScreenWidth) ? Kirigami.Units.smallSpacing / 2 : Kirigami.Units.largeSpacing

        anchors {
            top: moveHandle.bottom
            left: parent.left
        }

        function updateKeyboardLayouts() {
            if (!root.keyboardController) {
                return;
            }

            let layoutIds = PlasmaKeyboardSettings.enabledKeyboardLayoutIds;
            if (layoutIds.length === 0 && PlasmaKeyboardSettings.enabledLocales.length > 0) {
                layoutIds = root.keyboardController.layoutIdsForLocales(PlasmaKeyboardSettings.enabledLocales);
            }
            root.keyboardController.activeLayoutIds = layoutIds;
        }

        Connections {
            target: PlasmaKeyboardSettings
            function onEnabledKeyboardLayoutIdsChanged() {
                inputPanel.updateKeyboardLayouts();
            }
            function onEnabledLocalesChanged() {
                inputPanel.updateKeyboardLayouts();
            }
        }

        Component.onCompleted: {
            inputPanel.updateKeyboardLayouts();
        }
    }

    // Resize areas on each corner and edge
    Repeater {
        model: [
            Qt.LeftEdge | Qt.TopEdge,
            Qt.RightEdge | Qt.TopEdge,
            Qt.LeftEdge | Qt.BottomEdge,
            Qt.RightEdge | Qt.BottomEdge,
            Qt.LeftEdge,
            Qt.RightEdge,
            Qt.TopEdge,
            Qt.BottomEdge
        ]

        delegate: ResizeArea {
            required property int modelData
            edges: modelData
            panel: root
        }
    }
}
