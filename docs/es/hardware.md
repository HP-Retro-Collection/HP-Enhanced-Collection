# Hardware necesario

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · **Español** · [Deutsch](../../docs/de/hardware.md) · [Português](../../docs/pt/material.md) · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.es.md)

## El ordenador

**Sistema: Windows 10 o Windows 11, 64 bits.** El launcher se desarrolla en Windows 11. Está diseñado para funcionar también en Windows 10, pero todavía no se ha probado allí en una máquina real: sus comentarios serán bienvenidos.

La potencia necesaria depende de las consolas a las que quiera jugar.

| Para jugar a | Procesador | Tarjeta gráfica | Memoria |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, móvil, DVD de extras | 2 núcleos recientes (2016 o posterior) | Gráfica integrada compatible con Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 núcleos, instrucciones AVX2 | Tarjeta compatible con Vulkan o Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 núcleos o más | Tarjeta dedicada, nivel NVIDIA GTX 980 Ti o superior | 16 GB |

Son orientaciones, no barreras: el launcher no bloquea nada. Proceden de nuestras pruebas y de los requisitos publicados por los emuladores ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). La mayoría de nuestras pruebas se hicieron en un portátil modesto de 2 núcleos, con gráfica integrada y 12 GB de memoria: bajar la resolución en la pestaña «Visualización» suele bastar para recuperar la fluidez.

- **Espacio en disco**: unos 5 GB para el launcher y sus componentes. La colección completa ocupa unos 300 GB; puede estar en otro disco.
- **Conexión a internet**: necesaria en el primer inicio y después para los tráileres de los juegos. A partir de ahí, se juega a todo sin conexión.
- **Pantalla**: hasta 4K.

## Sus juegos

| Soporte | Cómo instalarlo |
|---|---|
| Juegos de PlayStation 1 y PlayStation 2, DVD de extras | Directamente desde un lector de CD/DVD, o desde una copia |
| Todos los demás juegos | Desde una copia de su ejemplar: imagen de disco, ROM o archivo zip, rar o 7z |

¿Su PC no tiene lector? Otro ordenador de la misma red local puede leer el disco en su lugar: Accio deja en su escritorio un pequeño programa para copiarlo allí. Solo lee.

Todas las versiones de los juegos de consola, sea cual sea su región, deberían ser compatibles. Los juegos de PC que no figuran en las bases de referencia se reconocen por su contenido, y el launcher lee sus idiomas en el disco.

La sección de DVD está certificada para las ediciones originales francesas de los DVD de extras, pero no para sus demás localizaciones.

## Los archivos de sistema que debe aportar

El launcher no incluye ninguna BIOS ni indica dónde encontrarla: proceden de su propia consola.

| Consola | Archivo | ¿Necesario? |
|---|---|---|
| PlayStation 1 | archivo scph5500, scph5501 o scph5502 (.bin) | Imprescindible |
| PlayStation 2 | archivo BIOS de su consola (.bin) | Imprescindible |
| Xbox | dos archivos: mcpx_1.0.bin y la BIOS flash (Complex 4627) | Imprescindible |
| PlayStation 3 | archivo PS3UPDAT.PUP (web oficial de Sony) | Imprescindible; descarga gratuita en [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

Las demás consolas no necesitan ningún archivo.

## Mandos

Juegos de PC de los años 1 a 3: se aceptan todos los mandos. Juegos de PC de los años 4 a 7 (ambas partes): solo se admiten los mandos Xbox (y compatibles con Xbox).

Mandos originales de GameCube: conéctelos con un adaptador USB (tipo Mayflash) en modo PC y luego instálelos con Accio Mandos. El modo Wii U del adaptador no está admitido.

Los juegos de consola aceptan todos los mandos reconocidos por Windows. Instale el suyo con **Accio Mandos**: el launcher recuerda sus botones y los utiliza después en todos los juegos.

## Wii: Wiimote y Nunchuk

Juegos de Wii: solo con Wiimotes auténticos (emparejados por Bluetooth o mediante una DolphinBar), con su Nunchuk cuando el juego lo pide.

Hay dos formas de conectarlos:

- por el **Bluetooth** del PC, con **Accio Wiimote**, que se encarga de la vinculación;
- mediante una **Mayflash DolphinBar**. La DolphinBar debe estar conectada y en el modo 4, exclusivamente: es ella la que se comunica directamente con Dolphin.

El puntero necesita dos fuentes de luz infrarroja cerca de la pantalla. La DolphinBar contiene las suyas; con Bluetooth directo, añada una barra de infrarrojos USB, o dos velas.

## Xbox 360: Kinect

Harry Potter para Kinect (Xbox 360): es imprescindible un Kinect auténtico — Kinect de Xbox 360 con su adaptador de corriente, o Kinect de Xbox One / para Windows con su adaptador USB. Una webcam no puede sustituirlo.

**Accio Kinect** instala el controlador, una sola vez.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): el mando PlayStation Move y la cámara PlayStation Eye pueden imitarse con el ratón y una webcam, pero se recomienda el hardware real. También hacen falta los libros Wonderbook físicos del juego: la cámara los graba para dar vida a la historia.

- **Accio PlayStation Eye** instala la cámara, una sola vez.
- **Accio Move** asocia el mando al Bluetooth del PC. El cable USB sirve para asociarlo y recargarlo; después se juega sin cables.
- El libro físico sigue siendo imprescindible: ningún programa puede sustituirlo.
