# Documentación técnica

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · **Español** · [Deutsch](../../docs/de/technik.md) · [Português](../../docs/pt/tecnica.md) · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.es.md)

## Visión general

El launcher es una ventana nativa de Windows que muestra su interfaz con Microsoft Edge WebView2. Detrás trabaja un motor en Python, integrado y aislado del resto del PC. Ambos se comunican por un canal privado de Windows: no se abre ningún puerto de red y nada es accesible desde el exterior.

Al iniciar un juego, el motor:

1. elige el emulador o el motor de juego adecuado;
2. escribe sus ajustes: resolución, formato de imagen, idioma, mandos, partidas guardadas;
3. inicia el juego a pantalla completa y espera a que se cierre para volver a la interfaz.

| Plataforma | Programa utilizado | Versión |
|---|---|---|
| Windows, años 1 a 3 | Nuestros motores de sustitución | incluidos con el launcher |
| Windows, años 4 a 7 y extras | El juego original | — |
| PlayStation 1 | GooseStation | 0.3, modificado |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, modificado |
| PSP | PPSSPP, en RetroArch | última versión |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, modificado |
| GameCube, Wii | Dolphin, en RetroArch | noviembre de 2026, modificado |
| Game Boy Color, Game Boy Advance | mGBA, en RetroArch | última versión |
| DS | melonDS DS, en RetroArch | última versión |
| Móvil (Java) | FreeJ2ME-Plus, en RetroArch | diciembre de 2026, modificado |
| DVD de extras | VLC, Ruffle, Shockwave y QuickTime | 3.0.24 para VLC, modificado |

Los cambios se describen en [Fuentes de los programas modificados](fuentes.md).

## Los motores de sustitución de los tres primeros juegos de Windows

Accio instala el juego desde su copia y después coloca nuestros motores en lugar de los programas originales. Estos se apartan, nunca se borran.

