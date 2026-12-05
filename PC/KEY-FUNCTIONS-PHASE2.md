# Smash Cars (PC) — Key Functions

Workstream A, TrackEngine research. All addresses are VAs in the **unpacked**
exe (`SmashCars.exe.unpacked.exe`, SHA-256
`b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`,
image base `0x00400000`), decompiled with **Ghidra 11.4.2** (project
`ghidra_out/unpacked/project`, program `SmashCarsUnpacked`).
Full decompilation: `ghidra_out/unpacked/all/decompile.txt` (in progress at
time of writing — see status note at the end); the 44 priority functions are
in `ghidra_out/unpacked/decompile_priority.txt` (44/44 decompiled OK, 0 failed).

Confidence: **VERIFIED** = decompiled with Ghidra 11.4.2 in this workstream
and/or byte-checked with objdump; **INFERRED** = strong circumstantial
evidence (import caller, vtable slot, string) without a decompile read;
**OPEN** = prior-work claim not reproduced in our run, or a question the
evidence cannot settle. Prior-work citations (`research/prior-findings/…`)
are leads that were re-checked here; where they check out the fact is cited
to our own evidence first.

Names: Ghidra gives almost everything `FUN_xxxxxxxx` (no PDB, no symbols).
Renames below are descriptive labels, NOT recovered original names — the
original name is unknown unless stated. Do not treat a label as a symbol.

