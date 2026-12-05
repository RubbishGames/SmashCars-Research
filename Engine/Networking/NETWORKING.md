# Smash Cars (PC) — Networking

Workstream G. Synthesis of (a) the delivered networking port in
`~/workspace/reverse/smashcars-steam/` (reused, not redone), (b)
workstream A's native lobby/RPC findings, (c) prior lobby lifecycle
docs, and (d) workstream C's Lua API inventory. No live Steam test,
no playable multiplayer build — stated plainly in §7.

## 0. Headline — state plainly

- **No live Steam test was possible, and there is no playable
  multiplayer build.** The networking port is Lua + a mock harness
  (27/27 PASS under lua 5.4); it has never run inside the game, never
  connected to Steam, and never exchanged a packet with another
  machine. The native `steam.*` binding it assumes does not exist yet
  (the main mod team must provide it). The PC binary's own lobby path
  has **no caller for its lobby constructor and no nonzero store to
  the active-lobby pointer** — on the evidence in this job, the shipped
  PC build cannot reach a live lobby through its own native code.
- What *is* established: the full native lobby/RPC surface (function
  addresses, vtables, packet-serialisation pattern), the complete Lua
  lobby API (PS3 source + PC registration table), the room-message
  protocol, and a complete PSN→Steam mapping with a safe TUS codec.

## 1. The delivered networking port (cite, don't redo)

Source: `~/workspace/reverse/smashcars-steam/` — delivered 2026-12-04
as `smashcars-networking-steam-port.zip` (see MEMORY.md). Files:
`INVENTORY.md`, `STEAM_PORT.md`, `INTERFACE.md`, `CALLSITE_DIFF.md`,
`MOD_INSTALL.md`, `PORTING_NOTES.md`, `Steam/Networking/steam.lua`,
`Steam/Networking/multiplayer.lua`, `Steam/Networking/mp_loader.lua`,
`Steam/Networking/base_loader.lua`,
`Steam/Networking/_tbl_mp_missions.lua`, `Steam/Scenes/menu/script.lua`,
`Steam/Scenes/mp01..mp12/`, `harness/` (`mock_engine.lua`,
`mock_steam.lua`, `test_steam.lua`, `run_tests.sh`).

### 1.1 What it is

A Lua-level port of the Smash Cars PS3 (NPEB00119) multiplayer
networking to Steam, as the **networking layer of a mod for the
existing Steam release, app 111300** (Creat Studios, 18 October 2011,
listed on Steam as single-player only, with Achievements, Cloud,
Leaderboards and Family Sharing; no multiplayer). Scope is
**networking only**: ChatGPT and Codex are building the main mod;
Muse's part is the PSN→Steam mapping, the `steam.lua` adapter, the
lobby/session/P2P layer, the ported networking call sites, the mock
harness and the integration docs. The main mod team owns the loader,
UI, race/gameplay port, scenes, the native `steam.*` DLL, the install
system and end-to-end testing. The boundary is `INTERFACE.md`.

### 1.2 Architecture (STEAM_PORT.md §1)

```
Ported Lua (game flow, unchanged apart from renames)
  Steam/Networking/multiplayer.lua, mp_loader.lua, base_loader.lua,
  Steam/Scenes/menu/script.lua, _tbl_mp_missions.lua, mp01..mp12
        | calls the same call surface as the PS3 natives, renamed
        v
Steam adaptation layer (NEW, pure Lua) — Steam/Networking/steam.lua
  class Steam (replaces PSN)
  steam.lobby.LobbyMng (replaces net.lobby.LobbyMng)
  SteamLobby / SteamRoom / SteamFoundRoom
  steam.net.Manager (replaces sc2net.Manager)
  steam.stats.TusManager (replaces np_ingame.TusManager)
  SteamStats (safe key=value codec, replaces loadstring)
        | calls the assumed native binding
        v
Mod-provided native binding (TO BE PROVIDED) — global table `steam`
        | Steamworks SDK (ISteamMatchmaking, ISteamNetworkingSockets,
        | ISteamUserStats, ISteamRemoteStorage, Steam Voice,
        | ISteamFriends, ISteamUtils, ISteamParentalSettings)
```

