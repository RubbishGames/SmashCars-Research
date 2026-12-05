# REA evidence — Smash Cars TrackEngine research (workstream E)

Date: 2026-12-04. Static analysis only — neither executable was launched, no
game assets were uploaded anywhere, all output is local under
`research/rea/` and `research/REA-EVIDENCE.md` (this file).

## Headline result

- **REA 7.0.0 works for PE inspection but its Ghidra provider cannot run
  here.** REA 7.0.0 (`rea-agents@7.0.0`) requires Ghidra 12.x (>= 12.2,
  verified build 12.2) and hard-refuses the project's existing Ghidra
  11.4.2 (`provider_unavailable` / `unsupported_version`). No REA
  decompile/function/xref evidence could be produced through REA itself.
- **What REA did produce:** full PE import reports for both exes plus load
  config, exports, resources, overlay and certificate inventories — all
  genuine REA 7.0.0 Evidence (same version as the prior run). The prior
  REA 7.0.0 claim (hash, PE32, image base `0x00400000`) **reproduces
  exactly**, and the import table agrees with workstream A on 17/17 DLLs
  by count and IAT address (16/17 by name; see §4).
- **One real disagreement found by REA:** workstream A's claim that the exe
  has no manifest is wrong — both exes carry a 346-byte asInvoker manifest
  (RT_MANIFEST, type 24). Arbitrated with pefile and a raw byte read.
- **Fallback (as instructed):** the function/pseudocode evidence was
  produced by Ghidra 11.4.2 headless alone, in this workstream's own
  project under `research/rea/ghidra-fallback/` — never touching
  workstream A's `research/ghidra_out/`. That independent run reproduces
  A's decompiles exactly on 31/31 overlapping addresses and confirms every
  prior-docs call site checked. Full per-address table:
  `rea/functions/function-crosscheck.md`.

## Update — 2026-12-04, workstream F (Ghidra 12.2)

The headline above describes workstream E only. Workstream F installed
Ghidra 12.2 alongside 11.4.2, and **REA native analysis now works**: the
Ghidra provider is healthy and produced decompile/xref/search Evidence for
both exes. Full record: §8 below and
`rea/ghidra-12.2/functions/function-crosscheck-12.2.md`. Two interpretation
corrections from F (recorded explicitly, per the no-silent-overwrite rule):
REA's `procedure_count` 21,126 is 20,729 internal functions (identical to
11.4.2's default count) + 397 imported procedures — **not** ~397 new code
functions; and Ghidra 12.2 does **not** auto-create the 7 address-taken
functions in default analysis (REA creates them on demand per decompile).
Also verified: REA's 12.2 decompile text can drop call arguments and merge
conditional increments — attributed to REA's session, not Ghidra 12.2, by
direct-12.2 comparison + objdump (008c8350, 00726610, 00498e70). No
game-behaviour conclusion changes.

## 1. Toolchain

| Component | Version / location | How verified |
|---|---|---|
| REA | **7.0.0** (`rea-agents@7.0.0`, npm global, `/usr/bin/rea`) | `rea --version` → `7.0.0` |
| Node.js / npm | v24.22.1 / 10.9.4 (pre-installed; not installed by this workstream) | `node --version`, `npm --version` |
| Java | Temurin OpenJDK **21.0.13.1** at `~/workspace/tools/jdk21` (pre-existing; `java` was not in PATH after the VM reboot, no apt install was needed — no JDK existed under `/opt`, the existing one was found under `~/workspace/tools/`) | `java -version` |
| Ghidra | **11.4.2 PUBLIC** at `~/workspace/reverse/chess_7601/ghidra/ghidra_11.4.2_PUBLIC/` | `rea doctor` reports `providerVersion: 11.4.2` |
| REA Ghidra provider | **unavailable** — requires Ghidra 12.x (>= 12.2) | `rea doctor --provider ghidra` (see §2) |
| Other providers | Hopper / IDA / Kuna: none installed, none configured | `rea doctor` informational checks |

Provider configuration: `GHIDRA_INSTALL_DIR` persisted with
`rea config --set GHIDRA_INSTALL_DIR=/home/hatch/workspace/reverse/chess_7601/ghidra/ghidra_11.4.2_PUBLIC`
(saved in `~/.config/rea/rea.json`, confirmed with `rea config --get`).
`rea setup` / `npx rea-agents setup` was **not** run (per task: Muse has no
REA MCP server bundled; this job needs CLI evidence, not agent
reconfiguration). No `install.sh` was run. No Hopper licence exists here.

## 2. The Ghidra-provider failure (exact error)

`rea doctor --provider ghidra --json` (exit 1, `healthy: false`) with
`GHIDRA_INSTALL_DIR` set:

- configuration / platform / architecture / installation / headless /
  native_decompiler / java: all `ok: true` (Java 21.0.13.1, 64-bit JDK).
