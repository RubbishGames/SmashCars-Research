# Smash Cars TrackEngine — Phase 2 Summary: Physics + Collision

**Date:** 2026-12-04. **Target:** `SmashCars.exe.unpacked.exe`,
SHA-256 `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`,
image base `0x00400000`, PE32 x86, VS2008. **Static analysis only** —
the exe was never executed, never run under Wine, nothing was
uploaded anywhere. No PS3 EBOOT.BIN exists; no PS3 binary analysis is
claimed. **Research only — no engine was built.**

Phase 2 commissioned five workstreams (A–E), all complete and verified
by the coordinator, then merged into the existing research docs. This
file summarises what was built/updated, the headline findings with
confidence, counts, test results and honest limits. Detail lives in
the workstream reports under `research/phase2/ws-*/WS-*-REPORT.md`;
the merged synthesis lives in `PHYSICS.md` (Phase 2 addendum) and
`COLLISION.md` (new).

## 1. What was built / updated

| Item | Change |
|---|---|
| `research/PHYSICS.md` | Appended dated "Phase 2 addendum (2026-12-04)" (§§P2.1–P2.11) + a correction notice at the top. Phase 1 sections kept as the Phase 1 record, not rewritten. |
| `research/COLLISION.md` | **New.** Packfile layout, shape inventory, MOPP adjudication, surface materials, collision detection path, per-vehicle stack summary, open items. |
| `research/RESEARCH-STATUS.md` | Added Phase 2 section (workstreams, outputs, test counts); updated §2 confidence table; marked items 7, 13, 14, 16 resolved/partially resolved; added §3b open items 17–22. |
| `research/ENGINE-ARCHITECTURE.md` | Added dated Phase 2 note; corrected three §10 arbitration rows (dispatcher, `scripts.ga` delta, MOPP offsets); updated §11 items 9 and 15; added §11 items 17–21. No restructuring. |
| `research/KEY-FUNCTIONS.md` | Appended Phase 2 additions table: 44 functions with one-line purpose + confidence + source workstream. |
| `research/FUNCTION-MAP.csv` | **20,740 → 20,741 rows.** Only `0068ae20` was appended as a new row — the other 43 Phase 2 functions already had placeholder rows (`Unresolved game function`, UNKNOWN) in the Phase 1 CSV, so no duplicates were created and no existing rows were touched. Enriched rows for all 44 are in `phase2/phase2-function-additions.csv`. |
| `research/CLASS-STRUCTURES.json` | **313 → 336 types.** Added 23 Havok packfile types with sizes and member offsets (from the `__types__` tables, not exe RTTI); summary counts updated (struct 143→148, class 170→188, max size 528→544). |
| `research/PHASE2-SUMMARY.md` | This file. |
| `research/phase2/tests/run_all_phase2.py` | **New master runner** — runs all four suites (B, C, D, E) and prints a combined total. |
| `research/phase2/phase2-function-additions.csv` | **New.** The 44 Phase 2 functions in FUNCTION-MAP.csv format. |
| Prior-findings docs + `PRIOR-FINDINGS-VERIFICATION.md` | **Untouched**, as instructed. |

## 2. Headline findings per topic

### 2.1 The physics step — located (A §2, C §6) — VERIFIED

- `004ac980` is **NOT** a physics step: a deferred-destruction sweep
  over `game::WaterRing` objects (vtable `0x96f574`, list head
  `DAT_00a78e58`, sole caller `00426590` @ `0x426a12`). Four
  workstreams (A, B, C, E) agree; the Phase 1 label was wrong.
- Real step: `00426590` → **`00420370`** (fixed-timestep driver) →
  **`0041fe90`** (per-substep hook) → **`0056e520`** (step core,
  `"TtPhysics"`) + **`0056e8c0`** (island/collision phase), at fixed
  **1/60 s** substeps (`DAT_00964274`, bits `0x3c888889`). Accumulator
  `005680e0`/`005680f0` with an exact-float-equality termination test;
  the clamping mechanism that makes the loop terminate is OPEN
  (leading hypothesis: the virtual `+0x14` in `0056e520` adjusts the
  time window in place — INFERRED). Single-threaded fallback
  `005458c0` (virtual `+0x0c`) when sim type is 2. Worlds created by
  `0041ff60`/`004203f0` via hkpWorld ctor `00547a90`; physics init
  `00425c10`; second world (network mode) runs 18 substeps per main
  substep (OPEN whether `mgr+0x28` varies). Fast-forward `00427550`
  = `00420370(1.5f)`, 90 substeps. E's "step site OPEN" is superseded
  by A and C's independent location.