Design rule: the ported game-flow files change by mechanical rename
only (see `CALLSITE_DIFF.md`). All Steam knowledge lives in
`steam.lua`. If Steamworks changes, only `steam.lua` and the binding
change — not the game flow.

### 1.3 PSN → Steam mapping (STEAM_PORT.md §2)

| PSN concept | Steam concept |
|---|---|
| PSN online | Steam logged on + client running (`steamIsOnline()`) |
| PSN sign-in flow | — none — (`steamStartConnect()` re-checks logon state; Steam owns logon) |
| Account region `'us'` | IP country, lower-cased (`steamGetAccountCountry()`) |
| Content-rating restricted | Parental lock enabled AND app/online blocked |
| User age | — no Steam equivalent — (`steamGetContentRatingFlag_userAge()` returns 99 / 0) |
| Account age | Days since account creation, or -1 |
| Chat restriction | Parental voice/chat feature blocked |
| TUS | Steam Stats + Remote Storage |
| Voice chat | Steam Voice |
| Lobby / room | Steam lobby (lobby IS the room) |
| Room search | Lobby list request (`searchRandomRooms` → `RequestLobbyList`) |
| Invitations | Steam friends / lobby invites |
| P2P connexion (`sc2net`) | SteamNetworkingSockets P2P (`startAutomaticConnexion` → `ConnectP2P`) |
| Room messages | Lobby chat messages (`sendRoomMessage` → `SendLobbyChatMsg`) |

### 1.4 The assumed `steam.*` native binding — the gap

**The mod must provide this binding.** Nothing in the port assumes
the PC build already exposes a `steam` table to Lua. The mod needs a
native component — a DLL loaded by the game (or by a mod loader) that
registers a global Lua table named `steam` with exactly the functions
in STEAM_PORT.md §3 — or it must reuse whatever Steam binding the PC
build already ships, *if any*. Whether such a binding already exists
in the PC build is **unverified**: it can only be checked against an
installed copy of app 111300 (MOD_INSTALL.md §4). The native
component may implement the binding via the Steamworks SDK functions
noted in STEAM_PORT.md §3, or any equivalent.

**Honest limit:** no Steam install of the game is available in this
VM and no live Steam test was possible (STEAM_PORT.md §0).

### 1.5 Harness

`harness/`: mock engine + mock Steam + tests. **27/27 PASS (lua 5.4)**
(`harness/README.md`). The harness tests the Lua adapter logic
against mocks only — it does not test the native binding, the game
engine, Steamworks, or any network path.

### 1.6 Room-message protocol (wire format, unchanged from PS3; INTERFACE.md §1.5)

| Message | Sender | Meaning |
|---|---|---|
| `Get Ready!:<table>` | host | Start handshake; table = participating player names |
| `Player list:<table>` | host | Players whose P2P connexion succeeded |
| `Lets Play!` | host | All ready — start `startAutomaticConnexion(30)` |
| `Ready!` | any player | This player is ready |
| `Set my State:<table>` | any player | Player's TUS table for the lobby display |
| `Set my Car:<chassis>:<body>: Colors:<table>` | any player | Player's car + paint layers |
| `Set my Value:<key>:<value>` | any player | Single player field |
| `Set Global Value:<...>` | host only | Ignored by the handler (empty stub in the original) |
| `Resend request:<player>` | any player | Ask a player to re-send car data |
| `Player disconnected:<name>` | host (in-race) | A player left mid-race |

