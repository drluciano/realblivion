# Phase 0 · Startup and swing tests

For an already running game on the tested build, skip to [the two-swing test](#4-compare-two-swings). The player operates the game. Each diagnostic is independent.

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

## 4. Compare two swings

This test uses the running Steam game. It needs no console commands, game changes or fresh launch. Use the same disposable encounter for both swings. Choose a visible hostile humanoid without other attackers. Keep the same sword drawn and stay in first person.

1. Double-click **Playtest.cmd** in the project root and return to the game. The launcher checks the shipping hash and waits up to three minutes. If the recorder is missing, see the build commands below.
2. Press **F8** once in the game. Wait one second for capture to start. Use an unbound F8 and the default left mouse attack.
3. Swing just wide once. Give it a moment if safe, then fight normally. Follow-up attacks are fine. Stay in the game for two seconds after your last swing.
4. Check the launcher for the number of presses and images saved. Report any block, extra attacker, camera change or unintended action. A different target or a visibly changed stance can make a comparison inconclusive.

Once at least two presses have been sampled, the first retained frame 1.4 seconds or more after the latest press ends recording. Later attacks are outside this trial. The recorder also stops at 30 seconds, 128 presses or 256 MiB of retained JPEGs and attempts to save available windows. Switching away during capture or pressing F8 again cancels and discards images. No input is sent to the game. A capture error leaves a private log in `build/playtests`. Try borderless windowed mode for a missing image stream. SDR is preferable for evaluating colors. HDR may clip. Keep the same resolution during capture.

The native tool targets the foreground game window by executable path. F8 arms a short rolling buffer in memory. It samples only F8 and the left button while the game is focused. It keeps about 250 ms before each press through the first retained frame at least 1,400 ms later. Overlapping windows share the same images. In-game overlays may be visible. There is no sound capture or upload.

The locally ignored `build/playtests/<UTC run>/` holds JPEGs, `presses.csv`, `frames.csv`, `build.json` and `review.html`. Select any two presses in the local page to compare images aligned by time, mark events and annotate blade base, tip and anatomical ankles. Each press retains its own notes. The optional JSON export contains numeric data and labels. Keep all trials private. Remove only the selected trial folder to discard a result.

### Build the recorder once

Use the same x64 developer shell as the [plugin build](../plugin/README.md) with the Windows SDK and C++/WinRT headers. This target can build independently of the OBSE64 SDK.

```powershell
cmake -S playtest -B build/phase0 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TRY_COMPILE_CONFIGURATION=Release
cmake --build build/phase0
ctest --test-dir build/phase0 --output-on-failure
python -B -m unittest discover -s tools -v
python -B tools/vanilla_hits.py
```

The last command reads stock script records and prints aggregate counts. The test suite uses synthetic records. Neither command captures the screen. For a synthetic end-to-end recording, give `build/phase0/RealblivionPlaytest.exe --self-test` a new folder under an existing build directory, then run `python -B tools/playtest.py --review <folder>`. The review tool refuses to overwrite an existing report.

### Review the HUD offline

After building the recorder, run the following from the project root on an existing v2 trial. This optional step reads local images. The game can be closed.

```powershell
$trial = Read-Host 'Full path of the recorded trial folder'
python -B tools/hud_trace.py $trial
```

Open `timeline.html` beside `review.html`. Select a flash and **Show later frame** to compare the target bar. Select **First press** to check the control. Shading marks gaps over 75 ms. The timeline keeps the original clock, including gaps, and refuses to replace an existing page. Keep both pages and all images private.

The scanner requires the R01 build and 960 × 540 images. Its color and position thresholds were fitted to R10. Check the actual images, especially for overlays, other targets, blocks and different HUD settings. An unclear comparison can mean a hidden panel, a missing frame interval, too little footage or another marker. A visible empty bar has a count of zero. A missing bar has no count.

### Interpret the evidence

In version 2, the first sampled press is the common origin for `down_us` in the input file and `us` in the image file. The viewer shifts each window to its own press. All times in the CSVs are microseconds. `bracket_us` measures the interval since the last up sample. `release_us` is relative to its press, with −1 indicating an unobserved release. The viewer marks presses less than two seconds apart as nearby. Check whether the visible event could belong to a different click. An ignored or buffered input may have no distinct swing.

Input polling and capture use the Windows performance counter clock. The recorder retains images at least 15 ms apart and may skip frames. Its image intervals cannot establish game frame times or simulation ticks. For performance, gather independent matched frame presentation measurements with the recorder off and on.

Use a disposable scene with one identifiable target. Record a miss and a hit with the same weapon, camera, starting distance and target posture. Capture the start of input, visible windup, nearest approach, first reaction and any independently observable health change. Keep a shared clock and record frame duration. Treat timing from video as presentation evidence only.

To attribute damage, find an independently validated state change for the same actor and attack. Do not infer simulation authority from a hit sound. For RB-004, compare blade base, tip and anatomical left/right ankle at rest, on a turn and during a step. Check units and coordinate frame in both camera views. Missing, mirrored, stale or unsynchronized landmarks fail the test. Never substitute actor origin, foot placement guesses or fixed weapon reach for live landmarks.

## 5. Optional metadata survey on a separate launch

This menu-only experiment requires a fresh OBSE64 launch. Leave it out of the two-swing test. Use only the exact R01 shipping SHA-256 and the tested extender. With the game closed, verify the master order, zero plugins and the shipping digest against [R01](RESEARCH.md). Build and pass both isolated tests first.

### Player-run shortcut

On the reviewed Steam installation with both isolated tests passed, use **Survey.cmd** in the project root. Close Oblivion, leave Steam open and keep the command window open. Type **Y** and press Enter to install the temporary diagnostic and start OBSE64. At the full menu, quit without loading a character. Wait for the game to close and press Enter in the command window. This checks the report and removes the test copy. A new report still needs technical review.

The shortcut checks the exact game and extender fingerprints, plugin count and master order. It expects the survey build under `build/discovery` and the default Documents log path. Run `python -B tools/menu_survey.py` for read-only preflight. A mismatch stops the shortcut. Inspect it before changing the configuration.

An interrupted test can leave `build/pending-survey.json`. With the game closed, rerun **Survey.cmd** for cleanup only. It verifies file identity and SHA-256 before removal. If the file differs or the record is invalid, preserve both for inspection. Only empty directories created for this test are eligible for removal. A clean install check still needs the separate zero-plugin launch from section 3 to confirm startup.

### Manual procedure

1. Copy only the newly built `RealblivionSurvey.dll` to `Win64/OBSE/Plugins`. Refuse an existing destination. Record its hash. Keep the earlier `RealblivionProbe.dll` out of this run.
2. Record a UTC checkpoint with `python tools/phase0.py`. Start the loader, reach the menu, exit without loading a character and inspect the new `RealblivionSurvey-*.txt` beside the runtime log.
3. Run `python tools/phase0.py --check survey --since $before --binary build/discovery/RealblivionSurvey.dll` using the actual build path and checkpoint. This verifies installation and loader evidence. Separately confirm the fresh survey file and inspect its status. A missing report, invalid table or changed table leaves the mapping unverified.
4. Confirm the installed file still matches the original. Remove only this trial DLL. Keep the local report private. Repeat the zero-plugin rollback in section 3.
