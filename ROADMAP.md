# FUGA · Roadmap

## Zona de Testes, áudio e veículos · 15 de dezembro de 2026

- [ ] **Eliminar o 3×3 também dos testes técnicos.** Inventariar os cenários de [equipas](Tests/teams.py) e da [suite de validação](Tools/Test-Fuga.ps1). Passar as verificações úteis para a Zona de Testes no Pátio da Foz, incluindo as que precisam de vários clientes. Retirar o arranque, as regras e as dependências exclusivas do 3×3. Confirmar que a suite completa já não inicia esse modo.
- [ ] **Localizar os novos sons de acerto e confirmar o que se ouve no Live.** Começar por [cabeça (headshot)](Assets/Interface/HUD/Feedback11/Cinema10_head_01.wav) e [corpo](Assets/Interface/HUD/Feedback11/Direto11_body_01.wav), referenciados em [FugaSfx.cpp](Source/Fuga/Audio/FugaSfx.cpp). Identificar o som de impacto no colete e as restantes variantes. Distinguir os impactos dos sons de vestir o colete ou aplicar a placa em [Recorte09](Assets/Partilhados/Audio/Recorte09/). Registar no [inventário de áudio](Docs/Identidade/Inventario-Audio.csv) o original, o recurso Unreal, o evento e onde ouvi-lo no Pátio.
- [ ] **Rever a saída dos carros.** A saída ainda se sente estranha. Experimentar como condutor e passageiro, com o carro parado, em andamento e perto do limite de 30 km/h. Verificar a resposta à tecla, a posição da personagem, a orientação da câmara e o aviso quando a saída está bloqueada. Identificar a causa antes de alterar os limites ou o dano.
- [ ] **Corrigir os faróis que ficam separados do carro após uma colisão.** Reproduzir com danos frontais e laterais. Voltar a mover e virar o carro e confirmar que os faróis acompanham a carroçaria deformada, tanto no anfitrião como no cliente.
- [ ] **Implementar atropelamentos com ragdoll nas personagens.** Testar no Pátio com bots e em rede com jogadores. Verificar a reação ao contacto, a queda, o repouso e a recuperação quando aplicável. Confirmar que a personagem não atravessa o chão nem fica presa ao veículo.
- [ ] **Corrigir as quebras de fluidez nas colisões.** Medir separadamente a quebra de vidro de um veículo e o embate numa personagem. Comparar o tempo por fotograma no primeiro impacto e nas repetições, antes e depois da correção, usando o mesmo percurso no Pátio.

## Por integrar · 15 de dezembro de 2026