Room ext string: `' Map:<N> Laps:<N> END'`, stored as lobby data key
`"smashcars_ext"`; parsed by the game flow with
`match('.* Map:(%d+).*')` / `match('.* Laps:(%d+).*')`. Format is part
of the protocol — do not change it. Lobby data keys:
`"smashcars_ext"`, `"smashcars_game"`, `"smashcars_invite"`.
`GameData.MP_params`: `{ map, laps_count, players = { [name] =
{ chassis, body, colors, car, health, idx, is_ready,
successfullConnexion, ... } }, is_server }`. `GameData.TUS`:
`{ gold, silver, bronze, races }` (ints) + `state` (`"IN GARAGE"` /
`"READY"`); skill rank = gold×10 + silver×5 + bronze×3 + races×1.

**Security flag (carried over, unresolved):** the original
deserialised room-message payloads with `datagen.Script2Tbl`
(`loadstring`) — a peer could execute arbitrary Lua. The port's TUS
path now uses the safe `SteamStats` codec, but the room-message
receive path in the ported files **still calls `Script2Tbl`**
(protocol compatibility), each site marked with a `STEAM PORT`
warning comment. **The main mod team must replace `Script2Tbl` on
the receive path with a safe parser before shipping.** The
networking layer owns the warning and the safe codec, not the
replacement. Never execute data received from untrusted peers.
(C §7/§11; INTERFACE.md §1.5.) The same hazard exists in the live
install's PitLane hook (external `%LOCALAPPDATA%\SmashCars-PitLane\
garage.lua` executed at load time — C §9).

## 2. Native lobby surface — workstream A (VERIFIED)

All addresses are VAs in the unpacked exe. Labels are descriptive,
not recovered symbols (A).

### 2.1 Lua registration — `0061e590` (VERIFIED)

Registers **two** namespaces via the shared helper `006ece70`
(`0067bbf0(L, func, 0)`; ref via `006ee000`; `0067bae0` name;
`0067bdc0`; `0067bfa0` — VERIFIED, A §3; the prior claim of a shared
registration call at `006ece70` is thereby confirmed by A, where C
had marked it UNVERIFIED for lack of a disassembly in that workstream):

`SimplePagingLobby` — `searchRandomRooms`→`0061cdc0`,
`searchRooms`→`0061ce70`, `joinRoom`→`0061cf40`,
`createAndJoinRoom`→`0061cfa0`, `leaveRoom`→`0061d070`,
`sendRoomMessage`→`0061d0b0`, `startAutomaticConnexion`→`0061d100`,
`abortAutomaticConnexion`→`0061d170`, `setBasicAttributes`→`0061d190`,
`startSendInvitation`→`0061d200`, `startRecvInvitation`→`0061d280`,
`getPendingInvitationsNum`→`0061d2c0`,
`masterConnectionIsValid`→`0061d310`, `getFoundRoomsCount`→`0061d340`,
`getFoundRoom`→`0061e3f0`, `cleanFoundRooms`→`0061d3c0`,
`cleanFoundRoomsAll`→`0061d420`, `getConnexionId`→`0061d440`, plus
`extMaxPlayers/extNumPlayers/extIsOpened/extIsLocalUserOwner/
extOwnerName/intMemberName/intLocalUserName/extCustomAttribute/unlock`.

`LobbyMng` — `activate`→`0061da90`, `deactivate`→`0061dab0`,
`instance`→`0061e4c0`, `psnIsOnline`→`0061dad0`,
`psnStartConnect`→`0061db00`, `enableVoiceChat`→`0061db20`,
`setVoiceChatVolume`→`0061db60`, `setVoiceChatBitrate`→`0061dba0`,
`passConnexionsToManager`→`0061dbf0`, `activeLobby`→`0061e520`,
`translateToUtf8`→`0061dc40`, and PSN wrappers
`sceNpManagerGetContentRatingFlag_isRestricted/userAge`,
`sceNpManagerGetAccountAge/Region`,
`sceNpManagerGetChatRestrictionFlag`. **Note: PS3 `sceNpManager*`
names survive in the PC build.**

