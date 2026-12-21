# SK_Ladrao · Esqueleto dos jogadores

`/Game/Shadyport/Pessoas/Ladrao1024/Alfaiataria/SK_Ladrao` é o corpo condutor de todos os jogadores. Recebe as animações, os impactos e as quedas, e as [personagens de rua](../Street/README.md) seguem a sua pose. Fica invisível quando essas personagens estão instaladas. **Não apagues esta malha, os seus materiais nem as suas texturas.**

Num clone do repositório sem as personagens de rua, o jogo mostra este corpo em terceira pessoa e braços simples em primeira. O Vestuário avisa que faltam as personagens.

| Recurso | Uso |
| --- | --- |
| `SK_Ladrao.fbx` | Origem da malha condutora e medida das mochilas em `Tools/Wharf/model.py`. Tem 182 cm, 259 762 triângulos e o esqueleto `SK_Mannequin`. |
| `T_Ladrao_*.png` | Cor, normais, rugosidade e metal. |
| `Content/Shadyport/Pessoas/Ladrao1024/Alfaiataria/` | Malha e materiais usados no jogo. |
| `Content/Shadyport/Pessoas/Ladrao1024/Cais/` | As cinco mochilas do inventário, que se prendem ao osso `spine_05`. |

Para voltar a criar a malha condutora, segue o [guia de reconstrução](WARDROBE.md). O modelo de partida e os scripts que criaram `SK_Ladrao.fbx` estão no histórico do Git até ao commit `0195b1e`.
