# Smash Cars (PC) — Rendering

Workstream G. Synthesis from A (Ghidra 11.4.2), B (asset formats), C
(RTTI/Lua), D (prior verification) and E (REA). No execution, no new
decompilation. **Read the confidence tags: most of this document is
strings-only evidence, and it says so.** Do not fill gaps from generic
D3D9 knowledge.

## 0. Headline — what is decompiled vs strings-only

| Claim | Basis | Confidence |
|---|---|---|
| D3D9 init `0066d870`: `Direct3DCreate9(0x20)`, stores `IDirect3D9*` | Decompiled (batch-2) | VERIFIED (A §1/§6) |
| Texture creation `00702820`: `D3DXCreateTexture(device, w, h, mips, usage 0, format…)` | Decompiled (batch-2) | VERIFIED (A §5b) |
| Frame render `00424340` is called from the frame update `00426590` | Decompiled caller | VERIFIED as a call edge (A §1); body **not read** |
| `game::LevelMesh` fixup `00423880`, `LevelMeshLayer` fixup `004237d0`, texture path helper `00429000` | Decompiled | VERIFIED (A §2) |
| Post-processing / shadows / water / camera / particles feature list | Strings in the unpacked exe | **STRINGS-ONLY — INFERRED subsystem shape, not decompiled behaviour** |
| Shaders are precompiled (HLSL compiler stamps, no `D3DXCompileShader`) | Imports + strings | VERIFIED as a *packaging* fact (A); shader *behaviour* is OPEN |
| Any pixel decoding, mip-chain validation, material binding, vertex layout | — | **OPEN / NOT VERIFIED HERE** |

## 1. D3D9 pipeline — decompiled parts

### 1.1 Initialisation — `0066d870` (VERIFIED, A §1/§6)

`__fastcall`: zeroes fields, stores `GetCurrentThreadId()` at `+0x12`,
`*this = Direct3DCreate9(0x20)` (SDK version 32). Sole caller of the
`Direct3DCreate9` thunk `0x0071c05a`.

Imports (A): `d3d9.dll` — only `Direct3DCreate9`,
`D3DPERF_BeginEvent`, `D3DPERF_EndEvent`. `d3dx9_43.dll` — only
`D3DXCreateTexture`, `D3DXCreateCubeTexture`,
`D3DXLoadSurfaceFromMemory`. **No `D3DXCompileShader` /
`D3DXCreateEffect` imports** — shaders are not compiled at runtime
from source. No `d3d9` device methods appear as imports (expected:
all rendering goes through the COM vtable obtained from
`Direct3DCreate9`).

Device-lost/restored handling exists as an event surface, not as
decompiled code: Lua/native events `onDeviceLost` → handler
`00484400` and `onDeviceRestored` → `00484590`, registered in the
game-event handler table at `004702c0` (A §3, VERIFIED as a
registration; handler bodies not read). Event strings
`_luawrap_onDeviceLostMessenger` / `_luawrap_onDeviceRestoredMessenger`
are present (A).

### 1.2 Frame render — `00424340` (call edge VERIFIED, body OPEN)

Called from the per-frame update `00426590` after the physics step
`004ac980` and the Lua update `00676f00` (A §1). Its body was not
read in workstream A, and no other workstream decompiled it. **Do not
describe its draw order, render-target switches or draw-call
structure — none of that is established.**

Tail callees of `00426590` that may be render-adjacent
(`004121d0, 00420370, 0041b140, 00408530, 00412190, 00412250,
004901b0, 00427ba0, 00428330, 004858d0, 006688e0, 00467240,
00427ef0, 004374a0, 004244b0, 0066be00`) are likewise unread (A §9).

### 1.3 Texture creation — `00702820` (VERIFIED, A §5b)

`D3DXCreateTexture(*DAT_00a78e68` [IDirect3DDevice9*]`, width u16@+4,
height u16@+6, mipLevels byte@+0x11, usage 0, format…)`; 771 bytes,
two branches on a flag at `+0x10`. Sole caller of the
`D3DXCreateTexture` thunk `0x00771c32`.

