# Smash Cars (PC) — Research Status

Workstream G, 2026-12-04. What is done, what each workstream
produced, what is still open, and what the next researcher/agent
needs. No execution, no uploads; all work is static analysis of the
user's own game files.

## 1. What is done

| Workstream | Produced | Headline result |
|---|---|---|
| A — Binary (Ghidra 11.4.2) | `PE-ANALYSIS.md`, `KEY-FUNCTIONS.md`, `FUNCTION-MAP.csv` (20,740 rows), `ghidra_out/unpacked/` + `ghidra_out/packed/` | 20,740 functions, 59,319 call edges; WinMain → virtual-dispatch main loop (no classic GetMessage loop); Steam mandatory at init; frame update, D3D9/FMOD/DirectInput inits, vehicle handlers, lobby RPC, threading — all decompiled. Packed exe is a SteamStub-style wrap (inferred, strong); analyse the unpacked exe. |
| B — Asset formats | `ASSET-FORMATS.md`, `readers/` (`ga_reader.py`, `sbf_reader.py`, `geom_reader.py`, `test_readers.py`), `asset-inventory.csv` (1,514 entries), `fixtures/` | jkGA XOR-LCG directory cracked, LZ-A/RLE solved; 893 entries fully decompressed, 555 multi-segment first-segment only, 66 raw; 83/83 reader tests pass. Live `scripts.ga` is a third variant (one entry differs from stock: `loader.lua` index 30). |
| C — Classes / Lua API | `CLASS-STRUCTURES.json` (313 types), `CLASS-STRUCTURES.md`, `LUA-API.md` | 313 RTTI types (sizes only — no fields, no vtables); no `net::` types in the table; 2,791 call sites, 72 events; cheats/debug catalogue; cut-content list; live-vs-stock PitLane hook in `utils.lua`. |
| D — Prior-findings verification | `PRIOR-FINDINGS-VERIFICATION.md` (124 claims), `prior-findings/` (6 docs, preserved, not edited) | 59 VERIFIED, 2 FAILED (live `scripts.ga` hash; `net::lobby::LobbyMng` as a contiguous string), 24 UNVERIFIED, 14 PENDING-GHIDRA, 25 NOT-CHECKABLE-HERE. |
| E — REA cross-checks | `REA-EVIDENCE.md`, `rea/` (PE reports, function cross-check) | REA 7.0.0 PE evidence reproduces A; caught A's manifest error (both exes DO carry a 346-byte asInvoker manifest); Ghidra provider refused 11.4.2, so function evidence is a Ghidra-headless fallback (31/31 decompiles identical to A). |
| F — REA / Ghidra 12.2 | `ghidra_out/rea/` (analyze + 4 decompiles + xrefs + search) | Ghidra 12.2 + JDK 25, REA healthy; 21,126 functions (+397 vs 11.4.2 — toolchain difference); 4/4 decompiles match A exactly; RPC `Method5<VRpcMethod__do_searchRandomRooms_269@…>` RTTI found. **Still running at the time workstream G was written — use E's files, do not wait for F.** |
| Networking port (delivered earlier) | `~/workspace/reverse/smashcars-steam/` (`INVENTORY.md`, `STEAM_PORT.md`, `INTERFACE.md`, `steam.lua`, harness 27/27) | PS3→Steam Lua port; mock harness 27/27 PASS (lua 5.4); no live Steam test; native `steam.*` binding still required from the main mod team; `Script2Tbl` loadstring flag on the room-message receive path. |
| G — This workstream | `ENGINE-ARCHITECTURE.md`, `PHYSICS.md`, `RENDERING.md`, `AUDIO.md`, `NETWORKING.md`, `CUT-CONTENT.md`, `RUST-IMPLEMENTATION-PLAN.md`, `RESEARCH-STATUS.md` (this file) | Subsystem deep-dives + Rust plan + final assembly docs, synthesised from A–E + prior docs. No Rust engine was built. |

## Phase 2 — physics + collision (2026-12-04)

