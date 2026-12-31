#!/bin/sh
# From BitBrowser: sh tests/eye-rect/test.sh /path/to/patched/wolvic
set -eu
here=$(cd "$(dirname "$0")" && pwd)
main=$1/app/src/main/cpp
xr=$1/app/src/openxr/cpp
check() {
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -fsyntax-only -I"$main" "$@" "$here/EyeRectTest.cpp"
}
check -DOCULUSVR -DOPENXR -DEXPECT_TRIAL=0
check -DBITBROWSER_PRIVATE_EYE_RECT=1 -DEXPECT_TRIAL=0
check -DOCULUSVR -DOPENXR -DBITBROWSER_PRIVATE_EYE_RECT=1 -DSTORE_BUILD -DEXPECT_TRIAL=0
check -DOCULUSVR -DOPENXR -DBITBROWSER_PRIVATE_EYE_RECT=1 -DEXPECT_TRIAL=1

# Check that the tested geometry is on the plain draw path, that submission
# uses the released eye, and that no late or failed round resets that extent.
python3 - "$main" "$xr" <<'PY'
import sys
from pathlib import Path
main, xr = map(Path, sys.argv[1:])
browser = (main / 'BrowserWorld.cpp').read_text()
device = (xr / 'DeviceDelegateOpenXR.cpp').read_text()
swap = (xr / 'OpenXRSwapChain.cpp').read_text()
assert browser.count('m.device->SetImmersiveSize(') == 3
assert browser.count('#if !BITBROWSER_RECT_TRIAL\n        m.device->SetImmersiveSize(') == 2
plain = browser.split('BrowserWorld::TickImmersive() {')[1].split('m.frameEndHandler =')[0]
tokens = ['if (!acquired || m.webXRInterstialState', 'DrawImmersiveWithPanel(aEye)',
          '!covering && !m.overlapFrames && CopyTrial::Active()', 'eye_trial::WholePair(',
          'StillPresentingFrame()', 'WORLD_OVERLAY', 'widget->IsVisible()',
          'if (clear) m.device->SetImmersiveSize(', 'DrawImmersive(aEye)']
for token in tokens:
    plain = plain.split(token, 1)[1]
assert device.count('m.trialViewport = {};') == 2
assert 'm.sessionState != XR_SESSION_STATE_FOCUSED' in device
assert 'mImmersiveXrSessionType != ImmersiveXRSessionType::VR' in device
assert 'eye->trialImage.drawing = m.trialViewport;' in device
assert 'glViewport(rect.x, rect.y, rect.width, rect.height)' in device
assert 'viewSwapChain->trialImage.released.orFull(' in device
assert 'projectionLayerViews[i].subImage.imageRect.offset = {rect.x, rect.y};' in device
assert 'projectionLayerViews[i].subImage.imageRect.extent = {rect.width, rect.height};' in device
assert 'm.room.wanted || m.shouldUsePassthrough' in device
assert 'if (said == XR_SUCCESS && mShouldRender && mLastRound.eyes)' in device
assert 'trialImage.finish(XR_SUCCEEDED(result));' in swap
assert 'trialImage = {};' in swap.split('OpenXRSwapChain::Destroy()')[1]
print('PASS private build gates, both eye rectangles, rejected sizes, release and repeat, integration checks')
PY
