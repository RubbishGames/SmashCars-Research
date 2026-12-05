# Status — 2026-12-05

| Area | Evidence and next research |
|---|---|
| PC native function inventory | 20,729 main internal functions, 399 external, 16 supplemental assembly-confirmed entry points. Raw exports stay local. |
| PS3 executable | Decrypted ELF verified; targeted PowerPC Lua-to-worker tracing completed, full inventory/decompile pending. |
| Physics | Havok 6.1.0-r1 both platforms. Verified PC fixed 60 Hz physics path; exact wheel/traction/brake consumers and level collision remain open. |
| Correction | 0x004AC980 is WaterRing deferred destruction, not physics. Physics path 00426590 → 00420370 → 0041FE90 → 0056E520 / 0056E8C0. |
| Collision | Havok sections and common object fixups researched. Full level geometry/collision extraction pending. |
| Rendering | PC mesh/texture readers; material/render-pass behaviour and PS3 geometry still partial. |
| Audio | OGG identification & MSFC metadata; sound events and full decoding not established. |
| Networking | PC activation is stubbed; PS3 activation stores result in shared field +0x20. Transport framing and live tests unverified; implementation paused. |
| Cut content | Twelve dedicated multiplayer scene names/assets evidenced on PS3 and absent from inspected PC archives. DLC data not established by this ELF. |
| Tests | Workbench portable asset, vehicle and workbench suites passed on Linux; original Windows build reports five CTest suites passed. |

Historical documents may describe earlier claims that Phase 2 supersedes. This repository is research only.
