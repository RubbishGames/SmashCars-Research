# Smash Cars (PC) — PE Static Analysis

Workstream A of the TrackEngine research job. Static analysis only — neither
executable was run, no Wine, nothing uploaded.

## Files analysed

| File | Size | SHA-256 |
|---|---|---|
| `SmashCars.exe` (packed / shipped) | 7,009,280 | `440abb31682b464d6895d34d25e2be1f306aa1c807e67cc7849505a61ff14234` |
| `SmashCars.exe.unpacked.exe` | 6,632,448 | `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a` |
| `fmodex.dll` | 345,088 | `91a2ac9c77ef913f39713274a649933b33ef038c0b9df31d0243eb0422112989` |
| `steam_api.dll` | 118,368 | `0905dab606589c0e9eaf569e978b6533ca2dde01d8c15468591aea8f489b828c` |
| `SCGamepadConfig.exe` | 44,544 | `bdaa20ee4d89fa3728a5283526840d440f63fb09b89a10fa62d72d5adb80590e` |
| `SCGamepadConfigLauncher.exe` | 3,584 | `13fd23b180d0d8e46e8edf45611de9eeb73dc687563e67704cbe62985d412eae` |

Hashes verified with `sha256sum` before analysis. The unpacked SHA-256 matches
the value in the prior-findings docs (`research/prior-findings/FINDINGS.md`).

Toolchain for this report: Ghidra 11.4.2 (`~/workspace/reverse/chess_7601/ghidra/ghidra_11.4.2_PUBLIC/`),
Temurin OpenJDK 21.0.13.1 (JDK downloaded 2026-12-04 because `java` was not in
PATH after the VM reboot; the prior workbench used Ghidra 12.2 / JDK 27 — NOT
our toolchain), `pefile` (pip), `objdump`, `strings`. Ghidra projects and
exports: `research/ghidra_out/packed/` and `research/ghidra_out/unpacked/`.

## PE headers — both exes

Both are PE32 (x86-32), GUI subsystem (2), image base `0x00400000`,
linker version 9.0 (Visual Studio 2008), timestamp `0x4f3e5302`
(2012-03-08 07:21:46 UTC — the same timestamp in both files), characteristics
`0x0102` (executable, 32-bit), no checksum (`0x00000000`), DLL characteristics
`0x8100` (dynamic base / NX? — `0x8100` = TERMINAL_SERVER_AWARE `0x8000` +
DYNAMIC_BASE `0x0040` + NX_COMPAT `0x0100`).

| Field | Packed (`SmashCars.exe`) | Unpacked |
|---|---|---|
| Entry point (RVA) | `0x7a62ee` (VA `0x00ba62ee`, inside `.bind`) | `0x41b789` (VA `0x0081b789`, inside `.text`) |
| SizeOfImage | `0x802000` | `0x7a6000` |
| SizeOfCode | `0x518c00` | `0x518c00` |
| SizeOfInitializedData | `0x13a400` | `0x13a400` |
| SizeOfHeaders | `0x400` | `0x400` |
| Debug directory | RVA `0x51c360`, 28 bytes, CodeView RSDS | identical |
| PDB path (both) | `D:\SC2\Work\Image\win32\game_master_win32.pdb` | identical |
| PDB GUID (both) | `e47438f5-fce0-42af-8fbf-58911d801a09` (age 1) | identical |
| Load config | SecurityCookie `0x009edc90`, SEHandlerTable `0x00992b60`, 17 handlers | identical |
| TLS directory | RVA `0x56ff78`, 24 bytes; callback array at VA `0x0091c33c` is **empty** (first entry 0) — no TLS callbacks fire | identical |
| Overlay bytes | 0 | 0 |
| Version info resource | **absent** (no `RT_VERSION`) | absent |
| Manifest resource | **PRESENT** — `RT_MANIFEST` (ID 24), name 1, lang `0x0409`, 346 bytes, `asInvoker` (`<requestedExecutionLevel level="asInvoker" uiAccess="false"/>`) — see correction note below | identical |
| Resources | `RT_ICON` (ID 3): **6 icons** (IDs 1–6, lang `0x0419`; sizes 1,128 / 2,440 / 4,264 / 9,640 / 16,936 / 67,624 bytes); `RT_GROUP_ICON` (ID 14, name 101, lang `0x0419`, 90 bytes); `RT_MANIFEST` (ID 24, 346 bytes, asInvoker) | identical |