- Frame dt = tick delta × 1e-6 (0.016f fallback on zero delta); timer
  source selectable `"mm"` (default, 1 ms resolution) / `"qpc"` /
  `"rqpc"`. **No dt clamp found in `00426590`.** bullet_time is a
  lerp on the frame dt before the accumulator:
  `scale = (target − 1.0) × blend + 1.0`. Step driven from the main
  thread; Havok worker threads exist (4 MB stacks,
  `"HavokWorkerThread"`) and process simulation jobs — the exact
  work split is OPEN.

### 2.2 Havok modules (A §1) — VERIFIED

Havok **6.1.0-r1, statically linked**: hkBase, hkpPhysics, hkpVehicle,
hkpMopp, hkSerialize/hkPackfile, hkVisualDebugger,
hkpMultiThreadedSimulation, hkpWorldCinfo (evidence table
`havok-modules.csv`). Game code (`0x0040xxxx`–`0x004axxxx`, …) reaches
Havok code (`0x0054xxxx`–`0x0056xxxx`, `0x005exxxx`) through thin
wrappers. The `hkpVehicleInstance` creation site and how game
property values reach `hkpVehicleData` remain OPEN.

### 2.3 Dispatcher — resolved (A §5, B §1, C §1, E §1) — VERIFIED

Dispatcher `00498810` **directly calls eight** property handlers via
`E8` (`0x498ad1`→`00498cb0`, `0x498b4e`→`00498e70`,
`0x498b64`→`00499120`, `0x498ba6`→`004993e0`, `0x498bca`→`00499550`,
`0x498be4`→`00499790`, `0x498bfa`→`00499990`, `0x498c17`→`00497f60`);
antenna `00495880` is reached via `00497f60`. Prior D C04 was WRONG
(it scanned only `0x498810`–`0x4988e0`). Who calls the dispatcher is
still OPEN (verified negative: zero direct callers, zero literal
references).

### 2.4 Vehicle layouts + config source (B §§1–3, C §§2–3) — VERIFIED

- `vehicle-layout.csv`: 87 fields; `property-catalogue.csv`: 110
  rows, 107 distinct names. Wheel record 0x28 stride, spring spatial
  0x30 / strength 0xc, brake entry 0xc, transmission/engine/aero/spin
  records mapped field by field. One authored damping value is
  written to both spring fields — no separate compression/relaxation
  values exist. Constructor `004a93b0` (new) allocates the
  sub-objects and calls the init cluster.
- **Config source resolved to the file level:** the 12 per-vehicle
  `.sbf` files in `common.ga` (one per body in `_tbl_cars.lua`),
  each containing BOTH the game's TypifiedData record and an embedded
  Havok 6.1.0-r1 packfile (`hkpVehicleInstance` / `hkpVehicleData`).
  The TypifiedData deserialisation path is still OPEN.
- **Dot-product twins `0048c680`/`004a9310` are byte-identical**;
  Ghidra 11.4.2 decompiles both as no-op loops — the SSE body is
  dropped (objdump is the authority). Corrected derived-RPM formula:
  `transmission+0x10 = maxRPM / ((topSpeed×(1/3.6)/dot) × 60 ×
  (1/2π))`; the Phase 1 formula was wrong. Default car: 32.9867.
- **Binary32 rounding split (VERIFIED):** init `7/3` → `0x40155555`
  vs live `(1/3)*7` → `0x40155556` (same split for 50/3). Operation
  order must be reproduced, not just values.
- Units UNKNOWN for nearly all values (only deg→rad and km/h→m/s
  conversions are verified, and `topSpeed` is stored raw).

### 2.5 Suspension / wheels / friction / steering / airborne (C §§3–5, D §§1–3)

