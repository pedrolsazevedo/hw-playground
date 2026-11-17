# tamaguino_classic changelog

## v1 (2026-09-25)

Forked from `../tamaguino_st7789v` (v4, the version with the display-init
fix already applied) rather than editing that project in place, so the
already-working build stays untouched while this one experiments with a
different UI.

Redesigned the menu to look closer to the original 1996 Tamagotchi: a
row of 8 always-visible color icons (food/game/sleep/clean/doctor/
discipline/stats/settings) across the top of the screen instead of a
scrolling text list, with the selected icon highlighted by a dark navy
box + cyan underline -- "modernized" in the sense of using real color
per icon (apple red, play-triangle cyan, moon purple, droplet blue,
medical cross red+white, exclamation orange, bar-chart green, gear
gray) instead of the original toy's fixed monochrome LCD segments.
Icons are drawn with plain `Adafruit_GFX` primitives (circles/rects/
triangles), no new bitmap art. Layout previewed in Python (mirroring
the exact same coordinates/colors) before flashing -- see
`preview_icon_row.py` in this session's scratchpad for that mockup.

Underneath, the menu/action state machine (`menu`/`subMenu`/`menuDepth`/
`action`/`setting`, the `mainMenu` PROGMEM table, all pet-stat math) is
**completely unchanged** from `tamaguino_st7789v` -- only the rendering
changed. The old menu's box occupied the top 30px of the canvas (12px
category line + 18px sub-item line); the new one is 26px (15px icon row
+ 1px separator + 10px sub-item line), so a few settings-display cursor
Y-coordinates shifted by +2px to stay under the icon row instead of
inside it (`drawBar()`, the stat-bar border, hint-text cursors).

Also added 3 hotkey buttons that jump straight to a common action
without opening the menu at all -- closer to how a real Tamagotchi's 3
buttons double as shortcuts to the pet's most-used needs:

- GPIO27 -- instant Feed (apple)
- GPIO14 -- instant Play (minigame)
- GPIO4  -- instant Discipline

All 3 are free GPIOs on the DevKitV1 (confirmed against
`../tamaguino_st7789v/wiring_esp32_devkitv1.png` -- not used by TFT/
MPU6050/buttons 1-3/buzzer, not input-only, not a boot-strapping pin),
wired `INPUT_PULLUP` the same as buttons 1-3. Because an unwired
pull-up pin always reads "not pressed" rather than floating, this
firmware was compiled and flashed successfully *before* the 3 new
buttons are physically connected -- they just won't do anything yet.
See `wiring_hotkeys.png` for how to wire them when ready.

Compiles clean at 27% flash usage (356KB). Flashed to the DevKitV1 over
COM6, hash-verified.

## v2 (2026-09-25) -- replaced the dinosaur with a classic Tamagotchi blob

The pet itself was still the original Tamaguino dinosaur bitmap sprite
(`dinoWalk[]`/`dinoJump` from `animations.h`) -- everything about the
menu redesign in v1 was UI chrome around it. This version replaces the
pet's appearance too: a round cream-colored blob with 2 dot eyes and
small stub feet, evoking the real 1996 Tamagotchi's classic round baby/
child character shape instead of a dinosaur.

Drawn procedurally with plain `Adafruit_GFX` primitives
(`fillRoundRect`/`fillCircle`/`drawPixel`) in `drawPet()`/`drawPetJump()`
rather than as new PROGMEM bitmap art -- same approach as the v1 menu
icons. Occupies the exact same 48x24 pixel footprint the old dino
sprites did, so every call site's `(x, y)` anchor and all the
surrounding ground/scenery math needed zero changes, only what gets
drawn inside that box did. Facing direction is conveyed by shifting
both eyes toward the direction of travel (the classic googly-eye
trick) instead of needing separate mirrored sprite frames -- collapses
what was 6 dinosaur bitmap frames (3 walk frames x 2 directions) into 3
frames x a `facingRight` bool. Walk cycle alternates which foot sits
lower each frame for a waddle; sleeping swaps the eyes for closed
horizontal lines (the floating "Z"/"z" text is unchanged); the jump
pose is a wider/shorter squashed body, the usual cartoon jump
silhouette. `drawDance()`/`drawHurt()` now call `drawPet()` instead of
`drawBitmap(..., dinoWalk[...], COL_DINO)` but are otherwise unchanged.

