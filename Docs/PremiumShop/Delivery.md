# Loja premium · Implementação e validação

[Especificação comercial](../PremiumShop.md) · [Arquitetura e operações](Architecture.md)

**MVP aprovado** — fases 0 a 2 em Unreal Development, apenas com dinheiro simulado, sem contratar alojamento. A preview de browser serve a escolha da interface. A conclusão de cada fase exige evidência na versão integrada do projeto.

## Maré · versão de desenvolvimento

A proposta 1 foi escolhida. Abre a loja no menu ou com F6. Na base local, K → Economia dá acesso às operações de teste. Um perfil novo recebe 850 SC. Para testar o fluxo completo, escolhe Solstice por 1 200 SC, carrega os 350 SC em falta, confirma a compra separadamente e equipa o acabamento. O carregamento, por si só, não entrega a skin. O dinheiro da Bahia fica intacto.

O fornecedor [local](../../Source/Shadyport/Commerce/ShadyportLocalCommerce.cpp) guarda os dados em `Saved/CommerceSimulation`. A reposição no K exige repetir a ação dentro de quatro segundos. Os [conjuntos](../../Source/Shadyport/Commerce/ShadyportSCOutfits.cpp) ficam separados por profissão. O [visor](../../Source/Shadyport/UI/ShadyportSCView.cpp) aplica cor ao material do modelo existente. A opção de ensaio usa a TestZone privado e Esc volta à loja.

**Cobertura atual.** Seis acabamentos de armas, pacotes de SC, histórico, favoritos, conjuntos e simulações de passe, Club, fundador e oferta a um destinatário de teste. Sem cobranças ou renovação real. A propriedade é local. Não há recuperação por conta após reinstalação, sincronização com outros jogadores ou transferência visual no saque. Faltam os outros 22 artigos do catálogo piloto, a produção artística das recompensas e a validação de rede e desempenho. As fases abaixo continuam a descrever o objetivo completo.

**Reprodução na raiz** com o módulo Development atualizado e perfis isolados em `output/commerce-*`.

```powershell
python Tests/languages.py
python Tools/RunTest.py -n 1 -- Tests/commerce.py
python Tools/RunTest.py -n 1 -- Tests/commerce.py --render --size 1366x768
python Tools/RunTest.py -n 1 -- Tests/commerce.py --render --size 1920x1080
```

O teste visual invoca ações do widget e envia teclas ao controlador. A confirmação é chamada diretamente, pelo que o teste não mede o tempo de pressão do botão.

## 0 · Base técnica

Inventariar o estado real da raiz e os acessos disponíveis no menu, base, lobby e casa. Identificar os IDs estáveis de cada cosmético e o equipamento compatível. Definir o contrato de serviço com erros, estado pendente e recuperação antes da primeira página. Registar uma referência de desempenho e uma cópia controlada do perfil de teste. Manter a [economia da Bahia](../Economy.md) e [regras de comércio](../../Source/Shadyport/Gameplay/ShadyportTradeRules.h) fora do âmbito de alterações.

**Saída.** Identificadores, dependências e perfil de simulação separados. Definir as combinações de modelos, veículos e profissões a validar e inventariar as ausências.

## 1 · Carteira e simulação local

Os caminhos seguintes são relativos a `Source/Shadyport/`. São nomes propostos para a implementação e podem ser consolidados quando houver responsabilidades partilhadas.

| Componente novo | Responsabilidade |
|---|---|
| Commerce/ShadyportCommerceTypes.h, ShadyportCommerceProvider.h | IDs, contratos e respostas |
| Commerce/ShadyportCommerceSubsystem, ShadyportLocalCommerce | Coordenação e fornecedor simulado |
| Commerce/ShadyportWallet, ShadyportTransactions | Lotes, encomendas, recibos e devoluções |
| Commerce/ShadyportCatalog, ShadyportEntitlements | Ofertas e direitos |
| Commerce/ShadyportCommerceSave | Perfil de teste isolado e versionado |

Integrar a secção Economy em [ShadyportAdminMenu.cpp](../../Source/Shadyport/UI/ShadyportAdminMenu.cpp) e [respetivo cabeçalho](../../Source/Shadyport/UI/ShadyportAdminMenu.h). Permitir adicionar, definir e limpar SC de teste, desbloquear um cosmético ou todos, simular passe e Club, compra, reembolso, falha e pendência, ver movimentos e repor a conta de teste. A reposição não toca no inventário do jogo. Rever [dependências do módulo](../../Source/Shadyport/Shadyport.Build.cs) apenas se necessário.

