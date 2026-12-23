"""Check the native document and first-run screens in a patched Wolvic checkout."""
from pathlib import Path
import sys
from xml.etree import ElementTree as ET

res = Path(sys.argv[1]) / "app/src/main/res"
android = "{http://schemas.android.com/apk/res/android}"


def layout(name):
    return ET.parse(res / "layout" / f"{name}.xml").getroot()


def by_id(tree, name):
    return next(node for node in tree.iter() if node.get(android + "id") == "@+id/" + name)


strings = {s.get("name"): "".join(s.itertext())
           for path in ("strings.xml", "bb_documents.xml")
           for s in ET.parse(res / "values" / path).findall("string")}
licences = layout("terms_service_content")
# Settings and the inline disclosure already have their own title.
assert by_id(licences, "termsServiceTitle").get(android + "visibility") == "gone"
assert not list(licences.iter("ImageView"))
paragraphs = [node.get(android + "text") for node in licences.iter()
              if node.get("style") == "@style/BitDocumentParagraph"]
assert paragraphs == ["@string/bitbrowser_licences_" + part
                      for part in ("body", "components", "source", "warranty")]
copy = [strings[name.removeprefix("@string/")] for name in paragraphs]
assert "MIT" in copy[0]
for attribution in ("Wolvic", "Igalia", "Mozilla Public License 2.0", "Chromium",
                    "BSD 3-Clause", "ZXing", "Apache License 2.0"):
    assert attribution in copy[1], attribution
assert "github.com/PR0M3TH3AN/BitBrowser" in copy[2]
assert "no warranty" in copy[3]
policy = [node.get(android + "text") for node in layout("privacy_policy_content").iter("TextView")]
# Wolvic's policy says first that it doesn't cover the reports BitBrowser sends.
assert policy[:3] == ["@string/bb_policy_provider", "@string/bb_policy_not_reports",
                      "@string/privacy_policy_title"]
assert "BitBrowser sends to BitBlocks" in strings["bb_policy_not_reports"]
assert "Igalia" in strings["bb_policy_provider"] and "Wolvic" in strings["bb_policy_provider"]
dialog = layout("legal_document_dialog")
assert by_id(dialog, "optionsLayout").get(android + "background") == "@drawable/bb_settings_panel"
assert by_id(dialog, "scrollbar").get("style") == "@style/BitSettingsScroll"
for action in ("acceptButton", "declineButton"):
    button = by_id(dialog, action)
    assert button.get("style") == "@style/BitDocumentAction"
    assert button not in by_id(dialog, "scrollbar").iter()
welcome = layout("welcome_content")
primary = by_id(dialog, "acceptButton").get(android + "background").split("/")[-1]
selector = ET.parse(res / "drawable" / (primary + ".xml")).getroot()
assert selector.tag == "selector"
for state in ("pressed", "hovered", "focused"):
    assert any(item.get(android + "state_" + state) == "true" for item in selector)
assert by_id(welcome, "welcomeLicences").get(android + "visibility") == "gone"
assert by_id(welcome, "welcomeLicencesLink").get(android + "drawableEnd") == "@drawable/bb_document_toggle"
print("Native notices, attribution, welcome disclosure and fixed actions passed.")
