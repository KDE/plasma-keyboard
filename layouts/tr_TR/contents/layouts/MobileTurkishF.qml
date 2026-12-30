// SPDX-FileCopyrightText: 2021 The Qt Company Ltd.
// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

KeyboardLayoutDefinition {
    symbols: Shared.Symbols {}
    numbers: Shared.Numbers {}
    digits: Shared.Digits {}
    dialpad: Shared.Dialpad {}

    KeyboardLayout {
        id: root

        KeyboardRow {
            Key { text: "f"; alternativeKeys: "f1"; smallText: "1" }
            Key { text: "g"; alternativeKeys: "g2ğǵġ"; smallText: "2" }
            Key { text: "ğ"; alternativeKeys: "ğ3"; smallText: "3" }
            Key { text: "ı"; alternativeKeys: "ı4"; smallText: "4" }
            Key { text: "o"; alternativeKeys: "o5öóôō"; smallText: "5" }
            Key { text: "d"; alternativeKeys: "d6"; smallText: "6" }
            Key { text: "r"; alternativeKeys: "r7"; smallText: "7" }
            Key { text: "n"; alternativeKeys: "n8ñňńŋ"; smallText: "8" }
            Key { text: "h"; alternativeKeys: "h9"; smallText: "9" }
            Key { text: "p"; alternativeKeys: "p0"; smallText: "0" }
            Key { text: "q" }
            Key { text: "w" }
        }

        KeyboardRow {
            Key { text: "u"; alternativeKeys: "uüûūú" }
            Key { text: "i"; displayText: uppercased ? "İ" : "i"; alternativeKeys: "iîıíïī" }
            Key { text: "e"; alternativeKeys: "eəäéêë" }
            Key { text: "a"; alternativeKeys: "aâäáā" }
            Key { text: "ü" }
            Key { text: "t" }
            Key { text: "k" }
            Key { text: "m" }
            Key { text: "l" }
            Key { text: "y"; alternativeKeys: "yý" }
            Key { text: "ş"; alternativeKeys: "şš" }
            Key { text: "x"; alternativeKeys: "x₺$€₼₸£¥¢" }
        }

        KeyboardRow {
            ShiftKey { weight: root.defaultKeyWeight * 2 }
            Key { text: "j" }
            Key { text: "ö" }
            Key { text: "v" }
            Key { text: "c"; alternativeKeys: "cçčć" }
            Key { text: "ç"; alternativeKeys: "çč" }
            Key { text: "z"; alternativeKeys: "zž" }
            Key { text: "s"; alternativeKeys: "sşšś" }
            Key { text: "b" }
            BackspaceKey { weight: root.defaultKeyWeight * 2 }
        }

        KeyboardRow {
            SymbolModeKey { weight: root.defaultKeyWeight * 1.5 }
            ChangeLanguageKey {}
            Key { key: Qt.Key_Comma; text: ","; secondaryStyle: true }
            SpaceKey { weight: root.defaultKeyWeight * 5 }
            Key { key: Qt.Key_Period; text: "."; alternativeKeys: "!.?"; smallText: "!?"; secondaryStyle: true }
            HideKeyboardKey {}
            EnterKey { weight: root.defaultKeyWeight * 1.5 }
        }
    }
}
