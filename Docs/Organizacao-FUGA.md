# FUGA · Jogar e desenvolver

## Abrir o jogo

Faz duplo clique em **Jogar FUGA** na raiz. O Unreal arranca em modo de jogo com Live Coding. O menu dá acesso à Base, ao Mostruário, ao Inventário, à personalização, ao campo de treino, à pista e à simulação.

| Objetivo | A partir da raiz |
|---|---|
| Abrir o menu de desenvolvimento | `.\Tools\Fuga.ps1 Live -Menu` |
| Criar ou atualizar o atalho neste PC | `.\Tools\Atalhos.ps1` |
| Entrar diretamente na Base | `.\Tools\Fuga.ps1 Live -Base` |
| Abrir a edição Windows já instalada | `Builds\FUGA\Windows\Fuga.exe` |

Para criar também os 12 atalhos técnicos em `Tools/Atalhos/`, executa `.\Tools\Atalhos.ps1 -Tecnicos`. São locais a cada PC e podem apontar para estudos separados. Num clone novo, segue a [instalação inicial](../README.md#primeira-instalação-no-windows). O instalador cria a entrada principal. Os destinos de teste também estão disponíveis por [comando](../Tools/Fuga.ps1).

## Atalhos técnicos

O menu é suficiente para o uso diário. Os atalhos opcionais servem para saltar diretamente para um teste. Os comandos abaixo funcionam também sem instalar os atalhos.

| Atalho | Comando |
|---|---|
| FUGA Live | `Tools/Fuga.ps1 Live -Base` |
| FUGA Editor | `Tools/Fuga.ps1 Live` |
| FUGA Campo de Treino | `Tools/Fuga.ps1 Live -Range` |
| FUGA Facetas | `Tools/Fuga.ps1 Live -Range -RangeModel 9` |
| FUGA Mostruário | `Tools/Fuga.ps1 Live -Inventory` |
| FUGA Provador | `Tools/Fuga.ps1 Live -Wardrobe` |
| FUGA Pista de Testes | `Tools/Fuga.ps1 Live -Track` |
| FUGA Simulação | `Tools/Fuga.ps1 Live -Simulation` |
| FUGA Treino de equipas | `Tools/Fuga.ps1 Live -Training` |
| FUGA - Caldeira na Baia | `Tools/Fuga.ps1 Live -Simulation -SimulationProfile 0` |
| FUGA Caldeira | `Tools/Caldeira/Caldeira.ps1 Jogar` após compilar o estudo |
| FUGA Foz | `Tools/Foz.ps1` |

## Encontrar os originais

Em [Assets](../Assets/) começa pela família. Os materiais de estudo ficam separados dos ficheiros em uso. Mantém créditos e licenças com os originais.

| Família | Pastas de trabalho |
|---|---|
| Armas | [Estaleiro](../Assets/Armas/Estaleiro/) reúne modelos, acessórios, áudio e o [estúdio Lambda](../Assets/Armas/Estaleiro/Audio/Lambda/README.md). |
| Granadas e utilitários | [Caldeira](../Assets/Granadas/Caldeira/) contém modelos, paleta e áudio. A [sala de estudo](../Tools/Caldeira/README.md) tem projeto próprio. |
| Facas | [Facetas](../Assets/Facas/Facetas/) separa as duas revisões dos modelos e mantém o áudio junto da coleção. |
| Veículos | [Veículos](../Assets/Veiculos/) contém Garagem, Maré, áudio e estudos da frota. |
| Personagens | [Personagens](../Assets/Personagens/) contém os modelos editáveis, os ficheiros de importação e o perfil do atelier. |
| Vestuário | [Vestuário](../Assets/Vestuario/Modelos/) reúne os conjuntos exportados. |
| Equipamento | [Equipamento](../Assets/Equipamento/) conserva as três revisões e os kits. |
| Ambientes | [Foz](../Assets/Ambientes/Foz/) reúne as formas de barro e o som do porto. |
| Interface | [Interface](../Assets/Interface/) reúne menu, HUD, Bruma e os sons de navegação. |
| Recursos comuns | [Partilhados](../Assets/Partilhados/) inclui a cena Blender com várias coleções e os sons comuns. |

Os [importadores](../Tools/) levam os originais para [Content/Fuga](../Content/Fuga/). Mantém os caminhos internos `/Game/Fuga/…` quando mudares a organização dos originais. A Foz jogável fica em `Baia.umap`. A vista de inspeção usa `Foz.umap`. O menu usa `Mostruario.umap` e o treino e a pista usam `Treino.umap`.

## Alterar o jogo

O Unreal Engine 5.9 está instalado fora do repositório. O [módulo Fuga](../Source/Fuga/Fuga.Build.cs) mantém a configuração de compilação na raiz e organiza o código por responsabilidade.

| Pasta | Responsabilidade |
|---|---|
| [Core](../Source/Fuga/Core/) | Sessão, ligação, definições e tempo jogado. |
| [Gameplay](../Source/Fuga/Gameplay/) | Regras, personagens, cidade, economia, modos, veículos e equipamento. |
| [Visuals](../Source/Fuga/Visuals/) | Cenários, aparência, animação e apresentação dos veículos. |
| [UI](../Source/Fuga/UI/) | Menu, HUD e painéis. |
| [Audio](../Source/Fuga/Audio/) | Reprodução e integração dos sons. |
| [Tests](../Source/Fuga/Tests/) | Cenários de teste compilados com o jogo. Os scripts externos ficam em [Tests na raiz](../Tests/). |

No VS Code, a vista de ficheiros omite pastas geradas. `Binaries` guarda módulos e executáveis, `Build` contém dados de compilação, `Intermediate` e `DerivedDataCache` são áreas de trabalho do Unreal. `Saved` também pode conter perfis. Os testes usam uma pasta por execução em `output`.

Para verificar a organização, executa `python -B Tests/test_layout.py` e `.\Tests\FugaLaunch.ps1`. O segundo comando simula arranques e valida o atalho sem abrir o motor. Para testar no Unreal, compila e executa `.\Tests\Gallery.ps1` com a configuração em uso.

### Blender MCP

Na raiz do FUGA, confirma o servidor com `codex mcp get blender`. A configuração local está em `.codex/config.toml`. Se a sessão não apresentar as ferramentas, liga um cliente MCP por `stdio` com o comando e o ambiente dessa configuração.

Para trabalhar sem interface, usa `get_blendfile_summary_datablocks_for_cli` e depois `execute_blender_code_for_cli`. Passa em `blend_file` o caminho absoluto do original ou, para um trabalho novo, de `%LOCALAPPDATA%\Programs\FUGA\BlenderMCP\Vazio.blend`. Expande a variável antes da chamada e guarda o resultado noutro ficheiro.

Neste PC, a instalação portátil usa Blender 5.2.5 LTS e o [servidor do Blender Lab](https://projects.blender.org/lab/blender_mcp) na revisão `dbbf836ad4`. A cópia local de `blender_cli.py` lança o Blender com `stdin=subprocess.DEVNULL` para evitar o bloqueio da entrada do MCP no Windows. Volta a testar a leitura e a exportação depois de atualizar o servidor.

## Entregas Windows

Mantém uma versão validada em `Builds/FUGA/Windows` e o ZIP com a soma SHA-256 em `Builds/FUGA`. O lançador e o binário interno pertencem à mesma instalação. Os executáveis, preferências e atalhos locais ficam fora do Git. As referências visuais aprovadas ficam em [Docs/Identidade](Identidade/).
