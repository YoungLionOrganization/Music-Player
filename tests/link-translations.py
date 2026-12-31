"""Check every Local Link UI label and preserve Qt substitutions."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
shell = (root / "MusicPlayerContent/PlayerShell.qml").read_text(encoding="utf-8")
sources = [shell[shell.index("id: linkPanel"):shell.index("visible: settingsPanel.category === 0")]]
sources.extend(path.read_text(encoding="utf-8") for path in (root / "src").glob("Link*.cpp"))
labels = {"Select for Local Link…", "Share via Local Link…"}
for source in sources:
    labels.update(re.findall(r'(?:qsTr|tr)\("([^"]+)"\)', source))
catalog = (root / "src/LinkTranslations.tsv").read_text(encoding="utf-8")
seen = set()
for row in catalog.splitlines():
    source, tr, az = row.split("\t")
    assert source not in seen, source
    seen.add(source)
    for translation in (tr, az):
        assert translation.strip(), source
        assert sorted(re.findall(r"%\d+", translation)) == sorted(re.findall(r"%\d+", source)), source
assert not labels - seen, sorted(labels - seen)

assets_dir = root / "MusicPlayerContent/images/younglion"
cmake_text = (root / "src/CMakeLists.txt").read_text(encoding="utf-8")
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

# Every ThemeMenuItem directly inside a ThemeMenu must define icon.source.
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

