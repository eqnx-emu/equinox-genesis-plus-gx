# equinox-genesis-plus-gx

A standalone Nintendo Switch homebrew (`.nro`) that runs the
[Genesis Plus GX](https://github.com/libretro/Genesis-Plus-GX) libretro core. It is
launched by the Equinox app (a Moonlight fork) to play Mega Drive / Genesis, Master
System and Game Gear games. One runner serves the three consoles: the core picks the
hardware from the ROM's extension (`.sms` Master System, `.gg` Game Gear, `.md`,
`.gen`, `.smd` and `.bin` Mega Drive), and the pause menu takes that console's name
and room. Sega CD and 32X are not supported.

## License

- Genesis Plus GX (`extern/genesis-plus-gx/LICENSE.txt`, Charles MacDonald and
  Eke-Eke) is non-commercial. Redistribution of the code or derivative works is
  allowed provided that redistributions "may not be sold, nor may they be used in a
  commercial product or activity", that they reproduce its copyright notice and
  conditions, and that modified redistributions "include the complete source code".
  The core is a git submodule pinned to an unmodified upstream commit and this
  repository is public, so the full source of every `.nro` is available. The `.nro`
  links the core statically, so the same terms apply to it. That is why the runner
  is distributed separately from Equinox and is not bundled with it. Parts of the
  core carry their own licenses, listed in the same file: LGPL-2.1 (Nuked-OPN2,
  Blargg's NTSC filter and Blip_Buffer; the public source also covers relinking),
  BSD-style (Tremor, libchdr), CC0 (minimp3), public domain (LZMA SDK) and zlib.
- The frontend (the code in `src/`, `tests/`, `docker/`, `tools/`): this repository
  is MIT (see `LICENSE`). The MIT terms cover only this code; the built `.nro`
  as a whole is still bound by the Genesis Plus GX terms above.
- `extern/miniz` is MIT (see `extern/miniz/LICENSE`).
- `romfs/shaders/` holds shaders copied unchanged from libretro/glsl-shaders, each
  under its own author's license (GPL-2.0-or-later, MIT, Unlicense; two files carry
  no license header). `romfs/shaders/LICENSES.md` lists them file by file, and the
  GPL text is in `romfs/shaders/GPL-2.0.txt`. They are packed into the `.nro`'s
  romfs and read at run time.
- `romfs/fonts/` holds Big Shoulders and Hanken Grotesk, the fonts of Equinox, under the
  SIL Open Font License (the two `*_OFL.txt` files beside them).

## Build

Clone with submodules: `git clone --recurse-submodules ...`
(or `git submodule update --init`).

Switch `.nro` (needs Docker, uses the `devkitpro/devkita64` image):

    docker compose run --rm switch

Output: `build/docker/equinox-genesis-plus-gx.nro`. The first run also installs
`switch-sdl2` and `switch-sdl2_ttf` from devkitPro portlibs.

Host unit tests:

    cmake -B build/host -DEQX_HOST_TESTS=ON
    cmake --build build/host
    ctest --test-dir build/host --output-on-failure

## Protocol

Equinox starts the runner by chain-loading its copy of the `.nro` with this argument
line (protocol version 1):

    --protocol 1 --rom <path> --title <title> --saves <dir> --states <dir>
    --return <equinox.nro> --resume <token> [--cover <png>] [--video <json>]

