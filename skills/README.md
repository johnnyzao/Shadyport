# Skills do Shadyport

Escolhe a pasta de acordo com o trabalho. Cada uma contém as instruções, os scripts e os recursos da respetiva skill.

| Para quê | Skill |
| --- | --- |
| Preparar, criar, corrigir e validar animações, poses, contactos e IK | [Animação](shadyport-animation/SKILL.md) |
| Criar ou reconstruir um objeto em 3D a partir de uma imagem | [Nano Banana → Blender PBR](nano-banana-blender-pbr/SKILL.md) |
| Modelar roupa, ajustar acessórios e testar nos Humanoits | [Vestuário](shadyport-wardrobe/SKILL.md) |
| Alterar apenas a superfície de uma peça aprovada | [Skins](shadyport-skins/SKILL.md) |
| Pesquisar recursos, definir materiais e avaliar custos gráficos | [Gráficos](shadyport-graphics/SKILL.md) |
| Construir ruas, fachadas e interiores modulares | [Cidade](shadyport-city/SKILL.md) |
| Consultar padrões de menus, inventário, HUD e mapa | [Interface](shadyport-ui/SKILL.md) |

## Utilização

1. Abre o projeto na pasta que contém Shadyport.uproject. Pede ao agente para seguir o SKILL.md escolhido. Por exemplo, «Usa skills/shadyport-wardrobe/SKILL.md para verificar o ajuste desta máscara nos dois Humanoits».
2. Para descoberta automática no Codex, copia a pasta completa da skill para .agents/skills/ na raiz do projeto. Se já existir, compara as versões antes de substituir ficheiros. Podes instalar só a que precisas.
3. Executa os exemplos na raiz do projeto, salvo indicação diferente. Se instalares apenas em .agents/skills/, usa esse prefixo nos comandos e acrescenta um nível ../ às ligações relativas para AGENTS.md, RESOURCE_INDEX.md e Docs/.

A pasta partilhada shadyport-ui corresponde à antiga shadowport-ui. Se já tens essa instalação, evita ativar as duas ao mesmo tempo. Para construir a cidade, consulta também Gráficos. Para criação 3D, Gráficos encaminha para Vestuário ou Nano Banana conforme a peça.

As ferramentas externas e os modelos licenciados dos Humanoits são instalados à parte. Os testes de vestuário precisam dos dados locais indicados na [ficha de prova](shadyport-wardrobe/references/prova.md). Para o tratamento de superfícies consulta as [regras de materiais](../Docs/Regras/Assets.md#texturas-pbr-com-vibetexturedesigner).

Estas pastas são cópias independentes. Ao atualizar uma skill, revê também a versão partilhada e verifica os caminhos relativos.
