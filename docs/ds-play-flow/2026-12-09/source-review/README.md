# DS play-flow source review evidence — 2026-12-09

This directory preserves completed implementation reports, behavioral regressions and host checks for the DS time, interface and play-flow pass. It is a source-review record. Final combined-ROM native acceptance, historical-save results, normal/candidate CI artifacts and the final independent review are recorded separately when complete.

## Source and results

The application source tested by all **38 maintained host workflow steps** is `a1f57ef120f181830fbf9084937a009e457624d0`. The evidence was packaged at integration head `d4bd5b725fe892126fd5d46c351850115a44d62d`; the intervening commits add native tests, documentation and workflow gates. `host-gates.json` preserves every command, exit code, time and raw-log name from the original successful run.

| Evidence | Contents |
| --- | --- |
| [Task 1 report](task-1-report.md) | Time/need settings, pause semantics, migration, saved phases and isolated implementation checks |
| [Task 2 report](task-2-report.md) | Named interfaces, household/travel/save safety, input ownership, title redraw and editor follow-up |
| [Regression logs](regression-logs.tar.gz) | Ten original RED/GREEN logs, including clock rollover, HUD speed, editor exits and actual save-readback failure |
| [Host result index](host-gates.json) | All 38 integrated host steps passed |
| [Host logs](host-logs.tar.gz) | Original `host-gates/01.log` through `38.log`; extract here to resolve the index paths |
| [Combined source review](combined-source-review.md) | Independent approval after the save, editor and social-context findings were resolved |
| [Integrated DSTEST modal log](integrated-dstest.log.gz) | 613 production input checks passed in the instrumented build configuration |
| [Provenance](provenance.json) | SHA256 hashes, exact archive-member identities and lossless screenshot pixel checks |

The reports are byte-for-byte historical copies. Their isolated branch counts and native probes describe that stage of work; the integrated result index is the authority for the completed host run. It records 156 pacing checks, 43 transition checks, 42 editor-frame checks, 139 layout checks, 613 modal checks and both save-readback failure cases, alongside the existing world/render/audio/activity regressions.

## Title redraw evidence

Both retained captures use the same existing-save route: touch Delete at `(64,174)` during frames 140–142 and capture frame 260. The old capture loses most named title rows during the confirmation message. The corrected capture retains all five rows. These are historical Task 2 probes, not final combined-build release certification.

| Before | After |
| --- | --- |
| ![Partial title during first Delete confirmation](title-toast-before.png) | ![All five title rows after redraw correction](title-toast-after.png) |

The PNGs preserve the full 256×384 dual-screen RGB pixel stream exactly. Conversion only replaces the PPM container with a lossless RGB PNG container: no crop, rescale, palette reduction or color adjustment. Each decoded PNG was compared byte-for-byte with its original PPM pixel stream. Provenance includes original PPM hashes, raw RGB hashes, output PNG hashes and the same five-row bright-pixel measurements used by the maintained native gate. The earlier capture's exact ROM/source identity was not retained; the corrected capture's ROM and ELF hashes are recorded. This limit is explicit rather than attributing either image to the frozen integration head.

SDK builds, ROMs, RAM dumps, old layout probes and duplicated native outputs are deliberately omitted. The original reports may refer to those temporary paths; they are not dependencies of this compact record. No final native, CI, physical DS or enhanced DSi pass is asserted here.

The detailed Task 1 and preliminary Task 2 review files are retained as historical records; the combined source review supersedes their open game-code findings. Review and raw execution timestamps use UTC. The release directory date uses America/Chicago. Local implementation commit IDs identify the reviewed checkpoints; publication records separately identify the remote source commit.
