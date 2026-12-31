# Documentação técnica

[Français](../../docs/fr/technique.md) · [English](../../docs/en/technical.md) · [Italiano](../../docs/it/tecnica.md) · [Español](../../docs/es/tecnica.md) · [Deutsch](../../docs/de/technik.md) · **Português** · [Nederlands](../../docs/nl/technisch.md) · [Dansk](../../docs/da/teknik.md) · [Svenska](../../docs/sv/teknik.md) · [Polski](../../docs/pl/technika.md) · [Norsk](../../docs/no/teknikk.md) · [Русский](../../docs/ru/tehnika.md)

[← HP Enhanced Collection](../../README.pt.md)

## Visão geral

O launcher é uma janela Windows nativa que mostra a sua interface com o Microsoft Edge WebView2. Por trás trabalha um motor em Python, incorporado e isolado do resto do PC. Os dois comunicam por um canal privado do Windows: nenhuma porta de rede é aberta e nada é acessível do exterior.

Ao iniciar um jogo, o motor:

1. escolhe o emulador ou o motor de jogo adequado;
2. escreve as suas definições: resolução, formato de imagem, língua, comandos, jogos guardados;
3. inicia o jogo em ecrã inteiro e espera que se feche para voltar à interface.

| Plataforma | Programa utilizado | Versão |
|---|---|---|
| Windows, anos 1 a 3 | Os nossos motores de substituição | fornecidos com o launcher |
| Windows, anos 4 a 7 e extras | O jogo original | — |
| PlayStation 1 | GooseStation | 0.3, modificado |
| PlayStation 2 | PCSX2 | 2.8.2 |
| PlayStation 3 | RPCS3 | 0.0.43, modificado |
| PSP | PPSSPP, no RetroArch | última versão |
| Xbox | xemu | 0.8.139 |
| Xbox 360 | Xenia (xenia-kinect2) | 0.1.2, modificado |
| GameCube, Wii | Dolphin, no RetroArch | novembro de 2026, modificado |
| Game Boy Color, Game Boy Advance | mGBA, no RetroArch | última versão |
| DS | melonDS DS, no RetroArch | última versão |
| Telemóvel (Java) | FreeJ2ME-Plus, no RetroArch | dezembro de 2026, modificado |
| DVD bónus | VLC, Ruffle, Shockwave e QuickTime | 3.0.24 para o VLC, modificado |

As alterações estão descritas em [Fontes dos programas modificados](fontes.md).

## Os motores de substituição dos três primeiros jogos Windows

O Accio instala o jogo a partir da sua cópia e depois coloca os nossos motores no lugar dos programas originais. Estes são postos de parte, nunca apagados.

