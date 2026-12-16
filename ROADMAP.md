# Shadyport · Roadmap

## Zona de Testes, áudio e veículos · 15 de dezembro de 2026

- [ ] **Localizar os novos sons de acerto e confirmar o que se ouve no Live.** Começar por [cabeça (headshot)](Assets/Interface/HUD/Feedback11/Cinema10_head_01.wav) e [corpo](Assets/Interface/HUD/Feedback11/Direto11_body_01.wav), referenciados em [ShadyportSfx.cpp](Source/Shadyport/Audio/ShadyportSfx.cpp). Identificar o som de impacto no colete e as restantes variantes. Distinguir os impactos dos sons de vestir o colete ou aplicar a placa em [Recorte09](Assets/Partilhados/Audio/Recorte09/). Registar no [inventário de áudio](Docs/Identidade/Inventario-Audio.csv) o original, o recurso Unreal, o evento e onde ouvi-lo no Pátio.
- [ ] **Rever a saída dos carros.** A saída ainda se sente estranha. Experimentar como condutor e passageiro, com o carro parado, em andamento e perto do limite de 30 km/h. Verificar a resposta à tecla, a posição da personagem, a orientação da câmara e o aviso quando a saída está bloqueada. Identificar a causa antes de alterar os limites ou o dano.
- [ ] **Corrigir os faróis que ficam separados do carro após uma colisão.** Reproduzir com danos frontais e laterais. Voltar a mover e virar o carro e confirmar que os faróis acompanham a carroçaria deformada, tanto no anfitrião como no cliente.
- [ ] **Implementar atropelamentos com ragdoll nas personagens.** Testar no Pátio com bots e em rede com jogadores. Verificar a reação ao contacto, a queda, o repouso e a recuperação quando aplicável. Confirmar que a personagem não atravessa o chão nem fica presa ao veículo.
- [ ] **Corrigir as quebras de fluidez nas colisões.** Medir separadamente a quebra de vidro de um veículo e o embate numa personagem. Comparar o tempo por fotograma no primeiro impacto e nas repetições, antes e depois da correção, usando o mesmo percurso no Pátio.

## Gesto 11 · 16 de dezembro de 2026

- [x] **Integrar o braço esquerdo do Gesto 11 em terceira pessoa.** Mantidas a postura baixa e a animação de sacar. O [teste de paridade](Tests/gesto11_arm.cjs) compara o movimento com a preview quadro a quadro, com as mesmas transformações de entrada. Abrange repouso, marcha, corrida, sprint, mudança de ritmo e inversões rápidas da mira com a Vaga e a Brasa.
  - **Versão aprovada** · [Preview de interação com itens](.runtime/previews/gesto-11/itens/index.html) · [Código e recursos no commit b93e534](https://github.com/johnnyzao/Shadyport/tree/b93e534bde6a8002139061fac83b55f4356410a8/.runtime/previews/gesto-11)

## Testar · 15 de dezembro de 2026

- [ ] **Testar a mão esquerda no ombro esquerdo (já integrada na `main`).** Em terceira pessoa, trocar de ombro com **N** e em **Definições → Ombro** (Esquerdo, e Automático junto a uma parede à direita). Confirmar a pose espelhada parado, a andar, a correr, a deslizar e a recarregar, com espingarda e pistola, e que outro cliente vê a mesma mão. Sobre o ombro esquerdo, disparar em primeira pessoa e largar a mira: o retículo deve continuar no mesmo ponto. Rever a passagem de mão durante a troca (180 ms) e confirmar que os consumíveis e a mala continuam na mão direita.
  - **Referência** · [Câmara](Docs/Identidade/Camera.md) · [Pose espelhada](Source/Shadyport/Visuals/Characters/ShadyportBodyMesh.cpp) · [Ensaio de perspetiva](Source/Shadyport/Tests/ShadyportWalkthrough.cpp)

## Prioridade · segunda-feira, 14 de dezembro de 2026

- [ ] **Terminar as personagens independentes.** Retomar pelas [últimas indicações e critérios de acabamento](Docs/Personagens-Independentes.md). Trabalhar fora do Shadyport, sem reutilizar a Sarja, o Duarte, a Leonor, o Barro ou as animações do jogo. Manter o estudo separado da revisão das personagens atuais.
  - **Direção visual** · [Nico](Docs/Estudos/Figuras-urbanas/referencias/Nico.png) · [Íris](Docs/Estudos/Figuras-urbanas/referencias/Iris.png) · [Nilo](Docs/Estudos/Figuras-urbanas/referencias/Nilo.png) · [Terceira pessoa](Docs/Estudos/Figuras-urbanas/referencias/Terceira-pessoa.png) · [Transporte](Docs/Estudos/Figuras-urbanas/referencias/Iris-carga.png)
  - **Estado real** · [Nilo em Blender](Docs/Estudos/Figuras-urbanas/Nilo-Marcha.blend) · [Marcha a 360°](Docs/Estudos/Figuras-urbanas/Nilo-360.mp4) · [ZIP com os 13 ficheiros](Docs/Estudos/Figuras-urbanas/Figuras-urbanas-01.zip)

## Veículos · 14 de dezembro de 2026

- [ ] **Sons das portas do carro.** Na revisão de áudio dos veículos, criar e testar os sons de abertura e de fecho de cada porta.
- [ ] **Sons da bagageira.** Na mesma revisão, criar e testar a abertura e o fecho da tampa, separados do som de guardar ou retirar carga.

- [ ] **Personalização dos carros e dos motores.** Usar Rebite como som provisório comum à frota. Dar a cada modelo um motor reconhecível ao ralenti, a acelerar, a mudar de relação e a desacelerar. Permitir personalizar o motor na garagem, ouvir a alteração antes de a aplicar e guardar a escolha por carro. Confirmar que os outros jogadores ouvem a configuração escolhida.

## Gesto 10 · 16 de dezembro de 2026

- [x] **Sincronizar a passagem da postura baixa para a mira em terceira pessoa.** O braço direito e os ombros seguem a curva de 215 ms do Gesto 11 nos dois sentidos. Mantidos o Pulso e o gesto de sacar. O [teste de rede](Tests/gesto_net.py) confirmou as oito transições em cada cliente com a Vaga e a Brasa, em repouso e em movimento. No ensaio local com servidor dedicado, o primeiro fotograma com a transição completa ocorreu entre 216 e 220 ms. A diferença máxima observada entre clientes foi de 62 ms.
  - **Referência** · [Sessão Codex de 14/12/2026](codex://threads/01a27666-3a7e-79a2-b93a-692aa246b1f9) · [Animação da personagem](Source/Shadyport/Visuals/Characters/ShadyportBodyMesh.cpp) · [Teste em rede do Gesto 10](Source/Shadyport/Tests/ShadyportGestoNet.cpp)
