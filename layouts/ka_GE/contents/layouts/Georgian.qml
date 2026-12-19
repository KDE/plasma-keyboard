// SPDX-FileCopyrightText: 2026 KDE contributors
// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL

import QtQuick

import org.kde.plasma.keyboard.virtualkeyboard
import org.kde.plasma.keyboard.virtualkeyboard.components
import "shared" as Shared

KeyboardLayoutDefinition {
    // DirectTextComposer is deliberate: the default composer auto-capitalizes sentences by turning
    // shift on, and the input engine then uppercases typed letters. Unicode maps Mkhedruli to
    // Mtavruli, capital forms that are only meant for all-caps styling, so that must not happen here.
    // For the same reason, shift is handled by the layout itself (see shared/Letters.qml) instead of
    // by the input engine.
    textComposer: DirectTextComposer {}

    symbols: Shared.Symbols {}
    numbers: Shared.Numbers {}
    digits: Shared.Digits {}
    dialpad: Shared.Dialpad {}

    Shared.Letters {}
}
