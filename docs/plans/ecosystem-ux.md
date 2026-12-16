# Seven improvements made for our worlds

Asked by the owner on 2026-12-16. I proposed seven, and he answered: "1. yes, and i
think i already asked for this weeks ago. Like a steam store page for a world. It was
asked with a logo for the title and use the current text label as fallback. Yes for all
the others as well."

He did ask before. That was NSWP's `docs/backlog/door-title-and-world-details.md`
(2026-12-08), and its plan is NSWP's `docs/plans/door-title-and-world-details.md`. That
plan covers the door title (a logo, or the label as fallback) and a world's details page
like a store page. Both are drawn by the kit inside a world, from the world's signed
announcement (kind 37300, with the new `logo` and `media` tags). Item 1 below is the
browser's part of that plan, not a second design.

The owner's rules hold throughout:
- no key, signer, relay or payment code in the browser;
- stay in the 3D world;
- the visitor's own press for anything that acts;
- the Airlock is the browser's word about where a door goes.

## 1. A world's page at the door

**What it does:** the Airlock, the browser's own question at a door, shows where you're
going the way the kit's details page does:
- the door title (the logo, or the title as text);
- the summary;
- the door's picture;
- who made it.

The address and lock are still the browser's own line, drawn apart from these.

**Open question for NSWP and the Orchestrator: how the browser gets the announcement
without relay code.**
- **(a) The page passes display fields** (title, summary, picture, and the logo with its
  sha256) in `nswp.navigate`. The Airlock shows them under "as <page host> describes
  it", and hash-checks the logo. Browser-only and small.
- **(b) The page passes the signed announcement itself,** and the engine checks its id and
  signature. Anything it shows is then the maker's own word. That needs a Schnorr
  verifier (libsecp256k1, MIT) in the engine. It's verify-only, with no key, but it's
  new third-party code: the owner's yes each time.

**My suggestion:** (a) now, (b) when the kit's tags are released.

## 2. Places: a home made of worlds

**What it does:**
- the home page and "Where to?" list recent worlds and saved worlds, each with its picture
  and title, one press away in VR;
- "Save" on the Airlock and in Menu.

**Kept on the headset only:** the address, title and picture address. Syncing across
devices would be through BitLogin, which keeps no key in the browser. That's later, and
needs BitLogin's part.

## 3. A menu on the profile picture

**What it does:** the address bar's round picture (wolvic 0070) opens a small menu instead of
going straight to /connect/:
- the name and short npub;
- Your BitLogin account;
- Agents (when its address is set);
- Places;
- Sign out (which opens /connect/, where it is one press of the person's own).

## 4. A world's permissions, shown and changeable

**What it does:**
- on arrival in a world, a small line over it for 4 s: "This world can use: microphone,
  camera, saved data" (only what it was granted);
- "Permissions" in Menu's "Where to?" shows the same, and each one can be turned off, in
  VR.

## 5. Loading a world: its name and progress

**What it does:** the neon door shown while a world loads in VR also shows the world's name
(from the door, or the page's title once known) and a progress ring (the engine's load
progress). A slow world no longer looks like a hang.

## 6. Leave or report a world from Menu

**What it does:**
- "Leave this world" in "Where to?": one press back to the page before, or home;
- "Report this world": the world's address and a reason chosen from a short list, sent
  through BitPortal's moderation.

**Browser side:** the button and the choice. The browser sends nothing itself. It opens
BitPortal's report page with the world's address, where sending is the person's press.
That needs BitPortal's report page.

## 7. A frame-rate badge for world makers

**What it does:** in Settings › Developer options, "Show frame rate": a small number in a
corner of a world, from the frame timing the test log already measures. It's off by
default.

## Order

1. Item 3 goes into chromium 0034 and wolvic 0070's PR (build 19i).
2. Items 4, 5 and 7 are browser-only, so they come next, as one app-only PR.
3. Item 2 (recents and saved, on the headset) comes after that.
4. Item 1 waits for the answer above.
5. Item 6 waits for BitPortal's report page.
