# Nomes em inglês · estado da renomeação

Estado a 21 de dezembro de 2026, ~08h30. Tudo está **local**: não houve commit nem push, por instrução do jogador. Nada foi posto no índice do git.

Objetivo: pastas, ficheiros e código do Shadyport em inglês. A tradução PT-PT, o texto da documentação e as exceções FUGA ficam como estão. O plano tem sete fases, de 0 a 6, aprovadas pelo jogador a 20/12. Os 31 nomes propostos também foram aprovados.

## Ferramentas

- [`Tools/rename_map.json`](../Tools/rename_map.json): o mapa PT→EN, com termos, decisões (todas aprovadas), identificadores C++, aliases e `runtime_keys`.
- [`Tests/english_names.py`](../Tests/english_names.py):
  - `report`: o que falta traduzir;
  - `check`: falha se houver referências partidas novas em relação à linha de base [`Tests/Fixtures/english_names_baseline.json`](../Tests/Fixtures/english_names_baseline.json), que tem hoje 48;
  - `propose <pasta>`: nomes propostos para uma pasta.

## Feito

| Fase | Resultado |
| --- | --- |
| 0 | Mapa, verificador e linha de base. |
| 1a | `Tools/Compilar.ps1`→`Build.ps1`, `Tools/Testar.py`→`RunTest.py`, `Tools/Copia.py`→`Copies.py`. Os nomes antigos reencaminham até à fase 6. Verbos em inglês no `Bulk.py` (`status edit ready start check success failure validated leave`) e no `Copies.py` (`reserve update release status`); os portugueses continuam aceites. AGENTS.md, Regras/Bulk.md, Regras/Desenvolvimento.md, skills, Docs e Tests atualizados. |
| 1b | 111 ficheiros e pastas de `Tools/` e `Tests/` renomeados, por exemplo `Tools/Chegada`→`Arrival`, `foz_*`, `barro*`→`clay*`, `*tambor*`→`*drum*`, `Tests/filas.py`→`queues.py`, `bahia_*`→`bay_*`, `*Slide.cpp`. Referências reescritas em 165 ficheiros (imports Python, scripts, docs, skills e comentários C++). No `Source/` só mudaram comentários, por isso a compilação não é afetada. |

Testes que passam depois da fase 1b: `Tests/queues.py`, `Tests/Compilar.ps1` (fila), `Tests/QueueGuard.ps1`, `test_layout`, `regras_agentes`, `idiomas` (1737/0) e `english_names` (0 novas).

## Por fazer

