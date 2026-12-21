---
name: shadyport-ui
description: Use for Shadyport menus, settings, inventory, HUD, maps, icons and UI transitions. Reuse approved local references and Unreal components. Automatically consult both Game UI Database and OpenGame GUI for unresolved UI decisions.
---

# Interface do jogo

Lê os AGENTS.md aplicáveis e confirma o estado local. Os nomes do projeto são termos de pesquisa. Preserva a marca em uso e os identificadores técnicos durante a migração.

## Encontrar referências

Executa `python scripts/catalog.py inventario` a partir desta pasta. Sem argumento lista as áreas. Usa várias áreas para ecrãs compostos. Abre as imagens relevantes e lê as decisões nos documentos antes de consultar o código. O catálogo aponta para os originais e assinala ausências. Quando uma referência faltar, procura o novo caminho nos documentos. Distingue sempre estudo, escolha aprovada e implementação em execução.

Para exploração, mostra até três imagens existentes relevantes com a origem e explica que elemento reutilizarias de cada uma. Se a escolha já estiver documentada, segue-a. Para definir ou rever direção artística ou gerar ou atualizar previews, se o pedido vier do Codex, aplica primeiro a regra de autorização explícita e delegação ao Astra 6.3 do AGENTS.md do jogo. Em comparações autorizadas, mantém conteúdo, estado e resolução iguais nas cinco propostas e separa a versão anterior. Segue a base de previews aprovada, se existir (o antigo Estaleiro 07 foi retirado), e as regras de captura Unreal.

After the catalogue, automatically consult both libraries for every unresolved UI decision before proposing or implementing a solution. Follow the [Studio lookup](../../../Docs/Rules/Studio.md#referências-externas) and use only public search terms.

1. Search [Game UI Database](https://www.gameuidatabase.com/) by screen type or comparable PC game. Inspect the relevant states and actions.
2. Search [OpenGame GUI](https://opengame.io/gui) through the `opengame-gui` MCP with `search_screens` or `search_sets`. Use `get_screen` for details and `get_gameplay_video` when timing matters. Use the website if MCP is unavailable. Distinguish inspired examples from original game captures.

Compare how each example handles the same player task. Link the examples and state what they informed. If either library is inaccessible or has no relevant match, report the gap and continue with the other and a suitable public alternative. Keep approved Shadyport decisions intact. Also use Game Accessibility Guidelines for legibility and controls or Easings for transitions when applicable.

## Aplicar e verificar

- Identifica a tarefa do jogador, os dados reais, a ação principal e as formas de sair. Localiza o código que desenha o ecrã e o que recebe o input. Confirma que estão ativos antes de editar.
- Reutiliza os estilos, tipos, ícones e controlos locais. Mantém texto, fundo e ícones independentes. Consulta as decisões atuais de tipografia e paleta mesmo quando uma captura antiga diverge.
- Para implementação pedida, altera o código do jogo. Verifica no Unreal a escala de jogo, teclado, rato, foco, retorno e persistência quando aplicável. Testa texto longo e estados vazio, indisponível e selecionado se existirem. Para ícones verifica 16, 24 e 32 px.
- Indica referências usadas, alterações e verificações realizadas. Distingue validação do catálogo de validação no motor. Regista decisões novas apenas após aprovação.
