# The door, and the worlds that are one place

Built 2026-12-11 at the owner's word, relayed by the BitPortal Orchestrator
(NSWP `docs/backlog/bitbrowser-a-general-browser.md`). **Not yet seen on a
headset.**

> "i want bitbrowser to be an app i can list on any app store without issue ...
> Its default homepage has a door that leads to cyberspace spacial search. and
> login is optional."

> "Bitportal worlds should be treated as all one location. Any other website
> that is not bitportal complient should be a per-site basis for permissions."

## The door is its own setting (wolvic 0033, chromium 0020)

- **Settings, Display, "Home page door leads to"**: any https address, Cyberspace
  (`https://portal.bitblocks.network/walk/cyberspace/`) by default. Leaving it
  empty puts the default back.
- The home page's door leads there **whatever the search engine is**. The
  address bar and the search box follow the search engine.
- The press on the door goes straight into VR to wherever the door leads. The
  app tells the engine the address; no address of ours is written into the
  engine any more.
- A door named by a Nostr address goes through the Airlock of the door's site,
  at `/go/` (NSWP `browser/spec.md`: "their portal's Airlock").
- The home page reads the door from `door.js`, which the app writes beside it.

## The worlds that are one place (wolvic 0034, chromium 0021)

**How it reads to a visitor:** the portal you chose as your door says these
worlds are one place.

- The place is the door's own site and the worlds that site lists in
  `<door origin>/.well-known/bitbrowser-place.json`. The browser holds no list,
  key or relay code of its own.
- The browser keeps a copy for when it's offline and reads the file again after
  12 hours, or at once when the door changes.
- **No file, or one that can't be read:** the place is the door's own site
  alone, and every other site is asked for itself.

### The file

```json
{
  "version": 1,
  "origins": [
    "https://bitportal.network",
    "https://login.bitportal.network",
    "https://bitlogin.network",
    "https://a-listed-world.example"
  ],
  "signin": "https://bitlogin.network"
}
```

- `version`: 1. A file of another version is ignored.
- `origins`: https origins only, with no path (`https://host` or
  `https://host:port`). Anything else is skipped. At most 5000 entries are
  read, and the file must be under 512 KB.
- `signin` (optional, wolvic 0056 and chromium 0028): the site the place signs
  in with, as one https origin or a list of at most 8. See "Signed in once,
  known in every world" below.
- It's served as plain JSON with status 200 and no redirect. It needs no CORS
  headers: the app fetches it, not a page.
- BitPortal builds it from Cyberspace's signed world list.

### What the place changes

| | A world of the place | Any other site |
|---|---|---|
| Microphone | Asked once for the whole place; the answer (yes or no) counts for every world of it, on every later visit, until forgotten in Settings | Asked once; its answer kept for that site |
| Saved data in a frame (BitLogin's sign-in) | Given without a question when the frame and the page are both of the place, after a restart too | Asked once; its answer kept for that site |
| Carried through a door | The microphone and saved data carry between worlds of the place | Not carried: the site asks for itself |

- In VR the question is a panel over the world.
- **Settings, Privacy:**
  - "Microphone and saved sign-in answers ... Forget" forgets the place's and
    each site's answers.
  - "Ask about the microphone and saved sign-ins for each site on its own"
    turns the place off: every site is asked for itself.
- The place's answer belongs to the door's site it was given for. A new door is
  asked again.
- The camera always asks, as before.

## Signed in once, known in every world (wolvic 0056, chromium 0028)

The owner, 2026-12-09: "No press". Signed in to BitLogin once, the visitor is
known in every world, the place's and any other site's, with nothing pressed,
after a restart too.

- **The sign-in sites** are the file's `signin` site, plus each site the
  visitor answered Allow for its saved data (asked once, anywhere).
- A frame of a sign-in site has its own saved data inside every https page:
  `navigator.permissions.query({name: "storage-access"})` says `granted`, and
  `document.requestStorageAccess()` resolves with no press and no question.
  BitLogin's frame takes it up on arrival only when the browser already says
  granted, so it needs no change.
- **What it means:** any site that embeds BitLogin's sign-in frame can have
  BitLogin tell it who the visitor is, with nothing pressed. The owner chose
  this knowing it. What BitLogin tells a page is BitLogin's to decide.
- **What stays asked:** signing, paying and messages are asked at first use, in
  BitLogin itself. The browser holds no key and signs nothing.
- **Never in a private window**: there every frame is asked for itself.
- "Ask about the microphone and saved sign-ins for each site on its own" leaves
  the file's sign-in site out; sites the visitor allowed stay in.
- **Settings, Privacy, Forget** forgets the file's sign-in site too. From then
  on it is asked like any other site, until the visitor allows it again (the
  panel's "Stay signed in across worlds" in BitLogin).

## Tests

`app/src/test/java/com/igalia/wolvic/browser/BitBrowserPlaceTest.java` in the
Wolvic fork, run with the app's unit tests. It covers:

- the file's shape;
- a missing or bad file;
- the first ask in the place;
- a yes or no carried to a second world;
- another site asking;
- an unlisted world being a site of its own;
- the file's `signin` entry, as one origin or a list;
- the sign-in sites: the file's and each allowed site, less one forgotten or
  answered Deny, and back once allowed again.
