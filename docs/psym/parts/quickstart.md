Open [GitHub Releases](https://github.com/tracecutter/cbzn/releases) and
download the `.tar.gz` binary bundle matching your operating system and
CPU. Extract it, then open a terminal in the extracted directory. A
matching bundle is ready to run without compiling.

On macOS, start with the native mono view:

```sh
./native/mono/cbzn --play
```

The macOS bundle also includes `./native/stereo/cbzn`,
`./native/anaglyph/cbzn`, and `./terminal/mono/cbzn`. If the release
offers a Linux bundle for your CPU, start its terminal view with:

```sh
./terminal/mono/cbzn --play
```

If there is no bundle for your system, use the build instructions below.
