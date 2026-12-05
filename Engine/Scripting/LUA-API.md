# LUA-API.md — Smash Cars Lua API surface

Workstream C of the TrackEngine research job. Static analysis only — the game was never
executed, no Lua was run.

## 0. Sources and status

| Source | What it is | SHA-256 / size |
|---|---|---|
| PS3 Lua (primary API source) | `SmashCars-PS3-Networking-Source_0_aqqo.zip`, re-extracted to `/tmp/smashcars/ps3/` | `35956d96…aebdf` (133 KB); 91 Lua payloads, 490,163 bytes, from PS3 package NPEB00119, APP_VER 01.00 / VERSION 01.01, `scripts.sdat` `528e000a…` |
| PC `scripts.ga` (live, third variant) | `Smash Cars/scripts.ga` | `3a4f691b…aebdf…` — full: `3a4f691bc4a85b7c3d43b15642b7f608a6c11805c6215602754727a45aec7b68`, 229,906 bytes |
| PC `scripts.ga` (stock backup) | `Smash Cars/scripts.ga.pitlane-backup` | `69ed6d9a93a61c9f87d5cc7fae46f0054a75dda4c6255c98b6a7dfe59679e56c`, 229,906 bytes |
| Prior networking port (reused, not redone) | `~/workspace/reverse/smashcars-steam/` — INVENTORY.md, STEAM_PORT.md, INTERFACE.md, `Steam/Networking/steam.lua` | Port zip `b9003a97…f1b9d8` |
| Prior research docs (leads, verified where checkable) | `research/prior-findings/` — FINDINGS.md, ENGINE-ARCHITECTURE.md, PHASES-4-6.md, README-workbench.md | Workbench source / Ghidra export / SQLite index **not** supplied |

**PS3 vs PC.** Unless a row says "PC", every function below is evidenced from the **PS3 Lua**.
The PC Lua was **not** fully decoded in this workstream: `scripts.ga` is a jkGA v5 archive
whose payloads are stored in an encoded/packetised form (Lua text is visible in fragments
with control bytes interleaved; see §9). Entry *names* and *some* literal text are
recoverable, but exact PC call sites and line numbers are not — except where the prior
docs quote them (marked as prior claims, §8). Where PC and PS3 differ, §9 lists it.

**How the counts were made.** A regex pass over all 91 PS3 Lua files (comments stripped):
2,791 direct dotted/colon call matches (`base.method(` / `base:method(`) plus 396 chained
instance-method sites (`):method(` — e.g. `…:instance():activeLobby()`), 477 distinct
colon-method names overall, 146 `import`/`importfrom` statements, 105 event subscriptions
covering 72 distinct events, 496 distinct Lua function definitions. The regex cannot see
through locals, `self`, or dynamic dispatch, so counts are a lower bound and the
"module" of a call is by its syntactic root — read the per-module notes, not just the
totals. **No signature is claimed beyond what the call sites show**: argument lists below
are "as used", return values are "as used", purpose is inferred from context, and every
entry carries a confidence (high = called with visible args and a visible use of the
result; medium = called but args/result partly unclear; low = name only).

**What "engine-provided" means.** A global is treated as engine-provided when no Lua file
defines it and no Lua file imports it: `game`, `gm`, `net`, `sc2net`, `np_ingame`, `np`,
`gprj`, `vmrk`, `widget`, `gs`, `sound`, `game_sound`, `crs`, `cheat`, `caps`, `r3dRECT`,
`r3dV`, plus the loader builtins `class`, `import`, `importfrom`, `_crssFindOption`
(and `_G.import_table`, which is Lua-defined in `utils.lua`, §2). `luaL_register` /
`lua_register` / `lua_pcall` / `lua_newstate` / `luaL_openlibs` do **not** appear as
strings in either PC exe (0 occurrences) — the Lua binding registration is not done via
exported Lua C-API names visible in the binary. The prior claim of a shared registration
call at `006ece70` for scene/common/multiplayer namespaces is **not re-verified here**
(no disassembly/Ghidra export in this workstream); see §8.

## 1. Counts by module

Distinct dotted call targets (base + method), PS3 Lua:

| Module / root | Distinct functions | Call sites | Nature |
|---|---|---|---|
| `game` (+ `game_sound`) | 18 + 7 | 91 + 126 | **Engine global.** Core game services + sound-event facade |
| `gm` | 3 bases (`GameEventHandler`, `GameEventManager`, `LOADER`) | 7 | **Engine.** Event-handler base class, event manager, scene loader |
| `net` (+ `sc2net`, `np_ingame`, `np`) | LobbyMng 1 base + chained methods; `sc2net.Manager`; `TusManager`; `ScoresContext`; `np.trophy.Manager` | ~70 | **Engine.** Multiplayer/PSN (detail in the networking port's INVENTORY.md, not redone here) |
| `events` | `GetServer` (×134), `CreateServer` | 136 | **Lua module** (`libs/events.lua`): the event server; `Server = class(gm.GameEventHandler)` |
| `utils` | 13 | ~150 | **Lua module** (`libs/utils.lua`): string/time/ptr helpers; `ToVoidPtr` ×63 |
| `add_utils` | 18 | ~256 | **Lua module**: UI text/movie/loading/SBF helpers; `setText` ×168 |
| `datagen` | 2 (`Tbl2Script`, `Script2Tbl`) | 11 | **Lua module**: table↔script serialisation (**`loadstring`-based — see security note §7**) |
| `tickers` | 8 | ~20 | **Lua module**: `Ticker` family (alarms, frame skippers) |
| `dictionary` / `data` / `writer` | 3 / 2 / 1 (`Writer:save`) | 17 / 6 / 5 | **Lua modules**: variable store, save-data read/write |
| `gprj` | 4 | ~12 | **Engine.** App/idle/input: `AppBase:SetIdle/ClearIdle`, `KEY_*`, `DebugRend`, `DlgItemOnInputHandler` |
| `vmrk` | 6 | 12 | **Engine.** Markers/volumes: `IMPORT_MARKER`, `IMPORT_VOLUME`, `VMRKManagerParamsImporter` |
| `widget` | 10 | ~24 | **Engine.** GUI: `gui.Widget(Factory)`, `GameWidgetsFactory`, `NavigationWidget`, `wst*` constants |
| `gs` | 1 base (`GameStatImporter`) + 4 chained methods | 34 | **Engine.** Race stats: laps, current lap, finish |
| `sound` / `game_sound` | 1 / 7 | 14 / 122 | **Engine.** `sound.playSound`; `game_sound.fire*Event`, volumes |
| `crs` | `App:GetTimeSec` | 2 | **Engine.** Logging/time (`crsLogFileLine`, `crs.MSG_*`) |
| `cheat` | `CheatHandler:Instance()` | 2 | **Engine.** Cheat handler (wired to the event server) |
| `caps` | `ControllerCaps:instance()` | 4 | **Engine.** Controller port state |
| `r3dRECT` / `r3dV` | `new_local` | 2 + 2 | **Engine.** Math types |
| Import-module classes (`loader`, `base_loader`, `mp_loader`, `menu`, `options`, `unlock`, `garage`, `ranking`, `points`, `message`, `singleplayer`, `multiplayer`, `psn`, `credits`, `rewards`, `tutorial`, `painting`, `editor`, `lua_input`, …) | ~328 distinct dotted targets in the "Lua-defined" bucket, mostly `self:…` and class methods | ~1,354 | **Lua-defined** classes, exposed via `import()` (§2) |
| Instance/object methods (lobby, room, vehicle, widget nodes, markers, volumes, SWF, …) | 477 distinct colon-method names overall | 396 chained sites | Receivers are objects returned by engine/Lua calls; grouped by receiver in §5–§6 |

Totals: **564 distinct dotted call targets** (236 whose root is not a Lua-defined global +
328 Lua-defined), **2,791 direct + 396 chained call sites**. `game.*` is deliberately the
smallest engine surface — most gameplay logic lives in Lua (`loader`/`base_loader`,
61 KB + 48 KB, the two largest files).

## 2. The module system: `import`, `importfrom`, `import_table`

No Lua file defines `import` — it is an **engine builtin**. Evidence for its semantics:

- `import('utils')` then `utils.StringIt(...)`, `utils.ToVoidPtr(...)` work, although
  `utils.lua` never assigns a `utils` table: it defines bare globals (`empty_func`,
  `FlashRect`, `StringIt`, `ToVoidPtr`, `IsInTable`, `GetCopyTable`, `SWFHandler`, …).
  So `import(name)` loads the file and exposes its globals under a table named `name`.
- `importfrom 'libs' 'utils'` / `importfrom 'system.libs' 'utils'` / `importfrom '.' 'mp_utils'`
  (PC form) is the two-part form: directory + module. 146 import/importfrom statements
  across the PS3 Lua; distinct targets: `add_utils, base_loader, cfg, credits, data,
  datagen, dictionary, editor, events, garage, inputhandler, loader, lua_input, menu,
  message, mp_loader, multiplayer, options, painting, psn, ranking, rewards, singleplayer,
  tblext, tickers, tutorial, unlock, utils, voiceovers, widget, writer`.
- `import_table(name)` is **Lua-defined** (`Support/utils.lua:679-687`): it calls
  `import(something)`, then, if the loaded module has a `_this_` global, replaces the
  module table with `_this_` (with the module as `__index` fallback). This is how the
  `_tbl_*.lua` data files work: each sets `_this_ = {…}`, and after
  `import_table('_tbl_cars')` the data is visible as global `_tbl_cars`. Used for all
  10 `_tbl_*` files (§4).
- `class()` is also engine-provided (used in every Support file, never defined in Lua).
  Lua classes subclass engine classes: `Server = class(gm.GameEventHandler)`
  (`events.lua:1`), `Loader = class(base_loader.Loader)` (`loader.lua:21`),
  `InputHandler = class(gprj.DlgItemOnInputHandler)` (`lua_input.lua:3`).
- `_crssFindOption(nil, 'QuickTest'|'LimitedCheats'|'SkipIntro'|'DebugInfo'|'LogWrite', 0)`
  is an engine builtin that reads launch/config options (used for cheats/debugging, §7).
- `crsLogFileLine('events.lua', -1, crs.MSG_REPORT, 'lua_event', …)` is the engine
  logging call; `crs.MSG_DEBUG/MSG_REPORT/MSG_WARNING` are engine constants
  (`utils.Debug = crs.MSG_DEBUG`, `utils.lua:550`).

## 3. Engine API by module

### 3.1 `game.*` — core game services (18 functions, 91 sites; high confidence)

| Function | Called from (examples) | Args as used | Return as used | Purpose (inferred) |
|---|---|---|---|---|
| `game.SaverLoader:instance():load()` | `Scenes/menu/script.lua:96` | — | — | Load save data (async; result via `onDataLoadingFinished`) |
| `game.SaverLoader:instance():reset()` | `Scenes/menu/script.lua:113` | — | — | Reset save data after a failed load |
| `game.SaverLoader:instance():isSaveDataOwnedByOtherUser()` | `Scenes/menu/script.lua:102, 141` | — | boolean | PSN save-ownership check ("This is not your save data") |
| `game.LoadingScreen:instance():getWidget()` | `multiplayer.lua:905-907`, `menu/script.lua` (×~28 chained `getChildByName`) | — | widget | The loading-screen widget; children `mv_activate`, `txtMissionInfo`, `txtLaps`, `txtHint`, `txtFirst/Second/Third…` are written by Lua |
| `game.LoadingScreen:instance():setVisible(bool)` | `menu/script.lua` (cheat 9) | bool | — | Show/hide loading screen (loading-screen viewer cheat) |
| `game.CommonDataLoader:instance():loadNow(name)` / `:load(name)` / `:unloadAll()` / `:isProcessing()` | `add_utils.lua:363, 463-470`; `base_loader.lua:1409`; `mp_loader.lua:94` | sbf name (+dir, immediate flag) | bool / — | 64-slot common-resource loader (prior doc: slots, states `0x101/0x201/0x401/0x1010/0x2010` — **not re-verified here**) |
| `game.isSbfAlreadyLoaded(name)` | `add_utils.lua:361` | full sbf name | bool | Guard for `load` vs `loadNow` |
| `game.Pictogram:instance():setFileNames(…)` / `:setLayerColor(…)` / `:colorize()` | `garage.lua:295, 307, 309` | car-pic files; layer, H/S/L | — | Garage car preview pictogram |
| `game.getVehicle(name)` | `base_loader.lua:644`, `mp_loader.lua:159, 192` | vehicle/marker name | vehicle object | Look up a vehicle by name; result supports `:getPositionLua(pos, dir)` etc. |
| `game.selectPlayerVehicle(name)` | `loader.lua:119`, `mp_loader.lua:204` | `_tbl_cars[chassis][body].name` / `_buf_my_car` | — | Bind the player's vehicle |
| `game.getSelectedRegion()` | `menu/script.lua:144-145` | — | `'eu'` / `'us'` | Region for the online-play warning |
| `game.isSystemMenuOpen()` | `base_loader.lua:349`, `mp_loader.lua:440`, `loader.lua:590` | — | bool | PS3 system-menu (XMB) open? gates input |
| `game.setPlayerInputDevice(n)` | `base_loader.lua:315`, `mp_loader.lua:454`, `loader.lua:598` | `_G.GameData.entry_pad_number` | — | Pad assignment |
| `game.setForceScreenBlur(bool)` | `base_loader.lua:153, 1397`, `mp_loader.lua:339` | bool | — | Force screen blur (pause/menu transitions) |
| `game.setRenderScale(f)` | `add_utils.lua:149` | `screen_size * 0.3 + 0.7` | — | Render scale from screen-size option |
| `game.activateControllerLayout(veh, scheme)` | `add_utils.lua:152, 161` | vehicle, scheme-1 / 1 | — | Controller layout incl. six-axis |
| `game.enableControllerSensor(veh, flag)` | `add_utils.lua:151, 160` | vehicle, `six_axis` / 1 | — | Six-axis sensor enable |
| `game.lockVehiclesControllers()` / `game.unlockVehiclesControllers()` | `base_loader.lua:337, 675` | — | — | Freeze/unfreeze vehicle input |
| `game.fastReloadMap()` | `loader.lua:604, 626` | — | — | Quick map reload (dev path) |
| `game.playAnimCamera(t)` | `base_loader.lua:357` | `(mission.camera or 30)/30` | — | Play the animated camera |
| `game.EnvironmentFactory`, `game.npc.WalkingNPCFactory` | `_tbl_stuff.lua` (as *values*, not calls) | — | factory | Factories for smashable props / walking NPCs, keyed by marker type |

### 3.2 `game_sound.*` + `sound.*` — audio (7 + 1 functions; high confidence)

| Function | Sites | Args as used | Purpose |
|---|---|---|---|
| `game_sound.fireMusicEvent(name)` | 65 | `'play_music_menu'`, `'play_music_level'`, `'play_menu_garage_switch_car_chassis'`, … | Fire a music event by name |
| `game_sound.fireSFXEvent(name)` | 48 | `'play_hud_positive'`, `'stop_hud_singleplayer_countdown'`, `'pause_all_game_sounds'`, … | Fire an SFX event by name |
| `game_sound.fireEngineEvent(name)` | 2 | (engine sound events) | Engine-loop sound events |
| `game_sound.isBGMusicPlayed()` | 5 | — → bool | Is background music playing |
| `game_sound.setSfxVolume(v)` / `setMusicVolume(v)` / `setEngineVolume(v)` | 2 each | `data['effect_volume'|'music_volume'|'engine_volume']` or 0 | Volume options |
| `sound.playSound(name)` | 14 | `self.sounds.update/update_short/impossible/action/cancel/ok/next/prev`, `_G.standard_menu_sounds.ok` | One-shot UI sound |

No FMOD-level API is visible from Lua — all audio goes through named events. (The
`sound::engine::*` RTTI types in CLASS-STRUCTURES.json are the native side.)

### 3.3 `gm.*` — loader & event base (high confidence)

| Function | Sites | Purpose |
|---|---|---|
| `gm.LOADER.Instance():LoadMap(name)` | 4 (`menu/script.lua`: `LoadMap('default')` on `DEFAULT_MISSION_CHEAT`; `LoadMap(mission.sbf)`) | Request a scene load; returns bool acceptance (prior doc: wrapper `0062d730`, vtable `+0x08` → `00469cd0`, `gm::LOADER` vtable `0096a514` — **addresses not re-verified here**; string `gm::LOADER` verified at unpacked-exe offset `0x5694c8`) |
| `gm.GameEventHandler.construct(self)` | 1 (`events.lua`) | Base-class constructor for the Lua event `Server` |
| `gm.GameEventManager:instance()` | 2 | Native event manager singleton (Lua `Server` registers into it via `add_utils.lua:403` `cheat.CheatHandler:Instance():setGameEventsHandler(srv)` — the native cheat handler is wired to the same server) |

Also: `gm.LOADER` vs `game.CommonDataLoader` are two different loaders — scene loading
vs the 64-slot common-resource loader. `LoadScene`/`ForceUnloader`/`GetSBFLoader` strings
are present in the PC exe (1 occurrence each) and are the prior doc's Lua binding names
for the same subsystem; their exact Lua spelling on PC is not established here.

### 3.4 `net.*` / `sc2net` / `np_ingame` / `np` — multiplayer & PSN (cite, don't redo)

Full inventory: **`~/workspace/reverse/smashcars-steam/INVENTORY.md`** (43 direct PSN/native
call sites, lobby/room method tables, PSN class surface, TUS mapping, room-message
protocol) and **`INTERFACE.md`** (Steam adapter contract). Reused here, not repeated.
Verified additions/corrections from this workstream:

- PS3 line numbers (verified in this pass): `multiplayer.lua:172` `createAndJoinRoom(6,
  false, false, false, ' Map:N Laps:N END')`; `:466/:484/:517/:803` `activeLobby()`;
  `:482` `activate()`; `:600` `searchRandomRooms(0, 20)`; `:637`
  `joinRoom(getFoundRoom(0, idx-1))`; `:890` `sc2net.Manager:instance():associateNames(car,
  name)`; `:893` `passConnexionsToManager(local_car)`; `psn.lua:11-13` PSN construction +
  `onNpTusReadFinished`/`onPSNConnect` subscriptions; `mp_loader.lua:389`
  `np_ingame.TusManager:instance():startWriteData(datagen.Tbl2Script(_G.GameData.TUS))`.
- Event subscriptions (verified): `onSearchComplete` (`multiplayer.lua:68`, handler `:606`
  `(source_lobby, operationHandle, destionationSlot, totalMatched)` — note the original
  typo `destionationSlot`); `onRoomJoinComplete` (`:69`, handler `:550` `(source_lobby,
  operationHandle, room)`); `onRoomMessage` (`:17, :72`, handler `:944` `(source_lobby,
  room, sender, msg)`); `onConnexionComplete` (`:73`, handler `:854` `(source_lobby,
  operationHandle, connectedUsers)`); `onMasterConnectionBroken` (`:79`, handler `:798`);
  `onAllMachinesAreLoaded` (`mp_loader.lua:27`, handler `:264`);
  `onLobbyDeactivated` (`:78`, handler `:539`); `onRoomLeaveComplete`, `onRoomInternalUpdate`,
  `onSendInvitationFinished`, `onInvitationQueueNonEmpty` (handler `:330`), `onNetworkConnected`
  (handler `:1081` `(isOK)`).
- Room chained methods verified in PS3 Lua: `extNumPlayers` ×13, `intMemberName(i)` ×15,
  `intLocalUserName` ×13, `extIsLocalUserOwner` ×6, `lock()`/`unlock()` ×3 each,
  `extCustomAttribute` ×1, `extOwnerName` ×1, `extIsOpened` ×1, `extMaxPlayers` (via
  `add_utils.a_of_b`, `multiplayer.lua:363`). The `ext…`/`int…` prefix convention
  (external = room state, internal = local user) is visible at the call sites.
- `np.trophy.Manager:instance():isTrophyUnlocked(i)` / `:unlockTrophy(i)` (menu cheat 6,
  `menu/script.lua`) and `np_ingame.ScoresContext:createContext()` (`ranking.lua:88`,
  leaderboard context — out of scope for the networking port per INVENTORY.md §2).
- **Correction to INVENTORY.md §6:** it says mp02/mp05/mp08/mp10/mp11/mp12 "have no
  cfg.lua in the extraction". Wrong for mp10/11/12 (distinct `cfg.lua` payloads exist)
  and misleading for mp02/05/08: their cfg records exist but are **deduplicated** —
  mp02 reuses mp01's cfg (same SHA `7c8a7711…`), mp05 reuses mp03's cfg, mp08 reuses
  mp06's cfg (see `Index/scene_script_manifest.csv`). See §5.

### 3.5 `gs.*`, `gprj.*`, `vmrk.*`, `widget.*`, `crs`, `cheat`, `caps`, `r3d*`

| Function | Sites | Args / return as used | Purpose |
|---|---|---|---|
| `gs.GameStatImporter:instance():setNLapsFromScript(n)` | 3 (`loader.lua:59, 71`) | laps from mission / 1 | Race lap count for stats |
| `gs.GameStatImporter:instance():getNLaps()` | 10 | — → int | Lap count (HUD, KO logic) |
| `gs.GameStatImporter:instance():getCurrentLap(veh)` | 13 | vehicle → int | Current lap of a vehicle (KO detection) |
| `gs.GameStatImporter:instance():onVehicleFinished(veh, time)` | 3 | vehicle, `timers.main.etimer` | Report a finisher to stats |
| `gprj.AppBase:SetIdle()` / `:ClearIdle()` | 4 / 3 | — | App idle state (pause/menu) |
| `gprj.App:IsIdle()` | 1 | — → bool | Idle query |
| `gprj.DebugRend.isDebugRender(name)` | 1 (`add_utils.lua:69`, `'ShowAllChecks'`) | name → bool | Debug-render toggle |
| `gprj.KEY_ENTER/KEY_ESC/KEY_LEFT/KEY_RIGHT` | (constants) | — | Key codes for dialogs |
| `gprj.DlgItemOnInputHandler` | (base class, `lua_input.lua:3`) | — | Input-handler base |
| `vmrk.IMPORT_MARKER:GetMarkerCount()` / `:GetMarker(i)` / `:GetMarkerByName(n)` / `:GetMatr()` | 1 / 1 / 4 / 1 | — | Scene markers (volumes, spawn points, AI paths) |
| `vmrk.IMPORT_VOLUME:GetVolumeByName('vol_limit')` / `:GetVolume()` | 2 / 1 | — | Named volumes (track limits) |
| `vmrk.VMRKManagerParamsImporter:instance():getMarkerTypeName(t)` | 3 | game-type → name | Marker type names for the editor |
| `vmrk.isMatrOriginInVolume(matr, vol)` | 1 | matrix, volume → bool | Point-in-volume test |
| `widget.gui.WidgetFactory:instance()` | 4 | — | Widget factory singleton |
| `widget.gui.Widget.getAsFlashMovieWidget / getAsFlashTextControllerWidget / getAsFlashMovieControllerWidget / getAsTextWidget` | 2 / 1 / 1 / 1 | widget → cast | Downcasts of widget nodes |
| `widget.gui.GameWidgetsFactory.getAsRotateView3DWidget` / `:getAsNitroAdditionalWidget` | 3 / 1 | — | 3D view / nitro widgets |
| `widget.gui.NavigationWidget:setEnabled` | 3 | bool | Nav widget enable |
| `widget.gui.registerNavigationEventHandler` | 7 | — | Nav event wiring |
| `widget.gui.setTextWithParams` | 1 | — | Parameterised widget text |
| `widget.gui.wstAnimationStopped / wstAnimationInterrupted / wstFocusIn / wstFocusOut / wstNavDownPressed / wstNavEnterPressed / wstNavEscPressed / wstShow` | (constants, `add_utils.lua:354-363`) | — | Widget state/event enum values mapped to Lua event names |
| `crs.App:GetTimeSec()` | 2 | — → seconds | Engine clock |
| `cheat.CheatHandler:Instance():setGameEventsHandler(srv)` | 1 (`add_utils.lua:403`) | event server | Wires the native cheat handler to the Lua event server |
| `caps.ControllerCaps:instance():isPortConnected(i)` | 4 (`menu/script.lua`, i = 1..7) | port → bool | "No controllers" detection |
| `r3dRECT:new_local(x1,y1,x2,y2)` / `r3dV:new_local(…)` | 2 / 2 | — → object | Engine math-type constructors (Flash rects, vectors) |

## 4. Lua-defined modules (via `import()`)

Each file below is a Lua module; its globals become `module.*` after `import('name')`.
Only the most-called functions are listed; the full call inventory is in the counts of §1
and the 496 defined functions are enumerable from the source.

| Module (file) | Key functions used | Notes |
|---|---|---|
| `utils` (`libs/utils.lua`, 19,988 B) | `ToVoidPtr(veh)` ×63, `NextCyclic/PrevCyclic` ×13/×12, `GetTimesStr(2)` ×8/×13, `GetMinutesStr` ×7, `GetCopyTable` ×5, `NextWithLimit/PrevWithLimit` ×5, `IsInTable`, `StringIt`, `RandomElement`, `MinMax`, `SWFHandler`, `Fader`, `empty_func`; also defines `_G.import_table`, `_G.string:is_ends/is_begins`, `SetDebugMetaTable`, log levels `Debug/Info/Warning/Error/Critical/Fatal` | The workhorse. `ToVoidPtr` is the vehicle-identity key (pointer-as-key tables). |
| `add_utils` (`add_utils.lua`, 25,788 B) | `setText(widget, txt, …)` ×168, `playMovie(widget)` ×28, `setARGBSc` ×10, `loadSbf(name, dir, immediate)` ×8, `SetUpOptions` ×7, `setLoading` ×6, `setFrame` ×4, `recolorCar`, `setCarParams`, `updateStatsText`, `ResetGameData`, `getGameData`, `versionFilter`, `compareTableFields/copyTableFields`, `a_of_b`, `all_markers` | UI + loading + save-data glue. `loadSbf` is the common-data entry point (`game.isSbfAlreadyLoaded` → `load`/`loadNow`). |
| `events` (`libs/events.lua`) | `GetServer()` ×134, `CreateServer(list, handle_once, decode, spam)` ×1; `Server` methods `Add/Remove/SetUp/Destroy/CreateEvents/HandleEventOnce/onGLEEvent` | §6 for the event list. Server holds `handlers`, `queue`, weak `returns`. |
| `datagen` (`libs/datagen.lua`) | `Tbl2Script(tbl)` ×5, `Script2Tbl(str)` ×6 | Table↔Lua-script serialisation. `Script2Tbl` is `loadstring`-based: **never execute peer data** (see §7). Templates: `script/str/tbl/func/other`. |
| `tickers` (`libs/tickers.lua`) | `NonStopAlarm` ×6, `IdleSensitiveStopAlarm` ×6, `FrameSkiper` ×2, `IdleSensitiveNonStopAlarm` ×2, `IdleSensitiveNonStopLocalAlarm`, `StopAlarm`, `DeleteAll` ×2; classes `Ticker/SysTicker/NonStopRandomAlarm/…` | Frame/timer callbacks; `Ticker = class(SysTicker)`. |
| `dictionary` (`log_ed/dictionary.lua`) | `getLocalValue` ×10, `createLocalVariable` ×4, `changeLocalValue` ×3 (+ `getGlobalValue/createGlobalVariable/…` in `graph.lua` use) | The `createVariable/getValue/changeValue` tree store behind the in-game variable editor/graph tool. |
| `data` (`libs/data.lua`) | `ReadData()` ×3, `WriteData(GameData)` ×3 | Save-data serialisation (`SAVE_SIZE = 16*1024`, `_SAVE_VERSION_` in `writer.lua`). |
| `writer` (`writer.lua`) | `Writer:save()` ×5 | Save writer object. |
| `loader` / `base_loader` / `mp_loader` | `Loader('name')` constructors; `Loader:checkBasicMPState`, `:debugSay`, `:result`, `:onCheatPressed`, `:statisticsUpdate`, … | The race loaders. `base_loader.lua` (61,651 B) is the shared race logic; `loader.lua` (48,078 B) the SP loader; `mp_loader.lua` (24,780 B) the MP loader. |
| `menu` / `message` / `options` / `unlock` / `garage` / `ranking` / `points` / `singleplayer` / `multiplayer` / `psn` / `credits` / `rewards` / `tutorial` / `painting` / `editor` / `lua_input` / `screen_switcher` / `simple_dialogs` / `graph` / `strext` / `tblext` / `voiceovers` | Classes `Menus`, `Message`, `Options`, `Unlock`, `GarageMenu`, `Board/Ranking`, `Menu` (points), `SinglePlayer`, `MultiPlayer`, `PSN`, `Credits`, `Tutorial`, `Rewards`, `Painting`, `Editor`, `InputHandler`, `Switcher`, `Dialog/OkDialog/BackDialog/YesNoDialog`, `Graph/Node/Base` | One class per menu/race concern; all constructed by `MenuLoader` (`Scenes/menu/script.lua`) or the scene `Loader`. `editor.lua` is the marker editor (§7). |

## 5. Scene script / cfg format

**Entry point.** Every scene's `script.lua` is 2–3 lines, e.g. `Scenes/m01/script.lua`
(48 bytes, all m-scenes identical apart from the name):
```lua
import('loader')
ldr = loader.Loader('m01')
```
MP scenes use `mp_loader`: `import('mp_loader'); loader = mp_loader.Loader('mp02')`.
The menu scene is the exception: `Scenes/menu/script.lua` (~19 KB) builds the whole
`MenuLoader` (imports 20 modules, constructs all menus, §6–§7).

**`cfg.lua` fields** (loaded by the loader via `import('cfg')`; `base_loader.lua:174, 346-347, 371, 491-492, 642-643`):

| Field | Type | Example / notes |
|---|---|---|
| `common_data_list` | list of strings | Always `{'mediterranean'}` in every PS3 cfg — the shared common `.sbf`. Loaded via `add_utils.loadSbf` with the `common/` prefix. |
| `pass_order` | list of `volN` names | Checkpoint volume order, e.g. m01/mp01 `{'vol3','vol1','vol4','vol2'}`; m03 `{'vol1','vol2','vol4','vol5','vol6','vol7','vol3'}`. `Loader.pass_order = cfg.pass_order`. Per-scene values tabulated below. |
| `use_time` | bool | `true` in `default`/m01–m12 cfgs; absent in mp cfgs. Time-attack mode flag (inferred). |
| `laps` | int | `default` cfg only: `laps = 12`. Race laps otherwise come from `_tbl_missions` / `_tbl_mp_missions`. |
| `music` | `{start, stop}` | `{start = 'play_music_level', stop = 'stop_music_level'}` in every race cfg. Fired via `game_sound` on load/unload (`base_loader.lua:346-347, 1419-1420`). |
| `ai_list` | list of `{name, colors={{column,row}×4}}` | Only m01, m03, m05, m06, m07, m09, m10 (7 AI cars, names `ai_1`…`ai_7`, chassis Firestorm/Buffalo/Puncher with palette coordinates). m02/m04/m08/m11/m12 and all mp cfgs have **no** `ai_list` — their AI roster is presumably built elsewhere or empty. |
| `count_object` | `{name = …}` | Referenced at `base_loader.lua:157` (`cfg.count_object.name == mrk_type`); no PS3 cfg in the export sets it. Possibly a cut/unused field. |

**Per-scene cfg table (PS3).** `menu/cfg.lua` exists but is empty of these fields (menu-only).
mp02/mp05/mp08 cfgs are deduplicated copies (same payload SHA as mp01/mp03/mp06):

| Scene | pass_order | ai_list | music |
|---|---|---|---|
| default | vol1, vol2, vol3 | — | level | laps 12, use_time |
| m01 / mp01 (+mp02 reuses mp01 cfg) | vol3, vol1, vol4, vol2 | 7 (m01 only) | level |
| m02 | vol3, vol1, vol4, vol2 | — | level |
| m03 / mp03 (+mp05 reuses mp03 cfg) | vol1, vol2, vol4, vol5, vol6, vol7, vol3 | 7 (m03 only) | level |
| m04 / mp04 | vol7, vol6, vol5, vol4, vol2, vol1, vol3 | — | level |
| m05 | vol1, vol2, vol4, vol5, vol6, vol7, vol3 | 7 | level |
| m06 / mp06 (+mp08 reuses mp06 cfg) | vol1, vol3, vol2 | 7 (m06 only) | level |
| m07 / mp07 | vol3, vol1, vol2 | 7 (m07 only) | level |
| m08 | vol1, vol3, vol2 | — | level |
| m09 / mp09 | vol3, vol1, vol4, vol5, vol6, vol7, vol2 | 7 (m09 only) | level |
| m10 / mp10 | vol6, vol5, vol4, vol1, vol3, vol2 | 7 (m10 only) | level |
| m11 / mp11 | vol3, vol1, vol4, vol5, vol6, vol2 | — | level |
| m12 / mp12 | vol2, vol1, vol4, vol5, vol6, vol7, vol3 | — | level |

## 6. The event system (`events.GetServer()`)

`Support/events.lua`: `Server = class(gm.GameEventHandler)`; `CreateServer(events_list,
handle_once_list, decode, spam_events)` creates the singleton `Instance`;
`GetServer()` returns it. Methods: `Add(name, self)`, `Remove(name, self)`,
`SetUp()`, `Destroy()`, `CreateEvents(name, handle_once)`, `HandleEventOnce(name, …)`,
`onGLEEvent(name, key_list)` (graph-editor events via `_G.GRAPH_REVERSE`). The engine
fires native events into this server; Lua handlers are methods named `on<Event>` on the
subscribing object. 105 `Add` subscriptions, 72 distinct events:

- **Lifecycle:** `OnFinished`, `OnUnloadBefore`, `onMenuEntered`, `onDataLoadingFinished`,
  `onDataSavingFinished`, `onCommonDataProcessingFinished`, `onSystemMenuOpen`,
  `onSystemTerminating`, `onVideoEnded`, `onPadPortChange`.
- **Race:** `onVehicleFinished`, `onVehicleRespawned`, `onVehicleFlipped`,
  `onVehiclePlaceChanged`, `onVehicleRightWay`, `onVehicleWrongWay`, `onPlayerBoostChanged`,
  `onPlayerDrifting`, `onPlayerLanded`, `onPlayerPassUnderneathCar`, `onPlayerHitNpc`,
  `onPlayerEnterVolume`, `onPlayerLeaveVolume`, `onAiEnterVolume`, `onAiLeaveVolume`,
  `onPlayerCollidedWithObject`, `onAiCollidedWithObject`, `onPlayerBrokeObject`,
  `onPlayerDamagedAi`, `onAiDamagedPlayer`, `onNpcKickedAi`, `onNpcKickedPlayer`,
  `onCarExplosion`, `onCarExplosionFinished`, `onRespawnButtonPressed`,
  `onAnimCameraFinished`, `onFinishCutSceneFinished`, `onWinnerCutSceneFinished`,
  `onPlayerRotationFinished`.
- **Network:** `onNetworkConnected`, `onNetworkDisconnect`, `onPSNConnect`,
  `onNpTusReadFinished`, `onSearchComplete`, `onRoomJoinComplete`, `onRoomLeaveComplete`,
  `onRoomInternalUpdate`, `onRoomMessage`, `onConnexionComplete`, `onSendInvitationFinished`,
  `onInvitationQueueNonEmpty`, `onUserInvitationAccepted`, `onLobbyDeactivated`,
  `onMasterConnectionBroken`, `onAllMachinesAreLoaded` (§3.4).
- **Scores:** `onNpScoreContextInitFinished`, `onNpScoreInitFinished`,
  `onNpScoreLocalSubmitted`, `onNpScoreLocalUpdated`, `onNpScoreTableUpdated`.
- **UI/input:** `onWidgetLuaEvent` (×11 subscriptions — the main menu-button channel;
  payloads are strings like `'MainMenu\\luaGoToMultiPlayer'`, matched with
  `ev_data:is_ends('\\luaGoTo…')`, see §7), `onDlgInput`, `onSwfDlgItemFinish`,
  `onNavigationWidgetExtendedEvent`, `onCheatPressed` (×3), `onBGMusicChanged`.
- **Editor:** `onAddMarker`, `onDeleteMarker`, `onMarkerMove`, `onMarkerRotate`,
  `onMarkerScale`, `onMarkerSel` (§7).

**`_G.GameData` top-level fields** (save + session state; access counts in PS3 Lua):
`options` ×89, `stats` ×81, `MP_params` ×75, `unlocked` ×70, `cur_chassis` ×53,
`cur_body` ×49, `cur_block` ×49, `passed` ×36, `cur_mission` ×27, `colors` ×19,
`TUS` ×14 (MP stats: gold/silver/bronze/races + `state` string), `entry_pad_number` ×16,
`_Never_Saved_` ×2, `new_cur_block`/`new_cur_mission`, `haveSeenTutorial`. `TUS.state`
takes values `"IN GARAGE"`, `"READY"`, … (set in `menu/script.lua:onMenuEntered`).

## 7. Developer / debug functions and cut content

**Cheats — all live in the shipped scripts, gated by `_crssFindOption(nil,
'LimitedCheats', 0)` (and `onCheatPressed` event):**

- **Menu** (`Scenes/menu/script.lua:onCheatPressed`, cheat numbers 0–9): 0 =
  `unlock.MasterUnlock()` (also reachable via the commented-out `DIRTYHACK` in
  `finishDataProcessing`); 1 = push Rewards; 2 = toggle `ALLOW_MULTIPLAYER_CHEAT`
  (lets `MultiPlayer:Initialize` proceed offline, `multiplayer.lua:465`); 3 = font viewer
  (cycles `font_viewer_fonts` on the `Empty` menu); 4 = toggle `DEFAULT_MISSION_CHEAT`
  (loads the `default` scene directly, `playMission`); 6 = unlock trophies 0/5 then 1/2/3
  (`np.trophy.Manager`); 7/8 = menus fade in/out; 9 = in Lobby, toggle `CHEAT_TUS_EDIT`
  (edit TUS fields in place); otherwise toggle the loading-screen viewer (cycles
  `add_utils.helpText` hints).
- **Race loader** (`Support/loader.lua:onCheatPressed`, `loader.lua:796-860`): 0 = `guano()`
  ("CHEAT: Guano"); 1 = message viewer (cycles `MESSAGES_LIST`: OUT OF TRACK, BAD ACCIDENT,
  SHORTCUT, FINAL LAP!, FINISH!, SMASH!, …); 4 = cycle `CHEAT_MISSION_END` 0–4, resolved by
  `onDebugTimer` to lose / bronze / silver / gold in 3 s (`CHEAT_WINS_MSG`); 5 = toggle
  wrong-way detection; 6 = +50 stars (`useStars('cheat', true)`); 7 = unlimited play
  (`mission_ended = true`); 8 = hide HUD; 9 = `editor:restaff()`. A commented-out block
  (0–4 = instant gold/silver/bronze/lose) shows an older cheat mapping. `mp_loader.lua:288`
  `onCheatPressed` is an **empty stub**.
- **Options:** `_crssFindOption(nil, 'QuickTest', 0)` (`loader.lua:69` — quick-test path,
  also the `QuickTest` literal in PC `scripts.ga`); `'SkipIntro'` (menu → MainMenu);
  `'DebugInfo'` (enables `Loader:debugSay(txt)` → HUD `txtDebug`, `base_loader.lua:302-307`);
  `'LogWrite'` (`utils.lua:558`).
- **Debug rendering/logging:** `gprj.DebugRend.isDebugRender('ShowAllChecks')`
  (`add_utils.lua:69`); `crsLogFileLine(…)`; `utils.Debug/Info/Warning/Error/Critical/Fatal`
  levels; `SetDebugMetaTable`.
- **Marker editor** (`Support/editor.lua`, `Editor = class()`): subscribes to the six
  marker events; `onAddMarker` creates objects from `_tbl_stuff[mrk_type]` via
  `subtbl.type:createByName(subtbl.mesh_name)` and `:place(marker:GetMatr())`;
  `restaff()` re-places all markers. This is a shipped in-game editor, not cut content —
  but it is the mechanism a TrackStudio-style tool would mirror.

**Cut / unused / PC-only items:**

- `mp_bomb_tag_loader.lua` — **PC only** (in PC `scripts.ga`, absent from PS3 export).
  A bomb/tag MP mode loader. No PS3 counterpart; contents not decoded (see §9).
- `server_connection.lua`, `controllers_helper.lua`, `hud.lua`, `mp_utils.lua`,
  `levels/menu/ownServer/ranking.lua`, `levels/menu/profile.lua`,
  `levels/menu/steam/ranking.lua` — **PC only** (in PC `scripts.ga`, absent from PS3).
  `steam/ranking.lua` is presumably the PC (Steam) replacement for the PSN
  `np_ingame.ScoresContext` leaderboards. Not decoded here.
- `levels/break_off_test/` and `levels/effectsTest/` (`cfg.lua` + `script.lua`) —
  **PC only** test scenes. `break_off_test` and `effectsTest` strings occur 2×/3× in both
  PC `scripts.ga` variants. No PS3 counterpart.
- `'vr'` prefix check — the PC `scripts.ga` literals contain `is_begins('vr'` (in the
  `utils.lua` region); **no `vr` scene or check exists in the PS3 Lua**. Unresolved:
  needs `.ga` decoding. Possibly Virus Run leftovers; do not assert a VR mode exists.
- `"Please Buy Game"` string — present in **both** PC `scripts.ga` variants (1×), absent
  from PS3 Lua. Context not recovered (packet encoding); possibly a demo/purchase check
  in PC-only menu/garage code. Unresolved.
- `_tbl_data.lua`: `bad_accident_pause` marked "not used at the time" (in-file comment).
  `cfg.count_object`: referenced in code, set in no shipped cfg. `Loader:onCheatPressed`
  contains the commented-out older cheat block. `MenuLoader` contains a commented-out
  `pass_to_reward_frame` table ("where this table is used?").
- `_tbl_nitro.lua` contains a `['cheat'] = 0` entry (nitro reward class named "cheat").

## 8. Prior-claim verification table (prior docs vs this workstream)

| Prior claim (source doc) | Check in this workstream | Verdict |
|---|---|---|
| 313 RTTI types (FINDINGS.md) | typesTable.txt parses to exactly 313 rows | **Verified** |
| Lobby wrappers: `activate 0061da90→00433ea0`, `activeLobby 0061e520→00433f60`, `createAndJoinRoom 0061cfa0→00696030`, `joinRoom 0061cf40→00695ec0`, `searchRandomRooms 0061cdc0→00695d50`, `searchRooms 0061ce70→00695e00` (FINDINGS.md) | All six **names** present as strings in both PC exes (counts: `activate` ×13, `activeLobby` ×1, `createAndJoinRoom` ×4, `joinRoom` ×4, `searchRandomRooms` ×4, `searchRooms` ×4; lobby names cluster at file offsets `0x536d01–0x537f9c` with a second cluster at `0x53cb27–0x53cc94` and RTTI copies at `0x5b58ab–0x5b6ef7`, consistent with a registration table + RTTI). **Addresses not re-verified** (no disassembly/Ghidra export supplied) | **Names verified; addresses NOT re-verified — still prior-claim only** |
| Callbacks `onSearchComplete 00695860`, `onRoomJoinComplete 006958b0`, `onRoomMessage 006959a0`, `onConnexionComplete 006959f0`, `onMasterConnectionBroken 00695b30`, `onAllMachinesAreLoaded` string at `004704ea` (PHASES-4-6.md) | All six names present ×5 each in both exes; PS3 Lua handler signatures verified (§3.4). **Addresses not re-verified** | **Names + Lua handlers verified; addresses NOT re-verified** |
| Shared Lua registration call `006ece70` (ENGINE-ARCHITECTURE.md) | No disassembly available here; `luaL_register`/`lua_register` strings absent (0×) | **UNVERIFIED in this workstream** |
| `LobbyMng` vtable `00966f1c`, `gm::LOADER` vtable `0096a514` (FINDINGS.md / ENGINE-ARCHITECTURE.md) | `gm::LOADER` string verified (1×, offset `0x5694c8`); vtable addresses not checked | **UNVERIFIED** |
| Stock menu `script.lua` routes `luaGoToMultiPlayer` to Options, lines 243–244 (FINDINGS.md) | **PS3** menu script routes it at line 193 to `self.multiplayer:goTo()` — *not* to Options. PC `.ga` not decoded, so the PC claim can be neither confirmed nor refuted here; but it is a **PC-vs-PS3 difference if true** (the PC build shipped single-player-only, so routing the MP button to Options would be the cut-down behaviour). `luaGoToMultiPlayer` is 0× in both PC exes (expected: it is a Lua/SWF string, not a native symbol) | **PC claim UNVERIFIED here; PS3 contradicts it (different routing)** |
| PC `Multiplayer.lua`: `activate` line 599, `activeLobby` 601, `searchRandomRooms` 727 (FINDINGS.md) | PS3 `multiplayer.lua`: `activate` :482, `activeLobby` :466/:484/:517/:803, `searchRandomRooms` :600. PC line numbers not re-verified (`.ga` not decoded). Raw-byte search for those names in PC `scripts.ga` returns 0 — **inconclusive, not disproof**: the `.ga` payloads are packet-encoded and long identifiers are split (see §9) | **PC line numbers UNVERIFIED here; PS3 equivalents verified** |
| `net::lobby::LobbyMng` as a contiguous string | 0× in both exes (parent's check, re-confirmed here). `net::lobby` 1×, `LobbyMng` 3× separately — the full name exists only in mangled RTTI form / split across entries | **Confirmed absent as a contiguous string** |
| `onSearchComplete`, `onRoomMessage`, `gm::LOADER`, `SBF_LOADER_FAST`, `axlesSuspensionLengths` present as strings (parent's check) | Re-confirmed: ×5, ×5, ×1, ×3, ×1 in both exes | **Verified** |

## 9. PC `scripts.ga`: live vs stock vs PS3

**Three variants exist; do not conflate them.**

| Variant | SHA-256 | Notes |
|---|---|---|
| Stock (backup) | `69ed6d9a…79e56c` | `scripts.ga.pitlane-backup`; matches the prior docs' stock hash |
| Prior "modded" (not present here) | `7748470c…` (from FINDINGS.md) | Seen by the prior workbench; file not in this workspace |
| **Live (this install)** | `3a4f691b…aebdf…` (full in §0) | Matches **neither** of the above — a third variant |

**Live vs stock (byte comparison, this workstream).** Same size (229,906 bytes), same
82 embedded source paths (`D:\SC2\Work\Prog\Scripts\…`), identical printable-literal
text before offset 151,364 and after 170,005. **All 17,564 differing bytes sit in one
span, 151,364–170,004, inside the `libs/utils.lua` entry** (its path marker is the last
source path before the span; `loader.lua` is the first after it). The recoverable Lua
vocabulary in the span is the same in both files — the difference is in the packet
framing/encoding, *plus one substantive addition in the live file only*:

- **Live-only hook (the PitLane mod).** At live offset ~169,684, in the tail of
  `utils.lua`, the live file contains code the stock file does not (0 occurrences in
  stock): `root = os.getenv("LOCALAPPDATA")`, `file = io.open(root ..
  "\\SmashCars-PitLane\\garage.lua", "rb")`, `:read("*a")`, and `pcall(setfenv(…))`
  with a `"@Pit Lane"` chunk name. I.e. **the live `scripts.ga` executes an external
  `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` at load time**. That file is not in
  this workspace; its contents are unknown. Security note: this is arbitrary-Lua
  execution from a user-writable path — the same `loadstring`/`setfenv` hazard as
  `datagen.Script2Tbl` (§7). Whether the rest of `utils.lua` differs semantically
  cannot be settled without the `.ga` packet decoder (parallel asset-format workstream;
  the prior workbench's `resource` command claims jkGA v5 directory/packet reading).
- `"Please Buy Game"` occurs 1× in **both** variants; `mp_bomb_tag` 2×, `steam` 2×,
  `server_connection` 1× in both — those PC-only files are stock, not part of the
  PitLane delta.

**PC entry list (82 embedded source paths, identical in live and stock).**
Top level: `_tbl_car_unlocks/_tbl_cars/_tbl_credits/_tbl_damage/_tbl_data/_tbl_missions/
_tbl_mp_missions/_tbl_nitro/_tbl_palette/_tbl_stuff`, `add_utils`, `base_loader`,
`controllers_helper`, `editor`, `hud`, `loader`, `menu`, `message`, `mp_bomb_tag_loader`,
`mp_loader`, `mp_utils`, `options`, `points`, `psn`, `server_connection`,
`simple_dialogs`, `unlock`, `writer`; `libs/`: `data, datagen, events, lua_input,
screen_switcher, tickers, utils`; `log_ed/`: `dictionary, graph, strext, tblext`;
`levels/`: `break_off_test, default, effectsTest, m01–m12, menu` (each `cfg.lua` +
`script.lua`) and `levels/menu/`: `Credits, GarageMenu, Multiplayer, Rewards,
SinglePlayer, Tutorial, cfg, ownServer/ranking, painting, profile, ranking,
steam/ranking, script`.

**PC vs PS3 layout differences.** PC uses `levels/<scene>/` (PS3: `Scenes/<scene>/`),
flat top-level modules (PS3: `Networking/` + `Support/`), `libs/` (PS3: `Support/`),
`log_ed/` (PS3: `Support/log_ed/`). PC has no `Networking/` directory but has the same
`psn.lua`/`mp_loader.lua`/`base_loader.lua` at top level. PC-only files are listed in
§7. PS3-only in this comparison: the `Networking/` grouping itself and the per-scene
`.sbf` script bundles (26 scene bundles, 937 records, 91 distinct payloads).

## 10. Mission / table data format (`_tbl_*.lua`)

All `_tbl_*` files are plain Lua tables loaded via `import_table` (§2): the file sets
`_this_ = {…}` (plus a `_list_` in `_tbl_credits.lua`, later converted), and the table
becomes the global `_tbl_<name>`. No binary format — plain text, human-editable.

| File | Bytes | Contents |
|---|---|---|
| `_tbl_cars.lua` | 8,970 | Car catalogue: `directory='common/vehicles/'`, `frame_no=34`, `visual_damage_threshold=0.1`; per chassis `{mesh, frames={open,locked}, screen_name, speed/nitro/control/stability ratings, offset, frame_no, {bodies…}}`. Chassis names incl. MONSTER/Puncher/Firestorm/Buffalo. |
| `_tbl_missions.lua` | 9,248 | SP missions: `frame_no=5`, `counted_objects={[13]=true,[18]=true}`, `min_smash_time=1`, `smash_bonus_time=0.001`, `min_car_smash_time=1`; `terrains={mediterranean={map='mvMediterranean',…}}`; blocks `[1]–[4]` each `{frames={passed,gold,silver,bronze,open,locked}, map='mvBlock_N', header, descr, missions…}` with per-mission `type/win_cond/laps/sbf/shortcuts`. |
| `_tbl_mp_missions.lua` | 3,431 | 12 MP missions, `Round Race`: `{laps=5 or 3, map=0–11, mapMovie='mvMission_1–12', sbf='mp01–mp12', frames={passed,gold,silver,bronze,open,locked}, block=1–4, type, descr, shortcuts=0–3}`. |
| `_tbl_car_unlocks.lua` | 3,256 | `[block][mission/'complete']['gold'/'silver'/'bronze']` → unlock lists; entry = `{m/b/s, body index?, layer index?}` (comment documents the scheme). |
| `_tbl_palette.lua` | 1,445 | Paint palette: rows of `{H,S,L}` triples + `__asHSL` conversion. |
| `_tbl_damage.lua` | 1,072 | Object-type → damage: `[-1]=1` default; `[10]/[11]=10`; `[12]–[19]=35` (wheel, can, rock, wood, "arbuz", pot, cola, bottle…). |
| `_tbl_nitro.lua` | 322 | Nitro rewards: `[1..5]=0.15–1.0`; `Drift=0.15`, `Shortcut=0`, `Object smashed=0.15`, `Under moving car=0.5`, `Under static car=0.1`, `AI Hit=0.075`, `NPC Hit=0.5`, `New lap=0.25`, `cheat=0`. |
| `_tbl_data.lua` | 385 | Tunables: `out_of_track_pause=0.75`, `bad_accident_pause=0.75` (unused), `wrong_way_appear_delay=0.5`, `wrong_way_respawn_delay=2`, `wrong_way_sound_delay=1`, `ko_message_pause=1`, `npc_kick_strength=1`, `car_reset_tick_time=0.7`, `car_reset_max_time=1.3`, `car_reset_text_time=0.4`. |
| `_tbl_stuff.lua` | 6,596 | Marker-type → object: `['Barrel/heavy1']={type=game.EnvironmentFactory, mesh_name='barrel1'}`, … barriers, cones, chairs, wheels; `['NPC/walkingWoman_w_1']={type=game.npc.WalkingNPCFactory, mesh_name='woman_w_01'}`; `directory='common/stuff/'`. |
| `_tbl_credits.lua` | 3,859 | Credits roll: `_list_` of `{company, logo, title, names…}` (CREAT STUDIOS, INC.; producer Alexander Alexandrov; lead designer Anatoly Rehlov; …). |

## 11. Honest limits

1. **PC Lua is not fully decoded.** `.ga` packet decoding is the parallel asset-format
   workstream's job (the prior workbench claims a reader; its source was not supplied).
   PC call sites, PC line numbers, and the exact semantic delta of live `utils.lua`
   beyond the PitLane hook are all open.
2. **No native signatures.** Argument/return types for engine functions are inferred
   from Lua call sites only. Real signatures need the Ghidra workstream (vtables,
   `006ece70` registration, wrapper→native maps in §8).
3. **Regex inventory limits.** Dynamic calls (`self[method](…)`, `loadstring`'d code,
   SWF-driven `lua*` callbacks) are invisible to the counts. The 2,791 + 396 sites are a
   lower bound.
4. **PS3 ≠ PC.** The PS3 Lua is the API source of record here, but the PC build differs
   (cut multiplayer, `steam/ranking.lua`, `mp_bomb_tag_loader.lua`, test scenes, the
   PitLane hook, and — if the prior claim holds — a different `luaGoToMultiPlayer`
   routing). A TrackEngine Lua layer must be validated against the **PC** scripts once
   the `.ga` decoder lands, not just the PS3 export.
5. **Security.** `datagen.Script2Tbl` (`loadstring`) on room messages and TUS blobs,
   and the live install's `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` hook, both
   execute Lua from untrusted/writable sources. Any reimplementation must use a safe
   parser (as the Steam networking port already does for TUS) and must not ship a
   `loadstring` receive path.
