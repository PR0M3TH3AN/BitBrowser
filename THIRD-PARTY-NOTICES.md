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

## The PDF reader

BitBrowser shows PDFs with Mozilla's pdf.js, version 6.5.438 (github.com/mozilla/pdf.js), copied unchanged from
`pdfjs-6.5.438-legacy-dist.zip` (SHA-256 `55138aa33b5f1f6f68809895338b947f395f344eb6381d424b2420d6daa6a844`) into the
app's assets (wolvic patch 0185). Copyright Mozilla Foundation, under the Apache License, Version 2.0:
https://www.apache.org/licenses/LICENSE-2.0. Its parts by others keep their own licences, which lie beside them in
`assets/bitbrowser/pdf/pdfjs`: Adobe's character maps (`cmaps/LICENSE`), the Foxit and Liberation fonts
(`standard_fonts/LICENSE_*`), the OpenJPEG, JBIG2 and QCMS decoders (`wasm/LICENSE_*`) and the colour profile
(`iccs/LICENSE`). `pdf.sandbox.mjs` and QuickJS, which run scripts inside PDFs, are left out. `tests/pdf` holds every
file's SHA-256 and compares them.
