# Smash Cars Research

Research-only knowledge base for the PC and PS3 builds of Smash Cars. This repository contains original analysis, factual format descriptions, function indexes and independently written research tools. It does not contain game assets, executables, raw decompiled function bodies, or applications/mods.

## Start here

- [Research status — December 7, 2026](RESEARCH-STATUS.md)
- [Latest PS3 PPU/SPU coverage](ResearchTools/Workbench/RESEARCH-STATUS.md) and [native lobby research](ResearchTools/Workbench/NETWORKING.md)
- [December 7 workbench changelog](ResearchTools/Workbench/CHANGELOG.md)
- [PC executable analysis](PC/PE-ANALYSIS.md)
- [PS3 executable findings](PS3/ELF-ANALYSIS.md)
- [Platform comparison](PlatformComparison/PC-PS3.md)
- [Engine architecture (Phase 1)](Engine/ARCHITECTURE.md) and [Phase 2](Engine/ARCHITECTURE-PHASE2.md)
- [Physics Phase 2](Engine/Physics/PHASE2.md), [collision](Engine/Physics/COLLISION.md)
- [Asset formats](AssetFormats/FORMAT-INVENTORY.md)
- [Native research workbench](ResearchTools/Workbench/README.md)
- [Contributor/agent instructions](AGENTS.md)

Historical research documents retain their original phase terminology and some references to locally held evidence; not all relative links were portable after consolidation. The status page identifies corrections. Do not treat historical hypotheses as verified facts. Keep the local evidence on your own machine.

## Inputs

The PC unpacked reference fingerprint is `b526ee04bbbab208ea19af43e9b2a3150dc9daca205e6699a69a75c33fb8df1a`.
The decrypted PS3 ELF fingerprint is `d90fa2caefcd1cfc80d6713ffef35020d3fba87e3a2cdda512d883a310943101`.

Original files are neither required for browsing the research nor distributed. For tools that need original archives or exports, supply a local path to lawfully acquired inputs.

## Provenance

- Muse TrackEngine Phase 1 and Phase 2: dated December 4, 2026.
- Codex SmashCars-Research workbench and REA reports: December 5, 2026; direct portable C++ tests repeated in ChatGPT.
- ChatGPT PS3 PowerPC ELF inspection: December 5, 2026; observed Lua descriptor and branch addresses documented separately.
- Codex updated workbench, December 7, 2026: PS3 PPU/SPU export inventory, native lobby tracing and new catalog command; reported local tests distinguished from portable tests rerun here.

This is independent community research, not original studio source code, and no licence to the original game is asserted.
