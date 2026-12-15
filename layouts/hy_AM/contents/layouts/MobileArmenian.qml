// SPDX-FileCopyrightText: 2026 David Vardanyan <david.brwinow@gmail.com>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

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
            Key { text: "է"; alternativeKeys: "է1"; smallText: "1" }
            Key { text: "թ"; alternativeKeys: "թ2"; smallText: "2" }
            Key { text: "փ"; alternativeKeys: "փ3"; smallText: "3" }
            Key { text: "ձ"; alternativeKeys: "ձ4"; smallText: "4" }
            Key { text: "ջ"; alternativeKeys: "ջ5"; smallText: "5" }
            Key { text: uppercased ? (inputEngine.capsLockActive ? "ԵՎ" : "Եվ") : "և"; alternativeKeys: "֏"; smallText: "֏" }
            Key { text: "ր"; alternativeKeys: "ր6"; smallText: "6" }
            Key { text: "չ"; alternativeKeys: "չ7"; smallText: "7" }
            Key { text: "ճ"; alternativeKeys: "ճ8"; smallText: "8" }
            Key { text: "ժ"; alternativeKeys: "ժ9"; smallText: "9" }
            Key { text: "ծ"; alternativeKeys: "ծ0"; smallText: "0" }
        }

        KeyboardRow {
            Key { text: "ք" }
            Key { text: "ո" }
            Key { text: "ե" }
            Key { text: "ռ" }
            Key { text: "տ" }
            Key { text: "ը" }
            Key { text: "ւ" }
            Key { text: "ի" }
            Key { text: "օ" }
            Key { text: "պ" }
        }

        KeyboardRow {
            Key { text: "ա" }
            Key { text: "ս" }
            Key { text: "դ" }
            Key { text: "ֆ" }
            Key { text: "գ" }
            Key { text: "հ" }
            Key { text: "յ" }
            Key { text: "կ" }
            Key { text: "լ" }
            Key { text: "խ" }
        }

        KeyboardRow {
            ShiftKey {}
            Key { text: "զ" }
            Key { text: "ղ" }
            Key { text: "ց" }
            Key { text: "վ" }
            Key { text: "բ" }
            Key { text: "ն" }
            Key { text: "մ" }
            Key { text: "շ" }
            BackspaceKey {}
        }

        KeyboardRow {
            SymbolModeKey { weight: root.defaultKeyWeight * 1.5 }
            ChangeLanguageKey {}
            Key { key: Qt.Key_Comma; text: ","; secondaryStyle: true }
            SpaceKey { weight: root.defaultKeyWeight * 3 }
            Key { key: Qt.Key_Period; text: "։"; alternativeKeys: "«»՝՛․՜։՞"; secondaryStyle: true }
            HideKeyboardKey {}
            EnterKey { weight: root.defaultKeyWeight * 1.5 }
        }
    }
}
