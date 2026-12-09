# Scope and provenance of this source kit

This kit was reconstructed from the user's uploaded source snapshot and the exact incremental patch archives used for the successful XboxFive 00.36 build:

1. `XboxFive_SOURCE_ACTUAL.zip` — original exported frontend source files.
2. `XboxFive_Dashboard_Cards_PATCH_v2.zip` — five-card dashboard pages (Games/Library/Store/Settings/About) and frontend declarations.
3. `XboxFive_Dashboard_Only_0034_PATCH.zip` — single five-card dashboard launcher implementation and 1920x1080 dashboard artwork.
4. `XboxFive_BIOS_Scanner_Fix_0036.zip` — BIOS scanner/read-size and startup detection diagnostics applied to `ps4-hud.cc` and `xemu-ps4.c`.

The reconstructed source overlay contains the files listed under `source-overlay/`. It does not contain the full upstream Xemu source tree, all QEMU/Mesa/SDL dependencies, the complete `xemups4-xboxfive` repository, package scripts not included in the uploaded source bundle, or the generated PKG binary.

The user's WSL build log reported `XBOXFIVE_0036_BIOS_SCANNER_BUILD_AND_PACKAGE=SUCCESS`, EBOOT SHA-256 `6493566c6633be27b59b6e6ce58deb80d00f9328c3c57646d47b9cc8e7c733cf`, and PKG SHA-256 `2a66ca0c11a9476ee56673c99bc227ee3747129c727be0879cbc28d817de269f`.

For a complete source publication, use the maintained PS4-port repository and its `scripts/save-patch.sh` workflow to preserve the full Xemu patch against the correct upstream revision. Do not treat this overlay zip alone as a standalone complete build tree.
