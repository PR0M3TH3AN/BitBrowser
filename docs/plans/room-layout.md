# Windows that fit your room

Asked by the owner, 2026-12-23. With the room showing, BitBrowser's windows are larger than the room, so three can't
be seen at once like monitors on a desk. They should be scaled, brought closer, arranged, and stay where they were put.
**Built (wolvic 0148), off at first, not tried on a Quest.**

![Today and the room layout, drawn to scale](room-layout.png)

## Why they are so large

A window is 4 m wide and stands 4.2 to 5.2 m away: about 55 degrees of view each. The smallest size only takes it to
2.8 m. Three of them span about 170 degrees. All three hang on one curve around the wearer and move as one.

## What it does

- **Room layout**, one switch under Passthrough in Menu, Settings, Quick settings. It is off at first. The first time, the windows stand in front of the
  wearer like monitors: 66 cm wide, 1.2 m away, about 32 degrees each.
- **Move:** hold the bar under a window and its controls, and point. It turns to face the wearer. The thumbstick brings it closer or
  pushes it away while held. With hands, reach out or pull back.
- **Size:** pull a lower corner. The page keeps its layout and grows or shrinks as a whole, from 30 cm to 2.5 m wide.
- **Remembered:** each window's place, distance and size, for this room. "Put windows back" returns to the first layout,
  in front of where the wearer looks.
- **The old way:** switch it off, and every window is laid out as before. The places are kept for next time. In a VR world nothing changes.

Smaller windows mean smaller text: at 66 cm and 1.2 m it is about three fifths of today's size to the eye.

## How it is built

1. **A place and scale for each window.** `BrowserWorld::LayoutWidget` puts every window, and its bars follow their
   parent's transform, scale included. A window gets one more transform there. In this layout windows are flat, not
   on the shared curve, and each hangs on its own instead of on the front one.
2. **The sharp layers.** `OpenXRLayerQuad` takes its pose from the transform but ignores its scale. It must divide the
   scale out of the pose and multiply it into the size, as `OpenXRLayerCylinder` already divides it out.
3. **Moving and sizing.** `WidgetMover` moves in the window's plane and within fixed limits, so this has its own sums
   (`RoomLayout.h`) and its own bar and corners, which are only felt where no window or control is.
4. **Remembering.** Places are kept in the headset's room space (`STAGE`), which the app already opens for worlds.
   A new boundary or another room moves that space, so when a window is more than 4.5 m away, all go back to
   the first layout. The headset's own spatial anchors would hold better. They need another permission, so they come
   later, if this isn't steady enough.
5. The keyboard and the menu open near the window in use, at a size that fits it.

## To check on a Quest

- Whether text can be read at 66 cm, and which first size feels right.
- Whether three windows and their bars cost frames compared with today.
- Whether the windows stand still while walking around them, and after taking the headset off.
