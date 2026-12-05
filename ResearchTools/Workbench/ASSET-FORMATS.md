# Asset compatibility and TrackStudio integration

The native C++20 library is available as `SmashCars::Assets`. It uses standard library byte buffers, spans and filesystem paths. It does not link SQLite, require game DLLs, open a browser, write archives or redistribute game content.

## Validated format boundaries

| Input | Supported reading | Remaining work |
| --- | --- | --- |
| PC and PS3 jkGA v5 | Directory trees, complete logical paths, declared per-entry lengths, raw packets, RLE and LZ back-references. Reads by case-insensitive full path and enforces caller output limits. | Additional archive revisions require samples. Payload formats are selected separately from archive headers. |
| PC SBF | Little-endian `11223344` envelope, aligned payload span and bounded string table for scene resources. | Interpreting each named handle and resolving every common, geometry and material dependency from serialized records. |
| PS3 SBF | Compact big-endian `12000004` envelope, explicit name length and bounded aligned body. For `scripts.sbf`, the first verified `cfg` record has tag `cfg\0`, a zero word, a big-endian length and Lua text. | Later embedded script/object records, serialized scene graph and compact materials. |
| PS3 geometry | Compact little-endian envelope with big-endian-looking body bytes in inspected samples. The reader verifies the named body and exposes a raw byte span. Scene pairing recognizes `<8 hex digits>_<scene>.sbf.geomdata`. | Full vertices, indices, material bindings and coordinate conversion. Endianness of individual body fields requires evidence. |
| PC and PS3 textures | PC texture footer dimensions, mip count and raw format code. PS3 big-endian `vtbl` dimensions, raw mip/format fields and checked pairing with `.tex_data`. Both raw body spans are available. | Console texture format mapping, swizzle, pitch, mip layout, and conversion to an editor image. |
| Havok packfiles | `Havok-6.1.0-r1` header, pointer width, byte order and `__classnames__`, `__types__` and `__data__` ranges. Each directory reports section offsets and bounded local, global, virtual, export, import and end offsets. | Object decoding in the PS3 layouts and collision generation. Keep PC's existing TrackStudio triangle subset as a separate reader. |
| PC car catalog | Literal tuples from `_tbl_cars.lua` linking vehicle IDs, mesh names and optional multiplayer, Virus Run and mesh-only IDs. | Native physics default property files and console vehicle-table records. A named variant is not evidence of a loadable Virus Run map. |
| Audio | Ogg page sizes, stream serial and first-packet codec identification. PS3 `MSFC` loose sound headers, raw big-endian format fields and bounded data span. | Proprietary `.bnk`/`.prj` records, MSFC codec semantics and cross-platform audio correlation. |

### Installed asset observations

- PC M01 scene parsing returns 127 name records. PC M01 atlas metadata shows `512 × 1024` with mip count `8`. PC `Geometry.ga` contains 88 `.geom` records, including named car variants.
- PS3 scene and geometry envelopes can use different byte orders inside the same archive family. M01 PS3 `.geomdata` has a `1,844,284`-byte envelope payload. The PS3 wall texture pair inspected in `Textures.ga` has `128 × 128` metadata, mip field `6`, raw format code `134` and an `11,192`-byte data body.
- PS3 `scenes.ga` includes 12 scene IDs named `mp01`–`mp12`. Eleven have a matching hashed geometry name in the supplied archive. `mp07` has a scene and script bundle but no geometry match by the current naming rule. This does not establish that its geometry is absent. No `vr*` scene paths were found in the supplied PS3 scene archive.
- PS3 `scripts.sdat` begins with a regular jkGA header and contains 26 `.sbf` members. The reader treats it as a local game data archive, with no platform decryption or authentication. M01 and MP01 both resolve a literal `mediterranean` dependency from the first config record.
- PS3 media lists 317 loose `.snd` files. Three inspected `MSFC` headers have coding field `3`, channel field `1` and rate field `44100`. Their declared data sizes match the file size less the 64-byte header. The PS3 bank also contains an `MSFC` signature within its data, with the surrounding bank layout still unresolved.

## Use from TrackStudio

Add this project as a CMake subdirectory with `EXCLUDE_FROM_ALL` and link the native editor target to `SmashCars::Assets`.

~~~cmake
add_subdirectory("C:/Users/lilie/Documents/ChatGPT/RC/SmashCars-Research" smashcars-research EXCLUDE_FROM_ALL)
target_link_libraries(TrackStudio PRIVATE SmashCars::Assets)
~~~

The public headers are `archive.hpp`, `assets.hpp` and `vehicle_config.hpp`. Construct an `ArchiveReader` from a local archive path, then call `inventory()` or `read()`. Use `read_envelope()` to establish the body range before passing an asset buffer to a typed parser. `read_ps3_scene_config()` returns a borrowed view. Keep the input bytes alive while using it. Other returned metadata owns its strings.

The editor can present resolved and unresolved scene names independently of rendering. `match_scene_bundles()` matches observed names and returns candidates. It does not infer missing geometry or common resources. The C++ library has no executable injection, auth, network transport or game session management.
