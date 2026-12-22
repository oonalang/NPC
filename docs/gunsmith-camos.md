# Local Gunsmith camos

Enable Equippable Camos in Skins > Blueprints or Skins > Category and reopen the game's Gunsmith camo page.
Select a supported camo card and press the game's Equip button. Unequip removes
that weapon's local choice. Existing named configs save the toggle and separate
choices for each base weapon, including automatic startup restoration.

The same toggle is also available in the Camo skin-library page.

The card state changes only its low display flags. Other native availability
flags remain intact. Actual inventory, progression and original camo item records
are unchanged. Equip and Unequip are handled locally while this feature is
active. Their native request callbacks are skipped. Disabling the feature
restores its appearance fields and native callbacks. Reopening the camo page
refreshes cached card labels. A stale locally enabled card is refreshed instead
of sending a native equip request after disabling.

The feature applies existing appearance configuration for the selected weapon.
Skin-style camos use that weapon's default skin presentation. Texture-style
camos use matching weapon skin CamoID fields. Other weapons are unchanged by
this module. Previous values are restored only if they still equal this
module's last values, preserving external updates. Local per-weapon choices
are reapplied when an older global preset changes.

Camos filtered out by the native catalog, unavailable resources and native
compatibility restrictions remain subject to the game's behavior. This patch
does not add assets or change account ownership, unlock progress, matchmaking,
licensing, purchase handlers or network packets. It does not patch the short
ownership getter. New callbacks target longer functions and require the
matching game library and exact instruction prefixes.

Host tests cover partial installation, disabled behavior, retained native
availability flags, source record isolation, local Equip and
Unequip without invoking native request callbacks, per-weapon effects,
restoration and preservation of external updates. Android ARM64 compilation
and instruction prefix checks use the available 1.6.59 library. Real Gunsmith
rendering, assets and actual device behavior remain unverified.
