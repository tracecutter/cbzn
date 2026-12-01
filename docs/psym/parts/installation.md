To build from source, have GNU Make, a GCC-compatible C compiler, Python 3,
Uncrustify, and npkg's `cfig` on your PATH. On macOS, the native window also
requires Clang from the Apple Command Line Tools.

On macOS, install the Homebrew GCC and Uncrustify packages:

```sh
brew install gcc uncrustify
```

The macOS Makefile default looks for `gcc-15`. Set `GCC` if your compiler
uses a different executable name. The Linux terminal build defaults to `gcc`.

From the checkout, run `make init` to check the build tools. The default
build is native mono on macOS and terminal mono on Linux. Host builds put
launch links in `bin/`.
