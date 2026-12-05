# Smash Cars (PC) — Asset Formats

**Game:** Smash Cars, PC / Steam app 111300, Creat Studios (2011).
**Scope:** workstream B of the TrackEngine research job — the on-disk asset
formats: `.ga` archives, SBF payloads, GEOM, textures, scripts, sound.
**Method:** static parsing only. The game was never executed and no game
assets were uploaded anywhere. All findings below were produced by
independently written Python 3 readers in `readers/` against the PC game
files in `~/workspace/reverse/smashcars-pc/"Smash Cars"/`.
**Date verified:** 2026-12-04.

## Confidence legend

| Tag | Meaning |
|---|---|
| **VERIFIED** | Parsed and cross-checked against multiple files/entries, or against the unpacked exe's code. |
| **INFERRED** | Consistent with the evidence but not proven (e.g. a field whose value pattern fits one interpretation). |
| **UNKNOWN** | Observed but not understood, or not yet checked. |
| **OPEN** | A known gap; listed in §13 with what would resolve it. |

## Prior research

Benjamin supplied six markdown summaries of a prior Windows x64 C++20
research workbench (`SmashCars::Assets`, Ghidra 12.2, REA 7.0) in
`research/prior-findings/` (`ASSET-FORMATS.md`, `FINDINGS.md`,
`ENGINE-ARCHITECTURE.md`, `PHASES-4-6.md`, `README-workbench.md`,
`VEHICLE-PHYSICS.md`). The workbench **source was not supplied** — only the
summaries — so every reader here is independently implemented. Prior claims
were used as leads and re-verified where checkable; §12 is the
claim-by-claim verification table. Where a prior claim checks out it is
cited as `[prior: <doc>]`; where it does not, it is marked
**UNVERIFIED / OPEN** rather than repeated.

---

## 1. Archive inventory

Six `jkGA` archives, plus a backup copy of `scripts.ga`:

| Archive | Size (bytes) | SHA-256 | Entries | Codecs |
|---|---|---|---|---|
| `common.ga` | 9,755,191 | `f0234b29…4263090` | 150 | LZ-A 150 |
| `Geometry.ga` | 41,830,307 | `88794157…1251c4fd` | 88 | LZ-A 88 |
| `Textures.ga` | 123,429,063 | `81d2f8ce…4c4dfd` | 985 | LZ-A 985 |
| `scenes.ga` | 29,973,809 | `0e2a71ae…dbc0af3` | 39 | LZ-A 39 |
| `scripts.ga` | 229,906 | `3a4f691b…aec7b68` | 164 | LZ-A 97, raw 66, RLE 1 |
| `dswf.ga` | 1,658,719 | `d3053b19…4112d0cd` | 88 | LZ-A 85, RLE 3 |
| `scripts.ga.pitlane-backup` | 229,906 | `69ed6d9a…79e56c` | 164 | (same layout; see §9) |
| **Total** | **206,876,892** | — | **1,514** | LZ-A 1,444, raw 66, RLE 4 |

Full SHA-256 values: see `asset-inventory.csv` (per-entry hashes) and the
`ga_reader.py info` command (per-archive hash). Other files examined:
`media/sound/*.ogg` (280 files), `media/sound.bnk` (18,408 bytes),
`media/sound.prj` (69,008 bytes), `Language/English/common.tbl`
(49,904 bytes), `config.crs` (604 bytes), `controller.dat` (24 bytes),
`autoexec.gm`, `config.gm`.

Entry-name inventory (1,514 rows, with sizes, offsets, codec, status and
decompressed hashes): `asset-inventory.csv`.

---

## 2. jkGA v5 archive format — VERIFIED

### 2.1 Header (36 bytes, little-endian)

| Offset | Size | Value (all 6 archives) | Status | Meaning |
|---|---|---|---|---|
| 0 | 4 | `6a 6b 47 41` = `"jkGA"` | **VERIFIED** | Magic. Also checked in the unpacked exe: archive-open (VA `0x756840`) does `cmp dword [edi], 'jkGA'`, then reads a u16 at header+4 and requires it to be 5. |
| 4 | 2 | `5` | **VERIFIED** | Version. Confirmed by the exe check above. |
| 6 | 2 | `1` | **VERIFIED** | Constant. |
| 8 | 4 | `0x00010004` | **VERIFIED** | Tag. PC = `0x00010004`; PS3 = `0x00020004` per [prior: ASSET-FORMATS.md] (not checked — no PS3 archives here). |
| 12 | 2 | `1` | **VERIFIED** | Constant. |
| 14 | 2 | `0` | **VERIFIED** | Constant. |
| 16 | 2 | `1` | **VERIFIED** | Constant. |
| 18 | 2 | `0` | **VERIFIED** | Constant. |
| 20 | 2 | `4` | **VERIFIED** | Constant. |
| 22 | 2 | `1` | **VERIFIED** | Constant. |
| 24 | 4 | varies (see below) | **VERIFIED** | `a` = directory size in bytes. |
| 28 | 4 | `a + 36` | **VERIFIED** | `b` = file offset of the first entry's data. |
| 32 | 4 | 65536 / 65535 / 22761 | **UNKNOWN** | Value per archive: common 65536, Geometry 65535, Textures 65536, scenes 65536, scripts 22761 (`0x58E9`), dswf 65535. The exe open code uses header+32 in a division to compute a count (`(header+32 + header+20 − 1) / header+20`, header+20 = 1), then allocates from it; no directory field has been tied to it with confidence. Do not present it as settled. |

Header values per archive (`a` / `b`):

| Archive | a (dir size) | b (first data) | u32@32 |
|---|---|---|---|
| common.ga | 11,404 | 11,440 | 65,536 |
| Geometry.ga | 12,912 | 12,948 | 65,535 |
| Textures.ga | 89,504 | 89,540 | 65,536 |
| scenes.ga | 9,692 | 9,728 | 65,536 |
| scripts.ga | 11,304 | 11,340 | 22,761 |
| dswf.ga | 5,976 | 6,012 | 65,535 |

Bytes 4–23 are identical in all six archives:
`05 00 01 00 04 00 01 00 00 00 01 00 00 00 04 00 01 00 00 00`.
Do not over-interpret them as u32s without code evidence; the u16 reading
above is the one the exe's version check uses.

