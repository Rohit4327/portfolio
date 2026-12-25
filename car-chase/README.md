# VELENO

[![A green saloon in mid air over a roadblock, against a low sun](stills/jump.jpg)](veleno_web.mp4)

**[Watch the film](veleno_web.mp4)** (5:00, web version, 47 MB)

A five minute car chase film made entirely in C++. One acid green saloon, far too many pursuers, and an Italian old town that is having a very bad day.

There is no game engine, no video editor and no generated footage. The program builds the town, simulates the cars and crashes, traces the light for all 7,200 frames, and synthesises the engines and impacts. The electronic score was played by an open source music model running on the same machine, then arranged and mixed to the cut in C++.

| | |
| --- | --- |
| ![A pursuer flies over the fruit crates in the market](stills/market.jpg) | ![An SUV rams the car along the river](stills/riverside.jpg) |
| ![Five identical cars drift around a statue, seen from above](stills/piazza.jpg) | ![A pursuer flips over a fountain](stills/fountain.jpg) |
| ![An SUV loses a wheel as it jumps a flight of steps](stills/stairs.jpg) | ![An SUV rolls through the air above the car in a road tunnel](stills/tunnel.jpg) |
| ![An SUV flies over the car in front of an explosion](stills/blast.jpg) | ![The green car leads its double down a cypress avenue at sunset](stills/hills.jpg) |

These are frames from the film, not retouched.

## How it works

| Part | Files | What it does |
| --- | --- | --- |
| Renderer | `render.*`, `texture.*`, `model.*` | Path tracer on Embree with sun, sky, lamps, fire light, glass, wet ground, haze, motion blur and depth of field, cleaned up by Open Image Denoise |
| Lens and grade | `post.cpp`, `title.cpp` | Sharpening, bloom, flare, streaks, film curve, colour grade, grain, lettering, number plates |
| Sets | `city.*`, `works.cpp` | Old town, market street, piazza, river quays, stairs, road tunnel and hill road, all placed by code |
| Cars | `vehicle.*`, `drive.cpp`, `phys.*`, `damage.cpp` | Real bodies on four springs with limited grip, so weight, lean, slides and landings come out of the physics. Jolt Physics handles the wrecks. Panels fold and glass breaks where the car was hit |
| People | `people.*` | Pedestrians and the rider |
| Camera | `camera.cpp`, `rigs.h` | Hand held, tracking arm, bolted mount, drone: each one lags, buzzes and gets knocked the way the real thing would |
| Shots | `shots.cpp`, `shots2.cpp`, `sim.*`, `film.*` | 120 shots and four credit cards: blocking, stunts, smoke, sparks, spray, embers, debris, explosions |
| Audit | `audit.cpp` | Measures every shot: grip, slides, wheels off the road, cars inside things, crashes without a hit, and how much the camera moves |
| Sound | `sound.*`, `fx.cpp`, `audio.*`, `dsp.h` | Engines, tyres, impacts, glass, water and ambience, all synthesised and heard from the camera's position |
| Score | `score.cpp`, `music/` | Cuts the takes to the film's bars, matches their tone, and writes the joins, builds, silences and slow motion |
| Final edit | `cut.cpp` | Checks every frame, balances the contrast of every shot, joins picture and sound, builds the breakdown reel |

Picture: 24 frames a second, 2.39:1, traced at 1440 x 603 with 4 samples a pixel plus what earlier frames already know, denoised, sharpened and enlarged to 1920 x 804. A frame takes about five seconds on a four core server processor without a graphics card, so the whole film takes about ten hours.

## Build

You need a C++20 compiler, Ninja, FFmpeg, [Embree 4](https://www.embree.org), [Open Image Denoise 2](https://www.openimagedenoise.org), oneTBB, libjpeg-turbo, the stb headers, [Jolt Physics](https://github.com/jrouwe/JoltPhysics), [cgltf](https://github.com/jkuhlmann/cgltf) and [ufbx](https://github.com/ufbx/ufbx).

```bash
export ENVDIR=/path/to/libraries   # include/ and lib/ with Embree, Open Image Denoise and oneTBB
export OUT=/path/to/build          # where the programs go
export CGLTF=/path/to/cgltf UFBX=/path/to/ufbx
export JOLT=/path/to/JoltPhysics JOLTLIB=/path/to/libJolt.a
sh src/build.sh
```

## Assets

The film uses about 680 MB of freely licensed models, surfaces and skies. `assets.txt` lists every one:

```bash
aria2c -i assets.txt -d data -x 4
```

Add `BebasNeue-Regular.ttf` in `data/font`, install the Inter font, and clone [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox) for the people. Then point the program at both:

```bash
export CHASE_DATA=$PWD/data ROCKETBOX=/path/to/Microsoft-Rocketbox
```

Authors and licences are in [CREDITS.md](CREDITS.md).

## Make the film

List the shots, or look at stills from a few of them:

```bash
$OUT/film list
```

```bash
$OUT/film sheet stills.jpg -w 640 -n 3 a7 p4 t5
```

Render every frame. It skips finished frames, so you can stop and start it freely:

```bash
$OUT/film shoot frames -w 1440 -ow 1920 -spp 4 '*'
```

Check the physics and the camera of every shot in half a minute, without tracing any light:

```bash
CHASE_DRY=1 $OUT/film audit
```

The score needs its takes first. Each of the seven files in `music/` is a request for [ACE-Step 1.5](https://huggingface.co/ACE-Music/Ace-Step1.5) that already holds the plan its language model wrote, so only the sound is left to make. Play them with the `ace-synth` program of [acestep.cpp](https://github.com/ServeurpersoCom/acestep.cpp) and put the results in `data/music` as 48 kHz, 24 bit WAV files under the same names. Then make the sound:

```bash
$OUT/sound tracks tracks.bin && $OUT/sound mix tracks.bin mix.wav
```

Check the frames and assemble the film:

```bash
$OUT/cut check frames && $OUT/cut make frames mix.wav veleno.mp4
```

Take a few shots apart into geometry, colour, raw light and clean light, and wipe through the layers:

```bash
$OUT/film layers layers -w 1440 -ow 1920 -spp 4 m3 b10
```

```bash
$OUT/cut peel frames layers mix breakdown.mp4 m3 b10
```

The breakdown needs the separate sound tracks, so mix them first with `$OUT/sound mix tracks.bin mix.wav stems`.
