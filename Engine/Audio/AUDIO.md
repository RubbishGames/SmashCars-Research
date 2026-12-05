# Smash Cars (PC) — Audio

Workstream G. Synthesis from A, B, C, D, E. No execution, no new
decompilation. Confidence tags as in ENGINE-ARCHITECTURE.md.

## 0. Headline

- Audio is **FMOD Ex** (`fmodex.dll`, 2008-09-10, 665 exports), 34
  imports, full 3D positional surface. Init `007508b0` is **VERIFIED**
  (decompiled, batch-2), including a `SigmaTel` driver special case.
- Loose audio is **Ogg Vorbis, 44,100 Hz, 1 or 2 channels** — VERIFIED
  on 10/10 sampled files (B §10.1). 280 `.ogg` files in `media/sound/`.
- All Lua-side audio goes through **named events** (`game_sound.*`),
  not FMOD-level calls (C §3.2). No FMOD-level API is visible from Lua.
- `sound.bnk` (18,408 B) and `sound.prj` (69,008 B) are **OPEN** —
  tag/table observations only, no layout.
- Two prior-claimed "audio init" addresses (`0079d1f0`/`007a01f0`) are
  **not** audio init: they are a type-ID hash for `sound::engine::SoundBank`
  (A §6, correction of the prior doc).
- PS3 MSFC audio is **prior-only** (no PS3 audio here).

## 1. FMOD Ex integration

### 1.1 DLL and imports (VERIFIED, A)

`fmodex.dll`: PE32, timestamp `0x48c8b259` (2008-09-10), image base
`0x10000000`, linker 6.0, 3 sections, 665 exports (FMOD C++ API,
mangled), imports ADVAPI32/MSACM32/MSVCRT/ole32/USER32/WINMM/WSOCK32
(10 imports). SHA-256
`91a2ac9c77ef913f39713274a649933b33ef038c0b9df31d0243eb0422112989`.

The exe imports 34 FMOD functions: `FMOD_System_Create`,
`System::init/release/update/getVersion`, `createSound/createStream`,
`playSound`, `Channel::setVolume/setFrequency/setPaused/stop/isPlaying/
getPosition/setPosition/set3DAttributes/set3DCustomRolloff/setMode/
setLoopCount/setCallback`, `Sound::getLength/getDefaults/setMode/release`,
`System::setOutput/setSpeakerMode/setDSPBufferSize/setSoftwareFormat/
getDriverInfo/getDriverCaps/getNumDrivers/set3DListenerAttributes`.
Full 3D positional audio surface. (A, PE-ANALYSIS.md.)

### 1.2 Init — `007508b0` (VERIFIED, A §1/§6; sole caller of the `FMOD_System_Create` thunk `0x007b7aa0`)

394 bytes:

1. `FMOD_System_Create`.
2. `getVersion` must exceed `0x41802`.
3. `getNumDrivers` — zero drivers → `setOutput` (no-sound).
4. Else `getDriverCaps`, `setSpeakerMode`,
   `setDSPBufferSize(…, 0x400)` if caps&2, `getDriverInfo`.
5. **`"SigmaTel"` special case** → `setSoftwareFormat(…, 48000, 5, …)`.
   (SigmaTel was a common laptop audio codec of the era; the special
   case is presumably a workaround for that hardware. The *reason* is
   INFERRED — the code only shows the branch on the driver name.)
6. `init(0, 100, NULL)`; on result `0x39` retries with
   `setSpeakerMode`.

**Not established:** where `007508b0` is called from (its caller was
not traced in A), the per-frame FMOD update call site
(`System::update` — imported but its caller is not in the read set),
channel allocation policy, or 3D listener updates. The init is the
only FMOD function body read in this job.

### 1.3 Sound engine types (RTTI sizes only, C §2/§6)

`sound::` is the largest namespace in the types table (49 types):
banks, players, events, parameters, RTPC curves. Key entries:

| Type | Size |
|---|---|
| `sound::engine::SoundBank` | 24 B |
| `sound::SoundResource` | 4 B |
| `sound::engine::Array<T>` (template family) | various |
| `sound::IntrusiveDList<T>` / `IntrusiveDListItem<T,Dummy>` | various |
| `SequencePlayerResource<0>` / `<1>` | 96 B each (same template, integer parameter — almost certainly a channel/player index; C §3) |

No member offsets, no vtable layouts (C §7). The `sound::win32::fmod::*`
vs `sound::engine::*` split mirrors the `gfx::` / `gfx::win32::`
pattern: a platform-independent type plus a Win32 specialisation
(C §3).

### 1.4 The `0079d1f0` / `007a01f0` correction (VERIFIED, A §6)

Prior docs listed these only as "references SoundBank". A decompiled
them:

- `0079d1f0` returns a hash of `sound::Dummy`,
  `sound::engine::SoundBank`, `sound::IntrusiveDListItem`,
  `sound::IntrusiveDList` = `iVar4 + (iVar3 + iVar2*3 + iVar1*0x11)*3`
  via `00640ac0` lookups. **Purpose: a serialiser type hash, not
  audio init.**
