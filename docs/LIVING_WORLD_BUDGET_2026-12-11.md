# Living world and native frame budget — 2026-12-11

## Target, not a result

The stock PS1 city replay at `c504718` reports 12.42 FPS, 1,146.95
mean CPU hblanks and 867.87 world-render hblanks. World rendering is
approximately 75.7% of that CPU scope. Halving its absolute cost would
bring it to about 433.94 hblanks, not automatically 30 FPS or below half
the new total. Making game logic the dominant workload at the previous
non-world cost would require a further reduction. Timing scopes overlap;
the actual benchmark, not percentage arithmetic, controls progress.

Measure matched camera/geometry work and the normal default-timing city
replay. Retain stock 2 MiB, 16 KiB heap/stack guard, texture and primitive
quality, near clipping, 126-track normal bank and distinct full-content
candidate. Do not use a lower population count as a rendering optimization.

## Stable world ownership

- PS1/Dreamcast already generate a real home/unit and job roster in
  `pop_new` and preserve changes to it in native saves. Traffic now chooses
  a nearby real household member's current venue or home, retaining the
  destination during legal junction choices. The stock Car stays 24 bytes.
  Greedy legal-turn preferences are not a complete road graph route.
  Reaching the destination junction ends its target; arrival parking and
  persistent off-window vehicle trips are still missing.
- New DS/DSi lives give each generated occupied home a fixed resident ID
  interval. The visual street actor slots are no longer the identities.
  A reserved high bit in the existing life-goal marker distinguishes new
  worlds from old saves; do not remap old contacts. The roster is regenerated
  from the seed, not an extra cartridge payload. Show the home coordinates
  on the contact card. The home assignment does not yet simulate every
  resident's offscreen journey.
- Android already derives each resident's home from a stable generated
  home key and maintains saved contacts, household and peer history.

## Shared render work

Door-box face topology now submits one eight-corner projection instead of
five independent four-corner projections, retaining face order, shades,
near clipping and open/closed geometry. Door presence records keep the
existing 160 slots with packed local coordinates, recovering 320 static
bytes. Test packet streams against the old renderer, not just vertex
counts. This is a candidate optimization; the full FPS gate is pending.

Further architecture: precompute immutable block/building ownership,
road graph and shared geometry at new-life generation or a stream update;
invalidate exact affected chunks on construction or edits. Use fixed
resident/vehicle identities and simulation clock independently from
render visibility. Progress offscreen schedules at coarse time boundaries,
promote only nearby actors to detailed movement, preserve their actual
destinations and travel progress. Bounded world caches must fit stock
hardware, not trade all remaining RAM for static geometry.
