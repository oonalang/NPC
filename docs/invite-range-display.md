# Local invite range display

The existing **Skins > Category > MP rank** setting also controls the local
rank range on your own MP invitation cards. The selected MP points resolve to
a rank in the current login season. The preview then reads that rank's native
standard teammate-range configuration and uses the game's own localized rank
names, subdivisions and icons for the minimum and maximum labels.

The requested standard examples covered by the test fixtures are:

| Visual rank | Displayed range |
| --- | --- |
| Legendary | Grand Master I–Legendary |
| Grand Master | Master I–Legendary |
| Master | Pro I–Grand Master V |
| Pro | Elite I–Master V |
| Elite | Veteran I–Pro V |
| Veteran | Rookie I–Elite V |
| Rookie | Rookie I–Veteran V |

The actual loaded season configuration supplies the bounds; these names and
point thresholds are not hardcoded into the renderer. Missing configuration
or a different card layout retains the native display. Native score-specific
or team-specific restrictions are not rewritten by this standard-range preview.

Classic invitation cards, their quick-team wrapper and the filtered quick-team
cells have separate UI callbacks. The preview checks the sender's player ID,
the existing MP range icons, live label components and the current visual-rank
request before applying. Other players' cards, unrestricted invites and BR-only
cards keep their native presentation.

The change applies when the game configures or refreshes a card. Reopen chat
after changing the points or disabling MP rank so its cards can refresh. The
existing collector thread retries hook installation; no extra per-frame game
scanning or cached invitation object pointers are added.

Only label text and sprite-name setters receive visual replacements. Input
messages, sender records, room restrictions and rank stores keep their native
contents. The code does not hook invitation sending, joining, matchmaking or
eligibility checks. Other devices continue receiving the actual invitation.

Host tests cover all seven tiers and point boundaries, all three rendering
paths, ownership, incoming-message byte preservation, disabled/access states,
missing configuration, changed requests and hook retries. ELF checks verify
the callback ABIs, native setters and range/singleton field references in the
matching 1.6.59 library. Assets, real season-table values and rendering still
require phone verification. `Main.cpp` is unchanged by this feature.
