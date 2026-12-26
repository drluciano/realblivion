# Phase 0 · Reproduce the launch checks

The first three checks separate the game, the extender and our DLL. They need no save. Advance past the title prompt until the main menu shows Continue or New, Load, Options, Credits and Exit. Exit without loading a character. Wait for the process to close before reading the log. In the probe run, message 2 appeared in the file only after exit. Check each log before the next run replaces it.

## 1. Establish a baseline

Use a clean Steam profile without other mods or launch overrides. Reserve a separate disposable save for later combat tests. Never load a primary character for diagnostics.

From the project root in PowerShell, use Python 3.10 or newer.

```powershell
python tools/phase0.py
python -B -m unittest discover -s tools -v
```

The first command inventories the Steam manifest, shipping executable, OBSE64 files and plugin count. It prints a UTC checkpoint. It never starts an executable or changes the game. Use `--game 'path to Steam game root'` if autodetection is ambiguous. The second command uses synthetic fixtures only.

Record the shipping SHA-256 and existing files before deployment. For the clean run, launch through Steam with no extender launch override. Confirm the title menu, exit and check that no fresh OBSE runtime log was generated. A missing log alone cannot establish a successful vanilla launch. Compare repeated frame-time samples only in matched scenes with identical settings. Keep frame data separate from startup success.

## 2. Check the extender alone

The runtime directory is **OblivionRemastered/Binaries/Win64** under the Steam game root. The loader belongs beside **OblivionRemastered-Win64-Shipping.exe**. A mod manager staging folder is not a runtime directory.

Use the owner's OBSE64 0.2.2 package for Steam 1.512.105.0. The two required files are `obse64_loader.exe` and `obse64_1_512_105.dll`. Preserve pre-existing files. Do not bundle the extender. There should be zero DLLs under `Win64/OBSE/Plugins` for this run.

1. With Steam open, run the inventory and copy the printed checkpoint into the variable below.
2. Launch `obse64_loader.exe` from Win64. Confirm the menu, then exit.
3. Run the check. The UTC time must be from **before** this specific launch.

```powershell
$before = Read-Host 'Paste the UTC checkpoint recorded before launching'
python tools/phase0.py --check extender --since $before
```

The checker reads `Documents/My Games/Oblivion Remastered/OBSE/Logs/obse64.txt`. Pass `--log` if Documents is redirected. The runtime header must match 0.2.2 and 12000690 and reach message 2 after initialization. The loader's own version string is a separate field. Save only sanitized observations in the repository.

### If startup crashes with no diagnostic installed

Inspect `OblivionRemastered/Content/Dev/ObvData/Data/Plugins.txt`. This list controls game data, independently of the native DLL folder. Check that the first enabled entry is `Oblivion.esm`. On our otherwise vanilla installation, Vortex alphabetized the list with the base master last. Backing up the list and using **Load order → Reset Plugins File** returned the master to first place and allowed data loading to complete. Preserve any custom order before a reset. On modded installations review dependencies and existing profile settings instead of blindly resetting them.

Compare new reports under `Documents/My Games/Oblivion Remastered/Saved/Crashes` to the exact launch time. Two prior crashes reached `init complete` but stopped before data loading. Even message 2 cannot prove the menu rendered. Check it separately.

## 3. Test the diagnostic and restore

Follow [the build instructions](../plugin/README.md) and pass the isolated host test first. Use the same binary for both the copy and the comparison. The sole Realblivion deployment entry is `Win64/OBSE/Plugins/RealblivionProbe.dll`. With the game closed, create missing directories if needed and copy that DLL only. Stop if a destination file already exists. Do not copy SDK headers, the probe test executable, or other build output.

Record a new checkpoint, launch through OBSE64, check the menu and quit. Supply the actual original build path.

```powershell
$binary = Read-Host 'Path to the original built RealblivionProbe.dll'
$before = Read-Host 'UTC checkpoint before the probe launch'
python tools/phase0.py --check probe --binary $binary --since $before
```

Check the exit code before proceeding. The script compares the DLL hashes and requires one ordered load and success pair in a fresh runtime log. A scanner entry by itself is insufficient. The plugin's own debug output is a separate signal. The log cannot establish the exact count of debug strings.

For rollback, close the game, confirm the deployed DLL still matches the original, and remove only the copy made during this test. Keep the owner's extender in place. Repeat the loader run with a fresh checkpoint and check the result.

```powershell
$before = Read-Host 'UTC checkpoint before the rollback launch'
python tools/phase0.py --check rollback --since $before
```

The original shipping executable hash should be unchanged, no OBSE plugins should remain and the new runtime log should have no mention of the probe. If a check fails, preserve the local log, identify the first missing condition and record it in [research](RESEARCH.md). Do not overwrite an earlier successful result.

## 4. Test one attack only after launch validation

Use a disposable scene with one identifiable target. Record a miss and a hit with the same weapon, camera, starting distance and target posture. Capture the start of input, visible windup, nearest approach, first reaction and any independently observable health change. Keep a shared clock and record frame duration. Treat timing from video as presentation evidence only.

To attribute damage, find an independently validated state change for the same actor and attack. Do not infer simulation authority from a hit sound. For RB-004, compare blade base, tip and anatomical left/right ankle at rest, on a turn and during a step. Check units and coordinate frame in both camera views. Missing, mirrored, stale or unsynchronized landmarks fail the test. Never substitute actor origin, foot placement guesses or fixed weapon reach for live landmarks.
