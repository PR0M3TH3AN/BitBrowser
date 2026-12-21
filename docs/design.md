# BitBrowser's look: the design guide

The reference for everything shown inside BitBrowser: the browser's own window, dock, menu, settings and prompts, and
any BitLogin, BitRelay or BitAgents screen that comes into it (sign-in, Drive and files, the Agents tab). Written
2026-12-21 at the owner's request ("keep that going when/if we need to integrate any BitLogin or BitRelay or BitAgents
stuff"). It is taken from the Dev build `bitbrowser-dev-2026-12-21-picker` (wolvic patches 0096–0114). Each section
names the files where the values live, so the code stays the source and this page says why.

**Rule:** a new screen inside BitBrowser uses these colours, this type, these shapes and these sizes. If it needs
something this page doesn't have, add it here in the same PR. The BitBrowser agent reviews the look of any BitLogin,
BitRelay or BitAgents screen before it ships in BitBrowser.

## The idea

- **Dark navy glass in a dark room.** Surfaces are deep navy, lit from above (a vertical gradient a little lighter at
  the top), with a thin cool-blue edge. Nothing is pure black or pure white.
- **One accent: ice.** `#65E5FF` marks what is selected, focused or the main action. It is never used for decoration.
- **Native, not web.** The window, dock, menu, picker and settings are Android views drawn by the browser (no web page,
  no remote assets), so they're crisp on the headset and can't be spoofed by a site.
- **Big and calm.** Sized to be read and pointed at from arm's length with a controller: large type, large targets,
  generous gaps, no motion beyond state changes.

## Colour

| Name | Value | Use |
|---|---|---|
| Ink | `#101E34` | panel background (menu, settings, picker) |
| Rail | `#091425` | the menu's left navigation rail |
| Card | `#172842` | a row, card or ordinary button at rest |
| Line | `#2D405A` | card edges and rules; panel edge `#6784A5`, button edge `#425B77` |
| On | `#143C56` | a selected navigation row (edge `#276786`) |
| Text | `#F7FAFF` | titles and main text |
| Soft | `#B2C7DF` | secondary text, the clock and battery, chevrons |
| Ice | `#65E5FF` | selected, focused, primary action; text on ice is `#052038` |
| Icon | `#87DEFF` | row icons; dock icons `#DEECFF`, white on hover |
| Disabled | `#839BB6` at 40% | controls that can't be used |

**Surfaces with depth** (window frame, dock, tabs): a gradient from `#1B304C` through `#102037` to `#0A1528`, edge
`#557393`. A hovered or pressed control goes `#316186` → `#1D3856` with an ice-blue edge `#83EBFF`. A selected one
goes `#18536E` → `#102E47`.

**The Agents workspace is the one exception.** It wears BitPortal's Agents palette so it reads as the same product
on the web and in the headset: paper `#04070B`, surface `#0A1118`, raised `#101A24`, the green accent `#3DF2A0`, ink
`#E9F3F2`, quiet `#B3C6CE` and hairline `#30444E`, with notched primary buttons (`AgentsStyle.java`). It sits inside
the BitBrowser frame, so the dock, rail and window around it stay navy and ice. Other BitAgents screens follow the
same split.

Files: `res/values/colors.xml` (`bb_settings_*`), `res/color/bb_*.xml`, `res/drawable/bb_*.xml`, the constants at the
top of `BitMenuView.java` and `FileGallery.java`, and `AgentsStyle.java`.

## Type

- **One family: Ubuntu** (`res/font/bb_ubuntu.ttf`), regular and bold, without the font's extra padding. No
  all-capitals.
- **Sizes**, in dp, for the menu at its native size: page title 27 bold, row title 21 bold, button 20 bold, rail
  item 22 (19 in a section list), row detail 17, note 19, clock and battery 18, text input 20.
- **Settings and documents** are smaller because they sit in a smaller panel: buttons 14sp, document headings 16sp,
  paragraphs 15sp with 1.12 line spacing. Dock labels are 12dp.
- At most two lines in a row, ending in "…". Say things plainly; text is in sentence case.

## Shape and spacing

- **Corners:** panels 22, menu cards and buttons 15, notes 17, the window surface 18, the address field 13, window
  controls 12, settings buttons and tabs 10. Edges are always 1 dp.