Five workstreams, all static analysis, all complete and verified by
the coordinator. Deliverables: updated `PHYSICS.md` (Phase 2
addendum), new `COLLISION.md`, updated `ENGINE-ARCHITECTURE.md`,
`KEY-FUNCTIONS.md`, `FUNCTION-MAP.csv` (+1 row; see below),
`CLASS-STRUCTURES.json` (+23 Havok packfile types),
`PHASE2-SUMMARY.md`, and the final zip
`TrackEngine-Physics-Research-Phase2.zip`. Workstream reports and
data live under `research/phase2/ws-*/`; shared tests under
`research/phase2/tests/`; master runner
`research/phase2/tests/run_all_phase2.py`.

| Workstream | Produced | Headline result |
|---|---|---|
| A — Havok step + timestep | `ws-a-havok-step/WS-A-REPORT.md`, `step-analysis.md`, `havok-modules.csv`, `ghidra/` (20/20 decompiled) | Havok 6.1.0-r1 modules identified; `004ac980` is NOT a step (WaterRing sweep); real step `00420370 → 0041fe90`, fixed 1/60 s substeps; bullet_time lerp; 21 disabled collision-filter pairs; main-thread-driven step, Havok worker threads exist. |
| B — Vehicle layout + config | `ws-b-vehicle-layout/WS-B-REPORT.md`, `vehicle-layout.csv` (87 fields), `property-catalogue.csv` (110 rows, 107 names), `test_property_system.py` (6 test functions, all pass) | Dispatcher DOES call handlers directly (overturns D C04); dot-product twins byte-identical; corrected derived-RPM formula; init cluster + record layouts; config source resolved to file level (12 vehicle `.sbf` files in `common.ga`). |
| C — Dynamics | `ws-c-dynamics/WS-C-REPORT.md`, `step-evidence.md`, `dispatch-evidence.md`, `dynamics-constants.csv` (26 constants), `test_dynamics.py` (58 checks, all pass) | Dispatcher resolution independently confirmed; step chain located with RTTI/vtable evidence; full property→storage map; exact-bit constants (59.999996, 3.40282e38). |
| D — Collision + boost/jump | `ws-d-collision/WS-D-REPORT.md`, `packfile-parse.md`, `hk_packfile.py`, `test_packfile.py` (79/79 pass), 9 CSVs (shapes, bodies, vehicles, wheels, MOPP, materials) | Havok packfile layout derived from fixups (hkClass 48 B / hkClassMember 24 B); MOPP offsets adjudicated (rigid body +0x10 and mesh +0xc0 VERIFIED; MOPP +0x34 VERIFIED as offset, payload-dependent); boost is a 0..1 fraction; jump/stunt/recovery mapped; surface materials + damage-scoring distinction. |
| E — Lua bindings + REA | `ws-e-lua-rea/WS-E-REPORT.md`, `lua-physics-bindings.csv` (69 bindings), `rea-crosscheck.md`, `rea-json/` (53 files), extracted Lua trees (PC live + stock + PS3, 256 files — file lists only in the zip) | 69 Lua physics bindings (35 vehicle + 34 game); PC handlers take a leading `vehicle` arg PS3 lacks; 93 event-messenger slots, setter/getter agree on all 93; live-vs-stock delta settled (only `loader.lua` differs, PitLane hook); REA 12.2 cross-checks agree with 11.4.2, no new lossy-signature case. |

**Test totals (all suites pass):** B 6 test functions pass; C 58
checks pass; D 79/79 pass; E shared runner 182 passed, 0 failed
(114 Lua bindings + 68 REA cross-check). Master runner
`run_all_phase2.py`: **325 passed, 0 failed** (6 + 58 + 79 + 182;
B's suite prints a pass message rather than a numeric count, so its
6 test functions are counted as 6).

**FUNCTION-MAP.csv note:** 43 of the 44 Phase 2 functions already
had placeholder rows (`Unresolved game function`, UNKNOWN) in the
20,740-row Phase 1 CSV, so no duplicates were appended; only
`0068ae20` (no Ghidra function record) was appended as a new row —
new total **20,741 rows**. The enriched Phase 2 purposes for all 44
functions are in `phase2-function-additions.csv` (in the zip and in
`research/phase2/`), and in `KEY-FUNCTIONS.md`.