> **CORRECTION (2026-12-04, cross-workstream check):** an earlier version of
> this table said "no manifest" and "only one RT_ICON". That was wrong — the
> original resource enumeration only inspected the first resource entry.
> Re-checked with `pefile` (both exes, 2026-12-04): both carry the 346-byte
> asInvoker manifest above and six icons plus the group icon. The manifest
> is identical in both exes, which strengthens the packed-vs-unpacked
> verdict (same link, post-link wrapping). No version-info resource exists
> in either exe — that part of the earlier claim stands.

The identical timestamp, PDB path/GUID, load-config values, TLS directory and
resource tree in both files prove they were built from the same link; the
difference is entirely post-link wrapping (see verdict below).

## Sections

### Packed `SmashCars.exe` — 7 sections

| Section | RVA | Virtual size | Raw size | Entropy | Characteristics |
|---|---|---|---|---|---|
| `.text` | `0x1000` | `0x518b83` | `0x518c00` | **8.000** | `0x60000020` (code, exec, read) |
| `.rdata` | `0x51a000` | `0x7c6f6` | `0x7c800` | 5.631 | `0x40000040` (init data, read) |
| `.data` | `0x597000` | `0x1b4adc` | `0x65e00` | 4.074 | `0xc0000040` (init data, read/write) |
| `.tls` | `0x74c000` | `0x21` | `0x200` | -0.000 (all zero) | `0xc0000040` |
| `.rsrc` | `0x74d000` | `0x19220` | `0x19400` | 3.782 | `0x40000040` |
| `.reloc` | `0x767000` | `0x3e648` | `0x3e800` | 6.604 | `0x42000040` (discardable) |
| `.bind` | `0x7a6000` | `0x5c000` | `0x5c000` | **7.995** | `0x60000040` (init data, read/write) |

### Unpacked `SmashCars.exe.unpacked.exe` — 6 sections

Identical to the packed file except: **no `.bind` section**, and `.text`
entropy **6.529** (vs 8.000 packed). All other sections are byte-identical
(SHA-256 per section verified — see comparison table).

## Packed-vs-unpacked comparison (VERIFIED)

Section-by-section SHA-256 comparison (raw section bytes):

| Section | Packed SHA-256 (first 16 hex) | Unpacked SHA-256 | Identical? |
|---|---|---|---|
| `.text` | `ea213b8d41bdbaad` | `7016e9153f6a15e4` | **No — packed copy is encrypted/obfuscated** |
| `.rdata` | `b8d09f1ced8a3a82` | `b8d09f1ced8a3a82` | Yes |
| `.data` | `b2e69b036f49a84e` | `b2e69b036f49a84e` | Yes |
| `.tls` | `076a27c79e5ace2a` | `076a27c79e5ace2a` | Yes |
| `.rsrc` | `eaaf9b1b25faa294` | `eaaf9b1b25faa294` | Yes |
| `.reloc` | `f258cf67cfcef2ca` | `f258cf67cfcef2ca` | Yes |
| `.bind` | `fabee4d968931592` (376,832 bytes) | — (absent) | Only in packed |

Further evidence:

- **Import tables are byte-identical**: same 17 DLLs, same 400 imports, same
  import directory RVA (`0x593ddc`, size `0x168`), same IAT addresses. A
  conventional packer (UPX etc.) rebuilds the import table; this one did not.
- **No packer signatures**: no `UPX0`/`UPX1`/`UPX!`, no `Themida`, no
  `VMProtect`, no `SteamStub` literal in either file. (Absence of the literal
  is not disproof — see verdict.)
- **Packed `.text` is encrypted, not compressed**: entropy 8.000 (max), XOR of
  packed vs unpacked `.text` has entropy 7.997, and no single-byte XOR key
  recovers printable text (best key: 1,618/4,096 bytes printable ≈ random).
  Unpacked `.text` starts `c7 01 f4 78 93 00 c3 cc…` (plausible code);
  packed `.text` starts `d7 e5 28 5c 18 ef 07 da…` (random-looking).
- **Packed entry stub** (VA `0x00ba62ee`, in `.bind`) disassembles as real
  code: saves all registers, `sub esp,0x1000`, copies `0xC2` dwords
  (0x308 bytes) from VA `0x00ba7aec` onto the stack with `rep movsd`, then
  works with a constant `0x8b1e2815`. The start of `.bind` contains tiny
  thunks (`55 8b ec 5d c3`) and a `MZ` (`0x5A4D`) PE-signature check — a
  stub that validates/decrypts the image in memory.
