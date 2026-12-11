# bindu.stories · YouTube films

Workspace for long-form (16:9) films for the bindu.stories YouTube channel. One folder per film.

## House style (taken from the Story 13 Doordarshan reel, dark cut, and the S7 reels)

- **Ground:** near-black. Artwork is white, built from dots and simple shapes. One accent colour, used rarely.
- **The dot:** the red bindu is in every frame. It travels from scene to scene and every cut happens on it. First and last frame hold it in the same place, so the film loops.
- **Header, top left:** small grey label, one big word, one sub line. It changes with the chapter, not with every sentence.
- **Captions:** two short lines, Roman Hinglish, each word lands as it is spoken, one accent word per line.
- **People:** halftone dot portraits that resolve out of a dot field. Name on one fixed label line. The dot becomes the full stop after the name.
- **Motion:** per-letter text rise behind a mask, objects pop and settle with little overshoot, real shutter blur, gentle camera push or pull around each cut (about a second from start to settle).
- **Text never sits on the picture.** Labels live on one fixed line above the captions.
- **Voice first:** scene lengths are cut to the recorded voiceover, never the other way round.
- **Other people's marks** are credited on screen once. No show stills or posters.

## Pipeline

1. `SCRIPT.md`: voiceover, scene list, sound notes.
2. Voiceover recorded by Rohit, dropped in `audio/`.
3. Word timings taken from the audio, scenes cut to them.
4. Film is one HTML canvas timeline, rendered frame by frame in headless Chromium, encoded with ffmpeg, voice and sound effects mixed in.
5. Stills of every scene and both sides of every cut are checked before the full render.

## Films

| # | Film | Status |
| --- | --- | --- |
| 01 | Doordarshan: ek student, do curve, pachaas saal | Script ready, waiting for voiceover |