**Renderizado.** Un mismo núcleo gráfico DirectX 11 sirve a los tres juegos. Habla directamente con la tarjeta gráfica, sin traductor intermedio. Para los dos primeros juegos, partió del [renderizador Direct3D 9 de Chris Dohnal](https://www.cwdohnal.com/utglr/) para Unreal Tournament, derivado a su vez del renderizador OpenGL de Daniel Vogel y Epic Games; lo hemos llevado a DirectX 11 y ampliado.

| Mejora | Qué hace | Por defecto |
|---|---|---|
| Iluminación HD | Sombras de luz 4 veces más finas | Activada |
| HDR | El ojo se acostumbra a la luz | Activada |
| Resplandor | Halo de las zonas brillantes | Activada |
| Reflejos | Suelos pulidos que reflejan la escena | Activada |
| Redondeado | Personajes menos angulosos | Activada |
| Sombreado ambiental | Rincones y huecos oscurecidos | Desactivada (exigente) |
| Calidad máxima | Imagen calculada al doble de definición | Desactivada (exigente) |

Otras ventajas son permanentes: antialiasing 8×, follaje y cabello suavizados, sombras de los escenarios suavizadas, iluminación píxel a píxel, sombras proyectadas, partículas que se funden con el escenario, detalle máximo a cualquier distancia, búfer de profundidad más preciso.

**Cadencia.** El juego sigue la frecuencia de la pantalla sin que cambie su velocidad. El primer juego divide su tiempo en pequeños pasos: las trampas y los enigmas siguen siendo correctos incluso en un PC lento.

**Pantalla.** Pantalla completa sin bordes, en la pantalla y a la frecuencia que elija. El campo de visión se amplía de verdad; la imagen no se estira ni se recorta. Los textos del tercer juego siguen siendo legibles en 4K.

**Defectos originales corregidos.**

| Juego | Defecto | Causa |
|---|---|---|
| Primero | La Señora Norris atascada contra la librería | Su salto superaba el mueble solo por un pelo; en cuanto fallaba, caminaba contra él sin fin |
| Primero | Gragea o rana de chocolate que sale volando a lo lejos en lugar de volar hacia la parte superior de la pantalla al recogerla | Al llegar, la distancia se dividía por un tiempo restante casi nulo |
| Primero y segundo | Llamas de las antorchas demasiado rápidas o inmóviles en una pantalla rápida | La edad de las llamas, guardada en el nivel, es tan grande que el ordenador redondeaba el tiempo transcurrido entre dos imágenes |
| Segundo | Bloque Mágico que no cae de la chimenea, en el nivel de Goyle | Al llegar al borde, el bloque chocaba con la arista del suelo por el que se deslizaba; el motor la tomaba por una pared |
| Segundo | Contador de secretos parado en 3 de 4 en el nivel que lleva a la Cámara | Dos huecos se abren con Lumos, pero el marcador de uno estaba desactivado: nunca se contaba |
| Segundo | Imposible apuntar tras ciertas escenas, porque la cámara seguía enganchada | Un ajuste de cámara que la escena dejaba activo; la puntería partía entonces siempre del mismo punto |
| Tercero | Contador de la biblioteca que muestra pasadizos secretos inexistentes | Se contaban cuatro marcadores de los jardines, copiados junto con el decorado de la escena inicial |
| Tercero | Contador de las carreras de hipogrifo mal situado en una pantalla panorámica | Su altura se calculaba a partir de la anchura de la pantalla |
| Tercero | Puertas de Hogwarts que se quedan cerradas cuando Harry se acerca, sobre todo por encima de 100 imágenes por segundo | El motor anunciaba el contacto un poco antes de tiempo; el contacto real, que llegaba justo después, era rechazado por la puerta |

## Juegos compatibles de forma experimental

Los emuladores oficiales todavía no declaran jugables estos juegos. Funcionan con nuestras versiones modificadas.

| Juego | Estado oficial | En HP Enhanced Collection |
|---|---|---|
| Año 7, partes 1 y 2 (PlayStation 3) | «Ingame»: el juego arranca, pero no se considera jugable | Jugables; la velocidad depende del PC |
| Wonderbook, los dos libros (PlayStation 3) | «Intro»: el juego no pasa de la introducción | La instalación, la calibración, la cámara y el Move funcionan |
| Juego de Kinect (Xbox 360) | Kinect no compatible | Jugable de principio a fin con un Kinect auténtico |

Estado tomado de la lista de compatibilidad de RPCS3 de noviembre de 2026 y, para Xenia, de su versión oficial.

## Las carpetas

| Carpeta | Contenido |
|---|---|
| Carpeta de instalación | El launcher, los emuladores, las carátulas, los tráileres |
| Carpeta de la colección, que usted elige | Sus juegos, ordenados por plataforma |
| `Documents\Enhanced Collection Saves` | Todas las partidas guardadas, por plataforma y después por juego |

El programa de instalación crea todas estas carpetas. Desinstalar un juego con Depulso nunca borra sus partidas guardadas, y desinstalar el launcher no toca ni sus juegos ni sus partidas guardadas. Recuerde copiar esta carpeta antes de cambiar de PC: contiene todo su progreso.

## Qué descarga el launcher

En el primer inicio, busca en los sitios de sus editores los programas que no tiene derecho, o motivo, para redistribuir. Cuando el editor ofrece una versión fija, la huella SHA-256 del archivo está escrita en el launcher y cualquier archivo distinto se rechaza.

| Componente | Sitio | Control |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Huella fija |
| Núcleos mGBA, melonDS DS y PPSSPP, archivos de sistema de Dolphin | buildbot.libretro.com | Contenido del archivo |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Huella fija |
| Entorno Java de FreeJ2ME-Plus 1.53 | github.com | Huella fija |
| VLC 3.0.24 | download.videolan.org | Huella fija |
| yt-dlp, Deno | github.com | Huella publicada con el archivo |
| FFmpeg 9.1 | github.com | Huella fija |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Huella fija |
| QuickTime 7.7.9 | apple.com | Huella fija |
| Visual C++ y DirectX 9 | download.microsoft.com | Firma de Microsoft |

Los tráileres de los juegos proceden de YouTube y se quedan en su PC; el launcher no los redistribuye.

Shockwave y QuickTime solo sirven para el contenido para PC de los DVD de extras. Se extraen en la carpeta del launcher, sin instalarse en Windows: ni su navegador ni sus demás programas los ven.

## Formatos admitidos

- **Cartuchos**: gba, gbc, gb, nds, ids, dsi
- **Discos**: iso, bin y cue, img y ccd, mdf y mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube y Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Móvil**: jar
- **Archivos comprimidos**: zip, rar, 7z, también en varios volúmenes
- **Juegos de PC en varios CD**: dé la imagen o el archivo comprimido de cualquiera de ellos, los demás se encuentran en la misma carpeta

Accio identifica el juego por su contenido, nunca por el nombre del archivo, y después compara su huella con las bases Redump, No-Intro, JARchive o GOG. Una copia de consola ausente de estas bases puede aceptarse; en ese caso se indica como no certificada.

Un juego de PC ausente de estas bases se reconoce por los archivos que todas sus ediciones tienen en común: mapas, músicas, texturas, decorados. Accio indica entonces si está autenticado, cuando todos esos archivos son los originales, o modificado. Los idiomas se leen en el propio disco: español, italiano, portugués, inglés, francés, alemán, neerlandés, danés, sueco, polaco, noruego o ruso, según la edición. También se leen los que el launcher no habla (checo, húngaro, coreano…): una edición que no tiene otro se inicia en el suyo.

## Mods y packs de texturas

Accio analiza el archivo de un mod antes de instalarlo. Averigua a qué juego se dirige, comprueba que no falta nada y pide su consentimiento. Los archivos del juego original se conservan: Depulso retira el mod y devuelve el juego a su estado anterior. Los programas de instalación contenidos en los mods nunca se ejecutan.

Los mods creados para los tres primeros juegos de Windows funcionan en su gran mayoría: de 18 mods de la comunidad examinados, 16 son jugables. Los otros dos necesitan archivos de otros mods, ausentes de su propio archivo.

## Privacidad

- Sin cuenta, sin publicidad, sin estadísticas de uso.
- El launcher no envía ni la lista de sus juegos, ni sus partidas guardadas, ni ninguna información sobre su PC.
- Solo se conecta a internet para las descargas descritas más arriba.
- El agente de lectura de discos solo habla con su red local, y únicamente cuando usted lo ejecuta.
- WebView2 es un componente de Windows: sigue los ajustes de privacidad de su sistema.

## Aviso de Windows en el primer inicio

El programa no está firmado con un certificado de pago. Por eso Windows puede mostrar «Windows protegió su PC». Antes de continuar, compruebe que el archivo es el correcto: su huella SHA-256 figura en la página de cada versión.

```powershell
Get-FileHash .\nombre_del_archivo.exe -Algorithm SHA256
```

Si la huella es distinta, no ejecute el archivo.

Si es idéntica, pueden darse tres casos.

- **Aparece una ventana azul.** Haga clic en «Más información» y después en «Ejecutar de todas formas».
- **El archivo ha desaparecido: el antivirus lo ha puesto en cuarentena.** Depende del PC: en nuestras pruebas ocurrió en uno de cada dos ordenadores. Abra «Seguridad de Windows», luego «Historial de protección», elija el archivo, restáurelo y compruebe su huella. No hace falta desactivar el antivirus ni excluir una carpeta entera. Si vuelve a bloquearse, comuníquenoslo indicando el nombre de la amenaza que aparece.
- **El «Control inteligente de aplicaciones» (Smart App Control) rechaza el programa.** Esta protección de Windows 11, activa solo en algunos equipos, bloquea los programas sin firmar que no conoce, y Microsoft no prevé excepciones para un solo programa. Habría que desactivarla en todo el equipo, en «Seguridad de Windows», «Control de aplicaciones y navegador». Piénselo antes: según la versión de Windows, volver a activarla puede exigir restablecer el equipo. Si valora esta protección, consérvela e instale el launcher en otro ordenador.

## Límites conocidos

- Todas las versiones de los juegos de consola, sea cual sea su región, deberían ser compatibles. Los juegos de PC que no figuran en las bases de referencia se reconocen por su contenido, y el launcher lee sus idiomas en el disco.
- La sección de DVD está certificada para las ediciones originales francesas de los DVD de extras, pero no para sus demás localizaciones.
- Los enlaces a los antiguos sitios de internet están desactivados. Las demos de los videojuegos de la época no se ejecutan: estos juegos se encuentran en versión completa en la colección.
- Para Harry Potter y la cámara secreta en Windows, la versión de 64 bits de MetallicaFan212 y todos los mods asociados a ella lamentablemente todavía no son compatibles: la voluntad existe, pero la ausencia de su código fuente hace que la tarea sea técnicamente complicada.
- Xbox, Xbox 360 y PlayStation 3: el resultado depende de la potencia de su PC (procesador, tarjeta gráfica, memoria). Son las consolas más exigentes de emular.
- Wonderbook: el libro físico es imprescindible, ya que la cámara debe reconocerlo. Nuestras pruebas llegan hasta el momento en que el juego pide ese libro; todavía no hemos podido comprobar lo que sigue.
- Los juegos de PC de los años 4 a 7 solo aceptan mandos Xbox y compatibles: es un límite de los propios juegos.
