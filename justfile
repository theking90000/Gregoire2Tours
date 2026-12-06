# Grégoire2Tours — everyday commands. `just --list` is the reference.

set shell := ["bash", "-euo", "pipefail", "-c"]

# The web presets find Emscripten's CMake toolchain through this variable
# (works with emsdk and with Homebrew's emscripten).
export EMSCRIPTEN_ROOT := env("EMSCRIPTEN_ROOT", `em-config EMSCRIPTEN_ROOT 2>/dev/null || true`)

# Show the available commands
default:
    @just --list

# Build native-debug (ASan + UBSan) and run the game in a window
dev: (run "native-debug")

# Build and run a native preset (native-debug or native-release)
run preset="native-debug": (compile preset)
    ./build/{{preset}}/app/g2t

# Configure (first time only) and build a CMake preset
compile preset:
    [ -f build/{{preset}}/build.ninja ] || cmake --preset {{preset}}
    cmake --build --preset {{preset}}

# Web dev loop: rebuild web-webgpu on change + Vite dev server (reachable from the LAN)
web: web-deps (compile "web-webgpu")
    #!/usr/bin/env bash
    set -euo pipefail
    trap 'kill 0' EXIT
    watchexec --postpone --watch engine --watch game --watch app --watch shaders --watch cmake \
        --exts cpp,hpp,glsl,cmake,txt -- cmake --build --preset web-webgpu &
    (cd web && bun run dev)

# Release web build (WebGPU + WebGL2) → dist/, served under /greg/
build: web-deps (compile "web-webgpu") (compile "web-webgl2")
    cd web && bun run build

# Run the doctest suites and the asset tools' tests
test: (compile "native-debug") test-assets
    ctest --preset native-debug

# Run the asset tools' tests (modeling library, model list, guards)
test-assets: asset-deps
    cd tools/assets && bun test

# Format all C++ sources
fmt:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' | xargs clang-format -i

# Check formatting without touching files (what CI would run)
fmt-check:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' | xargs clang-format --dry-run --Werror

# Run clang-tidy on our sources (uses the native-debug compile database)
lint: (compile "native-debug")
    git ls-files --cached --others --exclude-standard 'engine/*.cpp' 'game/*.cpp' 'app/*.cpp' 'tests/*.cpp' \
        | xargs clang-tidy -p build/native-debug --quiet

# Regenerate the 3D models, the silhouettes and catalog.json in assets/ (needs ImageMagick)
assets: asset-deps
    bun tools/assets/optimize-models.mjs

# Model gallery in the browser (desktop and phone on the LAN); regenerates the models on change
gallery: asset-deps gallery-deps
    cd tools/gallery && bun run dev

# Generate a plane with another livery, e.g. just plane --text "Nordwind" --color "#7B2CBF"
plane *args: asset-deps
    bun tools/assets/generate-plane.mjs {{args}}

# Delete every build directory
clean:
    rm -rf build dist web/src/generated

[private]
web-deps:
    [ -d web/node_modules ] || (cd web && bun install)

[private]
gallery-deps:
    [ -d tools/gallery/node_modules ] || (cd tools/gallery && bun install)

[private]
asset-deps:
    [ -d tools/assets/node_modules ] || (cd tools/assets && bun install)
