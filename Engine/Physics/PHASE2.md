# Smash Cars (PC) — Physics

Workstream G. Synthesis from workstreams A (Ghidra 11.4.2), B (asset
formats), C (RTTI/Lua), D (prior-findings verification) and E (REA
cross-checks), plus the prior docs. No execution, no new decompilation.
Confidence tags as in ENGINE-ARCHITECTURE.md. **PRIOR** marks a
prior-workbench claim that was not re-derived in this job; its D verdict
is given in each case.

> **Phase 2 correction notice (2026-12-04):** §0, §2.1 and §3 below
> predate Phase 2 and are superseded in part — `004ac980` is NOT the
> physics step (it is a WaterRing deferred-destruction sweep), the
> dispatcher DOES directly call its handlers, and the MOPP offsets are
> now verified per payload. See the "Phase 2 addendum (2026-12-04)" at
> the end of this file; the older sections are kept as the Phase 1
> record and are not rewritten.

## 0. Headline

- Physics is **Havok 6.1.0-r1, statically linked** (no Havok DLL in the
  import table). Version strings `Havok-6.1.0-r1` (×2), `HavokWorkerThread`,
  `* NO HAVOK MEMORY LEAKS FOUND *`, hk reflection sources and
  `hkx*` class names are in the unpacked exe (A, PE-ANALYSIS.md).
  **VERIFIED** as strings; the Havok *runtime behaviour* was never
  observed (no execution).
- Vehicle dynamics are the best-resolved subsystem in the binary: a
  property-dispatch system (`00498810` + 9 handlers) that parses named
  scalar/list properties from text with `sscanf("f!%f")` and stores them
  into a vehicle parameter record, with scale-dependent arithmetic that
  is byte-exact in binary32. **VERIFIED** (A §5; E confirms `00498e70`).
- The per-frame physics step is `004ac980`, called from the frame update
  `00426590` after the entity update loops and before the Lua update.
  Its body is **not yet read**. (A §1.)
- Collision / rigid-body behaviour beyond the packfile level is
  **PRIOR-only** (MOPP offsets from TrackStudio, D G10
  NOT-CHECKABLE-HERE). Do not present it as verified.

## 1. Havok integration

### 1.1 Version and linkage

| Fact | Evidence | Confidence |
|---|---|---|
| Havok 6.1.0-r1 | `Havok-6.1.0-r1` ×2 in unpacked exe strings; packfile magic in common.ga (73 occurrences) and scenes.ga (117), 0 in Geometry.ga/Textures.ga | VERIFIED (A; B §8) |
| Statically linked | No Havok DLL among the 17 import DLLs; Havok class-reflection tables embedded (`hkClass`/`hkClassMember` format strings around file offset `0x51ff48`–`0x5249b8`) | VERIFIED (A) |
| Havok worker threads | String `HavokWorkerThread` | VERIFIED as string (A); thread ownership not separated from game threads — see ENGINE-ARCHITECTURE.md §8 |
| Havok Visual Debugger server | Strings referencing `.\System\Io\Socket\Bsd\hkBsdSocket.cpp`, `(Windows)WSAStartup failed with error!`, `Server created and will poll for new client(s) on port …` | VERIFIED as strings (A); whether the VDB server runs in the shipped build is OPEN — it also owns part of the WS2_32 import surface (see §5) |
| Shape-type enums | `HK_SHAPE_MOPP`, `HK_SHAPE_SPHERE`, … in strings | VERIFIED as strings (A) |
| Reflection sources | `e:\RSYS\Build\code\Ps3CompleteXs\Source\…\hkStackTracerWin32.cxx`, version strings for Havok 3.0–6.1 | VERIFIED as strings (A); PS3 build paths in a PC binary — shared codebase evidence |

### 1.2 Havok packfiles in the archives

**VERIFIED** (B §8): packfiles are embedded inside SBF payloads, e.g.
`airring.sbf` in common.ga at decompressed offset 6,508:

```
"Havok-6.1.0-r1\0"  ff ff ff ff ff ff ff ff ff ff
"__classnames__"  00 00 00 00 00 ff d0 00 00 00 a0 00 00 00 ...
"__types__" ... "__data__" ... hkClass ... hkpPhysicsData ...
```

- Section names `__classnames__`, `__types__`, `__data__` and class
  names `hkClass`, `hkpPhysicsData` are VERIFIED.
- **INFERRED from prior docs, not re-derived:** 4-byte pointers,
  little-endian on PC, section directory with local/global/virtual/
  export/import/end offsets (prior ASSET-FORMATS.md; D G09b
  UNVERIFIED).
- **OPEN:** the packfile header layout before the version string, and
  a full section-directory parse — the magic is *not* at a fixed offset
  inside its SBF, and the bytes before it belong to the enclosing SBF.
  (B §8/§13.)
- Prior claim (FINDINGS.md / ENGINE-ARCHITECTURE.md): both M01 scenes
  contain Havok 6.1.0-r1 packfiles with 4-byte pointers; PC layout flags
  specify little-endian, PS3 big-endian; local/global/virtual fixup
  range boundaries are reported in the section directory. D G09a
  VERIFIED (packfiles present), G09b UNVERIFIED (pointer width /
  byte order / fixup ranges). **Treat the fixup-range claim as PRIOR,
  not verified here.**
- M01 declared sizes (PC 7,491,934 vs PS3 8,589,740) are UNVERIFIED
  (D G05) — blocked by the multi-segment `.ga` gap (B §4).

### 1.3 Collision / rigid-body behaviour — PRIOR only

Prior docs (ENGINE-ARCHITECTURE.md, "Collision and Havok") state that
existing TrackStudio code associates a PC rigid body's `+0x10` with its
shape, a MOPP wrapper's `+0x34` with its storage mesh, and the mesh's
`+0xc0` with its subpart array, using the packfile fixups — and warn
explicitly that these offsets describe TrackStudio's recovered PC
decoding subset and must be verified per payload before use, that no
PS3 MOPP generation or collision conversion is implemented, and that
console vertex/index descriptors are unresolved.

**D verdict: G10 NOT-CHECKABLE-HERE** (TrackStudio source not
supplied). **No collision offset in this section is verified in this
job.** The binary-side evidence that exists is:

- `nav::` namespace in the types table (30 types): `nav::navgrh::NavigationGraph`
  (152 B), `nav::VoxelGrid` (52 B), `nav::visgrh::VisibilityGraph`
  (92 B), `nav::CollisionSet::{Plane, Part}`, `nav::Vector<T>`,
  `nav::Ptr<Obstacle>` (C §2/§6). Sizes only — no member offsets, no
  vtable layouts (C §7).
- `game::LevelMesh` fixup `00423880` relocates relative pointers at
  object `+0x20/+0x24/+0x98/+0x9c/+0xa0` (A §2) — a serialisation
  fixup, not a collision-shape layout.
- Lua-visible collision events (C §6): `onPlayerCollidedWithObject`,
  `onAiCollidedWithObject`, `onPlayerBrokeObject`,
  `onPlayerPassUnderneathCar`, `onPlayerHitNpc`, `onNpcKickedPlayer`,
  `onNpcKickedAi`, `onPlayerLanded`, `onVehicleFlipped`,
  `onAiEnterVolume` / `onAiLeaveVolume`, `onPlayerEnterVolume` /
  `onPlayerLeaveVolume`, plus `vmrk.IMPORT_VOLUME:GetVolumeByName('vol_limit')`
  and `vmrk.isMatrOriginInVolume(matr, vol)`.