`sc2net` registration `0061c7d0` (VERIFIED): registers
`sc2net.Manager` with `instance`→`0061c770`,
`associateNames`→`0061c5a0`; sets `__index`→`0061c620`.

### 2.2 LobbyMng singleton and vtable (VERIFIED)

| Address | Item |
|---|---|
| `0x0047bdf0` | LobbyMng singleton init: if `DAT_00b461dc==0`, allocate via `0046f8e0`, placement-construct `00640890(0x38, …)`, then `DAT_00b461dc = FUN_00433f70()`; calls `00480280()`. |
| `0x00433f70` | LobbyMng init: calls `006469b0(0x4d2, DAT_00a0a100)`; installs vtable `00966f1c`; zeroes `+0x1c…+0x27`; `+0x28 = 0x100000`; creates `"lobby pool"` (`0069ab50`, 0x100000 bytes). |
| `0x00966f1c` | LobbyMng vtable (data): `.rdata` dwords `[00433fe0, 00433ed0, …]` — first two entries are code; slot 1 (`00433ed0`) is the virtual the prior doc ties to the active-lobby read. (E confirms: 2 code slots +0x00 `00433fe0` / +0x04 `00433ed0`.) |
| `0x00b461dc` | LobbyMng singleton global (data): read by `0061e4c0` (`mov edi,[0xb461dc]`); written by `0047bdf0`. (E confirms.) |
| `0x00433ea0` | LobbyMng `activate` target: exact 4 instructions — `xor eax,eax; mov [ecx+0x34],al; mov [ecx+0x20],eax; ret` — clears the active-lobby pointer (`+0x20`) and a flag byte (`+0x34`). (E confirms body + sole xref `0x61daa1`.) |
| `0x00433f60` | LobbyMng `activeLobby` accessor: `mov eax,[ecx+0x20]; ret`. |
| `0x004341e0` | Lobby game-data/timeSync setup: 1,405 bytes; registers a `"gameData"` object (`00698370`) and a `"timeSync"` entry (virtual call `+0x10`); uses the `00697xxx/00698xxx/00699xxx` serialisation helpers; stack-cookie checked. |
| `0x0061da90` | Lua `activate` wrapper (INFERRED→batch-2 VERIFIED): dispatches to `00433ea0`; call confirmed at `0061daa1`. |
| `0x0061e520` | Lua `activeLobby` wrapper (VERIFIED): calls `00433f60()`; if non-null wraps the pointer (registry `DAT_009b2a4c`) and returns 1 value, else pushes nil and returns 1. |
| `0x0061e4c0` | Lua `LobbyMng.instance` wrapper (VERIFIED prologue): reads the manager singleton global `00b461dc`. |

Wrapper → native map (prior FINDINGS.md, re-checked by A/E; D E06
VERIFIED): `activate 0061da90→00433ea0` (call at `0061daa1`),
`activeLobby 0061e520→00433f60` (call at `0061e533`),
`createAndJoinRoom 0061cfa0→00696030` (call at `0061d049`),
`joinRoom 0061cf40→00695ec0` (call at `0061cf76`),
`searchRandomRooms 0061cdc0→00695d50` (call at `0061ce3b`),
`searchRooms 0061ce70→00695e00` (call at `0061cf17`).

### 2.3 RPC methods — `SimplePagingLobby` (VERIFIED)

Constructor `00696280` (1,174 bytes): logs `"net::sp-lobby"`;
installs vtables at `+0` (`0093ddfc`) and `+0x38`; creates **two**
`CreateSemaphoreA(0,0,0x400)` semaphores with 0x4000-byte buffers at
`+0x1014/+0x2020`; registers RPC methods `do_close`→`00692f50`,
`do_searchRandomRooms`→`00693b00`, `do_searchRooms`→`00693b30`,
`do_joinRoom`→`00693b50`, `do_createAndJoinRoom`→`00693b70` via
`00688f40`.

