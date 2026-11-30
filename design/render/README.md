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
