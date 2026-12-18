# Third-party notices

MULTRA is licensed under the GNU General Public License, version 3 or later ([LICENSE](LICENSE)).
It uses the components below, each under its own licence. Every install (`cmake --install`) carries
this file, [LICENSE](LICENSE) and the licence texts in [`licenses/`](licenses/); the package workflow
(`.github/workflows/package.yml`) adds each shipped component's own copyright file. The program
shows the licence and this file under Help → About MULTRA.

| Component | Licence | How it is used | Shipped in |
|---|---|---|---|
| [Qt 6](https://www.qt.io/) (Core, Gui, Widgets, Network, Svg) | LGPL-3.0 ([text](licenses/LGPL-3.0.txt)) | Linked dynamically | Windows package (DLLs and plugins placed by `windeployqt`); Linux uses the system's Qt |
| Third-party code inside Qt 6.5.3 (for example FreeType, HarfBuzz, PCRE2, libpng, libjpeg-turbo, zlib, Unicode data) | Each component's own licence: [list, copyrights and texts](licenses/qt-6.5.3/README.md) | Compiled into the Qt libraries and plugins | Windows package |
| [Eclipse SUMO](https://eclipse.dev/sumo/) LC2013 lane-change model (v1_29_0, `MSLCM_LC2013.cpp`) | EPL-2.0 OR GPL-2.0-or-later; used under GPL-2.0-or-later, as part of this GPL-3.0-or-later program | The speed-gain and keep-to-kerb desires in `src/core/speed_gain.*` follow its code; copyright (C) 2001-2026 German Aerospace Center (DLR) and others | Compiled into the executables |
| [PROJ](https://proj.org/) and its database `proj.db` | MIT; `proj.db` holds the [EPSG Dataset](https://epsg.org/terms-of-use.html), under the IOGP terms of use | Linked; `proj.db` copied to `bin/data/proj/` | Both packages (Windows also ships `proj.dll`) |
| Libraries vcpkg builds for PROJ (for example SQLite, libtiff, curl, zlib) | Each port's own licence | Linked dynamically | Windows package; their `copyright` files go to `licenses/vcpkg/` |
| [nlohmann/json](https://github.com/nlohmann/json) | MIT | Header-only, compiled into the executables | Both packages |
| [libthai](https://linux.thai.net/projects/libthai) and [libdatrie](https://linux.thai.net/projects/datrie) | LGPL-2.1-or-later ([text](licenses/LGPL-2.1.txt)) | Loaded at run time as `thai.dll` for Thai line breaks (D245), with the dictionary `thbrk.tri` | Windows package |
| [Noto Sans Thai](https://github.com/notofonts/thai) | SIL Open Font License 1.1 ([data/fonts/OFL.txt](data/fonts/OFL.txt)) | Bundled UI font, two static weights cut from the variable font | Both packages (`bin/data/fonts/`) |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) tiles | Map data ODbL; tiles under the OSMF tile usage policy | Fetched at run time when a map background is on; the credit is shown on the map | Not shipped |
| [Natural Earth](https://www.naturalearthdata.com/) country and province label points | [Public domain](https://github.com/nvkelso/natural-earth-vector/blob/ca96624a56bd078437bca8184e78163e5039ad19/LICENSE.md) | Representative places for the map location picker, derived from admin-0 countries and admin-1 label points at the source commit recorded in the catalog | Both packages (`bin/data/map-locations.json`) |
| [Wikidata](https://www.wikidata.org/) Thai place names | [CC0-1.0](https://www.wikidata.org/wiki/Wikidata:Licensing) | Thai country and Thai province labels in the local map location catalog, retrieved 2026-10-23 | Both packages (`bin/data/map-locations.json`) |

The location catalog stores representative coordinates and names, without boundary geometry.
Its 239 country/territory choices and 4,588 regions reflect the Natural Earth source snapshot;
territories combined by that source are not separate country choices. It is a navigation aid,
not a current administrative register or a source of survey coordinates. The catalog records
the source files, commit, omitted records and supported latitude range. Thai labels come from
Wikidata because some Natural Earth `name_local` attributes identify the wrong Thai province.

## Credits the licences ask for

Portions of this software are copyright © The FreeType Project (https://freetype.org). All rights
reserved. This software is based in part on the work of the Independent JPEG Group. Both come
with Qt in the Windows package.

## Source for the LGPL components

The LGPL lets you replace these libraries with your own build. The Windows package links them
dynamically, so replacing the DLL is enough. Their sources:

- Qt 6.5.3, the version the Windows package is built with:
  <https://download.qt.io/archive/qt/6.5/6.5.3/single/>. Qt itself contains third-party code
  under other licences, listed at <https://doc.qt.io/qt-6/licenses-used-in-qt.html>.
- libthai and libdatrie, as packaged by MSYS2 (`mingw-w64-ucrt-x86_64-libthai`):
  <https://github.com/msys2/MINGW-packages> and upstream at <https://github.com/tlwg>.

## Earlier versions

Commits up to `2053141` (2026-10-20) were published under the MIT License. Those copies stay
available under MIT; later versions are GPL-3.0-or-later.