- **`.bind` contents are high-entropy** (7.995): 692 short `strings` hits,
  almost all random-looking garbage; no readable stub strings.
- **Unpacked entry** (VA `0x0081b789`) is a 2-instruction thunk:
  `call 0x008321e0; jmp 0x0081b60b`. The `jmp` target is plausibly the real
  CRT startup; the `call` target (`0x008321e0`, in `.text`) is UNRESOLVED —
  it may be unpacker residue or an init routine. Flagged for Ghidra follow-up.
- The packed file is 376,832 bytes larger — exactly the size of `.bind`
  (7,009,280 − 6,632,448 = 376,832).

### Verdict

**The shipped `SmashCars.exe` is the same linked image as the unpacked exe,
wrapped by a DRM stub: `.text` encrypted in place, entry point moved into a
new `.bind` section that decrypts at runtime. This is consistent with Valve's
SteamStub DRM wrapping (which adds a `.bind` section, encrypts `.text`,
preserves the import table, and keeps the original timestamp/PDB/debug data),
but the `SteamStub` marker string is NOT present, so SteamStub is an
inference (confidence: INFERRED, strong), not a verified identification.
It is NOT UPX/Themida/VMProtect (no signatures, import table untouched,
`.rdata`/`.data`/`.reloc` untouched).**

Consequence for the research job: **analyse the unpacked exe** — its `.text`
is the real code. The packed exe contributes only its stub (`.bind`) and the
proof that the shipped binary is DRM-wrapped. Ghidra analysis of the packed
exe is expected to yield mostly garbage functions from encrypted `.text`;
that run is kept as a negative control (see `ghidra_out/packed/`).

## Imports — unpacked exe (400 total, 17 DLLs)

Full list saved at `ghidra_out/unpacked/imports.txt`. Counts per DLL
(identical in both exes):

| DLL | # imports | Role |
|---|---|---|
| `KERNEL32.dll` | 156 | files, threads, heap, TLS, processes, time, locale |
| `USER32.dll` | 102 | window, messages, keyboard/mouse, dialogs |
| `WS2_32.dll` | 29 | **sockets** — see networking note below |
| `fmodex.dll` | 34 | FMOD Ex audio (see audio section) |
| `GDI32.dll` | 20 | device contexts, fonts/bitmaps (menus, SWF?) |
| `steam_api.dll` | 13 | Steamworks (see Steam section) |
| `ADVAPI32.dll` | 10 | registry, crypto |
| `dbghelp.dll` | 9 | `MiniDumpWriteDump`, `SymFromAddr`, `SymInitialize`, `SymGetLineFromAddr64` — crash dumps with symbols |
| `ole32.dll` | 5 | COM |
| `SHELL32.dll` | 5 | shell |
| `d3d9.dll` | 3 | `Direct3DCreate9`, `D3DPERF_BeginEvent`, `D3DPERF_EndEvent` |
| `d3dx9_43.dll` | 3 | `D3DXCreateTexture`, `D3DXCreateCubeTexture`, `D3DXLoadSurfaceFromMemory` |
| `WINMM.dll` | 3 | `timeGetTime` et al. |
| `COMCTL32.dll` | 3 | common controls |
| `COMDLG32.dll` | 3 | file dialogs |
| `DINPUT8.dll` | 1 | `DirectInput8Create` |
| `SHLWAPI.dll` | 1 | path helpers |

Notable by **absence**:

- **No `XInput` import** — no Xbox-controller API; gamepad input goes through
  DirectInput8 (and the external `SCGamepadConfig.exe` tool).
- **No `wininet`/`winhttp`** — no HTTP client in the import table.
- **No Havok DLL** — Havok is **statically linked** (see Havok section).
- **No Lua DLL** — Lua is statically linked (tolua++ wrappers; `lua_*`
  symbols appear as strings, not imports).
- **No `D3DXCompileShader` / `D3DXCreateEffect`** — shaders are NOT compiled
  at runtime from source (see rendering section).
- **No `d3d9` device methods as imports** — expected: all rendering goes
  through the COM vtable obtained from `Direct3DCreate9`.
- No delay-load imports, no bound imports.

### WS2_32 (29 imports) — networking note

