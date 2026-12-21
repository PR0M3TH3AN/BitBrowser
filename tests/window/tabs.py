"""Run on an applied Android shell. Keep the switcher and window controls native."""
from pathlib import Path
from xml.etree import ElementTree as ET
import sys

app = Path(sys.argv[1]) / "app/src"
res = app / "main/res"
src = app / "common/shared/com/igalia/wolvic"
a = "{http://schemas.android.com/apk/res/android}"
bind = "{http://schemas.android.com/apk/res-auto}"


def layout(name):
    root = ET.parse(res / f"layout/{name}.xml").getroot()
    return root, {v.get(a + "id").split("/")[-1]: v for v in root.iter() if v.get(a + "id")}


def dp(xml, name):
    return int(xml.get(a + name, "0dp").removesuffix("dp"))


root, panel = layout("tabs")
assert root.get(a + "layout_height") == "wrap_content"
assert panel["tabsRecyclerView"].get(a + "layout_height") == "wrap_content"
assert panel["tabsPrivate"].get(a + "visibility") == "gone"
assert all(panel[f"tabs{key}Button"].get("style") == "@style/BitTabsButton" for key in (
    "Select", "Done", "Close", "Bookmark", "CloseOthers", "CloseAll", "SelectAll", "Unselect"))

_, card = layout("tab_view")
assert card["tabViewPreview"].get(a + "src") is None
assert card["tabFallback"].get(a + "layout_gravity") == "center"
assert dp(card["tabViewCloseButton"], "layout_width") >= 32
# RelativeLayout's below rule includes the preview's bottom margin, placing text off-card.
limit = dp(card["tabPreviewFrame"], "layout_marginBottom")
for key in ("tabViewTitle", "tabViewUrl"):
    line = card[key]
    assert line.get(a + "layout_alignParentBottom") == "true"
    assert line.get(a + "ellipsize")
    height = dp(line, "layout_height")
    assert height > 0 and height + dp(line, "layout_marginBottom") <= limit
    limit = dp(line, "layout_marginBottom")

_, controls = layout("top_bar")
background = controls["multiWindowControlsContainer"].get(a + "background")
assert "isPrivateSession" in background and "bb_private_address" in background
for side in ("Left", "Right"):
    move = controls[f"moveWindow{side}Button"]
    assert "WindowPlacement." + side.upper() in move.get(a + "enabled")
for key in ("moveWindowLeftButton", "closeWindowButton", "moveWindowRightButton"):
    assert controls[key].get("style") == "@style/BitWindowMove"
    assert controls[key].get(a + "contentDescription")
    assert "isPrivateSession" in controls[key].get(bind + "privateMode")
activity = (src / "VRBrowserActivity.java").read_text()
opening = activity.split("private void openTabsInVr()", 1)[1].split("mVrTabs.open(", 1)[0]
assert "mVrTabs.setPrivateMode(" in opening
print("Tab panel sizing, card text bounds, multi-select, window controls and XR mode passed")
