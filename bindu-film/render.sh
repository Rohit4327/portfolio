#!/bin/bash
# render.sh h|v : 27-frame chunks, 4 at a time
cd "$(dirname "$0")"; m=$1; mkdir -p parts_$m; rm -f parts_$m/*.mp4
seq 0 27 647 | SHAPE=$m xargs -P 4 -I{} bash -c 'a={}; b=$((a+27)); python3 film.py $a $b $(printf "parts_'$m'/%04d.mp4" $a) 2>&1 | grep -v -i warn'
for f in parts_$m/*.mp4; do echo "file '$PWD/$f'"; done > parts_$m/list.txt
ffmpeg -v error -y -f concat -safe 0 -i parts_$m/list.txt -c copy silent_$m.mp4 && ffprobe -v error -count_packets -show_entries stream=nb_read_packets,width,height -of csv=p=0 silent_$m.mp4
