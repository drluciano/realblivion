# Technical discovery

## Phase 0 observations · 2026-12-26

Follow [the reproduction procedure](PHASE0.md). Times below are UTC. Keep raw logs private. These entries deliberately separate the installed game, extender initialization, isolated host and in-game probe.

### R01 · RB-001 · Steam and toolchain

The local Steam manifest identifies app 2623190 and build 19115871. The shipping executable contains the release string 1.512.105.0. Windows fixed file version metadata reports 5.3.2.0, so using that field as the game patch would select the wrong target. The extender loader independently identified the Steam executable and product string 1.512.105.0. The shipping SHA-256 remained `b7be7e6ebe9424f6fdf274f5e7a59372de103e043ab5b66c60e021c0c89df457` across the inventory checks.

The original installation scan found the OBSE64 0.2.2 package in a mod manager download cache, with neither runtime file beside the shipping executable. The package includes the matching PluginAPI.h in the source archive. Build tools present on this workstation were MSVC 19.51.36256 x64, Windows SDK 10.0.26100.0, CMake 4.3.1-msvc1, Ninja 1.13.2 and Python 3.15.1. No SDK or game files belong in version control.

### R02 · RB-001 · Extender and standard launcher controls

At 20:53:34 the loader started from a mod manager staging directory and reported a missing shipping executable. After deployment beside the shipping executable, the runtime logs at **20:54:19** and **20:55:11** each recorded OBSE64 0.2.2, packed runtime 12000690, the Win64/OBSE/Plugins directory, zero plugins and completed initialization. The loader's own header reports 0.2.0, so the runtime log is the version source.

**Both launches crashed.** Unreal reports showed the same read access violation on OblivionThread after nine and seven seconds. Neither trace reached message 2 (data loaded). No Realblivion plugin was present. Comparing inventories identified a change in the separate game data load order. Vortex had placed Oblivion.esm after every active ESP. The original installation listed the master first.

After backing up the generated list, we used Vortex's Reset Plugins File action. This restored the original relative order of installed active files, including Oblivion.esm first. A repeat with the same OBSE64 loader at **21:02:40** reached message 2 and generated no new crash report. This strongly implicates load order. We did not intentionally recreate the broken order. The corrected Vortex file is not byte-identical to the original Steam list.

The owner confirmed the main menu after the reset. We independently observed the full menu during the extender-only rollback in R03. After that run we launched the standard Steam executable with the extender files still installed. We advanced past the title prompt, observed the full menu and exited without loading a save. The OBSE64 log hash remained unchanged through the standard launch. No new crash report appeared.

These checks establish startup on this installation. A separate combat test profile and matched frame-time measurements remain open. The installed PresentMon utility returned 1 without frames in this session.

### R03 · RB-002 · Diagnostic build, in-game load and removal

An original x64 probe built against the packaged header passed the isolated host exercise, including incompatible inputs, repeated loading, a single marker at the test sink, DLL metadata, entry point and unload. CTest passed 1/1. The direct MSVC trial binary SHA-256 is `a7a9cf45ec2f625ad7744a092ddeddc88e75416aa6f79822efda15fa9611be22`. A fresh build can have a different hash. Compare the deployed copy to its actual source file.

Independent CMake Release builds produced SHA-256 `2bd03f69c4364efcd891069a61d1a5d3baff255637f509735c6e82249136f31a`. A clean configure using default Debug compiler checks failed with MSVC C1902. Configuring those checks for Release as in the [build instructions](../plugin/README.md) reproduced the same DLL hash and passed CTest. The read-only [checker](../tools/phase0.py) passed six synthetic tests covering inventory, master order, plugin mismatch, rollback and log controls. It requires message 2 in addition to initialization.

| Launch time (UTC) | Installed diagnostic | Observation after exit |
|---|---|---|
| 21:10:29 | One copy of the direct MSVC trial DLL with matching hash | OBSE64 scanned the probe, logged one load attempt and one successful load of version 1 with handle 1, completed initialization and dispatched message 2. The probe check passed. |
| 21:12:15 | Removed the trial copy and its newly created empty directories, retained OBSE64 | The inventory showed zero plugin DLLs. The new log reached message 2 with no reference to the probe. The rollback check passed. |

Both runs reached the full main menu and exited without opening a save. The shipping executable hash matched R01. We counted the plugin's own debug marker in the isolated host only. In-game evidence comes from OBSE64's load log and the visible menu. One deployment and one removal establish the lifecycle on this build only.

### R04 · RB-003 and RB-004 · Static evidence only

Reviewed the bundled source against the [upstream OBSE64 tree](https://github.com/ianpatt/obse64/tree/09bdc6155032c19045feba876886465de0c71743/obse64). Treat this as a list of investigation leads, not a set of production bindings.

| Observation | Implication for the next experiment |
|---|---|
| PluginAPI.h lists messaging and trampoline interfaces. Its lifecycle messages cover post-load, post-post-load and data-loaded. Hooks_Data.cpp dispatches data-loaded on completion of form loading. | None of these constitutes an attack, hit or animation callback. Identify a safe observation point before attempting a swing trace. |
| GameForms.h describes reference IDs and weapon speed, reach and attack damage. GameObjects.h describes a reference's position, rotation, scale and node. | Form data can describe the weapon. Root motion alone cannot identify an ankle or establish contact timing. |
| AltarSync.h describes a dynamic form map. UnrealObject.h describes object relationships. The SDK declarations reviewed do not establish a valid actor-to-live-mesh mapping or its lifetime. | Validate the target identity across motion, camera changes, unload and reload before collecting pose samples. Never assume the map covers every actor. |
| [Epic's UE 5.3 skinned mesh documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/SkinnedMeshComponent?application_version=5.3) describes a component-transform fallback for an unknown bone name. | Include a deliberately invalid bone as a negative control. Require independent name/index validation before accepting a position. This describes engine semantics only. No Python runtime or equivalent game binding is assumed. |

No combat event, authoritative damage transition, per-frame sampling path or anatomical landmark has been demonstrated. The next test pairs a miss and hit in [the trace protocol](PHASE0.md) on a disposable profile. If the same signal appears for both swings, it cannot establish damage by itself.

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