Hex dump — `common.ga` first 36 bytes (representative; the other five
differ only in the `a`/`b`/u32@32 fields):
```
6a 6b 47 41 05 00 01 00 04 00 01 00 00 00 01 00 00 00
04 00 01 00 00 00 8c 2c 00 00 b0 2c 00 00 00 00 01 00
```
`scripts.ga` first 36 bytes (note u32@32 = `e9 58 00 00`):
```
6a 6b 47 41 05 00 01 00 04 00 01 00 00 00 01 00 00 00
04 00 01 00 00 00 28 2c 00 00 4c 2c 00 00 e9 58 00 00
```

### 2.2 Directory — XOR-obfuscated, then a name/record tree

The directory is the file region `[36, 36+a)`. It is **not** plain and
**not** RLE-compressed (see §2.3). It is XOR-decoded with an LCG stream
implemented in the exe at VA `0x7569f0` and reproduced here:

```
state = (len * 0x19660D + 0x3C6EF35F) mod 2**32
per byte: key = (state & 0xFF) + ((state >> 8) & 0xFF) + ((state >> 16) & 0xFF)
          byte ^= key mod 256
          state = state * 0x19660D + 0x3C6EF35F  (mod 2**32)
```
**VERIFIED:** decoding all six directories with this stream yields plain
entry names, and the entry counts match the prior claims exactly (§12).

Evidence that the directory is obfuscated rather than compressed:

- Directory entropy ≈ 7.97–8.00 bits/byte (near-random); entry-data
  entropy is 6.0–7.0 (compressed but structured).
- `zlib.decompress`, `lzma.decompress`, `bz2.decompress` at offset 36 all
  fail (`incorrect header check` / `Input format not supported` /
  `Invalid data stream`).
- Applying the exe's RLE decoder (§3.3) to the XOR-decoded directory
  over-expands it (common: 45,501 bytes vs the expected 11,440) and
  corrupts u32 fields containing bytes ≥ `0xC1` — so RLE is **not** the
  directory codec; it belongs to entry payloads.

Directory header (XOR-decoded, u32 LE) — **INFERRED** layout, values vary
per archive:

| Field | common | Geometry | Textures | scenes | scripts | dswf |
|---|---|---|---|---|---|---|
| [0] | 16 | 12 | 12 | 16 | 24 | 12 |
| [1] | 40 | 36 | 36 | 40 | 48 | 36 |
| [2] | 260 | 2,152 | 23,680 | 356 | 1,468 | 2,152 |
| [3] | 5,104 | 0x01000000 | 0x01000000 | 1,348 | 4,836 | 0x01000000 |
| [4] | 0x01000000 | 88 | 985 | 0x01000000 | 7,840 | 88 |
| [5] | 9 | 0x01000004 | 0x01000004 | 13 | 11,144 | 0x01000004 |
| [6] | 0x01000004 | 0 | 0 | 0x01000004 | 0x01000000 | 0 |
| [7] | 0 | 0 | 0 | 0 | 59 | 0 |

Interpretation (**INFERRED**): [0] is a header size; [1] = [0]+24 is the
offset of a `jkR` record (see below); [2] (and [3]–[5] where present) are
offsets of tables inside the directory — the first entry name sits
exactly at [2] in every archive (common 260, Geometry 2,152, Textures
23,680, scripts 1,468, dswf 2,152; scenes' first name `m01.sbf` is at
1,348 = [3], with a path-component string `menu` at 1,268). The
`0x01000000` / `0x01000004` constants and the small integers after them
(88 / 985 = entry counts for Geometry/Textures/dswf; 9 for common, 13 for
scenes, 59 for scripts) are **UNKNOWN** in meaning — 9/13/59 do not equal
entry counts and are not yet tied to a field.

A `jkR` magic (`6a 6b 52 00`, u32 `0x00526b6a`) sits at directory offset
[1] (36/40/48) in every archive, followed by small u32s (e.g. common:
`00 00 00 02 00 00 00 00 00 00 00 02 00 00 00 14 00 00 02`). It is
**INFERRED** to be a directory sub-record marker; its fields are
**UNKNOWN**.

The directory is a tree, not a flat list: path components are stored
separately from basenames (scripts: `levels`, `menu`, `steam`, `libs`;
scenes: `menu`), and record tables precede the name table. The parent
links that compose full paths (e.g. `levels\m01\cfg.lua`) are **not yet
decoded** — see §13. Entry records are found by scanning for names; the
reader tolerates the interleaved tree data.

### 2.3 Entry records — 24 bytes, VERIFIED

Each entry is `[name, NUL-terminated, padded to a 4-byte boundary]` +
24 bytes = 6 × u32 LE:

| Field | Meaning | Status |
|---|---|---|
| f0 | `(flags << 16) \| compressed_size` — low 16 bits only | **VERIFIED** |
| f1 | `0` always (observed on all sampled records) | **VERIFIED** |
| f2 | File offset of this entry's data, relative to `b` (first entry data start). File offset = `b + f2`. | **VERIFIED** — checked against SBF file-offset differences (Geometry: 0, 15765, 34974, …) and against every entry's decompressed output. |
| f3 | `0x40000000` constant (observed) | **UNKNOWN** |
| f4 | Decompressed size of the **first segment** (see §4) | **VERIFIED** for single-segment entries; capped at 262,144 for multi-segment entries. |
| f5 | `0xFFFFFFFF` (−1) constant (observed) | **UNKNOWN** |

Flags in f0 high 16 bits: `0x2000` = LZ-A (§3.2), `0x1000` = RLE (§3.3),
`0x0000` = stored raw. Examples:

| Entry | f0 | f2 | f4 | Meaning |
|---|---|---|---|---|
| `_tbl_car_unlocks.lua` (scripts) | `0x2000047c` | 0 | 3,321 | LZ-A, 1,148 comp → 3,321 decomp |
| `_tbl_cars.lua` (scripts) | `0x20000877` | 1,195 | 9,584 | LZ-A, 2,167 comp → 9,584 decomp |
| `_tbl_car_unlocks.lua.debug` (scripts) | `0x0000002f` | 1,148 | 47 | raw, 47 bytes |
| `airring.geom` (Geometry) | `0x20003d95` | 0 | 20,120 | LZ-A, 15,765 comp → 20,120 decomp |
| `CSwakeboard19a.tex` (Textures) | `0x200075c1` | 0 | 131,383 | LZ-A, 30,145 comp → 131,383 decomp |
| `m01.sbf` (scenes) | `0x2000503f` | 0 | 262,144 | LZ-A, first segment only (multi-segment) |