## 1. Entry / CRT startup

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x0081b789` | `entry` (PE entry point) | VERIFIED | `call ___security_init_cookie; jmp ___tmainCRTStartup` (Ghidra decompile + objdump). Entry RVA `0x41b789`. |
| `0x008321e0` | `___security_init_cookie` (VS2008 CRT) | VERIFIED | Ghidra FunctionID match, VS2008 Release. Seeds `DAT_009edc90` (LoadConfig SecurityCookie) from time/PID/TID/tick/QPC. |
| `0x0081b60b` | `___tmainCRTStartup` (VS2008 CRT) | VERIFIED | Ghidra FunctionID match. Heap/mt/IO init, `GetCommandLineA`, `__cinit`, then calls WinMain `FUN_008c8350(0x400000, 0, wincmdln, wShowWindow)`. |
| `0x008c8350` | `WinMain` (game) | VERIFIED (identity + body) | Sole callee pattern of `___tmainCRTStartup`'s WinMain call; sole caller is `0x0081b60b`. Body (43 bytes, decompiled in batch2): checks two pointers at `0x0091c34c`/`0x0091c32c`, increments a counter, then calls `thunk_FUN_006c9cf0` — WinMain immediately delegates to the main-loop driver `006c9cf0` (decompiled from the full all-mode export — see next row). |
| `0x006c9cf0` | Main-loop driver (WinMain's delegate) | VERIFIED | 25 lines, found in the full all-mode decompile: stores `GetModuleHandleA(NULL)` at `DAT_00a380e4+0x198`, sets state `0xb` at `+0x1a8`, app object = `FUN_007369b0()` (returns `DAT_00a6920c`), then virtual calls `(*DAT_00a1e6c0 + 0x30)(appObj)` (run), if nonzero `(*DAT_00a1e6b8 + 0x2c)()`, then `(*DAT_00a1e6c0 + 0x34)()`; returns 0 or 2. **The message loop is virtual-dispatch driven** — there is no classic `GetMessage`/`DispatchMessage` loop in this binary; the loop lives behind the app object's vtable (`DAT_00a1e6c0` = app singleton). Follow-ups: the vtables at `*DAT_00a1e6c0` (+0x30/+0x34) and `*DAT_00a1e6b8` (+0x2c). |
| `0x004745c0` | Game initialisation | VERIFIED | 1,457 bytes. `SteamAPI_Init()` — on failure: `OutputDebugStringA("SteamAPI_Init() failed\n")` + `MessageBoxA("Steam must be running to play this game (SteamAPI_Init() failed).", "Fatal Error")` — **Steam is mandatory**. Then subsystem inits (`00644070, 006d9e00, 006d7d00, 00474d40, …`), mounts archives `/geometry.ga`, `/geometry_addn001.ga`, `/scenes.ga`, `/scenes_addn001.ga`, `/menu.ga`, `/common.ga`, `/common_addn001.ga` (note `_addn001.ga` add-on variants and `/menu.ga`, also seen on PS3), calls `SteamApps()` vtable `+0x10` (game language), then a long init chain (`00475b20, 00473e60, 00473f00, 006cfae0, 006d7be0, 0064cd90, 0064ce10, 006d8f90, 00474030, 006cc220, 006c3d60, 00478470, 004785c0, 00478710, 00478d80, 004772f0, 00477880, 00475050, 00468020, 004698d0`, `sprintf("Map %s")`). |
| `0x00426590` | Main frame update (per-frame callback) | VERIFIED | 3,036 bytes, `__thiscall (this, float dt)`. Calls `SteamAPI_RunCallbacks()` first; frame-delta timing via `00692570()` (delta stored at `DAT_00b45f3c+8`); 64-bit time at `+0x1e14/+0x1e18`, frame dt at `+0x1e1c`; state machine at `+0x1e0c` (1→2 calls `00426320`); time-scale ("bullet_time": `FUN_0066e9b0("bullet_time", …)`, dt scaled at `+0x1dc0/+0x1dcc`); `"ScreenShotMaking"` config check; per-entity update loops over the `DAT_00a78ec8` array (stride `0x1c`, virtual `+0x28` update / `+0x1c`); physics step `004ac980`; Lua update `00676f00`; render `00424340`; `004121d0/00420370/0041b140/00408530/00412190/00412250/004901b0/00427ba0/00428330/004858d0/006688e0/00467240/00427ef0/004374a0/004244b0/0066be00` in the tail. |
| `0x0066d870` | D3D9 init | VERIFIED | `__fastcall`: zeroes fields, stores `GetCurrentThreadId()` at `+0x12`, `*this = Direct3DCreate9(0x20)` (SDK version 32). |
| `0x007508b0` | FMOD init | VERIFIED | 394 bytes: `FMOD_System_Create`; `getVersion` must exceed `0x41802`; `getNumDrivers` — zero drivers → `setOutput` (no-sound); else `getDriverCaps`, `setSpeakerMode`, `setDSPBufferSize(…, 0x400)` if caps&2, `getDriverInfo`, `"SigmaTel"` special case → `setSoftwareFormat(…, 48000, 5, …)`; `init(0, 100, NULL)`; on result `0x39` retries with `setSpeakerMode`. |
| `0x00726610` | DirectInput init | VERIFIED | `DirectInput8Create(hInstance, 0x800, IID, out, NULL)`; `RegisterWindowMessageA("CRSInputIMP")` — the input manager's window message (`CRS` = Creat Studios prefix). |
| `0x00692510` | Millisecond timer | VERIFIED | `QueryPerformanceCounter` via function pointer `DAT_00a1e760`; `(ticks * 1000) / frequency` via `__allmul`/`__aulldiv`. Called by 12 functions incl. loader stages and worker `00702520`. |
| `0x00651710` | Common-resource loader start | VERIFIED | Null path → return 5; constructs loader object (0xa68 bytes via placement-new `00640890`), calls `00701510` (load), checks `00701770` state (must be 0–2, else teardown + return). |
| `0x00651070` | Common-resource unload worker | VERIFIED | Null → 5; else `00702440` check, teardown on 0. |
| `0x00651190` | Loader state query | VERIFIED | Returns 0 (done: states 0/5/7), 1 (busy), 5 (state 8). |
| `0x006510e0` | Loader poll | VERIFIED | Delegates to worker `00702520`. |
| `0x00688f40` | Event/RPC method registrar | VERIFIED | Installs vtable `0093d088`, looks up `00731fe0(DAT_009b68b0)`, stores name hash via `00640ac0`, links into a list with a rotate-XOR hash. Used by the `004702c0` event table and the `00696280` RPC methods. |
| `0x00640ac0` | Type-name string hash | VERIFIED | `strlen` + `006ffda0` hash. Used by LevelMesh/SoundBank fixups and `00688f40`. |
| `0x00642200` | RTTI record lookup | VERIFIED | Binary search over table at `00a02050` (count `00a02048`, 8-byte entries); error string `"Requested rtti record not found in table -  %p"`. |
| `0x00640530` / `0x00640540` / `0x00640630` / `0x00640620` | Object-system helpers | VERIFIED | `00640530` returns constant 2; `00640540` is a type-table selector by index 1–9; `00640630` installs vtable `0093b6e4` and zeroes `+4`; `00640620` returns `*(this+4)`. Each called by ~2,617–2,620 functions — this resolves the "most-called" mystery in §7. |
| `0x00818945` | CRT `_atexit` | VERIFIED | Ghidra FunctionID match (VS2008/2010). Called by 2,602 functions. |

## 2. Scene / resource loading

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x00469c30` | `gm::LOADER` constructor | VERIFIED | Calls base ctor `006c5400`; zeroes `+0x4d4/+0x4d8/+0x4d9`; installs vtable `0096a514` (`*this = &PTR_FUN_0096a514`); calls `0046a230(0xa0, 1)`. Vtable slots confirmed in `.rdata`: `[00469c80, 00469f90, 00469cd0, 00469d50, 00469d60, 00469a30]`. |
| `0x00469cd0` | `gm::LOADER::LoadScene` (vtable `+0x08`) | VERIFIED (prologue + slot) | No Ghidra function record in this run (see §8) — objdump: `push edi; mov ecx,edi; cmp byte [edi+0x4d9],0; je …; xor al,al`. Prior doc: rejects if `+0x4d9` set, else records the two request args; a case-insensitive `Menu` prefix selects `MenuEntry`. Decompile pending (needs manual function creation). |
| `0x00469f90` | `gm::LOADER` update (vtable `+0x04`) | INFERRED | Vtable slot 1 of `0096a514`. No Ghidra function record in this run; prior doc: advances common-loader work, checks pending slots, clears saved request flag at `0046a021`, forwards to `006c5600`/`006c5c80`. Decompile pending. |
| `0x0062d730` | Lua `LOADER.LoadScene` wrapper | INFERRED | No Ghidra function record in this run; prior doc: marshals 2 Lua args, dispatches via receiver vtable `+0x08` (`00469cd0`), pushes bool result. Objump prologue checked in earlier pass. Decompile pending. |
| `0x006c5600` | Scene-loader stage function | VERIFIED | `if (*(int*)(this+0x38c)==0) { *(this+0x38c)=2; memset(this+0x3c,0,0x241); copy entry-name (default "LevelEntry") to +0x13c; copy path to +0x3c; … return 1; }`. Confirms prior "stages accepted work in state 2". |
| `0x006c56b0` | Loader stage machine A | VERIFIED | Switch on stage `this[0xe2]`; case `0x11`: `sprintf("Loading file %s...", this+0xf)` after `00649080`; case `0x38`: load-time measurement `_DAT_00a381e8 = ticks * DAT_0091cd00 * DAT_00934e48`; virtual calls through vtable slots `+0x14…+0x48`; `006510e0(100000)` waits in cases `0x1c/0x1f`. Stack cookie checked. |
| `0x006c59d0` | Loader stage machine B | VERIFIED | Case 0 branches on empty path (vtable `+0x78` vs `+0x74`); case `0x1f` polls `006510e0(100000)` in a loop; case `0x1c` calls `006c5150` + `00641b00`. |
| `0x006c5c80` | Loader update dispatcher | VERIFIED | State `this[0xe3]`: 0 → poll `006510e0(100000)` (calls vtable `+8` on result 5); 1 → `006c56b0`; 2 → `006c59d0`. |
| `0x0062d7b0` | Lua `ForceUnloader` wrapper | VERIFIED | `uVar1 = (**(code **)(*(int *)*puVar2 + 0x18))(); push bool; return 1`. |
| `0x0062dab0` | Lua `GetSBFLoader` wrapper | INFERRED | No Ghidra function record in this run; prior doc: reads active-loader field `+0x38` via `006c5140`, nil if null. Decompile pending. |
| `0x0040aa50` | Common-resource `load` worker | VERIFIED | Scans 64 slots (stride 8) for status `0x101`/`0x201` (`if (0x3f < uVar2) return`); calls `FUN_00651710(param_2,0,0,0)`; stores `0x201` if result==5 else `0x1010`. Exact match to prior doc. |
| `0x0040aaa0` | Common-resource `loadNow` worker | VERIFIED | Same slot scan; result 5 → store `0x201`, return 0; else store `0x1010`, poll `0040ad70()` until state ≠ `0x1010`, return `state==0x401`. |
| `0x0040ab20` | Common-resource `unload` worker | VERIFIED | Scans slots for `0x401`; compares slot name (via `00651680`) with arg by inline strcmp; on match calls `00651070()`, marks slot `0x2010`. |
| `0x0040aba0` | Common-resource `unloadAll` worker | VERIFIED | Teardown calls `004261b0`, `00652a40` (if `DAT_00a78e18`), `0044e270` (if `DAT_00a78e20`); all `0x401` slots → `00651070()` + `0x2010`. |
| `0x0040ad70` | Common-resource poll | VERIFIED | `FUN_00651190()` result: 0 → `0x1010`→`0x401` with virtual notify `+0xd4`, `0x2010`→`0x101` with notify `+0xd8`; 1/2 → `006510e0(100000)`; 5 → store `0x201`. Exact match to prior doc. |
| `0x00622b00` | Lua common `load` wrapper | VERIFIED | Thin wrapper: Lua arg → `0040aa50`; returns 0 values. |
| `0x00622b50` | Lua common `loadNow` wrapper | VERIFIED | Thin wrapper: Lua arg → `0040aaa0`; pushes bool; returns 1 value. |
| `0x00622bb0` | Lua common `unload` wrapper | VERIFIED | Thin wrapper: Lua arg → `0040ab20`; returns 0 values. |
| `0x00622c00` | Lua common `unloadAll` wrapper | INFERRED | No Ghidra function record in this run; prior doc: teardown + all `0x401` slots to `0x2010`. Decompile pending. |
| `0x00651710` | Loader start (called by `0040aa50`/`0040aaa0`) | INFERRED | Called by 4 functions: `0040aa50`, `0040aaa0`, `004310f0`, `00757f30`. Body not yet read. |
| `0x00423880` | `game::LevelMesh` fixup | VERIFIED | Calls `00640ac0("game::LevelMesh")` → `00642200` (type-id registry); relocates relative pointers at object `+0x20/+0x24/+0x98/+0x9c/+0xa0` with the `((u & 0xc0000000)*2 | u) + base` fixup pattern. Called `004237d0` (LevelMeshLayer fixup) 7× first. |
| `0x004237d0` | `game::LevelMeshLayer` fixup | VERIFIED | Same registry pattern for `"game::LevelMeshLayer"`; lazy-init guard on `DAT_00b45e70`. |
| `0x00429000` | Texture path helper | VERIFIED | Builds `"Textures/"` prefix (inline strlen loop + `0042b8e0(this+0x60, "Textures/", len)`). |

