// sound.h - the three departments of the soundtrack.
#pragma once
#include "audio.h"
#include "dsp.h"
void street(const Reel& R, Stereo& engines, Stereo& hits, Stereo& air);
void palette(Stereo& out); // each impact alone
void soloists(Stereo& out); // each instrument alone
void score(const Reel& R, Stereo& out);
float loudness(const Stereo& s); // integrated, LUFS
