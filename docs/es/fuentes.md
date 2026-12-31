# Fuentes de los programas modificados

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · **Español** · [Deutsch](../../docs/de/quellcode.md) · [Português](../../docs/pt/fontes.md) · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.es.md)

Entregamos nuestra propia versión de siete programas libres. Para cada uno, esta página indica la versión original exacta, nuestros cambios, la licencia y la forma de reconstruir el programa.

Encontrará:

- en la carpeta [`sources`](../../sources): nuestros parches y nuestros scripts de compilación;
- en la página [Versiones](../../../../releases): las **fuentes completas**, ya corregidas, un archivo por programa.

Nuestros añadidos están marcados con la palabra `HPEC` en el código. Los comentarios están en francés. Salvo indicación contraria, ningún cambio es específico de un juego: cada uno corrige un comportamiento general.

**Estas versiones no comprometen a los proyectos originales.** Si un juego da problemas en HP Enhanced Collection, infórmenos aquí y no a ellos.

| Programa | Versión original | Licencia | Carpeta |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD de 3 cláusulas | [`xenia`](../../sources/xenia) |
| Núcleo Dolphin de RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 o posterior | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT o Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Módulo DVD de VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 y libdvdcss 1.4.3 | GPL v2 o posterior | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Modificado del 30 de noviembre al 10 de diciembre de 2026.

- **Packs de texturas HD**: búsqueda mucho más rápida de las imágenes de sustitución, páginas ya compuestas conservadas en memoria, grandes fondos preparados al inicio, otras paletas de la misma imagen descodificadas en segundo plano. Desaparecen los bloqueos de varios segundos.
- **Color verdadero**: los efectos que redibujan la imagen anterior conservan la precisión de la consola. Recoger un objeto ya no deja una estela en la pantalla.
- **Transparencia**: un píxel HD opaco conserva el ajuste de semitransparencia del juego.
- **Lector de CD**: siempre a la velocidad de la consola real. La lectura acelerada podía bloquear una escena.
- **Mandos y teclado**: una pulsación muy breve ya no se pierde; cada pulsación permanece visible al menos cuatro imágenes de la consola.
- **Visualización**: una sola imagen en espera en el controlador gráfico, para reducir el retraso entre el mando y la pantalla.
- **Mensaje de compatibilidad** oculto al inicio cuando los mensajes están desactivados.

**Reconstruir**: Visual Studio 2022 y Qt 6.12.0. Ejecute `construire_deps_allege.bat`, después `construire_deps_fin.bat`, y compile `duckstation.sln` (proyecto `duckstation-qt`, configuración `ReleaseLTCG`, plataforma `x64`).

## RPCS3 (PlayStation 3)

Modificado del 4 al 19 de diciembre de 2026. Cada corrección puede desactivarse con la variable de entorno indicada, para recuperar el comportamiento original.

- **Reloj del juego suspendido durante las compilaciones**: en un PC modesto, los juegos creían que la consola estaba bloqueada y se detenían (`HPEC_GEL_HORLOGE=0`).
- **Sonido**: reserva adaptada a la velocidad del PC e hilo prioritario (`HPEC_SON_DABORD=0`); memoria conservada hasta el final del juego, contra los bloqueos al cerrar (`HPEC_FERMETURE_SON=0`).
- **Intercambios entre procesadores**: orden de los mensajes fiel a la consola (`HPEC_BOITE_SYNC=0`) y reposo de los procesadores SPU en espera (`HPEC_SOMMEIL_BOITE=0`).
- **Cierre**: el emulador ya no se bloquea al salir de un juego.
- **Red**: cuando la red de la consola está desactivada, ya no queda ningún puerto abierto al exterior.
- **Ratón**: se añaden los bloqueos de sincronización que faltaban, contra un cierre inesperado.
- **Grabación de vídeo por el juego**: la duración grabada es correcta.
- **PlayStation Eye**: puente USB de la cámara imitado (`HPEC_OV534=0`), cámara virtual sin webcam (`HPEC_CAMERA_VIRTUELLE=0`) y cámara real leída directamente por WinUSB, el controlador genérico de Microsoft.
- **PlayStation Move**: mando virtual manejado con el ratón, con su esfera luminosa insertada en la imagen (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), y Move reales conectados por Bluetooth.
- **Herramientas de diagnóstico** desactivadas por defecto (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), al igual que un libro Wonderbook virtual experimental (`HPEC_LIVRE=1`).

La lectura de la PlayStation Eye retoma las secuencias del controlador `ov534` de Linux (GPL v2 o posterior: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). El protocolo de los Move procede de PS Move API (BSD de 2 cláusulas: Thomas Perl y colaboradores).

