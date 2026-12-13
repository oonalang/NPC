# Profile display

In **Skins > Category**, enable **MP rank**, **BR rank**, or both.
Enter separate **MP points** and **BR points** (0–9,999,999 each).
Older profiles keep their points in the previously selected mode.
Both modes stay active independently. The pre-match MP card is confirmed working
on the test phone. The manual lobby overlay and its position controls are removed.
The room nameplate now renders the selected level and name as well as rank.
Nameplate effects use the game's own FX setup and a local 10,000-point eligibility
check during the local player's render.

**Win streak** uses the game's results widget. Enable it and enter a count from
1 to 9,999,999 before opening results. It starts at 1. Native MP and BR result
controllers create their normal child view even when the real streak is zero.
The icon, information panel and effect refreshes use the selected count during
their render and restore the controller's original count afterward. The setting
applies when the native results UI opens or refreshes. No screen-space counter
is drawn. Account streaks, bonus score, XP and rewards keep their original data.
Forced zero-streak children use the native sibling order and table reflow so
the widget appears immediately left of **Play Again** in MP and BR results.

Names support 39 printable UTF-8 bytes and levels support 1–500. These settings
target the room nameplate and the own leaderboard record. They save alongside
the independent MP/BR point values in JSON and INI profiles.

Drag the keyboard or number pad by its header. The position is bounded by
the screen and resets when a new input session begins.
Menu effects default to off and can be enabled from Settings.
The profile page keeps only the client-side visual notice and controls.

The leaderboard uses a separate managed presentation list. It inserts the local
player among adjacent loaded scores, keeps equal scores ahead, and renumbers
the following displayed rows. It retains player IDs and avatar data. The server
protocol stays intact. Gaps or missing score brackets retain the native list.
Its backing array uses the native allocator with the existing array class,
including when the source list is full. Managed reference writes use the
native GC barrier. The shared generic `List.Add` method is not called.
Native appearance, list integration and zero-streak widget layout still
need phone verification for this update.

## Why the old display stayed at Master II / 5,087

The previous implementation wrote only `LocalPlayerDataStore` while the game
read player level. Ranked also reads **SPVPLadderDataStore** and
**BRLadderDataStore**, which still contained the native score/rank. It cached a
failed config lookup indefinitely and reused successful results across seasons.
Installing the level hook was incorrectly reported as an active rank display.

`System/Hooks/ProfileRank.cpp` now runs a scoped projection during native rank
UI refreshes. It obtains the current season from the relevant ladder store,
asks the game's config table for the rank corresponding to the entered points,
and supplies the score/rank pair together. A failed lookup leaves both native
and is retried on the next refresh. No failed or cross-season result is cached.

The matching local-profile pair is projected for the same UI call. Original
pairs are restored immediately afterwards, including when the UI nests another
rank refresh. If another update replaces a pair during that call, its new value
is preserved. The published request is a single atomic snapshot with a revision,
so edits, mode changes and off/on cycles cannot acknowledge an older render.
The lobby explicitly obtains its live manager and stores before invoking the
native refresh. Cached or inlined reads do not have to enter an accessor hook.
Only live callback arguments and native accessor results are dereferenced;
refresh stamps keep addresses only for comparison.

The existing lobby refresh and Ranked refresh timer repaint a changed setting
on the game UI thread. Disabling the option or losing feature access repaints
the native rank. Render-thread publication only updates the request; it does
not call game UI or edit a managed object.

## Matching glow and animation

Rank FX are initialized separately from the points and badge. Updating only a
badge can leave a glow or animation associated with the previous rank. The
rank fix also covers the lobby's `InitLadderFx`, the Ranked controller's
`InitLadderFX`, its MP/BR icon setters, and its initial `InitView` call.

The icon setters receive the same real season config as the projected rank,
including `AnimatorName` and `Icon_Effect_Name`. The native FX initializer is
called when that request or its animation/effect asset references change.
Calls already made by the game are tracked so the patch does not issue a
duplicate rebuild. Native badge refreshes called from FX initialization are
protected against an extra recursive FX rebuild.

