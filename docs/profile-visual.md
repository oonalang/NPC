# Profile display (visual only)

Two independent local overlay options are in Skins > PROFILE:
rank display (Rookie through Legendary, with MP/BR label) and level display (1-500).
The overlay uses Dear ImGui's foreground drawing list. It requires an authorized
features session and is visible only in the local renderer; it does not change
CODM's profile pages, multiplayer rank assets, XP, account data, game runtime
structures, matchmaking, or any network/server payload.

Preferences persist through both the existing INI and JSON configuration paths.
No new IL2CPP hooks, RVAs, memory writes, or threads are introduced.

The 1.6.59 dump includes multiple similarly named level and rank fields and
separate UILabel-based lobby components. A visual overlay was chosen to avoid
changing gameplay or networked state and to avoid introducing another potential
native-hook crash after the reported blueprint/knife transition issue.

Validation: tests/run-profile-visual-tests.sh tests selection labels and range
normalization. A physical-device render check remains necessary.
