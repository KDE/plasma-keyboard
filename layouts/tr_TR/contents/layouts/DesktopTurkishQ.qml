// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2026 Emir SARI <emir_sari@icloud.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

// Turkish Q layout for small desktop keyboards. "key" is the position of each key on a physical Turkish Q keyboard, used for shortcuts.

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
            DesktopTextKey { key: Qt.Key_Q; text: "q"; alternativeKeys: "q1"; smallText: "1" }
            DesktopTextKey { key: Qt.Key_W; text: "w"; alternativeKeys: "w2"; smallText: "2" }
            DesktopTextKey { key: Qt.Key_E; text: "e"; alternativeKeys: "e3əäéêë"; smallText: "3" }
            DesktopTextKey { key: Qt.Key_R; text: "r"; alternativeKeys: "r4"; smallText: "4" }
            DesktopTextKey { key: Qt.Key_T; text: "t"; alternativeKeys: "t5"; smallText: "5" }
            DesktopTextKey { key: Qt.Key_Y; text: "y"; alternativeKeys: "y6ý"; smallText: "6" }
            DesktopTextKey { key: Qt.Key_U; text: "u"; alternativeKeys: "u7üûūú"; smallText: "7" }
            DesktopTextKey { key: Qt.Key_I; text: "ı"; alternativeKeys: "ı8"; smallText: "8" }
            DesktopTextKey { key: Qt.Key_O; text: "o"; alternativeKeys: "o9öóôō"; smallText: "9" }
            DesktopTextKey { key: Qt.Key_P; text: "p"; alternativeKeys: "p0"; smallText: "0" }
            DesktopTextKey { key: Qt.Key_BracketLeft; text: "ğ" }
            DesktopTextKey { key: Qt.Key_BracketRight; text: "ü" }
            BackspaceKey {}
        }

        KeyboardRow {
            KeysymKey { weight: root.defaultKeyWeight * 1.25; key: Qt.Key_Tab; displayText: "Tab" }
            DesktopTextKey { key: Qt.Key_A; text: "a"; alternativeKeys: "aâäáā" }
            DesktopTextKey { key: Qt.Key_S; text: "s"; alternativeKeys: "sşšś" }
            DesktopTextKey { key: Qt.Key_D; text: "d" }
            DesktopTextKey { key: Qt.Key_F; text: "f" }
            DesktopTextKey { key: Qt.Key_G; text: "g"; alternativeKeys: "gğǵġ" }
            DesktopTextKey { key: Qt.Key_H; text: "h" }
            DesktopTextKey { key: Qt.Key_J; text: "j" }
            DesktopTextKey { key: Qt.Key_K; text: "k" }
            DesktopTextKey { key: Qt.Key_L; text: "l" }
            DesktopTextKey { key: Qt.Key_Semicolon; text: "ş"; alternativeKeys: "şš" }
            DesktopTextKey { key: Qt.Key_Apostrophe; text: "i"; displayText: uppercased ? "İ" : "i"; alternativeKeys: "iîıíïī" }
            EnterKey { weight: root.defaultKeyWeight * 1.75 }
        }

        KeyboardRow {
            ShiftKey { sendDirectKeyEvents: true }
            DesktopTextKey { key: Qt.Key_Z; text: "z"; alternativeKeys: "zž" }
            DesktopTextKey { key: Qt.Key_X; text: "x"; alternativeKeys: "x₺$€₼₸£¥¢" }
            DesktopTextKey { key: Qt.Key_C; text: "c"; alternativeKeys: "cçčć" }
            DesktopTextKey { key: Qt.Key_V; text: "v" }
            DesktopTextKey { key: Qt.Key_B; text: "b" }
            DesktopTextKey { key: Qt.Key_N; text: "n"; alternativeKeys: "nñňńŋ" }
            DesktopTextKey { key: Qt.Key_M; text: "m" }
            DesktopTextKey { key: Qt.Key_Comma; text: "ö" }
            DesktopTextKey { key: Qt.Key_Period; text: "ç"; alternativeKeys: "çč" }
            DesktopSymbolKey { baseKey: Qt.Key_Backslash; baseText: ","; shiftedText: ";" }
            DesktopSymbolKey { baseKey: Qt.Key_Slash; baseText: "."; shiftedText: ":" }
            DesktopSymbolKey { baseKey: Qt.Key_Question; baseText: "?"; shiftedText: "!" }
            ShiftKey { sendDirectKeyEvents: true }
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
