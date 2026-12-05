# Smash Cars (PC) — Engine Architecture

Workstream G of the TrackEngine research job. Synthesis only — no new
decompilation, no execution, no game files uploaded. Every claim below is
traced to a source workstream; where workstreams disagree, the newer
evidence wins and the disagreement is stated.

## Confidence legend

| Tag | Meaning |
|---|---|
| **VERIFIED** | Decompiled with Ghidra 11.4.2 (workstream A) and/or cross-checked by REA/Ghidra 12.2 (E) or parsed from the game files (B/C). |
| **INFERRED** | Strong circumstantial evidence (import caller, vtable slot, string) without a full decompile read. |
| **PRIOR** | Prior-workbench claim, not re-derived here; its workstream-D verdict is given. |
| **OPEN** | Cannot be settled from the binary + Lua alone; listed in §10. |

## Sources

| Source | What it contributes here |
|---|---|
| `PE-ANALYSIS.md`, `KEY-FUNCTIONS.md`, `FUNCTION-MAP.csv` (20,740 rows), `ghidra_out/unpacked/` | Workstream A, Ghidra 11.4.2. Primary evidence. |
| `ASSET-FORMATS.md`, `readers/`, `asset-inventory.csv` | Workstream B. jkGA/SBF/GEOM/texture formats. |
| `CLASS-STRUCTURES.md`, `CLASS-STRUCTURES.json` (313 types), `LUA-API.md` | Workstream C. RTTI table, Lua API surface. |
| `PRIOR-FINDINGS-VERIFICATION.md` (124 claims) + `prior-findings/` (6 docs, preserved, not edited) | Workstream D. Prior claims with verdicts. |
| `REA-EVIDENCE.md`, `rea/`, `ghidra_out/rea/` | Workstream E (+ F still running at time of writing; not waited for). |
| `~/workspace/reverse/smashcars-steam/` (`INVENTORY.md`, `STEAM_PORT.md`, `INTERFACE.md`, `steam.lua`, harness 27/27) | Delivered networking port; reused, not redone. |

## 0. Identity of the binary under analysis

- Target: unpacked `SmashCars.exe.unpacked.exe`, PE32 x86, image base
  `0x00400000`, SHA-256 `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`,
  VS2008 (linker 9.0), timestamp `0x4f3e5302` (2012-03-08 07:21:46 UTC),
  PDB `D:\SC2\Work\Image\win32\game_master_win32.pdb` (GUID
  `e47438f5-fce0-42af-8fbf-58911d801a09`, age 1). **VERIFIED** (A, E, D-A01).
- Shipped `SmashCars.exe` (SHA-256 `440abb31…14234`) is the same linked
  image wrapped by a DRM stub: `.text` encrypted in place (entropy 8.000
  vs 6.529 unpacked), entry moved into a new `.bind` section (376,832
  bytes), import table / `.rdata` / `.data` / `.reloc` / `.rsrc`
  byte-identical. Consistent with Valve SteamStub; the `SteamStub`
  marker string is absent, so SteamStub is **INFERRED (strong)**, not
  verified. It is not UPX/Themida/VMProtect. **Analyse the unpacked exe
  only.** (A, PE-ANALYSIS.md; E §4.2 agrees on imports/resources.)
- Ghidra coverage: 20,740 functions (20,729 default + 11 manually created
  in batch-2), 123 thunks, 59,319 call-graph edges, 20,605 decompiled OK /
  1 fail (`0x0055c240`, 60 s timeout). REA/Ghidra 12.2 reports 21,126
  functions (+397 vs 11.4.2 default) — a toolchain difference in
  function-boundary heuristics, not an error; 12.2 auto-created the 7
  address-taken functions A created manually. (A KEY-FUNCTIONS §8/§10; E.)
- Manifest correction (A was wrong, E right, D-era A corrected): both exes
  carry a 346-byte asInvoker `RT_MANIFEST` and 6 icons + group icon; no
  `RT_VERSION` resource. (A correction note; E §4.2, arbitrated by pefile
  + raw byte read.)
- Imports: 400 total, 17 DLLs. KERNEL32 156, USER32 102, WS2_32 29,
  fmodex 34, GDI32 20, steam_api 13, ADVAPI32 10, dbghelp 9, ole32 5,
  SHELL32 5, d3d9 3, d3dx9_43 3, WINMM 3, COMCTL32 3, COMDLG32 3,
  DINPUT8 1, SHLWAPI 1. No delay-load imports. Absent: XInput, wininet/
  winhttp, any Havok DLL (statically linked), any Lua DLL (statically
  linked), `D3DXCompileShader`/`D3DXCreateEffect`. (A.)

## 1. Entry, CRT startup and the main-loop driver