### 1.4 LevelMesh fixups (VERIFIED, A §2)

- `00423880` `game::LevelMesh` fixup: calls `00640ac0("game::LevelMesh")`
  → `00642200` (type-id registry); relocates relative pointers at
  object `+0x20/+0x24/+0x98/+0x9c/+0xa0` with the
  `((u & 0xc0000000)*2 | u) + base` fixup pattern. Called by
  `004237d0` (LevelMeshLayer fixup) 7× first.
- `004237d0` `game::LevelMeshLayer` fixup: same registry pattern for
  `"game::LevelMeshLayer"`; lazy-init guard on `DAT_00b45e70`.
- Prior doc (FINDINGS.md) cited `00423880` referencing
  `game::LevelMesh` at `004239bb` with pointer arithmetic; D D01/D02
  VERIFIED the reference and the field rewrite at candidate offset
  `0x20` — but **no member layout is established** (the RTTI table
  lists `game::LevelMesh` as 164 bytes, `game::LevelMeshLayer` as 8,
  `game::LevelMeshWrapper` as 4; C §4 notes three levels of
  indirection with exact roles unknown).
- `00429000` texture path helper (VERIFIED): builds a `"Textures/"`
  prefix. D D06 VERIFIED.

### 1.5 Render-geometry types (RTTI sizes only, C §2/§6)

Two parallel types — a platform-independent type plus a Win32/D3D9
specialisation, distinct types (different rttiDefs, different sizes),
not duplicates:

| Type | Size |
|---|---|
| `gfx::RenderStaticGeometry` | 36 B |
| `gfx::win32::RenderStaticGeometry` | 52 B |
| `gfx::RenderMorphedGeometry` | 52 B |
| `gfx::win32::RenderMorphedGeometry` | 172 B |
| `gfx::RenderEntity` | 4 B (likely a handle/alias, not a full node — C §4, unverified) |
| `gfx::RenderItem` | 24 B |
| `gfx::SceneNode` | 160 B |
| `gfx::geo::GeometryBuffer` | 40 B |
| `gfx::HWShader` | 336 B |
| `game::RenderNode` | 80 B |
| `game::VehicleMesh` | 48 B |
| `game::LevelMesh` | 164 B |

`gfx::HWShader` has `ArrayCompile<HWShaderPassData,8>` = 320 B =
40×8, cross-validating `HWShaderPassData` at 40 B (C §4). No member
offsets, no vtable layouts — do not draw a struct layout from these
sizes.

## 2. Geometry — via workstream B

### 2.1 GEOM / PMCD (B §6)

- A `.geom` entry decompresses to an SBF whose sub-container is `PMCD`.
  Example `geometry\airring.geom` (20,120 bytes decompressed): SBF
  header A=219, f2=20, f3=36, f4=92, f5=184, f6=192; `PMCD` at offset
  84, followed by `04 00 00 00 30 00 00 02 48 00 00 02` (u32 4, then
  `0x02000030` and `0x02000048`; the `0x02xxxxxx` shape is consistent
  across samples, meaning UNKNOWN).
- Name strings after PMCD, NUL-terminated and padded:
  `geometry\airring.geom_data`, `geometry\airring.geom`,
  `geometry\airring.geom_data` (again).
- `PMCD` appears in most Geometry / Textures / dswf SBFs (Geometry
  86 of 88 entries, Textures 985, dswf 44), typically at offset
  71–84, followed by u32 4 and two u32 fields. It marks a
  sub-container; its full layout is INFERRED.
- **OPEN — not determined:** the vertex / index / material layout
  after the PMCD name table. `readers/geom_reader.py` reports the
  PMCD offset and fields, the name table, the u32 table that follows
  it, and candidate float/int statistics for the binary region, but
  it does **not** claim a vertex stride, an index count, or material
  bindings. Resolving this needs the GEOM loader (a Ghidra follow-up)
  or a cross-check against a mesh whose dimensions are known from the
  vehicle data.
