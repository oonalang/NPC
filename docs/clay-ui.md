# Compact NPC UI

The runtime menu follows the supplied dark-panel reference: a narrow icon rail,
small lavender navigation tabs, charcoal cards, square checkboxes, thin sliders
and restrained borders. The user-supplied `velocity-cs2.zip` provides the design
reference. `System/UI/CompactShell.h` is shared by the Android menu
and the native capture tool. The initial window is at most 880 × 560 pixels and
fits inside the viewport. Drag the N badge to move it; the close icon collapses
it to the existing restore handle. On narrow screens the rail provides all seven
pages while the header displays the current page name.

NPC's existing controls, configuration bindings and licensed runtime entry points
are retained. The SHAI archive under `imports/` remains reference material and is
not compiled into the application. Login/loading retain their existing flow.
Memory keeps its four responsive categories and scrollable content areas.

`ImGui/VelocityStyle.h` adapts the archive’s `tokens` palette/geometry and
`xui::style` values: the 42-pixel rail, 35-pixel header, 8-pixel gaps,
10-pixel card corners, 8-pixel tabs and five accent presets. Sidebar swatches
apply periwinkle, lavender, mint, peach or silver while retaining NPC’s page
routing. Their input areas are enlarged for touch and hidden when the rail is
too short. Background opacity and text contrast are adapted for Android; the
archive’s Windows/DirectX renderer and CS2 feature code are not dependencies.
Checkbox indicators and slider fills follow the archive’s minimal rendering.

Reference source paths inside the supplied archive:

- `project/external/xdraw/xdraw.hpp` — `tokens`
- `project/external/xdraw/xui/xui.hpp` — `style`
- `project/external/xdraw/xui/xui.cpp` — minimal checkbox/slider drawing
- `project/core/rendering/impl/menu/menu.core.cpp` — navigation and accent presets


Checkbox rows retain their full touch target around the small square indicator.
Sliders retain their native input area and value handling with a thin visual
track and a small marker. Small indicators sit inside larger input regions.
Content panes and dropdown lists scroll by touch without visible scrollbars. A
vertical gesture cancels control presses; a horizontal slider gesture adjusts
its value, and a stationary tap commits on release.

Dropdowns use flat dark fields with small corner radii, centered values and
chevrons. Open menus retain disabled options, clipping, upward placement and
scrolling. Blueprint selection retains red Mythic, gold Legendary, purple Epic,
and green Common indicators, the neutral All option and multi-selection.

Run the shared UI checks:

```sh
sh tests/run-compact-shell-tests.sh
sh tests/run-memory-tab-tests.sh
sh tests/run-touch-slider-tests.sh
sh tests/run-dropdown-tests.sh
sh tests/run-home-layout-tests.sh
sh tests/run-settings-controls-tests.sh
sh tests/run-startup-tests.sh
```

The shell suite checks all seven routes, small landscape and narrow viewports,
header tabs, canceled touch pans, collapse and badge dragging. The other suites
exercise the actual shared controls, layout and startup flow.

For native GLES captures of the real Memory controls, run:

```sh
EGL_INCLUDE_DIR=/path/to/egl-and-gles-headers sh tools/preview-compact-ui.sh /tmp/npc-ui
```

This requires Mesa EGL/OpenGL runtime libraries and Pillow. The tool renders the
shared shell and production Memory views with fixture settings; it does not run
the Android game or alter saved settings. Captures include all four categories
and a short landscape viewport. Host captures are not Android performance tests.

The existing startup glass renderer and its third-party attribution are documented
in [Liquid startup UI](liquid-startup.md). Login and loading still use that
renderer. The gameplay menu's shell and shared controls now use flat surfaces.

Reference archive SHA-256: `6515cf23ef859671f77622af651e61478702101f120900fad0d017aa3cabf7c2`.
