// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

KeyboardLayoutLoader {
    id: root

    property bool secondPage
    property bool invertedPunctuation: false
    property string symbolsText: "ABC"
    property list<string> currencySymbols: ["$", "€", "£", "¢", "¥"]
    onVisibleChanged: if (!visible) secondPage = false
    sourceComponent: secondPage ? page2 : page1

    Component {
        id: page1
        KeyboardLayout {
            readonly property real functionKeyWeight: defaultKeyWeight * 1.5
            KeyboardRow {
                Key { key: Qt.Key_1; text: "1" }
                Key { key: Qt.Key_2; text: "2" }
                Key { key: Qt.Key_3; text: "3" }
                Key { key: Qt.Key_4; text: "4" }
                Key { key: Qt.Key_5; text: "5" }
                Key { key: Qt.Key_6; text: "6" }
                Key { key: Qt.Key_7; text: "7" }
                Key { key: Qt.Key_8; text: "8" }
                Key { key: Qt.Key_9; text: "9" }
                Key { key: Qt.Key_0; text: "0" }
            }
            KeyboardRow {
                Key { key: Qt.Key_At; text: "@" }
                Key { key: Qt.Key_NumberSign; text: "#" }
                Key { key: Qt.Key_Percent; text: "%" }
                Key { key: Qt.Key_Ampersand; text: "&" }
                Key { key: Qt.Key_Asterisk; text: "*" }
                Key { key: Qt.Key_Underscore; text: "_" }
                Key { key: Qt.Key_Minus; text: "-"; alternativeKeys: "–-—" }
                Key { key: Qt.Key_Plus; text: "+" }
                Key { key: Qt.Key_ParenLeft; text: "("; alternativeKeys: "<({[" }
                Key { key: Qt.Key_ParenRight; text: ")"; alternativeKeys: ">)}]" }
            }
            KeyboardRow {
                Key { displayText: "1/2"; functionKey: true; noKeyEvent: true; onClicked: secondPage = !secondPage; secondaryStyle: true }
                Key { key: Qt.Key_QuoteDbl; text: "\""; alternativeKeys: "“\"„”" }
                Key { key: Qt.Key_Less; text: "<" }
                Key { key: Qt.Key_Greater; text: ">" }
                Key { key: Qt.Key_Apostrophe; text: "'"; alternativeKeys: "‘'‚’" }
                Key { key: Qt.Key_Colon; text: ":"; alternativeKeys: ";:" }
                Key { key: Qt.Key_Slash; text: "/" }
                Key {
                    key: root.invertedPunctuation ? Qt.Key_exclamdown : Qt.Key_Exclam
                    text: root.invertedPunctuation ? "¡" : "!"
                    alternativeKeys: "¡!"
                }
                Key {
                    key: root.invertedPunctuation ? Qt.Key_questiondown : Qt.Key_Question
                    text: root.invertedPunctuation ? "¿" : "?"
                    alternativeKeys: "¿?"
                }
                BackspaceKey {}
            }
            KeyboardRow {
                SymbolModeKey { weight: functionKeyWeight; displayText: root.symbolsText }
                ChangeLanguageKey { weight: defaultKeyWeight }
                Key { key: Qt.Key_Comma; weight: defaultKeyWeight; text: ","; secondaryStyle: true }
                SpaceKey { weight: defaultKeyWeight * 3 }
                Key { key: Qt.Key_Period; weight: defaultKeyWeight; text: "."; secondaryStyle: true }
                HideKeyboardKey { weight: defaultKeyWeight }
                EnterKey { weight: functionKeyWeight }
            }
        }
    }

    Component {
        id: page2
        KeyboardLayout {
            readonly property real functionKeyWeight: defaultKeyWeight * 1.5
            KeyboardRow {
                Key { key: Qt.Key_AsciiTilde; text: "~" }
                Key { key: Qt.Key_QuoteLeft; text: "`" }
                Key { key: Qt.Key_Bar; text: "|" }
                Key { key: Qt.Key_periodcentered; text: "·" }
                Key { key: 0x221A; text: "√" }
                Key { key: Qt.Key_division; text: "÷" }
                Key { key: Qt.Key_multiply; text: "×" }
                Key { key: Qt.Key_onehalf; text: "½"; alternativeKeys: "¼⅓½¾⅞" }
                Key { key: Qt.Key_BraceLeft; text: "{" }
                Key { key: Qt.Key_BraceRight; text: "}" }
            }
            KeyboardRow {
                Key { key: root.currencySymbols[0].charCodeAt(0); text: root.currencySymbols[0] }
                Key { key: root.currencySymbols[1].charCodeAt(0); text: root.currencySymbols[1] }
                Key { key: root.currencySymbols[2].charCodeAt(0); text: root.currencySymbols[2] }
                Key { key: root.currencySymbols[3].charCodeAt(0); text: root.currencySymbols[3] }
                Key { key: root.currencySymbols[4].charCodeAt(0); text: root.currencySymbols[4] }
                Key { key: Qt.Key_AsciiCircum; text: "^" }
                Key { key: Qt.Key_Equal; text: "=" }
                Key { key: Qt.Key_section; text: "§" }
                Key { key: Qt.Key_BracketLeft; text: "[" }
                Key { key: Qt.Key_BracketRight; text: "]" }
            }
            KeyboardRow {
                Key { displayText: "2/2"; functionKey: true; noKeyEvent: true; onClicked: secondPage = !secondPage; secondaryStyle: true }
                Key { key: 0x2122; text: "™" }
                Key { key: 0x00AE; text: "®" }
                Key { key: Qt.Key_guillemotleft; text: "«"; alternativeKeys: "‹«" }
                Key { key: Qt.Key_guillemotright; text: "»"; alternativeKeys: "›»" }
                Key { key: Qt.Key_Semicolon; text: ";" }
                Key { key: 0x201C; text: "“" }
                Key { key: 0x201D; text: "”" }
                Key { key: Qt.Key_Backslash; text: "\\" }
                BackspaceKey {}
            }
            KeyboardRow {
                SymbolModeKey { weight: functionKeyWeight; displayText: root.symbolsText }
                ChangeLanguageKey { weight: defaultKeyWeight }
                Key { key: Qt.Key_Comma; weight: defaultKeyWeight; text: ","; secondaryStyle: true }
                SpaceKey { weight: defaultKeyWeight * 3 }
                Key { key: 0x2026; weight: defaultKeyWeight; text: "\u2026"; secondaryStyle: true }
                HideKeyboardKey { weight: defaultKeyWeight }
                EnterKey { weight: functionKeyWeight }
            }
        }
    }
}