## 3. Lua binding registration

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x006ece70` | Shared Lua registration helper | VERIFIED | `0067bbf0(L, func, 0); ref = 006ee000(L, 0xffffd8f0); 0067bae0(L, name, namelen); 0067bdc0(…); 0067bfa0(L, 0xfffffffd); return ref`. Called by every `0061xxxx` registration function. |
| `0x0061e590` | Lobby Lua registration | VERIFIED | Registers **two** namespaces via `006ece70`: `SimplePagingLobby` — `searchRandomRooms`→`0061cdc0`, `searchRooms`→`0061ce70`, `joinRoom`→`0061cf40`, `createAndJoinRoom`→`0061cfa0`, `leaveRoom`→`0061d070`, `sendRoomMessage`→`0061d0b0`, `startAutomaticConnexion`→`0061d100`, `abortAutomaticConnexion`→`0061d170`, `setBasicAttributes`→`0061d190`, `startSendInvitation`→`0061d200`, `startRecvInvitation`→`0061d280`, `getPendingInvitationsNum`→`0061d2c0`, `masterConnectionIsValid`→`0061d310`, `getFoundRoomsCount`→`0061d340`, `getFoundRoom`→`0061e3f0`, `cleanFoundRooms`→`0061d3c0`, `cleanFoundRoomsAll`→`0061d420`, `getConnexionId`→`0061d440`, plus `extMaxPlayers/extNumPlayers/extIsOpened/extIsLocalUserOwner/extOwnerName/intMemberName/intLocalUserName/extCustomAttribute/unlock`; `LobbyMng` — `activate`→`0061da90`, `deactivate`→`0061dab0`, `instance`→`0061e4c0`, `psnIsOnline`→`0061dad0`, `psnStartConnect`→`0061db00`, `enableVoiceChat`→`0061db20`, `setVoiceChatVolume`→`0061db60`, `setVoiceChatBitrate`→`0061dba0`, `passConnexionsToManager`→`0061dbf0`, `activeLobby`→`0061e520`, `translateToUtf8`→`0061dc40`, and PSN wrappers `sceNpManagerGetContentRatingFlag_isRestricted/userAge`, `sceNpManagerGetAccountAge/Region`, `sceNpManagerGetChatRestrictionFlag`. **Note:** PS3 `sceNpManager*` names survive in the PC build. |
| `0x0061c7d0` | `sc2net` Lua registration | VERIFIED | Registers `sc2net.Manager` with `instance`→`0061c770`, `associateNames`→`0061c5a0`; sets `__index`→`0061c620`. |
| `0x0061da90` | Lua `activate` wrapper | INFERRED | No Ghidra function record in this run (address-taken only, referenced as `&LAB_0061da90` by `0061e590`); prior doc: dispatches to `00433ea0`, call confirmed at `0061daa1` by direct disassembly in prior work. Objump prologue checked here (`mov eax,[esp+4]; push 1; push eax; call 0x67adc0…`). Decompile pending. |
| `0x0061e520` | Lua `activeLobby` wrapper | VERIFIED | Calls `00433f60()`; if non-null wraps the pointer (registry `DAT_009b2a4c`) and returns 1 value, else pushes nil (`0067ba80`) and returns 1. |
| `0x0061e4c0` | Lua `LobbyMng.instance` wrapper | VERIFIED (prologue) | No Ghidra function record in this run; objdump: `mov edi,[0xb461dc]; test edi,edi; je …` — reads the manager singleton global. Decompile pending. |
| `0x004702c0` | Game-event handler-table init | VERIFIED | Installs vtable `0096ba74`; registers event names via `00688f40` with handler code addresses: `onDeviceLost`→`00484400`, `onDeviceRestored`→`00484590`, `onNpScoreContextInitFinished`→`00484a00`, `onNpScoreInitFinished`, `onNpScoreLocalUpdated`→`00484680`, `onNpScoreLocalSubmitted`→`004848a0`, `onNpScoreTableUpdated`→`00484a80`, `onNpTusWriteFinished`→`004848f0`, `onNpTusReadFinished`→`00484ad0`, `onAllMachinesAreLoaded`→`004844e0`, `onLobbyDeactivated`→`004846b0`, `onPSNConnect`→`00484510`, `onMPGameInitAndStartGame`→`00484700`, `onNetworkDisconnect`→`004846c0`, `onSystemMenuOpen`→`00484480`, `onSystemMenuClose`→`00484600`, … (904-byte function, table continues past the excerpt read). |

## 4. Multiplayer / lobby (native)

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x0047bdf0` | LobbyMng singleton init | VERIFIED | If `DAT_00b461dc==0`: allocate via `0046f8e0`, placement-construct `00640890(0x38, …)`, then `DAT_00b461dc = FUN_00433f70()`; calls `00480280()`. |
| `0x00433f70` | LobbyMng init (vtable install + pool) | VERIFIED | Calls `006469b0(0x4d2, DAT_00a0a100)`; `*this = &PTR_FUN_00966f1c` (vtable — first entries `00433fe0`, `00433ed0` read from `.rdata`); zeroes `+0x1c…+0x27`; `+0x28 = 0x100000`; creates `"lobby pool"` (`0069ab50`, 0x100000 bytes). |
| `0x00433ea0` | LobbyMng `activate` target | VERIFIED | Exact 4 instructions: `xor eax,eax; mov [ecx+0x34],al; mov [ecx+0x20],eax; ret` — clears active-lobby pointer (`+0x20`) and a flag byte (`+0x34`). |
| `0x00433f60` | LobbyMng `activeLobby` accessor | VERIFIED | `mov eax,[ecx+0x20]; ret`. |
| `0x004341e0` | Lobby game-data/timeSync setup | VERIFIED | 1,405-byte function; registers a `"gameData"` object (`00698370`) and a `"timeSync"` entry (virtual call `+0x10`); uses the `00697xxx/00698xxx/00699xxx` serialisation helpers; stack-cookie checked. |
| `0x00696030` | `createAndJoinRoom` RPC | VERIFIED | Atomic request-id alloc at `this+0x20eb` (`lock xadd`); virtual readiness check `(*this+8)()`; if ready → `00694460(reqId&0xffff, 0, …)`; else queue via `00694f60(reqId&0xffff, this+0x2092, args…, &PTR_PTR_009b68c0, &DAT_00a1e4f4)`. Returns request id. |
| `0x00695ec0` | `joinRoom` RPC | VERIFIED | Calls virtual `(*param_2+0x14)()` first, then same request-id + readiness pattern; ready → `00694460`; else `00694e50`. |
| `0x00695d50` | `searchRandomRooms` RPC | VERIFIED | Same pattern **plus** per-bucket critical section: `EnterCriticalSection(this[0x20ed] + (param&0xff)*0x21c)` around `00692d70()`, then `LeaveCriticalSection`; ready → `00694300`; else `00694ae0`. |
| `0x00695e00` | `searchRooms` RPC | VERIFIED | Same as `00695d50` with 5 args; else-branch queues via `00694c60`. |
| `0x00696280` | `SimplePagingLobby` constructor | VERIFIED | 1,174 bytes. Logs `"net::sp-lobby"`; installs vtables at `+0` (`0093ddfc`) and `+0x38`; creates **two** `CreateSemaphoreA(0,0,0x400)` semaphores with 0x4000-byte buffers at `+0x1014/+0x2020`; registers RPC methods `do_close`→`00692f50`, `do_searchRandomRooms`→`00693b00`, `do_searchRooms`→`00693b30`, `do_joinRoom`→`00693b50`, `do_createAndJoinRoom`→`00693b70` via `00688f40`. |
| `0x00966f1c` | `LobbyMng` vtable (data) | VERIFIED | `.rdata` dwords: `[00433fe0, 00433ed0, …]` — first two entries are code; slot 1 (`00433ed0`) is the virtual the prior doc ties to the active-lobby read. |
| `0x00b461dc` | LobbyMng singleton global (data) | VERIFIED | Read by `0061e4c0` (`mov edi,[0xb461dc]`); written by `0047bdf0`. |

