# Smash Cars (PC) — Physics

Workstream G. Synthesis from workstreams A (Ghidra 11.4.2), B (asset
formats), C (RTTI/Lua), D (prior-findings verification) and E (REA
cross-checks), plus the prior docs. No execution, no new decompilation.
Confidence tags as in ENGINE-ARCHITECTURE.md. **PRIOR** marks a
prior-workbench claim that was not re-derived in this job; its D verdict
is given in each case.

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
