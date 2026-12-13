# Profile display (client-side visual only)

Under **Skins > Category**, below the existing Skin category selector, set independent display options:

- **Display name**: custom name text, up to 39 UTF-8 bytes; no network/player-name write.
- **Rank display**: Rookie through Legendary, plus MP or BR designation.
- **Exact rank points**: numeric entry, 0-9,999,999, independent of rank tier.
- **Simulate #1 placement**: optional "#1" label, not tied to actual leaderboard placement.
- **Level display**: 1-500.

The same panel draws a **profile preview** card that mirrors a player-profile
layout: avatar with a level chip, display name, rank emblem, rank name, mode,
ranked points, a points bar and a `PREVIEW` tag. It stays inside the menu panel
and never covers the game view. There is no floating screen overlay; the old
`RANK DATA` corner panel was removed.

The preview does **not** alter actual CODM profile names, rank points, server-side
placement, matchmaking, level/XP, or the native game's ranking and leaderboard
widgets. Rank thresholds vary by season/mode, so changing the number does not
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
shows a standard shield; at 10,000 or more, the preview shows a stylized
gold-winged/red emblem and a 10K+ marker. This vector approximation is not
the official game badge texture. It has no effect on CODM's built-in rank sprites.
Lower tiers use their own rim color with a chevron count that rises with the tier.
The emblem choice follows the points field on every frame, so 9,999, 10,000,
10,001 and 23,000 points all resolve without extra input.

The separate Top 5,000 status in CODM depends on actual leaderboard placement,
not a fixed point threshold. The manually controlled #1 text is independent
and does not change the emblem automatically.

## CODM-inspired display and CP text override

The ranked preview uses a dark slate card with gold accents inside the
`Skins > Category` panel. It keeps custom name, MP/BR, rank tier, exact rank
XP, manually chosen #1 label, level and the 10,000-point Legendary emblem
threshold. The icon is still a simplified vector badge, not the game's original
sprite or an exact 1:1 reconstruction of all profile screens.

The same `Skins > Category` panel also provides a Cod Points number field
ported from `SHAIII/OPTIMIZED`'s client-only CP display implementation.
It starts empty/off after every process restart and is not saved to INI/JSON;
clearing the field restores native CP formatting. Values 0 through
18,446,744,073,709,551,615 can be displayed. Invalid and overflowing
values never enable the override. A CP change appears when the game's UI
next requests formatted currency text; it is not guaranteed on every screen.

The CP hooks replace only formatted text produced by
`GameBase.LocalPlayerDataStore.get_DiamondNumFormat()` (RVA `0x5BA329C`)
and `get_PlayerCurrentDiamondFormated()` (RVA `0x5BA3824`).
They use validated native `System.String.InternalAllocateStr`
(`0x51B8078`; allocator branch target `0x34197C0`) on the game
thread. Their original-call, access, build ID and native instruction
fingerprint checks come from the `SHAIII/OPTIMIZED` implementation,
which uses the same recorded 1.6.59 library build ID as this repository.
The profile features do not alter wallet amounts, purchases, matchmaking
or server data.

Preview names are filtered to printable UTF-8 and truncated on a character
boundary, so the buffer is always terminated and malformed text is dropped.
The preview draws in the menu draw list, so it costs one card per frame and
makes no heap allocations. Its scale follows the panel width (0.85x to 1.15x),
so it fits narrow and wide menu sizes.

Risk assessment: local rank ImDrawList art **LOW**; CP formatter **MEDIUM**
because hook installation and managed string allocation depend on native ABI,
method fingerprints and timing. An unrecognized build falls back to native
text. The imported CP regression test is
`tests/run-currency-display-tests.sh`. Full NDK compilation and
device validation are still required.
