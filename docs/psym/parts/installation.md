If you downloaded a matching binary bundle, go straight to Quick Start.
The tools below are for building from a source checkout.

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

### Optional Ubuntu window

On Ubuntu 26.04, install the SDL3 development package and build the windowed target:

```sh
sudo apt install libsdl3-dev pkg-config
make build TARGET=linux-sdl
bin/cbzn-sdl --play
```

The windowed target is a source build with mono graphics and silent audio.
Hold **R/F** for the left tread and **O/K** for the right tread. Press
**Space** to fire, **P** to pause, or **Esc** to quit. The default Linux
build and binary bundle use the terminal.
