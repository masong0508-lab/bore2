#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C

if [[ $# != 2 ]]; then
    echo "Usage: bash run-meetup-benchmark.sh REPOSITORY OUTPUT_DIRECTORY" >&2
    exit 2
fi
repo=$(git -C "$1" rev-parse --show-toplevel)
mkdir -p "$2"
output=$(cd "$2" && pwd)
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
commit=5f444b3bd6c291376246150c3ceba48932988a61
java_dir=ports/android/app/src/main/java/com/bore2/game
cpp_dir=ports/android/app/src/main/cpp
work=$(mktemp -d "${TMPDIR:-/tmp}/bore40-meetup-bench.XXXXXX")
trap 'rm -rf -- "$work"' EXIT

java_sources=(
    "$java_dir/Household.java"
    "$java_dir/MeetupPlan.java"
    "$java_dir/NeighborhoodMotion.java"
    "$java_dir/ResidentAgenda.java"
    "$java_dir/ResidentSchedule.java"
)
c_sources=(
    ports/android/test/venue_fixture.c
    "$cpp_dir/world_bridge.c"
    src/bigmap.c
)
c_headers=(
    "$cpp_dir/mesh_footprint.h"
    "$cpp_dir/scene_surface.h"
    "$cpp_dir/venue_footprint.h"
    "$cpp_dir/window_math.h"
    "$cpp_dir/world_bridge.h"
    ports/host/shim/inline_c.h
    ports/host/shim/psxapi.h
    ports/host/shim/psxetc.h
    ports/host/shim/psxgpu.h
    ports/host/shim/psxgte.h
    ports/host/shim/psxpad.h
    src/bigmap.h
    src/common.h
    src/landscape.h
    src/living_calendar.h
    src/lot_footprints.h
    src/music_library.h
    src/outing_links.h
    src/outings.h
    src/park_plan.h
    src/road_index.h
    src/scene_music.h
    src/settlement_index.h
    src/trail_plan.h
    src/world_surface.h
)
sources=("${java_sources[@]}" "${c_sources[@]}" "${c_headers[@]}")

{
    printf 'Source commit %s\n' "$(git -C "$repo" rev-parse --verify "$commit^{commit}")"
    printf 'Host %s\n' "$(uname -smr)"
    sed -n 's/^model name[[:space:]]*:[[:space:]]*/CPU /p' /proc/cpuinfo | head -n 1 || true
    java -version 2>&1
    cc --version | sed -n '1p'
    printf '\nCompile the native fixture and Java benchmark from pinned git objects.\n'
} > "$output/run.txt"

for source in "${sources[@]}"; do
    mkdir -p "$work/$(dirname -- "$source")"
    git -C "$repo" show "$commit:$source" > "$work/$source"
done
cd "$work"
cc -O2 -std=gnu11 -Iports/host/shim -Isrc -I"$cpp_dir" "${c_sources[@]}" -o venue_fixture
./venue_fixture > "$output/native.txt"
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all,-options -d classes \
    "${java_sources[@]}" "$script_dir/MeetupBenchmark.java"

{
    printf 'source_commit %s\n\n' "$commit"
    printf 'Pinned repository source SHA-256\n'
    sha256sum "${sources[@]}"
    printf '\nBenchmark source SHA-256\n'
    (cd "$script_dir" && sha256sum MeetupBenchmark.java run-meetup-benchmark.sh)
    printf '\nGenerated native input SHA-256\n'
    (cd "$output" && sha256sum native.txt)
} > "$output/source-manifest.txt"

{
    printf '\njava -XX:-UsePerfData -Xms256m -Xmx256m -cp classes com.bore2.game.MeetupBenchmark native.txt\n'
    java -XX:-UsePerfData -Xms256m -Xmx256m -cp classes com.bore2.game.MeetupBenchmark "$output/native.txt" |
        tee "$output/samples.json"
} | tee -a "$output/run.txt"
