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

    property real inputAreaHeight: defaultInputAreaHeight
    readonly property real defaultInputAreaHeight: Math.max(Screen.height * 0.3, 150)

    // Width the keyboard can take, and whether to fill it rather than keep the target aspect ratio
    property real availableWidth: Screen.width
    property bool fillWidth: PlasmaKeyboardSettings.panelFillScreenWidth
    // Whether to limit the keys to the width-to-height ratio their layout asks for
    property bool limitToLayoutRatio: true

    property list<Kirigami.Action> stripTrailingActions
    readonly property bool stripHasCandidates: candidateStrip.hasCandidates

    readonly property var inputEngine: virtualKeyboardContext ? virtualKeyboardContext.inputEngine : VirtualKeyboard.inputEngine
    readonly property EmojiController emojiController: virtualKeyboardContext ? virtualKeyboardContext.emojiController : VirtualKeyboard.emojiController
    readonly property var keyboardController: virtualKeyboardContext ? virtualKeyboardContext.keyboardController : VirtualKeyboard.keyboardController
    readonly property var keyboardPackageResolver: virtualKeyboardContext ? virtualKeyboardContext.keyboardPackageResolver : VirtualKeyboard.keyboardPackageResolver
    readonly property bool navigationAvailable: (!emojiController || !emojiController.active || emojiController.searchActive) && keyboardNavigation.navigationAvailable
    property alias navigationModeActive: keyboardNavigation.navigationModeActive

    readonly property string layoutId: keyboardController ? keyboardController.layoutId : ""
    readonly property string packageId: keyboardPackageResolver ? keyboardPackageResolver.packageId(layoutId) : ""
    readonly property string layoutType: keyboardController ? keyboardController.layoutType : "main"
    readonly property var layoutDefinition: layoutDefinitionLoader.item
    readonly property var textComposer: (layoutLoader.item && layoutLoader.item.textComposer) || (layoutDefinition ? layoutDefinition.textComposer : null)

    implicitHeight: __keyboardHeight
    implicitWidth: __keyboardWidth

    readonly property real __keyboardInputAreaHeight: inputAreaHeight * (layoutLoader.item?.panelHeightFactor ?? 1)
    readonly property real __contentHeight: __keyboardInputAreaHeight
        + (candidateStrip.visible ? candidateStrip.implicitHeight : 0)
        + (emojiSearchStrip.visible ? emojiSearchStrip.implicitHeight : 0)
    readonly property real __horizontalPadding: leftPadding + rightPadding
    readonly property real __verticalPadding: topPadding + bottomPadding
    readonly property real __keyboardHeight: __contentHeight + __verticalPadding
    readonly property real __keyboardWidth: Math.round(__contentHeight * aspectRatio) + __horizontalPadding

    // The value to multiply the height by to get the width
    readonly property real aspectRatio: {
        // Ratio to just fill the available width
        const contentWidth = Math.max(0, availableWidth - __horizontalPadding);
        const fillWidthRatio = contentWidth / __contentHeight;
        if (fillWidth) {
            return fillWidthRatio;
        }

        const targetAspectRatio = 3.0; // Target width ratio: 3 * height
        return Math.min(fillWidthRatio, targetAspectRatio);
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
    readonly property real panelScaleHint: scaleHintForKeysHeight(__keyboardInputAreaHeight)

    function scaleHintForKeysHeight(keysHeight: real): real {
        return Math.max(0.3, keysHeight / __keyboardDesignHeight);
    }

    /*!
     * Returns the height the whole keyboard would have if inputAreaHeight was set to the given value.
     */
    function heightForInputAreaHeight(newInputAreaHeight: real): real {
        const keysHeight = newInputAreaHeight * (layoutLoader.item?.panelHeightFactor ?? 1);
        // The strips above the keys scale with the scale hint, while the padding is constant
        const stripsHeight = (__contentHeight - __keyboardInputAreaHeight) * scaleHintForKeysHeight(keysHeight) / panelScaleHint;
        return keysHeight + Math.round(stripsHeight) + __verticalPadding;
    }

    function resetNavigation() {
        keyboardNavigation.resetNavigation();
    }

    function handleNavigationPressed(key) {
        keyboardNavigation.handleNavigationPressed(key);
    }

    function handleNavigationReleased(key) {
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

            // Align margins to keyboard layout
            horizontalInset: Math.max(0, Math.round((width - layoutLoader.width) / 2))
            trailingActions: root.stripTrailingActions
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
            Layout.maximumWidth: (root.limitToLayoutRatio && layoutLoader.item && layoutLoader.item.maxWidthToHeightRatio !== -1) ? (layoutLoader.item.maxWidthToHeightRatio * height) : parent.width
            Layout.minimumHeight: root.__keyboardInputAreaHeight
            Layout.preferredHeight: root.__keyboardInputAreaHeight
            Layout.maximumHeight: root.__keyboardInputAreaHeight
            Layout.alignment: Qt.AlignHCenter

            Loader {
                id: layoutLoader

                anchors.fill: parent
                enabled: !root.emojiController || !root.emojiController.active || root.emojiController.searchActive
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
        }
    }
}
