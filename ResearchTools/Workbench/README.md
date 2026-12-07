# Smash Cars engine research workbench

This Windows x64 C++20 workbench indexes local Ghidra exports and reads PC and PS3 resources. It reads existing inputs in place and never launches the game. The source and tests use independent code and synthetic fixtures. Keep the generated index, extracted export, instruction CSV and all original files local.

## Build and start

From the workbench directory, use PowerShell with Visual Studio 2022 Build Tools, a Windows SDK and CMake 3.21 or newer.

~~~powershell
cmake -S . -B build-x64 -G 'Visual Studio 17 2022' -A x64
cmake --build build-x64 --config Release
ctest --test-dir build-x64 -C Release --output-on-failure
$research = Join-Path (Get-Location) 'build-x64\Release\smash_research.exe'
& $research --help
~~~

Set the CMake cache variable `COMPARISON_SOURCE` to the absolute path of the adjacent `SmashCars-Ghidra\byte-compare` project to build its independent comparison routines and add their regression suite to the x64 build. Those tests use the C runtime as the oracle.

## Export instruction evidence

Use the supplied script with the existing analyzed project. It defaults to the nine research addresses and the two comparison routines. Choose a new CSV path for each export.

~~~powershell
New-Item -ItemType Directory -Path .\local -Force | Out-Null
.\ghidra\Export-InstructionEvidence.ps1 `
  -GhidraRoot 'C:\Tools\ghidra_12.2_PUBLIC' `
  -JavaExe 'C:\Program Files\Java\jdk-27.0.1.0.2\bin\java.exe' `
  -ProjectDirectory ..\SmashCars-Ghidra -OutputCsv .\local\instructions.csv
~~~

## Index the Windows executable analysis

The ZIP preparation and index commands require new output paths. Choose a fresh directory or database name for subsequent imports. `index` reads function, call, string, string-reference and pseudocode export files. Optional instruction and RTTI files must come from the same Windows build. Omit `--instructions` or `--rtti` when that evidence is unavailable. The workspace database already includes both inputs.

~~~powershell
$zip = (Resolve-Path ..\SmashCars-Ghidra\SmashCars-decompiled.zip).Path
$export = Join-Path (Get-Location) 'local\export'
cmake "-DEXPORT_ZIP=$zip" "-DEXPORT_DIR=$export" -P .\unpack-export.cmake
$db = Join-Path (Get-Location) 'local\smashcars.sqlite'
$pc = 'C:\Program Files (x86)\Steam\steamapps\common\Smash Cars'
& $research index $db $export --instructions .\local\instructions.csv --rtti (Join-Path $pc 'SmashCars.exe.typesTable.txt')
~~~

## Whole-executable REA export

Use `rea decompile-all` with the Ghidra provider for an unfiltered native-function export. The target is the local unpacked `SmashCars.exe.unpacked.exe` documented in [FINDINGS.md](FINDINGS.md). The Steam `SmashCars.exe` has a different entry point, an extra `.bind` section and different on-disk `.text` bytes. Procedure addresses in this research apply to the unpacked image. The decompilation files contain Ghidra's annotated pseudocode for the procedures it identified. The REA index records the outcome for each selected procedure, including failed and external entries. [REA CLI documentation](https://github.com/morluto/rea/blob/main/docs/getting-started/cli.md#cli-and-evidence).

The batch output directory is `local/rea-whole-game/pc-decompilation`. Use its `decompile-index.json` to find a procedure by address or name and open the corresponding file under `functions`. The main run selected 21,128 entries and wrote pseudocode for all 20,729 local function entries. It recorded 399 external entries and zero decompilation failures. The journal supports resuming against the same target and analysis profile. The batch uses REA 7.0.0, Ghidra 12.2, address layout and no function filters. The `WindowsResourceReference` analyzer is disabled. Code analyzers, including `Decompiler Switch Analysis`, use Ghidra's defaults.

A supplemental REA pass wrote all 16 assembly-confirmed entry points absent from the main inventory to `local/rea-whole-game/pc-confirmed-entry-points`. The separate directory preserves its seeded analysis profile. `pc-confirmed-function-seeds.tsv` records the candidate addresses and supplied research labels. The labels describe the evidence from earlier passes.

`local/smashcars-rea.sqlite` combines the automatic and seeded exports with the existing instruction, string, call and RTTI evidence. `import_rea.py` builds this database from both exported ZIPs, a legacy database, the matching executable and [FUNCTION-MAP.csv](FUNCTION-MAP.csv). Supply optional `--dossier` arguments for REA references. The importer verifies the executable, index, member hashes, function coverage and database integrity before publishing the output.

The PS3 version is a reference for verified PC gaps. The current multiplayer comparison covers the PS3 lobby entry behavior and dedicated multiplayer scene assets alongside the PC menu route, lobby activation stub and PC archive inventory. See [Windows multiplayer and the PS3 reference](PHASES-4-6.md#windows-multiplayer-and-the-ps3-reference).

## Query the workbench

~~~powershell
& $research stats $db
& $research find $db 'suspension'
& $research find $db 0x0061C7D0
& $research catalog .\local\smashcars-rea.sqlite 'collision'
& $research strings $db 'searchRandomRooms'
& $research rtti $db 'LevelMesh'
& $research show $db 0x0061C7D0
& $research asm $db 0x00433EA0
& $research diagnose $db 0x004341E0
& $research resource (Join-Path $pc 'Geometry.ga') 'm01'
$ps3 = 'C:\LocalResearch\RPCS3\dev_hdd0\game\NPEB00119\USRDIR'
& $research resource (Join-Path $ps3 'Geometry.ga') 'm01'
& $research resource (Join-Path $ps3 'EBOOT.BIN')
~~~

## Phase 2 asset commands

~~~powershell
& $research scenes $pc
& $research scenes $ps3
& $research asset (Join-Path $ps3 'Geometry.ga') '/85D93ADD_mp01.sbf.geomdata'
& $research texture-pair (Join-Path $ps3 'Textures.ga') '/L_1_w_stwall_1_med.tex'
& $research collision (Join-Path $pc 'scenes.ga') '/m01/m01.sbf'
& $research cars (Join-Path $pc 'scripts.ga.pitlane-backup')
& $research audio (Join-Path $pc 'media\sound\00283162.ogg')
~~~

The independent CMake target is `SmashCars::Assets`. See [asset format boundaries and library integration](ASSET-FORMATS.md), [engine architecture research](ENGINE-ARCHITECTURE.md) and [machine-readable vehicle parameter evidence](data/vehicle-parameters.json).

## Phase 3 vehicle tests

The separate native CMake target `SmashCars::VehiclePhysics` exposes read-only property transforms and an independent SI suspension rig. Use `vehicle-spring-init` and `vehicle-property` to inspect the original binary's observed transforms, and `vehicle-sim` to run the synthetic profile. See [vehicle configuration and physics testing](VEHICLE-PHYSICS.md).

## Phases 4–6

See [audio, rendering, room lifecycle and custom route compilation](PHASES-4-6.md) for the new commands and integration limits.

`show` displays the Ghidra listing signature and supplied research label alongside pseudocode and recorded references. `asm` prints the decoded instruction evidence when available. `diagnose` lists mnemonics, unindexed call targets and review candidates such as computed transfers, x87, SIMD and segmented-memory operands. These checks describe evidence coverage. They do not run instructions, establish an ABI or certify translation support. Ghidra may omit indirect targets or infer incomplete function boundaries.

`resource` classifies the initial header and inventories supported jkGA v5 directories, declared output sizes and packet flags. The Phase 2 asset commands decode bounded archive entries in memory. Directory and packet checks were informed by the existing recomp diagnostics and Track Studio archive reader. For PS3 native analysis, REA requires the PowerPC ELF, which is distinct from the installed SELF container.

See [research findings](FINDINGS.md) for the evidence, open questions and observed archive differences.