### Open lobby questions (carried over + extended)

- **No caller for `00696280`**: our call graph (59,290 edges) has **zero** callers
  for the `SimplePagingLobby` constructor, and zero for its RPC handlers
  `00693b00/00693b30/00693b50/00693b70` — same result as the prior workbench.
  Batch-2 showed the four handler addresses are **virtual-dispatch stubs**,
  not fixed jmp thunks: each does `(*(code**)(*param_1 + 0x20/0x24/0x28/
  0x2c))()` (Ghidra: "Treating indirect jump as call") — i.e.
  `do_searchRandomRooms` = vtable slot `+0x20`, `do_searchRooms` = `+0x24`,
  `do_joinRoom` = `+0x28`, `do_createAndJoinRoom` = `+0x2c`. The real
  implementations are whatever concrete class's vtable fills those slots —
  which is why no direct callers exist in the call graph. The concrete lobby
  type is reachable only through the method table / factory indirection
  Ghidra cannot see, or through placement-new. Unresolved: which code path
  constructs a live lobby and stores it into `LobbyMng+0x20`.
  (Prior doc also found no `E8/E9` relative call/jump and no literal address
  copy in the scanned sections; computed targets not excluded.)
- **No nonzero store to `LobbyMng+0x20` found** in the inspected code: ctor
  zeroes it, `00433ea0` zeroes it, destructor-adjacent code clears it. A
  live lobby would need a store this analysis has not located.
- Transport — **partially resolved by batch-2**: the RPC queue functions
  (`00694ae0/00694c60/00694e50/00694f60`) build wire packets with explicit
  byte-swapping (16-bit `reqId << 8 | reqId >> 8`, 32-bit bswap-style field
  swaps) and dispatch through a virtual send (`(*table+4)(…)`); the
  immediate paths (`00694300/00694460`) send without queueing when the
  readiness check `(*this+8)()` passes. What is still unresolved: the
  identity of the send sink (which socket/Steam call the virtual `+4`
  resolves to), the full packet layout beyond the swapped header fields,
  and the receive path. The `00694xxx` functions' `param_6`/`param_8`
  table argument is the next trace target. The Havok VDB server also uses
  sockets, so a WS2_32 call site is not by itself lobby evidence.
- **REA cross-check (Ghidra 12.2, 2026-12-04) — new RPC evidence:** `rea
  search "searchRandomRooms"` found the mangled RTTI names
  `.?AVRpcMethod__do_searchRandomRooms_269@SimplePagingLobby@lobby@net@@`
  at `0x9b8018` and
  `.?AV?$Method5@VRpcMethod__do_searchRandomRooms_269@SimplePagingLobby@
  lobby@net@@V234@GV?$RawPointer@UListenerWrapper@SimplePagingLobby@lobby@
  net@@@rpc@4@EIPBD@rpc@net@@` at `0x9b7910` — i.e. the RPC method is a
  `Method5<VRpcMethod__do_searchRandomRooms_269@…>` template instantiation
  in namespace `net::lobby::SimplePagingLobby` / `rpc::net`. The `_269`
  suffix is a method-id/hash. This confirms the RPC dispatch layer is
  template-generated, which explains why the concrete handlers are only
  reachable through vtables/method tables. REA also confirmed
  `0x433ea0`'s body and its sole xref `0x61daa1` (inside the `activate`
  Lua wrapper `0061da90`).

## 4b. Lobby RPC serialisation (batch-2, NEW vs prior work)

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x00694ae0` | RPC queue, searchRandomRooms path | VERIFIED | Serialises `u16 reqId` byte-swapped, a `u32`, a `u8`, a byte-swapped `u32` into a packet buffer (`00688fe0/00688cc0/00689000` helpers), then virtual send `(*table+4)`. |
| `0x00694c60` | RPC queue, searchRooms path | VERIFIED | Same pattern with two byte-swapped `u32` args. |
| `0x00694e50` | RPC queue, joinRoom path | VERIFIED | Serialises reqId + 2 dwords. |
| `0x00694f60` | RPC queue, createAndJoinRoom path | VERIFIED | Serialises reqId + swapped `u32` + 3 bytes. |
| `0x00694300` | RPC immediate path (search) | VERIFIED | Sends without queueing when ready. |
| `0x00694460` | RPC immediate path (join/create) | VERIFIED | Sends without queueing when ready. |
| `0x00692d70` | RPC readiness/lookup helper | VERIFIED | Called under the per-bucket critical section in `00695d50/00695e00`. |

## 5. Vehicle physics (Havok vehicle)

Float constants read from `.rdata` (VERIFIED): `DAT_0096312c` = 1.0f
(`0x3f800000`), `DAT_0096fd30` = 50.0f (spring-strength fallback),
`DAT_0096322c` = 3.0f (damping fallback), `DAT_0096fcf0` = 0.017453292f
(`0x3c8efa35` = float32(π/180), degree→radian), `DAT_00963198` = 2.0f
(friction multiplier), `DAT_00963240` = 0.8f, `DAT_0096fcb4` = −1.0f,
`DAT_0096e91c` = 0.0f.

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x00498810` | Vehicle property dispatcher | VERIFIED | Name dispatch by inline strcmp + `sscanf`: `"scale"` (`"f!%f"`, recompute ratio `1.0/old`, call `00493920`, `004954a0`, `00495780`, `00421870`); `"chassisMass"` (`"f!%f"`, `00541770(1.0/mass)`, `00499ac0`, virtual `+0xc`); 3-vector (`"3!%f %f %f"`, scaled, `00541de0`); scalar store at `*(ctx+0x34)+0x40`; else tries wheel `00498cb0`, suspension `00498e70`, then `00499120/004993e0/00499550/00499790/00499990/00497f60`; returns 1 handled / 0 not. |
| `0x00498e70` | Suspension property handler | VERIFIED | Reads ctx `+0x1c/+0x34`; walks signed-byte wheel count at `+0x20`, matches selector at wheel-record `+0x24` (stride `0x28`); `axlesHardPointsY` → `local*scale` into 0x30-stride array `+4`; `axlesSuspensionLengths` → `local*scale` at `+0x20`; `axlesSpringsStrength` → `local/scale` into 0xc-stride array; `axlesSpringsDampingCompressionRelaxation` → parses the **same** `sscanf("f!%f")` source **twice**, stores `(1.0/scale)*value` at `+4` and `+8` — i.e. no separate authored compression/relaxation values. Confirms prior doc including the `1.0/scale`-vs-`/scale` float-bit distinction. |
| `0x00498cb0` | Wheel property handler | VERIFIED | `wheelsFriction`: store at record `+0xc`, and `+0x14 = value * 2.0f`; `wheelsSlipAngle`: store at `+0x18 = value * (π/180)` (degrees→radians); other names via matcher `0040b0a0` → stores at `+0x10`, `*(ctx+0x70)`, or via `004863b0` → `+0x80`. |
| `0x00493920` | Vehicle scale update | VERIFIED | `FUN_004216f0(ratio)`; spatial fields (0x30-stride: `+0x0…+0xc`, `+0x20`) × ratio; spring fields (0xc-stride: `+0,+4,+8`) × `1.0/ratio`. |
| `0x004aa200` | Vehicle spring-record init | VERIFIED | `006e7450("scale", &1.0f)`; per-wheel: `006e7450("axlesSpringsStrength")` fallback 50.0f, `006e7450("axlesSpringsDampingCompressionRelaxation")` fallback 3.0f; stores `strength/scale`, `damping/scale` in **both** damping fields; copies spatial values from 0x50-stride source (`+0x28/+0x30/+0x34/+0x38/+0x3c`) to 0x30-stride dest (`+0x20/+0x0/+0x4/+0x8/+0xc`); inits trailing fields with −1.0f. |
| `0x006e7450` | Named property lookup (+endian swap) | VERIFIED | Calls `006e7020(name, out, selector)`; if `param_4==1` byte-reverses the 4-byte result (BE/LE swap). |
| `0x007c3f40` | Property record reader | VERIFIED | Bounds: index `0xffffffff` → only if count (`+0x84`) is −1, else index must be ≤ `0x400` and < count; returns `*(record+0x8c+4*index)`, 1 ok / 0 fail. Exact match to prior doc. |
| `0x0040b0a0` | Property-name matcher helper | INFERRED | Called by 14 functions, all vehicle-property handlers (`00495880, 00497f60, 00498810, 00498cb0, 00498e70, 00499120, 004993e0, 00499550, …`). Body not yet read. |
| `0x00499120` | Vehicle property handler — chassis inertia | VERIFIED | Parses `"chassisUnitInertiaRoll"` / `"chassisUnitInertiaPitch"` (`sscanf "f!%f"` scalars) via matcher `0040b0a0`; calls `004863b0`, `00499a90`, `00499ac0`. |
| `0x004993e0` | Vehicle property handler — torque/gear ratios | VERIFIED | Parses `"wheelsTorqueRatios"` / `"gearsRatios"` via matcher `0040b0a0`. |
| `0x00499550` | Vehicle property handler — RPM limits | VERIFIED | Parses `"minRPM"` / `"maxRPM"` (`sscanf "f!%f"`) via matcher `0040b0a0`; calls `0048c680`. |
| `0x00499790` | Vehicle property handler — wheel mass / braking | VERIFIED | Parses `"wheelsMasses"` / `"maxBreakingTorque"` via matcher `0040b0a0`. |
| `0x00499990` | Vehicle property handler — spin damping | VERIFIED | Parses `"normalSpinDamping"` / `"collisionSpinDamping"` via matcher `0040b0a0`. |
| `0x00497f60` | Vehicle property handler — jump / boost | VERIFIED | Largest handler (2,218 bytes): parses `"jumpSpeed"` / `"boostTorqueFactor"`; calls handler `00495880`. |
| `0x00495880` | Vehicle property handler — antenna | VERIFIED | Parses `"antennaStrength"` / `"antennaDamping"` via matcher `0040b0a0`. |

