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
