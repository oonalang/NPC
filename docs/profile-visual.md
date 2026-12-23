# Profile display

The Skins category page provides independent MP and BR points, a custom name,
a displayed level and a win streak starting at 1. These controls affect local
presentation. Account updates, matchmaking requests and authentication are
outside this feature.

## Own leaderboard row

The leaderboard uses a separate player record from the lobby. The profile
renderer identifies the local player by UID and creates a copy for the view.
It applies the selected mode's score and rank to that copy, together with the
custom name and level. Other players retain their native profile values.

While an account is not on the leaderboard the server sends no record and the
game passes a blank one. The renderer completes a copy of it from the account
(ID, name, level and avatar) before applying the selected values.

The renderer resolves the rank using the active season's configuration. It
follows the open leaderboard and refreshes after a setting changes, and restores
the native view when its toggle is disabled. Ordinary ASCII names and valid
UTF-8 names are supported.

Local placement uses the leaderboard records already loaded by the game. A
sorted copy of the displayed list can include the own-player record when the
loaded scores establish its position; more points than No. 1 means first place.
Placement is updated as more pages load. If the loaded pages cannot establish a
position, the renderer keeps the native placement. It cannot calculate a
global position from a partial page or add an account to the server leaderboard.

The own-row path reads the native rank stores without changing them. The
protocol record and loaded source list remain unchanged while its view setter
runs. Allocation or lookup failure falls back to the native row.

The game's own row-drawing method is encrypted in the shipped library, so the
renderer checks the drawn labels and redraws the score, badges, name, level or
copied avatar only where they still show the account.

## Copy No. 1

This switch shows the first player of the last opened Server leaderboard as the
local player: name, avatar, level, rank and points in the own row, and name,
level and points in the lobby. MP and BR points are kept separately and are
loaded by opening each leaderboard once per game start. While it is on it takes
precedence over the custom name, level and points. The Friends tab is ignored.
The setting is stored as TopRankEnabled in both config formats.

## Other profile views

The lobby and rank detail views retain the existing native UI refresh approach.
They temporarily substitute rank fields during synchronous rendering and restore
them afterward. This is a local process change. It is not a proof of isolation
from concurrent readers elsewhere in the process. The implementation adds no
network requests, outbound packet edits or server handlers.

Name and level replacements use the local member and own-row view arguments.
The old permanent writes to LocalPlayerDataStore from its level getter have
been removed. Disabling a feature triggers a native view refresh.

Win streak uses the native results widget and places a created widget before
Play Again. Its displayed count starts at 1. The actual match history remains
unchanged.

## Source update

The source patch targets shai-ultima-menu at 276c8e6. The offline update bundle
also contains a patch for the newer split MP/BR sources at 5738104. The updater
tries each patch against local copies before installing anything. It preserves
surrounding custom code and creates a backup of changed files.

Main.cpp has only the profile publication arguments updated and a win streak
publication added. Its memory patch blocks and other custom code are preserved.
The update bundle does not include replacement Main.cpp content.

Extract the bundle and run the included apply-profile-update.py with --project
pointing to the AIDE project and --bundle pointing to the extracted folder.
It requires Python 3 and Git. It works outside a Git repository. --check performs
a dry run. Rebuild the native library after applying the sources.

## Validation

Host fixtures cover own-UID filtering, MP/BR separation, current-season lookup,
ASCII and UTF-8 names, live changes, toggle-off behavior, cloned row/list data,
source immutability during the own-row callback, blank records for unlisted
accounts, copying No. 1 and failure fallback.

These tests use simulated managed objects and native callbacks. Android ARM64
syntax checks establish compilation of the changed native modules. Rendering,
asset availability and compatibility with the installed game still require
device verification. An unsupported library build is rejected by the existing
build validation.
