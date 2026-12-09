set -eu
export PYTHONDONTWRITEBYTECODE=1
echo 'Verify connected trail masks and generated world boundaries'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/trail_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/trail_test && /tmp/bore-android40-task3-gates.pshv5gmw/trail_test
cc -O2 -std=gnu11 -Iports/host/shim -Isrc test/trail_world_test.c src/bigmap.c -o /tmp/bore-android40-task3-gates.pshv5gmw/trail_world_test && /tmp/bore-android40-task3-gates.pshv5gmw/trail_world_test

echo 'Verify continuous terrain, flat lot pads and sculpt falloff'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/landscape_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/landscape_test && /tmp/bore-android40-task3-gates.pshv5gmw/landscape_test
echo 'Verify indexed highway lookup against the original linear scan'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/road_index_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/road_index_test && /tmp/bore-android40-task3-gates.pshv5gmw/road_index_test
echo 'Verify indexed settlement lookup and original ID tie priority'
cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/settlement_index_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/settlement_index_test && /tmp/bore-android40-task3-gates.pshv5gmw/settlement_index_test
echo 'Verify window bounds and tile encoding'
cc -std=c99 -Wall -Wextra -Werror ports/android/test/window_math_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/window_math && /tmp/bore-android40-task3-gates.pshv5gmw/window_math
echo 'Exercise actual BORE 2 world generator through Android bridge'
cc -std=gnu11 -O2 -Iports/host/shim -Isrc ports/android/test/world_bridge_test.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -o /tmp/bore-android40-task3-gates.pshv5gmw/android_world
/tmp/bore-android40-task3-gates.pshv5gmw/android_world

echo 'Test roof footprint union and exact geometry edges'
cc -std=c99 -Wall -Wextra -Werror -Iports/android/app/src/main/cpp ports/android/test/mesh_footprint_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/mesh_footprint && /tmp/bore-android40-task3-gates.pshv5gmw/mesh_footprint
echo 'Test shared landscape plans and local resident preferences'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/neighborhood_life_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/neighborhood_life && /tmp/bore-android40-task3-gates.pshv5gmw/neighborhood_life
echo 'Test exact street, river and mega-plaza surface routing'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_surface_test.c -o /tmp/bore-android40-task3-gates.pshv5gmw/scene_surface && /tmp/bore-android40-task3-gates.pshv5gmw/scene_surface
echo 'Test generated 3D scene geometry and bounds'
cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_mesh_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o /tmp/bore-android40-task3-gates.pshv5gmw/scene_mesh
/tmp/bore-android40-task3-gates.pshv5gmw/scene_mesh

echo 'Test world-edge scene origins and walking masks'
cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_boundary_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o /tmp/bore-android40-task3-gates.pshv5gmw/scene_boundary
/tmp/bore-android40-task3-gates.pshv5gmw/scene_boundary /tmp/bore-android40-task3-gates.pshv5gmw/bore-scene-boundary.bin

