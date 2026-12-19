# Handoff de Especial e Runway — edição americana

## FINALE, 21/11/2026

O quadro 486 e a área do jogo apresentada pelo GDI coincidiram com o Saturn nas fitas curta e deslocada. A janela 443–496 teve 54 quadros RGB idênticos por fita, incluindo a sustentada. Nas três fitas completas, 7008 de 7.440 quadros coincidiram integralmente. A contagem anterior era 6852. Nenhum quadro antes idêntico perdeu a paridade. Permanecem diferenças fora dessa janela. [Comparação por quadro](../build-chatgpt/evidence/full-rgb.csv) · [Prancha do quadro 486](../build-chatgpt/evidence/486.png)

| Fita | Idênticos antes | Idênticos depois | Pixels divergentes no 486 | Vitória | Pedido do filme | Filme visível |
|---|---:|---:|---:|---:|---:|---:|
| Sustentada | 2284 | 2336 | 0 | 2064 | 2127 | 2286 |
| Curta | 2290 | 2342 | 0 | 2060 | 2123 | 2282 |
| Deslocada | 2278 | 2330 | 0 | 2062 | 2125 | 2284 |

O Ymir 0.4.1 carregou o disco 2 e o mesmo estado de seleção em três execuções independentes. O SHA-256 do estado é `df644123c8c744f36a28818ba985f84c60bab65b4377c7322a55615bad88552a`. O primeiro comando da fita entra no VBlank absoluto 557. O núcleo funcionou sem dispositivo de áudio. O comparador conferiu cada máscara física e todos os 48 impactos contra a troca dos bits do anel. [Hashes das fitas, eventos, estados e quadros](../build-chatgpt/evidence/full-rgb.json)

`CFace` usa a vtable `0x28E154` e a animação `0x2818BC`. O callback em FireBolt na direção norte leva a SetAnim em `0x28DB74`. O objeto apareceu no passe físico 442. As cinco folhas entre `0x2817C4` e `0x2818A4` somam 52 quadros apresentados. No 486, o comando 73 da VDP1 usou a paleta `0x8100` e uma textura de 32 × 35 na origem (147, 23). A composição deu peso 31/32 à cor da face e 1/32 ao fundo. Com o nó na lista e seu desenho desativado, as divergências caíram de 648 para 636 na curta e na deslocada. Os 12 pixels recuperados são o cruzamento das articulações 22 e 10. O desenho do nó recuperou os outros 636. [Contraprova do renderizador](../build-chatgpt/actor/order-control.csv) · [Textura e cobertura](../build-chatgpt/evidence/cause486.json) · [Revisão do Antigravity Gemini](../build-chatgpt/evidence/gemini-review.txt)

Para repetir, definir `$env:MB_MUTE='1'` na raiz e executar `python build-chatgpt/evidence/replay.py ymir short holdout steady`, em seguida `python build-chatgpt/evidence/replay.py release short holdout steady` e `python build-chatgpt/evidence/compare-finale.py`. O replay do port passa `--mute`, lê as fitas de `tests/fixtures` e grava imagens em escala 1. Os dois hashes novos de referência vêm do RGB original em P6.

## Identidade dos overlays

Os 11 overlays abaixo foram extraídos nesta rodada dos CUE/BIN. Todos os hashes conferiram com `manifest/versions.txt`. Os mapas de ligação no disco 1 indicam a base `0x00232000`. A pasta privada contém os dados extraídos e as listas de símbolos, eventos e construtores. [Identidade, LBA e tamanho](../build-chatgpt/evidence/overlays.csv) · [Construtores](../build-chatgpt/evidence/layouts.csv) · [Eventos](../build-chatgpt/evidence/events.csv)

| Fase | Disco | SHA-256 de 03CODE |
|---|---:|---|
| 07GUITAR | 1 | `ef567508e6b7b6988177c068853cca150735f51c52d73a59f014598eb0ed8e3a` |
| 14DRUM | 1 | `a0d40d03eee16f6d119c553c4f8857df555f7cd62d3ce98a9651cd594f7b515d` |
| 16BIGBNS | 1 | `ce9fcd3d430487142ece55a89ee23932f2510bfe3b1c33b79655b04aaf145993` |
| 25GENRM | 2 | `670ad213889949d2cfe51777d4d5800ca203be0ebee2c74648322f53cf951c01` |
| 11LOGS | 1 | `6a14ae591f9e4adc92f8accc20de7092bce924151460f2a50260734be3b8acc5` |
| 18RIDE | 2 | `10725ba33fa0d9a24e9ef9c8aa2531514d06d4a6e2302366e575e1690ca0cf8b` |
| 20ICE1 | 2 | `2e60302a51da27b76b0eb5d0f041df74fdfe4bb22726f3130e074fd7466c29dc` |
| 21ICE2 | 2 | `f343894aac96114199fc0716e34b4ca05210e55cd53d10657fb26417aaa81a99` |
| 23MOAT | 2 | `a66291ea2c05bf6a1146fa16fa73db71c637999f24e736a6c47dd4c5d9e9e12a` |
| 24STAING | 2 | `75f22dc9c9f04486d150025786467ed06afce43c134ae0a1740af5b39d4ea31d` |
| 27FINALE | 2 | `19962c17f9ca3c467b05229956e98058df72d05bf083e6c30006a05f8f59528b` |

Os binários e as capturas em `build-chatgpt` são evidência local. O gestor consolida este documento no histórico geral.

## Mecânicas e comparação direta com o Saturn

As sondas usam o carregador original, selecionando apenas o número da fase no ponto de entrada de `LoadFirstLevel` (`0x20B95C`). O disco 1 passa pelo IPL com o SMPC do perfil americano. A sonda confirma a assinatura do overlay carregado, registra a entrada no cérebro do ator e entrega as máscaras ao controle físico por VBlank. As fitas positivas têm uma margem final de controle solto para identificar chamadas tardias de término. O resultado corresponde a R4 na chamada do original. [Sonda Ymir](../build-chatgpt/evidence/courses.cpp) · [Comparador de fita](../build-chatgpt/evidence/measure.py)

| Fase | Mecânica recuperada do disco |
|---|---|
| GUITAR | A tabela de sequências pertence ao sequenciador. A seleção de riff lê seis `LickStruct` em `0x283BC0`. `StartLick` entra em `0x2611A0`. O SH-2 consulta a posição do CD, a máscara dos botões e a energia. A animação de fim começa em `0x261548`; 180 atualizações separam o início da animação de `EndLevel(0)` em `0x26200C`. |
| DRUM | Há 1.197 registros a partir de `0x26B58C`, agrupados em 933 instantes distintos. `CheckJoy` em `0x24897C` usa a direção sustentada e as máscaras em `0x26B574`. Os dois cursores antecipam e julgam o grupo. |
| BIGBNS | A lista em `0x27168C` contém seis ondas de 16, 20, 29, 26, 25 e 24 bumpers, totalizando 140, e uma peça por onda. A primeira tem os 16 objetos originalmente identificados. A coleta da sexta peça leva ao ramo de fim em `0x25E958`. |
| GENRM | Energia inicial `0x8000`. Contato azul concede `0xF00`, vermelho tira `0xA00`. Acima de `0x16666` o original habilita a cabeça azul. O contato posterior com `CBluMov` é o evento de vitória. |
| LOGS | Os 152 registros em `0x2DBB80` incluem eventos sonoros. A máscara de colisão acompanha o tronco desenhado no PAN. `EvalSuccess` em `0x2BB6F0` testa a posição e a configuração corporal após o registro 2856. |
| RIDE | `CCurrent` controla os trechos e as colisões com a parede. `EndLevelBrain` em `0x23F320` verifica a forma do corpo e o avanço do PAN além de 2395. |
| ICE1 e ICE2 | ICE1 possui 64 `CIceBlock`. Vinte e quatro têm rota, quarenta têm ponteiro de rota nulo. Sete dos 24 começam a se mover depois que Bones pousa neles. As listas de fissura contêm respectivamente 86 e 43 trajetórias. No Ymir a coordenada Z de Bones no quadro 60 é −0x11999 em ICE1 e +0x11999 em ICE2. |
| MOAT | O disco fornece Sparky, nove alvos de trajetória e duas porcas. A libertação passa por `CSparky::Breakout` em `0x2B1050` e pelo fim da fase em `0x2AE984`. |
| STAING | `PlayTriggerList` em `0x261094` despacha 133 registros a partir de `0x27D8D4`. Há dois no registro PAN 594. A primeira máscara de fim aparece no 2520. Após `Delay(30)`, o ator chama `EndLevel(0)`. |

[Extração das quatro fases especiais](../build-chatgpt/especial/stage-evidence.json) · [Descompilação e resultados PAN](../build-chatgpt/pan/report.md)

### Replays das fases

Os ensaios abaixo identificam a versão da fita por hash completo no JSON de cada linha. Quando a fase termina antes do último comando, o comparador confere o prefixo consumido. Um horizonte de observação esgotado deixa o resultado em aberto.

| Fase e fita | Amostras da fita | Recebidas no Saturn, incluindo margem | Tick terminal | R4 |
|---|---:|---:|---:|---:|
| [07GUITAR / neutral-course](../build-chatgpt/evidence/saturn/07GUITAR/neutral-course/summary.json) | 1715 | 1715 | — | — |
| [07GUITAR / right-course](../build-chatgpt/evidence/saturn/07GUITAR/right-course/summary.json) | 1715 | 1715 | — | — |
| [07GUITAR / score2](../build-chatgpt/evidence/saturn/07GUITAR/score2/summary.json) | 1908 | 1726 | 1715 | 0 |
| [11LOGS / cache-positive](../build-chatgpt/evidence/saturn/11LOGS/cache-positive/summary.json) | 11493 | 2107 | 2096 | 1 |
| [11LOGS / cache1](../build-chatgpt/evidence/saturn/11LOGS/cache1/summary.json) | 1000 | 1000 | — | — |
| [11LOGS / cold1](../build-chatgpt/evidence/saturn/11LOGS/cold1/summary.json) | 1000 | 1000 | — | — |
| [11LOGS / course1](../build-chatgpt/evidence/saturn/11LOGS/course1/summary.json) | 11493 | 11793 | — | — |
| [11LOGS / pilot1](../build-chatgpt/evidence/saturn/11LOGS/pilot1/summary.json) | 2591 | 2591 | 2580 | 1 |
| [11LOGS / shift-330](../build-chatgpt/evidence/saturn/11LOGS/shift-330/summary.json) | 12123 | 2024 | 2013 | 1 |
| [11LOGS / slave1](../build-chatgpt/evidence/saturn/11LOGS/slave1/summary.json) | 1000 | 1000 | — | — |
| [14DRUM / score2](../build-chatgpt/evidence/saturn/14DRUM/score2/summary.json) | 9084 | 9095 | 9084 | 0 |
| [16BIGBNS / head-control1](../build-chatgpt/evidence/saturn/16BIGBNS/head-control1/summary.json) | 5508 | 5508 | 5497 | 0 |
| [16BIGBNS / joints200](../build-chatgpt/evidence/saturn/16BIGBNS/joints200/summary.json) | 200 | 200 | — | — |
| [16BIGBNS / wave2](../build-chatgpt/evidence/saturn/16BIGBNS/wave2/summary.json) | 2729 | 442 | 431 | 1 |
| [16BIGBNS / wave3](../build-chatgpt/evidence/saturn/16BIGBNS/wave3/summary.json) | 3479 | 573 | 562 | 1 |
| [18RIDE / current1](../build-chatgpt/evidence/saturn/18RIDE/current1/summary.json) | 9584 | 2731 | 2720 | 1 |
| [18RIDE / current2](../build-chatgpt/evidence/saturn/18RIDE/current2/summary.json) | 9584 | 9594 | 9583 | 1 |
| [18RIDE / dual-attract](../build-chatgpt/evidence/saturn/18RIDE/dual-attract/summary.json) | 9594 | 7709 | 7698 | 1 |
| [18RIDE / dual1](../build-chatgpt/evidence/saturn/18RIDE/dual1/summary.json) | 9594 | 9594 | 9583 | 1 |
| [18RIDE / pilot1](../build-chatgpt/evidence/saturn/18RIDE/pilot1/summary.json) | 9594 | 9594 | 9583 | 0 |
| [18RIDE / swim900](../build-chatgpt/evidence/saturn/18RIDE/swim900/summary.json) | 900 | 900 | — | — |
| [20ICE1 / cachePilot](../build-chatgpt/evidence/saturn/20ICE1/cachePilot/summary.json) | 945 | 945 | 934 | 1 |
| [20ICE1 / floePilot](../build-chatgpt/evidence/saturn/20ICE1/floePilot/summary.json) | 926 | 926 | 915 | 1 |
| [20ICE1 / friction2](../build-chatgpt/evidence/saturn/20ICE1/friction2/summary.json) | 4138 | 1006 | 995 | 1 |
| [20ICE1 / pilot1](../build-chatgpt/evidence/saturn/20ICE1/pilot1/summary.json) | 8000 | 8000 | — | — |
| [20ICE1 / pilot2](../build-chatgpt/evidence/saturn/20ICE1/pilot2/summary.json) | 8000 | 8000 | — | — |
| [20ICE1 / right-300](../build-chatgpt/evidence/saturn/20ICE1/right-300/summary.json) | 300 | 300 | — | — |
| [20ICE1 / route1](../build-chatgpt/evidence/saturn/20ICE1/route1/summary.json) | 3438 | 999 | 988 | 1 |
| [21ICE2 / friction2](../build-chatgpt/evidence/saturn/21ICE2/friction2/summary.json) | 530 | 830 | — | — |
| [21ICE2 / neutral-course](../build-chatgpt/evidence/saturn/21ICE2/neutral-course/summary.json) | 581 | 581 | — | — |
| [21ICE2 / pilot1](../build-chatgpt/evidence/saturn/21ICE2/pilot1/summary.json) | 592 | 592 | 581 | 0 |
| [21ICE2 / polled](../build-chatgpt/evidence/saturn/21ICE2/polled/summary.json) | 592 | 592 | 581 | 0 |
| [21ICE2 / right-course](../build-chatgpt/evidence/saturn/21ICE2/right-course/summary.json) | 581 | 581 | — | — |
| [21ICE2 / route1](../build-chatgpt/evidence/saturn/21ICE2/route1/summary.json) | 368 | 668 | — | — |
| [21ICE2 / up-300](../build-chatgpt/evidence/saturn/21ICE2/up-300/summary.json) | 300 | 300 | — | — |
| [23MOAT / buttons](../build-chatgpt/evidence/saturn/23MOAT/buttons/summary.json) | 360 | 360 | — | — |
| [23MOAT / pilot1](../build-chatgpt/evidence/saturn/23MOAT/pilot1/summary.json) | 513 | 513 | 502 | 1 |
| [23MOAT / pilot2](../build-chatgpt/evidence/saturn/23MOAT/pilot2/summary.json) | 1012 | 1012 | 1001 | 1 |
| [23MOAT / pilot3](../build-chatgpt/evidence/saturn/23MOAT/pilot3/summary.json) | 991 | 991 | 980 | 1 |
| [23MOAT / pilot4](../build-chatgpt/evidence/saturn/23MOAT/pilot4/summary.json) | 2224 | 2224 | 2213 | 1 |
| [23MOAT / rescue1](../build-chatgpt/evidence/saturn/23MOAT/rescue1/summary.json) | 2304 | 2604 | — | — |
| [23MOAT / rescue2](../build-chatgpt/evidence/saturn/23MOAT/rescue2/summary.json) | 2800 | 2290 | 2279 | 1 |
| [24STAING / course1](../build-chatgpt/evidence/saturn/24STAING/course1/summary.json) | 10110 | 7025 | 7014 | 1 |
| [24STAING / hands505](../build-chatgpt/evidence/saturn/24STAING/hands505/summary.json) | 505 | 505 | — | — |
| [25GENRM / blue2](../build-chatgpt/evidence/saturn/25GENRM/blue2/summary.json) | 2108 | 1851 | 1840 | 1 |
| [25GENRM / fire1](../build-chatgpt/evidence/saturn/25GENRM/fire1/summary.json) | 2108 | 2108 | — | — |
| [25GENRM / plasma-control1](../build-chatgpt/evidence/saturn/25GENRM/plasma-control1/summary.json) | 9310 | 9310 | 9299 | 0 |