**Saída.** Atribuir 10 000 SC e gastar 800 deixa 9 200. Repetir a encomenda mantém o saldo. Insuficiência, falha e duplicado não alteram a propriedade. Reiniciar conserva o estado de teste. Repor só apaga o perfil simulado selecionado. Verificar os prazos, o limite das devoluções e a origem dos lotes.

## 2 · Loja jogável e conteúdo piloto

1. **Navegação e compras.** Integrar [menu](../../Source/Shadyport/UI/ShadyportMenu.h), [HUD](../../Source/Shadyport/UI/ShadyportHUD.cpp), [Tambor](../../Source/Shadyport/UI/ShadyportDrumMenu.h) e [cartões e navegação](../../Source/Shadyport/UI/ShadyportStore.h). Criar em UI as páginas ShadyportPremiumStore, ShadyportCreditPage, ShadyportPurchaseDialog e ShadyportPurchaseHistory.
2. **Inspeção e ensaio.** Reutilizar [Studio](../../Source/Shadyport/UI/ShadyportStudio.h) e [Vestuário](../../Source/Shadyport/UI/ShadyportGalleryUI.cpp). Criar Commerce/ShadyportTrial para a sessão privada da TestZone. Conservar seleção, posição e filtros no regresso.
3. **Coleção.** UI/ShadyportCollection, Commerce/ShadyportCosmetics e ShadyportLoadouts aplicam preferências, perfis, favoritos, equipamento e regras de saque. Nenhuma seleção local pode conceder um direito.
4. **Benefícios simulados.** UI/ShadyportSeasonPass, UI/ShadyportClub e Commerce/ShadyportRewards. Incluir dez níveis de ensaio, adesão, fundadores, presentes entre perfis de teste e histórico.
5. **Idiomas e registo.** Introduzir as traduções em [ShadyportPortuguese.inl](../../Source/Shadyport/Core/ShadyportPortuguese.inl). Verificar no K todos os novos itens aplicáveis, incluindo geração e equipamento. Guardar os originais em Assets por família e distinguir conteúdo temporário do aprovado.

| Catálogo piloto | Quantidade |
|---|---:|
| Skins de arma | 6 |
| Peças de roupa | 6 |
| Conjuntos completos | 2 |
| Skins de veículo | 3 |
| Skins de mochila | 2 |
| Emotes | 3 |
| Acessórios de perfil | 4 |
| Bundles | 2 |
| **Total** | **28** |

Os seis packs, passe, Club e Founder's Pack são ofertas adicionais. A validação funcional pode começar com os recursos instalados. Não fechar a produção artística com referências provisórias. Seguir as aprovações do projeto para arte, som e animação.

**Saída.** Completar o percurso de compra e as verificações de coleção, TestZone, rede, idiomas, regressão e desempenho descritas abaixo. O MVP termina aqui.

## 3 · Backend e administração

Começar em ambiente local. Prever Services/Commerce para o serviço modular, Services/Database/Migrations para PostgreSQL e Services/Admin para o painel web. Confirmar a localização antes de integrar.

Ordem de dependência — identidades e migrações, carteira, catálogo, encomendas, direitos, cliente remoto, painel com permissões e auditoria, campanhas, suporte, reconciliação, risco, relatórios e recuperação. Aplicar o [contrato comercial](Architecture.md).

**Saída.** Recuperar compras numa instalação limpa. Rejeitar preços arbitrários, pedidos entre contas e operações sem autorização. Testar duas sessões com saldo para uma compra, retoma parcial de compensações e restauro isolado de uma cópia de segurança. Demonstrar os interruptores de emergência sem interromper a Bahia.

## 4 · Integração Steam em sandbox

