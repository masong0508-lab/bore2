# All-port recovery and Android catch-up

## Intent and constraints

Continue the user's authorized recovery work across PS1, DS/DSi, Dreamcast and Android, prioritizing Android. Work starts at PR36 `d6d0a6c821e4fd86804f3736b07ceeada3b37af6`, a descendant of the complete gameplay and 127-track recovery. Preserve existing worlds, saves, graphics quality, soundtrack IDs and the PS1 8 KiB static headroom floor. Keep `main` unchanged until platform verification. Do not advertise preview functionality as full console parity.

## Findings and implementation choices

Android already calls the shared 48-activity calendar; it lacks soundtrack playback. Reuse the existing BDM2 sequence/instrument bank and implement a bounded sample mixer feeding Android AudioTrack. This keeps the same scores and instruments, loads one song at a time, and derives timing from audio samples rather than rendering frames. Rebuilding an unrelated synthesizer would change the score; prerecorded whole-song files would violate the existing music direction. The existing Java/OpenGL and native world bridge remain in place.

Expose normal tracks (original 52 plus appended public imports) and a separate 74-track archive through the Toukebox. Keep the archive accessible without making it the automatic default. Music preference keys are separate from world/save state. Pause immediately when backgrounded or audio focus is lost; release the worker and audio device on destruction. Rotation retains the existing view and player. Invalid bank/audio failures leave gameplay usable.

Dreamcast receives the same guarded candidate bank/catalog selection as PS1; both packaged bytes and compiled catalog must match. Fix the confirmed discarded analog stick values with a pure packet conversion regression test. Android renderer setup failures must return the user to the usable map and disable walking, including shader/EGL failures before the first mesh.

## Verification and boundaries

Host tests cover malformed music inputs, stable track mapping, sample/tick timing, loop progress, chunk-size independence, volume/mute, and decoded real-bank output. Android emulator tests exercise music UI, actual AudioTrack progress, pause/resume, rotation, persistence, and renderer failure recovery, alongside the existing life/visual suite. Verify the APK's bank bytes against the same candidate artifact. Build and verify Dreamcast's candidate disc, plus existing PS1 and DS recovery gates.

Preserve staged Winner vocals/backing and hidden Duck & Cover source imports; this pass does not invent a new vocal engine or silently replace them. Source/build checks are not physical-device or subjective listening proof. Broader console-only expansion mechanics remain separately identifiable rather than claimed complete because a build passes.

## Additional confirmed omissions and compatibility defect

The GitHub comparison with PR14 exposed omitted shared native Dog progression,
mastery/card handling and PPF validation. Restore the five goals using spare byte
18 of the already serialized 24-byte pack extension. Keep the historical reward
bit, require all current goals for the badge, and offer an unpaid mastery claim
without paying it twice. Validate an entire PPF before modifying the image;
derive allowed raw-sector ranges from the original disc and permit one logical
pack per patch, including its companion art/overlay slots. Keep old save sizes,
versions and established native wants events unchanged.

The first Android APK's native LOAD segments were only 4 KiB aligned. Apply both
NDK27 page-size linker flags and validate all packaged ABIs, RELRO boundaries and
ZIP offsets. Exercise API24's legacy focus path and an API35 experimental 16 KiB
image, requiring measured SDK/page values and actual native render/audio progress.
