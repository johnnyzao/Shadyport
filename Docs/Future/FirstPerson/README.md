# Futuro · Primeira pessoa

**Retirada do jogo a 18 de dezembro de 2026, por decisão do jogador.** Desenhar armas e modelos para duas câmaras estava a atrasar a produção. O Shadyport passa a ser jogado só em terceira pessoa. Esta pasta guarda as decisões que tomámos sobre a primeira pessoa, para as recuperar se a ideia voltar. O [estudo da Reflex 02 na Breaker](Reflex02/README.md) inclui capturas do Unreal e o protótipo arquivado a 20 de dezembro de 2026.

O código completo está no commit `113ac6f` (último antes da remoção). Para o recuperar, parte desse commit e dos ficheiros listados em [Onde estava o código](#onde-estava-o-código).

## O que fica no jogo

- A pé, a câmara está sempre em terceira pessoa, sobre o ombro, com o enquadramento aprovado a 17 de dezembro (195 cm atrás, 62 cm de lado, 12 cm acima).
- O botão direito aproxima a câmara sobre o ombro (90 cm atrás, 64 cm de lado, 4 cm acima) e o campo de visão passa de 94° para 85°.
- **Modo de mira** (Segurar/Alternar), **Ombro** (Direito/Esquerdo) e a tecla **N** para trocar de ombro mantêm-se.
- Os veículos continuam com a vista exterior.
- A mira original continua: a bolinha, também ao apontar sobre o ombro.

## Decisões arquivadas

### Definições → Perspetiva (13 de dezembro de 2026)

Três escolhas, guardadas em `GameUserSettings.ini`, secção do Shadyport, chave `PerspectiveMode` (0 Automática, 1 Primeira, 2 Terceira). Um perfil antigo com `AutoFirstPerson=False` lia-se como Terceira.

- **Automática (predefinição).** Terceira pessoa fora da mira. O botão direito entrava em primeira pessoa pela mira do modelo e, ao largar, voltava à terceira. O botão esquerdo, sozinho, disparava sem mudar de vista nem de campo de visão.
- **Primeira.** Sempre em primeira pessoa e, ao apontar, a mira do modelo.
- **Terceira.** Sempre em terceira pessoa, com aproximação sobre o ombro ao apontar (é o que fica).

### Tecla Z · trocar de vista

- **Z** por defeito, reatribuível em **Teclas** (ação `Perspective`). Alternava diretamente entre as duas vistas fixas e guardava a escolha. Voltava-se a Automática em Definições.
- Em Automática, a troca era temporária e anulava-se quando a mira mudava de estado.
- Pedir a outra vista a meio de uma troca invertia o percurso no ponto em que ia.

### Transição entre vistas

- **150 ms** para entrar em primeira pessoa, **100 ms** para voltar à terceira, interpolação suave (smoothstep). O rato continuava ativo durante a troca.
- Medido no Unreal 5.9: entrar 200/167/158 ms e voltar 133/117/108 ms a 30/60/120 FPS.
- O campo de visão interpolava entre o da terceira e o da primeira com o peso da transição.
- A mira mantinha o mesmo ponto visado ao entrar e sair da primeira pessoa, também sobre o ombro esquerdo (deriva medida de 0,02 cm).

### Mira pelo modelo (ADS)

- Ao apontar em primeira pessoa, a câmara enquadrava a mira do próprio modelo. A arma recentrava-se por baixo do ponto visado.
- Campo de visão ao apontar, sobre 84° de base: Vaga 62°, Brasa 67°, Salina 60°, Falésia 45° (círculo largo), Duna 63°, Norte 65°, Basalto 66°.
- Os acessórios de mira Vigia do Farol e Astrolábio aproximavam mais a vista.
- A Falésia mantinha a lente opaca na malha original. A ampliação não simulava uma lente ótica transparente.
- Sem impulso visual na câmara em posição estável: o impulso ia para o conjunto de mãos e modelo e para a abertura do cursor (8,5% da base).

### Mira do HUD em primeira pessoa (15 de dezembro de 2026)

- A apontar pela mira da arma: ponto quadrado de 4 px, contorno até 7 px a 1920 × 1080, `#F8FAFF` com contorno `#162237` a 85%.
- Em **Definições → Mira**, a secção **Ao apontar** escolhia o ponto pequeno (tamanho e cor próprios) ou a mesma mira de sempre. O botão **Preview aiming** mostrava essa vista.
- O HUD desenhava por cima o retículo do modelo (`Shipyard::Lens`), com a opacidade da mira.
- Os campos `bAimCross`, `AimSize` e `AimColor` continuam no código partilhado da mira, para os códigos `FUGA…`/`Shadyport…` já partilhados continuarem válidos. Deixaram de ter efeito no jogo.

### Braços de câmara

- Malha de braços própria, só visível ao dono, com a arma na mão direita.
- Depois da recarga, a mão de apoio fechava sobre a arma que se via: palma por baixo do guarda-mão, dedos à volta do lado de lá, polegar ao longo do lado de cá.
- Pegas da mão de apoio, em `X, Yaw, Roll, Y, Z, A, B, Swing`: Breaker `33.3, 20, 10, 0, 10.9, 3.6, 3.55, 30`; Duna `31, 20, 10, 0, 5.52, 3.01, 1.98, 30`. As outras armas deixavam a mão de apoio livre. Afinava-se com `-SupportGrip="…"`.
- Perfis de manuseamento por modelo (`ReadyDrop, ReadyRoll, RunDrop, RunPitch, SlideRoll, ReloadDip, RecoilPitch`, em unidades e graus):

  | Modelo | Valores |
  | --- | --- |
  | Vaga | 0, 0, 4, 8, 11, 2, 4 |
  | Brasa | 0.7, 1.8, 2.5, 11, 7, 1.4, 3.2 |
  | Salina | 0.5, -1.3, 5.2, 6, 14, 3.1, 5.4 |
  | Falésia | 0.3, -1.8, 5.7, 5, 15, 2.8, 5.1 |
  | Duna | 0.1, 1.1, 4.2, 8, 12, 2.3, 4.4 |
  | Norte | 0.8, 2.4, 2.9, 10, 9, 1.5, 3 |
  | Basalto | 0.9, -2.1, 6.1, 5, 16, 3.4, 5.2 |

- A recarga e os consumíveis tinham uma versão de câmara própria, em camada de primeira pessoa (`SetFirstPersonPrimitiveType`), além da versão no corpo que os outros veem.
- O próprio corpo ficava escondido em primeira pessoa e a cabeça dobrava-se para não entrar na lente.
- O cano, para os efeitos do disparo, saía da arma dos braços em primeira pessoa.

### Rede

- O cliente enviava com cada disparo o peso da terceira pessoa (0–255), a aproximação da mira e o lado do ombro. O servidor reconstruía a origem do tiro: no olho em primeira pessoa, na lente sobre o ombro em terceira. Agora a origem é sempre a lente de terceira pessoa.

### Câmara e lado do ombro

- Sobre o ombro esquerdo, a arma passava para a mão esquerda. Ao entrar em primeira pessoa desse lado, o retículo continuava sobre o mesmo ponto.
- Entrar num veículo cancelava a mira, mesmo a meio da transição, e sair recuperava a perspetiva escolhida a pé.

## Ensaios que existiam

- `Tests/Walkthrough.ps1 -Scenario PerspectiveTest -Render` na Baía: troca em movimento, centro da vista, recuo junto a uma parede, inversão durante a mira, saída do condutor e mão da arma nos dois ombros.
- `Tests/Walkthrough.ps1 -Scenario Settings`: seleção dos três modos e gravação.
- Critérios de aceitação: orientação do rato ao atravessar silhuetas, entrada pela mira nos sete modelos, Alternar com dois toques em Automática, entrar no carro a meio da troca, medir a 30, 60 e 120 FPS.
- Depuração dos braços: `-ArmsProbe`, `-ArmsTurn`, `-SupportGrip`.

## Onde estava o código

No commit `113ac6f`:

- `Source/Shadyport/Visuals/Characters/ShadyportViewArms.h/.cpp` e `ShadyportViewHandling.h` (apagados).
- `Source/Shadyport/Core/ShadyportPerspective.*` (`FState`, peso da terceira pessoa) e `ShadyportSettings.*` (`EPerspectiveMode`, `FPerspectiveOptions::WantsFirstPerson/ToggleView`).
- `Source/Shadyport/Core/ShadyportKeys.*` (ação `Perspective`, tecla Z).
- `Source/Shadyport/Gameplay/ShadyportCharacter.cpp`, `Gameplay/Equipment/ShadyportCombat.cpp` (`SetPerspectiveVisibility`, campo de visão), `Visuals/Characters/ShadyportRig.cpp` (braços, pose das mãos, recarga de câmara), `ShadyportConsumeRig.cpp`, `ShadyportReloadView.cpp`, `ShadyportBodyMesh.cpp`, `ShadyportAccessories.cpp`.
- `Source/Shadyport/UI/ShadyportHUD.cpp`, `ShadyportCrosshairPage.cpp`, `ShadyportSettingsPanel.cpp`.
- Documentos: [Camera.md](../../Identity/Camera.md) e [Crosshair.md](../../Identity/Crosshair.md) no mesmo commit. A [revisão FPS da Doca 07](../../Shipyard-FPS.md) é histórica.

## Se a primeira pessoa voltar

Começa pelas armas: cada modelo precisa de uma mira utilizável vista de trás, das pegas das duas mãos e da camada de primeira pessoa. Recupera a seguir a câmara, as Definições e os ensaios, e revê a regra da câmara nos dois `AGENTS.md`.

## Ensaios retirados ou adaptados

- `Walkthrough.ps1 -Scenario HandlingTest` (braços de câmara dos sete modelos, cinco estados cada) foi apagado.
- `Walkthrough.ps1 -Scenario PerspectiveTest` passou a `ShoulderTest`: perdeu a troca por **Z**, a entrada pela mira em primeira pessoa e as medições de 150/100 ms, e manteve o agachar, a parede, o disparo, os dois ombros, o carro, o olhar para trás e o `-FleetBootCheck`.
- No cenário `Settings`, a escolha de perspetiva e a tecla **Z** foram trocadas pelo ombro e pela tecla **N**.
- O ensaio de consumo deixou de alternar vistas e o de pose de mira deixou de medir a primeira pessoa.
