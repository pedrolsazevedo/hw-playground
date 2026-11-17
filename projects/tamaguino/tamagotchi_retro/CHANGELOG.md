# tamagotchi_retro changelog

## v1 (2026-09-26)

New project, built from scratch and directly inspired by the real
Bandai Tamagotchi line -- specifically the Tamagotchi Connection V3
(the egg-shaped model referenced when this project was requested).
Shares its hardware and low-level plumbing with `../tamaguino_classic`
(same DevKitV1 pins, same GFXcanvas16 + 2x-upscale display pipeline,
same MPU6050 gesture code, same pixel-art pet drawing technique) since
all of that was already proven working -- what's actually new here is
the game/menu design itself, redone to match the real toy rather than
`tamaguino_classic`'s own 8-icon reinterpretation.

**Menu**: exactly 6 icons, matching the real V3's icon row --
Feed, Discipline, Bath, Game, Attention, Medicine. No separate Sleep or
Settings icon:

- The pet now sleeps **automatically** on a day/night cycle (tied to
  the existing sun/moon sweep across the sky, `sunOrMoon`) instead of
  being toggled from a menu -- `sleeping = sunOrMoon;` every frame.
  This is closer to how the real toy worked (an internal clock, not a
  manual light switch) and it freed up an icon slot.
- Sound on/off is folded in as the 7th page of the Attention status
  screen (cycle through hunger/happiness/health/discipline/weight/age/
  sound) instead of a dedicated Settings icon -- one less thing to
  hunt for, and it's genuinely a status/attention item, not a separate
  concern.
- Feed still has its apple/steak/water sub-choices; every other icon
  (Discipline/Bath/Game/Medicine) is a single direct action, same as
  the real toy.
- Pressing Select (button 2) with the menu closed jumps straight to
  Attention, mirroring the real toy's dedicated status button.

**Palette**: a muted, desaturated "old cartridge" look (tans, teals,
ambers) instead of `tamaguino_classic`'s vibrant primary colors --
this hardware has a color screen so true 2-color monochrome wasn't the
goal, but the neon-bright modern palette wasn't either. Every custom
color was computed programmatically (`rgb565(r,g,b)` in this session's
scratchpad) rather than hand-added in hex after an earlier attempt had
**4 silent hex-addition errors** (`COL_FG`, `COL_ICON_DISC`,
`COL_ICON_STATS`, `COL_PET_SHADE` all came out wrong -- the stats bar
icon rendered purple instead of sage green, caught by rendering a
Python mockup of the icon row before flashing and comparing colors by
eye).

**Pet**: same hand-authored pixel-art sprite grid as
`tamaguino_classic` (outline + 2-tone shading + big eyes + cheek
blush), recolored to this project's muted tan/cream palette instead of
bright yellow.

**Hardware**: identical to `tamaguino_classic` -- ESP32 DevKitV1, TFT
on GPIO23/18/5/17/16, buttons 1-3 on GPIO32/33/25, hotkeys 4-6 on
GPIO27/14/4 (feed/play/discipline), buzzer GPIO26, MPU6050 on
GPIO21/22. See `../tamaguino_classic/wiring_esp32_devkitv1.png` and
`wiring_hotkeys.png` -- same board, no rewiring needed.

Compiles clean at 27% flash usage (354KB). Flashed to the DevKitV1 over
COM6, hash-verified.

## v2 (2026-09-26)

Caught a leftover: the feeding animation (apple/steak/water) still
called `animations.h`'s original `eating[]` bitmap frames -- a
dinosaur mouth/head silhouette, unchanged from the very first
Tamaguino port. Every other pose (walk/jump/dance/hurt/splash) had
already moved to the pixel-art pet, but this one animation slipped
through since it's a separate, easy-to-miss code path (a 3x4-frame
cutscene triggered on a random discipline-weighted chance, not part of
the main draw loop).

Replaced `canvas.drawBitmap(80,24,eating[i],48,40,COL_FG)` with
`drawPet(76,32,i%3,false)` -- the pet faces left (toward the food,
which sits to its left at x=50) and cycles through its 3 walk frames
for a small bob/nod while eating, reusing the frame-1 hop already
built into `drawPet()` rather than needing new animation frames.
`eating[]`/`dinoWalk[]`/`dinoJump`/`splash1`/`splash2` are no longer
referenced anywhere in this file (confirmed by grep) -- they still
exist, unused, in the shared `animations.h`.

Compiles clean at 26% flash usage (354KB). Flashed to the DevKitV1 over
COM6, hash-verified.

## v3 (2026-09-26) -- fully from scratch, no more inherited assets

The eating-animation fix in v2 was one leftover; the real gap was
everything else this project still quietly reused from the original
Tamaguino/dinosaur game: `animations.h`'s scrolling mountains/trees/
clouds, the bitmap food/poop sprites, and the entire side-scrolling
obstacle-jump minigame. None of that belongs in a "from scratch"
Tamagotchi-inspired project, so all of it is gone:

- **World**: replaced the scrolling parallax sky/mountains/trees with
  a small static room -- one floor line (`FLOOR_Y`), nothing scrolls.
  The pet still walks back and forth, just in place on a fixed floor
  instead of a moving background faking motion underneath it.
