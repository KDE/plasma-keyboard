/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include "textexpansionmodel.h"

#include <KQuickConfigModule>

/*!
 * Settings module for text expansion Matches.
 *
 * The Matches are the module's only settings, so there is no Defaults action.
 */
class TextExpansionKcm : public KQuickConfigModule
{
    Q_OBJECT

    /*!
     * The Matches as staged in the module, which the list page shows.
     */
    Q_PROPERTY(TextExpansionModel *matchesModel READ matchesModel CONSTANT)

    /*!
     * Whether the open editor page has a draft that is not in the model yet.
     *
     * Set by the editor page; it counts as an unsaved change of the module.
     */
    Q_PROPERTY(bool editorDirty READ editorDirty WRITE setEditorDirty NOTIFY editorDirtyChanged)

public:
    /*!
     * Create the module and load the stored Matches.
     *
     * @param parent The parent object.
     * @param metaData The plugin metadata of the module.
     */
    TextExpansionKcm(QObject *parent, const KPluginMetaData &metaData);

    /*!
     * The model of staged Matches, owned by the module.
     *
     * @return The model; never null.
     */
    TextExpansionModel *matchesModel() const;

    /*!
     * Whether the open editor page has a draft.
     *
     * @return True if the draft has changes that are not in the model yet.
     */
    bool editorDirty() const;

    /*!
     * Record whether the open editor page has a draft, and update whether saving is needed.
     *
     * @param dirty True if the draft has changes that are not in the model yet.
     */
    void setEditorDirty(bool dirty);

public Q_SLOTS:
    /*! Close the editor and reload the Matches from disk, discarding the draft and staged changes. */
    void load() override;

    /*!
     * Apply the open draft to the model, then write the staged Matches to disk.
     *
     * Nothing is written if the draft is refused; the module then still needs saving.
     */
    void save() override;

Q_SIGNALS:
    /*! Emitted when the editor page starts or stops having a draft. */
    void editorDirtyChanged();

    /*!
     * Asks the open editor page to apply its draft to the model.
     *
     * The page answers synchronously by setting editorDirty to false, or leaves it true and
     * shows an error if the draft is not valid.
     */
    void applyEditor();

private:
    /*! Tell the host whether there is a draft or a staged change left to save. */
    void updateNeedsSave();

    /*! The staged Matches. */
    TextExpansionModel *m_matchesModel;

    /*! Whether the open editor page has a draft that is not in the model yet. */
    bool m_editorDirty = false;
};
