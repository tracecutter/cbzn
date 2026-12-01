# Development

## Rendering regression smoke test

Run `make test` before and after rendering changes. It performs a deterministic
headless 300-frame game run, including movement and firing, and compares four
framebuffer checkpoints with the checked-in baseline. This first-stage harness
is intentionally small. A failure identifies the affected frame and whether
drawn pixels, semantic text, cabinet-frame geometry, or tanks-remaining state
changed. It also rejects a deliberately coarse, noticeable slowdown when the
headless 300-frame run exceeds two seconds. It does not yet generate image
diffs or detailed performance diagnostics.

## Build and style checks

Run `make check-style` to verify Uncrustify formatting and `make reformat`
to apply it. `make check-lint` runs the Clang static analysis checks.
Run `make preflight` for tests, the host builds, and release packaging.

## Backlog

- **Audit research citations and attribution before a public release.** Record
  the title, creator, URL, and relevant timestamps for YouTube references.
  Identify schematic sheets and revisions, and record source repositories,
  revisions, relevant files, and applicable notices. Document how each source
  informed cbzn and distinguish Atari material, earlier ports, and original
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

## Historical notes

## Bugs/Features

Tanks still pass through each other. Missiles/copters don't collide with one another
unless below 80 ft. Consider these features for now.

## Enhancement Ideas

- Convert the graphics routines to general purpose routines... The graphics are either
multiline(segments) or polyline(connected). Polyline lines can either be open or closed.
This could all be done in a single routine with the number of mlines and plines passed
in...maybe too much bookkeeping involved.

- Have the ability to have both tanks and missiles on the screen at the same time. Never
bothered to do it, for I initially thought it would be unplayable. Not so sure now.

- Make this multiplayer...two basic approaches. The first is one program controlling two
displays. The second is running on different machines, passing the necessary objects
back/forth. Since you wouldn't need to pass graphics information, this is not a lot of
information to update. Instead of a call to move<enemy> you would get back the changes
made by your opponent.

- If you make any interesting changes, please send them to me and I'll incorporate them
into the next release.
