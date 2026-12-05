# Smash Cars (PC) — Cut Content

Workstream G. Every reference to unfinished / disabled / cut
functionality found across workstreams A (binary), B (assets), C
(Lua/RTTI), D (prior verification) and E (REA). No execution. Each
item carries evidence + confidence + what would resolve it.
Confidence tags as in ENGINE-ARCHITECTURE.md. "Cut" here means the
evidence shows the thing is present-but-unused, present-but-disabled,
present-but-unreachable, or referenced-but-absent — the exact shade
is stated per item; do not upgrade an item to "removed feature" when
the evidence only shows "unused".

## 1. Multiplayer cut down on PC (the largest cut)

### 1.1 The shipped PC build is single-player only

- Steam app 111300 is listed on Steam as single-player only (no
  multiplayer), with Achievements, Cloud, Leaderboards and Family
  Sharing (STEAM_PORT.md §0).
- Yet the PC binary contains the full native lobby surface
  (`net::lobby::LobbyMng`, `SimplePagingLobby`, RPC methods,
  callbacks) and the PC `scripts.ga` contains the MP Lua files
  (`mp_loader.lua`, `multiplayer.lua` at top level, `mp_bomb_tag_loader.lua`,
  `server_connection.lua`, `steam/ranking.lua`). The code is present;
  the *path to reach it* is not (see 1.2–1.3).
- **Confidence: VERIFIED** (binary + archive contents, A/C/B).
  The *reason* it was cut (a business decision, a technical block,
  or a late removal) is not in the evidence — do not assert one.

### 1.2 No caller for the lobby constructor; no live lobby store

- `SimplePagingLobby` constructor `00696280`: **zero callers** in
  A's 59,319-edge call graph; zero callers for its RPC handlers
  `00693b00/00693b30/00693b50/00693b70` — same result as the prior
  workbench (A §4; D E15 VERIFIED). Prior PE byte scan also found
  neither a matching `E8`/`E9` relative call/jump nor a literal
  32-bit copy of the address in the scanned sections (computed
  targets not excluded).
- **No nonzero store to `LobbyMng+0x20`** (the active-lobby pointer)
  was found: ctor zeroes it (`00433f8e`), `activate` `00433ea0`
  zeroes it, destructor-adjacent code clears it (D E11/E13; A §4).
- The four RPC handlers are virtual-dispatch stubs (vtable slots
  `+0x20/+0x24/+0x28/+0x2c`), so the concrete lobby type is reachable
  only through a method table / factory indirection Ghidra cannot
  see, or through placement-new (A §4).
- **Confidence: VERIFIED** (negative result, two independent runs).
  **What would resolve it:** a PS3 EBOOT analysis showing the
  corresponding initialisation path (prior docs' proposed
  discriminator; PS3 EBOOT is header-only here, D G16/J04
  NOT-CHECKABLE-HERE), or a Ghidra indirect-call / factory trace of
  the `00694xxx` send-sink table argument.

### 1.3 `luaGoToMultiPlayer` routing (PC claim, unconfirmed)

- Prior FINDINGS.md: stock PC menu `script.lua` routes
  `luaGoToMultiPlayer` to Options at lines 243–244. D F24
  UNVERIFIED. C §8: PS3 routes it at line 193 to
  `self.multiplayer:goTo()` — *not* to Options; the string is 0× in
  both PC exes (expected: it is a Lua/SWF string, not a native
  symbol). If the PC claim holds, it is a PC-vs-PS3 difference and
  the cut-down behaviour (MP button → Options). **What would resolve
  it:** decoding the PC `scripts.ga` menu `script.lua` to line level
  (B's readers decode the archive; the menu script's exact routing
  was not extracted in this job).

### 1.4 `steam/ranking.lua` — PC replacement for PSN leaderboards

- PC-only file in `scripts.ga` (absent from the PS3 export), listed
  under `levels/menu/steam/ranking.lua` (C §7/§9). Presumably the PC
  (Steam) replacement for the PSN `np_ingame.ScoresContext`
  leaderboards. **Not decoded here** (C §11: PC Lua is not fully
  decoded). **What would resolve it:** B's `ga_reader.py` extraction
  of the file + a line read.
