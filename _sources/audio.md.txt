# Audio

The game sends one-shot events and continuous controls through the
presentation interface. On macOS, the backend queues them for the audio
render callback. The callback drains the commands, synthesizes POKEY
sequences and discrete-board effects, and mixes stereo sample buffers
for AVFoundation.

Left and right tank treads drive separate engine voices. The engine
models the cabinet's rev ramp inside each voice. Missile and saucer
controls set their audible levels as the simulation runs. The synthesis
is generated at runtime from oscillator state and effect data.

```{graphviz} audio_pipeline.dot
:alt: Gameplay audio commands, synthesis and stereo output
```
