/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#pragma once

#include <KSharedConfig>

#include <QList>
#include <QString>

/*!
 * A text expansion Match as stored in the configuration: a Trigger and its Replacement.
 */
struct StoredMatch {
    /*! Name of the configuration group holding the Match; empty until the Match is saved. */
    QString key;

    /*! The text the user types to activate the Match. */
    QString trigger;

    /*! The text inserted in place of the Trigger. */
    QString replacement;
};

/*!
 * Reads and writes the text expansion Matches shared by the keyboard and the settings module.
 *
 * Each Match is a group of `plasmakeyboardrc` with a `Trigger` and a `Replacement` entry,
 * so KConfig takes care of escaping and atomic writes. Saving does not notify other
 * processes; the keyboard watches the file itself and reloads the Matches when it changes.
 */
namespace MatchStore
{
/*!
 * Open the configuration the Matches are stored in.
 *
 * @return The shared `plasmakeyboardrc` configuration, without its cascading system-wide layers.
 */
KSharedConfig::Ptr config();

/*!
 * Read all Matches.
 *
 * Groups with an empty Trigger or Replacement are ignored. The result is ordered by group
 * name, which is stable but otherwise arbitrary.
 *
 * @param config The configuration to read, which is not reloaded from disk.
 * @return The Matches, each with its group name set.
 */
QList<StoredMatch> load(KConfig *config);

/*!
 * Make the stored Matches equal to a list.
 *
 * Groups of Matches that are not in the list are deleted, and Matches without a group
 * name get a new one.
 *
 * @param config The configuration to write.
 * @param matches The Matches to store; their group names are filled in.
 * @return Whether the configuration was written to disk.
 */
bool save(KConfig *config, QList<StoredMatch> &matches);
}