| Argument     | Required | Meaning |
|--------------|----------|---------|
| `--protocol` | yes      | Must be `1`; any other version is rejected. |
| `--rom`      | yes      | Path of the ROM to run (`.md`, `.gen`, `.smd`, `.bin`, `.sms`, `.gg`, or a `.zip`/`.7z` holding one). |
| `--title`    | no       | Display name of the game. |
| `--saves`    | no       | Directory for battery saves (`<stem>.srm`, the cartridge's 64 KiB SRAM). Optional BIOS files (`bios_U.sms`, `bios.gg`, `bios_MD.bin`) are read from here too; no game needs them. |
| `--states`   | no       | Directory for save states: four slots (`<stem>.state`, `<stem>.state2` to `<stem>.state4`) and the state kept on exit (`<stem>.state.auto`). Saving a slot also writes a small picture of the game beside it (`<stem>.state.png`), shown in the pause menu. |
| `--return`   | yes      | Path of the Equinox `.nro` to reopen on exit. |
| `--resume`   | no       | Opaque token. The runner never interprets it; Equinox decides what it holds (screen, filter, game) and gets it back unchanged. |
| `--cover`    | no       | PNG of the game cover, used by the `cover` border. Without it, `cover` falls back to `equinox`. |
| `--video`    | no       | Global video defaults file (`sdmc:/equinox/emulators/<console>/video.json`, written by Equinox). Without it the runner uses the built-in defaults. |

Without a valid line (opened from hbmenu) the runner shows "Abra este emulador pelo
Equinox" for 4 seconds and exits without scheduling a return.

On exit the runner calls `envSetNextLoad` with `"<return>" --resume "<token>"`, so
Equinox reopens with `--resume <token>`. libnx splits that string on spaces with
double-quote grouping and no escapes, so double quotes and control characters are
stripped from the values.

## Where you left off

"Sair para o Equinox" in the pause menu saves the game as it is to `<stem>.state.auto`, and
the next start goes on from there. That state is tied to the battery save on the SD card when it
was made: if the battery save changed since (another session, a copy from a PC), or the state does
not load, the game starts as usual and nothing is lost. When the state cannot be written (a full SD
card), the old one stays and the item asks to be chosen again: "Sair sem salvar". Leaving
through HOME keeps no state.

The pause menu also has four slots for saving and loading by hand (left and right change the
slot) and "Recomeçar", which resets the console after a second press. The automatic state
never takes a slot.

## Speed

"Velocidade" in the pause menu plays the game at 1x, 2x or 3x (left and right). Holding ZR plays at 3x while it is held. While
faster, the sound is off and a small ">> 2x" shows in the corner. When the console cannot run that
many frames in one refresh, it runs as many as fit, so the picture never stalls.

## Debug mode

While `sdmc:/equinox/debug/enabled` exists (Equinox makes it when its debug mode is on), a game
writes `sdmc:/equinox/debug/runner-<YYYYMMDD-HHMMSS>-genesis-plus-gx.jsonl`, in the format of Equinox's debug
mode: an `info` line (core, runner version, game title), an `r` line each second (game frames per
second, average and worst time between refreshes, speed, audio buffers that ran empty and pushes
that did not fit, CPU use of the thread that runs the core, battery) and `e` lines for events
(`runner_start`, `runner_end`, `menu_open`, `menu_close`, `save_state`, `load_state`, `resume`,
`reset`, `speed`). A worker thread writes the file. Without the marker the runner opens nothing.

## Video options

The pause menu has a "Vídeo" item. The global defaults come from the `--video` file;
each game keeps its own overrides in `<saves>/<ROM stem>.video.json`, named after the
ROM file name without its extension (`Sonic the Hedgehog.md` gives
`Sonic the Hedgehog.video.json`), written by the runner with the options changed in that
game. An option changed back to the global default is dropped from the file; an option
not touched in the game keeps its value even if the global default later matches it.
The `tv` border only shows around `original`. Both files are JSON objects; unknown keys are ignored, and a missing
key or unknown value follows the default (the value marked default, the first of each
row).

| Key      | Values |
|----------|--------|
| `size`   | `original` (default), `4:3`, `full` (`8:7`, the SNES shape, is not offered and reads as the default) |
| `smooth` | `pixel` (default), `sharp`, `soft` |
| `filter` | `none` (default), `scanlines`, `ntsc`, `zfast-crt`, `crt-easymode`, `crt-lottes`, `crt-hyllian`, `crt-geom` |
| `intensity` | `medium` (default), `light`, `strong` |
| `border` | `equinox` (default), `cover`, `tv`, `black` |

Every filter except `none` is a RetroArch GLSL preset from `romfs/shaders/`, drawn
over the game picture with OpenGL ES. `intensity` picks how strong it is: `medium` is
the preset's own look, `light` and `strong` change its parameters. Only `crt-geom` on
`strong` curves the picture. With a filter on, the preset decides the sampling, so
`smooth` is not used (it is kept, and applies again with `none`). A filter that the
console's GL cannot build is logged and the game shows without it.

    {"size": "4:3", "filter": "scanlines"}

## Release and manifest

Every push to `main` runs the host tests, builds the `.nro` in the
`devkitpro/devkita64` container and, when `VERSION_MAJOR/MINOR/ALTER` in
`CMakeLists.txt` names a version with no release yet, publishes release
`v<version>` with two assets: `equinox-genesis-plus-gx.nro` and `manifest.json`.
Bump the version to ship an update. Pull requests run the same tests and build, and
upload the `.nro` and manifest as a workflow artifact; they never publish.

`manifest.json` is generated by `tools/manifest.sh <nro> <version>` (protocol
read from `kProtocolVersion` in `src/args.hpp`):

    {"id": "genesis-plus-gx", "console": "md", "consoles": ["md", "sms", "gg"],
     "version": "1.0.0", "protocol": 1, "asset": "equinox-genesis-plus-gx.nro",
     "size": 4000000, "sha256": "<hex>"}

| Key        | Meaning |
|------------|---------|
| `id`       | Runner id, always `genesis-plus-gx`. |
| `console`  | Main console this runner plays, `md` (older Equinox builds only read this key). |
| `consoles` | Every console this runner plays: `md`, `sms`, `gg`. Equinox installs it for any of them. |
| `version`  | Runner version, same as the release tag without the `v`. |
| `protocol` | Launch protocol version the runner speaks (see Protocol). |
| `asset`    | Name of the release asset to download. |
| `size`     | Size of the asset in bytes. |
| `sha256`   | Lowercase hex SHA-256 of the asset. |

## Testing on a Switch with nxlink

    nxlink -s -p equinox-genesis-plus-gx.nro build/docker/equinox-genesis-plus-gx.nro -- \
        --protocol 1 --rom "sdmc:/equinox/roms/md/Game Name.zip" --title "Game Name" \
        --saves sdmc:/equinox/saves/md --states sdmc:/equinox/states/md \
        --return sdmc:/switch/Equinox.nro --resume t --show-fps

Under nxlink the runner sends stdout/stderr to the `-s` server. hbmenu's netloader
drops quotes, so the runner joins a value's words back up to the next `--` flag.
Known issue: if the `-s` server is still listening when you choose Exit, the next
program crashes back to HOME. Stop nxlink first, or test exits without `-s`.
Users never hit this: outside nxlink the runner opens no socket.
