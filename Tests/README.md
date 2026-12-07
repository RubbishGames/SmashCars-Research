# Research tests

The independent C++ workbench source and fixtures are in ResearchTools/Workbench/tests. On Windows, run the CMake/CTest commands in its README. On Linux, standalone portable suites can be built against its sources using C++20 without a game executable.

Asset, vehicle and workbench suites were compiled/run independently on December 5 with success. The full Windows workbench links winsqlite3 and was not rerun here.

## December 7, 2026

Rebuilt and ran all three portable suites using g++ with C++20, -Wall -Wextra and -O2:

- asset_tests — passed: asset envelope, textures, Havok, audio, scenes and vehicle catalogs.
- vehicle_tests — passed: property transforms, SI profile, analytic oscillator, energy and bump tests.
- workbench_tests — passed: audio metadata, texture decoding, offline room lifecycle and route compilation.
- import_rea.py — Python syntax compilation passed.

The Windows-only SQLite-linked test suite and game-dependent tests were not run in this Linux environment. The supplied research archive reports 27 successful simulated Steam harness tests; that harness was not imported or rerun, and no live multiplayer or game integration is implied.