- Geometry entries: 88 (cars/props/track meshes, e.g. `airring`,
  `amphora`, `arbuz`, `buffalo`, `buggy`, `cheetach`, `corsair`,
  `formula`, `hotshot`, `m01.geom` …). 53 fully decompressed, 35
  multi-segment (B §6).
- Prior PS3 `.geomdata` pairing (`<8 hex digits>_<scene>.sbf.geomdata`)
  and compact LE envelope: **UNVERIFIED** — no PS3 geometry here
  (D G18 NOT-CHECKABLE-HERE).

### 2.2 Scene geometry references

- `m01.sbf`'s f6 table holds 128 resource-name strings (B §5.2),
  including texture and geometry references. The scene SBF is
  multi-segment, so only its first 262,144 bytes are readable (B §4).
- `game::static_shadows::ShadowGrid` and
  `StaticShadowsExporter/Importer` strings exist (A) — static-shadow
  data is exported/imported as a resource; its format is OPEN.

## 3. Textures — via workstream B

### 3.1 `vtbl` footer (VERIFIED on 508 fully-decompressed textures, B §7)

| Offset (from `vtbl`) | Size | Field |
|---|---|---|
| 0 | 4 | `"vtbl"` |
| +4 | 2 | width (u16 LE) |
| +6 | 2 | height (u16 LE) |
| +8 | 4 | `20` (INFERRED — equals the byte count of the fixed footer fields that follow; possibly a footer length) |
| +12 | 4 | format: ASCII `"DXT1"` / `"DXT3"` / `"DXT5"`, or a u32 (e.g. `0x15` = 21) for uncompressed |
| +16 | 4 | `y` — UNKNOWN (values 256, 768, 1,280, 1,536, 1,792; `y/256` tracks full-mip-count−2 for most DXT textures but with exceptions; do not rely on it) |
| +20 | 4 | `0` (constant) |
| +24 | — | name string, NUL-terminated |

Sampled footers (B §7.1): `CSwakeboard19a.tex` 256×512 DXT3;
`C_1_Buffalo_Kit_1_dif.tex` 256×256 DXT1; `C_1_Overkill_Springs_1_bump.tex`
64×64 format code 21; `C_1_Stop.tex` 64×64 DXT3. Texture entries: 985
(`.tex` only); 508 fully decompressed, 477 multi-segment. Name
prefixes: `C_` (cars), `I_` (UI), `L_` (levels), `P_` (props), plus
font textures (`TimesNewRoman_r_30`, `arialb14`, `erasb17`, …).

### 3.2 Pixel data — INFERRED / OPEN (B §7.2)

- For `CSwakeboard19a.tex` (256×512 DXT3): the pixel region is
  131,136 bytes = 8,196 DXT3 blocks. The top mip alone is 8,192
  blocks (131,072 bytes); the remaining 4 blocks (64 bytes) are
  **not** a standard mip chain (the next mip would be 128×256 =
  2,048 blocks). Either the intermediate mips are omitted, the
  trailing blocks are a second small image, or the pixel region
  starts a few bytes later than f6. **OPEN.**
- For `C_1_Overkill_Springs_1_bump.tex` (64×64, format code 21): the
  decompressed length 22,208 matches an **uncompressed RGBA mip chain**
  (16,384 + 4,096 + 1,024 + 256 + 64 + 16 + 4 = 21,844) plus 364 bytes
  of header/footer — consistent with format 21 being uncompressed
  RGBA. **INFERRED, not proven** (pixel bytes were not decoded to an
  image).
- Raw scans find `DXT1` 458× and `DXT5` 28× in `Textures.ga`;
  `DXT3` was not found by raw scan (it appears only in decompressed
  `vtbl` footers). DXT3 textures are real (see the table in B §7.1).
- **No texture was decoded to pixels in workstream B.** That is OPEN
  for the rendering workstream.
