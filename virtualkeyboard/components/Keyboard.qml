/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

Item {
    id: root

    property var languagePopup: null
    property var virtualKeyboardContext: null
    property real padding: 0
    property real leftPadding: padding
    property real rightPadding: padding
    property real topPadding: padding
    property real bottomPadding: padding

    readonly property var inputEngine: virtualKeyboardContext ? virtualKeyboardContext.inputEngine : VirtualKeyboard.inputEngine
    readonly property EmojiController emojiController: virtualKeyboardContext ? virtualKeyboardContext.emojiController : VirtualKeyboard.emojiController
    readonly property var keyboardController: virtualKeyboardContext ? virtualKeyboardContext.keyboardController : VirtualKeyboard.keyboardController
    readonly property var keyboardPackageResolver: virtualKeyboardContext ? virtualKeyboardContext.keyboardPackageResolver : VirtualKeyboard.keyboardPackageResolver
    readonly property bool navigationAvailable: (!emojiController || !emojiController.active || emojiController.searchActive) && keyboardNavigation.navigationAvailable
    property alias navigationModeActive: keyboardNavigation.navigationModeActive

    /*!
     * Whether the actions grid is shown instead of the keys.
     */
    readonly property bool actionsGridActive: __actionsGridActive
    property bool __actionsGridActive: false

    /*!
     * Actions offered in the actions grid.
     */
    property list<Kirigami.Action> gridActions

    readonly property string layoutId: keyboardController ? keyboardController.layoutId : ""
    readonly property string packageId: keyboardPackageResolver ? keyboardPackageResolver.packageId(layoutId) : ""
    readonly property string layoutType: keyboardController ? keyboardController.layoutType : "main"
    readonly property var layoutDefinition: layoutDefinitionLoader.item
    readonly property var textComposer: (layoutLoader.item && layoutLoader.item.textComposer) || (layoutDefinition ? layoutDefinition.textComposer : null)

    implicitHeight: __keyboardHeight
    implicitWidth: __keyboardWidth

    // Always have the keyboard panel be 30% of the screen height, or 150px, whichever is larger
    readonly property real __baseKeyboardInputAreaHeight: Math.max(Screen.height * 0.3, 150)
    readonly property real __keyboardInputAreaHeight: __baseKeyboardInputAreaHeight * (layoutLoader.item?.panelHeightFactor ?? 1)
    readonly property real __contentHeight: __keyboardInputAreaHeight
        + (candidateStrip.visible ? candidateStrip.implicitHeight : 0)
        + (emojiSearchStrip.visible ? emojiSearchStrip.implicitHeight : 0)
    readonly property real __horizontalPadding: leftPadding + rightPadding
    readonly property real __verticalPadding: topPadding + bottomPadding
    readonly property real __keyboardHeight: __contentHeight + __verticalPadding
    readonly property real __keyboardWidth: Math.round(__contentHeight * aspectRatio) + __horizontalPadding

    // The value to multiply the height by to get the width
    readonly property real aspectRatio: {
        // Ratio to just fill the screen width
        const availableWidth = Math.max(0, Screen.width - __horizontalPadding);
        const fillScreenWidthRatio = availableWidth / __contentHeight;
        if (PlasmaKeyboardSettings.panelFillScreenWidth) {
            return fillScreenWidthRatio;
        }

        const targetAspectRatio = 3.0; // Target width ratio: 3 * height
        return Math.min(fillScreenWidthRatio, targetAspectRatio);
    }

    // The design ratios for the keyboard height
    readonly property real __keyboardDesignHeight: {
        if (Screen.width < 500) {
            // Phone mode
            return 800;
        }
        if (Screen.width < 1200) {
            // Wider
            return 600;
        }
        // Widest
        return 700;
    }
    readonly property real panelScaleHint: Math.max(0.3, __keyboardInputAreaHeight / __keyboardDesignHeight)

    function openActionsGrid() {
        if (__actionsGridActive) {
            return;
        }

        // Finish the current composition, since the keys and candidates are going away
        if (inputEngine) {
            inputEngine.commit();
        }
        if (textComposer) {
            textComposer.reset();
        }

        const navigating = navigationModeActive;
        keyboardNavigation.resetNavigation();
        actionsGrid.resetView();
        __actionsGridActive = true;
        if (navigating) {
            keyboardNavigation.focusFirstKey();
        }
    }

    function closeActionsGrid() {
        if (!__actionsGridActive) {
            return;
        }

        const navigating = navigationModeActive;
        keyboardNavigation.resetNavigation();
        __actionsGridActive = false;
        if (navigating) {
            // Return to the button that opened the view
            keyboardNavigation.focusStripAction(candidateStrip.actionsGridAction);
        }
    }

    function resetNavigation() {
        keyboardNavigation.resetNavigation();
    }

    function handleNavigationPressed(key) {
        keyboardNavigation.handleNavigationPressed(key);
    }

    function handleNavigationReleased(key) {
        if (key === Qt.Key_Escape && __actionsGridActive) {
            closeActionsGrid();
            return;
        }
        keyboardNavigation.handleNavigationReleased(key);
    }

    function updateScaleHint() {
        if (width <= 0) {
            return;
        }
        BreezeConstants.scaleHint = panelScaleHint;
    }

    Binding {
        target: root.inputEngine
        property: "textComposer"
        value: root.textComposer
        when: root.inputEngine !== null && root.textComposer !== null
    }

    onPanelScaleHintChanged: updateScaleHint()
    Component.onCompleted: updateScaleHint()

    Loader {
        id: layoutDefinitionLoader
        source: root.keyboardPackageResolver ? root.keyboardPackageResolver.layoutUrl(root.layoutId) : ""

        onStatusChanged: {
            if (status === Loader.Error) {
                console.warn("Failed to load keyboard layout definition", root.layoutId, source);
            }
        }
    }

    KeyboardNavigation {
        id: keyboardNavigation
        layoutLoader: layoutLoader
        keyboardStrip: candidateStrip
        languagePopup: root.languagePopup
        overlayView: root.actionsGridActive ? actionsGrid : null
    }

    ColumnLayout {
        anchors {
            fill: parent
            leftMargin: root.leftPadding
            rightMargin: root.rightPadding
            topMargin: root.topPadding
            bottomMargin: root.bottomPadding
        }
        spacing: 0

        KeyboardStrip {
            id: candidateStrip
            Layout.fillWidth: true
            inputEngine: root.inputEngine
            suppressed: root.emojiController && root.emojiController.active && !root.emojiController.searchActive
            actionsGridActive: root.actionsGridActive
            actionsGridAvailable: !root.emojiController || !root.emojiController.active
            onActionsGridToggled: root.actionsGridActive ? root.closeActionsGrid() : root.openActionsGrid()

            // Align margins to keyboard layout
            horizontalInset: Math.max(0, Math.round((width - layoutLoader.width) / 2))
        }

        EmojiSearchStrip {
            id: emojiSearchStrip
            Layout.fillWidth: true
            visible: root.emojiController && root.emojiController.active && root.emojiController.searchActive
            emojiController: root.emojiController
            maximumContentWidth: keyboardArea.width
        }

        Item {
            id: keyboardArea
            Layout.preferredWidth: parent.width
            Layout.maximumWidth: (layoutLoader.item && layoutLoader.item.maxWidthToHeightRatio !== -1) ? (layoutLoader.item.maxWidthToHeightRatio * height) : parent.width
            Layout.minimumHeight: root.__keyboardInputAreaHeight
            Layout.preferredHeight: root.__keyboardInputAreaHeight
            Layout.maximumHeight: root.__keyboardInputAreaHeight
            Layout.alignment: Qt.AlignHCenter

            Loader {
                id: layoutLoader

                anchors.fill: parent
                enabled: !root.actionsGridActive && (!root.emojiController || !root.emojiController.active || root.emojiController.searchActive)
                opacity: enabled ? 1 : 0
                sourceComponent: root.layoutDefinition ? (root.layoutDefinition[root.layoutType] ?? root.layoutDefinition.main) : null

                onLoaded: {
                    resetNavigation();
                    if (item && item.virtualKeyboardContext !== undefined) {
                        item.virtualKeyboardContext = root.virtualKeyboardContext;
                    }
                    if (item && item.layoutId !== undefined) {
                        item.layoutId = root.layoutId;
                    }
                    if (item && item.packageId !== undefined) {
                        item.packageId = root.packageId;
                    }
                }

                onStatusChanged: {
                    if (status === Loader.Error) {
                        console.warn("Failed to load keyboard layout", root.layoutId, root.layoutType);
                    }
                }
            }

            EmojiPicker {
                anchors.fill: parent
                visible: root.emojiController && root.emojiController.active && !root.emojiController.searchActive
                emojiController: root.emojiController
                inputEngine: root.inputEngine
            }

            ActionsGrid {
                id: actionsGrid

                anchors.fill: parent
                visible: root.actionsGridActive

                actions: root.gridActions
            }
        }
    }
}
