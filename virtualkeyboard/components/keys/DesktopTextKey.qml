// SPDX-FileCopyrightText: 2026 Emir SARI <emir_sari@icloud.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard

// Text key for desktop layouts whose characters may not match the system's physical keyboard layout.
//
// The desktop Shift key is held down as a real key, and keys pressed with it are normally sent as key positions,
// which the system's physical layout then interprets. Commit the text shown on the key instead, so that Shift works
// regardless of the system layout. Other modifiers (ex. Ctrl+C) still send "key" as a position.

Key {
    id: root

    function commitKeyText(text) {
        const engine = VirtualKeyboard.inputEngine;
        if (!engine) {
            return;
        }

        const pressedKeys = engine.pressedKeys;
        if (pressedKeys.length === 1 && pressedKeys[0] === Qt.Key_Shift) {
            const uppercase = engine.uppercase;
            engine.sendDirectKey(Qt.Key_Shift, false);
            // Releasing Shift resets the state, restore it so that the text composer applies the case
            engine.shiftActive = uppercase && !engine.capsLockActive && !root.noModifier;
        }
        engine.sendTextComposerKey(root.key, text);
    }
}