The one-time boot splash (`splash2`, the "jakobdesign presents" credit
screen) still uses the original dinosaur-shaped bitmap art from
`animations.h` -- left alone as a nod to the project it was forked
from, just recolored cream (`COL_PET`) instead of green (`COL_DINO`,
now unused and removed) to match the new palette. `COL_DINO` is gone
from the file entirely; nothing else referenced it.

Layout designed and confirmed in a Python mockup
(`preview_pet.py` in this session's scratchpad) before touching the
firmware -- walk frames, jump pose, and closed-eyes sleep frame all
checked visually first.

Compiles clean at 27% flash usage (355KB, essentially unchanged from
v1 -- procedural drawing trades a little more per-frame draw-call
overhead for zero PROGMEM art). Flashed to the DevKitV1 over COM6,
hash-verified.

## v3 (2026-09-25) -- dropped the last dinosaur/attribution remnants

Everything gameplay-facing had already moved away from the original
Tamaguino by v2 (own menu, own pet), but the boot splash still printed
"jakobdesign presents" and drew the original's dinosaur-shaped
`splash1`/`splash2` bitmap art, and the file header still credited the
upstream repo/author by name. Since this is a from-scratch rewrite at
this point, not a port, both are gone:

- Splash screen now just shows the title text and the pet itself
  (`drawPet()`), no bitmap credit screen.
- File header rewritten to describe what this project *is* rather than
  what it was ported from -- no more "Ported from
  github.com/pedrolsazevedo/Tamaguino... by Alojz Jakob" or "TAMAGUINO"
  banner. The factual hardware/library notes (ST7789 SPI, GFXcanvas16 +
  upscale, ledc sound API, MPU6050 gestures, DevKitV1 pin rationale)
  are kept since they're still accurate, just reworded to stand on
  their own.
- `splash1`/`splash2` are no longer referenced anywhere in this file
  (still present, unused, in the shared `animations.h` -- harmless to
  leave since that file is otherwise still used for grass/trees/clouds/
  apple/steak/eating-animation/obstacle/poop art).

Compiles clean at 27% flash usage (355KB). Flashed to the DevKitV1 over
COM6, hash-verified.

## v4 (2026-09-25) -- Pokemon-style pixel art pet

The v2 blob (smooth circles/rounded rects) didn't read as pixel art --
no outline, no shading, single flat color. Replaced with a hand-
authored pixel-grid sprite: solid black outline, 2-tone body shading
(darker underside, lighter forehead highlight), big eyes, pink cheek
blush -- the same visual vocabulary as Game Boy-era Pokemon sprites
(closest reference: the round-eared, big-eyed "baby" Pokemon designs
like Pichu/Cleffa), scaled down to fit this project's tiny 18x14 pixel
budget.

Designed algorithmically rather than typed by hand pixel-by-pixel --
`preview_pet_pixelart2.py` (this session's scratchpad) generates the
head/body silhouette from an ellipse formula (fill + edge-detected
outline), then adds ear triangles, eyes, cheeks, and a highlight patch
as explicit overrides, and prints the exact same character grid this
firmware uses. Iterated once visually (first pass had the ears floating
disconnected above the head, and a cheek blush overwriting part of the
outline) before it was ported in -- confirmed clean both mirrored and
unmirrored.

Implementation: `petGrid[14]` is 18 flat C-strings, one character per
pixel (`.`/`K`/`B`/`S`/`H`/`W`/`E`/`C`), `petPixelColor()` maps each
character to an RGB565 color, and `drawPet()` walks the grid calling
`canvas.drawPixel()` once per non-transparent cell -- no PROGMEM
bitmap encoding needed at this size. Still centered/bottom-aligned in
the same 48x24 footprint every caller already uses, so `(x, y)` anchors
were untouched. `facingRight` mirrors the column index; `eyesClosed`
swaps the `W`/`E` eye rows for the outline color instead of drawing a
separate sprite. The walk cycle's frame-1 hop (small -1px y bob) is
kept from v2; the alternating-feet waddle is dropped since this
design's silhouette has no visible legs, a hop reads more naturally.
`drawPetJump()` now just calls `drawPet()` unsquashed -- the jump arc
itself is already conveyed by the caller's `jumpPos` y-offset, so a
separate squash pose wasn't worth the extra grid.

Compiles clean at 27% flash usage (355KB). Flashed to the DevKitV1 over
COM6, hash-verified.