- Prior Phase-4 claim (`decode_pc_texture()`: PC BGRA, DXT1/3/5,
  full mip-chain validation, TGA preview): **NOT-CHECKABLE-HERE**
  (D H02/H03 — workbench source not supplied). Do not cite it as
  verified; the footer facts above are the verified subset.
- M01 atlas: `m01_texture_atlas.tex` exists (Textures.ga index 909),
  referenced by `m01.sbf`; 12 atlas entries (`m01`–`m12`, all span
  395,792, first segment 86,321), all multi-segment, so their `vtbl`
  footers are past the first segment. Prior claim "M01 atlas
  512×1024, mip count 8": **UNVERIFIED here (not refuted)** (B §7.2;
  D G07b UNVERIFIED).

## 4. Shaders — precompiled, behaviour OPEN

**VERIFIED as packaging (A, PE-ANALYSIS.md):**

- 15+ occurrences of `Microsoft (R) HLSL Shader Compiler 9.29.952.3111`
  (embedded compiled-shader blobs).
- A Cg source path:
  `D:/SC2/Work/Prog/System/SystemLib/part/render/renderers/ScreenAlignedParticleShader.cg`.
- `d:/sc2/shaderspec.xml`; `gfx::HWShader`, `gfx::Shader`,
  `gfx::HWShaderImpl`, `HwShaderDependancy`, `HwShaderDebugInfo`
  strings.
- No `D3DXCompileShader` / `D3DXCreateEffect` imports (A §"Imports").

**Consequence:** shaders ship precompiled; TrackEngine must
reimplement the effects, not reuse the blobs (see
RUST-IMPLEMENTATION-PLAN.md). **No shader's behaviour, entry points,
constant layout or pass structure was recovered.** The `gfx::HWShader`
size (336 B) and `HWShaderPassData` (40 B) are RTTI sizes only.

## 5. Post-processing, shadows, water, camera, particles — STRINGS-ONLY

Everything in this section is a string (or RTTI name) in the unpacked
exe. It establishes that the *feature exists by name*; it does **not**
establish how it is implemented, in what order it runs, or what it
looks like. (A, PE-ANALYSIS.md "Rendering evidence from strings".)

### 5.1 Post-processing

Strings: `StencilShadowDirectional`, `StencilShadowPoint`,
`StencilShadowFullScreenQuad`, `ShadowDebugRender`, `3shadowMap`,
`TEX_REFLECTION`, `TEX_REFRACTION`, `Radial_Blur`, `Blur_1`…`Blur_6`,
`RadialBlurFast_Compose`, `RadialBlurFast_Blur`, `Bloom`, `fullBlur`,
`blurAfterBloom`, `compose radial blur`, `reflection blur`,
`reflections`, `refractions`, `shadows`, `RenderTarget`,
`setForceScreenBlur`, `game::static_shadows::ShadowGrid`,
`StaticShadowsExporter/Importer`.

Lua-visible: `game.setForceScreenBlur(bool)` (pause/menu transitions),
`game.setRenderScale(f)` (`screen_size * 0.3 + 0.7`) (C §3.1).

Quality settings (from `config.crs` CSRC records, B §11.1):
`PostprocessQuality`, `ShadowsQuality`, `WaterQuality`,
`ParticlesQuality`, `VsyncQuality`, `TexturesQuality`, `Aspect`,
`AnisotropyQuality`, `AntialiasingQuality`.

### 5.2 Water

Strings: `play_splash_in_water`, `Water_Splash`, `waterRing`,
`game::WaterData` (304 B, C §6), `WaterQuality` setting.
`game::WaterData::Texture` is a nested type (C §3). **No water
rendering code was decompiled.** How reflection/refraction render
targets (`TEX_REFLECTION`/`TEX_REFRACTION`) relate to water is
INFERRED from names only.

### 5.3 Camera

