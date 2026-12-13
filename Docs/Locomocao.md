# FUGA · Seleção de locomoção em terceira pessoa

**Protótipo em revisão · 13 de dezembro de 2026 · Unreal Engine 5.9, PC**

A proposta para a primeira produção é **A · Estados explícitos e clips dedicados**. O primeiro ensaio junta corrida, deslize frontal e lateral, mergulho, rastejo e recuperação num percurso curto da Baía. O objetivo é conseguir atravessar um espaço, baixar o corpo e voltar a controlar a direção e a mira numa sequência contínua. Um segundo jogador deve conseguir perceber qual foi a ação só pela silhueta da personagem.

As duas opções abaixo são candidatas para este ensaio. A comparação parte da implementação encontrada no FUGA. A seleção continua por aprovar.

## Experimentar no Unreal

Abre a Baía com `Tools/Fuga.ps1 Live -Training`. Em terceira pessoa, usa **Shift** com **W**, **A** ou **D** para ganhar velocidade e carrega em **Ctrl** para deslizar. Usa **N** para mergulhar em sprint ou deitar quando vais devagar. Deitado, move-te com **WASD** e usa **Ctrl** ou **N** para recuperar. Se houver um teto baixo, o pedido de recuperação fica em fila até encontrares espaço. **Espaço** continua a ser o salto e **Z** alterna a perspetiva. Podes mudar a tecla **N** em **Definições → Teclas**.

O protótipo segue a opção A com poses originais calculadas sobre os clips existentes do FUGA. A passada acompanha a velocidade e orienta as pernas nos deslocamentos laterais. O deslize frontal assenta nos joelhos e o lateral baixa a anca. O impulso começa à velocidade real de entrada e abranda ao longo do gesto. Em terceira pessoa, a altura da câmara acompanha a transição da pose e continua sujeita à colisão com o cenário. A criação de clips dedicados e o ensaio de Motion Matching ficam para depois da revisão desta versão. [Movimento](../Source/Fuga/Gameplay/FugaLocomotion.cpp) · [Poses](../Source/Fuga/Visuals/Characters/FugaBodyMesh.cpp)

## Referência de movimento