**Headline Phase 2 findings:** the physics step is `00420370 →
0041fe90 → 0056e520`/`0056e8c0` at fixed 1/60 s substeps (exact-bit
accumulator, exact-equality termination mechanism still OPEN);
`004ac980` is a WaterRing deferred-destruction sweep; the dispatcher
directly calls 8 handlers (antenna via `00497f60`); boost is a
fraction; the Havok packfile format is derived and the MOPP offsets
are verified for `common.ga`; 69 Lua physics bindings and 93 event
slots are inventoried. See `PHASE2-SUMMARY.md` for the full summary
and honest limits. No engine was built — research only.

## 2. Per-subsystem confidence summary

| Subsystem | Confidence | One-line status |
|---|---|---|
| PE / DRM / identity | VERIFIED | Unpacked exe is the target; packed is a SteamStub-style wrap (inferred). |
| Entry / main loop | VERIFIED | Virtual-dispatch loop; app-object vtables unresolved. |
| Init (`004745c0`) | VERIFIED | Steam mandatory; archive mounts; init-chain callees unread. |
| Frame update (`00426590`) | VERIFIED | Phase order known; tail callees unread; physics step body unread. **Phase 2:** step located — `00420370 → 0041fe90 → 0056e520`/`0056e8c0`, fixed 1/60 s; `004ac980` is a WaterRing sweep, not the step (PHYSICS.md Phase 2 addendum). |
| Scene loader (`gm::LOADER`) | VERIFIED | Gate, `MenuEntry`, stage machines, 64-slot common loader. |
| Threading / async I/O | VERIFIED | Thread helpers, async file reader/writer, semaphores; owners partly open. |
| Memory management | PARTIAL | Helpers, placement-new, lobby pool, config heap sizes; general allocator unknown. |
| Vehicle physics | VERIFIED (properties) | 9 handlers, fallbacks, binary32 rounding split; step body + units + on-disk producer OPEN. **Phase 2:** step located (fixed 1/60 s accumulator); dispatcher directly calls 8 handlers; config source resolved to file level (12 vehicle `.sbf` files); boost/jump/stunt/recovery mapped; 69 Lua physics bindings + 93 event slots inventoried. Units + AI control law still OPEN. |
| Havok / collision | PRIOR only | Version + packfile magic/sections verified; MOPP offsets + fixup ranges not re-verified. **Phase 2:** packfile layout derived from fixups (hkClass 48 B / hkClassMember 24 B); MOPP offsets verified for `common.ga` payloads (rigid body +0x10, mesh +0xc0 VERIFIED; MOPP +0x34 VERIFIED as offset, payload-dependent); shape inventory + materials parsed. Level collision still blocked by multi-segment `scenes.ga`. |
| Rendering | VERIFIED (init) / STRINGS-ONLY (features) | D3D9 init + texture creation decompiled; frame render body, shaders, shadows, water, camera, particles unread. |
| Geometry (GEOM) | PARTIAL | PMCD + names verified; vertex/index/material layout OPEN. |
| Textures | PARTIAL | `vtbl` footer verified (508); pixel decoding + `y` field + M01 atlas OPEN. |
| Audio (FMOD) | VERIFIED (init) | FMOD init incl. SigmaTel case; `sound.bnk`/`.prj` OPEN; OGG 44,100 Hz 1–2ch verified. |
| Lua API | VERIFIED (PS3) / PARTIAL (PC) | 2,791 sites, 72 events; PC Lua line-level decoding open. **Phase 2:** 69 Lua physics bindings inventoried (35 vehicle + 34 game), 93 event-messenger slots with setter/getter agreement on all 93; PC handlers take a leading `vehicle` arg PS3 lacks; PC Lua extracted (82 live + 82 stock + 91 PS3 files). Native event-fire path still OPEN. |
| Networking (native) | VERIFIED (surface) / OPEN (transport) | Lobby/RPC surface + packet pattern known; send sink, full layout, receive path, race sync unknown. |
| Networking (Steam port) | DELIVERED, UNTESTED LIVE | Lua + mocks 27/27; no live test; `steam.*` binding missing. |
| Cut content | VERIFIED (list) | MP cut-down, test scenes, `vr` check, "Please Buy Game", cheats, 5 largest functions unresolved. |

