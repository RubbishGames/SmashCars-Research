# Implementation status

In the supplied local workspace (not this research-only repository), the native workbench, TrackStudio and Pitlane RC use the top-level `Build-SmashCars.ps1` entry point. It supports x64 Debug and Release configurations, requires Visual Studio 2022 Build Tools with a Windows SDK, and runs each selected project's CTest suite. The combined build script and application projects are not part of this repository. Build the standalone workbench using the [README](README.md).

The Windows REA database includes automatic and seeded decompilation evidence. The native workbench can now query it by address, subsystem, reviewed name, structure or classification. TrackStudio playtest counts the accepted collision mesh, opaque visual fallback and authored road triangles. The collision decoder includes fixed Havok boxes and excludes dynamic box bodies.

The Windows x64 Release archive contains the three workspace-built programs, Pitlane RC's synthesized sounds and its example route. `package_release.py` verifies the archive against an explicit file list. Locally generated game data, tool setup and executable analysis belong under `local`.

Original-game plugin builds, live multiplayer, extended shape support, broader performance profiling and crash logging remain pending. The M01 playtest has an initial elapsed-time benchmark in [the collision notes](COLLISION.md).
