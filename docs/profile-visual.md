# Profile display (client-side visual only)

Under **Skins > Category**, below the existing Skin category selector, set independent display options:

- **Display name**: custom name text, up to 39 UTF-8 bytes; no network/player-name write.
- **Rank display**: Rookie through Legendary, plus MP or BR designation.
- **Exact rank points**: numeric entry, 0-9,999,999, independent of rank tier.
- **Show #1 placement**: optional "#1" label, not tied to actual leaderboard placement.
- **Level display**: 1-500.

This feature draws a floating overlay using Dear ImGui's foreground draw list.
It does **not** alter actual CODM profile names, rank points, server-side placement,
matchmaking, level/XP, or the native game's ranking and leaderboard widgets.
Rank thresholds vary by season/mode, so changing the number does not
automatically determine the chosen rank tier.

Local JSON and INI configurations persist all values. INI stores display names
as hexadecimal UTF-8 bytes because the existing reader splits lines by their
last space; this safely preserves multi-word names without changing the parser.
Old configurations continue using the existing defaults when keys are absent.

No new IL2CPP hooks, game-memory writes, RVAs, thread creation, or changes to
existing hook logic were introduced. Range parsing, name encoding/decoding, and
rank/level selection are covered by tests/profile_visual_test.cpp.

Run `tests/run-profile-visual-tests.sh` for the host-side regression test.
An Android build and on-device visual inspection are still required.

The local Legendary emblem preview automatically upgrades at **10,000 displayed
rank points** (inclusive) when Legendary is selected. At 9,999 or fewer, it
shows a standard shield; at 10,000 or more, the overlay shows a stylized
gold-winged/red emblem and a 10K+ indicator. This vector approximation is not
the official game badge texture. It has no effect on CODM's built-in rank sprites.

The separate Top 5,000 status in CODM depends on actual leaderboard placement,
not a fixed point threshold. The manually controlled #1 text is independent
and does not change the emblem automatically.
