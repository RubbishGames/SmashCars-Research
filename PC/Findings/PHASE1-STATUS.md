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

## 2. Per-subsystem confidence summary

| Subsystem | Confidence | One-line status |
|---|---|---|
| PE / DRM / identity | VERIFIED | Unpacked exe is the target; packed is a SteamStub-style wrap (inferred). |
| Entry / main loop | VERIFIED | Virtual-dispatch loop; app-object vtables unresolved. |
| Init (`004745c0`) | VERIFIED | Steam mandatory; archive mounts; init-chain callees unread. |
| Frame update (`00426590`) | VERIFIED | Phase order known; tail callees unread; physics step body unread. |
| Scene loader (`gm::LOADER`) | VERIFIED | Gate, `MenuEntry`, stage machines, 64-slot common loader. |
| Threading / async I/O | VERIFIED | Thread helpers, async file reader/writer, semaphores; owners partly open. |
| Memory management | PARTIAL | Helpers, placement-new, lobby pool, config heap sizes; general allocator unknown. |
| Vehicle physics | VERIFIED (properties) | 9 handlers, fallbacks, binary32 rounding split; step body + units + on-disk producer OPEN. |
| Havok / collision | PRIOR only | Version + packfile magic/sections verified; MOPP offsets + fixup ranges not re-verified. |
| Rendering | VERIFIED (init) / STRINGS-ONLY (features) | D3D9 init + texture creation decompiled; frame render body, shaders, shadows, water, camera, particles unread. |
| Geometry (GEOM) | PARTIAL | PMCD + names verified; vertex/index/material layout OPEN. |
| Textures | PARTIAL | `vtbl` footer verified (508); pixel decoding + `y` field + M01 atlas OPEN. |
| Audio (FMOD) | VERIFIED (init) | FMOD init incl. SigmaTel case; `sound.bnk`/`.prj` OPEN; OGG 44,100 Hz 1–2ch verified. |
| Lua API | VERIFIED (PS3) / PARTIAL (PC) | 2,791 sites, 72 events; PC Lua line-level decoding open. |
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
8. `sound.bnk` / `sound.prj` layout; OGG filename → event mapping.
9. General allocator / heap manager; scratch-pad arena use.
10. `menu.ga` + `_addn001.ga` mounts vs the supplied directory.
11. Lobby: live-lobby construction path, `LobbyMng+0x20` nonzero
    store, RPC send sink, full packet layout, receive path.
12. Race netcode / vehicle sync wire format.
13. PC Lua line-level decoding; native Lua signatures.
14. Live-vs-stock `scripts.ga` delta reconciliation (B: `loader.lua`
    index 30; C: `utils.lua` span + PitLane hook).
15. Render/audio/input bodies beyond the init entry points.
16. Vehicle property record's on-disk producer; units for all values;
    AI control law; `004ac980` physics-step body.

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