- version: `ok: false`, `code: "unsupported_version"`,
  `detail: "11.4.2; accepted releases are 12.x (>=12.2) (verified build 12.2)"`,
  `remediation: "Install a Ghidra 12.x (>=12.2) release (verified with 12.2),
  or update REA for another Ghidra line."`, `classification: "config_drift"`.

A Ghidra-backed query fails the same way, fast (no analysis starts):

```
$ rea decompile "<unpacked>" 0x00433ea0 --provider ghidra --snapshot snapshots/unpacked.json --json
exit=1
{"error":"Analysis failed","code":"provider_unavailable","category":"unavailable",
 "message":"The selected analysis provider is unavailable. ...",
 "details":{"operation":"open_binary","requested_provider_id":"ghidra",
  "rejections":[{"provider_id":"ghidra","origin":"availability",
  "code":"unsupported_version",
  "reason":"Install a Ghidra 12.x (>=12.2) release (verified with 12.2), or update REA for another Ghidra line.",
  "diagnostics":{"install_dir":".../ghidra_11.4.2_PUBLIC",
   "provider_version":"11.4.2","java_version":"21.0.13.1", ...}}]}}
```

`rea inspect <unpacked>` (auto provider selection) fails identically
(exit 1, `provider_unavailable`, operation `read_binary_inventory_summary`).
Full records: `rea/raw/doctor-ghidra.json`,
`rea/raw/decompile-00433ea0.json`, `rea/raw/inspect-unpacked.json`.

Consequence: **no REA function dossier, decompile, search, xrefs, trace or
`analyze` output exists for either binary, and none is claimed.** The
"REA 7.0.0" label on the PE evidence below is genuine (those commands need
no provider); the function evidence in `rea/functions/` is Ghidra-headless
fallback evidence, labelled as such — it is not REA output.

Follow-up option (not taken here — it needs a new Ghidra install, which
this task did not authorise): install Ghidra 12.2 alongside 11.4.2, point
`GHIDRA_INSTALL_DIR` at it, and re-run the REA native commands; REA's own
guidance also documents reusing an existing project read-only via
`REA_GHIDRA_PROJECT_PATH` (`.gpr` marker) + `REA_GHIDRA_PROGRAM_NAME`
— but that still goes through the same provider version gate, so it does
not bypass the 11.4.2 refusal.

## 3. Targets (hashes verified with `sha256sum` before use)

| File | SHA-256 | Size |
|---|---|---|
| `Smash Cars/SmashCars.exe` (packed) | `440abb31682b464d6895d34d25e2be1f306aa1c807e67cc7849505a61ff14234` | 7,009,280 |
| `Smash Cars/SmashCars.exe.unpacked.exe` | `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a` | 6,632,448 |

Both match the hashes in the task and in the prior-findings docs.

## 4. What REA was used for, and the results

### 4.1 PE inspection (REA, no provider needed) — SUCCEEDED

Commands (all exit 0; raw Evidence JSON in `rea/raw/`):

| Command | Unpacked | Packed |
|---|---|---|
| `rea inspect-artifact <exe> --json` | 0 | 0 |
| `rea inspect-pe-imports <exe> --json` | 0 | 0 |
| `rea inspect-pe-load-config <exe> --json` | 0 | 0 |
| `rea inspect-native-exports <exe> --json` | 0 | 0 |
| `rea inspect-pe-resources <exe> --json` | 0 | 0 |
| `rea inspect-pe-overlay <exe> --json` | 0 | 0 |
| `rea inspect-pe-certificates <exe> --json` | 0 | 0 |

Derived tables: `rea/pe/imports-unpacked.tsv`, `rea/pe/imports-packed.tsv`
(byte-identical), `rea/pe/pe-summary.json`, `rea/pe/pe-crosscheck.md`.

REA PE findings (both exes unless stated):

- Format `pe32`, machine 332 (0x14c), 32-bit, `image_base 0x400000`;
  import directory RVA `0x593ddc`, size 360; **17 DLLs, 400 imports,
  0 delay imports**; imphash (pefile MD5)
  `bd29bc2361728660e20fd8156ef5c5a2`, identical in both exes.
- Load config: SecurityCookie VA `0x9edc90`, SEHandlerTable VA `0x992b60`
  (17 handlers), **0 TLS callbacks**. No exports, no overlay, no
  certificate table.
- Resources: **8 entries** — 6× RT_ICON (ids 1–6, lang 0x0419, sizes
  1128/2440/4264/9640/16936/67624), 1× RT_GROUP_ICON (id 101, 90 bytes),
  1× RT_MANIFEST (id 1, lang 0x0409, 346 bytes, RVA 0x7660c4).
- `inspect-artifact` alone returns only a root manifest (SHA-256, `pe`,
  `x86`) — it does **not** give imports or image base; the import report
  above comes from `inspect-pe-imports` (provider `rea-pe-imports` v1).

### 4.2 Cross-checks

**Prior REA 7.0.0 claim (ENGINE-ARCHITECTURE.md) — 3/3 AGREE.**
Hash `b526ee04…`, PE32, image base `0x00400000` all reproduce with REA
7.0.0 on Linux (the prior run was on Windows).