## 3. What is still open (consolidated)

From ENGINE-ARCHITECTURE.md §11 + the subsystem docs:

1. App-object vtables (`*DAT_00a1e6c0` +0x30/+0x34, `*DAT_00a1e6b8` +0x2c).
2. `004745c0` init-chain callees; `00426590` tail callees.
3. `0x0055c240` (decompiler timeout) and the 5 largest functions
   (`008b71a0`, `0089f5f0`, `00899840`, `008b1410`, `008a6460`).
4. Multi-segment `.ga` continuation format (blocks 555 entries).
5. GEOM vertex/index/material layout.
6. Texture pixel data / `vtbl` `y` field / M01 atlas dimensions.
7. Havok packfile header + section directory; MOPP offsets.
   **Phase 2 — PARTIALLY RESOLVED:** the packfile section directory
   is derived from the files' own fixup tables (D,
   `packfile-parse.md`; hkClass 48 B / hkClassMember 24 B, member
   offset at record+0x12); MOPP offsets are verified for `common.ga`
   payloads (rigid body +0x10 → shape and mesh +0xc0 → subpart array
   VERIFIED; MOPP +0x34 VERIFIED as the child-shape pointer offset,
   payload-dependent — buffalo's child is a ListShape, not a storage
   mesh). Still open: MOPP bytecode decode, `offset.w` meaning, and
   level collision (blocked by item 4).
8. `sound.bnk` / `sound.prj` layout; OGG filename → event mapping.
9. General allocator / heap manager; scratch-pad arena use.
10. `menu.ga` + `_addn001.ga` mounts vs the supplied directory.
11. Lobby: live-lobby construction path, `LobbyMng+0x20` nonzero
    store, RPC send sink, full packet layout, receive path.
12. Race netcode / vehicle sync wire format.
13. PC Lua line-level decoding; native Lua signatures.
    **Phase 2 — PARTIALLY RESOLVED:** PC Lua extracted line-level
    (82 live + 82 stock files) and compared with PS3 (91 files);
    69 physics bindings + 93 event slots inventoried (E). Native
    event-fire path and some wrapper targets still OPEN.
14. Live-vs-stock `scripts.ga` delta reconciliation (B: `loader.lua`
    index 30; C: `utils.lua` span + PitLane hook). **Phase 2 —
    RESOLVED:** only `loader.lua` differs (stock 1,380 lines vs live
    1,347); B was right, E settles it. The live file carries an
    appended PitLane hook loading external
    `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` at startup
    (arbitrary-Lua-execution hazard; not executed or quoted).
15. Render/audio/input bodies beyond the init entry points.
16. Vehicle property record's on-disk producer; units for all values;
    AI control law; `004ac980` physics-step body. **Phase 2 —
    PARTIALLY RESOLVED:** `004ac980` is NOT a physics step (WaterRing
    deferred-destruction sweep — A, B, C, E agree); the real step is
    `00420370 → 0041fe90 → 0056e520`/`0056e8c0` at fixed 1/60 s (A, C);
    the on-disk producer is resolved to the file level (12 vehicle
    `.sbf` files in `common.ga`, each with a TypifiedData record and
    an embedded Havok packfile — B). Still open: units for nearly
    all values; AI control law; who calls the dispatcher/init
    cluster; the SBF-record → TypifiedData deserialisation.

## 3b. What is still open — Phase 2 additions (2026-12-04)

17. Who calls dispatcher `00498810`, the init cluster
    (`004a9700`–`004aa540`), and the vehicle-data constructor
    `004a93b0`; who creates the TypifiedData container searched by
    `006e7020`; the SBF-record → TypifiedData deserialisation path.
18. Step internals: the exact Havok symbol name of `0056e520`;
    which code advances the world `+0x14` accumulator by 1/60 per
    substep; the accumulator's exact-equality termination mechanism
    (clamping hypothesis, INFERRED); identities of the manager
    `+0x2c/+0x30/+0x34` objects; meaning of sim type 3; world #2
    purpose and whether `mgr+0x28` varies at runtime; the
    `hkpWorld` vtable puzzle (only 3 code pointers at `0x92da34`).
