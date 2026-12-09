# BORE2 Android 0.40 compatibility and candidate console evidence

All four Android compatibility jobs passed, as did the candidate DS outing and PS1 stock-runtime gates. The verified source is commit `ff67ccceb963684005da2ac6c92ddd8a86fbf272`, tree `fdf1cf63158d6571e718f5f218025cf9cb39328d`, in `masong0508-lab/bore2`. The compatibility jobs ran on attempt 1 of the [normal Android run](https://github.com/masong0508-lab/bore2/actions/runs/48224574654) and the [127-track candidate run](https://github.com/masong0508-lab/bore2/actions/runs/48224574671).

## Android compatibility

| Build | API / measured page bytes | Measurement | Bank / archive | Viewport before and after orbit | Orbit changed fraction | Completed job |
| --- | --- | --- | --- | --- | --- | --- |
| Normal | 24 / 4,096 | Kernel auxv `AT_PAGESZ` | 126 / 74 | `[0,24,320,393]` | 0.7097 | [148034279004](https://github.com/masong0508-lab/bore2/actions/runs/48224574654/job/148034279004) |
| Normal | 35 / 16,384 | `getconf PAGE_SIZE` | 126 / 74 | `[0,24,320,379]` | 0.7153 | [148034278959](https://github.com/masong0508-lab/bore2/actions/runs/48224574654/job/148034278959) |
| Candidate | 24 / 4,096 | Kernel auxv `AT_PAGESZ` | 127 / 74 | `[0,24,320,393]` | 0.7103 | [148035114402](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148035114402) |
| Candidate | 35 / 16,384 | `getconf PAGE_SIZE` | 127 / 74 | `[0,24,320,379]` | 0.7095 | [148035114441](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148035114441) |

All four results say `PASS`, phase `complete`, and report `x86_64`. Each standalone device record equals the device record in the result JSON. Both API 24 auxv records independently decode to a single tag 6 with value 4,096 and a valid terminator. API 24 reports legacy audio focus. API 35 reports `AudioFocusRequest` and `runtime_16kb_pages=true`.

Initial and resumed audio samples contain nonzero output peaks and increasing sequencer and AudioTrack counters. Each job records a background pause and a foreground resume in the same process without reloading the score. The process-scoped log reproduces the result samples from the original log and shows a quiet gap before the second focus request.

| Build / API | Initial played frames | Resumed played frames | Last initial progress to renewed focus |
| --- | --- | --- | --- |
| Normal / 24 | 442,411 → 531,316 | 65,620 → 154,526 | 6.121 s |
| Normal / 35 | 799,680 → 887,644 | 84,966 → 174,930 | 5.725 s |
| Candidate / 24 | 353,505 → 441,352 | 76,204 → 165,110 | 4.754 s |
| Candidate / 35 | 800,679 → 888,644 | 81,967 → 169,932 | 5.459 s |

All four main screenshots visibly show San Boreas town square, roads, buildings, citizens and the HUD. The baseline, orbit and resumed captures each pass the color diversity check using the viewport in their UI XML. The reported orbit fractions reproduce from the baseline and orbit PNG pixels.

The completed job logs record the successful installation of each build's same-run bootstrap artifact, with matching download IDs and ZIP digests. The normal bootstrap ZIP is artifact `16247860141`, SHA-256 `bc244b19ed56cd9ec8975decd3f34e5d54a6934e25e1dd724f26637272f4d50f`. The candidate bootstrap ZIP is artifact `16247139941`, SHA-256 `d2c707c64243b2de7bbb5488070e190d2593c2b19977ac51d784983c21ab138f`. The pass JSON printed in each completed log exactly equals the corresponding uploaded JSON. Compatibility here covers emulator-native load, rendering and audio lifecycle on x86_64. Physical devices and ARM runtime performance are outside this evidence.

## Candidate console gates

### DS outings

The [DS job](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148033750931) passes all five melonDS cases at seed 1234. The final raw emulator row, frame 990, contains the completion flag and exactly matches all 40 reported case fields. Each case finds a clear sidewalk, queues with the wallet still at 100, enters the venue, pays once at the start and finishes at the expected fun value.

| Case | Funds queued → started → finished | Starting duration | Final fun |
| --- | --- | --- | --- |
| South Baking workshop | 100 → 82 → 82 | 540 | 62 |
| North Baking workshop | 100 → 82 → 82 | 540 | 62 |
| Wednesday Pastry lab | 100 → 86 → 86 | 480 | 65 |
| Tuesday Recipe swap | 100 → 95 → 95 | 420 | 68 |
| Thursday Bread lab | 100 → 88 → 88 | 480 | 66 |

The cycle also passes DS buy/save/load and job flow. The completed log verifies `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b` in the ordinary ROM and the outing replay ROM. The hash matches the downloaded candidate bank bytes and manifest.

### PS1 stock runtime

The [runtime job](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148033750939) passes with `issues=[]` in DuckStation/OpenBIOS with 2,097,152 bytes of RAM and default timing. The scripted city replay records 1,175 live frames, 5,465 live vblanks, four world-window crossings and **12.89 mean emulated FPS**. It records **one packet-overflow frame**, **19 denied packet allocations** and peak packet usage of **53,504 bytes**. The ELF `_end` symbol independently yields **18,564 bytes** of static SDK heap and CPU stack headroom.

Recomputing the temporal analysis from 225 screenshots across nine bursts reproduces zero detected flash candidates, zero local switch candidates and 168 identical adjacent captures. The five anchor images agree with their sampled frames and exceed the color-diversity threshold. The FPS is a reported measurement, with a pass gate for world-window crossings and sampled rendering. This scripted emulator result covers sampled motion and image stability. Player-input collision, flicker outside the sampled bursts and physical hardware remain unmeasured.

The runtime job logs a byte comparison of the packaged replay bank. It reports the same SHA-256 as the [PS1 full/base disc job](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148033750962) and the [Dreamcast packaging job](https://github.com/masong0508-lab/bore2/actions/runs/48224574671/job/148033750952), `6c2473dcb7f260db37e252c836f451725f2049a0bce9890851fd5eb25ba77569`. That hash matches the candidate console bank bytes and manifest.

## Artifact provenance

The six downloaded evidence ZIPs total 14,363,618 bytes. Each matches GitHub's reported archive size and SHA-256, and the 362 extracted files match the ZIP entries byte for byte.

| Downloaded evidence | Run | Artifact ID | Archive bytes | Archive SHA-256 |
| --- | --- | --- | --- | --- |
| Normal API 24 | 48224574654 | 16247731542 | 377,316 | `272b830addc0465dcf3142822fa3d4296b713cf80f454e67aca92924ecd8f0fd` |
| Normal API 35 | 48224574654 | 16246997732 | 1,371,412 | `329ff36245b45916217c8c41a635375cd6386ef4912975cb628f9bfa53e77457` |
| Candidate API 24 | 48224574671 | 16247576702 | 377,872 | `0959f5bfd483593219c99f4c75276e615403aef8058dd10921a866b0da5f602f` |
| Candidate API 35 | 48224574671 | 16247212454 | 1,471,770 | `997b18ee251965b9028e00692f8ac824415200c4712f0bf67bfdf2cfdf191866` |
| Candidate DS outing | 48224574671 | 16247985723 | 45,826 | `7746eb2e33015e0af175e574189f95db432206ac9f56888969cfee2f69dbdc83` |
| Candidate PS1 stock runtime | 48224574671 | 16246088840 | 10,719,422 | `19ca6586eee4112f203553365a18d1384d8f944ccb3ee6fc0840e90d5f60bcc6` |

The candidate release packages were checked through completed packaging logs and artifact metadata. The candidate DS ROM is artifact `16247625868`, SHA-256 `2700d58118e71570ce3db59bc5cdac82a223de2b0a927d6b76ba51fccb5ce576`. The PS1 full/base package is artifact `16247306867`, SHA-256 `d98fa62ed59888da6cd136bb14914cf29c411e0593a723485f34077f75eba9ff`. The Dreamcast package is artifact `16246218532`, SHA-256 `93ba94fb325fa34cbe1b93e588ec9e2e798287142c6c9dffa7cea91d79180c64`.

[Machine-readable verification](platform-verification.json) retains source and job identity, archive hashes, completed log hashes and relevant lines, device facts, exact progress samples and per-file checksums. The four runtime folders retain device and result JSON, baseline/orbit/resumed screenshots, UI XML and audio logs. [Console verification](candidate-console-verification.json) records the console gate and packaging details alongside retained DS and PS1 results, logs and images.
