# Profile display (client-side, in-game values)

Under **Skins > Category**, below the existing Skin category selector:

- **Display name**: custom name, up to 39 printable UTF-8 bytes.
- **Rank display**: Multiplayer or Battle Royale, plus exact rank points (0-9,999,999).
- **Level display**: 1-500.

The game's own profile screens now show these values. Nothing is drawn on top of
the game. The old `RANK DATA` corner panel and the menu preview card are removed.

## How it works

Only one game function is hooked: `LocalPlayerDataStore.get_PlayerCurrentLevel`
(RVA `0x5BA2CD0`, about 392 bytes). The hook receives the game's own
`LocalPlayerDataStore` instance and passes it to the original function.

The other values are not hooked. The rank points, rank level and name getters
are 8 bytes long each (load field, return), so a 16-byte hook patch would
overwrite the setter that follows each getter and crash the game. Instead, the
level hook writes the backing fields those tiny getters read:

| Field in `LocalPlayerDataStore` | Offset | Written value |
| --- | --- | --- |
| `m_LadderScore` | `0x270` | MP rank points |
| `m_LadderRank` | `0x26C` | MP rank level |
| `m_BrLadderScore` | `0x280` | BR rank points |
| `m_BRLadderRank` | `0x27C` | BR rank level |
| `m_PlayerNickName` | `0x68` | shown name |

Only the mode you pick is written (MP fields for MP, BR fields for BR). The
other mode keeps the real values. The level itself is returned by the hook, so
it only shows while the level toggle is on.

The rank level is not hard-coded. The hook asks the game's own config table
`LadderScoreAwardConfig.GetLadderRankInfoByLadderScore(score, 0)` (RVA
`0x8149224`) or `BRLadderScoreAwardConfig.GetLadderRankInfoByLadderScore(score,
seasonNo)` (RVA `0xA2FB474`) and reads the `Level` field (`0x28` for MP, `0x24`
for BR). So the tier name and emblem come from the game's current season table
for the points you type. 9,999 points gives the standard Legendary emblem and
10,000 or more gives the upgraded one, exactly as the game does it.

The display name is built as a real managed `System.String` with
`System.String.InternalAllocateStr` (RVA `0x51B8078`), the same allocator the CP
display uses, then stored in `m_PlayerNickName`. It is rebuilt only when the
name text changes.

Before the hook is installed, the library build ID is checked
(`NativeProfileDetail::ValidateGameModule`) and every RVA must fall inside a
readable and executable segment. A different build reports "This game build is
not supported" and stays untouched.

## Limits

- Server-side rank, points, level and name are not changed. Other players do not
  see the fake values.
- Turning a toggle off does not restore the old field values. The last fake
  points, rank level and name stay in the fields until the game loads fresh
  data into them (for example after a match or a reconnect). The level returns
  to the real value as soon as its toggle is off.
- The field writes only happen while the game reads the player level (profile
  screens, lobby). Background or server messages that update the fields can
  overwrite the fake values. The next level read reapplies them.
- The menu's tier picker was removed. The game derives the tier from the points,
  so there is no second source of truth.
- The `#1` leaderboard placement is not implemented. It needs its own hook and
  was left out.
- The profile screen is refreshed by the game. A change can appear on the next
  profile refresh, not always on the same frame.
- 16-byte instruction fingerprints are not verified for the level hook because
  the game library is not in this repository. The build ID and segment checks
  are.

## CP display (unchanged)

`GameBase.LocalPlayerDataStore.get_DiamondNumFormat()` (RVA `0x5BA329C`) and
`get_PlayerCurrentDiamondFormated()` (RVA `0x5BA3824`) still replace only
formatted CP text. Values 0 to 18,446,744,073,709,551,615 can be shown. Clearing
the field restores the native text. The profile hooks do not touch these.

Risk assessment: the level hook, field writes and name build are **MEDIUM**
because they run in the game process on the game's own strings. The CP
formatter is **MEDIUM** for the same reasons. The name falls back to the real
name, and the rank level falls back to the real field, when a value cannot be
built.
