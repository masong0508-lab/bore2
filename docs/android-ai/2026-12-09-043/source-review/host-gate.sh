#!/usr/bin/env bash
# Generated from .github/workflows/build-android.yml by generate_host_gate.py.
# The workflow's host commands are retained in order; each runs in its own
# subshell, matching Actions step isolation. Direct /tmp outputs share one
# unique local directory. Bare javac uses the existing Java 17 compatibility
# strategy, including the stripped JDK 21 compiler-module fallback.
# Usage: bash host-gate.sh [--check] [repository-root]
# --check checks source/prerequisites only and does not execute any test.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1
bore_host_gate_check=0
if [[ "${1:-}" == "--check" ]]; then
  bore_host_gate_check=1
  shift
fi
if [[ $# -gt 1 ]]; then
  printf '%s\n' 'Usage: bash host-gate.sh [--check] [repository-root]' >&2
  exit 2
fi
bore_host_gate_repo="${1:-.}"
cd "$bore_host_gate_repo"
if [[ ! -f .github/workflows/build-android.yml ]]; then
  printf '%s\n' 'Run from the repository root or pass it as the final argument.' >&2
  exit 2
fi
python3 -B - .github/workflows/build-android.yml 9916bda868b04b190f12aa4184f180988ebfc967e2db1bdcd99dc6a10c9f4261 <<'BORE_WORKFLOW_CHECK'
import hashlib
from pathlib import Path
import sys
if sys.flags.optimize:
    raise SystemExit("Host assertions require Python without optimization")
actual = hashlib.sha256(Path(sys.argv[1]).read_bytes()).hexdigest()
if actual != sys.argv[2]:
    raise SystemExit("Workflow changed; regenerate host-gate.sh before running")
print("Host workflow SHA-256:", actual, flush=True)
BORE_WORKFLOW_CHECK
for bore_host_gate_asset in assets/SONGS.BIN assets/songs.inc assets/dsmusic.bin; do
  if [[ ! -f "$bore_host_gate_asset" ]]; then
    printf 'Required fixture source is missing: %s\n' "$bore_host_gate_asset" >&2
    exit 2
  fi
done
bore_host_gate_javac() {
  if command -v javac >/dev/null 2>&1; then
    command javac --release 17 "$@"
  else
    command java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 "$@"
  fi
}
printf 'Host source checkout: %s\n' "$(git rev-parse HEAD)"
printf '%s\n' 'The gate tests the current working tree; exact input hashes are recorded separately.'
java -version
bore_host_gate_javac -version
cc --version
if [[ "$bore_host_gate_check" == 1 ]]; then
  printf '%s\n' 'Prepared 24 portable host steps; no tests executed.'
  printf '%s\n' 'Android SDK/NDK, APK assembly and installed runtime remain CI gates.'
  exit 0
fi
# The fixed /tmp template contains no spaces. The unquoted variable expansions
# replacing the workflow's original bare /tmp paths therefore keep one token.
bore_host_gate_work=$(mktemp -d /tmp/bore43-host-gate.XXXXXX)
printf 'HOST_GATE_ARTIFACTS=%s\n' "$bore_host_gate_work"
trap 'bore_host_gate_exit=$?; printf "HOST_GATE_EXIT=%s\nHOST_GATE_ARTIFACTS=%s\n" "$bore_host_gate_exit" "$bore_host_gate_work"' EXIT

printf '%s\n' 'Host step 1/24: Verify connected trail masks and generated world boundaries'
(
  cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/trail_test.c -o ${bore_host_gate_work}/trail_test && ${bore_host_gate_work}/trail_test
  cc -O2 -std=gnu11 -Iports/host/shim -Isrc test/trail_world_test.c src/bigmap.c -o ${bore_host_gate_work}/trail_world_test && ${bore_host_gate_work}/trail_world_test
)

printf '%s\n' 'Host step 2/24: Verify continuous terrain, flat lot pads and sculpt falloff'
(
  cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/landscape_test.c -o ${bore_host_gate_work}/landscape_test && ${bore_host_gate_work}/landscape_test
)

printf '%s\n' 'Host step 3/24: Verify indexed highway lookup against the original linear scan'
(
  cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/road_index_test.c -o ${bore_host_gate_work}/road_index_test && ${bore_host_gate_work}/road_index_test
)

printf '%s\n' 'Host step 4/24: Verify indexed settlement lookup and original ID tie priority'
(
  cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/settlement_index_test.c -o ${bore_host_gate_work}/settlement_index_test && ${bore_host_gate_work}/settlement_index_test
)

printf '%s\n' 'Host step 5/24: Verify window bounds and tile encoding'
(
  cc -std=c99 -Wall -Wextra -Werror ports/android/test/window_math_test.c -o ${bore_host_gate_work}/window_math && ${bore_host_gate_work}/window_math
)

printf '%s\n' 'Host step 6/24: Exercise actual BORE 2 world generator through Android bridge'
(
  cc -std=gnu11 -O2 -Iports/host/shim -Isrc ports/android/test/world_bridge_test.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -o ${bore_host_gate_work}/android_world
  ${bore_host_gate_work}/android_world
)

printf '%s\n' 'Host step 7/24: Test roof footprint union and exact geometry edges'
(
  cc -std=c99 -Wall -Wextra -Werror -Iports/android/app/src/main/cpp ports/android/test/mesh_footprint_test.c -o ${bore_host_gate_work}/mesh_footprint && ${bore_host_gate_work}/mesh_footprint
)

printf '%s\n' 'Host step 8/24: Test shared landscape plans and local resident preferences'
(
  cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/neighborhood_life_test.c -o ${bore_host_gate_work}/neighborhood_life && ${bore_host_gate_work}/neighborhood_life
)

printf '%s\n' 'Host step 9/24: Test exact street, river and mega-plaza surface routing'
(
  cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_surface_test.c -o ${bore_host_gate_work}/scene_surface && ${bore_host_gate_work}/scene_surface
)

printf '%s\n' 'Host step 10/24: Test generated 3D scene geometry and bounds'
(
  cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_mesh_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o ${bore_host_gate_work}/scene_mesh
  ${bore_host_gate_work}/scene_mesh
)

printf '%s\n' 'Host step 11/24: Test world-edge scene origins and walking masks'
(
  cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_boundary_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o ${bore_host_gate_work}/scene_boundary
  ${bore_host_gate_work}/scene_boundary ${bore_host_gate_work}/bore-scene-boundary.bin
)

printf '%s\n' 'Host step 12/24: Verify mobile life rules and resident geometry (JDK only)'
(
  J=ports/android/app/src/main/java/com/bore2/game
  bore_host_gate_javac -Xlint:all -d ${bore_host_gate_work}/bore-mobile "$J/LifeRules.java" "$J/ActorMesh.java" "$J/AvatarStyle.java" "$J/AvatarMesh.java" "$J/MobileContacts.java" "$J/ContactReadiness.java" "$J/ResidentDialogue.java" "$J/Household.java" "$J/HomeSupplies.java" "$J/HomeCare.java" "$J/HomeCareSchedule.java" "$J/HomeRoutine.java" "$J/HomeRoutineView.java" "$J/Career.java" "$J/InteriorPlan.java" "$J/IndoorCrowd.java" "$J/IndoorPose.java" "$J/HomeDecor.java" "$J/BuildingPlan.java" "$J/VenueRules.java" "$J/OutdoorPath.java" "$J/ResidentSchedule.java" "$J/MeetupPlan.java" "$J/NeighborhoodMotion.java" "$J/GroundIndex.java" "$J/RayIndex.java" "$J/PreparedScene.java" "$J/CameraCache.java" "$J/SceneCoverage.java" ports/android/test/PreparedSceneTest.java ports/android/test/CameraCacheTest.java ports/android/test/SceneCoverageTest.java ports/android/test/RayIndexTest.java ports/android/test/HomeDecorTest.java ports/android/test/BuildingPlanTest.java ports/android/test/NeighborhoodMotionTest.java ports/android/test/GroundIndexTest.java ports/android/test/VenueRulesTest.java ports/android/test/ResidentScheduleTest.java ports/android/test/ResidentScheduleBaseline.java ports/android/test/ResidentScheduleCacheTest.java ports/android/test/OutdoorPathTest.java ports/android/test/InteriorPlanTest.java ports/android/test/LifeRulesTest.java ports/android/test/LifePacingTest.java ports/android/test/ActorMeshTest.java ports/android/test/AvatarStyleTest.java ports/android/test/AvatarMeshTest.java ports/android/test/MobileContactsTest.java ports/android/test/HouseholdTest.java ports/android/test/RoommateScheduleTest.java ports/android/test/HomeSuppliesTest.java ports/android/test/CareerTest.java ports/android/test/ResidentDialogueTest.java ports/android/test/MeetupPlanTest.java ports/android/test/MeetupAvailabilityTest.java ports/android/test/IndoorTransitTest.java ports/android/test/IndoorCrowdTest.java ports/android/test/IndoorCrowdTraceTest.java ports/android/test/IndoorMotionTest.java ports/android/test/IndoorRoutineTest.java ports/android/test/HomeCareTest.java ports/android/test/HomeCareArrivalTest.java ports/android/test/HomeCareScheduleTest.java ports/android/test/HomeCarePriorityTest.java ports/android/test/HomeRoutineTest.java ports/android/test/HomeRoutineViewTest.java ports/android/test/IndoorPoseTest.java \
    "$J/ActivityOpening.java" "$J/LifeBackup.java" "$J/LifeRestore.java" "$J/NeighborhoodWindow.java" ports/android/test/NeighborhoodWindowTest.java \
    ports/android/test/LifeBackupTest.java ports/android/test/LifeRestoreTest.java \
    "$J/VenueAttendance.java" ports/android/test/VenueAttendanceTest.java \
    "$J/LocalResidents.java" ports/android/test/LocalResidentsTest.java \
    "$J/ResidentAgenda.java" "$J/ResidentAgendaText.java" ports/android/test/ResidentAgendaTest.java \
    ports/android/test/ResidentAgendaTextTest.java ports/android/test/MeetupIntervalTest.java
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.LifeRulesTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.LifePacingTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.LifeBackupTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.LifeRestoreTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ActorMeshTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.AvatarStyleTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.AvatarMeshTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.MobileContactsTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ResidentDialogueTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.MeetupPlanTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.MeetupAvailabilityTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.MeetupIntervalTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HouseholdTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeSuppliesTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeCareTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeCareArrivalTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeCareScheduleTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeCarePriorityTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeRoutineTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeRoutineViewTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.CareerTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.RoommateScheduleTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.InteriorPlanTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorCrowdTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorTransitTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorCrowdTraceTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorMotionTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorRoutineTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.IndoorPoseTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.BuildingPlanTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.HomeDecorTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.VenueRulesTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.LocalResidentsTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.VenueAttendanceTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.OutdoorPathTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ResidentScheduleTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ResidentScheduleCacheTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ResidentAgendaTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.ResidentAgendaTextTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.NeighborhoodMotionTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.GroundIndexTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.RayIndexTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.PreparedSceneTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.CameraCacheTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.SceneCoverageTest
  java -cp ${bore_host_gate_work}/bore-mobile com.bore2.game.NeighborhoodWindowTest ${bore_host_gate_work}/bore-scene-boundary.bin
)

printf '%s\n' 'Host step 13/24: Keep residents visible during native scene swaps'
(
  python3 ports/android/test/scene_population_test.py
)

printf '%s\n' 'Host step 14/24: Verify household arrivals through the production action clock'
(
  python3 -B ports/android/test/run_homecare_activity.py
)

printf '%s\n' 'Host step 15/24: Verify bounded resident map reuse through the production Activity'
(
  python3 -B ports/android/test/run_resident_grid_activity.py
)

printf '%s\n' 'Host step 16/24: Verify bounded resident snapshot queries'
(
  python3 -B ports/android/test/run_resident_snapshot.py
)

printf '%s\n' 'Host step 17/24: Verify player walk suspension and resident continuity'
(
  python3 -B ports/android/test/run_player_continuity.py
)

printf '%s\n' 'Host step 18/24: Verify player continuity fixtures and native evidence checks'
(
  python3 -B -m unittest discover -s ports/android/test -p test_emulator_player_continuity.py -v
  python3 -B ports/android/test/emulator_player_continuity.py --fixture-only --output ${bore_host_gate_work}/bore-player-continuity-fixture
)

printf '%s\n' 'Host step 19/24: Verify interrupted indoor movement with the production view'
(
  python3 -B ports/android/test/run_indoor_continuity.py
)

printf '%s\n' 'Host step 20/24: Verify native continuity trace parsing'
(
  python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_continuity.py -v
)

printf '%s\n' 'Host step 21/24: Verify venue fixtures and native roster evidence parsing'
(
  python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_venue.py -v
  python3 -B ports/android/test/emulator_ai_venue.py --fixture-only --output ${bore_host_gate_work}/bore-venue-fixture
)

printf '%s\n' 'Host step 22/24: Verify generated contact agendas and native evidence checks'
(
  python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_agenda.py -v
  python3 -B ports/android/test/emulator_ai_agenda.py --fixture-only --output ${bore_host_gate_work}/bore-agenda-fixture
)

printf '%s\n' 'Host step 23/24: Verify generated household arrivals and native evidence checks'
(
  python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_care.py -v
  python3 -B ports/android/test/emulator_ai_care.py --fixture-only --output ${bore_host_gate_work}/bore-care-fixture
)

printf '%s\n' 'Host step 24/24: Test score playback, audio focus, library IDs and safe renderer failure'
(
  J=ports/android/app/src/main/java/com/bore2/game
  bore_host_gate_javac -Xlint:all -d ${bore_host_gate_work}/bore-audio "$J/SequencedMusic.java" "$J/MusicLibrary.java" "$J/RenderFailure.java" "$J/AudioFocusRecovery.java" ports/android/test/SequencedMusicTest.java ports/android/test/MusicLibraryTest.java ports/android/test/RenderFailureTest.java ports/android/test/AudioFocusRecoveryTest.java
  java -cp ${bore_host_gate_work}/bore-audio com.bore2.game.SequencedMusicTest
  java -cp ${bore_host_gate_work}/bore-audio com.bore2.game.MusicLibraryTest
  java -cp ${bore_host_gate_work}/bore-audio com.bore2.game.RenderFailureTest
  java -cp ${bore_host_gate_work}/bore-audio com.bore2.game.AudioFocusRecoveryTest
  python3 test/test_packaged_port_music.py
  python3 test/test_android_package.py
  python3 -m unittest discover -s ports/android/test -p 'test_emulator_compat.py' -v
  python3 -S -B ports/android/test/test_emulator_log.py
)

printf '%s\n' 'HOST GATE PASS: 24 portable workflow steps.'
printf '%s\n' 'Android SDK/NDK, APK assembly and installed runtime remain CI gates.'