Entry file offsets are **not** stored as plain u32s anywhere in the
directory (searched); they are derived as `b + f2`. `f2` is monotonic in
directory order in every archive **except** `scripts.ga`, where the file
data is stored in a different order than the directory lists (f2
non-monotonic, but in file-offset order the data is fully contiguous
with zero gaps). The reader computes entry spans in file-offset order
for that reason.

The exe's lookup function (VA `0x756520`) binary-searches 24-byte
records in memory (`index × 24`), which corroborates the 24-byte record
size. It strips a leading `/` or `\` and splits paths at `/`.

### 2.4 Companion entries

Entries come in pairs, and the pairings are part of the format:

| Archive | Pairing | Count |
|---|---|---|
| common.ga | `<name>.sbf` + `<name>.versions` | 75 + 75 = 150 |
| scenes.ga | `<name>.sbf` + `<name>.versions` + `scripts.sbf` (one per level) | 13 + 13 + 13 = 39 |
| scripts.ga | `<name>.lua` + `<name>.lua.debug` | 82 + 82 = 164 |
| dswf.ga | `<name>.dswf` + `<name>.swf` | 44 + 44 = 88 |
| Geometry.ga | `.geom` only | 88 |
| Textures.ga | `.tex` only | 985 |

`.versions` entries are small (tens to a few hundred bytes) LZ-A payloads;
their content is **not yet parsed** (OPEN). `.debug` entries are raw
text: the source path of the matching `.lua` file, e.g.
`D:\SC2\Work\Prog\Scripts\_tbl_car_unlocks.lua\r\n` (**VERIFIED** —
see §9). `.swf` entries are the Flash sources paired with the compiled
`.dswf` UI files; their content was not decompressed in detail (they are
ordinary SWF data once decompressed — **INFERRED**, not verified).

---

## 3. Entry codecs

### 3.1 Raw (flag `0x0000`) — VERIFIED

Stored uncompressed. Used by all 66 `.debug` entries (scripts.ga).
`comp_size == decomp_size`.

### 3.2 LZ-A (flag `0x2000`, exe VA `0x756b30`) — VERIFIED

Used by 1,444 of 1,514 entries. Format:

- The **first byte of the compressed stream is the escape/marker byte
  `M`** (it varies per entry: `0x00` for scripts Lua, `0xE1` for Geometry,
  `0x56` for Textures, `0x83` for scenes, `0x7B` for common, `0xE5` for
  dswf, …).
- Byte `!= M`: literal.
- Byte `== M`, next byte `== 0`: literal `M`.
- Byte `== M`, else: two varints — `length`, then `offset` — and copy
  `length` bytes from `output − offset`, byte-wise (overlap allowed).
- Varint (exe VA `0x756aa0`): **big-endian 7-bit groups**. Each byte
  contributes 7 bits; high bit set means another byte follows; the first
  byte's low 7 bits are the most significant group. Two-byte value =
  `((b0 & 0x7F) << 7) | b1`. (This is *not* LEB128 — the groups are
  big-endian. An initial LEB128 implementation produced clean text for
  ~165 bytes then failed with an impossible offset; the big-endian
  reading fixes it exactly.)

**Verification:** the reader's LZ-A implementation decompresses 893
entries to exactly their recorded length with clean content (Lua source,
SBF headers, `PMCD` geometry, `vtbl` textures) and 555 multi-segment
entries to exactly their recorded first-segment length (§4). Example
— scripts entry 0 (`_tbl_car_unlocks.lua`, 1,148 comp → 3,321 decomp):
```
--Unlocks table - single table for all car unlocks.
-- Upon sucessfull completion of mission player unlocks car chassis and/or bodies and/or painting layers
-- This table provide data on which...
```
(the original's typos `sucessfull` / `provide` are in the file).

### 3.3 RLE (flag `0x1000`, exe VA `0x756a50`) — VERIFIED

Used by 4 entries (`tblext.lua` in scripts.ga; `I_empty.dswf` and two
others in dswf.ga). Format: byte `< 0xC1`: literal; byte `>= 0xC1`:
repeat the *next* byte (`byte − 0xC0`) times (1–63). **Verified** by
exact-length decompression: `tblext.lua` 93 comp → 103 decomp
(`function _G.table.address(tbl)\r\n    -- table: 00000000\r\n ...`),
`I_empty.dswf` 351 comp → 524 decomp (clean SBF header).

### 3.4 Other exe codecs — identified, NOT assigned

The unpacked exe also contains: a second LZ variant (VA `0x756ba0`,
token `[marker][u8 length][u16 LE offset]`), a byte-wise NOT function
(`0x756c20`), a u16 byte-swap (`0x756c40`), a byte-reverse (`0x756c70`),
and a repeating-key XOR (`0x756cb0`). Which payloads (if any) use them is
**UNKNOWN** — no call-site evidence ties them to `.ga` entries, and the
second LZ variant fails on entry data (bad offsets immediately). zlib
1.2.5 is linked in the exe (`inflate`/`deflate` strings present) but
there is **no evidence** it is used for `.ga`; do not claim it is.

---

## 4. Multi-segment entries — the main limitation

**555 of 1,514 entries are multi-segment** (common 12, Geometry 35,
Textures 477, scenes 25, dswf 6, scripts 0). For these, the directory
record only describes the **first segment**: f0 holds only the low 16
bits of the compressed size (capped at 65,535) and f4 caps at 262,144
decompressed bytes. The rest of the entry's data follows contiguously in
the file (the gap between this entry's first segment and the next entry
in file-offset order is exactly the continuation data), but the
segment-continuation format is **not yet determined**.

Evidence:

- `m01.sbf` (scenes): first segment 20,543 comp → 262,144 decomp; the
  entry's full span is 2,336,588 bytes. Decoding the whole span as one
  LZ-A stream yields 267,687 bytes then fails with an impossible offset
  — the stream diverges just past the first segment.
- Bytes at the first segment boundary (file offset 30,271) are
  `15 01 16 83 ef 03 81 84 1a 83 83 87 58 85 ed 6c b1 ff ff ff ff
  b1 04 04 b1 08 08 b1 10 10 b1 20 20 b1 40 40 b1 81 00 81 00 ...` —
  a structured `b1 xx xx` table, **not** LZ-A with the entry's marker
  (`0x83`). This looks like a different codec or a raw section, and is a
  lead for the Ghidra/REA workstream, not a conclusion.
- The reader therefore decompresses the **first segment only** for these
  entries and reports them as `partial` (with the full file span) in
  `asset-inventory.csv` and in `ga_reader.py verify` output. The first
  segment always contains the SBF header, the name table and the string
  table, so scene/texture *metadata* is still readable; the *bulk*
  payload (geometry, pixels, Havok data) is not.

Consequences: the M01 atlas (`m01_texture_atlas.tex`, span 395,792) and
all 12 `mXX_texture_atlas.tex` entries are partial, so their `vtbl`
footers (at the end of the decompressed payload) are unreachable — see
§7. Scene SBFs (`m01.sbf` etc.) are partial, so only their first
262,144 bytes are readable. **893 entries are fully decompressed and
verified; 555 are first-segment only; 66 are raw.**

---

## 5. SBF payload format — VERIFIED (header), INFERRED (sections)

SBF is the container inside most decompressed `.ga` entries. SBF magic
`44 33 22 11` (u32 LE `0x11223344`) appears at decompressed offset 0.

### 5.1 Header — 7 × u32 LE (28 bytes)

| Offset | Field | Example values | Status |
|---|---|---|---|
| +0 | magic `0x11223344` | — | **VERIFIED** |
| +4 | `A` | 5,481 / 418 / 34,473 (common); 219 (airring); 237 (CSwakeboard19a); 7,751 (m01) | **INFERRED** — offset (in decompressed coordinates) of the payload after the header/name tables. Always larger than f6. |
| +8 | f2 | 20 | **VERIFIED** constant on type-A |
| +12 | f3 | 36 | **VERIFIED** constant on type-A |
| +16 | f4 | 64 / 92 | **INFERRED** — offset of a name/section table; the entry's own name string sits at/near f4. |
| +20 | f5 | 92–196 | **INFERRED** — offset of a table of u32 offsets (increasing, small steps, e.g. `0x820, 0x850, 0x880…` step `0x30`). |
| +24 | f6 | 192–22,228 | **INFERRED** — offset of the string table of referenced resource names. |

Sampled headers (decompressed offset 0):

| Entry | A | f2 | f3 | f4 | f5 | f6 |
|---|---|---|---|---|---|---|
| `localtextures.sbf` (common) | 5,481 | 20 | 36 | 64 | 104 | 1,072 |
| `lscreen.sbf` (common) | 418 | 20 | 36 | 64 | 96 | 200 |
| `mediterranean.sbf` (common) | 34,473 | 20 | 36 | 64 | 104 | 22,228 |
| `airring.geom` (Geometry) | 219 | 20 | 36 | 92 | 184 | 192 |
| `CSwakeboard19a.tex` (Textures) | 237 | 20 | 36 | 92 | 196 | 204 |
| `m01.sbf` (scenes) | 7,751 | 20 | 36 | 64 | 92 | 4,056 |
| `I_controls.dswf` (dswf) | 855 | 20 | 36 | 64 | 108 | 252 |

A **second layout (type-B)** exists: `scripts.sbf` entries inside
`scenes.ga` have A=88, f2=12, f3=28, f4=56. Type-A parsing must **not**
be applied to them; their fields are reported without interpretation.

A second SBF magic appears at decompressed offset 28 in every SBF
examined — the payload is a **sequence of SBF records**, each starting
with the magic. The first record is the container header; the
sub-record fields (e.g. the second record's `A`=1 or 2) are **UNKNOWN**.

### 5.2 Name and string tables

- The entry's own name is at/near f4: `m01.sbf`, `geometry\airring.geom_data`,
  `Textures\CSwakeboard19a.tex_data`, `dswf\I_controls.` (+ token).
- A string table of referenced resource names starts at/near f6, e.g.
  m01 f6=4,056 → `Textures/TimesNewRoman_r_30.tex`,
  `Textures/CSwakeboard19a.tex`, …; localtextures f6=1,072 →
  `_I_Menu_Controls01.tex`; dswf f6=252 → `es\I_Menu_Garage_06.tex`.
- **M01 name count:** the first segment of `m01.sbf` contains **128**
  resource-name strings in the f6 table (all distinct). Prior docs claim
  **127 name records** [prior: FINDINGS.md]. The substance is
  **VERIFIED** (same table, same order, same names); the count differs by
  one, most likely a counting-method difference (the entry's own name at
  f4 is a 129th string if counted). Marked **OPEN** for the exact
  reconciliation, not a contradiction.
- `PMCD` (4 bytes) appears in most Geometry / Textures / dswf SBFs
  (Geometry 86 of 88 entries, Textures 985, dswf 44), typically at
  offset 71–84, followed by u32 4 and two u32 fields. It marks a
  sub-container; its full layout is **INFERRED** (see §6 for GEOM).
  It is absent from common/scenes first SBFs.

### 5.3 What SBF is *not*

SBF is not a standard format (not DDS, not OGG, not Lua bytecode). The
payload after the header/name tables is binary (floats, DXT blocks,
Havok packfiles, index data) and, for multi-segment entries, is only
partly readable (§4).

---

## 6. GEOM (geometry) — PMCD VERIFIED, vertices OPEN

A `.geom` entry decompresses to an SBF whose sub-container is `PMCD`.
Example — `geometry\airring.geom` (20,120 bytes decompressed):

- SBF header: A=219, f2=20, f3=36, f4=92, f5=184, f6=192.
- `PMCD` at offset 84, followed by `04 00 00 00 30 00 00 02 48 00 00 02`
  (u32 4, then `0x02000030` and `0x02000048`; the `0x02xxxxxx` shape is
  consistent across samples, meaning **UNKNOWN**).
- Name strings after PMCD, each NUL-terminated and padded:
  `geometry\airring.geom_data`, `geometry\airring.geom`,
  `geometry\airring.geom_data` (again).
- After the name table the payload is binary: u32 count/offset-like
  values, then float-like data. Short printable runs of 4–5 chars
  (e.g. `Y)"7`, `Y)W5`) recur at a regular stride in the binary region;
  those are float bit-patterns, not text.