| Address | Item | Confidence |
|---|---|---|
| `0x0081b789` | PE entry point | VERIFIED |
| `0x008321e0` | `___security_init_cookie` (VS2008 CRT) | VERIFIED |
| `0x0081b60b` | `___tmainCRTStartup` (VS2008 CRT) | VERIFIED |
| `0x008c8350` | `WinMain` (game) | VERIFIED |
| `0x006c9cf0` | Main-loop driver (WinMain's delegate) | VERIFIED |
| `0x007369b0` | App-object accessor, returns `DAT_00a6920c` | VERIFIED |

Flow (A, KEY-FUNCTIONS §1): entry → `___security_init_cookie` →
`___tmainCRTStartup` (heap/MT/IO init, `GetCommandLineA`, `__cinit`) →
`WinMain(0x400000, 0, wincmdln, wShowWindow)` at `008c8350`. WinMain is
43 bytes: it checks two pointers at `0x0091c34c`/`0x0091c32c`, increments
a counter, then immediately delegates to thunk `006c9cf0`.

`006c9cf0` (25 lines, VERIFIED): stores `GetModuleHandleA(NULL)` at
`DAT_00a380e4+0x198`, sets state `0xb` at `+0x1a8`, obtains the app
object via `FUN_007369b0()` (returns `DAT_00a6920c`), then virtual
calls `(*DAT_00a1e6c0 + 0x30)(appObj)` (run), if nonzero
`(*DAT_00a1e6b8 + 0x2c)()`, then `(*DAT_00a1e6c0 + 0x34)()`; returns
0 or 2.

**Headline architectural fact: there is no classic
`GetMessage`/`DispatchMessage` loop in this binary. The message loop is
virtual-dispatch driven behind the app object's vtable
(`DAT_00a1e6c0`).** (A.) The vtables at `*DAT_00a1e6c0` (+0x30/+0x34)
and `*DAT_00a1e6b8` (+0x2c) are follow-up targets, not yet resolved —
see §10.

No TLS callbacks fire (TLS callback array first entry is 0). Load config:
SecurityCookie `0x009edc90`, SEHandlerTable `0x00992b60`, 17 handlers.
(A.)

## 2. Game initialisation — `004745c0`

**VERIFIED** (A, 1,457 bytes; REA/Ghidra 12.2 decompile matches exactly, E).

1. `SteamAPI_Init()` first. On failure: `OutputDebugStringA("SteamAPI_Init()
   failed\n")` + `MessageBoxA("Steam must be running to play this game
   (SteamAPI_Init() failed).", "Fatal Error")`. **Steam is mandatory on
   PC** — the game does not start without a running Steam client.
2. Subsystem inits (`00644070, 006d9e00, 006d7d00, 00474d40, …` — bodies
   not yet read; see §10).
3. Mounts archives: `/geometry.ga`, `/geometry_addn001.ga`, `/scenes.ga`,
   `/scenes_addn001.ga`, `/menu.ga`, `/common.ga`, `/common_addn001.ga`.
   Note the `_addn001.ga` add-on variants and `/menu.ga` (also seen on
   PS3). The six archives present in the game directory are
   `common.ga`, `Geometry.ga`, `Textures.ga`, `scenes.ga`, `scripts.ga`,
   `dswf.ga` (B §1: 1,514 entries, 206,876,892 bytes total); `menu.ga`
   and the `_addn001` variants are mounted by code but were not in the
   supplied directory listing — whether they exist in a full install is
   OPEN (see §10).
4. Calls `SteamApps()` vtable `+0x10` (game language).
5. Long init chain: `00475b20, 00473e60, 00473f00, 006cfae0, 006d7be0,
   0064cd90, 0064ce10, 006d8f90, 00474030, 006cc220, 006c3d60, 00478470,
   004785c0, 00478710, 00478d80, 004772f0, 00477880, 00475050, 00468020,
   004698d0`, `sprintf("Map %s")`. Bodies not yet read.

Steamworks surface used (13 imports, A): `SteamAPI_Init`,
`SteamAPI_Shutdown`, `SteamAPI_IsSteamRunning`, `SteamAPI_RunCallbacks`,
`SteamAPI_Register/UnregisterCallback`,
`SteamAPI_Register/UnregisterCallResult`, `SteamApps`, `SteamUser`,
`SteamUserStats`, `SteamFriends`, `SteamRemoteStorage`. **No
`SteamMatchmaking`, `SteamNetworking` or `SteamGameServer` imports** —
multiplayer session code does not go through Steam matchmaking imports;
how it transports (raw WS2_32 sockets vs Steam) is unresolved from
imports alone. See NETWORKING.md.

## 3. Per-frame update — `00426590`

**VERIFIED** (A, 3,036 bytes, `__thiscall (this, float dt)`).

Order of operations in the frame callback:

1. `SteamAPI_RunCallbacks()` first.
2. Frame-delta timing via `00692570()` (delta stored at
   `DAT_00b45f3c+8`); 64-bit time at `+0x1e14/+0x1e18`, frame dt at
   `+0x1e1c`; state machine at `+0x1e0c` (1→2 calls `00426320`).
3. Time scale ("bullet_time": `FUN_0066e9b0("bullet_time", …)`, dt scaled
   at `+0x1dc0/+0x1dcc`).
4. `"ScreenShotMaking"` config check.
5. Per-entity update loops over the `DAT_00a78ec8` array (stride `0x1c`,
   virtual `+0x28` update / `+0x1c`).
6. Physics step `004ac980`.
7. Lua update `00676f00`.
8. Render `00424340`.
9. Tail callees (bodies not yet read): `004121d0, 00420370, 0041b140,
   00408530, 00412190, 00412250, 004901b0, 00427ba0, 00428330, 004858d0,
   006688e0, 00467240, 00427ef0, 004374a0, 004244b0, 0066be00`
   (A §9 follow-ups).

Timers: `00692510` (millisecond timer, `QueryPerformanceCounter` via
function pointer `DAT_00a1e760`, `(ticks * 1000) / frequency` via
`__allmul`/`__aulldiv`) is called by 12 functions including loader
stages and worker `00702520`. `006921e0` is a 9-byte `timeGetTime()`
wrapper. (A.)

## 4. Module / namespace map

Namespaces from RTTI strings (A, PE-ANALYSIS.md) and the 313-type table
(C): `game::`, `nav::`, `gfx::`, `anim::`, `part::`, `sound::`,
`widget::`, `swf::`, `net::lobby::`, `car_path::`, `editor::`, `npc::`,
`vfx::`, `datamng::`, `fs::`, `crs::`, `gm::`, `gprj::`, `saveload::`,
plus `cstl::` (custom containers), `grh::`, `gs::`, `vmrk::`, `font3::`,
`sfx::`, `hud::`, `math::`, `spu::`, `ts::`, `fv::`, `trail::`,
`datacompile::`.

Namespace sizes in the types table (C §2): `sound` 49, `anim` 49,
`game` 47, `cstl` 32, `nav` 30, `gfx` 29, `grh` 16, `swf` 16,
`widget` 15, `car_path` 4, `font3` 3, `sfx` 3, `vfx` 3, `vmrk` 2,
`part` 2, `gs` 2, `editor` 2, `datamng` 2, and 1 each for `math`,
`spu`, `hud`, `datacompile`, `ts`, `fv`, `trail`.

**Notable absence: no `net::` types at all in the 313-type table**,
yet the binary contains `net::lobby` (1×), `LobbyMng` (3×),
`SimplePagingLobby` (68×) and Lua calls `net.lobby.LobbyMng`,
`sc2net.Manager`, `np_ingame.TusManager`. Likewise `gm::LOADER`,
`cheat::CheatHandler`, `np::trophy::Manager`, `caps::ControllerCaps`
are absent from the table. **The table is a subset, not the full type
universe** — probably only the types the game's own dump routine
emitted. Do not treat "not in the table" as "not in the engine." (C §2.)

Subsystem entry points established by A (import-anchored, sole caller
of an import thunk — VERIFIED):

| Subsystem | Init / key function | Import anchored |
|---|---|---|
| Rendering (D3D9) | `0066d870` D3D9 init: `Direct3DCreate9(0x20)`, stores `IDirect3D9*`; `GetCurrentThreadId()` at `+0x12` | `Direct3DCreate9` |
| Textures | `00702820` texture creation: `D3DXCreateTexture(*DAT_00a78e68` [device]`, w u16@+4, h u16@+6, mipLevels byte@+0x11, usage 0, format…)`; 771 bytes, two branches on flag at `+0x10` | `D3DXCreateTexture` |
| Audio (FMOD) | `007508b0` FMOD init (see AUDIO.md) | `FMOD_System_Create` |
| Input | `00726610` DirectInput init: `DirectInput8Create(hInstance, 0x800, IID, out, NULL)`; `RegisterWindowMessageA("CRSInputIMP")` | `DirectInput8Create` |
| Steam | `004745c0` / `00426590` (see §2/§3) | `SteamAPI_Init` / `SteamAPI_RunCallbacks` |
| Timer | `006921e0`, `00692510` | `timeGetTime`, QPC |

Render/audio/input **bodies beyond these init entry points are not yet
decompiled** — see RENDERING.md / AUDIO.md for what is strings-only
evidence vs decompiled. Do not fill those gaps from generic D3D9/FMOD
knowledge.

### Object system helpers (VERIFIED, A §1)

`00640530` returns constant 2; `00640540` is a type-table selector by
index 1–9; `00640630` installs vtable `0093b6e4` and zeroes `+4`;
`00640620` returns `*(this+4)`. Each is called by ~2,617–2,620
functions — this resolves the "most-called functions" mystery.
`00818945` (CRT `_atexit`) is called by 2,602 functions.
`00640ac0` is the type-name string hash (`strlen` + `006ffda0` hash),
used by LevelMesh/SoundBank fixups and `00688f40`.
`00642200` is the RTTI record lookup (binary search over the table at
`00a02050`, count `00a02048`, 8-byte entries; error string
`"Requested rtti record not found in table -  %p"`).
`00688f40` is the event/RPC method registrar (installs vtable
`0093d088`, looks up `00731fe0(DAT_009b68b0)`, stores a name hash via
`00640ac0`, links into a list with a rotate-XOR hash); used by the
`004702c0` event table and the `00696280` RPC methods.

## 5. Scene loading state machine — `gm::LOADER`

**VERIFIED** (A §2; prior docs ENGINE-ARCHITECTURE.md "Windows scene
and common-resource loading"; D §F verdicts mostly VERIFIED — see
below for the two that are not).

### 5.1 The loader object

- Constructor `00469c30`: calls base ctor `006c5400`; zeroes
  `+0x4d4/+0x4d8/+0x4d9`; installs vtable `0096a514`; calls
  `0046a230(0xa0, 1)`. Vtable slots confirmed in `.rdata`:
  `[00469c80, 00469f90, 00469cd0, 00469d50, 00469d60, 00469a30]`.
  (A; E confirms vtable `0096a514` has 16 code slots, `+0x04`
  `00469f90`, `+0x08` `00469cd0`, `+0x18` `006c5510`.)
- `LoadScene` `00469cd0` (vtable `+0x08`): rejects if byte at
  `+0x4d9` is set, else records the two request args; a
  case-insensitive `Menu` prefix selects `MenuEntry`. REA/Ghidra 12.2
  decompile confirms the guard, `FUN_00446fb0(param_1,
  &DAT_0096a484, 4)` (`"Menu"`), `"MenuEntry"`, copies to `+0x4da` /
  `+0x5da`, returns 1. (A; E.)
- Update `00469f90` (vtable `+0x04`): advances common-loader work,
  checks pending slots, clears the saved request flag at `0046a021`,
  forwards to `006c5600`/`006c5c80`. (A INFERRED→VERIFIED in batch-2
  for the function record; prior doc's body description — D F04b
  VERIFIED in substance.)
- Lua wrapper `0062d730` (`LOADER.LoadScene`): marshals 2 Lua args,
  dispatches via receiver vtable `+0x08` (`00469cd0`), pushes bool
  result. The Lua boolean is an **acceptance** result, not a
  completion result. (PRIOR; A INFERRED — no Ghidra function record
  in the default run, created in batch-2; D F01 VERIFIED.)
- `ForceUnloader` wrapper `0062d7b0` (VERIFIED): calls vtable slot
  `+0x18` and returns its bool. For `gm::LOADER` that slot is
  `006c5510`, which resets internal fields and writes state 2 at
  `+0x38c`. (A; D F10/F11 VERIFIED.)
- `GetSBFLoader` wrapper `0062dab0` (INFERRED): reads the active-loader
  field `+0x38` via `006c5140`, nil if null. (PRIOR; D F12/F13
  VERIFIED in substance.)

### 5.2 Loader stage machines

- `006c5600` (VERIFIED): if `*(this+0x38c)==0`, sets it to 2,
  `memset(this+0x3c, 0, 0x241)`, copies the entry name (default
  `"LevelEntry"`) to `+0x13c` and the path to `+0x3c`; returns 1.
  Confirms prior "stages accepted work in state 2". (D F05 VERIFIED.)
- `006c56b0` (VERIFIED): switch on stage `this[0xe2]`; case `0x11`:
  `sprintf("Loading file %s...", this+0xf)` after `00649080`; case
  `0x38`: load-time measurement; virtual calls through vtable slots
  `+0x14…+0x48`; `006510e0(100000)` waits in cases `0x1c/0x1f`.
  (D F08/F09 VERIFIED.)
- `006c59d0` (VERIFIED): case 0 branches on empty path (vtable `+0x78`
  vs `+0x74`); case `0x1f` polls `006510e0(100000)` in a loop; case
  `0x1c` calls `006c5150` + `00641b00`. Final stage selects idle state 0
  for an empty requested path, state 1 for a nonempty path. (D F07
  VERIFIED.)
- `006c5c80` (VERIFIED): state `this[0xe3]`: 0 → poll `006510e0(100000)`
  (calls vtable `+8` on result 5); 1 → `006c56b0`; 2 → `006c59d0`.
  (D F06 VERIFIED.)

Scene entry point in Lua (C §5): every scene's `script.lua` is 2–3
lines, e.g. `import('loader'); ldr = loader.Loader('m01')`; MP scenes
use `mp_loader`; the menu scene is the exception (~19 KB, builds the
whole `MenuLoader`).

## 6. Common-resource loading — the 64-slot loader

**VERIFIED** (A §2; prior docs; D F20/F21 VERIFIED).

Slot model: 64 slots, stride 8 bytes. Slot states (hex):

| State | Meaning |
|---|---|
| `0x101` | reusable / free |
| `0x201` | failed / start returned 5 |
| `0x401` | loaded |
| `0x1010` | loading |
| `0x2010` | unloading |

Workers (all VERIFIED, A):

- `0040aa50` `load`: scans 64 slots for `0x101`/`0x201`; calls
  `FUN_00651710(param_2,0,0,0)`; stores `0x201` if result==5 else
  `0x1010`.
- `0040aaa0` `loadNow`: same slot scan; result 5 → store `0x201`,
  return 0; else store `0x1010`, poll `0040ad70()` until state ≠
  `0x1010`, return `state==0x401`.
- `0040ab20` `unload`: scans slots for `0x401`; compares slot name
  (via `00651680`) with the arg by inline strcmp; on match calls
  `00651070()`, marks slot `0x2010`.
- `0040aba0` `unloadAll`: teardown calls `004261b0`, `00652a40` (if
  `DAT_00a78e18`), `0044e270` (if `DAT_00a78e20`); all `0x401` slots →
  `00651070()` + `0x2010`.
- `0040ad70` poll: `FUN_00651190()` result 0 → `0x1010`→`0x401` with
  virtual notify `+0xd4`, `0x2010`→`0x101` with notify `+0xd8`; 1/2 →
  `006510e0(100000)`; 5 → store `0x201`.
- Loader primitives: `00651710` start (null path → return 5;
  constructs a 0xa68-byte loader object via placement-new `00640890`,
  calls `00701510` (load), checks `00701770` state — must be 0–2, else
  teardown + return); `00651070` unload worker; `00651190` state query
  (0 = done: states 0/5/7; 1 = busy; 5 = state 8); `006510e0` poll
  (delegates to worker `00702520`).

Lua surface (C §3.1/§3.3): `game.CommonDataLoader:instance():loadNow(name)`
/ `:load(name)` / `:unloadAll()` / `:isProcessing()`, guarded by
`game.isSbfAlreadyLoaded(name)`; thin wrappers `00622b00` (load),
`00622b50` (loadNow, pushes bool), `00622bb0` (unload), `00622c00`
(unloadAll, INFERRED). Every PS3 cfg's `common_data_list` is
`{'mediterranean'}` — the shared common `.sbf`, loaded via
`add_utils.loadSbf` with the `common/` prefix. (C §5; D F15–F19
VERIFIED except F18: the prior claim that `mediterranean.sbf` declares
13,538,370 decoded bytes is **UNVERIFIED** here — B could not confirm
total decoded sizes without the multi-segment continuation decoder,
§7 below.)

**Resource ownership (what is established):** the 64-slot table owns
common resources; a slot's loader object (0xa68 bytes) is created by
`00651710` and torn down on bad state; the poller converts states and
issues virtual notifications at `+0xd4`/`+0xd8`. **Not established:**
resource lifetime after completion notifications, behaviour under live
scheduling, completion-callback receivers, and who owns scene
(`gm::LOADER`) resources vs common resources once loaded. (PRIOR,
ENGINE-ARCHITECTURE.md; D §K open questions.)

## 7. Archives and on-disk formats (summary; detail in ASSET-FORMATS.md)

Workstream B, VERIFIED unless noted:

- jkGA v5 archives: 36-byte header, magic `"jkGA"`, version 5
  (exe check at VA `0x756840`: `cmp dword [edi], 'jkGA'`, u16 at
  header+4 must be 5), PC tag `0x00010004` at offset 8 (PS3
  `0x00020004` per prior docs, not checked — no PS3 archives here).
  Directory is XOR-obfuscated with an LCG stream (exe VA `0x7569f0`;
  seed `(len * 0x19660D + 0x3C6EF35F) mod 2^32`). Entry records are
  24 bytes: `[name NUL-padded to 4]` + 6×u32 LE
  (`f0 = (flags<<16)|compressed_size`, `f1 = 0`, `f2 = data offset
  relative to first-data offset`, `f3 = 0x40000000` UNKNOWN,
  `f4 = decompressed size of first segment`, `f5 = 0xFFFFFFFF`
  UNKNOWN). Flags: `0x2000` = LZ-A, `0x1000` = RLE, `0x0000` = raw.
  Exe lookup `0x756520` binary-searches 24-byte records.
- Codecs: LZ-A (exe `0x756b30`; first byte is the per-entry marker
  byte; big-endian 7-bit-group varints — **not** LEB128) VERIFIED on
  1,444 entries; RLE (exe `0x756a50`; byte ≥ `0xC1` repeats the next
  byte `byte−0xC0` times) VERIFIED on 4 entries; raw VERIFIED on 66.
- Inventory: 1,514 entries across 6 archives (common 150, Geometry 88,
  Textures 985, scenes 39, scripts 164, dswf 88). **893 fully
  decompressed, 555 first-segment only, 66 raw, 0 failures**
  (`readers/test_readers.py`: 83 checks, 83 pass).
- **Multi-segment limitation (the main format gap): 555 entries are
  multi-segment.** The directory record describes only the first
  segment (compressed size capped at 65,535, decompressed at 262,144).
  The continuation format is unknown; decoding the whole span as one
  LZ-A stream diverges just past the first segment (e.g. `m01.sbf`:
  first segment 20,543 comp → 262,144 decomp; full span 2,336,588
  bytes; bytes at the boundary are a structured `b1 xx xx` table, not
  LZ-A). Consequence: scene SBFs beyond 262,144 bytes, the 12
  `mXX_texture_atlas.tex` entries and 477 Textures entries are only
  partly readable. Prior total-size claims (M01 `.sbf` 7,491,934;
  `mediterranean.sbf` 13,538,370) are therefore **UNVERIFIED** here
  (D G05/G06 UNVERIFIED; B §4).
- SBF container: magic u32 LE `0x11223344` at decompressed offset 0;
  7×u32 header (A = payload offset after header/name tables, f2 = 20,
  f3 = 36 constants on type-A, f4/f5/f6 = table offsets — meanings
  INFERRED). A second SBF magic at offset 28 — the payload is a
  sequence of SBF records. Type-B layout (`scripts.sbf` in scenes.ga:
  A=88, f2=12, f3=28, f4=56) is not parsed. M01's f6 table holds 128
  resource-name strings (prior claimed 127 — D G06 UNVERIFIED on the
  count; substance verified, difference is most likely a counting
  method, B §5.2).
- Companion entries: `<name>.sbf` + `<name>.versions` (common/scenes),
  `<name>.lua` + `<name>.lua.debug` (scripts), `<name>.dswf` +
  `<name>.swf` (dswf). `.versions` contents not parsed; `.debug`
  entries are raw text with the build-machine source path
  (`D:\SC2\Work\Prog\Scripts\…`).
- Other exe codecs identified but unassigned: a second LZ variant
  (`0x756ba0`, `[marker][u8 length][u16 LE offset]`), byte-wise NOT
  (`0x756c20`), u16 byte-swap (`0x756c40`), byte-reverse (`0x756c70`),
  repeating-key XOR (`0x756cb0`). zlib 1.2.5 is linked but there is no
  evidence it is used for `.ga`. (B §3.4.)

## 8. Threading and async I/O

**VERIFIED** (A §5b, batch-2):

| Address | Item |
|---|---|
| `0x004d1a90` | Generic thread-spawn helper: `CreateThread(start, param, stackSize)`; stores handle at `*param_1`; on success calls `004d1a00(param_3, param_4)`; returns 1 on failure. |
| `0x00691f00` | Locked one-shot thread launcher: atomic flag at `+0xc`; `CreateThread(FUN_00691eb0, this+4, stackSize +0x10, CREATE_SUSPENDED)`; `SetThreadPriority(+0x14)`; `ResumeThread`. |
| `0x007514e0` | Async-loader worker object init: installs vtable `00948f40`, normalises a base path (appends `'/'` if missing), `CreateSemaphoreA(0, 0, maxCount)`. |
| `0x007f8fe0` | Async file reader open: `CreateFileA(GENERIC_READ, OPEN_EXISTING, FILE_FLAG_OVERLAPPED)`; spawns reader thread `FUN_007f8e10`; error codes 1/2/8. |
| `0x007f90d0` | Async file writer open: `CreateFileA(GENERIC_WRITE, CREATE_ALWAYS, FILE_FLAG_OVERLAPPED)`; spawns writer thread `FUN_007f8e10`; error codes 1/2/8. |
| `0x00691eb0` | Thread body for `00691f00` (named only via the CreateThread call; body not read). |
| `0x007f8e10` | Reader/writer thread body (named only; body not read). |
| `0x007b25f0` | Subsystem object init — INFERRED: installs vtables `0094ec00`/`0094ebdc`…, calls `00697160`, `0073d610`, `007a3ca0`; exact subsystem unresolved. |

Havok also has its own worker threads: string `HavokWorkerThread`
present (A). Which threads belong to the game loader vs Havok vs the
async file layer is **not** fully separated — the async file reader/
writer (`007f8fe0`/`007f90d0`) and the loader worker (`007514e0`,
semaphore-based) are the two established async mechanisms; the
`00691f00` one-shot launcher's owner is OPEN.

Synchronisation primitives observed: critical sections in the RPC
search paths (`EnterCriticalSection`/`LeaveCriticalSection` around
`00692d70`, per-bucket at `this[0x20ed] + (param&0xff)*0x21c`),
semaphores in `00696280` (two `CreateSemaphoreA(0,0,0x400)` with
0x4000-byte buffers at `+0x1014`/`+0x2020`) and `007514e0`, atomic
request-id allocation (`lock xadd` at `this+0x20eb` in `00696030`),
and the `lock` flag in `00691f00`. (A §4/§5b.)

## 9. Memory management — as far as established

What is established (VERIFIED, A):

- The object system is built on small helpers called by ~2,620 functions
  each (`00640530`/`00640540`/`00640630`/`00640620`, §4) plus CRT
  `_atexit` (`00818945`, 2,602 callers). Placement-new is used for
  loader objects (`00640890`, 0xa68 bytes in `00651710`) and for the
  LobbyMng singleton (`0046f8e0` + `00640890(0x38, …)` in `0047bdf0`).
- `00642200` binary-searches the RTTI record table (`00a02050`, count
  `00a02048`); `00640ac0` hashes type names for fixups.
- Config: `config.gm` sets `LuaMemoryHeapSize` 2,000,000,
  `ScratchPad_ArenaSize` 20000, `ScratchPad_DefaultAlign` 16
  (B §11.4, VERIFIED as text). `autoexec.gm` sets `VersionCode`
  `"2006.12.21 18:40"`.
- `LobbyMng` creates a `"lobby pool"` of 0x100000 bytes (`0069ab50`)
  at `+0x28 = 0x100000` (A §4).

What is **not** established: the general allocator (no heap manager
was identified by name in this workstream), pool ownership beyond the
lobby pool, the scratch-pad arena's use, and whether the `cstl::`
containers use a custom allocator. The prior docs do not resolve these
either. **OPEN** — see §10. Do not present a heap design as verified.

Save/config persistence (strings + Lua, VERIFIED as strings/call
sites): `%s\config.crs`, `SaverLoader`, `SaveFileNonBlock`,
`I@saveload::SaveDataStorage`, `GisSaveLoadComplete`,
`isSaveDataOwnedByOtherUser`, `updateGraphicSettings`,
`savedQualityTypeIndex`, `translate config.gm failed`. `config.crs`
(604 bytes) is CSRC records (B §11.1, partly decoded): settings
`VsyncQuality`, `TexturesQuality`, `Aspect`, `AnisotropyQuality`,
`AntialiasingQuality`, `PostprocessQuality`, `ParticlesQuality`,
`WaterQuality`, `ShadowsQuality`, `ShowShift`, `WindowMode`, `BPP` (32),
`YResolution` (1080), `XResolution` (1920), `Resolution` (18); value
encoding INFERRED. Save data itself: Lua `data.ReadData` /
`WriteData` (`SAVE_SIZE = 16*1024`, `_SAVE_VERSION_` in `writer.lua`),
`game.SaverLoader:instance():load()` / `:reset()` (C §3.1/§4).

## 10. Where prior docs and A disagree — arbitration

| Disagreement | Winner | Why |
|---|---|---|
| Manifest: prior-era A said "no manifest, one icon" | **E (REA) — manifest present** | pefile + raw byte read of the 346-byte asInvoker XML; A corrected its own table. (A correction note; E §4.2.) |
| Dispatcher `00498810` "calls" suspension `00498e70` + wheel `00498cb0` (prior ENGINE-ARCHITECTURE.md) | **A/B/C/E — direct E8 calls (Phase 2, 2026-12-04)** | D C04 was WRONG: it scanned only `0x498810`–`0x4988e0`, ending before the first handler call at `0x498ad1`. Objdump + callgraph show direct `E8` calls to **eight** handlers (`0x498ad1`→`00498cb0`, `0x498b4e`→`00498e70`, `0x498b64`→`00499120`, `0x498ba6`→`004993e0`, `0x498bca`→`00499550`, `0x498be4`→`00499790`, `0x498bfa`→`00499990`, `0x498c17`→`00497f60`); antenna `00495880` is reached via `00497f60`. See PHYSICS.md Phase 2 addendum §P2.4. |
| Live `scripts.ga` is the prior modded copy (`7748470c…`) | **B/C — third variant `3a4f691b…`** | Hash recomputed; live matches neither stock (`69ed6d9a…`) nor prior modded. D A04 FAILED. Exactly one entry differs from stock: `loader.lua` index 30 (B §9.1). C §9 attributes the live-only delta to a PitLane hook in `utils.lua` (external `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` executed at load time) — note B and C locate the differing entry differently (B: `loader.lua` index 30 by decompressed hash; C: a span inside `utils.lua` by raw-byte comparison of the packet-encoded archive). The two methods disagree on *which* entry carries the delta; both agree the live file is a third variant and that a PitLane hook exists. **Phase 2 — RESOLVED (E, 2026-12-04): only `loader.lua` differs (stock 1,380 lines vs live 1,347); B was right, C's raw-byte attribution to a `utils.lua` span was wrong. The live file carries the appended PitLane hook.** |
| `net::lobby::LobbyMng` as a contiguous string | **D — absent** | 0× in both exes; only mangled RTTI `.?AVLobbyMng@lobby@net@@`. D A04/E08 FAILED for the prior claim. |
| M01 name records: prior 127 | **B — 128 in the f6 table** | Substance verified; count differs by one, most likely a counting method (entry's own name at f4 is a 129th string). D G06 UNVERIFIED on the count. |
| M01 `.sbf` 7,491,934 / `mediterranean.sbf` 13,538,370 decoded bytes | **Neither confirmed** | D G05/F18 UNVERIFIED; B cannot confirm without the multi-segment decoder (§7). Prior sizes are not refuted, just unconfirmed. |
| M01 atlas 512×1024, mip 8 | **Unconfirmed** | D G07b UNVERIFIED; B §7.2: all 12 atlas entries are multi-segment, `vtbl` unreachable. |
| Havok pointer width / endianness / fixup ranges; TrackStudio collision offsets (`+0x10` shape, MOPP `+0x34`, mesh `+0xc0`) | **Phase 2 — partially resolved for `common.ga` (D)** | D G09b UNVERIFIED, G10 NOT-CHECKABLE-HERE. B verified only magic + section names (`__classnames__`/`__types__`/`__data__`, `hkClass`, `hkpPhysicsData`). See PHYSICS.md. **Phase 2 (2026-12-04):** the packfile section directory is derived from the files' own fixup tables (D, `packfile-parse.md`); rigid-body `+0x10` → shape and mesh `+0xc0` → subpart array are VERIFIED; MOPP `+0x34` is VERIFIED as the child-shape pointer offset but payload-dependent (buffalo's child is a ListShape, not a storage mesh). Level collision is still blocked by the multi-segment `scenes.ga` gap. See COLLISION.md §2.3. |
| PC texture DXT1/3/5 decoding + full mip-chain validator (prior Phase 4) | **Not re-verified here** | D H02 NOT-CHECKABLE-HERE (workbench source not supplied). B verified the `vtbl` footer (width/height/format) on 508 textures; pixel decoding is OPEN. See RENDERING.md. |
| `luaGoToMultiPlayer` routes to Options (prior, PC stock menu lines 243–244) | **Unconfirmed on PC; PS3 contradicts it** | C §8: PS3 routes it at line 193 to `self.multiplayer:goTo()`; PC `.ga` not decoded to line level, and the string is 0× in both PC exes (expected — Lua/SWF string). D F24 UNVERIFIED. |
| Function counts: prior 20,729 / 79,434 call refs / 9,525 strings | **Reconciled, not a disagreement** | A: 20,729 default functions (exact match), 59,319 call-graph *edges* (deduplicated pairs; 79,434 is raw refs, a different metric), REA string count 9,524 vs prior 9,525 (within 1; A's raw `strings` 26,046 uses a different method/min-length). (A §10; E §4.2.) |
| `0079d1f0` / `007a01f0` as "audio init" (prior) | **A — type-ID hash, not audio init** | A §6: `0079d1f0` returns a hash of `sound::Dummy` / `sound::engine::SoundBank` / `sound::IntrusiveDListItem` / `sound::IntrusiveDList` via `00640ac0`; `007a01f0` stores the same hash at `this+8`. Prior listed them only as "references SoundBank". |

Overall D tally (124 claims): 59 VERIFIED, 2 FAILED, 24 UNVERIFIED,
14 PENDING-GHIDRA, 25 NOT-CHECKABLE-HERE. Of the 14 PENDING-GHIDRA,
A's batch-2 run has since resolved the suspension scaling (C02b),
wheel stride/slip-angle (C03) and several loader/lobby items — those
are marked VERIFIED above with A as the source. The remaining
PENDING-GHIDRA items are folded into §11.

## Phase 2 note (2026-12-04)

TrackEngine Phase 2 (physics + collision) is complete; detail in
PHYSICS.md (Phase 2 addendum), COLLISION.md (new), PHASE2-SUMMARY.md
and `research/phase2/ws-*/WS-*-REPORT.md`.

- **Step chain (VERIFIED, A + C independently):** frame update
  `00426590` → fixed-timestep driver `00420370` (accumulator
  `005680e0`/`005680f0`, exact float equality) → per-substep hook
  `0041fe90` → step core `0056e520` (`"TtPhysics"`) + island/collision
  phase `0056e8c0`, at fixed 1/60 s substeps (`DAT_00964274`, bits
  `0x3c888889`). `004ac980` is NOT a step — a WaterRing
  deferred-destruction sweep (A, B, C, E agree). Worlds created by
  `0041ff60`/`004203f0` via hkpWorld ctor `00547a90`; physics init
  `00425c10` registers the 21 disabled collision-filter pairs.
- **Dispatcher (RESOLVED, A/B/C/E):** `00498810` directly calls eight
  handlers via `E8`; antenna `00495880` via `00497f60`. Prior D C04
  was wrong (scanned too narrow a range). Who calls the dispatcher
  is still OPEN.
- **Havok modules (VERIFIED, A):** Havok 6.1.0-r1, statically linked —
  hkBase, hkpPhysics, hkpVehicle, hkpMopp, hkSerialize/hkPackfile,
  hkVisualDebugger, hkpMultiThreadedSimulation, hkpWorldCinfo.
  Game code (`0x0040xxxx`–`0x004axxxx`, …) reaches Havok code
  (`0x0054xxxx`–`0x0056xxxx`, `0x005exxxx`) through thin wrappers.
  Packfile layout derived from fixups (D); MOPP offsets verified for
  `common.ga` (COLLISION.md §2.3). 69 Lua physics bindings + 93
  event-messenger slots inventoried (E); live-vs-stock `scripts.ga`
  delta resolved to `loader.lua` only (E).

## 11. Open questions

1. App-object vtables: what fills `*DAT_00a1e6c0` +0x30/+0x34 and
   `*DAT_00a1e6b8` +0x2c in `006c9cf0`? (A §9.)
2. `004745c0` init-chain callees (`00475b20` etc.) — subsystem init
   order and ownership. (A §9.)
3. `00426590` tail callees (`004121d0` etc.) — what runs after render
   each frame. (A §9.)
4. `0x0055c240` — the single decompiler timeout; unknown purpose.
5. The 5 largest functions (`008b71a0` 28,178 B; `0089f5f0` 28,115 B;
   `00899840` 23,837 B; `008b1410` 23,826 B; `008a6460` 23,812 B) —
   decompiled in batch-2, no string literals in their heads, each
   repeatedly calls `008aed00` ×11 and `008aed10` ×10; A calls them
   generated static-init/table functions, exact table purpose
   unresolved. (A §7/§9.) See CUT-CONTENT.md.
6. Multi-segment `.ga` continuation format (§7) — blocks full scene/
   texture/geometry payloads.
7. GEOM vertex/index/material layout after the PMCD name table (B §6).
8. Texture pixel data / `vtbl` `y` field / mip-chain completeness
   (B §7.2).
9. Havok packfile header + section directory (B §8).
   **Phase 2 — PARTIALLY RESOLVED:** section directory derived from
   the files' own fixup tables (D, `packfile-parse.md`; hkClass 48 B /
   hkClassMember 24 B); MOPP offsets verified for `common.ga`
   (COLLISION.md §2.3). Still open: MOPP bytecode decode,
   `offset.w` meaning, level collision (blocked by item 6).
10. `sound.bnk` / `sound.prj` layout (B §10.2).
11. jkGA directory tree / full paths, `.versions` contents, header
    u32@32, directory fields, `jkR` record fields, record f3/f5
    (B §13).
12. General allocator / heap manager identity; scratch-pad arena use.
13. `menu.ga` and `_addn001.ga` mounts in `004745c0` vs the supplied
    directory (which has no `menu.ga`); whether a full install has them.
14. Lobby: which code path constructs a live lobby and stores it into
    `LobbyMng+0x20` (see NETWORKING.md); the RPC send sink identity.
15. Live-vs-stock `scripts.ga` delta reconciliation (B vs C, §10).
    **Phase 2 — RESOLVED (E): only `loader.lua` differs; B was
    right, C's `utils.lua` attribution was wrong (see §10).**
16. Render/audio/input bodies beyond the init entry points (see
    RENDERING.md / AUDIO.md).
17. **(Phase 2)** Who calls dispatcher `00498810`, the init cluster
    (`004a9700`–`004aa540`) and constructor `004a93b0`; the
    SBF-record → TypifiedData deserialisation path.
18. **(Phase 2)** Step internals: exact Havok symbol of `0056e520`;
    which code advances the world `+0x14` accumulator; the
    accumulator exact-equality termination mechanism; manager
    `+0x2c/+0x30/+0x34` object identities; meaning of sim type 3;
    world #2 purpose; the `hkpWorld` vtable puzzle.
19. **(Phase 2)** Runtime consumers not located: drive/brake torque
    and gear shifting inside Havok's vehicle step; steering input →
    wheel angle; airborne-control application; mirror-array
    (`ctx+0x4f8`) consumer; surface→id resolver `00550e70`.
20. **(Phase 2)** MOPP bytecode decode; `offset.w` meaning;
    per-subpart material values; native Lua-event firers;
    controller-type enum 0/2/3; `00490050` ghost timer;
    `0043bed0` role; writer of record `+0x3c` (max boost).
21. **(Phase 2)** Vtable/listener wiring is INFERRED, not traced:
    `00496a30` registration, `vmrk` volume native wiring,
    level-mesh collision (`nav::CollisionSet`,
    `game::LevelMesh`).
