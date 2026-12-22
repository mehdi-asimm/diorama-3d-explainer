# Diorama 3D Explainer

A skill for Claude that turns any topic into a short 3D explainer video in a bright, toy-like world. Everything is drawn from code. No Blender, no 3D software and no graphics card needed.

![A small toy island. Smoke rises from its volcano, the sky turns orange, and it erupts.](media/volcano.gif)

*"Why do volcanoes erupt?", made with this skill. The real videos are 1080p with music and sound effects.*

## Install

```bash
npx skills add mehdi-asimm/diorama-3d-explainer
```

Or download this repository and copy `skills/diorama-3d-explainer` into your skills folder (`~/.claude/skills/` for Claude Code).

It needs `gcc`, `ffmpeg`, and Python with `numpy`, `scipy` and `pillow`.

## Use

A topic is enough:

> Make a 20-second 3D explainer video about how bees make honey in the diorama style.

A vertical Short:

> Make a vertical 15-second 3D explainer about why the sea is salty for YouTube Shorts. Start with a surprising question.

With more control:

> Make a 20-second 3D explainer about how a dam makes electricity, for children. Set it in a mountain valley, as a full landscape, not a globe. Show me preview pictures before you render it.

More are in [prompts.md](skills/diorama-3d-explainer/references/prompts.md).

## What you get

- An MP4, 1920x1080 at 30 fps by default, or 1080x1920 for Shorts, Reels and TikTok
- Two kinds of world: a landscape to fly through, or a tiny planet
- One smooth camera flight, with captions timed to the action
- Original music and sound effects, made by the engine

Rendering runs on the processor and takes minutes, not seconds. The 10-second volcano film is estimated at about 6 minutes on two processor cores.

## Try the example yourself

```bash
cd skills/diorama-3d-explainer
mkdir -p ../../volcano
cp examples/volcano.c ../../volcano/scene.c
cp examples/volcano.film.json ../../volcano/film.json
python3 engine/make.py ../../volcano check
python3 engine/make.py ../../volcano preview   # 9 pictures in seconds
python3 engine/make.py ../../volcano render    # the slow part
python3 engine/make.py ../../volcano finish    # captions and sound
```

The film is saved as `volcano/out/film.mp4`.

## What it can't do well

Realistic people, faces, cloth and detailed machines. It is best with landscapes, nature, buildings and simple objects.

## Licence

The code is under the [MIT licence](LICENSE). The Archivo font keeps its own licence, the [SIL Open Font License 1.1](skills/diorama-3d-explainer/assets/fonts/Archivo-LICENSE.txt).

Made with Claude.
