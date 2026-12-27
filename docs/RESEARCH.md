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

### R05 · RB-003 · Stock script leads

The [read-only scan](../tools/vanilla_hits.py) inspected ordinary SCPT groups in the R01 installation. Counts are per record and per file. Records can override one another. Do not sum the files. The scan requires a compiled payload matching the declared size but searches only the accompanying source. It ignores comments, quoted text and qualified reads on other references.

| File | Script records | OnHit | OnHit Player | OnHitWith | Unqualified GetAV or GetActorValue Health inside OnHit Player |
|---|---:|---:|---:|---:|---:|
| Oblivion.esm | 2,393 | 63 | 47 | 14 | 3 |
| AltarESPMain.esp | 964 | 27 | 22 | 2 | 1 |

These patterns justify investigating the target's script context. They cannot show whether health has changed at dispatch, which override is active or whether a new plugin can observe a hit on an arbitrary actor. No script text or game assets are distributed.

### R06 · RB-003 · Empty swing control

On the standard Steam launch, a first-person sword swing in the tutorial tunnel showed blade movement and a green HUD meter without an identified target. No target health change could be attributed. This single observation rules out using that movement or meter alone as proof of a hit. It lacks a matched near miss and a landed swing. The owner's save folder was backed up separately and all seven files matched at backup time. The owner will run subsequent playtests.

### R07 · RB-003 · Local capture and review

