# Implementation decisions

Ruling: Continue directly through reviewed fast-forward publication to main — the user's continuation and repository AGENTS.md already authorize this workflow — an incorrect scope choice would require a follow-up revert, so publication is gated by review and CI.

Ruling: Use the freshly restored isolated checkout and parallel workers with exclusive files — there is no other uncommitted user work and proactive delegation is required — a missed shared-file edit would need integration rework; root reserves MainActivity lifecycle and workflow changes until workers finish.

Ruling: Limit this pass to movement and conversation continuity; leave hotel attendance and roster reseating for a dedicated design — both are real but have different admission/physical-presence consequences — those two existing visual/reward issues remain until a later pass.