The four handler addresses are **virtual-dispatch stubs, not fixed
jmp thunks** (A batch-2): each does
`(*(code**)(*param_1 + 0x20/0x24/0x28/0x2c))()` — i.e.
`do_searchRandomRooms` = vtable slot `+0x20`, `do_searchRooms` =
`+0x24`, `do_joinRoom` = `+0x28`, `do_createAndJoinRoom` = `+0x2c`.
The real implementations are whatever concrete class's vtable fills
those slots. REA cross-check (E): mangled RTTI
`.?AVRpcMethod__do_searchRandomRooms_269@SimplePagingLobby@lobby@net@@`
at `0x9b8018` and
`.?AV?$Method5@VRpcMethod__do_searchRandomRooms_269@SimplePagingLobby@
lobby@net@@V234@GV?$RawPointer@UListenerWrapper@SimplePagingLobby@lobby@
net@@@rpc@4@EIPBD@rpc@net@@` at `0x9b7910` — the RPC method is a
`Method5<VRpcMethod__do_searchRandomRooms_269@…>` template
instantiation in namespace `net::lobby::SimplePagingLobby` /
`rpc::net`. The `_269` suffix is a method-id/hash. This confirms the
RPC dispatch layer is template-generated, which explains why the
concrete handlers are only reachable through vtables/method tables.

RPC entry points (VERIFIED, A §4):

| Address | Method |
|---|---|
| `0x00696030` | `createAndJoinRoom` RPC: atomic request-id alloc at `this+0x20eb` (`lock xadd`); virtual readiness check `(*this+8)()`; if ready → `00694460(reqId&0xffff, 0, …)`; else queue via `00694f60(…)`. Returns request id. |
| `0x00695ec0` | `joinRoom` RPC: virtual `(*param_2+0x14)()` first, then same request-id + readiness pattern; ready → `00694460`; else `00694e50`. |
| `0x00695d50` | `searchRandomRooms` RPC: same pattern **plus** per-bucket critical section `EnterCriticalSection(this[0x20ed] + (param&0xff)*0x21c)` around `00692d70()`, then `LeaveCriticalSection`; ready → `00694300`; else `00694ae0`. |
| `0x00695e00` | `searchRooms` RPC: same as `00695d50` with 5 args; else-branch queues via `00694c60`. |

RPC queue / immediate paths (VERIFIED, A §4b):

| Address | Path |
|---|---|
| `0x00694ae0` | RPC queue, searchRandomRooms: serialises `u16 reqId` byte-swapped, a `u32`, a `u8`, a byte-swapped `u32` into a packet buffer (`00688fe0/00688cc0/00689000` helpers), then virtual send `(*table+4)`. |
| `0x00694c60` | RPC queue, searchRooms: same pattern with two byte-swapped `u32` args. |
| `0x00694e50` | RPC queue, joinRoom: serialises reqId + 2 dwords. |
| `0x00694f60` | RPC queue, createAndJoinRoom: serialises reqId + swapped `u32` + 3 bytes. |
| `0x00694300` | RPC immediate path (search): sends without queueing when ready. |
| `0x00694460` | RPC immediate path (join/create): sends without queueing when ready. |
| `0x00692d70` | RPC readiness/lookup helper: called under the per-bucket critical section in `00695d50/00695e00`. |

Packet facts established: explicit byte-swapping (16-bit
`reqId << 8 | reqId >> 8`, 32-bit bswap-style field swaps) and dispatch
through a virtual send (`(*table+4)(…)`). **Not established:** the
identity of the send sink (which socket/Steam call the virtual `+4`
resolves to), the full packet layout beyond the swapped header fields,
and the receive path. The `00694xxx` functions' `param_6`/`param_8`
table argument is the next trace target. (A §4.)

### 2.4 Callbacks (VERIFIED as names + Lua handlers; addresses PRIOR)

