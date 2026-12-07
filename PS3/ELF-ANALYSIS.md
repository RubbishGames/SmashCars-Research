# PS3 executable investigation — 2026-12-05

Input: decrypted NPEB00119 EBOOT.elf (user-local filename EBOOT(2).elf); SHA-256 d90fa2caefcd1cfc80d6713ffef35020d3fba87e3a2cdda512d883a310943101.

ELF64, PowerPC64, big endian, Cell LV2, ABI unspecified, stripped. Entry 0x00AB01E0 is a descriptor (code 0x00010240, TOC 0x00B3BC38). File-backed LOAD segment VA 0x10000 / file offset 0; second VA 0xA90000 / file offset 0xA80000. PS3 uses 32-bit code/TOC values paired in 8-byte function descriptors in this image. TOC values vary across modules. Do not assume one global TOC. Analysis used readelf, Python big-endian word reads, LLVM 19 PowerPC64 disassembler and direct branch decoding.

## Lua bindings and lobby activation

A registration table near 0x00B80A30 contains name pointers and function descriptor pointers. The descriptor pairs for activate (0x00B80B68, descriptor 0x00B2C740), activeLobby (0x00B80B80, descriptor 0x00B2C718) and others resolve into code with TOC 0x00B7AC20.

- activate wrapper 0x0042CF60 calls thunk 0x004DF3F0 from 0x0042CF7C; thunk switches TOC and branches to worker 0x00163360.
- Worker retains receiver in r31. At 0x0016367C a call to 0x00160AC0 returns a value in r3. At 0x00163688 the result is stored at receiver+0x20. The activeLobby worker 0x00160FD8 reads that exact field. Initialization semantics differ from PC, which clears +0x20.
- psnStartConnect wrapper 0x0042D178, thunk 0x004DF420, worker 0x001659D0.
- psnIsOnline wrapper 0x0042CFD0, thunk 0x004DF410, worker 0x00161060 (compares status with 4).
- passConnexionsToManager wrapper 0x0042D218, thunk 0x004DF440, worker 0x00162AB0; reads receiver+0x20 at 0x00162AC0.
- Other descriptor-backed bindings are indexed in FunctionMaps/LOBBY.csv.

Static evidence only; assignment is demonstrated, but the complete live lobby object lifecycle, transport protocol and PSN service behavior are not verified. A non-null pointer is not evidence of a successful online connection.

## Surviving strings and platform comparison

Present PS3-only identifiers in this binary comparison: SimplePagingLobbyPSN, Ps3Udpp2p. Both PC and PS3 contain SimplePagingLobby, SlaveReliableDelivery, ReliableBoundary, RpcGameController, signalClientIsLoaded, signalAllMachinesAreLoaded, gameData, timeSync, Havok-6.1.0-r1, FMOD and WaterImporter. PS3 references cellGcmSys, cellAudio, cellSpurs, sys_net, cellNetCtl, sceNp, sceNp2 and sceNpTus. String evidence does not prove a component is callable or functional.

Original source filename references include SimplePagingLobby_ps3.cpp, lobbyMng.cpp, Ps3Udpp2p.cpp, SlaveReliableDelivery.cpp, OutTrafficShaper.cpp, ntSynchronizer.cpp, rpcManager.cpp, rpcBuffer.cpp, Manager.cpp and WaterImporter.cpp.

Full ELF function inventory, native renderer and physics comparison, PS3 scene format, DLC-specific code identification and detailed transport framing remain unresolved.

## December 7 coverage update

The supplied REA/Ghidra research update reports 28,666 PPU procedures, of which 28,609 have successful pseudocode exports. The remaining 57 comprise 56 deadlines and one overlapping-varnode error; all have instruction listings. Five SPU executables yielded 478 exported procedures, subject to instruction-decode warnings. See [coverage, descriptor/TOC caveats and tool details](../ResearchTools/Workbench/RESEARCH-STATUS.md).

Additional native targets: searchRandomRooms handler 0x0042D918 → thunk 0x004DF4F0 → worker 0x0015D080; setBasicAttributes handler 0x0042D850 → thunk 0x004DF4E0 → worker 0x0015D8F0. See [binding evidence](../ResearchTools/Workbench/NETWORKING.md) and [function map](../ResearchTools/Workbench/FUNCTION-MAP-PS3.csv). This supersedes the earlier statement that the full function inventory is pending, without changing the earlier activation-store evidence or claiming live network validation.
