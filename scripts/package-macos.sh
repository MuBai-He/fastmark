#!/bin/bash
set -euo pipefail

output=$1
qt_prefix=$2
qt_svg_prefix=$3
binary=$output/cargo/release/fastmark
version=$("$binary" --version)
version=${version#fastmark }
version=${version%%[-+]*}

stage=$(mktemp -d "$output/.bundle.XXXXXX")
trap 'rm -rf "$stage"' EXIT
app=$stage/Fastmark.app
contents=$app/Contents
mkdir -p "$contents/MacOS" "$contents/Resources" "$stage/Fastmark.iconset"
install -m 755 "$binary" "$contents/MacOS/fastmark"
sed "s/@VERSION@/$version/g" packaging/macos/Info.plist.in > "$contents/Info.plist"

for size in 16 32 128 256 512; do
    sips -s format png -z "$size" "$size" assets/fastmark.svg \
        --out "$stage/Fastmark.iconset/icon_${size}x${size}.png" >/dev/null
    sips -s format png -z "$((size * 2))" "$((size * 2))" assets/fastmark.svg \
        --out "$stage/Fastmark.iconset/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$stage/Fastmark.iconset" -o "$contents/Resources/Fastmark.icns"
install -m 644 LICENSE "$contents/Resources/LICENSE"
install -m 644 assets/math/OFL.txt "$contents/Resources/math-fonts-OFL.txt"

"$qt_prefix/bin/macdeployqt" "$app" -no-strip \
    "-libpath=$qt_svg_prefix/lib" "-libpath=$output/deps/install/lib"
test -f "$contents/PlugIns/platforms/libqcocoa.dylib"
test -f "$contents/PlugIns/imageformats/libqsvg.dylib"
codesign --verify --deep --strict "$app"
"$contents/MacOS/fastmark" --version

rm -rf "$output/Fastmark.app"
mv "$app" "$output/"
