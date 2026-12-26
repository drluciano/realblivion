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

The diagnostic uses no game structures, address library or gameplay hooks. It writes a Windows debug string once per loaded module on accepted initialization. The isolated test counts that signal through a test sink. The in-game test uses OBSE64's own log. Debug output and the loader's messages are distinct.

Lifecycle messages indicate initialization and form loading. They cannot directly identify an attack, resolve damage or provide skeletal transforms. See [the live trace requirements](PHASE0.md) before adding gameplay observations.
