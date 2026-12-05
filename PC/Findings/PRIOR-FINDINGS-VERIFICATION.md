# Prior-findings verification — Smash Cars TrackEngine research (workstream D)

**Scope.** Claim-by-claim verification of the six prior research docs in
`research/prior-findings/` (README-workbench.md, ENGINE-ARCHITECTURE.md,
FINDINGS.md, ASSET-FORMATS.md, VEHICLE-PHYSICS.md, PHASES-4-6.md; 342 lines
total, all read) against our own PC files in `Smash Cars/`. The prior docs were
**not** edited. No game was executed, no game files uploaded. Static checks only:
hashes, PE headers, `objdump -d` disassembly, raw string/byte scans, Python
`struct` parsing.

**Method notes.**
- All doc addresses are true virtual addresses for image base `0x00400000`
  (PE32, machine `0x14c`). Every code address checked lands in `.text`
  (RVA `0x1000–0x519b83`); `.rdata` is RVA `0x51a000–0x5966f6`,
  `.data` RVA `0x597000–0x74badc`. (An early hypothesis that some addresses were
  shifted by `+0x400000` was wrong — it came from confusing RVAs with VAs.
  The disassembly in this file uses true VAs throughout.)
- `objdump -d --start-address=<VA>` was used for code claims; whole-file scans
  used exact little-endian dwords / byte patterns. `ghidra_out/` was empty
  throughout this work (both `packed/` and `unpacked/`), so no Ghidra output
  was available to use.
- Verdicts: `VERIFIED` / `FAILED` / `UNVERIFIED` / `PENDING-GHIDRA` /
  `NOT-CHECKABLE-HERE`. "PENDING-GHIDRA" means the claim needs a disassembler /
  Ghidra run to settle (with the exact check given); "UNVERIFIED" means a check
  was attempted and could not confirm the claim as stated;
  "NOT-CHECKABLE-HERE" means the required input (workbench source, Ghidra
  export/SQLite, PS3 files, `data/vehicle-parameters.json`) was not supplied.

## Tally

| Verdict | Count |
| --- | ---: |
| VERIFIED | 59 |
| FAILED | 2 |
| UNVERIFIED | 24 |
| PENDING-GHIDRA | 14 |
| NOT-CHECKABLE-HERE | 25 |
| **Total entries** | **124** |

**Headline results.**
1. The code/address claims are remarkably strong: dozens verified byte-exact
   (LoadScene vtable dispatch at `0062d78f`, ForceUnloader `+0x18`, the
   `activate` call at `0061daa1`, all six lobby wrapper call sites, the
   `0x40aa50` slot-state machine with its 64-slot loop, the `0x40ad70`
   polling transitions, the spring-initializer fallback constants).
2. **FAILED — live `scripts.ga` hash.** The docs say the active install is
   modded with SHA-256 `7748470c…`. Our live `scripts.ga` is
   `3a4f691b…`, matching neither stock `69ed6d9a…` nor the prior modded hash.
   The docs' modded-hash claim is stale for the current install.
3. **FAILED — `net::lobby::LobbyMng` as a contiguous string.** Not present in
   the unpacked exe. The RTTI does exist in mangled form
   (`.?AVLobbyMng@lobby@net@@`).
4. **Dispatcher claim unconfirmed.** `00498810` does not call `00498e70` /
   `00498cb0` by any direct `E8` edge; the handlers' only direct callers are
   thunks `00498b4e` / `00498ad1`, which themselves have no direct callers
   (indirect dispatch likely — needs Ghidra).
5. **jkGA directory counts cannot be verified here.** The directory region
   (`[32, first-data-offset)`) is compressed/encoded; without the workbench
   reader there is no parse. Raw supporting counts diverge
   (66 distinct Lua debug paths vs claimed 82 `.lua`; 981 `vtbl` footers vs
   claimed 985 Textures entries; 88 SBF magics in `Geometry.ga` = claimed 88
   is the one exact match).
6. **SBF declared sizes are not locatable raw.** Neither `7,491,934`
   (M01 `.sbf`) nor `13,538,370` (`mediterranean.sbf`) appears as a plain
   LE u32 anywhere in the archives — those values must come from directory
   entries. New structural finding: the SBF name table sits at the offset in
   header field 5 (M01 `+4056`, `mediterranean` `+22228`).

## A. Identity, hashes, PE layout

### A01 — Unpacked exe identity (FINDINGS.md, "Windows evidence")
- **Claim:** Source is `SmashCars.exe.unpacked.exe`, 32-bit Windows PE, image
  base `0x00400000`, SHA-256
  `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`.
- **Check:** `sha256sum` on both exes; Python PE parse (`e_lfanew`, COFF,
  optional header, section table).
- **Verdict:** VERIFIED
- **Evidence:** SHA-256 `b526ee04…` recomputed, exact match. Machine `0x14c`
  (i386), optional-header magic `0x10b` (PE32), image base `0x00400000`,
  entry `0x41b789`, 6 sections, `SizeOfImage 0x7a6000`. `.text` VA
  `0x401000–0x452b83`, `.rdata` `0x451a000–0x45966f6`,
  `.data` `0x4597000–0x474badc`.

### A02 — Packed exe hash (coordinator-supplied)
- **Claim:** `SmashCars.exe` SHA-256
  `440abb31682b464d6895d34d25e2be1f306aa1c807e67cc7849505a61ff14234`.
- **Check:** `sha256sum "Smash Cars/SmashCars.exe"`.
- **Verdict:** VERIFIED
- **Evidence:** Recomputed hash matches exactly. Packed exe: same 6 sections
  plus `.bind` (VA `0x7a6000–0x802000`), entry `0x7a62ee`,
  `SizeOfImage 0x802000`.

### A03 — Stock scripts backup hash (FINDINGS.md, "PC multiplayer entry path")
- **Claim:** Stock `scripts.ga.pitlane-backup` matches SHA-256
  `69ed6d9a93a61c9f87d5cc7fae46f0054a75dda4c6255c98b6a7dfe59679e56c`.
- **Check:** `sha256sum scripts.ga scripts.ga.pitlane-backup`.
- **Verdict:** VERIFIED
- **Evidence:** Backup recomputes to `69ed6d9a…` exactly.

### A04 — Live scripts.ga is the prior modded copy (FINDINGS.md, same section)
- **Claim:** "The active installation is modded. Its live `scripts.ga` has
  SHA-256 `7748470ca53333153d3b6749cc1038903727223423bccd60c4ea005a9810f935`."
- **Check:** `sha256sum "Smash Cars/scripts.ga"`.
- **Verdict:** FAILED
- **Evidence:** Live `scripts.ga` recomputes to
  `3a4f691bc4a85b7c3d43b15642b7f608a6c11805c6215602754727a45aec7b68`,
  which matches **neither** stock `69ed6d9a…` **nor** the prior modded
  `7748470c…`. The install's `scripts.ga` has changed since the docs were
  written (or the docs describe a different install state). Any conclusion
  in the docs that depends on the live archive being the `7748470c…` copy
  (e.g. "menu script differs from stock but keeps the same Options routing")
  must be re-checked against the current `3a4f691b…` file.

### A05 — REA 7.0.0 independently confirms hash / PE32 / image base (ENGINE-ARCHITECTURE.md, "Windows scene and common-resource loading")
- **Claim:** REA 7.0.0's PE import report independently confirms the hash,
  PE32 machine type and preferred image base `0x00400000`.
- **Check:** REA is not installed here; no REA report was supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** The underlying facts (hash, PE32, base) are verified
  independently in A01. REA itself cannot be run or checked here. Note:
  Benjamin has since instructed the TrackEngine job to install REA via the
  official npm `rea-agents` package, configured to use the existing Ghidra
  11.4.2, and to use it alongside Ghidra to cross-check prior findings —
  so a future REA run is the designated route to re-check this item.

## B. Ghidra database / export counts

### B01 — Database counts (FINDINGS.md, "Windows evidence")
- **Claim:** The database contains 20,729 function/pseudocode records,
  79,434 call references, 9,525 strings, 10,444 string references.
- **Check:** Searched workspace for the SQLite index / Ghidra export zip.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No database, export zip, or instruction CSV was supplied
  (`research/ghidra_out/` is empty). Counts cannot be reproduced here.
  Raw-string sanity: the unpacked exe does contain the named strings
  (see E16, C01), but that does not establish the counts.

### B02 — 313 RTTI type records (FINDINGS.md, "Windows evidence")
- **Claim:** 313 RTTI type records.
- **Check:** `grep -c "^[0-9A-F]\{8\}" SmashCars.exe.typesTable.txt`;
  spot-check entries.
- **Verdict:** VERIFIED
- **Evidence:** Exactly 313 data lines. Examples:
  `18F3721C | 164 | struct game::LevelMesh`,
  `1A50A439 | 24 | class sound::engine::SoundBank`,
  `74A5495A | 8 | struct game::LevelMeshLayer`.
  (Callback RTTI names are **not** in this table — see E17.)

### B03 — Ghidra export: 3,413 decoded instructions across 11 functions (FINDINGS.md)
- **Claim:** A separate read-only Ghidra export contributed 3,413 decoded
  instructions across 11 functions.
- **Check:** Looked for the export / instruction CSV in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No export supplied. `research/ghidra_out/packed` and
  `research/ghidra_out/unpacked` are both empty.

### B04 — RTTI limits (FINDINGS.md)
- **Claim:** "RTTI IDs and reported sizes are searchable. They do not
  establish member offsets, inheritance, vtable contents or x64 sizes."
- **Check:** Read `SmashCars.exe.typesTable.txt` (319 lines: header + 313
  records + separator).
- **Verdict:** VERIFIED
- **Evidence:** The table carries only `rttiDef | size | name` columns —
  no offsets, inheritance, vtables, or sizes beyond the one reported per
  type. The limitation is accurate for this file.

## C. Suspension / vehicle physics

### C01 — Suspension handler 00498e70 (FINDINGS.md, table)
- **Claim:** `00498e70` references `axlesHardPointsY`,
  `axlesSuspensionLengths`, `axlesSpringsStrength`; pseudocode shows one
  parsed suspension-length value scaled before storage; listing contains
  scalar SIMD operations.
- **Check:** `objdump -d --start-address=0x498e70`; string search for the
  three names; count `F3 0F` (movss) bytes in `0x498e70–0x499000`.
- **Verdict:** VERIFIED
- **Evidence:** `mov $0x96d7d4,%ecx` at `0x498e85` — VA `0x96d7d4` is
  `axlesHardPointsY` (file offset `0x56c7d4`). The other two names exist at
  VA `0x96d7e8` (`axlesSuspensionLengths`) and `0x96d800`
  (`axlesSpringsStrength`). Handler reads context offsets `0x1c`/`0x34`
  (`mov 0x1c(%eax),%esi; mov 0x34(%eax),%eax`), tests count at `0x20(%esi)`,
  reads wheel-record selector at `0x24(%eax,%ebp,1)` (`movsbl`), reads the
  record array at `0x8c(%esi)`. Six `F3 0F` (SSE scalar) prefixes in the
  `0x498e70–0x499000` range.

### C02a — Suspension lookup frame at 00498b4e (ENGINE-ARCHITECTURE.md, "Suspension data interpretation")
- **Claim:** At `00498b4e`, EAX carries the vehicle context, ECX the property
  name, and the three caller-cleaned stack inputs are a selector, text
  pointer and scale. The function reads through context offsets `0x1c` and
  `0x34`, walks a signed-byte record count at owner offset `0x20`, compares
  the selector at wheel record offset `0x24`.
