# cbzn User Guide

Play the 1980 vector tank game Battlezone in a native macOS window or a
Unicode Braille terminal. The macOS port also supports side-by-side stereo
and red/cyan anaglyph views.

<img src="_static/native-mono-gameplay.png" alt="cbzn native mono gameplay with an enemy tank and radar">

<p><a href="cbzn.6">Download the cbzn(6) manpage</a>.</p>

```{toctree}
:caption: Contents
:maxdepth: 2

getting-started
gameplay
theory
audio
ports
development
```

## About cbzn

cbzn is a vector tank game whose implementation descended from the Atari Battlezone game
originally released in 1980. This implementation builds on earlier ports,
with special acknowledgement to:

Version 1.0 in Fortran by Justin S. Revenaugh -- MIT (5/86)
C port and modifications by Todd W. Mummert -- CMU (12/90)

The objective is to drive a tank around a battlefield, use the radar to locate enemies,
and maneuver around obstacles while lining up shots. Free-drive mode lets you explore the
same world without losing a tank to enemy attacks.

All views share the same game simulation and framebuffer.
