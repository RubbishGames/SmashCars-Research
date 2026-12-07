# Phases 4–6

> Historical phase notes. Subsequent [PS3 executable tracing](../../PS3/ELF-ANALYSIS.md) and [December 7 lobby findings](NETWORKING.md) supersede statements that the executable only exists as an SCE container or that its activation assignment is unresolved.

## Phase 4 — Audio and texture previews

The native asset library now reads channel count and sample rate from a complete PC Vorbis identification packet. The existing PS3 MSFC reader reports the raw coding, channel and rate fields plus the bounded payload length. Audio samples, sound-bank tables and middleware behavior remain outside these readers.

The new `decode_pc_texture()` API expands an individual mip into top-down RGBA. It handles PC BGRA, DXT1, DXT3 and DXT5 2D assets, validates the entire declared mip chain, and clips partial blocks. Tests cover the DXT1 transparent entry, DXT3 explicit alpha, both DXT5 interpolation modes, nonmultiple-of-four dimensions and selecting a smaller mip. `texture-preview` saves a local 32-bit TGA for visual inspection. For TrackStudio, link `SmashCars::Assets` and use the RGBA buffer directly. PS3 texture tiling, cubemap rendering and original material shader behavior remain unverified.

Specifications used for the independent readers. [Microsoft Direct3D block compression](https://learn.microsoft.com/en-us/windows/win32/direct3d10/d3d10-graphics-programming-guide-resources-block-compression) and [Xiph Vorbis I specification](https://xiph.org/vorbis/doc/Vorbis_I_spec.html).

## Phase 5 — Multiplayer interoperability research

The stock PC Lua archive backup and existing x86 evidence give the following callback map. The IDs come from RTTI names. Their representation in network packets remains unresolved.

| Callback | PC descriptor evidence | Stock Lua consumer |
| --- | --- | --- |
| `onSearchComplete` | `00695860` references the name at `00695863`. RTTI suffix `165`. | `Multiplayer.lua:733` receives the operation handle, destination slot and match count. |
| `onRoomJoinComplete` | `006958b0` references the name at `006958b3`. RTTI suffix `170`. | `Multiplayer.lua:676` receives the operation handle and room. |
| `onRoomMessage` | `006959a0` references the name at `006959a3`. RTTI suffix `185`. | `Multiplayer.lua:1093` receives the lobby, room, sender and message. Some branches pass message-derived text into `datagen.Script2Tbl`. |
| `onConnexionComplete` | `006959f0` references the name at `006959f3`. RTTI suffix `190`. | `Multiplayer.lua:987` handles connected users. The later handoff at line `1036` calls `passConnexionsToManager`. |
| `onMasterConnectionBroken` | `00695b30` references the name at `00695b33`. RTTI suffix `210`. | `Multiplayer.lua:914` handles the disconnection. |
| `onAllMachinesAreLoaded` | String reference at `004704ea` inside `004702c0`. Game-event RTTI suffix `181`. | Present in the PC Lua event registration. Runtime delivery remains unverified. |

`SmashCars::RoomModel` is an offline typed reference for evaluating a possible independent service interface. The owner starts only when at least two participants are ready. Loading locks the roster, and the last load notification releases the barrier. Pre-start guest departure removes that guest; owner or active-session departure closes the room. Replayable notices contain only an event enum and a participant ID. The implementation does not connect to retail servers or accept or evaluate remote Lua. Retail interoperability requires authenticated test endpoints, verified message framing and callback marshalling, and a verified lobby initialization path.

### Windows multiplayer and the PS3 reference

The Windows target is the installed Steam build. The native addresses use the local `SmashCars.exe.unpacked.exe` fingerprint in [FINDINGS.md](FINDINGS.md). REA 7.0.0 with Ghidra 12.2 recovered the four instructions at `00433ea0` and verified readback of their saved evidence. The current installed `scripts.ga` has SHA-256 `3a4f691bc4a85b7c3d43b15642b7f608a6c11805c6215602754727a45aec7b68`. Its `multiplayer.lua`, `psn.lua`, `mp_loader.lua` and `_tbl_mp_missions.lua` each match the stock archive backup byte for byte. Both PC menu scripts route `luaGoToMultiPlayer` to Options.

The PS3 reference is the local European `NPEB00119` installation. Its `scripts.sdat` and `EBOOT.BIN` hashes match the supplied TrackEngine Phase 3 fingerprints. The workbench decoded all 26 script bundles and verified the manifest's 937 offset, length and SHA-256 records, covering 91 distinct Lua payloads. The table uses the validated console scripts only for multiplayer. The PS3 native executable remains in an SCE container.

| Stage | Windows evidence | PS3 reference |
| --- | --- | --- |
| Open multiplayer | The stock and installed menu `script.lua:243–244` send the selection to Options. The Windows `multiplayer.lua` module is present. | Menu `script.lua:193–194` calls `self.multiplayer:goTo()`. |
| Platform status | `psn.lua:31–50` uses `game.steamConnected()` on the `scoresServer() == 0` branch. The native `scoresServer` worker at `00429bf0` returns zero. `steamConnected` at `00626600` calls the thunk at `00429c00`, which jumps through `SteamAPI_IsSteamRunning` at IAT address `0091a674` in REA's PE evidence. | `psn.lua:30–41` checks `LobbyMng:psnIsOnline()` and calls `psnStartConnect()` when offline. |
| Obtain a lobby | `multiplayer.lua:581–601` looks up `activeLobby`, calls `activate` if absent, then re-reads it. The native activation routine at `00433ea0` clears `LobbyMng+0x20`, the field returned by `activeLobby` at `00433f60`. The PC `psnIsOnline` wrapper tests for native status `4`, but the worker at `0069a2b0` returns zero. | `multiplayer.lua:464–484` performs the same Lua lookup and activation sequence after its platform status check. The native PS3 assignment of a live lobby remains unresolved. |
| Hand off to the game | `multiplayer.lua:987,1036,1067` handles connection completion, passes connections to the manager and calls `LoadMap`. Native `passConnexionsToManager` at `0061dbf0` calls `004341e0`, which dispatches through the current lobby pointer. | `multiplayer.lua:854,890,893,918` handles connection completion, associates vehicle and user names, passes connections to the manager and calls `LoadMap`. |
| Start the race | `mp_loader.lua:283–292` sets the loaded flag after `onAllMachinesAreLoaded` and starts the countdown when the camera flag is also set. | `mp_loader.lua:264–273` implements the same two conditions. |

For standard multiplayer races, the PC and PS3 mission tables agree on the ordered list of 12 tuples containing lap count, map ID, menu animation and `mp01`–`mp12` scene name. In the PC binary, the `LoadMap` binding at `006292e0` calls `00469c10`, which forwards that scene name to the `gm::LOADER` request slot `+0x08`. The local PS3 `scenes.ga` has all 12 dedicated multiplayer SBFs. None of the six installed PC `.ga` archives contains a matching `/mpNN/mpNN.sbf` member. PC startup code at `00474890` references a secondary `scenes_addn001.ga`, which is absent from the inspected installation. Each PS3 `mpNN` config has the same `pass_order` as its numbered `mNN` counterpart. The pairs `m01`/`m02`, `m03`/`m05` and `m06`/`m08` share marker sequences, so six course mappings are unique by marker sequence alone. The numbered pairing at the config level establishes route order. Object placement and scene compatibility remain open.

The menu string, Steam process check and race-start scripts each cover a different part of the PC flow. The open native question is which initialization path can populate `LobbyMng+0x20` with a usable lobby and deliver the expected room callbacks. The archive comparison also identifies a separate content dependency for the PC mission table's requested multiplayer scenes. No live service, cross-platform session or retail map load was tested. Local comparison output is under `local/pc-multiplayer`.

### PC client handoff and race readiness

The stock and installed Windows multiplayer scripts have the same SHA-256 for the files used here. The Windows evidence uses the unpacked x86 build identified in [FINDINGS.md](FINDINGS.md). REA 7.0.0 with Ghidra 12.2 retained 463 instructions and 77 basic blocks for the native handoff at `004341e0`. Its saved dossier passed REA readback and records `gameData`, `timeSync` and the direct call to `00436970`. The dossier leaves 14 indirect calls unresolved. Raw instructions and PE vtable entries support the focused readiness trace below. Both evidence files are under `local/pc-multiplayer`. The existing [common-resource completion trace](ENGINE-ARCHITECTURE.md#common-resource-completion-events) establishes the local load notification that precedes this flow.

| Stage | Recovered Windows behavior |
| --- | --- |
| Bind roster and vehicles | `multiplayer.lua:1033` passes a vehicle name and player name to `sc2net.Manager:associateNames`. Wrapper `0061c5a0` calls `004367c0`, which updates one of seven name records. The first argument is the vehicle lookup key. The second is converted to the 24-byte identity record used by the manager. `00436850` resolves the stored 32-bit token from the vehicle name. |
| Transfer the established connections | `multiplayer.lua:1036` passes the local vehicle name into `LobbyMng:passConnexionsToManager`. At `0043420e`, `004341e0` invokes slot `+0x08` through the current lobby at `LobbyMng+0x20`. The worker uses separate `gameData` and `timeSync` labels for connection setup. It calls `00436970` at `0043459f` with a role selected earlier in the handoff. |
| Install race channels by role | Worker `00436970` distinguishes mode `1`, which installs a list of peer connection records at manager `+0x40`, from mode `2`, which installs one host-facing record at `+0x44`. Later send and receive paths support the host and guest interpretations, respectively. Mode `1` caps its input at six peer records. The worker also accepts mode `0`, which is outside this live handoff path. |
| Report local loading complete | The aggregate common-resource update `0040acc0` calls `00426130` at `0040ad1c`. This increments a local generation at manager `+0x38`. If the host-facing record exists, `00426130` calls `00438230`, which writes one 32-bit identity token in big-endian order into the RPC argument buffer for `signalClientIsLoaded`. |
| Release the host barrier | `signalClientIsLoaded` binds to `004360b0`. Its handler finds a peer by the identity token, increments that peer's counter at record `+0x2c4` and calls `00436660`. The host barrier compares counters for connected peers against the local generation and skips records marked disconnected. It records the last released generation at manager `+0x3c`, broadcasts `signalAllMachinesAreLoaded` through `00438350` and emits the local event. |
| Release the guest camera gate | The zero-argument `signalAllMachinesAreLoaded` binds to `00436110`. Its guest-side path emits the same `onAllMachinesAreLoaded` event as the host, through `gm::GameEventManager+0x188`. The event uses vtable slot `+0xf8` and the Lua handler at `00613cd0`. `mp_loader.lua:283–292` sets the aggregate loaded flag. `base_loader.lua:491–493` sets the local camera flag. The countdown waits for both flags, in either order. |

`00435c10` builds identity records with a CRC-32 of the NUL-terminated name's bytes up to the terminator and up to 20 bytes of the name stored separately. The same CRC routine is used by `00688f40` for method names. A read-only check matched all 1,024 table words in the PE against the reflected CRC-32 polynomial and matched the recovered computation against `zlib.crc32` for 1,028 inputs. `signalClientIsLoaded` hashes to `0x37849c97` and `signalAllMachinesAreLoaded` to `0x5f0d00ec`. Those are descriptor hashes. The suffixes `_65` and `_66` from RTTI identify the recovered method types. Wire header layout, channel setup bytes and the placement of those values in packets remain unverified.

For an independent client and service, the behavior to carry forward is a roster with stable peer and vehicle identities, a scene load tied to an explicit race generation, one accepted loaded report per connected peer for that generation, and a host release observed by every participant. The client starts its countdown only after host release and the local camera event for the same race. This is a proposed client contract. The stock engine uses counters in the recovered implementation. `SmashCars::RoomModel` already supplies an offline room and load barrier. The client still needs to apply the local camera condition and use a scene it can load. Original-client interoperability still requires evidence for the lobby bootstrap, the transport framing and an observed session.

## Phase 6 — Custom route compilation and TrackStudio

`SmashCars::RouteCompiler` consumes a closed, authored circuit with one row per point. Columns are `x y z full_width marker` in metres, Y-up. The first point is marked `start`. Other points use `checkpoint` or `road`. The compiler rejects duplicate projected points, overlapping or crossing boundaries, excessive miters and folded surface triangles. It emits an indexed road ribbon with a UV seam and an ordered set of checkpoint gates.

- `route-obj` writes the precise mesh and UVs.
- `route-layout` writes an explicit metre-based start and checkpoint schema for independent tools.
- `route-tsmap` rasterizes the ribbon onto TrackStudio v0.5's 129 × 129 editable heightfield at two-metre spacing. It writes the road material and ordered markers into a standalone `TSMAP 2` project. Open it with TrackStudio's normal project loader. No game data is needed for this project. Narrow surfaces and steep changes can be lost at this grid resolution. The OBJ retains the unsampled ribbon.

This output targets TrackStudio's independent editor and playtest engine. Retail scene, collision cooking, AI routes and archive compilation remain separate work. No game installation is modified.

## Run the examples

From the workbench folder:

~~~powershell
$research = Join-Path (Get-Location) 'build-x64\Release\smash_research.exe'
$pc = 'C:\Program Files (x86)\Steam\steamapps\common\Smash Cars'
New-Item -ItemType Directory -Path .\local -Force | Out-Null
& $research audio (Join-Path $pc 'media\sound\00283162.ogg')
& $research texture-preview (Join-Path $pc 'Textures.ga') '/m01_texture_atlas.tex' .\local\atlas-preview.tga 2
& $research room-demo
& $research route-obj .\data\route-demo.txt .\local\route-demo.obj
& $research route-layout .\data\route-demo.txt .\local\route-demo.json
& $research route-tsmap .\data\route-demo.txt .\local\route-demo.tsmap
~~~

Use fresh output filenames on subsequent runs. Generated images from game textures should remain local.

## Verification

The Windows x64 Release build passed all five enabled CTest suites. The installed PC Vorbis sample reported one channel at 44,100 Hz. Previewing M01's second smaller atlas mip produced a 128 × 256 TGA and a repeat export preserved the existing output. A separate x64 harness built against TrackStudio Engine v0.5's own source opened the generated `.tsmap`, checked the painted terrain and four markers, and advanced its independent playtest car for 35 frames.