- Damage table `_tbl_damage.lua` (C §10): default `[-1]=1`; `[10]/[11]=10`;
  `[12]–[19]=35` (wheel, can, rock, wood, "arbuz", pot, cola, bottle…).
  This is Lua data, not a physics constant.

**Unresolved:** MOPP generation, shape construction from `.geom` /
packfile data, the rigid-body/shape ownership chain, and any
collision-response tuning. All of these need the Havok packfile
section-directory parse (B §8 OPEN) plus a live run; none can be
derived from strings + RTTI sizes alone.
...[truncated 12621 chars]
## 2. Vehicle dynamics — the property-dispatch system

### 2.1 Dispatcher — `00498810` (VERIFIED, A §5)

Name dispatch by inline strcmp + `sscanf`. Properties handled directly:

- `"scale"` (`"f!%f"`): recompute ratio `1.0/old`, call `00493920`
  (scale update), `004954a0`, `00495780`, `00421870`.
- `"chassisMass"` (`"f!%f"`): `00541770(1.0/mass)`, `00499ac0`,
  virtual `+0xc`.
- 3-vector (`"3!%f %f %f"`, scaled, `00541de0`); scalar store at
  `*(ctx+0x34)+0x40`.
- Else tries wheel `00498cb0`, suspension `00498e70`, then
  `00499120/004993e0/00499550/00499790/00499990/00497f60`.
- Returns 1 handled / 0 not.

**Arbitration note:** prior docs say the dispatcher "calls" the
suspension and wheel handlers. D C04 UNVERIFIED that direct edge:
`00498810`'s visible calls are to `0x81926a` (import), `0x493920` and
`0x4954a0`; the handlers' only direct callers are thunks `00498b4e` /
`00498ad1`, which themselves have no direct callers. The dispatch is
real but indirect (function pointers / virtual dispatch). A §5 lists
the dispatcher as calling the handlers in its summary table; the
precise edge is indirect — do not draw a direct `E8` call in a
call graph.

### 2.2 The nine handlers (all VERIFIED, A §5)

All share the pattern: name match via matcher `0040b0a0`
(INFERRED body — called by 14 functions, all vehicle-property
handlers; body not yet read), scalar/list parse via
`sscanf("f!%f")` (or `"3!%f %f %f"`), store into the vehicle
parameter record.

| Address | Handler | Properties parsed |
|---|---|---|
| `0x00498e70` | Suspension | `axlesHardPointsY`, `axlesSuspensionLengths`, `axlesSpringsStrength`, `axlesSpringsDampingCompressionRelaxation` |
| `0x00498cb0` | Wheel | `wheelsFriction`, `wheelsSlipAngle`, others via `0040b0a0` → stores at `+0x10`, `*(ctx+0x70)`, or via `004863b0` → `+0x80` |
| `0x00499120` | Chassis inertia | `chassisUnitInertiaRoll`, `chassisUnitInertiaPitch`; calls `004863b0`, `00499a90`, `00499ac0` |
| `0x004993e0` | Torque / gear | `wheelsTorqueRatios`, `gearsRatios` |
| `0x00499550` | RPM limits | `minRPM`, `maxRPM`; calls `0048c680` |
| `0x00499790` | Wheel mass / braking | `wheelsMasses`, `maxBreakingTorque` |
| `0x00499990` | Spin damping | `normalSpinDamping`, `collisionSpinDamping` |
| `0x00497f60` | Jump / boost | `jumpSpeed`, `boostTorqueFactor` (largest handler, 2,218 bytes); calls `00495880` |
| `0x00495880` | Antenna | `antennaStrength`, `antennaDamping` |

### 2.3 Suspension handler — `00498e70` (VERIFIED, A §5; E confirms)

- Reads ctx `+0x1c/+0x34`; walks the signed-byte wheel count at `+0x20`,
  matches the selector at wheel-record `+0x24` (stride `0x28`).
- `axlesHardPointsY` → `local*scale` into a 0x30-stride array at `+4`.
- `axlesSuspensionLengths` → `local*scale` at `+0x20`.
- `axlesSpringsStrength` → `local/scale` into a 0xc-stride array.
- `axlesSpringsDampingCompressionRelaxation` → parses the **same**
  `sscanf("f!%f")` source **twice**, stores `(1.0/scale)*value` at `+4`
  and `+8` — i.e. **no separate authored compression/relaxation
  values exist in this path**. Confirms the prior doc, including the
  `1.0/scale`-vs-`/scale` float-bit distinction (D C02b, resolved by A).
- REA/Ghidra 12.2 decompile matches: same names, wheel-count loop at
  `+0x20`, selector at record `+0x24`, stride `0x28`, dest stride
  `0x30`, `sscanf("f!%f")`, `local * scale`. (E.)

### 2.4 Wheel handler — `00498cb0` (VERIFIED, A §5)

- `wheelsFriction`: store at record `+0xc`, and `+0x14 = value * 2.0f`.
- `wheelsSlipAngle`: store at `+0x18 = value * (π/180)` (degrees→
  radians). The constant float32(π/180) = `0x3c8efa35` =
  0.017453292f exists at exactly one file offset (`0x56ecf0`, VA
  `0x96fcf0`); D C03 PENDING-GHIDRA is resolved by A for the constant's
  use in this handler.
- Other names via matcher `0040b0a0` → stores at `+0x10`,
  `*(ctx+0x70)`, or via `004863b0` → `+0x80`.

### 2.5 Spring-record initialiser — `004aa200` (VERIFIED, A §5)

- `006e7450("scale", &1.0f)`; per wheel:
  `006e7450("axlesSpringsStrength")` fallback 50.0f,
  `006e7450("axlesSpringsDampingCompressionRelaxation")` fallback 3.0f.
- Stores `strength/scale`, `damping/scale` in **both** damping fields.
- Copies spatial values from a 0x50-stride source
  (`+0x28/+0x30/+0x34/+0x38/+0x3c`) to a 0x30-stride dest
  (`+0x20/+0x0/+0x4/+0x8/+0xc`); inits trailing fields with −1.0f.
- `006e7450` is the named property lookup (+endian swap): calls
  `006e7020(name, out, selector)`; if `param_4==1` byte-reverses the
  4-byte result (BE/LE swap).
- `007c3f40` is the property-record reader: index `0xffffffff` → only
  if count (`+0x84`) is −1, else index must be ≤ `0x400` and < count;
  returns `*(record+0x8c+4*index)`, 1 ok / 0 fail. Exact match to the
  prior doc (D C06 VERIFIED).

### 2.6 Scale update — `00493920` (VERIFIED, A §5)

`FUN_004216f0(ratio)`; spatial fields (0x30-stride: `+0x0…+0xc`,
`+0x20`) × ratio; spring fields (0xc-stride: `+0,+4,+8`) ×
`1.0/ratio`. (D C12 VERIFIED.)

### 2.7 Fallback constants (VERIFIED, A §5; D C07 VERIFIED)

Float constants read from `.rdata`:

