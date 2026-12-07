# Engine architecture research

The addresses here are preferred virtual addresses in the unpacked Windows x86 build identified in [Phase 1](FINDINGS.md). The PC evidence uses that binary and a hash-verified backup of the stock Lua archive where indicated. PS3 observations come from the local `NPEB00119` content archives. Cross-platform executable layouts have not been established.

## Windows subsystem dependencies

```mermaid
flowchart TD
    Init["Steam and archive initialization"] --> Resources["Archive resource loader"]
    Lua["Native Lua bindings"] --> Scenes["Deferred scene loader"]
    Lua --> Resources
    Resources --> Events["Common resource completion events"]
    Scenes --> Objects["Scene objects and tracks"]
    Events --> Vehicles["Vehicle and controller setup"]
    Objects --> Geometry["Level mesh and material resources"]
    Objects --> Collision["Havok collision packfiles"]
    Vehicles --> Physics["Wheel and suspension property handlers"]
    Lua --> Lobby["Lobby manager and connection handoff"]
    Lobby --> Race["Peer load barrier and race events"]
```

The unpacked PE debug record names `game_master_win32.pdb` with GUID `743874e4-fcf5-42e0-af8f-bf58911d801a` and age 9. The local function and type catalog uses executable and REA evidence. PDB availability remains unverified.

