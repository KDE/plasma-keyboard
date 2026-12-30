// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2026 Emir SARI <emir_sari@icloud.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

// Turkish F layout for small desktop keyboards. "key" is the position of each key on a physical Turkish F keyboard, used for shortcuts.

KeyboardLayoutDefinition {
    symbols: Shared.Symbols {}
    numbers: Shared.Numbers {}
    digits: Shared.Digits {}
    dialpad: Shared.Dialpad {}

    KeyboardLayout {
        id: root

        readonly property int rowCount: 4
        readonly property int fullRowWeight: 1400

        // Keep normal key slots square
        maxWidthToHeightRatio: (fullRowWeight / defaultKeyWeight) / rowCount

        KeyboardRow {
            KeysymKey { key: Qt.Key_Escape; displayText: "Esc" }
            DesktopTextKey { key: Qt.Key_Q; text: "f"; alternativeKeys: "f1"; smallText: "1" }
            DesktopTextKey { key: Qt.Key_W; text: "g"; alternativeKeys: "g2ğǵġ"; smallText: "2" }
            DesktopTextKey { key: Qt.Key_E; text: "ğ"; alternativeKeys: "ğ3"; smallText: "3" }
            DesktopTextKey { key: Qt.Key_R; text: "ı"; alternativeKeys: "ı4"; smallText: "4" }
            DesktopTextKey { key: Qt.Key_T; text: "o"; alternativeKeys: "o5öóôō"; smallText: "5" }
            DesktopTextKey { key: Qt.Key_Y; text: "d"; alternativeKeys: "d6"; smallText: "6" }
            DesktopTextKey { key: Qt.Key_U; text: "r"; alternativeKeys: "r7"; smallText: "7" }
            DesktopTextKey { key: Qt.Key_I; text: "n"; alternativeKeys: "n8ñňńŋ"; smallText: "8" }
            DesktopTextKey { key: Qt.Key_O; text: "h"; alternativeKeys: "h9"; smallText: "9" }
            DesktopTextKey { key: Qt.Key_P; text: "p"; alternativeKeys: "p0"; smallText: "0" }
            DesktopTextKey { key: Qt.Key_BracketLeft; text: "q" }
            DesktopTextKey { key: Qt.Key_BracketRight; text: "w" }
            BackspaceKey {}
        }

        KeyboardRow {
            KeysymKey { key: Qt.Key_Tab; displayText: "Tab" }
            DesktopTextKey { key: Qt.Key_A; text: "u"; alternativeKeys: "uüûūú" }
            DesktopTextKey { key: Qt.Key_S; text: "i"; displayText: uppercased ? "İ" : "i"; alternativeKeys: "iîıíïī" }
            DesktopTextKey { key: Qt.Key_D; text: "e"; alternativeKeys: "eəäéêë" }
            DesktopTextKey { key: Qt.Key_F; text: "a"; alternativeKeys: "aâäáā" }
            DesktopTextKey { key: Qt.Key_G; text: "ü" }
            DesktopTextKey { key: Qt.Key_H; text: "t" }
            DesktopTextKey { key: Qt.Key_J; text: "k" }
            DesktopTextKey { key: Qt.Key_K; text: "m" }
            DesktopTextKey { key: Qt.Key_L; text: "l" }
            DesktopTextKey { key: Qt.Key_Semicolon; text: "y"; alternativeKeys: "yý" }
            DesktopTextKey { key: Qt.Key_Apostrophe; text: "ş"; alternativeKeys: "şš" }
            DesktopTextKey { key: Qt.Key_Backslash; text: "x"; alternativeKeys: "x₺$€₼₸£¥¢" }
            EnterKey {}
        }

        KeyboardRow {
            ShiftKey { weight: root.defaultKeyWeight * 1.5; sendDirectKeyEvents: true }
            DesktopTextKey { key: Qt.Key_Z; text: "j" }
            DesktopTextKey { key: Qt.Key_X; text: "ö" }
            DesktopTextKey { key: Qt.Key_C; text: "v" }
            DesktopTextKey { key: Qt.Key_V; text: "c"; alternativeKeys: "cçčć" }
            DesktopTextKey { key: Qt.Key_B; text: "ç"; alternativeKeys: "çč" }
            DesktopTextKey { key: Qt.Key_N; text: "z"; alternativeKeys: "zž" }
            DesktopTextKey { key: Qt.Key_M; text: "s"; alternativeKeys: "sşšś" }
            DesktopTextKey { key: Qt.Key_Comma; text: "b" }
            DesktopSymbolKey { baseKey: Qt.Key_Slash; baseText: ","; shiftedText: ";" }
            DesktopSymbolKey { baseKey: Qt.Key_Period; baseText: "."; shiftedText: ":" }
            DesktopSymbolKey { baseKey: Qt.Key_Question; baseText: "?"; shiftedText: "!" }
            ShiftKey { weight: root.defaultKeyWeight * 1.5; sendDirectKeyEvents: true }
        }

        KeyboardRow {
            SymbolModeKey {}
            KeysymKey { key: Qt.Key_Control; displayText: "Ctrl"; sticky: true }
            KeysymKey { key: Qt.Key_Meta; iconName: "start-here-symbolic"; displayText: ""; sticky: true }
            KeysymKey { key: Qt.Key_Alt; displayText: "Alt"; sticky: true }
            SpaceKey { weight: root.defaultKeyWeight * 6 }
            KeysymKey { key: Qt.Key_Left; iconName: "go-previous-symbolic"; displayText: ""; repeat: true }
            KeyboardColumn {
                weight: root.defaultKeyWeight
                KeysymKey { implicitHeight: -1; key: Qt.Key_Up; iconName: "go-up-symbolic"; displayText: ""; repeat: true }
                KeysymKey { implicitHeight: -1; key: Qt.Key_Down; iconName: "go-down-symbolic"; displayText: ""; repeat: true }
            }
            KeysymKey { key: Qt.Key_Right; iconName: "go-next-symbolic"; displayText: ""; repeat: true }
            ChangeLanguageKey { weight: root.defaultKeyWeight / 2 }
            HideKeyboardKey { weight: root.defaultKeyWeight / 2 }
        }
    }
}
