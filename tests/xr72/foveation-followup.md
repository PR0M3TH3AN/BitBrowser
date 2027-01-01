### Foveation after a matching framebuffer fails

Apply `foveation-followup.patch` to Chromium after the normal series through
0071 or after the M158 port. Test the unmodified input with
`WVRROOT=/path/to/chromium/src sh tests/xr72/foveation-followup.sh`.
The host test compiles the actual Blink diagnostic and GPU probe with fake GL
and logging. It leaves the input tree untouched.

For a private diagnostic launch enable
`--enable-features=BitBrowserFoveationFollowup`. Compare separate fresh
sessions at 100% and 75% scale using the same base layer, 4x smoothing, headset,
requested refresh, ordinary high setting and scene. Exclude the extra probe
frames from timing. Look for `BitBrowser fov: attachment after request` in
the local device log. If a matching framebuffer really fails, expect two
lines. The first has the requested level in `effective`. The next matching
fallback has zero. A resize clears the pending sample. Another active level
also cancels it. A size mismatch alone triggers neither line.

* Framebuffer status 36053 means complete. If the fallback also fails, investigate
  the shared-image and depth attachment setup before attributing the failure
  to foveation. Zero status or a reset leaves that observation inconclusive.
* `enabled` is 1 for a reported texture enable bit, 0 for a negative answer,
  and -1 for unknown. This bit alone does not prove reduced shading. An off
  request may still leave it set with zero gain. Interpret nonnegative
  `notes` using docs/gpu-time.md. In particular 32768 is unsurprising
  on a fallback texture where no request was sent.
* The images may use different backing buffers. A failed request followed by a
  complete fallback isolates a candidate interaction, without identifying the
  incompatible attachment. Verify savings on hardware with matched off/on
  runs using GPU time, stripe and point readings and observed frame cadence.

No new website fields, extra draws, smoothing changes or forced requests.
