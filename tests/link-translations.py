"""Check full app translation catalogs, Android strings, artwork assets, and menu icons."""
from pathlib import Path
import json
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
shell = (root / "MusicPlayerContent/PlayerShell.qml").read_text(encoding="utf-8")

# 1. Verify legacy Local Link TSV still covers Local Link strings cleanly.
link_sources = [shell[shell.index("id: linkPanel"):shell.index("visible: settingsPanel.category === 0")]]
link_sources.extend(path.read_text(encoding="utf-8") for path in (root / "src").glob("Link*.cpp"))
link_labels = {"Select for Local Link…", "Share via Local Link…"}
tr_pattern = re.compile(r'\b(?:qsTr|tr)\("((?:\\.|[^"\\])*)"\)')
for source in link_sources:
    link_labels.update(tr_pattern.findall(source))
catalog = (root / "src/LinkTranslations.tsv").read_text(encoding="utf-8")
seen = set()
for row in catalog.splitlines():
    source, tr, az = row.split("\t")
    assert source not in seen, source
    seen.add(source)
    for translation in (tr, az):
        assert translation.strip(), source
        assert sorted(re.findall(r"%\d+", translation)) == sorted(re.findall(r"%\d+", source)), source
assert not link_labels - seen, sorted(link_labels - seen)

# 2. Verify all qsTr()/tr() strings across the app exist in src/i18n/{az,tr,ru,de}.json.
app_files = [
    "MusicPlayer/Constants.qml",
    "MusicPlayerContent/PlayerShell.qml",
    "MusicPlayerContent/AnalysisEffect.qml",
    "MusicPlayerContent/Visualizer.qml",
    "src/Player.cpp",
    "src/Plugins.cpp",
    "src/Catalog.cpp",
    "src/LinkController.cpp",
    "src/LinkExchange.cpp",
    "src/LinkSession.cpp",
]
app_labels = set()
for rel in app_files:
    text = (root / rel).read_text(encoding="utf-8")
    app_labels.update(tr_pattern.findall(text))
assert app_labels, "No translatable strings extracted"

for lang in ("az", "tr", "ru", "de"):
    path = root / f"src/i18n/{lang}.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    missing = sorted(app_labels - set(data.keys()))
    assert not missing, f"{lang}.json missing {len(missing)} keys: {missing[:10]}"
    for key, val in data.items():
        assert isinstance(val, str) and val.strip(), f"{lang}.json empty value for {key!r}"
        assert sorted(re.findall(r"%\d+", val)) == sorted(re.findall(r"%\d+", key)), (
            f"{lang}.json placeholder mismatch for {key!r}: {val!r}"
        )

# Verify CMake embeds all four JSON catalogs.
cmake_text = (root / "src/CMakeLists.txt").read_text(encoding="utf-8")
for lang in ("az", "tr", "ru", "de"):
    assert f"i18n/{lang}.json" in cmake_text, f"src/CMakeLists.txt missing i18n/{lang}.json"

# 3. Verify Android strings.xml translations cover every key in values/strings.xml.
def xml_keys(xml_path):
    tree = ET.parse(xml_path)
    return {el.attrib["name"]: (el.text or "").strip() for el in tree.getroot().findall("string")}

default_android = xml_keys(root / "integrations/android/res/values/strings.xml")
for lang in ("az", "tr", "ru", "de"):
    loc = xml_keys(root / f"integrations/android/res/values-{lang}/strings.xml")
    missing = sorted(set(default_android) - set(loc))
    assert not missing, f"values-{lang}/strings.xml missing {missing}"
    for key, val in loc.items():
        assert val, f"values-{lang}/strings.xml empty {key}"

# 4. Verify all artwork references exist on disk and in src/CMakeLists.txt.
assets_dir = root / "MusicPlayerContent/images/younglion"
cmake_assets = set(re.findall(r"\b([a-z0-9-]+\.png)\b", cmake_text))
referenced = set()
for name in re.findall(r'shell\.(?:accentA|a)rtwork\("([^"]+)"\)', shell):
    referenced.add(f"{name}.png")
for expr in re.findall(r'shell\.(?:accentA|a)rtwork\(([^)]+)\)', shell):
    for name in re.findall(r'"([a-z0-9-]+)"', expr):
        referenced.add(f"{name}.png")
for name in list(referenced):
    if name.endswith("-ink.png"):
        continue
    if f'accentArtwork("{name[:-4]}")' in shell:
        referenced.add(f"{name[:-4]}-ink.png")
missing_disk = sorted(n for n in referenced if not (assets_dir / n).is_file())
missing_cmake = sorted(n for n in referenced if n not in cmake_assets)
assert not missing_disk, f"Missing artwork files: {missing_disk}"
assert not missing_cmake, f"Artwork missing in src/CMakeLists.txt: {missing_cmake}"

# 5. Every ThemeMenuItem directly inside a ThemeMenu must define icon.source.
menu_items_missing_icon = []
lines = shell.splitlines()
depth = 0
in_menu = False
menu_depth = 0
i = 0
while i < len(lines):
    line = lines[i]
    if "ThemeMenu {" in line:
        in_menu = True
        menu_depth = depth
    if in_menu and "ThemeMenuItem {" in line:
        block = [line]
        bdepth = line.count("{") - line.count("}")
        j = i + 1
        while bdepth > 0 and j < len(lines):
            block.append(lines[j])
            bdepth += lines[j].count("{") - lines[j].count("}")
            j += 1
        if "icon.source:" not in "\n".join(block):
            menu_items_missing_icon.append(f"L{i+1}: {line.strip()}")
        i = j
        continue
    depth += line.count("{") - line.count("}")
    if in_menu and depth <= menu_depth:
        in_menu = False
    i += 1
assert not menu_items_missing_icon, f"ThemeMenuItem without icon.source: {menu_items_missing_icon}"
