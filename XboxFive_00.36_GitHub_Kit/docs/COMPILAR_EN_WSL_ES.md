# Compilar XboxFive 00.36 en WSL

Este documento describe el entorno que produjo el PKG 00.36 del usuario. No instala automáticamente todas las dependencias en un equipo nuevo.

## Entorno usado

- Windows PowerShell 5.1 + WSL Ubuntu.
- OpenOrbis en `/opt/openorbis`.
- PS4 kit en `~/ps4-kit-xboxfive`.
- Repositorio/port PS4 en `~/xemups4-xboxfive`.
- Árbol de compilación y fuente Xemu en `~/xemups4-build-xboxfive`.
- Fuente Xemu: `~/xemups4-build-xboxfive/src/xemu`.

## Compilación reproducida

```bash
export OPENORBIS=/opt/openorbis
export PS4_KIT="$HOME/ps4-kit-xboxfive"
export XEMUPS4="$HOME/xemups4-xboxfive"
export PSB="$HOME/xemups4-build-xboxfive"
source "$XEMUPS4/scripts/env.sh"

# Reexportar las rutas después del env.sh
export OPENORBIS=/opt/openorbis
export PS4_KIT="$HOME/ps4-kit-xboxfive"
export XEMUPS4="$HOME/xemups4-xboxfive"
export PSB="$HOME/xemups4-build-xboxfive"
export PS4_SYSROOT="$PSB/sysroot"

bash "$XEMUPS4/scripts/build-xemu.sh" -j1
```

Salida EBOOT observada:

```text
~/xemups4-build-xboxfive/build/xemu/eboot/eboot.bin
```

## Empaquetar 00.36

El empaquetado exitoso utilizó el script de integración `scripts/package-xboxfive-0036.sh`, generado desde el script base 00.35. Las variables necesarias fueron:

```bash
export XBFIVE_INTEGRATION_ROOT="/mnt/c/XboxFive/research/XboxFive_Emulator/research/xboxfive_xemu_original"
export XBFIVE_WINDOWS_PKG_OUT="/mnt/c/XboxFive/research/XboxFive_Emulator/build/ps4/package_xboxfive_original_xbox"
```

El script usa los recursos de integración, copia EBOOT, fuentes Roboto, `icon0.png`, `pic1.png` y `data/xboxfive-dashboard.png`, construye el GP4 y ejecuta la validación del PKG. `icon0.png` y otros recursos del empaquetador pertenecen al bundle local de integración y no están todos incluidos en este overlay.

## Guardar los cambios para el repositorio PS4

La documentación del port indica que `scripts/save-patch.sh "mensaje"` toma los cambios del árbol `~/xemups4-build-xboxfive/src/xemu`, crea/actualiza el parche mantenido `patches/xemu-ps4.patch` y registra el cambio. Antes de ejecutarlo, revisa `git status --short` y `git diff --check`. Después revisa el parche generado y el estado del repositorio.

No publiques `build/`, `sysroot/`, EBOOTs temporales, logs, BIOS, HDD personales ni juegos.
