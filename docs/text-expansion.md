<!--
  - SPDX-FileCopyrightText: 2026 Kristen McWilliam <kristen@kde.org>
  - SPDX-License-Identifier: CC0-1.0
-->

# Text expansion

Text expansion replaces a **Trigger** you type with its **Replacement**. The
pair is called a **Match**. Manage Matches on the **Text Expansion** page of
System Settings; changes take effect in the running keyboard as soon as you
apply them.

## How a Match activates

A Trigger is matched case-sensitively, at the start of the text or after
whitespace. When several Triggers fit, the longest one wins. The settings module
does not let you create two Matches with the same Trigger.

Text expansion does not work in terminals.

## Suggestions

Once you have typed at least two characters of a trigger, a list of suggestions
appears next to the text with up to three suggestions. Each row shows the
trigger and a one-line preview of its replacement. If more matches fit, the list
ends with "+N more"; keep typing to narrow it.

Nothing is selected at first, and typing carries on as normal.

- Tap or click a suggestion to accept it.
- Press Down (or Up) to select a row; Up and Down then move the selection. Press
  Tab or Enter to accept the selected row. Until you select a row, Tab and Enter
  behave as usual.
- Press Escape to hide the list until you start a new word.

Accepting a Suggestion replaces only the part you typed with the Replacement. A
Trigger that is fully typed still expands immediately, so a Trigger that begins
another Trigger (such as `:sig` and `:signature`) makes the longer one
unreachable.

## Variables

These work in any Replacement without being declared, and use the short format
of your locale:

| Variable | Inserts |
| --- | --- |
| `{{date}}` | The current date |
| `{{time}}` | The current time |
| `{{datetime}}` | The current date and time |

Anything else is inserted as written, including `{date}` and `{{foo}}`. `$|$` is
reserved for placing the cursor in the future; for now it is inserted literally.

## Storage

Matches are stored in `plasmakeyboardrc` in your config directory
(`~/.config/plasmakeyboardrc`), one group per Match:

```ini
[Match-1b9d6bcd-bbfd-4b2d-9b5d-ab8dfbbd4bed]
Replacement=Kind regards,\nSam
Trigger=:sig
```

Editing this file by hand is not supported. If you do, groups whose names do not
start with `Match-`, or that lack a `Trigger` or `Replacement`, are ignored, and
concurrent changes from the settings module and an editor are not merged: the
last one saved wins.

In the Flatpak the file is in the sandbox:
`~/.var/app/org.kde.plasma.keyboard/config/plasmakeyboardrc`. A settings module
installed on the host does not share it.
