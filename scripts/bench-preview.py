#!/usr/bin/python
"""Compare release binaries on an isolated 1280x800 Xvfb display (Pillow, psutil, libXtst)."""
import argparse
import ctypes as C
import json
import os
from pathlib import Path
import statistics
import subprocess
import tempfile
import time

from PIL import Image, ImageGrab
import psutil


def binding(lib, name, result, *types):
    fn = getattr(lib, name)
    fn.argtypes = types
    fn.restype = result
    return fn


class Screen:
    def __init__(self):
        x = C.CDLL("libX11.so.6")
        t = C.CDLL("libXtst.so.6")
        ptr, num, delay = C.c_void_p, C.c_int, C.c_ulong
        self.display = binding(x, "XOpenDisplay", ptr, C.c_char_p)(None)
        if not self.display:
            raise RuntimeError("No X11 display")
        self.keysym = binding(x, "XStringToKeysym", delay, C.c_char_p)
        self.keycode = binding(x, "XKeysymToKeycode", num, ptr, delay)
        self.key = binding(t, "XTestFakeKeyEvent", num, ptr, C.c_uint, num, delay)
        self.button = binding(t, "XTestFakeButtonEvent", num, ptr, C.c_uint, num, delay)
        self.motion = binding(t, "XTestFakeMotionEvent", num, ptr, num, num, num, delay)
        self.flush = binding(x, "XFlush", num, ptr)

    def press(self, name, down):
        code = self.keycode(self.display, self.keysym(name.encode()))
        self.key(self.display, code, down, 0)
        self.flush(self.display)

    def click(self, x, y, button=1):
        self.motion(self.display, -1, x, y, 0)
        self.button(self.display, button, 1, 0)
        self.button(self.display, button, 0, 0)
        self.flush(self.display)

    def preview(self):
        # Default 1100x730 window at the origin, no window manager or scaling.
        return ImageGrab.grab(xdisplay=os.environ["DISPLAY"]).crop((580, 85, 1040, 625)).convert("RGB")


def wait_frame(screen, proc, predicate, label):
    deadline = time.monotonic() + 45
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise RuntimeError(f"application exited during {label}, status {proc.returncode}")
        frame = screen.preview()
        if predicate(frame):
            return time.perf_counter()
        time.sleep(0.002)
    raise RuntimeError(f"timed out during {label}")


def tree_memory(pid):
    root = psutil.Process(pid)
    family = [root, *root.children(recursive=True)]
    # smaps_rollup PSS apportions shared mappings between their users.
    pss = 0
    for process in family:
        with open(f"/proc/{process.pid}/smaps_rollup") as stats:
            pss += next(int(line.split()[1]) for line in stats if line.startswith("Pss:"))
    return pss / 1024, len(family)


def sample(screen, binary, fixture, log):
    start = time.perf_counter()
    with open(log, "ab") as errors:
        proc = subprocess.Popen([binary, str(fixture)], stdout=errors, stderr=errors)
    try:
        marker = bytes((239, 13, 173)) * 6
        observed = wait_frame(screen, proc, lambda im: marker in im.tobytes(), "first image")
        time.sleep(1.2)
        pss, processes = tree_memory(proc.pid)
        # Edit the heading in view. Observe pixels in the preview only.
        screen.click(150, 120)
        screen.press("Control_L", 1)
        screen.press("Home", 1)
        screen.press("Home", 0)
        screen.press("Control_L", 0)
        screen.press("End", 1)
        screen.press("End", 0)
        time.sleep(0.25)
        before = screen.preview().tobytes()
        started = time.perf_counter()
        screen.press("w", 1)
        screen.press("w", 0)
        edit = wait_frame(screen, proc, lambda im: im.tobytes() != before, "visible edit") - started
        time.sleep(0.25)
        scroll = []
        for _ in range(8):
            before = screen.preview().tobytes()
            started = time.perf_counter()
            screen.click(890, 420, 5)
            scroll.append(1000*(wait_frame(screen, proc, lambda im: im.tobytes() != before, "wheel") - started))
            time.sleep(0.2)
        return dict(start_ms=round(1000*(observed-start),1), edit_ms=round(1000*edit,1),
                    wheel_ms=round(statistics.median(scroll),1), pss_mib=round(pss,1), processes=processes)
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()
        time.sleep(0.4)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    if args.runs < 1:
        parser.error("--runs must be positive")
    samples = args.output / "samples.jsonl"
    try:
        samples.touch(exist_ok=False)
    except FileExistsError:
        parser.error("choose a new output directory for this comparison")
    screen = Screen()
    source = Path(__file__).resolve().parents[1] / "examples/长文综合测试.md"
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        Image.new("RGB", (36, 18), (239, 13, 173)).save(root / "probe.png")
        marker = "# Marker\n\n![probe](probe.png)\n\n"
        formula = "".join(f"第 {i} 段，积分 $\\int_0^{{{i}}} x^2\\,dx$。\n\n" for i in range(1000))
        for name, content in [("math", "$x^2$\n\n"+formula), ("long", source.read_text())]:
            fixture = root / f"{name}.md"
            fixture.write_text(marker + content)
            binaries = [("web", args.baseline.resolve()), ("native", args.candidate.resolve())]
            for run in range(args.runs):
                for engine, binary in (binaries if run % 2 == 0 else reversed(binaries)):
                    metrics = sample(screen, binary, fixture, args.output / f"{engine}.log")
                    row = dict(fixture=name, run=run+1, engine=engine, **metrics)
                    print(json.dumps(row), flush=True)
                    with samples.open("a") as f:
                        print(json.dumps(row), file=f)


if __name__ == "__main__":
    main()
