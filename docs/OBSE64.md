# OBSE64 plugin contract

Target tested on 2026-12-26 with the Steam 1.512.105.0 executable and OBSE64 0.2.2. Revalidate after any game or extender update. The original [diagnostic](../plugin/README.md) uses the SDK header locally. The repository contains no extender source or binaries.

## Evidence and decisions

| Question | Source | Decision |
|---|---|---|
| Where does the loader belong? | [Upstream readme](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64_readme.txt) and R02 | Run it beside the shipping executable with Steam active. |
| What does the DLL export? | [PluginAPI.h](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64/PluginAPI.h) | C exports OBSEPlugin_Version and OBSEPlugin_Load. Metadata must be initialized in the image before loading. No preload entry is needed. |
| Which version should we accept? | [Build constants](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/cmake/versioning.cmake), [extender build](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64/CMakeLists.txt) and runtime logs | Accept 0x12000690 for the game, 0x00020020 for the extender and interface 1. Reject the editor and unknown versions. |
| What is reliable load evidence? | [Plugin manager](https://github.com/ianpatt/obse64/blob/09bdc6155032c19045feba876886465de0c71743/obse64/PluginManager.cpp) and [runs](RESEARCH.md) | Check the name-specific load attempt followed by success, initialization, data-loaded and the menu. Check binary identity separately. |

The bundled obse64_common/obse64_version.h labels a constant for patch 105 but its expression packs 102. The CMake definition uses 105. The actual runtime header and the successful DLL load confirm the CMake value on this installation. Do not silently broaden the compatible version list to accommodate the conflicting macro.

## Boundaries

The original startup probe uses no game structures, address library or gameplay hooks. It writes a Windows debug string once per loaded module on accepted initialization. The isolated test counts that signal through a test sink. The in-game test uses OBSE64's own log. Debug output and the loader's messages are distinct.

Lifecycle messages indicate initialization and form loading. They cannot directly identify an attack, resolve damage or provide skeletal transforms. See [the live trace requirements](PHASE0.md) before adding gameplay observations.

## Optional survey

The [separate survey DLL](../plugin/survey.h) declares a dependency on the reviewed game structures. It registers once for the OBSE sender and samples at the first empty data-loaded message. It checks the image timestamp and size recorded from R01. Check the full file hash before deployment. The SDK provides the candidate table offsets and field layouts. The probe reads only from its own process and calls no game functions.

The walk stops after 250,000 slots, 128 matches or a time check of 250 ms every 256 slots. This bounds the experiment, with no claim of an acceptable gameplay budget. It may miss objects or skip unsupported names. It verifies the name sentinel, array bounds, slot index, function type and class owner and rechecks each matching object. A changed table discards all candidates. The code holds no engine locks. These checks cannot prove permanent identity or a synchronized game frame.

The report is created exclusively in the existing OBSE logs directory. It includes status, counters, elapsed time and matching class/function pairs. The only deployment entry for this run is `Win64/OBSE/Plugins/RealblivionSurvey.dll`. Follow [the separate trial procedure](PHASE0.md#5-optional-metadata-survey-on-a-separate-launch).
