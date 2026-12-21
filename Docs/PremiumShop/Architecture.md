# Loja premium · Arquitetura e operações

[Especificação comercial](../PremiumShop.md) · [Fases e validação](Delivery.md)

## Responsabilidades e ambientes

O cliente Unreal Engine 5.9 apresenta a loja, recolhe intenções e mostra a resposta confirmada. Um subsistema comercial C++ consome o mesmo contrato através de um fornecedor local simulado ou de HTTPS e JSON. A conta Shadyport nasce automaticamente após a validação da identidade Steam pelo backend. Separar o ID da conta das identidades externas permite ligar outras plataformas no futuro.

O serviço comercial modular em ASP.NET Core e C# gere o catálogo, carteira, direitos, suporte e integração com a Steam. PostgreSQL guarda o histórico. O painel privado Next.js e TypeScript usa a API administrativa. Os servidores de partida verificam o direito de usar cada visual e o perfil compatível, sem receber permissões de cobrança.

| Ambiente | Autoridade | Pagamentos | Ferramentas comerciais K |
|---|---|---|---|
| Local | Perfil simulado isolado | Simulação | Disponíveis |
| Testes | Backend e base de dados de teste | Sandbox Steam | Só para contas autorizadas |
| Produção | Backend e PostgreSQL gerido | Plataforma comercial | Sem permissões de emissão |

Separar dados, origens de rede, identidades, encomendas e credenciais. Nunca migrar saldo nem propriedade de teste. Uma compilação Development ou uma tecla local não autorizam operações financeiras. Segredos da plataforma ficam no servidor. Se o comércio estiver indisponível, suspender novas compras, distinguir ausência de resposta de saldo zero e preservar a partida. Usar o visual predefinido quando a autorização estiver indeterminada.

## Dados e invariantes

| Domínio | Tabelas previstas |
|---|---|
| Contas e identidades | `accounts`, `platform_identities` |
| Contabilidade | `wallets`, `wallet_entries`, `credit_lots` |
| Produtos e publicação | `products`, `product_prices`, `catalog_releases`, `promotions` |
| Pagamentos | `orders`, `payments`, `refunds` |
| Coleção | `entitlements`, `loadouts`, `favorites`, `gifts` |
| Progressão | `seasons`, `season_progress`, `reward_claims`, `memberships` |
| Operações | `support_tickets`, `risk_events`, `admin_audit_log` |

- Guardar SC inteiros e dinheiro em unidades mínimas da moeda, com código da moeda. Guardar versão do catálogo, preço, descontos e distribuição por componente na encomenda.
- O saldo é reconciliável com os movimentos. Para cada débito, conservar os lotes utilizados. Nunca apagar movimentos para corrigir o saldo. Lançar movimentos compensatórios ligados ao original.
- Garantir unicidade por plataforma, ambiente e identificador de pagamento, por entrega de encomenda, por recompensa de conta/temporada/nível/percurso e por benefício mensal de conta/período. Impedir propriedade ativa duplicada.
- Serializar gastos concorrentes da carteira. Uma mutação repetida com a mesma chave e conteúdo devolve o resultado anterior. A mesma chave com conteúdo diferente é um conflito. Associar chaves à conta, operação e ambiente.
- Separar a licença do cosmético da instância funcional. A aparência temporária de saque ou de ensaio nunca cria um direito permanente.

## Contrato de serviço v1

A sessão autenticada identifica a conta. Nas operações de escrita, o cliente envia identificadores, versão da oferta e chave de idempotência. O servidor calcula preço e elegibilidade. A resposta inclui o ID da operação, estado, motivo quando aplicável, versão e saldo confirmado quando conhecido. Em caso de conflito de preço, devolver nova proposta para confirmação explícita.

| Operação | Resultado e condição |
|---|---|
| GET /v1/catalog | Catálogo publicado, filtrado pela versão instalada, mercado e período |
| GET /v1/wallet | Saldo confirmado, composição e parcela elegível para ofertas |
| GET /v1/collection | Direitos ativos, seleção e compatibilidade |
| POST /v1/orders | Criar encomenda de pagamento externo para o produto ou défice autorizado |
| GET /v1/orders/{id} | Recuperar estado da própria encomenda e respetivo recibo |
| POST /v1/purchases | Comprar com SC segundo a versão do preço |
| POST /v1/gifts | Revalidar destinatário e entregar um presente uma única vez |
| POST /v1/refunds | Validar operação original, política, prazo e origem dos lotes |
| GET /v1/transactions | Histórico paginado da conta |
| PUT /v1/loadouts/{id} | Validar proprietário, perfil, itens, favoritos e limites |
| GET /v1/seasons/current | Percursos, níveis, progresso e recompensas elegíveis |
| POST /v1/rewards/claim | Atribuição única, também no processamento de fim de época |
| GET /v1/membership | Adesão, período e modalidade de renovação |
| POST /v1/support/tickets | Criar pedido ligado às operações da própria conta |

### Dinheiro real → SC ou produto comercial

