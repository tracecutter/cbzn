# Theory of operation

## Architecture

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

Game events and controls pass through the presentation interface. On macOS,
the backend queues commands for the audio render callback. The engine
synthesizes POKEY sequences and discrete-board effects, then mixes the result
with the stereo tank engine before sending it to AVFoundation. The terminal
backend is silent.

## Cabinet and world rendering

The cabinet and world share a 1000 by 700 indexed-colour framebuffer.
World objects are projected from the player's viewpoint, while this
module draws the dashboard, radar, crosshairs, and backdrop. The sky and
horizon use zero stereo disparity. Near world geometry approaches the
dashboard disparity and is capped at that plane.

Cabinet rectangles, text, and tank indicators also carry semantic data
for the presentation backend. The native vector view draws the full
cabinet, while the terminal can translate structural rectangles into
character borders. Text uses the vendored Hershey Simplex stroke data
in the graphical view, and the terminal retains the original characters.