**Reconstruir**: Visual Studio 2022, Qt 6.12.1 con Qt Multimedia, cabeceras Vulkan 1.4.341. Adapte la ruta `RACINE` al principio de los scripts, ejecute `construire_llvm.bat` una vez y después `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 y Kinect)

Modificado del 2 al 7 de diciembre de 2026.

- **Juegos de Kinect**: memoria física dispuesta como en la consola, avatares ausentes señalados correctamente, motor de inclinación de la cámara accionado de verdad, botón de calibración, posición real de los archivos del disco.
- **Tarjetas gráficas modestas**: ya no se utiliza una escritura de Direct3D 12 que algunas tarjetas rechazan.
- **Idioma y país** de la consola configurables (`--user_language`, `--user_country`).
- **Semáforos**: los hilos en espera se despiertan como en la consola (`hpec_reveil_apres_liberation`).
- **Teclado**: activado por defecto; puede ocupar el lugar de un jugador junto a los mandos (`hpec_place_du_clavier`).
- **Preparación de los gráficos**: conservada en el disco de un inicio a otro (`hpec_cache_pso`), con una pantalla de progreso. Un juego que exigía 20 minutos de preparación en cada inicio ya no exige ninguno después del primero.
- **Herramientas de diagnóstico** desactivadas por defecto.

La disposición de la memoria sigue las mediciones publicadas por dcwestra en xenia-edge (BSD).

**Reconstruir**: Visual Studio 2022, CMake, Ninja y el SDK de Vulkan. Ejecute `py xb_maison.py build --config=release` desde la carpeta que contiene `source`, y después `tools\kinect_runtime\build.ps1` para la parte de Kinect.

## Núcleo Dolphin de RetroArch (GameCube y Wii)

Modificado el 3 de diciembre de 2026.

- **Reconexión de un Wiimote**: cuando un juego suelta un mando y luego lo vuelve a esperar, basta con pulsar un botón para recuperarlo.
- **Apagado de un Wiimote**: ya no provoca el cierre inesperado del emulador.

**Reconstruir**: MSYS2 (mingw64) con GCC, CMake y Ninja. Ejecute `construire.ps1 -Configurer -LTO` y después `construire.ps1 -LTO`.

## Ruffle (contenido Flash de los DVD de extras)

Modificado el 22 de noviembre de 2026.

- **Clic en un campo de texto inclinado**: la comprobación usa el rectángulo real del campo, como en Flash Player. Antes, el campo se desbordaba y robaba los clics de los botones vecinos.

**Reconstruir**: Rust estable con el destino `wasm32-unknown-unknown`, Node.js 24, binaryen 129 y wasm-bindgen 0.2.127. Ejecute `construire.sh`.

## Módulo DVD de VLC

Modificado del 22 de noviembre al 19 de diciembre de 2026. Solo se sustituye un archivo de VLC: `libdvdnav_plugin.dll`.

- **Botones**: resaltados también fuera de los menús, donde están los juegos de los DVD de extras.
- **Pistas**: se respetan el sonido y las subimágenes elegidos por el disco; las pistas ocultas solo muestran sus imágenes forzadas.
- **Transiciones**: los vídeos llegan hasta su última imagen, y los saltos de reloj entre dos escenas ya no provocan cortes.
- **Pantallas fijas**: una escena formada por una sola imagen seguida de música aparece al instante.
- **Mando a distancia**: las flechas mueven la selección sin avanzar ni retroceder en el vídeo; «Atrás» vuelve al último menú.
- **Lectura directa** de una imagen de disco, con correcciones aplicadas en memoria (variable `HPEC_CORRECTIFS`): el disco original nunca se modifica.

**Reconstruir**: llvm-mingw 20261117 (variante msvcrt). Ejecute `batir_module.ps1`.

## FreeJ2ME-Plus (juegos Java para móvil)

Modificado el 28 de noviembre y el 20 de diciembre de 2026.

- **Generador de sonidos del teléfono** (`device://tone`): conectado a su reproductor. Antes, El prisionero de Azkaban se quedaba bloqueado en su pantalla de carga.
- **Espacios en las rutas**: el núcleo inicia Java con los parámetros entre comillas. Antes, una carpeta como `Program Files` daba «Unable to access jarfile».

**Reconstruir**: aplique `correctif.patch` y ejecute `ant` (Apache Ant y un JDK 8) para el programa Java, y `make` en `src/libretro` (MinGW-w64) para el núcleo de RetroArch. Los archivos incluidos son los oficiales, corregidos por `correctif_freej2me.py` y `correctif_coeur.py`.

## Nuestras propias herramientas

Estos programas son nuestros. Acompañan al launcher y se publican con licencia GPL v2 o posterior, junto con sus scripts de compilación.

| Herramienta | Función |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Copia un DVD de extras y prepara su contenido para PC. Contiene libdvdcss 1.4.3, sin modificar. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Lee un disco en otro PC y lo envía por la red local, en modo de solo lectura. Contiene libdvdcss 1.4.3, sin modificar. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Muestra el contenido para PC de los DVD de extras: páginas originales, Shockwave, QuickTime y control por voz. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Muestra las páginas Flash y el vídeo de los DVD de extras. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Vincula por Bluetooth los mandos, los Wiimotes y los PlayStation Move, a partir de Dolphin y PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Enlaza Kinect y PlayStation Eye con WinUSB, el controlador genérico de Microsoft, y lee el estado de los mandos Bluetooth. |
| [`compat_pc`](../../sources/outils/compat_pc) | Hace funcionar los juegos de PC de la época en un Windows actual. |
| [`rar3`](../../sources/outils/rar3) | Descomprime los archivos RAR de la versión 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Comprueba la huella de una imagen de juego de PlayStation 3. |
| [`freej2me`](../../sources/outils/freej2me) | Corrige FreeJ2ME-Plus: un juego se quedaba bloqueado al cargar. |

## Programas entregados sin cambios

Python, NumPy, Pillow, 7-Zip, Qt, LLVM y SDL se entregan tal cual, con sus propias licencias. Las direcciones de sus fuentes figuran en el launcher, en **Homenum Revelio**. Los demás emuladores se descargan de sus editores y no se redistribuyen.
