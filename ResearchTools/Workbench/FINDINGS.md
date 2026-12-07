# Initial research findings

> Historical baseline. See the [latest status](../../RESEARCH-STATUS.md) and [PS3 executable analysis](../../PS3/ELF-ANALYSIS.md) for subsequent script/ELF analysis and activation-store evidence.

## Windows evidence

Source is `SmashCars.exe.unpacked.exe`, a 32-bit Windows PE at image base `0x00400000`. The inspected file's SHA-256 is `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`. Addresses below apply to that build.

The database contains 20,729 function and pseudocode records, 79,434 recorded call references, 9,525 strings, 10,444 string references and 313 RTTI type records. A separate read-only Ghidra export contributed 3,413 decoded instructions across 11 functions. RTTI IDs and reported sizes are searchable. They do not establish member offsets, inheritance, vtable contents or x64 sizes.

| Address | Evidence observed | Open question |
| --- | --- | --- |
| `00498e70` | References `axlesHardPointsY`, `axlesSuspensionLengths` and `axlesSpringsStrength`. Pseudocode shows one parsed suspension-length value scaled before storage. The listing contains scalar SIMD operations. | Confirm the live registers, object layout, unit conversion and parameter provenance before deriving suspension behavior. |
| `00423880` | References `game::LevelMesh` at `004239bb` and includes pointer arithmetic in the decompiler output. The RTTI table lists `game::LevelMesh` as 164 bytes. | Correlate accesses with the type record and the corresponding binary resource. No member layout established. |
| `0061e590` | Registers strings including `searchRandomRooms`, `createAndJoinRoom` and `passConnexionsToManager` at observed xref sites. | Establish each Lua wrapper's arguments and return values, then trace callback and error paths. |
| `0061c7d0` | References `sc2net` and `Manager`, with registration strings `instance` and `associateNames`. | Establish manager ownership and the callable wrapper interfaces. |
| `00696030`, `00695ec0`, `00695e00` | These supplied create, join and search candidates dispatch to different helpers. The search candidate has imported calls to `EnterCriticalSection` and `LeaveCriticalSection`. | Recover the argument layouts, lock ownership and downstream state transitions. Registration names alone do not establish live services or a wire format. |
| `004341e0` | References `gameData` and `timeSync`. The listing has computed calls at `0043420e` and elsewhere. | Resolve the receiver types and indirect targets before designing an adapter. |
| `00433ea0` | Four decoded instructions clear `EAX`, store zero to a byte at `ECX+0x34` and a dword at `ECX+0x20`, then return. The `activate` wrapper calls it at `0061daa1`, as confirmed by direct disassembly. | Trace writes to `ECX+0x20` to identify what populates the lobby. The current call CSV misses the wrapper edge. |

These observations come from the Windows instruction listings, Ghidra pseudocode, recorded string/call references and the installed game's RTTI table. The existing multiplayer restoration notes and Track Studio source informed follow-up questions. The independent x64 comparison checks validate standard-library behavior against the C runtime. Tests that compare translated engine behavior against execution of the original remain open.

## PC multiplayer entry path

The stock `scripts.ga.pitlane-backup` matched SHA-256 `69ed6d9a93a61c9f87d5cc7fae46f0054a75dda4c6255c98b6a7dfe59679e56c`. Its menu `script.lua` routes `luaGoToMultiPlayer` to Options at lines 243–244. The retained `Multiplayer.lua` calls `activate` at line 599 when the lobby is absent, then reads `activeLobby` at line 601. Its join menu uses `searchRandomRooms` at line 727.

The active installation is modded. Its live `scripts.ga` has SHA-256 `7748470ca53333153d3b6749cc1038903727223423bccd60c4ea005a9810f935`. Its menu script differs from the stock copy but keeps the same Options routing. The inspected `Multiplayer.lua` matches the stock copy byte for byte. These checks cover the archived scripts, while the native addresses apply to the unpacked executable identified above.

| Lua binding | Wrapper | Native destination | Evidence |
| --- | --- | --- | --- |
| `activate` | `0061da90` | `00433ea0` | Ghidra registration and a direct call at `0061daa1` in the original PE disassembly. |
| `activeLobby` | `0061e520` | `00433f60` | Recorded call at `0061e533`. The accessor reads the field at receiver offset `0x20`. |
| `createAndJoinRoom` | `0061cfa0` | `00696030` | Recorded call at `0061d049`. |
| `joinRoom` | `0061cf40` | `00695ec0` | Recorded call at `0061cf76`. |
| `searchRandomRooms` | `0061cdc0` | `00695d50` | Recorded call at `0061ce3b`. This is the route used by the retained PC join menu. |
| `searchRooms` | `0061ce70` | `00695e00` | Recorded call at `0061cf17`. |

