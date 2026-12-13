# FUGA · Roadmap

## Prioridade · segunda-feira, 14 de dezembro de 2026

- [ ] **Terminar as personagens independentes.** Retomar pelas [últimas indicações e critérios de acabamento](Docs/Personagens-Independentes.md). Trabalhar fora do FUGA, sem reutilizar a Sarja, o Duarte, a Leonor, o Barro ou as animações do jogo. Manter o estudo separado da revisão das personagens atuais.
  - **Direção visual** · [Nico](Docs/Estudos/Figuras-urbanas/referencias/Nico.png) · [Íris](Docs/Estudos/Figuras-urbanas/referencias/Iris.png) · [Nilo](Docs/Estudos/Figuras-urbanas/referencias/Nilo.png) · [Terceira pessoa](Docs/Estudos/Figuras-urbanas/referencias/Terceira-pessoa.png) · [Transporte](Docs/Estudos/Figuras-urbanas/referencias/Iris-carga.png)
  - **Estado real** · [Nilo em Blender](Docs/Estudos/Figuras-urbanas/Nilo-Marcha.blend) · [Marcha a 360°](Docs/Estudos/Figuras-urbanas/Nilo-360.mp4) · [ZIP com os 13 ficheiros](Docs/Estudos/Figuras-urbanas/Figuras-urbanas-01.zip)

## Identidade validada

### Alternar entre primeira e terceira pessoa

**Comportamento aprovado** · 13 de dezembro de 2026 · [Controlos e critérios de aceitação](Docs/Identidade/Camera.md)

O jogador deve poder trocar entre a visão ampla da rua e a primeira pessoa sem perder a orientação.

- [x] Permitir a troca manual nos dois sentidos a pé, com uma tecla reatribuível. A escolha manual tem prioridade mesmo a meio da transição.
- [x] **Automática** por defeito. Apontar entra em primeira pessoa e sair da mira volta à terceira. Disparar sozinho conserva a vista e o campo de visão.
- [x] **Primeira** e **Terceira** mantêm a perspetiva escolhida ao apontar. Preservar **Segurar** e **Alternar** em **Modo de mira**.
- [x] Manter condutor e passageiros sempre em terceira pessoa. Ao sair do veículo, recuperar a vista escolhida a pé.
- [x] Suavizar a transição sem atrasar os comandos nem desviar o centro da vista. Adaptar o movimento ao modo de movimento reduzido.
- [x] Validar as sete miras na Doca 07. Na Baía, testar o enquadramento junto a uma parede e a entrada e saída do condutor e do passageiro a 30, 60 e 120 FPS.

**Valores a experimentar** — tecla **Z**, **150 ms** para entrar em primeira pessoa e **100 ms** para voltar à terceira.