`socket, connect, bind, listen, accept, send, recv, sendto/recvfrom
(WSASend/WSASendTo), select, gethostbyname, gethostname, inet_addr/ntoa,
htons/ntohs/htonl/ntohl, setsockopt, ioctlsocket, WSAStartup/Cleanup,
WSAAsyncSelect, WSAGetLastError, __WSAFDIsSet, closesocket, getsockname,
getpeername`. This is a full BSD-socket client+server surface. HOWEVER, part
of this surface is Havok's own: Havok strings reference
`.\System\Io\Socket\Bsd\hkBsdSocket.cpp`, `(Windows)WSAStartup failed with
error!`, and the Havok Visual Debugger server (`Server created and will poll
for new client(s) on port …`). Which WS2_32 call sites belong to the game
(`net::lobby` RPC) vs Havok VDB can only be settled from Ghidra xrefs
(`ghidra_out/unpacked/import_callers.tsv`) — see FUNCTION-MAP / KEY-FUNCTIONS.

### steam_api.dll (13 imports)

`SteamAPI_Init, SteamAPI_Shutdown, SteamAPI_IsSteamRunning,
SteamAPI_RunCallbacks, SteamAPI_Register/UnregisterCallback,
SteamAPI_Register/UnregisterCallResult, SteamApps, SteamUser, SteamUserStats,
SteamFriends, SteamRemoteStorage`. Note: **no `SteamMatchmaking`,
`SteamNetworking`, `SteamGameServer` imports** — the Steamworks surface used
is friends/stats/storage/callbacks only. Multiplayer session code in the
binary (`net::lobby`, `SimplePagingLobby`) therefore does NOT go through
Steam matchmaking imports; how it transports (raw WS2_32 sockets vs Steam)
is unresolved from imports alone.

### d3d9 / d3dx9_43

Only the three imports each (above). The game links Direct3D 9 + D3DX9 June
2010 (`d3dx9_43.dll`, matching the embedded HLSL compiler stamp
`9.29.952.3111` found in the shader blobs — see rendering).

### fmodex.dll (34 imports, FMOD Ex)

`FMOD_System_Create`, `System::init/release/update/getVersion`,
`createSound/createStream`, `playSound`, `Channel::setVolume/setFrequency/
setPaused/stop/isPlaying/getPosition/setPosition/set3DAttributes/
set3DCustomRolloff/setMode/setLoopCount/setCallback`, `Sound::getLength/
getDefaults/setMode/release`, `System::setOutput/setSpeakerMode/
setDSPBufferSize/setSoftwareFormat/getDriverInfo/getDriverCaps/getNumDrivers/
set3DListenerAttributes`. Full 3D positional audio surface.

## Exports

Neither exe exports anything (no export directory). Both DLLs export normally:
`fmodex.dll` 665 exports (FMOD C++ API, mangled), `steam_api.dll` 56 exports.

## Strings (unpacked exe)

- ASCII strings (≥5 chars): **26,046** (`ghidra_out/unpacked/strings_ascii.txt`)
- UTF-16LE strings: **233** (`ghidra_out/unpacked/strings_utf16.txt`)
- Packed exe ASCII strings: 45,618 — the excess is random-looking junk from
  the encrypted `.text`/`.bind`, not real strings.

String groups of interest (all verified in the unpacked binary; file offsets
are in `strings_ascii.txt`):

- **Havok 6.1.0-r1**: `Havok-6.1.0-r1` (×2), `HavokWorkerThread`,
  `* NO HAVOK MEMORY LEAKS FOUND *`, hk reflection sources
  (`e:\RSYS\Build\code\Ps3CompleteXs\Source\…\hkStackTracerWin32.cxx`),
  version strings for Havok 3.0–6.1, `hkx*` class names, shape-type enums
  (`HK_SHAPE_MOPP`, `HK_SHAPE_SPHERE`, …). Havok is statically linked; the
  binary embeds Havok's class-reflection tables (a large block of `hkClass`
  / `hkClassMember` format strings around file offset `0x51ff48`–`0x5249b8`).
- **Lua/tolua**: `lua_module_fsAsyncLoader`, `LUA_PATH`/`LUA_CPATH`,
  `.\\?.lua;!\\lua\\?.lua;…`, `tolua_dropLocalPtr`,
  `lua_wrap_setMessengerHandler`, `levels/`, `/script.lua`, `/scripts/`,
  `/scenes/`, `scenes/menu/menu.sbf`, embedded Lua source fragments
  (`SystemLib main.lua executed!`, `game_code_init()`, `localcode/lua/wrap/`).