## Verificação nativa e comparação das rotas

Cada arquivo `recorded.csv` registra o estado físico dos botões por VBlank no original. O controlador de referência consulta coordenadas para decidir os botões. Durante o jogo, ele escreve somente no controle. As fitas fixas são reproduzidas nos dois lados e os prefixos consumidos são verificados. `R4=0` no SH-2 indica vitória. No enum do port a vitória tem o valor 1.

| Fase | O que a comparação demonstra |
|---|---|
| GUITAR | Mesma fita de 62 acertos. A energia coincide em todas as 1.715 amostras e ambos vencem no tick 1.715. |
| DRUM | Mesmo julgamento dos 933 grupos e mesma energia em todos os 9.084 ticks até a vitória. |
| BIGBNS | A fita de derrota `wave2` coincide em 431 pares X/Y e nas quatro quedas. A fita `head-control1` vence nos dois no tick 5.497, com 36 rebotes e seis peças, após a correção em `0x25EFA4`. O traço registra 5.463 de 5.497 posições X/Y iguais. |
| GENRM | A fita `plasma-control1` vence no Saturn no tick 9.299. Uma compilação anterior venceu cedo, no 5.046. Depois da correção do tiro, a medição primária terminou as 9.310 entradas com 36 coletas, energia 73.728 e a fase nativa ainda ativa. O volume corporal usa oito juntas. |
| LOGS | O port atravessa os 152 registros. Com o cache SH-2 do Ymir desligado, o mestre espera a descompressão em `0x2A838C` e o slave em `0x2A7814`. Com a opção oficial ligada, PAN chega ao registro 1 no tick 334. Na fita `cache-positive` o original sofre três impactos de 0xF600 e perde no 2.096 (PAN 441). Deslocar a fita em 330 VBlanks também termina em derrota. |
| RIDE | A primeira fita corrigida chega a PAN 2396 nos dois. A fita `pilot1` vence no original no tick 9.583. O port reproduziu a vitória no tick 9.583 e PAN 2.396, reaplicando o arquivo físico inteiro. Ainda houve 12 golpes no port contra 3 no Saturn e energia final de 105.472 contra 131.072. As bolhas originais em 0x23E93C devolvem 0x3200 de energia por contato. |
| ICE1 | A fita `friction2` vence no port e perde no Saturn no tick 995. Com o cache SH-2 desligado, a segunda navegação parou de ler o controle após 458 consultas. Com o cache ligado, PAN e controle voltaram a avançar. As fitas `cachePilot` e `floePilot` terminaram em derrota no original nos ticks 934 e 915. |
| ICE2 | O quadro neutro 60 coincide em 71.680 pixels RGB (320×224). Na fita `pilot1` o original vence no 581. A mesma fita física consolidada vence no port no tick 579 e no Saturn no retrace 581. O Saturn não avançou a lógica em dois retraces. Ao alinhar só as 579 atualizações de jogo realmente executadas, os dois componentes de posição coincidem em todas. No ensaio físico, o quadro 60 em movimento também tem 0 pixels RGB diferentes; o 151 tem 195 e o 300 tem 2.306. |
| MOAT | O port exige as duas porcas e a libertação de Sparky. A fita `rescue2` recebe o quinto impacto e perde no original no tick 2.279. Na fita `pilot4`, o original sacode a porca duas vezes e perde sem soltá-la. |
| STAING | A fita `course1` termina em derrota no Saturn no 7.014 e no port no 5.395. A busca por trechos produziu outra fita. Ao executá-la desde a entrada, o Saturn registrou derrota no tick 6.235. Os pontos em `0x27C858`, `0x27CCF0` e `0x27D188` correspondem ao quadril e aos pés. As mãos controlam a suspensão de Bones. |

[Trajetórias e energia dos especiais](../build-chatgpt/especial/same-input.json) · [Pranchas dos dez percursos](../build-chatgpt/evidence/plates/overview.png) · [Registro dos CPUs de LOGS](../build-chatgpt/evidence/saturn/11LOGS/slave1/cpus.csv) · [Replay linear de STAING](../build-chatgpt/evidence/saturn/24STAING/search1-linear/summary.json)

As pranchas associam cada imagem ao tick da fita e ao quadro de apresentação de origem em `run.txt`. A inspeção mostra diferenças de composição, HUD e sprites em várias fases. Em DRUM e LOGS, inclusive, a referência ainda apresenta a abertura nas primeiras amostras. As diferenças RGB dessas imagens incluem a apresentação e a lógica de jogo.

### Compilação e testes

Em 22/11/2026, as duas builds privadas foram recompiladas sem avisos. As suítes completas foram executadas com `MB_MUTE=1` e exclusão de `test_movie_audio`. Ambas aprovaram `test_runway_skel`, os três replays de FINALE e `test_fmv_all`.

| Build | Aprovados | Falhas | Duração |
|---|---:|---:|---:|
| Clang 22.1.8 Debug | 53/58 | 5 | 99,89 s |
| MSVC 19.44.35228.0 x64 Release `/MT` | 55/60 | 5 | 51,66 s |

[Compilação Debug](../build-chatgpt/evidence/homologacao-Debug-build.log) · [CTest Debug](../build-chatgpt/evidence/homologacao-Debug-ctest.log) · [Compilação Release](../build-chatgpt/evidence/homologacao-Release-build.log) · [CTest Release](../build-chatgpt/evidence/homologacao-Release-ctest.log)

As cinco falhas foram as mesmas nas duas builds. Todas se repetiram no reteste executado em série no Release. [Reteste](../build-chatgpt/evidence/homologacao-Release-reteste.log)

- `test_full_campaign`, `test_fmv_transition` e `test_sidescrl_phase` esgotaram o limite com o controle automático em VALLEY, em x=6300 e y=112, com energia cheia. O teste de transição terminou ainda na campanha, antes de exercitar a transição esperada.
- `test_runway_phase` falhou na condição de encerramento de STAING com PAN ≥ 2520. A execução direta da estática, com o mesmo gerador de entradas da fase, registrou derrota com PAN 1638, oito impactos de vidro e oito impactos vermelhos. [Saída de STAING](../build-chatgpt/evidence/homologacao-STAING-autoplay.log)
- `test_rhythm_enemies` parou na asserção `e.count == 2u` de MAUSO. O caso testa a inicialização genérica, enquanto a fase carrega os inimigos pelo fluxo próprio.

O executável Release x64 `/MT` dessa primeira rodada tinha 1.513.472 bytes e SHA-256 `461f86d6804e43fe8d0b23f458ad90357873eb977a4e10b7d1ab65ccb109a94e`. A inspeção com `dumpbin /headers /dependents` confirmou os imports diretos `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`. `test_static_imports` passou. [Dumpbin e hash históricos](../build-chatgpt/evidence/homologacao-Release-imports.log)

Comandos da rodada a partir da raiz do repositório

~~~powershell
$env:MB_MUTE='1'
& build-chatgpt/evidence/build.cmd Debug
& build-chatgpt/evidence/build.cmd Release
ctest --test-dir build-chatgpt/debug -C Debug --parallel 3 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-chatgpt/release-static -C Release --parallel 3 -E '^test_movie_audio$' --output-on-failure
Get-FileHash build-chatgpt/release-static/mrbones.exe -Algorithm SHA256
~~~

### Revalidação após as correções de VALLEY, STAING e MAUSO

- VALLEY passou no teste da fase em 4.578 atualizações nas duas builds com a revisão de rolagem lateral integrada. A rota da campanha passou a usar a largura da fase quando ela excede o limite padrão de atualizações. Na revisão anterior, a rota chegou à vitória em 6.340 atualizações. [Sonda da revisão anterior](../build-chatgpt/valley-qa/prelim.log)
- STAING passou em `test_runway_phase` após o piloto replanejar mais cedo e aumentar a margem de previsão para obstáculos vermelhos. O ensaio isolado venceu em PAN 2527 no tick 10.110, com 12 impactos de vidro, dois impactos vermelhos, 128 recompensas e 18.432 de energia. [Traço do piloto](../build-chatgpt/staing-qa/tuned-run.log)
- MAUSO passou em `test_rhythm_enemies`. O teste assegura que a inicialização genérica comece sem inimigos e usa o mesmo criador de assemblers que a fase para testar dano e orientação.

As três falhas restantes são reproduzíveis em BAT2. `test_full_campaign` e `test_fmv_transition` passam por VALLEY e param perto da saída de BAT2. `test_sidescrl_phase` passa por VALLEY e BAT1 e falha na primeira transição de configuração de BAT2. A sonda registra um golpe no tick 11, antes da primeira coleta, que muda o corpo de `0x2D89B0` para `0x2D8AA8`. A busca restrita de controles de abertura não evitou esse primeiro golpe em BAT2. BAT3 também apresentou perda de peça antes da primeira coleta na sonda independente. [Contatos de abertura](../build-chatgpt/staing-qa/bat-opening-trace.log) · [Busca BAT2](../build-chatgpt/staing-qa/bat-probe-log.txt) · [Busca BAT3](../build-chatgpt/staing-qa/bat3-probe-log.txt)

A estática dessa revalidação tinha 1.514.496 bytes e SHA-256 `20c9a9f8ce5a2b7e9ad811fa1890d709e195aab7dfd59045f1b6be28023c4048`. O `dumpbin` e `test_static_imports` confirmaram PE x64 e os imports diretos `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`. [Hash e imports históricos](../build-chatgpt/evidence/correcao-revalidacao-Release-imports.log)

As duas builds foram recompiladas sem avisos. O CTest foi executado com `MB_MUTE=1` e `test_movie_audio` excluído.

- Clang Debug passou em **55/58**. [Compilação Debug](../build-chatgpt/evidence/correcao-revalidacao-Debug-build.log) · [CTest Debug](../build-chatgpt/evidence/correcao-revalidacao-Debug-ctest.log)
- MSVC Release x64 `/MT` passou em **57/60**. [Compilação Release](../build-chatgpt/evidence/correcao-revalidacao-Release-build.log) · [CTest Release](../build-chatgpt/evidence/correcao-revalidacao-Release-ctest.log)

### Colisão e piloto de BAT2 e BAT3

Nos dois percursos, o teste de dano usa a caixa da configuração corporal e o volume do inimigo no mesmo sistema de coordenadas. O volume do zumbi parte do piso na própria coluna e do torso do sprite ancorado pelos pés. O alcance horizontal de 8 px vem da rotina de aproximação do zumbi. O volume do morcego usa a posição do voo, a escala de desenho e a altura da câmera. A reação ao dano continua a poder soltar uma peça desde o início da fase.

| Fase | Mudanças de configuração | Vitória | Quadros pendurado | Quadros subindo | Impactos |
|---|---|---:|---:|---:|---:|
| BAT2 | `0x2D84D8` no tick 646, `0x2D83E0` no 833 | 1.033 | 89 | 90 | 0 |
| BAT3 | `0x2DA458` no tick 24, `0x2DA170` no 136 | 1.848 | 9 | 19 | 0 |

BAT3 passou a usar entradas que aproveitam os apoios de escalada. A sequência integrada reproduz as 1.848 máscaras da fita nativa validada. SHA-256 da fita `868136216d7dcdfd06165a388d335b9ebbbb890c73e15552b31e993cb286542b`. O teste isolado executou as asserções de configuração, pausa durante a escalada e contato com a saída das duas fases. Na contraprova com a abertura antiga, o impacto no tick 17 ainda muda o corpo de `0x2DA550` para `0x2DA648`. [Fita de BAT3](../build-chatgpt/bat-route-qa/real-coarse-6020.csv) · [Asserções isoladas](../build-chatgpt/bat-collision-qa/test-batwood-final.log) · [Contraprova](../build-chatgpt/bat-route-qa/integrated-legacy-bat3.log)