- Related: `np_ingame.ScoresContext:createContext()` (`ranking.lua:88`,
  PS3) is out of scope for the networking port per INVENTORY.md §2;
  `np.trophy.Manager:instance():isTrophyUnlocked(i)` /
  `:unlockTrophy(i)` is used only by menu cheat 6 (C §3.4/§7).

### 1.5 `server_connection.lua` — PC only

- PC-only file in `scripts.ga`, absent from PS3 (C §7). Contents not
  decoded. Name suggests a server-connection helper for the PC
  build; whether it is live, stubbed or dead is **OPEN**.
  **What would resolve it:** extraction + line read (as 1.4).

### 1.6 `mp_bomb_tag_loader.lua` — PC only, bomb/tag mode

- PC-only file in `scripts.ga`, absent from the PS3 export (C §7).
  A bomb/tag MP mode loader. No PS3 counterpart; contents not
  decoded (C §9). The string `mp_bomb_tag` occurs 2× in both PC
  `scripts.ga` variants (C §9) — the file is stock, not part of the
  PitLane delta. Whether the mode is playable, stubbed or
  unreachable on PC is **OPEN**. **What would resolve it:**
  extraction + line read, plus a check for a matching scene/cfg
  (no `mp_bomb_tag` scene exists in the scene list — m01–m12 /
  mp01–mp12 only, C §5).

## 2. Test scenes — PC only

- `levels/break_off_test/` and `levels/effectsTest/` (`cfg.lua` +
  `script.lua`) — PC-only test scenes in `scripts.ga`, no PS3
  counterpart (C §7). Strings `break_off_test` (2×) and `effectsTest`
  (3×) occur in both PC `scripts.ga` variants (C §7). Contents not
  decoded; whether they load, what they test, and whether they are
  reachable from any menu are **OPEN**. **What would resolve it:**
  extraction + line read; a live run loading each scene.
- `levels/default/` cfg exists (`laps = 12`, `use_time`) and is
  reachable via the `DEFAULT_MISSION_CHEAT` (menu cheat 4,
  `LoadMap('default')`) — this one is a *dev* scene that is
  reachable, not cut (C §5/§7).

## 3. `is_begins('vr'` check — PC only, unresolved

- The PC `scripts.ga` literals contain `is_begins('vr'` (in the
  `utils.lua` region); **no `vr` scene or check exists in the PS3
  Lua** (C §7). Unresolved: needs `.ga` decoding. Possibly Virus Run
  leftovers; **do not assert a VR mode exists**. Prior docs note PS3
  scenes `mp07` / `vr*` observations (D G20 NOT-CHECKABLE-HERE —
  no PS3 files here to check). **What would resolve it:** decoding
  the PC `utils.lua` region around the literal + a search for `vr*`
  scene names in the PC archives (B's inventory has no `vr*` entry
  in the 1,514 — a negative check worth running explicitly).

## 4. `"Please Buy Game"` string