All seven handlers share the dispatcher's pattern: name match via
`0040b0a0`, scalar/list parse via `sscanf("f!%f")` (or `"3!%f %f %f"`),
store into the vehicle parameter record. Together with `00498e70`/
`00498cb0` they cover the vehicle-tuning surface the prior workbench
documented (`data/vehicle-parameters.json` was not supplied, so these
property names are the ground truth for TrackEngine's vehicle data).

### 5b. Threading / async I/O (batch-2, NEW vs prior work)

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x004d1a90` | Generic thread-spawn helper | VERIFIED | `CreateThread(start, param, stackSize)`; stores handle at `*param_1`; on success calls `004d1a00(param_3, param_4)`; returns 1 on failure. |
| `0x00691f00` | Locked one-shot thread launcher | VERIFIED | Atomic flag at `+0xc` (LOCK/UNLOCK); `CreateThread(FUN_00691eb0, this+4, stackSize +0x10, CREATE_SUSPENDED)`; `SetThreadPriority(+0x14)`; `ResumeThread`. |
| `0x007514e0` | Async-loader worker object init | VERIFIED | Installs vtable `00948f40`, normalises a base path (appends `'/'` if missing), `CreateSemaphoreA(0, 0, maxCount)`. |
| `0x007b25f0` | Subsystem object init | INFERRED | Installs vtables `0094ec00`/`0094ebdc`…, calls `00697160`, `0073d610`, `007a3ca0`; exact subsystem unresolved. |
| `0x007f8fe0` | Async file reader open | VERIFIED | `CreateFileA(GENERIC_READ, OPEN_EXISTING, FILE_FLAG_OVERLAPPED)`; spawns reader thread `FUN_007f8e10`; error codes 1/2/8. |
| `0x007f90d0` | Async file writer open | VERIFIED | `CreateFileA(GENERIC_WRITE, CREATE_ALWAYS, FILE_FLAG_OVERLAPPED)`; spawns writer thread `FUN_007f8e10`; error codes 1/2/8. |
| `0x00702820` | Texture creation | VERIFIED | `D3DXCreateTexture(*DAT_00a78e68` [IDirect3DDevice9*]`, width u16@+4, height u16@+6, mipLevels byte@+0x11, usage 0, format…)`; 771 bytes, two branches on flag at `+0x10`. Sole caller of the `D3DXCreateTexture` thunk. |

## 6. Rendering / audio / input (import-anchored)

These are anchored by being the **sole caller** of an import thunk in our
call graph. The first six rows below were **decompiled in batch-2** and are
now VERIFIED — see the headline table in §1 for their bodies.

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x0066d870` | D3D9 init (calls `Direct3DCreate9`) | VERIFIED | Only caller of `Direct3DCreate9` thunk `0x0071c05a`; decompiled in batch-2 — `Direct3DCreate9(0x20)`, stores `IDirect3D9*`. |
| `0x00702820` | Texture creation (calls `D3DXCreateTexture`) | VERIFIED | Only caller of `D3DXCreateTexture` thunk `0x00771c32`; decompiled in batch-2 — see §5b. |
| `0x007508b0` | FMOD init (calls `FMOD_System_Create`) | VERIFIED | Only caller of `FMOD_System_Create` thunk `0x007b7aa0`; decompiled in batch-2 — version check `> 0x41802`, no-drivers → NOSOUND, `SigmaTel` special case, `init(0, 100, NULL)`, retry on `0x39`. |
| `0x00726610` | DirectInput init (calls `DirectInput8Create`) | VERIFIED | Only caller of `DirectInput8Create` thunk `0x007a46ba`; decompiled in batch-2 — `DirectInput8Create(hInst, 0x800, …)`, `RegisterWindowMessageA("CRSInputIMP")`. |
| `0x004745c0` | Steam init path (calls `SteamAPI_Init`) | VERIFIED | Caller of `SteamAPI_Init`; decompiled in batch-2 — see §1. |
| `0x00426590` | Steam callbacks pump (calls `SteamAPI_RunCallbacks`) | VERIFIED | Caller of `SteamAPI_RunCallbacks`; decompiled in batch-2 — see §1. |
| `0x006921e0` | Timer (calls `timeGetTime`) | VERIFIED | Caller of `timeGetTime`; decompiled in batch-2 — 9-byte wrapper (`return timeGetTime()`). |
| `0x00692510` | Millisecond timer (`QueryPerformanceCounter`-based) | VERIFIED | Called by 12 functions incl. loader stages `006c56b0/006c59d0` and worker `00702520`; decompiled in batch-2 — `(ticks * 1000) / frequency` via `__allmul`/`__aulldiv`. |
| `0x0079d1f0` | **CORRECTION:** type-ID hash, NOT audio init | VERIFIED | Returns `hash("sound::Dummy", "sound::engine::SoundBank", "sound::IntrusiveDListItem", "sound::IntrusiveDList")` = `iVar4 + (iVar3 + iVar2*3 + iVar1*0x11)*3` via `00640ac0` lookups. Prior doc listed it only as "references SoundBank" — the purpose is a serialiser type hash. |
| `0x007a01f0` | Type-registry entry init (same hash) | VERIFIED | Lazy-init guard on `DAT_00a6c99c`; stores the same type hash at `this+8`, `param_2` at `this+0xc`. |

### Rendering evidence from strings (no decompile yet — INFERRED subsystem shape)

- Post-processing: `StencilShadowDirectional/Point/FullScreenQuad`,
  `ShadowDebugRender`, `3shadowMap`, `TEX_REFLECTION`, `TEX_REFRACTION`,
  `Radial_Blur`, `Blur_1`…`Blur_6`, `RadialBlurFast_Compose/Blur`, `Bloom`,
  `fullBlur`, `blurAfterBloom`, `compose radial blur`, `reflection blur`,
  `reflections`, `refractions`, `shadows`, `RenderTarget`,
  `setForceScreenBlur`, `game::static_shadows::ShadowGrid`,
  `StaticShadowsExporter/Importer`.
- Shaders are **precompiled**: 15+ embedded `Microsoft (R) HLSL Shader
  Compiler 9.29.952.3111` stamps; no `D3DXCompileShader`/`D3DXCreateEffect`
  imports; `d:/sc2/shaderspec.xml`; `gfx::HWShader/HWShaderImpl/
  HwShaderDependancy/HwShaderDebugInfo`; Cg source path for
  `ScreenAlignedParticleShader.cg`.
- Water: `play_splash_in_water`, `Water_Splash`, `waterRing`,
  `game::WaterData`, `WaterQuality` setting.
- Camera: `game::VehicleDefaultCameraData` (456 bytes per typesTable) with
  `SpeedDependentParams`/`ShakingParams`, `game_camera`, `anim_camera`,
  `playAnimCamera`, `winnerCamera*`/`startCamera*` params.
- Particles: `part::ParticleSystem`, `ScreenAlignedParticle`,
  `game::sparks::SparksSettings` (`SparkVelocity`, `MaxSparksOnCollision`),
  per-wheel/per-surface dust (`Car_Dust_Water_*`, `Car_Dust_WetSand_*`),
  `skid_energy_density`.
- Quality settings (from `config.crs` CSRC records): `VsyncQuality`,
  `TexturesQuality`, `Aspect`, `AnisotropyQuality`, `AntialiasingQuality`,
  `PostprocessQuality`, `ParticlesQuality`, `WaterQuality`, `ShadowsQuality`.

## 7. Large / heavily-called functions (unresolved — for follow-up)

| Address | Size | Note |
|---|---|---|
| `0x008b71a0` | 28,178 | Largest function in the binary. Purpose unresolved. |
| `0x0089f5f0` | 28,115 | 2nd largest. Purpose unresolved. |
| `0x00899840` | 23,837 | Purpose unresolved. |
| `0x008b1410` | 23,826 | Purpose unresolved. |
| `0x008a6460` | 23,812 | Purpose unresolved. |
| `0x0088baf0` | 16,086 | Purpose unresolved. |
| `0x00614540` | 12,084 | Purpose unresolved. |
| `0x00557120` | 12,008 | Purpose unresolved. |
| `0x00640530` / `0x00640540` / `0x00640630` / `0x00640620` | — | Each called by ~2,620 functions — likely tiny CRT/mem helpers (check in batch-2 decompile). |
| `0x00818945` | — | Called by 2,602 functions — likely a CRT helper (`__security_check_cookie` candidate or similar). |

## 8. Ghidra coverage gaps in THIS run (method note — RESOLVED for the 7 known cases)

Ghidra 11.4.2's default analysis created **no function record** for 7
addresses that prior work (Ghidra 12.2) treated as functions and that objdump
shows as real code: `0061da90`, `0061e4c0`, `0062d730`, `00469cd0`,
`00469f90`, `0062dab0`, `00622c00`. Each falls in a gap between Ghidra
functions (e.g. `00469cd0` is 10 bytes after `FUN_00469cb0` ends). They are
reached only via function pointers (Lua registration tables, vtables), which
this analysis did not follow. **Resolved in batch-2**: all 7 were created
manually with `createFunction` and decompiled 7/7 OK (see
`ghidra_out/unpacked/batch2/`); the 4 RPC-handler addresses `00693b00/
00693b30/00693b50/00693b70` were likewise created (each a 5-byte virtual-dispatch stub — see §4).
The project now holds 20,740 functions (20,729 + 11 created). The function
count 20,729 quoted elsewhere in this report is the **default-analysis**
count, matching the prior workbench exactly; the +11 are manual additions.
(The prior workbench also reported 20,729 — the same default-analysis count.)

## 9. Batch-2 decompile targets (DONE — see batch2/)

Batch-2 ran: 62 addresses, 62 decompiled OK, 0 failed (`batch2_summary.txt`).
WinMain `008c8350`; D3D init `0066d870`; FMOD init `007508b0`; DirectInput
init `00726610`; texture `00702820`; Steam `004745c0`/`00426590`; timer
`006921e0`; CreateThread callers `004d1a90/00691f00/007514e0/007b25f0/
007f8fe0/007f90d0` (decompiled, not yet summarised — see
`decompile_batch2.txt`); helpers `00640530/00640540/00640630/00640620/00818945`;
largest `008b71a0/0089f5f0/00899840/008b1410/008a6460` (decompiled; no string
literals in their heads; each repeatedly calls `008aed00` ×11 and `008aed10`
×10 — generated static-init/table functions, exact table purpose unresolved);
RPC queue `00694ae0/00694c60/00694e50/00694f60/00694300/00694460/00692d70`;
name matcher `0040b0a0`; loader start `00651710`; `00651070/00651190/
006510e0/00692510/00688f40/00640ac0/00642200/0046a230/006c5400/006c5140/
006c5510`; RPC handlers `00693b00/00693b30/00693b50/00693b70`; the 7 missed
addresses above; vehicle handlers
`00499120/004993e0/00499550/00499790/00499990/00497f60/00495880` (decompiled,
bodies not yet summarised).

Remaining follow-ups (not yet decompiled/read): the `00694xxx` send-sink
table; the real implementations behind the `00693b00…` virtual-dispatch stubs
(vtable slots +0x20/+0x24/+0x28/+0x2c); the `00426590` tail callees
(`004121d0`, `00420370`, `0041b140`, `00408530`, `00412190`, `00412250`,
`004901b0`, `00427ba0`, `00428330`, `004858d0`, `006688e0`, `00467240`,
`00427ef0`, `004374a0`, `004244b0`, `0066be00`, `006695d0`); the `004745c0`
init-chain callees; the 5 large functions' table purpose; `0055c240` (the
single decompiler timeout in the full run); the `006c9cf0` follow-ups — the
app-object vtables at `*DAT_00a1e6c0` (+0x30/+0x34) and `*DAT_00a1e6b8`
(+0x2c). (`007369b0` resolved: app-object accessor, returns `DAT_00a6920c`.)

