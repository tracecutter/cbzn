Download a `.tar.gz` bundle for your operating system and CPU from
[GitHub Releases](https://github.com/tracecutter/cbzn/releases). Extract it
and open a terminal in the extracted directory.

| View | Run from the extracted directory |
| --- | --- |
| Terminal | `./terminal/mono/cbzn --play` |
| Windowed mono | `./native/mono/cbzn --play` |
| Side-by-side stereo | `./native/stereo/cbzn --play` |
| Red/cyan anaglyph | `./native/anaglyph/cbzn --play` |

For the windowed views on Ubuntu 26.04, install the SDL runtime with
`sudo apt install libsdl3-0`. If your bundle lacks a view, or if you use
another Linux distribution, see **Build from source** below.
