# Your computers, over every world: the plan

**Asked:** 2026-12-09, by the owner, through the BitPortal Orchestrator (NSWP
`docs/backlog/your-computers-in-every-world.md`): his terminal, through the
Bridge, from inside every world, "friction to a bare minimum". BitPortal
builds it into its shell's menu first; BitBrowser builds its side after, so
the rows match. **Planned, not built.**

## The rule this keeps

The owner's rule for BitBrowser: **no Bitcoin, no payment code and no signer
in the browser.** A terminal needs a grant signed by the visitor's key. So
BitBrowser doesn't sign anything itself. The signing stays where it is today:
in BitPortal's own page, with BitLogin's signer. BitBrowser only gives that
page a place over the world that no world can reach.

## The shape

1. **BitPortal's "Your computers" as a page of its own** (BitPortal's ask,
   for example `https://portal.bitblocks.network/computers/`). It's the same
   code as the rows in BitPortal's menu, so the two match: the list, adding a
   computer, and a terminal. It runs on BitPortal's origin with BitPortal's
   storage and BitLogin's signer, exactly as in BitPortal's room.
2. **In BitBrowser, Where to? gets "Your computers".** It opens that page in a
   **panel owned by the browser**: a web page in its own tab, not the world's,
   drawn over the world like Settings. It has no opener and no link to the
   world's page. A world can't script it, can't see it and isn't told it's
   open. Its input comes only from the controllers while it's up, as with every
   BitBrowser panel.
3. **Through doors.** Because the panel's tab is the browser's, not the
   world's, a door changes only the world below. A terminal left open is still
   there when Where to? → Your computers is opened in the next world; it can
   stay drawn as the visitor walks through, if the owner wants that.
4. **In a headset.** Typing is Wolvic's keyboard into that panel (the same
   path as any page's text box; being fixed now for the drop page). Adding a
   computer, with its key shown whole and confirmed in VR, is BitPortal's page
   doing what it does on a flat screen.
5. **The Bridge's own question at the computer stays,** as the one safety a
   page can't answer for.

## What it rests on

- **The trusted panel** ([trusted-panel.md](trusted-panel.md)), built but not
  yet seen on the headset: readable text at that distance is the first check.
- **Typing into a page in BitBrowser**, broken on the drop page as of
  2026-12-09 and being traced.
- **BitPortal's standalone page.** Nothing in BitBrowser needs to change in
  the protocol or in the kit.

## Roughly how long

After BitPortal's page exists and typing works: about a week. That covers the
panel's own tab, the Where to? row, keeping it through doors, and a pass on
the headset.

## Open for the owner

- Whether the terminal panel should **stay drawn while walking** through a
  door, or reopen from Where to? in the next world.
- If anyone proposes a signer inside BitBrowser instead (signing grants
  natively), that changes the owner's rule above and is his call alone.
