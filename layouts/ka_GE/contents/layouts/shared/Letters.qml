// SPDX-FileCopyrightText: 2026 KDE contributors
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components

// Letter pages of the Georgian keyboard: the normal page, and the page shown while shift is on.
//
// Letters are placed like the standard Georgian QWERTY layout (xkb "ge", Windows, Android):
// every key is the Georgian letter that sounds like the Latin letter on that key, and shift
// gives the seven letters that have no Latin counterpart (ჭ ღ თ შ ჟ ძ ჩ).
//
// Mkhedruli has no letter case, so shift is kept here instead of in the input engine, see Georgian.qml.

KeyboardLayoutLoader {
    id: root

    // Keyboard.qml reads this from the loaded item to limit its width. A KeyboardLayoutLoader has no
    // such property, and without it the keyboard opens narrower than the screen.
    readonly property real maxWidthToHeightRatio: -1

    // Shifted letters are shown for the next letter, or until shift is tapped again when locked.
    property bool shifted: false
    property bool shiftLocked: false
    property double lastShiftTap: 0
    readonly property int doubleTapIntervalMs: 250

    function toggleShift() {
        const now = Date.now();
        if (shiftLocked) {
            shiftLocked = false;
            shifted = false;
        } else if (shifted) {
            // A quick second tap locks shift, same as the shift key of the other layouts
            shiftLocked = lastShiftTap > 0 && (now - lastShiftTap) <= doubleTapIntervalMs;
            shifted = shiftLocked;
        } else {
            shifted = true;
        }
        lastShiftTap = (shifted && !shiftLocked) ? now : 0;
    }

    function letterTyped() {
        if (!shiftLocked) {
            shifted = false;
        }
    }

    function resetShift() {
        shifted = false;
        shiftLocked = false;
        lastShiftTap = 0;
    }

    sourceComponent: shifted ? shiftedPage : normalPage

    // The other layouts lose shift when the keyboard is closed or the text field changes. Closing
    // only hides the window, so the items in it never see a visibility change of their own.
    Connections {
        target: root.Window.window
        function onVisibleChanged() {
            if (!root.Window.window.visible) {
                root.resetShift();
            }
        }
    }
    Connections {
        target: VirtualKeyboard.inputEngine
        function onInputMethodHintsChanged() {
            root.resetShift();
        }
    }

    Component {
        id: normalPage

        KeyboardLayout {
            id: normalLayout

            readonly property real functionKeyWeight: defaultKeyWeight * 1.5

            KeyboardRow {
                Key { text: "ქ"; alternativeKeys: "ქ1"; smallText: "1" }
                Key { text: "წ"; alternativeKeys: "წ2"; smallText: "2" }
                Key { text: "ე"; alternativeKeys: "ე3"; smallText: "3" }
                Key { text: "რ"; alternativeKeys: "რ4"; smallText: "4" }
                Key { text: "ტ"; alternativeKeys: "ტ5"; smallText: "5" }
                Key { text: "ყ"; alternativeKeys: "ყ6"; smallText: "6" }
                Key { text: "უ"; alternativeKeys: "უ7"; smallText: "7" }
                Key { text: "ი"; alternativeKeys: "ი8"; smallText: "8" }
                Key { text: "ო"; alternativeKeys: "ო9"; smallText: "9" }
                Key { text: "პ"; alternativeKeys: "პ0"; smallText: "0" }
            }

            KeyboardRow {
                FillerKey { weight: normalLayout.defaultKeyWeight / 2 }
                Key { text: "ა" }
                Key { text: "ს" }
                Key { text: "დ" }
                Key { text: "ფ" }
                Key { text: "გ" }
                Key { text: "ჰ" }
                Key { text: "ჯ" }
                Key { text: "კ" }
                Key { text: "ლ" }
                FillerKey { weight: normalLayout.defaultKeyWeight / 2 }
            }

            KeyboardRow {
                ActionKey {
                    weight: normalLayout.functionKeyWeight
                    iconName: "keyboard-caps-disabled-symbolic"
                    functionKey: true
                    secondaryStyle: true
                    onClicked: root.toggleShift()
                }
                Key { text: "ზ" }
                Key { text: "ხ" }
                Key { text: "ც" }
                Key { text: "ვ" }
                Key { text: "ბ" }
                Key { text: "ნ" }
                Key { text: "მ" }
                BackspaceKey { weight: normalLayout.functionKeyWeight }
            }

            KeyboardRow {
                SymbolModeKey { weight: normalLayout.functionKeyWeight }
                ChangeLanguageKey {}
                Key { key: Qt.Key_Comma; text: ","; secondaryStyle: true }
                SpaceKey { weight: normalLayout.defaultKeyWeight * 3 }
                Key { key: Qt.Key_Period; text: "."; alternativeKeys: "!.?„“«»"; smallText: "!?"; secondaryStyle: true }
                HideKeyboardKey {}
                EnterKey { weight: normalLayout.functionKeyWeight }
            }
        }
    }

    Component {
        id: shiftedPage

        KeyboardLayout {
            id: shiftedLayout

            readonly property real functionKeyWeight: defaultKeyWeight * 1.5

            // Long-press choices are committed by the popup without clicking the key, so shift is
            // released when the popup closes.
            Connections {
                target: VirtualKeyboard.alternativeKeysPopup
                function onActiveChanged() {
                    if (!VirtualKeyboard.alternativeKeysPopup.active) {
                        root.letterTyped();
                    }
                }
            }

            // Letters that don't change with shift still have to leave shifted mode when typed.
            KeyboardRow {
                Key { text: "ქ"; alternativeKeys: "ქ1"; smallText: "1"; onClicked: root.letterTyped() }
                Key { text: "ჭ"; alternativeKeys: "ჭ2"; smallText: "2"; onClicked: root.letterTyped() }
                Key { text: "ე"; alternativeKeys: "ე3"; smallText: "3"; onClicked: root.letterTyped() }
                Key { text: "ღ"; alternativeKeys: "ღ4"; smallText: "4"; onClicked: root.letterTyped() }
                Key { text: "თ"; alternativeKeys: "თ5"; smallText: "5"; onClicked: root.letterTyped() }
                Key { text: "ყ"; alternativeKeys: "ყ6"; smallText: "6"; onClicked: root.letterTyped() }
                Key { text: "უ"; alternativeKeys: "უ7"; smallText: "7"; onClicked: root.letterTyped() }
                Key { text: "ი"; alternativeKeys: "ი8"; smallText: "8"; onClicked: root.letterTyped() }
                Key { text: "ო"; alternativeKeys: "ო9"; smallText: "9"; onClicked: root.letterTyped() }
                Key { text: "პ"; alternativeKeys: "პ0"; smallText: "0"; onClicked: root.letterTyped() }
            }

            KeyboardRow {
                FillerKey { weight: shiftedLayout.defaultKeyWeight / 2 }
                Key { text: "ა"; onClicked: root.letterTyped() }
                Key { text: "შ"; onClicked: root.letterTyped() }
                Key { text: "დ"; onClicked: root.letterTyped() }
                Key { text: "ფ"; onClicked: root.letterTyped() }
                Key { text: "გ"; onClicked: root.letterTyped() }
                Key { text: "ჰ"; onClicked: root.letterTyped() }
                Key { text: "ჟ"; onClicked: root.letterTyped() }
                Key { text: "კ"; onClicked: root.letterTyped() }
                Key { text: "ლ"; onClicked: root.letterTyped() }
                FillerKey { weight: shiftedLayout.defaultKeyWeight / 2 }
            }

            KeyboardRow {
                ActionKey {
                    weight: shiftedLayout.functionKeyWeight
                    iconName: root.shiftLocked ? "keyboard-caps-locked-symbolic" : "keyboard-caps-enabled-symbolic"
                    functionKey: true
                    secondaryStyle: true
                    highlighted: true
                    onClicked: root.toggleShift()
                }
                Key { text: "ძ"; onClicked: root.letterTyped() }
                Key { text: "ხ"; onClicked: root.letterTyped() }
                Key { text: "ჩ"; onClicked: root.letterTyped() }
                Key { text: "ვ"; onClicked: root.letterTyped() }
                Key { text: "ბ"; onClicked: root.letterTyped() }
                Key { text: "ნ"; onClicked: root.letterTyped() }
                Key { text: "მ"; onClicked: root.letterTyped() }
                BackspaceKey { weight: shiftedLayout.functionKeyWeight }
            }

            KeyboardRow {
                SymbolModeKey { weight: shiftedLayout.functionKeyWeight }
                ChangeLanguageKey {}
                Key { key: Qt.Key_Comma; text: ","; secondaryStyle: true; onClicked: root.letterTyped() }
                SpaceKey { weight: shiftedLayout.defaultKeyWeight * 3 }
                Key { key: Qt.Key_Period; text: "."; alternativeKeys: "!.?„“«»"; smallText: "!?"; secondaryStyle: true; onClicked: root.letterTyped() }
                HideKeyboardKey {}
                EnterKey { weight: shiftedLayout.functionKeyWeight }
            }
        }
    }
}
