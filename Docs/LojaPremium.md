# Shadyport · Loja premium e Shady Credits

**Especificação aprovada · v1.0** · [Arquitetura e operações](LojaPremium/Arquitetura.md) · [Implementação e testes](LojaPremium/Entrega.md)

O plano comercial e a proposta 1, **Maré**, estão aprovados. A implementação inicial no Unreal usa exclusivamente créditos simulados. A abertura de vendas exige validação própria.

## O que o jogador compra

A Alpha começa gratuita. O dinheiro de [jogo na Bahia](Economia.md) continua a pagar armas, munições, proteção, capacidade, consumíveis e progressão. Os Shady Credits (SC) pagam aparência e o passe. A moeda é virtual e dispensa uma malha 3D. A conta mantém a propriedade dos cosméticos após morte, detenção, reinstalação e saída do catálogo.

Não existe câmbio entre as economias, levantamento de SC, revenda, transferência direta de saldo ou caixas aleatórias pagas. Não se vende acesso a equipamento funcional, proteção de saque, progressão acelerada, mais espaço ou qualquer outra vantagem competitiva. O preço e a raridade da aparência nunca alteram a arma.

A Steam é a primeira plataforma. A passagem a jogo pago continua em avaliação. Segundo as [regras de preço da Steam](https://partner.steamgames.com/doc/store/pricing?language=english), quem já tiver a licença gratuita do jogo principal mantém o acesso. Recomenda-se o [Steam Playtest](https://partner.steamgames.com/doc/features/playtest) separado para os testes gratuitos. Antes de vender, confirmar AppID, continuidade das contas e licenças. Não vender acesso ao Playtest nem anunciar o jogo futuro como benefício exclusivo sem essa confirmação.

## Carteira e preços

Referência de 100 SC por euro. Os nomes dos escalões são de trabalho. O preço de venda em cada moeda depende da plataforma. A loja mostra o equivalente monetário de referência, o saldo disponível, o preço final confirmado pela plataforma e qualquer sobra de SC.

| Pack | Preço | Base | Bónus | Entrega |
|---|---:|---:|---:|---:|
| Mini | 1,99 € | 200 | 0 | 200 SC |
| Small | 4,99 € | 500 | 0 | 500 SC |
| Medium | 9,99 € | 1 000 | 5% | 1 050 SC |
| Large | 19,99 € | 2 000 | 10% | 2 200 SC |
| Extra Large | 49,99 € | 5 000 | 15% | 5 750 SC |
| Ultimate | 99,99 € | 10 000 | 20% | 12 000 SC |

O carregamento exato cobre apenas o défice, sem bónus, se a moeda e a plataforma o permitirem. Caso contrário, apresentar o menor pack suficiente, o custo e o saldo final. Os créditos comprados nunca expiram.

| Artigo | Preço em SC |
|---|---:|
| Autocolante / amuleto | 100 / 200 |
| Skin de arma simples / rara / épica / lendária | 300 / 500 / 800 / 1 200 |
| Peça de roupa / conjunto completo | 300–500 / 1 000 |
| Emote | 300 |
| Personalização de veículo | 800–1 500 |
| Bundle temático | 2 000 |
| Passe premium | 1 000 |

O catálogo permanente admite destaques, eventos e promoções. Impedir duplicados. Nos conjuntos, mostrar os componentes já adquiridos e descontar a respetiva parte proporcional. O servidor guarda a repartição do preço por componente e o arredondamento em SC inteiros. Se o jogador já possuir tudo, abrir a Coleção.

### Temporada, adesão e fundadores

| Oferta | Preço | Conteúdo e compromisso |
|---|---|---|
| Passe gratuito | 0 SC | 12 recompensas, incluindo uma skin e 100 SC |
| Passe premium | 1 000 SC | 50 recompensas adicionais, incluindo seis skins e 600 SC adicionais |
| Shady Club | 9,99 € por mês | 1 000 SC, uma skin, um acessório, distintivo enquanto ativo e recompensas por antiguidade. Passe à parte |
| Founder's Pack | 19,99 € uma vez por conta | 1 500 SC, conjunto, skin de arma, matrícula cosmética e distintivo. Disponibilidade limitada à Alpha comercial |

Cada temporada dura três meses e tem 50 níveis comuns. Jogar progride em ambos os percursos. Comprar tarde dá acesso aos prémios premium já conquistados. Atribuir cada recompensa uma única vez. Os 700 SC totais incluem os 100 gratuitos. Para a primeira versão, entregar automaticamente no fecho os prémios conquistados em percursos elegíveis. O piloto testa dez níveis.

O Club começa com 30 dias de adesão manual se a [renovação automática](https://partner.steamgames.com/doc/store/pricing/subscriptions?l=english) ficar por validar. Mostrar claramente a modalidade e a data de fim ou renovação antes de cobrar. Cancelar mantém os cosméticos e créditos recebidos. Exigir capacidade de produção mensal antes de abrir vendas.

### Emissão e controlo

Registar separadamente compra, bónus, passe, Club, eventos, compensações e testes. A conta vê o total e a composição. Inicialmente só a base paga diretamente financia presentes. Na oferta, mostrar o saldo elegível. Os restantes lotes permitem compras pessoais. Lotes de teste só existem fora de produção.

Limitar recompensas gratuitas por conta e evento com registo único. Medir emissão, consumo, saldos acumulados, origem dos pagamentos em SC, renovação de passes e possível substituição de packs pelo Club. Se a emissão gratuita deslocar compras, ajustar campanhas futuras preservando os saldos existentes.

## Experiência no PC

Seguir [Tambor](Identidade/Menu.md), [Contentor](Identidade/Tipografia.md), [Sal & Cobalto](Identidade/Paleta-Sal-Cobalto.md) e [Bruma](Identidade/HUD.md). Título Shadyport isolado. Reutilizar os sons aprovados do menu. Inglês principal e português de Portugal opcional, incluindo mensagens de falha. Garantir rato, teclado, foco visível e regresso à seleção anterior.

| Destino | Acesso |
|---|---|
| Menu principal, lobby e casa | Loja, Coleção, saldo e botão + |
| Vestuário | Coleção e passagem contextual à loja |
| Bahia | Sem loja, publicidade ou SC no HUD |
| Pátio privado de experimentação | Regresso ao artigo sem saldo comercial no HUD |

Enquanto o lobby e a casa aguardarem integração, usar o menu e a base disponível. A Coleção não depende da compra de uma casa.

**Navegação.** Destaques, personagens, armas, veículos, equipamento, casa, emotes, conjuntos, passe, Shady Club e Shady Credits. Disponibilizar pesquisa, filtros, preço, descrição, compatibilidade e estados de compra, promoção, propriedade, equipamento, indisponibilidade e incompatibilidade.

### Percurso de referência

1. Abrir o produto, rodar, aproximar e comparar com o visual equipado. Quando aplicável, experimentar no Pátio da Foz privado e regressar ao mesmo produto. Descartar estado temporário, sem saque, progressão ou propriedade.
2. Com 850 SC para uma skin de 1 200 SC, mostrar a falta de 350 SC. Oferecer 350 por 3,50 € quando possível ou 500 por 4,99 €, todos os packs e cancelamento.
3. Regressar ao artigo após carregar. A compra continua por confirmar. Mostrar saldo atual, débito e saldo final de 0 ou 150 SC, conforme o percurso.
4. Manter a confirmação durante um segundo. Largar antes cancela. Se mudar o preço, renovar a proposta e pedir nova confirmação. Uma operação pendente bloqueia repetições acidentais.
5. Após confirmação do serviço, apresentar recibo, saldo, Equipar agora, Ver na coleção e Continuar a comprar. A animação nunca determina a entrega. Em falha de ligação, recuperar a encomenda antes de permitir repetir.
6. No histórico, apresentar ID, data e hora, produto ou origem, montante, moeda, variação, saldo final e estado. Para dinheiro real, incluir referência ao recibo da plataforma.

### Coleção e integridade competitiva

- Guardar até 20 conjuntos gratuitos por profissão. Criar, editar, duplicar, eliminar, dar nome, marcar favoritos e permitir rotação aleatória opcional antes de entrar em jogo. Restaurar o último visual de cada perfil.
- Roupa comum, acessórios, emotes e skins são partilhados quando compatíveis. Reservar uniforme e distintivo policiais à polícia, máscara de assalto ao ladrão e uniformes profissionais civis ao civil. As regras do perfil prevalecem.
- A aparência não ocupa espaço de inventário. Possuir uma skin permite utilizá-la sobre o equipamento compatível que o jogador obtiver. Não concede o equipamento.
- Aplicar a escolha pessoal ao equipamento preparado. Uma arma saqueada conserva a aparência do anterior proprietário só durante a partida. Ao regressar, usar uma aparência própria ou a predefinida. Aplicar a regra a outros equipamentos e veículos compatíveis.
- Reprovar cosméticos que afetem colisões, hitboxes, dimensões funcionais, identificação, visibilidade de equipamento, camuflagem competitiva, animações, sons relevantes, campo de visão, recuo ou precisão. Preservar a [câmara](Identidade/Camera.md) e a [mira](Identidade/Mira.md).

### Devoluções e presentes

**Devolução voluntária.** Três por ano, até sete dias após a compra elegível. Remover o direito, desfazer a seleção ativa e restaurar os SC por origem. Excluir presentes entregues, benefícios consumidos e passes com prémios reclamados da via automática. Encaminhar exceções para suporte. Distinguir esta política dos reembolsos em dinheiro e preservar os direitos legais aplicáveis. Fixar a contagem anual e o tratamento de conjuntos antes de abrir vendas.

**Presentes.** Oferecer cosméticos ou conjuntos elegíveis, com mensagem opcional, após 72 horas de amizade verificável. Máximo inicial de cinco por dia. Verificar no servidor a origem dos SC, os limites, a propriedade do destinatário e a elegibilidade no momento da entrega. Bloquear duplicados. Se não for possível comprovar a antiguidade, manter a oferta indisponível. Sem oferta direta de saldo.

## Leitura financeira

Para simular vendas em Portugal continental, dividir o preço com IVA por 1,23 e multiplicar por 0,70. São hipóteses de 23% de IVA e 30% de comissão. Confirmar território, contrato e ajustes no [relatório da plataforma](https://partner.steamgames.com/doc/finance/taxfaq). Não confundir o resultado com lucro pessoal. Reembolsos, retenções, produção, infraestrutura e impostos sobre resultados ainda contam.

| Preço pago | 1,99 € | 4,99 € | 9,99 € | 19,99 € | 49,99 € | 99,99 € |
|---|---:|---:|---:|---:|---:|---:|
| Após IVA e comissão, estimativa | 1,13 € | 2,84 € | 5,69 € | 11,38 € | 28,45 € | 56,90 € |

Simulação por 10 000 jogadores mensais. A despesa média refere-se apenas a packs. O Club é contado à parte. Uma compra em SC nunca entra de novo como venda em dinheiro.

| Cenário | Compram packs | Média | Aderem ao Club | Faturação | Após IVA e comissão |
|---|---:|---:|---:|---:|---:|
| Conservador | 2% | 10 € | 0,5% | 2 499,50 € | 1 422,48 € |
| Intermédio | 5% | 15 € | 2% | 9 498 € | 5 405,37 € |
| Otimista | 8% | 20 € | 4% | 19 996 € | 11 379,84 € |

Tratar as taxas como hipóteses até existirem dados reais. Para decisões de despesa fixa, partir do cenário conservador. Ver os [custos e critérios de abertura](LojaPremium/Entrega.md).
