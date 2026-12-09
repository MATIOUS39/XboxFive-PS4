# Changelog

## 00.36 — BIOS scanner and selection fix

- Replaced BIOS size detection based on `stat()` with direct file reading/seek/length checks in the PS4 frontend scanner and startup BIOS search.
- Added `[XboxFive storage]` diagnostics to the Xemu log: directory access errors, candidate filename, measured byte length, file category, and compatibility result.
- Kept the DualShock driver and dashboard navigation files unchanged relative to the 00.34 dashboard-only integration when the 00.36 BIOS scanner patch was applied.
- Preserved the saved HDD selection feature.
- Package: `IV0000-BREW00112_00-XBFIVEEMU0000011.pkg`.

## 00.35 — launch artwork synchronization

- Synchronized the PS4 shell launch artwork `sce_sys/pic1.png` with the XboxFive in-app dashboard artwork.

## 00.34 — single five-card dashboard

- Removed the duplicate top/secondary navigation and made the five center cards the single home navigation.
- Added dynamic green focus for the currently selected card.
- Connected Games, Library, Store, Settings, and About entries to the existing native frontend pages.
