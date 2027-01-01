from pathlib import Path
import xml.etree.ElementTree as xml
import sys
root=Path(sys.argv[1])/'app/src'
j=root/'common/shared/com/igalia/wolvic'
m=root/'main'
ui=(j/'ui/widgets/settings/DeveloperOptionsView.java').read_text()
pref=(j/'utils/BitBrowserPerf.java').read_text()
activity=(j/'VRBrowserActivity.java').read_text()
world=(m/'cpp/BrowserWorld.cpp').read_text()
delegate=(m/'cpp/DeviceDelegate.h').read_text()
xr=(root/'openxr/cpp/DeviceDelegateOpenXR.cpp').read_text()
layout=xml.parse(m/'res/layout/options_developer.xml')
strings=xml.parse(m/'res/values/strings.xml')
assert sum(el.get('{http://schemas.android.com/apk/res/android}id')=='@+id/world_refresh_switch' for el in layout.iter())==1
assert len(strings.findall("string[@name='bitbrowser_world_refresh']"))==1
assert 'private static volatile boolean sWorldRefresh = false;' in pref
assert 'DeviceType.getType() == DeviceType.MetaQuest3' in pref
assert 'DeviceType.getStoreType() == DeviceType.StoreType.NONE' in pref
assert 'setWorldRefresh(false, true)' in ui
assert 'setWorldRefreshNative(com.igalia.wolvic.utils.BitBrowserPerf.worldRefresh())' in activity
assert 'setWorldRefreshNative(false)' in activity
assert 'JNI_METHOD(void, setWorldRefreshNative)' in world
assert 'GetImmersiveXRSessionType() == DeviceDelegate::ImmersiveXRSessionType::VR' in world
assert 'bool mWorldRefresh { false };' in delegate
assert xr.count('m.UpdateDisplayRefreshRate(mWorldRefresh)')==2
assert 'deviceType == device::MetaQuest3' in xr and 'renderMode == device::RenderMode::Immersive' in xr
print('PASS wiring, defaults and UI')
