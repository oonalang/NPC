# SHAI re-UI source import

This directory contains the **SHAI-UI-Update.zip** package and its four extracted files, originating from the separately rebranded JAYHAXX Android ImGui source.

These files are **not wired into NPC's existing native build**, because the source structures and symbols differ. Keeping the import isolated prevents overwriting NPC's current gameplay hooks, license system, and build files.

## Contents
- `SHAI-UI-Update.zip` — the original four-file update archive
- `src/main/jni/UI/ApplicationUI.h` — SHAI interface
- `src/main/jni/UI/StudioComponents.h` — UI widgets and layouts
- `src/main/jni/Preview/PreviewState.h` — preview state
- `src/main/jni/Android-preview.mk` — optional UI preview makefile

## Scope
Only the UI update is included. It does not implement ETHNIR protocol-v2 authentication, triggerbot, no crouch, no sprint-to-fire delay, or blueprint-tier migration. The original gameplay code and authentication remain as they were.

Host-side UI smoke testing was previously reported. Android NDK compilation and live in-game verification have not been performed.

Archive SHA-256: `9b6833e706dbb1016f88b0d3649dda7511cdcfa9f5cffd6fd2606eb451bdc497`.
