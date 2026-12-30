// SPDX-FileCopyrightText: 2021 The Qt Company Ltd.
// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR GPL-3.0-only

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

KeyboardLayoutLoader {
    id: root

    property bool secondPage: false
    onVisibleChanged: if (!visible) secondPage = false
    sourceComponent: secondPage ? page2 : page1

    Component {
        id: page1
        KeyboardLayout {
            KeyboardRow {
                Key { key: Qt.Key_1; text: "१"; alternativeKeys: "\u09671" }
                Key { key: Qt.Key_2; text: "२"; alternativeKeys: "\u09682" }
                Key { key: Qt.Key_3; text: "३"; alternativeKeys: "\u09693" }
                Key { key: Qt.Key_4; text: "४"; alternativeKeys: "\u096A4" }
                Key { key: Qt.Key_5; text: "५"; alternativeKeys: "\u096B5" }
                Key { key: Qt.Key_6; text: "६"; alternativeKeys: "\u096C6" }
                Key { key: Qt.Key_7; text: "७"; alternativeKeys: "\u096D7" }
                Key { key: Qt.Key_8; text: "८"; alternativeKeys: "\u096E8" }
                Key { key: Qt.Key_9; text: "९"; alternativeKeys: "\u096F9" }
                Key { key: Qt.Key_0; text: "०"; alternativeKeys: "\u09660" }
            }

            KeyboardRow {
                Key { key: Qt.Key_At; text: "@" }
                Key { key: Qt.Key_NumberSign; text: "#" }
                Key { key: Qt.Key_Percent; text: "%" }
                Key { key: Qt.Key_Ampersand; text: "&" }
                Key { key: Qt.Key_Asterisk; text: "*" }
                Key { key: Qt.Key_Underscore; text: "_" }
                Key { key: Qt.Key_Minus; text: "-" }
                Key { key: Qt.Key_Plus; text: "+" }
                Key { key: Qt.Key_ParenLeft; text: "("; alternativeKeys: "<({[" }
                Key { key: Qt.Key_ParenRight; text: ")"; alternativeKeys: ">)}]" }
            }

            KeyboardRow {
                Key { displayText: "1/2"; functionKey: true; onClicked: root.secondPage = !root.secondPage }
                Key { key: Qt.Key_QuoteDbl; text: "\""; alternativeKeys: "“\"„”" }
                Key { key: Qt.Key_Less; text: "<" }
                Key { key: Qt.Key_Greater; text: ">" }
                Key { key: Qt.Key_Apostrophe; text: "'"; alternativeKeys: "‘'‚’" }
                Key { key: Qt.Key_Colon; text: ":"; alternativeKeys: ";:" }
                Key { key: Qt.Key_Slash; text: "/" }
                Key { key: Qt.Key_Exclam; text: "!"; alternativeKeys: "¡!" }
                Key { key: Qt.Key_Question; text: "?"; alternativeKeys: "¿?" }
                BackspaceKey {}
            }

            KeyboardRow {
                SymbolModeKey { weight: 150; displayText: "कखग" }
                ChangeLanguageKey {}
                Key { text: ","; secondaryStyle: true }
                SpaceKey { weight: 500 }
                Key { text: "."; alternativeKeys: "!.?।॥"; secondaryStyle: true }
                HideKeyboardKey {}
                EnterKey { weight: 150 }
            }
        }
    }

    Component {
        id: page2
        KeyboardLayout {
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
                Key { key: Qt.Key_Dollar; text: "$" }
                Key { key: 0x20AC; text: "€" }
                Key { key: Qt.Key_sterling; text: "£" }
                Key { key: Qt.Key_cent; text: "¢" }
                Key { key: 0x20B9; text: "₹" }
                Key { key: Qt.Key_AsciiCircum; text: "^" }
                Key { key: Qt.Key_Equal; text: "=" }
                Key { key: Qt.Key_section; text: "§" }
                Key { key: Qt.Key_BracketLeft; text: "[" }
                Key { key: Qt.Key_BracketRight; text: "]" }
            }

            KeyboardRow {
                Key { displayText: "2/2"; functionKey: true; onClicked: root.secondPage = !root.secondPage }
                Key { key: 0x2122; text: '™' }
                Key { key: 0x00AE; text: '®' }
                Key { key: Qt.Key_guillemotleft; text: "«"; alternativeKeys: "‹«" }
                Key { key: Qt.Key_guillemotright; text: "»"; alternativeKeys: "›»" }
                Key { key: Qt.Key_Semicolon; text: ";" }
                Key { key: 0x201C; text: '“' }
                Key { key: 0x201D; text: '”' }
                Key { key: Qt.Key_Backslash; text: "\\" }
                BackspaceKey {}
            }

            KeyboardRow {
                SymbolModeKey { weight: 150; displayText: "कखग" }
                ChangeLanguageKey {}
                Key { text: ","; secondaryStyle: true }
                SpaceKey { weight: 500 }
                Key { text: "…"; alternativeKeys: "…!.?।॥"; secondaryStyle: true }
                HideKeyboardKey {}
                EnterKey { weight: 150 }
            }
        }
    }
}
