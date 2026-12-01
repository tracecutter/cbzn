# Changelog

## Unreleased

- Build Ubuntu 26.04 bundles for x86-64 and ARM64 with terminal, windowed
  mono, side-by-side stereo, and red/cyan anaglyph. The Ubuntu windowed
  executables require the SDL3 runtime package, `libsdl3-0`.

## 0.2.4

- Added side-by-side stereo and red/cyan anaglyph views for Ubuntu SDL.
- Enabled stereo audio from the shared synthesizer in all SDL views.
- Added an opt-in frame timing report with median and p95 for each phase.
- Put the download-and-play instructions before the source build in the
  README and User Guide.

### Run on Linux

On Ubuntu 26.04, extract the matching Linux terminal bundle and run
`./terminal/mono/cbzn --play` from the extracted directory.

For the SDL window with stereo audio, build from a source checkout:

```sh
sudo apt install gcc libc6-dev make python3 pkg-config libsdl3-dev
make build TARGET=linux-sdl
bin/cbzn-sdl --play
```

For side-by-side, use `TARGET=linux-sdl-stereo` and launch
`bin/cbzn-sdl-stereo --play`. For red/cyan, use
`TARGET=linux-sdl-anaglyph` and launch `bin/cbzn-sdl-anaglyph --play`.

## 0.2.3

- Added an experimental Ubuntu 26.04 SDL3 windowed build with mono graphics,
  held tread controls, and a resizable window. Build it from source with
  `make build TARGET=linux-sdl`. Audio is silent in this port.
- Added native Ubuntu x86-64 CI coverage for building, testing, packaging, and
  playing the default terminal build.
- Clarified how to download and play binary bundles and how to build from
  source. Added the SDL port to the User Guide.

## 0.2.2

- Restored npkg's documentation Makefile routing. `make pub-docs` builds the
  Furo User Guide and psym manpage locally and publishes them to `gh-pages`.
- Added a visible README Links section with the User Guide and manpage.

## 0.2.1

- GitHub Pages now publishes the Furo User Guide, including gameplay imagery
  and the audio pipeline diagram, alongside the psym-generated manpage.
- The README links to the hosted User Guide and manpage.

## 0.2.0

- The port now launches as `cbzn`. Source builds expose host variants under
  `bin/`, with `bin/cbzn` pointing to the default host build.
- The macOS arm64 bundle includes native mono, stereo, anaglyph, and terminal
  builds, along with a getting-started guide and the inherited license notice.
- Source builds use `cproject.toml` for project metadata and targets. Python
  3.11+ can read the manifest when `cfig` is unavailable.
- The README, User Guide, and `cbzn(6)` now use psym. The README includes a
  gameplay screenshot, and the Furo guide includes an audio pipeline diagram.
- Modernized legacy C declarations and comments and added build-time formatting
  checks.

See [historical changes](docs/psym/parts/history/changelog) in the source tree
for the earlier port history.
