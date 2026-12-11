/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.plasma.keyboard

/*!
 * Window the keyboard panel is moved into while floating.
 */
FloatingPanelWindow {
    id: root

    /*! The panel shown in this window while floating. */
    property var keyboardPanel: null

    // VirtualKeyboard attached properties (see VirtualKeyboardAttached)
    // keys and popups find them by name on the window they are in, matching main.qml
    property var inputMethodConnection: null
    property var virtualKeyboardContext: null
    property var alternativeKeysPopupItem: keyboardPanel ? keyboardPanel.alternativeKeysPopup : null
    property var characterPopupItem: keyboardPanel ? keyboardPanel.characterPopup : null
    property var flickPreviewPopupItem: keyboardPanel ? keyboardPanel.flickPreviewPopup : null
    property var languagePopupItem: keyboardPanel ? keyboardPanel.languagePopup : null

    color: 'transparent'

    // Include the resize areas around the panel
    interactiveRegion: keyboardPanel ? Qt.rect(keyboardPanel.x - keyboardPanel.resizeMargin,
                                               keyboardPanel.y - keyboardPanel.resizeMargin,
                                               keyboardPanel.width + keyboardPanel.resizeMargin * 2,
                                               keyboardPanel.height + keyboardPanel.resizeMargin * 2) : Qt.rect(0, 0, 0, 0)
}
