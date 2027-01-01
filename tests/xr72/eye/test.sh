#!/bin/sh
set -eu
export TMPDIR="$PWD" LP_NUM_THREADS=1 LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true EGL_PLATFORM=surfaceless
python3 - <<'PY'
s=open('app/src/main/cpp/ExternalBlitter.cpp').read()
v=s[s.index('const char* sVertexShader'):s.index('#if defined(PICOXR)')]
f=s[s.index('#else\nconst char* sFragmentShader'):s.index('#endif\n\nconst GLfloat sVerticies')].split('\n',1)[1].replace('precision mediump float;','precision highp float;')
p=s[s.index('const GLfloat sVerticies'):s.index('\n}\n\nnamespace crow')]
open('shaders.h','w').write(v+f+p)
PY
flags="-std=c++17 -Wall -Wextra -Werror -DOPENXR -DOCULUSVR"
for mode in '' '-DBITBROWSER_PRIVATE_EYE_TRIANGLE=1 -DSTORE_BUILD';do
 echo '#include "app/src/main/cpp/EyeTriangle.h"
 static_assert(!BITBROWSER_EYE_TRIANGLE);' | g++ $flags $mode -fsyntax-only -x c++ -
done
g++ $flags -DBITBROWSER_PRIVATE_EYE_TRIANGLE=1 test.cpp -lEGL -lGLESv2 -o test
./test
