/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "matchstore.h"

#include <KConfigGroup>

#include <QRegularExpression>
#include <QUuid>

namespace
{
const QString groupPrefix = QStringLiteral("Match-");
}

KSharedConfig::Ptr MatchStore::config()
{
    // Without the cascading layers, deleting a Match removes it from the file. Otherwise a copy of the
    // same group in a lower-priority file turns the deletion into `[$d]` markers that do not hide it.
    return KSharedConfig::openConfig(QStringLiteral("plasmakeyboardrc"), KConfig::SimpleConfig);
}

QList<StoredMatch> MatchStore::load(KConfig *config)
{
    QStringList groups = config->groupList();
    groups.sort();

    QList<StoredMatch> matches;
    for (const QString &name : std::as_const(groups)) {
        if (!name.startsWith(groupPrefix)) {
            continue;
        }
        const KConfigGroup group = config->group(name);
        const QString trigger = group.readEntry("Trigger", QString());
        const QString replacement = group.readEntry("Replacement", QString());
        if (!trigger.isEmpty() && !replacement.isEmpty()) {
            matches.append({name, trigger, replacement});
        }
    }
    return matches;
}

bool MatchStore::save(KConfig *config, QList<StoredMatch> &matches)
{
    QStringList stale = config->groupList().filter(QRegularExpression(QLatin1Char('^') + groupPrefix));
    for (StoredMatch &match : matches) {
        if (match.key.isEmpty()) {
            match.key = groupPrefix + QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        stale.removeAll(match.key);
        KConfigGroup group = config->group(match.key);
        group.writeEntry("Trigger", match.trigger);
        group.writeEntry("Replacement", match.replacement);
    }
    for (const QString &name : std::as_const(stale)) {
        config->deleteGroup(name);
    }
    return config->sync();
}
