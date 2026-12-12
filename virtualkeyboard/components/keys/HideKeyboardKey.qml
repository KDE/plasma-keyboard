// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard

// Action key to hide the keyboard.
//
// Hidden when the user has disabled it in settings, in which case a hide button is shown in the keyboard strip instead.
// Layouts can check KeyboardLayout.hideKeyboardKeyVisible to adjust the surrounding keys.

ActionKey {
    id: root

    iconName: "input-keyboard-virtual-hide-symbolic"
    displayText: ""
    functionKey: true
    secondaryStyle: true
    visible: VirtualKeyboard.keyboardController ? VirtualKeyboard.keyboardController.hideKeyboardKeyVisible : true

    onClicked: if (VirtualKeyboard.inputMethodConnection) VirtualKeyboard.inputMethodConnection.hide()
}
