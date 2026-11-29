# Cross-port life and activity parity (2026-11-27)

Android's v0.20 changes are retained in the parent commit. The original console
ports already have their own full native household, career, property, need,
furniture and NPC systems; don't replace them with the mobile preview's simpler
implementations.

This first parity pass uses a compact shared C header (native_life.h) for
conversation context and two-phase activity arm poses. PS1 and Dreamcast use
their existing articulated voxel model, both full and low-detail, and the sprite
cache incorporates task changes without bypassing the existing refresh budget.
The Gait run/activity fields share the original four-byte run slot. The DS/DSi
renderer uses its existing sleeve/forearm/hand boxes with task-dependent lift
and reach; task and quantized phase participate in the geometry cache key.
The handheld does not add geometry or save fields, and far models retain the
previous poses. Explicit townie chats and day questions reflect real schedule
or active chore context. Existing ambient chatter, personality systems,
relationships, daily limits, controls and quieter soundtrack remain intact.

The host rule test exercises 7,488 context combinations and 24 pose samples
under the three build configurations. Actual SDK builds and emulator QA are
required separately; no measured FPS improvement or full mobile-feature
parity is claimed. Persistent meetup planning and the Android-style home
condition panel remain follow-up ports, not features of this pass.

## November 28 recovery follow-up

PR37 keeps these native systems and the complete recovery ancestry. Android 0.21
adds the shared BDM2 sequence/instrument soundtrack and an accessible normal/archive
Toukebox; it already retains the shared world generator and 48 calendar activities.
The integration workflow packages the same 127-entry recovery catalog for Android,
DS/DSi, PS1 and Dreamcast and verifies the delivered bank bytes on each platform.

GitHub history also exposed omitted PR14 additions in the shared PS1/Dreamcast
code: five Dog pack goals, save-compatible play counting, correct mastery display
after migration, visibly claimable unpaid mastery bonuses, and safe base-card
status handling. These are restored without changing the save record layout or
replacing any DS production logic. The two distributed PPF applicators validate
whole patches before writing and restrict each patch to its actual pack slots.

Android remains a distinct mobile implementation. This follow-up does not add
the console expansion/minigame flows, complete household AI, platform SFX/voices,
or console save interchange. See `ports/android/README.md` for its current scope.
