# Phase 3 vehicle configuration and physics testing

## PC configuration evidence

`0x004AA200` initializes the spring records using named, selector-indexed lookups by way of `0x006E7450`. The lower-level reader at `0x007C3F40` reads a 32-bit value from `record+0x8c+4*index` after checking its count. That identifies an in-memory property source, while the producer and on-disk location of the records remain unresolved.

| Setting | Lookup fallback | Evidence |
| --- | ---: | --- |
| Scale | 1.0 | `0x0096312C` |
| Spring strength | 50.0 | `0x0096FD30`, loaded on the initializer's failed strength lookup path |
| Spring damping | 3.0 | `0x0096322C`, loaded on the initializer's failed damping lookup path |

The initializer divides strength and damping by scale, then places the resulting damping value in both record fields. The live axle handler at `0x00498E70` divides strength by scale but multiplies damping by an already rounded reciprocal. For native binary32 input `7` and scale `3`, the initial damping path yields bits `0x40155555` and the live path yields `0x40155556`. The regression tests cover this distinction.

The initializer also copies two spatial values from offsets `+0x28` and `+0x34` of a `0x50`-stride source array into offsets `+0x20` and `+0x04` of the `0x30`-stride destination. The scale-update path at `0x00493920` scales existing spatial fields and all three existing spring fields. See [the machine-readable definitions](data/vehicle-parameters.json) for the associated structures and operation names.

No literal match for the seven inspected property names was found in 441 PC archive members or 542 PS3 members. The PC scan covered the verified stock `scripts.ga.pitlane-backup`, `common.ga`, `scenes.ga` and `Geometry.ga`. The PS3 scan covered `scripts.sdat`, `common.ga`, `scenes.ga`, `Geometry.ga` and `menu.ga`. A negative text scan does not establish the absence of serialized, encoded or generated settings. The fallback values are specific to failed lookups in the PC code and have no verified SI units.

## Independent suspension rig

The native `SmashCars::VehiclePhysics` CMake target has two separate interfaces. The property inspector applies the observed x86 arithmetic to caller-supplied scalar tokens, without writing memory or executing the game. The simulation accepts a separate SI profile with explicit mass, spring and damping values, initial state and bump timing. It does not import PC values or assumptions into the model.

The rig is a single sprung mass about static equilibrium, with spring and damper connected to a prescribed road input. It computes acceleration from `-k/m × (x − road) − c/m × (velocity − road_velocity)` and integrates with fixed-step RK4, shortening the last step to reach the requested duration. The road is a smooth cosine bump. Static sag is reported separately using `mg/k`. The model has no tire, unsprung mass, travel stops or chassis coupling.

Tests cover binary32 transforms, fallback values, malformed profiles, endpoint timing, the closed-form free oscillator, damped energy decay and driven bump response. There is no original-runtime calibration in this phase.

## Run the demonstration

From the `SmashCars-Research` directory:

~~~powershell
$research = Join-Path (Get-Location) 'build-x64\Release\smash_research.exe'
& $research vehicle-spring-init 2
& $research vehicle-property axlesSpringsDampingCompressionRelaxation 3 'f!7'
& $research vehicle-sim .\data\suspension-demo.ini
& $research vehicle-sim .\data\suspension-demo.ini --csv
~~~

The included synthetic profile produces 1,001 samples over 2 seconds, a natural frequency of about 2.05 Hz, peak relative travel of about 12.2 mm and peak sprung-mass acceleration of about 3.36 m/s². The CSV records the road height and mass displacement, velocity and acceleration. Peak measurements are sampled, so finer output steps can change them.