The activation routine clears the same field the accessor reads. The observed create, join and search paths establish entry points for tracing that state. Runtime behavior and service compatibility remain unverified.

## PC lobby object lifecycle

Direct PE disassembly and MSVC RTTI identify `net::lobby::LobbyMng` at vtable `00966f1c`. Its construction path `0047bdf0` calls `00433f70` and stores the manager in global `00b461dc`. The Lua `LobbyMng.instance` wrapper at `0061e4c0` reads that global. This is the manager singleton, distinct from its active lobby pointer at receiver offset `0x20`.

| Instruction | Observed mutation of `LobbyMng+0x20` |
| --- | --- |
| `00433f8e` | Constructor initializes the field to zero at object creation. |
| `00433ea5` | Lua activation path writes zero. |
| `00434045` | Destructor clears the field after its teardown path. |
| `00434097` | Separate cleanup routine takes the previous pointer and clears the field before processing it. |

The `00433ed0` vtable entry reads the pointer and calls lobby routines when the pointer is present. No nonzero assignment or address-taking instruction for this field was identified in the inspected `00433d00–00434810` range. This is local instruction coverage, and does not rule out a write through an alias or other subsystem.

The PE also contains `net::lobby::SimplePagingLobby` RTTI. Function `00696280` installs that type's vtables at object offsets `0` and `0x38` and initializes synchronization state, consistent with a constructor. The current Ghidra call graph has no caller for that address. A separate PE byte scan found neither a matching `E8`/`E9` relative call or jump in the executable section nor a literal 32-bit copy of the address in the scanned PE sections. These checks do not cover computed targets, external initialization or alternate entry points.

The manager singleton and concrete lobby type both exist in the PC binary. The inspected evidence does not connect the lobby constructor to a nonzero store in the manager. A useful discriminator is the corresponding initialization path from a separately available analysis of the PS3 executable. With the current PS3 SCE container, executable-level comparison remains pending. The console archive and Lua resources can still supply higher-level lifecycle evidence.

## PC and PS3 resource directories

The inspected files share the jkGA v5 directory structure. The 32-bit header tag at offset 8 is `0x00010004` on the PC samples and `0x00020004` on the PS3 samples. Directory counts below include auxiliary entries. They are not counts of playable tracks or unique assets.

| Archive | Windows entries | PS3 entries | Observed difference |
| --- | ---: | ---: | --- |
| `scenes.ga` | 39 | 50 | M01's `.sbf` declares 7,491,934 decoded bytes on PC and 8,589,740 on PS3. |
| `Geometry.ga` | 88 | 172 | PC lists `.geom` files. PS3 lists `.geomdata`, including `E214B3E3_m01.sbf.geomdata`. |
| `common.ga` | 150 | 292 | Both contain scene and version entries. |
| `Textures.ga` | 985 | 1,908 | PS3 lists 954 `.tex` and 954 `.tex_data` entries. |
| `scripts.ga` on PC | 164 | — | PC lists 82 `.lua` and 82 `.debug` entries. The PS3 install has `scripts.sdat` with a jkGA header. Its entries and payload were not analyzed. |
| `dswf.ga` on PC | 88 | — | PC lists 44 `.dswf` and 44 `.swf` entries. |
| `menu.ga` on PS3 | — | 2 | PS3 lists one `.sbf` and one `.versions` entry. |

PS3 `EBOOT.BIN` begins with `SCE\0` and was identified by header only. The PS3 executable, scripts and payload layouts need their own evidence. The resource inspector generated no asset extracts or changes to either installation.

## Remaining scope

- The separate experimental static x64 workbench was not located in the workspace or the matching project folders inspected. The new workbench builds independently and can reuse the existing standalone comparison CMake target.
- Automated tests cover the data importer, diagnostics and archive index parser. Runtime equivalence tests need an explicit, authorized way to observe original behavior, a verified function boundary and a controlled input/state fixture.
- Mnemonic inventory and dependency flags identify work for review. No engine instruction lifter, original in-process ABI adapter or multiplayer service is included.
- Track Studio can use the archive inventories to identify candidate resources. Supporting PS3 geometry or textures requires independent payload format verification. PC parsers have not been assumed to apply.