Nested badge/FX callbacks share one request even if the user edits points
during a refresh. `InitView` computes the game's own entrance-animation
parameters under that request; the patch does not guess level/sublevel
arguments or replay the entrance animation on each timer tick. The native
initializer handles effect objects; the patch does not destroy UI roots,
recolor a particle system, or invent rank-specific colors.

Disabling the override restores native FX even if only an FX callback had
applied it. MP/BR selection and DMZ isolation also apply to effects. Actual
purple/Legendary glow colors, asset loading and animation timing need device
verification; the dump contains declarations, not method bodies or assets.

## Verified dump mappings

Source: [Dump 1.6.59.cs](https://huggingface.co/datasets/jeudhehs/dump/blob/main/Dump%201.6.59.cs)
provided for this fix. SHA-256:
`f370b52ac099770074b888a745e0d255407c6ea6d5314f10561a10e2927954b6`.

| Hooked method | RVA |
| --- | --- |
| `DataStoreManager.get_LocalPlayerDataStore` | `0x6F94FF4` |
| `DataStoreManager.get_SPVPLadderDataStore` | `0x6F99990` |
| `DataStoreManager.get_BRLadderDataStore` | `0x6F96A7C` |
| `RoomLadderEntrance.RefreshRankStatistic_MP` | `0x72601DC` |
| `RoomLadderEntrance.RefreshRankStatistic_BR` | `0x7260B0C` |
| `RankDetailWindowControllerNew.SetSpvpPlayerRankInfo` | `0x62FCAD8` |
| `RankDetailWindowControllerNew.SetBrPlayerRankInfo` | `0x62FE4A4` |
| `RoomBaseController.RefreshRoom` | `0x67E60C4` |
| `RankDetailWindowControllerNew.RefreshTimer` | `0x62EE6D4` |
| `RoomLadderEntrance.InitLadderFx` | `0x72614B8` |
| `RankDetailWindowControllerNew.InitLadderFX` | `0x6303330` |
| `RankDetailWindowControllerNew.SetSpvpRankIcon` | `0x63029BC` |
| `RankDetailWindowControllerNew.SetBrRankIcon` | `0x63048A8` |
| `RankDetailWindowControllerNew.InitView` | `0x62F9344` |
| `RankDetailWindowControllerNew.SetBestRewards` | `0x62F36C0` |
| `RoomLadderEntrance.SetLadderEntrance` | `0x7260130` |
| `RankRoomRankListDetailView.SetMyRankInfo` | `0xB8E36C8` |
| `RankRoomRankListDetailController.ShowRankDataList` | `0xABD8E44` |
| `RoomLadderArcadeEntrance.RefreshMpRankView` / `RefreshBrRankView` | `0x829F2A8` / `0x829ED58` |
| `RoomMemberNameItem.SetContent` / `Update` | `0x5F63AD0` / `0x5F678D0` |
| `RoomMemberNameItem.SetName` | `0x5F63818` |
| Native nameplate `IsShowFX` | `0xAA06B48` |
| MP results streak display / child factory | `0xB864750` / `0xB86632C` |
| BR results streak display / child factory | `0xB875CAC` / `0xB876A1C` |
| Streak all / icon / information / FX refresh | `0xB5A53A0` / `0xB5A5470` / `0xB5A5534` / `0xB5A577C` |

| Called method | RVA |
| --- | --- |
| Ranked controller `get_SpvpLadderDS` / `get_BrLadderDS` | `0x62EC7D4` / `0x62EC85C` |
| MP / BR `get_SeasonNo` | `0x7CB4E78` / `0x97DF3EC` |
| MP / BR `GetLadderRankInfoByLadderScore` | `0x8149224` / `0xA2FB474` |
| Room view `GetLadderEntrance` | `0x67FE310` |
| `RankManager.get_Instance` | `0xAB8C560` |
| `RankModel.GetTabCsv` | `0xABA93B8` |
| `RankUtil.GetCurRankId` | `0xB8E7810` |
| Native SZArray allocator / reference write barrier | `0x341A19C` / `0x33F0164` |

| Rank/score fields | Offsets |
| --- | --- |
| `SPVPLadderDataStore.m_LadderRank` / `m_LadderScore` | `0x38` / `0x3C` |
| `BRLadderDataStore.m_LadderRank` / `m_LadderScore` | `0x18` / `0x1C` |
| Local profile MP rank / score | `0x26C` / `0x270` |
| Local profile BR rank / score | `0x27C` / `0x280` |
| MP / BR config `Level` | `0x28` / `0x24` |
| MP and BR config `AnimatorName` / `Icon_Effect_Name` | `0x40` / `0x50` |

`ERankDetailType` and `GameUI.Room.ELadderType` both define MP=1, BR=2, DMZ=3.
No eight-byte rank getters/setters are hooked. The global player-level hook is
removed. The module's existing build-ID and executable-segment
checks cover every hooked/called RVA. The downloaded binary verifies the rank lookup ABI and the singleton metadata
references described below. Actual rendering still requires device verification.

## Correction after the first device test

The first device screenshots showed a Legendary icon with Rookie I and
10,000/200, while the lobby retained Master II and 5,087. The initial host
fixture modeled the wrong static-function ABI and therefore missed this defect.

The supplied dataset also contains
[libunity.so](https://huggingface.co/datasets/jeudhehs/dump/blob/main/libunity.so).
Its build ID is `056d6390cc712865` and SHA-256 is
`4e2e723da70deefb2cb986375645ae2fcab47343472cb7fdfcb49077b4919111`.
Both MP and BR lookup functions read score from w1 and season from w2.
They retain an unused first argument. Calls now pass
`(0, points, season, nullptr)`. The earlier three-argument call passed the
season as score and zero as season, producing an unrelated configuration.

The lobby now resolves the live DataStoreManager before its badge/FX calls,
then prepares both ladder and local profile stores. This covers native reads
that use cached fields directly. It reproduces the metadata initialization and
generic singleton invocation from `get_SpvpLadderDS`, using metadata usage
slot `0xECE23D8`, MethodInfo slot `0xEA26340`, initializer `0x337C0F0`
and singleton getter `0xD616708`. It retains no manager pointer across calls.

Run `python3 tests/verify-profile-rank-binary.py /path/to/libunity.so` to
verify those ABI instructions and metadata references. The sanitizer fixture
also covers lobby reads that bypass datastore accessor hooks. Parts of the
downloaded file do not contain readable native instructions at their dump
RVAs. The complete lobby method body and runtime asset behavior remain
unverified. These changes require a fresh phone test before claiming the
visual mismatch is resolved.

## Reward milestone strip

The next phone test confirmed the Ranked badge, name and gold glow. It also
showed that the reward strip still reflected Master II. The reward wrapper
addresses that separate history data. Later lobby and own-row coverage is
described below. Each new display path still requires phone verification.

The native `SetBestRewards` method builds a separate
`List<RankRewardProgressData>`. Both MP and BR
`GetAllBestRewardsConfig` implementations calculate visual `IsGot` values by
comparing each config's level with the season's historical highest level.
Those comparisons, the display builder and its call to
`RankRewardProgressView.SetScrollPlayData` are verified in the downloaded
binary. Current rank/score alone do not supply that history.

The new wrapper prepares the current rank and temporarily supplies the higher
of real historical progress and the displayed rank/points while the native
reward list is built. MP history fields are `0xA0/0xA4`; BR fields are
`0x2C/0x30`. It immediately restores both history fields. A native update
during the call is preserved. It changes the visual list without touching
inventory, claim handlers or stored account reward entitlement.

History preview applies only when the controller season matches its live
ladder store and season state is not `2`, which selects previous-season
rewards. Disabling the override, losing access or leaving the active season
rebuilds an existing preview from native history. A higher real seasonal best
is retained when the displayed current points are lower.

The Ranked refresh/timer rebuilds a changed list once. Native calls already
made during badge/view initialization are recorded to avoid an extra rebuild.
The strip is tested separately from FX. The child view's progress and item
rendering methods are unreadable in the supplied file, so phone verification
is still required for slider placement and checkmark rendering.

## Lobby card and own leaderboard row

The alternate pre-match room card is a `RoomLadderArcadeEntrance`. Its MP/BR
refresh functions now run under the same scoped rank projection, including
its cached ladder and local-profile stores. The room refresh also obtains this
entrance separately, so a missing legacy entrance does not skip the new card.

The room nameplate uses `GroupRoomPlayerInfo` independently of the ladder
stores. Its native `SetContent` receives the projected rank and score for the
local player's selected mode. Other player IDs, level data, and DMZ retain their
native input. Temporary fields are restored after that renderer returns.
The item's own `Update` can repaint after a points edit, disable or access loss.
It obtains the current record and event handler from the live item and rejects
a changed owner, identity or layout before replaying a saved call.

New room hooks retry independently of core readiness, so a delayed room hook
keeps existing Ranked rendering available during installation. Some alternate
entrance bodies are unreadable in the downloaded binary. Current evidence
verifies the caller and nameplate input fields, and host tests cover cached
reads and restoration. Native artwork, visibility and animation need a phone
check.

The lobby now also wraps `RoomLadderEntrance.SetLadderEntrance`, preparing the
selected mode before the original receives its type, callback and metadata.
Verified MP and BR callers obtain the entrance using
`RoomBaseView.GetLadderEntrance`, then call this outer setter with type 1 or 2.
This covers cached reads and managed delegate paths that may bypass the private
rank-statistic hooks. The existing room refresh now uses that native accessor
instead of reading the cached entrance field directly.

The leaderboard's own summary uses
`RankRoomRankListDetailView.SetMyRankInfo`. It reads a `RankPlayerInfo`
protocol record separately from the ladder stores. The wrapper supplies the
selected ladder level and `uint64 rank_value` only while the original own-row
renderer runs, then restores the record. With adjacent loaded scores around
the entered points, it also previews the insertion position in the bottom own
summary. Equal scores stay ahead of the insertion. A score above the first
entry can use its position only on the first page. Gaps, missing pages and
scores below the loaded range retain the native position.

The same bracketing entry supplies the mode-specific visual effect expiry.
The native row renderer uses that expiry to select its seasonal badge style.
Points alone do not enable a special seasonal effect. MP and BR expiries are
handled separately. The source record and protocol list remain intact. The scrolling widget gets
a managed list containing copies of the original rows and the inserted own row.
The normal UI refresh restores the original ordering on disable.
The calculated numbered position suppresses the original percentage for that
render. Player identity and unrelated fields keep their native values.
Changes to loaded placement or effect eligibility invalidate the row preview.

Exact rank IDs select the supported tier categories.

| Mode | Rank IDs |
| --- | --- |
| MP | 2, 10002, 20002 |
| BR | 1, 10001, 20001 |

Other categories, including DMZ, retain their native rendering. Projection
also requires the row's player ID to match the live local profile and the
category to match `GetCurRankId`. A zero record rank ID can use the selected
protocol's category only inside a scoped call with the matching own view and
record. The record's rank ID itself stays unchanged.
The native initial `ShowRankDataList` call establishes this scoped context
around its original implementation, so zero-ID records also work when the
parent timer is paused. Generic row renderers use the managed presentation
records prepared for that list.

The existing Ranked timer obtains its live child leaderboard controller,
model, protocol and view. It reproduces the native own-row input lookup and
repaints only when the request, native record, identity or tab changes.
Disabling the option, losing access or changing account identity restores the
native row on that callback. All object references come from live managed
owners during the callback. Stamps retain addresses for comparison only.
A nested callback cannot trigger an automatic recursive own-row repaint.

The binary checks verify the lobby call arguments and the native own-row
source/forwarding chain. The lobby setter and several artwork helpers are
unreadable in the downloaded file. Lobby repaint frequency, coverage of
managed hotfix paths, badge artwork and row FX need phone verification.
If an underlying timer is paused while a pane is open, reopening that pane
allows its normal native setup call to consume the current request.

## Name, level and CP

Name and level now use the room nameplate's native render path. Level temporarily
projects the local room record's `exp_lvl` field. The native `SetName` wrapper
receives a newly allocated managed string only for the local item. The UTF-8
decoder handles ASCII, multibyte characters and surrogate pairs correctly.
The room's original name bytes and level remain intact after rendering.
The old global player-level getter hook and persistent nickname write are removed.
Own leaderboard copies carry the shown `exp_level` and managed UTF-8 nickname.
Disabling the controls repaints the native values on the next UI callback.

CP keeps its existing formatted-text hooks at `0x5BA329C` and `0x5BA3824`.
Clearing the CP field restores native formatting. Wallet amounts are unchanged.

## Validation

- `tests/run-profile-rank-tests.sh`: sanitizer-backed hook integration fixture
  covering distinct MP/BR stores, current-season lookup, delayed config data,
  9,999/10,000/10,001/23,000 points, paired score/rank, native callback arguments,
  live refresh, disable, access loss, nested rendering, concurrent publication,
  server updates, read-only fallback, build rejection and partial hook retry;
  native FX callbacks and animation config forwarding, stale-config fallback,
  separate FX initialization/disable, live asset changes, re-entry, coherent
  mid-render edits, and no timer-driven entrance replay; reward milestone
  history, full field restoration, history updates during rendering, native
  seasonal-best retention, active-season selection, edit/disable/access-loss
  refresh, season transitions, and prevention of duplicate list rebuilds;
  outer lobby setup, callback forwarding, native entrance access, exact own-row
  category and identity guards, 64-bit score width, full protocol restoration,
  zero-ID context, stale responses, native source updates, account transitions,
  live own-row refresh, initial zero-ID rendering with the parent timer paused,
  nested context restoration, and recursion prevention; ASCII/Unicode room
  names, independent level/name controls and native restoration; managed list
  insertion, player identities, full backing arrays and allocation fallback;
  independent streak-only installation; native results streak
  creation at zero real wins with shown count 1, existing-child reuse,
  information/FX refreshes and unchanged native streak/bonus fields.
- `tests/run-profile-visual-tests.sh`: existing input and configuration helpers.
- `tests/run-currency-display-tests.sh`: existing CP formatting regression suite.
- `tests/run-lite-ui-tests.sh`: existing menu layout and interaction suite.

The host fixture records what the native refresh callbacks consume; it cannot
prove that a phone displays the correct sprite. Device acceptance: set MP to
10,000, check both the lobby and Ranked screen, try 9,999 and 10,001, switch to
BR, then disable the option and check native values return. Check a screen
already open while changing points, and reopen it if its native timer is paused.
Verify the looping glow and entrance animation match the native badge in each
mode, including 9,999 -> 10,000 -> 10,001 and turning the override off. Check
that staying on the screen does not repeatedly restart its entrance animation.
For the reward strip, enable MP 10,000 on the current season and check that
the native milestones/checkmarks and slider match the shown seasonal progress.
Repeat with BR and after editing points while the view is open. Disable the
option and confirm that native milestone progress returns. Open a previous
season and DMZ, and confirm that no preview history is applied there.


For lobby and leaderboard acceptance, set MP points, return to its lobby and
open the tier leaderboard. Check that the own summary badge/name/score agree
with the displayed rank. Load adjacent entries around the edited score and
check the calculated position and seasonal style in the bottom summary.
Check the inserted row, ties, avatar identities, a missing page and restoration
of the original scrolling order on disable. With no
valid score bracket, the summary retains its original position and expiry.
Repeat with BR, edit points while the views are open, and disable the override.
Check server/friends tabs and an unrelated leaderboard category. Reopen a view
if its underlying timer is paused. Confirm that the original own summary and
lobby values return after disabling.
