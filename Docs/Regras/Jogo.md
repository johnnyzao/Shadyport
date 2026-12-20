## Direção do jogo · 12 de dezembro de 2026

A [base e a cidade, com os mapas Porto/Gaia e Marina,](../../Docs/BaiaAberta.md) são a referência do modo principal. A base é privada e fica fora dos servidores. A cidade tem três perfis jogáveis com objetivos próprios, ladrão, polícia e civil com trabalho e denúncias. O saque vende-se na faixa marcada do cais de carga ou no balcão lateral. Uma ponte no mapa não é uma saída de extração. Preserva as atividades dos outros jogadores quando alguém entra, sai ou extrai. Os testes de jogo da suite decorrem na Zona de Testes do Pátio da Foz, incluindo as sessões com vários clientes. Os únicos destinos jogáveis são a base privada, o Porto/Gaia, a Marina, o Vestuário e o Pátio da Foz. Abre o menu com `Tools/Shadyport.ps1 Live -Menu` ou o atalho **Play Shadyport**. Usa `Tools/Shadyport.ps1 Live -Base` para entrar diretamente na base.

### Mapas e destinos previstos · ainda sem efeito na raiz

Só após integrar o [percurso inicial](../../Docs/BaiaAberta.md#percurso-previsto) passa a valer esta distribuição. O mapa `Menu` recebe o menu, o Vestuário e os modos locais do lobby (Porta Sul) e da casa. O menu principal abre o lobby ou a casa de quem já a comprou. O mapa-mundo liga estes dois destinos à Bahia (`PortoGaia` e `Marina`). A casa fica trancada até à compra. O Vestuário e a Zona de Testes do Pátio da Foz (`Patio`) ficam fora do mapa-mundo. Os acessos diretos de desenvolvimento e teste mantêm-se.

## Identidade obrigatória da câmara

- Preserva a [regra aprovada da câmara](../../Docs/Identidade/Camera.md) em todas as funcionalidades novas. O Shadyport joga-se só em **terceira pessoa**. A primeira pessoa foi retirada a 18 de dezembro de 2026 e as decisões estão arquivadas em [Futuro · Primeira pessoa](../../Docs/Futuro/PrimeiraPessoa/README.md). Não a reintroduzas sem pedido explícito do jogador.
- Ao apontar com o botão direito, a câmara aproxima-se sobre o ombro. O botão esquerdo, sozinho, dispara com a vista e o campo de visão atuais. Preserva **Segurar** como modo de mira predefinido e **Alternar** como opção. Em **Ombro**, **Direito** é a predefinição e **Direito** ou **Esquerdo** fixam o lado, sem troca automática junto a paredes. **N**, reatribuível em **Teclas**, troca de ombro durante a partida. O campo de visão é fixo em 94° para todos (85° a apontar), sem opção nas Definições nem tecla.
- Os veículos usam a vista exterior para todos os lugares e devolvem a vista sobre o ombro ao sair. Ao alterar a câmara, mira, controlos, HUD de mira, veículos ou Definições, verifica a parte afetada destes comportamentos no Unreal.

## Identidade da mira

- Preserva a [mira original](../../Docs/Identidade/Mira.md) como predefinição: a bolinha, também ao apontar sobre o ombro. O jogador pode trocá-la em **Definições → Mira**. Ao alterar o HUD, a câmara ou as armas, não mudes a predefinição nem a escolha guardada, e mantém válidos os códigos `FUGA…` já partilhados.

### Disparo em cobertura aprovado em 20 de dezembro de 2026

- Preserva o comportamento aprovado na Zona de Testes e descrito em [Câmara e tiro em cobertura](../Identidade/Camera.md). Antes de alterar estas decisões, explica ao jogador o efeito na jogabilidade e pede aprovação explícita.
- Com posição, direção e dispersão iguais, o cenário determina a trajetória antes de testar personagens. Tirar o adversário da frente apenas prolonga o tiro até ao próximo impacto. A vantagem do ombro direito mantém-se. Para disparar pela esquina tem de haver um ponto do corpo atingível em sentido inverso e passagem livre até esse ponto. A primeira colisão válida interrompe o disparo.
- Preserva o enquadramento da câmara de pé e agachado, os dois ombros e a precisão ao apontar durante A/D. Não uses a posição animada do cano para decidir o dano. Mantém o cano alinhado com a mira e o rasto visível desde o cano até ao impacto, sem descida artificial na esquina.
- Nas paredes laterais, mostra a cruz vermelha sobre o obstáculo à altura da mira. Mantém a bolinha visível. Retira a cruz quando o caminho fica livre.
- Conserva os testes ativos `Shadyport.TestLowShot` e `-ShadyportAimPoseTest` com e sem `-AimLeft`. Verifica no Unreal os resultados `FIXED_RAY`, `PEEK`, `PEEK_TRAIL` e `BORE`. Repete na Zona de Testes, parado e a alternar A/D, com e sem alvo, nos dois ombros, de pé e agachado. Confirma a cruz, o rasto em campo aberto e na esquina, o impacto e a possibilidade de resposta. Uma limpeza de testes deve conservar esta cobertura.
