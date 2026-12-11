/*
    SPDX-FileCopyrightText: 2024 Aleix Pol i Gonzalez <aleixpol@kde.org>
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

/*!
 * The input panel window, which is what the compositor shows and hides as the virtual keyboard for when the keyboard is pinned to the bottom of the screen.
 *
 * The KeyboardPanel is moved to FloatingKeyboardWindow instead when in floating mode.
 */
InputPanelWindow {
    id: root

    property alias inputMethodConnection: inputMethodConnection
    property alias virtualKeyboardContext: inputMethodConnection.virtualKeyboardContext

    // Looked up by name by keys, see VirtualKeyboardAttached
    property alias alternativeKeysPopupItem: keyboardPanel.alternativeKeysPopup
    property alias characterPopupItem: keyboardPanel.characterPopup
    property alias flickPreviewPopupItem: keyboardPanel.flickPreviewPopup
    property alias languagePopupItem: keyboardPanel.languagePopup

    // The floating keyboard is shown in a separate overlay window, which can't be shown on the lock screen.
    // If the lock state is unknown, screenLocked is true, so that we stay docked.
    readonly property bool floatingAllowed: compositorState.virtualKeyboardStateAvailable
                                            && !compositorState.screenLocked
    readonly property bool floating: floatingAllowed && PlasmaKeyboardSettings.panelFloating

    // While docked, the window has room for popups above the panel.
    // While floating, the panel is in the other window, so shrink this one to save on memory.
    width: floating ? 1 : Screen.width
    height: floating ? 1 : Math.ceil(keyboardPanel.height + keyboardPanel.popupOverflowHeight)
    color: 'transparent'

    flags: floating ? (Qt.FramelessWindowHint | Qt.WindowTransparentForInput) : Qt.FramelessWindowHint

    interactiveRegion: Qt.rect(keyboardPanel.x,
                               keyboardPanel.y,
                               keyboardPanel.width,
                               keyboardPanel.height)

    onVisibleChanged: {
        keyboardPanel.inputPanel.resetNavigation();
        if (keyboardPanel.emojiController) {
            keyboardPanel.emojiController.close();
        }
        if (visible) {
            keyboardPanel.keyboardController.symbolMode = false;
        } else {
            if (keyboardPanel.languagePopup) {
                keyboardPanel.languagePopup.close();
            }
        }
    }

    CompositorState {
        id: compositorState
    }

    FloatingKeyboardWindow {
        id: floatingWindow
        visible: root.floating && root.visible && compositorState.virtualKeyboardVisible
        keyboardPanel: keyboardPanel
        inputMethodConnection: root.inputMethodConnection
        virtualKeyboardContext: root.virtualKeyboardContext
    }

    // Hidden while docked, so free its graphics and buffers until it floats again
    onFloatingChanged: {
        if (!floating) {
            Qt.callLater(floatingWindow.releaseWindowResources);
        }
    }

    InputMethodConnection {
        id: inputMethodConnection
        window: root
        keyboardNavigationAvailable: keyboardPanel.inputPanel.navigationAvailable
        keyboardNavigationActive: keyboardPanel.inputPanel.navigationModeActive
    }

    Connections {
        target: root.inputMethodConnection
        function onKeyNavigationPressed(key) {
            keyboardPanel.inputPanel.handleNavigationPressed(key);
        }
        function onKeyNavigationReleased(key) {
            keyboardPanel.inputPanel.handleNavigationReleased(key);
        }
    }

    // Unified overlay system for diacritics, emoji, text expansion, etc.
    OverlayWindow {
        id: overlayWindow
        controller: root.inputMethodConnection.overlayController
        onCandidateSelected: (index) => {
            Feedback.play(Feedback.SelectionCommit);
            root.inputMethodConnection.overlayController.commitCandidate(index);
        }
    }

    KeyboardPanel {
        id: keyboardPanel
        parent: root.floating ? floatingWindow.contentItem : root.contentItem
        hostWindow: root
        virtualKeyboardContext: root.virtualKeyboardContext
        isFloating: root.floating
        isFloatingAllowed: root.floatingAllowed
        onShowSettingsRequested: root.showSettings();
        onToggleFloatingRequested: {
            PlasmaKeyboardSettings.panelFloating = !PlasmaKeyboardSettings.panelFloating;
            PlasmaKeyboardSettings.save();
        }
    }
}