**Workstream A PE analysis — agree except resources.**
- Imports: 17/17 DLLs agree on count; 16/17 agree exactly by name.
  WS2_32 (29 imports) agrees on count and on every IAT VA, but REA
  reports 27 of its 29 imports by **ordinal only** (`name: null`) and 2
  by name (`WSASend`, `WSASendTo`); A resolves all 29 to names. Every
  REA ordinal matches A's name under the standard WS2_32 ordinal table
  (e.g. ord 19 = send, 4 = connect, 101 = WSAAsyncSelect, 115 =
  WSAStartup, 151 = `__WSAFDIsSet`). Representation difference, not a
  factual disagreement — no import is missing on either side.
  (373 named + 27 ordinal-only = 400.)
- Load config / TLS / exports / overlay / delay imports: all agree
  (cookie `0x9edc90`, SEH table `0x992b60` × 17, 0 TLS callbacks, no
  exports, no overlay, no delay imports).
- **Resources: DISAGREE.** A states "only RT_ICON (ID 3), one icon,
  1,128 bytes" and "Manifest resource: absent (no RT_MANIFEST)". REA
  reports 8 resources including a type-24 manifest. Arbitrated
  independently of both: `pefile` lists the same three type entries
  (3, 14, 24) with the same sizes/RVAs in both files, and a direct byte
  read of the manifest payload (file offset 6375620) returns real XML:
  `<assembly … manifestVersion="1.0">…<requestedExecutionLevel
  level="asInvoker" uiAccess="false"/>…</assembly>` (346 bytes, SHA-256
  `49a60be4b95b6d30da355a0c124af82b35000bce8f24f957d1c09ead47544a1e`).
  **REA is right; A's manifest claim is incorrect.** Impact: none on
  the DRM/import analysis — an asInvoker manifest is the ordinary UAC
  posture for a 2012 game — but `PE-ANALYSIS.md` needs the correction,
  and A's "one icon" describes only the 16×16 image of a 6-image group.
- Packed vs unpacked: REA finds import directory, load config,
  resources, exports, overlay and certificates identical between the
  two files — agreeing with A's finding that the wrapper leaves the
  import table and `.rdata`/`.data`/`.reloc`/`.rsrc` untouched. REA's
  PE parsers do not read `.text`, so A's encrypted-`.text` finding is
  not independently confirmed by REA.

**Function/pseudocode evidence — Ghidra-headless fallback, not REA.**
Headline counts (detail: `rea/functions/function-crosscheck.md`):
- Independent Ghidra 11.4.2 run: 20,729 functions; all 20,729 shared
  entries agree exactly with A's inventory on name/size/thunk.
- 11 addresses are in A's inventory but not in mine (0.05%): the 7
  research addresses 0062d730, 00469cd0, 00469f90, 0062dab0, 0061da90,
  0061e4c0, 00622c00 plus four 5-byte stubs (00693b00/30/50/70). **Explained,
  not a run difference:** both runs' default analysis found exactly
  20,729 functions; A then manually created the 11 in a "Batch-2" run
  (per `ghidra_out/unpacked/README.md` and `batch2/batch2_summary.txt`:
  62 addresses, 51 already present, 11 created, 0 failures, 62/62
  decompiled — 7 address-taken Lua/vtable targets + 4 RPC virtual-dispatch
  stubs calling vtable slots +0x20/+0x24/+0x28/+0x2c). This workstream did
  not repeat that manual step. All 7 research addresses are confirmed as
  real code by listing windows and (for 00469cd0/00469f90) by gm::LOADER
  vtable slots, and A's batch-2 decompiles of the 7 agree with this run's
  listing evidence (00469cd0's `+0x4d9` check, 0061da90 calling 00433ea0,
  0061e4c0 reading `DAT_00b461dc`, 0062dab0 calling 006c5140, 00622c00
  calling 0040aba0).
- Decompiles: **31/31 overlapping addresses byte-identical** (normalised)
  between my run and A's priority decompile; 0 disagreements. 27 further
  addresses decompiled new in this workstream.
- Every prior-docs call site re-checked agrees exactly
  (0061d049→00696030, 0061ce3b→00695d50, 0061cf17→00695e00,
  0061cf76→00695ec0, 0061daa1→00433ea0, 0061e533→00433f60; 00696280 still
  has no callers). Vtables 00966f1c (LobbyMng, 2 code slots +0x00
  00433fe0 / +0x04 00433ed0) and 0096a514 (gm::LOADER, 16 code slots,
  +0x04 00469f90, +0x08 00469cd0, +0x18 006c5510) and global 00b461dc
  (written by 0047bdf0, read at 0061e4c1) all agree with the prior docs.