19. Runtime consumers not located: drive/brake torque application
    and gear shifting inside Havok's vehicle step; steering input →
    wheel angle; airborne-control application; the `00493260`/
    `004932c0` mirror-array (`ctx+0x4f8`) consumer; surface→id
    resolver `00550e70`; writer of the `surfacesFriction` /
    `surfacesSpeedFactors` arrays.
20. MOPP bytecode decode; `hkpMoppCodeCodeInfo.offset.w` meaning;
    per-subpart material values in storage-mesh files.
21. Native Lua-event firers (`onPlayerLanded`,
    `onVehicleFlipped`, `onPlayerRotationFinished`,
    `onVehicleRespawned`, `onPlayerBrokeObject`,
    `onPlayerCollidedWithObject`); controller-type enum values 0/2/3
    (only 1 = AI is certain); `00490050` ghost-timer body;
    `0043bed0` interpolation controller role (no callers);
    `0048d770` air-control state offset; writer of record `+0x3c`
    (max boost); authored values for the 51 `00497f60` properties.
22. Vtable/listener wiring is INFERRED, not traced: `00496a30`
    (collision callback) has no static callers — presumed Havok
    contact-listener registration via function pointer; `vmrk`
    volume native wiring and the `onPlayerEnterVolume` firer;
    level-mesh collision (`nav::CollisionSet`,
    `game::LevelMesh`).

## 4. What the next researcher/agent needs

### 4.1 Toolchain

