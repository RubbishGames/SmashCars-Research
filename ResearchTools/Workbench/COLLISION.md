# Level collision

TrackStudio decodes little-endian Havok 6.1.0 static triangle meshes and fixed boxes from PC SBF resources. The reader follows rigid-body, MOPP wrapper, storage mesh and subpart fixups, then applies each rigid-body transform. Fixed boxes use the shape's half extents and any translation from the convex wrapper. The scene loader uses both the scene SBF and its resolved common dependencies. See [layout evidence](ENGINE-ARCHITECTURE.md) and the supplied TrackEngine Phase 3 `COLLISION-PHASE3.md`.

The installed PC `m01` and its common dependency produced 41,929 vertices and 33,718 decoded faces. Fixed boxes contributed 1,044 additional faces. The playtest indexed 33,693 decoded faces after filtering degenerate triangles and added 469,261 opaque visual fallback triangles. Its stock spawn reached the floor at Y 17.4165 and the car travelled 10.785 units over the first simulated second while grounded.

The Release playtest check took a median of 2.655 seconds across three runs on the workspace machine. The elapsed time includes process startup, the synthetic checks, installed M01 scene decoding, collision-grid construction and the one-second simulation fixture. The measurements were taken while PS3 analysis was also running.

Convex hulls, cylinders, compound shapes and box rounding still need a native TrackStudio representation. The supplied Phase 3 inventory identifies additional shapes in the Mediterranean environment. Surface effects also need the original material-to-surface lookup traced through the Windows binary. PS3 packfiles use big-endian fields and require their own layout validation.
