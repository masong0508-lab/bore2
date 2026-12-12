# Native traffic continuity candidate

Parent: c0084cf77187ffef5e1fd9d74518659285d5f7da. Main and legacy transfer untouched.

Prior candidate PS1 disc build and stream-motion QA passed. World-coherence run 48929364991 stopped before traffic tests at an atlas TexRef missing-field-initializers error. Initialize the whole texture reference to zero rather than weakening the strict compiler flags.

This follow-up retains eligible destination-bearing cars in existing 24-byte slots when they leave detailed simulation. A spare bit represents dormancy. Advance an eligible straight segment every eight vblanks, validate both lane gates (loaded floor or conservative generator road strip), and pause before a junction or uncertain geometry. On returning to the active window require a real lane and a clear pose before reactivation. Retain absolute coordinates, fraction, type, color and target; do not count dormant cars against local density. If all slots are occupied, reclaim only an oldest dormant slot after a valid spawn. Traffic-off clears dormant slots; new/load clear remains unchanged.

Portable helper checked locally with ASan/UBSan: 14,400 lane gate cases and 109,963 movement cases passed. Real host fixture adds blocked-lane and rebase assertions; native build and integration checks are pending.

Limitations: coarse journeys pause at junctions and uncertain/edited geometry; no full-world route graph, destination parking, identity across saving/loading, or indoor simulation yet. Slot pressure may evict dormant cars. Exact FPS and stock memory gate pending. No DS/Android implementation in this candidate. Do not promote until all applicable verification gates pass.
