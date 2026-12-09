#!/usr/bin/env bash
set -euo pipefail
cd /workspace/scratch/afa59f52f896/bore2
printf '\nStep 1/66: Verify the PS1 SDK heap and render-stack memory gate\n'
python3 test/test_ps1_stack_headroom.py
printf '\nStep 2/66: Verify native Build Mode hint bounds and controller glyphs\n'
bash test/build_ui_hints_test.sh
printf '\nStep 3/66: Verify People directory navigation and real-font bounds on both consoles\n'
bash test/people_directory_test.sh
printf '\nStep 4/66: Verify exact one-pass population location totals\n'
bash test/pop_counts_where_test.sh
printf '\nStep 5/66: Verify trait-adjusted taxi affordability and exact payment\n'
python3 test/taxi_fare_test.py
printf '\nStep 6/66: Verify safe household arrival without duplicate or blocked cells\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/arrival_plan_test.c -o /tmp/arrival_plan && /tmp/arrival_plan
printf '\nStep 7/66: Verify far terrain cache and fine/coarse coverage\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/far_land_cache_test.c -o /tmp/far_land_cache && /tmp/far_land_cache
printf '\nStep 8/66: Verify compact rendering cache equivalence\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/render_cache_compact_test.c -o /tmp/render_cache_compact && /tmp/render_cache_compact
printf '\nStep 9/66: Verify mutually exclusive terrain cache ownership\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/terrain_render_cache_test.c -o /tmp/terrain_render_cache && /tmp/terrain_render_cache
printf '\nStep 10/66: Verify vehicle footprints and non-wrapping traffic rebases\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/vehicle_stability_test.c -o /tmp/vehicle_stability && /tmp/vehicle_stability
printf '\nStep 11/66: Verify real traffic parking across world-window rebases\n'
make -C ports/host/traffic trafsim && ports/host/traffic/trafsim --parking-test
printf '\nStep 12/66: Verify safe shaped garden borders and access gaps\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/parcel_plan_test.c -o /tmp/parcel_plan && /tmp/parcel_plan
printf '\nStep 13/66: Verify shared river, causeway and courtyard surfaces\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/world_surface_test.c -o /tmp/world_surface && /tmp/world_surface
printf '\nStep 14/66: Verify regional road continuity, usable farm frontage and actual lot access\n'
cc -O2 -std=gnu11 -DBORE_VERIFY_ROAD_INDEX -Iports/host/shim -Isrc test/world_frontage_test.c src/bigmap.c -o /tmp/world_frontage && /tmp/world_frontage
printf '\nStep 15/66: Verify connected trail masks and generated world boundaries\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/trail_test.c -o /tmp/trail_test && /tmp/trail_test
cc -O2 -std=gnu11 -Iports/host/shim -Isrc test/trail_world_test.c src/bigmap.c -o /tmp/trail_world_test && /tmp/trail_world_test
printf '\nStep 16/66: Verify continuous terrain, flat lot pads and sculpt falloff\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/landscape_test.c -o /tmp/landscape_test && /tmp/landscape_test
printf '\nStep 17/66: Verify indexed highway lookup against the original linear scan\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/road_index_test.c -o /tmp/road_index_test && /tmp/road_index_test
printf '\nStep 18/66: Verify indexed settlement lookup and original ID tie priority\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/settlement_index_test.c -o /tmp/settlement_index_test && /tmp/settlement_index_test
printf '\nStep 19/66: Verify terrain editor capacity, edge coordinates and undo\n'
cc -O2 -std=gnu11 -Iports/host/shim -Isrc test/terrain_editor_test.c src/bigmap.c -o /tmp/terrain_editor_test && /tmp/terrain_editor_test
printf '\nStep 20/66: Verify contextual resident dialogue and bounded activity poses\n'
cc -std=c99 -Wall -Wextra -Werror -Isrc test/native_life_test.c -o /tmp/native_life && /tmp/native_life
printf '\nStep 21/66: Verify classic music rotation and hidden archive indexing\n'
cc -std=c99 -Wall -Wextra -Werror -Isrc test/music_library_test.c -o /tmp/music_library && /tmp/music_library
printf '\nStep 22/66: Verify restored dog goals, mastery rewards and pack-card bounds\n'
cc -O2 -std=c99 -Wall -Wextra -Werror test/pack_dog_progress_test.c -o /tmp/pack_dog_progress && /tmp/pack_dog_progress
cc -O2 -std=c99 -Wall -Wextra -Werror test/pack_master_test.c -o /tmp/pack_master && /tmp/pack_master
cc -O2 -std=c99 -Wall -Wextra -Werror test/pack_card_status_test.c -o /tmp/pack_card_status && /tmp/pack_card_status
cc -O2 -std=c99 -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-parentheses -Wno-pointer-to-int-cast -fno-strict-aliasing -ffunction-sections -fdata-sections -Iports/host/shim -Isrc test/pack_goals_test.c src/fmt.c -Wl,--gc-sections -o /tmp/pack_goals && /tmp/pack_goals
printf '\nStep 23/66: Reject malformed and cross-pack patches without changing the image\n'
python3 -m unittest discover -s test -p 'test_packs.py' -v
printf '\nStep 24/66: Verify frame ownership and safe cache replacement\n'
cc -std=c99 -Wall -Wextra -Werror -Isrc test/frame_render_policy_test.c -o /tmp/frame_policy && /tmp/frame_policy
printf '\nStep 25/66: Check that the audit cannot silently pass on bad output\n'
python3 -m unittest discover -s test -p 'test_world_coherence.py' -v
printf '\nStep 26/66: Verify PS1 lens/dolly parallax and unchanged first-person and Dreamcast views\n'
cc -std=c99 -Wall -Wextra -Werror test/camera_lens_test.c -o /tmp/camera_lens_ps1
/tmp/camera_lens_ps1
cc -std=c99 -Wall -Wextra -Werror -DBORE_DC test/camera_lens_test.c -o /tmp/camera_lens_dc
/tmp/camera_lens_dc
printf '\nStep 27/66: Verify whole-house LOD hysteresis and moving camera stability\n'
cc -std=c99 -Wall -Wextra -Werror test/house_lod_test.c -o /tmp/house_lod && /tmp/house_lod
printf '\nStep 28/66: Verify shared landscape plans and local resident preferences\n'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/neighborhood_life_test.c -o /tmp/neighborhood_life && /tmp/neighborhood_life
printf '\nStep 29/66: Verify shared capped roof profiles\n'
cc -std=c99 -Wall -Wextra -Werror -Isrc test/roof_profile_test.c -o /tmp/roof_profile && /tmp/roof_profile
printf '\nStep 30/66: Verify lossless roof cache packing and streaming shifts\n'
cc -O2 -std=c11 -Wall -Wextra -Werror -Isrc test/roof_height_cache_test.c -o /tmp/roof_height_cache && /tmp/roof_height_cache
printf '\nStep 31/66: Verify compact L-house skyline geometry cache\n'
cc -std=c99 -Wall -Wextra -Werror -Isrc test/house_shape_test.c -o /tmp/house_shape && /tmp/house_shape
printf '\nStep 32/66: Verify near/far house footprint edges match generated inclusive walls\n'
cc -std=c99 -Wall -Wextra -Werror test/house_footprint_test.c -o /tmp/house_footprint && /tmp/house_footprint
printf '\nStep 33/66: Verify pending-house proxy and prioritized roof handoff\n'
cc -std=c99 -Wall -Wextra -Werror test/world_stream_models_test.c -o /tmp/world_stream_models && /tmp/world_stream_models
printf '\nStep 34/66: Verify bounded audio transfers and stop acknowledgements\n'
cc -std=c99 -Wall -Wextra -Werror test/audio_slice_test.c -o /tmp/audio_slice_test && /tmp/audio_slice_test
printf '\nStep 35/66: Verify physical venue and transport access policy\n'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/world_access_test.c -o /tmp/world_access_test && /tmp/world_access_test
printf '\nStep 36/66: Verify local venue consequences and same-block contact selection\n'
cc -std=c99 -Wall -Wextra -Werror test/outing_links_test.c -o /tmp/outing_links_test && /tmp/outing_links_test
printf '\nStep 37/66: Verify 54 distinct contextual arrangements and exact source notes\n'
python3 test/living_score_test.py
printf '\nStep 38/66: Verify living calendar and older music bank fallback\n'
cc -std=c99 -Wall -Wextra -Werror test/living_calendar_test.c -o /tmp/living_calendar_test && /tmp/living_calendar_test
printf '\nStep 39/66: Verify all 96 local activities and completion gates\n'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/outings_test.c -o /tmp/outings_test && /tmp/outings_test
printf '\nStep 40/66: Verify contextual music routing and transition stability\n'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/scene_music_test.c -o /tmp/scene_music_test && /tmp/scene_music_test
printf '\nStep 41/66: Build and audit 10 MiB-plus new calendar score on each format\n'
python3 tools/neighborhood_music.py both assets /tmp/bore-content
python3 tools/preserve_soundtrack.py baseline /tmp/bore-content
python3 test/test_soundtrack_preservation.py
printf '\nStep 42/66: Verify shared social activity costs and eligibility\n'
cc -std=c99 -Wall -Wextra -Werror test/social_activity_test.c -o /tmp/social_activity_test && /tmp/social_activity_test
printf '\nStep 43/66: Verify everyday goals and aspiration rewards\n'
python3 test/wants_regression.py
printf '\nStep 44/66: Verify speed-bounded skate chase camera focus\n'
cc -std=c99 -Wall -Wextra -Werror test/skate_camera_test.c -o /tmp/skate_camera_test
/tmp/skate_camera_test
printf '\nStep 45/66: Verify actual PS1 and Dreamcast skate braking and rail direction\n'
bash test/skate_controls_regression.sh
printf '\nStep 46/66: Verify real near/far projections and cached sprites share the camera lens\n'
bash test/projection_regression.sh
printf '\nStep 47/66: Compare real lot walls, doors, drives and map/far footprints\n'
python3 test/world_coherence.py --json-out world_coherence_results.json
printf '\nStep 48/66: Verify exclusive modal input and restored live camera controls\n'
python3 ports/dsi/test/ds_modal_input_test.py
printf '\nStep 49/66: Verify contextual resident dialogue and bounded activity poses\n'
cc -std=c99 -Wall -Wextra -Werror -DARM9 -Isrc test/native_life_test.c -o /tmp/native_life && /tmp/native_life
printf '\nStep 50/66: Reject truncated or reordered soundtrack candidates\n'
python3 test/test_soundtrack_preservation.py
printf '\nStep 51/66: Test DS neighborhood viewport (host C99)\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_mapview_test.c -o /tmp/ds_mapview_test && /tmp/ds_mapview_test
printf '\nStep 52/66: Test exact traffic broadphase and conservative camera culling\n'
cc -std=c99 -Wall -Wextra -Werror -Wno-misleading-indentation ports/dsi/test/ds_city_budget_test.c -lm -o /tmp/ds_city_budget_test && /tmp/ds_city_budget_test
printf '\nStep 53/66: Test planned DS building shells against playable lot dimensions\n'
cc -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc -Iports/dsi/source ports/dsi/test/ds_lot_shell_test.c -o /tmp/ds_lot_shell && /tmp/ds_lot_shell
printf '\nStep 54/66: Test DS floor and roof geometry\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_render_geom_test.c -o /tmp/ds_render_geom_test && /tmp/ds_render_geom_test
printf '\nStep 55/66: Test building-local cutaways across detached upper storeys\n'
python3 ports/dsi/test/ds_cutaway_test.py
printf '\nStep 56/66: Test continuous pool deck coordinates across neighborhood previews\n'
python3 ports/dsi/test/ds_pool_deck_test.py
printf '\nStep 57/66: Unit test temporal screenshot flicker detector\n'
python3 ports/dsi/test/ds_temporal_flicker.py --self-test
printf '\nStep 58/66: Verify DS persistent contacts and collision handling\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_contacts_test.c -o /tmp/ds_contacts_test && /tmp/ds_contacts_test
printf '\nStep 59/66: Verify stable resident routines and streaming fringe\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_cit_routine_test.c -o /tmp/ds_cit_routine_test && /tmp/ds_cit_routine_test
printf '\nStep 60/66: Verify clear arrival cells and shared water rectangles\n'
cc -O2 -std=c99 -Wall -Wextra -Werror -Isrc test/arrival_plan_test.c -o /tmp/arrival_plan && /tmp/arrival_plan
cc -O2 -std=c99 -Wall -Wextra -Werror -Iports/host/shim -Isrc test/world_surface_test.c -o /tmp/world_surface && /tmp/world_surface
printf '\nStep 61/66: Test DS safe deletion confirmation\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_confirm_test.c -o /tmp/ds_confirm_test && /tmp/ds_confirm_test
printf '\nStep 62/66: Test DS furniture reachability and boundary walls\n'
cc -std=c99 -Wall -Wextra -Werror ports/dsi/test/ds_action_spots_test.c -o /tmp/ds_action_spots_test && /tmp/ds_action_spots_test
printf '\nStep 63/66: Test DS outing approaches at both venue edges\n'
python3 ports/dsi/test/ds_outing_approach_test.py
printf '\nStep 64/66: Verify analog axes and existing controller button packets\n'
cc -std=c99 -Wall -Wextra -Werror ports/dreamcast/test/dc_pad_test.c -o /tmp/dc_pad_test && /tmp/dc_pad_test
printf '\nStep 65/66: Verify contextual resident dialogue and bounded activity poses\n'
cc -std=c99 -Wall -Wextra -Werror -DBORE_DC -Isrc test/native_life_test.c -o /tmp/native_life && /tmp/native_life
printf '\nStep 66/66: Verify standard-button translation and trigger chords\n'
cc -std=c99 -Wall -Wextra -Werror test/dc_pad_map_test.c -o /tmp/dc_pad_map_test && /tmp/dc_pad_map_test
printf '\nPORTABLE CONSOLE GATE PASS\n'
