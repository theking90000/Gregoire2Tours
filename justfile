# Grégoire2Tours — everyday commands. `just --list` is the reference.

set shell := ["bash", "-euo", "pipefail", "-c"]

# The web presets find Emscripten's CMake toolchain through this variable
# (works with emsdk and with Homebrew's emscripten).
export EMSCRIPTEN_ROOT := env("EMSCRIPTEN_ROOT", `em-config EMSCRIPTEN_ROOT 2>/dev/null || true`)

# URL path the web build is served under (the game reads its assets under
# <base>assets/). Change it per command: `just build /jeu/`, `just web /jeu/`,
# or for every command with the G2T_WEB_BASE environment variable.
web_base := env("G2T_WEB_BASE", "/greg/")

# Parallel jobs for ctest and clang-tidy: the machine's cores (macOS, then Linux).
jobs := `sysctl -n hw.ncpu 2>/dev/null || nproc`

# Show the available commands
default:
    @just --list

# Build native-debug (ASan + UBSan) and run the game in a window (options: just dev --start-km=100)
dev *options: (run "native-debug" options)

# Build and run a native preset (native-debug or native-release), with the game's options
run preset="native-debug" *options: (compile preset)
    ./build/{{preset}}/app/g2t {{options}}

# Configure (first time, or when the web base changes) and build a CMake preset
compile preset base=web_base: (check-base base)
    #!/usr/bin/env bash
    set -euo pipefail
    dir=build/{{preset}}
    if [[ "{{preset}}" == web* ]]; then
        if [ ! -f "$dir/build.ninja" ] || ! grep -qxF "G2T_WEB_BASE:STRING={{base}}" "$dir/CMakeCache.txt"; then
            cmake --preset {{preset}} -DG2T_WEB_BASE={{base}}
        fi
    else
        [ -f "$dir/build.ninja" ] || cmake --preset {{preset}}
    fi
    cmake --build --preset {{preset}}

# Web dev loop: rebuild web-webgpu on change + Vite dev server (reachable from the LAN)
web base=web_base: web-deps (compile "web-webgpu" base)
    #!/usr/bin/env bash
    set -euo pipefail
    trap 'kill 0' EXIT
    watchexec --postpone --watch engine --watch game --watch app --watch shaders --watch cmake \
        --exts cpp,hpp,glsl,cmake,txt -- cmake --build --preset web-webgpu &
    (cd web && G2T_WEB_BASE={{base}} bun run dev)

# Release web build (WebGPU + WebGL2) → dist/, served under the base (default /greg/)
build base=web_base: web-deps (compile "web-webgpu" base) (compile "web-webgl2" base)
    cd web && G2T_WEB_BASE={{base}} bun run build

# Run the doctest suites, the asset tools' tests, then the world's validator (every segment, 100 seeds)
test: (compile "native-debug") test-assets
    ctest --preset native-debug -j {{jobs}}
    just world-check --seeds 100 --report build/world/test-report.json

# Launch the game a few seconds in native-debug (sokol's validation on) for every
# ambiance and shadow quality, through a capture: fails on any sokol error
# (C16: a render error the release build lets through). 2-3 min, Metal only.
smoke: (compile "native-debug")
    #!/usr/bin/env bash
    set -euo pipefail
    out=build/smoke
    mkdir -p "$out"
    failed=0
    for path in assets/world/ambiances/*.json; do
        ambiance=$(basename "$path" .json)
        for shadows in 4096 2048 1024 512 blob off; do
            log="$out/$ambiance-$shadows.log"
            if ./build/native-debug/app/g2t --ambiance="$ambiance" --shadows="$shadows" --seed=0x29 \
                    --invincible --after=3 --screenshot="$out/$ambiance-$shadows.png" > "$log" 2>&1 \
                    && ! grep -q '\[sg\]' "$log" && [ -f "$out/$ambiance-$shadows.png" ]; then
                echo "ok    $ambiance --shadows=$shadows"
            else
                echo "FAIL  $ambiance --shadows=$shadows (see $log)"
                failed=1
            fi
        done
    done
    exit $failed

# The world's validator over every segment (150 and 275 m/s) and thousands of seeds
# (3 min of play each, ~1 min): writes build/world/segments-report.json (options: --seeds 500)
world-check *options: (compile "native-release")
    ./build/native-release/tools/world-check/world-check {{options}}

# Run the asset tools' tests (modeling library, model list, guards, segments' grids)
test-assets: asset-deps
    cd tools/assets && bun test
    cd tools/world && bun test

# Build assets/world/segments.json from the lots (tools/world/segments/), then check and measure them
segments *options:
    bun tools/world/build-segments.mjs
    just world-check {{options}}

# Format all C++ sources
fmt:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' '*.mm' | xargs clang-format -i

# Check formatting without touching files (what CI would run)
fmt-check:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' '*.mm' | xargs clang-format --dry-run --Werror

# Run clang-tidy on our sources (uses the native-debug compile database)
lint: (compile "native-debug")
    git ls-files --cached --others --exclude-standard 'engine/*.cpp' 'engine/*.mm' 'game/*.cpp' 'app/*.cpp' 'tests/*.cpp' 'tools/*.cpp' \
        | xargs clang-tidy -p build/native-debug --quiet

# Regenerate the 3D models, the silhouettes and catalog.json in assets/
assets: asset-deps
    bun tools/assets/optimize-models.mjs

# Model gallery and board of segments in the browser (desktop and phone on the LAN); regenerates on change
gallery: asset-deps gallery-deps
    [ -f build/world/segments-report.json ] || just segments --seeds 200
    cd tools/gallery && bun run dev

# Generate a plane with another livery, e.g. just plane --text "Nordwind" --color "#7B2CBF"
plane *args: asset-deps
    bun tools/assets/generate-plane.mjs {{args}}

# Delete every build directory
clean:
    rm -rf build dist web/src/generated

[private]
check-base base:
    [[ "{{base}}" == /* && "{{base}}" == */ ]] || { echo "web base must start and end with /, e.g. /greg/ (got: {{base}})" >&2; exit 1; }

[private]
web-deps:
    [ -d web/node_modules ] || (cd web && bun install)

[private]
gallery-deps:
    [ -d tools/gallery/node_modules ] || (cd tools/gallery && bun install)

[private]
asset-deps:
    [ -d tools/assets/node_modules ] || (cd tools/assets && bun install)