- **Targets:** a menu row is at least 78 tall, a primary action 55, a rail item 60, a dock button 60 × 54, a picker
  button 54, a settings button 36 tall and 94 wide, a document button 156 × 44. Nothing a hand points at is smaller
  than 36.
- **Gaps:** 8 between rows, 12 before an action, 14 after a note, 16 after a title. Rows are padded 18 at the start
  and 15 at the end; icons get 16 to their text.
- **Icons** are line icons from `res/drawable/bb_*.xml`, 24–28 in rows and buttons and 22 for the trailing chevron.
  Add new ones in the same style, not from another set.

## Controls and states

Every control has four looks: at rest, hovered or focused (the controller points at it), pressed, and selected.
Hovered and focused look the same, so pointing shows exactly what the trigger will press.

- **Primary button:** ice fill, dark text, hovered `#A3F4FF`. One per screen at most.
- **Ordinary button and row:** card fill and line edge; hovered `#305170` with an ice edge; pressed `#4481A1`.
- **Navigation:** the selected item has the On fill, ice icon and text, bold.
- **Switches and choices:** the settings theme (`bb_settings_knob`, `_track`, `_choice`): ice when on, soft when off.
- **Prompts and dialogs:** an ink panel, the title centred, an ordinary button for the way back and one primary button
  44 tall (`bb_prompt_primary`). The Airlock, permissions, Save and sign-in questions all use these (wolvic 0115).
  The buttons sit centred under the text, the way back first. A panel is as tall as what it says, set once as it
  opens, so its buttons never move under a controller. A line beside a tick box says what is true for the box as it
  stands. Say what will happen, not which settings are on.
- **The trusted panel's address bar:** the window's surface, the site's name in bold and the rest of the address soft.
  Dictate is primary, and takes the selected look while it listens.
- **Notes:** `#102F48` fill, no edge, `#D1E3F7` text, for status and explanations, never for actions.
- **No motion:** state changes are immediate. No sliding, fading or bouncing in the headset.

## Layout on the Quest

- **The window** is the active page with its address bar and controls on the frame, and a dock under it: Browser,
  Agents, Files, Wallet, Phone and Menu, with the time, Wi-Fi, headset battery and a grip to move the window
  (wolvic 0102, 0104).
- **The menu** (`BitMenuView`, 1104 × 676) has a rail on the left (Profile, Agents, Files, Wallet, Browser, Phone,
  Settings, Updates) and the page on the right: a title, then rows, notes and at most one primary action. One menu
  is shown at a time, over the current session (0106).
- **The Agents workspace** (`AgentsSurface`, 1104 × 608) is BitPortal's workspace on a browser-owned surface opened
  from the menu or dock (0112, 0113). Over a world it floats as a trusted panel with its address shown above it.
- **The file picker** (`FileGallery`) is an ink panel titled "Choose a file" with Grid and Large views, uncropped
  previews (175 tall in Large), Cancel and a primary Choose (0114).
- **Tabs, settings, first run and documents** use the same navy and ice theme (0109, 0110, 0111).
- **Trusted things carry their address.** A panel showing a site, sign-in or approval shows its address on the
  browser's own surface, where the page can't draw over it.

## Bringing in BitLogin, BitRelay or BitAgents screens

1. **Prefer native.** A sign-in step, a file list or a status page inside BitBrowser is drawn by the browser in this
   style. Web pages from those services are used only where the service itself is the product, like the Agents
   workspace.
2. **When it is a web page,** it shows inside the BitBrowser frame with its address visible, at the panel sizes
   above. Ask the service to use this guide's colours, type and target sizes (or its own palette, as BitPortal's
   Agents does) and to be legible at 1104 wide.
3. **Before it ships,** send the BitBrowser agent screenshots or the page address. It checks colour, type, sizes,
   states and that the trusted address shows, and answers with what to change.

## Not yet in this style (to fix)

- **Small leftovers:** the date and colour pickers inside their prompts, and the old-version and voice-search dialogs,
  keep Android's or Wolvic's own look.
- **The home page** (`brand/home/index.html`) has its own web palette (`#04060B`, cyan `#37E6FF`, Inter and Space
  Grotesk). It is the door into Cyberspace and may stay brighter, but its search field and buttons should match the
  native ones.

Screenshots are not committed. The native views can be drawn to pictures on a computer (Robolectric's native graphics,
against a finished build), so a change of look is checked by eye before it reaches a headset.
