"""Check window resources after applying the Wolvic series. Run with the shell root as the argument."""
from pathlib import Path
import sys
from xml.etree import ElementTree as ET

res = Path(sys.argv[1]) / "app/src/main/res"
android = "{http://schemas.android.com/apk/res/android}"
app = "{http://schemas.android.com/apk/res-auto}"


def views(layout):
    root = ET.parse(res / "layout" / (layout + ".xml"))
    return {v.get(android + "id").split("/")[-1]: v for v in root.iter() if v.get(android + "id")}


def dp(value):
    return int(value.removesuffix("dp"))


dock = views("tray")
destinations = [key for key in dock if key.startswith("dock_")]
assert destinations == ["dock_browser", "dock_agents", "dock_files", "dock_wallet", "dock_phone",
                        "dock_room", "dock_put_back", "dock_menu"]
# Room layout's two signs take a place, and widen the dock, only while the room is showing.
room_signs = ["dock_room", "dock_put_back"]
for name in room_signs:
    assert dock[name].get(android + "visibility") == "gone"
assert {"time", "wifi", "headset", "percent", "grip"} <= dock.keys()
assert "WindowPlacement.FRONT" in dock["grip"].get(app + "visibleGone")
style = ET.parse(res / "values/bb_window.xml").find("style[@name='BitDockButton']")
attrs = {node.get("name"): node.text for node in style}
assert dp(attrs["android:layout_height"]) >= 48
assert dp(attrs["android:layout_width"]) >= 48
for name in destinations:
    assert dock[name].get("style") == "@style/BitDockButton"
    assert dock[name].get(android + "text")
    icon = dock[name].get(android + "drawableTop").split("/")[-1]
    assert (res / "drawable" / (icon + ".xml")).is_file()
dims = {node.get("name"): node.text for node in ET.parse(res / "values/dimen.xml").getroot()}
row = ET.parse(res / "layout/tray.xml").find("./LinearLayout/LinearLayout")
width = 2 * dp(row.get(android + "paddingHorizontal"))
extra = 0
for child in row:
    if (child.get(android + "id") or "").split("/")[-1] in room_signs:
        extra += dp(attrs["android:layout_width"]) + 2 * dp(attrs["android:layout_marginHorizontal"])
        continue
    if child.get("style") == "@style/BitDockButton":
        width += dp(attrs["android:layout_width"]) + 2 * dp(attrs["android:layout_marginHorizontal"])
    else:
        width += dp(child.get(android + "layout_width")) + 2 * dp(child.get(android + "layout_marginHorizontal", "0dp"))
assert width <= dp(dims["tray_width"])
assert extra > 0 and width + extra <= dp(dims["tray_width_room"])
assert dp(row.get(android + "layout_height")) + dp(dock["grip"].get(android + "layout_height")) <= dp(dims["tray_height"])
print("Dock fits", width, "of", dims["tray_width"], "with all six destinations visible;",
      width + extra, "of", dims["tray_width_room"], "with Room layout's two signs")

tabs = views("tabs_bar_horizontal")
assert {"brand", "tabsRecyclerView", "add_tab", "overview", "expand"} <= tabs.keys()
assert "isPrivateSession" in tabs["brand"].get(android + "text")
assert "!viewModel.isPrivateSession" in tabs["sync_tabs"].get(app + "visibleGone")
assert {"tab_title", "tab_favicon", "tab_close_button"} <= views("tabs_bar_item_horizontal").keys()
nav = views("navigation_bar_navigation")
assert {"backButton", "forwardButton", "reloadButton", "homeButton", "urlBar", "moveBar"} <= nav.keys()
for control in ["profileButton", "downloadsButton"]:
    visibility = nav[control].get(app + "visibleGone")
    assert all("!viewmodel." + name in visibility for name in ("isPrivateSession", "isKioskMode", "isFocused"))
