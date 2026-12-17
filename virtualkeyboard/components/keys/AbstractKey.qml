// SPDX-FileCopyrightText: 2025 Devin Lin <devin@kde.org>
// SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.keyboard
import org.kde.plasma.keyboard.virtualkeyboard

// Base visual component shared by all keyboard keys.

Item {
    id: root

    signal clicked()

    /**
     * Text sent by the key and used as the default label.
     */
    property string text: ""

    /**
     * Icon name shown instead of text.
     */
    property string iconName: ""

    /**
     * Relative width hint used by the layout row when distributing space.
     */
    property real weight: parent && parent.defaultKeyWeight !== undefined ? parent.defaultKeyWeight : 100

    /**
     * Text shown on the key face.
     * This can differ from text when a key should display a label that is
     * different from the committed text.
     */
    property string displayText: text

    /**
     * Small label shown in the corner of the key.
     * If empty, no small corner label is shown.
     */
    property string smallText: ""

    /**
     * Small icon shown in the corner of the key.
     * If empty, no small corner icon is shown.
     */
    property string smallIconName: ""

    /**
     * Alternate characters offered from the long-press popup.
     * Layouts can provide this either as a string or as an explicit list.
     */
    property var alternativeKeys: []
    readonly property var _normalizedAlternativeKeys: typeof alternativeKeys === "string" ? alternativeKeys.split("") : (alternativeKeys || [])

    /**
     * Alternate keys after filtering out text itself.
     */
    readonly property var effectiveAlternativeKeys: {
        const textIndex = _normalizedAlternativeKeys.indexOf(text)
        if (textIndex === -1) {
            return _normalizedAlternativeKeys
        }
        return _normalizedAlternativeKeys.slice(0, textIndex).concat(_normalizedAlternativeKeys.slice(textIndex + 1))
    }
    readonly property int effectiveAlternativeKeysHighlightIndex: {
        const index = _normalizedAlternativeKeys.indexOf(text)
        return index > 0 && (index + 1) === _normalizedAlternativeKeys.length ? index - 1 : index
    }

    /**
     * Display-only override for labels shown in the alternate-key popup.
     */
    property var displayAlternativeKeys: effectiveAlternativeKeys

    /**
     * Whether the button "looks" pressed.
     */
    property bool pressedVisual: false

    /**
     * Prevents shift and caps state from changing the displayed text.
     */
    property bool noModifier: false

    /**
     * Enables repeating activation while the key is held.
     */
    property bool repeat: false

    /**
     * Uses the secondary key background styling.
     */
    property bool secondaryStyle: false

    /**
     * Requests the selected key visual treatment.
     */
    property bool highlighted: false

    /**
     * Whether the key shows a keyboard navigation highlight.
     */
    property bool navigationActive: false

    /**
     * Marks this key as a function key for styling and preview behavior.
     */
    property bool functionKey: false

    /**
     * Controls whether the key-preview popup should be shown while pressed.
     */
    property bool showPreview: enabled && !functionKey

    /**
     * Whether the key label should follow uppercase display rules.
     */
    property bool uppercased: VirtualKeyboard.inputEngine && VirtualKeyboard.inputEngine.uppercase && !noModifier

    /**
     * Text actually shown on the key face, with the current shift/caps state applied.
     */
    readonly property string effectiveDisplayText: casedLabel(text, displayText)

    /**
     * Returns @p label the same way the text composer will case @p commitText.
     */
    function casedLabel(commitText: string, label: string): string {
        if (!uppercased || commitText.length !== 1) {
            return label;
        }
        return label.toLocaleUpperCase(VirtualKeyboard.inputEngine.locale);
    }

    /**
     * Pixel size used for the main key label.
     */
    property real textPixelSize: ((displayText.length > 1) ? 40 : 60) * scaleHint

    /**
     * Local scale factor used for key text sizing.
     */
    property real scaleHint: Math.max(0.3, Math.min(width / 220, height / 140))

    /**
     * Size used for icon-based keys.
     */
    readonly property real iconSize: Math.round((functionKey ? 88 : 80) * BreezeConstants.keyIconScale)

    implicitHeight: Math.round(72 * BreezeConstants.scaleHint)

    // HACK: Layout.preferredWidth is used as a sort of size hint, not an exact size.
    // If the weight is too large, preferredWidth gets capped out and stuff starts breaking
    Layout.preferredWidth: weight / Math.max(parent && parent.defaultKeyWeight !== undefined ? parent.defaultKeyWeight : 100, 1)
    Layout.minimumWidth: 0
    Layout.fillWidth: true
    Layout.fillHeight: true

    function trigger() {
        if (!enabled) {
            return;
        }
        clicked();
    }

    function triggerByNavigation() {
        trigger();
    }

    function playPressFeedback() {
        Feedback.play(Feedback.Press);
    }

    Item {
        anchors.fill: parent

        Item {
            anchors.fill: parent
            anchors.leftMargin: BreezeConstants.keyBackgroundHorizontalMargin
            anchors.rightMargin: BreezeConstants.keyBackgroundHorizontalMargin
            anchors.topMargin: BreezeConstants.keyBackgroundVerticalMargin
            anchors.bottomMargin: BreezeConstants.keyBackgroundVerticalMargin

            Kirigami.ShadowedRectangle {
                anchors.fill: parent
                color: {
                    if (root.pressedVisual) {
                        return root.secondaryStyle ? BreezeConstants.secondaryKeyPressedBackgroundColor : BreezeConstants.normalKeyPressedBackgroundColor
                    }
                    if (root.highlighted) {
                        return BreezeConstants.highlightedKeyBackgroundColor
                    }
                    return root.secondaryStyle ? BreezeConstants.secondaryKeyBackgroundColor : BreezeConstants.normalKeyBackgroundColor
                }
                radius: BreezeConstants.buttonRadius

                shadow.color: BreezeConstants.keyShadowColor
                shadow.size: BreezeConstants.keyShadowSize
                shadow.yOffset: BreezeConstants.keyShadowYOffset
            }

            NavigationHighlight {
                anchors.fill: parent
                visible: root.navigationActive
            }

            QQC2.Label {
                id: mainTextLabel
                anchors.centerIn: parent
                text: root.effectiveDisplayText
                visible: text.length > 0 && root.iconName.length === 0
                color: BreezeConstants.keyTextColor

                font {
                    family: BreezeConstants.fontFamily
                    weight: Font.Light
                    pixelSize: root.textPixelSize
                }
            }

            Kirigami.Icon {
                anchors.centerIn: parent
                source: root.iconName
                visible: root.iconName.length > 0
                implicitHeight: root.iconSize
                implicitWidth: root.iconSize
                height: implicitHeight
                width: implicitWidth
            }

            QQC2.Label {
                id: smallTextLabel
                text: root.smallText
                anchors {
                    top: parent.top
                    right: parent.right
                    margins: BreezeConstants.keyContentMargin / 3
                }
                color: BreezeConstants.keySmallTextColor

                font {
                    family: BreezeConstants.fontFamily
                    weight: Font.Light
                    pixelSize: 25 * scaleHint
                }

                visible: text.length > 0
            }

            Kirigami.Icon {
                source: root.smallIconName
                anchors {
                    top: parent.top
                    right: parent.right
                    margins: BreezeConstants.keyContentMargin / 3
                }
                implicitWidth: Math.round(32 * root.scaleHint)
                implicitHeight: implicitWidth
                visible: root.smallIconName.length > 0
            }
        }
    }
}
