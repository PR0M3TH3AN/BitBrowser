# Making BitBrowser more seamless: the background

The reasons and findings behind [TODO.md](TODO.md) items 1 to 7. The list of
things to do, one per line, is in TODO.md; this keeps the why.

Asked for by the owner on 2026-11-25: "if there are anythings we can do to
enable BitBrowser to make things even more seemless lets add that to
BitBrowsers TODO list as well."

The background, from the NSWP session: in an immersive WebXR session no
browser shows a page's own elements, so BitLogin's panel (sign-in, wallet,
Files, Allow) can't appear in VR, and a world that draws those screens itself
can't be told from a fake. BitLogin's phone pairing is paused for exactly that
reason (NSWP `docs/backlog/bitlogin-from-a-headset.md`,
`sign-in-inside-a-headset.md`). A browser of our own can do what a page can't.

Sizes are as in the [roadmap](roadmap.md): days, weeks, or unknown. Nothing
here is started. Items marked **from the code** are from reading Wolvic and
Chromium at the versions we build; nothing has been tried on a headset.

**The line still holds** ([meta-terms-checklist.md](meta-terms-checklist.md),
`AGENTS.md`): every item below is generic browser work. The browser never
learns what BitLogin is, never holds a key, never draws a payment. It shows
web pages, honestly labelled, above the world.

## 1. A trusted panel over the world

**Started 2026-11-25.** Milestone 1 (a page-opened window drawn as a panel
over a running session) is built, not yet tried: [trusted-panel.md](trusted-panel.md).

**What:** a window a page opens at the visitor's press (BitLogin's sign-in,
its wallet, Files, Allow) is shown in VR as the browser's own panel, in front
of the running world, with the address and lock drawn by the browser. The
world keeps running underneath and can't draw over it.

**From the code:**

- Wolvic already turns a page-opened window into a Wolvic window around the
  page Chromium made (`wolvic_web_contents_delegate.cc`, `Session.onNewSession`),
  so the link back to its opener, which BitLogin's hand-off needs, should
  survive.
- Wolvic already renders every window as a texture it places in its scene,
  and composites its windows as OpenXR layers (`OpenXRLayers.cpp`).
- **But during a running WebXR session it draws nothing over the page:**
  `BrowserWorld::DrawImmersive` only copies the page's frames. Its own widgets
  appear only on its waiting screen (`TickWebXRInterstitial`), when the page
  isn't drawing.

**The work:**

- draw that one window as an OpenXR quad layer above the page's layer while a
  session runs (sharp text, and the headset's compositor does the work);
- send the controllers to the panel, not the page, while it's up;
- draw the controllers and hands over the panel (the owner's rule: hands are
  never under a menu);
- draw the address and lock from the window's real origin;
- close it when the page calls `window.close()` or the visitor closes it.

**What makes it trusted, which a panel alone doesn't:** a world can draw a
look-alike, address bar and all. The browser needs a cue no world can make.
Two, together:

- **a secret the visitor chooses once** (a picture or a word), shown only on
  the browser's own layer. A panel without it isn't the browser's;
- **a button the page never receives.** Holding it always brings up the
  browser's own layer. A real panel stays; a world's fake vanishes.

  **Which button, from the code (2026-11-25):** the left controller's **Menu
  button (≡)**. Wolvic reads it itself and never passes it to a web page: it
  has no WebXR button number (`OpenXRInputSource::GetImmersiveButton`
  returns none for Menu and Back), so no world can see it pressed, let alone
  fake its effect. With hand tracking, the left hand's palm-up pinch is the
  same button (`isHandActionEnabled`, left hand only on Quest). Meta keeps the
  right controller's Meta button and the right hand's pinch for the system,
  and its SDK licence forbids changing what that button does; the left Menu
  button is the one Meta leaves to the app. Today Wolvic uses it as Back, even
  in VR (`BrowserWorld.cpp`, `wasGoBackButtonClicked`). **Proposed:** a short
  press stays Back; holding it brings up the browser's own layer. How long a
  hold, and whether it feels right, is for the headset.

**Size:** weeks, roughly two to four. This is roadmap piece 6, and the piece
most likely to hit a wall, since Wolvic hasn't done this before.

## 1b. Picking a file inside VR

Asked for by the NSWP session on 2026-11-25, from the kit's headset menu
design: "Pick a file from the headset's own storage inside immersive VR."

**What:** a page in VR asks for a file (the kit's file rows, BitLogin's
Files), and the browser's own picker appears as a trusted panel over the
running session. Today no browser can do this, so the kit's file rows step
out of VR first (`outOfVr` "file").

**From the code:**

- When a page asks for a file, Wolvic's Chromium build hands it to Wolvic
  (`WolvicWebContentsDelegate::RunFileChooser`), and Wolvic shows **its own
  in-VR picker**, `FilePromptWidget`, not Android's flat system one
  (`PromptDelegate.onFilePrompt`).
- That picker is an ordinary Wolvic widget, so during a VR session it is
  never drawn, for the same reason a window wasn't before milestone 1.
- A page can ask for a file from inside VR: a trigger press counts as the
  visitor's action (Chromium's XR select events give user activation), and
  that is what `input.click()` on a file field needs.

