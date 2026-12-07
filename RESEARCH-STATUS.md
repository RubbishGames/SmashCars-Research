# Status — 2026-12-07

| Area | Evidence and next research |
|---|---|
| PC native function inventory | 20,729 automatic procedures with pseudocode, 399 external entries and 16 supplemental assembly-confirmed entry points. Raw exports stay local. |
| PS3 PPU executable | 28,666 identified procedures; 28,609 successful pseudocode exports (99.80% coverage), 56 deadlines and one overlapping-varnode error. The updated report states all 57 have verified instruction listings. Coverage is not understanding or compilable code. |
| PS3 SPU executable | Five embedded executables, 478 exported procedures; instruction-decode warnings limit accuracy of some pseudocode. |
| Physics | Havok 6.1.0-r1 both platforms. Verified PC fixed 60 Hz path; exact wheel/traction/brake consumers and level collision remain open. |
| Correction | 0x004AC980 is WaterRing deferred destruction, not physics. Physics path 00426590 → 00420370 → 0041FE90 → 0056E520 / 0056E8C0. |
| Collision | PC static triangle meshes/fixed boxes decoded in the reported external editor tests; extended shapes, PS3 collision layout and material/surface mapping remain open. See [collision coverage](ResearchTools/Workbench/COLLISION.md). |
| Rendering | PC mesh/texture readers, DXT1/3/5 and BGRA previews; original renderer, material passes and PS3 geometry still partial. |
| Audio | OGG identification and MSFC metadata; native bank/event mapping remains open. |
| Networking | PC activation clears LobbyMng+0x20. PS3 activation stores the worker result there (December 5 static evidence). December 7 report adds PS3 searchRandomRooms, setBasicAttributes and connection handoff native targets. Wire framing/live tests unverified; implementation paused. |
| Cut content | Twelve dedicated multiplayer scene names/assets evidenced on PS3 and absent from inspected PC archives. DLC data not established by this ELF. |
| Tests | Three portable C++ suites (asset, vehicle and workbench) rebuilt and passed on Linux on December 7; Python importer syntax check passed. The supplied update reports 27/27 simulated Lua 5.4.7 Steam harness tests; no live session or Windows build rerun here. |

## Current evidence

- [PS3 PPU/SPU export coverage and fingerprint](ResearchTools/Workbench/RESEARCH-STATUS.md)
- [PS3 executable analysis, including activation store](PS3/ELF-ANALYSIS.md)
- [Updated PS3 function map](ResearchTools/Workbench/FUNCTION-MAP-PS3.csv) and [lobby binding comparison](ResearchTools/Workbench/NETWORKING.md)
- [Updated workbench changelog](ResearchTools/Workbench/CHANGELOG.md)
- [Native workbench](ResearchTools/Workbench/README.md) and [test results](Tests/README.md)

The December 7 archive's status and changelog are supplied research reports; the raw PPU/SPU outputs, analysis databases and original game files were not imported or independently re-decompiled during this repository update. Earlier notes that describe PS3 ELF analysis as pending are historical and superseded by the two PS3 executable references above. The native activation store is established by earlier static evidence, not a live connection. Previous phase corrections remain in effect. This repository is research only; application projects and multiplayer implementation remain outside scope.
