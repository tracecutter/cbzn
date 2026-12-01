### Frame loop

The application reads input, advances objects, handles collisions and scoring,
and draws the next frame. The game code emits audio events and continuous
controls as the simulation runs. The presentation backend handles display
and input through the interfaces in `include/private/port/`.

| Source | Role |
|---|---|
| `src/app/` | Game loop, command-line parsing, and help |
| `src/game/` | Encounters, movement, explosions, and scores |
| `src/render/` | Object projection, cabinet and horizon graphics, and framebuffer drawing |
| `src/audio/` | Gameplay sound commands and audio synthesis |
| `src/port/` | Native macOS, terminal presentation, and POSIX services |

### Rendering

Drawing goes through a shared indexed-colour framebuffer. The terminal port
samples it into Braille cells. The Cocoa port presents the frame in AppKit.
Stereo builds draw a second eye view. The side-by-side view presents both
images separately, and the anaglyph view combines them in red and cyan.

### Audio

Game events and controls pass through the presentation interface. The macOS and
SDL backends queue commands for their audio render callbacks. The engine
synthesizes POKEY sequences and discrete-board effects, then mixes the result
with the stereo tank engine. AVFoundation plays the samples on macOS and
SDL plays them on Linux. The terminal backend is silent.
