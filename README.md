# CBZone

CBZone descends from the original X11 port. The maintained backends are native
macOS and terminal. The terminal build renders the vector display with Unicode
Braille cells and has no third-party runtime dependencies.

Both backends use the same 1000 by 700 indexed-colour software framebuffer.
Game drawing is completed there before a backend presents a frame.

<!-- BEGIN GENERATED CABINET INSTRUCTIONS -->
<!-- Run `make docs` after editing the cbzone_doc_* symbols in src/app/main.c. -->
## Original cabinet player instructions

The original upright printed these instructions on its periscope housing and
bezel. They are retained as cabinet reference material rather than displayed
over the game.

- **Tank movement (dual flight sticks).** Push both control handles forward to move straight ahead, and pull both back to reverse. Push one stick forward and pull the other back to pivot your tank left or right in place.
- **Firing.** Press the red thumb button on top of the right-hand control stick to fire a shell. Only one shell can be in flight at a time, so wait for a shot to hit a target or obstacle before firing again.
- **Radar and status warnings.** Use the circular radar at the top centre of the display to locate enemy blips. Watch the top-left text display for ENEMY TO LEFT, ENEMY TO RIGHT, ENEMY TO REAR, and ENEMY IN RANGE warnings.
- **Cover and obstacles.** Maneuver behind geometric pyramids and cubes to block incoming enemy shells. Tank movement can also be blocked if you reverse into an obstacle.
- **Scoring and bonus tanks.** The original cabinet awards 1,000 points for a Slow Tank, 3,000 for a Supertank, 2,000 for a Guided Missile, and 5,000 for a Flying Saucer. With the factory DIP-switch settings, extra tanks are awarded at 15,000 and 100,000 points.
<!-- END GENERATED CABINET INSTRUCTIONS -->

## Game profiles

The default profile follows the Atari encounter progression: one main enemy
at a time, saucers after 2,000 points, missiles eligible at 20,000 points with
a 50/50 tank/missile choice, and supertanks after the fifth launched missile.
Only one saucer is active, with a random delay before its replacement.

The original CBZone population options remain available for experiments.
Supplying `-tanks`, `-missiles`, `-landers`, or `-coptersonly` selects that
legacy/custom scheduler; for example:

```sh
./_build/macos/native/mono/cbzone -tanks 2 -missiles 3 -landers 4
```

Use `-original` after population options to return to the faithful profile.

Use `-p` or `--play` for an invulnerable free-drive session. Enemies retain
their normal movement and firing behaviour, but their salvos are harmless and
missile or copter impacts cannot kill the player. Player movement and firing
remain available, making this useful for exploring geometry and stereo depth.

Framebuffer text uses the classic Hershey `futural` (Simplex) single-line
stroke data. The compact printable-ASCII table is vendored in
`c_hershey_simplex.h`; the terminal backend retains the original characters
and the graphical backends draw the same pen-up/pen-down paths as game
geometry.

## Porting API

Platform dependencies are split across two small interfaces:

- `include/private/port/presentation.h` — display startup, completed-frame presentation, input,
  control position, sound and blocking key input.
- `include/private/port/services.h` — monotonic microsecond clock, microsecond delay, random seed and
  random value.

The macOS and terminal builds share `src/port/posix/services.c`. An embedded
port can supply its own services and presentation implementations. Terminal I/O
lives in `src/port/terminal/` and Cocoa lives in `src/port/macos/`.

Cabinet frames are semantic framebuffer primitives. A backend reports one of
three policies with `cb_backend_frame_style()`: draw the complete vector
cabinet, translate structural rectangles for a character display, or omit the
frame. The terminal uses `+`, `|`, `=` and `-`; macOS retains the original
double-line frame, screws and chamfered viewport. A small OLED can choose either
drawn or semantic framing, while an XY scope backend can return
`CB_FRAME_OMIT` and spend no beam time on cabinet decoration.

The legacy high-score file locking and MOTD pager are optional desktop
services and are not part of the gameplay API. They are the remaining pieces
to disable or adapt for a filesystem-free target.

## Native macOS build

From the source checkout, use the launcher to build and run the selected view:

```sh
bin/cbzn
bin/cbzn -T macos-anaglyph --play
bin/cbzn -T macos-stereo -quiet
bin/cbzn -T macos-terminal --help
```

The optional leading `-T` selects a named target in `cproject.toml`. All
remaining arguments go directly to the game. Use a leading `--` to pass
everything through without interpreting `-T`.

