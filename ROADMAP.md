# FUGA · Roadmap

## Pendências sem data prevista

### Gilo · Escolher os sons de cabeça e corpo

**Por decidir** · 12 de dezembro de 2026 · [Abrir a galeria HTML de Impactos 02](Docs/Identidade/Impactos02/index.html#vaga)

Gilo, abre `Docs/Identidade/Impactos02/index.html` no Chrome a partir da cópia local do repositório. A galeria funciona offline. Os disparos e as recargas das sete armas já usam o **Estalo** aprovado. Falta escolher o som de cada zona do manequim. Podes combinar propostas diferentes.

- [ ] **Cabeça** · Escolher entre Rutura, Pressão, Rasgo, Polpa e Bruto.
- [ ] **Corpo** · Escolher entre os mesmos cinco sons de corpo.
- [ ] Confirmar o resultado com **Ouvir par** nas sete armas e nas duas variações. Registar as duas escolhas aqui antes de as integrar na partida.

Escolhe **Cabeça** ou **Corpo** e usa **Comparar 5**. Liga **Isolar impacto** para ouvir só o acerto. As propostas anteriores foram descartadas. O botão **Anterior** serve apenas de referência.

**Abrir por arma** · [Vaga](Docs/Identidade/Impactos02/index.html#vaga) · [Brasa](Docs/Identidade/Impactos02/index.html#brasa) · [Salina](Docs/Identidade/Impactos02/index.html#salina) · [Falésia](Docs/Identidade/Impactos02/index.html#falesia) · [Duna](Docs/Identidade/Impactos02/index.html#duna) · [Norte](Docs/Identidade/Impactos02/index.html#norte) · [Basalto](Docs/Identidade/Impactos02/index.html#basalto)

[Ouvir só a cabeça · 5 s](Docs/Identidade/Impactos02/Impactos-Cabeca-5s.wav) · [Ouvir só o corpo · 5 s](Docs/Identidade/Impactos02/Impactos-Corpo-5s.wav) · [Ouvir os cinco pares com a Vaga · 25 s](Docs/Identidade/Impactos02/Impactos-25s.wav)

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