- `geometry\airring.geom` also contains a second SBF magic at offset 32
  (the sub-record noted in §5.1).

**OPEN — not determined:** the vertex / index / material layout after
the PMCD name table. `readers/geom_reader.py` reports the PMCD offset
and fields, the name table, the u32 table that follows it, and candidate
float/int statistics for the binary region, but it does **not** claim a
vertex stride, an index count, or material bindings. Resolving this
needs the GEOM loader (Ghidra/REA workstream) or a cross-check against
a mesh whose dimensions are known from the vehicle data. Prior docs
describe a PS3 `.geomdata` pairing (`<8 hex digits>_<scene>.sbf.geomdata`)
and a compact LE envelope [prior: ASSET-FORMATS.md]; no PS3 geometry is
present here to check against.

Geometry entries: 88 (all car / prop / track meshes, e.g. `airring`,
`amphora`, `arbuz`, `buffalo`, `buggy`, `cheetach`, `corsair`, `formula`,
`hotshot`, `m01.geom` …). 53 are fully decompressed, 35 are multi-segment.

---

## 7. Textures — vtbl footer VERIFIED, pixel layout INFERRED

A `.tex` entry decompresses to an SBF whose payload ends with a `vtbl`
footer. **VERIFIED** on 508 fully-decompressed textures.

