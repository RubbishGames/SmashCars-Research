# PC / PS3 comparison

| Feature | PC | PS3 |
|---|---|---|
| CPU code | x86 PE32 | PowerPC64 big-endian ELF |
| Graphics API | Direct3D 9 | cellGcmSys references |
| Physics | Havok 6.1.0-r1 | Havok 6.1.0-r1 |
| Audio | FMOD references | FMOD references |
| Archive | jkGA v5 | jkGA v5; compact payloads have different layouts |
| Activation worker | 00433EA0 clears lobby field | 00163360 stores call result into lobby field |
| Active lobby getter | 00433F60 | 00160FD8 |
| Dedicated mpNN scenes | Missing from inspected archives | Twelve present |
| Online service | Steam integration, lobby activation stub | PSN lobby/UDP P2P identifiers |

The portable workbench contains further comparison notes in ResearchTools/Workbench/PHASES-4-6.md. See PS3/ELF-ANALYSIS.md for static evidence boundaries. No live interoperability has been demonstrated.
