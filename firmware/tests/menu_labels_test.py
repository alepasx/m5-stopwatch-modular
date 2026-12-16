"""Check the actual Inter font bounds for all 17 modules across the launcher layouts."""
from pathlib import Path
import json
import re
from PIL import ImageFont

root = Path(__file__).resolve().parents[1]
catalog = (root / "include/module_catalog.h").read_text()
names = re.findall(r'X\("[^"]+",\s*"([^"]+)",', catalog)
assert len(names) == 17, names
en = json.loads((root / "locales/en.json").read_text())

scene = (root / "src/scene_view.cpp").read_text()
grid_max_w = int(re.search(r"maxW\s*=\s*items\s*<=\s*2\s*\?\s*132\s*:\s*(\d+)", scene)[1])
radial_max_w = int(re.search(r"drawRadialHome.*?ui::Font::Body.*?(\d+)\)", scene, re.S)[1])

def load_inter(size):
    font = ImageFont.truetype(str(root / "assets/fonts/InterVariable.ttf"), size)
    font.set_variation_by_axes([400 if a["name"] == b"Weight" else min(32, a["maximum"]) for a in font.get_variation_axes()])
    return font

inter18 = load_inter(18)
inter22 = load_inter(22)

for name in names + [en.get(n, n) for n in names]:
    w18 = sum(round(inter18.getlength(c)) for c in name)
    w22 = sum(round(inter22.getlength(c)) for c in name)
    assert w18 <= grid_max_w, (name, w18, grid_max_w)
    assert w22 <= radial_max_w, (name, w22, radial_max_w)
print(f"OK: tutti i {len(names)} nomi (IT/EN) leggibili e contenuti nei limiti Grid ({grid_max_w}px) e Radial ({radial_max_w}px)")
