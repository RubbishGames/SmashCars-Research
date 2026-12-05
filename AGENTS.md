# Repository instructions

Scope: research on Smash Cars PC and PS3. Do not add TrackStudio, Android, Quest, mod loaders, free-camera mods, custom map mods, multiplayer implementations or unrelated projects. Research about these systems is in scope; product development is not.

- Keep original game data, executables, middleware, memory dumps, raw decompilation, SDKs, analysis databases and generated builds local. Never commit credentials or user-specific absolute paths.
- Use original independently written tools and synthetic fixtures. Do not redistribute original code or assets.
- Record executable fingerprint, platform, VA/file offset distinction, tool version and evidence for every address claim.
- Label claims verified (static), verified (dynamic), inferred, unresolved or superseded. Do not equate string presence with working behavior.
- PC uses PE32 x86, PS3 ELF is PowerPC64 big-endian with descriptor/TOC conventions; never apply addresses across builds.
- Preserve phase notes and explicitly document corrections. Prefer direct disassembly when decompiler results disagree.
- Use a research branch for new evidence, run relevant tests, update RESEARCH-STATUS.md and commit only the targeted files.
- No live network tests without explicit authorization. Treat all external or peer data as untrusted.
- Prioritize collision/physics, PS3 geometry and platform comparison. Multiplayer implementation is paused.
