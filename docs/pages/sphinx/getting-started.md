# Getting started

## Installation

To build and play from source, have GNU Make, a GCC-compatible C compiler,
Python 3.11+, and Uncrustify on your PATH. On macOS, the native window also
requires Clang from the Apple Command Line Tools.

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
