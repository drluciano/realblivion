# Verification plan

Start with the [Phase 0 runbook](PHASE0.md). Its startup and isolated host checks do not exercise the following gameplay tests.

## Discovery controls

The owner plays the game. The developer builds the diagnostics and reviews the resulting local artifacts. Keep each trial tied to a single build, camera, weapon and target. Mark an obstructed or interrupted attempt inconclusive. Record the interval from the last frame without an event to its first visible frame. Include the input polling interval and largest image gap. Avoid assigning exact subframe times.

| Trial | What would disprove the interpretation? |
|---|---|
| Deliberate miss then one landed hit | The proposed damage signal also fires on the miss, refers to another actor or cannot distinguish a block. |
| Survey at the menu | Invalid table, changed identity or no supported owner. Preserve the result and recheck the SDK mapping. A partial snapshot cannot rule out a function. |
| Survey shortcut | Cancellation stages a file, a conflict overwrites a DLL, a stale report passes or cleanup removes an unrelated file. Interrupt a synthetic trial and confirm recovery never relaunches. |
| Sided pose | A missing landmark resolves to the root, the sides swap on a camera turn, or frames refer to different actors or times. |
| Rapid follow-ups | A later click discards the initial miss, makes the window look isolated, or gets counted as a hit without a visible swing. |
| Offline HUD review | A lone bright sample becomes a flash, one flash is counted per overlapping press, the sneak eye alone qualifies, or missing images and a hidden bar read as zero. Recheck the red and white strokes separately. |
| Capture off | Before F8 and after cancellation there should be no saved images. Losing focus during capture discards the run. |

## Controlled ankle test

Use a separate profile, disposable pre-fight save, level ground, one player, one nonessential bandit and two swords. Fix starting position, stance, weapon, protection and condition unless varying that factor. Record versions, configuration, camera, build revision and trial ID. Establish baseline walk time over a marked route and capture uninjured gait. Reload between independent trials.

Observe the target's anatomical left and right from its own perspective. Log attack ID, ordered contacts, region, side, time, condition change, balance event and recovery. Capture footage or synchronized observations where available. Mark missing data.

| Test | Action | Required result |
|---|---|---|
| T1 · Miss | Pass the blade just outside either ankle. | No injury, stumble or movement penalty from the missed swing. |
| T2 · Localization | Repeat comparable left and right strikes, then strike a forearm. | Only the contacted region changes directly. Mirrored hits swap the impaired leg. The forearm control produces no ankle injury. |
| T3 · Ordering | Interpose a solid obstacle. Separately hold one valid contact over multiple samples. | A stopped blade does not wound through the obstacle. One continuous hit produces one injury transaction. |
| T4 · Function | Compare the same route and push-off before injury, after the immediate reaction and after repair. | Impairment exceeds observed baseline variation. A control actor remains unaffected. Treatment restores the baseline range. |
| T5 · Motion | Compare stable and overextended stances. Observe after the stagger or rise. | Reaction reflects support and force. Demonstrate a destabilizing hit with a fall and subsequent sided limp, plus a case without a fall. |
| T6 · Integration | Repeat from real player input with all diagnostic injection disabled. | Trace the blade through contact, injury, balance and altered pursuit. No duplicated health loss or hard-coded target response. |
| T7 · Persistence | Save injured, reload, heal, revisit the actor, load a separate clean save and disable the module using its rollback procedure. | State belongs to the right actor and save. No residual movement override after repair or safe disablement. |

Repeat trials across frame rates and record counts, failures and exceptions. For the initial pilot try five runs per condition, then revise sample size based on variance. This is a proposed sampling plan. A single convincing clip cannot establish reliability.

## Evidence levels

- **Build** — Record toolchain and output. This proves compilation only.
- **Automated** — Test transform conversion, contact ordering, deduplication, condition transitions and serialization against fixtures.
- **In-game** — Report the scene, action, observed behavior, repeat count and capture reference. Distinguish diagnostic injection from an end-to-end run.
- **Owner review** — Evaluate feel, responsiveness, readability, comfort and any proposed loss of fidelity.

## Regression checks

- Compare vanilla, extender-only, diagnostic and feature-enabled sessions. Record frame-time distribution, active actors, memory growth and logging overhead under matched conditions. Agree on budgets before enforcing them.
- Repeat with features disabled, interrupted actions, actor unload, save/load, unsupported data and original bindings. Verify no item duplication or permanent player impairment.
- Test essential escorts, scripted deaths, arrests, Arena duels, guild progression, transformations and key main quest encounters. Track Shivering Isles and Knights of the Nine separately. A smoke test cannot establish full quest compatibility.
- Verify restoration using only the mod-owned manifest. Never experiment on the player's primary save.

Record results in [research](RESEARCH.md) and link the relevant [matrix](FEASIBILITY.md) entries. T1–T7 remain pending.
