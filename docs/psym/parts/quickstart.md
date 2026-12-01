### Download and play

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

If there is no bundle for your system, build from source.

### Build from source

From a source checkout, build the host default and start a free-drive
session:

```sh
make build
bin/cbzn --play
```

### Controls

Use **R/F** to move the left tread forward or backward and **O/K** for
the right tread. Use both treads together to drive straight, or opposite
directions to pivot. **Space** fires, **X** centers the controls, and **Q**
quits. In the terminal, a tread returns to neutral shortly after key
repeat stops.

Leave off `--play` for a normal game, or pass `--help` to the executable
for its full options and controls. To build the red/cyan view from a
macOS checkout, run `make anal`, then `bin/cbzn-anaglyph --play`.