Strings: `game_camera`, `anim_camera`, `camera_%u`, `camera_trans`,
`camera_0`, `Animated camera not found in mission`, `Cannot find camera
animated node`, `playAnimCamera`, `stopCameraFollowing`,
`game::VehicleDefaultCameraData` (456 B) with
`SpeedDependentParams` (40 B) and `ShakingParams` (44 B) —
cross-validated by `ArrayCompile<SpeedDependentParams,3>` = 120 and
`ArrayCompile<ShakingParams,5>` = 220 (C §4),
`winnerCameraLookAt/Dist/PitchAngle/Fov/AngularSpeed/StartFocalDist/
LerpTime`, `startCameraLookAt/Dist`, `Camera - rotate: %8.3f …
horizontal fov: %6.3f`.

Lua-visible: `game.playAnimCamera(t)` (`(mission.camera or 30)/30`)
(C §3.1). **No camera update code was decompiled.**

### 5.4 Particles

Strings: `part::ParticleSystem`, `part::AnimDirectionalParticleFrame`,
`ScreenAlignedParticle`, `Spark`, `SparkVelocity`,
`MaxSparksOnCollision`, `game::sparks::SparksSettings`,
`SparksManagerExporter/Importer`, `skid_energy_density`,
`Car_Dust_Water_*`, `Car_Dust_WetSand_*` (per-wheel RB/LB/RF/LF dust
effects), `WHITESMOKE`. **No particle-system code was decompiled.**

## 6. UI / Flash (render-adjacent)

- `dswf.ga`: 44 `.dswf` + 44 `.swf` entries (B §1/§2.4). `.swf`
  entries are the Flash sources paired with compiled `.dswf` UI
  files; their content was not decompressed in detail (ordinary SWF
  data once decompressed — INFERRED, not verified).
- RTTI: `swf::` 16 types, `widget::` 15 types, `widget::gui::WidgetProto`
  248 B, `font3::` 3 types, `fv::FlashViewerData` 4 B (C §2/§6).
- Lua-visible widgets: `widget.gui.WidgetFactory:instance()`,
  `widget.gui.Widget.getAsFlashMovieWidget / getAsFlashTextControllerWidget /
  getAsFlashMovieControllerWidget / getAsTextWidget`,
  `widget.gui.GameWidgetsFactory.getAsRotateView3DWidget /
  getAsNitroAdditionalWidget`, `widget.gui.NavigationWidget:setEnabled`,
  `widget.gui.registerNavigationEventHandler`, `widget.gui.setTextWithParams`,
  `widget.gui.wst*` constants (C §3.5).
- `game.Pictogram:instance():setFileNames(…)` / `:setLayerColor(…)` /
  `:colorize()` — garage car preview pictogram; string
  `colorPictogram: can't create pictogram render target` (A/C §3.1).
- GDI32 (20 imports: device contexts, fonts/bitmaps) is present —
  menus/SWF text rendering is the plausible consumer, but that is
  INFERRED, not traced.

## 7. What is still unresolved (rendering)

1. `00424340` frame-render body — draw order, render targets, passes.
2. `00426590` tail callees — which are render passes.
3. GEOM vertex/index/material layout (B §6 OPEN).
4. Texture pixel decoding, `vtbl` `y` field, mip-chain completeness,
   M01 atlas dimensions (B §7.2 OPEN).
5. Shader behaviour: passes, constants, entry points (blobs present,
   behaviour unrecovered).
6. Shadow implementation: stencil shadows vs shadow maps (`3shadowMap`
   vs `StencilShadow*` strings) — which path is live, and how
   `ShadowGrid` static shadows are consumed.
7. Water: reflection/refraction target use, splash/ring effects.
8. Camera: chase-camera update law (only tuning data sizes known).
9. Particles: emission/update rules (only settings names known).
10. Multi-segment `.ga` continuation — blocks full scene/texture
    payloads (B §4).
11. `0x0055c240` (decompiler timeout) and the 5 largest functions —
    purpose unresolved; any of them could be render-adjacent.
