# FUGA · Roadmap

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
