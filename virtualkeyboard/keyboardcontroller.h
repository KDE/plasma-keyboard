/*
    SPDX-FileCopyrightText: 2026 Devin Lin <devin@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include <QObject>
#include <QStringList>
#include <qqmlintegration.h>

class InputEngine;
class KeyboardPackageResolver;

/**
 * The keyboard's state.
 *
 * Selects the active keyboard layout and its input-specific layout type.
 */
class KeyboardController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("")
    Q_PROPERTY(QString layoutId READ layoutId WRITE setLayoutId NOTIFY layoutIdChanged)
    Q_PROPERTY(QStringList activeLayoutIds READ activeLayoutIds WRITE setActiveLayoutIds NOTIFY activeLayoutIdsChanged)
    Q_PROPERTY(int currentLayoutIndex READ currentLayoutIndex NOTIFY layoutIdChanged)
    Q_PROPERTY(bool hasMultipleLayouts READ hasMultipleLayouts NOTIFY activeLayoutIdsChanged)
    Q_PROPERTY(bool symbolMode READ symbolMode WRITE setSymbolMode NOTIFY symbolModeChanged)
    Q_PROPERTY(QString layoutType READ layoutType NOTIFY layoutTypeChanged)

    /**
     * Whether layouts should show their key to hide the keyboard.
     *
     * When false, the keyboard offers a hide button elsewhere (in the strip above the keys),
     * and layouts can adjust the keys next to it to fill the space.
     */
    Q_PROPERTY(bool hideKeyboardKeyVisible READ hideKeyboardKeyVisible WRITE setHideKeyboardKeyVisible NOTIFY hideKeyboardKeyVisibleChanged)

public:
    explicit KeyboardController(InputEngine *inputEngine, KeyboardPackageResolver *packageResolver, QObject *parent = nullptr);

    QString layoutId() const;
    void setLayoutId(const QString &layoutId);

    QStringList activeLayoutIds() const;
    void setActiveLayoutIds(const QStringList &activeLayoutIds);
    int currentLayoutIndex() const;
    bool hasMultipleLayouts() const;

    bool symbolMode() const;
    void setSymbolMode(bool symbolMode);

    QString layoutType() const;

    bool hideKeyboardKeyVisible() const;
    void setHideKeyboardKeyVisible(bool visible);

    Q_INVOKABLE void cycleLayout();
    Q_INVOKABLE void setCurrentLayout(const QString &layoutId);
    Q_INVOKABLE QString layoutDisplayName(const QString &layoutId) const;
    Q_INVOKABLE QString layoutName(const QString &layoutId) const;

Q_SIGNALS:
    void layoutIdChanged();
    void activeLayoutIdsChanged();
    void symbolModeChanged();
    void layoutTypeChanged();
    void hideKeyboardKeyVisibleChanged();

private:
    void refreshLayoutId();
    void refreshLocale();
    QString fallbackLayoutId() const;
    QString layoutPrimaryLocale(const QString &layoutId) const;

    InputEngine *m_inputEngine = nullptr;
    KeyboardPackageResolver *m_packageResolver = nullptr;
    QString m_layoutId;
    QStringList m_activeLayoutIds;
    bool m_symbolMode = false;
    bool m_hideKeyboardKeyVisible = true;
};