### 7.1 vtbl footer

| Offset (from `vtbl`) | Size | Field | Status |
|---|---|---|---|
| 0 | 4 | `"vtbl"` | **VERIFIED** |
| +4 | 2 | width (u16 LE) | **VERIFIED** |
| +6 | 2 | height (u16 LE) | **VERIFIED** |
| +8 | 4 | `20` | **INFERRED** — equals the byte count of the fixed footer fields that follow (`w+h+x+fmt+y+z` = 20); possibly a footer length. |
| +12 | 4 | format | **VERIFIED** — ASCII `"DXT1"` / `"DXT3"` / `"DXT5"` for compressed textures, or a u32 (e.g. `0x15` = 21) for uncompressed ones (see below). |
| +16 | 4 | `y` | **UNKNOWN** — values observed: 256, 768, 1,280, 1,536, 1,792. `y/256` tracks (full mip count − 2) for most DXT textures but with exceptions (see below); do not rely on it. |
| +20 | 4 | `0` | **VERIFIED** constant |
| +24 | — | name string, NUL-terminated (e.g. `CSwakeboard19a`) | **VERIFIED** |

Sampled footers:

| Entry | Size | w×h | Format | y |
|---|---|---|---|---|
| `CSwakeboard19a.tex` | 131,383 | 256×512 | DXT3 | 256 |
| `CSwakeboard49a.tex` | 65,847 | 128×512 | DXT3 | 256 |
| `C_1_Buffalo_Kit_1_dif.tex` | 44,022 | 256×256 | DXT1 | 1,792 |
| `C_1_Overkill_Springs_1_bump.tex` | 22,208 | 64×64 | u32 21 | 1,792 |
| `C_1_Overkill_Springs_1_dm.tex` | 22,190 | 128×128 | DXT3 | 1,536 |
| `C_1_Overkill_Springs_1_spc.tex` | 527 | 16×16 | DXT1 | 768 |
| `C_1_Stop.tex` | 5,741 | 64×64 | DXT3 | 1,280 |

### 7.2 Pixel data — INFERRED / OPEN

- For `CSwakeboard19a.tex` (256×512 DXT3): the pixel region
  (from f6=204 to the `vtbl` at 131,340) is 131,136 bytes = 8,196 DXT3
  blocks. The top mip alone is 8,192 blocks (131,072 bytes); the
  remaining 4 blocks (64 bytes) are **not** a standard mip chain (the
  next mip would be 128×256 = 2,048 blocks). Either the intermediate
  mips are omitted, the trailing blocks are a second small image, or the
  pixel region starts a few bytes later than f6. **OPEN.**
- For `C_1_Overkill_Springs_1_bump.tex` (64×64, format code 21): the
  decompressed length 22,208 matches an **uncompressed RGBA mip chain**
  (16,384 + 4,096 + 1,024 + 256 + 64 + 16 + 4 = 21,844) plus 364 bytes of
  header/footer — consistent with format 21 being an uncompressed RGBA
  layout. **INFERRED**, not proven (the pixel bytes were not decoded to
  an image).
- Prior docs claim DXT1/3/5 decoding with a full mip-chain validator
  and PC BGRA handling [prior: ASSET-FORMATS.md]. Raw scans find `DXT1`
  458 times and `DXT5` 28 times in `Textures.ga`; **`DXT3` was not found
  by a raw scan of the file** (it appears only in decompressed `vtbl`
  footers). DXT3 textures are real (see the table above); the raw-scan
  absence is because `DXT3` sits in the footer, not in the pixel data.
  No texture was decoded to pixels here — that is **OPEN** for the
  rendering workstream.
- **M01 atlas:** `m01_texture_atlas.tex` exists (Textures.ga index 909),
  is referenced by `m01.sbf` (`Textures/m01_texture_atlas.tex`), and
  there are 12 atlas entries (`m01`–`m12`, all span 395,792, first
  segment 86,321). All 12 are multi-segment, so their `vtbl` footers
  are past the first segment. The prior claim "M01 atlas 512×1024, mip
  count 8" [prior: FINDINGS.md] is therefore **UNVERIFIED here (not
  refuted)** — it needs the segment-continuation decoder (§4). The `y`
  field does not settle it either (see §7.1).

Texture entries: 985 (`.tex` only). 508 fully decompressed, 477
multi-segment. Texture names use prefixes: `C_` (cars), `I_` (UI),
`L_` (levels), `P_` (props), plus font textures
(`TimesNewRoman_r_30`, `arialb14`, `erasb17`, …) referenced by scenes.

---

## 8. Havok packfiles — magic and sections VERIFIED, header OPEN

`Havok-6.1.0-r1` occurs in the raw files: common.ga 73, scenes.ga 117,
Geometry.ga 0, Textures.ga 0. The packfiles are embedded inside SBF
payloads (they appear in decompressed SBF data, e.g. `airring.sbf` in
common.ga, decompressed offset 6,508).

