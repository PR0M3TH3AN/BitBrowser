# Meta's terms: a checklist for BitBrowser

What Meta's current terms ask of BitBrowser the app, as a list to check
against before each release. BitPortal and other websites the browser visits
are not covered here: Meta's app rules govern apps, not the sites a browser
reaches.

**Read on 2026-11-24** from Meta's own pages, through a tool that summarises
what it fetches. Quotes are close but may not be word for word. Check the
exact text before relying on any line legally, and read the pages again
before a store submission: they change.

**Status:** the owner agreed to Meta's terms on 2026-11-24. Accepting Meta's
developer terms is done in his own Meta account, when he turns on developer
mode.

Marks: **[x]** done and checked, **[ ]** to do, **[~]** decided by how
BitBrowser is built, to keep true.

## Sources

| Short name | Page | Dated |
|---|---|---|
| App Policies | <https://developers.meta.com/horizon/policy/app-policies> | 2026-03-10 |
| Content Guidelines | <https://developers.meta.com/horizon/policy/content-guidelines/> | 2025-06-27 |
| VRCs (store requirements) | <https://developers.meta.com/horizon/distribute/publish-quest-req/> | 2026-08-19 |
| Distribution Options | <https://developers.meta.com/vr/policy/distribution-options/> | 2026-03-23 |
| SDK License | <https://developers.meta.com/horizon/licenses/oculussdk/> | 2022-10-25 |
| Platform Abuse Policy | <https://developers.meta.com/vr/policy/platform-abuse-policy/> | 2024-09-08 |
| Device setup (developer mode) | <https://developers.meta.com/horizon/documentation/native/android/mobile-device-setup/> | 2026-11-13 |

## Every build, sideloaded or in the store

### Sideloading

- [~] **Sideloading is allowed,** including to other people (Distribution
  Options, "Off-platform distribution"). Nothing found against sharing
  through SideQuest or similar.
- [~] **A sideloaded build still follows the SDK License** (Distribution
  Options).
- [~] **Not for piracy.** BitBrowser is open source and free.
- [ ] **Developer mode is the user's own risk.** Meta says it is for
  development and testing and that other use may limit or suspend the
  account (Device setup). Say so to anyone we give a sideloaded build to.

### Meta's Platform SDK (`libovrplatformloader.so`, the `OVRPlatformSDK` headers)

- [~] **May be bundled in the app** (SDK License 1.1.1), and only used with
  Meta's hardware (1.1).
- [x] **Never made subject to an open-source licence** (SDK License 1.2.8).
  Never committed to this repository or the forks (rule in `AGENTS.md`,
  2026-11-24).
- [ ] **A shipped APK names it as separately licensed,** in a NOTICE file,
  apart from the MPL-2.0, BSD-3-Clause and MIT parts.
- [ ] **Decide: leave it out of sideloaded builds.** Wolvic uses it only for
  the store build's entitlement check, so a sideloaded build doesn't need it,
  and leaving it out removes this section for those builds.
- [~] **If the licence ever ends, stop distributing the SDK** (SDK License
  5.3).
- [~] The Khronos OpenXR loader is Apache-2.0, not covered by Meta's licence.

### The Quest's own controls

- [ ] **Never change what the Meta Quest button does,** nor the system menu
  (SDK License 1.2.5; Distribution Options). Wolvic is believed to respect
  this; check it on the headset.

### Name and identity

- [ ] **No "Meta" or "Quest" in the app's name or icon** (App Policies 6.1.1;
  SDK License 3.4, no implied endorsement). "Works on Meta Quest" in a
  description is probably fine as a statement of compatibility; not checked
  against Meta's brand rules.
- [ ] **Never present the app as Meta's browser** (App Policies 4.4; Platform
  Abuse Policy, impersonation). Wolvic tells a short list of sites, by hash,
  that it is the Quest's own browser so they work
  (`app/src/chromium/assets/userAgentOverride.json`). No rule found against
  that. Keep it out of anything the visitor sees, and review the list when
  forking.

### What the browser contains

- [~] **No commerce in the app** (App Policies 1.1.1). BitBrowser has no
  payment, wallet or signing code (`AGENTS.md`), and that is what keeps this
  rule from applying.
- [~] **No real-money gambling, no cashing out of in-app currency** (Content
  Guidelines; App Policies 1.1.3). The browser has neither.
- [~] **No malicious code, fraud or deception** (Platform Abuse Policy).

## Only if BitBrowser is listed on the Horizon Store

### Commerce and other content

- [ ] **The first page and any starting bookmarks are neutral, or the
  visitor chooses.** The store requires Meta's own payments for anything
  sold inside an app (App Policies 1.1.1), with no exception written for a
  browser, and cross-app links may not be monetised (3.3.1). A browser that
  opens on BitPortal, or features it as a catalogue of worlds to buy, could
  be read as the app's own store. **The owner's decision when a store build
  is made.** Decided 2026-12-08: Cyberspace is the default search engine,
  changeable in Settings like any browser's, not a shopfront ([brand.md](brand.md)).
- [ ] **Never present other experiences as purchasable from inside the app**
  (App Policies 3.1.2).
- [ ] **Links that leave the app use the default external browser** (App
  Policies 2.1.5). For a browser this has to be argued as a special case.

### Technical requirements (VRCs)

- [ ] A supported SDK and engine version (VRC.Quest.Packaging.4).
- [ ] 64-bit only. Our builds are ARM64 only already.
- [ ] Signed with APK signature scheme v2, with **BitBrowser's own key**,
  kept and backed up by the owner.
- [ ] Only the permissions it needs (VRC.Quest.Security.2): review Wolvic's
  list when forking.

### Privacy, safety and rating

- [ ] **A privacy policy at a public address,** saying what is collected, how
  it is used and how a person asks for their data (VRC.Quest.Privacy.1 to
  4).
- [ ] **Pass Meta's Data Use Checkup** (VRC.Quest.Privacy.5).
- [ ] **A way for people to report conduct** to us (VRC.Content.3, required).
  A way to hide unwanted content is recommended (VRC.Content.4).
- [ ] **An IARC age rating** (App Policies 5.2.1) and Meta's age-group
  self-certification (<https://developers.meta.com/vr/policy/age-groups/>).

### Support

- [ ] **180 days' written notice before ending support** (App Policies
  6.3.2).

## Not found

- Any rule written for third-party browsers on the store (engine, update
  cadence, user agent). Wolvic was listed there, so a browser can be.
- Any rule on cryptocurrency, blockchain or NFTs.
- A separate developer-mode terms document.
- Meta's brand-site wording for "works on Meta Quest".
