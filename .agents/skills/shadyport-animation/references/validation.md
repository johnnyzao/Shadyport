# Validação

Segue [Animação](../../../../Docs/Regras/Animacao.md) para limites e cobertura e [Desenvolvimento](../../../../Docs/Regras/Desenvolvimento.md) para execução. Guarda evidência em `output/<execução>/`. Passa testes que abrem o Unreal por `Tools/Testar.py` com o número máximo de instâncias simultâneas.

Escolhe os testes pelo que medem. Confirma argumentos, modelos, duração e fotogramas efetivamente capturados antes de interpretar o resultado.

| Pergunta | Ferramenta e limite |
|---|---|
| A articulação excede a amplitude ou a pele atravessa uma superfície? | `Tests/amplitudes.py` e `Tests/pele.py` usam a captura de pele compatível. Identifica articulações, superfícies e vértices omitidos. |
| O gesto com arma mantém a transição? | `Tests/placa_gesto.py` apenas para ações suportadas. Confirma a arma visível no Unreal. |
| Os dois clientes concordam? | `Tests/gesto_net.py` compara logs compatíveis. Verifica também a imagem dos dois clientes na TestZone. |
| Há contacto durante o ciclo do dinheiro? | `Tests/cadence_skin.py` usa a geometria do maço. Para outra forma, mede a superfície própria. |

Se faltar cobertura, acrescenta uma medição específica. Uma captura vazia, um modelo ausente ou uma amostra parcial deixam o caso por verificar.

Constrói uma matriz por ação, corpo, equipamento, estado, ombro e papel de rede aplicáveis. Regista por caso o intervalo observado, a pior medida, o fotograma, o resultado e a evidência. Revê em movimento e fotograma a fotograma, incluindo transições. Repete falhas após a correção. Mantém a comparação de desempenho A/B nas condições exigidas. Separa casos aprovados tecnicamente, falhas e casos por verificar.