| Subsystem | Confirmed evidence | Open questions |
| --- | --- | --- |
| Scene loading and unloading | The PC Lua bindings reach a deferred scene request on `gm::LOADER` and a separate 64-slot common-resource loader. The stock PC M01 script requests `common/mediterranean.sbf` through the deferred common-resource path. The common loader sends completion events through `gm::GameEventManager`. | Runtime scheduling and resource ownership. See [Windows scene and common-resource loading](#windows-scene-and-common-resource-loading). |
| Geometry and materials | `00423880` references `game::LevelMesh` and rewrites a field at candidate object offset `0x20` after relative-address arithmetic. `004237d0` references `game::LevelMeshLayer`. The PC SBF name table includes texture and other resource names. PC geometry and PS3 `.geomdata` are packaged differently. | Establish the exact ownership of `0x20`, map material and transform tables on PS3, and resolve the console vertex and index descriptors. |
| Textures | `00429000` repeatedly references `Textures/`. The asset reader validates the PC texture envelope and `vtbl` footer and identifies PS3 `vtbl` metadata plus the named `.tex_data` companion. | PS3 format codes, face flags, hardware layout, padding, swizzle and complete mip extents. A mip field is reported as a raw value on PS3. |
| Collision and Havok | Both M01 scenes contain `Havok-6.1.0-r1` packfiles with four-byte pointers. The PC layout flags specify little-endian. The PS3 flags specify big-endian. Local, global and virtual fixup range boundaries are reported in the section directory. Existing TrackStudio code associates a PC rigid body's `+0x10` with its shape, a MOPP wrapper's `+0x34` with its storage mesh and the mesh's `+0xc0` with its subpart array using the packfile fixups. | The TrackStudio offsets describe its recovered PC decoding subset. Verify classname and fixup relationships for each PS3 payload before applying those layouts. No PS3 MOPP generation or collision conversion is implemented. |
| Vehicle configuration and suspension | The dispatcher at `00498810` calls the suspension handler at `00498e70` and the wheel handler at `00498cb0`. Verified register/stack inputs, packed record strides, observed stores and per-property scaling are in [vehicle-parameters.json](data/vehicle-parameters.json). The stock PC car catalog links named vehicle variants to mesh IDs. PC `buffalo.geom` provides a concrete model asset sample. | Locate and verify the default native property sources and units. The vehicle catalog's menu ratings are separate from suspension parameters. Original runtime response has not been measured. |
| Audio | PC media includes separate Ogg Vorbis files, `sound.bnk` and `sound.prj`. `0079d1f0` and `007a01f0` reference `sound::engine::SoundBank`. The executable contains FMOD import and streamed resource names. PS3 loose audio includes `.snd` samples with `MSFC` headers. | Sound bank and project records and their mapping to sample streams. The workbench identifies Ogg and MSFC metadata. Codec fields and sample decoding for MSFC remain open. |
| Lua bindings | `006ece70` is the shared registration call observed for scene, common resource and multiplayer namespaces. PC archive contains Lua text. A PS3 `scripts.sbf` resource can carry a length-prefixed Lua text config in its first `cfg` record. The reader extracts only that bounded record for literal dependency lookup. | Deeper PS3 script records, callback marshalling, and which wrappers use platform-specific implementations. The tool does not evaluate Lua. |
| Multiplayer sessions | See [PC lobby lifecycle](FINDINGS.md). The PC lobby constructor candidate and manager singleton are distinct. RTTI names include `onSearchComplete`, `onRoomJoinComplete`, `onRoomMessage` and `onConnexionComplete`. The console scene archive contains `mp01` through `mp12` and per-scene script bundles. | Whether any supported PC path assigns a live lobby. Callback argument marshalling, session transitions and verification against a separately available PS3 executable analysis. Names and RTTI alone do not establish a network protocol. |

## Suspension data interpretation

At `00498b4e`, EAX carries the vehicle context, ECX the property name, and the three caller-cleaned stack inputs are a selector, text pointer and scale. The function reads through context offsets `0x1c` and `0x34`. It walks a signed-byte record count at owner offset `0x20` and compares the selector at wheel record offset `0x24`. In the observed handler, hard-point Y and suspension length multiply by scale, stiffness divides by scale, and both damping stores multiply by `1.0 / scale`. The two damping calls parse the same source pointer with the same scalar format. This establishes neither separate authored compression/relaxation values nor physical units.

The wheel sibling uses the same `0x28` wheel-record stride. The binary32 slip-angle factor equals the rounded value of π/180, so degree-to-radian conversion is supported by the constant. The length, damping and stiffness unit fields remain unset in the machine-readable data pending calibration. Use them as unresolved fields in a TrackStudio inspector.

## Windows scene and common-resource loading

This pass examined the local Windows x86 build with SHA-256 `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`. REA 7.0.0's PE import report independently confirms the hash, PE32 machine type and preferred image base `0x00400000`. With Ghidra 12.2, REA recovered 47 instructions and 10 basic blocks for `0040aaa0`, including its calls to `00651710` and `0040ad70`. Its retained evidence passed REA's pseudocode readback and matches the direct instruction trace. Local artifacts are under `local/rea-scene-loader`. The pass also used PE vtables and RTTI, the existing Ghidra index, and the stock `scripts.ga.pitlane-backup` identified in [FINDINGS.md](FINDINGS.md). [REA CLI and evidence guide](https://github.com/morluto/rea/blob/main/docs/getting-started/cli.md#cli-and-evidence).

The supplied Phase 2 and Phase 3 TrackEngine archives record the same executable hash and cover the scene and common-resource loaders in their `ENGINE-ARCHITECTURE.md` sections 5–6. Their results agree with the locally rechecked entry points and state transitions. The Phase 2 archive's REA record for `00692510` also records the timer callers at `00702527` and `00770778`.

### Scene requests

`LOADER.LoadScene` at `0062d730` marshals two Lua arguments and dispatches through receiver vtable offset `+0x08` at `0062d78f`. The call takes its receiver in `ECX`. The wrapper pushes a Lua boolean from the low byte of the result. `gm::LOADER` is identified by MSVC RTTI at the vtable `0096a514`, installed by the constructor at `00469c30` after base construction. Its `+0x08` entry is `00469cd0`.

`00469cd0` rejects a request if the byte at receiver offset `+0x4d9` is already set. On acceptance it sets the byte and records the two arguments for later use. A case-insensitive `Menu` prefix selects `MenuEntry` for the second value. The derived `+0x04` update routine at `00469f90` advances common-loader work and checks for pending slots before reaching the scene request. At `0046a021` it clears the saved request flag. One branch forwards the saved values to `006c5600` at `0046a0d8`, then calls `006c5c80` at `0046a0eb`. This makes the Lua boolean an acceptance result on this receiver. Scene readiness needs a later observation.

`006c5600` stages accepted work in state `2` when the base loader is idle. The update at `006c5c80` dispatches state `2` to `006c59d0`. At its final stage, `006c59d0` selects idle state `0` for an empty requested path and state `1` for a nonempty path. State `1` dispatches to `006c56b0`, which contains the `Loading file %s...` reference and advances loader stages. These are the scene loader's own counters. Common resources use the slot states below.

`ForceUnloader` at `0062d7b0` calls vtable slot `+0x18` and returns its boolean result. For `gm::LOADER` the slot points to `006c5510`, which resets internal fields and writes state `2` at `+0x38c`. `GetSBFLoader` at `0062dab0` reads active-loader field `+0x38` through `006c5140`. It returns nil when that lookup is null and otherwise wraps the pointer using the Lua registry entry set by the `SBF_LOADER_FAST` registration at `0062c050`. The old function index treated `0062d730`, `0062dab0`, `00469cd0` and `00469f90` as addresses without function records. The registrations, vtable contents and raw instructions establish those entry points.

### Common resources

Stock PC track configs `m01` through `m12` name `mediterranean` on their first line. `base_loader.lua:243–244` forwards each configured common dependency with the `common/` prefix and no immediate flag. `add_utils.lua:463–470` appends `.sbf`, checks `game.isSbfAlreadyLoaded` and selects `load` or `loadNow` using that flag. The same Lua helper is used for both immediate and deferred calls at `base_loader.lua:231–234`.

The workbench decoded all 91 packets for `/mediterranean.sbf` from the local PC `common.ga` (SHA-256 `f0234b29712c725e29d2c6ab5bd9ab9b8b8901a43f12bb313fc8161924263090`). The decoded size is 13,538,370 bytes, matching the directory entry and resolving the size question recorded in section 6 of the supplied Phase 3 architecture notes. The SBF parser also reports a payload at offset 34,484 of size 13,503,886 bytes, and the collision inspector finds a little-endian `Havok-6.1.0-r1` packfile at offset 3,430,580. These observations apply to the PC archive above.

| Lua method | Native path | Observed behavior |
| --- | --- | --- |
| `load` | `00622b00` → `0040aa50` → `00651710` | Scans up to 64 eight-byte slots for status `0x101` or `0x201`. Calls the loader stored at slot offset `+4`. Start result `5` stores `0x201`. Other start results store `0x1010`. Returns zero Lua values. |
| `loadNow` | `00622b50` → `0040aaa0` → `00651710` | Uses the same slot selection and start call. On result `5` it stores `0x201` and returns false. For other start results it stores `0x1010` and polls `0040ad70` until the state changes. The Lua boolean is true only when the resulting state is `0x401`. If no slot is available, it is false. |
| `unload` | `00622bb0` → `0040ab20` | Finds a matching `0x401` slot by resource name, calls `00651070`, then marks the slot `0x2010`. Returns zero Lua values. |
| `unloadAll` | `00622c00` → `0040aba0` | Runs additional teardown calls and puts all `0x401` slots into `0x2010`. Returns zero Lua values. |

Polling at `0040ad70` converts loader result `0` from loading (`0x1010`) to loaded (`0x401`) or from unloading (`0x2010`) to reusable (`0x101`). These branches issue virtual notifications at offsets `+0xd4` and `+0xd8` respectively. Result `5` records `0x201`. Results `1` and `2` pass `100000` to `006510e0`. The worker at `00702520` adds it to the current timer reading before calling the wait routine at `00770740`. Timer routine `00692510` multiplies counter ticks by 1,000 and divides by the configured frequency, which supports milliseconds for this deadline offset. Resource lifetime after completion notifications and behavior under live scheduling remain unverified.

### Common-resource completion events

The global at `00a78e0c` holds the object returned from `004702c0`. The constructor uses the vbtable at `0096bc10` to install vtable `0096ba7c` at receiver offset `+0x2b4`. The vtable's MSVC RTTI locator at `00990f90` names `gm::GameEventManager`. The common-loader dispatch adjusts its receiver to that same subobject. Each vtable entry below goes through a short adjustment thunk and invokes the matching virtual slot on each subscribed listener. The primary Lua-handler vtable `009389dc` maps those slots to the named messenger fields. The raw handler instructions and the Lua property accessors at `00614540` and `006177c0` agree on the field offsets.

| Event | Call site | Manager thunk → dispatcher | Lua handler → messenger offset |
| --- | --- | --- | --- |
| `onCommonDataProcessingFinished` | `0040ad38`, from the aggregate update | `00484980` → `00471260` | `00613360` → `+0x18` |
| `onCommonDataLoaded` | `0040adcf`, after slot becomes `0x401` | `004845d0` → `00471290` | `00613ec0` → `+0x11c` |
| `onCommonDataUnloaded` | `0040adfa`, after slot becomes `0x101` | `004847e0` → `004712c0` | `00613bd0` → `+0xe0` |

The load and unload events forward one resource-name argument. In stock PC `loader.lua:157–181`, the scene requests vehicle and wheel-trace resources and waits for the aggregate event when common work is active. With an idle common loader, the script schedules the same event itself through `FrameSkiper`. The handler beginning at `loader.lua:213` sets the game mode, resolves the player vehicles and attaches controllers. A single `loadNow` call polls its own slot through `0040ad70`. Aggregate completion is handled by `0040acc0`, which scans the slot table and can suppress the event during an unload-all pass. The multiplayer loaders use a later [race-start condition](PHASES-4-6.md#windows-multiplayer-and-the-ps3-reference) for camera and peer readiness.