1. Confirmar identidade, ambiente, disponibilidade, preço e moeda. Criar uma ordem única em `Created`. Para o cliente Steam, seguir o [guia de microtransações](https://partner.steamgames.com/doc/features/microtransactions/implementation).
2. Iniciar a operação pela API, guardar a referência e passar a `AwaitingAuthorization`. A Steam apresenta a autorização. Uma recusa confirmada termina em `Cancelled`.
3. O aviso do cliente permite prosseguir para `Authorized` e `Finalizing`. Só o serviço comercial finaliza a operação e confirma a correspondência de conta, produto, montante e moeda com a encomenda.
4. Perante resposta incerta, conservar a operação pendente. Usar QueryTxn ou GetReport para recuperar o estado antes de nova tentativa. Um timeout por si só não significa `Failed`. Ver [ISteamMicroTxn](https://partner.steamgames.com/doc/webapi/isteammicrotxn).
5. Em `Paid`, entregar os lotes e direitos em transação local única com recibo e estado `Fulfilled`. Recuperar encomendas pagas sem entrega após reinício. Uma repetição devolve o recibo existente.
6. Reconciliar periodicamente alterações de liquidação, reembolsos (`Refunded`) e contestações (`Disputed`). Guardar progresso de leitura e deduplicar eventos. Rastrear benefícios derivados, incluindo ofertas e utilização parcial.

### SC → cosmético

Validar conta, produto, preço, propriedade, saldo e restrições. Numa única transação PostgreSQL, reservar os lotes elegíveis, registar o débito, atribuir direitos, emitir recibo e atualizar a carteira. Uma falha preserva o estado anterior. A interface consulta o resultado antes de repetir. No cancelamento antecipado da confirmação não se envia pedido.

Na devolução voluntária, validar a elegibilidade e efetuar em conjunto a reposição dos lotes originais, revogação do direito e atualização dos conjuntos. Quando o pagamento externo é revertido, compensar primeiro o saldo rastreável, rever os benefícios elegíveis e registar o remanescente pendente. Evitar compensar duas vezes a mesma perda.

## Painel privado e suporte

Exigir autenticação multifator, revogação de sessões, permissões verificadas no servidor e nova confirmação de identidade para ações críticas. Registar interveniente, instante, motivo, estado anterior, resultado e ID de correlação. Permitir consulta e correção auditável sem edição direta de saldos.

| Cargo | Alcance |
|---|---|
| Owner | Controlo global, finanças e permissões |
| Administrator | Operações comerciais e contas |
| Finance | Faturação, conciliação e relatórios |
| Store Manager | Produtos, campanhas e agendamento |
| Support | Pedidos e compensações limitadas |
| Moderator | Denúncias e sanções de comportamento, sem valores gastos |
| Analyst | Estatísticas agregadas |
| Developer | Desenvolvimento e testes sem emissão em produção |

**Jogadores.** Pesquisar por nome, SteamID ou ID Shadyport. Limitar os campos por cargo. Incluir criação, último acesso, estado, saldo por origem, compras, coleção, passe, adesão, ofertas, restrições, pedidos e intervenções. Antes de uma operação em massa mostrar contas afetadas e impacto, exigir motivo e confirmação reforçada. Cada conta recebe a compensação uma única vez, mesmo após retoma parcial.

**Catálogo.** Rascunho → Agendado → Publicado → Retirado, com suspensão imediata. Versões referenciam apenas assets conhecidos e instalados. Validar nomes EN/PT, compatibilidade, preços, prazo, descontos, acumulação, devoluções e oferta. Conservar versões e preços históricos. As campanhas admitem categoria, artigo, bundle, ocasião sazonal, bónus de carregamento, código, oferta de boas-vindas e evento comunitário. Mostrar impacto estimado e limites antes de publicar. Recusar preços negativos e gratuitidade acidental. Nunca simular descontos ou escassez.

**Suporte.** Dar ao jogador número, estado, prioridade, histórico e resposta no jogo. Antes de escalar créditos em falta, reconciliar a encomenda. Cobrir artigos desaparecidos, compras acidentais, devoluções, Club, presentes, conta comprometida, recurso de suspensão e problemas técnicos.

**Risco.** Não entregar pagamentos recusados. Reavaliar presentes suspeitos sem punir automaticamente o destinatário. Perante indícios de conta comprometida, restringir compras e ofertas. Avaliar fraude repetida e permitir contestação. Restaurar benefícios em falsos positivos. Separar sanções comerciais, comportamentais e competitivas.

**Emergência.** Permitir desligar no servidor carregamentos, compras em SC, presentes, devoluções automáticas, campanhas, produtos ou a loja inteira. Manter a reconciliação de cobranças anteriores e a continuidade das partidas.

## Relatórios e decisões de investimento

Dashboard com filtros temporais, comparações e exportação Excel/CSV sujeita a permissões. Separar faturação, IVA, comissões, ajustes, reembolsos, recebimentos reconciliados, despesas, resultado operacional estimado e consumo de SC. Agrupar por moeda ou converter com taxa e data identificadas. Uma renovação manual não entra no MRR automático.

Medir DAU, MAU, conversão, ARPU, ARPPU, retenção D1/D7/D30, cancelamentos, custo por jogador, compras por produto e saldo emitido por origem. O simulador de rentabilidade estima vendas adicionais para recuperar a produção de uma coleção, explicitando custos, bónus e créditos gratuitos. Rever privacidade, retenção de dados, fiscalidade, direitos do consumidor e termos de plataforma antes de produção.
