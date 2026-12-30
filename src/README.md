# ICG 2026 HW4 - Animation with geometry shaders

A 30 second silent comedy (no subtitles). A student with 59.4 points despairs, takes a deep breath and calls the
professor in E405. He is refused, everything goes dark, he catches fire, turns into a missile and blows up an office of his own building ... but it is E404,
next door (that colleague is on a business trip). The professor comes out of E405 to see what happened: next target.

## Build (Windows: MinGW-w64 / w64devkit, macOS: Xcode command line tools, CMake)

```
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
```

If the first `cmake` command reports that `CompilerIdC/a.exe` cannot be read, the virus scanner was still checking
that file: run the same command again.

## Run

| command | result |
|---|---|
| `build/ICG_2026_HW4.exe` | plays the film in a window (macOS / Linux: the same commands without `.exe`) |
| `build/ICG_2026_HW4.exe --record film.mp4` | renders all 1800 frames to a 1920x1080, 60 fps video (macOS / Linux: `ffmpeg` must be installed) |
| `build/ICG_2026_HW4.exe --shots 1.5,20,26 folder` | saves single frames as .bmp (the folder must exist) |

Keys: `SPACE` pause, `LEFT` / `RIGHT` seek 1 s, `,` / `.` previous / next frame, `R` restart, `ESC` quit.

The program reads `shaders/` and `asset/` from the source folder, so keep that folder in place after building.
OpenGL 3.3 is required.

## Files

| file | content |
|---|---|
| `main.cpp` | window, keyboard, recording |
| `story.cpp` | the timeline: one function per shot (camera, poses, effects) |
| `header/mesh.h` | procedural modelling (all models are made in code) |
| `header/character.h` | student, professors (two bone IK), missile |
| `header/stage.h` | roof, corridor, office |
| `header/renderer.h` | shadow map, toon shading, bloom, post effects |
| `video_writer.cpp` | mp4 output with Windows Media Foundation, or with ffmpeg on macOS / Linux |
| `tools/make_textures.py` | draws the faces, the exam paper, the phone screens and the signs (Python + Pillow, optional) |

## Geometry shaders

| shader | input -> output | effect |
|---|---|---|
| `object.geom` | triangle -> triangle | cartoon outline: back faces become an enlarged black hull |
| `morph.geom` | triangle -> tetrahedron | student dissolves into whirling pieces, missile assembles |
| `shatter.geom` | triangle -> prism (8 triangles) | the wall gets a thickness, breaks and falls |
| `flame.geom` | triangle -> strip of 10 triangles | burning body, eyes, hair and rocket engine |
| `puff.geom` | point -> quad | cartoon smoke, dust, explosion |
| `streak.geom` | point -> diamond | sparks, speed lines, sweat, spilled tea |
| `wind.geom` | point -> curled ribbon | the wind of Hsinchu |
| `leaf.geom` | point -> 2 bent quads | leaves and flying exam papers |
