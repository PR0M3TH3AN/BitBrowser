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
assert destinations == ["dock_browser", "dock_agents", "dock_files", "dock_wallet", "dock_phone", "dock_menu"]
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
for child in row:
    if child.get("style") == "@style/BitDockButton":
        width += dp(attrs["android:layout_width"]) + 2 * dp(attrs["android:layout_marginHorizontal"])
    else:
        width += dp(child.get(android + "layout_width")) + 2 * dp(child.get(android + "layout_marginHorizontal", "0dp"))
assert width <= dp(dims["tray_width"])
assert dp(row.get(android + "layout_height")) + dp(dock["grip"].get(android + "layout_height")) <= dp(dims["tray_height"])
print("Dock fits", width, "of", dims["tray_width"], "with all six destinations visible")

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
assert "!tray.isVisible" in nav["moveBar"].get(android + "visibility")
url = views("navigation_url")
assert {"tracking", "insecureIcon", "drm", "popup", "webxr", "microphoneButton", "bookmarkButton", "urlEditText"} <= url.keys()
assert "profileButton" not in url
print("Tab controls, private and kiosk exclusions, dock fallback, and address controls present")
