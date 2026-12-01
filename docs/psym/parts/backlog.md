## Backlog

1. **Diagnose the intermittent saucer freeze.** The world and input froze
   twice while firing at or hitting a saucer, and audio kept playing.
   Similar freezes predate the code cleanup. The isolated saucer audio test
   passes, and no sample of a frozen process has been captured. Make the
   encounter repeatable, compare runs with audio enabled and disabled, and
   sample the live macOS process during a freeze before changing the mixer
   or game loop. Audio starving the game thread remains a hypothesis.

2. **Prepare the Linux terminal bundle for the next release.** Ubuntu 26.04
   arm64 passed preflight and a packaged gameplay smoke test locally.
   GitHub Actions also passed preflight, packaging, and the terminal
   play smoke on native Ubuntu x86-64. Do a manual controls pass and
   publish the validated bundle with the next release.

3. **Complete source and research attribution.** Before the next public
   release, record video titles, creators, URLs, and relevant timestamps.
   Identify the schematic sheets and revisions, source repositories and
   revisions, relevant files, and applicable notices. Explain how each
   source informed cbzn and distinguish Atari material, earlier ports,
   and original contributions.

4. **Play-test the Ubuntu SDL window on a desktop.** Check held controls
   and resizing during gameplay. Check eye order and perceived depth in
   side-by-side and anaglyph. Check SDL audio timing and stereo balance.
   Run the macOS binary gate after each port batch.

5. **Triage `reference/`.** Inventory the local research material, group
   useful files by purpose, and record provenance for sources worth
   citing. Review duplicates and obsolete captures before removing anything.

6. **Compare frame pacing on macOS and Rocky Raccoon.** Run `--benchmark 300`
   with the native mono and SDL mono builds at similar window sizes. Keep
   audio enabled and leave controls untouched. Record median and p95 for
   input/update, draw/late update, presentation, and the paced frame.
   Record renderer settings and repeat before changing pacing or graphics.