echo 'Verify mobile life rules and resident geometry (JDK only)'
J=ports/android/app/src/main/java/com/bore2/game
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile "$J/LifeRules.java" "$J/ActorMesh.java" "$J/AvatarStyle.java" "$J/AvatarMesh.java" "$J/MobileContacts.java" "$J/ContactReadiness.java" "$J/ResidentDialogue.java" "$J/Household.java" "$J/HomeSupplies.java" "$J/HomeCare.java" "$J/HomeRoutine.java" "$J/HomeRoutineView.java" "$J/Career.java" "$J/InteriorPlan.java" "$J/IndoorCrowd.java" "$J/IndoorPose.java" "$J/HomeDecor.java" "$J/BuildingPlan.java" "$J/VenueRules.java" "$J/OutdoorPath.java" "$J/ResidentSchedule.java" "$J/MeetupPlan.java" "$J/NeighborhoodMotion.java" "$J/GroundIndex.java" "$J/RayIndex.java" "$J/PreparedScene.java" "$J/CameraCache.java" "$J/SceneCoverage.java" ports/android/test/PreparedSceneTest.java ports/android/test/CameraCacheTest.java ports/android/test/SceneCoverageTest.java ports/android/test/RayIndexTest.java ports/android/test/HomeDecorTest.java ports/android/test/BuildingPlanTest.java ports/android/test/NeighborhoodMotionTest.java ports/android/test/GroundIndexTest.java ports/android/test/VenueRulesTest.java ports/android/test/ResidentScheduleTest.java ports/android/test/ResidentScheduleBaseline.java ports/android/test/ResidentScheduleCacheTest.java ports/android/test/OutdoorPathTest.java ports/android/test/InteriorPlanTest.java ports/android/test/LifeRulesTest.java ports/android/test/LifePacingTest.java ports/android/test/ActorMeshTest.java ports/android/test/AvatarStyleTest.java ports/android/test/AvatarMeshTest.java ports/android/test/MobileContactsTest.java ports/android/test/HouseholdTest.java ports/android/test/RoommateScheduleTest.java ports/android/test/HomeSuppliesTest.java ports/android/test/CareerTest.java ports/android/test/ResidentDialogueTest.java ports/android/test/MeetupPlanTest.java ports/android/test/MeetupAvailabilityTest.java ports/android/test/IndoorTransitTest.java ports/android/test/IndoorCrowdTest.java ports/android/test/IndoorCrowdTraceTest.java ports/android/test/IndoorMotionTest.java ports/android/test/IndoorRoutineTest.java ports/android/test/HomeCareTest.java ports/android/test/HomeCarePriorityTest.java ports/android/test/HomeRoutineTest.java ports/android/test/HomeRoutineViewTest.java ports/android/test/IndoorPoseTest.java \
  "$J/ActivityOpening.java" "$J/LifeBackup.java" "$J/LifeRestore.java" "$J/NeighborhoodWindow.java" ports/android/test/NeighborhoodWindowTest.java \
  ports/android/test/LifeBackupTest.java ports/android/test/LifeRestoreTest.java \
  "$J/VenueAttendance.java" ports/android/test/VenueAttendanceTest.java \
  "$J/LocalResidents.java" ports/android/test/LocalResidentsTest.java \
  "$J/ResidentAgenda.java" "$J/ResidentAgendaText.java" ports/android/test/ResidentAgendaTest.java \
  ports/android/test/ResidentAgendaTextTest.java ports/android/test/MeetupIntervalTest.java
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.LifeRulesTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.LifePacingTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.LifeBackupTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.LifeRestoreTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ActorMeshTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.AvatarStyleTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.AvatarMeshTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.MobileContactsTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ResidentDialogueTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.MeetupPlanTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.MeetupAvailabilityTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.MeetupIntervalTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HouseholdTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeSuppliesTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeCareTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeCarePriorityTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeRoutineTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeRoutineViewTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.CareerTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.RoommateScheduleTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.InteriorPlanTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorCrowdTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorTransitTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorCrowdTraceTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorMotionTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorRoutineTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.IndoorPoseTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.BuildingPlanTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.HomeDecorTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.VenueRulesTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.LocalResidentsTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.VenueAttendanceTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.OutdoorPathTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ResidentScheduleTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ResidentScheduleCacheTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ResidentAgendaTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.ResidentAgendaTextTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.NeighborhoodMotionTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.GroundIndexTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.RayIndexTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.PreparedSceneTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.CameraCacheTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.SceneCoverageTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-mobile com.bore2.game.NeighborhoodWindowTest /tmp/bore-android40-task3-gates.pshv5gmw/bore-scene-boundary.bin

echo 'Keep residents visible during native scene swaps'
python3 ports/android/test/scene_population_test.py
echo 'Verify interrupted indoor movement with the production view'
python3 -B ports/android/test/run_indoor_continuity.py
echo 'Verify native continuity trace parsing'
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_continuity.py -v
echo 'Verify venue fixtures and native roster evidence parsing'
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_venue.py -v
python3 -B ports/android/test/emulator_ai_venue.py --fixture-only --output /tmp/bore-android40-task3-gates.pshv5gmw/bore-venue-fixture

echo 'Verify generated contact agendas and native evidence checks'
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_agenda.py -v
python3 -B ports/android/test/emulator_ai_agenda.py --fixture-only --output /tmp/bore-android40-task3-gates.pshv5gmw/bore-agenda-fixture

echo 'Test score playback, audio focus, library IDs and safe renderer failure'
J=ports/android/app/src/main/java/com/bore2/game
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d /tmp/bore-android40-task3-gates.pshv5gmw/bore-audio "$J/SequencedMusic.java" "$J/MusicLibrary.java" "$J/RenderFailure.java" "$J/AudioFocusRecovery.java" ports/android/test/SequencedMusicTest.java ports/android/test/MusicLibraryTest.java ports/android/test/RenderFailureTest.java ports/android/test/AudioFocusRecoveryTest.java
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-audio com.bore2.game.SequencedMusicTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-audio com.bore2.game.MusicLibraryTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-audio com.bore2.game.RenderFailureTest
java -XX:-UsePerfData -cp /tmp/bore-android40-task3-gates.pshv5gmw/bore-audio com.bore2.game.AudioFocusRecoveryTest
python3 test/test_packaged_port_music.py
python3 test/test_android_package.py
python3 -m unittest discover -s ports/android/test -p 'test_emulator_compat.py' -v
python3 -S -B ports/android/test/test_emulator_log.py

