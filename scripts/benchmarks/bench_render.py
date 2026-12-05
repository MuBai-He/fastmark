"""Measure the visible output of Markdown renderers on an isolated, tiled X11 display."""

import json
import os
import shutil
import subprocess
import tempfile
import time
from contextlib import contextmanager
from functools import cache
from pathlib import Path

from bench_desktop import display_image, keys, snapshot, stop_group, wait, write_json
from PIL import Image

SIZES = {"small": 4 * 1024, "medium": 64 * 1024, "large": 512 * 1024, "stress": 2 * 1024**2}
CASES = dict(
    zip(
        SIZES,
        ("小文档 / Small", "中型文档 / Medium", "大文档 / Large", "压力文档 / Stress"),
        strict=True,
    )
)
FIELDS = {
    "window_ms": "首个窗口 ms / Window (ms)",
    "preview_ms": "启动至预览 ms / Preview (ms)",
    "bottom_ms": "跳至文末 ms / Jump (ms)",
    "pss_mib": "首屏 PSS MiB / Initial PSS (MiB)",
    "bottom_pss_mib": "文末 PSS MiB / End PSS (MiB)",
    "rss_mib": "首屏 RSS MiB / Initial RSS (MiB)",
    "preview_cpu_ms": "启动 CPU ms / Startup CPU (ms)",
}
# A two-colour signature repeated on adjacent scanlines is only present in the rendered PNG.
TOP = ((236, 18, 143), (117, 224, 35))
BOTTOM = ((17, 198, 213), (243, 111, 29))
# Offsets into the preview scrollbar thumb in the pinned 1280x800 layout.
# Other viewers accept Ctrl+End in the focused rendered surface.
THUMBS = {
    "fastmark": (10, 91),
    "kate": (57, 132),
    "retext": (15, 120),
    "obsidian": (7, 90),
    "marker": (10, 70),
    "apostrophe": (9, 67),
}


@cache
def fixture(name):
    start = b"# Preview benchmark\n\n![Start](top.png)\n\nFirst page.\n\n"
    end = b"\n## Final section\n\n![End](bottom.png)\n\nEnd of document.\n"
    body = bytearray(start)
    index = 1
    while len(body) < SIZES[name] - len(end):
        block = (
            f"## 第 {index} 节 / Section {index}\n\n"
            "同一段正文包含 **粗体**、*斜体*、`inline code` 与 [示例](#section)。\n\n"
            "> A quotation for comparing layout and line wrapping.\n\n"
            "- First item\n- Second item\n\n"
            "| Signal | Value |\n| --- | ---: |\n| sample | 42 |\n\n"
            "```python\nprint(42)\n```\n\n"
        ).encode()
        body.extend(block)
        index += 1
    return bytes(body) + end