Observed (decompressed `airring.sbf`, offset 6,508):
```
48 61 76 6f 6b 2d 36 2e 31 2e 30 2d 72 31 00   "Havok-6.1.0-r1\0"
ff ff ff ff ff ff ff ff ff ff
5f 5f 63 6c 61 73 73 6e 61 6d 65 73 5f 5f         "__classnames__"
00 00 00 00 00 ff d0 00 00 00 a0 00 00 00 ...  (208, 160, 160, ...)
5f 5f 74 79 70 65 73 5f ...                     "__types__"
... __data__ ... hkClass ... hkpPhysicsData ...
```
**VERIFIED:** the magic string, and the section names
`__classnames__`, `__types__`, `__data__`, plus class names `hkClass`,
`hkpPhysicsData`. **INFERRED** (from prior docs, not re-derived here):
4-byte pointers, little-endian on PC, section directory with
local/global/virtual/export/import/end offsets
[prior: ASSET-FORMATS.md]. **OPEN:** the packfile header layout before
the version string, and a full section-directory parse — the magic is
*not* at a fixed offset inside its SBF, and the bytes before it belong
to the enclosing SBF. Havok 6.1 is the physics format; the physics
workstream owns its full parse.

---

## 9. Scripts — VERIFIED, including the live-vs-backup difference

`scripts.ga`: 164 entries = 82 `.lua` + 82 `.lua.debug`.

- `.lua` entries are Lua **source** (text, CRLF), not bytecode: 81 LZ-A,
  1 RLE (`tblext.lua`). `.debug` entries: 66 raw, 16 LZ-A. All 164
  scripts entries are single-segment and fully decompressed.
- `.debug` entries are raw text containing the **source path** of the
  matching `.lua` file, e.g. `D:\SC2\Work\Prog\Scripts\hud.lua\r\n`
  (**VERIFIED**). There are 82 such paths, one per `.lua` file — they
  are the build machine's source tree, not game content.
- Lua file list (basenames; full paths live in the `.debug` entries and
  in the directory tree, §2.2): `_tbl_car_unlocks`, `_tbl_cars`,
  `_tbl_credits`, `_tbl_damage`, `_tbl_data`, `_tbl_missions`,
  `_tbl_mp_missions`, `_tbl_nitro`, `_tbl_palette`, `_tbl_stuff`,
  `add_utils`, `base_loader`, `controllers_helper`, `editor`, `hud`,
  `levels\break_off_test\cfg`, `levels\default\cfg`,
  `levels\effectsTest\cfg`, `levels\m01\cfg` … `levels\m12\cfg`,
  `levels\menu\Credits`, `GarageMenu`, `Multiplayer`, `Rewards`,
  `SinglePlayer`, `Tutorial`, `levels\menu\ownServer\ranking`,
  `painting`, `profile`, `ranking`, `levels\menu\steam\ranking`,
  `libs\data`, `datagen`, `events`, `lua_input`, `screen_switcher`,
  `tickers`, `utils`, `loader`, `log_ed\dictionary`, `graph`, `strext`,
  `tblext`, `menu`, `message`, `mp_bomb_tag_loader`, `mp_loader`,
  `mp_utils`, `options`, `points`, `psn`, `server_connection`,
  `simple_dialogs`, `script`, `unlock`, `writer`.
- `loader.lua` (62,094 bytes) is the main loader: it imports
  `libs/utils`, `libs/events`, `libs/data`, `_tbl_missions`, `_tbl_cars`,
  `_tbl_data`, `unlock`, `menu`, …

### 9.1 Live scripts.ga is a third variant — VERIFIED

| File | SHA-256 | Identity |
|---|---|---|
| `scripts.ga.pitlane-backup` | `69ed6d9a93a61c9f87d5cc7fae46f0054a75dda4c6255c98b6a7dfe59679e56c` | stock (matches the prior stock hash) |
| prior modded hash | `7748470ca53333153d3b6749cc1038903727223423bccd60c4ea005a9810f935` | prior modded variant (not present here) |
| **live `scripts.ga`** | **`3a4f691bc4a85b7c3d43b15642b7f608a6c11805c6215602754727a45aec7b68`** | **a third variant — matches neither** |

Both files are 229,906 bytes with the same 164 entry names in the same
order. Compared **by entry index** (decompressed SHA-256 per entry),
**exactly one entry differs: `loader.lua` (index 30)** — same length
(62,094 bytes) in both, different content hash
(live `3100cd61…`, backup `e27213f6…`). All other 163 entries are
byte-identical when decompressed. The nature of the `loader.lua` change
(a pitlane/mod loader edit, presumably) was not diffed line-by-line
here — that is a follow-up for the mod team, not a format question.

---

## 10. Sound — OGG VERIFIED, bank/project OPEN

### 10.1 Loose OGG files — VERIFIED

`media/sound/` holds 280 `.ogg` files named `<8 hex digits>.ogg`
(e.g. `00283162.ogg`). Each is a standard Ogg container with a Vorbis
ID packet:

```
OggS \x00 \x02 ... \x01vorbis \x00\x00\x00\x00 <channels:u8> <rate:u32 LE> ...
```
Sampled (10 files): channels 1 or 2, sample rate **44,100 Hz** in every
case. Prior docs reported "1 channel at 44,100 Hz" from a single sample
[prior: ASSET-FORMATS.md] — that rate is confirmed, but the channel
count is **1 or 2 depending on the file**, not universally 1.

### 10.2 `sound.bnk` (18,408 bytes) and `sound.prj` (69,008 bytes) — OPEN

- `sound.bnk` head:
  `30 00 00 00 02 05 00 00 39 a4 50 1a 18 00 00 00 f6 b8 ed 53
  80 11 00 00 73 6c 6e 54 b4 00 00 00 e9 70 5b 77 1c 26 00 00 00
  00 00 00 50 0f 00 00 00 ...`
  Contains the tag `slnT`, and a table of (index, offset) pairs with
  offsets increasing by 4 (`0x1180, 0x1184, 0x1188, …`). It also contains
  many `vtbl` strings — their meaning in an audio bank is **UNKNOWN**
  (possibly a shared container/footer, possibly coincidence in binary
  data). This is **not** a standard FMOD `.bank` (no `FSB5` magic).
  Layout: **OPEN**.
