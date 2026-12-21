# Shadyport · Movimento e combate PvP

Estudo de 14/12/2026 sobre a base 8ca247f. O dano e a recolha por proximidade estão implementados. A saída, as mudanças de direção e o ritmo permanecem em estudo. Os parâmetros de movimento são propostas para o Shadyport, sem medições em servidores FiveM.

## O que se pode verificar no FiveM

- **Drop.** A referência Cfx.re de [TASK_LEAVE_VEHICLE](https://github.com/citizenfx/natives/blob/master/TASK/TaskLeaveVehicle.md) enumera saída normal (0), saída sem fechar porta (256), reposicionamento (16) e salto (4160). É uma lista obtida a partir de scripts, com exceções indicadas na própria fonte. Não fixa quando o servidor aceita a primeira ação a pé. Para comparar duas configurações, filmar o mesmo lugar e velocidade e separar pedido, primeiro apoio, controlo e ação aceite. A porta pode continuar a mover-se depois de se recuperar o controlo.
- **Espaço curto.** Um [relato de desenvolvimento no fórum Cfx.re](https://forum.cfx.re/t/force-player-into-gun-too-close-to-wall-animation/5133723) descreve recolha automática e indisponibilidade da ação junto a parede ou porta. A resposta sugere um teste de espaço. Não confirma limiares nem comportamento idêntico junto a jogadores. Incluir personagens é uma decisão a experimentar no Shadyport.
- **Postura.** [SET_PED_MOVEMENT_CLIPSET](https://github.com/citizenfx/natives/blob/master/PED/SetPedMovementClipset.md) permite alterar a locomoção e a transição. O recurso opcional [px_stance](https://forum.cfx.re/t/stance-control-px-stance-crouch-prone-action-mode-management/5101685) anuncia agachar, rastejar e desligar a postura de combate pós-ação. O autor assinala uma variante experimental sem sincronização. Um servidor que instale esse recurso pode apresentar uma recuperação diferente de outro que conserve o comportamento original.
- **Inversões.** Um [relato OneSync de 2021 com vídeo e discussão](https://forum.cfx.re/t/onesync-sync-issue-with-movement-spam/4777228) associa mudanças rápidas de direção com corrida a descontinuidades vistas por terceiros. É evidência histórica de um problema de sincronização. Não estabelece que persista hoje. Medir a vista remota em separado.

## Shadyport atual e proposta para ensaio

[Dismount](../Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp) procura chão e espaço nos lados e extremos. Acima de 420 cm/s em módulo exclui posições na trajetória do carro. Sem lugar, o pedido normal falha. Com sucesso liberta o lugar, reposiciona e orienta a vista pelo carro. [ResolveAttempt](../Source/Shadyport/Gameplay/ShadyportCharacter.cpp) exige estar a pé e valida fase, carga, cadência, troca e recarga. A oclusão de um contacto depois de consumir munição é diferente de recusar a ação antes do consumo.

Separar três estados independentes. A posição é do servidor, a câmara responde localmente e a silhueta comunica o estado aos outros jogadores. Nenhuma transição visual deve reter o comando seguinte.

| Eixo e transição proposta | Condição, cancelamento e sinal |
| --- | --- |
| Ocupante → pedido → a pé | Manter a vista exterior até haver saída válida. Se falhar, conservar ocupação e assinalar recusa uma vez. Em sucesso recuperar a perspetiva escolhida e aceitar movimento no primeiro passo. Testar conservar a direção da vista face à rotação atual para o carro. |
| A pé → disponível ou recolhido | Avaliar espaço logo na saída. Não guardar cliques feitos ainda no carro. Reavaliar apenas comandos contínuos ainda premidos. Entrada no carro ou eliminação limpa intenções pendentes. |
| Disponível → recolhido | Experimentar um volume frontal curto ao nível do peito, raio 8 cm e extensão 45 cm, relativo à postura. Incluir cenário e cápsulas de outros jogadores, mesmo aliados. Ignorar o próprio. Prever localmente e confirmar no servidor antes de alterar munição, proteção inicial ou cadência. Mostrar braços junto ao corpo em ambas as vistas. Manter movimento, rato e recarga. |
| Recolhido → disponível | Exigir 55 cm livres durante dois passos consecutivos para evitar oscilações. Reiniciar a contagem se houver novo contacto. Voltar à postura pedida sem repetir cliques rejeitados. Mudar perspetiva nunca limpa o bloqueio. Uma troca reavalia espaço no fim. |
| Livre ↔ mira ↔ corrida | Dar prioridade à mira ativa sobre a corrida. A libertação ou alternância recupera o ritmo pedido. Conservar os modos de [câmara](Identity/Camera.md). Na inversão A/D inverter a aceleração de imediato e deixar a velocidade cruzar zero, sem rodar a vista nem somar um impulso. |
| Corrida → deslize → baixo ou de pé | Manter a [locomoção](Locomotion.md) aprovada, entrada a partir de 640 cm/s e duração até 0,54 s. Ctrl mantido ou teto baixo conserva a postura baixa. Reavaliar espaço em cada mudança de altura. |

Para a leitura arcade, comparar a silhueta lateral de corrida, mira e recolha à mesma distância. Ombros e cotovelos devem permitir distinguir os três estados mesmo sem HUD. Evitar pausas de recuperação impostas à locomoção. Rig e poses ficam para a sessão de animação.

### Protocolo de aceitação proposto

PC, 60 e 120 fps, solo e dois clientes com 0 e 50 ms de atraso configurado. Registar 20 repetições por condição, tempo do pedido e de cada decisão no mesmo relógio, p95 e pior caso. Separar o tempo de rede do atraso local.

1. Carro parado, 420 e 421 cm/s, ambos os sentidos, lado fechado e todos os lados fechados. Zero sobreposições e zero ações aceites antes da saída. Com espaço, sem outras restrições, aceitar no primeiro passo de servidor após receber o comando válido. Resposta local ao movimento em até um fotograma após confirmação.
2. Parede, canto, aliado e adversário a aproximar e afastar, em pé e agachado. Intercalar troca de câmara, recarga e saída do carro. Zero consumos durante bloqueio, zero ações tardias por clique largado e uma só mudança de estado por travessia completa. Conferir os dois clientes.
3. Alternar A/D a cada 250 ms durante 10 s com e sem corrida e mira. Comparar distância com corrida contínua de igual duração e postura. Sem ganho acima de 1%. Medir inversão da aceleração em até um passo e correções remotas acima de 20 cm, meta zero sem perda de pacotes. Identificar corretamente pelo menos 18 de 20 silhuetas aleatórias a 15 m.

## Recolha por proximidade implementada

Em [ShadyportCharacter.cpp](../Source/Shadyport/Gameplay/ShadyportCharacter.cpp), a personagem a pé testa um volume esférico de raio 8 cm desde 24 cm abaixo da altura dos olhos, na direção da vista. Percorre 45 cm para recolher e 55 cm para libertar. Contra uma parede frontal plana, o alcance total é portanto 53 e 63 cm a partir do eixo da personagem. Conta a colisão de visibilidade de cenário e personagens, incluindo aliados. A câmara de ombro não desloca a origem. Utilitários e transporte de carga ficam de fora.

O bloqueio é imediato e termina na primeira avaliação livre além da margem, dispensando os dois passos propostos acima. A animação demora cerca de 83 ms por sentido. A margem de 10 cm evita oscilações sem acrescentar espera ao comando. Um clique largado ou uma série interrompida não ficam em fila. O modo contínuo volta a responder se o botão continuar premido. O servidor repete a prova com a orientação do pedido antes de gastar munição, retirar proteção ou alterar cadência. O dono prevê a recolha e os observadores recebem o estado do servidor.

## Origem do tiro em terceira pessoa

A câmara de ombro fica a 172 cm do chão de pé e a 151 cm agachada, sempre acima dos olhos. A mira escolhe o ponto visado e o servidor verifica a cobertura a partir do corpo, à altura do raio da mira, de pé ou agachado. Um carro ou um muro baixo que fique por baixo da mira não recebe o tiro. Os veículos só recebem o tiro quando estão debaixo da mira: com a bolinha livre no vão de uma janela, o pilar ao lado não o desvia. No cenário, o desvio lateral do ombro continua a contar, por isso uma esquina que tape o corpo também tapa o tiro. Com um teto logo acima da cabeça, a verificação parte dos olhos. Desde 20 de dezembro de 2026, agachado atrás de um carro ou de um muro baixo, o tiro sai do topo da cabeça exposta, no máximo à altura da câmara, e quem está do outro lado pode responder. Para repetir o ensaio, abrir a TestZone e executar `Shadyport.TestLowShot`. Esperar SHADYPORT_LOWSHOT PASS.

## Dano efetivo integrado

Valores de [Designs](../Source/Shadyport/Gameplay/ShadyportRules.h) mantidos por compatibilidade com [DanoPorZona](DamageByZone.md). Esta tabela complementa a anterior com a queda por distância e a proteção atuais. Valores por contacto até ao primeiro limite. Entre limites, interpolação linear até à percentagem mínima, mantida daí em diante.

| Modelo | Cabeça | Tronco | Braços | Pernas | Intervalo em m | Mínimo |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| MK4-A | 93 | 31 | 25 | 22 | 20–60 | 55% |
| PX9-S | 60 | 24 | 19 | 17 | 12–40 | 50% |
| R-880 | 18 | 12 | 10 | 8 | 6–20 | 20% |
| AWX | 150 | 90 | 72 | 63 | 50–150 | 75% |
| KA-47 | 90 | 30 | 24 | 21 | 25–70 | 60% |
| MX7 | 44 | 20 | 16 | 14 | 10–35 | 45% |
| GR-12 | 36 | 22 | 18 | 15 | 10–30 | 35% |

[HitRunner](../Source/Shadyport/Gameplay/Equipment/ShadyportCombat.cpp) exige autoridade, alvo distinto a pé e contactos. Na cidade, civis ficam excluídos. O servidor calcula a máscara de cabeça. No resto do corpo, altura relativa inferior a −0,15 conta como pernas, depois desvio lateral absoluto ≥ 0,55 do raio conta como braço, restantes contactos como tronco. Equipa, proteção inicial e vida esgotada anulam a perda.

DamageEvent soma os contactos por alvo após ajustar cada distância e arredonda uma vez ao inteiro mais próximo, com meios para cima. Todas as zonas descontam primeiro a [proteção](Economy.md#proteção-dos-coletes), no máximo 100 com 4, 3, 2 ou 1 placas. O resto desconta vida até zero. A confirmação inclui ambas as perdas. Com 100+100, 150 deixa 50+0. Com 7+25, 73 confirma apenas 32. Sete contactos de 12 a 25 m somam 16,8 e confirmam 17.

### Repetição

- Numa pasta nova em output, no terminal de desenvolvimento MSVC x64, executar `cl /std:c++20 /EHsc ../../Tests/DamageBalance.cpp` e `DamageBalance.exe`. Repetir com `../../Tests/rules.cpp` e `rules.exe`. Manter as asserções ativas.
- Unreal 5.9 Development Editor, TestZone em `/Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1 -game`, executar `Shadyport.TestDamageZones`. Esperar SHADYPORT_DAMAGE PASS checks=163/163 e SHADYPORT_VEST_ZONES PASS. A contagem 155 do documento antigo está desatualizada.
- Na raiz, `./Tests/DamageNet.ps1` e `./Tests/DamageNet.ps1 -LagMs 50` com a fila Unreal livre. Esperar 66 eventos iguais entre servidor, atacante e vítima por execução. Os quatro últimos alternam jogador próximo, espaço livre, parede e espaço livre. O atacante força um pedido mesmo com a pose recolhida. Em solo verificar também SHADYPORT_CLEARANCE PASS. A matriz de coletes é local.

### Resultados de 14/12/2026

Windows x64, Unreal 5.9, Baía em treino. MSVC passou 196 combinações, agregação e rules.cpp. Solo sem renderização passou 163/163 e os dois casos adicionais de colete. SHA-256 do módulo UnrealEditor-Shadyport.dll em solo `9A85C79A997228F636BB792F54314BE67811ABD0BC4B0026764A9141DBAD857D`.

O primeiro ensaio de rede esperava dano máximo mesmo fora do intervalo inicial. Corrigiram-se as expectativas independentes em [ShadyportDamageNet.cpp](../Source/Shadyport/Tests/ShadyportDamageNet.cpp), preservando a geometria. Exemplo de controlo, PX9-S no tronco a 16,6 m de contacto dá 24 × (1 − 0,5 × 4,6 / 28) ≈ 22. Após recompilar, servidor dedicado e dois clientes com renderização fora do ecrã passaram 62/62 a 0 e 62/62 a 50 ms pedidos, com valores idênticos nas duas séries. SHA-256 do módulo de rede `FBD32B32921E300B126D15B84B7182F3D01636A425CDEB2D2C29787D238A5FEA`. O atraso efetivo não foi instrumentado. A imunidade civil foi revista no código, fora deste cenário de treino.

### Recolha · validação no Unreal 5.9

Baía, treino, Windows x64. No módulo 8438, solo passou jogador a 82 cm entre eixos, manutenção a 98 cm, rotação de 90°, parede e libertação, além de 163/163 e coletes. A regressão de sete contactos usa agora 100 cm entre eixos para conservar os sete contactos no tronco fora do bloqueio. A 110 cm dois passavam aos braços. Nos ensaios de distância, o teste aguarda 350 ms após reposicionar o alvo para estabilizar a pose. Esse intervalo só existe no teste.

Servidor dedicado e dois clientes com renderização fora do ecrã passaram 66/66 sem atraso adicional (8438) e 66/66 com 50 ms pedidos (8571). Os quatro novos casos confirmaram perdas de 0, 93, 0 e 31. Em bloqueio, mediram-se a rotação dos braços locais e a inclinação do modelo remoto, a munição e a cadência. Sem avaliação artística ou medição do atraso efetivo. A sessão de animação atualizou o módulo entre séries. SHA-256 de 8438 `BC7C5F55DF77F50BD6397A9678DBC19D6A449194F712228953AA5EDD54DD2356` e de 8571 `D847A120375CF921480F3F7E91A056DDA497B4B6CA8F26E1B8A601672BF14723`.
