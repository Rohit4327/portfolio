#!/bin/bash
cd "$(dirname "$0")"
ffmpeg -v error -y -i silent_$1.mp4 -i mix.wav -map 0:v -map 1:a -vf "scale=in_color_matrix=bt601:in_range=tv:out_color_matrix=bt709:out_range=tv,format=yuv420p" -c:v libx264 -preset veryfast -crf 20 -maxrate 13M -bufsize 26M -threads 2 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv -g 48 -c:a aac -b:a 256k -ar 48000 -movflags +faststart -shortest $2
