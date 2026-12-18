"""Exercise current production Home geometry, catalog coverage and live badges."""
import json
import math
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="stopwatch-home-animation-") as folder:
    output = Path(folder)
    source = (root / "src/ui_drawing.cpp").read_text()
    (output / "drawing_primitives.inc").write_text(source[source.index("void icon("):source.index("void dots(")])
    # Text width is a drawing-recorder approximation. Font bounds have a separate
    # real-font regression; this test asserts layout and visible catalog coverage.
    (output / "scene_widths.inc").write_text("constexpr int sceneWidths[128]={" + ",".join("9" for _ in range(128)) + "};")
    binary = output / "home-render"
    subprocess.run([shutil.which("clang++") or "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=address,undefined", *["-I" + str(p) for p in
                    [root / "tests/render", root / "include", root / "src", output]],
                    str(root / "src/scene_view.cpp"), str(root / "tests/render/scene_render.cpp"),
                    "-o", str(binary)], check=True)
    subprocess.run([str(binary), str(output)], check=True)
    frames = [json.loads(line) for line in (output / "manifest.jsonl").read_text().splitlines()]
    coverage = {layout: set() for layout in range(4)}
    geometry = {}
    catalog = set(max((frame[4] for frame in frames), key=len))
    rendered_text = set()
    for name, layout, age, selected, enabled in frames:
        records = [json.loads(line) for line in (output / (name + ".jsonl")).read_text().splitlines()]
        rendered_text.update(r[1] for r in records if r[0] == "text")
        labels = [r for r in records if r[0] == "text" and r[1] in catalog]
        assert all(r[1] in enabled for r in labels), (name, enabled, labels)
        if enabled:
            assert any(r[1] == selected for r in labels), (name, selected, labels)
            coverage[layout].update(r[1] for r in labels)
        # Large filled circles are app discs; tiny live/status dots and glyphs are
        # excluded. No app discs may overlap or fall outside the circular screen.
        circles = [r[1:4] for r in records if r[0] == "circle" and r[3] >= 30]
        for i, (x, y, radius) in enumerate(circles):
            assert math.hypot(x - 233, y - 233) + radius <= 233, (name, x, y, radius)
            for a, b, other in circles[i + 1:]:
                assert math.hypot(x - a, y - b) > radius + other, (name, circles)
        for r in labels:
            assert 0 < r[2] < 466 and 0 < r[3] < 466 and r[-1] > 0, (name, r)
        if name.startswith("home-custom"):
            assert len(enabled) == 2 and selected != "Key", (name, enabled)
            assert all(r[1] in enabled for r in labels)
        if name.split("-")[1].isdigit() and len(name.split("-")) == 4:
            key = "-".join(name.split("-")[:3])
            centers = [(x, y) for x, y, _ in circles]
            if key in geometry:
                assert geometry[key] == centers, (name, centers, geometry[key])
            geometry[key] = centers
    assert {"01:12", "05:00", "02:00", "Example track", "LIVE"} <= rendered_text
    assert len(frames) == 227, len(frames)
    for layout, names in coverage.items():
        assert len(names) == 16 and "Key" not in names, (layout, names)
    assert any(r[0] == "text" and r[1] == "12:34" for r in
               map(json.loads, (output / "home-status-2.jsonl").read_text().splitlines()))
print("OK: 227 production Home frames, four layouts, 16 modules, sparse/custom catalogs, live badges and status fallback")
