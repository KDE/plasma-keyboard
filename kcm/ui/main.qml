/*
SPDX-FileCopyrightText: 2025 Devin Lin <devin@kde.org>
SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.ki18n
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    KI18nContext {
        id: _tr
        translationDomain: "kcm_plasmakeyboard"
    }

    Kirigami.Form {
        Kirigami.FormGroup {
            title: _tr.i18nc("@title:group", "General")

            Kirigami.FormEntry {
                subtitle: autoCapitalizationEnabled.Accessible.description

                contentItem: QQC2.CheckBox {
                    id: autoCapitalizationEnabled
                    text: _tr.i18n("Auto-capitalization")
                    Accessible.description: _tr.i18nc("@info:usagetip", "Automatically capitalize the first letter of sentences")

                    checked: kcm.plasmaKeyboardSettings.autoCapitalizationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.autoCapitalizationEnabled = checked
                }
            }

            Kirigami.FormEntry {
                subtitle: keyboardNavigationEnabled.Accessible.description

                contentItem: QQC2.CheckBox {
                    id: keyboardNavigationEnabled
                    text: _tr.i18n("Keyboard navigation")
                    Accessible.description: _tr.i18nc("@info:usagetip", "Use the arrow keys to navigate the keyboard")

                    checked: kcm.plasmaKeyboardSettings.keyboardNavigationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.keyboardNavigationEnabled = checked
                }
            }

            Kirigami.FormSeparator {}

            Kirigami.FormAction {
                action: Kirigami.Action {
                    text: _tr.i18nc("@action:button", "Configure Keyboard Layouts…")
                    icon.name: "languages"
                    onTriggered: kcm.push("KeyboardLayoutsPage.qml")
                }
            }
        }

        Kirigami.FormGroup {
            title: _tr.i18nc("@title:group", "Key Press Feedback")

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: soundsEnabled
                    text: _tr.i18n("Sound")

                    checked: kcm.plasmaKeyboardSettings.soundEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.soundEnabled = checked
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: vibrationEnabled
                    text: _tr.i18n("Vibration")

                    checked: kcm.plasmaKeyboardSettings.vibrationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.vibrationEnabled = checked
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: characterPopupEnabled
                    text: _tr.i18n("Character popup")

                    checked: kcm.plasmaKeyboardSettings.characterPopupEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.characterPopupEnabled = checked
                }
            }
        }

        Kirigami.FormGroup {
            title: _tr.i18nc("@title:group", "Alternate Characters")

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: diacriticsCheckbox
                    text: _tr.i18n("Show popup when holding a key for:")

                    checked: kcm.plasmaKeyboardSettings.diacriticsPopupEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.diacriticsPopupEnabled = checked
                }
                trailingItems: [
                    QQC2.SpinBox {
                        id: diacriticsDelaySpinBox

                        from: 100
                        to: 1500
                        stepSize: 50

                        enabled: diacriticsCheckbox.checked
                        value: kcm.plasmaKeyboardSettings.diacriticsHoldThresholdMs

                        // Include the `milliseconds` suffix in the spinbox instead of the label
                        textFromValue: function (value) {
                            return value + " " + _tr.i18n("milliseconds");
                        }

                        // Parse the integer value from the spinbox text, ignoring the suffix
                        valueFromText: function (text) {
                            let number = parseInt(text);
                            if (isNaN(number)) {
                                return kcm.plasmaKeyboardSettings.diacriticsHoldThresholdMs; // Fallback to current value if parsing fails
                            }
                            return number;
                        }

                        onValueChanged: kcm.plasmaKeyboardSettings.diacriticsHoldThresholdMs = value
                    }
                ]
            }
        }
    }
}
