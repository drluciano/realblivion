# Development backlog

**Phase 0 in progress.** Work top to bottom, one active story at a time. Split later milestones into smaller stories before starting them.

| Story | Checkpoint on 2026-12-26 | Remaining evidence |
|---|---|---|
| RB-001 | Standard Steam and extender-only launches reached the full menu after the Vortex load order correction. | Establish a disposable combat profile and capture matched frame times. |
| RB-002 | Verified on the R01 build. One successful diagnostic load, then a zero-plugin launch after removal. | Repeat after version changes. The isolated host counted the debug marker. |
| RB-003 | Active. The first encounter exposed a timing restriction. The revised recorder preserved six synthetic presses including rapid follow-ups. | Verify a player-run recording, isolate a miss and hit, then check an independent source of damage timing on that target. |
| RB-004 | The viewer supports manual image landmarks. The survey includes candidate bone and socket functions. | Establish actor and mesh identity, live transforms, timing and invalid-name controls in both views. |

See [runs R01–R09](RESEARCH.md) and the [local reproduction procedure](PHASE0.md). The owner runs all playtests. All stories after discovery remain unstarted.

## Discovery and first encounter

| ID | Story | Acceptance criteria |
|---|---|---|
| RB-001 | As a developer I can reproduce the baseline. | Record game, extender and tool versions, evidence sources, clean launch, extender-only launch, test profile and restoration plan. Missing access remains explicit. |
| RB-002 | I can load and remove a diagnostic plugin. | A repeatable build emits one recognizable startup marker per launch. Removal restores baseline without altering original files. |
| RB-003 | I can explain one vanilla attack. | Correlate observed attack, pose, impact and damage timing. Distinguish authoritative state from visual effects and mark gaps. |
| RB-004 | I can locate the blade and both ankles. | Samples identify side and time in a common frame at rest and in motion. Document unsupported poses. |
| RB-005 | As a fighter I can hit the intended ankle. | Run T1–T3 in observation mode. Compare predicted contacts to labeled trials and reject duplicate or blocked injuries. |
| RB-006 | My opponent's damaged leg changes how they move. | T4 measures a functional change on the intended actor and restores baseline after treatment. |
| RB-007 | I can read the injury from movement. | T5 shows the correct side unloading after recovery from a stumble or fall. Test setup may inject injury only for isolation. |
| RB-008 | My swing causes the whole response. | T1–T6 pass end to end without injected events, extra vanilla damage or a guaranteed knockdown. |
| RB-009 | My save retains the correct condition. | T7 verifies reload, healing, actor isolation and safe disablement on disposable saves. |

## Later player stories

| ID | Player goal | Acceptance scenario |
|---|---|---|
| RB-010 | Win a duel through positioning and timing. | Redirect during windup, observe constrained commitment, parry, counter and compare tired recovery. A wall interrupts a cut. |
| RB-020 | Adapt to equipment, injuries and skill. | Compare exposed and protected strikes, close distance, stabilize a wound, then restore function. A noncaster can recover. |
| RB-030 | Face a group capable of self-preservation. | Witnesses react to a surrender or injury. An absent actor has no privileged knowledge. Test contextual defeat, advanced reactions and persistence separately. |
| RB-040 | Learn a creature's vulnerabilities. | Contrast skeleton and human injury, verify a magical interaction and discover a useful bestiary entry. |
| RB-050 | Prepare for a journey and manage an injury. | Use immersive navigation, retrieve dropped supplies, interrupt treatment without duplication and verify only three survival needs. |
| RB-060 | Play with a controller or adjusted feedback. | Repeat the duel and inventory tasks without keyboard input. Comfort options preserve functional outcomes. |
| RB-070 | Finish the adventure safely. | Run the quest and expansion matrix, record performance against agreed budgets, verify install, upgrade and rollback. |

Use [testing](TESTING.md) for the first gate. Report partial passes and remaining uncertainty explicitly.
