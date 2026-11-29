# November 28 soundtrack regression recovery
The earlier 73-track audio-only candidate came from the November 25 `main` at `15b4520`, before the complete gameplay line. The recovery starts at `9b9021b99e60c226a8b084d7269cd70d2f0e177e`, a descendant of the November 27 `599bbd9` checkpoint and life-pacing branch. The original branches and disc images retain their provenance.
- Full baseline: 52 original IDs plus 74 contextual arrangements (including all 54 calendar arrangements); existing world, venue, terrain, life and DS fixes retained by ancestry.
- Candidate: append Duck & Cover at ID 126; 127 total, the maximum of the existing one-sector PS1 directory. DS directory capacity 12288 bytes already fits 127 entries. The public jukebox has 53 slots, archive still 74; no renumbering. Keep original nonstreamed sequencer.
- Compare every existing title and artist and exact bytes for every contextual slot on both formats. Eight fixed DJ source slots are deliberately retained unchanged; their newer versions need a separate excerpt and SPU-memory audit. Audio branch and artifacts remain intact. Other failed conversions retain old versions and are reported.
- Winner's backing and 56 vocal phrases and hidden Duck & Cover original remain in staged assets, not claimed playable; expanding the bank beyond 127 requires a separately tested multi-sector index format. No streaming soundtrack substitution.
- Full existing normal build workflows remain; candidate workflow requires pinned gameplay ancestry, strict bank checks, full PS1 disc and packs, and DS build/flow. Do not label as release until exact-head native builds, visual replay, stock memory, save/load, DJ, archive and listening checks pass. Dreamcast default remains full 126-track bank; port candidate needs separate native check. Android has no native music parity at this revision.

Follow-up: Superstar's 25 song role maps are also guarded. Decode original and refreshed packed notes; require identical note-on row/channel/instrument/note, timing and ordered pattern lengths for band songs. On mismatch, retain the original in both candidates and record why. The two uploaded CHDs, independently decoded with all hunk CRCs and logical SHA-1 verified, show changed score mappings at IDs 31, 48 and 50; the other 22 band signatures matched. The new workflow also extracts the selected music bank from the actual PS1 raw CD filesystem, checks CHD logical hash against the raw CD, and verifies the DS appended bank using the ROM's patched marker. Prior first integration bank generation passed; exact latest head still requires CI and listening.

## All-port follow-up (PR37)

The Android and Dreamcast limitations above describe the earlier recovery
checkpoint. PR37 adds Android sequenced playback and guarded Dreamcast candidate
selection, with all four platforms consuming one preserved 127-entry catalog.
Android keeps normal IDs 0–51 and 126 accessible separately from archive IDs
52–125. The default builds still use the complete 126-entry original catalog.

At `fa8204e71d4bbfa76d98d9bf27d90a4bd67906f0`, the native bank job, PS1 full/base
images and stock-RAM runtime, DS ROM and save/load flow, Dreamcast disc and PS1
build-isolation check, and Android APK assembly all passed in Actions. The PS1
runtime recorded 1,156 live frames, five crossings and 12.85 mean emulated FPS;
two packet-overflow frames and 22 denied allocations remain documented.
Retail DS touch/button navigation selected archive52 and Duck & Cover126 and
produced sustained nonzero sampled output. A separate instrumented Dreamcast
new-save VMU round trip restored world state, options and story progress. These
are emulator observations, not physical-hardware or old-save migration proof.

The follow-up also restores omitted PR14 Dog/mastery/card additions and stricter
PPF validation. Both applicators passed all 12 current delivered packs separately
and 14 combined orders against the matching fa8204e base/full images. The new
Android native-library gate reproduced 4 KiB alignment in the first APK; the
follow-up builds with 16 KiB LOAD/RELRO alignment and checks actual APK offsets.
API24 and API35/16 KiB runtime jobs supplement the full API30 suite. Exact-head
results and downloadable candidates are recorded in PR37; earlier build success
does not substitute for the final commit's gates.

## Main integration

| Work | Disposition |
| --- | --- |
| [PR25](https://github.com/masong0508-lab/bore2/pull/25) through [PR33](https://github.com/masong0508-lab/bore2/pull/33), [PR35](https://github.com/masong0508-lab/bore2/pull/35) through [PR37](https://github.com/masong0508-lab/bore2/pull/37) | The `771f274` lineage includes these exact heads and the intervening Android and native improvements. |
| [PR14](https://github.com/masong0508-lab/bore2/pull/14) | `1def46b` carries forward the pack progression, mastery, shelf safety, and patch validation. Current DS geometry checks cover the 13×13 floor and checker-lawn cases. |
| [PR15](https://github.com/masong0508-lab/bore2/pull/15) | `7fad39f` carries the house clipping, stream handoff, upper-storey shape and LOD material changes into the living-calendar build. |
| [PR16](https://github.com/masong0508-lab/bore2/pull/16) | `b744d46` supplies the matte PS1 and Dreamcast presentation, Dreamcast physical controls, and native save and visual checks. The integration uses the newer analog pad packets and in-game achievement notices, and extends the current DS atlas with two static views alongside the four temporal windows. |
| [PR34](https://github.com/masong0508-lab/bore2/pull/34#issuecomment-7247603770) | The withdrawn 73-track build dropped all 54 calendar arrangements. Its source stays available on the original branch. The complete 127-track candidate comes from PR35–37. |

The `ps1-toolchain`, `dc-toolchain`, and `ds-toolchain` refs provide prebuilt
tools that the workflows fetch as needed. The older `stage2-wip`, `wip-arcade`,
`wip-ds-fight`, and `wip-gotchi` refs preserve unfinished work. Later work merged
through PR1–13 and PR17–24 already reached `main`, including squash merges and
equivalent milestone commits.

Direct `main` pushes that touch build inputs now run the full-content candidate
workflow alongside the default builds. Its stock-RAM replay and packaged-bank
checks apply to the commit under test.