| Evidência | O que interessa para o FUGA | Como verificar |
| --- | --- | --- |
| No Sandbox offline, entre `0:02` e `0:26` do relógio da sessão, vi uma câmara próxima do ombro, a descida do enquadramento ao baixar e a mudança da indicação central junto ao obstáculo. | A mudança de altura é visível no corpo e na câmara. O jogador percebe se o obstáculo à frente ainda tapa a linha de mira. | Repetir a chegada a um obstáculo baixo com o mesmo enquadramento. Verificar a leitura da postura e a colisão da câmara junto à superfície. [Cliente público de SpeedBall Legends](https://play.speedballlegends.com/) |
| O guia oficial descreve um deslize frontal de joelhos, um deslize lateral de anca, um mergulho que acaba deitado e rastejo apoiado nos antebraços. | Dar a cada saída da corrida um destino legível. Deslizar conserva alguma velocidade e prepara uma saída baixa. Mergulhar troca velocidade e altura por uma recuperação mais comprometida. | Comparar a distância, a postura final, o primeiro instante em que se pode mudar de direção e a identificação do gesto por um observador. [Guia oficial, controlos e técnica](https://speedballlegends.com/how-to-play/) |
| O guia descreve orientação do tronco pela mira durante o movimento e exposição breve junto aos obstáculos. | O corpo pode deslocar-se lateralmente enquanto o tronco acompanha a direção da mira dentro dos limites da pose. O ressalto da câmara nunca valida uma interação por si só. | Andar de lado frente a um ponto de mira fixo. Confirmar encaixe das mãos, desvio da mira e oclusão ao sair de uma esquina. [Guia oficial, movimento e snapping](https://speedballlegends.com/how-to-play/) |

O ensaio em browser foi qualitativo. Os três gestos rápidos estão identificados pelo guia. A duração, a distância e a sequência de poses de cada gesto ficaram por medir e os valores abaixo são metas propostas para o FUGA. O estúdio credita dados de movimento da Adobe Mixamo para parte das animações, sem publicar os nomes dos clips nessa página. [Créditos técnicos de SpeedBall Legends](https://speedballlegends.com/legal/disclosures/)

## Base anterior ao protótipo

- A personagem já saltava, corria e agachava. O deslize anterior começava acima de **640 cm/s** em solo. Tomava a direção da velocidade de entrada e usava uma janela de **560 ms**. Manter a tecla pressionada conservava a intenção de ficar agachado no fim.
- O rig selecionava clips por ação com `PlayAnimation`. A vista local interpolava a entrada e a saída do deslize e o corpo usava o clip de repouso. A seleção requer ensaiar Duarte e Leonor com vestuário da Baía. [Perfis de personagem](../Assets/Personagens/Modelos/README.md)
- Testar primeiro em **Terceira** fixa. Repetir em **Automática** e **Primeira**, incluindo troca por **Z**, mira em **Segurar** e **Alternar**, e movimento reduzido. Deixar o rato ativo durante todas as ações. A postura acompanha a personagem nas três vistas e a colisão da câmara continua a seguir a especificação aprovada. [Câmara do FUGA](Identidade/Camera.md)

## Duas opções para produção

| Opção | Como funciona | O que decide a seleção |
| --- | --- | --- |
| **A · Estados explícitos e clips dedicados** | O movimento decide a postura e a fase. Um Animation Blueprint combina ciclos direcionais, transições e clips originais para os gestos de corpo inteiro. Cada gesto tem entrada, contacto e saída próprios. | É a primeira opção a ensaiar. Dá controlo sobre o momento do contacto, a saída e a pose que o outro jogador vê. Se os arranques, travagens e mudanças de direção forem legíveis com este conjunto, fecha-se a seleção. |
| **B · Motion Matching para locomoção de pé** | Avaliar o Game Animation Sample da Epic para escolher poses nas mudanças de direção, arranques e travagens. Usar as mesmas regras, clips de ação, contactos, durações e controlos de A para deslizar, mergulhar e rastejar. | Só vale a segunda prova se A falhar de forma repetível na locomoção de pé. B precisa de eliminar a falha no mesmo percurso, passar os critérios de A e respeitar o orçamento de animação medido com o mesmo número de personagens. [Game Animation Sample da Epic](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine) |

Usar os ciclos locais que passarem a revisão de contacto e encomendar ou animar no FUGA as entradas, os contactos e as saídas específicas. Mixamo é uma fonte opcional para ciclos provisórios obtidos da Adobe. Registar nome, origem, licença, skeleton e alterações junto dos recursos e validar o retarget nas duas personagens com o IK Rig. [FAQ da Adobe Mixamo](https://helpx.adobe.com/creative-cloud/faq/mixamo-faq.html) · [IK Rig no Unreal 5.9](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-ik-rig?lang=en-US)

## Ações da primeira fatia

**Hipótese.** Se o jogador baixar o corpo quando decide atravessar uma zona exposta, consegue prever onde vai parar, em que postura fica e quando recupera o controlo. A hipótese falha se fizer correções repetidas à chegada, se voltar a carregar por julgar que o comando foi ignorado ou se confundir o fim do mergulho com o do deslize.

| Ação | Entrada e regra proposta | Resultado a ler na personagem |
| --- | --- | --- |
| Locomoção de pé | Reutilizar os eixos de marcha, corrida e o salto atual. Calcular direção a partir do movimento efetivo e estabilizar a transição ao cruzar da frente para o lado. | O pé de apoio trava antes de inverter. As pernas seguem a trajetória e o tronco pode acompanhar a mira nos estados que a permitem. |
| Agachar | Manter **Ctrl**, reatribuível em **Teclas**, abaixo da velocidade de entrada no deslize. Ao largar, pedir para levantar. Se o espaço estiver ocupado, ficar baixo até o jogador sair da zona ou voltar a pedir a postura, conforme a intenção registada. | A descida do corpo, da colisão e da vista decorre em conjunto. O passo baixo tem um ciclo próprio. |
| Deslizar | **Ctrl** em corrida elegível no chão. Escolher frontal ou lateral pela velocidade em relação ao tronco no arranque, com limiar configurável. Fixar a variante durante a ação e desacelerar sobre o solo. Travar no primeiro contacto bloqueante, com desvio raso apenas se o teste demonstrar controlo previsível. | Apoio frontal ou lateral visível, contacto com o piso e recuperação contínua para agachado. Se **Ctrl** já tiver sido largado, levantar quando a colisão permitir. |
| Mergulhar | Ação distinta e reatribuível em **Teclas**, com tecla predefinida a escolher depois de verificar conflitos. Em corrida e com espaço, partir logo no comando. Em repouso, o mesmo comando pede deitar; no ar, é ignorado. O salto normal continua em **Espaço**. | Impulso curto, contacto com o chão e transição para deitado. Se houver parede a bloquear a trajetória, a colisão encurta o movimento e a pose termina no estado baixo que couber. |
| Rastejar e recuperar | Deitado, usar os mesmos eixos. **Ctrl** pede a saída para agachado. Um comando de saída durante o mergulho pode ficar em fila para depois do primeiro contacto. Cancelar o pedido quando a personagem ficar incapacitada, for reiniciada ou entrar num veículo. | Apoios alternados no chão, malha à altura da postura e mãos ligadas ao objeto equipado. Sob uma abertura baixa, só aumentar a altura com uma verificação de espaço bem-sucedida. |

Trajetória, teste de espaço e estado vêm de `UCharacterMovementComponent` e das regras da personagem. A animação lê direção, velocidade, postura e fase; o fim de um clip ou um `AnimNotify` não pode libertar o controlo nem alterar a colisão. O cliente prevê a ação para responder ao comando, o servidor confirma as entradas e a colisão e o observador recebe a variante e a fase a tempo de apresentar o gesto. Integrar os dados de previsão/repetição no caminho dos movimentos guardados se forem necessários para reproduzir o passo de simulação. Quando o servidor corrige uma ação, usar o estado confirmado e continuar daí. [Movimento em rede no Unreal 5.9](https://dev.epicgames.com/documentation/en-us/unreal-engine/understanding-networked-movement-in-the-character-movement-component-for-unreal-engine)

O primeiro percurso usa personagem a pé, sem mala, e um ponto fixo para recuperar a mira. Durante o gesto de corpo inteiro, o jogador continua a orientar a vista e volta a poder apontar ao entrar na postura estável que o permite. Antes de promover o ensaio para a Baía pública, verificar posição do equipamento, origem das interações e perfis que já têm regras próprias, incluindo mala, incapacidade e veículos. As regras atuais de cada perfil ficam como base para esses testes. [Regras da Baía](BaiaAberta.md)

**Segunda fatia.** Depois da seleção, ensaiar a passagem por um obstáculo baixo, a exposição e o recolhimento rápidos junto a uma esquina, e a apresentação com o equipamento do outro lado do corpo. Separar estes gestos para medir o impacto de cada um na leitura da mira, do corpo e da cobertura da Baía.

## Prova de seleção no Unreal

Usar uma faixa curta de treino na Baía com ponto de partida marcado, piso plano, um obstáculo baixo, uma abertura que só comporte a postura deitada e uma parede no fim. Arrancar parado, acelerar, deslizar para um marcador, recuperar, mergulhar, rastejar pela abertura, levantar e reencontrar o ponto de mira na parede. Repetir a entrada pelo outro lado para apanhar o deslize lateral nas duas direções. Reiniciar sempre na mesma posição e orientação, com velocidade zero e sem ações em fila.

Gravar a versão atual no percurso que já suporta e depois A. Usar o mesmo cenário, personagem, equipamento, câmara e comandos em A e B. Para cada repetição, registar build, FPS, modo de câmara, estado por frame, primeira resposta, contactos, fim do percurso e correções de rede. Alternar a ordem das tomadas quando houver B. Os critérios seguintes são metas iniciais, para fechar antes da sessão de comparação.

| Ensaio | Critério de passagem |
| --- | --- |
| Resposta e repetição | O primeiro sinal visível de deslize ou mergulho aparece até **50 ms** após o comando elegível a 60 FPS em solo. Em 10 entradas iguais no piso plano, a distância final de cada ação fica a até **15 cm** da mediana dessa ação. A sequência e a postura final coincidem a 30, 60 e 120 FPS. |
| Contactos do corpo | Em captura de perfil a 60 FPS, o contacto visível de joelho, anca ou antebraços fica a até **dois fotogramas** do instante de contacto registado para o gesto. A transição seguinte mantém o apoio legível e o objeto equipado preso à mão. Verificar Duarte e Leonor. |
| Limites do cenário | Testar piso plano, rampa, beira de degrau, parede de frente, parede de lado, teto baixo e comando no ar. Zero atravessamentos da geometria, levantamentos sem espaço ou reinícios com postura presa. Atravessar a abertura e recuperar a marcha sem voltar a carregar no comando quando o pedido de saída já está em fila. |
| Vista, mira e rede | O jogador e um observador veem a mesma variante, contacto e postura final no ensaio local e com **100 ms de latência de ida e volta e 1% de perda**. Zero animações duplicadas ou postura persistente errada após correção. Repetir a troca de perspetiva durante a ação, junto à parede, com movimento reduzido e com mira em Segurar e Alternar. |
| Aprovação do jogador | Sem explicar a diferença entre as variantes, pedir para atravessar a faixa e parar junto ao marcador. Um observador identifica corretamente pelo menos **9 em 10** gestos sem HUD nem som. Perguntar ao jogador «Quando largaste o comando, onde esperavas parar e quando esperavas voltar a controlar a personagem?». Anotar onde corrigiu a trajetória e onde repetiu o comando. |

O caso `Tests/Walkthrough.ps1 -DebugGame -Scenario LocomotionTest` executa os comandos pela entrada normal da Baía. `-Render` acrescenta capturas da postura, `-Pair` acompanha a personagem do anfitrião a partir de outro cliente e `-Pair -ClientLocomotion` envia os comandos do cliente remoto para o anfitrião. Usar [Walkthrough.ps1](../Tests/Walkthrough.ps1) na Baía e [Gallery.ps1](../Tests/Gallery.ps1) na Doca 07 como regressão para a perspetiva. A aprovação do jogador fecha a escolha.

## Resultado do protótipo

- O percurso em solo passou a 30, 60 e 120 FPS. Confirmou o deslize nas duas direções ensaiadas, o impulso no ar, a altura da cápsula deitada, o limite de velocidade de rastejo, o bloqueio da recuperação sob um teto e o regresso à estatura de pé.
- Com `-LagMs 50`, o cliente observou deslize, mergulho e postura deitada do anfitrião. Ao inverter os papéis, o cliente que enviou os comandos e o servidor observaram a recuperação final. O ensaio `PerspectiveTest` também passou.
- A revisão renderizada em terceira pessoa cobriu postura de pé, deslizes, fase aérea do mergulho e postura deitada. A afinação dos contactos, o ensaio com perda de pacotes, a revisão dos dois perfis com todo o vestuário e o teste de reconhecimento com um jogador ficam por concluir.

Após a revisão da travagem e da altura da câmara, o ensaio renderizado a 60 FPS registou 105 amostras durante os gestos. A maior mudança vertical da câmara foi **10,65 cm por fotograma** e a maior variação de velocidade horizontal foi **80,84 cm/s por fotograma**. Repetiram-se o ensaio de perspetiva e a recuperação com comandos enviados pelo cliente a `-LagMs 50`. A revisão visual cobre o apoio frontal e o lateral e as fases do mergulho na Baía.

## Revisão de apoios no Unreal 5.9

A corrida e o repouso misturam-se durante 150 ms. Na saída para o mergulho, o tronco avança sem passar pela postura agachada. A coluna compensa a assimetria dos ombros da pose de pé. No rastejo, a bacia acompanha a troca de apoio entre o cotovelo e o joelho oposto. A orientação dos pés considera as dimensões das duas peças de cada sapato e o plano detetado pelo movimento da personagem.

O ensaio em piso plano mede o limite inferior da geometria envolvente dos sapatos durante os apoios lateral, frontal e deitado. Mede também os centros dos joelhos no apoio frontal e deitado, e os cotovelos e o desnível dos ombros em repouso deitado. Os valores são em centímetros. O centro de uma articulação fica acima do piso devido à espessura do corpo.

| FPS fixos | Amostras de apoio | Sapatos | Joelhos | Cotovelo mais alto | Desnível máximo dos ombros |
| --- | --- | --- | --- | --- | --- |
| 30 | 23 | 0–1,12 | 8,81–11,59 | 9,44 | 0,90 |
| 60 | 43 | 0–1,17 | 8,89–12,12 | 9,53 | 0,15 |
| 120 | 85 | 0–0,87 | 8,88–10,73 | 8,97 | 0,47 |

Para repetir, executar `Tests\Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60`. As capturas 06 a 08 mostram os apoios de frente ou de perfil. Acrescentar `-NoCapture` para medir sem guardar imagens. O percurso renderizado e o ensaio de perspetiva passaram. A sessão de treino usou `UnrealEditor-Fuga-6814.dll` com SHA-256 `A42BEB5BF2FA80F44B7528888201ACE66E73F296B52DA615ECD935D8D3731740`.

O teste usa passos de tempo fixos e mede janelas de apoio. Não avalia o desempenho gráfico, todos os contactos entre fotogramas, degraus ou a semelhança subjetiva com a referência. A animação continua procedural sobre a personagem estilizada.

## Referência aprovada e captura de movimento · 13 de dezembro de 2026

O [deslize frontal](Identidade/DeslizeFrontal/README.md) é a referência de movimento escolhida pelo jogador. Manter a curva de entrada, a travagem, o apoio nos dois joelhos e a recuperação. As alterações à entrada lateral têm um peso separado.

A personagem usa captura de movimento do [CMU Graphics Lab](https://mocap.cs.cmu.edu/), com financiamento NSF EIA-0196217. Conversão BVH por Bruce Hahne, distribuída no [arquivo CMU](https://github.com/una-dinosauria/cmu-mocap/tree/09a07f54f3bbb58797325f009282d0b2048a2871). A [nota de utilização](https://github.com/una-dinosauria/cmu-mocap/blob/09a07f54f3bbb58797325f009282d0b2048a2871/READMEFIRST.txt#L156-L162) permite projetos comerciais. Conservar estes créditos na distribuição.

| Gravação | Fotogramas originais a 120 Hz | Aplicação |
| --- | --- | --- |
| 09_01 | 8–96 | Ciclo de corrida frontal, bacia, tronco, joelhos, tornozelos e orientação dos pés |
| 127_13 | 18–96 | Mudança de apoio na entrada lateral, espelhada conforme o lado |
| 127_23 | 24–68 | Impulso e extensão do mergulho, sem a cambalhota |
| 133_01 | 436–536 | Descida da bacia na entrada lateral |
| 133_01 | 604–722 | Alternância dos membros no rastejo, adaptada dos quatro apoios para os antebraços |
| 133_01 | 914–1054 | Transferência de carga ao levantar |

Para regenerar os dados, executar `python -B Tools/BakeLocomotion.py` com NumPy e SciPy. O conversor verifica as assinaturas SHA-256, resolve a hierarquia BVH, adapta as medidas ao esqueleto e escreve [as pistas a 60 Hz](../Source/Fuga/Visuals/Characters/FugaMotionData.inl). O [componente da personagem](../Source/Fuga/Visuals/Characters/FugaBodyMesh.cpp) interpola estes dados diretamente no Unreal e ajusta as articulações ao piso. O deslocamento continua sob controlo da simulação. Não há ficheiros BVH a carregar em jogo nem sequências UAnimSequence novas no editor.

A versão Development 7944 passou no percurso renderizado com passos de tempo de 30, 60 e 120 FPS e no ensaio de perspetiva. A 60 FPS, em 43 amostras de apoio, a base dos sapatos ficou entre 0 e 1,10 cm do plano. Ao levantar, o pé mais próximo do piso ficou até 0,97 cm acima dele em 14 amostras. As medições cobrem as janelas de apoio no piso plano. A comparação artística dos restantes gestos com a referência continua em revisão.

## Continuidade das articulações · Development 8065

O esqueleto mantém a orientação do cotovelo e do joelho entre avaliações da pose. O limite de rotação atua no plano de flexão para que o pulso ou o pé possam manter o apoio. A entrada lateral recebe o peso gradualmente. No mergulho, as duas mãos acompanham a mesma referência. Ao levantar, o primeiro pé avança sob o peito antes de o joelho de trás sair do piso. A passada agachada acompanha a direção da velocidade.

O percurso a 60 FPS mediu a maior deslocação entre duas leituras consecutivas de dez articulações, em centímetros e descontando o movimento da personagem. A coluna inicial vem da execução 8061, anterior às correções. Os valores medem descontinuidades e movimentos rápidos em conjunto. Não são uma classificação artística.

| Fase | Antes | 8065 |
| --- | ---: | ---: |
| Entrada lateral à esquerda | 31,21 | 17,82 |
| Saída lateral | 33,12 | 21,73 |
| Corrida antes do deslize | 57,84 | 17,44 |
| Arranque do mergulho | 19,76 | 18,57 |
| Voo e aterragem | 22,21 | 19,48 |
| Rastejo | 53,40 | 7,31 |
| Recuperação | 48,79 | 20,06 |

O percurso passou a 30, 60 e 120 FPS com renderização. Incluiu o deslize à direita e passos agachados para trás e para o lado. A 60 FPS, as 24 leituras de cada direção confirmaram o avanço do pé elevado no sentido da deslocação.

### Proteção da referência frontal

Manter inalterado o ficheiro aprovado. A marcha agachada tem uma fase própria e a pose frontal conserva o ciclo anterior. Para comparar, guardar a saída de `Tests\Walkthrough.ps1 -Scenario LocomotionTest -Render -Fps 60` em UTF-8 numa pasta de teste e executar `python -B Tests/compare_front_slide.py caminho_do_log`. A verificação compara as 36 amostras de distância e velocidade com a referência. Para os ossos aceita uma leitura vizinha da referência ou a mesma amostra da execução de controlo [8061](../Tests/Fixtures/Locomotion/FrontBefore8065.csv).

A distância e a velocidade coincidiram em todas as amostras. A comparação direta com o ficheiro aprovado encontrou uma diferença máxima de 29,61 cm num tornozelo aos 33 ms, também presente antes desta revisão. Com a tolerância temporal e a execução de controlo, a maior diferença residual foi de 0,79 cm. A posição dos ossos não é idêntica em todos os fotogramas.
