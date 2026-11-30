# Archived: Frutiger Aero redesign (November 2026)

This redesign was set aside on 30 Nov 2026 in favour of a new direction (K-design / Y2K futurism).
Nothing here is used by the current plugin. The full code lives on the branch
`archive/aero-redesign-2026-11` and the tag `aero-redesign-2026-11` (commit 4842547); PR #6 holds the history.
The layout drafts (Studio, Rack, Tabs, Dock) are on the design canvas
"Potato EQ makeover drafts": https://claude.ai/artifact/QMbJ9geq2KcCDv6rcWjDck

| Folder | What it shows |
| --- | --- |
| `00-before-redesign` | The plugin as it was on `main` before any of this work |
| `01-dark-aero-first-pass` | Dark Aero scheme: purple-black glass, aqua/lime accents, colourblind-friendly colours, centre hint removed |
| `02-dark-aero-glass` | See-through panels, aurora/sun-ray/bubble backdrop, Inter Display font |
| `03-aero-dock-layout` | Layout draft D: full-window analyzer, floating band editor, module dock, settings behind a cog, colour-void background |
| `04-themes-with-scenes` | Six themes (Sky Aero, Ocean, Sunset Beach, Aurora Night, Meadow, Colour Void) with painted scenes |
| `05-way-more-glass` | Scene refraction through the glass, bevelled edges, shadows and glare |
| `06-scenes-without-imagery` | Bubbles, clouds, suns and rays removed |
| `07-colour-only-flat-nodes` | Backgrounds reduced to colour gradients; flat, modern band nodes |

What carried real value and may be worth reusing in the next design:
- colourblind-friendly band and status colours (Okabe-Ito based)
- loudness and Auto EQ as add-on modules (+ button, dock, sheets), settings behind a cog
- caching the backdrop as an image so the analyzer's frequent repaints stay cheap
- building and screenshotting the plugin headlessly in a cloud session (see the project notes)
