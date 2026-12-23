/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "textexpansionmodel.h"

#include <KLocalizedString>

#include <algorithm>

TextExpansionModel::TextExpansionModel(const KSharedConfig::Ptr &config, QObject *parent)
    : QAbstractListModel(parent)
    , m_config(config)
{
    load();
}

int TextExpansionModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

int TextExpansionModel::count() const
{
    return m_rows.size();
}

QVariant TextExpansionModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }

    const Row &row = m_rows.at(index.row());
    switch (role) {
    case TriggerRole:
        return row.match.trigger;
    case ReplacementRole:
        return row.match.replacement;
    case MatchIdRole:
        return row.id;
    default:
        return {};
    }
}

QHash<int, QByteArray> TextExpansionModel::roleNames() const
{
    return {
        {TriggerRole, "trigger"},
        {ReplacementRole, "replacement"},
        {MatchIdRole, "matchId"},
    };
}

QVariantMap TextExpansionModel::matchAt(int row) const
{
    if (row < 0 || row >= m_rows.size()) {
        return {};
    }
    return {
        {QStringLiteral("id"), m_rows.at(row).id},
        {QStringLiteral("trigger"), m_rows.at(row).match.trigger},
        {QStringLiteral("replacement"), m_rows.at(row).match.replacement},
    };
}

int TextExpansionModel::rowForId(int id) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (m_rows.at(row).id == id) {
            return row;
        }
    }
    return -1;
}

int TextExpansionModel::addMatch(const QString &trigger, const QString &replacement)
{
    const QString normalizedTrigger = trigger.trimmed();
    if (normalizedTrigger.isEmpty() || replacement.isEmpty() || triggerExists(normalizedTrigger)) {
        return -1;
    }

    const Row added{m_nextId++, {{}, normalizedTrigger, replacement}};
    const int row = std::upper_bound(m_rows.cbegin(), m_rows.cend(), added, rowLessThan) - m_rows.cbegin();
    beginInsertRows({}, row, row);
    m_rows.insert(row, added);
    endInsertRows();
    Q_EMIT countChanged();
    setModified(true);
    return added.id;
}

bool TextExpansionModel::updateMatch(int row, const QString &trigger, const QString &replacement)
{
    const QString normalizedTrigger = trigger.trimmed();
    if (row < 0 || row >= m_rows.size() || normalizedTrigger.isEmpty() || replacement.isEmpty() || triggerExists(normalizedTrigger, row)) {
        return false;
    }

    Row updated = m_rows.at(row);
    updated.match.trigger = normalizedTrigger;
    updated.match.replacement = replacement;

    QList<Row> others = m_rows;
    others.removeAt(row);
    const int newRow = std::upper_bound(others.cbegin(), others.cend(), updated, rowLessThan) - others.cbegin();
    if (newRow != row) {
        beginMoveRows({}, row, row, {}, newRow > row ? newRow + 1 : newRow);
        m_rows[row] = updated;
        m_rows.move(row, newRow);
        endMoveRows();
    } else {
        m_rows[row] = updated;
    }
    Q_EMIT dataChanged(index(newRow), index(newRow), {TriggerRole, ReplacementRole});
    setModified(true);
    return true;
}

void TextExpansionModel::removeMatch(int row)
{
    if (row < 0 || row >= m_rows.size()) {
        return;
    }

    beginRemoveRows({}, row, row);
    m_rows.removeAt(row);
    endRemoveRows();
    Q_EMIT countChanged();
    setModified(true);
}

void TextExpansionModel::load()
{
    const int oldCount = m_rows.size();
    m_config->reparseConfiguration();

    beginResetModel();
    m_rows.clear();
    for (const StoredMatch &match : MatchStore::load(m_config.data())) {
        m_rows.append({m_nextId++, match});
    }
    std::stable_sort(m_rows.begin(), m_rows.end(), rowLessThan);
    endResetModel();

    if (oldCount != m_rows.size()) {
        Q_EMIT countChanged();
    }
    setModified(false);
    if (!m_saveError.isEmpty()) {
        m_saveError.clear();
        Q_EMIT saveErrorChanged();
    }
}

bool TextExpansionModel::save()
{
    QList<StoredMatch> matches;
    for (const Row &row : std::as_const(m_rows)) {
        matches.append(row.match);
    }

    const bool saved = MatchStore::save(m_config.data(), matches);
    const QString error =
        saved ? QString() : i18ndc("kcm_plasmakeyboard", "@info", "The matches could not be saved. Check that the configuration file is writable.");
    if (error != m_saveError) {
        m_saveError = error;
        Q_EMIT saveErrorChanged();
    }
    if (saved) {
        // Remember the groups that new Matches were stored in, so that editing them again updates them.
        for (int i = 0; i < m_rows.size(); ++i) {
            m_rows[i].match.key = matches.at(i).key;
        }
        setModified(false);
    }
    return saved;
}

bool TextExpansionModel::isModified() const
{
    return m_modified;
}

QString TextExpansionModel::saveError() const
{
    return m_saveError;
}

bool TextExpansionModel::rowLessThan(const Row &left, const Row &right)
{
    const int comparison = QString::compare(left.match.trigger, right.match.trigger, Qt::CaseInsensitive);
    return comparison == 0 ? left.match.trigger < right.match.trigger : comparison < 0;
}

bool TextExpansionModel::triggerExists(const QString &trigger, int exceptRow) const
{
    for (int row = 0; row < m_rows.size(); ++row) {
        if (row != exceptRow && m_rows.at(row).match.trigger == trigger) {
            return true;
        }
    }
    return false;
}

void TextExpansionModel::setModified(bool modified)
{
    if (m_modified != modified) {
        m_modified = modified;
        Q_EMIT modifiedChanged();
    }
}
