# Sixteen Points

A child draws a stag. The stag comes off the page and the child becomes a drawing.

**[Download the film · 25 seconds · 31 MB](https://raw.githubusercontent.com/bargerwb/sixteen-points/main/web/sixteen-points.mp4)** · [My nine prompts](PROMPTS.md) · [The brief](DIRECTION.md) · [Renderer](render.mm) · [Metal shaders](sun.metal)

[![A miniature stag touches a child's crayon drawing of a hand.](stills/touch.jpg)](https://raw.githubusercontent.com/bargerwb/sixteen-points/main/web/sixteen-points.mp4)

I gave GPT-6.3 Astra in Codex a written brief for an animated short. I asked for original geometry and animation, and left the rendering approach open. It wrote a little 3D renderer specifically for this shot. The film rendered locally on my MacBook.

The part I kept coming back to was the room. When the stag comes to life, the kid has to draw **everything**. That meant building the kitchen twice.

## Inside the renderer

[![A frame split between the underlying triangle mesh on the left and the finished film on the right.](stills/mesh.jpg)](https://raw.githubusercontent.com/bargerwb/sixteen-points/main/mesh-view.mp4)

[Download the 10-second mesh breakdown · 20 MB](https://raw.githubusercontent.com/bargerwb/sixteen-points/main/mesh-view.mp4) · [Compare the second and third cuts](stills/compare.jpg) · [Count all sixteen tips](stills/crown.jpg)

Start at frame 278, just under 12 seconds in. The camera sees the stag's head in three dimensions while its hind legs are still crayon. At that moment the scene submits 977,469 triangles per pass.

- [The crayon](marks.py) follows a path sampled at 96 Hz. Its pressure changes the shape of the [paper](vellum.h) and the sound of the [scratch](score.py#L140).
- [The stag](stag.cpp) has a function called [`escapeTime`](scene.cpp#L75). Each part gets a time to leave the page based on its position in the drawing. The eye goes first.
- [The solid kitchen](set.h) and [its drawn counterpart](kitchen.h) share a camera. A [Metal shader](sun.metal#L112) chooses which one to show at each pixel. The [sculpted hand](hands.cpp) has its own [drawn counterpart](paperhands.h).
- [C++ builds the scene](scene.cpp#L197). The [Objective-C++ render loop](render.mm) sends triangles through a shadow pass and a camera pass. A Metal compute kernel handles focus and color. Raw frames stream to FFmpeg. Python synthesizes the music and effects from noise, impulses and oscillators.

The main film is one continuous shot, 600 frames at 24 fps. The separate mesh clip cuts between two excerpts. I added that view for this repo so you can see the triangles under the materials.

## Run it locally

For playback, download or clone the repo and open [web/index.html](web/index.html) in a browser. It includes optional sound captions and a scene description. The [smaller MP4](web/sixteen-points-mobile.mp4) is 8.8 MB.

For rendering, use a Mac with Metal, Apple's Clang toolchain, Python 3 with venv, and FFmpeg with libx264 and ProRes support. Tested on Apple Silicon. Start in the repository root.

```sh
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt
python3 marks.py
./build
./frame 278 1280 stag.png
MESH_VIEW=1 ./frame 278 1280 triangles.png
```

For a quick cut with sound, run `python3 score.py` and then `./cut 960 preview.mp4`. For the mesh comparison, run `./breakdown`. It uses the included HD film for the shaded side and replaces `mesh-view.mp4`.

For the full render, run `./finish`. It samples at 3840 × 2160, writes a 1080p ProRes 4444 master with stereo PCM, and replaces the two web MP4s and poster. Allow at least 1.5 GB free. The master stays local.

The source here is the third cut, formatted for reading. The mesh view is off by default. I checked the normal render against the production build at frames 12, 278, 346, 399 and 578. All five matched pixel for pixel at 960 × 540 on the production Mac. The synthesized WAV matched byte for byte.
