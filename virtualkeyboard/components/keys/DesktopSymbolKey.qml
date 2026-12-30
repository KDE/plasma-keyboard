// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2026 Emir SARI <emir_sari@icloud.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard

// Desktop key with a different symbol when Shift is pressed, and optionally a function key when Fn is pressed.

DesktopTextKey {
    id: root

    /**
     * Logical key code sent for shortcuts, see Key.key.
     */
    required property int baseKey

    /**
     * Symbol sent without Shift.
     */
    required property string baseText

    /**
     * Symbol sent with Shift.
     */
    required property string shiftedText

    /**
     * Further symbols offered from the long-press popup (ex. AltGr symbols).
     */
    property string extraKeys: ""

    /**
     * Number of the function key to send with Fn, or 0 if there is none.
     */
    property int functionNumber: 0

    readonly property var inputEngine: VirtualKeyboard.inputEngine
    readonly property bool fnActive: functionNumber > 0 && inputEngine && inputEngine.pressedKeys.indexOf(KeyCodes.KeyFn) !== -1
    // Unlike letters, symbols only change when Shift is pressed, not with caps lock or automatic capitalization
    readonly property bool shifted: inputEngine && inputEngine.uppercase && inputEngine.pressedKeys.indexOf(Qt.Key_Shift) !== -1

    noModifier: true

    key: fnActive ? Qt.Key_F1 + functionNumber - 1 : baseKey
    text: fnActive ? "" : (shifted ? shiftedText : baseText)
    displayText: fnActive ? "F" + functionNumber : text
    alternativeKeys: fnActive ? "" : baseText + shiftedText + extraKeys
    smallText: fnActive ? "" : (shifted ? baseText : shiftedText)
}
