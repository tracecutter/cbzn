# Ports

## macOS

AppKit presents the mono, side-by-side stereo, and red/cyan anaglyph
views. Side-by-side stereo puts the left eye on the left and the
gameplay-authoritative right eye on the right. On a single display the
stereo window starts at a logical 2000 by 700 and can be resized.
On an extended desktop it can use the first non-main display for
aspect-correct half-width side-by-side output.

Held keyboard controls drive the treads. The arrow keys switch to the
proportional virtual joystick, and Command-R redraws. AVFoundation
requests sample buffers from the audio engine.

## Terminal

The terminal port samples the framebuffer into Unicode Braille cells and
sends cells that changed. It recalculates sample boundaries on resize and
letterboxes the view to preserve its aspect ratio. A UTF-8 terminal of
120 columns by 42 rows gives a good level of detail.

The terminal infers tread release when key autorepeat stops. X centers
the controls immediately, and Control-L requests a redraw. The terminal
port has no audio output.

## POSIX services

The native macOS and terminal builds share these POSIX services. The
services interface supplies monotonic time in microseconds, sleeping,
and pseudorandom numbers. The presentation interface separately covers
display startup, frame presentation, control position, input, and audio.

Both interfaces live under include/private/port/. An embedded port can
provide its own implementations. The legacy score-file locking and MOTD
pager are desktop services to account for on a filesystem-free target.
