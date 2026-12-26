# Grégoire2Tours — everyday commands. `just --list` is the reference.

set shell := ["bash", "-euo", "pipefail", "-c"]

# The web presets find Emscripten's CMake toolchain through this variable
# (works with emsdk and with Homebrew's emscripten).
export EMSCRIPTEN_ROOT := env("EMSCRIPTEN_ROOT", `em-config EMSCRIPTEN_ROOT 2>/dev/null || true`)

# URL path the web build is served under (the game reads its assets under
# <base>assets/). Change it per command: `just build /jeu/`, `just web /jeu/`,
# or for every command with the G2T_WEB_BASE environment variable.
web_base := env("G2T_WEB_BASE", "/greg/")
# Optional API origin for web builds. An explicit empty argument selects offline play.
online_url := env("G2T_ONLINE_URL", "")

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

# Configure (first time, or when either web URL changes) and build a CMake preset
compile preset base=web_base backend=online_url: (check-base base)
    #!/usr/bin/env bash
    set -euo pipefail
    dir=build/{{preset}}
    if [[ "{{preset}}" == web* ]]; then
        base={{quote(base)}}
        backend={{quote(backend)}}
        if [ ! -f "$dir/build.ninja" ] ||
           ! grep -qxF "G2T_WEB_BASE:STRING=$base" "$dir/CMakeCache.txt" ||
           ! grep -qxF "G2T_ONLINE_URL:STRING=$backend" "$dir/CMakeCache.txt"; then
            cmake --preset {{preset}} "-DG2T_WEB_BASE:STRING=$base" "-DG2T_ONLINE_URL:STRING=$backend"
        fi
    else
        [ -f "$dir/build.ninja" ] || cmake --preset {{preset}}
    fi
    cmake --build --preset {{preset}}

# Web dev loop: rebuild both web builds on change + Vite dev server (reachable from the LAN).
# A phone on the LAN gets http://, so no WebGPU: it loads the WebGL2 build (C20 T1).
# WebGPU is rebuilt first (the computer's page reloads sooner), then WebGL2.
[doc("Web dev loop: rebuild web-webgpu and web-webgl2 on change + Vite dev server, reachable from a phone on the LAN")]
web base=web_base backend=online_url: (web-serve base "0" backend)

# The same over HTTPS, with a self-signed certificate (accept the warning once on the
# phone): a secure context, so a phone gets WebGPU when it has it (C20 T1)
[doc("just web over HTTPS (self-signed certificate): WebGPU on a phone of the LAN")]
web-https base=web_base backend=online_url: (web-serve base "1" backend)

[private]
web-serve base https backend: web-deps (compile "web-webgpu" base backend) (compile "web-webgl2" base backend)
    #!/usr/bin/env bash
    set -euo pipefail
    trap 'kill 0' EXIT
    watchexec --postpone --watch engine --watch game --watch app --watch shaders --watch cmake \
        --exts cpp,hpp,glsl,cmake,txt,js -- \
        'cmake --build --preset web-webgpu && cmake --build --preset web-webgl2' &
    (cd web && G2T_WEB_BASE={{quote(base)}} G2T_WEB_HTTPS={{https}} bun run dev)