1. **Restos da fase 1**: feitos a 21/12 (fase 1c). 24 nomes, entre eles `Tools/Rua` → `Street`, `Tools/Cais` → `Wharf`, `Tools/Ficha` → `Booking`, `Tools/Atalhos` → `Shortcuts` (o argumento `-Tecnicos` é `-Technical`), `Tests/idiomas.py` → `languages.py`, `pele.py` → `skin.py`, `regras_agentes.py` → `agent_rules.py` e `Tests/Compilar.ps1` → `BuildQueue.ps1`. As verificações do `QA.py` chamam-se `languages` e `skin`. Mapa e cópia em `output/english-names-1c/`. As funções e variáveis Python em português passam para a fase 4. Dentro de `Tools/Caldeira`, o projeto, o módulo C++ e o `Content` ficam para as fases 4 e 5.
2. **Fase 2, Docs e skills**: feita a 21/12. 316 pastas e ficheiros com nomes escolhidos à mão (`Regras` é `Rules`, `Identidade` é `Identity`, `Futuro` é `Future`), 1844 caminhos ao todo, e a pasta `skills/` da raiz passou a `Skills/`. `.agents/skills` e `.claude/skills` ficam em minúsculas porque as ferramentas procuram esse nome. O pacote do jogo leva agora `Team.md` em vez de `Equipa.md`. Mapa, cópia de segurança e scripts em `output/english-names-2/` (`components.json`, `files.json`, `plan.py`, `refs.py`, `hand.py`, `rename.py`, `verify.py`). Ficaram para as fases 4 e 5 os nove códigos dos acessórios (`boia`, `astrolabio` e os restantes, iguais aos modelos do jogo), os argumentos do `catalog.py` (`entrada`, `definicoes`...), os agentes `animador` e `revisor`, o `compilar.py` dos hooks e os nomes das capturas em `ShadyportLocomotionTest.cpp` e `ShadyportWalkthrough.cpp`.
3. **Fase 3, Assets**: a 21/12 todas as **pastas** passaram a inglês, as principais (3a e 3b) e 134 subpastas (3c), por exemplo `Equipment/Weapons`, `Weapons/Shipyard`, `Interface/Inventory`, `Shared/Materials` e `Characters/Models/Street`. O Unreal regravou 667 `.uasset` na 3c e 641 na 3b. Ficaram de propósito os nomes próprios e os códigos dos itens nas galerias `Equipment/Revision-0x` (`mareta`, `vazante`…), porque são identificadores e mudam na fase 4. Na 3d mudaram **731 ficheiros** dentro dessas pastas e 31 `.uasset` foram regravados. Ficaram de propósito cerca de 590, que mudam com a fase 4 ou 5: os que têm o nome do próprio asset de `Content` (roupa de rua, granadas, veículos, sons de portas, menu do tambor) e os que usam códigos de itens. Mudá-los agora obrigava a regravar duas vezes. Os nomes dos ficheiros que os geradores escrevem nas previews também não mudaram. Reversão, a guardar até ao commit: `output/english-names-3b/`, `output/english-names-3c/` (`folders.json`) e `output/english-names-3d/` (`files.json`), cada uma com `content-backup.zip` e `backup/`.
4. **Fase 4, nomes dentro do código**: feita a 21/12.
   - **C++**: 113 identificadores em 281 ficheiros e 25 ficheiros renomeados (`ShadyportFarol` → `Lighthouse`, `Estaleiro` → `Shipyard`, `Varanda` → `Balcony`, `Bruma` → `Haze`, `Mare` → `Tide`, `Tambor` → `DrumMenu`, `Gesto10` → `Gesture10`, entre outros). Comentários, interruptores de teste, variáveis de consola e marcas dos registos mudaram ao mesmo tempo nos scripts e nas Docs. `ShadyportTradeRules.h` tem um `static_assert` que fixa os números dos itens.
   - **Python**: 336 nomes em 44 scripts de `Tools/` e `Tests/`. A estrutura de cada ficheiro foi comparada antes e depois e só mudam os nomes. Opções novas: `--thief`, `--gesture repair|cocaine|vest`, `--limit` e `--factor`. Variáveis de ambiente novas: `SHADYPORT_GESTURE11_REF`, `SHADYPORT_THIEF_REF` e `GESTURES_OUTPUT`.
   - **Ficam para a fase 5**: os scripts dentro de `Assets/` (cartas dos ícones, mesa do dinheiro, misturas de som), porque os nomes estão ligados às chaves e aos ficheiros que geram; a tecla guardada `Caldeira`, a secção `Shadyport.Estaleiro`, `Ficha.ini` e `Rua.ini`, porque mudá-los sem migração apagava definições dos jogadores; os nomes de `Content`; e o projeto `Tools/Caldeira`.
   - **Ficam para a fase 6**: `-ShadyportFicha`, `-NoShadyportFicha`, `-ShadyportFichaProbe` e `SHADYPORT_TESTAR`.
   - Mapa, simulação e cópia de segurança em `output/english-names-4/` (`identifiers.json`, `python-names.json`, `cpp.py`, `pyren.py`, `backup/`).
5. **Fase 5, Content pelo Unreal**: com redirecionamentos e Fix Up, numa janela sem editores nem jogos abertos. Fica para quando o jogador estiver presente.
6. **Fase 6**: retirar os reencaminhadores `Compilar.ps1`, `Testar.py` e `Copia.py` e os verbos portugueses, renomear as `runtime_keys` com todas as sessões paradas e deixar o `report` a zero.

## Riscos e notas

