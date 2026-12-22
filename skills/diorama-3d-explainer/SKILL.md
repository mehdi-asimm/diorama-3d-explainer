---
name: diorama-3d-explainer
description: Make stylized 3D explainer videos (MP4) in a toy-like diorama look, rendered entirely from code with no 3D software. Bright landscapes or a tiny planet, puffy clouds, rounded trees, smooth camera flights, bold captions, original music. Use whenever someone wants a 3D animated explainer, a "tiny planet" or "little world" animation, a clay or toy style 3D video, a how-it-works or science or nature or geography or history or business process video in 3D, or asks for "the same style as the water cycle / volcano video", even if they never say "diorama". Not for photoreal product films, flat 2D motion graphics, or editing footage.
---

# Diorama 3D explainer

Turn any topic into a short film that shows it happening inside a small, bright, handmade-looking world. The bundled engine is a CPU ray tracer: write one C scene file and one JSON file, run one command, get an MP4 with captions and sound.

The person asking often has no idea what to specify. A topic alone is enough. Choose the rest, and say in one line what you chose.

## What makes these films work

- **The world acts out the sentence.** If a caption says "water rises", water rises on screen at that moment. A pretty landscape with text over it is the main way this goes wrong.
- **One idea per beat.** Three to six beats of 3 to 4 seconds. A viewer reads about 3 words a second while also watching.
- **One unbroken camera flight.** Wide, close, wide. The camera arrives as the action starts.
- **Colour carries the mood.** Change the sky at each beat, so a contact sheet reads as chapters.
- **Text gets its own space.** The subject sits in the right two thirds and the left third stays calm.

## Workflow

Paths below are relative to this skill's folder. Work in a project folder outside it.

1. **Get the facts right.** Look up any number, date or claim that will appear on screen, and note where it came from. When a picture simplifies something (visible vapour, a cutaway), let the caption stay true.
2. **Choose the world.**
   - `LAND` for a landscape to travel through: volcanoes, rivers, cities, farms, coasts, history, most business metaphors.
   - `PLANET` for whole-world ideas: climate, trade routes, seasons, time zones, migration, internet cables.
   If the person asks for "a world" without more detail, use `LAND`; a globe is not the default.
3. **Write the storyboard** as a table before any code: time, caption, what happens, what causes it, camera, sky, sound. `references/storyboard.md` has the structure and a worked example.
4. **Set up the project:**
   ```bash
   mkdir -p PROJECT && cp templates/land.c PROJECT/scene.c && cp templates/film.json PROJECT/film.json   # or planet.c
   python3 engine/make.py PROJECT check
   ```
   Needs `gcc`, `ffmpeg`, and Python with `numpy scipy pillow`.
5. **Build in this order, previewing each time:** terrain and colours, camera, the action for each beat, then captions. Read `references/engine.md` before writing the scene. `examples/volcano.c` is a complete film to borrow from.
   ```bash
   python3 engine/make.py PROJECT preview          # 9 moments on one sheet
   python3 engine/make.py PROJECT preview 3.2 6.1  # chosen moments; single frames land in out/still_*.jpg
   ```
   Look at the pictures every time. Previews take seconds and a full render takes minutes, so all the looking happens before the render.
6. **Open two or three single frames at full size** before rendering, at the busiest moments. Problems such as beads instead of raindrops do not show on a small sheet.
7. **Render, then finish:**
   ```bash
   python3 engine/make.py PROJECT render    # slow; use the time printed by check
   python3 engine/make.py PROJECT finish    # captions and sound, under a minute
   ```
   If a render is likely to outlast the command limit, run it in the background and continue with `render --resume`. To change one moment, use `render --from 9 --to 13`. Caption, music and timing fixes need only `finish`.
8. **Check** `out/sheet.jpg` against the list below, fix, and deliver `out/film.mp4`.

## Before delivering

- Each caption is acted out on screen while it is up, and the action has a visible cause.
- No text over busy scenery, clouds or a horizon line that makes it hard to read.
- The subject is large: it fills at least half the frame height in its key shot.
- Nothing accidental: faces in the terrain, straight cut edges, floating trees, objects popping in or out, long empty stretches.
- `check` prints no caption warnings.
- On-screen facts match their sources.

Audio can be measured but not heard, so say that and ask the person to listen once. Mention any simplification in the science.

## Defaults

20 seconds, 1920x1080, 30 fps, 96 BPM, captions in the language the person writes in. For Shorts, Reels or TikTok set width 1080, height 1920: move the subject to the lower two thirds (`SHX=0`, positive `SHY`) and keep text at the top. For non-Latin scripts set `"fonts": {"heading": "file.ttf", "body": "file.ttf"}` in film.json, because the bundled font covers Latin only.

## What it cannot do well

Realistic people, faces, cloth, and detailed machinery. The engine has balls, tapered capsules, boxes and terrain, so characters are simple toy figures at best, and fights or dancing need a joint system it does not have. Say so early and offer a version told with objects, terrain and particles.

## Helping someone who is new to this

When the request is vague, or they ask what to type, share a few prompts from `references/prompts.md` filled in with their topic.
