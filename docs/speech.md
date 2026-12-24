# A page's sound becomes words: speech/1

Wolvic 0169, 2026-12-23. Not built yet and not tried on a headset.

A page that already holds the microphone can hand its sound to BitBrowser and gets words back. The words are made on the headset. The
browser opens no microphone for it, so a page hears nothing it couldn't hear before: the site's own microphone permission stays the only
gate. The standard way (`SpeechRecognition`) needs a change in the engine and may come later.

## Getting the port

The browser posts the exact string `speech/1` with one message port to the page's main frame. As with [page actions](page-actions.md),
accept it only if `event.isTrusted`, `event.source === null` and `event.origin === "https://menu.bitbrowser.invalid"`. Only pages over https
get it; frames inside a page don't.

It comes when the page has loaded, and again when the page is given the microphone, as long as nothing was answered. **Listen for it from
the start of your code.** A newer port replaces an older one. Send `ready` at once, so that the browser knows the port is taken.

```js
addEventListener("message", (e) => {
  if (!e.isTrusted || e.source || e.origin !== "https://menu.bitbrowser.invalid" || e.data !== "speech/1") return;
  const port = e.ports[0];
  port.onmessage = ({ data }) => heard(JSON.parse(data));
  port.postMessage(JSON.stringify({ id: 1, do: "ready", lang: "en" }));
});
```

## From the page

Messages are JSON strings of at most 4,096 characters. `id` is a whole number of the page's choice; every answer carries it.

| Message | Meaning |
|---|---|
| `{"id":1,"do":"ready","lang":"en"}` | Can you, now? |
| `{"id":2,"do":"start","lang":"en","names":["Bellwater"]}` | Sound follows. `names` is taken but not used yet: Vosk can't learn a word |
| an `ArrayBuffer` | Sound for the latest start: 16-bit little-endian, one channel, 16,000 a second. 100 ms is a good piece, 10 s the most |
| `{"id":2,"do":"finish"}` | No more sound: settle the rest |
| `{"id":2,"do":"cancel"}` | Forget it all. Nothing more is sent for it |

**An `ArrayBuffer`, not a view:** send `samples.buffer` of an `Int16Array` that fills its buffer. Anything else closes the port.

## From the browser

| Message | Meaning |
|---|---|
| `{"id":1,"ready":"yes"}` or `{"id":1,"ready":"no","why":"…"}` | `why` is plain words for the person |
| `{"id":2,"n":0,"text":"make the river","settled":false,"upTo":24000}` | The words of stretch `n` so far; `upTo` counts the samples worked on |
| `{"id":2,"end":"done"}` | Everything is settled and sent |
| `{"id":2,"end":"failed","why":"…"}` | See below |

- A stretch ends at a pause. The same `n` replaces its text until `settled` is true, then never changes.
- While one is at work something comes every 1.5 seconds by the clock, with the same text and `upTo` if nothing changed: also while the model is
  read in, and however slow the headset is. After about 20 seconds with nothing done it stops, so that a page can give up on one that hangs.
- No capitals, no full stops, no commands.

| `why` | When |
|---|---|
| `busy` | Something is still being heard, here or in another tab, or this page's last one is still settling. Its sound isn't mixed in |
| `lost` | The page is no longer in front, or gave nothing for 30 seconds without finishing |
| `language` | Not one we can hear now |
| `refused` | Not the page in front, or more than two minutes |
| `broken` | Sound of the wrong form, or the recogniser failed |

## What the browser holds to

- One at a time in the whole app, on one thread that gives way to whatever draws. When the headset is busy, words come later.
- The model is read in at the first start, kept for three minutes after the last word, then let go. Its makers say a small model needs about
  300 MB while in use.
- Sound and words are in memory only. Neither goes into a file, a log or a report.

## The English model comes with the app

`vosk-model-small-en-us-0.15.zip`, 41,205,931 bytes, Apache 2.0, from alphacephei.com. SHA-256
`30f26242c4eb449f948e42cb302dd7a686cb29a3423a8367f99ff41780942498`. It isn't in this repository; `build/RECIPE.md` says where it goes, and the
build stops without that exact file. It is unpacked at the first use (71 MB more on the headset). The keyboard's own dictation uses it too.

The other languages of the keyboard's dictation answer `yes` once somebody has set them up there.

Its makers count 9.85% wrong words on clean read speech. That is about 1 in 10, so a better model is being looked for.

## Tests and what to try

`PageWordsTest` (11) runs the messages with a recogniser of its own. On 2026-12-23 the kit's half (NSWP `listen.ts` and `listen-headset.ts` at
ef4b2db4) and `PageWords` also ran against each other on a laptop, over a pipe, again with a stand-in recogniser: a sentence, two starts right
after each other, 118 seconds at once, a page hidden halfway, 6 seconds of nothing, and one that hangs. Not yet run: Vosk itself, the port from
the engine to a page, a headset.

On a Quest, in a world: the first words after a press, whether the world stutters while the model is read in and while somebody speaks, and two
starts right after each other.