assert "!tray.isVisible" in nav["menuButton"].get(app + "visibleGone")
# One Menu button: the house goes only where the door stands above the page, and wherever the dock
# is away Menu is in sight: the address bar, a page or film that fills the window, a film all around.
assert "!tray.homeDoor" in nav["homeButton"].get(app + "visibleGone")
assert "!tray.oneMenu" in nav["downloadsButton"].get(app + "visibleGone")
assert "fullScreenMenuButton" in views("navigation_bar_fullscreen")
assert "mediaMenuButton" in views("media_controls")
# A seventh button in a film's controls widens the bar by one button: six fill it today.
assert dp(dims["media_controls_panel_width"]) - 2 * 10 == 6 * dp(dims["media_controls_button"])
assert "!tray.isVisible" in nav["moveBar"].get(android + "visibility")
url = views("navigation_url")
assert {"tracking", "insecureIcon", "drm", "popup", "webxr", "microphoneButton", "bookmarkButton", "urlEditText"} <= url.keys()
assert "profileButton" not in url
print("Tab controls, private and kiosk exclusions, dock fallback, and address controls present")

# The artwork may shrink, the pointer targets must remain usable.
def artwork(name, size):
    item = ET.parse(res / "drawable" / (name + ".xml")).find("item")
    assert dp(item.get(android + "width")) == dp(item.get(android + "height")) == size
    assert (res / "drawable" / (item.get(android + "drawable").split("/")[-1] + ".xml")).is_file()


artwork("bb_window_door", 24)
assert tabs["brand"].get(android + "drawableStart") == "@drawable/bb_window_door"
for name in destinations:
    artwork(dock[name].get(android + "drawableTop").split("/")[-1], 20)
assert not {"left_controller", "right_controller", "headset_battery_indicator"} & dock.keys()
assert dock["headset_icon"].get(android + "src") == "@drawable/bb_power"
assert ET.parse(res / "drawable/bb_power.xml").find(".//clip") is not None
for name in ["bb_tab_strip", "bb_surface", "bb_window_selected", "bb_grip"]:
    assert ET.parse(res / "drawable" / (name + ".xml")).find(".//gradient") is not None
for name in ["bb_control_bg", "bb_tab"]:
    states = ET.parse(res / "drawable" / (name + ".xml")).getroot()
    assert states.find(f"item[@{android}state_selected='true']").get(android + "drawable") == "@drawable/bb_window_selected"
    for state in ["pressed", "hovered", "focused"]:
        assert states.find(f"item[@{android}state_{state}='true']") is not None

# The APK review uses the new-window dimensions. Existing preferences and
# restored windows must remain valid, including the old 16:9 preset.
java = res.parents[1] / "common/shared/com/igalia/wolvic"
settings = (java / "browser/SettingsStore.java").read_text()
assert "WINDOW_HEIGHT_DEFAULT = 340;" in settings
assert "WINDOW_WIDTH_DEFAULT = 800;" in settings
assert "PRESET_4(800, 450)" in settings
assert "CYLINDER_DENSITY_ENABLED_DEFAULT = 8400.0f;" in settings
assert "CYLINDER_DENSITY_MULTIPLE = 4680.0f;" in settings
windows = (java / "ui/widgets/Windows.java").read_text()
assert "forcedCurvedMode ? SettingsStore.CYLINDER_DENSITY_MULTIPLE : density" in windows
assert "newWindow.getPlacement().height = aState.textureHeight" in windows
tray = (java / "ui/widgets/TrayWidget.java").read_text()
for status in ["tray_status_left_controller", "tray_status_right_controller", "tray_status_headset"]:
    assert status in tray
assert "setContentDescription(batterySummary())" in tray
print("Wide preset, compact artwork, power details, feedback and multiple-window geometry present")

# The icon layer starts without drawable state before first hover.
tint = attrs["android:drawableTint"].split("/")[-1]
palette = ET.parse(res / "color" / (tint + ".xml")).getroot()
assert not any(item.get(android + "state_enabled") == "false" for item in palette)
assert palette[-1].get(android + "color") == "#DEECFF"
assert dp(attrs["android:paddingTop"]) >= 6
print("Dock glyphs have an enabled resting color and upper inset")
