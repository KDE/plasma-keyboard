// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

KeyboardLayoutDefinition {
    textComposer: DirectTextComposer {}

    symbols: Shared.Symbols {}
    numbers: Shared.Numbers {}
    digits: Shared.Digits {}
    dialpad: Shared.Dialpad {}

    component MarkKey: Key {
        displayText: " " + text
    }

    KeyboardLayoutLoader {
        id: root

        sourceComponent: inputEngine && inputEngine.uppercase ? page2 : page1

        Component {
            id: page1

            KeyboardLayout {
                id: page1Layout

                readonly property real functionKeyWeight: defaultKeyWeight * 1.5

                KeyboardRow {
                    Key { text: "ๅ" }
                    Key { text: "/"; alternativeKeys: "/1๑"; smallText: "1" }
                    Key { text: "_"; alternativeKeys: "_2๒"; smallText: "2" }
                    Key { text: "ภ"; alternativeKeys: "ภ3๓"; smallText: "3" }
                    Key { text: "ถ"; alternativeKeys: "ถ4๔"; smallText: "4" }
                    MarkKey { text: "ุ" }
                    MarkKey { text: "ึ" }
                    Key { text: "ค"; alternativeKeys: "ค5๕"; smallText: "5" }
                    Key { text: "ต"; alternativeKeys: "ต6๖"; smallText: "6" }
                    Key { text: "จ"; alternativeKeys: "จ7๗"; smallText: "7" }
                    Key { text: "ข"; alternativeKeys: "๘ข8"; smallText: "8" }
                    Key { text: "ช"; alternativeKeys: "๙ช9"; smallText: "9" }
                }

                KeyboardRow {
                    Key { text: "ๆ"; alternativeKeys: "ๆ0๐"; smallText: "0" }
                    Key { text: "ไ" }
                    Key { text: "ำ"; displayText: " ำ" }
                    Key { text: "พ" }
                    Key { text: "ะ" }
                    MarkKey { text: "ั" }
                    MarkKey { text: "ี" }
                    Key { text: "ร" }
                    Key { text: "น" }
                    Key { text: "ย" }
                    Key { text: "บ" }
                    Key { text: "ล" }
                }

                KeyboardRow {
                    Key { text: "ฟ" }
                    Key { text: "ห" }
                    Key { text: "ก" }
                    Key { text: "ด" }
                    Key { text: "เ" }
                    MarkKey { text: "้" }
                    MarkKey { text: "่" }
                    Key { text: "า" }
                    Key { text: "ส" }
                    Key { text: "ว" }
                    Key { text: "ง" }
                    Key { text: "ซ" }
                }

                KeyboardRow {
                    ShiftKey {}
                    Key { text: "ผ" }
                    Key { text: "ป" }
                    Key { text: "แ" }
                    Key { text: "อ" }
                    MarkKey { text: "ิ" }
                    MarkKey { text: "ื" }
                    Key { text: "ท" }
                    Key { text: "ม" }
                    Key { text: "ใ" }
                    Key { text: "ฝ" }
                    BackspaceKey {}
                }

                KeyboardRow {
                    SymbolModeKey { weight: page1Layout.functionKeyWeight }
                    ChangeLanguageKey { weight: defaultKeyWeight }
                    Key { key: Qt.Key_Comma; weight: defaultKeyWeight; text: ","; secondaryStyle: true }
                    SpaceKey { weight: defaultKeyWeight * 5 }
                    Key { key: Qt.Key_Period; weight: defaultKeyWeight; text: "."; alternativeKeys: "!.?"; smallText: "!?"; secondaryStyle: true }
                    HideKeyboardKey { weight: defaultKeyWeight }
                    EnterKey { weight: page1Layout.functionKeyWeight }
                }
            }
        }

        Component {
            id: page2

            KeyboardLayout {
                id: page2Layout

                readonly property real functionKeyWeight: defaultKeyWeight * 1.5

                KeyboardRow {
                    Key { text: "+" }
                    Key { text: "๑" }
                    Key { text: "๒" }
                    Key { text: "๓" }
                    Key { text: "๔" }
                    MarkKey { text: "ู" }
                    Key { text: "฿" }
                    Key { text: "๕" }
                    Key { text: "๖" }
                    Key { text: "๗" }
                    Key { text: "๘" }
                    Key { text: "๙" }
                }

                KeyboardRow {
                    Key { text: "๐" }
                    Key { text: "\"" }
                    Key { text: "ฎ" }
                    Key { text: "ฑ" }
                    Key { text: "ธ" }
                    MarkKey { text: "ํ" }
                    MarkKey { text: "๊" }
                    Key { text: "ณ" }
                    Key { text: "ฯ" }
                    Key { text: "ญ" }
                    Key { text: "ฐ" }
                    Key { text: "," }
                }

                KeyboardRow {
                    Key { text: "ฤ" }
                    Key { text: "ฆ" }
                    Key { text: "ฏ" }
                    Key { text: "โ" }
                    Key { text: "ฌ" }
                    MarkKey { text: "็" }
                    MarkKey { text: "๋" }
                    Key { text: "ษ" }
                    Key { text: "ศ" }
                    Key { text: "ซ" }
                    Key { text: "." }
                    Key { text: "ฅ" }
                }

                KeyboardRow {
                    ShiftKey {}
                    Key { text: "(" }
                    Key { text: ")" }
                    Key { text: "ฉ" }
                    Key { text: "ฮ" }
                    MarkKey { text: "ฺ" }
                    MarkKey { text: "์" }
                    Key { text: "?" }
                    Key { text: "ฒ" }
                    Key { text: "ฬ" }
                    Key { text: "ฦ" }
                    BackspaceKey {}
                }

                KeyboardRow {
                    SymbolModeKey { weight: page2Layout.functionKeyWeight }
                    ChangeLanguageKey { weight: defaultKeyWeight }
                    Key { key: Qt.Key_Comma; weight: defaultKeyWeight; text: ","; secondaryStyle: true }
                    SpaceKey { weight: defaultKeyWeight * 5 }
                    Key { key: Qt.Key_Period; weight: defaultKeyWeight; text: "."; alternativeKeys: "!.?"; smallText: "!?"; secondaryStyle: true }
                    HideKeyboardKey { weight: defaultKeyWeight }
                    EnterKey { weight: page2Layout.functionKeyWeight }
                }
            }
        }
    }
}
