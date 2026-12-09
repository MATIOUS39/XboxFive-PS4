# XboxFive-PS4 🎮

**An original Xbox emulator integration and custom gaming dashboard for PlayStation 4.**

Developed by **MATIOUS39**.

XboxFive is a community homebrew project based on the xemu original Xbox emulator, featuring a custom dashboard, DualShock 4 navigation, game library and BIOS/HDD configuration.

---

## 🟢 Features

- Custom XboxFive dashboard.
- Five interactive sections: Games, Library, Store, Settings and About.
- DualShock 4 controller navigation.
- Original Xbox game library.
- XISO `.iso` game support.
- MCPX Boot ROM configuration.
- Flash BIOS configuration.
- Xbox HDD image selection (QCOW2).
- Persistent emulator settings.
- AOT translated-code support.
- PS4 HUD and performance monitoring.

## 📦 Latest Version

**XboxFive 00.36 – PS4 Homebrew**

- Title ID: `BREW00112`
- Package: `IV0000-BREW00112_00-XBFIVEEMU0000011.pkg`
- Package size: approximately 47 MB.

[Download releases](https://github.com/MATIOUS39/XboxFive-PS4/releases)

## ⚙️ Requirements

- Jailbroken PlayStation 4.
- GoldHEN.
- FTP connection to the PS4.
- MCPX Boot ROM extracted from your own Xbox (512 bytes).
- Compatible Flash BIOS (256 KB or 1 MB).
- Xbox HDD image in QCOW2 format.
- Xbox games in XISO `.iso` format.

**BIOS, ROM, HDD and commercial games are not included.**

## 🎮 DualShock 4 Controls

| Controller | Action |
|---|---|
| D-pad / Left stick | Navigate |
| Cross (X) | Select |
| Circle (O) | Back |
| Triangle | Refresh game library |
| L1 / R1 | Change section |
| OPTIONS | Settings |
| L3 + R3 | Open or close quick menu |

## 📁 PS4 File Structure

XboxFive stores its data in `/data/xemu/`.

```text
/data/xemu/
├── bios/
│   ├── MCPX ROM
│   └── Flash BIOS
├── hdd/
│   └── xbox_hdd.qcow2
├── games/
│   └── game.iso
├── covers/
├── aot/
├── profiles/
└── ps4.ini
```

## 🚀 Installation

1. Download the XboxFive PKG from Releases.
2. Transfer the package to your jailbroken PS4.
3. Install it using GoldHEN Package Installer.
4. Start XboxFive.
5. Configure MCPX Boot ROM and Flash BIOS.
6. Select your Xbox HDD image.
7. Copy your legally obtained XISO game images into `/data/xemu/games/`.
8. Refresh the game library and launch a game.

## 🛠️ Development

The project uses:

- C and C++.
- xemu and QEMU.
- SDL3.
- Dear ImGui.
- Mesa RADV.
- OpenOrbis and ps4-kit.
- WSL 2 and Ubuntu for development.

The repository currently contains the XboxFive integration overlay and documentation, not the complete upstream xemu/QEMU source tree.

See the documentation for build instructions and source information.

## ⚠️ Known Limitations

- Original Xbox emulation is experimental on PS4.
- Game compatibility is limited.
- Performance varies by game.
- Some titles run slowly.
- A compatible MCPX ROM and Flash BIOS are required.

## 📚 Documentation

- Spanish documentation: [README_ES.md](README_ES.md)
- [Change Log](CHANGELOG.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)
- [Assets and trademarks](ASSET_AND_TRADEMARKS.md)

## 🙏 Credits

- xemu project and QEMU contributors.
- Mesa RADV.
- SDL and Dear ImGui.
- ps4-kit.
- OpenOrbis and PacBrew.
- GoldHEN.
- All upstream developers and contributors.

## ⚖️ Disclaimer

XboxFive is an independent homebrew project. It is not affiliated with or endorsed by Microsoft, Sony Interactive Entertainment or the xemu project.

Xbox and PlayStation are trademarks of their respective owners.

Users must provide their own legally obtained BIOS, ROM and game files.

---

**XboxFive-PS4**

Developed by MATIOUS39.

GitHub: https://github.com/MATIOUS39/XboxFive-PS4
