#!/usr/bin/env python3
"""Keep the copyright notices shipped by Cargo dependencies in binary packages."""
import json
from pathlib import Path
import shutil
import subprocess
import sys

metadata = json.loads(subprocess.check_output([
    "cargo", "metadata", "--format-version", "1", "--frozen",
]))
destination = Path(sys.argv[1])
destination.mkdir(parents=True, exist_ok=True)
index = []
for package in sorted(metadata["packages"], key=lambda item: item["name"]):
    if package["source"] is None:
        continue
    root = Path(package["manifest_path"]).parent
    name = f'{package["name"]}-{package["version"]}'
    files = [p for p in root.iterdir() if p.is_file()
             and p.name.upper().startswith(("LICENSE", "COPYING", "NOTICE"))]
    if package.get("license_file"):
        files.append(root / package["license_file"])
    if not files:
        raise RuntimeError(f"No license text found for {name}")
    target = destination / name
    target.mkdir(exist_ok=True)
    for path in set(files):
        shutil.copyfile(path, target / path.name)
    index.append(f'{name}: {package.get("license") or "see included license"}')
(destination / "INDEX.txt").write_text("\n".join(index) + "\n")