# Release web build (WebGPU + WebGL2) → dist/, served under the base (default /greg/).
# The build is named by git describe (0.24.0, or 0.24.0-3-g1a2b3c4 past the tag): the
# game's data go under <base>v/<build>/, the Wasm builds taking that folder as their
# base (C34, decision 6), and dist/ gets version.json and the service worker (decision 7).
[doc("WebGPU + WebGL2 → dist/. Defaults: G2T_WEB_BASE (/greg/) and G2T_ONLINE_URL (offline)")]
build base=web_base backend=online_url: web-deps (check-base base)
    #!/usr/bin/env bash
    set -euo pipefail
    build=$(git describe --tags --always --match "v[0-9]*" 2>/dev/null || echo dev)
    build=${build#v}
    base={{quote(base)}}
    backend={{quote(backend)}}
    # A different API on the same commit also needs a fresh service-worker cache.
    if [[ -n "$backend" ]]; then
        api_hash={{sha256(backend)}}
        build="$build-api-${api_hash:0:12}"
    fi
    {{just_executable()}} compile web-webgpu "${base}v/$build/" "$backend"
    {{just_executable()}} compile web-webgl2 "${base}v/$build/" "$backend"
    cd web && G2T_WEB_BASE="$base" G2T_WEB_BUILD="$build" bun run build

# Quick check, before each commit (< 15 s after a small change; C23): formatting, the
# doctest suites over every core, the asset tools' tests, every segment alone and 20 seeds
# (the pairs and more seeds: just world-check, run by just check).
[doc("Quick check before each commit: fmt-check, tests over every core, segments + 20 seeds (< 15 s)")]
test: fmt-check (compile "native-debug") (compile "native-release") test-assets
    ctest --preset native-debug -j {{jobs}}
    ./build/native-release/tools/world-check/world-check --seeds 20 --pairs 0 --report build/world/test-report.json

# The sound's threads (C20 T6) under ThreadSanitizer: the lock-free queue and the mixer
# fed from another thread. Its own build (build/native-tsan); a minute the first time.
[doc("The sound's thread tests under ThreadSanitizer (C20 T6)")]
test-threads: (compile "native-tsan")
    TSAN_OPTIONS="halt_on_error=1" ./build/native-tsan/tests/g2t_tests -tc='spsc queue*,live mixer*'

# End of task: everything, the full lint included; a task is never ticked without it (C23).
# Always: just test, world-check (every pair, 100 seeds), full lint, web-webgpu build.
# Kinds add what the work touched: world (full world-check: every pair, 2000 seeds),
# render (just smoke + web-webgl2), web (just build: both web builds + Vite), all.
[doc("End of task, before ticking it: everything, full lint included (kinds: world render web all)")]
check *kinds:
    #!/usr/bin/env bash
    set -euo pipefail
    world=0; render=0; web=0
    for kind in {{kinds}}; do
        case "$kind" in
            world) world=1 ;;
            render) render=1 ;;
            web) web=1 ;;
            all) world=1; render=1; web=1 ;;
            *) echo "unknown kind: $kind (world, render, web, all)" >&2; exit 1 ;;
        esac
    done
    step() { echo; echo "== check: $*"; }
    step "just test"; just test
    if [ $world = 1 ]; then
        step "full world-check (every pair, 2000 seeds)"; just world-check
    else
        step "world-check: every pair, 100 seeds"; just world-check --seeds 100 --report build/world/test-report.json
    fi
    step "full lint"; just lint
    if [ $render = 1 ]; then
        step "smoke"; just smoke
    fi
    if [ $web = 1 ]; then
        step "web release build"; just build
    else
        step "web-webgpu"; just compile web-webgpu
        if [ $render = 1 ]; then
            step "web-webgl2"; just compile web-webgl2
        fi
    fi
    echo; echo "check: all passed ({{ if kinds == "" { "base" } else { kinds } }})"

# Launch the game a few seconds in native-debug (sokol's validation on) for every
# ambiance and shadow quality, through a capture: fails on any sokol error
# (C16: a render error the release build lets through). ~2 min, Metal only.
# On gate-carrier in a loop: its coins (C11) are in view at 3 s, in every capture.
[doc("Launch the game in native-debug for every ambiance and shadow quality: fails on any sokol error (~2 min)")]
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
                    --segment=gate-carrier --invincible --after=3 --screenshot="$out/$ambiance-$shadows.png" > "$log" 2>&1 \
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
# The full world check (C23): run it when segments, difficulty or world generation change.
[doc("Full world check: every segment, every pair, 2000 seeds (options: --seeds 500, --pairs 0)")]
world-check *options: (compile "native-release")
    ./build/native-release/tools/world-check/world-check {{options}}

# Run the asset tools' tests (modeling library, model list, guards, segments' grids, font atlases, sounds)
test-assets: asset-deps ui-deps
    cd tools/assets && bun test
    cd tools/world && bun test
    cd tools/ui && bun test
    cd tools/audio && bun test

# Build assets/world/segments.json from the lots (tools/world/segments/), then check and measure them
segments *options:
    bun tools/world/build-segments.mjs
    just world-check {{options}}

# Format all C++ sources
fmt:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' '*.mm' | xargs clang-format -i

# Check formatting without touching files (part of just test)
fmt-check:
    git ls-files --cached --others --exclude-standard '*.cpp' '*.hpp' '*.mm' | xargs clang-format --dry-run --Werror

