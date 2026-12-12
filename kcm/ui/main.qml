/*
SPDX-FileCopyrightText: 2025 Devin Lin <devin@kde.org>
SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    Kirigami.Form {
        Kirigami.FormGroup {
            title: i18nc("@title:group", "General")

            Kirigami.FormEntry {
                subtitle: autoCapitalizationEnabled.Accessible.description

                contentItem: QQC2.CheckBox {
                    id: autoCapitalizationEnabled
                    text: i18n("Auto-capitalization")
                    Accessible.description: i18nc("@info:usagetip", "Automatically capitalize the first letter of sentences")

                    checked: kcm.plasmaKeyboardSettings.autoCapitalizationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.autoCapitalizationEnabled = checked
                }
            }

            Kirigami.FormEntry {
                subtitle: keyboardNavigationEnabled.Accessible.description

                contentItem: QQC2.CheckBox {
                    id: keyboardNavigationEnabled
                    text: i18n("Keyboard navigation")
                    Accessible.description: i18nc("@info:usagetip", "Use the arrow keys to navigate the keyboard")

                    checked: kcm.plasmaKeyboardSettings.keyboardNavigationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.keyboardNavigationEnabled = checked
                }
            }

            Kirigami.FormEntry {
                subtitle: hideKeyboardKeyEnabled.Accessible.description

                contentItem: QQC2.CheckBox {
                    id: hideKeyboardKeyEnabled
                    text: i18n("Hide keyboard key")
                    Accessible.description: i18nc("@info:usagetip", "When off, a close button appears above the keys")

                    checked: kcm.plasmaKeyboardSettings.hideKeyboardKeyEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.hideKeyboardKeyEnabled = checked
                }
            }

            Kirigami.FormSeparator {}

            Kirigami.FormAction {
                action: Kirigami.Action {
                    text: i18nc("@action:button", "Configure Keyboard Layouts…")
                    icon.name: "languages"
                    onTriggered: kcm.push("KeyboardLayoutsPage.qml")
                }
            }
        }

        Kirigami.FormGroup {
            title: i18nc("@title:group", "Key Press Feedback")

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: soundsEnabled
                    text: i18n("Sound")

                    checked: kcm.plasmaKeyboardSettings.soundEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.soundEnabled = checked
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: vibrationEnabled
                    text: i18n("Vibration")

                    checked: kcm.plasmaKeyboardSettings.vibrationEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.vibrationEnabled = checked
                }
            }

            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: characterPopupEnabled
                    text: i18n("Character popup")

                    checked: kcm.plasmaKeyboardSettings.characterPopupEnabled
                    onCheckedChanged: kcm.plasmaKeyboardSettings.characterPopupEnabled = checked
                }
            }
        }

        Kirigami.FormGroup {
            title: i18nc("@title:group", "Alternate Characters")
            
            Kirigami.FormEntry {
                contentItem: QQC2.CheckBox {
                    id: diacriticsCheckbox
                    text: i18n("Show popup when holding a key for:")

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
                            return value + " " + i18n("milliseconds");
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