The [recorder](../playtest/capture.cpp) uses a [single window](https://learn.microsoft.com/en-us/windows/win32/api/windows.graphics.capture.interop/nf-windows-graphics-capture-interop-igraphicscaptureiteminterop-createforwindow) with [Windows Graphics Capture](https://learn.microsoft.com/en-us/windows/apps/develop/media-authoring-processing/screen-capture). The Windows SDK supplies frame system-relative time. We compare that with the performance counter and reject incompatible timestamps. The launcher checks the reviewed shipping hash. Installed files alone cannot identify how a running game was launched.

Release CTest passed the software D3D11 texture, downsampling, JPEG encoding and paired swing controls. A separate synthetic run wrote 104 images per swing, 2,500 ms apart, with 16 ms image intervals and 1 ms polling intervals. Those values were supplied by the fixture. The [review tool](../tools/playtest.py) read all 208 files and built the comparison page. Controls cover an early click, overlapping swings, long hold, missing images, invalid times and changed game build. The actual window stream, input timing, visual markers and game performance remain untested.

### R08 · RB-003 · Candidate function ownership

The R01 shipping file contained names including `RunPawnMeleeHitDetection`, `SendMeleeHitOnPairedPawn`, `GetLastHitResult`, `GetActorValue` and `GetBoneIndex`. Name presence cannot establish a callable interface, a valid instance or the simulation owner. The packaged OBSE64 0.2.2 [UnrealObject](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64/UnrealObject.cpp) and [UnrealTypes](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64/UnrealTypes.cpp) sources identify candidate table locations. Both fall in the reviewed image's data section. The SDK could still describe stale layouts.

The [survey](../plugin/survey.cpp) checks for a consistent name pool and indexed objects, then reports matching function and class names. The isolated DLL and synthetic table tests passed, including unavailable, unrelated and changing entries. The original probe rebuilt with its prior CMake digest. Neither new live survey output nor a health transition has been observed. Try one menu-only survey, then validate the owning actor and clock before choosing an observation point. Missing candidates in a partial startup sample cannot establish infeasibility.

### R09 · RB-003 · Follow-up attacks during the first player trial

On 2026-12-26 the player reported landing roughly four or five hits to finish an encounter. The original recorder exited with `Swings too close together`. Its output directory was empty. The recording stopped before writing the in-memory pair because a follow-up arrived inside the active window or less than two seconds after the previous press. No images, actual input count, target identity or contact timing survived. This is a recording failure. The reported hit count cannot establish a damage event.

The revised recorder keeps individual press times and a shared sequence of compressed frames. The review page flags nearby presses and preserves other windows when an input is incomplete. Replaying one isolated press followed by five presses at 290–400 ms intervals within the burst yielded six selectable windows and 295 unique images. The separate isolated-pair test retained 208 images. Both runs used synthetic data. The new encoder runs during sampling, so check actual input uncertainty and image gaps on the next live attempt. The player can finish combat normally. Exclude ambiguous overlaps from damage attribution.

### R10 · RB-003 · Player-operated first-person sword encounter

On 2026-12-26 local time (2026-12-27 UTC), recorder v2 at revision `0189b29` captured the R01 Steam build at 960 × 540. The preflight inventory matched the shipping digest and listed zero native plugins. That inventory does not identify the active launch method. The player swung in a tunnel, then fought a Goblin. The recorder wrote 524 distinct image records and 27 complete press windows. Images stayed private. The previous R09 attempt has no frames to compare.

- The isolated opening press lasted 95.2 ms with a 1.5 ms polling interval. The sword was visible at the right at +173 ms and crossed the center by +439 ms. No target panel or X appeared. A green meter appeared during recovery, as in R06.
- The 26 later presses spanned +8.151 to +14.184 s. Three occurred before the first white X. The button polling intervals ranged from 1.0 to 12.5 ms across the trial. Individual attack attribution is ambiguous.
- The two sampled spans covered −244 to +1,406 ms and +7,907 to +15,591 ms. The 6.501 s gap between them has no images. Within each span, the median image gap was 16.7 ms. The largest gaps were 36.1 and 50.0 ms respectively.

The [offline measurements](../playtest/hud.cpp) use a four-stroke test at the reticle, with separate light and red thresholds. The [timeline](../tools/hud_trace.py) groups two or more consecutive matching frames. The sneak eye alone at frame 244 did not qualify. The white X over that eye at frame 263 did. The final X was red, a counterexample to a white-only test. All eight candidate flashes were followed by a smaller red strip. The Goblin panel was still visible when the strip emptied.

| First qualifying frame | X | Previous to first qualifying image (ms from initial press) | Red pixels at flash → about 500 ms later |
|---|---|---:|---:|
| 132 | White | 8,556.8–8,573.5 | 150 → 137 |
| 161 | White | 9,090.2–9,106.9 | 137 → 118 |
| 201 | White | 9,840.3–9,856.9 | 117 → 97 |
| 263 | White | 10,940.4–10,957.0 | 96 → 78 |
| 293 | White | 11,473.7–11,490.4 | 76 → 58 |
| 335 | White | 12,207.1–12,223.8 | 58 → 38 |
| 396 | White | 13,323.9–13,340.6 | 37 → 21 |
| 426 | Red | 13,857.3–13,874.0 | 21 → 0 |

Each count is the median of three images ending at the indicated sample. The later sample is the first at least 500 ms after qualification. We count pixels with red minus green above 40 in a 150-pixel strip at y = 72, gated on panel borders and label brightness. This includes trailing bar animation and clips a full bar. These are screen measurements calibrated on this trial. They cannot establish an HP amount, hit count, lethal marker semantics, limb, reaction onset or damage time. Motion blur and camera movement obscure contact and recoil. The tunnel swing and close fight also differ in distance and target posture.

**Result.** F03a verified for recording and reviewing this encounter only. The offline reader reproduced eight groups from the same images. No game files were changed by either tool. F03 remains experimental. Run the menu survey in R08 to identify candidate owners. Then compare a target-specific health transition and a visible X on a shared clock with an isolated miss, unblocked strike and block. Reject signals that refer to another actor or also fire on a miss without a health change.

### R11 · RB-003 · Menu survey preparation

The [player-run shortcut](../Survey.cmd) passed its read-only preflight on the R01 installation. Both isolated plugin contracts passed. On a temporary Windows fixture, creating a hard link was denied. Staging now uses a same-directory rename on Windows, which refused an existing destination. The test suite exercised cancellation, a failed loader, an interrupted run, new and stale reports, cleanup and preservation of unrelated or replaced files. Those tests used synthetic files and a mock launcher.

No live survey result has been collected. The next experiment is one owner-operated OBSE64 launch to the menu without loading a character. Compare fresh loader evidence with the survey status and candidate class names. A changing or invalid table prevents accepting those names. A partial snapshot can miss functions. Even a complete list cannot identify an individual hit or prove which system owns damage.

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