- Present in **both** PC `scripts.ga` variants (1×), absent from PS3
  Lua (C §7). Context not recovered (packet encoding); possibly a
  demo/purchase check in PC-only menu/garage code. **Unresolved.**
  **What would resolve it:** decoding the surrounding Lua in the
  live and stock archives (B's reader + a targeted extraction).

## 5. Disabled cheats / debug — shipped but gated

These are **not** cut content in the strict sense — they are shipped,
live code gated by launch options — but they are the disabled-by-
default surface, so they belong here. Full catalogue in C §7.

### 5.1 Gating

All cheats are gated by `_crssFindOption(nil, 'LimitedCheats', 0)`
(and the `onCheatPressed` event). Options: `'QuickTest'`
(`loader.lua:69`, also the `QuickTest` literal in PC `scripts.ga`),
`'SkipIntro'` (menu → MainMenu), `'DebugInfo'` (enables
`Loader:debugSay(txt)` → HUD `txtDebug`, `base_loader.lua:302-307`),
`'LogWrite'` (`utils.lua:558`). (C §7.)

### 5.2 Menu cheats (`Scenes/menu/script.lua:onCheatPressed`, 0–9)

0 = `unlock.MasterUnlock()` (also reachable via the commented-out
`DIRTYHACK` in `finishDataProcessing`); 1 = push Rewards; 2 = toggle
`ALLOW_MULTIPLAYER_CHEAT` (lets `MultiPlayer:Initialize` proceed
offline, `multiplayer.lua:465` — **the cheat that bypasses the online
gate**); 3 = font viewer (cycles `font_viewer_fonts` on the `Empty`
menu); 4 = toggle `DEFAULT_MISSION_CHEAT` (loads the `default` scene
directly); 6 = unlock trophies 0/5 then 1/2/3 (`np.trophy.Manager`);
7/8 = menus fade in/out; 9 = in Lobby, toggle `CHEAT_TUS_EDIT` (edit
TUS fields in place); otherwise toggle the loading-screen viewer
(cycles `add_utils.helpText` hints). (C §7.)

### 5.3 Race-loader cheats (`Support/loader.lua:onCheatPressed`, 796–860)

0 = `guano()` ("CHEAT: Guano"); 1 = message viewer (cycles
`MESSAGES_LIST`: OUT OF TRACK, BAD ACCIDENT, SHORTCUT, FINAL LAP!,
FINISH!, SMASH!, …); 4 = cycle `CHEAT_MISSION_END` 0–4, resolved by
`onDebugTimer` to lose / bronze / silver / gold in 3 s
(`CHEAT_WINS_MSG`); 5 = toggle wrong-way detection; 6 = +50 stars
(`useStars('cheat', true)`); 7 = unlimited play (`mission_ended =
true`); 8 = hide HUD; 9 = `editor:restaff()`. A commented-out block
(0–4 = instant gold/silver/bronze/lose) shows an older cheat mapping.
`mp_loader.lua:288` `onCheatPressed` is an **empty stub**. (C §7.)

### 5.4 Debug rendering / logging

`gprj.DebugRend.isDebugRender('ShowAllChecks')`
(`add_utils.lua:69`); `crsLogFileLine(…)`; `utils.Debug/Info/Warning/
Error/Critical/Fatal` levels; `SetDebugMetaTable`. (C §7.)

### 5.5 Unused / commented-out items (Lua)

- `_tbl_data.lua`: `bad_accident_pause` marked "not used at the
  time" (in-file comment). (C §7.)
- `cfg.count_object`: referenced in code (`base_loader.lua:157`),
  set in **no** shipped cfg. Possibly a cut/unused field. (C §5/§7.)
- `Loader:onCheatPressed` contains the commented-out older cheat
  block (§5.3). `MenuLoader` contains a commented-out
  `pass_to_reward_frame` table ("where this table is used?").
  (C §7.)
- `_tbl_nitro.lua` contains a `['cheat'] = 0` entry (a nitro reward
  class named "cheat"). (C §7.)
- `mp_loader.lua:288` `onCheatPressed` empty stub (§5.3).
- `Set Global Value:<...>` room message: ignored by the handler
  (empty stub in the original) — see NETWORKING.md §1.6.
- **Confidence: VERIFIED** (PS3 Lua source, C). PC equivalents are
  not line-verified (PC Lua not fully decoded, C §11).

## 6. The 5 largest functions — purpose unresolved

| Address | Size | Note |
|---|---|---|
| `0x008b71a0` | 28,178 B | Largest function in the binary. Purpose unresolved. |
| `0x0089f5f0` | 28,115 B | 2nd largest. Purpose unresolved. |
| `0x00899840` | 23,837 B | Purpose unresolved. |
| `0x008b1410` | 23,826 B | Purpose unresolved. |
| `0x008a6460` | 23,812 B | Purpose unresolved. |

(A §7.) Decompiled in batch-2: no string literals in their heads;
each repeatedly calls `008aed00` ×11 and `008aed10` ×10 — A calls
them generated static-init/table functions, exact table purpose
unresolved (A §9). A 6th (`0088baf0`, 16,086 B) and two more
(`00614540` 12,084 B; `00557120` 12,008 B) are likewise unresolved.
**These are not "cut content" by evidence — they are unresolved
code.** They are listed here because a cut/disabled subsystem, if
one exists in native code, could be hiding in them; that is a
hypothesis, not a finding. **What would resolve it:** reading the
batch-2 decompiles (`ghidra_out/unpacked/batch2/decompile_batch2.txt`)
for the tables they build, and checking what references those tables.

Also unresolved: `0x0055c240` (the single decompiler timeout, 60 s)
(A §10).

## 7. Other cut / unfinished references

### 7.1 `SimplePagingLobby` ctor with no caller — see §1.2 (the same item, listed once here for the cut-content index).

### 7.2 No-nonzero-store lobby field — see §1.2.

### 7.3 PS3-only items with no PC counterpart (prior-only)

- PS3 `menu.ga` (2 entries: one `.sbf` + one `.versions`) — the PC
  directory has no `menu.ga`, though `004745c0` mounts `/menu.ga`
  (A §1; prior FINDINGS.md table). Whether a full PC install has it
  is OPEN (ENGINE-ARCHITECTURE.md §11.13).
- PS3 `.geomdata` pairing and PS3 texture `.tex_data` pairing —
  prior-only, no PC counterpart (D G18/G19 NOT-CHECKABLE-HERE).
- PS3 MSFC audio — prior-only (AUDIO.md §4.3).
- PS3 `scripts.sdat` (jkGA header) — entries/payload not analysed
  in the prior docs either (FINDINGS.md table).

### 7.4 The live `scripts.ga` PitLane hook — a mod, not cut content, but recorded here because it changes shipped behaviour

- Live-only hook (C §9): at live offset ~169,684, in the tail of
  `utils.lua`, the live file executes an external
  `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` at load time
  (`os.getenv("LOCALAPPDATA")`, `io.open(… "rb")`, `:read("*a")`,
  `pcall(setfenv(…))` with a `"@Pit Lane"` chunk name). That file is
  not in this workspace; its contents are unknown. **Security note:**
  arbitrary-Lua execution from a user-writable path — the same
  `loadstring`/`setfenv` hazard as `datagen.Script2Tbl`.
- B vs C disagree on *which* entry carries the live-vs-stock delta
  (B: `loader.lua` index 30 by decompressed hash; C: a span inside
  `utils.lua` by raw-byte comparison) — see ENGINE-ARCHITECTURE.md
  §10. Both agree the live file is a third variant (`3a4f691b…`,
  neither stock `69ed6d9a…` nor prior modded `7748470c…`).
- **What would resolve it:** B's reader diff of `loader.lua` and
  `utils.lua` entry-by-entry (decompressed), and the contents of
  `%LOCALAPPDATA%\SmashCars-PitLane\garage.lua` if it exists on the
  install machine.

### 7.5 `spu::Handle<char>` — a PS3 leftover name on PC

- The RTTI table contains `spu::Handle<char>` (an SPU / PS3 Cell
  handle type) in the PC table (C §2/§7). Suggests shared code with
  the PS3 build; its PC role is unknown. Not evidence of a cut
  feature — evidence of a shared codebase. Listed for completeness.

### 7.6 Havok Visual Debugger server strings

- Strings for the Havok VDB server (`Server created and will poll
  for new client(s) on port …`) are present (A). Whether the VDB
  server runs in the shipped build is OPEN — it may be dead code
  from the Havok library, not a cut feature. **What would resolve
  it:** finding (or not finding) the VDB server's start call among
  the WS2_32 call sites (`import_callers.tsv`).

### 7.7 `count_object`, `bad_accident_pause` — see §5.5.

## 8. What was checked and found *not* cut

- The marker editor (`Support/editor.lua`, `Editor = class()`):
  subscribes to the six marker events; `onAddMarker` creates
  objects from `_tbl_stuff[mrk_type]`; `restaff()` re-places all
  markers. This is a **shipped in-game editor, not cut content** —
  but it is the mechanism a TrackStudio-style tool would mirror
  (C §7).
- `mp10/11/12` cfgs: C corrects the port's INVENTORY.md §6 — they
  **do** have distinct `cfg.lua` payloads (only mp02/mp05/mp08 are
  deduplicated copies). Not cut, just deduplicated.
- The 5 largest functions are unresolved, not cut (§6).
