/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include "matchstore.h"

#include <QAbstractListModel>
#include <QVariant>

/*!
 * The Matches in the configuration, as staged in the settings module.
 *
 * Rows are sorted case-insensitively by Trigger. Changes stay in memory until @c save.
 */
class TextExpansionModel : public QAbstractListModel
{
    Q_OBJECT

    /*!
     * The number of staged Matches.
     */
    Q_PROPERTY(int count READ count NOTIFY countChanged)

    /*!
     * Whether there are staged changes that have not been saved.
     */
    Q_PROPERTY(bool modified READ isModified NOTIFY modifiedChanged)

    /*!
     * Why the last save failed, translated for display, or an empty string.
     */
    Q_PROPERTY(QString saveError READ saveError NOTIFY saveErrorChanged)

public:
    /*!
     * Roles for accessing the Matches from QML.
     */
    enum Role {
        /*! The text the user types to activate the Match. */
        TriggerRole = Qt::UserRole + 1,
        /*! The text inserted in place of the Trigger, with Variables not expanded. */
        ReplacementRole,
        /*! Identifier that stays the same while the Match is edited, moved or saved. */
        MatchIdRole,
    };
    Q_ENUM(Role)

    /*!
     * Create the model and load the Matches.
     *
     * @param config The configuration holding the Matches.
     * @param parent The parent object.
     */
    explicit TextExpansionModel(const KSharedConfig::Ptr &config, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;

    /*!
     * The number of staged Matches.
     *
     * @return The same as rowCount() for the root.
     */
    int count() const;

    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    /*!
     * Stage a new Match.
     *
     * @param trigger The Trigger; surrounding whitespace is removed.
     * @param replacement The Replacement.
     * @return The identifier of the Match, or -1 if a value is empty or the Trigger is in use.
     */
    Q_INVOKABLE int addMatch(const QString &trigger, const QString &replacement);

    /*!
     * Stage a change to the Match in a row.
     *
     * @param row The row of the Match.
     * @param trigger The new Trigger; surrounding whitespace is removed.
     * @param replacement The new Replacement.
     * @return Whether the change was accepted; a Trigger used by another Match is refused.
     */
    Q_INVOKABLE bool updateMatch(int row, const QString &trigger, const QString &replacement);

    /*!
     * Stage the removal of the Match in a row.
     *
     * It is only deleted from the configuration on save(). Does nothing if there is no such row.
     *
     * @param row The row of the Match.
     */
    Q_INVOKABLE void removeMatch(int row);

    /*!
     * Read all values of a row at once.
     *
     * @param row A row of the model.
     * @return The `id`, `trigger` and `replacement` of the row, or an empty map.
     */
    Q_INVOKABLE QVariantMap matchAt(int row) const;

    /*!
     * Find a Match whose row may have changed since it was last looked up.
     *
     * @param id Identifier of a Match; it stays the same while the Match is edited or saved.
     * @return The row currently showing that Match, or -1.
     */
    Q_INVOKABLE int rowForId(int id) const;

    /*! Read the Matches from disk, discarding staged changes. */
    void load();

    /*!
     * Write the staged changes.
     *
     * @return Whether they were written; if not, they are kept and @c saveError says why.
     */
    bool save();

    /*!
     * Whether there are staged changes.
     *
     * @return True if the model was changed since it was last loaded or saved.
     */
    bool isModified() const;

    /*!
     * Why the last save failed.
     *
     * @return A translated message, or an empty string if it did not fail.
     */
    QString saveError() const;

Q_SIGNALS:
    /*! Emitted when Matches were added or removed. */
    void countChanged();

    /*! Emitted when the first change is staged, and when the staged changes are saved or discarded. */
    void modifiedChanged();

    /*! Emitted when a save fails for a new reason, and when the error is cleared. */
    void saveErrorChanged();

private:
    /*!
     * A staged Match with an identifier that is only meaningful within this model.
     */
    struct Row {
        /*! Identifier exposed as MatchIdRole. */
        int id;
        /*! The Match; its group name is empty until it is first saved. */
        StoredMatch match;
    };

    /*!
     * The order of the rows: by Trigger, ignoring case unless that is the only difference.
     *
     * @param left The first row to compare.
     * @param right The second row to compare.
     * @return True if left sorts before right.
     */
    static bool rowLessThan(const Row &left, const Row &right);

    /*!
     * Check whether a Trigger is already in use, comparing case-sensitively.
     *
     * @param trigger The Trigger to look for.
     * @param exceptRow A row to skip, such as the one being edited, or -1 for none.
     * @return True if another row has this Trigger.
     */
    bool triggerExists(const QString &trigger, int exceptRow = -1) const;

    /*!
     * Record whether there are staged changes.
     *
     * @param modified True if the model differs from what was last loaded or saved.
     */
    void setModified(bool modified);

    /*! The configuration the Matches are loaded from and saved to. */
    KSharedConfig::Ptr m_config;

    /*! The staged Matches, kept sorted by rowLessThan(). */
    QList<Row> m_rows;

    /*! Why the last save failed, or empty. */
    QString m_saveError;

    /*! The identifier the next new row gets; never reused, so a stale one matches nothing. */
    int m_nextId = 1;

    /*! Whether there are staged changes. */
    bool m_modified = false;
};
