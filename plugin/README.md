# RealblivionProbe

RB-002 is a diagnostic DLL for Windows x64. Its entry point checks the supplied host version, rejects unsupported inputs and emits one debug string on the first successful call. It does not modify the game, subscribe to combat events or write to saves. See the [OBSE64 contract](../docs/OBSE64.md) and the [launch and rollback procedure](../docs/PHASE0.md).

## Build and test locally

Start **Developer PowerShell for Visual Studio** with an x64 environment, the MSVC C++ toolchain, Windows SDK, CMake 3.20 or later, Ninja and Windows tar. Run the following from the project root. Supply your own [OBSE64 0.2.2 archive](https://www.nexusmods.com/oblivionremastered/mods/282). Skip extraction if the exact header already exists.

```powershell
$archive = Read-Host 'Absolute path to the OBSE64 0.2.2 .7z package'
New-Item -ItemType Directory -Force -Path build/sdk | Out-Null
tar -xf $archive -C build/sdk src/obse64-0.2.2.tar.gz
tar -xf build/sdk/src/obse64-0.2.2.tar.gz -C build/sdk obse64-0.2.2/obse64/PluginAPI.h
```

CMake checks the header hash. For a different SDK location, add `-DOBSE64_SDK=<source-root>` to configure, pointing to the parent of the obse64 directory containing PluginAPI.h. Keep the SDK outside tracked files.

```powershell
cmake -S plugin -B build/rb002 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
cmake --build build/rb002
ctest --test-dir build/rb002 --output-on-failure
python -B -m unittest discover -s tools -v
```

Stop on any failure. The second Release setting also applies to CMake's compiler checks. Without it the checks used Debug and failed with MSVC C1902 on the test machine. If configuration failed, repeat the commands with a fresh build directory.

Deploy only `build/rb002/RealblivionProbe.dll` for a trial. The isolated test host checks the ABI metadata, named exports, unsupported versions, repeated valid calls and unload. The marker count is checked in a test sink. An in-game trial is a separate requirement.

The original trial used a direct MSVC build of this source. Linker flags affect the resulting hash. The [research log](../docs/RESEARCH.md) distinguishes the tested binary from the reproducible CMake Release builds.

## Optional RealblivionSurvey

The same CMake project also builds an isolated survey test and a second DLL. For the discovery trial use `build/discovery` in place of `build/rb002` throughout the commands. Both CTests must pass. The survey has a separate [contract](../docs/OBSE64.md#optional-survey) and [menu-only procedure](../docs/PHASE0.md#5-optional-metadata-survey-on-a-separate-launch). Never install both diagnostics in the same run. The [two-swing recorder](../docs/PHASE0.md#4-compare-two-swings) runs independently of either DLL.