- `007a01f0` is a type-registry entry init with the same hash
  (lazy-init guard on `DAT_00a6c99c`; stores the hash at `this+8`,
  `param_2` at `this+0xc`).

## 2. Lua audio API — named events only (C §3.2, high confidence)

| Function | Sites | Args as used |
|---|---|---|
| `game_sound.fireMusicEvent(name)` | 65 | `'play_music_menu'`, `'play_music_level'`, `'play_menu_garage_switch_car_chassis'`, … |
| `game_sound.fireSFXEvent(name)` | 48 | `'play_hud_positive'`, `'stop_hud_singleplayer_countdown'`, `'pause_all_game_sounds'`, … |
| `game_sound.fireEngineEvent(name)` | 2 | (engine sound events) |
| `game_sound.isBGMusicPlayed()` | 5 | — → bool |
| `game_sound.setSfxVolume(v)` / `setMusicVolume(v)` / `setEngineVolume(v)` | 2 each | `data['effect_volume'/'music_volume'/'engine_volume']` or 0 |
| `sound.playSound(name)` | 14 | `self.sounds.update/update_short/impossible/action/cancel/ok/next/prev`, `_G.standard_menu_sounds.ok` |

Music start/stop comes from scene cfgs: every race cfg sets
`music = {start = 'play_music_level', stop = 'stop_music_level'}`,
fired via `game_sound` on load/unload (`base_loader.lua:346-347,
1419-1420`) (C §5). Volume options come from save data
(`data['effect_volume'|'music_volume'|'engine_volume']`).

**No FMOD-level API is visible from Lua** — all audio goes through
named events. The event-name → sound mapping lives in
`sound.bnk`/`sound.prj` (OPEN, §3) or in native code not yet read.

## 3. Loose OGG files — VERIFIED (B §10.1)

`media/sound/` holds 280 `.ogg` files named `<8 hex digits>.ogg`
(e.g. `00283162.ogg`). Each is a standard Ogg container with a Vorbis
ID packet:

```
OggS \x00 \x02 ... \x01vorbis \x00\x00\x00\x00 <channels:u8> <rate:u32 LE> ...
```

Sampled (10 files): channels **1 or 2**, sample rate **44,100 Hz** in
every case. Prior docs reported "1 channel at 44,100 Hz" from a single
sample (D H01 VERIFIED for the rate; the channel count is 1 **or** 2
depending on the file, not universally 1 — B §10.1; D I03a VERIFIED
the Vorbis sample check).

How the 8-hex-digit filenames map to event names / `sound.bnk`
entries is **OPEN** — no index linking them was found in this job.

## 4. `sound.bnk` / `sound.prj` — OPEN (B §10.2)

### 4.1 `sound.bnk` (18,408 bytes)

Head:
```
30 00 00 00 02 05 00 00 39 a4 50 1a 18 00 00 00 f6 b8 ed 53
80 11 00 00 73 6c 6e 54 b4 00 00 00 e9 70 5b 77 1c 26 00 00 00
00 00 00 50 0f 00 00 00 ...
```
Contains the tag `slnT`, and a table of (index, offset) pairs with
offsets increasing by 4 (`0x1180, 0x1184, 0x1188, …`). It also contains
many `vtbl` strings — their meaning in an audio bank is **UNKNOWN**
(possibly a shared container/footer, possibly coincidence in binary
data). This is **not** a standard FMOD `.bank` (no `FSB5` magic).
Layout: **OPEN**. (D G13 VERIFIED only that the files are present.)

### 4.2 `sound.prj` (69,008 bytes)

Head: `d4 84 00 00 02 13 00 00 b2 78 b6 0b f0 0b 00 00 78 f5 d9 1f
38 00 00 00 14 10 c7 29 58 16 00 00 ...` — no ASCII magic. Layout:
**OPEN**.

### 4.3 PS3 MSFC — prior-only

Prior docs describe PS3 `MSFC` loose sound headers (coding 3,
channels 1, rate 44,100, 64-byte header) (prior ASSET-FORMATS.md).
No PS3 audio is present here to check against (D G17/G20-era items
NOT-CHECKABLE-HERE; B §10.2). **Do not present MSFC as a PC fact.**

## 5. What is still unresolved (audio)

1. `007508b0`'s caller and the per-frame `System::update` call site.
2. `sound.bnk` / `sound.prj` layout and the event-name → sample mapping.
3. Filename → event mapping for the 280 loose `.ogg` files.
4. Channel allocation, 3D listener updates, engine-sound loop
   (`fireEngineEvent` has only 2 call sites; the native side is unread).
5. Whether streamed sounds (`createStream`) vs loaded sounds
   (`createSound`) map to music vs SFX — INFERRED from FMOD
   convention only, not traced.
6. Voice chat: Lua `LobbyMng` registration includes
   `enableVoiceChat` → `0061db20`, `setVoiceChatVolume` → `0061db60`,
   `setVoiceChatBitrate` → `0061dba0` (A §3); the native voice path
   was not read. See NETWORKING.md.
