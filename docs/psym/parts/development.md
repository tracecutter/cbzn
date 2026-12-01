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
