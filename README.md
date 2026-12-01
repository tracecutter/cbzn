<!-- csym :: documentation rendered from source. -->
# cbzn

Play the 1980 vector tank game Battlezone in a native macOS window or a
Unicode Braille terminal. The macOS port also supports side-by-side stereo
and red/cyan anaglyph views.

<p align="center">
  <img src="docs/psym/assets/anava-designs.png" width="180" alt="Anava Designs logo">
</p>

<p align="center">
<a href="https://tracecutter.github.io/cbzn/"><img src="https://img.shields.io/badge/docs-User%20Guide-blue" alt="cbzn User Guide"></a>
<img src="https://img.shields.io/badge/language-C-blue" alt="Language: C">
<img src="https://img.shields.io/badge/platform-macOS%20%7C%20Linux-blue" alt="Platforms: macOS and Linux">
<a href="LICENSE"><img src="https://img.shields.io/badge/license-noncommercial-lightgrey" alt="License: noncommercial"></a>
</p>

![cbzn native mono gameplay with an enemy tank in the firing arc and the radar below](docs/psym/figures/native-mono-gameplay.png)

<details>
<summary><strong>Table of Contents</strong></summary>

- [Installation](#installation)
- [Quick Start](#quick-start)
- [About Cbzn](#about-cbzn)
- [Links](#links)

</details>

## Installation

To build and play from source, have GNU Make, a GCC-compatible C compiler,
and Python 3.11+ on your PATH. On macOS, builds also require Uncrustify,
and the native window requires Clang from the Apple Command Line Tools.

For development, npkg's `cfig` can inspect project metadata and build targets,
and `psym` regenerates the documentation. Both are optional for building and
playing. Make uses `cfig` when available and otherwise reads the manifest
with Python.

On macOS, install the Homebrew GCC and Uncrustify packages:

```sh
brew install gcc uncrustify
```

The macOS Makefile default looks for `gcc-15`. Set `GCC` if your compiler
uses a different executable name. The Linux terminal build defaults to `gcc`.

From the checkout, run `make init` to check the build tools. The default
build is native mono on macOS and terminal mono on Linux. Host builds put
launch links in `bin/`.

## Quick start

From the checkout, start with a free-drive session:

```sh
make build
bin/cbzn --play
```

Use **R/F** to move the left tread forward or backward and **O/K** for
the right tread. Use both treads together to drive straight, or opposite
directions to pivot. **Space** fires, **X** centers the controls, and **Q**
quits. In the terminal, a tread returns to neutral shortly after key
repeat stops.

Run `bin/cbzn` for a normal game or `bin/cbzn --help` to see the full
options and controls. On macOS, run `make anal` and then
`bin/cbzn-anaglyph --play` to try the red/cyan view.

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

## Links

- Docs: [cbzn User Guide](https://tracecutter.github.io/cbzn/)
- Manpage: [cbzn(6)](https://tracecutter.github.io/cbzn/cbzn.6)
- GitHub: [tracecutter/cbzn](https://github.com/tracecutter/cbzn)
- Author: [John Fogelin](https://github.com/tracecutter)
- [Original cabinet instructions](docs/psym/parts/cabinet_help.md)
- [License](LICENSE)
