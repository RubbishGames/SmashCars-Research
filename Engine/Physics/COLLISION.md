# Smash Cars (PC) — Collision

TrackEngine Phase 2, Workstream D synthesis (2026-12-04). Static
analysis only; nothing was executed. Target:
`SmashCars.exe.unpacked.exe`, SHA-256
`b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`,
image base `0x00400000`, PE32 x86, VS2008.

Sources: `research/phase2/ws-d-collision/WS-D-REPORT.md` (the full
report — cite it for detail), `packfile-parse.md` (verified packfile
layout), `hk_packfile.py` (parser), `test_packfile.py` (79/79 pass),
`collision-shapes.csv` (62 rows), `rigid-bodies.csv` (58 rows),
`vehicles.csv` (12 rows), `vehicle-data.csv` (12 rows),
`wheel-params.csv` (48 rows), `mopp-codes.csv` (29 rows),
`material-tables.csv` (123 rows), `world-cinfo.csv` (header only —
0 rows). Phase 1 context: PHYSICS.md §1.2–§1.3 (packfiles PRIOR-only,
MOPP offsets D G10 NOT-CHECKABLE-HERE) is superseded by this document
for `common.ga` payloads.

Confidence tags as in ENGINE-ARCHITECTURE.md. **VERIFIED** = traced to
an address, a constant in the binary, a parsed file offset, or a
passing test. **INFERRED** = consistent with the evidence but not
directly proven. **OPEN** = not established.

## 1. Havok packfile layout as derived (VERIFIED)

Derived from the files' own fixup tables, not from Havok
documentation (`packfile-parse.md`). 62 Havok packfiles, all in
`common.ga`, all fully decompressed (single-segment, LZ-A). Zero in
the first segments of `scenes.ga` / `Geometry.ga` (multi-segment
entries; packfiles there, if any, lie past 262,144 bytes).

- A packfile sits inside an SBF payload (e.g. `airring.sbf` at
  decompressed offset 6,508): 40 bytes of uninterpreted data, then
  `"Havok-6.1.0-r1\0"` + `0xFF` padding to 24 bytes, then a section
  directory of **48-byte section headers**. Pointer width 4 bytes,
  little-endian. Sections: `__classnames__`, `__types__`,
  `__data__` (plus `__classnames__`-style name tables).
- **hkClass record, 48 bytes:** `+0x00` m_name (ptr → NUL string in
  `__types__`), `+0x04` m_parent (ptr → parent hkClass record),
  `+0x08` m_objectSize (u32), `+0x10` m_enums, `+0x18` m_members,
  `+0x1c` m_numMembers, `+0x20–0x2c` zero (the class *signature*
  lives only in `__classnames__`).