- **Check:** `objdump -d --start-address=0x498b4e/0x498e70`.
- **Verdict:** VERIFIED
- **Evidence:** `0x498b4e` begins `call 0x498e70` followed by
  `add $0xc,%esp` (three caller-cleaned dwords) and later
  `push $0x96d778` (a property-name pointer). Inside the handler:
  `mov 0x1c(%eax),%esi`, `mov 0x34(%eax),%eax`,
  `cmpb $0x0,0x20(%esi)`, `movsbl 0x24(%eax,%ebp,1),%ecx`.

### C02b — Suspension scaling rules (same section)
- **Claim:** Hard-point Y and suspension length multiply by scale, stiffness
  divides by scale, both damping stores multiply by `1.0 / scale`. The two
  damping calls parse the same source pointer with the same scalar format.
  This establishes neither separate authored compression/relaxation values
  nor physical units.
- **Check:** Not fully traced (needs complete `0x498e70` + `0x498cb0`
  disassembly).
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** In Ghidra, disassemble `0x498e70` and
  `0x498cb0` fully; identify the `divss`/`mulss` on the scale register and
  the two damping stores, and confirm they share one source pointer and one
  format string. The "no units" caveat is consistent with everything
  observed (no unit strings anywhere near these functions).

### C03 — Wheel sibling stride + slip-angle factor (same section)
- **Claim:** The wheel sibling uses the same `0x28` wheel-record stride. The
  binary32 slip-angle factor equals the rounded value of π/180, so
  degree-to-radian conversion is supported by the constant.
- **Check:** Searched the unpacked exe for float32(π/180); disassembled the
  wheel handler `0x498cb0` head.
- **Verdict:** PENDING-GHIDRA
- **Evidence:** float32(π/180) exists at exactly one file offset
  (`0x56ecf0`, VA `0x96fcf0`, bits `0x3c8efa35`). The wheel handler at
  `0x498cb0` mirrors the suspension handler's lookup shape
  (`mov $0x96d78c,%ecx` = `wheelsFriction`) but the `0x28` stride and the
  constant's *use* inside the handler were not traced. Check to run:
  disassemble `0x498cb0` fully and find the reference to VA `0x96fcf0`
  and the `0x28`-stride record walk.

### C04 — Dispatcher 00498810 calls both handlers (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "The dispatcher at `00498810` calls the suspension handler at
  `00498e70` and the wheel handler at `00498cb0`."
- **Check:** `objdump -d 0x498810–0x4988e0`; whole-`.text` scan for `E8`
  rel32 targeting `0x498e70` / `0x498cb0`.
- **Verdict:** UNVERIFIED
- **Evidence:** `0x498810`'s visible calls are to `0x81926a` (import),
  `0x493920` (scale-update) and `0x4954a0`; `0x4954a0` itself contains no
  calls to `0x498xxx` in `0x4954a0–0x495600`. The only direct `E8` callers
  of the handlers are thunks `0x498b4e` → `0x498e70` and `0x498ad1` →
  `0x498cb0`, and those thunks have **no** direct `E8` callers either
  (reached via function pointers / virtual dispatch, or from outside
  `.text`). The handlers are real; the dispatcher edge as stated is not
  confirmed by direct disassembly. Check to run: Ghidra indirect-call /
  xref analysis at `0x498810`, `0x498b4e`, `0x498ad1`.

### C05 — Spring initializer 004AA200 via 006E7450 (VEHICLE-PHYSICS.md)
- **Claim:** `0x004AA200` initializes the spring records using named,
  selector-indexed lookups by way of `0x006E7450`.
- **Check:** `objdump -d --start-address=0x4aa200 --stop-address=0x4aa400`.
- **Verdict:** VERIFIED
- **Evidence:** `call 0x6e7450` at `0x4aa22a`, `0x4aa2cc`, `0x4aa302`,
  interleaved with the fallback-constant loads (see C07).

### C06 — Low-level reader 007C3F40 (VEHICLE-PHYSICS.md)
- **Claim:** The reader at `0x007C3F40` reads a 32-bit value from
  `record+0x8c+4*index` after checking its count.
- **Check:** `objdump -d --start-address=0x7c3f40 --stop-address=0x7c3f90`.
- **Verdict:** VERIFIED
- **Evidence:** `cmp %eax,0x84(%ecx)` (count check, `-1` sentinel first),
  then `flds 0x8c(%ecx,%eax,4)` / `fstps (%eax)` — exactly
  `record+0x8c+4*index` as a float load/store.

