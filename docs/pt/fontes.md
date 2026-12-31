# Fontes dos programas modificados

[Français](../../docs/fr/sources.md) · [English](../../docs/en/sources.md) · [Italiano](../../docs/it/sorgenti.md) · [Español](../../docs/es/fuentes.md) · [Deutsch](../../docs/de/quellcode.md) · **Português** · [Nederlands](../../docs/nl/broncode.md) · [Dansk](../../docs/da/kildekode.md) · [Svenska](../../docs/sv/kallkod.md) · [Polski](../../docs/pl/zrodla.md) · [Norsk](../../docs/no/kildekode.md) · [Русский](../../docs/ru/ishodniki.md)

[← HP Enhanced Collection](../../README.pt.md)

Fornecemos a nossa própria versão de sete programas livres. Para cada um, esta página indica a versão original exata, as nossas alterações, a licença e a forma de reconstruir o programa.

Encontrará:

- na pasta [`sources`](../../sources): as nossas correções e os nossos scripts de compilação;
- na página [Versões](../../../../releases): as **fontes completas**, já corrigidas, um ficheiro comprimido por programa.

Os nossos acrescentos estão assinalados pela palavra `HPEC` no código. Os comentários estão em francês. Salvo indicação em contrário, nenhuma alteração é específica de um jogo: cada uma corrige um comportamento geral.

**Estas versões não comprometem os projetos originais.** Se um jogo tiver problemas na HP Enhanced Collection, comunique-o aqui e não a eles.

