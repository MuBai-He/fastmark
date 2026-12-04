"""Shared Linux desktop benchmark primitives."""

import json
import os
import signal
import subprocess
import time

import psutil
from PIL import ImageGrab


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n")


def display_image():
    return ImageGrab.grab(xdisplay=os.environ["DISPLAY"])


def wait(check, proc, seconds, label):
    end = time.monotonic() + seconds
    while True:
        result = check()
        if result:
            return result
        if proc.poll() is not None:
            raise RuntimeError(f"{label}: process exited ({proc.returncode})")
        if time.monotonic() >= end:
            raise RuntimeError(f"{label}: timeout ({seconds:g}s)")
        time.sleep(0.005)


def keys(screen, *names):
    for name in names:
        screen.press(name, 1)
    for name in reversed(names):
        screen.press(name, 0)


def snapshot(pid, memory=False):
    root = psutil.Process(pid)
    cpu, pss, rss = {}, 0, 0
    for p in [root, *root.children(recursive=True)]:
        try:
            t = p.cpu_times()
            cpu[(p.pid, p.create_time())] = t.user + t.system
            if memory:
                with open(f"/proc/{p.pid}/smaps_rollup") as f:
                    values = {
                        parts[0]: int(parts[1])
                        for line in f
                        if (parts := line.split())[0] in ("Rss:", "Pss:")
                    }
                pss += values["Pss:"]
                rss += values["Rss:"]
        except (FileNotFoundError, ProcessLookupError, psutil.NoSuchProcess):
            continue
    return cpu, pss / 1024, rss / 1024


def isolated_env(home):
    env = os.environ.copy()
    for name in (
        "WAYLAND_DISPLAY",
        "SESSION_MANAGER",
        "DBUS_SESSION_BUS_ADDRESS",
        "XDG_CURRENT_DESKTOP",
        "DESKTOP_STARTUP_ID",
        "GTK_MODULES",
    ):
        env.pop(name, None)
    env.update(
        HOME=str(home),
        QT_QPA_PLATFORM="xcb",
        GDK_BACKEND="x11",
        ELECTRON_OZONE_PLATFORM_HINT="x11",
        XDG_SESSION_TYPE="x11",
        QT_SCALE_FACTOR="1",
        GDK_SCALE="1",
        LIBGL_ALWAYS_SOFTWARE="1",
        GSETTINGS_BACKEND="memory",
        GTK_USE_PORTAL="0",
        QT_IM_MODULE="simple",
        GTK_IM_MODULE="simple",
        XMODIFIERS="@im=none",
        LC_ALL="C.UTF-8",
    )
    for name, directory in (
        ("CONFIG_HOME", ".config"),
        ("DATA_HOME", ".local/share"),
        ("CACHE_HOME", ".cache"),
        ("STATE_HOME", ".local/state"),
        ("RUNTIME_DIR", "runtime"),
    ):
        d = home / directory
        d.mkdir(parents=True, mode=0o700, exist_ok=True)
        env["XDG_" + name] = str(d)
    return env


def stop_group(proc):
    try:
        os.killpg(proc.pid, signal.SIGTERM)
        proc.wait(timeout=2)
    except (ProcessLookupError, subprocess.TimeoutExpired):
        pass
    try:
        os.killpg(proc.pid, signal.SIGKILL)
    except ProcessLookupError:
        pass
    proc.wait()