- Validado a 21/12 no Unreal: os oito percursos de `Tests/city_routes.py` passam nos dois mapas, `Tests/StreetWardrobe.ps1` passa (47 passos) e os 16 assets da Caldeira encontram o original, já com a DLL recompilada depois da fase 3c. Depois da 3d voltaram a passar os percursos e o vestuário, com nova compilação, e os 92 `.blend` encontram todas as texturas.
- Validado depois da fase 4: compilação completa, `Walkthrough.ps1 -Scenario Balcony -Pair` (varanda em rede), `StreetWardrobe.ps1` (47 passos), `carry_testzone.py net` (servidor e dois jogadores), os oito percursos de `city_routes.py`, `caldera.py --hd` (as quatro granadas) e 11 dos 12 testes `heist_*.cpp` mais o `heist_shift.cpp` com `/I Tests/Journey`.
- Falhas que já existiam antes da fase 4: `Tests/check.ps1` pára em `AfterHit(..., Designs[1])==80`, também com o código do último commit; `Tests/journey_rules.py` procura `Modes/Home/ShadyportStorage.h` e `Tests/bay_road_routes.py` importa `foz_circuito`, ficheiros que não existem no projeto. `Tests/caldera.py` sem opções e com `--solo` está desatualizado: usa a tecla U, que `UtilityInput` ignora quando o inventário de campo está ativo, e espera por `players=2` numa contagem que inclui os bots. O código é igual no último commit.
- `Tests/caldera.py --mist` falha no limite da captura `dentro-mira` (variação de 5 a 6 níveis, máximo 3). Não foi comparado com a versão anterior à fase 4.
- Três ícones do inventário (`T_Field_13`, `17` e `21`) têm em `Assets/Interface/Inventory` um PNG diferente do que estava importado no jogo. A regravação atualizou a marca do original, não a imagem: falta confirmar se é para reimportar.
- Ao mudar outra pasta de `Assets/`: usa `output/english-names-3c/resave.py`, `run.py` e `verify.py`, que leem o mapa `folders.json`. O `resave.py` corrige todos os registos de origem de cada ficheiro (234 tinham mais do que um), e atualiza os SHA-256 em `Docs/Identity/Audio-Inventory.csv`.
- **Recompila sempre que mudar uma pasta que o C++ lê.** `ShadyportFitting.cpp` lê `Assets/Characters/Models/Street/fbx/Clothing` em execução e `ShadyportRunnerAppearance.cpp` lê `Assets/Characters/Atelier.ini`. Entre a fase 3b e a 3c a DLL ficou a apontar para `Assets/Personagens`, sem erro nenhum: só se perdia o ajuste fino do casaco. `Tests/StreetWardrobe.ps1` apanha isto.
- Para mudar ficheiros em vez de pastas, usa os scripts de `output/english-names-3d/`, que leem `files.json`. Nomes montados com f-strings ou chaves (`f'GR12_{k}.wav'`, `'pano5'`) escapam às pesquisas: estão em `hand.py`.
- **No commit da fase 2**: o Git está com `core.ignorecase=true` e não vê a mudança de `skills/` para `Skills/`. É preciso `git mv skills skills-tmp` e `git mv skills-tmp Skills` nessa altura, com as outras sessões paradas.
- `english_names check` mostra 29 referências «novas» depois da fase 2. São ligações que já estavam partidas (previews e gravações apagadas) e só mudaram de prefixo. A linha de base ainda não foi reescrita.
- `cena.js`, `anatomia.js` e `Rua_M.glb` continuam com esse nome quando se referem a `output/knock-anim-1217/`. As cópias da AWX e da seringa em `Assets/` é que mudaram.
- Os `.blend` também guardam caminhos. O `Cabeco_PolyHaven.blend` foi gravado no Blender 5.2: não o graves no 4.5.
- Os 16 `.uasset` de `Tools/Caldeira` têm um `./` ou `//` a mais no caminho do original. É enchimento para manter o tamanho do ficheiro e é inofensivo.
- Procura também imports Python com pontos (`Assets.Weapons...`, `Tools.echoes_audio`). A fase 1b deixou quatro ficheiros partidos por isto, corrigidos a 21/12.
- O `english_names check` mostra 3 referências «novas»: já estavam partidas antes e só mudou o prefixo para `Assets/Equipment`. A linha de base ainda não foi reescrita.
- `test_inventory_audio` e `test_lighthouse_audio` falham por faltarem sons retirados por outra sessão (`Recorte09`, `Vaga`, `Salina`).

- O commit das fases 0 e 1 tem de incluir só as linhas destas fases no `AGENTS.md`, `Docs/Rules/Development.md` e outros `.md` que também têm alterações de outras sessões.
- Durante cerca de 3 minutos (20/12, ~23h50) o `RunTest.py`/`Testar.py` teve um erro de sintaxe. Já está corrigido. Um teste lançado nesse intervalo recusou arrancar e basta repeti-lo.
- Cópia de segurança dos ficheiros reescritos na fase 1b: `output/english-names-1b/backup/`, com o registo em `apply.txt`. Pode apagar-se depois do commit.
- Falha que vem de outra sessão: `Tests/qa_tools.py` `test_selection`, porque o `QA.py` perdeu o check `range` e o `Tools/Context.py` ainda o pede.
- Cuidado com os finais de linha: o repositório usa `* -text` e os ficheiros estão em LF. Edita-os em binário, porque um `write_text` no Windows grava CRLF.