As builds foram recompiladas sem avisos. As duas suítes usaram `MB_MUTE=1` e excluíram `test_movie_audio`. `test_full_campaign` e `test_fmv_transition` passaram em ambas. `test_static_imports` passou no Release.

- Clang Debug passou em **57/58**. [Compilação Debug](../build-chatgpt/evidence/bat-homologacao-Debug-build.log) · [CTest Debug](../build-chatgpt/evidence/bat-homologacao-Debug-ctest.log)
- MSVC Release x64 `/MT` passou em **59/60**. [Compilação Release](../build-chatgpt/evidence/bat-homologacao-Release-build.log) · [CTest Release](../build-chatgpt/evidence/bat-homologacao-Release-ctest.log)

O único teste restante, `test_sidescrl_phase`, para na travessia do portão aberto em `test_valley_mechanics`. A cópia privada passou por todo o teste após corrigir duas montagens. Em VALLEY, ela apoia o personagem no piso do mapa e inicia o teste de cura com dano não letal. Em BAT1, ela sincroniza a posição do ator antes de instanciar o inimigo de teste. As duas mudanças preservam as asserções e ficam fora da reserva de BAT2/BAT3. [Patch de teste em cópia privada](../build-chatgpt/side-status/valley-bat1-fixtures.patch) · [Resultado da cópia privada](../build-chatgpt/side-status/sidescrl-fixtures-run.log)

O binário Release x64 `/MT` da rodada de BAT2/BAT3 tinha 1.516.544 bytes e SHA-256 `41808959b5bb74014ff405d76fb180884399d2ae1aa53628b00030156f930c9e`. Os imports diretos verificados foram `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`. [Hash e imports históricos](../build-chatgpt/evidence/bat-homologacao-Release-imports.log)

### Homologação após o ajuste das fixtures de VALLEY e BAT1

Em VALLEY, a travessia começa no piso calculado pelo tilecache e segue pelas atualizações normais do ator. O teste de cura posiciona o personagem sobre o piso da tumba e começa com `0x1000` de energia, após dano não letal. As asserções continuam exigindo bloqueio com o portão fechado, abertura apenas pela chave pareada, travessia do portão aberto e a cura exata de `0x12C00` uma única vez. Em BAT1, a montagem sincroniza o ator em x=53 antes de usar sua posição para instanciar o inimigo. O teste continua exigindo a configuração `0x2D69AC` e uma peça em queda.

As duas builds compilaram sem avisos. As suítes completas definiram `MB_MUTE=1` e excluíram somente `test_movie_audio`. `test_sidescrl_phase`, `test_full_campaign` e `test_fmv_transition` passaram nas duas builds.

- Clang Debug passou em **58/58**, em 173,15 s. [Compilação Debug](../build-chatgpt/evidence/fixture-final-Debug-build.log) · [CTest Debug](../build-chatgpt/evidence/fixture-final-Debug-ctest.log)
- MSVC Release x64 `/MT` passou em **60/60**, em 73,08 s. `mrbones.c` foi recompilado e `mrbones.exe` vinculado novamente. `test_static_imports` passou. [Compilação Release](../build-chatgpt/evidence/fixture-final-Release-build.log) · [CTest Release](../build-chatgpt/evidence/fixture-final-Release-ctest.log)

O executável homologado tem 1.516.544 bytes. SHA-256 `1cda6d207a9bfbc1800e50515cfb0582a88fee2529671cb1f4fbfc6d1fc0d91e`. O `dumpbin /headers /dependents` confirmou PE x64 e apenas cinco imports diretos, `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`. [Executável](../build-chatgpt/release-static/mrbones.exe) · [Hash e imports](../build-chatgpt/evidence/fixture-final-Release-imports.log)

### Distribuição para Windows x64 limpo

O pacote gerado em `dist-windows-clean` contém o executável homologado, `mrbones.exe.sha256`, `manifest/versions.txt`, o guia e os scripts `run_tests.bat` e `run_tests.ps1`. O SHA-256 da cópia é `1cda6d207a9bfbc1800e50515cfb0582a88fee2529671cb1f4fbfc6d1fc0d91e`. O empacotador validou novamente os cinco imports esperados. Os CUEs e as faixas originais são fornecidos à parte pelo usuário. A pasta de distribuição deixou de estar disponível na raiz durante o ensaio em VM, e a cópia usada na validação está preservada. [Pacote testado](../build-chatgpt/clean-vm/setup-media/dist-windows-clean/) · [SHA-256](../build-chatgpt/clean-vm/setup-media/dist-windows-clean/mrbones.exe.sha256) · [Guia](../build-chatgpt/clean-vm/setup-media/dist-windows-clean/clean-windows-verification.md)

O modo `verify` confere a arquitetura, a presença do manifesto e o hash sem precisar dos discos. Os modos `check`, `lose`, `finale` e `campaign` aceitam caminhos externos com `-Disc1Cue` e `-Disc2Cue`. `check` e `campaign` rodam com áudio mudo. [Empacotador](../tools/package-clean-windows.ps1)

Os verificadores foram executados por Windows PowerShell 5.1 a partir de uma cópia isolada fora do repositório, com caminhos de executáveis e módulos limitados aos componentes do Windows. `verify`, `check` e `campaign` retornaram 0. A campanha passou pelas 22 fases jogáveis, registrou a troca de disco e voltou ao menu de FINALE com `nvmshadow.bin` gravado. As contraprovas rejeitaram CUE ausente e checksum alterado. Essa execução foi feita no computador de compilação. [Resumo da verificação](../build-chatgpt/evidence/clean-package-smoke.log) · [Checagem estrutural](../build-chatgpt/evidence/clean-package-check.log) · [Campanha](../build-chatgpt/evidence/clean-package-campaign.log)

### Validação em VM Windows x64 limpa (22/11/2026)