- **Game events (Lua messengers)**: `_luawrap_onRoomJoinCompleteMessenger`,
  `_luawrap_onRoomLeaveCompleteMessenger`, `_luawrap_onRoomInternalUpdateMessenger`,
  `_luawrap_onMPGameListUpdatedMessenger`, `_luawrap_onMPGameDeletedMessenger`,
  `_luawrap_onMPGameLeavedMessenger`, `_luawrap_onUserInvitationAcceptedMessenger`,
  `_luawrap_onPSNConnectMessenger`, `_luawrap_onVehicleFlippedMessenger`,
  `_luawrap_onPlayerDamagedAiMessenger`, `_luawrap_onPlayerAcquiredBombMessenger`,
  `_luawrap_onPlayerReleasedBombMessenger`, `_luawrap_onPlayerPassUnderneathCarMessenger`,
  `_luawrap_onAiEnterVolumeMessenger`, `_luawrap_onAiCollidedWithObjectMessenger`,
  `_luawrap_onPlayerHitNpcMessenger`, `_luawrap_onNpcKickedPlayerMessenger`,
  `_luawrap_onPlayerLandedMessenger`, `_luawrap_onVehicleRightWayMessenger`,
  `_luawrap_onPlayerLeaveVolumeMessenger`, `_luawrap_onReadyToRestartVirusRunMessenger`,
  `_luawrap_onAnimCameraFinishedMessenger`, `_luawrap_onDeviceLostMessenger`,
  `_luawrap_onDeviceRestoredMessenger`, `_luawrap_onVideoEndedMessenger`,
  `_luawrap_onCheatPressedMessenger`, `_luawrap_onCarExplosionMessenger`,
  `_luawrap_onAllMachinesAreLoadedMessenger`, `_luawrap_onCommonDataUnloadedMessenger`,
  `_luawrap_onCommonDataProcessingFinishedMessenger`, `_luawrap_onGLEEventMessenger`,
  `_luawrap_onWidgetEventMessenger`, `_luawrap_onSystemTerminatingMessenger`,
  `_luawrap_onMarkerMoveMessenger`, `_luawrap_onMarkerScaleMessenger`,
  `_luawrap_onNpTusWriteFinishedMessenger`, `_luawrap_onWidgetLuaEventMessenger`,
  `_luawrap_onPlayerVirusStatsUpdateMessenger`.
- **Rendering**: `StencilShadowDirectional`, `StencilShadowPoint`,
  `StencilShadowFullScreenQuad`, `ShadowDebugRender`, `3shadowMap`,
  `TEX_REFLECTION`, `TEX_REFRACTION`, `Radial_Blur`, `Blur_1`…`Blur_6`,
  `RadialBlurFast_Compose`, `RadialBlurFast_Blur`, `Bloom`, `fullBlur`,
  `blurAfterBloom`, `compose radial blur`, `reflection blur`, `reflections`,
  `refractions`, `shadows`, `RenderTarget`, `setForceScreenBlur`,
  `d:/sc2/shaderspec.xml`, `gfx::HWShader`, `gfx::Shader`,
  `colorPictogram: can't create pictogram render target`,
  `game::static_shadows::ShadowGrid`, `StaticShadowsExporter/Importer`,
  `play_splash_in_water`, `Water_Splash`, `waterRing`.
- **Shaders precompiled**: 15+ occurrences of
  `Microsoft (R) HLSL Shader Compiler 9.29.952.3111` (embedded compiled-shader
  blobs) and a Cg source path
  `D:/SC2/Work/Prog/System/SystemLib/part/render/renderers/ScreenAlignedParticleShader.cg`.
  Together with the absence of `D3DXCompileShader` imports: shaders ship
  precompiled; TrackEngine must reimplement the effects, not reuse blobs.
- **Camera**: `game_camera`, `anim_camera`, `camera_%u`, `camera_trans`,
  `camera_0`, `Animated camera not found in mission`, `Cannot find camera
  animated node`, `playAnimCamera`, `stopCameraFollowing`,
  `game::VehicleDefaultCameraData` (+ `SpeedDependentParams`,
  `ShakingParams`), `winnerCameraLookAt/Dist/PitchAngle/Fov/AngularSpeed/
  StartFocalDist/LerpTime`, `startCameraLookAt/Dist`, `Camera - rotate:
  %8.3f … horizontal fov: %6.3f`.
- **Particles**: `part::ParticleSystem`, `part::AnimDirectionalParticleFrame`,
  `ScreenAlignedParticle`, `Spark`, `SparkVelocity`, `MaxSparksOnCollision`,
  `game::sparks::SparksSettings`, `SparksManagerExporter/Importer`,
  `skid_energy_density`, `Car_Dust_Water_*`, `Car_Dust_WetSand_*`
  (per-wheel RB/LB/RF/LF dust effects), `WHITESMOKE`.
