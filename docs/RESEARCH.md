# Technical discovery

**Starting evidence:** The owner reports OBSE64 is installed. No local executable, build pairing, SDK, runtime behavior or engine boundary has been verified for this project.

## Investigation order

| Probe | Question and experiment | Evidence to preserve |
|---|---|---|
| F01 | Identify game distribution, version, extender build, compatible headers, toolchain and launch method. Establish a clean session, then an extender-only session. | Version pair, source references, sanitized startup evidence and baseline frame times |
| F02 | Can an original minimal plugin load and log once without gameplay changes? Disable it and repeat. | Build recipe, load marker, rollback manifest |
| F03 | Which parts of the legacy simulation and Unreal presentation own actor identity, damage, timing and pose? Correlate one vanilla swing across available observations. | Ordered timeline, coordinate conventions, authority and uncertainty |
| F04 | Can we observe both weapon endpoints and sided leg landmarks at adequate cadence? Compare poses at rest, during motion and in both views. | Synchronized samples, transform checks and gaps |
| F05 | Can available collision data distinguish region, occlusion and near misses? Compare native contact information with independently sampled geometry. | Labeled trials, false positives, missed hits and duplicate events |
| F06 | Can one actor's mobility change and recover independently? Test a reversible, temporary modifier in isolation. | Travel times, unaffected control actor, reset and unload results |
| F07 | Can motion reflect sided injury without desynchronizing the body? Test vanilla reactions, procedural adjustments and authored alternatives separately. | Capture of recovery, blending, sliding and camera effects |
| F08 | Can a condition survive legitimate save/load and clear safely? Check identity changes, actor reuse and quest transitions. | Round-trip and rollback results |
| F09 | Can we express directional actions, AI observations, camera control and UI safely? Split by subsystem before testing. | Device traces, visibility controls, UI state and restored defaults |

## Method

Prefer version-matched primary documentation, headers and reproducible local observations. Record source links, revision and date. Separate what a source states from what was observed. Investigate existing capabilities without importing other mods. Use controlled single-variable comparisons and repeat failures before drawing conclusions.

If native hit data lacks location, test whether synchronized pose samples support swept geometry. If only coarse body regions are available, report the precision loss. A manually triggered limp can test presentation but cannot validate weapon contact.

## Evidence entry template

Copy per run. Link it from [feasibility](FEASIBILITY.md) and the [backlog](BACKLOG.md).

- Run ID, date, story, probe and hypothesis
- Build pair, revision, relevant settings and sources
- Setup, baseline, steps, expected behavior and observed behavior
- Sanitized artifact reference, sample count, variability and counterexample
- Interpretation, alternatives tested, unresolved dependency and next experiment
- Disable and restore result, reviewer and proposed status
