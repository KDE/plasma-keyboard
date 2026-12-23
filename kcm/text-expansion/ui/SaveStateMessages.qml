/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

import QtQuick

import org.kde.kirigami as Kirigami

/*!
 * Reports why the matches could not be saved.
 */
Kirigami.InlineMessage {
    objectName: "saveErrorMessage"
    visible: text !== ""
    type: Kirigami.MessageType.Error
    text: kcm.matchesModel.saveError
}
