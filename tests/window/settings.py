"""Check the native Settings resources in a shell with the Wolvic series applied."""
from pathlib import Path
import sys
from xml.etree import ElementTree as ET

res = Path(sys.argv[1]) / "app/src/main/res"
android = "{http://schemas.android.com/apk/res/android}"
layout = res / "layout"


def read(path):
    return ET.parse(path).getroot()


def by_id(tree, name):
    return next(node for node in tree.iter() if node.get(android + "id") == "@+id/" + name)


def style(name):
    node = read(res / "values/bb_settings.xml").find(f"style[@name='{name}']")
    return {item.get("name"): item.text for item in node}


pages = []
for path in sorted(layout.glob("options_*.xml")) + [layout / "setting_dialog.xml"]:
    root = read(path)
    if not any(node.tag.endswith(".SettingsHeader") for node in root.iter()):
        continue
    pages.append(path.stem)
    panel = next(child for child in root if child.tag != "data")
    assert panel.get(android + "background") == "@drawable/bb_settings_panel", path
    for node in panel.iter():
        assert node.get("style") not in ("@style/customScrollViewStyle", "@style/customRecyclerViewStyle"), path
        if node.tag.endswith("ScrollView"):
            assert node.get("style") == "@style/BitSettingsScroll", path

# An explicit zero inset once left the controller options touching the panel border.
controller = by_id(read(layout / "options_controller.xml"), "scrollbar")
inset = controller.get(android + "paddingStart", style("BitSettingsScroll")["android:paddingStart"])
assert int(inset.removesuffix("dp")) > 0
# CustomRecyclerView casts the fast scroll thumb to StateListDrawable.
thumb = style("BitSettingsList")["fastScrollVerticalThumbDrawable"].split("/")[-1]
assert read(res / "drawable" / f"{thumb}.xml").tag == "selector"
assert len(pages) >= 21 and {"options_display", "options_privacy", "options_bitlogin"} <= set(pages)
assert by_id(read(layout / "settings.xml"), "optionsLayout").get(android + "background") == "@drawable/bb_settings_panel"
header = read(layout / "options_header.xml")
for name in ("backButton", "helpButton"):
    assert by_id(header, name).get(android + "onClick")
assert by_id(header, "display_language_title").get(android + "text") == "@{title}"
assert by_id(read(layout / "options_footer.xml"), "resetButton").get(android + "onClick")
# DisplayOptionsView maps the built-in home page to index 1, with user URLs at 2.
choices = read(res / "values/options_values.xml").find("string-array[@name='developer_options_homepage']")
assert [i.text for i in choices] == [
    "@string/developer_options_homepage_new_tab", "@string/bb_settings_brand",
    "@string/developer_options_homepage_other",
]
assert read(res / "values/bb_settings.xml").find("string[@name='bb_settings_brand']").text == "BitBrowser"
assert by_id(read(layout / "setting_switch.xml"), "settings_switch").get("style") == "@style/BitSettingsSwitch"
assert style("BitSettingsSwitch")["android:trackTint"] == "@color/bb_settings_track"
track = read(res / "color/bb_settings_track.xml")
for state in ("enabled", "focused", "hovered", "pressed", "checked"):
    assert any(android + "state_" + state in item.attrib for item in track), state
assert track[-1].get(android + "color") != next(
    i.get(android + "color") for i in track if i.get(android + "state_checked") and len(i.attrib) == 2)
print(f"Settings root, {len(pages)} panels, navigation, home choices and switch states passed")
