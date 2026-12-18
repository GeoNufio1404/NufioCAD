# Distribución: instalador y publicación

Fase 19 de la [hoja de ruta](hoja-de-ruta.md). Esta guía dice **qué hay hecho**, **cómo se construye** el instalador, qué hacer si Defender marca un
archivo y los pasos para publicar una versión. La firma de código quedó descartada (18 dic. 2026: proyecto personal).

## Lo que hay

| Pieza | Estado |
|---|---|
| Reglas de instalación de Windows (`src/app/CMakeLists.txt`): el programa, las DLL de OpenCASCADE y de vcpkg, Qt con `windeployqt` (DLL y plugins), `qt.conf`, avisos de licencias | ✅ **Probado el 19 nov. 2026**: `cmake --install` deja una copia que arranca y pasa la prueba de interfaz (113 MB) |
| Paquete ZIP portátil (`cpack -G ZIP`) | ✅ Probado: `NufioCAD-0.2.0-win64.zip`, 44,7 MB |
| Instalador NSIS (`cpack -G NSIS`): menú Inicio, escritorio, asociación de `.nuf`, desinstalador, avisos de terceros | ✅ **Probado** (24 nov. 2026, NSIS 3.13: `NufioCAD-0.2.0-win64.exe`, 65 MB; las órdenes de asociación de `.nuf` fallaban y se corrigieron). Instalado y probado por Geonufio (24 nov. 2026). El ZIP del mismo paquete, en una carpeta limpia y sin Qt en el PATH, pasa la prueba de interfaz (59 pasos, 0 fallidos) |
| Linux: `.tar.gz`, `.deb`, `.rpm` (`cpack`) y AppImage (`packaging/linux/crear-appimage.sh`) | ⚠️ Configurado, **sin probar**; el CI de Linux ya comprueba que el `.tar.gz` se genera |
| Flujo `.github/workflows/publicar.yml` (etiqueta `vX.Y.Z`): compila, empaqueta, SHA-256 y versión en borrador | ⚠️ **Sin ejecutar**: la primera vez, lanzarlo a mano (Actions › Publicar › Run workflow) y mirar el resultado |
| Avisos de licencias de terceros (`packaging/AVISOS-DE-TERCEROS.txt`), instalados junto al programa | ✅ |

## Antes de publicar

1. ~~**La licencia de NufioCAD.**~~ ✅ 24 nov. 2026: **MIT** (código abierto), archivo `LICENSE` en la raíz; es la página de
   licencia del instalador y se instala junto al programa. Es una licencia aprobada por la OSI, así que cumple lo que pide
   SignPath Foundation para firmar gratis. Las bibliotecas que se usan permiten cualquier opción (LGPL: Qt y OpenCASCADE se enlazan de forma dinámica y PlaneGCS de forma
   estática, por lo que hay que ofrecer su código y permitir reenlazar: ya se dice en los avisos).
2. **Sin firma:** la versión se publica sin firmar (decisión del 18 dic. 2026). Windows 11 con Smart App Control en modo
   estricto no la deja ejecutar; se puede apagar o usar la versión compilada en el propio PC.
3. **El nombre del editor** (`CPACK_PACKAGE_VENDOR`, hoy «NufioCAD») y la dirección de contacto.

## Construir el instalador a mano (Windows)

Con la compilación Release hecha (`cmake --preset windows-release` y `cmake --build build/windows-release`, ver
[`desarrollo.md`](desarrollo.md)):

```powershell
# Una copia lista para ejecutar, para probar:
cmake --install build/windows-release --prefix C:\temp\nufiocad
C:\temp\nufiocad\bin\NufioCAD.exe

# El ZIP portátil y el instalador (necesita NSIS instalado: choco install nsis):
cd build/windows-release
cpack -G "NSIS;ZIP"
```

