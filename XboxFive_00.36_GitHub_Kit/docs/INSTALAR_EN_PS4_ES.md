# Instalar XboxFive en PS4 (GoldHEN)

## Requisitos

- PS4 compatible con homebrew y GoldHEN.
- FTP activo en la PS4 (por ejemplo, el servidor FTP de GoldHEN).
- PKG de XboxFive firmado para entorno debug/homebrew: descargarlo desde el asset de la versión publicada.
- MCPX Boot ROM y Flash BIOS obtenidos legalmente de una Xbox física propia.
- Imagen HDD compatible con Xemu.
- Juegos propios volcados como XISO/`.iso`.

## Instalación

1. Copia el PKG a `/data/pkg/` mediante FTP o utiliza un USB compatible.
2. En la PS4 abre GoldHEN Package Installer e instala el PKG.
3. Abre XboxFive una vez para que cree `/data/xemu/` y sus subcarpetas.
4. Copia por FTP los archivos del usuario a las rutas de `DATOS_Y_BIOS_ES.md`.
5. Cierra XboxFive completamente y vuelve a abrirlo para que Xemu haga el escaneo de inicio.
6. En el dashboard, entra en Settings para seleccionar MCPX, Flash BIOS y HDD si no se han detectado automáticamente.

## Actualización

Instala el PKG nuevo sobre la versión anterior con el mismo identificador de aplicación cuando corresponda. En 00.36 se usó `BREW00112`, distinto de 00.35 (`BREW00111`), por lo que aparece como aplicación independiente. Los datos bajo `/data/xemu/` están fuera del PKG y no deben borrarse al actualizar.

## Primer arranque

Si aparecen avisos de BIOS ausente, comprueba los archivos y vuelve a abrir la aplicación. La selección manual guarda la ruta en la configuración de Xemu. Un mensaje `Saved` confirma que la ruta se guardó, no que el firmware sea compatible ni que un juego vaya a arrancar.
