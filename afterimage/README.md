# Afterimage

A 64-second Windows x64 intro in 9,728 bytes. Four ray-marched scenes share a 120 BPM clock with a synthesized stereo score.

![Four scenes from Afterimage](Scenes.jpg)

[Windows executable](Afterimage.exe) · [Full recording](Afterimage.mp4) · [16-second phone cut](Afterimage-phone.mp4)

Run the executable on Windows with an OpenGL 2.1 compatibility driver and an audio output. Press Esc to quit. The previews were rendered on macOS. Native Windows playback has yet to be verified.

The Windows entry point is in intro.c, the synthesizer in score.c, and the fragment shader in world.frag. shader.h embeds that shader in the executable.
