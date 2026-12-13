# Items, effects and throwable appearance

**ESP > Extra > Item ESP** uses the supplied item names as a fallback and
native localized config names when available. Its distance limit is saved
with the rest of the profile. Dropped pickups use their current category and
config fields; weapon-only display also activates the ESP drawing gate.

**Anti Flashbang** now targets the local PlayerPawn callback. **No Smoke**
updates the active native smoke effect and restores its last observed scale
when disabled. It also suppresses the smoke screen tint. The older global
object-name activation filter has been removed. Both settings remain in the
existing **Memory > World** controls.

**Breathe Underwater** has a separate Protection control. It preserves the
native swimming update while preventing local oxygen drain underwater. This
changes oxygen mechanics; it is not a cosmetic option.

For throwable appearances, select **Skins > Category > Skin category >
Throwables**, then open **SKIN**. Open the game's throwable loadout so its current catalog loads,
enable **Throwable skins**, then select a skin for each throwable family.
The catalog comes from the current game configs, including newly loaded
rows, rather than the older donor's fixed list. A config row ID is distinct
from its appearance asset ID. Native names are loaded as needed.

Appearances apply when the native model reloads; re-equip or reopen a loadout
to reload cached models. A server-selected nondefault skin may use a separate
appearance path and still needs phone verification. Clearing selections or
disabling the feature restores the observed defaults. No inventory unlock
flags, equip packets or damage fields are modified.

The results Win Streak child now follows the native sibling-order and table
refresh sequence, placing it immediately **left of Play Again** for MP and
BR results, including when a real streak is absent. It is a native UI child.

The native modules use the supplied 1.6.59 dump and matching game build ID.
Host tests cover local-player filtering, effect restoration, sparse pickup
collections, text decoding, per-family appearance choices, config reloads and
results ordering. ARM64 compilation passes. Actual assets, pickup distance
units and layouts still require phone verification.