- [ ] **Aplicar no jogo o Gesto 11 exatamente como foi aprovado na preview.** A animação do braço esquerdo com pistolas e espingardas está concluída. Transpor as poses, a cadência e as transições sem as refazer nem afinar de novo. Manter a arma em baixo e a animação de sacar. Confirmar lado a lado com a preview que o movimento coincide em repouso, na marcha, na corrida e ao alternar rapidamente entre correr e apontar.
  - **Versão aprovada** · [Preview de interação com itens](.runtime/previews/gesto-11/itens/index.html) · [Código e recursos no commit b93e534](https://github.com/johnnyzao/FUGA/tree/b93e534bde6a8002139061fac83b55f4356410a8/.runtime/previews/gesto-11)

## Testar · 15 de dezembro de 2026

- [ ] **Testar a mão esquerda no ombro esquerdo (já integrada na `main`).** Em terceira pessoa, trocar de ombro com **N** e em **Definições → Ombro** (Esquerdo, e Automático junto a uma parede à direita). Confirmar a pose espelhada parado, a andar, a correr, a deslizar e a recarregar, com espingarda e pistola, e que outro cliente vê a mesma mão. Sobre o ombro esquerdo, disparar em primeira pessoa e largar a mira: o retículo deve continuar no mesmo ponto. Rever a passagem de mão durante a troca (180 ms) e confirmar que os consumíveis e a mala continuam na mão direita.
  - **Referência** · [Câmara](Docs/Identidade/Camera.md) · [Pose espelhada](Source/Fuga/Visuals/Characters/FugaBodyMesh.cpp) · [Ensaio de perspetiva](Source/Fuga/Tests/FugaWalkthrough.cpp)

## Prioridade · segunda-feira, 14 de dezembro de 2026

- [ ] **Terminar as personagens independentes.** Retomar pelas [últimas indicações e critérios de acabamento](Docs/Personagens-Independentes.md). Trabalhar fora do FUGA, sem reutilizar a Sarja, o Duarte, a Leonor, o Barro ou as animações do jogo. Manter o estudo separado da revisão das personagens atuais.
  - **Direção visual** · [Nico](Docs/Estudos/Figuras-urbanas/referencias/Nico.png) · [Íris](Docs/Estudos/Figuras-urbanas/referencias/Iris.png) · [Nilo](Docs/Estudos/Figuras-urbanas/referencias/Nilo.png) · [Terceira pessoa](Docs/Estudos/Figuras-urbanas/referencias/Terceira-pessoa.png) · [Transporte](Docs/Estudos/Figuras-urbanas/referencias/Iris-carga.png)
  - **Estado real** · [Nilo em Blender](Docs/Estudos/Figuras-urbanas/Nilo-Marcha.blend) · [Marcha a 360°](Docs/Estudos/Figuras-urbanas/Nilo-360.mp4) · [ZIP com os 13 ficheiros](Docs/Estudos/Figuras-urbanas/Figuras-urbanas-01.zip)

## Veículos · 14 de dezembro de 2026

- [ ] **Sons das portas do carro.** Na revisão de áudio dos veículos, criar e testar os sons de abertura e de fecho de cada porta.
- [ ] **Sons da bagageira.** Na mesma revisão, criar e testar a abertura e o fecho da tampa, separados do som de guardar ou retirar carga.

- [ ] **Personalização dos carros e dos motores.** Usar Rebite como som provisório comum à frota. Dar a cada modelo um motor reconhecível ao ralenti, a acelerar, a mudar de relação e a desacelerar. Permitir personalizar o motor na garagem, ouvir a alteração antes de a aplicar e guardar a escolha por carro. Confirmar que os outros jogadores ouvem a configuração escolhida.

## Por fazer · 14 de dezembro de 2026

- [ ] **Gesto 10 · Suavizar a passagem da arma baixa para a mira em terceira pessoa.** A subida é quase instantânea e parece pouco natural. Dar continuidade ao movimento dos braços e dos ombros ao entrar e sair da mira, mantendo a resposta ao comando. Preservar o Pulso aprovado e a posição baixa ao equipar sem mirar. Validar com armas pequenas e grandes, parado e em movimento, na vista do jogador e na de outro cliente.
  - **Referência** · [Sessão Codex de 14/12/2026](codex://threads/01a27666-3a7e-79a2-b93a-692aa246b1f9) · [Animação da personagem](Source/Fuga/Visuals/Characters/FugaBodyMesh.cpp) · [Teste em rede do Gesto 10](Source/Fuga/Tests/FugaGestoNet.cpp)

- [ ] **Som de eliminação junto à caveira.** Criar e testar um som próprio de confirmação de eliminação para tocar no instante em que a caveira aparece no HUD, coordenado com a confirmação de dano e a entrada da voz de série.

## Por fazer · 13 de dezembro de 2026

- [ ] **Unbelievable ×∞.** A voz já se repete desde a sexta eliminação. O HUD mostra ∞ desde a oitava. Manter ×8 e passar a ×∞ da nona em diante até a sequência terminar. Confirmar texto e voz em partida.
- [ ] **Tempo entre eliminações.** O jogo já reinicia a sequência após 5 s desde a última eliminação em todas as etapas. Manter 5 s da primeira para a segunda, experimentar 10 s da segunda para a terceira e afinar os restantes prazos em partida.
- [ ] **Validar recarga em terceira pessoa.** O cartão de munições já desenha a barra de recarga na parte inferior do HUD. Confirmar em partida que os indicadores ficam fixos e que nenhum acompanha a arma ou tapa o centro da vista.
- [ ] **Qualidade das personagens.** Melhorar as poses, as animações e as transições entre movimentos. Avaliar a geometria depois de rever as animações e mantê-la se já funcionar bem.
- [ ] **Animar a colocação da placa Carvão no colete.** Em primeira e terceira pessoa, mostrar a personagem a pegar na placa e a inseri-la no colete. Sincronizar o gesto com os dois segundos de preenchimento da barra Cápsula. A placa deve ficar encaixada no instante em que o segmento fica cheio. Se a aplicação for interrompida, cancelar o gesto e o preenchimento sem consumir a placa.
- [ ] **Integrar e validar o conjunto depois de concluir as duas animações.** Ligar as animações à [mecânica dos coletes](Docs/Economia.md#proteção-dos-coletes), à Carvão com a inscrição Porto e ao HUD Cápsula já implementados. Testar no Unreal em solo e em rede, incluindo a perspetiva de outro jogador, a troca de câmara a meio do gesto e a interrupção por dano. Confirmar que a mesma placa enche um segmento por aplicação e que todos os coletes chegam a 100 de proteção com 4, 3, 2 ou 1 placas, conforme a raridade.

## Identidade validada

### Alternar entre primeira e terceira pessoa

**Comportamento aprovado** · 13 de dezembro de 2026 · [Controlos e critérios de aceitação](Docs/Identidade/Camera.md)

O jogador deve poder trocar entre a visão ampla da rua e a primeira pessoa sem perder a orientação.

- [x] Permitir a troca manual nos dois sentidos a pé, com uma tecla reatribuível. A escolha manual tem prioridade mesmo a meio da transição.
- [x] **Automática** por defeito. Apontar entra em primeira pessoa e sair da mira volta à terceira. Disparar sozinho conserva a vista e o campo de visão.
- [x] **Primeira** e **Terceira** mantêm a perspetiva escolhida ao apontar. Preservar **Segurar** e **Alternar** em **Modo de mira**.
- [x] Manter condutor e passageiros sempre em terceira pessoa. Ao sair do veículo, recuperar a vista escolhida a pé.
- [x] Suavizar a transição sem atrasar os comandos nem desviar o centro da vista.
- [x] Validar as sete miras na Doca 07. Na Baía, testar o enquadramento junto a uma parede e a entrada e saída do condutor e do passageiro a 30, 60 e 120 FPS.

**Valores a experimentar** — tecla **Z**, **150 ms** para entrar em primeira pessoa e **100 ms** para voltar à terceira.