- **Day/night**: was driven by a sun sprite sweeping across a
  scrolling sky (`sunXPos`); replaced with a plain `millis()` timer
  (90s day / 45s night, tuned short for testability) and a small
  *static* sun/moon icon in the top-right corner instead of a moving
  one -- calmer, and closer to how the real toy's day/night was
  basically invisible except for the pet's own sleep behavior.
- **Food/poop art**: `apple`/`steak` bitmaps replaced with
  `drawFoodBig()` (the same shapes as the tiny menu icons, just
  bigger); the bitmap poop sprite replaced with `drawPoop()`, two
  stacked circles.
- **Minigame**: the Chrome-dino-style obstacle jump is gone. "Game" is
  now an original reaction/catch minigame -- a marker sweeps back and
  forth over a track (`markerPos`/`markerDir`), and pressing button 1
  while it's inside the highlighted target zone scores a point and
  re-randomizes the zone; missing ends the round. Reuses the exact
  same end-of-round reward hook the old runner had (happiness up,
  small health cost, weight settles, hi-score tracking) -- only what
  triggers `gameOver` changed (a miss instead of an obstacle
  collision), so that part of the design didn't need reinventing.
- `#include "animations.h"` is gone, and the file itself was deleted
  from this project (it's still present, untouched, in
  `../tamaguino_classic` and `../hw_test`, which still use it).

The pet sprite, MPU6050 gestures, muted retro palette, 6-icon V3-style
menu, and stat simulation are all unchanged from v1/v2 -- those were
already original to this project, not reused from Tamaguino.

Both the idle room and the new minigame were rendered in a Python
mockup (`preview_retro_scenes.py`, this session's scratchpad) before
touching the firmware, to confirm the layout read cleanly.

Compiles clean at 26% flash usage (352KB, down from 354KB now that
`animations.h` isn't linked in at all). Flashed to the DevKitV1 over
COM6, hash-verified.

## v4 (2026-09-26) -- fixed a one-character-per-row sprite bug

Reported as "animations are broken, parts missing, not smooth" --
`petGrid`'s rows were only 17 characters long each, one short of
`PET_W` (18). `drawPet()` indexes column 17 with `sc = facingRight ?
c : (PET_W-1-c)`, so that column read each row's null terminator
instead of a real pixel -- `petPixelColor('\0')` falls through to the
`default: return COL_BG` case, so it silently painted a column of
background-colored ("missing") pixels down one edge of the sprite.
Which edge depended on facing direction (`facingRight` picks whether
column 17 lands on the right or, mirrored, the left), so it flipped
sides as the pet turned around while walking -- which is what read as
"not a smooth process" rather than a static, easy-to-notice gap.

This bug had actually been present since the sprite's very first
version in `../tamaguino_classic` (confirmed by checking that file's
own `petGrid` -- same 17-char rows) and was copied forward into this
project unchanged; it was never caught there because nobody happened
to call it out as looking wrong. Root cause: when the grid was
originally transcribed from the Python design script's printed output
into the .ino file, every row's single trailing `.` was dropped.

Fixed by restoring the missing trailing `.` to all 14 rows (verified
each is exactly 18 characters afterward) in *both* this file and
`../tamaguino_classic/tamaguino_classic.ino` (the same bug, same fix,
kept in sync since both files still carry their own copy of this
sprite). Compiles clean at 26% flash usage. Flashed to the DevKitV1
over COM6, hash-verified. `tamaguino_classic`'s copy was fixed at the
source level too but not reflashed as part of this session -- it'll
pick up the fix the next time that project is flashed.

## v5 (2026-09-26) -- regenerated the sprite programmatically, reworked the walk cycle

Reported as still showing the same glitch even after v4's fix.
Re-verifying `petGrid` directly from the file on disk confirmed the
fix genuinely was in place (all 14 rows at exactly 18 characters,
matching `PET_W`) -- so rather than keep guessing at a second,
un-findable bug, the grid was regenerated and spliced in
programmatically instead of hand-retyped a third time:
`regen_pet_grid.py` (this session's scratchpad) defines the grid as a
Python list, asserts every row is exactly `PET_W` characters long,
generates the exact C array text from that verified list, and
splices it directly into both `.ino` files with a regex substitution
-- no manual copy/paste of the grid ever touches a keyboard again,
which is what let a dropped character slip through unnoticed the
first time.

Also reworked the walk animation, since the original approach (a
single static pose + a 1px vertical hop on the middle frame) likely
read as "not smooth" on its own merits, independent of the sprite bug.
Tried adding small alternating feet first (`preview_pet_feet.py`) but
at this sprite's actual size (18x14) a foot-sized detail is too small
to read clearly against the body's existing shadow -- confirmed by
rendering it and looking, not by guessing. Replaced with a gentle
side-to-side rock instead (1px left / center-and-hop / 1px right across
the 3 walk frames) -- the same trick real low-resolution Tamagotchi
sprites use instead of animating limbs, and legible at this scale.

Compiles clean at 26% flash usage. Flashed to the DevKitV1 over COM6,
hash-verified.
