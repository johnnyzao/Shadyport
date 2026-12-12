# FUGA · Roadmap

## Pendências sem data prevista

### Alternar entre primeira e terceira pessoa

**Por implementar** · Registado em 12 de dezembro de 2026 · [Decisão de identidade e critérios de aceitação](Docs/Identidade/Camera.md)

O jogador deve poder passar da visão ampla da rua para a vista pela mira e recuperar a visão lateral rapidamente, sem perder a orientação.

- [ ] Permitir a troca manual nos dois sentidos a pé, com uma tecla reatribuível. A escolha manual tem prioridade mesmo a meio da transição.
- [ ] Por defeito, entrar em primeira pessoa ao apontar ou disparar. Voltar à vista escolhida quando ambos os comandos forem libertados, sem oscilar entre disparos.
- [ ] Distinguir as duas ações. Apontar enquadra a mira do modelo escolhido. Disparar sem apontar muda a perspetiva sem forçar a ampliação.
- [ ] Permitir desligar a troca automática nas definições para jogar em terceira pessoa com vista sobre o ombro ao apontar.
- [ ] Manter condutor e passageiros sempre em terceira pessoa. Ao sair do veículo, recuperar a vista escolhida a pé.
- [ ] Suavizar a transição sem atrasar os comandos nem desviar o centro da vista. Adaptar o movimento ao modo de movimento reduzido.
- [ ] Validar no Unreal os cenários do guia de câmara, incluindo paredes, os sete modelos da Doca 07, entrada e saída do carro e testes a 30, 60 e 120 FPS.

**Valores a experimentar** — tecla **Z**, **150 ms** para entrar em primeira pessoa e **100 ms** para voltar à terceira.
