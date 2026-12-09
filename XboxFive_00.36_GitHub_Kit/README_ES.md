# XboxFive para PS4 — Kit de código fuente y publicación (00.36)

XboxFive es una interfaz/dashboard comunitaria construida sobre el port de xemu para PS4. Incluye una pantalla HOME con cinco tarjetas, navegación DualShock 4, biblioteca de juegos, importación local ISO/XISO, ajustes y selección de MCPX/Flash BIOS y HDD.

> **Versión de este kit:** 00.36  
> **TITLE_ID:** `BREW00112`  
> **Content ID:** `IV0000-BREW00112_00-XBFIVEEMU0000011`

## Qué contiene

- `source-overlay/ui/ps4/`: archivos del frontend PS4 modificados para la compilación 00.36.
- `source-overlay/data/xboxfive-dashboard.png`: imagen del dashboard dentro de la aplicación.
- `source-overlay/sce_sys/pic1.png`: imagen de lanzamiento de PS4. En esta versión es idéntica a la imagen del dashboard.
- `source-overlay/assets/xboxfive-dashboard.png`: copia usada por el empaquetado/integración.
- `docs/`: instalación, rutas de datos, compilación, controles, publicación en GitHub y licencias.
- `release/v00.36/PACKAGE-METADATA.txt`: nombre y SHA-256 del PKG confirmado en el registro de compilación.
- `tools/COPY_PKG_00.36_TO_RELEASE.ps1`: copia el PKG existente desde Windows después de comprobar su SHA-256.

## Alcance del código incluido

Este ZIP contiene el **overlay de integración XboxFive 00.36 y su documentación**. No contiene una copia completa de Xemu, QEMU, Mesa/RADV, SDL, ps4-kit, OpenOrbis ni GoldHEN. El árbol fuente completo utilizado para compilar sigue en el PC del usuario:

- Xemu compilado: `~/xemups4-build-xboxfive/src/xemu`
- Port PS4 y herramientas: `~/xemups4-xboxfive`

Para publicar un repositorio completo y reproducible, primero hay que actualizar el parche de Xemu mediante `scripts/save-patch.sh` y después añadir la documentación y los recursos de integración al repositorio GitHub. Consulta [PUBLICAR_EN_GITHUB_ES.md](docs/PUBLICAR_EN_GITHUB_ES.md).

## Funciones incluidas en 00.36

- Dashboard XboxFive con cinco tarjetas: Games, Library, Store, Settings y About.
- Navegación DualShock 4 con cruceta/joystick izquierdo, X, Círculo, L1/R1, OPTIONS y Triángulo.
- Escaneo de `.iso` y `.xiso` en `/data/xemu/games/`.
- Store local: detecta imágenes en `/data/xemu/import/` y las copia a `/data/xemu/games/` sin sobrescribir un juego con el mismo nombre.
- Página Settings con configuración BIOS/HDD y ajustes del emulador.
- Escáner BIOS con mensajes de diagnóstico en `xemu.log` (ruta, tamaño leído y resultado de compatibilidad).
- MCPX: tamaño exacto de 512 bytes.
- Flash BIOS: 256 KiB o 1 MiB.
- HDD: comprueba que sea un archivo regular no vacío y guarda la ruta. Esto no valida por completo el formato interno del disco.
- `sce_sys/pic1.png` coincide con el fondo 1920x1080 del dashboard de esta versión.

## Archivos que debe aportar el usuario

El proyecto no incluye BIOS, MCPX ROM, firmware de sistema, juegos ni imágenes HDD personales. Los dumps de firmware deben proceder de una Xbox física propia. No subas esos archivos a GitHub.

Rutas habituales en la PS4:

```text
/data/xemu/bios/       MCPX Boot ROM y Flash BIOS
/data/xemu/hdd/        imagen del disco duro Xbox
/data/xemu/games/      juegos (.iso / .xiso)
/data/xemu/import/     archivos que muestra Store para importar
/data/xemu/covers/     carátulas propias y caché
/data/xemu/aot/        código traducido por título
/data/xemu/ps4.ini     ajustes del frontend PS4
/data/xemu/xemu.toml   ajustes de Xemu
```

Tamaños aceptados:

- MCPX Boot ROM: exactamente 512 bytes.
- Flash BIOS: exactamente 256 KiB o 1 MiB.
- HDD: archivo regular no vacío al seleccionarlo; Xemu también debe poder abrir el formato de disco real.

## Compilación utilizada para 00.36

La compilación correcta se ejecutó en WSL Ubuntu, usando el toolchain y el árbol fuente XboxFive ya configurados:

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

El PKG 00.36 se creó con el script de integración `scripts/package-xboxfive-0036.sh`, configurando `XBFIVE_INTEGRATION_ROOT` y `XBFIVE_WINDOWS_PKG_OUT`. Consulta [COMPILAR_EN_WSL_ES.md](docs/COMPILAR_EN_WSL_ES.md).

## PKG 00.36

El archivo PKG no está incluido dentro de este ZIP porque se generó en el PC Windows/WSL del usuario y no se adjuntó a esta conversación. El nombre, SHA-256, hash EBOOT y resultado de validación constan en `release/v00.36/PACKAGE-METADATA.txt`.

Ejecuta `tools/COPY_PKG_00.36_TO_RELEASE.ps1` en el PC donde está el PKG. El script comprueba su SHA-256 y lo copia a `release-assets/` para adjuntarlo como **asset de GitHub Releases**. No es recomendable introducir un PKG de 47 MB en el historial normal de Git.

## Estado de compatibilidad

El usuario confirmó que XboxFive 00.36 arranca, navega por el dashboard, conserva la selección del HDD y muestra los dos BIOS tras la corrección del escáner. Esto no significa que todos los juegos de Xbox sean jugables ni que funcionen a velocidad completa. El rendimiento del port xemu para PS4 es limitado y debe documentarse juego por juego.

## Licencias y marcas

Los archivos de frontend conservan las cabeceras GPL-2.0-or-later. Consulta `LICENSES/GPL-2.0.txt` y `THIRD_PARTY_NOTICES.md`. Los componentes de terceros mantienen sus propias licencias. La imagen de XboxFive tiene procedencia/licencia distinta del código; consulta `ASSET_AND_TRADEMARKS.md` antes de redistribuirla.

Xbox es una marca de Microsoft; PlayStation y PS4 son marcas de Sony Interactive Entertainment. XboxFive es un proyecto independiente, no afiliado ni respaldado por Microsoft, Sony, Xemu ni los autores de los proyectos utilizados.
