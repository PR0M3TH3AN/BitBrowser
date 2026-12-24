# Which speech model gets the words right

Runs on a desktop. Every model hears the same recordings at the pace they were spoken, and its words are counted as the
kit's try page counts them. No model, sound or program is in this repository.

| Name | Model | Licence |
|---|---|---|
| `vosk-small` | vosk-model-small-en-us-0.15, what BitBrowser uses now | Apache 2.0 |
| `vosk-larger` | vosk-model-en-us-0.22-lgraph | Apache 2.0 |
| `moonshine-tiny` | tiny-streaming-en/quantized_26_11_02 | MIT |
| `moonshine-small` | small-streaming-en/quantized_26_11_02 | MIT |

It needs the Python packages `vosk` 0.3.45 and `moonshine-voice` 0.1.6. `files.json` lists the size and checksum the makers of
Moonshine give for each file.

```
C="python3 -B tools/speech-compare/compare.py"
$C files MODELS                     # MODELS holds the folder tiny-streaming-en/quantized_26_11_02 and so on
$C say TRY                          # made-up speech, with espeak-ng and sox
$C hear TRY/made-up-en-us --model moonshine-tiny --at MODELS/tiny-streaming-en/quantized_26_11_02 --out tiny.json
$C table *.json
```

`--names` tells the model our own names beforehand; only Moonshine can use them. `--threads 2` leaves it two processor cores.

## What the figures can say

- **Made-up speech shows that everything runs.** A model that is bad at a machine's voice may be good at a person's, so it
  picks no winner.
- **A person's recording decides which hears better:** the first twelve sentences, read once with a pause of two seconds after each.
  `$C cut recording.webm VOICE` makes `01.wav` to `12.wav` of it. A recording stays out of this repository.
- **Speed and memory are the desktop's.** Only a headset shows whether a model is quick enough beside a running world.
- A time written in figures ("7:30") counts as mistakes against "half past seven". Look at the words before judging a small difference.
