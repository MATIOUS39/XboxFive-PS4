# Datos, BIOS y carpetas de XboxFive

Todos los datos de Xemu en la consola están bajo `/data/xemu/`.

| Carpeta/archivo | Contenido |
|---|---|
| `bios/` | MCPX Boot ROM y Flash BIOS |
| `hdd/xbox_hdd.qcow2` | imagen de disco duro Xbox |
| `games/` | juegos propios `.iso` / `.xiso` |
| `import/` | archivos que aparecen en la página Store para importación local |
| `covers/` | carátulas propias y caché de la biblioteca |
| `aot/` | datos y compilaciones de código traducido por título |
| `ps4.ini` | preferencias específicas del frontend PS4 |
| `xemu.toml` | preferencias de Xemu |
| `eeprom.bin` | EEPROM del sistema emulado |
| `xemu.log` | registro principal de Xemu, incluidos diagnósticos del escáner BIOS |
| `boot-trace.log` | traza de arranque del runtime PS4 |
| `crash.log`, `hang.log` | informes de caída/bloqueo cuando se generan |

## Tamaños BIOS aceptados por XboxFive 00.36

- MCPX Boot ROM: 512 bytes exactos.
- Flash BIOS: 256 KiB (262144 bytes) o 1 MiB (1048576 bytes).

El escáner mide el tamaño leyendo el archivo. En el log busca líneas `[XboxFive storage]` para ver qué carpeta se abrió, qué archivos se leyeron, su tamaño y si pasaron el filtro.

Los nombres de archivo son libres; el filtro es por tamaño. El MCPX debe ser la versión compatible con el BIOS flash. Un archivo que pasa el filtro de tamaño no es necesariamente un firmware válido.

**Firmware:** el proyecto no distribuye BIOS ni explica cómo obtener dumps de terceros. Utiliza únicamente dumps de tu propia Xbox física. No subas MCPX, Flash BIOS, EEPROM, HDD privado ni juegos al repositorio público.

## HDD

El selector comprueba que el fichero sea regular y no esté vacío, y guarda su ruta. La detección no valida todos los metadatos/estructura de QCOW2. La imagen debe ser una imagen de disco válida de Xemu.

Ruta esperada:

```text
/data/xemu/hdd/xbox_hdd.qcow2
```

## Juegos e importación

Biblioteca:

```text
/data/xemu/games/
```

El escáner admite extensiones `.iso` y `.xiso`. Store examina:

```text
/data/xemu/import/
```

Al pulsar X sobre un archivo compatible, lo copia a `games/` sin sobrescribir un destino con el mismo nombre. Después Triángulo vuelve a escanear la biblioteca.
