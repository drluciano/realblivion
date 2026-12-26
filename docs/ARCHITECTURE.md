# Proposed architecture

One installation, configurable gameplay modules and a shared core. These are responsibility boundaries. No engine interfaces, callbacks or storage formats have been verified.

## First slice

```mermaid
flowchart TD
    A[Input intent] --> B[Attack state]
    B --> C[Contact resolver]
    D[Observed poses and equipment] --> C
    C --> E[Protection and injury]
    E --> F[Actor condition]
    F --> G[Movement and balance]
    F --> H[AI capabilities]
    F --> I[Animation and feedback]
    G --> I
```

Keep observed engine state separate from gameplay decisions. Identify which runtime owns damage, pose, movement and presentation before choosing integration points. Read-only probes come first. Build only the path needed by the current story.

| Boundary | Proposed responsibility | Failure behavior |
|---|---|---|
| Engine adapter | Translate available actor, pose, time and equipment data. Validate lifetimes. | Skip unsupported observations and retain vanilla behavior. |
| Input and combat | Translate devices into actions. Track preparation, commitment, contact and recovery. | Preserve menus, interaction and ordinary controls. |
| Contact | Order intersections, report region, side, direction, protection and uncertainty. | Mark ambiguous hits unknown. Never guess a limb. |
| Condition | Own injuries, exertion, healing and effective capabilities per actor. | Avoid partial updates and double damage. |
| Consumers | Movement, AI, camera, animation and HUD read the same condition. | Clear overrides when inactive. |
| Persistence | Version durable state and resolve identity on load. | Ignore invalid records safely and report the mismatch. |

## Proposed ankle transaction

1. Associate an attack identifier with timestamped blade and target samples in a common frame. Test sweeping between samples for fast motion.
2. Choose the earliest valid intersection. A prior wall contact can prevent an ankle hit. Deduplicate continuous contact for the same attack and target while permitting a new swing.
3. Resolve protection and a sided injury once. Decide how vanilla damage is preserved or replaced before writing health. In observation mode never apply extra damage.
4. Derive support capacity, push-off and balance from condition. Movement owns actual displacement. Animation represents that result. AI may respond only to its own condition and perceptible cues.
5. Remove temporary reactions independently of persistent injuries. On healing, clear only the resolved impairment. On actor unload discard transient references.

## Growth rules

- Add species profiles, equipment, spells and inventory as inputs to common rules. Keep quest protection ahead of irreversible effects.
- Keep controller bindings outside simulation. Make presentation options independent of damage and movement.
- Declare module dependencies. If injury tracking is off, consumers should receive neutral capability values. Test toggles during combat and after loading.
- Store only durable values against verified stable identifiers. Never serialize transient pointers or assume cross-save identity. Prototype migration and rollback on disposable saves.
- Capture baseline frame times, actor counts, sampling cost and log volume. Restrict expensive sampling to relevant actors and active windows. Measure before optimizing or setting limits.
