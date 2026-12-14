#!/bin/bash
# Called by arcade after generating build/<slug>/<target>/autogen.hpp.
set -euo pipefail
cd "$(dirname "$0")/.."

if [[ $# != 2 || ! "$1" =~ ^[a-z0-9][a-z0-9-]*$ || ! "$2" =~ ^(mac|web)$ ]]; then
    echo 'Usage: bash tools/compile.sh <slug> mac|web' >&2
    exit 2
fi
slug=$1
target=$2
src="games/$slug"
build="build/$slug/$target"
out="dist/$slug"
if [[ ! -d "$src" ]]; then
    echo "Unknown game $slug" >&2
    exit 2
fi

# Both host builds and emcmake need a working make on macOS.
if [[ -d /Library/Developer/CommandLineTools ]]; then
    export DEVELOPER_DIR="${DEVELOPER_DIR:-/Library/Developer/CommandLineTools}"
fi

# CMake 4 removed the old policy defaults used by bundled GLFW.
export CMAKE_POLICY_VERSION_MINIMUM="${CMAKE_POLICY_VERSION_MINIMUM:-3.5}"
if [[ "$target" == mac ]]; then
    if [[ $(uname -s) != Darwin ]]; then
        echo 'Apple Silicon packaging needs a macOS runner.' >&2
        exit 1
    fi
else
    if [[ -f build/emsdk/emsdk_env.sh ]]; then
        export EMSDK_QUIET="${EMSDK_QUIET:-1}"
        source "$PWD/build/emsdk/emsdk_env.sh"
    fi
    if ! emcc --version | grep -Eq '(^| )4\.0\.23( |$)'; then
        echo 'Activate Emscripten 4.0.23 or install it in build/emsdk.' >&2
        exit 1
    fi
fi

if [[ "$slug" == wick-weir ]]; then
    # The full 3D game has a separate entry point and packed resources.
    if [[ "$target" == mac ]]; then
        bash "$src/build.sh" native
        bundle="$src/build/native/Wick and Weir.app"
    else
        bash "$src/build.sh" web
    fi
else
    config=(-S . -B "$build" "-DISO_GAME=$slug" -DCMAKE_BUILD_TYPE=Release)
    if [[ "$target" == mac ]]; then
        cmake "${config[@]}" -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
        bundle="$build/game.app"
    else
        emcmake cmake "${config[@]}"
    fi
    cmake --build "$build" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
fi

mkdir -p "$out"
if [[ "$target" == mac ]]; then
    app="$out/$slug.app"
    ditto "$bundle" "$app"
    if [[ "$slug" != wick-weir ]]; then
        python3 - "$src/meta.json" "$app/Contents/Info.plist" <<'PY'
import json, pathlib, plistlib, sys
meta, plist = map(pathlib.Path, sys.argv[1:])
title = json.loads(meta.read_text(encoding="utf-8"))["title"]
info = plistlib.loads(plist.read_bytes())
info.update(CFBundleName=title, CFBundleDisplayName=title, NSHighResolutionCapable=True)
plist.write_bytes(plistlib.dumps(info))
PY
        mkdir -p "$app/Contents/Resources"
        cp games/wick-weir/assets/fonts/BreeSerif-LICENSE.txt "$app/Contents/Resources/"
        codesign --force --sign - "$app"
    fi
    codesign --verify --deep --strict "$app"
    ditto -c -k --keepParent "$app" "$out/mac.zip"
else
    # Write only this game's shipping files to the archive. index.html is at its root.
    python3 - "$slug" "$src" "$build" "$out" <<'PY'
import html, json, pathlib, shutil, sys, zipfile
slug = sys.argv[1]
src, build, out = map(pathlib.Path, sys.argv[2:])
web = out / "web"
web.mkdir(exist_ok=True)
if slug == "wick-weir":
    names = ["index.html", "touch.js", "wick.js", "wick.wasm", "wick.data", "icon.png"]
    for name in names:
        shutil.copyfile(src / "dist/web" / name, web / name)
else:
    title = json.loads((src / "meta.json").read_text(encoding="utf-8"))["title"]
    shell = pathlib.Path("lib/web.html").read_text(encoding="utf-8")
    (web / "index.html").write_text(shell.replace("GAME_TITLE", html.escape(title)), encoding="utf-8")
    for name in ["game.js", "game.wasm"]:
        shutil.copyfile(build / name, web / name)
    shutil.copyfile("lib/touch.js", web / "touch.js")
    shutil.copyfile("games/wick-weir/assets/fonts/BreeSerif-LICENSE.txt", web / "BreeSerif-LICENSE.txt")
    names = ["index.html", "touch.js", "game.js", "game.wasm", "BreeSerif-LICENSE.txt"]
with zipfile.ZipFile(out / "web.zip", "w", compression=zipfile.ZIP_DEFLATED) as archive:
    for name in names:
        archive.write(web / name, name)
PY
fi
echo "Packaged $out/$target.zip"