- **hkClassMember record, 24 bytes:** `+0x00` m_name, `+0x04`
  m_class (ptr → member type's hkClass record), `+0x0c` u8 m_type /
  u8 m_flags, **`+0x12` u16 m_offset** (the member offset is the u16
  at record+0x12, not the u16 at +0x0c). m_type values match Havok
  `hkClassMember::Type` (0 VOID … 31 FLAGS; IDs 27–31 INFERRED from
  the Havok enum order plus member semantics).
- **Fixups:** local/global/virtual/export/import/end offsets in the
  section directory. The `__data__` object graph is walked from the
  root `hkpPhysicsData` at offset 0; an object's class comes from
  the `__data__` virtual fixups (third value = class-name offset in
  `__classnames__`, verified 29/29 on `buffalo.sbf`, 4/4 on
  `airring.sbf`). hkArray layout is 12 bytes: `{ m_data ptr,
  m_size u32, m_capacityAndFlags u32 }` (high bits of the last word
  are flags, `0xC0000000` typical).
- **Exe cross-check:** `hkBinaryPackfileReader` code is present
  (string `.\Packfile\Binary\hkBinaryPackfileReader.cpp` referenced
  from `004d6820`); `004d6770` looks up sections by tag iterating a
  48-byte-stride array; `004d4db0`/`004d4df0`/`004d4d30`/`004d4e70`
  are a pointer-map (golden-ratio hash, 8-byte entries,
  `0xFFFFFFFF` = empty).
- **OPEN:** the 40 bytes before the version string (not proven to be
  packfile header — do not parse them as header fields); the
  section-header `f1 = 0xFF000000` field; the `5` in `__types__`
  virtual triples; `hkpMaxSizeMotion` member decode is partial (its
  `type` member reads a non-enum value — the struct is a union and
  the layout needs more work).

## 2. Shape inventory (`common.ga`)

Per-file detail in `collision-shapes.csv`; per-body detail in
`rigid-bodies.csv`. Counts are files containing the class:

| Class | Files | Note |
|---|---|---|
| `hkpPhysicsData` / `hkpPhysicsSystem` | 62 / 62 | every packfile |
| `hkpRigidBody` | 58 | 4 files have no rigid body (`frog`, `seagull`, `wheelTrace`, +1) |
| `hkpConvexVerticesShape` | 43 | the common prop/vehicle-part shape |
| `hkpMoppBvTreeShape` (+ `hkpMoppCode`) | 29 | |
| `hkpListShape` | 20 | |
| `hkpBoxShape` | 6 | `arrows`, `box2`, `chair_3`, `needle_01`, `surf_1`, `surf_2` |
| `hkpConvexTranslateShape` | 6 | same 6 files as Box |
| `hkpStorageExtendedMeshShape` (+ `…MeshSubpartStorage`) | 9 | `barrier1`, `bench`, `chair_2`, `pro_spring1–4`, `spring1`, `table_1` |
| `hkpVehicleInstance` (+ full vehicle stack) | 12 | the 12 vehicles |

No `hkpSphereShape`, `hkpCapsuleShape`, `hkpCylinderShape`,
`hkpHeightFieldShape`, or non-storage `hkpExtendedMeshShape`
instances occur in `common.ga`, although the exe's string table
lists the full `HK_SHAPE_*` enum set.

### 2.1 Worked examples (all values parsed from `__data__`)

**`airring.sbf`** (P = 6468): `hkpPhysicsData` @0 (`worldCinfo`
NULL, `systems`[1]) → `hkpPhysicsSystem` @48 (name `"Default Physics
System"`, active 1, `rigidBodies`[1]) → `hkpRigidBody` @176 (name
`P_1_Air`, material friction 0.5 / restitution 0.4 / responseType 1
`SIMPLE_CONTACT`, `damageMultiplier` 1.0, `breakableBody` NULL,
`allowedPenetrationDepth` 0.1) → shape `hkpConvexVerticesShape` @784
(`radius` 0.05, `aabbHalfExtents` (3.031, 0.881, 3.031),
`aabbCenter` (~0, 0.878, ~0), `numVertices` 24, `rotatedVertices`
6 FourVectors, `planeEquations` 18).

**`buffalo.sbf`** (P = 70712): `hkpPhysicsData` @0 →
`hkpPhysicsSystem` @48 → `hkpVehicleInstance` @144 (29 objects
total) → chassis `hkpRigidBody` @1184 (name `buffalo_hull`, material
friction 0.8 / restitution 0.4) → shape `hkpMoppBvTreeShape` @1744
(`bvTreeType` 0, `code` → `hkpMoppCode` @1808, `moppData` NULL,
`moppDataSize` 0, `codeInfoCopy` (0,0,0,0), `child` @1792 →
`childShape` → `hkpListShape` @1888) → `hkpListShape`
(`childInfo`[5], `aabbHalfExtents` (0.714, 0.340, 0.876),
`aabbCenter` (~0, −0.052, −0.045), `enabledChildren` 0xFFFFFFFF) →
5 × `hkpConvexVerticesShape`: one 64-vertex hull (`aabbHalf`
(0.503, 0.243, 0.852)) + four 8-vertex boxes at the wheel positions
(x = ±0.574/±0.577, z = +0.222/−0.644). `hkpMoppCode` @1808:
`info.offset` (−0.715, −0.392, −0.921, w = 9,506,218.0 — w meaning
OPEN), `data` byte array size 32
(`2800ff2700632600d011251c0e1029a6052250013334225001323130cdcdcdcd`),
`buildType` 0. The trailing `cd cd cd cd` is MSVC uninitialized
fill — the live code is likely 28 bytes.

### 2.2 Key class layouts (from the files' own `__types__` tables)

- `hkpRigidBody` (544 = 0x220, parent `hkpEntity`, no own members):
  `collidable` (STRUCT `hkpLinkedCollidable`) @0x10, `material`
  (STRUCT `hkpMaterial`) @0x84, `damageMultiplier` (REAL) @0x94,
  `breakableBody` (POINTER) @0x98, `motion` (STRUCT
  `hkpMaxSizeMotion`) @0xe0, `localFrame` (POINTER) @0x210.
- `hkpLinkedCollidable` (92, parent `hkpCollidable`): `shape`
  (POINTER) @0x00, `shapeKey` @0x04, `motion` @0x08, `parent`
  @0x0c, `ownerOffset` (INT8) @0x10, `broadPhaseHandle` @0x14,
  `boundingVolumeData` @0x20, `allowedPenetrationDepth` (REAL)
  @0x4c, `collisionEntries` (ARRAY) @0x50.
- `hkpMaterial` (12): `responseType` (ENUM) @0, `friction` (REAL)
  @4, `restitution` (REAL) @8.
- `hkpConvexVerticesShape` (96): `radius` (inherited) @0x10,
  `aabbHalfExtents` (VECTOR4) @0x20, `aabbCenter` @0x30,
  `rotatedVertices` (ARRAY of FourVectors) @0x40, `numVertices`
  (INT32) @0x4c, `planeEquations` (ARRAY) @0x50, `connectivity`
  (POINTER) @0x5c. `rotatedVertices` are SoA FourVectors (xxxx,
  yyyy, zzzz, wwww as 4× hkVector4).
- `hkpMoppBvTreeShape` (64, parent `hkMoppBvTreeShapeBase`):
  `bvTreeType` @0x10, `code` (POINTER `hkpMoppCode`) @0x14,
  `moppData` (POINTER) @0x18, `moppDataSize` @0x1c, `codeInfoCopy`
  (VECTOR4) @0x20, `child` (STRUCT `hkpSingleShapeContainer`)
  @0x30, `childSize` @0x38.
- `hkpSingleShapeContainer` (8): `childShape` (POINTER) @0x04.
- `hkpMoppCode` (48): `info` (STRUCT `hkpMoppCodeCodeInfo`) @0x10,
  `data` (ARRAY of bytes) @0x20, `buildType` (ENUM) @0x2c.
  `hkpMoppCodeCodeInfo` (16): single member `offset` (VECTOR4) @0.
- `hkpListShape` (112): `childInfo` (ARRAY of
  `hkpListShapeChildInfo`) @0x18, `aabbHalfExtents` @0x30,
  `aabbCenter` @0x40, `enabledChildren` @0x50.
  `hkpListShapeChildInfo` (16): `shape` (POINTER) @0,
  `collisionFilterInfo` @4, `shapeSize` @8, `numChildShapes` @12.
- `hkpStorageExtendedMeshShape` (224 = 0xe0):
  `embeddedTrianglesSubpart` @0x20, `scaling` @0x60,
  `aabbHalfExtents` @0x70, `aabbCenter` @0x80,
  `numBitsForSubpartIndex` @0x90, `trianglesSubparts` @0x94,
  `shapesSubparts` @0xa0, `weldingInfo` @0xac, `weldingType` @0xb8,
  `triangleRadius` @0xbc, **`meshstorage` (ARRAY) @0xc0**,
  `shapestorage` (ARRAY) @0xcc.
  `hkpStorageExtendedMeshShapeMeshSubpartStorage` (80): `vertices`
  (ARRAY) @8, `indices16` @20, `indices32` @32, `materialIndices`
  @44, `materials` (ARRAY) @56, `materialIndices16` @68.
- `hkpBoxShape` (48): `radius` @0x10, `halfExtents` (VECTOR4) @0x20.
- `hkpConvexTranslateShape` (48): `childShape` (STRUCT) @0x14,
  `childShapeSize` @0x1c, `translation` (VECTOR4) @0x20.
- `hkpVehicleInstance` (212): `entity` @0x18, `data` @0x1c,
  `driverInput` @0x20, `steering` @0x24, `engine` @0x28,
  `transmission` @0x2c, `brake` @0x30, `suspension` @0x34,
  `aerodynamics` @0x38, `wheelCollide` @0x3c, `tyreMarks` @0x40,
  `velocityDamper` @0x44, `wheelsInfo` (ARRAY) @0x48,
  `frictionStatus` @0x54, `deviceStatus` @0x9c, `torque` @0xb4,
  `rpm` @0xb8, `mainSteeringAngle` @0xbc, `currentGear` (INT8)
  @0xcd, `clutchDelayCountdown` @0xd0.
- `hkpVehicleData` (416): `gravity` (VECTOR4) @0x10, `numWheels`
  (INT8) @0x20, `chassisOrientation` (ROTATION) @0x30,
  `torqueRollFactor` @0x60, `torquePitchFactor` @0x64,
  `torqueYawFactor` @0x68, `extraTorqueFactor` @0x6c,
  `maxVelocityForPositionalFriction` @0x70,
  `chassisUnitInertiaYaw` @0x74, `chassisUnitInertiaRoll` @0x78,
  `chassisUnitInertiaPitch` @0x7c, `frictionEqualizer` @0x80,
  `normalClippingAngle` @0x84, `maxFrictionSolverMassRatio` @0x88,
  `wheelParams` (ARRAY) @0x8c, `numWheelsPerAxle` (ARRAY) @0x98,
  `frictionDescription` (STRUCT) @0xa4,
  `chassisFrictionInertiaInvDiag` (VECTOR4) @0x180.
  `hkpVehicleFrictionDescription` (208 = 8 + 2×100):
  `wheelDistance` @0, `chassisMassInv` @4, `axleDescr` (STRUCT) @8
  — two inline axis descriptions (front/rear), each 100 bytes:
  `frictionCircleYtab[16]` (REAL) @0, `xStep` @64, `xStart` @68,
  `wheelSurfaceInertia` @72, `wheelSurfaceInertiaInv` @76,
  `wheelChassisMassRatio` @80, `wheelRadius` @84, `wheelRadiusInv`
  @88, `wheelDownForceFactor` @92, `wheelDownForceSumFactor` @96.
- `hkpWorldCinfo` (208): `gravity` (VECTOR4) @0x10,
  `broadPhaseQuerySize` @0x20, `contactRestingVelocity` @0x24,
  `broadPhaseBorderBehaviour` @0x28, `broadPhaseWorldAabb` @0x30,
  `collisionTolerance` @0x50, `collisionFilter` @0x54,
  `expectedMaxLinearVelocity` @0x5c, `solverIterations` @0x7c,
  `solverMicrosteps` @0x80, `solverTau` @0x74, `solverDamp` @0x78,
  `simulationType` @0xb5, `enableDeactivation` @0xb4,
  `frameMarkerPsiSnap` @0xc0. **Layout only** — no `hkpWorldCinfo`
  object exists in `common.ga`; all `worldCinfo` pointers there
  are NULL.

These types are also added to `CLASS-STRUCTURES.json` (23 new
entries, Phase 2) with sizes and member lists from this section.

### 2.3 MOPP adjudication (VERIFIED)

Prior TrackStudio offsets (PHYSICS.md §1.3, D G10
NOT-CHECKABLE-HERE) were tested against the files' own `__types__`
tables and live `__data__` pointer resolution (tests in
`test_packfile.py`):

| Prior claim | Verdict | Evidence |
|---|---|---|
| Rigid body `+0x10` → shape | **VERIFIED with clarification** | `hkpRigidBody.collidable` (STRUCT `hkpLinkedCollidable`) is at `+0x10`; `hkpLinkedCollidable.shape` (POINTER) is at `+0x00` of that struct. So `*(u32*)(rigidBody+0x10)` **is** the shape pointer. Live check: `airring.sbf` rigid body @176 → `collidable.shape` resolves via global fixup to 784 (`hkpConvexVerticesShape`); `buffalo.sbf` chassis @1184 → resolves to 1744 (`hkpMoppBvTreeShape`). |
| MOPP wrapper `+0x34` → storage mesh | **VERIFIED (offset); payload-dependent (target type)** | `hkpMoppBvTreeShape.child` (STRUCT `hkpSingleShapeContainer`) is at `+0x30`; `hkpSingleShapeContainer.childShape` (POINTER) is at `+0x04` of the container — i.e. at MOPP `+0x34`. Live check: buffalo MOPP @1744, container @1792, `childShape` pointer at 1796 resolves to 1888, whose class is `hkpListShape` (not a storage mesh — the MOPP wraps a list of 5 convex shapes here). In the 9 storage-mesh files the child is the storage mesh. So `+0x34` is the child-shape pointer; *which* shape it points to varies per payload. |
| Mesh `+0xc0` → subpart array | **VERIFIED** | `hkpStorageExtendedMeshShape.meshstorage` (ARRAY of `hkpStorageExtendedMeshShapeMeshSubpartStorage`) is at `+0xc0` (192); `shapestorage` (ARRAY) is at `+0xcc` (204). Size of the class is 224 (0xe0). The subpart storage (size 80) holds `vertices` @8, `indices16` @20, `indices32` @32, `materialIndices` @44, `materials` @56, `materialIndices16` @68. |

**Prior D G10 NOT-CHECKABLE-HERE is now PARTIALLY RESOLVED for
`common.ga` payloads.** Level collision is still blocked by the 555
multi-segment `scenes.ga` entries (see §6).

### 2.4 MOPP codes (`mopp-codes.csv`, 29 rows)

Vehicle MOPP codes are 32–48 bytes; prop MOPP codes are 512–8192
bytes (`pro_spring1`: 8192; `spring1`: 2048; `pro_spring3`: 3072).
All codes start with `28 00` except `pro_spring3.sbf` (`27 00`).
`offset.w` ranges 553,837–9,605,479 (OPEN meaning; hypothesis
`2^24/range` is within ~1% for buffalo but not exact — do not use).
**The MOPP bytecode itself is not decoded** (OPEN): decoding it
needs the Havok MOPP opcode spec plus the exe's MOPP query code,
neither of which was traced here.

## 3. Surface materials

### 3.1 Havok materials (from the packfiles — VERIFIED)

Every rigid body in `common.ga` carries an inline `hkpMaterial`
(`hkpRigidBody+0x84`: `responseType` @0, `friction` @4,
`restitution` @8; size 12). Distribution over the 58 bodies
(`rigid-bodies.csv`, `material-tables.csv`):

| Friction | Restitution | Bodies |
|---|---|---|
| 0.5 | 0.4 | 46 (props) |
| 0.8 | 0.4 | 12 (vehicles — the chassis bodies) |
| 0.5 | 0.3 | 4 |
| 0.5 | 0.2 | 2 |

All 58: `responseType` = 1 (`SIMPLE_CONTACT`; enum 0 INVALID,
1 SIMPLE_CONTACT, 2 REPORTING, 3 NONE — from the `__types__` enum
records), `damageMultiplier` = 1.0, `breakableBody` = NULL,
`allowedPenetrationDepth` = 0.1 (35 bodies), FLT_MAX 3.40282e38
(20 bodies — effectively disabled), 0.061265 (2), 0.062666 (1).
**No Havok breakable bodies exist in `common.ga`** — breakability
is a game/Lua concept (§3.3), not a Havok one, for these assets.
No `hkpWorldCinfo` exists in `common.ga` (all `worldCinfo`
pointers NULL), so world-level material/solver settings could not
be read from files.

Mesh subparts also carry materials: each
`hkpStorageExtendedMeshShapeMeshSubpartStorage` has a `materials`
ARRAY @56 and `materialIndices` @44 (per-triangle material indices).
The per-subpart material *values* were not decoded (the array
element type is an index, not a material struct — the material table
they index into was not located in these files; OPEN).

### 3.2 The game's surface system (exe — VERIFIED)

The game has its own surface layer on top of Havok:

- **Surface registry / lookup — `00421210`** (94 B, thiscall).
  Calls `00550e70(param_1, &local_c)` to resolve an input (a
  collision material / shape reference) to a surface id (int), then
  scans a table at (manager `+0x78`, count `+0x7c`); on match it
  optionally copies 2 floats via `00407a00` into the caller's
  buffer and returns 1, else 0. Callers include `00492ad0`,
  `004a6710`, `00497170`, `00497800`, `00497880`, `004a5450`.
  The 2 floats are most plausibly (friction, speedFactor)-ish
  per-surface values — INFERRED (the callee `00407a00` was not
  read).
- **Per-wheel surface consensus — `00492ad0`.** Iterates the wheels
  (`wheelsInfo`, 0xc0 stride, contact flag `+0x24`); for each
  contacting wheel gets the surface id via `00421210`; looks the id
  up in the array at record `+0xa8` (count at record `+0xa4`) and
  returns the index — or −1 if wheels disagree (mixed surfaces) or
  a wheel has no contact. Called from `00492b80` only.
- **Surface speed factor — `00492b80`** (181 B). If all wheels
  contact: index = `00492ad0()`; factor = 1.0, or
  `surfacesSpeedFactors[index]` (record `+0xb0`) if the index is
  valid; if boosting (`+0x366`), factor ×= `boostSpeedFactor`
  (record `+0xc`). Then recomputes `(havok+0x2c)+0x10` from
  topSpeed (record `+0x40`) × 0.27778 with ×60 × 1/(2π).
  **Observed quirk:** as decompiled, the recompute divides by
  `(topSpeed × factor × 0.27778 / factor)` — the factor cancels, so
  the surface factor has no net effect *in this recompute*; its real
  gameplay effect must come through the friction path (§3.3) or
  another write. The decompile may also be misreading the
  expression. Flagged, not assumed.
- **Surface friction — `surfacesFriction`** (record `+0xac`,
  pointer to array, indexed by the same surface index). The only
  direct reference in the decompiled code is the `+0xb0`
  (speed-factor) read in `00492b80`; the `+0xac` array is consumed
  by the FrictionMap wheel collider (§3.3) and/or a path not visible
  in the decompile text. The arrays are filled by the vehicle loader
  (writer not located — OPEN).
- **Surface ids** (from `004a6710`'s tables; the id comes from the
  collision material via `00421210`/`00550e70`; the mapping from
  *which* Havok material/shape produces *which* id is `00550e70`,
  not read — OPEN in detail):

| Bit | Surface | Jump-particle mask | Landing counter |
|---|---|---|---|
| 2, 8, 9 | asphalt | `0x304` | `landing_asphalt` |
| 3 | sand | `0x8` | `landing_sand` (also bits 6, 7 via the `0xC8` group test) |
| 6 | wet sand | `0x40` | `landing_sand` |
| 7 | water | `0x80` | `landing_sand`; no `Car_Ring` for water |
| 5 | metal | `0x20` | `landing_metal` |
| 4 | grass | `0x10` | `landing_grass` |
| 8 | wood | `0x100` | `landing_wood` — **appears unreachable as decompiled**: bit 8 is also in the asphalt mask `0x304`, and the asphalt branch is tested first in the priority chain, so a bit-8 surface counts as asphalt, never wood. INFERRED quirk; a runtime check would confirm. |

### 3.3 Wheel/ground friction — the FrictionMap collider (VERIFIED structure, INFERRED wiring)

`FrictionMapVehicleRaycastWheelCollide` (size 36, parent
`hkpVehicleRaycastWheelCollide`, present in all 12 vehicle
packfiles) is the game's custom wheel collider: `alreadyUsed`
(BOOL) @8, `wheelCollisionFilterInfo` @12, `phantom` (POINTER
`hkpAabbPhantom`) @16, `rejectRayChassisListener` (STRUCT) @20. In
`buffalo.sbf` the phantom pointer resolves to the `hkpAabbPhantom`
@7328 (its AABB is all zeros in the file — set at runtime when the
phantom is added to the world; name NULL). The class name says what
it does: the wheel raycast hits a shape, the hit's material/surface
id is looked up in a friction map (the game's `surfacesFriction`
array, §3.2), and the result feeds the per-wheel `contactFriction`
in `hkpVehicleInstanceWheelInfo` (+0x20) and the Havok friction
solver. The exact native call that hands the map to the collider was
not traced — INFERRED from the class name + the phantom pointer +
the `surfacesFriction` record field. Per-wheel Havok friction values
are in `wheel-params.csv` (buffalo: friction 2.2 front / 1.6 rear;
`viscosityFriction` 0.05; `maxFriction` 20.0; `slipAngle` 0.3491 rad).

### 3.4 Damage and breakables (Lua vs Havok — VERIFIED distinction)

**Havok side:** no breakable bodies in `common.ga` (§3.1).
`damageMultiplier` is 1.0 everywhere; it is a per-body scalar the
game can use, not a damage model.

**Lua side (`_tbl_damage.lua`, 1,084 B):** a *scoring* table keyed by
material/object index, **not** Havok physics friction: default
[-1]=1; [10, 11]=10; [12–26]=35; [27, 30–32]=10; [28]=35; [35]=150
(big car); [36, 37]=75 (Player / AI); [38]=1 (NPC). Do not treat
`_tbl_damage.lua` as physics friction, and do not treat
`_tbl_cars.lua` menu stats as physics tuning.

**Collision damage flow (native, `00496db0`, 542 B).**
`00496db0(vehicle, context, impact)` computes
`damage = (10000.0 × impact / 005430b0()) × 0.001`
(`DAT_0096fdc8` = 10000.0, `DAT_00964394` = 0.001; the 10000.0 is
replaced by a time value when `004934c0()==0` and the context byte
`+0xe8` ∉ {6,7}) and calls `00497170(vehicle, damage)` (applies
damage / fires the Lua event — not read in detail). If
player-controlled and |damage| > 0.1 (`DAT_0096e918`): rumble with
vibration = clamp(|damage| × 4.0, 0, 1) (`DAT_009642d8` = 4.0) →
controller `+0x2d4` via `00487130`. If impact > 5.0
(`DAT_009636b8`): if player-controlled → `004aaa80(vehicle)` (big
crash handler). If context `+0xe8` ∈ {6,7} → `004970b0(vehicle)`
(breakable-object handling — probably fires
`onPlayerBrokeObject`). If `004934c0()` → `00496fd0()`. Caller:
`00496a30` (§4.3). Which Lua event (`onPlayerCollidedWithObject`
vs `onPlayerBrokeObject` vs `onAiCollidedWithObject` /
`onAiBrokeObject`) fires from which branch is OPEN.

## 4. Collision detection path

### 4.1 Ownership chain: file → live `hkpRigidBody` (VERIFIED)

```
.sbf (in common.ga)
  └─ Havok packfile (__classnames__ / __types__ / __data__)
       └─ __data__ hkpPhysicsData @0 ──systems[]──▶ hkpPhysicsSystem
            └─ rigidBodies[] ──▶ hkpRigidBody (544 B)
                 ├─ collidable @+0x10 (hkpLinkedCollidable, 92 B)
                 │    └─ shape @+0x00 ──▶ hkpMoppBvTreeShape (64 B)
                 │         ├─ code @+0x14 ──▶ hkpMoppCode (48 B, data = MOPP bytecode)
                 │         └─ child @+0x30 (hkpSingleShapeContainer)
                 │              └─ childShape @+0x04 ──▶ hkpListShape (112 B)
                 │                   └─ childInfo[] ──▶ 5 × hkpConvexVerticesShape
                 ├─ material @+0x84 (hkpMaterial, 12 B, inline)
                 ├─ motion @+0xe0 (hkpMaxSizeMotion — partial decode)
                 └─ (vehicle only) hkpVehicleInstance @144 ──entity──▶ the same rigid body
                      ├─ data ──▶ hkpVehicleData (416 B)
                      ├─ wheelCollide ──▶ FrictionMapVehicleRaycastWheelCollide
                      │    └─ phantom ──▶ hkpAabbPhantom (AABB set at runtime)
                      └─ wheelsInfo[] ──▶ 4 × hkpVehicleInstanceWheelInfo (192 B each)
```

At runtime the game wraps this in its own vehicle object
(`+0x70` = Havok vehicle pointer, `+0x34` = game parameter record,
`+0x68` = controller, `+0x7c` = reorient action, `+0x78` = second
Havok shape handle detached by `0048f7f0`). The `.geom` mesh files
(RENDERING.md) are render geometry; the collision geometry comes
from the `.sbf` packfiles above, not from `.geom` — the two are
separate assets that share only the mesh name. (The `.geom`→collision
link, if any, was not traced; the packfile chain above is complete
without it.)

### 4.2 Raycasts (VERIFIED structure)

| Function | Size | Behaviour |
|---|---|---|
| `00420ce0` world raycast wrapper | 446 B | Guard `*(world+0x1c) != 0` where world = `DAT_00a78e08`. Builds a ray-cast input (init `004bd700`, struct init `0041f480`), then calls `00547120(input, &output, &collector, 0)`. On hit: copies 8 floats + computes distance = √(dx²+dy²+dz²) × `DAT_0096fd10` (= 3.40282e38 — **semantics OPEN**: a multiplier of ~FLT_MAX is not a sane distance scale, so either the decompile mislabels the field or the value is a sentinel/maximum, not a multiplier) into the output struct, and stores the hit shape/body pointer. `00547120` is INFERRED to be the Havok world ray-cast (`hkpWorld::castRay`-shaped: input, output, collector, flags 0) — not proven by reading `00547120` itself. Callers: `004921a0` and one more. |
| `004921a0` ground probe | 324 B | `004921a0(vehicle+0x6f0, out[16 floats])`. Builds a ray from `(havok+0x18)+0x120/0x124/0x128` (a position) along (globals `00a0a0a0 − 009b50d0`) scaled by 50.0 (`DAT_0096fd30`) — a **50 m** ray. Calls `00420ce0` (world, ray input, `out[0xe]`, `*(…+0x2c)` = collision filter). No hit: fills `out` with the spawn/default transform (globals `00a0a0a0`/`009b50d0`), `out[8] = FLT_MAX` (`DAT_0093b8ac`), `out[9] = 0`, byte `+0xc = 0`, `out[0xd] = 0`. Hit: computes distance along the ray (dot product × `DAT_0096fed0` = −0.25 — **semantics OPEN**, likely a normalisation against a magnitude-4 direction), sets byte `+0xc = 1`, `out[0xd] = distance`. Callers: `0048fd40` (airborne ground probe) and `004a6710` (ring spawn probe). |
| `0048fd40` | 551 B | Uses the probe (§4.2, PHYSICS.md P2.8) for the airborne state machine. |
| `004a6710` | 1,616 B | Uses the probe for the smoke-ring spawn (PHYSICS.md P2.8). |

Wheel raycasts are done by the Havok vehicle itself
(`FrictionMapVehicleRaycastWheelCollide`, §3.3) through
`hkpVehicleInstanceWheelInfo.rayEndPointWs` / `hardPointWs` — the
game does not re-implement wheel raycasting in `00420ce0`; that
wrapper is for the ground probes above.

### 4.3 Contact / collision callbacks (VERIFIED structure, INFERRED wiring)

| Function | Size | Behaviour |
|---|---|---|
| `00496a30` collision callback | 180 B | `00496a30(vehicle−0x1c, contact_struct)`. Guard `*(DAT_00a78e1c+0x44) != 0`. Calls `00496920()`, `00497ce0()` (context), `00497ac0(context)` (bool), `004974c0(vehicle−0x1c, contact[6], local_30)` (builds a collision description in `local_30` from `contact[6]`), `004a5450(vehicle−0x1c, contact[7])` (surface/material handling — also calls `00421210`), `00496c60(local_30)` (landing/impulse check). If `00497ac0` true: walks a linked list at `*contact+0xc` and calls `00496db0(context, local_30, contact[7])` (damage, §3.4). **No callers in the static callgraph** — it is presumably registered as a Havok contact-listener / event callback via function pointer (INFERRED from the shape: it takes a contact struct and dispatches to damage + landing). |
| `00496c60` | 324 B | Vertical-impulse landing gate (PHYSICS.md P2.8). |
| `00496db0` | 542 B | Damage, rumble, big-crash, breakable handling (§3.4). |
| `004a5450` | — | Surface/material handling on collision; calls `00421210`. Not read in full (OPEN in detail). |
| `004974c0`, `00497ce0`, `00497ac0`, `00496920`, `00497170`, `004970b0`, `004aaa80` | — | Collision-context builders / damage appliers / break handlers. Not read in full (OPEN in detail). |

### 4.4 Volumes / triggers (partial)

- The vehicle packfiles contain an `hkpAabbPhantom` (§3.3) used by
  the wheel collider — a Havok phantom (overlap volume), not a Lua
  trigger volume.
- Lua volumes (`vmrk`): `base_loader.lua` uses
  `vmrk.IMPORT_VOLUME:GetVolumeByName('vol_limit')`,
  `vmrk.isMatrOriginInVolume`, and the named volumes `vol_noresp`,
  `vol_respforward`, `vol_resp` for wrong-way/out-of-track respawn,
  plus `onPlayerEnterVolume` / `onAiEnterVolume` /
  `onPlayerLeaveVolume` / `onAiLeaveVolume` events (in the
  `EventsHandler.construct` list). **The native side of `vmrk`
  volumes (how a Havok phantom maps to a Lua volume name, and what
  fires `onPlayerEnterVolume`) was not traced — OPEN.** The RTTI
  types `nav::CollisionSet::{Plane, Part}` and `game::LevelMesh`
  (fixup `00423880`, per Phase 1) are leads for the level-mesh
  collision side, also not traced here.
- The 50 m ground probe (`004921a0`) is the game's "is there ground
  below me" query used by the airborne machine and the ring spawn;
  it is not a volume trigger.

## 5. Per-vehicle collision stack summary

All 12 vehicles share the same structure; values differ per vehicle
(full tables: `vehicle-data.csv`, `wheel-params.csv`,
`vehicles.csv`).

- **Chassis:** `hkpRigidBody` (e.g. buffalo `buffalo_hull`,
  material friction 0.8 / restitution 0.4) → shape
  `hkpMoppBvTreeShape` → `hkpListShape` (5 children) → 5 ×
  `hkpConvexVerticesShape` (one 64-vertex hull + four 8-vertex boxes
  at the wheel positions). MOPP codes 32–48 bytes.
- **`hkpVehicleData`** (416 B): gravity (0, −9.8, 0), `numWheels`
  4, torque factors 0.625/0.5/1.5 (buggy yaw 1.1),
  `extraTorqueFactor` −3000.0 (buggy −1000.0),
  `maxVelocityForPositionalFriction` 8.0, chassis unit inertias
  1.0, `frictionEqualizer` 0.5, `normalClippingAngle` 0.1,
  `maxFrictionSolverMassRatio` 30.0, `wheelParams`[4],
  `numWheelsPerAxle` [2, 2], friction description
  (`wheelDistance` 1.1802, `chassisMassInv` 0.001333 → chassis mass
  750 kg, two axle descriptions with `frictionCircleYtab[16]`),
  `chassisFrictionInertiaInvDiag` (0.000667, 0.002, 0.000833,
  0.001333).
- **Wheels** (`hkpVehicleInstanceWheelInfo`, 192 B each):
  `contactPoint`, `contactFriction`, `contactBody`,
  `contactShapeKey`, `hardPointWs`, `rayEndPointWs`,
  `currentSuspensionLength`, `suspensionDirectionWs`, spin/steering
  axes and orientations, `spinVelocity`, `spinAngle`,
  `skidEnergyDensity`, `sideForce`, `forwardSlipVelocity`,
  `sideSlipVelocity`.
- **Friction circle** (buffalo axle 0): ytab =
  [0.0606, 0.0901, 0.133, 0.1939, 0.2781, 0.3893, 0.5264, 0.6787,
  0.8227, 0.9294, 0.9834, 0.9984, 1.0, 1.0, 1.0, 1.0],
  `xStep` 1.509, `xStart` 0.002086, `wheelSurfaceInertia` 16.0,
  `wheelChassisMassRatio` 0.033371, `wheelRadius` 0.28219,
  `wheelDownForceFactor` 0.5, `wheelDownForceSumFactor` 0.272961.
  (Axle 1 ytab differs slightly; see `vehicle-data.csv`.)

**Separation that matters:** the Havok vehicle data above is the
*Havok-side* tuning loaded from the `.sbf`. The game's own
51-property record (PHYSICS.md P2.6/P2.8 — boost/jump/air/ghost) is
a *different* layer: the game parses its properties and writes the
boost-relevant values into the Havok objects at runtime
(`0048d160`/`0048d230`, `004952d0`). Do not merge the two layers in
an implementation.

## 6. Open items

1. MOPP bytecode decode; `hkpMoppCodeCodeInfo.offset.w` meaning.
2. Level packfiles: `scenes.ga` entries are multi-segment; Havok
   data past the first segment (including any `hkpWorldCinfo` and
   the track collision) is unreachable with the current readers.
   The 555 multi-segment entries are a known Phase 1 limit, not
   solved here.
3. `hkpMaxSizeMotion` member decode is partial (union layout).
4. The 40 bytes before the version string (§1) and the
   section-header `f1 = 0xFF000000` field are uninterpreted; the `5`
   in `__types__` virtual triples is uninterpreted.
5. Material→surface-id mapping (`00550e70`) and the 2 floats from
   `00407a00`.
6. Writer of the `surfacesFriction` / `surfacesSpeedFactors` arrays
   (record `+0xac`/`+0xb0`) and of the surface-id list
   (`+0xa4`/`+0xa8`).
7. Per-subpart material values in storage-mesh files (indices exist;
   the table they index into was not located).
8. Which native branch fires which collision/break Lua event.
9. The `00492b80` factor-cancellation observation (needs a careful
   re-read of the original expression).
10. `00547120` identity (INFERRED `hkpWorld::castRay`, not proven).
11. `00420ce0` distance-scale semantics (`DAT_0096fd10` ≈ FLT_MAX)
    and `004921a0`'s −0.25 scale (`DAT_0096fed0`).
12. `00496a30` registration (which Havok listener/event it is
    attached to) and the `004974c0`/`00497ce0`/`00497ac0` context
    builders.
13. `vmrk` volume native wiring and `onPlayerEnterVolume` firer.
14. Level-mesh collision (`nav::CollisionSet`, `game::LevelMesh`).
15. Vtable/listener wiring is INFERRED, not traced: `00496a30` has
    no static callers (presumed Havok contact-listener registration
    via function pointer); the `00493260`/`004932c0` mirror-array
    consumer and the `004952d0` Havok re-sync path are traced only
    to their call sites, not to their readers.
