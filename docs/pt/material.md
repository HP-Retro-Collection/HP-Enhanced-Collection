# Material necessário

[Français](../../docs/fr/materiel.md) · [English](../../docs/en/hardware.md) · [Italiano](../../docs/it/hardware.md) · [Español](../../docs/es/hardware.md) · [Deutsch](../../docs/de/hardware.md) · **Português** · [Nederlands](../../docs/nl/hardware.md) · [Dansk](../../docs/da/hardware.md) · [Svenska](../../docs/sv/hardvara.md) · [Polski](../../docs/pl/sprzet.md) · [Norsk](../../docs/no/maskinvare.md) · [Русский](../../docs/ru/oborudovanie.md)

[← HP Enhanced Collection](../../README.pt.md)

## O computador

**Sistema: Windows 10 ou Windows 11, 64 bits.** O launcher é desenvolvido no Windows 11. Foi concebido para funcionar também no Windows 10, mas ainda não foi experimentado aí numa máquina real: os seus comentários são bem-vindos.

A potência necessária depende das consolas que quer jogar.

| Para jogar | Processador | Placa gráfica | Memória |
|---|---|---|---|
| PC, PlayStation 1, Game Boy Color, Game Boy Advance, DS, PSP, telemóvel, DVD bónus | 2 núcleos recentes (2016 ou posterior) | Gráfica integrada compatível com Direct3D 11 | 8 GB |
| PlayStation 2, GameCube, Wii | 4 núcleos, instruções AVX2 | Placa compatível com Vulkan ou Direct3D 12, 4 GB | 16 GB |
| Xbox, Xbox 360, PlayStation 3 | 6 núcleos ou mais | Placa dedicada, nível NVIDIA GTX 980 Ti ou superior | 16 GB |

São referências, não barreiras: o launcher não bloqueia nada. Vêm dos nossos testes e dos requisitos publicados pelos emuladores ([PCSX2](https://pcsx2.net/docs/setup/requirements/), [RPCS3](https://rpcs3.net/quickstart), [Xenia](https://github.com/xenia-canary/xenia-canary/wiki/Quickstart)). A maioria dos nossos testes decorreu num portátil modesto de 2 núcleos, com gráfica integrada e 12 GB de memória: baixar a resolução no separador «Imagem» basta muitas vezes para recuperar a fluidez.

- **Espaço em disco**: cerca de 5 GB para o launcher e os seus componentes. A coleção completa ocupa cerca de 300 GB; pode estar noutro disco.
- **Ligação à internet**: necessária no primeiro arranque e depois para os trailers dos jogos. A partir daí, joga-se tudo sem ligação.
- **Ecrã**: até 4K.

## Os seus jogos

| Suporte | Como o instalar |
|---|---|
| Jogos PlayStation 1 e PlayStation 2, DVD bónus | Diretamente de um leitor de CD/DVD, ou de uma cópia |
| Todos os outros jogos | A partir de uma cópia do seu exemplar: imagem de disco, ROM ou ficheiro zip, rar ou 7z |

O seu PC não tem leitor? Outro computador da mesma rede local pode ler o disco por ele: o Accio coloca no ambiente de trabalho um pequeno programa para copiar para lá. Só faz leituras.

Todas as versões dos jogos de consola, seja qual for a região, deverão ser suportadas. Os jogos de PC ausentes das bases de referência são reconhecidos pelo seu conteúdo, e o launcher lê as suas línguas no disco.

A secção de DVD está certificada para as edições originais francesas dos DVD bónus, mas não para as respetivas outras localizações.

## Os ficheiros de sistema a fornecer

O launcher não fornece nenhuma BIOS nem indica onde a encontrar: provêm da sua própria consola.

| Consola | Ficheiro | Necessário? |
|---|---|---|
| PlayStation 1 | ficheiro scph5500, scph5501 ou scph5502 (.bin) | Indispensável |
| PlayStation 2 | ficheiro BIOS da sua consola (.bin) | Indispensável |
| Xbox | dois ficheiros: mcpx_1.0.bin e a BIOS flash (Complex 4627) | Indispensável |
| PlayStation 3 | ficheiro PS3UPDAT.PUP (site oficial da Sony) | Indispensável; descarregável gratuitamente na [Sony](https://www.playstation.com/support/hardware/ps3/system-software/) |

As outras consolas não pedem nenhum ficheiro.

## Comandos

Jogos de PC dos anos 1 a 3: todos os comandos são aceites. Jogos de PC dos anos 4 a 7 (ambas as partes): só os comandos Xbox (e compatíveis com Xbox) são suportados.

Comandos GameCube originais: ligue-os com um adaptador USB (tipo Mayflash) em modo PC e depois instale-os com Accio Comandos. O modo Wii U do adaptador não é suportado.

Os jogos de consola aceitam todos os comandos reconhecidos pelo Windows. Instale o seu com o **Accio Comandos**: o launcher memoriza os botões e usa-os depois em todos os jogos.

## Wii: Wiimote e Nunchuk

Jogos Wii: apenas com Wiimotes verdadeiros (emparelhados por Bluetooth ou através de uma DolphinBar), com o respetivo Nunchuk quando o jogo o pede.

Há duas formas de os ligar:

- pelo **Bluetooth** do PC, com o **Accio Wiimote**, que trata do emparelhamento;
- através de uma **Mayflash DolphinBar**. A DolphinBar tem de estar ligada e no modo 4, exclusivamente: é ela que comunica diretamente com o Dolphin.

O ponteiro precisa de duas fontes de luz infravermelha perto do ecrã. A DolphinBar contém as suas; com Bluetooth direto, acrescente uma barra de infravermelhos USB, ou duas velas.

## Xbox 360: Kinect

Harry Potter para Kinect (Xbox 360): é indispensável um Kinect verdadeiro — Kinect da Xbox 360 com o seu transformador, ou Kinect da Xbox One / para Windows com o seu adaptador USB. Uma webcam não o pode substituir.

O **Accio Kinect** instala o controlador, de uma vez por todas.

## PlayStation 3: Wonderbook

Wonderbook (PlayStation 3): o comando PlayStation Move e a câmara PlayStation Eye podem ser imitados com o rato e uma webcam, mas recomenda-se o material verdadeiro. São também precisos os livros Wonderbook físicos do jogo: a câmara filma-os para dar vida à história.

- O **Accio PlayStation Eye** instala a câmara, de uma vez por todas.
- O **Accio Move** associa o comando ao Bluetooth do PC. O cabo USB serve para o associar e carregar; depois joga-se sem fios.
- O livro físico continua a ser indispensável: nenhum programa o pode substituir.
