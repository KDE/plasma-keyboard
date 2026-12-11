/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "floatingpanelwindow.h"

#include <LayerShellQt/Window>

FloatingPanelWindow::FloatingPanelWindow(QWindow *parent)
    : InputPanelWindow{parent}
{
    auto *layerWindow = LayerShellQt::Window::get(this);
    layerWindow->setScope(QStringLiteral("plasma-keyboard-floating"));
    layerWindow->setLayer(LayerShellQt::Window::LayerOverlay);
    layerWindow->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom
                                                          | LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
    layerWindow->setExclusiveZone(-1);
    layerWindow->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    layerWindow->setActivateOnShow(false);
    layerWindow->setWantsToBeOnActiveScreen(true);

    connect(this, &QWindow::visibleChanged, this, [this](bool visible) {
        if (visible) {
            setPersistentGraphics(true);
            setPersistentSceneGraph(true);
        }
    });
}

void FloatingPanelWindow::releaseWindowResources()
{
    if (isVisible()) {
        return;
    }
    setPersistentGraphics(false);
    setPersistentSceneGraph(false);
    releaseResources();
    destroy();
}

#include "moc_floatingpanelwindow.cpp"
