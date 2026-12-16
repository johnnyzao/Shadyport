# Cabeço do cais · ensaio Blender + Poly Haven

Estudo de 13 de dezembro de 2026. Testa o caminho entre Blender, Poly Haven e Unreal com uma peça pequena do cais. **Não entra na partida.** Comparar com o guia C2 · Barro mate e aprovar com o jogador antes de propagar.

| Blender (Cycles) | Unreal 5.9 |
| --- | --- |
| ![Blender](comparacao_blender.png) | ![Unreal](comparacao_unreal.png) |

À esquerda está o acabamento PBR do Poly Haven, à direita o Barro mate com `M_Clay`. Tinta `#1E2B3C` no ferro e `#A8BDD0` no betão.

## Ficheiros

- `Cabeco_PolyHaven.blend`: cena editável com as duas variantes, luz e câmara.
- `SM_Cabeco_PolyHaven.fbx/.glb` e `SM_Cabeco_BarroMate.fbx/.glb`: base de 80 × 80 × 16 cm e cabeço de 47 × 57,5 cm. As UV são cilíndricas no cabeço.
- `Texturas/`: mapas a 1K convertidos para JPG (difusa, normal OpenGL e ARM) e o HDRI `small_harbour_morning_1k.hdr`.
- No Unreal fica tudo em `/Game/Shadyport/Ambientes/Estudos/CabecoPolyHaven`: malhas, materiais, texturas e o nível de captura `L_Cabeco_Captura`.

## Repetir

1. Blender 5.2.5, o mesmo do MCP:
   `blender -b --factory-startup -P Tools/Blender/cabeco_polyhaven.py -- <Texturas> <esta pasta>`
2. Unreal 5.9, em commandlet. Não mexe nas janelas abertas. Define `FUGA_CABECO_CAPTURE` para um PNG e corre:
   `UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Tools/import_cabeco_polyhaven.py -AllowCommandletRendering -unattended -nosplash -nop4 -NoSound -NoLiveCoding`

## Notas de migração

- Exportar o FBX com `apply_scale_options="FBX_SCALE_NONE"`: os metros do Blender chegam ao Unreal como centímetros. Com `FBX_SCALE_UNITS` a peça chegou 100 vezes mais pequena.
- As normais do Poly Haven são OpenGL. No Unreal, `flip_green_channel` converte-as para DirectX.
- Nos commandlets, `spawn_actor_from_object` devolve `None`. Usa-se `spawn_actor_from_class(StaticMeshActor)` e atribui-se a malha a seguir.

## Créditos (CC0, polyhaven.com)

- Rusty Metal 04: Amal Kumar
- Brushed Concrete: Dimitrios Savva (fotografia), Dario Barresi (processamento)
- Small Harbour Morning: Greg Zaal (fotografia), Jarod Guest (processamento)