- String xrefs agree: `searchRandomRooms`/`createAndJoinRoom`/
  `passConnexionsToManager` in 0061e590; `sc2net` in 0061c7d0; the three
  `axles*` names in 00498e70; `Loading file %s...` solely in 006c56b0;
  `sound::engine::SoundBank` in 0079d1f0/007a01f0; `MenuEntry` referenced
  from inside 00469cd0's range (00469cfc) and 00469f90's range.
- Open question stands in both runs: no nonzero store to
  LobbyMng+0x20 (the active-lobby pointer) was found.

### 4.3 What REA was NOT used for

No REA native-analysis command (`analyze`, `inspect`, `function`,
`decompile`, `decompile-all`, `search`, `xrefs`, `trace`,
`inspect-native-instruction`, `list-procedures`, `procedure-references`,
`instructions`) produced output — all require a provider, and the only
configured provider refused to start. No REA MCP session was opened.
No new function was surfaced by REA that Ghidra missed (or vice versa)
because REA never analysed the code; the fallback-vs-A comparison in
§4.2 is Ghidra-vs-Ghidra, and it is labelled as such wherever it appears.

## 5. Exact commands run (with exit statuses)

Environment for all commands: `JAVA_HOME=~/workspace/tools/jdk21`,
`PATH=$JAVA_HOME/bin:$PATH`. Working directory for REA output:
`~/workspace/reverse/smashcars-pc/research/rea/`.

| # | Command | Exit | Result |
|---|---|---|---|
| 1 | `sha256sum "Smash Cars/SmashCars.exe" "Smash Cars/SmashCars.exe.unpacked.exe"` | 0 | Both hashes match the task |
| 2 | `npm install --global rea-agents` (first attempt) | non-zero | `npm error errno -2 … ENOENT … _cacache/content-v2/sha512/…` (corrupt local npm cache) |
| 3 | `npm cache verify` | 0 | Cache verified; 1 entry garbage-collected |
| 4 | `npx -y rea-agents@latest --version` | 0 | `7.0.0` |
| 5 | `npm install --global rea-agents` (retry) | 0 | Installed; `rea` at `/usr/bin/rea` |
| 6 | `rea --version` | 0 | `7.0.0` |
| 7 | `rea --help` | 0 | Command list (incl. `inspect-pe-imports`, `decompile`, `doctor`) |
| 8 | `rea providers --json` | 0 | Provider catalogue |
| 9 | `rea doctor --provider ghidra --json` (before config) | 1 | `healthy:false`, "GHIDRA_INSTALL_DIR is not set" |
| 10 | `rea config --set GHIDRA_INSTALL_DIR=…/ghidra_11.4.2_PUBLIC` | 0 | Saved to `~/.config/rea/rea.json` |
| 11 | `rea config --get GHIDRA_INSTALL_DIR` | 0 | Value confirmed, source `config` |
| 12 | `rea doctor --provider ghidra --json > raw/doctor-ghidra.json` | 1 | `unsupported_version` (see §2) |
| 13 | `rea inspect-artifact <unpacked> --json` | 0 | Root manifest only |
| 14 | `rea inspect-artifact <packed> --json` | 0 | Root manifest only |
| 15 | `rea decompile <unpacked> 0x00433ea0 --provider ghidra --snapshot snapshots/unpacked.json --json` | 1 | `provider_unavailable` / `unsupported_version` (§2) |
| 16 | `rea inspect <unpacked> --json` | 1 | `provider_unavailable` (auto selection) |
| 17 | `rea inspect-pe-imports <exe> --json` × 2 | 0, 0 | 17 DLLs / 400 imports each |
| 18 | `rea inspect-pe-load-config <exe> --json` × 2 | 0, 0 | Cookie/SEH/TLS |
| 19 | `rea inspect-native-exports <exe> --json` × 2 | 0, 0 | No exports |
| 20 | `rea inspect-pe-resources <exe> --json` × 2 | 0, 0 | 8 resources incl. manifest |
| 21 | `rea inspect-pe-overlay <exe> --json` × 2 | 0, 0 | No overlay |
| 22 | `rea inspect-pe-certificates <exe> --json` × 2 | 0, 0 | No certificate table |
| 23 | `rea guidance --query ghidra` + `--action read` (reuse-project section) | 0 | `REA_GHIDRA_PROJECT_PATH` documented; still gated by provider version |
| 24 | `pefile` re-read of both exes (arbitration, Python) | 0 | Confirms REA resources (types 3/14/24) |
| 25 | Direct byte read, manifest payload at file offset 6375620 | — | Real asInvoker XML manifest |

Ghidra fallback commands (own project only, never `ghidra_out/`):

