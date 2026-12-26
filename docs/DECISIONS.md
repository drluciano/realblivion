# Decision record

Baseline agreed during design discovery on 2026-12-26. These are creative decisions. See [feasibility](FEASIBILITY.md) for evidence of implementation.

| ID | Settled direction | Consequence |
|---|---|---|
| D01 | First-person, skill-driven combat with RPG modifiers | Physical contact counts. Level alone cannot negate a clean hit. |
| D02 | Directional attacks and defense with constrained manipulation | Include collision, timing, momentum, force transfer and counterplay. |
| D03 | Layered anatomy for player and NPCs | Injuries alter function and animation. All nonfatal player disabilities must be reversible. |
| D04 | Stabilization and recovery are separate | Mundane care, alchemy, Restoration and healers serve different needs. |
| D05 | Coverage, material, condition and angle govern protection | Investigate visible geometry first. Evaluate region maps as a fallback. |
| D06 | Exertion, local fatigue, exhaustion and conditioning | Movement, balance and close combat share physical state. |
| D07 | Tactical, psychological AI with persistent memories | Perception gates decisions. Surrender and retreat are meaningful. |
| D08 | Player execution plus character mastery | Proficiency changes control, efficiency and technique. |
| D09 | Interactive magic and species-specific physiology | Include a knowledge-based bestiary. |
| D10 | Embodied camera, contextual HUD and immersive navigation | Comfort and accessibility remain configurable. |
| D11 | Physical inventory and real-time access | Location, volume, weight and time affect access. |
| D12 | Traditional survival only | Hunger, thirst and sleep. Exclude hygiene, camping, detailed metabolism, exposure and disease simulation. |
| D13 | Contextual defeat and quest protection | Distinguish unconsciousness, surrender and death. Preserve scripted outcomes. |
| D14 | Original implementation on vanilla and OBSE64 | No dependency on other mods. Research existing capabilities without importing implementations. |
| D15 | Modular core and one installation | Configurable modules, procedural-first animation and independent input actions. Mouse and keyboard first. |
| D16 | Autonomous, risk-driven delivery | Discovery, ankle experiment, then duel. Owner approval for permanent compromises. |

## Open choices

| Question | Working proposal | Decide when |
|---|---|---|
| Inventory layout | Compare spatial grid and categorized storage using the same retrieval tasks. | Before inventory UI |
| Advanced technique access | Test basic moves from the start and advanced instruction through practice, books or trainers. | Before progression tuning |
| Exact bindings and targeting | Try the [control sketch](GDD.md) with and without soft targeting. | Duel prototype |
| Injury fidelity | Compare authored reactions and procedural control against the same observable criteria. | Ankle experiment |
| Defeat details | Evaluate optional permadeath, rescue frequency and loss limits separately. | Before defeat integration |
| Performance targets | Measure baseline costs before proposing numerical budgets. | Discovery |

For a change, append the date, affected ID, evidence, alternatives, owner decision and superseded behavior. Preserve rejected options where they explain the boundary.
