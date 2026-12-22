# Engine guide

Contents: scene file, coordinates, colours, camera and light, objects, terrain, recipes, film.json, speed, problems.

## Scene file

`#include "diorama.h"`, four callbacks, and `int main(int c,char**a){return diorama_main(c,a);}`.

| Callback | Job |
| --- | --- |
| `scene_setup()` | `W_MODE` (LAND or PLANET), `W_EXT`, `W_HMAX`, `W_FOG` |
| `scene_height(V p)` | terrain height, sampled once at start, so it cannot depend on time |
| `scene_color(p,h,slope,t,&em)` | ground colour; can depend on time; `*em` up to 1 makes it glow |
| `scene_frame(t)` | camera, light, sky, all objects, for this moment |

Every frame is worked out from `t` alone and frames render in parallel and out of order. Never keep state between frames and never use `rand()`. For repeatable randomness use `hs(i,k,0)`, which returns 0 to 1.

## Coordinates

- **LAND:** y is up, sea level is 0, the camera usually sits at z = 5 to 10 looking toward -z. `W_EXT` is half the terrain width. Beyond it is open sea fading into the sky.
- **PLANET:** radius 1 at the origin, up is away from the centre. `scene_height` receives a unit direction and returns height above the surface.
- `W_HMAX` must be higher than the tallest terrain or peaks get cut off flat. Setting it much too high slows the render.

## Colours

Always `hex(0xRRGGBB)`. Blend with `mx(a,b,0..1)`. The house palette: sand FFE3A1, grass 35C27A, rock 9C8BEA, dark rock 5A4A9A, leaves 0E8A55 and 18A866, accents FF4A1C and FFC42E, sea 2B45FF to 5FC7FF, skies FFA8C5 7CC9FF BFAEFF 7F8CF0 FFCF8A 5B4B9E. Change `SEA_DEEP`, `SEA_SHALLOW`, `SKY`, `SKY_LOW` at any time. In LAND, `SKY_LOW` is the horizon, and distant ground fades into it.

## Camera and light

- `static const CamKey K[]={{t,{eye},{target},fov,shx,shy},...}; CAMERA(K,t);` gives a smooth path that never overshoots. Two keys close together make a hold.
- `SHX`, `SHY` slide the picture in 1080p pixels. `SHX=300` puts the target right of centre and frees the left for text.
- `curve(T,Y,n,t)` is the same smoothing for any single value.
- `shake(px,t)` after `CAMERA`. Hits: `34*exp(-(t-t0)*2.2)`.
- `SUN_DIR` points toward the light. When the camera orbits, use `light_from_camera(.5,.72,.62)` instead, so the visible side is always lit.
- `sun_at(px,py,distance,radius_px,colour)` draws a sun at a screen position. Things closer than `distance` pass in front.

## Objects (call every frame)

| Call | Use |
| --- | --- |
| `ball(c,r,col,em)` | drops, puffs, leaves, beads |
| `cone(a,b,ra,rb,col,em)` | tapered capsule: trunks, limbs, rain, rockets, arrows, streaks |
| `box(c,hx,hy,hz,yaw,col,em)`, `box_axes(...)` | buildings, crates, signs |
| `cloud(c,right,up,size,col,grow,t,seed)` | `grow` 0 to 1 inflates it |
| `tree(base,up,s,leaf)`, `pine(...)`, `house(base,up,s,yaw,wall,roof)` | set dressing |
| `ground(x,z)`, `ground_dir(d)` | a point on the surface to stand things on |

`em` is glow: 0 normal, about .4 for soft bright things such as cloud and snow, 1 for lava, light and rays. Set `SHADOW=0` before small particles and `SHADOW=1` after.

## Recipes

**Particles.** Each one is a formula with its own birth time:
```c
SHADOW=0;for(int i=0;i<300;i++){float t0=3+i*.012f,u=(t-t0)/1.8f;if(u<=0||u>=1)continue;
 V a=ground(x0+hs(i,1,0),z0+hs(i,2,0));float r=.02f*ss(0,.15f,u)*(1-ss(.85f,1,u));  /* fade in and out by size */
 ball(add(a,v(0,1.2f*u,0)),r,hex(0xEAF8FF),.7f);}
```
**Rain:** `cone(p,add(p,v(0,.10f,0)),.013f,.002f,...)`, thick end first. Strings of separate balls look like beads.
**Thrown things:** `p0 + v0*a - v(0,g*a*a,0)` with `a=t-t0`, g about 1.9; stop when below `hland`.
**Arrivals:** multiply size by `pop((t-t0)/.35f)` and stagger `t0` by about .05 for each item.
**A front that advances** (lava, river, city lights, spreading snow): in `scene_color`, compare the distance along the path with `(t-t0)*speed`.
**Snow line, seasons, flooding:** move the height thresholds in `scene_color` with `t`.
**Travelling beads:** `u=fmodf(i/16.f+t*.3f,1)` along a path of points.
**Land rising from the sea:** animate `W_GROW` from 0 to 1.
**Cutaway:** drop the terrain along a line in `scene_height` to make a cliff facing the camera, and colour its layers by height with `W_WATER=0`.
**Scatter:** loop over many candidates, test `hland` and noise, skip the unsuitable ones. Leave gaps for the action.

## film.json

- `captions`: `in`, `out`, `heading` (text, or a list of lines), `body` (list of lines), optional `size`, `body_size`, `x`, `y`, `color`, `dot_color`. A heading's final full stop is drawn as a coloured dot. Use `#FFFDF6` text on dark skies. Text shrinks to fit `text_width` (720 by default).
- `sections`: `t` and `mood`: question, rise, gather, fall, flow, tense, burst, calm, end. The melody follows the mood.
- `beds`: waves, wind, rain, stream, rumble, fire, with `from`, `to`, `db` (-22 is present, -32 is faint).
- `sfx`: whoosh, thump, boom, drop, pop, tick, with `t` and `db`. Two to five per film is plenty.
- `files`: the person's own voiceover or music, with `t`, `db` and `"duck": true` to lower the music beneath it. When there is a voiceover, time the captions and beats to it.
- 96 BPM makes a bar 2.5 seconds. Beats that change on multiples of 1.25 feel in time.

## Speed

About 1 to 2 seconds of computing per 1080p frame per core. Cost grows with sky-to-ground grazing views and objects overlapping on screen, not much with total objects. 30 fps is the default because 60 doubles the wait. For a draft, set width 960 and height 540.

## Problems

| What you see | Fix |
| --- | --- |
| Peaks cut off flat | raise `W_HMAX` |
| Straight cliff in the sea | a hard `if` in `scene_height`; fade with `ss()` instead |
| A face or odd shape in the terrain | change the noise offset or turn the camera |
| Contour-line colour bands | add noise jitter to the thresholds |
| Washed-out picture | raise `W_FOG` |
| Everything dark | the camera is behind the light: `light_from_camera` |
| Things flicker or jump | state or `rand()` in the scene; use `t` and `hs()` |
| "too many objects overlap" | fewer or smaller particles in that spot |
| Text hard to read | raise `SHX`, move clouds, or set a contrasting `color` |
