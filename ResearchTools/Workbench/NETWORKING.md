# Multiplayer

The PC game exposes Lua lobby and race-load bindings. The release build's examined lobby activation path clears the active lobby handle. The native connection handoff and peer load barrier have separate function records in [FUNCTION-MAP.csv](FUNCTION-MAP.csv). See [Windows multiplayer and the PS3 reference](PHASES-4-6.md#windows-multiplayer-and-the-ps3-reference).

The PS3 Lua archive contains the lobby and dedicated multiplayer script paths. The PS3 executable's references place `searchRandomRooms` and `setBasicAttributes` in the procedure at `0x0042bf98`. The reference to `passConnexionsToManager` occurs in the procedure at `0x0042e248`. Those addresses belong to the hash-verified NPEB00119 ELF in [PS3 native research](RESEARCH-STATUS.md). They identify functions for the native comparison. The existing Windows tests cover an independent room lifecycle fixture. A two-client run through the original Windows executable remains pending.

| PS3 Lua method | Name slot | PPU descriptor | Lua handler | Native implementation |
| --- | --- | --- | --- | --- |
| `searchRandomRooms` | `0x00b80a80` | `0x00b2c7e0` | `0x0042d918` | `0x0015d080` via `0x004df4f0` |
| `setBasicAttributes` | `0x00b80a88` | `0x00b2c7d8` | `0x0042d850` | `0x0015d8f0` via `0x004df4e0` |
| `passConnexionsToManager` | `0x00b80b40` | `0x00b2c780` | `0x0042d218` | `0x00162ab0` via `0x004df440` |

The binding selectors hash the method name with a multiply-by-31 loop, compare the string at the recorded TOC slot and pass the adjacent descriptor to the Lua closure helper. Each descriptor names handler TOC `0x00b7ac20`. The locally exported caller and handler pseudocode sits alongside the executable research under `local/rea-ps3`. See [the PS3 function map](FUNCTION-MAP-PS3.csv).

The PS3 handoff at `0x00162ab0` and the PC handoff at `0x004341e0` both follow a virtual call through a receiver field at offset `0x20`. This gives a concrete comparison point for tracing how each build obtains its active lobby during race handoff.

The supplied Steam Lua port passed all 27 mock tests on Lua 5.4.7. The harness covers room creation, search, join, ready-up and handoff through simulated bindings. The PC native binding required by that port and an original-game loopback run remain open.

The earlier [December 5 PS3 executable investigation](../../PS3/ELF-ANALYSIS.md) already establishes the activation wrapper and worker's store into LobbyMng+0x20. This is static evidence, not proof of a successful online lobby. The superseded statements about the PS3 executable being unavailable in historical phase documents should not be treated as current.
