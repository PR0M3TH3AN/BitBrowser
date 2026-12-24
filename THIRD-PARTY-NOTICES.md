# Third-party notices

## The hands drawn over BitBrowser's panels

`bitbrowser_hand_left.obj` and `bitbrowser_hand_right.obj` (wolvic patch 0020, in the
app's assets) are baked by `tools/bake-hands.py` from the NSWP kit's held hands
(`packages/sdk/assets/hands` in the NSWP repository; its `PROVENANCE.md` says where each
file comes from). Their meshes and joints are the `generic-hand` and
`meta-quest-touch-plus` models of the WebXR Input Profiles assets
(github.com/immersive-web/webxr-input-profiles), under the MIT licence below; the poses,
clips and look are the project owner's.

MIT License

Copyright (c) 2019 Amazon

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is furnished
to do so, subject to the following conditions:

The above copyright notice and this permission notice (including the next
paragraph) shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS
OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## The QR code reader

BitBrowser reads a phone's BitLogin QR code with ZXing's Java core, version 3.5.4
(`com.google.zxing:core`, github.com/zxing/zxing), compiled into the app unchanged
(wolvic patch 0061). Copyright the ZXing authors, under the Apache License, Version
2.0: https://www.apache.org/licenses/LICENSE-2.0. The library ships no NOTICE file.

## The English speech model

`vosk-model-small-en-us-0.15` by Alpha Cephei Inc. (alphacephei.com/vosk/models), Copyright 2020, unchanged, in the app from wolvic patch
0169. Apache License 2.0, the same text as in the app's `licenses/vosk-license.txt`.