- Full property→storage map for all handlers (C §3, D §1.1).
- Wheel contact is a **raycast** (`FrictionMapVehicleRaycastWheelCollide`,
  the game's custom collider with an `hkpAabbPhantom`); per-wheel
  Havok values in `wheel-params.csv` (buffalo: radius 0.2822 m, mass
  8 kg, friction 2.2 front / 1.6 rear, viscosity 0.05, maxFriction
  20.0, slipAngle 0.3491 rad).
- Havok vehicle values (VERIFIED from packfiles): engine 1000/7000/
  15000 RPM, maxTorque 350–375; **transmission is a single gear on
  all 12 vehicles** (arcade design); steering 45°, 16.67–18.06 m/s;
  suspension length 0.48 m, springs 41.6667/8.3333/8.3333; brakes
  1500/0.9/rear handbrake; aero 1.3/1.0/0.7/−0.3.
- Drive/brake torque application, gear shifting, steering input →
  wheel angle, and airborne-control application were **not** traced
  to individual instructions — OPEN. Steering/airborne parameters
  are parsed and stored; most runtime consumers were not found.

### 2.6 Boost / jump / stunt / recovery (D §1) — VERIFIED

- **Boost is a 0..1 fraction, not seconds:** `getBoostTime` returns
  amount/max; `setBoostTime(frac)` sets max×frac; `_tbl_nitro.lua`
  refills are fractions (stars 1–5 → 0.15/0.3/0.5/0.7/1.0). Tick
  `00491e00`, on/off `00490e10`/`00490ec0`, apply/remove
  `0048d160`/`0048d230` (12-dword snapshot first). Writer of record
  `+0x3c` (max boost) is OPEN — do not invent a `maxBoost` property
  name.
- **Jump:** trigger `00490be0` (preconditions `00492500`), impulse =
  `jumpSpeed` × time factor, reorient `00492880`, `(havok+0x44)+0x10
  = 10000.0` during the jump. Air control `0048d770` (3 axes,
  clamp ±1, scale `1/(threshold×2π)`).
- **Landing/stunt:** two landing triggers (wheel contact after the
  0.2 s timeout, or vertical impulse ≥ `verticalContactThreshold`);
  quality = clamp((air_time − 0.5) × 2/3, 0, 1); per-surface landing
  particles and `landing_*` fractions; Lua stunt scoring (0.15
  rotation threshold, +1 star per full rotation).
- **Stuck/recovery:** `004918b0` grounded/settled check,
  `00491020` stuck check (slow + not settled), full reset
  `0048f7f0`, native respawn `0048fb80` with ghost window.
- **Surface ids:** asphalt bits 2/8/9, sand 3, wet sand 6, water 7,
  metal 5, grass 4, wood 8; consensus rule (all contacting wheels
  must agree, else −1). Quirk (INFERRED): bit 8 (wood) is shadowed
  by the asphalt mask and appears unreachable as decompiled.

### 2.7 Collision shapes + materials (D §2, §3) — VERIFIED for `common.ga`

- Packfile layout derived from the files' own fixup tables:
  48-byte section headers; **hkClass 48 B / hkClassMember 24 B**,
  member offset at record+0x12; fixup-driven `__data__` walk.
  62 packfiles in `common.ga`.
- Shape inventory: MOPP 29, ConvexVertices 43, ListShape 20, Box 6,
  ConvexTranslate 6, StorageExtendedMesh 9, VehicleInstance 12,
  RigidBody 58.
- **MOPP adjudication:** rigid body `+0x10` → shape VERIFIED;
  MOPP `+0x34` → child shape VERIFIED as offset but
  payload-dependent (buffalo's child is a ListShape, not a storage
  mesh); mesh `+0xc0` → subpart array VERIFIED. Prior D G10
  NOT-CHECKABLE-HERE is now PARTIALLY RESOLVED for `common.ga`
  payloads. MOPP bytecode itself is NOT decoded (OPEN).
- **Materials:** Havok inline materials — friction 0.5 props /
  0.8 vehicles, restitution 0.4/0.3/0.2; `responseType` 1
  (`SIMPLE_CONTACT`) everywhere; `damageMultiplier` 1.0; no
  breakable bodies in `common.ga`. Lua `_tbl_damage.lua` is
  **scoring, not physics friction** (default 1, 10/35/75/150 by
  object class). Collision damage `00496db0`:
  `damage = (10000 × impact / dt) × 0.001`.
- **Collision path:** file → `hkpPhysicsData` → `hkpPhysicsSystem`
  → `hkpRigidBody` → collidable/shape → MOPP → ListShape → convex
  shapes; vehicle stack via `hkpVehicleInstance`. Ground probe
  `004921a0` (50 m ray); world raycast wrapper `00420ce0` (callee
  INFERRED `hkpWorld::castRay`). Collision callback `00496a30`
  (structure VERIFIED, listener wiring INFERRED — no static
  callers). Level collision is still blocked by the 555
  multi-segment `scenes.ga` entries.

### 2.8 Lua physics bindings + REA (E) — VERIFIED

- **69 bindings** (35 vehicle + 34 game), registration tables
  `00628880` / `006270d0`, objdump-verified. 47 wrappers have no
  separate Ghidra `functions.tsv` entry. Lua numbers are **float32**
  on the stack. Key bindings: boost fraction, life
  (`+0x414`/`+0x418`), `setColor` (HSL), `place`/`placeOnMarker`/
  `respawn` (all through reset `0048f4a0`), controller methods
  (controller at `+0x68`; type 1 = AI VERIFIED, full enum OPEN).
- **PC event handlers take a leading `vehicle` argument that PS3
  handlers lack** (10 player events). **93 `_luawrap_*Messenger`
  slots** (`+0x10..+0x180`); setter and getter agree on all 93.
  Native event-fire path is OPEN.
- **Live-vs-stock `scripts.ga` settled:** only `loader.lua` differs
  (stock 1,380 lines vs live 1,347). B was right; E settles it. The
  live file carries an appended PitLane hook loading external
  `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` at startup — an
  arbitrary-Lua-execution hazard of the same class as `Script2Tbl`;
  not executed, loaded, or quoted here.
- **REA rule stands:** REA decompile text is lossy on argument
  lists; direct Ghidra is the authority. No new lossy-signature case
  in Phase 2 (E). REA procedure_count 21,126 includes 397 imported
  procedures.

## 3. Counts

| Count | Value |
|---|---|
| Workstreams | 5 (A–E), all complete |
| New/changed functions documented | 44 (KEY-FUNCTIONS.md Phase 2 table; `phase2-function-additions.csv`) |
| FUNCTION-MAP.csv rows | 20,740 → **20,741** (+1: `0068ae20`) |
| CLASS-STRUCTURES.json types | 313 → **336** (+23 Havok packfile types) |
| Vehicle property names catalogued | 110 rows, 107 distinct (B) |
| Vehicle layout fields | 87 (B) |
| Dynamics constants | 26 with exact bits (C) |
| Lua physics bindings | 69 (35 vehicle + 34 game) (E) |
| Event-messenger slots | 93, setter/getter agree on all 93 (E) |
| Havok packfiles parsed | 62 (`common.ga`) |
| Collision shapes (files) | MOPP 29, ConvexVertices 43, ListShape 20, Box 6, ConvexTranslate 6, StorageExtendedMesh 9 |
| Rigid bodies / vehicles / wheels | 58 bodies, 12 vehicles, 48 wheel rows (D) |
| MOPP codes | 29 rows (D) |
| Material-table rows | 123 (D) |
| Collision-filter disabled pairs | 21 (A) |
| REA JSON evidence files (WS-E) | 53 |

## 4. Test results

All suites pass. Master runner:
`research/phase2/tests/run_all_phase2.py`.

| Suite | Result |
|---|---|
| B `test_property_system.py` (6 test functions) | **PASS** (rounding split, 42 fallbacks, 33 `.rdata` constants, init defaults, conversions, dot product + derived RPM, catalogue) |
| C `test_dynamics.py` | **58 checks pass, 0 fail** |
| D `test_packfile.py` | **79/79 pass** |
| E `tests/run_all.py` (Lua bindings + REA cross-check) | **182 passed, 0 failed** (114 + 68) |
| **Combined total** | **325 passed, 0 failed** (6 + 58 + 79 + 182; B's suite prints a pass message rather than a numeric count, so its 6 test functions are counted as 6) |

The test suites were also re-run from a fresh extraction of the
final zip (see §5) with the same result.

## 5. The final zip

`~/workspace/reverse/smashcars-pc/TrackEngine-Physics-Research-Phase2.zip`
— new findings only + updated docs. Contents: this summary, updated
`PHYSICS.md`, `COLLISION.md`, updated `RESEARCH-STATUS.md`, updated
`ENGINE-ARCHITECTURE.md`, updated `KEY-FUNCTIONS.md`,
`phase2-function-additions.csv`, the five workstream report dirs
(reports + CSVs + tests + REA JSON excerpts), `research/phase2/tests/`
(all suites + master runner), and `MANIFEST.txt` with SHA-256s.
Excluded: game exe/DLLs/`.ga`/sounds/textures, Ghidra project
databases, full decompile re-exports already in the Phase 1 zip,
`__pycache__` dirs, and the large extracted Lua trees under WS-E
(`lua-pc/`, `lua-pc-stock/`, `lua-ps3/` — 256 files, ~2.5 MB;
only their `MANIFEST.csv` / file lists are included). The full
updated `FUNCTION-MAP.csv` (2.5 MB) is NOT in the zip — the
phase-2 additions CSV is included instead, and the full CSV stays in
the research tree. (Zip path, size, file count and SHA-256 are in
the delivery report; the manifest was verified with `sha256sum -c`
from a fresh extraction into `/tmp`, with `MANIFEST.txt` excluded
from its own listing so the Phase 1 self-entry artefact is not
repeated.)

## 6. Honest limits

- **Static analysis only.** Nothing was executed; no behaviour was
  observed at runtime. Every "per-frame" claim is a reading of
  decompiled control flow, not an observed trace.
- **Step internals still open:** exact Havok symbol of `0056e520`;
  which code advances the world `+0x14` accumulator; the
  accumulator exact-equality termination mechanism; manager
  `+0x2c/+0x30/+0x34` object identities; meaning of sim type 3;
  world #2 purpose; the `hkpWorld` vtable puzzle (only 3 code
  pointers at `0x92da34` — do not assert a stepDeltaTime vtable
  slot from it).
- **Who calls the dispatcher / init cluster / `004a93b0`** is
  unverified (zero direct callers, zero literal references);
  SBF-record → TypifiedData deserialisation is untraced; authored
  values for the 51 `00497f60` properties were not recovered from
  the archives; writer of record `+0x3c` (max boost) is OPEN.
- **Runtime consumers not located:** drive/brake torque application
  and gear shifting inside Havok's vehicle step; steering input →
  wheel angle; airborne-control application; mirror-array
  (`ctx+0x4f8`) consumer; surface→id resolver `00550e70`.
- **MOPP bytecode not decoded; `offset.w` meaning OPEN.** Level
  collision unreachable: `scenes.ga` multi-segment entries (555
  entries first-segment only, Phase 1 limit) — no `hkpWorldCinfo`,
  no track collision, no `vmrk` native wiring.
- **Native Lua-event firers not pinned** for `onPlayerLanded`,
  `onVehicleFlipped`, `onPlayerRotationFinished`,
  `onVehicleRespawned`, `onPlayerBrokeObject`,
  `onPlayerCollidedWithObject`; controller-type enum values 0/2/3
  OPEN; `00490050` ghost timer and `0043bed0` interpolation
  controller unread/unresolved; `0048d770` air-control state offset
  OPEN; `00492b80` factor-cancellation observation needs a re-read.
- **Vtable/listener wiring is INFERRED, not traced** (`00496a30`
  registration, `vmrk` volumes, level-mesh collision).
- **Units** for nearly all property values are UNKNOWN (only the
  deg→rad and km/h→m/s conversions are verified).
- **Decompiler fidelity:** Ghidra 11.4.2 silently drops SSE code
  (the dot-product twins are the confirmed case — check objdump
  whenever a decompile looks like a pointless loop); it drops string
  arguments to `0040b0a0`; it misattributes offsets in `0056e520`'s
  middle section; its callgraph records zero callers for
  `00547a90` although two game-code `E8` call sites exist. REA
  decompile text is lossy on argument lists — direct Ghidra is the
  authority.
- **No engine was built.** This job is research only — no Pitlane RC
  engine, no Rust TrackEngine code, no playable build.