Instalei Windows 10 Enterprise LTSC Evaluation x64, build 19044, em um disco virtual novo no QEMU 10.2.0 em modo TCG, sem rede. O PowerShell 5.1 do Windows registrou zero correspondências de Visual Studio, Git, Python e redistribuível do Visual C++ no inventário e no PATH. A mídia de instalação corresponde ao SHA-256 oficial `e4ab2e3535be5748252a8d5d57539a6e59be8d6726345ee10e7afd2cb89fefb5`. [Hashes da mídia Microsoft](https://download.microsoft.com/download/9/3/b/93bfb33f-643f-43c9-a36f-cf3611c72187/Windows10Enterprise21H2HashValues.pdf)

A VM executou o `run_tests.bat` da cópia dos seis arquivos de distribuição feita antes do boot. O executável corresponde ao SHA-256 `1cda6d207a9bfbc1800e50515cfb0582a88fee2529671cb1f4fbfc6d1fc0d91e` e o manifesto a `a6b021df2f6e52be66fff70720faa6b213582f120b4ead8a84287bed3c520d94`. Ambos os CUEs americanos vieram de uma mídia separada, somente leitura, com 10 faixas BIN no disco 1 e 12 no disco 2. As execuções do port foram mudas com `MB_MUTE=1` e `--mute`. [Cópia do pacote testado](../build-chatgpt/clean-vm/setup-media/dist-windows-clean/) · [Registro do convidado](../build-chatgpt/clean-vm/guest-serial.log)

| Modo | Código de saída | Evidência observada no convidado |
| --- | ---: | --- |
| `verify` | 0 | Conferiu arquitetura, manifesto e o SHA-256 do executável. |
| `check` | 0 | Confirmou 13 transições FMV, a passagem de CD-DA para PCM no final de FINALE e as contraprovas de vídeo corrompido. |
| `lose` | 0 | Reproduziu o vídeo de 203 quadros, registrou `PROGRESS LOSE -> MENU` e retornou ao menu na janela do port. |
| `finale` | 0 | Abriu a arena do disco 2. Com o controle em repouso, registrou `FINALE -> LOSE -> MENU` na janela do port. |
| `campaign` | 0 | Completou as 22 fases e a troca de disco. Venceu FINALE com 16 disparos e zero anéis restantes, processou os 5.658 quadros do vídeo final e retornou ao menu com `nvmshadow.bin` de 40 bytes. |

O auxiliar inicial do ensaio interpretou códigos de saída em branco do Windows PowerShell 5.1 como falhas. A campanha teve código `0` confirmado diretamente pela API do Windows na mesma execução. Na segunda rodada, um script auxiliar registrou o `ERRORLEVEL` do `run_tests.bat` e confirmou código `0` nos outros quatro modos, com o mesmo pacote. [Registro dos dois ensaios](../build-chatgpt/clean-vm/guest-serial.log) · [LOSE em reprodução](../build-chatgpt/clean-vm/vm-lose-playing.png) · [Arena de FINALE](../build-chatgpt/clean-vm/vm-finale-playing.png)

### Tempo por quadro

A medição histórica usou a janela Win32, o caminho padrão de apresentação, `--benchmark-frames 300 --mute --no-hd-bones` e os discos locais. A captura do título verifica que as 300 apresentações permanecem na fase. O trabalho inclui atualização, desenho e blit GDI. O intervalo entre apresentações inclui a espera do relógio. Os números pertencem ao executável anterior de SHA-256 `0d3d1d1a6916890ec3b34be1b8b8ce375e46ec24862e9424688c0ca244ea4935`. [Amostras agregadas por executável](../build-chatgpt/evidence/bench/result.csv)

| Fase | Quadros | Mediana trabalho (ms) | P95 (ms) | Máx. (ms) | ≥16,6 ms | Apresentação média (ms) | Máx. entre apresentações (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|
| 07GUITAR | 300 | 1.486 | 2.251 | 5.808 | 0 | 16.672 | 21.014 |
| 11LOGS | 300 | 1.309 | 2.342 | 4.743 | 0 | 16.676 | 20.256 |
| 14DRUM | 300 | 1.271 | 2.064 | 3.167 | 0 | 16.673 | 18.256 |
| 16BIGBNS | 300 | 1.412 | 2.119 | 3.727 | 0 | 16.671 | 18.928 |
| 18RIDE | 300 | 1.257 | 1.891 | 3.250 | 0 | 16.671 | 18.847 |
| 20ICE1 | 300 | 2.061 | 3.435 | 5.747 | 0 | 16.672 | 20.653 |
| 21ICE2 | 300 | 1.948 | 3.119 | 4.514 | 0 | 16.678 | 31.573 |
| 23MOAT | 300 | 1.294 | 2.077 | 5.056 | 0 | 16.671 | 20.748 |
| 24STAING | 300 | 1.306 | 2.203 | 4.344 | 0 | 16.672 | 19.331 |
| 25GENRM | 300 | 1.212 | 2.133 | 5.552 | 0 | 16.676 | 20.866 |
| 27FINALE | 300 | 1.466 | 2.523 | 4.846 | 0 | 16.672 | 20.441 |

### Evidência complementar e escopo dos ensaios

- Nas dez fases, controle neutro e Direita sustentada produziram 0 vitórias nativas em 20 ensaios. A tabela discrimina derrota e fase ainda em andamento no horizonte da rota para cada par. [Controles fixos e resultados](../build-chatgpt/evidence/native-fixed.csv)
- No Saturn, os 20 ensaios com controle neutro ou Direita sustentada registraram 12 derrotas e oito casos sem desfecho até o limite observado. Nenhum registrou vitória. O CSV de prefixos lado a lado cobre quatro ensaios. As rodadas nativa e Saturn usaram horizontes diferentes em LOGS e RIDE. [Logs por fase](../build-chatgpt/evidence/jobs/) · [Prefixos comparados](../build-chatgpt/evidence/negative-summary.csv)
- GUITAR e DRUM têm equivalência temporal de pontuação. BIGBNS tem a mesma recomposição e o mesmo instante de vitória. A correspondência visual varia conforme a fase. [Reaplicação emitindo só entradas do controle](../build-chatgpt/evidence/big-wave-proof.log) · [ICE2 sob controle no quadro 60](../build-chatgpt/evidence/plates/21ICE2/polled/tick60.png)
- A revisão de FINALE por Antigravity Gemini está no parecer do quadro 486. A segunda consulta opcional sobre a família de fases retornou cota esgotada. [Revisão de FINALE](../build-chatgpt/evidence/gemini-review.txt)
- Configuração do compilador e vinculação do CRT foram extraídas do cache e da receita Ninja do executável. [Compiladores e /MT](../build-chatgpt/evidence/toolchains.txt)

## 2026-11-23 — Efeitos sonoros do menu e da campanha

A correção partiu do HEAD `31f2189`. O pedido trazia um marcador no lugar do relatório. Foi adotada a auditoria da rodada anterior, baseada nos dois CUE+BIN USA. [Relatório original](F:/MrBonesAudioQA/52014441/auditoria-efeitos-sonoros.md) · [Bancos das ISOs e SHA-256](F:/MrBonesAudioQA/iso-sfx-banks.csv) · [Chamadas SH-2](F:/MrBonesAudioQA/iso-sfx-call-sites.csv)

### Alterações

- O executável encaminha os eventos de cada fase ao banco SND1 montado, usando os timbres TON e as sequências SEQ selecionadas pelo evento. O renderizador lê tempo, duração e mudanças de banco e programa, mistura as camadas de timbre aplicáveis e calcula o passo de reprodução a partir dos campos de afinação. DRUM usa o alias de banco do mapa de som da fase. O WinMM recebe um fluxo estéreo que mistura até 32 efeitos simultâneos em blocos de 128 quadros. FMV e CD-DA conservam suas rotas. [Comandos MIDI do Saturn](https://docs.exodusemulator.com/Archives/SSDDV1R1E/c/c08/hon/p040.htm) · [Formato SEQ 2.00](https://raw.githubusercontent.com/mistydemeo/seq2mid/master/seqformat.txt) · [Estrutura dos bancos SEQ e TON](https://raw.githubusercontent.com/jfsantos/mid2seq/main/SEQUENCES.md)
- `03MENU` emite `0x02` quando o cursor muda e ao alternar MUSIC ou STEREO. O teste cobre uma mudança, ausência de repetição durante a tecla mantida e a alternância de MUSIC.
- RUNWAY dispara `0x0C` na borda de Down, `0x23` na borda C do BBS (`Spring_Brain`, retorno `0x26305E`) e `0x1B` no contato. LOGS, RIDE, ICE1, ICE2 e STAING emitem eventos de seus próprios contatos, marcadores e coletas. MOAT agenda 50 eventos de seis listas de `CSparky` lidas de `03CODE` em `0x2DD100`–`0x2DD2B8`.
- As fases side-scrolling emitem efeitos em transições de agachamento, salto aceito, dano, coleta e fim de fase. Entre as ligações verificadas estão `CFenceKey::Brain` em VALLEY (`0x2C2656`, evento `0x38`) e `CButFly::CheckForBonesHit` em BAT3 (`0x2B7BF0`, evento `0x29`).
- GUITAR lê a nota de `LickStruct+4` (`StartLick`, `0x26127C`) e emite `0x18` no fim (`0x261F4C`). DRUM emite todos os registros simultâneos da tabela `0x26B58C` por grupo (`CCableSpark`, `0x248E68`). BIGBNS liga rebotes, avanço e retorno de ondas aos IDs de seus estados. GENRM lê a sequência de efeitos de zaps em `0x2673B0` e emite efeitos de plasma conforme cor e resultado.
- FINALE liga tiros, bloqueios, dano, setores, desativação e vitória aos IDs do banco. A publicação do efeito vermelho usa o orçamento de oito linhas do passe de atores. A vitória reserva três dessas linhas para o caminho de `_SND_StopSeq` (`0x200BB4`) em `CEndLevel::Brain` (`0x28CCD0`). Essa reserva foi calibrada pelas fitas. O quadro do impacto, o estado da arena e a entrada do filme conservam seu calendário.

### Comparação offline com Ymir 0.4.1

A sonda registra `_SoundEvent` em `0x204128`, `_SoundStartSequence` em `0x2041D0` e amostras estéreo do `SCSP.SetSampleCallback`, com CD-DA substituído por silêncio na captura e sem dispositivo de saída aberto. FINALE foi recapturado com o mesmo estado e três fitas de 2.480 entradas. Nas demais fases e no menu, a sonda nativa refez as entradas dos rastros já capturados. Os horários têm as âncoras de cada ensaio e posições diferentes no jogo podem produzir eventos diferentes com o mesmo controle. [Sonda Ymir](F:/MrBonesAudioQA/52014441/probe-ymir.cpp) · [Sonda nativa](F:/MrBonesAudioQA/31f2189-fix/probe-tape.c) · [Comparativo de 03MENU e 21 fases](F:/MrBonesAudioQA/31f2189-fix/same-input/summary.csv)

| Cena | Resultado observado |
|---|---|
| `03MENU` | 16 de 16 mudanças com ID `0x02` no intervalo em que o seletor está ativo dos dois lados. Ymir registra cada uma dois quadros depois. Durante a abertura, a sonda nativa começa com o seletor já ativo, e o total bruto da fita difere. [Movimentos comparados](F:/MrBonesAudioQA/31f2189-fix/same-input/03MENU/selector-active.csv) |
| `07GUITAR` | 62 de 62 inícios de riff nos mesmos quadros. O comando de fim `0x18` coincide no quadro 1715. [Inícios](F:/MrBonesAudioQA/31f2189-fix/same-input/07GUITAR/notes-comparison.csv) · [Fim](F:/MrBonesAudioQA/31f2189-fix/same-input/07GUITAR/events-comparison.csv) |
| `14DRUM` | 1.197 de 1.197 disparos de nota nos mesmos quadros, somados em 933 entregas de PCM. [Contagens por quadro](F:/MrBonesAudioQA/31f2189-fix/same-input/14DRUM/notes-comparison.csv) |
| `27FINALE` | 53 de 53 eventos por fita coincidem em ID e quadro, excluídos os eventos de configuração `0x00` e `0x01`. Os 159 eventos produzem 157 lotes de PCM, pois duas duplas caem no mesmo quadro. [Vitória](F:/MrBonesAudioQA/31f2189-fix/victory/comparison.txt) · [Curta](F:/MrBonesAudioQA/31f2189-fix/short-pulse/comparison.txt) · [Deslocada](F:/MrBonesAudioQA/31f2189-fix/displaced/comparison.txt) |
| Campanha nativa | A execução instrumentada completou as 22 fases, incluindo troca de disco e retorno ao menu. Foram registrados lotes de PCM com pico positivo em 21 fases. LAFF ficou sem lote na rota ensaiada. [Log](F:/MrBonesAudioQA/31f2189-fix/campaign/port.log) · [Comandos e PCM](F:/MrBonesAudioQA/31f2189-fix/campaign/port-sfx.csv) |

### Diferenças restantes

- LAFF ainda precisa vincular a fala ao ator original. Em um rastro, `_PickJoke` selecionou a piada 22 no quadro 538 (`0x2B6820`). As três partes usam as sequências 1, 2 e 3. `17SND2` contém as sequências Sega MIDI (`a16999aee7c8558ec88f2946fe2e31b5741b94f6524516397a1dcf1ba8ff364c`) e `18SND3` contém timbres e amostras (`83c6649789aad062c03e1caf6ffdb57fa37a7eafc49f73e364f1687557b78b5c`). A arquitetura atual do port avança pelo chefe e não percorre o mesmo carregamento de fala escolhido pelo controle. [Rastro da escolha](F:/MrBonesAudioQA/side-ref/laff-joke/calls.csv)
- Permanecem eventos de atores sem equivalente direto, como passos dos perseguidores em RUNWAY, o objeto de fissura de ICE1, dano corporal em ICE2, tijolo e tremor em MOAT, e transições MPlay de BIGBNS. GUITAR ainda precisa de comandos de corte de nota e das reações da plateia. Os arquivos por fase registram as diferenças observadas, inclusive quando os estados divergem sob a mesma entrada. [Comparativo por fase](F:/MrBonesAudioQA/31f2189-fix/same-input/summary.csv)
- A comparação de quadros comprova o disparo do comando. O envelope, pan, efeitos do SCSP, latência do dispositivo e a forma de onda final do mixer WinMM ainda não foram homologados. Toda a comparação usou saída de áudio muda e captura offline.

### Builds e regressão

Executável x64 `/MT` em `build-chatgpt/release-static/mrbones.exe`, SHA-256 `46c83e18bc8b66d9a2bb8124cf4e4f2f7d15ca47eba4fcd19c073dcb067a7e0e`. O `dumpbin /headers /dependents` mostrou cinco DLLs diretas (`KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`) e tabela de imports atrasados vazia. O teste isolado `test_static_imports` passou. [SHA-256](F:/MrBonesAudioQA/31f2189-fix/release-sha256.txt) · [Dumpbin](F:/MrBonesAudioQA/31f2189-fix/release-dumpbin.txt) · [Teste de imports](F:/MrBonesAudioQA/31f2189-fix/static-imports-final.log)

Comandos de verificação executados em `F:/MrBonesPort` com ambiente de compilação MSVC x64 disponível para a estática.

```powershell
$env:MB_MUTE = '1'
cmake --build build-chatgpt/debug --parallel 8
cmake --build build-chatgpt/release-static --parallel 8
ctest --test-dir build-chatgpt/debug --parallel 3 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-chatgpt/release-static --parallel 3 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-chatgpt/release-static -R '^test_static_imports$' --output-on-failure
```

| Build | Avisos | Testes selecionados | Tempo CTest |
|---|---:|---:|---:|
| Clang Debug | 0 | 58/58 | 171,59 s |
| MSVC Release x64 `/MT` | 0 | 60/60 | 72,70 s |

As duas suítes excluíram `test_movie_audio`. `test_static_imports` também passou isoladamente (1/1). [Compilação Debug](F:/MrBonesAudioQA/31f2189-fix/build-final-debug.log) · [CTest Debug](F:/MrBonesAudioQA/31f2189-fix/ctest-final-debug.log) · [Compilação Release](F:/MrBonesAudioQA/31f2189-fix/build-final-release-static.log) · [CTest Release](F:/MrBonesAudioQA/31f2189-fix/ctest-final-release-static.log)

## 2026-11-25 — Fechamento dos cinco pontos de auditoria de áudio

- `mrbones.exe` e `mbrunway.exe` passaram a usar `runway_sfx_dispatch_frame`, combinando comandos `runway_sfx_emit` com o despacho `.TON` decodificado para flags não emitidas (`SFX_WALK`, `SFX_LAND`, `SFX_JUMP`, `SFX_TALL`, `SFX_C`) sem duplicidade e eliminando o caminho legado de cabeçalhos brutos em `mbrunway.exe`.
- `runway_sfx` separou os canais MIDI por bloco (`[8][16]`), passou a carregar os 63 bancos de sequências `17SND2` e timbres/vozes `18SND3` em `/26LAFF` (`runway_sfx_emit_joke`, limite de 6 s a 22.050 Hz) e reativou falas, risadas da plateia (`0x2a..0x2c`) e efeitos de movimento/dano em `sidescrl_phase.c`.
- `host_audio.c` removeu todas as chamadas globais a `waveOutSetVolume`, aplicando volume e fade-out em software por stream (`CD-DA`, `FMV` segmentado em 1.024 quadros e `SFX`), enquanto `snd1_ton_layer` / `mix_layer` incorporaram `AR/D1R/D2R/DL/RR/TL` do SCSP com cauda de release pós-`gate`.
- `duck_avi.c` corrigiu a leitura de `nChannels` (`+2` em `WAVEFORMATEX`) no parser `strf`.
- Executável estático atualizado em `build-chatgpt/release-static/mrbones.exe` (`1.543.168` B, SHA-256 `a050ba47a121c2143b6107b59752bf32ab14f5615e056c61ed05a896363b6065`), Debug `58/58` e Release `/MT` `60/60` com zero avisos sob `MB_MUTE=1`.

## 2026-11-29 — Síntese SCSP 44,1 kHz 16-bit estéreo, streamer `SEQ` de BGM e calibração FMV

- O renderizador SCSP passou a operar nativamente em `44.100 Hz` estéreo de 16 bits (`runway_sfx_dispatch_frame_s16` / `host_audio_play_pcm16_sfx`), com interpolação cúbica Catmull-Rom, `DISDL`/`DIPAN`, `LFO` (`PLFO` + `ALFO`), `SSCTL`, MIDI `CC7`/`CC10`/`pitch-bend`, loops em notas `SoundEvent` e soft-clip racional $C^1$.
- `SoundEvent(0x01)` agora governa o BGM de estágio entre o streamer polifônico `SEQ` de 24 vozes (`RUNWAY`, `VALLEY`, `BAT1–3`, `LOGS`, `BIGBNS` com trocas `0x2f/0x30/0x31`, `RIDE`, `ICE1–2`, `MOAT`, `STAING`) e as faixas CD-DA reais de cada disco; ações de `sfx_flags` priorizam `SoundEvent`s reais (`0x02`/`0x03`, `0x0c`, `0x17`, `0x23`, `0x13`).
- `movie_thread` preserva os canais estéreo originais dos AVIs mesmo com `STEREO: OFF` e aplica calibração de `-1,85 dB`.
- Adicionados `config_ensure_user_dir()`, busca de assets até 4 níveis acima do executável e suporte POSIX (`ucontext_t`, `-lm`, `strcasecmp`). Executável estático atualizado (`1.557.504` B, SHA-256 `0081579962320f28fe838dfcf222264d292cfc141c81a9a1da62db2eea2b2ba6`).

## 2026-12-18 — Verificação das condições de vitória

A análise partiu do HEAD 1cec0a0. O trecho fornecido pelo usuário corresponde ao comparativo histórico de 20/11/2026. A auditoria desta rodada usou os dois discos USA, os controladores atuais e entradas pelo caminho normal de saturn_pad_update_host, sempre com MB_MUTE=1. [Relatório histórico](comparativo-interacoes-saturn-windows.md) · [Sonda nativa e resultados negativos](F:/MrBonesAudioQA/1cec0a0-objectives/negative-routes-final.log)

| Fase | Verificação de Direita sustentada | Alteração |
|---|---|---|
| 07GUITAR | Derrota em 2.240 quadros, 0 acertos e 4 erros. | A lógica existente já exige o início de riff pelo botão adequado na janela. |
| 14DRUM | Derrota em 1.512 quadros, 25 acertos e 66 erros. | As regressões existentes cobrem grupos e cadência. |
| 16BIGBNS | Derrota em 338 quadros, 0 peças e 0 rebotes. | A lógica atual já exige rebotes para cada onda e seis partes reunidas. |
| 17VORTEX | 720 quadros, 0 checkpoints, saída bloqueada. | O relógio libera a disponibilidade do próximo marcador. O avanço exige uma nova pressão de C junto ao checkpoint atual, na ordem da lista nativa. Os marcadores aguardam o jogador e o render limita seu raio. |
| 19VILLAGE | 720 quadros, 0 resgates, saída bloqueada. | O HUD acompanha little_guys_saved. O corte de uma teia ocupada é a única ação que aumenta esse contador. Outro habitante devorado reduz spider_meter e preserva a contagem cumulativa. A vitória usa o limiar de mais de 20 resgates, já presente no controlador, inclusive na saída horizontal. |
| 26LAFF | 720 quadros, 0 piadas completas e 0% do medidor. | O estado registra três entradas distintas em ordem. Uma entrada incorreta reinicia a sequência. O medidor aumenta 16 pontos por piada completa, e a vitória aguarda sete piadas, as falas e a reação final. A regra de HP e o autoplay de combate foram retirados do objetivo. |

Controle neutro também produziu zero vitórias nas seis fases. GUITAR, DRUM e BIGBNS terminaram em derrota. VORTEX, VILLAGE e LAFF permaneceram em andamento por 720 atualizações.

Em VILLAGE, a contraprova anterior à correção da saída registrou vitória em 299 quadros e zero resgates com Direita sustentada. O novo autoplay aponta para uma teia existente e corta quando o estado registra um habitante capturado, usando A e os direcionais pelo caminho normal do controle. A sonda preliminar alcançou 21 resgates em 2.777 atualizações. [Contraprova da saída antiga](F:/MrBonesAudioQA/1cec0a0-objectives/negative-routes.log) · [Rota de resgate](F:/MrBonesAudioQA/1cec0a0-objectives/village-rescue-route.log)

Em LAFF, a entrada A, X, Z do controle corresponde às teclas Z, V, N. Cada voz usa o renderizador nativo já existente a 44.100 Hz. A atualização espera ceil(amostras * 60 / 44100) quadros antes de aceitar outro trecho. Os nove segmentos empregados pelos bancos 22–24 renderizaram de 1,203 a 4,146 s. O medidor avança após a entrada da terceira parte na ordem exigida. [Durações medidas](F:/MrBonesAudioQA/1cec0a0-objectives/joke-lengths.log)

### Limites de fidelidade

- A lista carregada em VORTEX contém 17 elementos CGlass. O procedimento acima corrige a progressão automática e verifica a ordem da interação na representação nativa. A recuperação das peças CVBone e seu inventário específico continuam sem implementação. A rota dos checkpoints usa a lógica e os marcadores já presentes no projeto.
- Em VILLAGE, o limiar de 21 pertence à lógica nativa anterior. A contagem de resgates depende dos estados de captura e soltura dos atores existentes. A correspondência de cada habitante e da meta com o Saturn continua sem nova homologação.
- Em LAFF, esta rodada valida os três segmentos e a duração de reprodução no caminho de áudio do port. A seleção de todas as piadas, as diferentes ordens e as reações originais do Saturn continuam sem equivalência comprovada.
- As comparações realizadas nesta rodada medem a implementação do Windows. Uma nova comparação no Ymir permanece pendente.

### Testes

Adicionadas verificações de ordem e pressão distinta em VORTEX, de HUD e teia vazia/ocupada em VILLAGE e de entradas incorretas, botões mantidos, intervalo de fala, reação, derrota do chefe e sequência correta em LAFF. Os testes existentes de GUITAR, DRUM e BIGBNS foram reexecutados.

Rotas positivas do ensaio Release.

| Fase | Quadros | Objetivo confirmado |
|---|---:|---|
| GUITAR | 1719 | 62 acertos e zero erros |
| DRUM | 9084 | 933 acertos e zero erros |
| BIGBNS | 6337 | 6 partes e 50 rebotes |
| VORTEX | 214 | 17 checkpoints em ordem |
| VILLAGE | 2777 | 21 resgates |
| LAFF | 3355 | 7 piadas completas, 100% do medidor |

A campanha nativa passou por MENU, 22 fases, INSERTCD, FINALE e retornou ao MENU. [Detalhes de CTest Release](F:/MrBonesAudioQA/1cec0a0-objectives/details-release-static.log)

A Release MSVC x64 /MT compilou com zero avisos e passou 60/60 testes com MB_MUTE=1, excluindo test_movie_audio (109,53 s). O teste test_static_imports também passou isoladamente (1/1). O dumpbin confirmou KERNEL32.dll, USER32.dll, GDI32.dll, WINMM.dll e bcrypt.dll como os cinco imports diretos, com Delay Import Directory vazio. SHA-256 de build-chatgpt/release-static/mrbones.exe c4cda71494b5abe3e03b56caf49c471bf4f27f094894776042d26dc96cad9bf7. [Compilação](F:/MrBonesAudioQA/1cec0a0-objectives/build-final-release-static.log) · [CTest](F:/MrBonesAudioQA/1cec0a0-objectives/ctest-final-release-static.log) · [Imports](F:/MrBonesAudioQA/1cec0a0-objectives/release-dumpbin.txt) · [SHA-256](F:/MrBonesAudioQA/1cec0a0-objectives/release-sha256.txt)

Clang Debug compilou com zero avisos e passou 58/58 testes (236,66 s), com MB_MUTE=1 e exclusão de test_movie_audio. As duas compilações foram feitas nos diretórios privados build-chatgpt/debug e build-chatgpt/release-static. [Compilação Debug](F:/MrBonesAudioQA/1cec0a0-objectives/build-final-debug.log) · [CTest Debug](F:/MrBonesAudioQA/1cec0a0-objectives/ctest-final-debug.log) · [Detalhes Debug](F:/MrBonesAudioQA/1cec0a0-objectives/details-debug.log)

## 2026-12-18 — VORTEX e LAFF, revisão de controles e comparação Ymir

A rodada partiu do HEAD 1cec0a0 e continuou a árvore de trabalho anterior. Corrigiu as regras genéricas já existentes nos dois controladores.

- VORTEX avalia o contato com o próximo checkpoint após atualizar a câmera. A pausa congela o relógio de simulação, e a saída depende do registro completo e ordenado dos checkpoints. O carregador rejeita uma lista vazia ou além da capacidade. Uma coleta que já consta como concluída não pode ser contabilizada outra vez.
- LAFF mantém cada parte pendente até terminar o intervalo calculado com as amostras do renderizador. Após a terceira fala terminar, o medidor avança e o som e a animação da reação começam no mesmo evento. O objetivo permanece pendente até o fim da reação. O ciclo nativo alterna os três bancos já empregados (22–24) a cada sequência completa. A API de áudio rejeita índices e partes inexistentes. A função de pontuação ficou interna ao controlador.

### Comparação com Ymir 0.4.1, saída muda

A sonda externa reproduziu a fita histórica de 660 entradas a partir das âncoras existentes (VORTEX 1018, LAFF 583). As entradas, os quadros e os registros dos dois pontos de som foram conferidos com a referência anterior, incluindo as leituras do controle. Além disso, os percursos positivos do port foram reproduzidos em Ymir com a mesma lista de entradas e capturou-se o último quadro apresentado.

| Fase e fita | Entradas | Chamadas _SoundEvent observadas em Ymir | Eventos de banco nativos / comandos de fala | Estado nativo ao fim |
|---|---:|---:|---|---|
| VORTEX, histórica | 660 | 9 | 1 / 0 | 0 checkpoints, em andamento |
| VORTEX, autoplay | 214 | 9 | 2 / 0 | 17 checkpoints, vitória |
| LAFF, histórica | 660 | 36 | 11 / 0 | 0 piadas, em andamento |
| LAFF, autoplay | 3150 | 207 | 8 / 21 | 7 piadas, medidor 100%, vitória |

As entradas entregues às duas sondas coincidiram nos quatro ensaios. A âncora de VORTEX identifica a carga do som e a de LAFF identifica a carga de uma piada. Esses instantes permitem reprodução por controle e comparação da atividade sonora. A identidade dos estados de ator e o término da fase no Saturn permanecem sem homologação. Os quadros finais dos percursos positivos apresentam diferenças visíveis de composição e de estado da cena. A sonda original permanece na tela do túnel de VORTEX e na cena jogável de LAFF no último quadro capturado.

Evidências externas ao repositório.

- [CSV comparativo dos quatro ensaios](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/comparison.csv)
- VORTEX, [quadro do port](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/vortex/native-auto/native-final.png) e [quadro Ymir](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/vortex/ymir-auto/ymir-final.png)
- LAFF, [quadro do port](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/laff/native-auto/native-final.png) e [quadro Ymir](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/laff/ymir-auto/ymir-final.png)
- [Hashes do estado, da fita e da sonda Ymir](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/reference-hashes.txt)

A lista de VORTEX na implementação atual contém marcadores de vidro e uma coleta genérica de saúde, ainda sem o inventário específico de peças. A coleta ordenada de CVBone permanece sem implementação. LAFF usa o ciclo nativo de três bancos e três partes, sem equivalência comprovada com a seleção integral das piadas do Saturn. Os testes positivos e negativos demonstram a lógica nativa corrigida, e a comparação registra as diferenças que persistem.

### Regressões e compilação

Foram adicionadas regressões para pausa, contato dependente da câmera, registro incompleto de checkpoints, pontuação antes do fim da fala, reação após a fala e parâmetros de áudio inválidos. A Release estática x64 /MT passou 60/60 testes com MB_MUTE=1 e exclusão de test_movie_audio (109,70 s), sem avisos de compilação. A campanha completa também passou. O teste test_static_imports passou isoladamente (1/1). O dumpbin confirmou KERNEL32.dll, USER32.dll, GDI32.dll, WINMM.dll e bcrypt.dll, com a tabela de imports atrasados vazia.

SHA-256 de build-chatgpt/release-static/mrbones.exe é 9021918142f90bb111c58055be4f300230540936b9dac05b5272ea0423db5b86. [Compilação Release](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/build-release-static.log) · [CTest Release](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/ctest-release-static.log) · [Imports](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/release-dumpbin.txt) · [SHA-256](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/release-sha256.txt)

Clang Debug passou 58/58 testes (240,23 s), com zero avisos, MB_MUTE=1 e exclusão de test_movie_audio. A campanha completa passou nas duas builds. [Compilação Debug](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/build-debug.log) · [CTest Debug](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/ctest-debug.log) · [Detalhes Debug](F:/MrBonesAudioQA/1cec0a0-vortex-laff-followup/details-debug.log)

## 2026-12-18 — Integração final para publicação

A revisão do código e das regressões integrou as alterações anteriores de objetivos de VORTEX, VILLAGE e LAFF e os ajustes de temporização de fala.

- A coleta de saúde em VORTEX exige agora proximidade vertical com o item, inclusive quando o jogador está alinhado horizontalmente ao objeto e o controlador informa um chão virtual. O teste sintético verifica a recusa fora do alcance, a coleta por contato e a ausência de duplicação.
- O HUD de VILLAGE preserva a contagem real sobre 21 resgates. Os seis ícones representam proporcionalmente o objetivo completo, evitando apresentar todos preenchidos após o sexto resgate. O teste verifica o preenchimento parcial e completo.
- Cinco asserções E2E de VILLAGE, LAFF e VORTEX foram atualizadas de acordo com as regressões atuais. Os quatro testes de progressão e entradas incorretas passaram a exigir evidência emitida pelo teste executável após as asserções, evitando correspondências em código de outras fases.
- Os executáveis integrados em build e build-static foram recompilados, usando as dependências locais. O port permanece nativo.

A sonda nativa da Release integrada foi vinculada novamente ao mbcore atual e reproduziu as quatro fitas já capturadas no Ymir. As entradas conferem. A rota positiva de VORTEX mantém 17 checkpoints em 214 atualizações e deixa de contabilizar a coleta de saúde indevida. LAFF mantém sete piadas nativas completas em 3150 atualizações. A homologação da recuperação específica de CVBone, das piadas do Saturn e da sincronização da saída sonora real durante a pausa continua em aberto. [Comparação final](F:/MrBonesAudioQA/1cec0a0-publication/comparison-final.csv)

A Release integrada em build-static é MSVC x64 /MT, com 60/60 testes aprovados (115,78 s), zero avisos e campanha completa aprovada. O test_static_imports passou isoladamente. O dumpbin confirma KERNEL32.dll, USER32.dll, GDI32.dll, WINMM.dll e bcrypt.dll, com Delay Import Directory vazio. SHA-256 do executável integrado build-static/mrbones.exe e8e1b0568a870a1b1593580b9cc520229f79179c50d9bf433979687ada9bcde1. [Compilação](F:/MrBonesAudioQA/1cec0a0-publication/build-build-static.log) · [CTest Release](F:/MrBonesAudioQA/1cec0a0-publication/ctest-build-static.log) · [Imports](F:/MrBonesAudioQA/1cec0a0-publication/release-dumpbin.txt) · [SHA-256](F:/MrBonesAudioQA/1cec0a0-publication/release-sha256.txt)

O Debug integrado em build compilou com zero avisos e passou 58/58 testes (246,56 s). Nas duas suites, MB_MUTE=1 e test_movie_audio foi excluído. A verificação E2E seletiva dos cinco casos corrigidos passou 5/5 em cada build, total de 10/10. [Compilação Debug](F:/MrBonesAudioQA/1cec0a0-publication/build-build.log) · [CTest Debug](F:/MrBonesAudioQA/1cec0a0-publication/ctest-build.log) · [E2E Debug](F:/MrBonesAudioQA/1cec0a0-publication/e2e-build.json) · [E2E Release](F:/MrBonesAudioQA/1cec0a0-publication/e2e-build-static.json)

## 2026-12-18 — VORTEX e LAFF com as mesmas entradas no Ymir e no port

A revisão parte de `55ed366` e substitui os critérios anteriores de 17 checkpoints e sete piadas. As duas vitórias ocorreram no mesmo quadro do original. A verificação de LAFF inclui seis recuperações completas após golpes de Junior. As 36 conexões das duas fitas coincidiram com o Saturn. A equivalência integral de imagem e áudio continua em aberto.

### Referência reproduzível

As ISOs americanas foram lidas de `disco1` e `disco2`. Os endereços abaixo são endereços de execução, com base do overlay em `0x232000`. A conferência usou o mapa de ligação, a desmontagem SH-2 e as chamadas observadas na sonda offline do Ymir 0.4.1.

| Recurso | SHA-256 |
| --- | --- |
| Disco 1, `/17VORTEX/03CODE` | `8bff6726a3d8fa4cc0f26507764dea7cbeb02c9f2e6b2bfbf05fa752b3fae84e` |
| Disco 2, `/26LAFF/03CODE` | `ab073acb0bcd93dc84b56900241ccec8484f6af30519faf51601263b04931018` |
| Estado inicial do Ymir, slot 0 | `df644123c8c744f36a28818ba985f84c60bab65b4377c7322a55615bad88552a` |
| Fita de vitória `va3.csv` | `35db1980e73f5d8172d5d377fe26a8f3eab0ee68d7ef52f7ff390718672886b2` |
| Fita de vitória `la.csv` | `0eef56e4d6e61bf9eaf0cb4953708b434052c635af556aa7b310668474d6ff21` |

O seletor de teste em `0x20b95c` escolhe a fase na WRAM do Ymir. A referência começa no carregamento da fase, sem exigir um percurso pela campanha. O quadro zero é a passagem por `0x203f42` em VORTEX (quadro absoluto 1018) e `0x2b680c` em LAFF (583). A sonda capturou o controle, os estados e os registros de chamada. `SCSP.SetSampleCallback` contou amostras sem abrir dispositivo de áudio. O executável Windows continua nativo.

A sonda nativa foi vinculada ao mesmo `build-static/mbcore.lib` da Release. A verificação comparou as máscaras de botões de 24.917 atualizações, incluindo o trecho útil de cada fita até o resultado nativo ou o fim do ensaio. Todas conferem. Em `l2`, o arquivo `l2-actual.csv` reproduz os botões efetivamente registrados no Ymir. A vitória de LAFF foi repetida com uma fita fixa em `lfinal`, sem o controlador adaptativo usado para obter a rota. Em LAFF, o ensaio neutro adicional usou 6.300 quadros no Ymir. A comparação terminou no quadro 5.277, quando o port acusou a derrota.

| Fita | Quadros | Resultado observado | Eventos de som coincidentes no mesmo quadro / Ymir |
| --- | ---: | --- | ---: |
| VORTEX, `va3` | 2.654 | Vitória, seis peças, nenhum dano | 102/128 |
| VORTEX, `v3` | 1.922 | Neutro, seis impactos, derrota | 90/103 |
| VORTEX, `v2` | 1.922 | Direita, seis impactos, derrota | 82/103 |
| LAFF, `la` | 5.942 | Vitória, oito piadas, 30 falas | 209/209 |
| LAFF, `le` | 550 | Três erros de ordem ou tempo, sem pontuar | 25/25 |
| LAFF, `lr` | 1.450 | Direita, golpe no quadro 1.101, sem pontuar | 94/94 |
| LAFF, `l2-actual` | 5.200 | Duas piadas e três golpes, sem vitória | 313/313 |
| LAFF, `l-neutral` | 5.277 | Quatro golpes e derrota sem pontuar | 324/324 |

As quatro primeiras rotas de LAFF coincidiram nos 641 disparos, inclusive na ordem dentro do quadro. No ensaio neutro, houve um evento adicional no port no último quadro jogável, conforme detalhado abaixo. Cada evento compara quadro, ID e multiplicidade de `_SoundEvent` em `0x204128`. As falas são conferidas separadamente por banco e parte em `0x200b18`, chamador `0x2b6584`. Estes resultados medem o despacho dos sons. Não houve escuta, comparação de PCM final nem teste do dispositivo WinMM durante pausa.

### VORTEX

- `BoneOrder` em `0x28fbf0` contém 16 configurações e até duas alternativas de encaixe por linha. `0x28ebf4` relaciona os descritores de peças às máscaras. A quebra em `0x274adc` remove seis peças. `CanIConnect` em `0x2738cc` determina as próximas configurações legais. Na vitória observada, a ordem foi 15 → 11 → 8 → 5 → 2 → 1 → 0.
- Os 17 registros de `0x290060` descrevem 16 ondas de vidro e um reinício de 3.840 atualizações. A direção atua na velocidade angular e C inicia a travessia radial. A coleta central de `CBlueHead` ocorreu no quadro 712. O port consulta o corpo recomposto antes de completar as 70 atualizações de `TryEndingVortexLevel` em `0x27457c`. Início da saída em 2.584 e `EndLevel(0)` em `0x267818` no quadro 2.654.
- A composição usa o mapa rotativo de `0x261760`, os vidros de `0x261240`, a caveira de `0x232454`, a hierarquia de 21 articulações, os segmentos de `0x2556a0` e as matrizes das peças soltas de `0x283c78`. O giro da saída usa as divisões inteiras de `0x274590..0x2745fa`.
- Raio e velocidade coincidiram em todos os quadros das três rotas. Na vitória, o ângulo coincidiu em 2.484/2.654 e a configuração corporal em 2.648/2.654. Os seis instantes de montagem observados na configuração do Ymir foram 889, 1.608, 1.862, 2.088, 2.331 e 2.584. No port foram 889, 1.609, 1.863, 2.089, 2.331 e 2.583. Os outros dois desvios de configuração ocorrem na inicialização e na quebra. A colisão de `0x26895c` ainda aproxima o deslocamento animado da coluna. O quarto impacto com Direita ocorreu em 1.453 no port e 1.452 no Ymir.
- Na vitória, as 128 chamadas coincidem por ID e ocorrência com tolerância de um quadro. Nas derrotas, o port despacha a saída `0x19` no último quadro jogável, enquanto a referência o faz no seguinte. A tolerância de um quadro da rota de vitória não se aplica a todos os sons das derrotas.

### LAFF

- A tabela de `0x2c247c` contém 63 registros de 132 bytes, com 13, 35 e 44 já marcados. `PickJoke` em `0x2b6698` usa o gerador compartilhado com os espectadores e Junior. Os bancos da vitória foram 22, 55, 27, 57, 53, 23, 40 e 9. A seleção e a pontuação conferiram a cada atualização das quatro primeiras fitas.
- `PlayPhraseIfKeyDepressed` em `0x2b60ec` e `CheckEndOfPhrase` em `0x2b61c8` usam bordas de botão e as durações do overlay. O jogador usa Z, X, C, V, B e N para A, B, C, X, Y e Z, respectivamente. A primeira fala reinicia a sequência. A seguinte precisa vir depois da duração e antes de mais 90 atualizações. O banco 27 intercala duas respostas automáticas. Os erros de `le` acionaram `0x2b63fc` nos quadros 46, 144 e 374.
- Na fita `la.csv`, as sequências manuais dos bancos foram A-X-Z, B-C-X-Z-A, A-C-B, X-C-Z-Y, B-Z-A, X-A-B, X-B-Y-A-C e Y-X-B-A. A primeira piada usa as entradas dos quadros 3, 55 e 101. Os bancos são sorteados durante a execução. Essas sequências descrevem a fita de referência e podem mudar se o tempo de resposta mudar.
- A reação favorável em `0x2b62b8` antecede o ponto por 60 atualizações. As reações ocorreram em 234, 1.726, 2.298, 2.776, 3.532, 4.010, 4.930 e 5.418. O oitavo ponto veio em 5.478, a caminhada de saída em 5.479 e `EndLevel(0)` em `0x29531c` no quadro 5.942. O valor final do gerador foi 1.263.555.948 em ambos. Houve 221 valores intermediários diferentes e 12 posições X com diferença de um pixel.
- Os passos usam a raiz da animação em `0x27b0c4`. A câmera apresentada tem atraso calibrado de três a quatro atualizações. O plano de iluminação C usa `11CCDB`, `12CTIL` e os parâmetros de `0x2b982c`. A mistura usa 22 partes da cena e 10 da luz. A plateia usa os 80 registros do cenário e os comandos de Junior partem de `0x2945b8`.
- O ajuste do tempo MIDI de `17SND2` e `18SND3` fez as durações de 214/214 partes coincidirem com o cabeçalho das sequências. A fala longa do banco 55 ultrapassava o limite anterior de seis segundos. A voz agora é substituída, pausada e interrompida separadamente. Os 209 eventos da vitória conferem inclusive na ordem dentro do quadro. [Auditoria das sequências](F:/MrBonesAudioQA/55ed366-research-audio/audio-check.csv)
- Na rota longa, Junior acertou Bones em 1.101, 3.477 e 4.869 nos dois sistemas. O port abandonou a espera fixa de 120 atualizações. A cada golpe, as seis peças saem conforme a sequência de `0x29e090`, consultando o descritor de `0x2c0f8c` e a tabela de `0x2c2120`. O sorteio de `0x2a67a4`, os intervalos de repouso e a atração em `0x2a4db8` controlam o retorno. A troca da configuração corporal em `0x2a5830` reposiciona o alvo vertical pela diferença de altura em `+0x44`. A transição `0x2bbfa4 → 0x2bbeac` eleva o tronco em 72.089 unidades. O último encaixe libera a retomada da piada em `0x2b64d6`.
- Na repetição de `l2-actual.csv` pela sonda `trace4`, as 18 quedas, os 18 encaixes e as configurações corporais coincidiram nas três janelas de 118 quadros verificadas. Os últimos encaixes ocorreram em 1.218, 3.592 e 4.978. A primeira entrada útil voltou em 1.221, 3.595 e 4.981. A comparação confirmou as nove falas da fita, inclusive as antes perdidas em 3.596 e 4.982, e os 313 eventos na mesma ordem. O teste de regressão cobre todos os instantes de atração e conexão.
- No ensaio neutro, Junior atingiu Bones em 1.101, 2.493, 3.885 e 5.277. O repouso da coluna e da pelve interrompe o contador de atração quando a peça tomba após 17 atualizações paradas e volta a tocar o piso. Esse segundo contato explicou o desvio de um quadro nos encaixes 2.599 a 2.601. As três recuperações terminaram em 1.218, 2.609 e 4.000. O Ymir chamou `EndLevel(1)` em 5.277. O evento de saída `0x19` ocorre em 5.278 no Ymir e em 5.277 no port. A sonda verificou 18 conexões nesta fita, além das 18 da fita `l2`. Uma verificação offline do grafo percorreu as 720 permutações com todas as peças no raio de encaixe e chegou à configuração completa em todas. [Ensaio neutro](F:/MrBonesAudioQA/55ed366-vortex-laff/check-neutral.txt) · [Grafo de encaixes](F:/MrBonesAudioQA/55ed366-vortex-laff/graph.py)
- A posição de lançamento, o repouso local de cada peça e a deflexão junto à parede foram calibrados pela primeira queda. O movimento intermediário e o desenho dos fragmentos permanecem aproximados. A fita longa ainda diverge em 62 valores intermediários do gerador e em 10 posições X de tela. [Traço de peças](F:/MrBonesAudioQA/55ed366-vortex-laff/scatter/pieces.csv) · [Resultado da comparação corporal](F:/MrBonesAudioQA/55ed366-vortex-laff/check-scatter.txt)

### Imagens e evidências

Foram comparados os 320 × 224 pixels RGB a cada 120 atualizações nas duas vitórias. O valor agregado inclui o fundo. Em VORTEX, 97,026% dos pixels coincidiram em 22 pares, com 1.540 a 3.536 diferenças por quadro. Em LAFF, 89,803% coincidiram em 49 pares, com 6.012 a 10.283 diferenças. A inspeção mostra desvios nas peças em voo, na pose e cor de Bones, nos espectadores, em Junior e no ponteiro. Os testes conferem amostras RGB da caveira, do vidro e da luz. A prancha adicional de LAFF mostra, em particular, a rotação divergente dos fragmentos nos quadros 1.200, 2.520 e 3.960. Nenhum desses resultados equivale à igualdade do quadro completo.

- [Comparação das sete fitas](F:/MrBonesAudioQA/55ed366-vortex-laff/report.csv) · [Hashes das fitas e das sondas](F:/MrBonesAudioQA/55ed366-vortex-laff/ref-hashes.txt) · [Comparador local](F:/MrBonesAudioQA/55ed366-vortex-laff/verify-traces.py)
- [Prancha VORTEX](F:/MrBonesAudioQA/55ed366-vortex-laff/va3-compare.png) · [RGB por quadro](F:/MrBonesAudioQA/55ed366-vortex-laff/va3-rgb.csv) · [Eventos Ymir](F:/MrBonesAudioQA/55ed366-vortex-laff/va3/calls.csv)
- [Dano e recuperação em LAFF](F:/MrBonesAudioQA/55ed366-vortex-laff/laff-neutral-compare.png) · [Comparação da oitava fita](F:/MrBonesAudioQA/55ed366-vortex-laff/check-neutral.py)
- [Prancha LAFF](F:/MrBonesAudioQA/55ed366-vortex-laff/la-compare.png) · [RGB por quadro](F:/MrBonesAudioQA/55ed366-vortex-laff/la-rgb.csv) · [Eventos Ymir](F:/MrBonesAudioQA/55ed366-vortex-laff/lfinal/calls.csv)

### Reprodução local das comparações

Os arquivos de QA ficam na máquina de validação. Os links locais servem para a conferência pelo gestor. Para refazer uma captura a partir do mesmo estado, executar no diretório do repositório com o ambiente de compilação já configurado e as duas mídias disponíveis. O trecho abaixo usa a sonda já vinculada à estática avaliada e pastas novas para preservar as medições publicadas. Para testar uma nova compilação, religar a sonda com `compile-probe.cmd` e registrar seu novo hash.

```powershell
$env:MB_MUTE = '1'
$q = 'F:/MrBonesAudioQA/55ed366-vortex-laff'
$case = 'repeat-' + (Get-Date -Format 'yyyyMMdd-HHmmss')
Push-Location
& "$q/replay6.ps1" 17 "$case-vortex" "$q/va3.csv"
& "$q/native.ps1" 17 "$case-port-vortex" "$q/va3.csv"
& "$q/replay6.ps1" 26 "$case-laff" "$q/la.csv"
& "$q/native.ps1" 26 "$case-port-laff" "$q/la.csv"
& "$q/replay6.ps1" 26 "$case-junior" "$q/l2-actual.csv"
& "$q/native.ps1" 26 "$case-port-junior" "$q/l2-actual.csv"
& "$q/replay6.ps1" 26 "$case-neutral" "$q/l-neutral.csv"
& "$q/native.ps1" 26 "$case-port-neutral" "$q/l-neutral.csv"
Pop-Location
```

Conferir `states.csv` e `native-states.csv` pela coluna de atualização, descontando o estado inicial de índice zero no Ymir. Para as chamadas, subtrair a origem da fase do campo `frame` em `calls.csv`. Os scripts de conferência locais listados acima usam os nomes das pastas da rodada publicada. Para comparar uma nova rodada, apontar os leitores para as respectivas pastas de repetição.

### Compilação e testes

```powershell
$env:MB_MUTE = '1'
cmake --build build --parallel 8
cmake --build build-static --parallel 8
ctest --test-dir build --parallel 4 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-static --parallel 4 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-static -R '^test_static_imports$' --output-on-failure
dumpbin /headers /dependents build-static/mrbones.exe
Get-FileHash build-static/mrbones.exe -Algorithm SHA256
pwsh -NoProfile -File tests/e2e/run_e2e_suite.ps1 -Tier All -BuildDir build-static -FeatureFilter '^(F8|F10)$'
pwsh -NoProfile -File tests/e2e/run_e2e_suite.ps1 -Tier All -BuildDir build -FeatureFilter '^(F8|F10)$'
```

A compilação usou o ambiente x64 do Visual Studio e as dependências já configuradas. Os dois compiladores terminaram sem avisos. Todas as execuções de `mrbones.exe` usaram `--mute`. O Ymir e os dados dos jogos ficam fora do produto e do commit.

A Release x64 MSVC /MT passou em 60/60 testes em 102,59 s, incluindo a campanha completa. O teste isolado de imports passou 1/1. O `dumpbin` identificou máquina 8664, diretório de importação atrasada vazio e somente `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`.

SHA-256 de `build-static/mrbones.exe` — `a97200f621c4a41a97fb81cec54c6a49e740948daab7a9975c180a8bd007572e`.

[Build Release](F:/MrBonesAudioQA/55ed366-vortex-laff/build-static.log) · [CTest Release](F:/MrBonesAudioQA/55ed366-vortex-laff/ctest-build-static.log) · [E2E Release](F:/MrBonesAudioQA/55ed366-vortex-laff/e2e-build-static.json) · [Imports x64](F:/MrBonesAudioQA/55ed366-vortex-laff/release-dumpbin.txt)

O Debug Clang passou em 58/58 testes em 252,39 s, incluindo a campanha completa. O filtro de exclusão nas duas suítes foi apenas `^test_movie_audio$`. Os casos E2E de F8 e F10 passaram em ambas as builds, 20/20 na Release em 89,078 s e 20/20 no Debug em 236,554 s. Esse recorte dos testes de ponta a ponta abrange VORTEX e LAFF.

[Build Debug](F:/MrBonesAudioQA/55ed366-vortex-laff/build.log) · [CTest Debug](F:/MrBonesAudioQA/55ed366-vortex-laff/ctest-build.log) · [E2E Debug](F:/MrBonesAudioQA/55ed366-vortex-laff/e2e-build.json) · [Teste isolado dos imports](F:/MrBonesAudioQA/55ed366-vortex-laff/static-imports.txt)

As vitórias, a derrota neutra de LAFF e os objetivos de recomposição e sequência foram confirmados nas rotas descritas. A homologação quadro a quadro permanece parcial pelos desvios visuais e de temporização registrados acima.

## 2026-12-18 — Poses, fragmentos e disparos sonoros em VORTEX e LAFF

A partir de `1c162981bc6960d172e0f1991ff8eaf92871b5de`, repeti nove rotas com as mesmas entradas no Ymir 0.4.1 e no núcleo da Release. As 25.577 máscaras de botões coincidiram. As vitórias continuam em 2.654 e 5.942 atualizações. Os 71 pares de imagens das duas vitórias tiveram menos pixels RGB divergentes do que a versão anterior. A comparação completa de entradas e a amostragem visual têm coberturas diferentes.

### O que mudou em VORTEX

- A pose usa o ângulo e o raio submetidos em momentos diferentes, a trilha `0x257d48` e o giro de saída de `0x274590..0x2745fa`. A quebra e o dano leem o nó em `BoneOrder + 8` e a profundidade da articulação antes da remoção (`0x274b14`, `0x2749ac`). Cada elo de `CVBone` acrescenta 128/1024 de volta em Z (`0x283c78`). A composição usa o plano dos anéis sob os fragmentos.
- A colisão de `BonesObjHitChk` (`0x26895c`) testa a raiz e as articulações presentes. No quadro 722, os onze eventos de vidro precedem dois impactos e uma reação. Com Direita, o quarto dano ocorre em 1.452. Os dois controles negativos perdem em 1.922. O disparo de derrota é de 1.923.
- A sonda em `0x2838f8`, `0x283956`, `0x2841e6` e `0x28421c` distinguiu o relógio da colisão do sinal que libera a peça. A criação das ondas foi observada em 1.920, 2.161, 2.401 e 2.641. O atraso de um campo no segundo trecho é calibrado por essas observações. A extrapolação até o reinício da tabela não foi confirmada em uma volta completa. Os dois eventos `0x24` do último encaixe passaram de 2.582 para 2.583. A configuração completa e as 70 esperas de saída começam em 2.584.
- A caveira azul usa os quadros de `04STXT`, o voo de `0x282d30`, as mensagens de posição de `0x2747fa` e o desaparecimento de `0x282e24`. O evento `0x17` ocorre no contato. A energia é creditada após as 120 esperas do voo (`0x282ce2`). Na rota adicional `v1` houve coleta em 197 e dez pixels divergentes na tela inteira em 240. As duas rotas de coleta partem com energia cheia, portanto o ganho parcial não foi medido.
- Em `va3`, das 5.842 observações de peças com escala positiva até o respectivo encaixe, 5.100 trios de ângulos coincidem na mesma atualização e 739 na anterior do port. Nos três registros restantes, a leitura da WRAM em 93, 145 e 149 mostra eixos repartidos entre esses dois instantes. Não se adotou uma correção global de um quadro. A comparação de ângulos não substitui o exame da tela.

[Traço das ondas](F:/MrBonesAudioQA/1c16298-vortex-laff/waves/calls.csv) · [Rotações](F:/MrBonesAudioQA/1c16298-vortex-laff/va3-spin.csv) · [Caveira em 240](F:/MrBonesAudioQA/1c16298-vortex-laff/blue-240.png)

### O que mudou em LAFF

- As poses ociosa (`0x27b058`), de fala (`0x2b6554`) e caminhada (`0x27be44`) têm relógios e pesos de transição próprios. A pose inicial parte de 46 campos já decorridos. A troca para `IdleMotion` (`0x29c2c4`) reaproveita a escolha aleatória do jogo. O corpo opaco recebe a luz NBG1 uma vez. As cinco inicializações de pose em Runway e Special agora designam o campo de trilha para manter os novos campos opcionais zerados.
- As peças partem dos nós do corpo indicados por `0x2c2120`, com base em `0x2c12b0`. O giro de voo (`0x2a683c`) inverte no rebote e passa à oscilação no chão (`0x2a5576..0x2a566a`). A atração e a espera pela peça anterior usam fases diferentes de rotação (`0x2a4db8..0x2a52c8`). O braço traseiro distingue a parede inicial da queda após caminhar. O último deslizamento e os pontos de repouso ainda são aproximações calibradas. A máscara e as peças são apresentadas dois campos após a submissão.
- Comparei os nove coeficientes de cada matriz em `objeto + 0x260..0x280` com os derivados dos ângulos nativos. Coincidiram 1.810/1.810 matrizes em `l-neutral` e 1.754/1.754 em `l2`. Os instantes das 36 reconexões e das seis recuperações completas coincidiram. A soma dos erros absolutos de X e Y ficou abaixo de 1.024 unidades em 3.321/3.564 amostras. A rotação exata não implica posição exata. Ainda há diferenças durante a atração, inclusive na imagem de 1.200.

[Matrizes neutras](F:/MrBonesAudioQA/1c16298-vortex-laff/l-neutral-spin.csv) · [Matrizes após falas](F:/MrBonesAudioQA/1c16298-vortex-laff/l2-spin.csv) · [Recuperações](F:/MrBonesAudioQA/1c16298-vortex-laff/check-scatter.txt) · [Derrota](F:/MrBonesAudioQA/1c16298-vortex-laff/check-neutral.txt)

### Comparação dos efeitos

A contagem considera `_SoundEvent` em `0x204128` na ordem de chamada, incluindo multiplicidade. A janela termina com o último quadro de jogo e, quando necessário, somente a chamada do carregador no campo seguinte. A janela não inclui a animação posterior à derrota. Em LAFF, por exemplo, o novo evento de desmonte `0x0d` depois de `0x19` em 5.278 fica fora da contagem. A saída usa `0x267758` em VORTEX e `0x29525c` em LAFF. O temporizador do Windows despacha a pendência uma única vez antes da troca de banco, sem avançar o jogo. Em LAFF, encerra a voz e preserva as cópias dos efeitos já entregues ao mixer.

| Rota | Entradas | Resultado | Mesmo ID e quadro / total | IDs com entrada vazia, em ocorrências |
| --- | ---: | --- | ---: | ---: |
| VORTEX va3 | 2.654 | Vitória sem dano | 105/129 | 0 |
| VORTEX v2 | 1.922 | Derrota com Direita | 93/104 | 0 |
| VORTEX v3 | 1.922 | Derrota em neutro | 95/104 | 0 |
| VORTEX v1 | 660 | Coleta antecipada | 6/8 | 0 |
| LAFF la | 5.942 | Vitória com oito piadas | 209/209 | 1 |
| LAFF le | 550 | Erros de ordem e tempo | 25/25 | 0 |
| LAFF lr | 1.450 | Direita sem pontuar | 94/94 | 28 |
| LAFF l2 | 5.200 | Duas piadas e três golpes | 313/313 | 84 |
| LAFF l-neutral | 5.277 | Derrota no quarto golpe | 325/325 | 85 |

Os 1.311 IDs coincidem em ordem. Em LAFF, 966/966 coincidem também no quadro. As 30 falas da vitória conferem separadamente por banco, parte e quadro em `0x200b18`, chamador `0x2b6584`. Em VORTEX, 299/345 coincidem no quadro. Os 46 restantes ficam em campos adjacentes. O callback do SCSP localiza as chamadas do Ymir entre seis amostras antes e sete depois da fronteira em questão. Essa distância pertence à referência e não mede a latência do WinMM.

A sonda de `runway_sfx_dispatch_frame_s16` descartou o PCM em memória. Onze IDs distintos de VORTEX e sete de LAFF produziram sinal estéreo a 44.100 Hz. Em LAFF, os offsets de `0x0d, 0x13, 0x18, 0x19, 0x20, 0x24, 0x25, 0x26` são zero no componente 0 do `05SND1`. As 198 chamadas correspondentes permanecem silenciosas. Não foram usados sons substitutos. A data do comando não equivale ao primeiro valor não nulo do PCM. Não houve escuta, comparação integral de forma de onda nem captura do dispositivo.

[Comparação por fita e SHA-256 das entradas](F:/MrBonesAudioQA/1c16298-vortex-laff/field-audit.csv) · [Fronteiras das três rotas principais](F:/MrBonesAudioQA/1c16298-vortex-laff/edge.csv) · [Teste do banco](F:/MrBonesAudioQA/1c16298-vortex-laff/cues.csv) · [Registros de LAFF](F:/MrBonesAudioQA/1c16298-vortex-laff/laff-bank.txt) · [Saída de fase](F:/MrBonesAudioQA/1c16298-vortex-laff/tail.txt)

### Cobertura visual e reprodução

A sonda do Ymir 0.4.1 selecionou cada fase em `0x20b95c` a partir do mesmo slot 0 e conferiu a assinatura do overlay. As âncoras são `0x203f42` no quadro absoluto 1.018 do disco 1 e `0x2b680c` no 583 do disco 2. O estado, os dois overlays americanos e as fitas de vitória têm os mesmos hashes da seção anterior. O port foi medido por uma sonda ligada ao `build-static/mbcore.lib` final. A referência e os discos permanecem fora do repositório. Os links de evidência são locais.

Foram comparados 210 pares RGB de 320×224, a cada 120 atualizações. Nas 22 amostras da vitória de VORTEX, o total de pixels divergentes caiu de 46.892 para 1.024, com mediana de 36 e 99,935% de igualdade. Nas 49 de LAFF, caiu de 358.154 para 258.265, com mediana de 5.148 e 92,647% de igualdade. A revisão visual ainda mostra diferenças em Junior, plateia, medidor, contornos e posição das peças. Esses percentuais descrevem apenas as amostras de vitória.

[Hashes da referência](F:/MrBonesAudioQA/1c16298-vortex-laff/ref-hashes.txt) · [210 pares RGB](F:/MrBonesAudioQA/1c16298-vortex-laff/all-rgb.csv) · [VORTEX](F:/MrBonesAudioQA/1c16298-vortex-laff/va3-compare.png) · [LAFF](F:/MrBonesAudioQA/1c16298-vortex-laff/la-compare.png) · [Golpes de Junior](F:/MrBonesAudioQA/1c16298-vortex-laff/laff-neutral-compare.png)

A compilação e os testes foram executados em Windows x64, com o ambiente do Visual Studio configurado. Os comandos abaixo reproduzem as duas vitórias nas sondas locais e as suítes do repositório. As demais rotas usam os arquivos de entrada registrados no CSV, incluindo `l2-actual.csv` e `v1.csv`. A sonda de referência usa `SCSP.SetSampleCallback` sem dispositivo de saída. As invocações do jogo usam `--mute`.

```powershell
$env:MB_MUTE = '1'
$env:POSE_TRACE = '1'
$w = 'F:/MrBonesAudioQA/1c16298-vortex-laff'
Set-Location 'F:/MrBonesPort'
cmake --build build --parallel 8
cmake --build build-static --parallel 8
& "$w/replay7.ps1" 17 va3 "$w/va3.csv"
& "$w/replay7.ps1" 26 lfinal "$w/la.csv"
& "$w/compile-probe.cmd"
& "$w/native.ps1" 17 n-va3 "$w/va3.csv"
& "$w/native.ps1" 26 n-la "$w/la.csv"
# Usar as nove rotas gravadas ao repetir a comparação completa.
python "$w/field-audit.py"
python "$w/compare-vspin.py"
python "$w/compare-spin.py" l-neutral
python "$w/compare-spin.py" l2
ctest --test-dir build --parallel 4 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-static --parallel 4 -E '^test_movie_audio$' --output-on-failure
ctest --test-dir build-static -R '^test_static_imports$' --output-on-failure
dumpbin /headers /dependents build-static/mrbones.exe
Get-FileHash build-static/mrbones.exe -Algorithm SHA256
pwsh -NoProfile -File tests/e2e/run_e2e_suite.ps1 -Tier All -BuildDir build-static -FeatureFilter '^(F8|F10)$'
pwsh -NoProfile -File tests/e2e/run_e2e_suite.ps1 -Tier All -BuildDir build -FeatureFilter '^(F8|F10)$'
```

### Entrega para integração

A primeira compilação Clang indicou cinco inicializadores de pose incompletos. Após a correção, os dois compiladores terminaram sem avisos. O CTest final excluiu somente `test_movie_audio`. O teste de imports também passou isoladamente. O PE é x64 (`8664`), sem imports atrasados e com exatamente `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`.

SHA-256 de `build-static/mrbones.exe` — `6fd7bf7ad1c5f87fc74711a2e421adc920acf2dea270314227ff5f79c0a14983`.

| Build | CTest | E2E F8 e F10 |
| --- | --- | --- |
| [Release MSVC /MT](F:/MrBonesAudioQA/1c16298-vortex-laff/build-static.log) | [60/60 em 108,64 s](F:/MrBonesAudioQA/1c16298-vortex-laff/ctest-build-static.log) | [20/20 em 97,191 s](F:/MrBonesAudioQA/1c16298-vortex-laff/e2e-build-static.json) |
| [Debug Clang](F:/MrBonesAudioQA/1c16298-vortex-laff/build.log) | [58/58 em 266,93 s](F:/MrBonesAudioQA/1c16298-vortex-laff/ctest-build.log) | [20/20 em 236,326 s](F:/MrBonesAudioQA/1c16298-vortex-laff/e2e-build.json) |

[Dumpbin](F:/MrBonesAudioQA/1c16298-vortex-laff/release-dumpbin.txt) · [Teste de imports](F:/MrBonesAudioQA/1c16298-vortex-laff/static-imports.txt) · [SHA-256](F:/MrBonesAudioQA/1c16298-vortex-laff/release-sha256.txt)

## 2026-12-19 — Plateia, Junior e medidor de LAFF e tempo dos efeitos de VORTEX

Base `1bdf3cf0facb6e22cc96cea83df459cc532e47df`. As nove fitas da rodada anterior mantiveram os hashes de entrada e as 210 capturas RGB do Ymir. Repeti essas fitas e seis contraprovas de VORTEX no Ymir 0.4.1 e no núcleo nativo vinculado à biblioteca da Release. Nas 15 execuções, conferi **41.425 entradas** entre os controles gravados, o Ymir e o port. Não há emulador no executável distribuível.

O teste offline usou o estado do slot 0, seleção de fase em `0x20b95c` e os discos americanos. Os campos de origem foram 1.018 em `0x203f42` no disco 1 e 583 em `0x2b680c` no disco 2. A sonda contou amostras em `SCSP.SetSampleCallback` sem abrir saída sonora. As comparações de áudio medem a chamada, o agendamento no mixer e o PCM nativo. A latência de alto-falantes e a igualdade de forma de onda com o SCSP ficam fora da medição.

| Material local | SHA-256 |
| --- | --- |
| Estado de referência | `df644123c8c744f36a28818ba985f84c60bab65b4377c7322a55615bad88552a` |
| `/17VORTEX/03CODE` | `8bff6726a3d8fa4cc0f26507764dea7cbeb02c9f2e6b2bfbf05fa752b3fae84e` |
| `/26LAFF/03CODE` | `ab073acb0bcd93dc84b56900241ccec8484f6af30519faf51601263b04931018` |

[Hashes das fitas e sondas](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/ref-hashes.txt) · [Dados por rota](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/field-audit.csv) · [Estados e falas](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/report.csv)

### LAFF

- A plateia segue a ordem de construção de `CLaffSkel` (`0x29484c`), o espelhamento de `0x2948a4..0x2948b4` e os atrasos em `0x294a7c`, `0x294b1c` e `0x294b9c`. O port preserva a última textura até o primeiro avanço da nova reação. A fila de apresentação de `CRender` (`0x2a75e4`) conserva dois campos. O ritmo de ativação em grupos de oito esperas é uma aproximação calibrada. A semente aleatória coincide em 5.840/5.942 atualizações na vitória e 5.152/5.200 na fita de duas piadas. As duas sementes finais conferem.
- A vitória passa às quatro paletas de `CJunior::LaffBrain` (`0x29470c..0x294724`). Os fluxos em `0x285560`, `0x285588`, `0x2855b4` e `0x2855e0` alteram os tons dos espectadores. A mudança removeu 272 diferenças depois da última piada.
- Junior mantém a coordenada X (`+0x14`) e a textura (`+0x48`) da mesma submissão. O início de Cringe (`0x2946b4`) e o ciclo de risada (`0x2946fc`) antecipam a textura em relação ao som. Na sonda isolada, as duas propriedades coincidiram em 18.414 submissões de cinco fitas. O comando VDP1 de escala 1:1 inclui ambas as extremidades e repete o texel central em cada eixo.
- O medidor retém as lâmpadas na caminhada, sincroniza os dois osciladores em `0x2b6c98` e usa a paleta de `0x2b6cc4`. A agulha usa o quadrilátero de `Rlaffmesh` (`0x294c00`) sobre o mostrador e sob a iluminação VDP2. O campo `+0x44` coincidiu em 6.471 registros comuns. A comparação RGB também inclui a movimentação nos intervalos entre piadas.

| Máscara medida contra o Ymir | Capturas | Pixels considerados | Divergências antes | Divergências agora |
| --- | ---: | ---: | ---: | ---: |
| Espectadores visíveis na vitória | 49 | 118.093 | 109.044 | 31 |
| Plateia em máscara fixa, incluindo oclusões e comandos em trânsito | 49 | 134.368 | 112.183 | 8.107 |
| Junior visível em vitória, neutro e duas piadas | 135 | 299.268 | 201.155 | 0 |
| Lâmpadas, agulha e mostrador em vitória e erro | 53 | 95.279 | 12.382 | 0 |

As máscaras têm definições distintas e não devem ser somadas. Os 31 pixels da primeira linha estão na sobreposição com Bones, nos quadros 240, 1.200, 2.640, 3.600 e 4.080. A tela inteira da vitória melhorou nas 49 capturas, passando de 258.265 para 58.583 divergências. Ainda se observam diferenças no indicador BONES, na iluminação e em algumas poses. As 3.564 matrizes dos fragmentos nas fitas neutra e de duas piadas permanecem exatas. A oitava piada leva à vitória em 5.942 e a entrada neutra termina em derrota em 5.277. Os 30 disparos de voz da vitória coincidem em tempo e ordem.

[Comparação da vitória](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/la-compare.png) · [Máscaras na Release](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/masks.log) · [Sonda de Junior](F:/MrBonesAudioQA/1bdf3cf-junior/verify-submission.py) · [Plateia e CRAM](F:/MrBonesAudioQA/1bdf3cf-audience/visible-cram.py) · [Medidor na vitória](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/meter-la.log) · [Medidor no erro](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/meter-le.log)

### VORTEX

`runway_sfx_emit_at` leva a posição da chamada até o mixer PCM16 estéreo de 44.100 Hz. Atrasar uma sequência move as notas e as mudanças de afinação juntas. As chamadas existentes sem deslocamento continuam no início do campo. A simulação mantém o passo original de colisão, desconexão e encaixe das peças.

A primeira quebra em `0x274aee` usa a amostra 717 do campo 59. As seis quedas em `0x2840aa` se distribuem pelos campos 152 e 153. O encaixe em `0x283dd0` pode atravessar a borda quando coincide com `CreateWave`. O vidro emite `0x2e` antes dos testes de contato (`0x283506`) e `0x2d` apenas para os setores sobreviventes (`0x2837f4`). O modelo estima o tempo disponível para cada lote a partir das peças em movimento, das esperas do produtor e da distância até os setores. Os custos em frações de amostra foram calibrados a partir dos traços. Não representam uma contagem exata de ciclos SH-2.

| Fita | Campos | Eventos antes no mesmo quadro | Eventos agora no mesmo quadro | Resultado |
| --- | ---: | ---: | ---: | --- |
| `va3` | 2.654 | 105/129 | 129/129 | Vitória sem dano |
| `v1` | 660 | 6/8 | 8/8 | Coleta central em 197 |
| `v2` | 1.922 | 93/104 | 104/104 | Derrota com Direita |
| `v3` | 1.922 | 95/104 | 104/104 | Derrota em neutro |

Os 46 disparos deslocados eram 21 de `0x2e`, 16 de `0x2d`, oito de `0x2f` e um de `0x26`. Na posição estimada em relação a `_SoundEvent` (`0x204128`), 24 ficaram exatos, 16 uma amostra antes e seis uma amostra depois. O teste offline renderizou os 46 individualmente com o banco original. Verificou o silêncio anterior, o tamanho e os dois canais de 1.855.736 pares de amostras após remover o atraso. Todos permaneceram iguais ao PCM nativo sem deslocamento. A margem de uma amostra vale para esses 46 disparos. Nos demais, o desvio máximo das quatro fitas foi 45 amostras em jogo e 153 incluindo a chamada de saída.

`CButFly` nasce quando um golpe realmente solta uma peça (`0x27499a..0x2749a4`). A escala cúbica de `0x284b30` usa o raio anterior no contato (`0x284ac0`). A fita com Esquerda confirmou em 1.564 o evento `0x17` de `CBluePoof` (`0x2830d8`) e a recuperação imediata de 54.272 para 67.072. Essa coleta independe da caveira central. A sonda de contato reproduziu os 231 pares de coordenadas consultados. A energia coincidiu em todos os 23.006 campos das dez fitas de VORTEX.

Em quatro contraprovas com Esquerda, alternância de direção e duas cadências de salto, 490/492 eventos coincidiram no mesmo campo. Em `vx-double` os eventos de 2.642 e 2.702 foram registrados no campo seguinte, a uma e zero amostras do Ymir, respectivamente. A troca da direção mantida depois de 2.600 preservou os instantes SCSP das duas fitas de salto e repetiu o resultado em 258/260 eventos. A fronteira entre campos continua aproximada nessa condição. Não há correção por número de fita. As 22 capturas da vitória mantiveram 1.024 diferenças RGB no total.

[Tempo de cada evento](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/vortex-by-sample.csv) · [Conferência PCM](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/pcm-proof.csv) · [Comparação da vitória](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/va3-compare.png) · [Pixels por captura](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/all-rgb.csv)

Nas nove rotas de regressão, **1.311/1.311** chamadas coincidiram por identificador, ordem e campo. Incluem 345 de VORTEX e 966 de LAFF. Destas, 198 correspondem a entradas vazias do banco de LAFF. A contagem inclui a chamada de saída do carregador quando aplicável, conforme o critério da rodada anterior. As 210 capturas em 320×224, a intervalos de 120 campos, passaram de 833.666 para 166.736 diferenças RGB.

### Como repetir as medições

Os arquivos de trabalho abaixo estão fora do repositório. As duas compilações usam os diretórios já configurados com os discos locais. O CTest exclui somente `test_movie_audio`. Os testes em `test_sidescrl_phase` verificam os pares ordenados de campo e evento nas fitas de vitória, Direita e neutro, a coleta com Esquerda e as amostras RGB de LAFF. O teste `test_runway_sfx` confere o deslocamento PCM estéreo em memória.

```powershell
$env:MB_MUTE = '1'
$env:POSE_TRACE = '1'
$w = 'F:/MrBonesAudioQA/1bdf3cf-vortex-laff'
Set-Location F:/MrBonesPort
foreach ($b in 'build-static','build') {
    & "F:/MrBonesAudioQA/1cec0a0-publication/compile-$b.cmd"
    ctest --test-dir $b --parallel 4 -E '^test_movie_audio$' --output-on-failure
    pwsh -NoProfile -File tests/e2e/run_e2e_suite.ps1 -Tier All -BuildDir $b -FeatureFilter '^(F8|F10)$'
}
ctest --test-dir build-static -R '^test_static_imports$' --output-on-failure
dumpbin /headers /dependents build-static/mrbones.exe
Get-FileHash build-static/mrbones.exe -Algorithm SHA256
Push-Location $w
& "$w/build6.cmd"
& "$w/compile-probe.cmd"
& "$w/compile-pcm.cmd"
$routes = 'va3','v1','v2','v3','vx-left','vx-mixed','vx-cross','vx-double',
          'vx-cross-swap','vx-double-swap','la','le','lr','l2','l-neutral'
foreach ($k in $routes) {
    $stage = if ($k.StartsWith('v')) {17} else {26}
    $ref = if ($k -eq 'la') {'lfinal'} else {$k}
    $inputName = if ($k -eq 'l2') {'l2-actual'} else {$k}
    & "$w/replay8.ps1" $stage $ref "$w/$inputName.csv"
    & "$w/native.ps1" $stage "n-$k" "$w/$inputName.csv"
}
python "$w/measure.py"
python "$w/verify-traces.py"
python "$w/field-audit.py"
python "$w/vortex-by-sample.py"
& "$w/pcm-proof.exe" "F:/MrBonesPort/disco1/Mr. Bones (USA) (Disc 1).cue" "$w/vortex-by-sample.csv" --mute
python "$w/measure-masks.py"
python "$w/compare-spin.py" l-neutral
python "$w/compare-spin.py" l2
Pop-Location
```

### Binários e homologação

Clang Debug e MSVC x64 Release `/MT` compilaram sem avisos. O teste isolado de imports passou. O PE x64 importa somente `KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `WINMM.dll` e `bcrypt.dll`, sem imports atrasados.

SHA-256 de `build-static/mrbones.exe` — `8cb2fcf7b5def41313920ca03f0e21f40d1290fd0b765b4bc507c82dd78bbcc3`.

[Dumpbin](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/release-dumpbin.txt) · [Imports](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/static-imports.txt) · [Hash](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/release-sha256.txt)

| Build | CTest com áudio mudo | E2E F8 e F10 com áudio mudo |
| --- | --- | --- |
| [Debug Clang](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/build.log) | [58/58 em 266,76 s](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/ctest-build.log) | [20/20 em 246,903 s](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/e2e-build.json) |
| [Release MSVC x64 /MT](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/build-static.log) | [60/60 em 109,18 s](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/ctest-build-static.log) | [20/20 em 92,712 s](F:/MrBonesAudioQA/1bdf3cf-vortex-laff/e2e-build-static.json) |

As duas rodadas de ponta a ponta cobriram a remontagem do disco 2, as vitórias automáticas, os controles negativos, as capturas e os testes de desempenho das duas fases. Somente o código, as regressões e este handoff fazem parte da entrega Git.
