# Targeted queued-touch calibration review

Independent reviewer `/root/android38_native_review` approved the two-file test correction after examining normal API 30 run 48120371692 and the source diff. Actual touch delivery during the same transit replaces the invalid dialog-focus latency estimate. The driver targets the last interior cell using a 560–800 ms expected painted interval, aiming at 680 ms.

The test requires queued WALK to player cell 170 followed by TALK to resident 27329001, the actual painted target cell, exactly five marker-scoped events, one arrival and TALK-only dispatch. The 960 ms active movement bound, full save/cancel checks and source/APK provenance remain. No application, pause-case or social-case code changed.

The reviewer noted a conservative deadline: if the first tap observation arrives after the planned midpoint send, the helper fails even when part of the expected visible interval remains. The observed 115 ms touch offset has ample room on the three-edge path. There is no retry or inferred TALK result.

Controller verification: all six permanent Python tests passed. The post-commit generated fixture contains 98 source inputs and `tested_sources_modified=false` at local commit `a61ee810dfff7a8a1276714f413352b748b251da`. Remote publication `b819c882473cc41013aa77761b32aea0df610285` has exactly the same tree, `9e8128013bc3a28d3b312774ab9feddb001a64a4`. Fresh installed-APK execution is the remaining release gate at the time of this review.