- **Ghidra 12.2 + JDK 25 for REA.** REA 7.0.0's Ghidra provider
  refuses Ghidra 11.4.2 (needs 12.x, verified build 12.2).
  Temurin OpenJDK 25.0.5.1 is installed at
  `~/workspace/tools/jdk25/` (job's copy) and
  `~/workspace/tools/jdk-25.0.5.1+2/` (duplicate downloaded
  2026-12-04). Ghidra 12.2 (official NSA 12.2 release,
  `ghidra_12.2_PUBLIC_20261016`, zip SHA-256 `2c2cd776…be67`) is
  installed alongside 11.4.2 — **do not replace 11.4.2**; the
  11.4.2 results remain the primary evidence and REA is the
  cross-check. With JDK 25, `rea doctor --provider ghidra` reports
  healthy: True. REA's first Ghidra 12.2 analyze attempt timed out
  (import+analysis over 330 s); use
  `REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000` (30 min).
- **Ghidra 11.4.2 + JDK 21** remains the primary toolchain for the
  existing projects (`ghidra_out/unpacked/project`,
  `rea/ghidra-fallback/project`). Note: Java is not on PATH after a
  reboot — check or reinstall OpenJDK 21 before using Ghidra 11.4.2
  (see MEMORY.md, Chess Titans note — same VM quirk).
- REA 7.0.0 (`rea-agents@7.0.0`, npm global, `/usr/bin/rea`),
  Node v24.22.1. `GHIDRA_INSTALL_DIR` is persisted in
  `~/.config/rea/rea.json`.

### 4.2 Missing inputs (requested, not supplied)

- **The prior workbench source, Ghidra export, SQLite index, and
  `data/vehicle-parameters.json`.** 25 D claims are
  NOT-CHECKABLE-HERE for this reason (texture decoder, RoomModel,
  RouteCompiler, workbench commands, vehicle-parameters data).
  Without them, the prior Phase-4 texture decoder, Phase-5
  RoomModel and Phase-6 RouteCompiler cannot be verified — only
  their specs (in `prior-findings/PHASES-4-6.md`) are citable.
- **PS3 EBOOT** for the PS3 comparison (executable-level lobby
  initialisation path is the prior docs' proposed discriminator
  for the live-lobby question; the PS3 EBOOT here was identified
  by header only, `SCE\0`).
- **PS3 archives** (no PS3 `.ga`, `.geomdata`, `.tex_data`, MSFC
  audio or `scripts.sdat` payloads in this workspace) — all PS3
  claims are prior-only.

### 4.3 A live run (for runtime behaviour)

Nothing in this job was executed. The following can only be settled
by a live run, on real Windows with Steam and the user's own install
of app 111300 (not this VM):

- Runtime behaviour of the frame loop, physics step, render passes,
  audio routing, and loader scheduling.
- Whether a live lobby is reachable (factory indirection /
  placement-new hypothesis).
- The `Script2Tbl` receive path, the PitLane hook's target file,
  and the `"Please Buy Game"` context.
- Any comparison between TrackEngine and the original (lap times,
  vehicle feel, menu flow) — Phase 5 of the Rust plan.

### 4.4 Suggested next steps (in order)

1. Finish/consume workstream F (Ghidra 12.2 / REA): the REA
   decompile/xref cross-checks (suspension `0x498e70`, activate
   `0x433ea0`, LoadScene `0x469cd0`, init `0x4745c0`) are done and
   match A; fold any further F output into KEY-FUNCTIONS.md rather
   than re-running A.
2. Trace the `00694xxx` RPC send-sink table argument and the
   `00426590` tail callees — the two highest-value Ghidra
   follow-ups (they gate NETWORKING.md §5 and the render phase).
3. Resolve the multi-segment `.ga` continuation (B §4) — it gates
   full scene/texture/geometry payloads and therefore the rendering
   and physics phases of the Rust plan.
4. Read `004ac980` (physics step) and the GEOM loader — they gate
   the physics and rendering phases respectively.
5. Extract the PC Lua files with B's readers and do the line-level
   PC-vs-PS3 comparison (C §11) — it gates the scripting phase and
   resolves the `luaGoToMultiPlayer` routing and the live-vs-stock
   delta.
6. Only then start Rust Phase 0/1 (RUST-IMPLEMENTATION-PLAN.md §13).

## 5. File index (this job)

All under `~/workspace/reverse/smashcars-pc/research/`:

| File | Contents |
|---|---|
| `ENGINE-ARCHITECTURE.md` | Full architecture synthesis + arbitration table + open questions |
| `PHYSICS.md` | Havok 6.1, vehicle dynamics, collision (prior-only), unresolved items |
| `RENDERING.md` | D3D9 pipeline, GEOM/textures, shaders/water/shadows/camera/particles (strings-only flagged) |
| `AUDIO.md` | FMOD init, OGG verified, `sound.bnk`/`.prj` open, PS3 MSFC prior-only |
| `NETWORKING.md` | Delivered Steam port + native lobby/RPC + prior lifecycle + race-netcode gap |
| `CUT-CONTENT.md` | Every cut/disabled/unfinished reference across A/B/C/D |
| `RUST-IMPLEMENTATION-PLAN.md` | Per-subsystem Rust mapping (wgpu/Rapier/Kira/mlua/Quinn/egui), phased plan, gates |
| `RESEARCH-STATUS.md` | This file |

Inputs (read, not edited): `PE-ANALYSIS.md`, `KEY-FUNCTIONS.md`,
`FUNCTION-MAP.csv`, `ASSET-FORMATS.md`, `CLASS-STRUCTURES.md`,
`CLASS-STRUCTURES.json`, `LUA-API.md`,
`PRIOR-FINDINGS-VERIFICATION.md`, `REA-EVIDENCE.md`,
`asset-inventory.csv`, `readers/`, `fixtures/`, `ghidra_out/`,
`rea/`, `prior-findings/` (6 docs, preserved), and
`~/workspace/reverse/smashcars-steam/` (networking port).

## 6. Honest limits (restated)

- No game was executed; no live Steam test; no playable multiplayer
  build; no Rust engine was built in this job.
- The 5 largest functions' purpose is unresolved; render/audio/input
  bodies beyond the init entry points are unread; the Havok packfile
  directory, GEOM vertex layout, texture pixel data, `sound.bnk`/
  `.prj` layout, multi-segment continuation, lobby transport, race
  sync, and the general allocator are all open.
- Prior-workbench claims that could not be re-checked (workbench
  source not supplied) are marked NOT-CHECKABLE-HERE, not repeated
  as fact. Where prior docs and A disagree, the arbitration table in
  ENGINE-ARCHITECTURE.md §10 says which wins and why.
