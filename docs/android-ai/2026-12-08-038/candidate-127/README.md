# Separate 127-track candidate

[Run 48122890375](https://github.com/masong0508-lab/bore2/actions/runs/48122890375) passed all nine jobs on source `b819c882473cc41013aa77761b32aea0df610285`. Its installed Android APK has SHA-256 `382d5fcef0ece74adf6c6a2dd56ffd3df68f55dcd0a769c71e30d68be6407642`; it is separate from the delivered normal 126-track APK.

The render artifact `16198292506` has SHA-256 `ab300358654fcddd174acb26d41954f9ecb0d087e305a0f6fddf58baf522921f`. The controller verified this archive and all 98 fixture source hashes. The continuity result is a real native pass, with WALK replaced by TALK at 683 ms and a single arrival at 961 ms. [Continuity result](continuity-results.json) · [Source fixture](continuity-fixture.json) · [127-track music result](music-results.json)

The complete candidate matrix also passed native bank validation, DS, Dreamcast and PS1 builds, stock-RAM PS1 runtime, and both Android API compatibility checks. See the [terminal workflow record](../ci-candidate-127.json).