## 10. Status note (updated 2026-12-04)

- Full decompile: **done** — 20,605 OK / 1 fail (`0x0055c240`, 60 s timeout) /
  123 thunks skipped (`ghidra_out/unpacked/all/export_summary.txt`).
- Batch-2: **done** — 62/62 OK, 11 functions created
  (`ghidra_out/unpacked/batch2/batch2_summary.txt`).
- Lists refresh: **done** (after batch-2) — `functions.tsv`/`callgraph.csv`/
  `import_callers.tsv` now reflect 20,740 functions / 59,319 edges.
- Packed-exe Ghidra run: **done** — 7 functions, all in `.bind`
  (`ghidra_out/packed/README.md`).
- FUNCTION-MAP.csv: **rebuilt** — 20,740 rows, VERIFIED=211, INFERRED=754,
  UNKNOWN=19,775.
- REA 7.0.0 cross-check: **done** — `ghidra_out/rea/` (see its README).
  `rea analyze` (Ghidra 12.2 + JDK 25) confirmed SHA-256, PE32, image base,
  segments, and string count 9,524 (prior workbench: 9,525); function count
  21,126 vs our 20,729 default (Ghidra 12.2 creates ~397 more functions —
  toolchain difference, not an error). All 4 REA decompiles
  (`0x498e70`, `0x433ea0`, `0x469cd0`, `0x4745c0`) match our 11.4.2
  findings exactly; xrefs for `0x433ea0` = sole caller `0x61daa1`; search
  found the `Method5<VRpcMethod__do_searchRandomRooms_269@…>` RTTI names.
  First analyze attempt timed out at the default 330 s startup deadline;
  retry with `REA_GHIDRA_STARTUP_TIMEOUT_MS=1800000` succeeded.