Install npkg’s `cfig` and put it on `PATH` before building. You can also
set `CFIG=/path/to/cfig` when invoking Make.

Install Uncrustify before building (`brew install uncrustify` on macOS).
Builds check the C and Objective-C source against `.uncrustify.cfg`.
Use `make check-style` for a standalone check and `make reformat` to
apply the style. Set `UNCRUSTIFY=/path/to/uncrustify` to select an
alternate executable. `make check-lint` runs the separate Clang static
analysis checks.

The game core is compiled with Homebrew GCC and the small AppKit adapter with
Apple Clang:

```sh
make macos
./_build/macos/native/mono/cbzone -quiet
```

The native window uses Cocoa/AppKit only; no X11 or third-party runtime library
is required. It scales with nearest-neighbour filtering and preserves the
logical framebuffer's aspect ratio.

## Native macOS terminal build

Homebrew GCC is used by default:

```sh
make terminal
./_build/macos/terminal/mono/cbzone -quiet
```

Set `GCC` to select another GCC-compatible cross compiler:

```sh
make terminal GCC=gcc-15
```

Controls:

- `R`/`F` drive the left tread forward/reverse and `O`/`K` drive the right
  tread forward/reverse. Native macOS uses held controls;
  releasing a key returns that tread to neutral, and opposing keys cancel.
- A conventional terminal cannot report key releases, so the terminal backend
  estimates release from the end of key autorepeat. Treads return to neutral
  shortly after repetition stops; `X` neutralizes them immediately.
- Native macOS: arrow keys switch to and adjust the proportional virtual
  joystick; `Command-R` redraws
- Space: fire
- `X`: center the controls and stop
- `G`: toggle sensitivity
- `P`: pause or resume
- Terminal: `Control-L` redraws
- `Q`: quit

The terminal renderer presents at the game's native simulation cadence (about
16.7 FPS) and only transmits cells that changed. Sampling boundaries are
precomputed when the terminal is resized. It expects an interactive UTF-8 terminal, detects
the current
terminal dimensions, preserves the game's aspect ratio with letterboxing, and
redraws automatically after a resize. A 120 by 42 terminal or larger gives a
good level of detail; smaller terminals are supported at reduced resolution.

## Backlog

- **Audit research citations and attribution before a public release.** Record
  the title, creator, URL, and relevant timestamps for YouTube references.
  Identify schematic sheets and revisions, and record source repositories,
  revisions, relevant files, and applicable notices. Document how each source
  informed CBZN and distinguish Atari material, earlier ports, and original
  contributions.

- **Triage `reference/`.** Inventory the local research material, group useful
  files by purpose, and record provenance for sources worth citing. Review
  duplicates and obsolete captures before removing anything.

- **Intermittent freeze during a saucer encounter.** Twice, the world and input
  froze while firing at or hitting a saucer, and audio kept playing. Similar
  freezes predate the code cleanup. Audio starving the game thread is a
  hypothesis. The isolated saucer audio test passes, and no sample of the
  frozen macOS process was captured. Add a repeatable saucer encounter, compare
  audio enabled and disabled, and sample the live process during a freeze.

## Rendering regression smoke test

Run `make test` before and after rendering changes. It performs a deterministic
headless 300-frame game run, including movement and firing, and compares four
framebuffer checkpoints with the checked-in baseline. This first-stage harness
is intentionally small. A failure identifies the affected frame and whether
drawn pixels, semantic text, cabinet-frame geometry, or tanks-remaining state
changed. It also rejects a deliberately coarse, noticeable slowdown when the
headless 300-frame run exceeds two seconds. It does not yet generate image
diffs or detailed performance diagnostics.

## Native macOS stereo build

Build and run the parallel side-by-side stereo client with:

```sh
make stereo-macos
./_build/macos/native/stereo/cbzone -quiet
```

The left eye is displayed on the left and the existing, gameplay-authoritative
right eye is displayed on the right. The window opens at the full 2000 by 700
logical stereo resolution and remains resizable when only one display is
connected. On an extended desktop, the stereo client automatically covers the
first non-main display with aspect-correct half-width SBS output for a 3D TV.
`make test` checks both the original monocular baseline and deterministic
left-eye stereo checkpoints.

Stereo depth is intentionally bounded for viewing comfort. The horizon is at
zero disparity, 3D world geometry ranges from zero to three logical pixels of
disparity, and the dashboard/crosshair plane uses eight pixels. Consequently,
even geometry at the near clip remains behind the cabinet aperture instead of
crossing in front of it.