| Programa | Versão original | Licença | Pasta |
|---|---|---|---|
| GooseStation | [0.3, `a95d828`](https://github.com/ilyalissoboi/goosestation/tree/0.3) | GPL v3 | [`goosestation`](../../sources/goosestation) |
| RPCS3 | [0.0.43, `0ca5eb0`](https://github.com/RPCS3/rpcs3/tree/0ca5eb0efe50ec4e8aa07892ab86d57842246eb4) | GPL v2 | [`rpcs3`](../../sources/rpcs3) |
| Xenia | [xenia-kinect2, `2e7d070`](https://github.com/dsons/xenia-kinect2/tree/2e7d070725f3e2074976fcc944d5b047de9fa98a) | BSD de 3 cláusulas | [`xenia`](../../sources/xenia) |
| Núcleo Dolphin do RetroArch | [`e0f0bfe`](https://github.com/libretro/dolphin/tree/e0f0bfec5003270c6252a51d1eae6e6bbec6c3ed) | GPL v2 ou posterior | [`dolphin`](../../sources/dolphin) |
| Ruffle | [nightly-2026-11-22, `11e5b0b`](https://github.com/ruffle-rs/ruffle/tree/11e5b0be473d2a4adad1c6202ccf03ecb8093679) | MIT ou Apache 2.0 | [`ruffle`](../../sources/ruffle) |
| Módulo DVD do VLC | [VLC 3.0.24](https://download.videolan.org/pub/videolan/vlc/3.0.24/), libdvdnav 6.1.1, libdvdread 6.1.3 e libdvdcss 1.4.3 | GPL v2 ou posterior | [`module_dvd_vlc`](../../sources/module_dvd_vlc) |
| FreeJ2ME-Plus | [`281d1a5`](https://github.com/TASEmulators/freej2me-plus/tree/281d1a56bab9deafed88b233f34c45d2999b2406) | GPL v3 | [`freej2me`](../../sources/freej2me) |

## GooseStation (PlayStation 1)

Modificado de 30 de novembro a 10 de dezembro de 2026.

- **Pacotes de texturas HD**: procura muito mais rápida das imagens de substituição, páginas já compostas conservadas em memória, grandes fundos preparados no arranque, outras paletas da mesma imagem descodificadas em segundo plano. Os bloqueios de vários segundos desaparecem.
- **Cor verdadeira**: os efeitos que redesenham a imagem anterior mantêm a precisão da consola. Apanhar um objeto já não deixa rasto no ecrã.
- **Transparência**: um píxel HD opaco conserva a definição de semitransparência do jogo.
- **Leitor de CD**: sempre à velocidade da consola verdadeira. A leitura acelerada podia bloquear uma cena.
- **Comandos e teclado**: uma pressão muito breve já não se perde; cada pressão fica visível durante pelo menos quatro imagens da consola.
- **Visualização**: uma só imagem em espera no controlador gráfico, para reduzir o atraso entre o comando e o ecrã.
- **Mensagem de compatibilidade** oculta no arranque quando as mensagens estão desativadas.

**Reconstruir**: Visual Studio 2022 e Qt 6.12.0. Execute `construire_deps_allege.bat`, depois `construire_deps_fin.bat`, e compile `duckstation.sln` (projeto `duckstation-qt`, configuração `ReleaseLTCG`, plataforma `x64`).

## RPCS3 (PlayStation 3)

Modificado de 4 a 19 de dezembro de 2026. Cada correção pode ser desativada com a variável de ambiente indicada, para recuperar o comportamento original.

- **Relógio do jogo suspenso durante as compilações**: num PC modesto, os jogos julgavam a consola bloqueada e paravam (`HPEC_GEL_HORLOGE=0`).
- **Som**: reserva adaptada à velocidade do PC e thread prioritário (`HPEC_SON_DABORD=0`); memória conservada até ao fim do jogo, contra os bloqueios ao fechar (`HPEC_FERMETURE_SON=0`).
- **Trocas entre processadores**: ordem das mensagens fiel à consola (`HPEC_BOITE_SYNC=0`) e suspensão dos processadores SPU em espera (`HPEC_SOMMEIL_BOITE=0`).
- **Fecho**: o emulador já não bloqueia ao sair de um jogo.
- **Rede**: quando a rede da consola está desligada, nenhuma porta fica aberta para o exterior.
- **Rato**: acrescentados os bloqueios de sincronização em falta, contra uma falha.
- **Gravação de vídeo pelo jogo**: a duração gravada é correta.
- **PlayStation Eye**: ponte USB da câmara imitada (`HPEC_OV534=0`), câmara virtual sem webcam (`HPEC_CAMERA_VIRTUELLE=0`) e câmara verdadeira lida diretamente por WinUSB, o controlador genérico da Microsoft.
- **PlayStation Move**: comando virtual controlado pelo rato, com a sua esfera luminosa inserida na imagem (`HPEC_YCON_MOVE=0`, `HPEC_SPHERE_INCRUSTEE=0`), e Move verdadeiros ligados por Bluetooth.
- **Ferramentas de diagnóstico** desativadas por predefinição (`HPEC_DIAG=1`, `HPEC_ECHANTILLONS=1`), tal como um livro Wonderbook virtual experimental (`HPEC_LIVRE=1`).

A leitura da PlayStation Eye retoma as sequências do controlador `ov534` do Linux (GPL v2 ou posterior: Antonio Ospite, Jim Paris, Jean-François Moine, Mark Ferrell, Richard Kaswy, Max Thrun, Joseph Howse). O protocolo dos Move vem da PS Move API (BSD de 2 cláusulas: Thomas Perl e colaboradores).

**Reconstruir**: Visual Studio 2022, Qt 6.12.1 com Qt Multimedia, cabeçalhos Vulkan 1.4.341. Adapte o caminho `RACINE` no início dos scripts, execute `construire_llvm.bat` uma vez e depois `construire_rpcs3.bat livraison`.

## Xenia (Xbox 360 e Kinect)

Modificado de 2 a 7 de dezembro de 2026.

- **Jogos Kinect**: memória física disposta como na consola, avatares em falta corretamente assinalados, motor de inclinação da câmara realmente comandado, botão de calibração, posição real dos ficheiros do disco.
- **Placas gráficas modestas**: uma escrita Direct3D 12 que algumas placas recusam deixou de ser usada.
- **Língua e país** da consola reguláveis (`--user_language`, `--user_country`).
- **Semáforos**: os threads em espera são despertados como na consola (`hpec_reveil_apres_liberation`).
- **Teclado**: ativado por predefinição; pode ocupar o lugar de um jogador ao lado dos comandos (`hpec_place_du_clavier`).
- **Preparação dos gráficos**: conservada no disco de um arranque para o outro (`hpec_cache_pso`), com um ecrã de progresso. Um jogo que exigia 20 minutos de preparação em cada arranque deixa de a exigir depois do primeiro.
- **Ferramentas de diagnóstico** desativadas por predefinição.

A disposição da memória segue as medições publicadas por dcwestra no xenia-edge (BSD).

**Reconstruir**: Visual Studio 2022, CMake, Ninja e o SDK Vulkan. Execute `py xb_maison.py build --config=release` a partir da pasta que contém `source`, depois `tools\kinect_runtime\build.ps1` para a parte Kinect.

## Núcleo Dolphin do RetroArch (GameCube e Wii)

Modificado a 3 de dezembro de 2026.

- **Religação de um Wiimote**: quando um jogo larga um comando e depois volta a esperar por ele, basta premir um botão para o recuperar.
- **Desligar um Wiimote**: já não faz o emulador falhar.

**Reconstruir**: MSYS2 (mingw64) com GCC, CMake e Ninja. Execute `construire.ps1 -Configurer -LTO` e depois `construire.ps1 -LTO`.

## Ruffle (conteúdos Flash dos DVD bónus)

Modificado a 22 de novembro de 2026.

- **Clique num campo de texto inclinado**: o teste usa o verdadeiro retângulo do campo, como no Flash Player. Antes, o campo transbordava e roubava os cliques dos botões vizinhos.

**Reconstruir**: Rust estável com o destino `wasm32-unknown-unknown`, Node.js 24, binaryen 129 e wasm-bindgen 0.2.127. Execute `construire.sh`.

## Módulo DVD do VLC

Modificado de 22 de novembro a 19 de dezembro de 2026. Só um ficheiro do VLC é substituído: `libdvdnav_plugin.dll`.

- **Botões**: realçados também fora dos menus, onde se encontram os jogos dos DVD bónus.
- **Faixas**: o som e as subimagens escolhidos pelo disco são respeitados; as faixas ocultas só mostram as suas imagens forçadas.
- **Transições**: os vídeos vão até à última imagem, e as ruturas de relógio entre duas cenas já não provocam cortes.
- **Ecrãs fixos**: uma cena composta por uma só imagem seguida de música aparece de imediato.
- **Telecomando**: as setas deslocam a seleção sem avançar nem recuar o vídeo; «Voltar» regressa ao último menu.
- **Leitura direta** de uma imagem de disco, com correções aplicadas em memória (variável `HPEC_CORRECTIFS`): o disco original nunca é modificado.

**Reconstruir**: llvm-mingw 20261117 (variante msvcrt). Execute `batir_module.ps1`.

## FreeJ2ME-Plus (jogos Java para telemóvel)

Modificado a 28 de novembro e a 20 de dezembro de 2026.

- **Gerador de sons do telefone** (`device://tone`): ligado ao seu leitor. Antes, O Prisioneiro de Azkaban ficava bloqueado no ecrã de carregamento.
- **Espaços nos caminhos**: o núcleo inicia o Java com os parâmetros entre aspas. Antes, uma pasta como `Program Files` dava «Unable to access jarfile».

**Reconstruir**: aplique `correctif.patch` e depois execute `ant` (Apache Ant e um JDK 8) para o programa Java, e `make` em `src/libretro` (MinGW-w64) para o núcleo do RetroArch. Os ficheiros fornecidos são os oficiais, corrigidos por `correctif_freej2me.py` e `correctif_coeur.py`.

## As nossas próprias ferramentas

Estes programas são nossos. Acompanham o launcher e são publicados com a licença GPL v2 ou posterior, juntamente com os respetivos scripts de compilação.

| Ferramenta | Função |
|---|---|
| [`importateur_dvd`](../../sources/outils/importateur_dvd) | Copia um DVD bónus e prepara os seus conteúdos para PC. Contém a libdvdcss 1.4.3, não modificada. |
| [`agent_dvd`](../../sources/outils/agent_dvd) | Lê um disco noutro PC e envia-o pela rede local, apenas em leitura. Contém a libdvdcss 1.4.3, não modificada. |
| [`lecteur_dvdrom`](../../sources/outils/lecteur_dvdrom) | Mostra os conteúdos para PC dos DVD bónus: páginas originais, Shockwave, QuickTime e comando de voz. |
| [`lecteur_web`](../../sources/outils/lecteur_web) | Mostra as páginas Flash e o vídeo dos DVD bónus. |
| [`bt_manettes`](../../sources/outils/bt_manettes) | Emparelha por Bluetooth os comandos, os Wiimotes e os PlayStation Move, com base no Dolphin e na PS Move API. |
| [`pilotes`](../../sources/outils/pilotes) | Liga o Kinect e a PlayStation Eye ao WinUSB, o controlador genérico da Microsoft, e lê o estado dos comandos Bluetooth. |
| [`compat_pc`](../../sources/outils/compat_pc) | Faz funcionar os jogos de PC da época num Windows atual. |
| [`rar3`](../../sources/outils/rar3) | Descomprime os ficheiros RAR da versão 3. |
| [`ps3_rechiffrer`](../../sources/outils/ps3_rechiffrer) | Verifica a impressão de uma imagem de jogo PlayStation 3. |
| [`freej2me`](../../sources/outils/freej2me) | Corrige o FreeJ2ME-Plus: um jogo ficava bloqueado ao carregar. |

## Programas fornecidos sem alterações

Python, NumPy, Pillow, 7-Zip, Qt, LLVM e SDL são fornecidos tal como são, sob as respetivas licenças. Os endereços das suas fontes constam do launcher, em **Homenum Revelio**. Os outros emuladores são descarregados dos respetivos editores e não são redistribuídos.