# clang-tidy over every core (uses the native-debug compile database): all our sources,
# or the files given. Each warning once, even when a header is seen from several files;
# the output is also kept in build/lint.log.
[doc("clang-tidy over every core: all our sources, or the files given")]
lint *files: (compile "native-debug")
    #!/usr/bin/env bash
    set -euo pipefail
    files=({{files}})
    [ ${#files[@]} -gt 0 ] || files=($(just lint-files))
    [ ${#files[@]} -gt 0 ] || { echo "lint: no file"; exit 0; }
    # run-clang-tidy (LLVM) takes path regexes: anchor each file at its end.
    run-clang-tidy -p build/native-debug -quiet -hide-progress -j {{jobs}} \
        $(printf '%s$\n' "${files[@]}") 2>&1 \
        | awk '/^[^ ].*:[0-9]+:[0-9]+: (warning|error):/ { skip = seen[$0]++ } !skip' \
        | tee build/lint.log
    echo "lint: ${#files[@]} files, $(grep -cE '^[^ ].*:[0-9]+:[0-9]+: (warning|error):' build/lint.log || true) warnings"

# clang-tidy on what changed since a commit (default HEAD; uncommitted and new files
# included): the changed sources, and the sources that include a changed header.
[doc("clang-tidy on the sources changed since a commit (default HEAD), and those including a changed header")]
lint-changed base="HEAD":
    #!/usr/bin/env bash
    set -euo pipefail
    changed=$( { git diff --name-only --diff-filter=d {{base}} --; git ls-files --others --exclude-standard; } | sort -u)
    all=$(just lint-files)
    files=$(grep -Fxf <(printf '%s\n' "$changed") <<< "$all" || true)
    for header in $(grep -E '\.hpp$' <<< "$changed" || true); do
        files+=$'\n'$(grep -lF "$(basename "$header")" $all || true)
    done
    files=$(grep -v '^$' <<< "$files" | sort -u || true)
    if [ -z "$files" ]; then echo "lint-changed: no source changed since {{base}}"; exit 0; fi
    just lint $files

[private]
lint-files:
    @git ls-files --cached --others --exclude-standard 'engine/*.cpp' 'engine/*.mm' 'game/*.cpp' 'app/*.cpp' 'tests/*.cpp' 'tools/*.cpp'

# Regenerate the 3D models, the silhouettes and catalog.json in assets/
assets: asset-deps
    bun tools/assets/optimize-models.mjs

# Standalone Mons, Brussels and Ixelles GLBs and offline gallery (build/belgium.html)
belgium: asset-deps gallery-deps
    bun tools/assets/belgium/export.mjs
    bun tools/gallery/belgium/build.mjs

# Model gallery and board of segments in the browser (desktop and phone on the LAN); regenerates on change
gallery: asset-deps gallery-deps
    [ -f build/world/segments-report.json ] || just segments --seeds 200
    cd tools/gallery && bun run dev

# Sounds and music (C17): effects synthesised by tools/audio/, the user's music from assets-src/audio/, written to assets/sounds/*.ogg and assets/sounds.json (same bytes each run; needs sox)
sounds *ids:
    bun tools/audio/build-sounds.mjs {{ids}}

# SDF font atlases of the interface (C12): assets/fonts/<font>.png and .json, from assets-src/fonts/
font-atlas: ui-deps
    bun tools/ui/font-atlas.mjs

# Generate a plane with another livery, e.g. just plane --text "Nordwind" --color "#7B2CBF"
plane *args: asset-deps
    bun tools/assets/generate-plane.mjs {{args}}

# The macOS program as players get it (C36): Gregoire2Tours.app (universal, data inside,
# ad hoc signature) zipped in build/dist/. Windows and Linux are built by GitHub only
# (workflow « Ordinateur », docs/PUBLIER.md).
[doc("The macOS app as players get it, zipped in build/dist/ (Windows, Linux: GitHub only)")]
dist: (compile "dist-macos")
    #!/usr/bin/env bash
    set -euo pipefail
    tag=$(git describe --tags --abbrev=0 --match "v[0-9]*" 2>/dev/null || echo v0.0.0)
    archive=$(tools/desktop/package.sh macos "${tag#v}" build/dist)
    ls -l "$archive"

# The desktop programs' icons (C36), from the site's 512 px icon: app/desktop/Gregoire2Tours.icns
# (macOS's sips and iconutil) and Gregoire2Tours.ico (Windows, tools/desktop/make-ico.py).
# Committed: run it again only when the icon changes (macOS only).
[doc("Regenerate the macOS and Windows icons of app/desktop/ from web/public's 512 px icon")]
desktop-icons:
    #!/usr/bin/env bash
    set -euo pipefail
    source=web/public/android-chrome-512x512.png
    work=$(mktemp -d)
    trap 'rm -rf "$work"' EXIT
    mkdir "$work/icon.iconset"
    for size in 16 32 128 256 512; do
        sips -z $size $size "$source" --out "$work/icon.iconset/icon_${size}x${size}.png" > /dev/null
        double=$((size * 2))
        if [ $double -le 512 ]; then
            sips -z $double $double "$source" --out "$work/icon.iconset/icon_${size}x${size}@2x.png" > /dev/null
        fi
    done
    iconutil -c icns "$work/icon.iconset" -o app/desktop/Gregoire2Tours.icns
    for size in 16 32 48 256; do
        sips -z $size $size "$source" --out "$work/ico-$size.png" > /dev/null
    done
    python3 tools/desktop/make-ico.py app/desktop/Gregoire2Tours.ico "$work"/ico-{16,32,48,256}.png
    ls -l app/desktop/Gregoire2Tours.icns app/desktop/Gregoire2Tours.ico

# Delete every build directory
clean:
    rm -rf build dist web/src/generated

[private]
check-base base:
    @base={{quote(base)}}; [[ "$base" == /* && "$base" == */ ]] || { echo "web base must start and end with /, e.g. /greg/ (got: $base)" >&2; exit 1; }

[private]
web-deps:
    [ -d web/node_modules ] || (cd web && bun install)

[private]
gallery-deps:
    [ -d tools/gallery/node_modules ] || (cd tools/gallery && bun install)

[private]
ui-deps:
    [ -d tools/ui/node_modules ] || (cd tools/ui && bun install)

[private]
asset-deps:
    [ -d tools/assets/node_modules ] || (cd tools/assets && bun install)
