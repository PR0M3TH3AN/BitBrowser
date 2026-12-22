# The VR button on the address bar

Chromium 0047 and wolvic 0130, 2026-12-21. Not tried on a Quest yet.

When the page can start VR, a **VR** button stands at the right end of the
address bar, after the star. Pressing it starts the page's own VR. While it
starts, a ring turns beside the word; the button keeps its width. In VR, Menu's
"Leave VR" is the way out, as before.

## How the browser knows

The page says so, with `navigator.xr.offerSession("immersive-vr", options)`. The
Quest's own browser has it, three.js's VR button and our kit already call it, and
this Chromium lacked it. It takes what `requestSession` takes, and its promise
settles with the session once the visitor presses.

- The browser never looks for a page's own button or presses it. A page that
  makes no offer gets no button.
- The press on the bar is the visitor's press. It counts for that one request, for
  five seconds, and only in the page that made the offer.
- The offer may come at any time, and the button comes with it: a world that loads
  for a minute and then offers needs no reload. It goes when the page does.
- A newer offer takes the older one's place, whose promise rejects (`AbortError`).
- If the session can't start for a reason another press could mend, the offer
  stands and the button comes back.
- Only `immersive-vr`. Anything else is refused (`NotSupportedError`).

## When VR doesn't start

After six seconds the browser says so. That message is now about the page in view
only: if the page has given way to another, it isn't shown, or goes (wolvic 0132).

Menu, Settings, About & help, **VR steps** lists the last thirty steps, from the
offer to the first picture, with the time between them, to read or copy. Fixed
words only: no address. Nothing is sent, and it is gone when BitBrowser closes.

**Known limit:** a start that hangs is still held by the engine. The message says
so, and the button comes back only when the page offers again.

## To check on a Quest

- A world on the flat page: the button comes once the world is running, and one
  press goes into VR.
- Leave VR: the button is back. Open another page without VR: it is gone.
