# Shadyport · Jogar e desenvolver

## Abrir o jogo

Faz duplo clique em **Play Shadyport** na raiz. O Unreal arranca em modo de jogo com Live Coding. O menu dá acesso a Jogar, à Base, ao Vestuário, à Zona de testes e às Definições.

| Objetivo | A partir da raiz |
|---|---|
| Abrir o menu de desenvolvimento | `.\Tools\Shadyport.ps1 Live -Menu` |
| Criar ou atualizar o atalho neste PC | `.\Tools\Atalhos.ps1` |
| Entrar diretamente na Base | `.\Tools\Shadyport.ps1 Live -Base` |
| Abrir a edição Windows já instalada | `Builds\Shadyport\Windows\Shadyport.exe` |

Para criar também os 7 atalhos técnicos em `Tools/Atalhos/`, executa `.\Tools\Atalhos.ps1 -Tecnicos`. São locais a cada PC e podem apontar para estudos separados. Num clone novo, segue a [instalação inicial](../README.md#getting-started). O instalador cria a entrada principal. Os destinos de teste também estão disponíveis por [comando](../Tools/Shadyport.ps1).

## Atalhos técnicos

O menu é suficiente para o uso diário. Os atalhos opcionais servem para saltar diretamente para um teste. Os comandos abaixo funcionam também sem instalar os atalhos.

| Atalho | Comando |
|---|---|
| Shadyport Live | `Tools/Shadyport.ps1 Live -Base` |
| Shadyport Editor | `Tools/Shadyport.ps1 Live` |
| Shadyport Vestuário | `Tools/Shadyport.ps1 Live -Wardrobe` |
| Shadyport Simulação | `Tools/Shadyport.ps1 Live -Simulation` |
| Shadyport Treino de equipas | `Tools/Shadyport.ps1 Live -Training` |
| Shadyport - Caldeira na Baia | `Tools/Shadyport.ps1 Live -Simulation -SimulationProfile 0` |
| Shadyport Caldeira | `Tools/Caldeira/Caldeira.ps1 Jogar` após compilar o estudo |

## Encontrar os originais

Em [Assets](../Assets/) começa pela família. Os materiais de estudo ficam separados dos ficheiros em uso. Mantém créditos e licenças com os originais.

| Família | Pastas de trabalho |
|---|---|
| Armas | [Estaleiro](../Assets/Armas/Estaleiro/) reúne modelos, acessórios, áudio e o [estúdio Lambda](../Assets/Armas/Estaleiro/Audio/Lambda/README.md). |
| Granadas e utilitários | [Caldeira](../Assets/Granadas/Caldeira/) contém modelos, paleta e áudio. A [sala de estudo](../Tools/Caldeira/README.md) tem projeto próprio. |
| Veículos | [Veículos](../Assets/Veiculos/) contém Garagem, Maré, áudio e estudos da frota. |
| Personagens | [Personagens](../Assets/Personagens/) contém os modelos editáveis, os ficheiros de importação e o perfil do atelier. |
| Vestuário | [Vestuário](../Assets/Vestuario/Modelos/) reúne os conjuntos exportados. |
| Equipamento | [Equipamento](../Assets/Equipamento/) conserva as três revisões e os kits. |
| Ambientes | [Foz](../Assets/Ambientes/Foz/) reúne as formas de barro e o som do porto. |
| Interface | [Interface](../Assets/Interface/) reúne menu, HUD, Bruma e os sons de navegação. |
| Recursos comuns | [Partilhados](../Assets/Partilhados/) inclui a cena Blender com várias coleções e os sons comuns. |

Os [importadores](../Tools/) levam os originais para [Content/Shadyport](../Content/Shadyport/). Mantém os caminhos internos `/Game/Shadyport/…` quando mudares a organização dos originais. As cidades ficam em `PortoGaia.umap` e `Marina.umap`. O menu, a base e o Vestuário usam `Menu.umap` e a Zona de testes usa `Patio.umap`. Os módulos `Tools/foz_*.py` fornecem as peças aos geradores das plantas das cidades.

## Alterar o jogo

O Unreal Engine 5.9 está instalado fora do repositório. O [módulo Shadyport](../Source/Shadyport/Shadyport.Build.cs) mantém a configuração de compilação na raiz e organiza o código por responsabilidade.

| Pasta | Responsabilidade |
|---|---|
| [Core](../Source/Shadyport/Core/) | Sessão, ligação, definições e tempo jogado. |
| [Gameplay](../Source/Shadyport/Gameplay/) | Regras, personagens, cidade, economia, modos, veículos e equipamento. |
| [Visuals](../Source/Shadyport/Visuals/) | Cenários, aparência, animação e apresentação dos veículos. |
| [UI](../Source/Shadyport/UI/) | Menu, HUD e painéis. |
| [Audio](../Source/Shadyport/Audio/) | Reprodução e integração dos sons. |
| [Tests](../Source/Shadyport/Tests/) | Cenários de teste compilados com o jogo. Os scripts externos ficam em [Tests na raiz](../Tests/). |

No VS Code, a vista de ficheiros omite pastas geradas. `Binaries` guarda módulos e executáveis, `Build` contém dados de compilação, `Intermediate` e `DerivedDataCache` são áreas de trabalho do Unreal. `Saved` também pode conter perfis. Os testes usam uma pasta por execução em `output`.

Para verificar a organização, executa `python -B Tests/test_layout.py` e `.\Tests\ShadyportLaunch.ps1`. O segundo comando simula arranques e valida o atalho sem abrir o motor. Para testar no Unreal, compila e executa `.\Tests\Gallery.ps1` com a configuração em uso.

### Blender MCP

Na raiz do Shadyport, confirma o servidor com `codex mcp get blender`. A configuração local está em `.codex/config.toml`. Se a sessão não apresentar as ferramentas, liga um cliente MCP por `stdio` com o comando e o ambiente dessa configuração.

Para trabalhar sem interface, usa `get_blendfile_summary_datablocks_for_cli` e depois `execute_blender_code_for_cli`. Passa em `blend_file` o caminho absoluto do original ou, para um trabalho novo, de `%LOCALAPPDATA%\Programs\Shadyport\BlenderMCP\Vazio.blend`. Expande a variável antes da chamada e guarda o resultado noutro ficheiro.

Neste PC, a instalação portátil usa Blender 5.2.5 LTS e o [servidor do Blender Lab](https://projects.blender.org/lab/blender_mcp) na revisão `dbbf836ad4`. A cópia local de `blender_cli.py` lança o Blender com `stdin=subprocess.DEVNULL` para evitar o bloqueio da entrada do MCP no Windows. Volta a testar a leitura e a exportação depois de atualizar o servidor.

## Entregas Windows

Mantém uma versão validada em `Builds/Shadyport/Windows` e o ZIP com a soma SHA-256 em `Builds/Shadyport`. O lançador e o binário interno pertencem à mesma instalação. Os executáveis, preferências e atalhos locais ficam fora do Git. As referências visuais aprovadas ficam em [Docs/Identidade](Identidade/).
