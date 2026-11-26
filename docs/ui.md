# Customizing the H2 UI

The display is 320 × 240. [Open the editor](../custom/source/classic/editor.html)
and use **Probar** to preview your changes. Focus the preview and press ↑ or ↓
to move the selection. Home and the list examples share the same colors.
Biblioteca and Ajustes in the editor are mock screens. The firmware uses
HiBy's real row layout, font, and translations.

Classic displays the current cover in a 100 × 100 square. Smaller covers are
centered at their decoded size. With **Show album art** off or no cover
available, Classic shows the record illustration.

In Classic, the volume keys show the level next to the audio format details
and fill the timeline bar to match. The playback times give way to the status
bar speaker icons. The quiet speaker has no waves and the maximum speaker is
filled with black and draws the waves. The playback times return when the
native dialog closes.

Home shows the last cover cached in memory by Classic or Artwork. With
**Show album art** off or no cover cached yet, Home shows the record illustration.
Wheel navigation reuses the artwork chosen when Home opened.

## Change a design

| What you want to change | Where to change it | How to apply it |
| --- | --- | --- |
| Classic artwork and title positions, progress, time row, and colors | Editor or [classic-ui.cfg](../custom/source/classic/classic-ui.cfg) | Copy the CFG to the card and choose **Reload Classic UI** |
| Status bar background and line | `interface.bar_bg` and `interface.bar_line` | Reload the CFG on the H2 or rebuild from JSON. The status text and symbols adapt to the background. |
| Battery fill color | `interface.battery_fill` in [classic-ui.json](../custom/source/classic/classic-ui.json) | Rebuild the update image |
| Home and list colors | `interface.menu_bg`, `menu_line`, `menu_text`, `menu_selected`, `menu_selected_text`, and `menu_marker` in [classic-ui.json](../custom/source/classic/classic-ui.json) | Rebuild the update image |
| Font size in Home and the shared lists | HiBy's device font-size setting | Change the setting on the H2. Home applies it on opening or refreshing the menu. |
| Interface typeface | **Settings → UI font** | Press Select to cycle through Classic, HiBy (stock), and fonts on the microSD. Each choice applies immediately. |
| Home split position, rows, and cover pane | [launcher.h](../custom/source/classic/addon/launcher.h) | Rebuild the update image |
| Artwork playback view | [artwork_view.h](../custom/source/classic/addon/artwork_view.h) | Rebuild the update image |

Put `.ttf`, `.otf`, or `.ttc` files directly in the `fonts` directory at the
root of the microSD. **UI font** cycles through them in filename order after
**Classic** and **HiBy (stock)**. If a file fails to load, the previous choice
stays active and the row shows **Error**. Press Select again to advance.
The selected face applies to menus, library lists, settings, and Now Playing.
HiBy's faces supply missing glyphs and provide the fallback if the selected
file is absent at startup.

**Classic** opens the single Helvetica Bold face in `fonts/Helvetica.ttc` on the
microSD and uses HiBy's default font when that file is unavailable. If your
local workspace has the compact font at `firmware/fonts/Helvetica.ttc`, copy it
to `fonts/Helvetica.ttc` on the card. Fonts on the card can be updated
independently of the firmware.

**Guardar JSON** exports a design for the build. **Abrir JSON** restores it
in the editor. From the repository root:

```sh
./build /path/to/classic-ui.json
```

**Exportar para el H2** writes `classic-ui.cfg`. Copy it to the root of the
microSD, open the music settings and choose **Reload Classic UI**. **OK**
means the complete design was accepted. **Error** leaves the previous
design in memory. Rebooting restores the defaults compiled into the
firmware until you reload again.

For manual edits, keep the `H2-CLASSIC-1` header and the keys in the order
shown in the example CFG. Use integer coordinates and colors in `#RRGGBB`
format. The parser takes one bounded read and validates the entire file
before updating the active design. A drawing callback uses the values in
memory.

## Change the implementation

[layout.py](../custom/source/classic/layout.py) validates JSON and generates
the C defaults and the fields the on-device parser accepts. When adding a
field, update the firmware validation, editor schema and CFG export together.
Check that an old, still-supported JSON file loads with its intended defaults.
If a CFG format changes, give it a distinct version and handle old files
deliberately.

The [Home renderer](../custom/source/classic/addon/launcher.h) and
[shared list style](../custom/source/classic/addon/menu_style.h) use the same
palette and shade the selected row with lightly banded highlights. The
Classic progress bar derives its bevel and repeating grooves from the
configured track and fill colors. The native status bar uses a beveled silver
background, dark text, and a green battery meter. Its blue play and gray pause
icons use the same shapes and colors as Classic Now Playing. HiBy keeps the
original sprite sizes, charge levels, charging animation, and low-battery
state. The list hook applies foreground colors when HiBy loads its common
configuration. Wheel events reuse the decoded bitmaps. The playback views
fill their own surfaces and use native controls and translated text widgets
where applicable.

When testing a design, check both a selected and an unselected label, a long
localized caption, the smallest and largest installed font sizes, and a
track with missing artwork. Check the initial frame before pressing a
button. The [V2.3 notes](stock-v2.3.md) explain the contrast, vertical
alignment, and first-frame issues found during development.
