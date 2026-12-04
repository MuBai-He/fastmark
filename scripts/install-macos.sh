#!/bin/bash
set -euo pipefail

bundle=$1
app_dir=$2
app=$app_dir/Fastmark.app
mkdir -p "$app_dir"
stage=$(mktemp -d "$app_dir/.fastmark.XXXXXX")
trap 'rm -rf "$stage/Fastmark.app"; rmdir "$stage" 2>/dev/null || true' EXIT
ditto "$bundle" "$stage/Fastmark.app"

if [[ -e "$app" || -L "$app" ]]; then
    mv "$app" "$stage/previous.app"
fi
if ! mv "$stage/Fastmark.app" "$app"; then
    if [[ -e "$stage/previous.app" || -L "$stage/previous.app" ]]; then
        mv "$stage/previous.app" "$app"
    fi
    exit 1
fi
rm -rf "$stage/previous.app"
printf 'Installed %s\n' "$app"