| Constant | Value | Address |
|---|---|---|
| scale fallback | 1.0f (`0x3f800000`) | `DAT_0096312c` |
| spring-strength fallback | 50.0f | `DAT_0096fd30` |
| spring-damping fallback | 3.0f | `DAT_0096322c` |
| degree→radian | 0.017453292f (`0x3c8efa35`, float32(π/180)) | `DAT_0096fcf0` |
| friction multiplier | 2.0f | `DAT_00963198` |
| (unnamed) | 0.8f | `DAT_00963240` |
| (unnamed) | −1.0f | `DAT_0096fcb4` |
| (unnamed) | 0.0f | `DAT_0096e91c` |

**No SI units are verified for any fallback.** D C14 VERIFIED the
prior caveat: the fallback values are specific to failed lookups in
the PC code and have no verified SI units. The prior workbench's
independent suspension rig (single sprung mass, RK4, cosine bump;
demo: ~2.05 Hz, ~12.2 mm peak travel, ~3.36 m/s² peak acceleration
over 2 s / 1,001 samples) is a *separate SI model* that does not
import PC values — do not mix its numbers into the native behaviour.
(D C15/C16; the workbench source was not supplied, so the rig itself
is NOT-CHECKABLE-HERE, D C17.)

### 2.8 Binary32 rounding split (VERIFIED, A §5; D C08/C10 VERIFIED)

The initialiser and the live handler compute damping differently,
and the difference is observable in float bits. Prior doc, confirmed
by A: for native binary32 input `7` and scale `3`, the initialiser
path (`damping/scale`) yields bits `0x40155555` and the live path
(`(1.0/scale)*value`, i.e. multiply by an already-rounded reciprocal)
yields `0x40155556`. A Rust reimplementation that wants bit-faithful
vehicle behaviour must reproduce this split, not "simplify" it —
see RUST-IMPLEMENTATION-PLAN.md.

### 2.9 Where the property values come from — OPEN

- The seven inspected property names were **not found as literals in
  441 PC archive members or 542 PS3 members** (prior scan; D C13
  VERIFIED the negative scan). A negative text scan does not establish
  absence of serialised, encoded or generated settings.
- The in-memory property source is identified (`007c3f40` reader,
  `006e7450`/`006e7020` lookup) but **the producer and on-disk
  location of the records remain unresolved** (prior
  VEHICLE-PHYSICS.md; D C05 VERIFIED for the lookup chain only).
- `data/vehicle-parameters.json` (the prior workbench's
  machine-readable vehicle definitions) was **not supplied**
  (D J03 NOT-CHECKABLE-HERE). The property names in §2.2 are the
  ground truth for TrackEngine's vehicle data in this job — do not
  treat the missing JSON as available.
- Car catalogue (Lua, C §10): `_tbl_cars.lua` (8,970 B) —
  `directory='common/vehicles/'`, `frame_no=34`,
  `visual_damage_threshold=0.1`; per chassis `{mesh, frames={open,
  locked}, screen_name, speed/nitro/control/stability ratings, offset,
  frame_no, {bodies…}}`; chassis names incl. MONSTER / Puncher /
  Firestorm / Buffalo. **Menu ratings are separate from suspension
  parameters** (prior doc; the catalog does not carry physics values).

## 3. The per-frame physics step — `004ac980`

Called from the frame update `00426590` (A §1). Body **not yet read**
(A §9 follow-ups list the `00426590` tail, but `004ac980` itself is
not in the read set). What is known about its context:

- It runs after the per-entity update loops (stride `0x1c`, virtual
  `+0x28` update / `+0x1c`) and before the Lua update `00676f00`
  and render `00424340`.
- Frame dt is available at `+0x1e1c` in the frame-update object, and
  time scale ("bullet_time") is applied to dt before the physics step
  (`+0x1dc0/+0x1dcc`).

**Unresolved:** step size / substepping, whether Havok's world step is
called directly from `004ac980` or via a wrapper, and how vehicle
forces (torque/gear/RPM/boost — §2.2) reach the Havok vehicle. No
claim is made here about the integration scheme.

## 4. AI / navigation physics-adjacent types

From the RTTI table (C §2/§6, sizes only):

- `car_path::AIVehicleControllerData` 528 B (largest type in the table),
  `car_path::PathProfile` 152 B, `car_path::ProfileEntry(Ex)`.
- `nav::navgrh::NavigationGraph` 152 B, `nav::VoxelGrid` 52 B,
  `nav::visgrh::VisibilityGraph` 92 B, `nav::CollisionSet::{Plane, Part}`.
- `game::VehicleGameData` 276 B (per-vehicle gameplay state),
  `game::VehicleDefaultCameraData` 456 B.
- `editor::AIPathData`, `editor::AIVolumesData` (editor data for AI
  paths/volumes).

Lua side (C §5): `ai_list` in 7 SP cfgs (m01, m03, m05, m06, m07, m09,
m10) — 7 AI cars, names `ai_1`…`ai_7`, chassis Firestorm/Buffalo/
Puncher with palette coordinates; m02/m04/m08/m11/m12 and all mp cfgs
have no `ai_list`. Checkpoint order comes from `cfg.pass_order`
(`volN` names). AI events: `onAiEnterVolume`, `onAiLeaveVolume`,
`onAiCollidedWithObject`, `onAiDamagedPlayer`, `onPlayerDamagedAi`,
`onNpcKickedAi`.

**No AI steering, path-following or vehicle-control law was recovered.**
The AI controller's internals are OPEN; only its data types and its
Lua-visible inputs (racing line profile, checkpoint volumes, AI roster)
are established.

## 5. Sockets vs physics — the WS2_32 attribution problem

The 29 WS2_32 imports are a full BSD-socket client+server surface
(`socket, connect, bind, listen, accept, send, recv, WSASend/WSASendTo,
select, gethostbyname, gethostname, inet_addr/ntoa, htons/ntohs/htonl/
ntohl, setsockopt, ioctlsocket, WSAStartup/Cleanup, WSAAsyncSelect,
WSAGetLastError, __WSAFDIsSet, closesocket, getsockname, getpeername`).
Part of this surface is Havok's own (VDB server strings, §1.1). Which
WS2_32 call sites belong to the game (`net::lobby` RPC) vs Havok VDB
can only be settled from Ghidra xrefs (`ghidra_out/unpacked/
import_callers.tsv`) — A, PE-ANALYSIS.md. **A WS2_32 call site is not
by itself lobby evidence, and not by itself Havok evidence.** See
NETWORKING.md for the lobby side.

## 6. What is still unresolved (physics)

1. `004ac980` body — step/substep scheme, Havok world-step call.
2. How the vehicle property record (§2) is populated at runtime, and
   where its on-disk producer lives.
3. Havok packfile header + section directory (B §8 OPEN) — blocks
   collision-shape reconstruction.
4. MOPP / rigid-body / shape offsets — PRIOR only (D G10
   NOT-CHECKABLE-HERE); must be re-derived per payload.
5. Units for every fallback and property value (D C14).
6. AI control law (no recovered steering/path-following code).
7. Race sync: vehicle state synchronisation between machines was
   engine-side on PS3; on PC no live lobby path was found (see
   NETWORKING.md). Whether the PC binary ever synchronised vehicle
   physics state, and by what packet layout, is OPEN.
8. The 5 largest functions (§ENGINE-ARCHITECTURE.md §11.5) — purpose
   unresolved; if any of them is physics-adjacent, it is not yet known.

---

## Phase 2 addendum (2026-12-04)

