# SHAI / SHAICOM artwork and type

The manga eye illustration was generated specifically for this interface with OpenAI image generation. The source is `manga-eye.png`. `manga-eye-banner.png` is a 640 × 213, 64-color production strip prepared by `tools/embed-comic-eye.py`. Its generated `Lite/ComicEyeData.inc` bytes load into the existing ImGui font atlas during initialization.

SHAI and SHAICOM branding is drawn as native text. Bangers supplies comic headings and Inter Medium supplies control text. Both fonts use the SIL Open Font License included alongside their full source files. `Assets/lite-body.ttf` and `Assets/lite-title.otf` are Latin-1 subsets of those fonts. The title filename preserves the existing assembly resource path and contains a TrueType-flavored OpenType font accepted by ImGui.

Recreate the eye include with `python3 tools/embed-comic-eye.py`. This preparation step requires Pillow. The application loads all artwork and fonts from its embedded resources.
