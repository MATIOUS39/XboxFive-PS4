# Publicar XboxFive 00.36 en GitHub

## Estructura recomendada

El repositorio público debe ser un fork/continuación del port PS4 que contiene los scripts de build, toolchain instructions y `patches/xemu-ps4.patch`. El overlay de este kit sirve como snapshot de lectura y documentación de las piezas XboxFive modificadas.

## 1. Preparar el parche completo de Xemu

En WSL, revisa el árbol de trabajo antes de guardar nada:

```bash
cd "$HOME/xemups4-build-xboxfive/src/xemu"
git status --short
git diff --check
```

Si los cambios del árbol Xemu aún no están incorporados en el parche mantenido por el port, revisa el script y ejecuta el workflow descrito por el proyecto:

```bash
bash "$HOME/xemups4-xboxfive/scripts/save-patch.sh" \
  "XboxFive 00.36 dashboard and BIOS scanner"
```

Ese workflow puede crear commits y refrescar `patches/xemu-ps4.patch`. Revisa sus cambios y el estado Git resultante antes de continuar:

```bash
git -C "$HOME/xemups4-xboxfive" status --short
git -C "$HOME/xemups4-xboxfive" diff --check
```

No asumas que el snapshot parcial incluido en este kit sustituye ese parche completo.

## 2. Añadir documentación y recursos

Copia `README.md`, `README_ES.md`, `CHANGELOG.md`, `LICENSES/`, `THIRD_PARTY_NOTICES.md`, `ASSET_AND_TRADEMARKS.md`, `docs/`, `source-overlay/` y `.gitignore` a la raíz del repositorio que mantenga el port, o integra su contenido en la estructura que uses. Mantén la estructura y licencias de upstream.

Antes de publicar `assets/xboxfive-dashboard.png`, confirma que puedes redistribuir el arte. La licencia del código no asigna automáticamente una licencia a las imágenes.

## 3. No subir datos personales/protegidos

El `.gitignore` de este kit excluye `.pkg`, BIOS/ROM, ISO/XISO, QCOW2, dumps EEPROM, logs, carpetas de build y sysroot. Comprueba el staging antes de hacer commit:

```bash
git status --short
git diff --cached --stat
git diff --cached --name-only
```

No publiques MCPX, Flash BIOS, firmware, juegos, HDD de usuario ni claves/licencias. No añadas un `*.pkg` al historial normal del repositorio.

## 4. Crear el repositorio remoto

1. Crea un repositorio vacío en GitHub bajo tu cuenta/organización.
2. Configura el remoto según la URL que GitHub te muestre.
3. Sube el código después de revisar las licencias y el contenido staged.
4. Añade un tag para la versión fuente, por ejemplo `xboxfive-00.36`.

Ejemplo genérico (sustituye la URL por la de tu repo; no uses una URL inventada):

```bash
git remote -v
git remote add origin <URL_DE_TU_REPOSITORIO>
git branch -M main
git push -u origin main
git tag xboxfive-00.36
git push origin xboxfive-00.36
```

Si `origin` ya existe, no vuelvas a añadirlo; comprueba `git remote -v` y actualízalo solo si corresponde.

## 5. Publicar el PKG como GitHub Release

El PKG 00.36 es un binario de unos 47 MB. Publícalo como asset de una GitHub Release, no como archivo fuente dentro del historial Git.

Ejecuta `tools/COPY_PKG_00.36_TO_RELEASE.ps1` en el Windows donde se generó el archivo. El script busca el PKG en la ruta de build conocida, comprueba el SHA-256 esperado y lo copia a `release-assets/`. Adjunta ese `.pkg` en GitHub Releases con el tag `xboxfive-00.36` y pega los datos de `release/v00.36/RELEASE_NOTES.md`.

El PKG debe ser el archivo que coincide con el SHA-256 publicado en `PACKAGE-METADATA.txt`. Si no coincide, no lo publiques como 00.36.
