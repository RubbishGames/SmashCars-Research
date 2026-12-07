# Changelog

## 2026-12-07

- Verified the PS3 PPU and SPU exports and documented the remaining PPU decompilation failures.
- Verified the PS3 Lua room-search, lobby-attribute and connection-handoff paths through their native PPU implementations.
- Ran the supplied Steam port harness with simulated bindings. All 27 tests passed.
- Packaged the three native x64 Release applications and checked the packaged command-line entry points.

## 2026-12-06

- Built the Windows research index from REA exports and retained existing instruction, RTTI, string and call evidence.
- Added the native `catalog` command and linked the reviewed function map.
- Integrated the supplied native TrackStudio and independent Pitlane RC source projects into the workspace.
- Added TrackStudio playtest collision-source counts, decoded fixed Havok boxes and tightened fixup and array bounds.
- Added a workspace build and test script for the three x64 projects.
