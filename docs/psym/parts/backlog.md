## Backlog

1. **Diagnose the intermittent saucer freeze.** The world and input froze
   twice while firing at or hitting a saucer, and audio kept playing.
   Similar freezes predate the code cleanup. The isolated saucer audio test
   passes, and no sample of a frozen process has been captured. Make the
   encounter repeatable, compare runs with audio enabled and disabled, and
   sample the live macOS process during a freeze before changing the mixer
   or game loop. Audio starving the game thread remains a hypothesis.

2. **Confirm the Ubuntu terminal workflow on GitHub Actions.** Ubuntu 26.04
   arm64 passed preflight and a packaged gameplay smoke test in a UTF-8
   pseudo-terminal using only GCC, Make, and Python. The workflow also
   exercises movement, firing, quit, and terminal restoration. Confirm
   its first hosted run and do a manual controls pass. This can proceed
   while waiting for a saucer freeze to reproduce.

3. **Complete source and research attribution.** Before the next public
   release, record video titles, creators, URLs, and relevant timestamps.
   Identify the schematic sheets and revisions, source repositories and
   revisions, relevant files, and applicable notices. Explain how each
   source informed CBZN and distinguish Atari material, earlier ports,
   and original contributions.

4. **Add a native Ubuntu graphics port.** Start with mono presentation and
   keyboard input through the existing port interfaces. Decide the window
   and audio dependencies once the terminal baseline is verified. Exercise
   startup, controls, resizing, and shutdown before extending the port to
   audio and stereo views.

5. **Triage `reference/`.** Inventory the local research material, group
   useful files by purpose, and record provenance for sources worth
   citing. Review duplicates and obsolete captures before removing anything.
