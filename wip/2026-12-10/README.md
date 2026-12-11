# Work in progress, 2026-12-10 (a backup, not yet patches)

Uncommitted changes in the engine and app trees, saved here in case the
build laptop is lost. Apply with `git apply` in each tree. They become
numbered patches in patches/ once the owner has checked them on the headset.

- chromium.diff: engine. The VR permission and refusal log lines; the
  "blurred" state always sent when the panel goes and at each session's start
  (hands back after a dropped sign-in); the new-window opener log; can("windows").
- wolvic.diff: app. The per-session permission handler stack (Back into VR);
  a window shown as a panel is handed to the flat browser when VR ends; the
  keyboard under the panel; the address strip over the panel; a window closing
  itself, or Back, returns to the page that opened it.
