# Rendered 3D parts (redesign 2: K-design × Y2K, white and ocean green)

`panel.py` renders the analyzer's green-chrome tube bezel on an etched topographic faceplate:
height field → normals → studio chrome environment lookup, two specular lights, fresnel rim,
contact shadows, and a satin faceplate with constant-width etched contour lines.
`python3 panel.py` → `panel.png` (2× retina, screen hole transparent); `python3 panel.py irid` adds a faint thin-film sheen.
`panel_glass.py` renders the same shape as clear tinted glass (refraction of the faceplate, Beer–Lambert tint, fresnel reflections, strip-light streaks). `python3 panel_glass.py [irid]` → `glass.png`.
`bezel.py` is the earlier experiment with contours embossed into the tube itself (rejected: read as scratches).

Needs numpy, scipy and Pillow. Design canvas: https://claude.ai/artifact/82kXojq2HKRbsEsvUkG3to

`panel_glass_purple.py`: the chosen direction (30 Nov): royal-purple glass (#6B3FC2) on a lilac-white etched faceplate → `glass-purple.png`.

`panel_sheet.py`: current direction (30 Nov). One continuous thin glass sheet over the whole panel; the bezel is a molded rise in it (no seam, no cast shadow), tinted royal purple by thickness; the plate refracts through. Writes `sheet-base.png` (screen hole transparent) and `sheet-overlay.png` (the sheet's reflections over the live screen).

`panel_sheet_dark.py`: current direction (30 Nov): the one glass sheet in smoked black with a neon violet (#A23CFF) bezel that glows and blooms; light etched contours. Writes `sheet-dark-base.png` + `sheet-dark-overlay.png`.

## Step 2: nodes, knobs, band module
- `nodes.py`: glass bead nodes (one PNG per band colour). Transparent centre so the curve shows through,
  dark refractive edge, bright rim, a crescent of focused light inside the lower edge and a soft window reflection.
- `knobs.py`: ultra-thin CNC knob faces (brushed aluminium and black anodised), with lathe grooves, radial sheen,
  a spindle dimple and a diamond-cut chamfer. No pointer is baked in: the pointer and value ring are drawn live,
  so the lighting stays fixed while the value turns. (Its bead() is the older plastic-looking version; use nodes.py.)
- `board_nodes_knobs_module.py`: builds the two canvas boards (Nodes and knobs, Band module). Run it from the canvas
  working folder; it reuses the grid helpers from the earlier board scripts.

## Step 3: lights follow the nodes
- `panel_sheet_dark.py` takes `LIGHT` (0..1) and `SUF` environment variables. `LIGHT=0 SUF=-off` renders the unlit
  bezel (violet glass tube, no glow or bloom) as `sheet-dark-base-off.png` / `sheet-dark-overlay-off.png`.
- `board_lights.py` builds the Empty / Band added / Power-on boards: black anodised knobs in a dock at the bottom of
  the screen. With no bands, the bezel and the dock border are dark. The first node switches both on: the node pops
  in, then the lit layers fade up with a small flicker (about 400 ms in the plugin).

## Step 3b: separate knob dock
- `panel_sheet_dock.py`: the same glass sheet, taller (1200 × 910), with two molded neon tubes: the analyzer bezel and
  a separate dock window below it (914 × 96). `LIGHT` and `DLIGHT` switch the two tubes independently.
- `board_dock.py` builds the off / on / power-on boards for this layout (run after `board_lights.py`'s helpers).

## Step 3c: one merged tube
- `panel_sheet_merged.py`: one neon tube around both windows (analyzer 914 × 374 above, knob dock 914 × 96 below)
  with a shared divider bar, joined to the outer tube by a smooth union (fillet radius `KS`). One `LIGHT` switch.
- `board_merged.py` builds the off / on / power-on boards for it.

## Step 4: blade texture, compact band controls, menus, node readout
- `blade_texture.py`: an original procedural dark marbled texture (near-black plum, smoky lavender, faint crimson),
  written to `blade-tex.png`. `panel_sheet_merged.py` blends it into the plate under the glass with `BLADE=0.45`.
- `board_controls.py`: dock with tiny glass buttons (shape icon dropdown, slope, stereo placement; Dynamic,
  Sidechain, Solo, Band on, Delete), the shape menu (Bell, Low Shelf, Low Cut, High Shelf, High Cut, Notch,
  Band Pass, Tilt Shelf, Flat Tilt) and slope menu (6–96 dB/oct and Brickwall), and an exact frequency/gain tag on
  the selected node. Flat Tilt and Brickwall are new filter types the DSP doesn't have yet.

## Step 5: black pearl finish, flush joins
- `pearl_texture.py`: an original procedural black pearl finish (near-black metal, domain-warped swirls of electric
  blue, violet and magenta, lit like polished metal) written to `pearl-tex.png`.
- `panel_sheet_merged.py` with `PEARL=0.7` replaces the plate and its contour lines with that finish and masks it
  under the tube so the neon stays clean. The divider bar now meets the outer tube with a hard (flush) join.
- `board_pearl.py` builds the four Step 5 boards.

## Step 5b: softer black pearl
- `pearl_texture.py` now writes the softer finish (`pearl-tex-soft.png`): lifted blacks for lower contrast, colour
  mixed 40% toward muted violet-grey, sheen and filaments at about 40% of before.
- Render with `PEARLTEX=pearl-tex-soft.png PEARL=0.9`. `board_pearl_soft.py` builds the Step 5b boards.

## Step 6: two themes, dimmer neon, light pump
- Themes kept: **Black pearl** (`PEARL=0.7`, `pearl-tex.png`) and **Soft black pearl** (`PEARL=0.9`,
  `PEARLTEX=pearl-tex-soft.png`).
- Resting neon is `LIGHT=0.88`; the old `LIGHT=1.0` render is the peak layer.
- Light pump: the plugin follows the output's peak envelope above a threshold (around -6 dBFS) with about 15 ms attack
  and 300 ms release, and fades the peak layer over the resting one by that amount. The spectrum swells a few percent
  with it. Off when reduced motion is requested.
- `board_themes_pump.py` builds the four Step 6 boards (two static themes, two looping pump previews).

## Step 6b: the two themes (correction)
- The two themes are **Topography** (contour lines plus the faint blade marble: `BLADE=0.45`) and
  **Soft black pearl** (`PEARLTEX=pearl-tex-soft.png PEARL=0.9`). The bold black pearl is not a theme.
- Both use the flush tube joins, resting neon `LIGHT=0.88`, and the soft light pump (peak layer `LIGHT=1.0`) by default.
- `board_themes_final.py` builds the two theme boards.

## Step 7: refined glass nodes
- `nodes_refined.py` (writes `node3-<colour>.png`): about half see-through in the middle, colour held in the rim,
  a soft light crescent inside the lower edge, a small soft window reflection, a tiny point highlight and a faint halo.
- Numbers have no drop shadow. They're tinted with a pale version of the band colour, with a hairline light edge
  above and dark edge below, so they read as pressed into the glass. Selected = thin band-colour ring with a soft glow.
- `board_nodes_refined.py` builds the nodes board and both theme boards with the refined nodes.

## Step 8: smaller nodes, softer pearl, reflective metal
- Nodes display at 0.8× (about 21 px across); numbers scale with them (about 10 px).
- Softer pearl: `PT_MIX=0.55 PT_TINT=0.42 PT_SPEC=0.14 PT_OUT=pearl-tex-softer.png python3 pearl_texture.py`.
- Topography lines are metal (`METALTOPO=1`): brightness follows how each line faces the key light, like machined metal.
- Pump reflections: `METALREFL` sets how much tube light the metal catches (rest 0.3, peak 1.0) and `GLINT=1` adds soft
  refraction on the tube flanks and the glass edge (peak only). The tube mostly hides the pattern beneath it.
- Renders: topography `BLADE=0.45 METALTOPO=1`, soft pearl `PEARLTEX=pearl-tex-softer.png PEARL=0.9`; rest
  `LIGHT=0.88 METALREFL=0.3`, peak `LIGHT=1 METALREFL=1 GLINT=1`. `board_themes_metal.py` builds the two boards.

## Step 9: loudness meter window
- `panel_sheet_meter.py`: the panel widened to 1454 × 820. The neon tube wraps three windows: analyzer (914 × 374),
  knob dock (914 × 96) and a meter column on the right (170 × 554, at x 1141, y 129). The tube's old right edge is
  now a shared vertical bar with flush joins. Same theme and pump variables as `panel_sheet_merged.py`.
- `board_meter.py` builds the meter boards. The meter has a LUFS / dB switch.
  - LUFS: integrated loudness as a big number; M, S and TP bars on a 0 to −36 scale with white peak-hold lines; a dashed
    target line labelled in the scale; Range and True peak readouts; a target menu (−14 LUFS).
  - dB: input and output L/R bars on 0 to −60; in/out peak readouts; a ballistics menu (Peak and RMS).
  - Anything over the warning level is drawn hatched as well as brighter, so it isn't colour alone.

## Step 10: header, presets and settings
- `panel_sheet_header.py`: the meter panel with `YSHIFT=50` extra glass at the top (1454 × 870) for a header.
- `board_menus.py` builds the boards. The header sits on the glass above the tube:
  - the Potato EQ name
  - the preset browser: previous / next, the preset name and category, save
  - A/B with copy, undo and redo
  - a cog for settings
- Preset menu: search, categories (All, Favorites, Factory, User, then Vocals, Drums, Bass, Guitars, Keys and synths,
  Mix bus, Mastering), the preset list with source tags and favourite stars, and Save as / Import / Export.
- Settings sheet:
  - Theme cards (Topography, Soft black pearl, with thumbnails)
  - Neon: light pump on/off, pump amount, follow reduced motion
  - Analyzer: range ±6/12/18/30, speed, tilt, note names
  - Processing: zero latency / linear, oversampling
  - Interface: size 100/125/150%
