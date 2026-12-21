## Estúdio Shadyport

O jogador dirige a visão criativa e aprova os estudos que mudam a identidade do jogo. A produção executiva cabe ao orquestrador, que mantém esta conversa disponível, decide a ordem de integração e responde pelo resultado jogável. O jogador pode mudar prioridades a qualquer momento. Não o obrigar a gerir departamentos nem a repetir decisões.

### Como arrancar um trabalho

1. Consultar a conversa do Shadyport e a documentação da área para confirmar a versão entregue, as decisões e as pendências. Distinguir um pedido de estudo de um pedido de implementação.
2. Produção descreve a experiência que o jogador deve conseguir ter, o responsável principal, as dependências, os ficheiros, o teste de aceitação e os limites. Escolher a menor fatia que se possa experimentar no Unreal.
3. Ativar apenas os especialistas necessários. Em regra um, no máximo dois em simultâneo. Trabalhos pequenos e dependentes ficam com o orquestrador. As responsabilidades são estáveis, os agentes são temporários e não subdelegam. Um único responsável pode acumular áreas.
4. Num pedido transversal, combinar primeiro as interfaces entre departamentos. Por exemplo, Veículos define o estado da saída em movimento, Animação trata da transição e QA verifica em solo e em rede que o condutor fica a pé e o carro continua livre.
5. Cada especialista devolve alterações, evidência, limitações e dependências. Produção verifica o conjunto e regista o estado de cada entrega relevante. Se um pedido mudar, atualizar a tarefa e informar quem estiver a trabalhar nela.

### Referências externas

Confirma primeiro as decisões aprovadas, os recursos locais e as autorizações aplicáveis. Se ficar uma questão da tabela por resolver, consulta por iniciativa própria a página ou exemplo mais específico da fonte indicada. Para assim que tiveres evidência suficiente. Dispensa pesquisa em correções rotineiras e na aplicação de padrões já definidos.

| Decisão em aberto | Onde procurar e o que comparar |
| --- | --- |
| Which UI layout, flow, feedback or transition fits the task? | Automatically consult **both** [Game UI Database](https://www.gameuidatabase.com/) and [OpenGame GUI](https://opengame.io/gui) before proposing or implementing any unresolved UI decision. Compare relevant PC examples from each, even if the first search looks sufficient. Use the specialist sources below where applicable. |
| Como tornar um aviso legível ou uma ação acessível? | [Game Accessibility Guidelines](https://gameaccessibilityguidelines.com/) para escolher um teste de contraste, redundância de sinais ou controlos. |
| Como construir um efeito de água, nevoeiro ou distorção? | [Shadertoy](https://www.shadertoy.com/) para estudar a técnica e avaliar o custo de uma implementação própria no Unreal. |
| Que curva usar numa transição de menu ou câmara? | [Easings](https://easings.net/) para comparar aceleração e travagem à mesma duração. |
| Como calcular rotas, custos de percurso ou vizinhanças? | [Red Blob Games](https://www.redblobgames.com/pathfinding/) para comparar algoritmos com os requisitos do mapa. |
| Como separar estados, eventos ou responsabilidades no código de jogo? | [Game Programming Patterns](https://gameprogrammingpatterns.com/contents.html) para comparar alternativas com as soluções nativas do Unreal. |
| Que abordagem já foi testada em produção para um problema complexo de rede, animação ou desempenho? | [GDC Vault](https://www.gdcvault.com/free) para procurar uma sessão pública com condições comparáveis e formular uma hipótese testável. |

Indica a ligação concreta e a decisão ou teste que fundamentou. Se a fonte estiver inacessível, procura uma alternativa pública equivalente ou assinala a limitação. Preserva a identidade, as aprovações e os testes do projeto. Não envies material privado nem incorpores código ou recursos externos sem verificar a licença e a atribuição.

### Departamentos

| Responsável | Área e limites | Evidência pedida |
| --- | --- | --- |
| Design de jogo | Objetivos, regras, economia, modos, ritmo da partida e equilíbrio. | Cenário jogável e critério mensurável para avaliar a alteração. |
| Direção de arte | Coerência visual, formas, paleta, luz e proporções. O barro mate (C2) foi retirado a 17 de dezembro de 2026 e a nova direção está por aprovar. A referência do Maré GT verde fica em arquivo. A 20 de dezembro de 2026 saiu o Maré GT original (ID 0). Mantém o Tidal GT da garagem (ID 6, 130 km/h), incluindo a malha mare.fvc e o áudio Tidal_GT. | Estudos comparáveis com luz e câmara equivalentes no Unreal. Validar mudanças de identidade com o jogador antes de as propagar. |
| QA | Testes de regressão, rede, orçamento de fotogramas e capturas nativas. Pode rejeitar uma integração com erro reproduzível. | Cenário, ambiente, hash e resultado. Registar o que ficou por testar. |
| Assets | Catálogo, modelos, materiais, personagens, provador e origem/licença dos recursos. | Entrada acessível no Menu de Administrador (`K`), escala e materiais validados no Unreal. |
| Veículos | Condução, derrapagem, saída, ocupantes, colisões, mala e replicação. | Testar ocupação, inércia, obstáculos e divergências em rede. Testar os modelos disponíveis em AShadyportCar::GarageCars. |
| Combate e física dos impactos | Regras fictícias da partida, resposta visual aos eventos, sincronização, conforto e acessibilidade. | Testes com alvos de jogo, consistência de eventos cliente/servidor e legibilidade. |
| Animação | Mãos, rig, locomoção, transições e câmara. | Terceira pessoa em movimento, sobre os dois ombros. O jogo corre sempre com o movimento completo, sem opção de movimento reduzido. Preservar o ragdoll aprovado. |
| Interface | Navegação, HUD, menu e definições. | Capturas nativas em formatos distintos, rato e teclado. Dicas de teclas da partida só em Definições. |
| Áudio | Captação, licenças, mistura e variação. | Audição na partida. Não integrar as misturas de Assets/Partilhados/Audio/Estudos recusadas. |
| Engenharia e rede | Arquitetura Unreal, autoridade do servidor, replicação, persistência, desempenho e ferramentas. | Testar ligações, reconexão, perfis antigos e compatibilidade da entrega quando aplicável. |

### Revisão e entrega

Usar os estados **Pedido → Em produção → Em revisão → Validado → Entregue**. Uma falha reproduzível volta ao responsável com passos, resultado esperado e observado. Uma aprovação artística depende do jogador. Um teste técnico só confirma o que mediu. Identificar sempre os estudos que ainda não entram na partida.

Um dono por ficheiro de cada vez. Uma raiz, uma fila de compilação e um pacote Windows. Os agentes não publicam versões próprias. Produção valida o mesmo executável que promove, regista o hash e os testes na conversa de entrega e preserva as sessões abertas. Para revisão visual, usar o jogo nativo ou capturas do Unreal. O navegador pode apresentar as capturas sem recriar a cena.