- `sound.prj` head: `d4 84 00 00 02 13 00 00 b2 78 b6 0b f0 0b 00 00
  78 f5 d9 1f 38 00 00 00 14 10 c7 29 58 16 00 00 ...` — no ASCII magic.
  Layout: **OPEN**.
- Prior docs describe PS3 `MSFC` loose sound headers (coding 3,
  channels 1, rate 44,100, 64-byte header) [prior: ASSET-FORMATS.md]; no
  PS3 audio is present here to check against.

---

## 11. Other files

### 11.1 `config.crs` (604 bytes) — CSRC records, partly decoded

`CSRC` records: `CSRC` + u32 name-length + name (NUL-terminated) +
value bytes. **VERIFIED:** the record structure and the setting names.
The value encoding is **INFERRED** (a u32 at a consistent offset after
the name for the numeric settings).

| Setting | Value bytes (u32 where clear) |
|---|---|
| `RHW` | `0x0f` … (first record; layout differs — see below) |
| `VsyncQuality` | 0 |
| `TexturesQuality` | 0 |
| `Aspect` | 0 |
| `AnisotropyQuality` | 0 |
| `AntialiasingQuality` | 0 |
| `PostprocessQuality` | 0 |
| `ParticlesQuality` | 0 |
| `WaterQuality` | 0 |
| `ShadowsQuality` | 0 |
| `ShowShift` | 0 |
| `WindowMode` | 0 |
| `BPP` | **32** |
| `YResolution` | **1,080** (`0x0438`) |
| `XResolution` | **1,920** (`0x0780`) |
| `Resolution` | **18** (`0x12`) |

The first `CSRC` record is a header, not a setting: `CSRC` +
`00 00 02 00` + 20 bytes of flags (`01 00 00 00 00 01 00 00 00 00 01
00 00 00 00 00 00 00`). Its exact field split is **UNKNOWN**. The
per-setting value bytes also carry a type/size prefix (e.g. `01 00 04
00 00 00 ...` before the value) whose layout is **INFERRED**, not proven.

### 11.2 `Language/English/common.tbl` (49,904 bytes) — partly decoded

Sections with 4-char magics: `HSRC` (u32 12), `CSRC` (u32 16),
`LSRC` (u32 10), `DSRC` (u32 `0x9b2c` = 39,724) followed by UTF-16LE
text (`r o l l   r i g ...`). The `CSRC`/`DSRC` record shape matches
`config.crs` (§11.1). Full section table: **OPEN**.

### 11.3 `controller.dat` (24 bytes) — UNKNOWN

`01 02 03 04 05 1e 09 06 1d 0a 07 08 17 18 19 1a 27 28 25 26 2f 30 31 32`.
No magic. Looks like a 24-byte key/button mapping table (values 1–50);
semantics **UNKNOWN**.

### 11.4 `autoexec.gm` / `config.gm`

Plain text config. `autoexec.gm`: `# Startup configuration file
Autoexec.gm`, `Set "VersionCode" "2006.12.21 18:40"`. `config.gm`:
`Set "LuaMemoryHeapSize" 2000000`, `Set "ScratchPad_ArenaSize" 20000`,
`Set "ScratchPad_DefaultAlign" 16`.

---

## 12. Prior-findings verification table

| Prior claim [source] | Result here |
|---|---|
| jkGA v5, PC tag `0x00010004` at offset 8 [ASSET-FORMATS.md] | **VERIFIED** on all 6 archives. |
| Directory counts: scenes 39, Geometry 88, common 150, Textures 985, scripts 164, dswf 88 [FINDINGS.md] | **VERIFIED** exactly (dswf = 44 `.dswf` + 44 `.swf`). |
| PC SBF LE magic `11223344` [ASSET-FORMATS.md] | **VERIFIED** at decompressed offset 0 of every SBF entry. |
| SBF header layout (A/f4/f5/f6, string table) [ASSET-FORMATS.md] | **VERIFIED** in substance (header values match the sampled entries); field *meanings* remain INFERRED. |
| PS3 SBF `12000004` BE, PS3 `.geomdata`, PS3 textures [ASSET-FORMATS.md] | **UNVERIFIED** — no PS3 assets in the PC directory. |
| M01: 127 name records [FINDINGS.md] | **VERIFIED in substance** — 128 resource-name strings in the f6 table (see §5.2); count differs by one. |
| M01 atlas 512×1024, mip 8 [FINDINGS.md] | **UNVERIFIED** — atlas entry exists but is multi-segment; `vtbl` unreachable (§7.2). |
| PC `mediterranean.sbf` decoded 13,538,370 bytes; M01 `.sbf` 7,491,934 vs PS3 8,589,740 [FINDINGS.md] | **UNVERIFIED** — total decoded sizes need the segment-continuation decoder (§4). (The *first-segment* cap is 262,144.) |
| Textures: PC `vtbl` footer dimensions/mip/format; DXT1/3/5 decoding [ASSET-FORMATS.md] | **VERIFIED** for the footer (width/height/format/x=20); mip-count field (`y`) and pixel decoding **OPEN**. |
| Havok-6.1.0-r1 packfiles, 4-byte pointers, PC LE, `__classnames__`/`__types__`/`__data__` [ASSET-FORMATS.md] | **VERIFIED** for magic + section names; pointer/endianness/header layout **INFERRED** from prior docs, not re-derived. |
| Car catalog from `_tbl_cars.lua` [ASSET-FORMATS.md] | **VERIFIED** that the file exists and decompresses cleanly; the catalog itself was not re-extracted here (Lua-API workstream). |
| Ogg + Vorbis ID packet, 1ch 44,100 Hz [ASSET-FORMATS.md] | **VERIFIED** for rate 44,100; channels are 1 **or** 2 (§10.1). |
| PS3 MSFC audio headers [ASSET-FORMATS.md] | **UNVERIFIED** — no PS3 audio here. |
| Stock scripts.ga hash `69ed6d9a…`, prior modded `7748470c…` [FINDINGS.md] | **VERIFIED** — backup matches stock exactly; live is a third variant (§9.1). |
| Exe: 20,729 functions, 79,434 call refs, 313 RTTI types, suspension handler `00498e70`, `LobbyMng` vtable `00966f1c` [FINDINGS.md] | **Not re-checked** — Ghidra workstream's area; the unpacked-exe SHA-256 match (`b526ee04…`) was already confirmed in the prior supply. |
| `jkGA` string / archive-open code in exe [ENGINE-ARCHITECTURE.md] | **VERIFIED** — `jkGA` check + version-5 check at VA `0x7568bf`/`0x756840`; XOR directory decoder at `0x7569f0`; LZ-A at `0x756b30`; RLE at `0x756a50`; 24-byte record binary search at `0x756520`. |