### C07 — Fallback values (VEHICLE-PHYSICS.md, table)
- **Claim:** Scale fallback `1.0` at `0x0096312C`; spring strength `50.0` at
  `0x0096FD30` (loaded on the initializer's failed strength lookup path);
  spring damping `3.0` at `0x0096322C` (loaded on the failed damping path).
- **Check:** Read float32 at those VAs (VA→file offset via PE sections);
  `objdump` the initializer for the loads.
- **Verdict:** VERIFIED
- **Evidence:** VA `0x96312c` = float32 `1.0`, `0x96fd30` = `50.0`,
  `0x96322c` = `3.0` (all in `.rdata`). In `0x4aa200`:
  `movss 0x96312c,%xmm0` at `0x4aa209`,
  `movss 0x96fd30,%xmm0` at `0x4aa2d5`,
  `movss 0x96322c,%xmm0` at `0x4aa30b`.

### C08 — Binary32 rounding difference (VEHICLE-PHYSICS.md)
- **Claim:** For native binary32 input `7` and scale `3`, the initial damping
  path yields bits `0x40155555` and the live path yields `0x40155556`.
- **Check:** Python `struct` float32 arithmetic.
- **Verdict:** VERIFIED
- **Evidence:** `f32(7/3)` = `0x40155555` (direct division, correctly
  rounded); `f32(7 * f32(1/3))` = `0x40155556` (multiply by the rounded
  reciprocal). Exactly as claimed.

### C09 — Initializer divides by scale, damping in both record fields (VEHICLE-PHYSICS.md)
- **Claim:** The initializer divides strength and damping by scale, then
  places the resulting damping value in both record fields.
- **Check:** Not fully traced.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x4aa200` fully; confirm the
  `divss` by scale and the two damping-field stores.

### C10 — Live handler arithmetic split (VEHICLE-PHYSICS.md)
- **Claim:** The live axle handler at `0x00498E70` divides strength by scale
  but multiplies damping by an already rounded reciprocal.
- **Check:** Not fully traced.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x498e70` fully; identify the
  strength `divss` and the damping `mulss` by the reciprocal constant and
  compare with C08.

### C11 — Initializer spatial copies (VEHICLE-PHYSICS.md)
- **Claim:** The initializer copies two spatial values from offsets `+0x28`
  and `+0x34` of a `0x50`-stride source array into offsets `+0x20` and
  `+0x04` of the `0x30`-stride destination.
- **Check:** Not traced.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x4aa200` fully; confirm the
  `+0x28/+0x34` loads, the `0x50` source stride, the `+0x20/+0x04`
  stores and the `0x30` destination stride.

### C12 — Scale-update path 00493920 (VEHICLE-PHYSICS.md)
- **Claim:** The scale-update path at `0x00493920` scales existing spatial
  fields and all three existing spring fields.
- **Check:** `objdump -d 0x493920–0x493980`, grepped for `divss`/`mulss`.
- **Verdict:** PENDING-GHIDRA
- **Evidence:** `divss %xmm0,%xmm1` at `0x493959` and `mulss` at `0x49396a`,
  `0x493977` are present, consistent with scaling, but the field-by-field
  mapping was not traced. Check to run: full disassembly of `0x493920`
  with field offsets.

### C13 — Seven property names absent from archives (VEHICLE-PHYSICS.md)
- **Claim:** No literal match for the seven inspected property names was
  found in 441 PC archive members or 542 PS3 members (PC: stock
  `scripts.ga.pitlane-backup`, `common.ga`, `scenes.ga`, `Geometry.ga`;
  PS3: `scripts.sdat`, `common.ga`, `scenes.ga`, `Geometry.ga`, `menu.ga`).
- **Check:** Raw byte search for all seven names across all six PC archives
  and the unpacked exe; looked for member counts.
- **Verdict:** UNVERIFIED
- **Evidence:** Raw scan finds **0** hits for every name
  (`axlesHardPointsY`, `axlesSuspensionLengths`, `axlesSpringsStrength`,
  `axlesSpringsDamping`, `axlesSpringsDampingCompression`,
  `axlesSpringsDampingRelaxation`, `wheelsFriction`) in all six PC
  archives — consistent with the claim — but raw scans cannot see
  LZ-compressed payloads, so this is not proof of absence, and the member
  counts (441 / 542) cannot be checked without parsing the jkGA directories
  (see G02). PS3 side is NOT-CHECKABLE here (no PS3 files). Note:
  six of the seven names **do** exist in the unpacked exe `.rdata`
  (`axlesSpringsDampingRelaxation` does not; `axlesSpringsDampingCompression`
  does). The docs' own caveat ("a negative text scan does not establish
  the absence of serialized, encoded or generated settings") stands.

### C14 — Fallback values have no verified SI units (VEHICLE-PHYSICS.md)
- **Claim:** "The fallback values are specific to failed lookups in the PC
  code and have no verified SI units."
- **Check:** Searched the exe and docs for unit strings near the vehicle code.
- **Verdict:** VERIFIED
- **Evidence:** No unit annotations found anywhere in the checked material;
  the statement is accurate as a negative claim.

### C15 — Independent suspension rig model (VEHICLE-PHYSICS.md, "Independent suspension rig")
- **Claim:** `SmashCars::VehiclePhysics` rig: single sprung mass about static
  equilibrium, `-k/m × (x − road) − c/m × (velocity − road_velocity)`,
  fixed-step RK4 with shortened last step, smooth cosine bump, static sag
  `mg/k`, no tire / unsprung mass / travel stops / chassis coupling.
- **Check:** No source supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No `VehiclePhysics` source, binary, or demo `.ini` in the
  workspace.

### C16 — Suspension demo numbers (VEHICLE-PHYSICS.md, "Run the demonstration")
- **Claim:** The synthetic profile produces 1,001 samples over 2 seconds,
  natural frequency ~2.05 Hz, peak relative travel ~12.2 mm, peak
  sprung-mass acceleration ~3.36 m/s².
- **Check:** No source/data supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No `suspension-demo.ini` or rig binary to run.

### C17 — Vehicle test coverage (VEHICLE-PHYSICS.md)
- **Claim:** Tests cover binary32 transforms, fallback values, malformed
  profiles, endpoint timing, the closed-form free oscillator, damped energy
  decay and driven bump response; no original-runtime calibration in this
  phase.
- **Check:** No source/tests supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to run. (The binary32-transform part is
  independently reproduced in C08.)

## D. Geometry / materials / textures (code side)

### D01 — LevelMesh reference + RTTI size (FINDINGS.md, table)
- **Claim:** `00423880` references `game::LevelMesh` at `004239bb` and
  includes pointer arithmetic in the decompiler output. The RTTI table
  lists `game::LevelMesh` as 164 bytes.
- **Check:** `objdump -d 0x423880–0x4239d0`; `grep` typesTable.
- **Verdict:** VERIFIED
- **Evidence:** `push $0x9663d4` at exactly `0x4239bb`; VA `0x9663d4` is
  the `game::LevelMesh` RTTI name string (file offset `0x5653d4`).
  typesTable: `18F3721C | 164 | struct game::LevelMesh`.

### D02 — LevelMesh field rewrite at object offset 0x20 (ENGINE-ARCHITECTURE.md, table)
- **Claim:** `00423880` "rewrites a field at candidate object offset `0x20`
  after relative-address arithmetic."
- **Check:** Partial disassembly of `0x423880` (head + the `0x4239bb` region).
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x423880` fully; find the store
  to `+0x20` and the relative-address arithmetic that computes its base.
  (The `0x4239b5 or %eax,0xb45e80` fragment seen is consistent with
  address arithmetic but was not fully decoded.)

### D03 — LevelMeshLayer reference (ENGINE-ARCHITECTURE.md, table)
- **Claim:** `004237d0` references `game::LevelMeshLayer`.
- **Check:** `objdump -d 0x4237d0–0x423880`, grepped for the RTTI-name VAs.
- **Verdict:** VERIFIED
- **Evidence:** Immediates `0x9663bc` (`game::LevelMeshLayer`, file offset
  `0x5653bc`) and `0x9663d4` (`game::LevelMesh`) both appear in the range.

### D04 — PC SBF name table contents (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "The PC SBF name table includes texture and other resource names."
- **Check:** Dumped the SBF name-table regions (see G04).
- **Verdict:** VERIFIED
- **Evidence:** M01 SBF name table at file offset `9729+4056` contains
  `TimesNewRoman_r_30.tex`, `font_forte_4`, `arialblack…`, `Impact3`,
  `m01_t…_atlas`, `caustics_001`, etc. (fragmented by the LZ stream's
  control bytes, but legible). `mediterranean` SBF table at `38333+22228`
  contains `P_1_zabor_01.tex`, `lightmap12`, `L_1_f_beton_1_sp_bump`, etc.

### D05 — PC vs PS3 geometry packaging (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "PC geometry and PS3 `.geomdata` are packaged differently."
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** PC side: `Geometry.ga` entries are SBF-wrapped (88 SBF
  magics, see G08). PS3 side cannot be compared here.

### D06 — 00429000 references Textures/ (ENGINE-ARCHITECTURE.md, table)
- **Claim:** `00429000` repeatedly references `Textures/`.
- **Check:** `objdump -d 0x429000–0x429100`, grepped for the string VA.
- **Verdict:** VERIFIED
- **Evidence:** Immediate `0x9668e0` (the `Textures/` string, file offset
  `0x5658e0`) appears in the function. (Exact repetition count inside the
  function was not enumerated; at least one reference is confirmed and the
  string exists at VA `0x9668e0` and `0x96b609`.)

## E. Multiplayer / lobby (code side)

### E01a — Registration function 0061e590: searchRandomRooms + createAndJoinRoom (FINDINGS.md, table)
- **Claim:** `0061e590` registers strings including `searchRandomRooms` and
  `createAndJoinRoom`.
- **Check:** `objdump -d 0x61e590–0x61e800`, grepped for the string VAs.
- **Verdict:** VERIFIED
- **Evidence:** `push $0x938d74` (`searchRandomRooms`) inside the function;
  `push $0x938e04` (`createAndJoinRoom`) at `0x61e72a`. The function uses
  the shared registration helpers (`call 0x6ecd70/0x6ecda0/0x6ece20`).

### E01b — Registration function 0061e590: passConnexionsToManager (same claim)
- **Claim:** `0061e590` also registers `passConnexionsToManager`.
- **Check:** Same disassembly; whole-file scan for the string VA `0x938f60`.
- **Verdict:** UNVERIFIED
- **Evidence:** No `0x938f60` immediate in `0x61e590–0x61e800`. The string
  **is** referenced from code at VAs `0x61def6` and `0x61e994` (file
  offsets `0x21d2f6`, `0x21dd94`) — nearby registration code, but outside
  the `0x61e590` function. The name is registered *somewhere* nearby; the
  attribution to `0x61e590` specifically is not confirmed.

### E02 — Manager registration 0061c7d0 (FINDINGS.md, table)
- **Claim:** `0061c7d0` references `sc2net` and `Manager`, with registration
  strings `instance` and `associateNames`.
- **Check:** `objdump -d 0x61c7d0–0x61c820`; string lookups.
- **Verdict:** VERIFIED
- **Evidence:** `push $0x938ba0` (`instance`), `push $0x938c34`
  (`associateNames`), `push $0x938c44` (`Manager`) in the function; calls
  to the registration helpers `0x6ecd70/0x6ecda0/0x6ece70` at `0x61c7d6`,
  `0x61c7e3`, `0x61c802`, `0x61c819`. `sc2net` occurs 48 times in the exe.

### E03 — Create/join/search candidates + critical sections (FINDINGS.md, table)
- **Claim:** `00696030`, `00695ec0`, `00695e00` are create/join/search
  candidates dispatching to different helpers; the search candidate has
  imported calls to `EnterCriticalSection` and `LeaveCriticalSection`.
- **Check:** Wrapper call sites (see E06); `objdump` of `0x695e00`;
  import-table parse for the two KERNEL32 thunks.
- **Verdict:** VERIFIED
- **Evidence:** `0x695e00`: `call *0x91a154` (EnterCriticalSection IAT)
  at `0x695e2e` and `call *0x91a15c` (LeaveCriticalSection IAT) at
  `0x695e42`. (The `searchRandomRooms` destination `0x695d50` has the same
  pair at `0x695d7e`/`0x695d92`.) Import directory confirms both thunks
  (`EnterCriticalSection` VA `0x91a154`, `LeaveCriticalSection`
  VA `0x91a15c`, KERNEL32.dll).

### E04a — Computed calls at 0043420e (FINDINGS.md, table)
- **Claim:** The `004341e0` listing "has computed calls at `0043420e` and
  elsewhere."
- **Check:** `objdump -d 0x4341e0–0x434230`.
- **Verdict:** VERIFIED
- **Evidence:** `mov 0x8(%edx),%eax; call *%eax` at exactly `0x43420e`
  (after `mov 0x20(%ebx),%ecx; mov (%ecx),%edx`), plus a second computed
  call at `0x434217` (`mov 0xc(%edx),%eax; call *%eax`).

### E04b — 004341e0 references gameData and timeSync (same claim)
- **Claim:** `004341e0` references `gameData` and `timeSync`.
- **Check:** String search; the function was not fully grepped for those VAs.
- **Verdict:** UNVERIFIED
- **Evidence:** The strings exist in `.rdata` (`gameData` VA `0x966e94`,
  `timeSync` VA `0x966ea0`, adjacent entries), but their reference inside
  the `0x4341e0` function was not directly confirmed. Check to run:
  `objdump -d 0x4341e0–0x434600 | grep -E "966e94|966ea0"`.

### E05 — Activation routine 00433ea0 (FINDINGS.md, table)
- **Claim:** "Four decoded instructions clear `EAX`, store zero to a byte at
  `ECX+0x34` and a dword at `ECX+0x20`, then return. The `activate` wrapper
  calls it at `0061daa1`, as confirmed by direct disassembly."
- **Check:** `objdump -d 0x433ea0–0x433ec0` and `0x61da90–0x61db00`.
- **Verdict:** VERIFIED
- **Evidence:** `0x433ea0: xor %eax,%eax; mov %al,0x34(%ecx);
  mov %eax,0x20(%ecx); ret` — exactly the four instructions.
  `0x61daa1: call 0x433ea0` in the `activate` wrapper at `0x61da90`.

### E06 — Lua binding → wrapper → native destination table (FINDINGS.md, "PC multiplayer entry path")
- **Claim:** `activate` `0061da90`→`00433ea0` (call at `0061daa1`);
  `activeLobby` `0061e520`→`00433f60` (call at `0061e533`, accessor reads
  receiver offset `0x20`); `createAndJoinRoom` `0061cfa0`→`00696030`
  (call at `0061d049`); `joinRoom` `0061cf40`→`00695ec0` (call at
  `0061cf76`); `searchRandomRooms` `0061cdc0`→`00695d50` (call at
  `0061ce3b`); `searchRooms` `0061ce70`→`00695e00` (call at `0061cf17`).
- **Check:** `objdump` each wrapper and call site.
- **Verdict:** VERIFIED
- **Evidence:** All six call sites confirmed byte-exact:
  `0x61daa1: call 0x433ea0`; `0x61e533: call 0x433f60`;
  `0x61d049: call 0x696030`; `0x61cf76: call 0x695ec0`;
  `0x61ce3b: call 0x695d50`; `0x61cf17: call 0x695e00`. And
  `0x433f60` is `mov 0x20(%ecx),%eax; ret` — the `+0x20` accessor.

### E07 — LobbyMng vtable 00966f1c (FINDINGS.md, "PC lobby object lifecycle")
- **Claim:** "Direct PE disassembly and MSVC RTTI identify
  `net::lobby::LobbyMng` at vtable `00966f1c`."
- **Check:** Read dwords at VA `0x966f1c`; RTTI string search; check the
  installer in `0x433f70`.
- **Verdict:** VERIFIED
- **Evidence:** VA `0x966f1c` (`.rdata`): `+0x0 = 0x00433fe0`,
  `+0x4 = 0x00433ed0` (both in `.text`); the dword before it points at the
  RTTI complete-object-locator area (`0x0098bd84`). The constructor at
  `0x433f70` installs it: `movl $0x966f1c,(%esi)` at `0x433f83`. The
  mangled RTTI name `.?AVLobbyMng@lobby@net@@` is present twice
  (file offsets `0x5f55d5`, `0x5f5600`), plus
  `.?AV?$Singleton@VLobbyMng@lobby@net@@@cstl@@`. (Entries past `+0x4`
  are string data — `Player6`/`Player5`/… — not vtable slots; the vtable
  as installed appears to be a 2-entry table, consistent with the class
  having only the destructor + the `0x433ed0` routine virtual. See E12.)

### E08 — "net::lobby::LobbyMng" as a contiguous string (coordinator note, re-checked)
- **Claim (implied by the docs' naming):** The demangled name
  `net::lobby::LobbyMng` appears in the binary.
- **Check:** Whole-file byte search for `net::lobby::LobbyMng`.
- **Verdict:** FAILED
- **Evidence:** Zero occurrences. The name exists only in MSVC-mangled RTTI
  form (`.?AVLobbyMng@lobby@net@@`, see E07). This does not invalidate the
  vtable identification, but the demangled string itself is not in the exe.

### E09 — Manager construction path (FINDINGS.md, "PC lobby object lifecycle")
- **Claim:** "Its construction path `0047bdf0` calls `00433f70` and stores
  the manager in global `00b461dc`."
- **Check:** `objdump -d 0x47bdf0–0x47bf00`.
- **Verdict:** VERIFIED
- **Evidence:** `call 0x433f70` at `0x47be59`;
  `mov %eax,0xb461dc` at `0x47be5e`; `cmpl $0x0,0xb461dc` at `0x47be2d`.

### E10 — LobbyMng.instance wrapper reads the global (same section)
- **Claim:** "The Lua `LobbyMng.instance` wrapper at `0061e4c0` reads that
  global."
- **Check:** `objdump -d 0x61e4c0–0x61e520`.
- **Verdict:** VERIFIED
- **Evidence:** `mov 0xb461dc,%edi` at `0x61e4c1`, followed by a null test
  and the Lua userdata wrap.

### E11 — LobbyMng+0x20 mutation table (same section)
- **Claim:** `00433f8e` ctor initializes the field to zero; `00433ea5` Lua
  activation path writes zero; `00434045` destructor clears the field after
  teardown; `00434097` separate cleanup routine takes the previous pointer
  and clears the field before processing it.
- **Check:** `objdump` at all four addresses.
- **Verdict:** VERIFIED
- **Evidence:** `0x433f8e: mov %ebx,0x20(%esi)` (ebx=0);
  `0x433ea5: mov %eax,0x20(%ecx)` (eax=0, see E05);
  `0x434045: movl $0x0,0x20(%esi)`;
  `0x434094: mov 0x20(%ecx),%esi; 0x434097: movl $0x0,0x20(%ecx)`.
  All four are exact zero-stores to `+0x20`.

### E12 — 00433ed0 vtable entry behaviour (same section)
- **Claim:** "The `00433ed0` vtable entry reads the pointer and calls lobby
  routines when the pointer is present."
- **Check:** Confirmed the slot; body not traced.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** `0x433ed0` is vtable slot `+0x4` at
  `0x966f1c+4` (see E07). Disassemble `0x433ed0` fully and confirm it
  loads `+0x20`, tests for null, and dispatches lobby routines.

### E13 — No nonzero assignment to LobbyMng+0x20 in 00433d00–00434810 (same section)
- **Claim:** "No nonzero assignment or address-taking instruction for this
  field was identified in the inspected `00433d00–00434810` range."
  (Docs note this is local coverage only.)
- **Check:** The four sites in E11 were verified; the full range was not
  scanned instruction-by-instruction.
- **Verdict:** UNVERIFIED
- **Evidence:** Only the four E11 sites plus the accessor at `0x433f60`
  were examined. Check to run: disassemble `0x433d00–0x434810` fully and
  list every instruction touching `+0x20` of the manager object.

### E14a — SimplePagingLobby ctor: +0x38 install + sync init (same section)
- **Claim:** "Function `00696280` installs that type's vtables at object
  offsets `0` and `0x38` and initializes synchronization state, consistent
  with a constructor."
- **Check:** `objdump -d 0x696280–0x6962e0`.
- **Verdict:** VERIFIED
- **Evidence:** `movl $0x93d9ec,0x38(%esi)` at `0x6962b9` (vtable-pointer
  store at `+0x38`); `lea 0x3c(%esi),%ecx; call 0x688e50` at
  `0x6962b1` (sync-object init at `+0x3c`); `push $0x93de54`
  (`net::sp-lobby`) at `0x69628c`.

### E14b — SimplePagingLobby ctor: offset-0 vtable install (same claim)
- **Claim:** The `0`-offset vtable is also installed by `00696280`.
- **Check:** Head of `0x696280` shows a 16-byte copy from `[ecx]` and a call
  to `0x6920e0`; no explicit `movl $vtable,0x0(%esi)` was seen.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x696280` fully (including
  through the `0x6920e0` call) and locate the store to `(%esi)`.

### E15 — No caller for 00696280 (same section)
- **Claim:** "The current Ghidra call graph has no caller for that address.
  A separate PE byte scan found neither a matching `E8`/`E9` relative call
  or jump in the executable section nor a literal 32-bit copy of the address
  in the scanned PE sections."
- **Check:** Whole-`.text` scan for `E8` rel32 targeting `0x696280`;
  whole-file scan for the LE dword `0x00696280`.
- **Verdict:** VERIFIED
- **Evidence:** Zero `E8` callers; zero occurrences of the LE dword
  `0x00696280` anywhere in the file. (Caveat: the `E9` relative-jump half
  of the scan was not re-run here; the `E8` + literal-copy halves are
  clean. The docs' own caveat stands: computed targets, external
  initialization and alternate entry points are not covered.)

### E16 — Callback functions push their names at +3 (PHASES-4-6.md, "Phase 5")
- **Claim:** `onSearchComplete` `00695860` (name at `00695863`),
  `onRoomJoinComplete` `006958b0` (name at `006958b3`),
  `onRoomMessage` `006959a0` (name at `006959a3`),
  `onConnexionComplete` `006959f0` (name at `006959f3`),
  `onMasterConnectionBroken` `00695b30` (name at `00695b33`).
- **Check:** `objdump` each function head; resolve each pushed VA to a string.
- **Verdict:** VERIFIED
- **Evidence:** All five share the prologue `push %ebx; push %esi;
  push %edi; push $0x93dcXX` at `+3`:
  `0x695863: push $0x93dc94` = `onSearchComplete`;
  `0x6958b3: push $0x93dcb4` = `onRoomJoinComplete`;
  `0x6959a3: push $0x93dd18` = `onRoomMessage`;
  `0x6959f3: push $0x93dd34` = `onConnexionComplete`;
  `0x695b33: push $0x93ddcc` = `onMasterConnectionBroken`.
  Each then does `mov %ecx,%esi; mov $0x693bXX,%edi`.

### E17 — Callback RTTI suffixes (PHASES-4-6.md, "Phase 5")
- **Claim:** RTTI suffixes `165` (`onSearchComplete`), `170`
  (`onRoomJoinComplete`), `185` (`onRoomMessage`), `190`
  (`onConnexionComplete`), `210` (`onMasterConnectionBroken`), `181`
  (`onAllMachinesAreLoaded`, a game-event).
- **Check:** `grep` typesTable for the callback names; searched the exe.
- **Verdict:** UNVERIFIED
- **Evidence:** None of the six names appears in
  `SmashCars.exe.typesTable.txt`. The suffixes presumably come from the
  Ghidra RTTI records, which were not supplied. Check to run: in Ghidra,
  open the RTTI/class records for the `net::lobby` callback types and read
  the suffix fields.

### E18 — onAllMachinesAreLoaded string reference (PHASES-4-6.md, "Phase 5")
- **Claim:** "String reference at `004704ea` inside `004702c0`."
- **Check:** `objdump -d 0x4702c0–0x470520`; resolve the pushed VA.
- **Verdict:** VERIFIED
- **Evidence:** `0x4704ea: push $0x96ab88`; VA `0x96ab88` is
  `onAllMachinesAreLoaded` (file offset `0x569b88`, followed by
  `onLobbyDeactivated`). The `0x4702c0` function stores event-name
  pointers into a table (`movl $0x96bc10,0x18(%esi)`, etc.).

### E19 — Lua consumers of the callbacks (PHASES-4-6.md, "Phase 5")
- **Claim:** `Multiplayer.lua:733` (search), `:676` (join), `:1093` (message,
  some branches pass message-derived text into `datagen.Script2Tbl`),
  `:987` + `:1036` (`passConnexionsToManager`), `:914` (disconnection).
- **Check:** Raw search of `scripts.ga` for the Lua identifiers.
- **Verdict:** UNVERIFIED
- **Evidence:** The Lua payloads in `scripts.ga` are LZ-compressed in the
  archive (readable text is fragmented by control bytes): `searchRandomRooms`,
  `onSearchComplete`, `onRoomMessage`, `passConnexionsToManager`,
  `luaGoToMultiPlayer` all score 0 raw hits; only fragments survive
  (`RandomRooms` 1, `Multiplayer.lua` 1, `Script2Tbl` 1). Line numbers cannot
  be checked without extracting the archive. Check to run: extract
  `Multiplayer.lua` with the workbench `ArchiveReader` and read the cited
  lines.

### E20 — Manager singleton vs active lobby are distinct (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "The PC lobby constructor candidate and manager singleton are
  distinct."
- **Check:** E07/E09/E10/E14a.
- **Verdict:** VERIFIED
- **Evidence:** Singleton: global `0xb461dc`, constructed by `0x47bdf0` →
  `0x433f70`. Active lobby: field `+0x20` of the manager object, read by
  `0x433f60` / written by the four E11 sites. Constructor candidate:
  separate function `0x696280` (`SimplePagingLobby`).

## F. Scene / common-resource loading

### F01 — LoadScene wrapper 0062d730 (ENGINE-ARCHITECTURE.md, "Scene requests")
- **Claim:** `LOADER.LoadScene` at `0062d730` marshals two Lua arguments and
  dispatches through receiver vtable offset `+0x08` at `0062d78f`. The call
  takes its receiver in `ECX`. The wrapper pushes a Lua boolean from the low
  byte of the result.
- **Check:** `objdump -d 0x62d730–0x62d7b0`.
- **Verdict:** VERIFIED
- **Evidence:** `0x62d787: mov 0x8(%eax),%edx; 0x62d78f: call *%edx`
  (vtable `+0x08` dispatch at exactly `0x62d78f`); then
  `movzbl %al,%eax; push %eax; call 0x67bc80` (lua_pushboolean) and
  `mov $0x1,%eax; ret`. The two Lua arguments are fetched with the
  `0x67b610`/`0x67b8b0` helpers beforehand.

### F02 — gm::LOADER vtable + ctor (same section)
- **Claim:** `gm::LOADER` is identified by MSVC RTTI at the vtable
  `0096a514`, installed by the constructor at `00469c30` after base
  construction. Its `+0x08` entry is `00469cd0`.
- **Check:** Read dwords at VA `0x96a514`; `objdump` `0x469c30` range for the
  install.
- **Verdict:** VERIFIED
- **Evidence:** Vtable at VA `0x96a514`: `+0x0=0x00469c80`,
  `+0x4=0x00469f90`, `+0x8=0x00469cd0`, `+0xc=0x00469d50`,
  `+0x10=0x00469d60`, `+0x14=0x00469a30`, `+0x18=0x006c5510`,
  `+0x1c=0x00469ec0`, … (all in `.text`). The `0x96a514` immediate appears
  in the `0x469c30` constructor range. The RTTI name `gm::LOADER` string is
  at VA `0x96a4c8`. (The "after base construction" ordering detail was not
  separately traced.)

### F03 — 00469cd0 request gate + MenuEntry (same section)
- **Claim:** `00469cd0` rejects a request if the byte at receiver offset
  `+0x4d9` is already set. On acceptance it sets the byte and records the
  two arguments. A case-insensitive `Menu` prefix selects `MenuEntry` for
  the second value.
- **Check:** `objdump -d 0x469cd0–0x469e00`.
- **Verdict:** VERIFIED
- **Evidence:** `cmpb $0x0,0x4d9(%edi)` at `0x469cd3`;
  `movb $0x1,0x4d9(%edi)` at `0x469d0f`;
  `mov $0x96a48c,%ebx` at `0x469cfc` (VA `0x96a48c` = `MenuEntry`).
  (The case-insensitive compare itself is inside the called helper
  `0x446fb0`; the `MenuEntry` selection pointer is confirmed here.)

### F04a — 0046a021 clears the saved request flag (same section)
- **Claim:** "At `0046a021` it clears the saved request flag."
- **Check:** `objdump -d 0x469f90–0x46a030`.
- **Verdict:** VERIFIED
- **Evidence:** `0x46a004: cmpb $0x0,0x4d9(%ebx); 0x46a021: movb $0x0,0x4d9(%ebx)`
  — exact.

### F04b — 00469f90 advances common-loader work / checks pending slots (same section)
- **Claim:** "The derived `+0x04` update routine at `00469f90` advances
  common-loader work and checks for pending slots before reaching the scene
  request."
- **Check:** `objdump -d 0x469f90–0x46a030` (calls seen: `0x651190`,
  `0x4312a0`, `0x40acc0`).
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x469f90` fully and map its
  calls/slot checks to the common-loader slot array.

### F04c — Forwards at 0046a0d8 / 0046a0eb (same section)
- **Claim:** "One branch forwards the saved values to `006c5600` at
  `0046a0d8`, then calls `006c5c80` at `0046a0eb`."
- **Check:** Not examined (beyond the `0x46a030` window).
- **Verdict:** UNVERIFIED
- **Evidence:** Check to run: `objdump -d 0x46a080–0x46a100 | grep -E
  "6c5600|6c5c80"`.

### F05 — 006c5600 stages work in state 2 (same section)
- **Claim:** "`006c5600` stages accepted work in state `2` when the base
  loader is idle."
- **Check:** `objdump -d 0x6c5600–0x6c56b0`.
- **Verdict:** VERIFIED
- **Evidence:** `cmpl $0x0,0x38c(%esi)` at `0x6c5603` (idle check on the
  state field at `+0x38c`); `movl $0x2,0x38c(%esi)` at `0x6c561e`.

### F06 — 006c5c80 dispatches state 2 to 006c59d0 (same section)
- **Claim:** "The update at `006c5c80` dispatches state `2` to `006c59d0`."
- **Check:** `objdump -d 0x6c5c80–0x6c5d00`, grepped for `6c59d0`.
- **Verdict:** VERIFIED
- **Evidence:** Reference to `0x6c59d0` present in the `0x6c5c80` function
  (state-2 dispatch target).

### F07 — 006c59d0 final stage selects state 0 / 1 (same section)
- **Claim:** "At its final stage, `006c59d0` selects idle state `0` for an
  empty requested path and state `1` for a nonempty path."
- **Check:** `objdump -d 0x6c59d0–0x6c5c80`.
- **Verdict:** VERIFIED
- **Evidence:** Jump-table dispatch `jmp *0x6c5bdc(,%ecx,4)` at `0x6c5a4f`
  (table entries all local blocks `0x6c5a56–0x6c5aea`);
  `mov %edi,0x38c(%esi)` at `0x6c5a63` (computed state store) and
  `movl $0x1,0x38c(%esi)` at `0x6c5a73` (state-1 store); the function also
  calls the timer routine `0x692510` at `0x6c5a10`.

### F08 — State 1 dispatches to 006c56b0 (same section)
- **Claim:** "State `1` dispatches to `006c56b0`, which contains the
  `Loading file %s...` reference and advances loader stages."
- **Check:** Jump table at `0x6c5bdc` read directly (8 entries).
- **Verdict:** UNVERIFIED
- **Evidence:** The `0x6c59d0` jump table entries are `0x6c5a56`,
  `0x6c5a84`, `0x6c5a94`, `0x6c5aa2`, `0x6c5abe`, `0x6c5acc`,
  `0x6c5adc`, `0x6c5aea` — all local blocks, none is `0x6c56b0`. The
  `0x6c56b0` dispatch, if it exists, happens elsewhere in the state
  machine (possibly from the `0x6c5c80` updater). The `Loading file %s`
  part of the claim is verified separately in F09.

### F09 — 006c56b0 contains the Loading file %s reference (same section)
- **Claim:** "`006c56b0` … contains the `Loading file %s...` reference and
  advances loader stages."
- **Check:** Whole-file scan for the LE dword of the string VA;
  `objdump -d 0x6c56b0–0x6c59d0`.
- **Verdict:** VERIFIED
- **Evidence:** Exactly one immediate reference to the string in the whole
  file: `push $0x93f6bc` at `0x6c5829`, inside the `0x6c56b0` function
  (which spans `0x6c56b0–0x6c592f`). The string `Loading file %s...` is at
  VA `0x93f6bc` (file offset `0x53e6bc`). The function also performs the
  vtable `+0x14` dispatch and the `+0x380`/`+0x388` stage-counter updates.

### F10 — ForceUnloader 0062d7b0 (same section)
- **Claim:** "`ForceUnloader` at `0062d7b0` calls vtable slot `+0x18` and
  returns its boolean result."
- **Check:** `objdump -d 0x62d7b0–0x62d7e0` (via binary-mode and PE disassembly).
- **Verdict:** VERIFIED
- **Evidence:** `mov (%eax),%ecx; mov (%ecx),%eax; mov 0x18(%eax),%edx;
  call *%edx; movzbl %al,%eax; push %eax; call 0x67c080`
  (lua_pushboolean); `mov $0x1,%eax; ret`.

### F11 — gm::LOADER +0x18 slot is 006c5510, writes state 2 at +0x38c (same section)
- **Claim:** "For `gm::LOADER` the slot points to `006c5510`, which resets
  internal fields and writes state `2` at `+0x38c`."
- **Check:** Vtable dump (F02); `objdump -d 0x6c5510–0x6c5560`.
- **Verdict:** VERIFIED
- **Evidence:** Vtable `+0x18` = `0x006c5510`. In `0x6c5510`:
  `movl $0x2,0x38c(%esi)` at `0x6c551e`; the function also zeroes/checks
  `0x38c` (`cmpl $0x1,0x38c(%ecx)` at `0x6c5550`) and calls `0x81d950`.
  (The full field-reset list was not traced.)

### F12 — GetSBFLoader 0062dab0 (same section)
- **Claim:** "`GetSBFLoader` at `0062dab0` reads active-loader field `+0x38`
  through `006c5140`. It returns nil when that lookup is null and otherwise
  wraps the pointer using the Lua registry entry set by the
  `SBF_LOADER_FAST` registration at `0062c050`."
- **Check:** `objdump -d 0x62dab0–0x62db10` and `0x62c050–0x62c0c0`.
- **Verdict:** VERIFIED
- **Evidence:** `0x62dab0: call 0x6c5140; mov %eax,%edi; test %edi,%edi;
  je 0x62daf3` (nil path); `mov 0x9b3140,%eax` (registry entry) at
  `0x62dacf`. At `0x62c050`: `push $0x93a258` (`SBF_LOADER_FAST`) at
  `0x62c07f` followed by `call 0x6ecda0`.

### F13 — 006c5140 reads active-loader field +0x38 (same section)
- **Claim:** `006c5140` reads active-loader field `+0x38`.
- **Check:** `objdump -d 0x6c5140–0x6c5180`.
- **Verdict:** VERIFIED
- **Evidence:** `mov 0xa0a108,%eax; test %eax,%eax; je; mov 0x38(%eax),%eax; ret`
  — exactly a global-pointer deref plus `+0x38` field read.

### F14 — Old function index gaps (same section)
- **Claim:** "The old function index treated `0062d730`, `0062dab0`,
  `00469cd0` and `00469f90` as addresses without function records."
- **Check:** No old index was supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** All four are real functions per disassembly (F01, F12, F03,
  F04a), so the gap, if it existed, is now closable — but the old index
  itself cannot be checked.

### F15a — A cfg.lua names mediterranean (ENGINE-ARCHITECTURE.md, "Common resources")
- **Claim:** "Stock `levels/m01/cfg.lua:1` names `mediterranean`."
- **Check:** Raw search of `scripts.ga` for `mediterranean` and cfg paths.
- **Verdict:** VERIFIED
- **Evidence:** A cfg.lua fragment in `scripts.ga` reads
  `common_data_list = {'mediterranean'}` (14 raw `mediterranean` hits in
  the archive), and the debug path `D:\SC2\Work\Prog\Scripts\levels\m01\cfg.lua`
  is present. (Whether it is line 1 of *that* file is F15b.)

### F15b — It is levels/m01/cfg.lua line 1 (same claim)
- **Claim:** The `mediterranean` naming is at line 1 of `levels/m01/cfg.lua`.
- **Check:** Line numbers need clean Lua text; the archive payload is
  LZ-fragmented (see E19).
- **Verdict:** UNVERIFIED
- **Evidence:** The readable fragment sits next to a `break_off_test` debug
  path in the raw stream, so file/line attribution cannot be established
  from raw bytes. Check to run: extract `levels/m01/cfg.lua` and read line 1.

### F16 — base_loader.lua:243–244 (same section)
- **Claim:** "`base_loader.lua:243–244` forwards each configured common
  dependency with the `common/` prefix and no immediate flag."
- **Check:** Raw search (`common/` 2 hits, `base_loader` 2 hits, but no
  line structure).
- **Verdict:** UNVERIFIED
- **Evidence:** Line numbers need extraction (see E19).

### F17 — add_utils.lua:463–470 (same section)
- **Claim:** "`add_utils.lua:463–470` appends `.sbf`, checks
  `game.isSbfAlreadyLoaded` and selects `load` or `loadNow` using that flag."
- **Check:** Raw search (`add_utils` 8 hits, `loadNow` 1 hit).
- **Verdict:** UNVERIFIED
- **Evidence:** Line numbers and the `isSbfAlreadyLoaded` branch need
  extraction (see E19).

### F18 — mediterranean.sbf declared size 13,538,370 (same section)
- **Claim:** "`common.ga` contains the corresponding `/mediterranean.sbf`
  member with a declared decoded size of 13,538,370 bytes."
- **Check:** Searched `common.ga` for LE u32 `13538370` (`0xCE8B12`); located
  the member's SBF header.
- **Verdict:** UNVERIFIED
- **Evidence:** The member exists (`mediterranean.sbf` name at file offset
  `38398`, SBF magic at `38333`, name table at `+22228` with texture names).
  But LE u32 `13538370` appears **nowhere** in `common.ga` — the declared
  size must live in the jkGA directory entry, which cannot be parsed here
  (see G02).

### F19 — Same helper for immediate and deferred calls (same section)
- **Claim:** "The same Lua helper is used for both immediate and deferred
  calls at `base_loader.lua:231–234`."
- **Check:** Needs clean Lua text.
- **Verdict:** UNVERIFIED
- **Evidence:** See E19/F16.

### F20a — Common-resource method chains + slot constants (same section, table)
- **Claim:** `load` `00622b00` → `0040aa50` → `00651710`, scanning up to 64
  eight-byte slots for status `0x101`/`0x201`, calling the loader at slot
  offset `+4`; start result `5` stores `0x201`, other results store
  `0x1010`. `loadNow` `00622b50` → `0040aaa0` → `00651710`;
  `unload` `00622bb0` → `0040ab20`; `unloadAll` `00622c00` → `0040aba0`.
- **Check:** `objdump` of `0x622b00`, `0x622b50`, `0x622bb0`, `0x622c00`,
  `0x40aa50`, `0x40ab20`.
- **Verdict:** VERIFIED
- **Evidence:** `0x622b00` calls `0x40aa50` at `0x622b38`;
  `0x622b50` reaches `0x40aaa0`; `0x622bb0` calls `0x40ab20` at
  `0x40ab87`→`0x651070` (unload worker); `0x622c00` calls `0x40aba0`.
  In `0x40aa50`: `cmp $0x101` / `cmp $0x201` (slot-status scan),
  `cmp $0x40,%esi` and `cmp $0x40,%eax` (64-slot loop bound),
  `call 0x651710` (twice: `0x40aa81`, `0x40aae2`),
  `movl $0x201,(%esi)` and `movl $0x1010,(%esi)` (result stores),
  `cmpl $0x401,(%esi)` at `0x40ab10`, `call 0x40ad70` (polling) at
  `0x40ab01`. (Note: `0x40aaa0` falls *inside* the `0x40aa50` function
  body — it is a mid-function label (the slot-scan loop entry), not a
  separate function.)

### F20b — Exact Lua return/boolean semantics of load/loadNow/unload/unloadAll (same table)
- **Claim:** `load` returns zero Lua values; `loadNow` returns false when no
  slot / on result `5`, true only when the resulting state is `0x401`;
  `unload`/`unloadAll` mark slots `0x2010` and return zero values.
- **Check:** Not fully traced (return-value paths in the four wrappers).
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Trace the four wrappers' Lua-stack returns
  (`0x622b00`, `0x622b50`, `0x622bb0`, `0x622c00`) and the `0x2010`
  stores in `0x40ab20`/`0x40aba0`.

### F21a — Polling converts 0x1010 → 0x401 (same section)
- **Claim:** "Polling at `0040ad70` converts loader result `0` from loading
  (`0x1010`) to loaded (`0x401`)."
- **Check:** `objdump -d 0x40ad70–0x40af00`.
- **Verdict:** VERIFIED
- **Evidence:** `cmp $0x1010,%ecx` at `0x40ada8`;
  `movl $0x401,(%esi)` at `0x40adb0`. The function opens with
  `call 0x651190; cmp $0x5,%eax; ja …; jmp *0x40ae30(,%eax,4)` — a
  switch on the loader result `0..5`.

### F21b — Results 1 and 2 pass 100000 to 006510e0 (same section)
- **Claim:** "Results `1` and `2` pass `100000` to `006510e0`."
- **Check:** Same disassembly + the jump table at `0x40ae30`.
- **Verdict:** VERIFIED
- **Evidence:** Jump-table entries for results 1 and 2 both point at
  `0x40adfe`, where `push $0x186a0` (`100000`) at `0x40adfe` is followed
  by `call 0x6510e0` at `0x40ae05`.

### F21c — Polling: 0x2010 → 0x101, notifications +0xd4/+0xd8, result 5 → 0x201 (same section)
- **Claim:** Polling converts unloading (`0x2010`) to reusable (`0x101`);
  "These branches issue virtual notifications at offsets `+0xd4` and
  `+0xd8` respectively. Result `5` records `0x201`."
- **Check:** Partial disassembly of `0x40ad70` only.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x40ad70` fully; find the
  `0x2010`→`0x101` store, the `0x201` store for result 5, and the two
  virtual-call sites, confirming the `+0xd4` / `+0xd8` vtable offsets.
  (A virtual dispatch fragment `mov 0xa78e0c,%ecx; mov 0x18(%ecx),%edx;
  mov 0x4(%edx),%edx` was seen at `0x40adb6`, consistent with
  notifications, but not mapped to the offsets.)

### F22a — Worker calls the wait routine (same section)
- **Claim:** "The worker at `00702520` adds it [100000] to the current timer
  reading before calling the wait routine at `00770740`."
- **Check:** `objdump -d 0x702520–0x702580`, grepped for `770740`.
- **Verdict:** VERIFIED
- **Evidence:** A call to `0x770740` is present in the `0x702520`
  function. (The timer-reading + `100000` arithmetic is F22b.)

### F22b — Worker adds 100000 to the timer reading (same claim)
- **Claim:** The `+100000` / timer-reading arithmetic in `0x702520`.
- **Check:** Not traced.
- **Verdict:** PENDING-GHIDRA
- **Evidence / check to run:** Disassemble `0x702520` fully; confirm the
  timer read (`0x692510`?) and the `+100000` add before `call 0x770740`.

### F23 — Timer routine milliseconds (same section)
- **Claim:** "Timer routine `00692510` multiplies counter ticks by 1,000 and
  divides by the configured frequency, which supports milliseconds for this
  deadline offset."
- **Check:** `objdump -d 0x692510–0x692560`, grepped for the constant.
- **Verdict:** PENDING-GHIDRA
- **Evidence:** The constant `1000` (`0x3e8`) is present in the function,
  consistent with the claim, but the multiply/divide sequence and the
  frequency source were not traced. Check to run: full disassembly of
  `0x692510`.

### F24 — Menu script luaGoToMultiPlayer routing (FINDINGS.md, "PC multiplayer entry path")
- **Claim:** "Its menu `script.lua` routes `luaGoToMultiPlayer` to Options
  at lines 243–244."
- **Check:** Raw search of `scripts.ga` for `luaGoToMultiPlayer`.
- **Verdict:** UNVERIFIED
- **Evidence:** Zero raw hits (Lua is LZ-fragmented, see E19). Line numbers
  need extraction. (Applies to both the stock backup and the live archive.)

### F25 — Multiplayer.lua activate/activeLobby/join-menu lines (same section)
- **Claim:** "The retained `Multiplayer.lua` calls `activate` at line 599
  when the lobby is absent, then reads `activeLobby` at line 601. Its join
  menu uses `searchRandomRooms` at line 727."
- **Check:** Raw search (`activate`/`activeLobby`/`searchRandomRooms` as Lua
  identifiers score 0 raw hits in `scripts.ga`).
- **Verdict:** UNVERIFIED
- **Evidence:** See E19. The *native* side of all three (wrappers
  `0x61da90`/`0x61e520`/`0x61cdc0`) is verified in E06.

### F26 — Retained Multiplayer.lua matches stock byte for byte (same section)
- **Claim:** "The inspected `Multiplayer.lua` matches the stock copy byte
  for byte."
- **Check:** Would require extracting `Multiplayer.lua` from both the live
  `scripts.ga` and the stock backup and diffing.
- **Verdict:** UNVERIFIED
- **Evidence:** Extraction is blocked on the jkGA directory parse (see G02).
  Note this claim is also entangled with A04: the live archive is no longer
  the `7748470c…` copy the docs describe, so even the premise needs
  re-checking.

## G. Archives, SBF, Havok, textures, audio (format side)

### G01 — jkGA v5 header tag on PC archives (FINDINGS.md, "PC and PS3 resource directories")
- **Claim:** "The 32-bit header tag at offset 8 is `0x00010004` on the PC
  samples."
- **Check:** Read u32 at offset 8 of all six PC `.ga` files (+ backup).
- **Verdict:** VERIFIED
- **Evidence:** All six read `jkGA` magic + u32@4 `0x00010005`, u32@8
  `0x00010004`, u32@12 `0x00010000`, u32@16 `0x00040000`, u32@20 `1`.
  First-data offsets (u32@24): scenes `9692`, Geometry `12912`,
  common `11404`, Textures `89504`, scripts `11304`, dswf `5976`;
  u32@28 is always u32@24 `+36` (36-byte packet header).

### G02 — jkGA directory counts per archive (FINDINGS.md, table)
- **Claim:** PC: scenes 39, Geometry 88, common 150, Textures 985,
  scripts 164 (82 `.lua` + 82 `.debug`), dswf 88 (44 `.dswf` + 44 `.swf`).
  (PS3 counts in the same table are G15.)
- **Check:** Attempted to parse the directory. Header fields located; the
  region `[32, first-data-offset)` (e.g. scenes `[32,9692)`) is
  high-entropy — compressed/encoded, no plaintext names.
- **Verdict:** UNVERIFIED
- **Evidence:** No directory parse was possible without the workbench
  `ArchiveReader` (not supplied) or the TrackStudio reader. Raw
  corroboration is mixed and inconclusive: `Geometry.ga` contains exactly
  88 SBF magics (= claimed 88); `Textures.ga` contains 981 `vtbl` footers
  (vs claimed 985 entries); `scenes.ga` 26 SBF magics (vs 39);
  `common.ga` 75 (vs 150); `dswf.ga` 45 (vs 88); `scripts.ga` yields 66
  distinct Lua debug paths (`D:\SC2\Work\Prog\Scripts\…`) vs claimed 82
  `.lua` (`.debug` entries leave no raw trace). None of these numbers is
  the directory count — entries need not be SBFs, and Lua text is
  LZ-fragmented. Check to run: `ArchiveReader::inventory()` on each
  archive, or re-implement the directory decode for the `[32,
  first-data-offset)` blob.

### G03 — SBF magic in scenes.ga and common.ga (coordinator note, re-checked)
- **Claim:** SBF magic bytes `44 33 22 11` appear in `scenes.ga` (offset
  9729) and `common.ga` (offset 11441).
- **Check:** Regex search for `44 33 22 11` in both files.
- **Verdict:** VERIFIED
- **Evidence:** First occurrence in `scenes.ga` at offset **9729**,
  in `common.ga` at **11441** — exactly the coordinator's offsets.
  (The magic is the start of the first entry's SBF payload, 36 bytes after
  the first-data offset: `9729 = 9692 + 37`? No — `9729` is the magic's
  first byte; the packet header occupies `[9692, 9729)`, i.e. 37 bytes
  before the magic in scenes.ga, and `[11404, 11441)` in common.ga.
  Counts: scenes 26 magics, common 75, Geometry 88, Textures 978,
  scripts 0, dswf 45.)

### G04 — SBF envelope + name-table location (ASSET-FORMATS.md, "Validated format boundaries")
- **Claim:** "PC SBF: Little-endian `11223344` envelope, aligned payload
  span and bounded string table for scene resources."
- **Check:** Dumped the SBF headers after the magics in `scenes.ga`
  (m01, offset 9729) and `common.ga` (mediterranean, offset 38333).
- **Verdict:** VERIFIED
- **Evidence:** Both headers share the shape
  `44 33 22 11 | u32 field0 | 14 00 00 00 | 24 00 00 00 | 40 00 00 00 |
  u32 field4 | u32 field5 | 0b 00 00 | tag-stream | name\0`:
  m01: field0 `0x1e47` (7751), field4 `0x5c` (92), field5 `0xfd8` (4056);
  mediterranean: field0 `0x86a9` (34473), field4 `0x68` (104),
  field5 `0x56d4` (22228). **New finding:** the string table sits exactly
  at `magic + field5` in both cases (m01 `9729+4056`, mediterranean
  `38333+22228`) and contains legible resource names (see D04). The
  "aligned payload span" was not separately measured.

### G05 — M01 .sbf declared size 7,491,934 (FINDINGS.md, table)
- **Claim:** "M01's `.sbf` declares 7,491,934 decoded bytes on PC."
- **Check:** Searched `scenes.ga` for LE u32 `7491934` (`0x72505E`).
- **Verdict:** UNVERIFIED
- **Evidence:** Zero occurrences of the LE u32 anywhere in `scenes.ga`.
  The value must come from the jkGA directory entry (see G02), not from
  the SBF bytes. (PS3 `8,589,740` is NOT-CHECKABLE-HERE, see G15.)

### G06 — M01 scene parsing returns 127 name records (ASSET-FORMATS.md, "Installed asset observations")
- **Claim:** "PC M01 scene parsing returns 127 name records."
- **Check:** Located the M01 SBF name table (G04); the names are fragmented
  by the LZ stream's control bytes (`0x83…`, `0x55…`).
- **Verdict:** UNVERIFIED
- **Evidence:** The table region exists and is full of resource names, but
  counting records requires decoding the LZ stream (names are split
  mid-word, e.g. `arialb` + `lack`). Check to run: decode the SBF
  string table at `scenes.ga` offset `9729+4056` with the workbench SBF
  reader and count the records.

### G07a — M01 atlas footer exists (ASSET-FORMATS.md, same section)
- **Claim (supporting):** The M01 atlas texture entry exists in
  `Textures.ga` with a `vtbl` footer.
- **Check:** Searched `Textures.ga` for `m01_texture_atlas`; dumped the
  surrounding bytes.
- **Verdict:** VERIFIED
- **Evidence:** One occurrence at file offset `0x6a8c37f`. Immediately
  before the name: `… 02 02 00 00 f2 67 da 99 1c 32 07 81 34 12 00 00 00
  'vtbl' 00 02 00 04 14 00 00 00 'DXT5' 00 08 32 0a 81 54` then the name
  `m01_texture_atlas\0`, then the next entry's SBF magic. The footer
  carries the format code `DXT5`.

### G07b — M01 atlas metadata 512 × 1024, mip count 8 (same claim)
- **Claim:** "PC M01 atlas metadata shows `512 × 1024` with mip count `8`."
- **Check:** Parsed the footer bytes in G07a against the claimed values.
- **Verdict:** UNVERIFIED
- **Evidence:** The footer bytes are consistent with the claim *if* the
  fields decode as: `02 00 04` = width/256 × height/256 (512 × 1024) and
  the `08` after `DXT5\0` = mip count 8 — but that field layout is an
  inference, not an established decode. The Phase 4 note that mip 2
  previews as a 128 × 256 TGA is arithmetically consistent with a
  512 × 1024 mip 0 (512/4 = 128, 1024/4 = 256), which supports the claim
  without proving the footer layout. Check to run: run the workbench
  texture reader on `/m01_texture_atlas.tex` and read the decoded
  dimensions/mip count.

### G08 — Geometry.ga 88 .geom records incl. car variants (same section)
- **Claim:** "PC `Geometry.ga` contains 88 `.geom` records, including named
  car variants."
- **Check:** Counted SBF magics in `Geometry.ga`; searched for `buffalo`.
- **Verdict:** UNVERIFIED
- **Evidence:** Exactly 88 SBF magics in `Geometry.ga` (first at 12949),
  which equals the claimed entry count — suggestive but not a directory
  parse (magics could also sit inside payloads). `buffalo` occurs once
  (file offset `0x225c6`). The `.geom` names themselves are not
  enumerable from raw bytes (directory is encoded, see G02).

### G09a — Havok packfiles present (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "Both M01 scenes contain `Havok-6.1.0-r1` packfiles."
- **Check:** Searched the exe and all archives for `Havok-6.1.0-r1`.
- **Verdict:** VERIFIED
- **Evidence:** `Havok-6.1.0-r1` occurs 2× in the unpacked exe
  (VAs `0x520a78`, `0x521584`), 117× in `scenes.ga`, 73× in `common.ga`.
  (Attributing specific occurrences to "both M01 scenes" needs extraction;
  presence in the M01 archives is confirmed.)

### G09b — Havok pointer width / byte order / fixup ranges (same claim + ASSET-FORMATS.md)
- **Claim:** Packfiles have four-byte pointers; PC layout flags specify
  little-endian (PS3 big-endian); local/global/virtual fixup range
  boundaries are reported in the section directory.
- **Check:** Not parsed (needs packfile extraction).
- **Verdict:** UNVERIFIED
- **Evidence:** The header string is present (G09a) but no packfile was
  decoded. Check to run: extract an M01 Havok packfile from `scenes.ga`
  and read its header flags + `__classnames__` / `__types__` /
  `__data__` section directory.

### G10 — TrackStudio collision offsets (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "Existing TrackStudio code associates a PC rigid body's `+0x10`
  with its shape, a MOPP wrapper's `+0x34` with its storage mesh and the
  mesh's `+0xc0` with its subpart array using the packfile fixups."
- **Check:** No TrackStudio source in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to check against. (The docs themselves flag these
  as TrackStudio's recovered subset, to be verified per payload.)

### G11 — PC car catalog tuples (ASSET-FORMATS.md, table)
- **Claim:** "PC car catalog: Literal tuples from `_tbl_cars.lua` linking
  vehicle IDs, mesh names and optional multiplayer, Virus Run and mesh-only
  IDs."
- **Check:** `_tbl_cars.lua` debug path present in `scripts.ga`; contents
  need extraction.
- **Verdict:** UNVERIFIED
- **Evidence:** Path `D:\SC2\Work\Prog\Scripts\_tbl_cars.lua` found in the
  raw stream, but the file's contents are LZ-fragmented. The "named variant
  is not evidence of a loadable Virus Run map" caveat is noted and
  consistent with the `vr*` absence claim (G20, also unchecked here).

### G12 — Ogg page sizes / serial / first-packet codec identification (ASSET-FORMATS.md, table)
- **Claim:** "Audio: Ogg page sizes, stream serial and first-packet codec
  identification."
- **Check:** Parsed `media/sound/00283162.ogg` header by hand.
- **Verdict:** VERIFIED
- **Evidence:** `OggS` ver 0, type 2, serial `29766`, 1 segment of 30 bytes,
  then the Vorbis identification packet (`\x01vorbis`, version 0):
  **1 channel, 44100 Hz**, nominal bitrate 80000. `media/sound/` holds
  280 `.ogg` files. (See also H01.)

### G13 — sound.bnk / sound.prj present (ENGINE-ARCHITECTURE.md, table)
- **Claim:** "PC media includes separate Ogg Vorbis files, `sound.bnk` and
  `sound.prj`."
- **Check:** Listed `media/`; measured the files.
- **Verdict:** VERIFIED
- **Evidence:** `media/sound.bnk` 18,408 bytes, `media/sound.prj` 69,008
  bytes, plus 280 `.ogg` files in `media/sound/`. (Their internal record
  layout is still open per the docs — see open questions.)

### G14 — Texture reader claims (ASSET-FORMATS.md, table)
- **Claim:** The reader validates the PC texture envelope and `vtbl` footer
  and identifies PS3 `vtbl` metadata plus the named `.tex_data` companion.
- **Check:** No reader source supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Supporting raw facts: 981 `vtbl` occurrences in
  `Textures.ga`; `DXT1`/`DXT5` format codes present in footers; the
  `m01_texture_atlas` footer decoded in G07a/G07b. The reader's validation
  logic itself cannot be checked.

### G15 — All PS3 directory counts (FINDINGS.md, table)
- **Claim:** PS3: scenes 50, Geometry 172, common 292, Textures 1,908
  (954 `.tex` + 954 `.tex_data`), `menu.ga` 2; M01 `.sbf` 8,589,740 bytes;
  PS3 header tag `0x00020004`.
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No `NPEB00119` content, no PS3 `.ga` files, no EBOOT.BIN
  anywhere under `~/workspace/reverse/smashcars-pc/`.

### G16 — PS3 EBOOT.BIN header-only (FINDINGS.md, "PC and PS3 resource directories")
- **Claim:** "PS3 `EBOOT.BIN` begins with `SCE\0` and was identified by
  header only."
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No EBOOT.BIN present to check.

### G17 — PS3 SBF envelope + scripts.sbf cfg record (ASSET-FORMATS.md, table)
- **Claim:** "PS3 SBF: Compact big-endian `12000004` envelope, explicit name
  length and bounded aligned body. For `scripts.sbf`, the first verified
  `cfg` record has tag `cfg\0`, a zero word, a big-endian length and Lua
  text."
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to check against.

### G18 — PS3 geometry envelope + pairing (ASSET-FORMATS.md, table)
- **Claim:** "PS3 geometry: Compact little-endian envelope with
  big-endian-looking body bytes… Scene pairing recognizes
  `<8 hex digits>_<scene>.sbf.geomdata`."
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to check against. (The PS3 wall-texture / geomdata
  numbers in ASSET-FORMATS.md — `1,844,284`-byte envelope payload, etc. —
  fall under the same verdict.)

### G19 — PS3 texture vtbl + .tex_data pairing (ASSET-FORMATS.md, table + observations)
- **Claim:** PS3 big-endian `vtbl` dimensions, raw mip/format fields and
  checked pairing with `.tex_data`; the inspected wall pair is 128 × 128,
  mip field `6`, raw format code `134`, 11,192-byte data body.
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to check against.

### G20 — PS3 scenes mp01–mp12 / mp07 / vr* (ASSET-FORMATS.md, observations)
- **Claim:** "PS3 `scenes.ga` includes 12 scene IDs named `mp01`–`mp12`.
  Eleven have a matching hashed geometry name… `mp07` has a scene and
  script bundle but no geometry match by the current naming rule… No `vr*`
  scene paths were found in the supplied PS3 scene archive." Plus
  "`scripts.sdat`… contains 26 `.sbf` members", "PS3 media lists 317 loose
  `.snd` files", MSFC coding `3` / channels `1` / rate `44100`, sizes =
  filesize − 64, and an `MSFC` signature inside the PS3 bank.
- **Check:** No PS3 files in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to check against. (PC side note: `mp01` does not
  occur in the unpacked exe, as expected — scene IDs live in archives, not
  in the exe.)

## H. Phase 4 — audio and texture previews

### H01 — PC Vorbis identification packet (PHASES-4-6.md, "Phase 4")
- **Claim:** "The native asset library now reads channel count and sample
  rate from a complete PC Vorbis identification packet." … "The installed
  PC Vorbis sample reported one channel at 44,100 Hz."
- **Check:** Parsed `media/sound/00283162.ogg` (see G12).
- **Verdict:** VERIFIED
- **Evidence:** Vorbis id packet: 1 channel, 44100 Hz (nominal 80000 bps).
  (The *library code* that reads it was not supplied — see H02 for the
  code-side verdict; this entry verifies the underlying file fact.)

### H02 — decode_pc_texture (PHASES-4-6.md, "Phase 4")
- **Claim:** "`decode_pc_texture()` … handles PC BGRA, DXT1, DXT3 and DXT5
  2D assets, validates the entire declared mip chain, and clips partial
  blocks. Tests cover the DXT1 transparent entry, DXT3 explicit alpha, both
  DXT5 interpolation modes, nonmultiple-of-four dimensions and selecting a
  smaller mip."
- **Check:** No source/tests supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Supporting raw facts only: `DXT1` and `DXT5` codes appear in
  PC `vtbl` footers (see G07a). No decoder to test.

### H03 — texture-preview TGA output (PHASES-4-6.md, "Phase 4" + "Verification")
- **Claim:** "`texture-preview` saves a local 32-bit TGA… Previewing M01's
  second smaller atlas mip produced a 128 × 256 TGA and a repeat export
  preserved the existing output."
- **Check:** No tool supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to run. Arithmetic note: 128 × 256 is exactly mip 2
  of a 512 × 1024 mip 0, consistent with G07b's claim.

### H04 — PS3 texture/audio limits (PHASES-4-6.md, "Phase 4")
- **Claim:** "PS3 texture tiling, cubemap rendering and original material
  shader behavior remain unverified." / "Audio samples, sound-bank tables
  and middleware behavior remain outside these readers."
- **Check:** These are the docs' own statements of open scope.
- **Verdict:** VERIFIED
- **Evidence:** They are accurate as statements of scope — nothing in this
  verification closes them (see open questions).

## I. Phases 5–6 — RoomModel / RouteCompiler

### I01 — RoomModel semantics (PHASES-4-6.md, "Phase 5")
- **Claim:** "`SmashCars::RoomModel` is an offline typed reference… The
  owner starts only when at least two participants are ready. Loading locks
  the roster, and the last load notification releases the barrier. Pre-start
  guest departure removes that guest; owner or active-session departure
  closes the room. Replayable notices contain only an event enum and a
  participant ID."
- **Check:** No source supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No `RoomModel` source, header, or demo binary in the
  workspace.

### I02 — RouteCompiler spec and outputs (PHASES-4-6.md, "Phase 6")
- **Claim:** "`SmashCars::RouteCompiler` consumes a closed, authored circuit
  with one row per point. Columns are `x y z full_width marker` in metres,
  Y-up… rejects duplicate projected points, overlapping or crossing
  boundaries, excessive miters and folded surface triangles… `route-obj` /
  `route-layout` / `route-tsmap` (129 × 129 heightfield, two-metre spacing,
  `TSMAP 2`)…"
- **Check:** No source/data supplied.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** No `RouteCompiler` source, no `route-demo.txt`, no `.tsmap`
  output in the workspace.

### I03a — Verification: Vorbis sample (PHASES-4-6.md, "Verification")
- **Claim:** "The installed PC Vorbis sample reported one channel at
  44,100 Hz."
- **Check:** See G12/H01.
- **Verdict:** VERIFIED
- **Evidence:** Same parse: 1 channel, 44100 Hz.

### I03b — Verification: CTest suites, TGA repeat, TrackStudio harness (same section)
- **Claim:** "The Windows x64 Release build passed all five enabled CTest
  suites… a repeat export preserved the existing output. A separate x64
  harness built against TrackStudio Engine v0.5's own source opened the
  generated `.tsmap`, checked the painted terrain and four markers, and
  advanced its independent playtest car for 35 frames."
- **Check:** No build, harness, or TrackStudio source in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to run or inspect.

## J. Workbench / README

### J01 — Build and tooling prerequisites (README-workbench.md)
- **Claim:** Build with VS 2022 Build Tools + Windows SDK + CMake ≥ 3.21;
  `Export-InstructionEvidence.ps1` with Ghidra 12.2
  (`<USERPROFILE>\Downloads\ghidra_12.2_PUBLIC_20261016\…`) and JDK 27
  (`C:\Program Files\Java\jdk-27.0.1.0.2\bin\java.exe`); project
  `..\SmashCars-Ghidra`; PC path
  `C:\Program Files (x86)\Steam\steamapps\common\Smash Cars`; PS3 path
  `<RPCS3_GAME_DIR>/NPEB00119/USRDIR`.
- **Check:** Looked for the toolchain, paths, and projects here.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** None of the paths exist here; our toolchain is Ghidra
  11.4.2 with Java currently missing from PATH (per MEMORY.md), not
  Ghidra 12.2 / JDK 27. The commands are Windows PowerShell-only and
  cannot be run in this Linux VM.

### J02 — Workbench commands (README-workbench.md, "Query the workbench" etc.)
- **Claim:** The `smash_research` binary provides `index`, `stats`, `find`,
  `strings`, `rtti`, `show`, `asm`, `diagnose`, `resource`, `scenes`,
  `asset`, `texture-pair`, `collision`, `cars`, `audio`,
  `vehicle-spring-init`, `vehicle-property`, `vehicle-sim`, `room-demo`,
  `route-obj`, `route-layout`, `route-tsmap`, `texture-preview`.
- **Check:** No binary or source in the workspace.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Nothing to run. (The addresses/strings the example queries
  use — `0x0061C7D0`, `searchRandomRooms`, `LevelMesh`, `0x00433EA0`,
  `0x004341E0`, `m01` — are individually verified where checked in
  sections D/E.)

### J03 — data/vehicle-parameters.json (README-workbench.md, VEHICLE-PHYSICS.md, ENGINE-ARCHITECTURE.md)
- **Claim:** Machine-readable vehicle parameter evidence lives in
  `data/vehicle-parameters.json` (structures, operation names, per-property
  scaling, unit fields unset pending calibration).
- **Check:** Looked for the file in `research/prior-findings/`.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** File not supplied (only the six markdown files). The
  scalar facts it would encode (fallbacks, rounding) are verified
  independently in C07/C08.

### J04 — PS3 header-only analysis (README-workbench.md)
- **Claim:** "PS3 executable analysis remains header-only" and the resource
  inspector "generated no asset extracts or changes to either installation."
- **Check:** No PS3 files; no inspector binary.
- **Verdict:** NOT-CHECKABLE-HERE
- **Evidence:** Consistent with the absence of PS3 material here; the
  "no changes" part is consistent with our own read-only handling.

### J05 — show/asm/diagnose limits (README-workbench.md, footer)
- **Claim:** "`show`/`asm`/`diagnose` describe evidence coverage. They do
  not run instructions, establish an ABI or certify translation support.
  Ghidra may omit indirect targets or infer incomplete function boundaries."
- **Check:** Compared against this verification's own findings.
- **Verdict:** VERIFIED
- **Evidence:** The caveat is borne out here: the dispatcher/handlers
  (C04) and the `0x498b4e`/`0x498ad1` thunks are reachable only via
  indirect edges that a direct `E8` scan misses — exactly the "Ghidra may
  omit indirect targets" failure mode. No ABI claim in the docs was found
  to overreach.

## K. Open questions listed in the docs — still open here?

Every "open question" the docs list, with its status in this workspace:

| # | Open question (source) | Status here |
| --- | --- | --- |
| K01 | Confirm live registers, object layout, unit conversion, parameter provenance before deriving suspension behaviour (FINDINGS.md, `00498e70`) | **Still open.** Registers/offsets partly confirmed (C01/C02a); units and provenance untouched. |
| K02 | Correlate LevelMesh accesses with the type record and binary resource; no member layout established (FINDINGS.md, `00423880`) | **Still open.** Reference verified (D01); member layout not established. |
| K03 | Establish each Lua wrapper's arguments and return values, then trace callback and error paths (FINDINGS.md, `0061e590`) | **Still open.** Wrappers/call sites verified (E01a/E06); signatures not traced. |
| K04 | Establish manager ownership and callable wrapper interfaces (FINDINGS.md, `0061c7d0`) | **Still open.** Registration strings verified (E02); ownership/interfaces not traced. |
| K05 | Recover argument layouts, lock ownership, downstream state transitions for create/join/search (FINDINGS.md, `00696030`/`00695ec0`/`00695e00`) | **Still open.** Critical-section calls verified (E03); layouts/transitions not traced. |
| K06 | Resolve receiver types and indirect targets at `004341e0` before designing an adapter (FINDINGS.md) | **Still open.** Computed call verified (E04a); receivers/targets not resolved. |
| K07 | Trace writes to `ECX+0x20` to identify what populates the lobby; current call CSV misses the wrapper edge (FINDINGS.md, `00433ea0`) | **Still open.** The four zero-writes are verified (E11); no nonzero/populating write found by us either (E13 unchecked in full). |
| K08 | Runtime behaviour and service compatibility of the PC multiplayer paths (FINDINGS.md, "PC multiplayer entry path") | **Still open.** Static entry points verified; no runtime observation. |
| K09 | PS3-executable discriminator for the lobby init path; console archive/Lua as higher-level evidence (FINDINGS.md, "PC lobby object lifecycle") | **Still open.** No PS3 executable here. |
| K10 | Runtime scheduling, completion callback receivers, resource ownership (ENGINE-ARCHITECTURE.md, scene loading) | **Still open.** |
| K11 | Exact ownership of `0x20`, material/transform tables, PS3 vertex/index descriptors (ENGINE-ARCHITECTURE.md, geometry) | **Still open.** |
| K12 | PS3 format codes, face flags, hardware layout, padding, swizzle, complete mip extents; mip field reported raw on PS3 (ENGINE-ARCHITECTURE.md, textures) | **Still open.** No PS3 files. |
| K13 | Verify classname/fixup relationships per PS3 payload before applying TrackStudio layouts; no PS3 MOPP/collision conversion (ENGINE-ARCHITECTURE.md, collision) | **Still open.** |
| K14 | Locate/verify default native property sources and units; menu ratings vs suspension params; original runtime response unmeasured (ENGINE-ARCHITECTURE.md, vehicles) | **Still open.** |
| K15 | Sound bank/project records and mapping to sample streams; MSFC codec fields/sample decoding (ENGINE-ARCHITECTURE.md, audio) | **Still open.** |
| K16 | Deeper PS3 script records, callback marshalling, platform-specific wrappers (ENGINE-ARCHITECTURE.md, Lua) | **Still open.** |
| K17 | Whether any supported PC path assigns a live lobby; callback marshalling; session transitions; verification against a PS3 executable analysis (ENGINE-ARCHITECTURE.md, multiplayer) | **Still open.** |
| K18 | Length/damping/stiffness unit fields unset pending calibration (ENGINE-ARCHITECTURE.md, suspension) | **Still open.** |
| K19 | Resource lifetime after completion notifications; behaviour under live scheduling (ENGINE-ARCHITECTURE.md, common resources) | **Still open.** |
| K20 | Runtime equivalence tests need an authorised way to observe original behaviour, a verified function boundary and a controlled fixture (FINDINGS.md, "Remaining scope") | **Still open.** No runtime observation was (or could be) done here. |
| K21 | Supporting PS3 geometry/textures needs independent payload verification; PC parsers not assumed to apply (FINDINGS.md, "Remaining scope") | **Still open.** |
| K22 | Proprietary `.bnk`/`.prj` records, MSFC codec semantics, cross-platform audio correlation (ASSET-FORMATS.md) | **Still open.** |
| K23 | Later PS3 script/object records, serialised scene graph, compact materials (ASSET-FORMATS.md) | **Still open.** |
| K24 | Full PS3 vertices/indices/material bindings/coordinate conversion; per-field endianness (ASSET-FORMATS.md) | **Still open.** |
| K25 | Console texture format mapping, swizzle, pitch, mip layout, conversion to an editor image (ASSET-FORMATS.md) | **Still open.** |
| K26 | Object decoding in PS3 layouts; collision generation (ASSET-FORMATS.md) | **Still open.** |
| K27 | Native physics default property files; console vehicle-table records (ASSET-FORMATS.md) | **Still open.** |
| K28 | Retail interoperability: authenticated test endpoints, verified message framing, callback marshalling, verified lobby init path (PHASES-4-6.md, Phase 5) | **Still open.** |
| K29 | Retail scene / collision cooking / AI routes / archive compilation as separate work (PHASES-4-6.md, Phase 6) | **Still open.** |
| K30 | PS3 texture tiling, cubemap rendering, original material shader behaviour (PHASES-4-6.md, Phase 4) | **Still open.** |

**Net assessment.** The docs' *code* claims hold up unusually well under direct
disassembly — the address scheme is consistent (true VAs, base `0x00400000`)
and the load-bearing call sites, state constants (`0x101`/`0x201`/`0x401`/
`0x1010`/`0x2010`, 64-slot loop, `100000` wait, `0x4d9` gate, `+0x20` lobby
field, `+0x38c` loader state) all verify byte-exact. What does **not** hold
up is everything that depends on the missing inputs: the jkGA directory
counts and declared sizes (no reader), all Lua line numbers (no extraction),
all PS3 claims (no PS3 files), the RoomModel/RouteCompiler/rig/test claims
(no source), and the database counts (no SQLite/Ghidra export). Two claims
are outright wrong for the current install (live `scripts.ga` hash; the
contiguous `net::lobby::LobbyMng` string), and one structural claim (the
`00498810` dispatcher) is unconfirmed by direct calls. The honest next steps
are: (1) restore Java and run Ghidra 11.4.2 — with REA (npm `rea-agents`,
per Benjamin's instruction) alongside it to cross-check — for the 14
PENDING-GHIDRA items, (2) re-implement or obtain the jkGA directory reader for the 24 UNVERIFIED
archive/Lua items, (3) re-baseline the live `scripts.ga` (now `3a4f691b…`)
before trusting any Lua-dependent conclusion from the prior docs.
