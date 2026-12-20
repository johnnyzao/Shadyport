# QA com agentes

Na raiz do Shadyport, usa Python com `-B` e Windows PowerShell. Estas ferramentas complementam as regras de [desenvolvimento](Regras/Desenvolvimento.md). A seleção por ficheiros é uma ajuda. Mantém as validações específicas da área e a suite de lançamento.

## Antes de editar

```powershell
python -B Tools/Doctor.py
python -B Tools/Context.py
python -B Tools/Context.py vehicles --json
python -B Tools/QA.py list
```

O diagnóstico indica a referência Git local de origin/main, datas dos binários, registos Bulk, pedidos da fila, processos com porta MCP e o relatório de QA mais recente. Uma data não garante que o executável está atualizado. A lista de processos não confirma uma ligação MCP. Os registos da fila podem incluir pedidos abandonados. O diagnóstico não os remove. Usa --json para consumir o resultado.

O índice consulta os caminhos no Git e inclui ficheiros locais novos. Aceita uma área ou uma parte do nome. As regras sugeridas são um ponto de partida. Para acrescentar áreas ou testes, atualiza AREAS em Tools/Context.py e CHECKS em Tools/QA.py.

## Selecionar e executar

```powershell
python -B Tools/QA.py affected
python -B Tools/QA.py affected Source/Shadyport/Gameplay/Vehicles/ShadyportCar.cpp
python -B Tools/QA.py affected --base HEAD~1 --run
python -B Tools/QA.py run qa guard mcp queues bulk buildqueue
python -B Tools/QA.py run testzone --package
python -B Tools/QA.py run pele amplitudes --capture output/minha-captura
python -B Tools/QA.py run pele --capture output/minha-captura --release reload:0.4:0.7
```

Por defeito, affected só apresenta o plano. Compara a árvore de trabalho com HEAD, incluindo alterações preparadas, ficheiros novos e eliminados. Em sessões concorrentes passa os caminhos relativos da tua tarefa. Para um ficheiro desconhecido com impacto potencial, a seleção inclui regras, TestZone e rede e exige revisão manual. As correspondências usam nomes de caminhos, sem análise das dependências C++.

Com --run, os cenários Unreal passam por Tools/Testar.py. Walkthrough, Gallery e teams também usam a fila quando chamados diretamente. Quando houver uma reserva exterior, esta tem de cobrir o máximo de processos simultâneos do comando completo. Para os outros scripts Unreal mantém a chamada explícita por Testar.py. --offline omite os cenários Unreal e mantém a execução incompleta se os houver.

O modo normal exige o manifesto e o módulo do editor. Durante uma compilação o manifesto pode estar ausente. Usa --package apenas para testar explicitamente o pacote existente. O relatório regista o SHA-256 e volta a conferi-lo no final. O resultado do pacote só vale para esse executável.

Pele e amplitudes precisam de uma captura do caso em análise. Na pele, uma folga acima de 1,2 cm falha o teste. Para uma largada intencional especifica o caso e o intervalo em segundos com --release, repetível. As colisões continuam a ser verificadas nesse intervalo. O teste só conhece os objetos registados na captura. Confirma separadamente os modelos esperados e as combinações obrigatórias.

## Ler o resultado

Em output/qa cada execução tem uma pasta própria. result.json contém o estado global, a revisão, os motivos de seleção, a invocação e os resultados individuais com comando, duração e log. Usa invocation na pasta cwd para reproduzir e confirma que os ficheiros e binários se mantêm. Uma execução interrompida permanece INCOMPLETE.

| Estado | Código global | Significado |
|---|---|---|
| PASS | 0 | Todos os testes selecionados confirmaram sucesso |
| FAIL | 1 | Pelo menos uma verificação falhou |
| ERROR | 2 | Erro de execução ou infraestrutura |
| INCOMPLETE | 3 | Faltou evidência, cobertura ou revisão |
| SKIP | 3 | Teste individual omitido |

Prevalece ERROR, depois FAIL e por fim INCOMPLETE. Walkthrough e Gallery guardam os últimos 1000 registos de cada log em caso de falha durante o cenário. teams conserva os últimos 128 KiB por processo. Os relatórios permanecem locais. A limpeza de uma execução não elimina evidências de outra.

## MCP do Atelier

```powershell
.\Tools\Atelier\Mcp.ps1 Sessions
.\Tools\Atelier\Mcp.ps1 Get -Port 18592 -Name Shadyport.SlideGASP
```

Escolhe a porta listada para a janela pretendida. Os oito alternadores exigem -Port e só escrevem numa sessão Live Development do projeto. Por exemplo, para ativar a variante GASP nessa janela, usa `./Tools/Atelier/Slide.ps1 GASP -Port 18592`. O cliente verifica o processo e a porta. O alternador volta a ler o valor após a alteração.
