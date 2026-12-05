#!/bin/bash
set -euo pipefail

work=$1
prefix=$work/install
qt_prefix=$2
qt_svg_prefix=$3
kf_version=6.32.0
jkqt_version=5.0.0-beta2
mkdir -p "$work"

build_dependency() {
    local name=$1 version=$2 url=$3
    shift 3
    local source="$work/source/$name-$version" build="$work/build/$name-$version"
    if [[ ! -f "$source/CMakeLists.txt" ]]; then
        local archive="$work/$name-$version.tar.gz"
        curl --fail --silent --show-error --location --retry 3 --output "$archive" "$url"
        mkdir -p "$source"
        tar -xzf "$archive" --strip-components=1 -C "$source"
    fi
    cmake -S "$source" -B "$build" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" \
        -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_TESTING=OFF -DKF_SKIP_PO_PROCESSING=ON \
        -DCMAKE_PREFIX_PATH="$prefix;$qt_prefix;$qt_svg_prefix;$(brew --prefix)" "$@"
    cmake --build "$build" --parallel "${JOBS:-6}"
    # Recopy libraries before CMake rewrites their install RPATHs on retries.
    CMAKE_INSTALL_ALWAYS=1 cmake --install "$build"
}

build_framework() {
    local name=$1
    shift
    build_dependency "$name" "$kf_version" "https://github.com/KDE/$name/archive/refs/tags/v$kf_version.tar.gz" \
        -DBUILD_DESIGNERPLUGIN=OFF "$@"
}

build_framework kcoreaddons -DKCOREADDONS_USE_QML=OFF
build_framework kitemviews
build_framework kconfig -DKCONFIG_USE_QML=OFF
build_framework kguiaddons -DBUILD_GEO_SCHEME_HANDLER=OFF
build_framework ki18n -DBUILD_WITH_QML=OFF
build_framework kwidgetsaddons
build_framework kcodecs
build_framework karchive
build_framework kcolorscheme
build_framework kconfigwidgets
build_framework kiconthemes -DKICONTHEMES_USE_QTQUICK=OFF -DUSE_BreezeIcons=OFF
build_framework kxmlgui
build_framework syntax-highlighting

build_dependency jkqtplotter "$jkqt_version" \
    "https://github.com/jkriege2/JKQtPlotter/archive/refs/tags/v$jkqt_version.tar.gz" \
    -DQT_VERSION_MAJOR=6 -DQt6Svg_DIR="$qt_svg_prefix/lib/cmake/Qt6Svg" \
    -DJKQtPlotter_BUILD_LIB_JKQTPLOTTER=OFF \
    -DJKQtPlotter_BUILD_LIB_JKQTFASTPLOTTER=OFF -DJKQtPlotter_BUILD_LIB_JKQTMATH=OFF \
    -DJKQtPlotter_BUILD_EXAMPLES=OFF -DJKQtPlotter_BUILD_TOOLS=OFF \
    -DJKQtPlotter_BUILD_TESTS=OFF