**Renderização.** Um mesmo núcleo gráfico DirectX 11 serve os três jogos. Fala diretamente com a placa gráfica, sem tradutor intermédio. Para os dois primeiros jogos, partiu do [renderizador Direct3D 9 de Chris Dohnal](https://www.cwdohnal.com/utglr/) para Unreal Tournament, por sua vez derivado do renderizador OpenGL de Daniel Vogel e da Epic Games; portámo-lo para DirectX 11 e ampliámo-lo.

| Melhoria | O que faz | Predefinição |
|---|---|---|
| Iluminação HD | Sombras de luz 4 vezes mais finas | Ativada |
| HDR | O olho habitua-se à luz | Ativada |
| Brilho | Halo das zonas luminosas | Ativada |
| Reflexos | Chãos polidos que refletem a cena | Ativada |
| Arredondamento | Personagens menos angulosas | Ativada |
| Sombreamento ambiente | Cantos e recantos escurecidos | Desativada (exigente) |
| Qualidade máxima | Imagem calculada em dupla definição | Desativada (exigente) |

Outros ganhos são permanentes: antisserrilhamento 8×, folhagem e cabelos suavizados, sombras dos cenários suavizadas, iluminação píxel a píxel, sombras projetadas, partículas que se fundem com o cenário, detalhe máximo a qualquer distância, memória de profundidade mais precisa.

**Cadência.** O jogo segue a frequência do ecrã sem que a sua velocidade mude. O primeiro jogo divide o tempo em pequenos passos: as armadilhas e os enigmas mantêm-se corretos mesmo num PC lento.

**Ecrã.** Ecrã inteiro sem margens, no ecrã e à frequência que escolher. O campo de visão é realmente alargado; a imagem não é esticada nem cortada. Os textos do terceiro jogo continuam legíveis em 4K.

**Defeitos de origem corrigidos.**

| Jogo | Defeito | Causa |
|---|---|---|
| Primeiro | Mrs. Norris presa contra a estante | O salto passava o móvel apenas por um triz; assim que falhava, caminhava contra ele sem parar |
| Primeiro | Feijão ou sapo de chocolate que, depois de apanhado, voa para longe em vez de voar para o topo do ecrã | À chegada, a distância era dividida por um tempo restante quase nulo |
| Primeiro e segundo | Chamas dos archotes demasiado rápidas ou imóveis num ecrã rápido | A idade das chamas, guardada no nível, é tão grande que o computador arredondava o tempo decorrido entre duas imagens |
| Segundo | Bloco Mágico que não cai da lareira, no nível do Goyle | Ao chegar à beira, o bloco esbarrava na aresta do chão sobre o qual deslizava; o motor tomava-a por uma parede |
| Segundo | Contador de segredos parado em 3 de 4 no nível que leva à Câmara | Duas alcovas abrem-se com Lumos, mas o marcador de uma estava desativado: nunca era contada |
| Segundo | Mira impossível depois de certas cenas, porque a câmara continuava presa | Uma definição da câmara que a cena deixava ativa; a mira partia então sempre do mesmo ponto |
| Terceiro | Contador da biblioteca que mostra passagens secretas inexistentes | Quatro marcadores dos jardins, copiados com o cenário da cena de abertura, eram contados |
| Terceiro | Contador das corridas de hipogrifo mal colocado num ecrã panorâmico | A sua altura era calculada a partir da largura do ecrã |
| Terceiro | Portas de Hogwarts que ficam fechadas quando o Harry se aproxima, sobretudo acima de 100 imagens por segundo | O motor anunciava o contacto um pouco cedo demais; o verdadeiro contacto, que vinha logo a seguir, era recusado pela porta |

## Jogos suportados a título experimental

Os emuladores oficiais ainda não declaram estes jogos jogáveis. Funcionam com as nossas versões modificadas.

| Jogo | Estado oficial | Na HP Enhanced Collection |
|---|---|---|
| Ano 7, partes 1 e 2 (PlayStation 3) | «Ingame»: o jogo arranca, mas não é considerado jogável | Jogáveis; a velocidade depende do PC |
| Wonderbook, os dois livros (PlayStation 3) | «Intro»: o jogo não passa da introdução | A instalação, a calibração, a câmara e o Move funcionam |
| Jogo Kinect (Xbox 360) | Kinect não suportado | Jogável do princípio ao fim com um Kinect verdadeiro |

Estado retirado da lista de compatibilidade do RPCS3 de novembro de 2026 e, para o Xenia, da sua versão oficial.

## As pastas

| Pasta | Conteúdo |
|---|---|
| Pasta de instalação | O launcher, os emuladores, as capas, os trailers |
| Pasta da coleção, escolhida por si | Os seus jogos, arrumados por plataforma |
| `Documents\Enhanced Collection Saves` | Todos os jogos guardados, por plataforma e depois por jogo |

O programa de instalação cria todas estas pastas. Desinstalar um jogo com o Depulso nunca apaga os respetivos jogos guardados, e desinstalar o launcher não toca nem nos seus jogos nem nos seus jogos guardados. Lembre-se de copiar esta pasta antes de mudar de PC: contém todo o seu progresso.

## O que o launcher descarrega

No primeiro arranque, vai buscar aos respetivos editores os programas que não tem o direito, ou motivo, de redistribuir. Quando o editor oferece uma versão fixa, a impressão SHA-256 do ficheiro está inscrita no launcher e qualquer ficheiro diferente é recusado.

| Componente | Site | Controlo |
|---|---|---|
| RetroArch 1.22.2 | buildbot.libretro.com | Impressão fixa |
| Núcleos mGBA, melonDS DS e PPSSPP, ficheiros de sistema do Dolphin | buildbot.libretro.com | Conteúdo do ficheiro comprimido |
| PCSX2 2.8.2, xemu 0.8.139, xemu-dashboard | github.com | Impressão fixa |
| Ambiente Java do FreeJ2ME-Plus 1.53 | github.com | Impressão fixa |
| VLC 3.0.24 | download.videolan.org | Impressão fixa |
| yt-dlp, Deno | github.com | Impressão publicada com o ficheiro |
| FFmpeg 9.1 | github.com | Impressão fixa |
| Shockwave Player 12.3, Xtra QuickTime 3 | macromedia.com (Adobe) | Impressão fixa |
| QuickTime 7.7.9 | apple.com | Impressão fixa |
| Visual C++ e DirectX 9 | download.microsoft.com | Assinatura da Microsoft |

Os trailers dos jogos vêm do YouTube e ficam no seu PC; o launcher não os redistribui.

O Shockwave e o QuickTime só servem para os conteúdos para PC dos DVD bónus. São extraídos para a pasta do launcher, sem serem instalados no Windows: nem o seu navegador nem os seus outros programas os veem.

## Formatos aceites

- **Cartuchos**: gba, gbc, gb, nds, ids, dsi
- **Discos**: iso, bin e cue, img e ccd, mdf e mds, nrg, chd, cso, zso, ciso, ecm, pbp
- **GameCube e Wii**: iso, gcm, rvz, wia, gcz, wbfs
- **Telemóvel**: jar
- **Ficheiros comprimidos**: zip, rar, 7z, incluindo em vários volumes
- **Jogos de PC em vários CD**: dê a imagem ou o ficheiro comprimido de qualquer um deles, os outros são encontrados na mesma pasta

O Accio identifica o jogo pelo conteúdo, nunca pelo nome do ficheiro, e depois compara a sua impressão com as bases Redump, No-Intro, JARchive ou GOG. Uma cópia de consola ausente destas bases pode ser aceite; é então assinalada como não certificada.

Um jogo de PC ausente destas bases é reconhecido pelos ficheiros que todas as suas edições têm em comum: mapas, músicas, texturas, cenários. O Accio diz então se está autenticado, quando todos esses ficheiros são os originais, ou modificado. As línguas são lidas no próprio disco: espanhol, italiano, português, inglês, francês, alemão, neerlandês, dinamarquês, sueco, polaco, norueguês ou russo, consoante a edição. As que o launcher não fala (checo, húngaro, coreano…) também são lidas: uma edição que não tem outra arranca na sua.

## Mods e pacotes de texturas

O Accio analisa o ficheiro de um mod antes de o instalar. Descobre a que jogo se destina, verifica que nada falta e pede o seu acordo. Os ficheiros do jogo original são conservados: o Depulso retira o mod e devolve o jogo ao estado anterior. Os programas de instalação contidos nos mods nunca são executados.

Os mods criados para os três primeiros jogos Windows funcionam na sua grande maioria: em 18 mods da comunidade examinados, 16 são jogáveis. Os outros dois precisam de ficheiros vindos de outros mods, ausentes do respetivo ficheiro comprimido.

## Privacidade

- Nenhuma conta, nenhuma publicidade, nenhuma estatística de utilização.
- O launcher não envia a lista dos seus jogos, nem os seus jogos guardados, nem qualquer informação sobre o seu PC.
- Só se liga à internet para as transferências descritas acima.
- O agente de leitura dos discos só fala com a sua rede local, e apenas quando o executa.
- O WebView2 é um componente do Windows: segue as definições de privacidade do seu sistema.

## Aviso do Windows no primeiro arranque

O programa não está assinado com um certificado pago. Por isso, o Windows pode mostrar «O Windows protegeu o seu PC». Antes de continuar, verifique se o ficheiro é o correto: a sua impressão SHA-256 consta da página de cada versão.

```powershell
Get-FileHash .\nome_do_ficheiro.exe -Algorithm SHA256
```

Se a impressão for diferente, não execute o ficheiro.

Se for idêntica, podem ocorrer três casos.

- **Aparece uma janela azul.** Clique em «Mais informações» e depois em «Executar mesmo assim».
- **O ficheiro desapareceu: o antivírus colocou-o em quarentena.** Depende do PC: nos nossos testes, aconteceu num de dois computadores. Abra «Segurança do Windows», depois «Histórico de proteção», escolha o ficheiro, restaure-o e verifique a sua impressão. Não é preciso desligar o antivírus nem excluir uma pasta inteira. Se o bloqueio voltar, comunique-nos o nome da ameaça apresentado.
- **O «Controlo Inteligente de Aplicações» (Smart App Control) recusa o programa.** Esta proteção do Windows 11, ativa apenas em alguns PC, bloqueia os programas não assinados que não conhece, e a Microsoft não prevê exceções para um único programa. Seria preciso desativá-la em todo o PC, em «Segurança do Windows», «Controlo de aplicações e do browser». Pense bem antes: consoante a versão do Windows, voltar a ativá-la pode exigir a reposição do PC. Se dá valor a esta proteção, mantenha-a e instale o launcher noutro computador.

## Limites conhecidos

- Todas as versões dos jogos de consola, seja qual for a região, deverão ser suportadas. Os jogos de PC ausentes das bases de referência são reconhecidos pelo seu conteúdo, e o launcher lê as suas línguas no disco.
- A secção de DVD está certificada para as edições originais francesas dos DVD bónus, mas não para as respetivas outras localizações.
- As ligações para os antigos sítios da internet estão desativadas. As demos dos videojogos da época não arrancam: estes jogos encontram-se em versão completa na coleção.
- Para Harry Potter e a Câmara dos Segredos no Windows, a versão de 64 bits de MetallicaFan212 e todos os mods associados infelizmente ainda não são suportados: a vontade existe, mas a ausência do respetivo código-fonte torna a tarefa tecnicamente complicada.
- Xbox, Xbox 360 e PlayStation 3: o resultado depende da potência do seu PC (processador, placa gráfica, memória). São as consolas mais exigentes de emular.
- Wonderbook: o livro físico é indispensável, pois a câmara tem de o reconhecer. Os nossos testes vão até ao momento em que o jogo pede esse livro; ainda não pudemos verificar o que se segue.
- Os jogos de PC dos anos 4 a 7 só aceitam comandos Xbox e compatíveis: é um limite dos próprios jogos.
