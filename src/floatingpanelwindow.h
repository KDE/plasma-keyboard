/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include "inputpanelwindow.h"

#include <qqmlintegration.h>

/*!
 * Fullscreen overlay layer-shell window hosting the keyboard panel while it is floating.
 */
class FloatingPanelWindow : public InputPanelWindow
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit FloatingPanelWindow(QWindow *parent = nullptr);

    /*!
     * Frees the graphics resources and surface of the window if it is hidden. It gets a new surface when shown again.
     */
    Q_INVOKABLE void releaseWindowResources();
};