| # | Command | Exit | Result |
|---|---|---|---|
| F1 | `analyzeHeadless …/rea/ghidra-fallback/project SmashCarsREA -import <unpacked> -processor "x86:LE:32:default" -analysisTimeoutPerFile 3600` (first attempt) | killed | VM/runtime restart interrupted the run mid-analysis; project left with only a skeleton `.rep` (16K) |
| F2 | Same, `-process "SmashCars.exe.unpacked.exe"` (resume attempt on the partial project) | 1 | `Requested project program file(s) not found` — the import had not committed a program file |
| F3 | Fresh import (project dir deleted and recreated, same F1 command) | 0 | `Analysis succeeded`, `Save succeeded`, ~10.6 min |
| F4 | `-process "SmashCars.exe.unpacked.exe" -noanalysis -postScript "ExportSmashREA"` (first try) | 0* | *Script compile error (line 210: `getReferencesFrom` returns `Reference[]`, not `ReferenceIterator`); script skipped |
| F5 | Same export, after removing the dead lines | 0* | *Two more compile errors (missing `callees` declaration removed with the dead code); script skipped |
| F6 | Same export, after restoring the declaration | 0 | `ExportSmashREA done. funcs=20729 resolved=48 contained=4 missing=6 decompOk=52 decompFail=0` |
| F7 | `-postScript "ExportSmashREAWindows"` (512-byte listing windows at the 7 no-function-record addresses) | 0 | `ExportSmashREAWindows done.` (1,173 lines) |

Scripts: `rea/ghidra-fallback/scripts/ExportSmashREA.java`,
`rea/ghidra-fallback/scripts/ExportSmashREAWindows.java` (adapted from the
Chess Titans `ExportChess.java` pattern; written for this workstream).

## 6. REA limits (observed + stated)

- **Ghidra provider version gate (observed):** REA 7.0.0 accepts only
  Ghidra 12.x (>= 12.2, verified build 12.2). Ghidra 11.4.2 is detected
  (all other doctor checks pass) but hard-refused; there is no override
  flag. This is the binding limit for this project as configured.
- **Provider-less PE commands are header/directory readers (observed):**
  `inspect-artifact` returns only identity/format; `inspect-pe-imports`
  does not resolve ordinal imports to names (27 WS2_32 entries nameless);
  none of them reads `.text`, so they cannot confirm or deny anything
  about the encrypted packed `.text`.
- **Imports ≠ reachability (REA's own limitation, quoted from the
  Evidence):** "Rows reproduce the PE import and delay-load directories;
  they do not establish that an import is bound, forwarded or reachable
  at runtime." Which WS2_32 call sites belong to `net::lobby` vs Havok
  VDB still needs Ghidra xrefs.
- **Ephemeral one-shot sessions (per the REA CLI guide):** Ghidra
  one-shot queries are retained per selected Program, but annotations
  and data-type edits are discarded when the command exits unless
  `REA_GHIDRA_CHECKPOINT_DIR` keeps them (stock PE imports only);
  `REA_GHIDRA_PROJECT_PATH` reuse opens a fingerprint-bound read-only
  copy. Neither applied here because the provider never started.
