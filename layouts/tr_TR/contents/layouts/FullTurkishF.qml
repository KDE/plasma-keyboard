// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2026 Emir SARI <emir_sari@icloud.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

// Full-size Turkish F layout. "key" is the position of each key on a physical Turkish F keyboard, used for shortcuts.

KeyboardLayoutDefinition {
    symbols: Shared.Symbols {}
    numbers: Shared.Numbers {}
    digits: Shared.Digits {}
    dialpad: Shared.Dialpad {}

    KeyboardLayout {
        id: root

        readonly property int rowCount: 5
        readonly property int fullRowWeight: 1550

        // Five rows instead of four, with the top row at 75% of the normal row height
        panelHeightFactor: 1.1875

        // Keep normal key slots square
        maxWidthToHeightRatio: (fullRowWeight / defaultKeyWeight) / rowCount

        KeyboardRow {
            heightWeight: defaultRowHeightWeight * 0.75

            KeysymKey { key: Qt.Key_Escape; displayText: "Esc" }
            DesktopSymbolKey { baseKey: Qt.Key_QuoteLeft; baseText: "+"; shiftedText: "*"; extraKeys: "¬±" }
            DesktopSymbolKey { baseKey: Qt.Key_1; baseText: "1"; shiftedText: "!"; extraKeys: "¹"; functionNumber: 1 }
            DesktopSymbolKey { baseKey: Qt.Key_2; baseText: "2"; shiftedText: "\""; extraKeys: "²"; functionNumber: 2 }
            DesktopSymbolKey { baseKey: Qt.Key_3; baseText: "3"; shiftedText: "^"; extraKeys: "#³"; functionNumber: 3 }
            DesktopSymbolKey { baseKey: Qt.Key_4; baseText: "4"; shiftedText: "$"; extraKeys: "¼"; functionNumber: 4 }
            DesktopSymbolKey { baseKey: Qt.Key_5; baseText: "5"; shiftedText: "%"; extraKeys: "½"; functionNumber: 5 }
            DesktopSymbolKey { baseKey: Qt.Key_6; baseText: "6"; shiftedText: "&"; extraKeys: "¾"; functionNumber: 6 }
            DesktopSymbolKey { baseKey: Qt.Key_7; baseText: "7"; shiftedText: "'"; extraKeys: "{"; functionNumber: 7 }
            DesktopSymbolKey { baseKey: Qt.Key_8; baseText: "8"; shiftedText: "("; extraKeys: "["; functionNumber: 8 }
            DesktopSymbolKey { baseKey: Qt.Key_9; baseText: "9"; shiftedText: ")"; extraKeys: "]"; functionNumber: 9 }
            DesktopSymbolKey { baseKey: Qt.Key_0; baseText: "0"; shiftedText: "="; extraKeys: "}"; functionNumber: 10 }
            DesktopSymbolKey { baseKey: Qt.Key_Minus; baseText: "/"; shiftedText: "?"; extraKeys: "\\"; functionNumber: 11 }
            DesktopSymbolKey { baseKey: Qt.Key_Equal; baseText: "-"; shiftedText: "_"; extraKeys: "|"; functionNumber: 12 }
            BackspaceKey { weight: root.defaultKeyWeight * 1.5 }
        }

        KeyboardRow {
            KeysymKey { weight: root.defaultKeyWeight * 1.5; key: Qt.Key_Tab; displayText: "Tab" }
            DesktopTextKey { key: Qt.Key_Q; text: "f"; alternativeKeys: "f@"; smallText: "@" }
            DesktopTextKey { key: Qt.Key_W; text: "g"; alternativeKeys: "gğǵġ" }
            DesktopTextKey { key: Qt.Key_E; text: "ğ" }
            DesktopTextKey { key: Qt.Key_R; text: "ı" }
            DesktopTextKey { key: Qt.Key_T; text: "o"; alternativeKeys: "oöóôō" }
            DesktopTextKey { key: Qt.Key_Y; text: "d" }
            DesktopTextKey { key: Qt.Key_U; text: "r" }
            DesktopTextKey { key: Qt.Key_I; text: "n"; alternativeKeys: "nñňńŋ" }
            DesktopTextKey { key: Qt.Key_O; text: "h" }
            DesktopTextKey { key: Qt.Key_P; text: "p" }
            DesktopTextKey { key: Qt.Key_BracketLeft; text: "q" }
            DesktopTextKey { key: Qt.Key_BracketRight; text: "w"; alternativeKeys: "w~"; smallText: "~" }
            KeysymKey { weight: root.defaultKeyWeight * 2; key: Qt.Key_Delete; displayText: "Del" }
        }

        KeyboardRow {
            KeysymKey {
                key: Qt.Key_CapsLock
                displayText: "Caps"
                weight: root.defaultKeyWeight * 1.75
                highlighted: root.inputEngine && root.inputEngine.capsLockActive
                onClicked: {
                    if (!root.inputEngine) {
                        return;
                    }
                    root.inputEngine.capsLockActive = !root.inputEngine.capsLockActive;
                    root.inputEngine.shiftActive = false;
                }
            }
            DesktopTextKey { key: Qt.Key_A; text: "u"; alternativeKeys: "uüûūú" }
            DesktopTextKey { key: Qt.Key_S; text: "i"; displayText: uppercased ? "İ" : "i"; alternativeKeys: "iîıíïī" }
            DesktopTextKey { key: Qt.Key_D; text: "e"; alternativeKeys: "e€əäéêë"; smallText: "€" }
            DesktopTextKey { key: Qt.Key_F; text: "a"; alternativeKeys: "aâäáā" }
            DesktopTextKey { key: Qt.Key_G; text: "ü" }
            DesktopTextKey { key: Qt.Key_H; text: "t"; alternativeKeys: "t₺"; smallText: "₺" }
            DesktopTextKey { key: Qt.Key_J; text: "k" }
            DesktopTextKey { key: Qt.Key_K; text: "m" }
            DesktopTextKey { key: Qt.Key_L; text: "l" }
            DesktopTextKey { key: Qt.Key_Semicolon; text: "y"; alternativeKeys: "yý" }
            DesktopTextKey { key: Qt.Key_Apostrophe; text: "ş"; alternativeKeys: "şš" }
            DesktopTextKey { key: Qt.Key_Backslash; text: "x"; alternativeKeys: "x`₺$€₼₸£¥¢"; smallText: "`" }
            EnterKey { weight: root.defaultKeyWeight * 1.75 }
        }

        KeyboardRow {
            ShiftKey { weight: root.defaultKeyWeight * 1.5; sendDirectKeyEvents: true }
            DesktopSymbolKey { baseKey: Qt.Key_Less; baseText: "<"; shiftedText: ">"; extraKeys: "|" }
            DesktopTextKey { key: Qt.Key_Z; text: "j" }
            DesktopTextKey { key: Qt.Key_X; text: "ö" }
            DesktopTextKey { key: Qt.Key_C; text: "v" }
            DesktopTextKey { key: Qt.Key_V; text: "c"; alternativeKeys: "cçčć" }
            DesktopTextKey { key: Qt.Key_B; text: "ç"; alternativeKeys: "çč" }
            DesktopTextKey { key: Qt.Key_N; text: "z"; alternativeKeys: "zž" }
            DesktopTextKey { key: Qt.Key_M; text: "s"; alternativeKeys: "sşšś" }
            DesktopTextKey { key: Qt.Key_Comma; text: "b" }
            DesktopSymbolKey { baseKey: Qt.Key_Period; baseText: "."; shiftedText: ":" }
            DesktopSymbolKey { baseKey: Qt.Key_Slash; baseText: ","; shiftedText: ";" }
            KeysymKey { key: Qt.Key_Up; iconName: "go-up-symbolic"; displayText: ""; repeat: true }
            ShiftKey { weight: root.defaultKeyWeight * 2; sendDirectKeyEvents: true }
        }

        KeyboardRow {
            KeysymKey { key: Qt.Key_Control; displayText: "Ctrl"; sticky: true }
            KeysymKey { key: KeyCodes.KeyFn; displayText: "Fn"; sticky: true }
            KeysymKey { key: Qt.Key_Meta; iconName: "start-here-symbolic"; displayText: ""; sticky: true }
            KeysymKey { key: Qt.Key_Alt; displayText: "Alt"; sticky: true }
            SpaceKey { weight: root.defaultKeyWeight * 7.5 }
            KeysymKey { key: Qt.Key_Left; iconName: "go-previous-symbolic"; displayText: ""; repeat: true }
            KeysymKey { key: Qt.Key_Down; iconName: "go-down-symbolic"; displayText: ""; repeat: true }
            KeysymKey { key: Qt.Key_Right; iconName: "go-next-symbolic"; displayText: ""; repeat: true }
            ChangeLanguageKey { weight: root.defaultKeyWeight / 2 }
            HideKeyboardKey { weight: root.defaultKeyWeight / 2 }
        }
    }
}