def write_ini(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def write_images(directory):
    for filename, colours in (("top.png", TOP), ("bottom.png", BOTTOM)):
        image = Image.new("RGB", (64, 24), colours[0])
        image.paste(colours[1], (32, 0, 64, 24))
        image.save(directory / filename)


def export_fixtures(directory, cases):
    directory.mkdir()
    write_images(directory)
    for case in cases:
        (directory / f"{case}.md").write_bytes(fixture(case))


def prepare(app, home, vault, command, env):
    write_images(vault)
    if app == "kate":
        command[1:1] = ["-s", "benchmark"]
        write_ini(
            home / ".local/share/kate/sessions/benchmark.katesession",
            """[Kate Plugins]
ktexteditorpreviewplugin=true

[MainWindow0]
Kate-MDI-H-Splitter=0,560,560
Kate-MDI-Sidebar-1-Bar-0-TvList=ktexteditorpreviewplugin
Kate-MDI-Sidebar-1-LastSize=560
Kate-MDI-Sidebar-1-Splitter=610
Kate-MDI-ToolView-ktexteditorpreviewplugin-Visible=true

[Open MainWindows]
Count=1

[Plugin:ktexteditorpreviewplugin:MainWindow:0]
automaticUpdate=true
""",
        )
    elif app == "retext":
        command.insert(1, "--preview")
    elif app == "ghostwriter":
        write_ini(home / ".config/kde.org/ghostwriter.conf", "[Preview]\nhtmlPreviewOpen=true\n")
    elif app == "obsidian":
        write_json(vault / ".obsidian/app.json", {"defaultViewMode": "preview"})
    elif app == "apostrophe":
        env["GSETTINGS_BACKEND"] = "keyfile"
        write_ini(
            home / ".config/glib-2.0/settings/keyfile",
            "[org/gnome/gitlab/somas/Apostrophe]\npreview-active=true\npreview-mode='half-width'\n",
        )
    elif app == "code":
        path = home / "profile/User/settings.json"
        settings = json.loads(path.read_text())
        # A full screen of padding after the last paragraph can scroll the end image out of view.
        settings["editor.scrollBeyondLastLine"] = False
        settings["workbench.editorAssociations"] = {"*.md": "vscode.markdown.preview.editor"}
        write_json(path, settings)


@contextmanager
def tiled_display(root, screen):
    cached = root / "dist/editor-tools/root/usr"
    binary = cached / "bin/i3"
    env = os.environ.copy()
    if binary.is_file():
        env["LD_LIBRARY_PATH"] = str(cached / "lib")
    else:
        binary = shutil.which("i3")
    if not binary:
        raise SystemExit("Install i3 or run scripts/benchmarks/prepare-editor-bench.sh.")
    with tempfile.TemporaryDirectory() as temp:
        cfg = Path(temp) / "config"
        cfg.write_text(
            "# i3 config file (v4)\nfont pango:monospace 8\ndefault_border none\n"
            "default_floating_border none\nfocus_follows_mouse no\nmouse_warping none\n"
        )
        with (Path(temp) / "i3.log").open("w") as log:
            wm = subprocess.Popen(
                [binary, "-c", cfg], env=env, start_new_session=True, stdout=log, stderr=log
            )
            try:
                wait(lambda: screen.root_has_items("_NET_SUPPORTING_WM_CHECK"), wm, 5, "i3 ready")
                yield
            finally:
                stop_group(wm)


def position(frame, colours):
    pixels = frame.tobytes()
    signature = bytes(colours[0]) * 8 + bytes(colours[1]) * 8
    start = pixels.find(signature)
    if start < 0 or start % 3 or not pixels.startswith(signature, start + 3 * frame.width * 3):
        return None
    y, x = divmod(start // 3, frame.width)
    return x, y


def observe(screen, proc, start, app, output, timeout, row):
    def rgb():
        return display_image().convert("RGB")

    def elapsed(since):
        return (time.perf_counter() - since) * 1000

    wait(lambda: screen.root_has_items("_NET_CLIENT_LIST"), proc, timeout, "window")
    row["window_ms"] = elapsed(start)
    wait(lambda: position(rgb(), TOP), proc, timeout, "rendered first page")
    row["preview_ms"] = elapsed(start)
    row["preview_cpu_ms"] = 1000 * sum(snapshot(proc.pid)[0].values())
    time.sleep(2)
    _, row["pss_mib"], row["rss_mib"] = snapshot(proc.pid, memory=True)
    frame = rgb()
    origin = position(frame, TOP)
    if not origin or position(frame, BOTTOM):
        raise RuntimeError("top and bottom are not distinct viewports")
    evidence = row["run"] == 1 and row["fixture"] == "small"
    if evidence:
        frame.save(output / "top.png")
    if app in THUMBS:
        dx, y = THUMBS[app]
        x = frame.width - dx
        screen.move(x, y)
        time.sleep(0.25)
        jump = time.perf_counter()
        screen.drag_down(x, frame.height)
    else:
        x, y = origin
        screen.click(x + 4, y + 34)
        time.sleep(0.25)
        jump = time.perf_counter()
        keys(screen, "Control_L", "End")

    def bottom_visible():
        frame = rgb()
        return frame if position(frame, BOTTOM) and not position(frame, TOP) else None

    final = wait(bottom_visible, proc, timeout, "rendered last page")
    row["bottom_ms"] = elapsed(jump)
    if evidence:
        final.save(output / "bottom.png")
    time.sleep(1)
    _, row["bottom_pss_mib"], _ = snapshot(proc.pid, memory=True)