- **Evidence scope (REA's own limitation):** "Inspection derives bounded
  static hypotheses and next probes; it does not execute the artifact or
  claim format-specific semantics." Nothing in this file is a runtime
  claim.

## 7. Files written

- `research/REA-EVIDENCE.md` — this file.
- `research/rea/pe/pe-summary.json` — compact PE summary, both exes.
- `research/rea/pe/imports-unpacked.tsv`, `research/rea/pe/imports-packed.tsv` — full import tables (identical).
- `research/rea/pe/pe-crosscheck.md` — PE cross-check detail.
- `research/rea/functions/function-crosscheck.md` — per-address function cross-check.
- `research/rea/raw/` — verbatim REA Evidence JSON per command (incl. `doctor-ghidra.json`, the failed `decompile-00433ea0.json`, `inspect-unpacked.json`, all 12 PE command outputs, per-command `.err` files).
- `research/rea/snapshots/` — created for REA snapshot use; empty (no Ghidra-backed snapshot could be produced).
- `research/rea/ghidra-fallback/` — own Ghidra 11.4.2 project (`project/`,
  program `SmashCars.exe.unpacked.exe`), `analyzeHeadless.log`,
  `export.log`, `export-windows.log`, `scripts/ExportSmashREA.java`,
  `scripts/ExportSmashREAWindows.java`, `functions.tsv`,
  `decompile-targets.txt`, `listing-targets.txt`, `calls-targets.txt`,
  `vtables.txt`, `string-xrefs.txt`, `listing-nofunction-windows.txt`,
  `summary.txt`.
- Not written: no REA snapshot, no REA decompile/function/xref Evidence —
  the provider never ran, so none exists to store.

## 8. Workstream F — Ghidra 12.2 install + REA native analysis (2026-12-04)

This section records workstream F only; §§1–7 (workstream E) are unchanged.
Static analysis only — neither executable was launched, no game assets were
uploaded anywhere. All F output is local under `research/rea/ghidra-12.2/`
and this section; workstream A's `research/ghidra_out/` was not touched
(A's own REA cross-checks there were read for reconciliation only).

### 8.1 Download, verification, install

- Source (only): the official NSA release —
  `https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.2_build/ghidra_12.2_PUBLIC_20261016.zip`
  (no mirror). Downloaded with curl to
  `~/workspace/tools/ghidra_12.2_PUBLIC_20261016.zip`.
- Verification: release page
  (`https://github.com/NationalSecurityAgency/ghidra/releases/tag/Ghidra_12.2_build`,
  fetched 2026-12-04 18:23 UTC) lists SHA-256
  `2c2cd776db3c1f6a097ba418922378ac3649cadd5e844a6f5f088ae628a7be67`.
  Downloaded file: **569,712,708 bytes, SHA-256
  `2c2cd776db3c1f6a097ba418922378ac3649cadd5e844a6f5f088ae628a7be67` —
  match.** Extracted to `~/workspace/tools/ghidra_12.2_PUBLIC/`
  (879 MB, `Ghidra/application.properties` → `application.version=12.2`).
- Pre-existing installs noted, not used for the F runs: Ghidra 11.4.2 at
  `~/workspace/reverse/chess_7601/ghidra/ghidra_11.4.2_PUBLIC/` (untouched;
  Chess Titans work still depends on it) and an earlier Ghidra 12.2 tree at
  `~/workspace/tools/ghidra12/ghidra_12.2_PUBLIC/` (workstream A's; the zip
  hash A recorded for it is the same `2c2cd776…be67`).
- Java: Temurin OpenJDK **25.0.5.1** at `~/workspace/tools/jdk25/`
  (pre-existing; `java -version` confirmed before use). JDK 21
  (`~/workspace/tools/jdk21/`, 21.0.13.1) is **not** enough for REA's
  Ghidra 12.2 provider (see §8.2). `java` is not in the shell PATH; the
  full path was used with `JAVA_HOME` set. (A duplicate JDK 25 tree at
  `~/workspace/tools/jdk-25.0.5.1+2/` + `jdk25.tar.gz` was downloaded by
  the parent agent during this job; same version, not used by F — F stayed
  on `~/workspace/tools/jdk25/` mid-run.)
- REA: reinstalled via the official npm package only —
  `npm install --global rea-agents` (exit 0, 45 s; no `install.sh`, no
  `npx rea-agents setup`). `rea --version` → **7.0.0**, `/usr/bin/rea`.
  (A local REA 7.0.0 at `~/workspace/tools/rea/node_modules/.bin/rea`
  also exists; F used the global install.)

### 8.2 `rea doctor` — the JDK gate, then healthy

`rea config --set GHIDRA_INSTALL_DIR=/home/hatch/workspace/tools/ghidra_12.2_PUBLIC`
(saved in `~/.config/rea/rea.json`; the previous 11.4.2 value was replaced —
note for any later 11.4.2 REA attempt: the config now points at 12.2).

- With JDK 21: `rea doctor --provider ghidra --json` exit 1,
  `healthy: false`; version check ok (12.2) but `ghidra-java` ok:false,
  `unsupported_version` — "21.0.13.1; 64-bit; JDK; …; accepted a 64-bit
  full JDK 25 or newer". Raw: `rea/ghidra-12.2/raw/doctor-ghidra-12.2.json`.
- With JDK 25: exit 0, **`healthy: true`**; all 8 Ghidra provider checks
  ok (configuration / platform linux / architecture x64 / installation /
  version 12.2 / headless / native_decompiler /
  java "25.0.5.1; 64-bit; JDK; /home/hatch/workspace/tools/jdk25; accepted
  a 64-bit full JDK 25 or newer"), `provider available: true`. Raw:
  `rea/ghidra-12.2/raw/doctor-ghidra-12.2-jdk25.json`.
  (`environment_healthy: false` in the same JSON is only the informational
  Hopper/IDA/jadx/Kuna/skill-identity checks — none installed, none needed
  for this job.) The parent agent independently confirmed the same two
  doctor results, and workstream A's README records the same healthy
  result — three independent confirmations.

### 8.3 How the analysis was run (timeout note)

Workstream A hit the default 330 s Ghidra startup deadline on its first
`rea analyze` (`provider_timeout`) and succeeded on retry with
`REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000` (~8.5 min). The timeout was slow
import+analysis, not a hang: Ghidra default analysis of this exe takes
~9–11 min (F's own import took ~11 min wall under CPU contention). F
avoided the per-call cost by creating its own persistent Ghidra 12.2
project once (`ghidra-12.2/project/SmashCarsREA122`, program
`SmashCars.exe.unpacked.exe`, `analyzeHeadless … -import <unpacked>
-processor "x86:LE:32:default" -analysisTimeoutPerFile 3600`, exit 0,
"Analysis succeeded", "Save succeeded", `.rep` 103 MB) and pointing REA
at it via `REA_GHIDRA_PROJECT_PATH` (+ `REA_GHIDRA_PROGRAM_NAME`) with
`REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000`,
`REA_GHIDRA_DECOMPILE_TIMEOUT_SECONDS=300`. Evidence records
`import_mode: existing-project-private-copy`. Per-call cost then fell to
~25–60 s. The packed exe has no project (the project is fingerprint-bound
to the unpacked exe); its REA calls used fresh import (~71 s for analyze).
A sibling REA session (workstream A) ran concurrently on the same VM
(1.5 shared CPUs); F waited for its Ghidra JVM to finish before starting
its own import because free memory was ~400 MB at the time.

Commands run (all exit 0 unless noted; log: `rea/ghidra-12.2/run-log.txt`;
scripts: `run-rea-12.2.sh`, `run-decompile-all-fixup.sh`):

| Phase | Commands | Exit |
|---|---|---|
| PE (provider-less, re-run) | `inspect-artifact`, `inspect-pe-imports`, `inspect-pe-load-config`, `inspect-native-exports`, `inspect-pe-resources`, `inspect-pe-overlay`, `inspect-pe-certificates` × 2 exes (14) | 0 (all) |
| Overview + inventory | `analyze`, `inspect`, `list-procedures` (unpacked, project reuse); `analyze`, `list-procedures`, `inspect` (packed, fresh import) | 0 (all) |
| Decompiles | 40 individual `decompile` (28 singles + 11 specials + 00433ea0 pilot) | 0 (all) |
| Decompile-all | 9 ranges (first attempt) | **1 (all 9)** — REA refuses a pre-existing output directory; the script had `mkdir -p`'d them. Fixed by removing the empty dirs; fix-up run exit 0 for all 9, 210 `.c` files |
| Xrefs | 00433ea0, 00469cd0, 00433f60, 00696280, 00b461dc | 0 (all) |
| Search | `searchRandomRooms`, `sc2net`, `Loading file %s...`, `axlesSuspensionLengths`, `passConnexionsToManager`, `sound::engine::SoundBank`, `MenuEntry` | 0 (all) |
| Direct-12.2 check | `DecompileCheck122` headless script (117 addresses, no REA) × 2 runs | 0 (both), 0 decompile failures |

### 8.4 What REA produced (headline)

- Unpacked: `procedure_count` **21,126** (20,729 internal + 397 external),
  `string_count` 9,524, 7 segments, image base `0x400000`. Packed:
  `procedure_count` **345** (338 external + 7 internal, all in `.bind`),
  `string_count` 9,295, 8 segments, image base `0x400000`.
- **244 REA decompiles** (40 individual JSONs + 210 decompile-all `.c`
  files), 5 xrefs, 7 searches, 2 snapshots
  (`snapshots/unpacked.json`, `snapshots/packed.json`).
- PE evidence re-run: **byte-identical** to E's on all 12 compared PE
  commands (`normalized_result` equal) — 17 DLLs, 400 imports, imphash
  `bd29bc2361728660e20fd8156ef5c5a2`, cookie `0x9edc90`, SEH `0x992b60` ×17,
  8 resources incl. the manifest. Derived tables in `ghidra-12.2/pe/`.
- REA-vs-REA (F vs A): the 4 overlapping decompiles agree — 00433ea0
  exact, 00469cd0 exact, 004745c0 modulo local names, 00498e70 exact;
  search `searchRandomRooms` byte-identical (4 hits incl. the
  `Method5<VRpcMethod__do_searchRandomRooms_269@…>` RTTI name); xrefs
  00433ea0 = sole caller `0x61daa1` in both.
- Full per-address table (288 rows):
  `rea/ghidra-12.2/functions/function-crosscheck-12.2-table.txt`;
  narrative + corrections:
  `rea/ghidra-12.2/functions/function-crosscheck-12.2.md`.

### 8.5 Cross-check results (summary; detail in function-crosscheck-12.2.md)

- **Inventory — correction, recorded explicitly.** REA's 21,126 is
  20,729 internal + 397 imported procedures. The internal count equals
  11.4.2's default count exactly; net code-function churn is 3 gained
  (00629990, 008196f6, 00831c0a) / 3 lost (00449fd0, 005f1b50, 008337de),
  all six verified as real code with objdump (boundary heuristics, both
  directions). The 7 address-taken functions are absent from 12.2's
  default inventory, as in 11.4.2; REA decompiles them on demand as
  `UndefinedFunction_xxxxxxxx`. This corrects the reading in workstream
  A's `ghidra_out/rea/README.md` ("~397 more functions", "12.2 also
  auto-created the 7") — A's observed numbers reproduce here; only the
  interpretation changes. A's README was not edited.
- **Decompiles — agree, with two REA-bridge artefacts.** Of 121 addresses
  with an 11.4.2 decompile: 22 exact, 41 agree at looser tiers
  (local-name / statement / type-folded / calls-constants), 14 DIFFER,
  44 not re-run. The DIFFERs are this-pointer placement, control-flow
  inversion, float-expression lifting, and stack-addressing/type
  spelling — except two cases where REA's 12.2 text is wrong and 11.4.2
  is right, both verified against machine code with objdump and against
  direct Ghidra 12.2 headless output: WinMain 008c8350 (REA merges two
  conditional `+1` counter increments into an unconditional `+2`) and
  dropped call arguments (00726610 `DirectInput8Create` shown with 3 of
  5 args; 00498e70 `FUN_0040b0a0()` shown with 0 of 2 args, hiding the
  two `axlesSprings*` literals — the branches themselves are present).
  Direct Ghidra 12.2 headless (117 addresses, 0 failures) matches 11.4.2
  on 106/106 comparable functions, so the artefacts are REA's session,
  not Ghidra 12.2. **Rule going forward: do not cite REA decompile text
  for a call's argument list or a function's parameter list without
  checking direct Ghidra output.**
- **Xrefs/searches — agree, one new find.** 00433ea0 sole caller
  0x61daa1; 00469cd0 sole xref is vtable slot +0x08 (0x96a51c); 00433f60
  sole caller 0x61e533; 00696280 no callers; 00b461dc 10 refs (0047bdf0
  path, 00480280, 0061e4c1). `sc2net` search: 48 hits incl. 41
  `RpcGameController` RTTI method names (numbered 63–80) — new vs A.
  `Loading file %s...` sole hit 0x93f6bc; `MenuEntry` sole hit 0x96a48c.
- **PDB GUID quirk (A's note) confirmed independently:** REA/Ghidra
  reports PDB `game_master_win32.pdb` GUID
  `743874e4-fcf5-42e0-af8f-bf58911d801a` (age hex 9); pefile reports
  `e47438f5-fce0-42af-8fbf-58911d801a09` (age 1). Same path; parse/format
  difference, not a different binary.
- **No game-behaviour conclusion changes.** Every prior finding
  re-checked still holds (lobby, LoadScene, suspension handler incl. all
  four branches, RPC natives, loader stages, vtables, singleton global,
  manifest correction, both open questions). The open questions stand:
  no caller for 00696280; no nonzero store to LobbyMng+0x20.

### 8.6 F limits (observed + stated)

- **REA decompile text is lossy around signatures/argument lists**
  (observed, §8.5): the REA session drops call arguments whose callee
  prototype it did not recover and can merge conditional increments.
  Direct Ghidra 12.2 output does not have these artefacts. Any
  TrackEngine use of REA decompiles must cross-check signatures.
- **REA's `procedure_count` counts imported procedures** (observed):
  21,126 = 20,729 internal + 397 external. Do not quote it as a code
  function count.
- **Coverage:** decompile-all ranges cover 210 functions in 9 clusters;
  44 of the 288 comparison addresses were not re-decompiled via REA
  (the direct-12.2 check covered the five largest functions and they
  agree modulo spellings). `list-procedures` gives no sizes.
- **Project reuse caveat (REA's own limitation):** the session opens a
  caller-selected project through a private copy, without import,
  auto-analysis or repair scripts; "original analysis completeness and
  settings are unknown" and the project "may contain caller annotations
  or earlier edits, which are not fresh REA discoveries". F's project
  is a fresh default-analysis import, so this is a stated caveat rather
  than an observed problem here.
- **Scope (as in §6):** static hypotheses only; nothing here is a
  runtime claim; the packed `.text` is not read by REA's PE commands.

### 8.7 Files written (workstream F)

- `research/rea/ghidra-12.2/` — everything below lives here unless noted.
- `raw/` — doctor JSONs (JDK 21 fail, JDK 25 healthy) + 14 PE command
  outputs (`.json` + `.err`).
- `pe/pe-summary.json`, `pe/imports-unpacked.tsv`,
  `pe/imports-packed.tsv`.
- `project/SmashCarsREA122.*` — own Ghidra 12.2 project + `analyzeHeadless.log`;
  `project/scripts/DecompileCheck122.java`;
  `decompile-check-122.txt`, `decompile-check-122-full.txt` (+ `.log`s).
- `snapshots/unpacked.json`, `snapshots/packed.json`.
- `functions/` — `analyze-*.json`, `inspect-*.json`,
  `list-procedures-*.json` + `list-procedures-*.evidence.json`,
  `decompile-*.json` (40), `xrefs-*.json` (5), `search-*.json` (7),
  `inventory-diff.json`, `function-crosscheck-12.2-table.txt`,
  `function-crosscheck-12.2-stderr.txt`,
  `function-crosscheck-12.2.md`.
- `decompile-all/<range>/` — 9 ranges, 210 `.c` files +
  `manifest-<range>.json` (+ `.err`); `decompile-index.json` and
  `decompile-journal.jsonl` per range.
- `targets.md`, `crosscheck.py`, `run-rea-12.2.sh`,
  `run-decompile-all-fixup.sh`, `run-log.txt`, `run-rea-12.2.out`,
  `run-decompile-all-fixup.out`.
- `~/workspace/tools/ghidra_12.2_PUBLIC_20261016.zip` (569,712,708 bytes,
  SHA-256 verified) and `~/workspace/tools/ghidra_12.2_PUBLIC/` — the
  installed Ghidra 12.2 (kept; the zip is retained as the provenance
  record for the install).
