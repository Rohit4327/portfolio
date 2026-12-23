#!/bin/sh
# Builds everything into $OUT. ENVDIR holds Embree 4, Open Image Denoise 2 and oneTBB; JOLT holds the Jolt Physics checkout and library.
set -e
: "${ENVDIR:?folder with include/ and lib/ for embree4, OpenImageDenoise, tbb}" "${OUT:?output folder}"
cd "$(dirname "$0")"; mkdir -p "$OUT/obj"
CXX="${CXX:-g++}"; F="-O3 -march=native -ffast-math -fno-finite-math-only -std=c++20 -Wall -Wno-unused-result -Wno-class-memaccess -Wno-misleading-indentation -I$ENVDIR/include -I${CGLTF:-.} -I${UFBX:-.}"
JF="-I${JOLT:-.} -fno-fast-math -ffp-contract=fast -frtti -DNDEBUG -DJPH_DEBUG_RENDERER -DJPH_OBJECT_LAYER_BITS=16 -DJPH_OBJECT_STREAM -DJPH_PROFILE_ENABLED -DJPH_USE_AVX -DJPH_USE_AVX2 -DJPH_USE_CPU_COMPUTE -DJPH_USE_F16C -DJPH_USE_FMADD -DJPH_USE_LZCNT -DJPH_USE_SSE4_1 -DJPH_USE_SSE4_2 -DJPH_USE_TZCNT"
{ echo "cxx = $CXX"; echo "f = $F"; echo "rule cc"; echo "  command = \$cxx \$f \$x -MMD -MF \$out.d -c \$in -o \$out"; echo "  depfile = \$out.d"; echo "rule ld"; echo "  command = \$cxx \$in -o \$out -L$ENVDIR/lib -Wl,-rpath,$ENVDIR/lib -lembree4 -lOpenImageDenoise -ltbb -lturbojpeg -lpthread \$l"
  LIB=""; for s in *.cpp; do b=${s%.cpp}; echo "build $OUT/obj/$b.o: cc $PWD/$s"; case $b in phys*) echo "  x = $JF";; ufbx*) echo "  x = -O2 -w";; esac; case $b in view|film|sound|cut|probe*) ;; *) LIB="$LIB $OUT/obj/$b.o";; esac; done
  for b in view film sound cut probe; do [ -f $b.cpp ] && { echo "build $OUT/$b: ld $OUT/obj/$b.o $LIB"; [ -n "$JOLTLIB" ] && echo "  l = $JOLTLIB"; }; done; true; } > "$OUT/build.ninja"
ninja -C "$OUT" ${1:+"$OUT/$1"}
