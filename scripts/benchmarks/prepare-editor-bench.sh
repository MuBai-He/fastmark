#!/usr/bin/env bash
# Recreate the unpacked editors used by the Arch x86_64 baseline.
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd)
manifest="$root/docs/benchmarks/editors-linux/archives.sha256"
mkdir -p "$root/dist/editor-tools/root"
cd "$root/dist/editor-tools"
while read -r digest archive; do
    case "$archive" in
        marktext.tar.gz) url=https://github.com/marktext/marktext/releases/download/v0.24.0/marktext-linux-0.24.0.tar.gz ;;
        typora.tar.gz)   url=https://downloads.typora.io/linux/Typora-linux-x64-1.14.9.tar.gz ;;
        vscode.tar.gz)   url=https://update.code.visualstudio.com/1.149.0/linux-x64/stable ;;
        *.pkg.tar.zst)
            package=${archive%-*-*-*.pkg.tar.zst}
            url="https://archive.archlinux.org/packages/${package:0:1}/$package/$archive"
            ;;
        *) exit 1 ;;
    esac
    if [[ ! -f "$archive" ]]; then
        curl --fail --location --retry 2 "$url" --output "$archive.part"
        printf '%s  %s\n' "$digest" "$archive.part" | sha256sum -c -
        mv "$archive.part" "$archive"
    fi
    printf '%s  %s\n' "$digest" "$archive" | sha256sum -c -
    case "$archive" in
        *.pkg.tar.zst) bsdtar -xf "$archive" -C root usr ;;
        *.tar.gz) bsdtar -xf "$archive" ;;
    esac
done < "$manifest"
glib-compile-schemas root/usr/share/glib-2.0/schemas
