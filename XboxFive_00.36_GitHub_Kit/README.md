# XboxFive for PS4 — Source and Release Kit (00.36)

XboxFive is a community dashboard and integration layer built on the xemu-PS4 port. It provides a five-card home screen, DualShock 4 navigation, game-library entry points, local ISO/XISO import, emulator settings, and MCPX/Flash BIOS/HDD file configuration.

> **Version in this kit:** 00.36  
> **PS4 Title ID:** `BREW00112`  
> **PKG Content ID:** `IV0000-BREW00112_00-XBFIVEEMU0000011`

## What is included

- `source-overlay/ui/ps4/`: the XboxFive-modified PS4 frontend files captured for the working 00.36 build.
- `source-overlay/data/xboxfive-dashboard.png`: in-app dashboard artwork.
- `source-overlay/sce_sys/pic1.png`: PS4 launch artwork. It is byte-identical to the dashboard PNG in this build.
- `source-overlay/assets/xboxfive-dashboard.png`: packaging/integration copy of the artwork.
- `docs/`: install, data layout, build, controls, GitHub publishing, and licensing notes.
- `release/v00.36/PACKAGE-METADATA.txt`: the package filename and verified SHA-256 from the successful build log.
- `tools/COPY_PKG_00.36_TO_RELEASE.ps1`: copies the already-built PKG from the user's Windows output folder after checking its SHA-256.

## Important scope note

This is the **XboxFive 00.36 source overlay and documentation kit**, not a complete vendored copy of Xemu, QEMU, Mesa/RADV, SDL, ps4-kit, OpenOrbis, or GoldHEN. The full upstream/PS4-port source remains a separate repository. The local WSL source tree used for the successful build is `~/xemups4-build-xboxfive/src/xemu`; the PS4-port/tooling repository is `~/xemups4-xboxfive`.

To publish a reproducible full source repository, update the port's maintained Xemu patch using its `scripts/save-patch.sh` workflow, then commit the docs and integration assets to the GitHub repository. See [docs/PUBLICAR_EN_GITHUB_ES.md](docs/PUBLICAR_EN_GITHUB_ES.md).

## Features captured in 00.36

- XboxFive home screen with five cards: Games, Library, Store, Settings, About.
- DualShock 4 navigation using D-pad/left stick, Cross, Circle, L1/R1, Options, and Triangle.
- Games/library scanning for `.iso` and `.xiso` files under `/data/xemu/games/`.
- Local Store/import page scans `/data/xemu/import/` and copies selected ISO/XISO files into `/data/xemu/games/` without overwriting an existing file.
- Settings page including BIOS/HDD configuration and the frontend's emulator settings.
- BIOS file scanner logs candidate path, measured byte length, and compatibility result to the Xemu log.
- BIOS selection checks exact size by opening and reading the file: MCPX 512 bytes; Flash BIOS 256 KiB or 1 MiB.
- HDD selection checks for a readable regular file with a non-zero size and saves its path.
- PS4 launch artwork `pic1.png` matches the in-app 1920x1080 dashboard artwork in this release.

## Required user-provided files

XboxFive does **not** include BIOS, MCPX ROM, retail system files, games, or personal HDD images. Obtain firmware dumps from your own physical Xbox and use games you own. Do not commit any of these files to GitHub.

Typical console paths:

```text
/data/xemu/bios/       MCPX boot ROM and Flash BIOS
/data/xemu/hdd/        Xbox hard-disk image
/data/xemu/games/      game images (.iso / .xiso)
/data/xemu/import/     files shown by the Store import page
/data/xemu/covers/     user covers and cached title art
/data/xemu/aot/        per-title translated code
/data/xemu/ps4.ini     PS4 frontend settings
/data/xemu/xemu.toml   Xemu settings
```

BIOS sizes accepted by the scanner:

- MCPX Boot ROM: exactly 512 bytes.
- Flash BIOS: exactly 256 KiB or 1 MiB.
- HDD image: any non-empty regular file at selection time; Xemu must still be able to open its actual disk format.

## Build environment used for 00.36

The successful build was run in WSL Ubuntu with the existing XboxFive toolchain and source tree. The observed command was:

```bash
export OPENORBIS=/opt/openorbis
export PS4_KIT="$HOME/ps4-kit-xboxfive"
export XEMUPS4="$HOME/xemups4-xboxfive"
export PSB="$HOME/xemups4-build-xboxfive"
source "$XEMUPS4/scripts/env.sh"
export OPENORBIS=/opt/openorbis
export PS4_KIT="$HOME/ps4-kit-xboxfive"
export XEMUPS4="$HOME/xemups4-xboxfive"
export PSB="$HOME/xemups4-build-xboxfive"
export PS4_SYSROOT="$PSB/sysroot"
bash "$XEMUPS4/scripts/build-xemu.sh" -j1
```

The 00.36 PKG was then produced by the integration packaging script `scripts/package-xboxfive-0036.sh` in the integration bundle, with `XBFIVE_INTEGRATION_ROOT` and `XBFIVE_WINDOWS_PKG_OUT` set to the user's integration and output directories. See [docs/COMPILAR_EN_WSL_ES.md](docs/COMPILAR_EN_WSL_ES.md).

## Release artifact

The 00.36 PKG itself is not embedded in this source ZIP because the binary was generated on the user's Windows/WSL machine and was not uploaded into this chat. Its filename, SHA-256, EBOOT SHA-256, and validation status are recorded in `release/v00.36/PACKAGE-METADATA.txt`.

Run `tools/COPY_PKG_00.36_TO_RELEASE.ps1` on the Windows machine that has the PKG. It verifies the recorded SHA-256 and copies the PKG into a local `release-assets/` folder for upload as a **GitHub Release asset**. Do not commit the 47 MB PKG into normal Git history.

## Compatibility status

The user confirmed that XboxFive 00.36 boots, dashboard navigation works, the HDD selection persists, and the MCPX/Flash BIOS files appear after the 00.36 scanner fix. This does not mean every Xbox title is playable or full speed. The PS4 xemu port has significant performance limits; game compatibility and performance must be reported per title and per test environment.

## Licensing and trademarks

The PS4 frontend source files retain their upstream GPL-2.0-or-later headers. See `LICENSES/GPL-2.0.txt` and `THIRD_PARTY_NOTICES.md`. Third-party components retain their own licenses. The XboxFive dashboard artwork has separate asset provenance and should not be assumed to inherit the source-code license automatically; see `ASSET_AND_TRADEMARKS.md`.

Xbox is a Microsoft trademark; PlayStation and PS4 are Sony Interactive Entertainment trademarks. XboxFive is an independent fan project and is not affiliated with or endorsed by Microsoft, Sony, Xemu, or the authors of the projects it builds upon.