Callback functions push their names at +3 (prior PHASES-4-6.md;
D E16 VERIFIED the name strings): `onSearchComplete` `00695860`
(RTTI suffix 165), `onRoomJoinComplete` `006958b0` (170),
`onRoomMessage` `006959a0` (185), `onConnexionComplete` `006959f0`
(190), `onMasterConnectionBroken` `00695b30` (210),
`onAllMachinesAreLoaded` string at `004704ea` inside `004702c0`
(RTTI suffix 181). All six names are present ×5 each in both exes;
PS3 Lua handler signatures are verified (C §3.4). **Addresses are
NOT re-verified by A** (D E16/E17: names verified, addresses
prior-claim only) — treat the addresses as prior, the names and Lua
handlers as verified.

Game-event handler table `004702c0` (VERIFIED, A §3): installs vtable
`0096ba74`; registers event names via `00688f40` with handler code
addresses including `onDeviceLost`→`00484400`,
`onDeviceRestored`→`00484590`, `onNpScoreContextInitFinished`→`00484a00`,
`onNpScoreLocalUpdated`→`00484680`, `onNpScoreLocalSubmitted`→`004848a0`,
`onNpScoreTableUpdated`→`00484a80`, `onNpTusWriteFinished`→`004848f0`,
`onNpTusReadFinished`→`00484ad0`, `onAllMachinesAreLoaded`→`004844e0`,
`onLobbyDeactivated`→`004846b0`, `onPSNConnect`→`00484510`,
`onMPGameInitAndStartGame`→`00484700`,
`onNetworkDisconnect`→`004846c0`, `onSystemMenuOpen`→`00484480`,
`onSystemMenuClose`→`00484600`, … (904-byte function, table continues
past the excerpt read).

## 3. Prior lobby lifecycle (PRIOR, with D verdicts)

From prior FINDINGS.md "PC lobby object lifecycle" (D §E):

- The manager singleton and the concrete lobby type both exist in the
  PC binary. The inspected evidence does **not** connect the lobby
  constructor to a nonzero store in the manager.
- `LobbyMng+0x20` mutations observed in `00433d00–00434810`:
  `00433f8e` ctor initialises it to zero; `00433ea5` (activate path)
  writes zero; `00434045` destructor clears it after teardown;
  `00434097` cleanup takes the previous pointer and clears it before
  processing. **No nonzero assignment or address-taking instruction
  for this field was identified in that range** (D E13 VERIFIED as a
  local-coverage statement; it does not rule out a write through an
  alias or another subsystem). A confirmed the same result on the full
  call graph: **zero callers for `00696280`** and zero for its RPC
  handlers `00693b00/00693b30/00693b50/00693b70` — same result as the
  prior workbench — now explained by the virtual-dispatch stubs
  (§2.3): the concrete lobby type is reachable only through the
  method table / factory indirection Ghidra cannot see, or through
  placement-new.
- `00433ed0` vtable entry reads the pointer and calls lobby routines
  when present (D E12).
- **Unresolved: which code path constructs a live lobby and stores it
  into `LobbyMng+0x20`.** A useful discriminator named by the prior
  docs is the corresponding initialisation path from a separately
  available analysis of the PS3 executable — the PS3 EBOOT was
  identified by header only (`SCE\0`); executable-level comparison
  remains pending (D G16/J04 NOT-CHECKABLE-HERE).
- `net::lobby::LobbyMng` as a contiguous string: **FAILED** (D E08) —
  0× in both exes; only mangled RTTI
  `.?AVLobbyMng@lobby@net@@` exists.
- RoomModel semantics from prior Phase 5 (owner starts only when at
  least two participants are ready; loading locks the roster; last
  load notification releases the barrier; pre-start guest departure
  removes that guest; owner/active-session departure closes the room;
  replayable notices contain only an event enum + participant ID):
  **NOT-CHECKABLE-HERE** (D I01 — workbench source not supplied).
  It is a design reference for an independent service, not verified
  engine behaviour. Do not cite it as how the original behaved.

