# Feasibility matrix

A design decision establishes intent only. [Runs R01–R11 and probe procedures](RESEARCH.md) and [acceptance tests](TESTING.md) define the evidence. Initial review on 2026-12-26.

| ID | Capability | Status | Story | Evidence needed next |
|---|---|---|---|---|
| F01 | OBSE64 initialization through data-loaded | Verified | RB-001 | R01–R02, Steam 1.512.105.0 with OBSE64 0.2.2, message 2 after correcting the load order |
| F01b | Standard Steam launch to full menu | Verified | RB-001 | R02, standard launch left the extender log unchanged |
| F01c | Matched gameplay frame times | Blocked | RB-001 | R02, needs an isolated test scene and working frame capture |
| F02 | Original plugin load and removal | Verified | RB-002 | R03, one successful in-game load followed by a zero-plugin launch. Both reached the menu. |
| F03 | Runtime authority and timing | Experimental | RB-003 | R04–R08 and R10. Visible bar changes lack independent actor state. Verify a source of damage timing and check blocked strikes. |
| F03a | Owner-operated visual trace | Verified | RB-003 | R10, 2026-12-26 local. Recorder v2 preserved 27 press windows and 524 images on the R01 build. HUD measurements apply only to this 960 × 540 trial. |
| F04 | Blade and limb tracking | Experimental | RB-004 | R04 and R08, validate mesh identity, timing, sided transforms and invalid bone control. Image points provide a visual reference only. |
| F05 | Contact localization | Unknown | RB-005 | Labeled hits, misses and obstructions |
| F06 | Functional injury | Unknown | RB-006 | Sided movement comparison and reset |
| F07 | Reaction and recovery motion | Unknown | RB-007 | Visible limp after initial reaction |
| F08 | Durable state and actor identity | Unknown | RB-009 | Save isolation and restoration |
| F09 | Input, perception, camera and UI | Unknown | RB-010 | Separate subsystem probes |
| F10 | Active ragdoll and physical dismemberment | Unknown | RB-030 | Independent reversible experiments |
| F11 | Model-based armor coverage | Unknown | RB-020 | Exposed versus protected geometry |
| F12 | Quest and expansion interoperability | Unknown | RB-070 | Scripted scenario results |

## Status rules

- **Unknown** — No adequate investigation yet.
- **Experimental** — A concrete hypothesis has a planned or active test.
- **Feasible** — Technical evidence supports a route. Gameplay confirmation remains outstanding.
- **Verified** — Reproduced in-game with linked build, procedure and result. Limit the claim to the tested conditions.
- **Blocked** — A named dependency prevents the next observation. Record the unblock condition.
- **Infeasible** — Evidence rules out the specified requirement under documented constraints after reasonable alternatives. Preserve the requirement for reconsideration.

Split broad rows before promoting individual capabilities. Record run IDs and dates for transitions. Recheck after version changes. Scope reductions require owner approval regardless of status.
