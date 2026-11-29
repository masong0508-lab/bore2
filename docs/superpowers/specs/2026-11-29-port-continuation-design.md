# Port continuation: scheduled life and reliable presentation

Start from freshly fetched `main` at `61f07242729de4c63eaa87aef06678c889dab193`.
The user authorizes verified fast-forward pushes directly to `main`. The prior
soundtrack recovery remains the baseline; this pass does not restart it.

## Scope and decisions

Android gains a short Wait action using the existing game clock. The player can
wait 15, 30 or 60 minutes without gaining rest, skill, cash or relationship
rewards. An upcoming meetup at the current venue can offer a bounded wait to
its start, so the existing 30-minute arrival window is usable without walking
in circles. Waiting advances ordinary schedule, household and rent accounting,
and food/energy costs use clock boundaries so splitting a wait cannot avoid
them. Canceling the dialog changes nothing. Existing movement guards apply.

Android's renderer already recovers from thrown setup errors. GLSurfaceView can
also reject an EGL surface silently, without calling the app renderer. Add a
bounded, lifecycle-scoped first-frame deadline, canceled while hidden, paused
or detached and completed only by an actual frame of the current surface
generation. A missing frame uses the existing single map-fallback path and
window-draw completion guard. A debug-only rejected EGL surface exercises the
real framework failure path. Slow scene generation must not be confused with
failure to draw the initial clear frame.

Dreamcast Build Mode should describe the actual controller: both triggers plus
D-pad Right select a floor; Square maps to X; B clears an active room corner;
START exits an active room operation. Compact storey hints and two balanced
rows must fit the existing 304-pixel safe width in every shipped font. PS1
retains its controller names and also benefits from corrected overflowing rows.
DS has its own UI and will retain its existing controls.

The Android music test must require fresh, positive audio progress after Play
and after rotation. A retained pre-action log entry must never satisfy those
checks. Use rendered-frame continuity across AudioTrack flushes, keep full
process-scoped failure checks, and require the backgrounded app to retain its
PID before the intentional cold restart.

## Preservation and acceptance

- Keep existing world generations, saved progress and established save keys.
- Retain all soundtrack IDs and both supported bank sizes: normal builds 126,
  separate full-content builds 127 including appended Duck & Cover ID126.
- Preserve the complete gameplay ancestry and staged imports.
- Keep the PS1 static-headroom floor of 8192 bytes and existing native gates.
- Verify host regressions first, then inspect the exact pushed commit's Android
  runtime and all-port build results; verify native Dreamcast screenshots for
  the changed hints. Deliver current successful binaries with their provenance.
- Emulator checks are not physical-phone or console testing. Android remains
  a mobile implementation with identified console-only features outstanding.
