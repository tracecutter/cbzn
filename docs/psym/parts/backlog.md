## Backlog

1. **Diagnose the intermittent saucer freeze.** The world and input froze
   twice while firing at or hitting a saucer, and audio kept playing.
   Similar freezes predate the code cleanup. The isolated saucer audio test
   passes, and no sample of a frozen process has been captured. Make the
   encounter repeatable, compare runs with audio enabled and disabled, and
   sample the live macOS process during a freeze before changing the mixer
   or game loop. Audio starving the game thread remains a hypothesis.

2. **Test the Ubuntu release binaries on a desktop.** Download the
   published bundle for each architecture and check playback and controls.
   Both architectures passed the packaged smoke tests on GitHub Actions.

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

7. **Port the SDL desktop build to Windows.** Reuse the framebuffer,
   SDL presentation and input, and the stereo synth. Start with the mono
   window and audio, then smoke-test side-by-side and anaglyph on Windows.
   Leave the Braille terminal adapter out of the Windows target.

   - Select Windows clock, sleep, and random services at link time through
     the existing four-function OS interface.
   - Move Unix headers out of `include/private/cbzn.h` into the files that
     use them. Preserve the CLI while separating console-width detection
     and deciding how to supply `getopt_long` on Windows.
   - Separate score persistence and player identity from score rules and
     display. Replace the `/var/tmp` path, Unix user lookup, `flock`, and
     `SIGHUP` handling in the Windows implementation.
   - Check compiler support for the audio queue’s `__atomic_*` operations
     if targeting MSVC. Keep the queue’s memory ordering intact.
   - Run the macOS binary gate after shared-code refactors. Verify packaging
     and launch on a Windows runner, then play-test input, resize, and
     audio on a Windows desktop.
