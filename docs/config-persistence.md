# Named configurations

Settings > Configs lists saved names and allows a new name to be entered.
Save / overwrite writes to the selected name using an atomic file replacement.
Load restores it immediately. Autoload selected config and Use startup selection
store the startup choice separately. Autoload runs once after feature setup.

Files are saved in the current app's private files/configs directory. Loading
also supports the former Garena external directory as a migration fallback.
Startup preferences use the reserved _startup file and never enable autoload
until the user explicitly saves that choice.

The snapshot covers 105 scalar Config fields, the existing profile and crosshair
fields, trigger settings, throwable choices, cosmetic checkbox selections,
weapon appearances applied through the existing skin function, target character
name and the existing seven camo choices. Process pointers and live game objects
are never serialized. Cosmetic replay waits for catalogs to become available.
It reuses the same appearance handlers as manual selection.

Camo ownership and purchase checks are unchanged. This adds persistence for
existing local camo choices. No new camo ownership unlock is implemented.

Validation includes an Android ARM64 syntax check and a sanitizer-enabled host
round trip for all 105 scalar fields, invalid input, config names, atomic
replacement and startup preferences. In-game cosmetic restoration and startup
behavior still need device verification.
