# Percurso inicial

Corre os comandos a partir da raiz que contém `Shadyport.uproject`. Cada guião usa uma pasta temporária em `output/`. As capturas pedidas com `--capture` ficam guardadas em `output/<pasta>`.

## Regras sem motor

```powershell
python -B Tests/journey_rules.py
python -B Tests/journey_rules.py --quota
python -B Tests/journey_rules.py --disk
```

Por defeito, ou com `--original`, verifica 450 por detenção, 5 000 por 30 minutos e nenhuma restrição adicional de vagas. A opção `--quota` verifica a tabela de polícia de `Docs/Future/Prompt-Lobby-Shop-BlackMarket.md` com 20% das apreensões, 10 000 por 30 minutos e uma vaga por cada quatro pessoas, com mínimo de uma. A opção só muda as expectativas do teste.

O guião usa o MSVC e compila os ficheiros reais da grelha, perfil, lojas e arrumação. Isola as funções puras de salário, carregadores e viagem. `CoreMinimal.h` nesta pasta adapta os tipos de dados usados pelos testes. A compra da casa usa uma gravação simulada para provocar a falha e verificar a reposição do saldo. Os testes do perfil comparam também o CSV preparado pelos guiões Python com o descodificador e o codificador do jogo.

A opção `--disk` corre apenas a persistência Windows. Usa o código de gravação do perfil, com um adaptador para as funções de ficheiros do Unreal e uma pasta temporária vazia. Testa duas instâncias do perfil, bloqueio da substituição, recuperação após interrupção, limpeza do perfil antigo e rejeição de um registo de recuperação desatualizado.

Para verificar outra árvore de fontes sem mexer na raiz, acrescenta `--source output/copias/3/Source/Shadyport` quando essa for a cópia em revisão. `--overlay` destina-se aos contratos provisórios e omite as funções que não existem nesses contratos.

## Percursos no Unreal Development

Usa a fila do projeto. Antes de executar, confirma que o módulo Development tem as mesmas alterações que os guiões e que há pelo menos 5 GB livres. Com uma compilação em curso, o limite é de duas instâncias de teste no total. Sem compilação é de quatro.

```powershell
python Tools/RunTest.py -n 1 -- Tests/journey_lobby.py --development --arrival full
python Tools/RunTest.py -n 1 -- Tests/journey_house.py --development
python Tools/RunTest.py -n 1 -- Tests/economy_solo.py --development
python Tools/RunTest.py -n 1 -- Tests/field_inventory.py --pouch
python Tools/RunTest.py -n 1 -- Tests/field_inventory.py --reload
python Tools/RunTest.py -n 2 -- Tests/journey_net.py --development
python Tools/RunTest.py -n 2 -- Tests/economy.py --development
python Tools/RunTest.py -n 3 -- Tests/open_bay.py --development
python Tools/RunTest.py -n 3 -- Tests/plates_network.py --development
```

- O lobby aceita também `--arrival skip` para saltar a chegada com Esc. Sem a opção, começa diretamente no lobby.
- A casa abre duas vezes com o mesmo perfil. Confere o saldo, a identidade das duas armas e a arrumação após reiniciar.
- `economy_solo.py` interrompe o próprio processo de teste durante uma visita ativa e confirma o saldo, a perda da mochila e a proteção da pouch ao arrancar de novo.
- `journey_net.py` começa com dois jogadores, verifica uma só caixa, a recolha pelo outro jogador e os inventários após reinício. Depois usa uma gravação marcada como visita interrompida e entra na TestZone com o mesmo perfil.
- `economy.py` e `open_bay.py` aceitam `--quota` para a variante de polícia indicada acima. O segundo usa três processos, um deles servidor local. A contagem de máscaras mede o papel replicado. A aparência da máscara exige inspeção no Unreal.
- Para fotografar as mochilas, usa `python Tools/RunTest.py -n 2 -- Tests/backpacks.py --development --capture mochilas` com uma pasta nova por execução.