---

## 13. What could NOT be determined (open questions)

1. **Multi-segment entry continuation (§4).** 555 entries store more
   data after the first 65,535 compressed / 262,144 decompressed bytes.
   The continuation codec/segment headers are unknown; the bytes at the
   first segment boundary of `m01.sbf` are a lead. Needs the loader
   functions (Ghidra/REA workstream).
2. **GEOM vertex/index/material layout (§6).** PMCD and names are
   parsed; the binary mesh data is not.
3. **Texture pixel data (§7.2).** No texture was decoded to pixels;
   the trailing DXT blocks and the `vtbl` `y` field are unexplained.
   The M01 atlas dimensions/mips are unverified for the same reason.
4. **Havok packfile header (§8).** Section names verified; the header
   and section directory are not parsed.
5. **`sound.bnk` / `sound.prj` (§10.2).** Tag/table observations only;
   no layout.
6. **Directory tree / full paths (§2.2).** Parent links that compose
   full entry paths (`levels\m01\cfg.lua`) are not decoded; the
   inventory lists basenames. The `.debug` entries give full source
   paths for scripts, which mitigates this for Lua.
7. **`.versions` entry contents (§2.4).** Small LZ-A payloads; not parsed.
8. **jkGA header u32@32, directory fields [3]–[7], `jkR` record fields,
   record fields f3/f5 (§2).** Observed constants; meanings unknown.
9. **Type-B SBF layout (§5.1).** `scripts.sbf` entries inside scenes.ga
   use a different header; not parsed.
10. **`common.tbl` full section table, `config.crs` value encoding,
    `controller.dat` semantics (§11).** Partly decoded; details open.
11. **Second LZ variant, NOT/byte-swap/reverse/repeating-XOR helpers
    (§3.4).** Present in the exe; no payload assigned.

---

## 14. Readers, tests, inventory

- `readers/ga_reader.py` — jkGA parsing, XOR directory, LZ-A / RLE /
  raw codecs, `list` / `info` / `extract` / `verify` /
  `build-fixture`. Dependency-free Python 3, `--help` on every command.
- `readers/sbf_reader.py` — SBF header, resource names, `vtbl` footer,
  DXT mip-chain size helper. `parse` a decompressed file or `from-ga`
  an entry.
- `readers/geom_reader.py` — GEOM/PMCD parsing with honest limits (§6).
- `readers/test_readers.py` — fixture tests + read-only real-archive
  tests + SBF/vtbl/OGG/scripts cross-checks.
- `fixtures/synthetic.ga` + `fixtures/synthetic.expected.json` — a
  minimal synthetic archive built by `ga_reader.py build-fixture`
  (one LZ-A, one RLE, one raw entry; original content only, no game data).
- `asset-inventory.csv` — 1,514 entries with archive, index, name,
  codec, sizes, file offset, span, status, and decompressed hashes
  (full hash only where fully decompressed; first-segment hash otherwise).

**Test results (run 2026-12-04, `python3 readers/test_readers.py`):
83 checks, 83 pass, 0 fail.** Per archive (first-segment
decompression): common 138 full / 12 partial / 0 fail; Geometry 53 / 35
/ 0; Textures 508 / 477 / 0; scenes 14 / 25 / 0; scripts 98 full /
0 partial / 66 raw / 0 fail; dswf 82 / 6 / 0. Totals: 893 full,
555 partial (first segment only), 66 raw, 0 failures. SBF, vtbl
(508 footers), OGG (10/10 samples), and the scripts live-vs-backup
comparison (exactly one differing entry, `loader.lua`) all pass.

Run it yourself:
```
cd ~/workspace/reverse/smashcars-pc/research
python3 readers/test_readers.py
python3 readers/ga_reader.py info "../Smash Cars/common.ga"
python3 readers/ga_reader.py list "../Smash Cars/scripts.ga"
python3 readers/sbf_reader.py from-ga "../Smash Cars/scenes.ga" m01.sbf --names
```

## 15. How entries map to game systems

| System | Archive / entries |
|---|---|
| Levels / scenes | `scenes.ga`: `m01.sbf`–`m12.sbf` + `menu` + `scripts.sbf` per level; each scene SBF references its textures, geometry and Havok data. |
| Track/level geometry | `Geometry.ga`: `m01.geom`–`m12.geom` (and shared props). |
| Cars | `Geometry.ga` (`buffalo`, `buggy`, `cheetach`, `corsair`, `formula`, `hotshot`, … `.geom`) + `Textures.ga` (`C_*_dif/bump/spc` textures) + `scripts.ga` `_tbl_cars.lua`. |
| Textures / fonts / UI art | `Textures.ga` (985 `.tex`); `common.ga` `localtextures.sbf` / `lscreen.sbf`. |
| UI (Flash) | `dswf.ga`: 44 `.dswf` + 44 `.swf` (`I_controls`, `I_create_game`, `I_garage`, …). |
| Scripts / game logic | `scripts.ga`: 82 `.lua` (+ `.debug` source paths); `loader.lua` is the entry point. |
| Characters / pedestrians | `common.ga`: `dog.sbf`, `man_b_01.sbf`, `man_f_01/02.sbf`, `woman_*.sbf`, `mediterranean.sbf` (the shared world?). |
| Physics | Havok 6.1 packfiles embedded in SBF payloads (common + scenes). |
| Audio | `media/sound/*.ogg` (280 files) + `sound.bnk` / `sound.prj`. |
| Config / localisation | `config.crs`, `config.gm`, `autoexec.gm`, `Language/English/common.tbl`, `controller.dat`. |

---

*No game data is contained in the readers or fixtures. Real files were
only read, never modified; the game was never executed.*
