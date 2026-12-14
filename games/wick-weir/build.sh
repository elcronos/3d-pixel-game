#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")"
if test -d /Library/Developer/CommandLineTools; then
  export DEVELOPER_DIR="${DEVELOPER_DIR:-/Library/Developer/CommandLineTools}"
fi
case "$1" in
  native)
    cmake -S . -B build/native -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_BUILD_TYPE=Release
    cmake --build build/native -j 6
    app="build/native/Wick and Weir.app"
    mkdir -p "$app/Contents/Resources" dist
    ditto assets "$app/Contents/Resources/assets"
    if test -e assets/icon.icns; then cp assets/icon.icns "$app/Contents/Resources/icon.icns"; fi
    codesign --force --sign - "$app"
    codesign --verify --deep --strict "$app"
    ditto -c -k --keepParent "$app" dist/Wick-and-Weir-arm64.zip
    ;;
  web)
    if test -f build/emsdk-4.0.23/emsdk_env.sh; then source build/emsdk-4.0.23/emsdk_env.sh; fi
    emcc --version | grep '4.0.23'
    emcmake cmake -S . -B build/web -DCMAKE_BUILD_TYPE=Release
    cmake --build build/web -j 6
    mkdir -p dist/web
    cp build/web/wick.{js,wasm,data} web/index.html shared/touch.js dist/web/
    if test -e assets/icon.png; then cp assets/icon.png dist/web/; fi
    ;;
  preview)
    python3 -m http.server "${PORT:-8765}" --directory dist/web --bind "${HOST:-127.0.0.1}"
    ;;
  *) echo "Use bash build.sh {native|web|preview}"; exit 1 ;;
esac
