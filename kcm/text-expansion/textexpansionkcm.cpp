/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "textexpansionkcm.h"

#include <KPluginFactory>

#include <qqml.h>

K_PLUGIN_CLASS_WITH_JSON(TextExpansionKcm, "kcm_textexpansion.json")

TextExpansionKcm::TextExpansionKcm(QObject *parent, const KPluginMetaData &metaData)
    : KQuickConfigModule(parent, metaData)
    , m_matchesModel(new TextExpansionModel(MatchStore::config(), this))
{
    setButtons(Help | Apply);
    connect(this, &KQuickConfigModule::pageRemoved, this, [this] {
        setEditorDirty(false);
    });
    connect(m_matchesModel, &TextExpansionModel::modifiedChanged, this, &TextExpansionKcm::updateNeedsSave);
}

TextExpansionModel *TextExpansionKcm::matchesModel() const
{
    return m_matchesModel;
}

bool TextExpansionKcm::editorDirty() const
{
    return m_editorDirty;
}

void TextExpansionKcm::setEditorDirty(bool dirty)
{
    if (m_editorDirty == dirty) {
        return;
    }
    m_editorDirty = dirty;
    Q_EMIT editorDirtyChanged();
    updateNeedsSave();
}

void TextExpansionKcm::load()
{
    if (depth() > 1) {
        pop();
    }
    setEditorDirty(false);
    m_matchesModel->load();
}

void TextExpansionKcm::save()
{
    if (m_editorDirty) {
        Q_EMIT applyEditor();
    }
    if (!m_editorDirty) {
        m_matchesModel->save();
    }
    updateNeedsSave();
    // The host marks the module as saved after save() returns, even if nothing was written.
    QMetaObject::invokeMethod(this, &TextExpansionKcm::updateNeedsSave, Qt::QueuedConnection);
}

void TextExpansionKcm::updateNeedsSave()
{
    setNeedsSave(m_editorDirty || m_matchesModel->isModified());
}

#include "textexpansionkcm.moc"

#include "moc_textexpansionkcm.cpp"
