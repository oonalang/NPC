# Profile display (client-side, in-game values)

Under **Skins > Category**, below the existing Skin category selector:

- **Display name**: custom name, up to 39 printable UTF-8 bytes.
- **Rank display**: Multiplayer or Battle Royale, plus exact rank points (0-9,999,999).
- **Level display**: 1-500.

The game's own profile screens now show these values. Nothing is drawn on top of
the game. The old `RANK DATA` corner panel and the menu preview card are removed.

## How it works

The hooks are the same style as the CP display: patch a game getter and return
the configured value. All addresses come from `Dump 1.6.59.cs`.

| Game function | RVA | Returns |
| --- | --- | --- |
| `LocalPlayerDataStore.get_PlayerCurrentLevel` | `0x5BA2CD0` | shown level |
| `LocalPlayerDataStore.get_PlayerCurrentNickName` | `0x5BA40A8` | shown name |
| `LocalPlayerDataStore.get_LadderScore` | `0x5BA5FFC` | MP rank points |
| `LocalPlayerDataStore.get_BrLadderScore` | `0x5BA603C` | BR rank points |
| `LocalPlayerDataStore.get_LadderRank` | `0x5BA5FEC` | MP rank level |
| `LocalPlayerDataStore.get_BRLadderRank` | `0x5BA602C` | BR rank level |

The rank level is not hard-coded. The hook asks the game's own config table
`LadderScoreAwardConfig.GetLadderRankInfoByLadderScore(score, 0)` (RVA `0x8149224`)
or `BRLadderScoreAwardConfig...` (RVA `0xA2FB584`) and reads the `Level` field
(`0x28` for MP, `0x24` for BR). So the tier name and emblem come from the game's
current season table for the points you type. 9,999 points gives the standard
Legendary emblem and 10,000 or more gives the upgraded one, exactly as the game
does it.

The display name is built as a real managed `System.String` with
`System.String.InternalAllocateStr` (RVA `0x51B8078`), the same allocator the CP
display uses.

Before any hook is installed, the library build ID is checked
(`NativeProfileDetail::ValidateGameModule`) and every RVA must fall inside a
readable and executable segment. A different build reports "This game build is not
supported" and stays untouched.

## Limits

- Server-side rank, points, level and name are not changed. Other players do not
  see the fake values.
- The menu's tier picker was removed. The game derives the tier from the points,
  so there is no second source of truth.
- The `#1` leaderboard placement is not implemented. It needs its own hook and
  was left out.
- The profile screen is refreshed by the game. A change can appear on the next
  profile refresh, not always on the same frame.
- 16-byte instruction fingerprints are not verified for the new hooks because the
  game library is not in this repository. The build ID and segment checks are.

## CP display (unchanged)

`GameBase.LocalPlayerDataStore.get_DiamondNumFormat()` (RVA `0x5BA329C`) and
`get_PlayerCurrentDiamondFormated()` (RVA `0x5BA3824`) still replace only
formatted CP text. Values 0 to 18,446,744,073,709,551,615 can be shown. Clearing
the field restores the native text. The profile hooks do not touch these.

Risk assessment: rank/level/name getters **MEDIUM** because the return ABI and the
config lookup run in the game process; CP formatter **MEDIUM** for the same
reasons. Every hook falls back to the original call when it cannot build a value.