## 4. Lua lobby API (C §3.4, PS3 source + PC registration)

Verified PS3 line numbers (C §3.4): `multiplayer.lua:172`
`createAndJoinRoom(6, false, false, false, ' Map:N Laps:N END')`;
`:466/:484/:517/:803` `activeLobby()`; `:482` `activate()`; `:600`
`searchRandomRooms(0, 20)`; `:637` `joinRoom(getFoundRoom(0, idx-1))`;
`:890` `sc2net.Manager:instance():associateNames(car, name)`; `:893`
`passConnexionsToManager(local_car)`; `psn.lua:11-13` PSN construction
+ `onNpTusReadFinished`/`onPSNConnect` subscriptions;
`mp_loader.lua:389` `np_ingame.TusManager:instance():startWriteData(
datagen.Tbl2Script(_G.GameData.TUS))`.

Event subscriptions (verified, C §3.4): `onSearchComplete`
(`multiplayer.lua:68`, handler `:606` `(source_lobby,
operationHandle, destionationSlot, totalMatched)` — note the
original typo `destionationSlot`); `onRoomJoinComplete` (`:69`,
handler `:550` `(source_lobby, operationHandle, room)`);
`onRoomMessage` (`:17, :72`, handler `:944` `(source_lobby, room,
sender, msg)`); `onConnexionComplete` (`:73`, handler `:854`
`(source_lobby, operationHandle, connectedUsers)`);
`onMasterConnectionBroken` (`:79`, handler `:798`);
`onAllMachinesAreLoaded` (`mp_loader.lua:27`, handler `:264`);
`onLobbyDeactivated` (`:78`, handler `:539`); `onRoomLeaveComplete`,
`onRoomInternalUpdate`, `onSendInvitationFinished`,
`onInvitationQueueNonEmpty` (handler `:330`), `onNetworkConnected`
(handler `:1081` `(isOK)`).

Room chained methods (verified in PS3 Lua): `extNumPlayers` ×13,
`intMemberName(i)` ×15, `intLocalUserName` ×13,
`extIsLocalUserOwner` ×6, `lock()`/`unlock()` ×3 each,
`extCustomAttribute` ×1, `extOwnerName` ×1, `extIsOpened` ×1,
`extMaxPlayers` (via `add_utils.a_of_b`, `multiplayer.lua:363`).
The `ext…`/`int…` prefix convention (external = room state,
internal = local user) is visible at the call sites.

MP missions (C §5/§10): `_tbl_mp_missions.lua` — 12 MP missions,
`Round Race`: `{laps=5 or 3, map=0–11, mapMovie='mvMission_1–12',
sbf='mp01–mp12', frames={passed,gold,silver,bronze,open,locked},
block=1–4, type, descr, shortcuts=0–3}`. C corrects the port's
INVENTORY.md §6: mp10/11/12 **do** have distinct `cfg.lua` payloads;
mp02/mp05/mp08 cfgs are deduplicated copies (mp02 reuses mp01's cfg,
same SHA `7c8a7711…`; mp05 reuses mp03's; mp08 reuses mp06's).

PC-vs-PS3 Lua differences (C §9): PC has no `Networking/` directory
but has the same `psn.lua`/`mp_loader.lua`/`base_loader.lua` at top
level; PC-only files include `mp_bomb_tag_loader.lua`,
`server_connection.lua`, `steam/ranking.lua` (see CUT-CONTENT.md).
PC line numbers for the lobby calls (prior FINDINGS.md: `activate`
line 599, `activeLobby` 601, `searchRandomRooms` 727) are
**UNVERIFIED** here (D F25) — PS3 equivalents are `:482`, `:466…`,
`:600`.

## 5. Transport — what is and isn't established