**The work:** let any of Wolvic's own prompts be the panel, not only a
page-opened window. That means putting the picker in the scene drawn during a
session, routing the controllers to it, and closing it with the Menu button
as a cancel. The same change would bring Wolvic's other prompts into VR too:
permission requests, `alert` and `confirm`, and sign-in boxes for a site.

**Size:** days, once milestone 1 has worked on the headset. Unknown until
then: whether Wolvic's picker reads well at that distance, and whether it can
see the files the visitor expects (it lists what Android lets it see).

## 2. Trusted pairing

**What:** pairing a headset with another device, with the code and number
shown where no world can fake them.

**From the plan, not code:** this follows from item 1 without anything new in
the browser. BitLogin's own pairing page, shown in the trusted panel, draws
the code and number itself, and the browser's address and secret say whose
page it is. A browser API that draws pairing codes itself would put identity
inside the browser, which the line rules out, and wouldn't be needed.

**Size:** nothing beyond item 1 on BitBrowser's side. BitLogin's page has to
read well at about 480 by 760 CSS pixels in a headset, which is BitLogin's
work.

**Unpauses:** BitLogin's phone pairing from a headset, once item 1 works and
the NSWP session agrees.

## 3. Keeping the visitor's place on the way out and back

**What:** going to sign in, or through a door and back, returns the visitor
to where they stood, without the world reloading.

- **With item 1 they never leave.** The world keeps running under the panel,
  so there's no way back to make.
- **Through a door and back:** Chromium can keep a left page alive in its
  back-forward cache and show it again at once on Back, but **from the code,
  any page that asks for a VR session is kept out of that cache**
  (`XRSystem::requestSession` calls `DisableBackForwardCache`; the
  `kWebXrAttributeAllowsBackForwardCache` setting only covers pages that
  merely touch `navigator.xr`). So a world is reloaded on Back today. Letting
  a world that has ended its session into the cache, and then carrying VR
  back into it with the crossing grant, is engine work Chromium chose not to
  do, probably because a cached page's XR state is hard to restore safely.
- The kit already carries the visitor's place in the arrival context ("facing
  the door left through"), so a reload still puts them back near the door.

**Size:** none for the sign-in case once item 1 exists. Weeks, and
**unknown whether it can be made safe**, for an instant return through a door.

## 4. Passkeys in VR

**What:** BitLogin's passkey accounts working in a headset. They need WebAuthn
with the PRF extension.

**The risk, from the code and from knowing Android, not tried:** Chromium on
Android hands passkeys to Google Play services or Android's Credential
Manager. The Quest has no Play services, so Wolvic's Chromium may have no
passkey provider to reach at all. The first install answers it (roadmap piece
2: make a test passkey on a WebAuthn test site).

**If it doesn't work, three ways, each bigger than the last:**

1. **Android's Credential Manager with a provider on the headset,** if Horizon
   OS offers the Credential Manager to apps and a provider app can be
   installed. Unknown whether either is true. Days to find out.
2. **The phone as the authenticator** ("hybrid"): the browser shows a QR code
   in its trusted panel (item 1), the visitor scans it with their phone, and
   the phone signs over Bluetooth. The passkey never leaves the phone.
   Desktop Chromium has this client in its own code (`device/fido`); whether
   it can run in an Android build, and whether the Quest lets an app use
   Bluetooth this way, are both unknown. Weeks to months. **Could turn out not
   possible.**
3. **A passkey store in the browser,** backed by the headset's secure
   hardware. This would put keys inside the browser, which the owner's line
   rules out. Listed only to say no.

**Size:** unknown until the first install. The QR in way 2 depends on item 1.

## 5. Arriving faster

**What:** the next world is ready the moment the Airlock opens.

**From the code:** Chromium can prerender a page in the background, and its
WebXR code already holds a prerendered page's VR request until the page is
shown (`xr_system.cc`, the prerender deferral). So while the visitor reads
the Airlock, the browser could load the destination behind it. When they
press Continue, the world appears with its scene already built and asks for
VR at once.

**Size:** weeks, after the Airlock (roadmap piece 5). Needs care: prerendering
contacts the destination site, so it waits for the visitor's Continue or a
world they've approved before, never just looking at a door (the privacy rule
in NSWP `browser/spec.md`).

## 6. Typing in VR

**What:** typing into the trusted panel (a password, a name, a search) with
Wolvic's own VR keyboard, and the headset's system keyboard where the engine
offers it (`kOpenXrAndroidSystemKeyboard`, on upstream).

**Size:** days after item 1, if Wolvic's keyboard works over a running world.
Unknown otherwise.

## 7. Going back without leaving VR

**What:** Back while in a world goes back through the browser's Airlock and
stays in VR, instead of Wolvic's current behaviour of leaving immersive mode
(`VRBrowserActivity.onBackPressed`).

**Size:** days, after the Airlock and item 3.
