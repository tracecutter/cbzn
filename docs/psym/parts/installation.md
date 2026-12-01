To build and play from source, have GNU Make, a GCC-compatible C compiler,
and Python 3.11+ on your PATH. On macOS, builds also require Uncrustify,
and the native window requires Clang from the Apple Command Line Tools.

On macOS, install the Homebrew GCC and Uncrustify packages:

```sh
brew install gcc uncrustify
```

The macOS Makefile default looks for `gcc-15`. Set `GCC` if your compiler
uses a different executable name. The Linux terminal build defaults to `gcc`.

From the checkout, run `make init` to check the build tools. Then build the
host default and start a free-drive session:

```sh
make build
bin/cbzn --play
```

The default is native mono on macOS and terminal mono on Linux. Host
builds put launch links in `bin/`. On macOS, run `make anal` followed by
`bin/cbzn-anaglyph --play` for the red/cyan view.

### Optional Ubuntu window

On Ubuntu 26.04, install the SDL3 development package and build the windowed target:

```sh
sudo apt install libsdl3-dev pkg-config
make build TARGET=linux-sdl
bin/cbzn-sdl --play
```

To build and run the side-by-side or red/cyan view, choose the matching target:

```sh
make build TARGET=linux-sdl-stereo
bin/cbzn-sdl-stereo --play

make build TARGET=linux-sdl-anaglyph
bin/cbzn-sdl-anaglyph --play
```

Side-by-side puts the left eye on the left and preserves each eye's aspect
ratio as the window resizes. Anaglyph uses red over the left eye and cyan
over the right. The SDL views are source builds with stereo audio.
The default Linux build and binary bundle use the terminal.

For development, npkg's `cfig` can inspect project metadata and build targets,
and `psym` regenerates the documentation. Both are optional for building and
playing. Make uses `cfig` when available and otherwise reads the manifest
with Python.
