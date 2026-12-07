# Research status

| Area | Verified result | Open work |
| --- | --- | --- |
| Windows REA | 20,729 automatic procedures, 16 assembly-confirmed entries and 399 externals in the local SQLite index. | Extend [the function map](FUNCTION-MAP.csv) as callers and layouts are verified. |
| PS3 native | REA enumerated 28,666 PPU procedures and yielded verified pseudocode for 28,609. The five embedded SPU executables yielded 478 verified Ghidra pseudocode files. | Resolve 56 PPU deadlines, one overlapping-varnode error and any ambiguous TOCs relevant to multiplayer. |
| PC collision | Confirmed static triangle-mesh extraction and stock M01 spawn support. | Decode additional shape families and the surface mapping. |
| Multiplayer | Compared the PC and PS3 scripts and verified PC race handoff functions and asset omissions. | Match the native PS3 lobby bindings and validate original PC integration with two clients. |

## PS3 executable identity

The PPU ELF SHA-256 is `d90fa2caefcd1cfc80d6713ffef35020d3fba87e3a2cdda512d883a310943101`. It contains big-endian PowerPC64 code with 32-bit addresses and 32-bit code/TOC descriptor pairs. The ELF entry `0x00ab01e0` is a descriptor pointing to code at `0x00010240` with TOC `0x00b3bc38`. Of the 25,390 distinct descriptor targets, 1,296 have more than one TOC and were analyzed without a fixed entry TOC.

Stock REA 7.0.0 on Windows rejects PowerPC ELF. Its Linux PowerPC64 lane accepts ELFv2. The PS3 ELF declares `e_flags=0`, and its descriptor records differ from ELFv2. The workspace's isolated Linux REA compatibility case accepts only this digest and an existing prepared Ghidra project. The original Windows Ghidra project and the local analysis artifacts live under `local/rea-ps3`.

The main PPU archive has 28,587 pseudocode files. The longer-pass archive adds 22 distinct procedures beyond the main export. The four PPU indexes, journal records, output hashes and complete procedure count were checked before packaging. The final unresolved table records 56 deadlines and one decompiler error involving overlapping input varnodes. All 57 remaining procedures have verified Ghidra instruction listings.

The five SPU images contain 478 exported procedures across the Ghidra listings. The SPU pass uses the GhidraSPU processor definitions pinned at `c158884b3a9ac1607b9ee053ba43aeada3f33bed`. The exporter recorded all 478 procedures as written. The Ghidra log reports instruction-decode warnings in some function bodies, which limits the accuracy of the corresponding pseudocode. [GhidraSPU source](https://github.com/clienthax/GhidraSPU/tree/c158884b3a9ac1607b9ee053ba43aeada3f33bed).

## Repository context

For the December 5 verified PS3 activation store at LobbyMng+0x20 and subsequent corrections, see the [consolidated research status](../../RESEARCH-STATUS.md) and [PS3 executable investigation](../../PS3/ELF-ANALYSIS.md). The PC/PS3 analysis reports describe local evidence not included in this repository.
