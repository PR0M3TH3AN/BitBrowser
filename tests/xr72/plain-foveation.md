# Private GLES trial with plain QCOM foveation

Use a separate experimental ANGLE build. Leave the normal series and smoke
tests unchanged. This trial has no APK, device result or release approval.

On the December 30 speed build the scaled X10 run said “refused” at all
nine stops. That build predates Chromium 0071. A shared image arriving at
the old dimensions can explain a refusal. The results do not establish
that Adreno rejected a matching image. Check the normal series first.

If a matching image fails after setup succeeds, one remaining candidate
is the interaction of QCOM scaled bins, the shared image and implicit MSAA.
The normal GLES path first asks for enable plus scaled bins where offered.
It falls back to enable alone on an immediate setting error. A later
incomplete framebuffer arrives too late for that retry.

This optional patch requests just GL_FOVEATION_ENABLE_BIT_QCOM on a fresh
driver texture, without selecting a tile method. It preserves both optical
centres, gains, density floor, smoothing, dimensions and the shared target.
It never retries on an already configured image. It leaves Vulkan, the
shell and the visitor's setting alone. An unconfirmed or unsupported
combination is not a reason to change the default.

The trial also makes two reports conservative. While the request has yet to
reach GLES, note 512 means no answer, even if ANGLE's front end echoes the
requested enable bit. If any extra point fails, the trial attempts to
clear gain and returns refused with note 256. An untouched extra point can
force full density throughout the image. Do not compare such a run as an
isolated scaled-bin change.

## Replay without a build

Set ANGLE to a patched ANGLE root and WVRROOT to its matching Chromium root.
Start after the normal patches through ANGLE 0003 and Chromium 0071, or the
corresponding M158 port. Run from the BitBrowser repository root.

```sh
sh tests/xr72/plain-foveation.sh "$ANGLE" "$WVRROOT"
```

The script copies the affected sources, exercises both variants and removes
its temporary files. For a sparse tree set ANGLE_HEADERS to a matching tree
with the Khronos includes. It compiles the actual attachment setup and texture
answer methods against a simulated GL driver. The mock fails a framebuffer
when scaled bins were selected to exercise the hypothesis. It does not test
a physical device, driver or Android integration.

## Hardware decision

Use separate disposable ANGLE trees. Apply the optional patch only to the
trial tree, after the normal patches. Apply the Chromium follow-up diagnostic
to both variants if testing a suspected framebuffer failure.

```sh
git -C "$ANGLE" apply --check "$PWD/tests/xr72/plain-foveation.patch"
git -C "$ANGLE" apply "$PWD/tests/xr72/plain-foveation.patch"
```

On one headset compare fresh sessions at one fixed eye size, base layer,
4× in-place MSAA, ordinary high strength, same poses and measured refresh.
Use a neutral off run, the normal build and the trial, then reverse the
order. Repeat separately at 100% and 75%. Do not count diagnostic frames.
Watch both eyes for missing frames, shifted centres, seams, blur and shimmer.

* A mismatched image, context reset or missing status is inconclusive.
* Follow [foveation-followup.md](foveation-followup.md) when status is
  incomplete. A failed or unknown request or a nonzero setup note needs
  investigation before attributing a difference to the tile method.
* Driver confirmation only says the enable bit came back. The device can
  choose the same method or save nothing. Require the requested strength,
  confirmed driver reading, clean notes and a complete matching framebuffer.
  Also compare stripe and point readings, GPU time and delivered frames.
  The pattern is synthetic. Only repeatable real workload savings with
  acceptable visual results support adoption.