Established (A):

- The exe imports a full BSD-socket surface (29 WS2_32 imports).
- The RPC queue functions build wire packets with explicit
  byte-swapping and dispatch through a virtual send (`(*table+4)`).
- The Steamworks surface used is friends/stats/storage/callbacks
  only — **no `SteamMatchmaking`, `SteamNetworking`,
  `SteamGameServer` imports**.

Not established:

- Whether lobby traffic goes over raw WS2_32 sockets or through
  Steam (no Steam networking imports, but the virtual send sink is
  unidentified — it could resolve to a socket call, a Steam call
  obtained at runtime, or something else).
- The full packet layout beyond the swapped header fields; the
  receive path; callback argument marshalling.
- Which WS2_32 call sites belong to `net::lobby` vs Havok VDB
  (Havok's VDB server also uses sockets; a WS2_32 call site is not
  by itself lobby evidence — A, PE-ANALYSIS.md).
- **No HTTP client** (`wininet`/`winhttp` absent) — lobby traffic is
  not HTTP.

## 6. Race netcode — the gap

**Race netcode / vehicle sync was engine-side on PS3.** The evidence
for what it did on PC is:

- `sc2net.Manager:instance():associateNames(car, name)` and
  `passConnexionsToManager(local_car)` (Lua, C §3.4) — the handoff
  from lobby to the P2P manager, after `startAutomaticConnexion(30)`
  and `onConnexionComplete(connectedUsers)`.
- `004341e0` registers `"gameData"` and a `"timeSync"` entry — the
  only native function tied to in-race synchronisation data, and its
  receiver types / indirect targets are unresolved (prior FINDINGS.md;
  D E04a/E04b — `004341e0` references `gameData`/`timeSync` VERIFIED
  as strings; the computed calls at `0043420e` are unresolved).
- `onAllMachinesAreLoaded` (mp_loader `:27`, handler `:264`) is the
  load barrier: all machines loaded → race starts. The native
  handler is `004844e0` in the `004702c0` table (registration
  VERIFIED; body not read).
- In-race disconnect: `lobby:sendRoomMessage('Player disconnected:'
  .. name)`; `mp_loader` `checkBasicMPState()` is the lobby/room/
  master-connection health check (INTERFACE.md §1.2).

**What is missing:** the vehicle-state synchronisation protocol
(positions, velocities, inputs, determinism/lockstep vs state sync),
its packet layout, its tick rate, and how `sc2net` P2P connections
map to in-race traffic. The PS3 Lua is the only source for the
*flow* (associate names → pass connexions → race); the *wire*
format is not in the Lua. The native RPC layer (§2.3) covers
lobby operations (search/join/create), not per-frame vehicle sync.
**No claim is made here about how vehicle sync worked.**

## 7. Honest limits

1. **No live Steam test, no playable multiplayer build.** The port
   is Lua + mocks (27/27 PASS); the native `steam.*` binding does
   not exist yet; the main mod team owns it plus end-to-end testing.
2. **The PC binary's own lobby path appears unreachable**: no caller
   for `00696280`, no nonzero store to `LobbyMng+0x20`. Whether a
   live lobby was ever reachable on PC through factory indirection
   or placement-new is OPEN — the prior docs and A agree on the
   negative result, not on a positive path.
3. Transport identity (sockets vs Steam), full packet layout, and
   the receive path are unresolved (A §4).
4. Race netcode / vehicle sync: flow known from Lua, wire format
   unknown (§6).
5. `Script2Tbl` (`loadstring`) on the room-message receive path
   must be replaced before shipping (INTERFACE.md §1.5).
6. Callback addresses (`00695860` etc.) are prior-only; names and
   Lua handlers are verified, addresses are not (D E16/E17).
7. Whether the PC build already exposes any Steam API to Lua is
   unverified (STEAM_PORT.md §0) — checkable only against an
   installed copy of app 111300.
