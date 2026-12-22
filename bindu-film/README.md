# Bindu brand film

28 seconds, 24 fps, in 16:9 (1920x1080) and 9:16 (1080x1920). One script draws both shapes. The finished MP4s are about 48 MB each, so they are not in this repository.

## Files

| File | Does |
|---|---|
| `film.py` | The whole film: one function per scene, timeline table `TL` near the end |
| `audio.py` | Score, sound effects, mix to -14 LUFS. Cuts one recorded take into lines and places them (`CUT`) |
| `audio_kokoro.py` | The first version, with a free synthetic voice placed by `AT` |
| `vo.py` | Voice lines (edit the list `L`) |
| `fetch.py`, `plates.py`, `mattes.py` | Download the photos, build the launch background and its foreground smoke |
| `render.sh`, `enc.sh`, `qa.py` | Render, encode, and check contact sheets and flash safety |

## Rebuild

Needs `skia-python opencv-python numpy scipy soundfile pyloudnorm kokoro-onnx pillow`, plus ffmpeg and libegl1.

1. `python3 fetch.py`, then save the [manuscript print file](https://openaccess-cdn.clevelandart.org/1932.119/1932.119_print.jpg) as `img/ms_print.jpg`.
2. Download the two archive.org films and the NASA reel into `dl/`, then cut them:

```bash
ffmpeg -ss 3295.2 -t 8 -i dl/nasa_m.mp4 -vf fps=24 -q:v 2 plate/%04d.jpg
c(){ mkdir -p clips/$4; ffmpeg -ss $2 -t $3 -i dl/$1.mp4 -vf "fps=24,scale=960:720,crop=960:540" -q:v 2 clips/$4/%03d.jpg; }
c learn 98 1.6 case & c learn 186 1.6 pick & c learn 233 1.6 set & c learn 265 1.4 six & c print 390 1.4 rolls & c print 530 1.4 keys & c print 595 1.4 hand & c print 517.4 1.4 press & c learn 445.5 1.4 case2 &
wait
```

3. `python3 plates.py && python3 mattes.py`
4. Put static weights of Bricolage Grotesque next to the scripts as `BG500.ttf` to `BG800.ttf`, the Sonic Pi `tabla_*.flac` samples in `tabla/`, and the Kokoro model files in `dl/`.
5. Voice and mix: put your take in `vo/take.wav` and run `python3 audio.py`. For the free voice instead: `python3 vo.py hm_omega && python3 audio_kokoro.py hm_omega`
6. `./render.sh h && ./enc.sh h film-16x9.mp4`, and the same with `v` for the Reel.

## Change the voice

Save the new take as `vo/take.wav` (48 kHz mono). In `audio.py`, set each row of `CUT` to the start and end of a line in the take, and the time it should start in the film. Run `python3 audio.py`, then `enc.sh`. The picture does not need to be rendered again.

Sources and licences are in [CREDITS.md](CREDITS.md).