---

## Phase 2 additions (2026-12-04)

New/changed functions from TrackEngine Phase 2 workstreams A–E.
Purposes and confidences are taken from the workstream reports, not
re-derived here. Full detail: `research/phase2/ws-*/WS-*-REPORT.md`.
Sizes are from the workstream reports / FUNCTION-MAP.csv (Phase 1)
where stated; `0068ae20` has no Ghidra function record (objdump-read
only, size blank). 43 of these 44 already had placeholder rows
(`Unresolved game function`) in FUNCTION-MAP.csv, so no duplicates
were appended there — only `0068ae20` was added as a new row (new
total 20,741 rows); the enriched rows for all 44 are in
`phase2-function-additions.csv`.

| Address | Label | Confidence | Evidence |
|---|---|---|---|
| `0x00420370` | Fixed-timestep physics step driver (128 B) | VERIFIED | Accumulator loop: target = current + dt; while target != current, pump job queue (1/60) and run one `0041fe90` substep. Called from `00426590` and `00427550`. (A §2.2, C §6.4.) |
| `0x0041fe90` | Per-substep hook (166 B) | VERIFIED | If sim type 3: `00544de0` → `0056e520`, thread-pool virtuals, `00545ac0` → `0056e8c0`; else `005458c0(world1, 1/60)`; then world #2 substeps if present. Sole caller `00420370`. (A §2.2, C §6.4.) |
| `0x0056e520` | Multithreaded-simulation step core, "TtPhysics" (928 B) | VERIFIED (head); symbol INFERRED-strong | Time window (start, end, dt, 1/dt) setup, virtual `+0x14` on `[world+0x4c]`, gravity-scalar products to `world+0x10c/+0x110`, job build. Head VERIFIED (objdump); body beyond the head OPEN; exact Havok symbol name not proven. Sole caller `00544de0`. (A §2.7, C §6.4.) |
| `0x0056e8c0` | Multithreaded-simulation finish / island-collision phase (1,519 B) | VERIFIED (head); body OPEN | Tags `"TtPhysics"`, `"LtInterIsland"`, `"Stduplicates"`, `"StsortPairs"`, `"StaddAgt"`; sorts collision pairs, adds agents. Head read only. Sole caller `00545ac0`. (A §2.7, C §6.4.) |
| `0x00547a90` | hkpWorld constructor (3,966 B) | VERIFIED | Installs vtable `0x0092da34`; references `.\World\hkpWorld.cpp`. Callers `0041ff60`, `004203f0`, `005ecbf0` (Havok-internal). (A §2.5, C §6.2.) |
| `0x0041ff60` | World #1 creator (271 B) | VERIFIED | Allocates 800 B (hk class `0x2f`), calls ctor `00547a90(cinfo, 0xeac4)`, installs collision dispatcher `0054b1a0`, optional `005df920` object, VDB registration if flagged. Called from `00425c10`. (A §2.5, C §6.3.) |
| `0x004203f0` | World #2 creator, network mode only (212 B) | VERIFIED | Copies cinfo from world #1 via `00545b70`, allocates 800 B, ctor `00547a90(cinfo, 0xeac4)`, stores at `mgr+0x20`. Called from `00425c10`. (A §2.5, C §6.3.) |
| `0x00425c10` | Physics / Havok init (644 B) | VERIFIED | Builds cinfo (gravity −9.8f), sim type 3/2 from `"HavokMultithreaded"`, creates manager via `004ff610`, registers 21 collision-filter pairs via `004ff5a0`, calls `0041ff60` (and `004203f0` in network mode, `mgr+0x28 = 0.3f`). Vtable slot `+0x3c` only, no direct caller. (A §2.5, C §6.3.) |
| `0x00490e10` | Boost ON (118 B) | VERIFIED | Sets `+0x366=1`; plays `play_vehicle_boost` / `play_vehicle_opponent_boost`; spawns `Boost_Initiation` particle if `+0x424` set. Callers `0043bed0`, `00457f10`, `004a10c0`. (D §1.2.) |
| `0x00490ec0` | Boost OFF (87 B) | VERIFIED | Sets `+0x366=0`; plays `stop_vehicle_boost` / `stop_vehicle_opponent_boost`. Callers `0043bed0`, `00457f10`, `0048f0f0`, `0048f7f0`, `00491e00`, `004a10c0`. (D §1.2.) |
| `0x00491e00` | Boost / nitro per-frame tick (507 B) | VERIFIED | Player-only. Not boosting: decay timers (`+0x42c` −= dt, `+0x370` −= dt × 1.5). Boosting: visuals, drain `+0x36c` −= `boostLostSpeed` × dt, rumble every `vibraBoostDelay`, cut boost at 0, publish (vehicle, amount, max) via virtual `+0xbc`. Called from `004901b0`. (D §1.2.) |
| `0x00490be0` | Jump trigger (469 B) | VERIFIED | Guard state `+0x360` ∉ {1,2}; preconditions `00492500`; impulse = `jumpSpeed` × time factor (or reorient `00492880` + `(havok+0x44)+0x10 = 10000.0`); sets jump state, rumble, effects `004a6710`. Callers `004577e0`, `004a10c0`. (D §1.3.) |
| `0x0048d770` | Air control integrator (912 B) | VERIFIED; state offset OPEN | Integrates 3 input axes, clamps ±1.0, scales by `1 / (airControlThresholdScale × 2π)`, applies angular velocity while airborne. Called from `0048fd40`. Exact vehicle offset of the 24-float state not pinned. (D §1.3.) |
| `0x0048fd40` | Airborne state machine (551 B) | VERIFIED | Ground probe `004921a0`; jump-state 0.2 s timeout; wheel-contact landing (restore `(havok+0x44)+0x10`, detach reorient); air control `0048d770` while `+0x368` set. Per-frame vehicle update. (D §1.3.) |
| `0x00492060` | Landing handler (315 B) | VERIFIED | Rumble if air_time ≥ 0.5; effects `004a6710(vehicle, 1, air_time)`; publishes land quality clamp((air_time − 0.5) × 2/3, 0, 1). Callers `0048fd40`, `00496c60`. (D §1.4.) |
| `0x00491020` | Stuck / flipped check (109 B) | VERIFIED predicate; name INFERRED | Returns 1 iff `004918b0()` is false AND speed² < 1 (slow and not wheels-grounded-and-settled). Callers `0043d8f0`, `00490770`, `004a10c0`. (D §1.5.) |
| `0x0048f7f0` | Full vehicle reset (442 B) | VERIFIED | Zeroes boost/air/spawn state, boost off + `0048d230`, detaches Havok shapes, restores spawn transform from globals. Callers `0048f650`, `0048f360`. (D §1.5.) |
| `0x0048fb80` | Native respawn (379 B) | VERIFIED | Resets life to max, picks respawn marker via `0041ac40`, repositions via `0048f4a0`, fires respawn event, applies ghost window `00490050(1, maxGhostTime, ghostShowDelay)`. Called from Lua wrapper `00627670`. (D §1.5.) |
| `0x00496c60` | Collision / landing handler (324 B) | VERIFIED | If airborne and `|contact+0x14|` ≥ `verticalContactThreshold` → `00492060(air_time)`; resets air state; detaches reorient. Caller `00496a30`. (D §1.4.) |
| `0x00496db0` | Collision damage (542 B) | VERIFIED | `damage = (10000.0 × impact / 005430b0()) × 0.001`; rumble clamp(|damage| × 4, 0, 1); big-crash `004aaa80` above impact 5.0; breakable handling for context types 6/7. Caller `00496a30`. (D §3.4.) |
| `0x00496a30` | Collision callback (180 B) | VERIFIED structure; wiring INFERRED | Builds collision description, surface handling `004a5450`, landing `00496c60`, damage `00496db0` over a linked list. No static callers — presumed Havok contact-listener registration via function pointer. (D §4.3.) |
| `0x004921a0` | Ground probe, 50 m ray (324 B) | VERIFIED | Ray from `(havok+0x18)+0x120/0x124/0x128` along globals scaled by 50.0 via `00420ce0`; no-hit fills defaults (`out[8] = FLT_MAX`); hit computes distance (× −0.25, semantics OPEN). Callers `0048fd40`, `004a6710`. (D §4.2.) |
| `0x00420ce0` | World raycast wrapper (446 B) | VERIFIED structure; callee INFERRED | Builds ray-cast input, calls `00547120(input, &output, &collector, 0)` (INFERRED `hkpWorld::castRay`, not proven); on hit copies 8 floats + distance (× `DAT_0096fd10` ≈ FLT_MAX, semantics OPEN). Callers `004921a0` + one more. (D §4.2.) |
| `0x004ff5a0` | Collision-filter pair disable (47 B) | VERIFIED | `filter[a] &= ~(1 << b)` and `filter[b] &= ~(1 << a)` — symmetrically DISABLES collision between the pair. Called ×21 from `00425c10`. (A §2.6.) |
| `0x004ff610` | Dispatcher / system object creation (198 B) | VERIFIED | Installs vtable `0x9264c4`, fills 32 group words with `0xFFFFFFFF` (collide-everything). Called from `00425c10`. (A §2.6.) |
| `0x00427550` | Fast-forward 1.5 s (160 B) | VERIFIED body; trigger OPEN | Calls `00420370(1.5f)` — 90 substeps. Called from `00428e90` (20-byte thunk); its callers OPEN. (A §2.4.) |
| `0x00692570` | Microsecond timer (91 B) | VERIFIED | `(QPC ticks × 1,000,000) / frequency` via function pointer `DAT_00a1e760`. Frame-dt source in `00426590`. (A §3.1.) |
| `0x006925d0` | Timer init (456 B) | VERIFIED | `timeBeginPeriod(1)`; selects `"mm"` (default, 1 ms resolution) / `"qpc"` / `"rqpc"` by `"__timer__"` config. (A §3.1.) |
| `0x00493260` | Sync slip angles to mirror array (82 B) | VERIFIED | Copies wheel-record `+0x18` (slip angles) into flat float array at dispatcher-ctx `+0x4f8` (selector −1 copies all wheels). Called from `00498810`. (B §1.3, C §1.) |
| `0x004932c0` | Sync viscosity friction to mirror array (82 B) | VERIFIED | Copies wheel-record `+0x10` (viscosity) into dispatcher-ctx `+0x4f8` array. Called from `00498810`. (B §1.3.) |
| `0x004a9e20` | Transmission record init (630 B) | VERIFIED | `numGears` (default 4), gear/torque-ratio arrays, `downshiftRPM` 3500 / `upshiftRPM` 6500 / `clutchDelayTime` 0 / `reverseGearRatio` 1.0, `topSpeed` 120 then derived-RPM recompute via `004a9310`. Called from `004a93b0`. (B §1.5, C §4.) |
| `0x00491380` | getBoostTime native (13 B) | VERIFIED | Returns `*(vehicle+0x36c) / *(param_record+0x3c)` — a 0..1 fraction, not seconds. Lua `getBoostTime` → wrapper `006277f0` → this. (D §1.2, E §2.2.) |
| `0x00491390` | setBoostTime native (25 B) | VERIFIED | `*(vehicle+0x36c) = *(record+0x3c) * arg` — sets current boost as a fraction of max. Lua `setBoostTime` → wrapper `00627820` → this. (D §1.2, E §2.2.) |
| `0x0048d160` | Boost apply (204 B) | VERIFIED | Snapshots via `0048d100`, overwrites Havok wheel frictions (`boostWheelsFriction`), torque/resistance values (× `boostTorqueFactor`), recomputes wheel-angular limit from `topSpeed × boostSpeedFactor`, copies boost steering angles. Called from `004a10c0`. (D §1.2.) |
| `0x0048d230` | Boost remove (187 B) | VERIFIED | Restores the `0048d100` snapshot. Callers `004a10c0`, `0048f0f0`, `0048f7f0`, `00491e00`. (D §1.2.) |
| `0x0041fc90` | Multithreaded-sim object + thread-pool creation (248 B) | VERIFIED | Thread config `004c48c0`, pool `004c48f0` → `mgr+0x34`, sim object → `mgr+0x30`, init `00544d10`. Called from `0041f9b0`. (A §4.2.) |
| `0x004c48c0` | Havok worker-thread config (48 B) | VERIFIED | Builds thread-config struct: stack 4,000,000, name `"HavokWorkerThread"`. Called from `0041fc90`. (A §4.2.) |
| `0x00544de0` | Wrapper → `0056e520` multithreaded step (24 B) | VERIFIED | 24-byte tail-call wrapper. Called from `0041fe90`. (A §1.2, §2.7.) |
| `0x00545ac0` | Wrapper → `0056e8c0` multithreaded finish (171 B) | VERIFIED | Called from `0041fe90`. (A §1.2, §2.7.) |
| `0x005458c0` | Single-threaded step wrapper (202 B) | VERIFIED | Virtual `+0x0c` on `*(world+8)` with dt = 1/60, with `TtWatchDog:FreeMem` profiling + enter/leave. Called from `0041fe90` (×2: main world, world #2 loop). (A §1.2.) |
| `0x0041f9b0` | Havok base / memory init (459 B) | VERIFIED | Config lookups `UseHavokDebugMemory`, `HavokMultithreaded`, `HavokNumThreads`, `HavokNumSpus`, `EnableVisualDebugger`; calls `0041fc90`. Called from `004832c0`. (A §2.8.) |
| `0x0068ae20` | Run method, per-frame loop driver (no Ghidra record) | VERIFIED (objdump) | Calls `006c8340` (frame driver) with global `DAT_00a380e4`, then `0068ac40`; cleanup + return 0/1. Reached via app vtable `+0x30` from `006c9cf0`. No Ghidra function record — size unknown. (A §3.5.) |
| `0x006c8340` | Frame driver (89 B) | PARTIAL | Per-frame driver called from `0068ae20`; callees `006c8160`, `006c4c10`, `006c30f0`; reaches `00426590` via vtable `+0x30`. Body not fully read. (A §3.5.) |
| `0x00428e90` | Thunk → `00427550` fast-forward (20 B) | VERIFIED; own callers OPEN | 20-byte thunk calling `00427550`. Who calls it (scene-load settle / catch-up hypothesised, unverified) is OPEN. (A §2.4.) |