- **Save/config**: `%s\config.crs`, `SaverLoader`, `SaveFileNonBlock`,
  `I@saveload::SaveDataStorage`, `GisSaveLoadComplete`,
  `isSaveDataOwnedByOtherUser`, `updateGraphicSettings`,
  `savedQualityTypeIndex`, `translate config.gm failed`.
  Quality settings named in `config.crs` (binary CSRC records):
  `VsyncQuality`, `TexturesQuality`, `Aspect`, `AnisotropyQuality`,
  `AntialiasingQuality`, `PostprocessQuality`, `ParticlesQuality`,
  `WaterQuality`, `ShadowsQuality`, `ShowShift`, `WindowMode`, `BPP`,
  `XResolution`, `YResolution`, `Resolution`.
- **Source paths** (`D:\SC2\Work\…`): build machine paths for occlusion,
  `game_master_win32.pdb`, `SystemLib/part/render/…`, Havok PS3 paths
  (`e:\RSYS\Build\code\Ps3CompleteXs\…`). The `SC2` tree name is the
  internal project name (Smash Cars 2? — the shipped game is "Smash Cars";
  treat `SC2` as an internal codename, not a sequel claim).
- **RTTI type names**: 1,188 unique mangled `.?AV…` names in strings
  (includes Havok + STL + game classes); the game's own runtime RTTI dump
  (`SmashCars.exe.typesTable.txt`, autogenerated by the application) lists
  **313 types** with sizes — see CLASS-STRUCTURES workstream. Namespaces
  include `game::`, `nav::`, `gfx::`, `anim::`, `part::`, `sound::`,
  `widget::`, `swf::`, `net::lobby::`, `car_path::`, `editor::`, `npc::`,
  `vfx::`, `datamng::`, `fs::`, `crs::`, `gm::`, `gprj::`, `saveload::`.

## Companion DLLs

| File | Machine | Timestamp | Image base | Linker | Sections | Notes |
|---|---|---|---|---|---|---|
| `fmodex.dll` | 0x14c | `0x48c8b259` (2008-09-10) | `0x10000000` | 6.0 | 3 | FMOD Ex, 665 exports, imports ADVAPI32/MSACM32/MSVCRT/ole32/USER32/WINMM/WSOCK32 (10 imports) |
| `steam_api.dll` | 0x14c | `0x4e2da679` (2011-09-23) | `0x3b400000` | 8.0 | 5 | Steamworks, 56 exports |
| `SCGamepadConfig.exe` | 0x14c | `0x4f3e51f5` | `0x400000` | 8.0 | 3 | external gamepad config tool, entry `0xc20e` |
| `SCGamepadConfigLauncher.exe` | — | — | — | — | — | 3,584-byte launcher (not PE-analysed in depth) |

`install/` contains `DirectX/` redistributables and
`vcredist_x86_vs2008sp1.exe` / `vcredist_x64_vs2008sp1.exe` (VS2008 SP1
runtime — consistent with linker 9.0). `installscript.vdf` registers
`HKLM\software\creatstudios\smashcars` with a `language` dword (1=English,
6=Russian).

## Ghidra runs

| Run | Binary | SHA-256 | Project | Result |
|---|---|---|---|---|
| unpacked | `SmashCars.exe.unpacked.exe` | `b526ee04…` | `ghidra_out/unpacked/project` (SmashCarsUnpacked) | **20,740 functions** (20,729 default + 11 created in batch-2), 123 thunks, 59,319 call-graph edges, 20,605 decompiled OK / 1 fail (`0x0055c240` timeout) + 62/62 batch-2 |
| packed (negative control) | `SmashCars.exe` | `440abb31…` | `ghidra_out/packed/project` (SmashCarsPacked) | **7 functions**, all in `.bind`, 4 call edges; entry stub `0x00ba62ee` (6,107 bytes) is the only decompiled function; `.text` (entropy 8.000) yields no code |

Commands, tool versions and counts are recorded in
`ghidra_out/unpacked/README.md` and `ghidra_out/packed/README.md`.
Toolchain: Ghidra 11.4.2 + Temurin OpenJDK 21.0.13.1 (primary analysis).
REA 7.0.0 cross-checks (Ghidra 12.2 provider + JDK 25) live in
`ghidra_out/rea/` — see its README.