Qué se instala: `bin\` (el programa, `qt.conf`, las DLL de Qt, de OpenCASCADE y de vcpkg), `plugins\` y `translations\` de Qt,
`licencias\` y `AVISOS-DE-TERCEROS.txt`. El instalador crea el acceso del menú Inicio y del escritorio, asocia los archivos
`.nuf` (icono de la aplicación y «Abrir con NufioCAD») y registra el desinstalador, que también limpia la asociación.

Si el programa arranca sin mostrar ventana, falta alguna DLL: mira que `bin\` tenga las de vcpkg (`freetype.dll`, `libpng16.dll`,
`z.dll`, `bz2.dll`, `brotlidec.dll`, `sqlite3.dll`…). Fue el primer fallo de la prueba del 19 nov. 2026.

## Construir en Linux

```bash
cmake --preset linux-release && cmake --build --preset linux-release
cd build/linux-release && cpack           # .tar.gz, .deb y .rpm
cd ../.. && packaging/linux/crear-appimage.sh build/linux-release   # NufioCAD-<versión>-x86_64.AppImage
```

El AppImage lleva Qt dentro (con `linuxdeploy` y su complemento de Qt, que se bajan la primera vez). El `.deb` y el `.rpm` dependen
de los paquetes de Qt y de OpenCASCADE de la distribución. Un Flatpak (con su manifiesto) queda como paso posterior.

## Publicar una versión

1. Todo lo de la versión fusionado en `main`, con la versión puesta en `project(NufioCAD VERSION …)` de `CMakeLists.txt` (de ahí sale la
   del programa, la del instalador y la de los paquetes).
2. Lanza el flujo **Publicar** a mano (ver más abajo); la etiqueta ya no lo dispara. El flujo **Publicar** compila Windows y Linux, empaqueta, calcula
   los SHA-256 y deja la versión **en borrador** en GitHub, con los archivos y los SHA-256 en las notas.
3. Con el ZIP desempaquetado, `packaging\windows\comprobar-dependencias.ps1 -Carpeta <carpeta>` tiene que decir OK: comprueba que el paquete
   lleva todo lo que necesita (también las bibliotecas de Visual C++, que en el equipo de desarrollo siempre están y por eso no se notan).
4. Se revisa el borrador (notas, archivos) y se publica.

## Publicar desde GitHub (a mano)

El flujo **Publicar** (`.github/workflows/publicar.yml`) ya **no se dispara** al empujar una etiqueta ni una rama: solo a mano
(Actions › Publicar › Run workflow, o `gh workflow run Publicar --ref main -f version=0.2.3 -f plataformas=windows`).

| Entrada | Qué hace |
|---|---|
| `version` | La del `CMakeLists.txt` (si no coincide, el flujo se para antes de gastar nada) |
| `plataformas` | `windows` (lo habitual), `linux` o `ambas` |
| `publicar` | Falso (por omisión): solo construye y sube los archivos como artefactos (7 días). Verdadero: además crea la Release **en borrador**, solo desde `main` y con una etiqueta que no exista |
| `etiqueta` | Vacío = `v<versión>` |

La primera vez sin caché compila OpenCASCADE (~70 min en total ~90); con la caché de vcpkg, ~20 min. Windows desempaqueta el ZIP, pasa
`comprobar-dependencias.ps1` y arranca `--self-check` con un PATH limpio. **Linux nunca se ha probado** (AppImage, .deb y .rpm).
Hasta validarlo, las versiones se siguen publicando a mano (`pack.cmd` y `gh release create`). Detalle del análisis: auditoría 5 y
`docs/registro-de-cambios.md`.

## Firma de código (D3, descartada)

No se firma ni se comprará certificado (18 dic. 2026). Se retiraron `cmake/FirmarPaquete.cmake` y las plantillas de winget.
`packaging/windows/firmar.ps1` y el paso «Firmar» de `.github/workflows/publicar.yml` no hacen nada sin los secretos
`WINDOWS_CERT_PFX_BASE64` y `WINDOWS_CERT_PASSWORD`; se quitarán cuando se indique en qué rama tocar el flujo.
Sin firma, el SHA-256 de cada descarga va en las notas de la versión (`Get-FileHash NufioCAD-<versión>-win64.exe`).

## Falsos positivos de antivirus (D5)

Para reducirlos: compilar siempre en el CI público (el flujo **Publicar**) y **sin empaquetadores ni ofuscadores**. Si Defender marca un archivo como amenaza:

1. Guarda el nombre exacto de la detección (Seguridad de Windows › Historial de protección).
2. Envíalo a Microsoft en <https://www.microsoft.com/en-us/wdsi/filesubmission> (gratis; elige «Software developer» y el SHA-256 de la
   descarga). Es la única revisión a la que se puede recurrir: la respuesta tarda de horas a unos días.
3. Mientras tanto, avisa en las notas de la versión con la detección y el SHA-256.

## Licencias en el instalador (D7)

`packaging/AVISOS-DE-TERCEROS.txt` lista cada biblioteca con su licencia y dónde obtener su código, y el instalador lo muestra en la
página de licencia. PlaneGCS (LGPL-2.1+) se enlaza estáticamente: se ofrece su código (`third_party/planegcs/`) y el de NufioCAD para volver
a compilar. Al subir de versión una biblioteca o añadir otra, **actualiza este archivo** (y `README.md`).

## Lista antes de publicar una versión

- [ ] Lanzar **Publicar** a mano una vez y arreglar lo que falle (nunca se ha ejecutado).
- [ ] Subir la versión en `CMakeLists.txt`, fusionar a `main` y poner la etiqueta (Fase 14, P4).