Synthesis of TrackEngine Phase 2 workstreams A–E (Havok step, vehicle
layout, dynamics, collision, Lua/REA). Static analysis only; nothing
was executed. This addendum corrects and extends the Phase 1 sections
above; where it contradicts a Phase 1 statement, this addendum wins.
Detail lives in the workstream reports under
`research/phase2/ws-*/WS-*-REPORT.md` — cited per section below.
Confidence tags as in ENGINE-ARCHITECTURE.md.

### P2.1 Havok modules and the game/Havok separation (A §1)

Havok **6.1.0-r1, statically linked** (no Havok DLL among the 17 import
DLLs). Modules identified from strings, class names and addresses
(full evidence table: `ws-a-havok-step/havok-modules.csv`): hkBase,
hkpPhysics, hkpVehicle, hkpMopp, hkSerialize/hkPackfile,
hkVisualDebugger, hkpMultiThreadedSimulation, hkpWorldCinfo. **VERIFIED.**

Address clustering separates the two layers: **game code**
`0x0040xxxx`–`0x004axxxx`, `0x0068xxxx`–`0x006dxxxx`,
`0x0073xxxx`–`0x007fxxxx` (frame update, vehicle property system, Lua,
rendering, app loop) calls Havok through thin `__thiscall` wrappers;
**Havok library code** `0x0054xxxx`–`0x0056xxxx`, `0x005exxxx`
(world/simulation/vehicle/viewer implementations, identified by the
`.\World\hkpWorld.cpp` source path at `0x92da34+0x50`, hkClass tables
and `TtPhysics` profiling strings). Boundary wrappers include
`005458c0`/`00545990`/`005459c0`/`005459f0` (virtual slots
`+0x0c/+0x10/+0x14/+0x18` on `*(world+8)`), `00544de0` (→ `0056e520`),
`00545ac0` (→ `0056e8c0`), `00544cd0`/`00544cf0` (→ `005680e0`/
`005680f0`), `00544d10` (multithreaded-simulation object init).
**VERIFIED** (A §1.2–§1.3).

The vehicle → Havok link is still **OPEN** in one place: the
`hkpVehicleInstance` creation site and how game property values reach
`hkpVehicleData` were not found (the only code xref to the class name
is the VDB viewer `005ee830`). The SBF-loader fixup (`00640ac0` hash +
`00642200` RTTI lookup) is the likely resolution path (A §1.4, B §8).

### P2.2 The real physics step — `00420370` → `0041fe90`, fixed 1/60 s (A §2.2, C §6.4)

**`004ac980` is NOT a physics step — the Phase 1 label was wrong.**
It is a deferred-destruction sweep over a global doubly-linked list
headed at `DAT_00a78e58` holding `game::WaterRing` objects (0x68 bytes
each, vtable `0x96f574`; node named `"EndRing"`, template
`"waterRing"`; factory `004ac670`, called from water-splash functions
`00411db0`/`004909a0`). For each node whose object has the byte at
`+0x64` set it calls the virtual deleting destructor (vtable slot 0,
arg 1), unlinks the node and releases a refcount. Sole caller is the
frame update `00426590` at `0x426a12`. **VERIFIED** (A §2.1, B §1.2,
C §6.1, E §7 — four workstreams agree).

The real step chain, **VERIFIED** independently by A and C:

```
00426590  frame update (this, float dt) — scaled dt at +0x1dc0
  └─ 00420370(scaled dt)   fixed-timestep driver; this = physics manager (global DAT_00a78e08)
       ├─ 00544cd0(world1, dt) → 005680e0: world+0x20 = world+0x14 + dt  (target time)
       ├─ 005459f0(world1)     virtual +0x18 on *(world+8), returns int (discarded)
       └─ while 00544cf0() == 0   [005680f0: world+0x20 == world+0x14, exact float ==]
            ├─ job queue *(mgr+0x2c): virtual +4(1/60), then +0(1/60)
            └─ 0041fe90()         one 1/60 s substep
       └─ 00420730()              post-step bookkeeping (watchdog/profiling; body beyond that OPEN)
```

- **Substep worker `0041fe90`** (166 B): if `*(world+0xdc) == 3`
  (multithreaded, the default — `"HavokMultithreaded"` defaults to 1):
  `00544de0(mgr+0x30, 1/60)` → **`0056e520`** (928 B, step core,
  `"TtPhysics"` profiling; time window `[start, end]`, `dt`, `1/dt`
  written to `world+0x1a0..0x1ac`, virtual `+0x14` on `[world+0x4c]`
  with the window, gravity-scalar products to `world+0x10c/+0x110`),
  thread-pool virtuals, then `00545ac0(mgr+0x30, mgr+0x34)` →
  **`0056e8c0`** (1,519 B, island/collision phase — tags
  `"LtInterIsland"`, `"Stduplicates"`, `"StsortPairs"`,
  `"StaddAgt"`; sorts collision pairs, adds agents). Else
  (sim type 2, single-threaded): `005458c0(world1, 1/60)` — virtual
  `+0x0c` on `*(world+8)`. **VERIFIED** for the heads; the bodies of
  `0056e520`/`0056e8c0` beyond the head are OPEN, and the exact Havok
  symbol name of `0056e520` is INFERRED-strong
  (`hkpWorld::stepDeltaTime` or its immediate core), not proven.
- **Fixed substep `DAT_00964274` = 0.016666668f = 1/60 s, bits
  `0x3c888889`.** The number of substeps per frame is
  `frame_dt / (1/60)`, driven by the accumulator loop — a fixed-step
  accumulator with variable frame dt, not a variable step.
- **Loop-termination mechanism is OPEN, with a leading hypothesis:**
  `005680f0` tests exact float equality, yet arbitrary frame dt does
  not in general land exactly on `current + frame_dt`. `0056e520`
  passes the `[start, end]` pair to a virtual that can adjust it in
  place — hypothesised to clamp the final substep to land exactly on
  the target (INFERRED, not verified). Do not replace the
  exact-equality test with `current < target` in a reconstruction
  until this is resolved.