Validar autenticação, conta automática, mercado, moeda, pagamentos, autorização e reconciliação no [ambiente de teste da Steam](https://partner.steamgames.com/doc/features/microtransactions/implementation). Confirmar suporte para o valor exato, adesão mensal e distribuição do pack de fundador. O projeto não assume que estes contratos já estejam disponíveis.

**Saída.** Testar autorização recusada, timeout, queda após cobrança, reinício antes de entregar, resposta repetida, liquidação tardia, devolução e contestação. Verificar que o sandbox não cobra dinheiro nem entrega direitos em produção.

## 5 · Abertura comercial progressiva

Alpha interna com carteira fictícia → Alpha fechada com contas de teste → Founder's Pack → packs e cosméticos → temporada completa → Shady Club. Avaliar estabilidade, procura e capacidade de produção antes de cada ativação. Distribuição dinâmica de assets, programa de criadores, outras plataformas, previsões avançadas e automação inteligente de suporte ficam fora do MVP.

**Antes de cobrar**, confirmar distribuição e licenças, identidade, segregação, reconciliação, devoluções e disputas, persistência após reinstalação, catálogo definitivo, equidade competitiva, MFA e permissões, recuperação de backups e suspensão remota. Rever termos, fiscalidade, proteção de dados e do consumidor. Exigir autorização expressa para comercializar. Nenhum commit ou teste autoriza um lançamento.

## Orçamento de planeamento

| Componente | Local | Alpha online, USD/mês | Produção inicial, USD/mês |
|---|---:|---:|---:|
| Serviço comercial | 0 | 7–25 | 25–85 |
| PostgreSQL | 0 | 19–55 | 55–100 |
| Plano de alojamento | 0 | 25 | 25 |
| Painel | 0 | 0–7 | 7–25 |
| Armazenamento adicional e backups | 0 | 5–15 | 15–50 |
| Monitorização e email | 0 | 0–20 | 20–60 |
| **Total** | **0** | **56–147** | **147–345** |

Estimativas do briefing baseadas na [Render](https://render.com/pricing). Rever preços, impostos, câmbio, tráfego e disponibilidade antes de contratar. Excluem servidores da Bahia, equipa, produção artística, ferramentas pagas e contabilidade. O teto de alojamento autorizado no MVP é 0 €.

## Comparação das cinco propostas

**Hipótese.** Ao encontrar um artigo acima do saldo, o jogador percebe a diferença entre carregar e comprar, escolhe sabendo quanto sobrará e volta ao artigo sem perder a seleção. A hipótese falha se achar que o carregamento já o comprou, não encontrar o custo final ou se perder no regresso.

No Chrome de desktop comparar Maré, Sal, Arsenal, Miradouro e Mosaico à mesma resolução, com o mesmo artigo e saldo. Alternar com 1–5. Usar ←/→ para percorrer a seleção, Inspeção para comparar o acabamento com o original, Esc para voltar e Repor para recomeçar. Comparar primeiro a localização do preço e da ação, depois o regresso à seleção e o acesso à Coleção.

Ensaiar duas vezes a skin Solstício de 1 200 SC com 850 SC iniciais. Primeiro carregar 350, depois repetir com 500 após repor. Cancelar uma confirmação curta, concluir mantendo um segundo e verificar os dois movimentos. Os saldos finais devem ser 0 e 150 SC. A simulação usa ilustrações 2D e dados em memória. O ensaio 3D e a persistência pertencem ao Unreal.

## Matriz de aceitação

| Área | Evidência exigida antes de dar como integrada |
|---|---|
| Carteira e compras | Saldos exatos, insuficiência, cancelamento, mudança de preço, falha parcial, duplicados, reinício e histórico |
| Coleção | 20 conjuntos por profissão, limite, troca de perfil, favoritos, restrições e rotação sem perda de escolhas |
| Presentes | Limites de 72 horas e cinco por dia, saldo elegível, compra concorrente pelo destinatário e presente sem duplicação |
| Devoluções | Fronteiras de sete dias e três por ano, restauração dos lotes, equipamento ativo, bundles e exceções |
| Temporadas e Club | Compra tardia, fim de época, repetição da reclamação, prémios de 700 SC no percurso completo, renovação, expiração e cancelamento |
| TestZone e rede | Dois clientes, aparência do equipamento saqueado, regresso sem direito indevido, ensaio isolado e sem recompensas |
| Interface | PC, rato, teclado, retorno e foco, EN e PT-PT, textos longos, vazio, indisponível, pendente e recuperação |
| Integridade | Dinheiro da Bahia, inventário, lojas existentes, mira e câmara preservados. Sem SC na partida |
| Desempenho e animações | A/B após aquecimento, condições equivalentes, FPS, tempos de fotograma e memória. Aplicar o protocolo de anatomia, pegas, perfis, ombros e rede do projeto a ações novas |
| Operações | Permissões mínimas, auditoria, reconciliação, operações em massa retomáveis, incidentes e restauro verificado |

Prever testes reutilizáveis em Tests/commerce_wallet.cpp, commerce_transactions.cpp, commerce_catalog.cpp, commerce_refunds.cpp, commerce_loadouts.cpp, commerce_rewards.cpp, Commerce.ps1 e commerce_multiplayer.py. Executar [idiomas](../../Tests/languages.py) nas alterações ao jogo. Usar Development, filas e limites da raiz conforme [AGENTS.md](../../AGENTS.md), com resultados por execução em output/. Registar cobertura, falhas e ausências. Testes do browser não aprovam o motor.
