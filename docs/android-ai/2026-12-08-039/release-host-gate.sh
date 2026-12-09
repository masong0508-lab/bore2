set -eu
cc -std=gnu11 -O2 -DBORE_MESH_VERIFY_HILL_CACHE -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp ports/android/test/scene_boundary_test.c ports/android/app/src/main/cpp/scene_mesh.c ports/android/app/src/main/cpp/world_bridge.c src/bigmap.c -lm -o /tmp/bore39-release-boundary
/tmp/bore39-release-boundary /tmp/bore39-release-boundary.bin
J=ports/android/app/src/main/java/com/bore2/game
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -d /tmp/bore39-release-mobile "$J/LifeRules.java" "$J/ActorMesh.java" "$J/AvatarStyle.java" "$J/AvatarMesh.java" "$J/MobileContacts.java" "$J/ContactReadiness.java" "$J/ResidentDialogue.java" "$J/Household.java" "$J/HomeSupplies.java" "$J/HomeCare.java" "$J/HomeRoutine.java" "$J/HomeRoutineView.java" "$J/Career.java" "$J/InteriorPlan.java" "$J/IndoorCrowd.java" "$J/IndoorPose.java" "$J/HomeDecor.java" "$J/BuildingPlan.java" "$J/VenueRules.java" "$J/OutdoorPath.java" "$J/ResidentSchedule.java" "$J/MeetupPlan.java" "$J/NeighborhoodMotion.java" "$J/GroundIndex.java" "$J/RayIndex.java" "$J/PreparedScene.java" "$J/CameraCache.java" "$J/SceneCoverage.java" ports/android/test/PreparedSceneTest.java ports/android/test/CameraCacheTest.java ports/android/test/SceneCoverageTest.java ports/android/test/RayIndexTest.java ports/android/test/HomeDecorTest.java ports/android/test/BuildingPlanTest.java ports/android/test/NeighborhoodMotionTest.java ports/android/test/GroundIndexTest.java ports/android/test/VenueRulesTest.java ports/android/test/ResidentScheduleTest.java ports/android/test/ResidentScheduleBaseline.java ports/android/test/ResidentScheduleCacheTest.java ports/android/test/OutdoorPathTest.java ports/android/test/InteriorPlanTest.java ports/android/test/LifeRulesTest.java ports/android/test/LifePacingTest.java ports/android/test/ActorMeshTest.java ports/android/test/AvatarStyleTest.java ports/android/test/AvatarMeshTest.java ports/android/test/MobileContactsTest.java ports/android/test/HouseholdTest.java ports/android/test/RoommateScheduleTest.java ports/android/test/HomeSuppliesTest.java ports/android/test/CareerTest.java ports/android/test/ResidentDialogueTest.java ports/android/test/MeetupPlanTest.java ports/android/test/MeetupAvailabilityTest.java ports/android/test/IndoorTransitTest.java ports/android/test/IndoorCrowdTest.java ports/android/test/IndoorCrowdTraceTest.java ports/android/test/IndoorMotionTest.java ports/android/test/IndoorRoutineTest.java ports/android/test/HomeCareTest.java ports/android/test/HomeCarePriorityTest.java ports/android/test/HomeRoutineTest.java ports/android/test/HomeRoutineViewTest.java ports/android/test/IndoorPoseTest.java \
  "$J/ActivityOpening.java" "$J/LifeBackup.java" "$J/LifeRestore.java" "$J/NeighborhoodWindow.java" ports/android/test/NeighborhoodWindowTest.java \
  ports/android/test/LifeBackupTest.java ports/android/test/LifeRestoreTest.java \
  "$J/VenueAttendance.java" ports/android/test/VenueAttendanceTest.java \
  "$J/LocalResidents.java" ports/android/test/LocalResidentsTest.java
java -cp /tmp/bore39-release-mobile com.bore2.game.LifeRulesTest
java -cp /tmp/bore39-release-mobile com.bore2.game.LifePacingTest
java -cp /tmp/bore39-release-mobile com.bore2.game.LifeBackupTest
java -cp /tmp/bore39-release-mobile com.bore2.game.LifeRestoreTest
java -cp /tmp/bore39-release-mobile com.bore2.game.ActorMeshTest
java -cp /tmp/bore39-release-mobile com.bore2.game.AvatarStyleTest
java -cp /tmp/bore39-release-mobile com.bore2.game.AvatarMeshTest
java -cp /tmp/bore39-release-mobile com.bore2.game.MobileContactsTest
java -cp /tmp/bore39-release-mobile com.bore2.game.ResidentDialogueTest
java -cp /tmp/bore39-release-mobile com.bore2.game.MeetupPlanTest
java -cp /tmp/bore39-release-mobile com.bore2.game.MeetupAvailabilityTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HouseholdTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeSuppliesTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeCareTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeCarePriorityTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeRoutineTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeRoutineViewTest
java -cp /tmp/bore39-release-mobile com.bore2.game.CareerTest
java -cp /tmp/bore39-release-mobile com.bore2.game.RoommateScheduleTest
java -cp /tmp/bore39-release-mobile com.bore2.game.InteriorPlanTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorCrowdTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorTransitTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorCrowdTraceTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorMotionTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorRoutineTest
java -cp /tmp/bore39-release-mobile com.bore2.game.IndoorPoseTest
java -cp /tmp/bore39-release-mobile com.bore2.game.BuildingPlanTest
java -cp /tmp/bore39-release-mobile com.bore2.game.HomeDecorTest
java -cp /tmp/bore39-release-mobile com.bore2.game.VenueRulesTest
java -cp /tmp/bore39-release-mobile com.bore2.game.LocalResidentsTest
java -cp /tmp/bore39-release-mobile com.bore2.game.VenueAttendanceTest
java -cp /tmp/bore39-release-mobile com.bore2.game.OutdoorPathTest
java -cp /tmp/bore39-release-mobile com.bore2.game.ResidentScheduleTest
java -cp /tmp/bore39-release-mobile com.bore2.game.ResidentScheduleCacheTest
java -cp /tmp/bore39-release-mobile com.bore2.game.NeighborhoodMotionTest
java -cp /tmp/bore39-release-mobile com.bore2.game.GroundIndexTest
java -cp /tmp/bore39-release-mobile com.bore2.game.RayIndexTest
java -cp /tmp/bore39-release-mobile com.bore2.game.PreparedSceneTest
java -cp /tmp/bore39-release-mobile com.bore2.game.CameraCacheTest
java -cp /tmp/bore39-release-mobile com.bore2.game.SceneCoverageTest
java -cp /tmp/bore39-release-mobile com.bore2.game.NeighborhoodWindowTest /tmp/bore39-release-boundary.bin