- **Second world (network mode only):** if `*(mgr+0x20)` (world #2)
  exists, `0041fe90` runs `n = floor(*(mgr+0x28) * 60.0f)` substeps
  of `005458c0(world2, 1/60)`; `mgr+0x28` is initialised to 0.3f, so
  `n = 18` per main substep. Whether the field changes at runtime,
  and what world #2 is for, is OPEN (A §2.3, C §6.3).
- **Fast-forward `00427550`** (160 B): calls `00420370(1.5f)` — a
  1.5 s fast-forward (90 substeps). Body VERIFIED; trigger OPEN
  (called from `00428e90`, a 20-byte thunk; its callers OPEN).
- **World creation (VERIFIED):** `0041ff60` (world #1, 800-byte
  `hkpWorld` via ctor `00547a90(cinfo, 0xeac4)` — the second arg
  60,000/60068, meaning OPEN) and `004203f0` (world #2, network mode
  only, cinfo copied from world #1 by `00545b70`), both called from
  physics init `00425c10` (644 B, vtable slot `+0x3c`). `00425c10`
  also builds the cinfo (gravity −9.8f, `0.05f`, `5000.0f`), sets sim
  type 3 = multithreaded / 2 = single-threaded, creates the
  manager/dispatcher object via `004ff610`, and registers the 21
  collision-filter pairs (below). `hkpWorldCinfo` defaults from
  `0054f310` are tabulated in full in A §2.5 (offsets are raw — do
  not map them to named solver parameters without the Havok 6.1.0-r1
  header). **Collision filter: the 21 pairs are DISABLED collisions**
  — `004ff610` fills the 32-group filter with `0xFFFFFFFF`
  (collide-everything), `004ff5a0(a, b)` clears bits symmetrically.
  Pairs: (1,3), (1,6), (11,6), (11,2), (7,1), (7,9), (7,6), (7,8),
  (9,1), (9,9), (9,3), (9,4), (9,5), (9,6), (10,1), (10,4), (10,5),
  (10,6), (10,7), (10,8), (10,9). Group semantics OPEN (A §2.6).
- **Threading (VERIFIED structure; work split OPEN):** the step is
  driven from the main thread (`006c9cf0` → `0068ae20` run method →
  `006c8340` frame driver → `00426590` → `00420370` → `0041fe90`).
  Havok worker threads exist and are created at init (`0041f9b0` →
  `0041fc90` → thread config `004c48c0` — 4 MB stacks, name
  `"HavokWorkerThread"` — pool `004c48f0`, sim object init
  `00544d10`); the multithreaded path routes each substep through
  the job system. Which parts of the simulation execute on workers
  vs the main thread is OPEN (A §4).
- **E's "step site OPEN" is SUPERSEDED** by A and C's independent
  location (coordinator arbitration, decision 3).

### P2.3 Frame dt, timers and bullet_time (A §3)

- Timers **VERIFIED**: `00692570` = microseconds
  (`(ticks × 1,000,000) / frequency`), `00692510` = milliseconds,
  both via QPC function pointer `DAT_00a1e760`; `006925d0` (456 B)
  selects the source by `"__timer__"` config: `"mm"` (default,
  timeGetTime, 1 ms resolution), `"qpc"`, `"rqpc"` (affinity-masked).
  Frame dt in `00426590` = tick delta × `1e-6` (`DAT_0096fce8`); if
  the delta is 0, dt = `0.016f` (`DAT_0096fe54`). **No dt clamp was
  found in `00426590`** — a long frame produces `dt / (1/60)`
  substeps with no visible upper bound (a clamp could exist upstream
  in `006c8340`/`0068ac40`, which were only partially read; OPEN).
- **bullet_time (VERIFIED constants and formula; scope OPEN):**
  default scale 1.0f; if enabled, `scale = (target − 1.0) × blend +
  1.0` (lerp toward a target scale by the blend factor at
  `+0x1dc4`); scaled dt at `+0x1dc0` = scale × incoming dt, remainder
  accumulator at `+0x1dcc` += incoming − scaled; `+0x1da0` += scaled
  dt × 1.5f. The scaled dt is what reaches `00420370` and the entity
  loops. Implement bullet_time as a lerp on the frame dt *before*
  the fixed-step accumulator, in binary32 with the exact operation
  order (A §3.3).
- Network-mode clock `0073d190` = monotonic `max(prev, now +
  offset)` under two critical sections (A §3.2).

### P2.4 Dispatcher resolution (A §5.1, B §1.3, C §1, E §1.7)

**RESOLVED — prior D C04 was WRONG.** Dispatcher `00498810` (1,163 B)
directly calls **EIGHT** property handlers via `E8` (objdump-verified
call sites + callgraph edges): `0x498ad1`→`00498cb0` (wheel),
`0x498b4e`→`00498e70` (suspension), `0x498b64`→`00499120` (chassis
inertia), `0x498ba6`→`004993e0` (torque/gear), `0x498bca`→`00499550`
(RPM), `0x498be4`→`00499790` (wheel mass/braking), `0x498bfa`→
`00499990` (spin damping), `0x498c17`→`00497f60` (jump/boost/misc).
The 9th handler, antenna `00495880`, is reached via `00497f60`'s tail
delegate, not from the dispatcher. C's "nine direct" is a counting
looseness; E confirms eight. The prior check scanned only
`0x498810`–`0x4988e0`, which ends before the first handler call at
`0x498ad1`; the supposed "thunks" `00498b4e`/`00498ad1` are just call
instructions inside the dispatcher body. The old §2.1 arbitration
note above is superseded by this. **Who calls the dispatcher is still
OPEN** (verified negative: zero `E8`/`E9` rel32 hits, zero LE-dword
references, zero callgraph callers — reached via computed/indirect
entry, likely the SBF-loader fixup `00640ac0` + `00642200` RTTI
lookup). The same negative holds for the init cluster
`004a9700`–`004aa540` and the vehicle-data constructor `004a93b0`
(C §2), which allocates the sub-objects and calls the init cluster.

Dispatcher order (VERIFIED): `scale` → `chassisMass` →
`chassisCenterMass` (`"3!%f %f %f"`, ×scale) → `topSpeed` (stored raw
at `*(ctx+0x34)+0x40`) → wheel (+ sync `00493260` for
`wheelsSlipAngle`, `004932c0` for `wheelsViscosityFriction`) →
suspension → `00499120` (+ `extraTorqueFactor` mirror to `ctx+0x51c`)
→ `004993e0` → `00499550` → `00499790` → `00499990` → `00497f60` (+
`004952d0`, clear `ctx+0x4f4/+0x4f5`) → virtual fallbacks
`(*(ctx+0x68)+0x18)`, `(*(ctx+0x6c)+0x2c)`; returns 1 handled / 0
not. Matcher `0040b0a0` is a plain 47-byte strcmp (0 equal, −1/+1);
Ghidra drops the string arguments to it, so property names were
recovered from objdump immediates (B §1.3, C §1, E §4).

### P2.5 Dot product and the corrected derived-RPM formula (A §5.2, B §1.4, C §4)

`0048c680` and `004a9310` are **byte-identical** 134-byte dot-product
functions: `dot = Σ_j wheelRecord[j][+0x0] × torqueRatio[j]` (wheel
source `*(ctx+0x8c)`, 0x28-stride records, two per loop iteration;
ratio array `*(gearRecord+0x28)`; bound `*(ctx+0x90)` wheel count;
tail element for an odd count; even-indexed products accumulate in
XMM1, odd in XMM0, tail in XMM2 — for 4 wheels
`(w1·r1 + w3·r3) + (w0·r0 + w2·r2)`; a sequential sum gives a
different last bit). **Ghidra 11.4.2 decompiles both as no-op
countdown loops — the SSE body is entirely absent — and the callers
lose the use of the result.** Warn readers to check objdump for SSE
code whenever a decompile looks like a pointless loop over a count
(A §5.5 audited every other cited function in A: the dot products
are the only dropped-body cases there).

Corrected derived-RPM formula (objdump-verified in both callers,
`00499550` maxRPM branch and `004a9e20` topSpeed branch):

```
transmission+0x10 = maxRPM / ((topSpeed_kmh × (1/3.6) / dot) × 60 × (1/2π))
```

The Phase 1 formula (maxRPM in the denominator, no dot product) was
wrong. Wheel `+0x0` is most plausibly the wheel radius (INFERRED);
the derived field is the overall RPM ratio at top speed (INFERRED
semantics, VERIFIED arithmetic). Default car (maxRPM 7500, topSpeed
120 km/h, four 0.35 m wheels, ratios 1.0): derived ratio **32.9867**
(binary32; float64 cross-check agrees) (B §1.4, C §4).

### P2.6 Vehicle layouts and the config source (B §§1–3, C §§2–3)

Full tables: `phase2/ws-b-vehicle-layout/vehicle-layout.csv`
(87 fields) and `property-catalogue.csv` (110 rows, 107 distinct
names = 97 dispatcher names + 10 init-only names). Layout headlines
(all VERIFIED unless noted):

- **Vehicle ctx:** `+0x1c` wheel-array owner, `+0x20` wheel count
  (byte), `+0x24` steering record, `+0x34` scale/parameter record,
  `+0x70` Havok-side object (INFERRED), `+0x4f8` derived
  slip/viscosity mirror array, `+0x51c` extraTorqueFactor mirror.
- **Wheel record, 0x28 stride:** `+0x0` radius (INFERRED), `+0x4`
  mass, `+0x8` length-like (UNKNOWN), `+0xc` friction, `+0x10`
  viscosity, `+0x14` friction×2.0 (init writes constant 20.0),
  `+0x18` slip angle (radians), `+0x1c` force-feedback multiplier,
  `+0x20` 2·|gravity vector| (INFERRED), `+0x24` selector.
- **Spring spatial record, 0x30 stride** (`+0x0..+0xc` hardpoint
  vector, `+0x20` length); **spring strength record, 0xc stride**
  (strength, damping, damping — one authored damping value written
  to both `+0x4` and `+0x8`; there are no separate authored
  compression/relaxation values).
- **Transmission record:** `+0x8` downshiftRPM, `+0xc` upshiftRPM,
  `+0x10` derived RPM ratio (§P2.5), `+0x14` clutchDelayTime,
  `+0x18` reverseGearRatio, `+0x1c` gears array, `+0x28`
  torque-ratio array. **Engine:** `+0x8` minRPM, `+0xc` optRPM,
  `+0x10` maxRPM, `+0x14` maxTorque, `+0x18/+0x1c` torque factors,
  `+0x20/+0x24/+0x28` resistance factors. **Brake:** 0xc-stride array
  (`+0x0` maxBreakingTorque, `+0x4` minPedalInputToBlock, `+0x8`
  handbrake bool; `+0x14` wheelsMinTimeToBlock). **Aero:** `+0x8`
  airDensity, `+0xc` frontalArea, `+0x10` dragCoefficient, `+0x14`
  liftCoefficient, `+0x20` extraGravity, `+0x24` constant −8.0.
  **Spin damping:** `+0x8` normal, `+0xc` collision, `+0x10`
  switch threshold. **Steering:** `+0x8` maxSteeringAngle (radians),
  `+0xc` maxSpeedFullSteeringAngle (m/s).
- **Constructor `004a93b0`** (new, C §2): allocates sub-objects via
  `004b9db0(size, 0xb)` and calls the init cluster `004a9700`,
  `004a9b90`, `004a9c80`, `004a9e20`, `004aa0a0`, `004aa200`,
  `004aa420`, `004aa540`. Init defaults (VERIFIED): gravity
  (0, −9.8, 0); frictionEqualizer 0.5; torque factors 0.625/0.5/1.5;
  extraTorqueFactor −0.5; chassis inertias 1.0; maxVelocityFor
  PositionalFriction 0; engine maxTorque 500 / minRPM 1000 / optRPM
  5500 / maxRPM 7500; gears `{2.0, 1.5, 1.0, 0.75}`, torque ratios
  `1.0/wheelCount`; brake maxBreakingTorque 1500, minPedalInputToBlock
  0.9, wheelsMinTimeToBlock 1000; aero airDensity 1.3, frontalArea
  1.0, dragCoefficient 0.7, liftCoefficient −0.3; spin damping
  1.0/4.0/1.0; spring strength 50.0, damping 3.0.
- **Config source — resolved to the file level (B §3.2):** the 12
  per-vehicle `.sbf` files in `common.ga` (one per body in
  `_tbl_cars.lua`: buffalo, buggy, buggy_SC, cheetach, corsair,
  formula, hotshot, overkill, pixel, puncher, spitfire, termite;
  141–157 KB decompressed each). Each `.sbf` contains BOTH the game's
  TypifiedData record (queried by `006e7020`/`0075a910`/`007c3f40`,
  type id 3) AND an embedded Havok 6.1.0-r1 packfile with
  `hkpVehicleInstance` / `hkpVehicleData` and the full
  `hkpVehicleDefault*` field tables. The named-selector lookup chain
  (`006e7450` → `006e7020` → `0075a910` → `007c3f40`, with BE/LE
  byte-swap variants) is VERIFIED. Per-vehicle numeric values inside
  the packfile `__data__` section are now decoded for the Havok side
  (see P2.8 and COLLISION.md); the TypifiedData deserialisation path
  and the SBF-record → TypifiedData mapping remain OPEN.
- **Rounding split (VERIFIED, reproduced in tests):** binary32 input
  7, scale 3: init `damping/scale` → bits `0x40155555`; live
  `(1.0/scale)*value` → bits `0x40155556`. Same split for 50/3
  (`0x41855555` vs `0x41855556`). A reconstruction must reproduce the
  operation order, not just the values (B §3.4, C §7).
- **Units:** UNKNOWN for nearly all values. Only unit evidence:
  angles authored in degrees, stored in radians (× π/180); speeds
  authored in km/h, stored in m/s (× 1/3.6) — except `topSpeed`,
  stored raw (E §4.2). Gravity −9.8 + the conversions suggest
  metres/seconds (INFERRED, not verified per property).
- **Roster (B §4):** PC `_tbl_cars.lua` extracted cleanly (live
  `scripts.ga` entry 2, LZ-A, 9,584 B); 3 chassis × 4 bodies = 12
  cars; chassis ratings are menu ratings, not physics; health
  (95–185) and critical_hit_points (10–16) are Lua-side, not physics.
  No Lua code passes physics values — the Lua→engine handoff is the
  vehicle name, which selects the `.sbf`.

### P2.7 Suspension / wheels / friction / steering / airborne — runtime summary (C §§3–5, D §§1–3)

Property → storage map for all handlers is in C §3 and D §1.1
(51 names in `00497f60` alone, offsets + transforms). Runtime
headlines:

- **Suspension:** hardpoint `+4` (×scale), length `+0x20` (×scale),
  strength `+0` (/scale), damping `+4` and `+8` both
  `(1.0f/scale)*value` from the same parse — one authored value.
  Scale update `00493920`: spatial 0x30-stride fields × ratio,
  spring fields × 1/ratio, wheel `+0`/`+8` × ratio.
- **Wheels/friction:** friction `+0xc` (and `+0x14` = value×2.0),
  slip angle `+0x18` (×π/180), viscosity `+0x10`,
  maxVelocityForPositionalFriction (owner `+0x70`),
  frictionEqualizer (owner `+0x80`). Havok side: wheel contact is a
  **raycast** (`hkpVehicleRaycastWheelCollide` +
  `FrictionMapVehicleRaycastWheelCollide`, the game's custom
  collider with an `hkpAabbPhantom`); per-wheel Havok values are in
  `phase2/ws-d-collision/wheel-params.csv` (buffalo: radius 0.2822 m,
  mass 8 kg, friction 2.2 front / 1.6 rear, viscosity 0.05,
  maxFriction 20.0, slipAngle 0.3491 rad). The Havok friction
  evaluation itself lives inside statically-linked Havok code;
  drive/brake torque application and gear shifting inside Havok's
  vehicle step were **not** traced to individual instructions — OPEN.
- **Steering:** limits parsed and stored (`maxSteeringAngle`,
  `maxSpeedFullSteeringAngle`, boost variants,
  `vehicleManualWheelAngleSpeed`/`MaxAngle`); Havok runtime fields
  `mainSteeringAngle`/`wheelsSteeringAngle` exist in reflection. No
  game code found mapping input → wheel angle per frame — OPEN.
- **Airborne:** parameters parsed and stored
  (`airControlActivationHeight`, `airControlThresholdScale`,
  `airPitch/Roll/YawAngularSpeed`, `airReorientVerticalTolerance`,
  `reorientStrength`/`reorientDamping`,
  `verticalContactThreshold/Friction/Restitution`); no runtime
  consumer found for most — OPEN except the air-control integrator
  `0048d770` (D §1.3) and the landing gates (P2.8).
- **Havok vehicle values (VERIFIED from packfiles, D §2.5):** all 12
  vehicles share the structure; engine minRPM 1000 / optRPM 7000 /
  maxRPM 15000 / maxTorque 350–375, torque factors 1.0/0.1,
  resistance 0.1/0.2/0.25, clutchSlipRPM 2000; **transmission is a
  single gear** (`gearsRatio` = [1.0]) on all 12 vehicles — a
  game-wide arcade design; `primaryTransmissionRatio` 9.759–14.248;
  steering 0.7854 rad (45°), `maxSpeedFullSteeringAngle`
  16.67–18.06 m/s; suspension length 0.48 m (buffalo), springs
  41.6667/8.3333/8.3333; brakes 1500/0.9/rear handbrake/
  `wheelsMinTimeToBlock` 0.3; aero 1.3/1.0/0.7/−0.3, extraGravity
  (0,−8,0); driver input slopeChangePointX 0.5, initialSlope 0.3,
  autoReverse 1; velocity damper 4.0/50.0/5.0. Full tables:
  `phase2/ws-d-collision/vehicle-data.csv` (12 rows),
  `wheel-params.csv` (48 rows). Note the Havok-side values differ
  from the game-side init defaults (e.g. maxRPM 15000 vs 7500) — the
  two layers are separate; do not merge them.

### P2.8 Boost / jump / stunt / recovery (D §1)

- **Boost is a 0..1 fraction, not seconds (VERIFIED):**
  `getBoostTime` (`00491380`, 13 B) returns
  `*(vehicle+0x36c) / *(param_record+0x3c)`; `setBoostTime`
  (`00491390`) sets `*(vehicle+0x36c) = *(record+0x3c) × arg`.
  `_tbl_nitro.lua` refill amounts are fractions in the same units
  (stars 1–5 → 0.15/0.3/0.5/0.7/1.0; Drift 0.15; New lap 0.25; …).
  Per-frame tick `00491e00`: when not boosting, decay timers
  (`+0x42c` −= dt, `+0x370` −= dt × 1.5, clamped ≥ 0); when boosting,
  drain `+0x36c` −= `boostLostSpeed` × dt (unless flag `+0x77c`
  set), rumble every `vibraBoostDelay` with power
  `vibraBoostPower × +0x370`, cut boost at 0; publish
  (vehicle, amount, max) every tick — the Lua
  `onPlayerBoostChanged(vehicle, val, max_val)` input. Boost
  on/off: `00490e10`/`00490ec0` (flag `+0x366`, sounds, particles).
  Apply/remove `0048d160`/`0048d230`: snapshot 12 dwords first
  (`0048d100`); on apply, replace 4 wheel frictions
  (`boostWheelsFriction`), 5 torque/resistance values, multiply
  torque by `boostTorqueFactor`, recompute the wheel-angular limit
  from `topSpeed × boostSpeedFactor`, replace 2 steering angles.
  **Writer of record `+0x3c` (max boost) is OPEN** — no store exists
  in the decompiled code; do not invent a `maxBoost` property name
  (no such string exists in `.rdata` or any archive). Gate
  `004a10c0` (input→boost, 1,441 B) also calls jump `00490be0` and
  stuck check `00491020`.
- **Jump (VERIFIED):** trigger `00490be0` (469 B) — guard jump state
  `+0x360` ∉ {1,2}; preconditions `00492500` (AI always allowed;
  player needs wheels-grounded-and-settled `004918b0` plus the 0.1
  height gate); impulse = `jumpSpeed × 005430b0()` (a time factor);
  if speed ≤ 10.0 apply impulse via `004c9490`, else reorient via
  `00492880` (with `reorientStrength`/`reorientDamping`) and set
  `(havok+0x44)+0x10 = 10000.0` (restored to the saved `+0x520`
  value on landing). Air control `0048d770` (912 B): integrate 3
  input axes, clamp ±1.0, scale by `1 / (airControlThresholdScale ×
  2π)`, apply angular velocity while airborne (`+0x368`); the exact
  vehicle offset of its 24-float state is OPEN.
- **Landing / stunt (VERIFIED):** two landing triggers — any wheel
  regaining contact after the 0.2 s jump-state timeout (`0048fd40`
  airborne state machine, 551 B), OR a vertical contact impulse ≥
  `verticalContactThreshold` (`00496c60`, called from collision
  callback `00496a30`). Landing handler `00492060`: quality =
  clamp((air_time − 0.5) × 2/3, 0, 1) (saturates at 2.0 s air time),
  rumble if air_time ≥ 0.5, effects `004a6710` (per-wheel landing
  particles by surface; publishes `timeInTheAir` and
  `landing_asphalt/sand/metal/grass/wood` fractions). Lua stunt flow:
  rotation accumulation with 0.15 threshold, +1 star per full
  rotation; on landing with quality > 0.25 and tricks in a row,
  "GOOD FLIP!" +1 star, else lose stars. **Native firers of
  `onPlayerLanded` / `onVehicleFlipped` /
  `onPlayerRotationFinished` are OPEN** (messenger slots exist; the
  firer was not pinned).
- **Stuck / recovery (VERIFIED):** `004918b0` grounded/settled check
  (all wheels in contact AND settled); `00491020` stuck/flipped
  check (slow, speed² < 1, AND NOT settled — name INFERRED, predicate
  VERIFIED); full reset `0048f7f0` (442 B); native respawn `0048fb80`
  (379 B, via Lua wrapper `00627670`) with ghost window
  `00490050(1, maxGhostTime, ghostShowDelay)` — `00490050` itself
  not decompiled (OPEN). Lua respawn constants: `out_of_track_pause`
  0.75, `wrong_way_respawn_delay` 2, `car_reset_tick_time` 0.7,
  `car_reset_max_time` 1.3, `car_reset_text_time` 0.4.
- **Surface-id bits (D §1.4):** asphalt bits 2/8/9, sand 3, wet sand
  6, water 7, metal 5, grass 4, wood 8. Consensus rule: all
  contacting wheels must agree on a surface (`00492ad0`), else −1
  (mixed). Quirk (INFERRED, needs a runtime check): bit 8 (wood)
  also sits in the asphalt mask `0x304` and the asphalt branch is
  tested first, so a bit-8 surface counts as asphalt, never wood.
  Surface friction/speed-factor arrays at record `+0xac`/`+0xb0`;
  their writer is OPEN.

### P2.9 Lua physics bindings (E §§2–5)

**69 bindings inventoried (35 vehicle methods + 34 `game` methods)**,
registration tables `00628880` (vehicle) / `006270d0` (game),
objdump-verified; full table
`phase2/ws-e-lua-rea/lua-physics-bindings.csv`. 47 of the 69 wrappers
have no separate entry in Ghidra 11.4.2 `functions.tsv` (small
contiguous wrappers merged into neighbours) — the registration tables
+ objdump are the authority there. Lua numbers are **float32** on the
8-byte stack slots (tag at slot +4: 3 = number); a reimplementation
must use f32, not f64, or the P2.6 rounding split will not reproduce.
Key bindings: `getBoostTime`/`setBoostTime` (fraction, P2.8),
`setVehicleLife`/`getVehicleLife`/`getVehicleMaxLife` (vehicle
`+0x414`/`+0x418`), `setColor` (HSL → shader params), `place`/
`placeOnMarker`/`respawn` (all through reset `0048f4a0`),
`setController`/`getController`/`aiControlled`/`disableAI`/
`changeControllerState` (controller at `+0x68`, vtable type query
`+0x1c`; 1 = AI VERIFIED, full 0/1/2/3 enum OPEN), `game.getVehicle`
(linear scan of the entity array `DAT_00a78ec8`), `hide`,
`acquireBomb`/`releaseBomb`/`detonateBomb` (last two: 0 Lua call
sites). **PC event handlers take a leading `vehicle` argument that
PS3 handlers lack** (VERIFIED, 10 player events — the systematic
SP/MP difference). **Event system = 93 `_luawrap_<Event>Messenger`
slots** in the `GameEventHandler` struct (`0061bad0`; `__index`
`006177c0`, `__newindex` `00614540`); setter and getter agree on all
93 offsets (slots `+0x10..+0x180`). The native→Lua fire path is OPEN.
`onAiDamagedPlayer` has a slot (`+0x9c`) but no Lua handler in either
tree. Tuning tables are value-identical PC vs PS3 (`_tbl_nitro`,
`_tbl_damage`, `_tbl_data`, `_tbl_cars` — PC adds MP-only entries).

### P2.10 Constants table (exact bits — do not round)

From `phase2/ws-c-dynamics/dynamics-constants.csv` (26 constants),
B §3.3 and D §1.2/§1.5. Values below are the binary32 values as read;
bit patterns are the authority.

| Constant | Value | Bits | Address | Use |
|---|---|---|---|---|
| Fixed timestep | 0.016666668 | `0x3c888889` | `DAT_00964274` | substep dt (A §2.2, C §6.4) |
| Seconds→frames factor | **59.999996** | `0x426fffff` | `DAT_0096fe18` | world-2 substep count (C §6.4) — 1 ulp below 60.0, not a literal 60.0 |
| Large sentinel | **3.40282e38** | `0x7f7fffee` | `DAT_0096fd10` | sentinel initialiser (C §6.4) — 17 ulps below FLT_MAX, not FLT_MAX |
| Gravity | −9.8 | — | `DAT_0096fe30` | world/vehicle gravity Y |
| µs→s | 1e-6 | — | `DAT_0096fce8` | frame-dt conversion |
| Zero-delta fallback dt | 0.016 | — | `DAT_0096fe54` | frame dt when tick delta is 0 |
| km/h→m/s | 0.27777779 | `0x3e8e38e4` | `DAT_0096fcd8` | speed conversion |
| deg→rad | 0.017453292 | `0x3c8efa35` | `DAT_0096fcf0` | angle conversion (π/180) |
| 1/(2π) | 0.15915494 | `0x3e22f983` | `DAT_0096fcd0` | derived-RPM formula |
| 60.0 | 60.0 | `0x42700000` | `DAT_0096fcd4` | derived-RPM formula |
| 2π | 6.2831855 | — | `DAT_0096fe20` | air-control divisor |
| 1.5 | 1.5 | — | `DAT_00963768` | boost timer decay; `+0x1da0` accumulator |
| 0.7 | 0.7 | — | `DAT_0096fce0` | boost-shadow speed threshold |
| 0.2 | 0.2 | — | `DAT_00963238` | jump-state timeout |
| 0.1 | 0.1 | — | `DAT_0096e918` | jump/damage epsilon |
| 10000.0 | 10000.0 | — | `DAT_0096fdc8` | jump `(havok+0x44)+0x10` override; damage-scale base |
| 0.66666667 | 0.66666667 | — | `DAT_0096fd14` | landing-quality scale (2/3) |
| 0.9 | 0.9 | — | `DAT_009631f8` | smoke-ring ground-normal dot threshold |
| 50.0 | 50.0 | — | `DAT_0096fd30` | ground-probe ray length (m); spring-strength fallback |
| 3.0 | 3.0 | — | `DAT_0096322c` | spring-damping fallback |
| 0.5 | 0.5 | — | `DAT_009636bc` | frictionEqualizer default; landing rumble air-time gate |
| 4.0 | 4.0 | — | `DAT_009642d8` | collision-rumble scale |
| 0.001 | 0.001 | — | `DAT_00964394` | damage formula scale |
| 5.0 | 5.0 | — | `DAT_009636b8` | big-crash impact threshold |
| 0.0001 | 0.0001 | — | `DAT_009643dc` | interpolation epsilon |
| −8.0 | −8.0 | — | `DAT_0096fd24` | aero record `+0x24` constant |

### P2.11 Updated open items (physics)

Resolved in Phase 2 (see RESEARCH-STATUS.md §3 for the full list):
dispatcher direct-call edge; `004ac980` identity; real step location
and fixed timestep; `scripts.ga` live-vs-stock delta (only
`loader.lua` differs — B was right, E settles it; the live file
carries an appended PitLane hook loading external
`%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` at startup — an
arbitrary-Lua-execution hazard of the same class as `Script2Tbl`,
not executed or quoted here); MOPP offsets (partially — see
COLLISION.md §2); config source at file level (12 vehicle `.sbf`
files); Havok packfile section-directory parse (D,
`packfile-parse.md`).

Still open (carried from §6 above, updated): (1) who calls the
dispatcher / init cluster / `004a93b0`, and the SBF-record →
TypifiedData deserialisation; (2) per-vehicle TypifiedData numeric
values (authored values for the 51 `00497f60` properties not
recovered from the archives); (3) step internals — exact Havok
symbol of `0056e520`, which code advances the `world+0x14`
accumulator, the accumulator exact-equality termination mechanism,
identities of manager `+0x2c/+0x30/+0x34` objects, meaning of sim
type 3, world-2 purpose; (4) runtime consumers — drive/brake torque
application and gear shifting inside Havok's vehicle step, steering
input → wheel angle, airborne-control application, mirror-array
(`ctx+0x4f8`) consumer, surface→id resolver `00550e70`; (5) units
for nearly all property values; (6) AI control law; (7) race sync;
(8) the 5 largest functions; (9) MOPP bytecode decode and level
collision (blocked by the 555 multi-segment `scenes.ga` entries);
(10) native Lua-event firers; (11) `0043bed0` interpolation
controller role (no callers); (12) `00490050` ghost timer body;
(13) `hkpWorld` vtable puzzle — only 3 code pointers at `0x92da34`
followed by float-looking data; do not assert a stepDeltaTime
vtable slot from it (A §1.5, C §6.2).
