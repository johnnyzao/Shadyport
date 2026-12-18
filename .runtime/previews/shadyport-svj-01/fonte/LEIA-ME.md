# Forcado · Estudo 01 (preview provisória)

Hipercarro V12 inspirado num superdesportivo de asa traseira fixa e faróis em Y (referência pedida: SVJ). Não leva marcas nem emblemas reais. O nome vem do forcado da pega de caras.

| Medida | Valor |
| --- | ---: |
| Comprimento | 4,94 m |
| Largura | 2,10 m |
| Altura (sem asa) | 1,14 m |
| Entre eixos | 2,70 m |
| Rodas | 0,69 m à frente, 0,72 m atrás |

## Ficheiros

- `modelos/Forcado-<Pintura>.glb` · um GLB por pintura (Arena, Barro, Cobalto, Lima, Patrulha). Nós das rodas `Roda_DE`, `Roda_DD`, `Roda_TE`, `Roda_TD`, com translação e sem rotação nem escala, como na frota.
- `modelos/Forcado.blend` · a cena completa, com luzes, câmara e as cinco pinturas definidas no script.
- `fonte/forcado.py` · modelo, pinturas, exportação e render.

## Voltar a gerar

Com o Blender 4.5:

```powershell
blender -b --factory-startup -P fonte/forcado.py -- <pasta da preview> <pasta temporária> [arena|barro|cobalto|lima|patrulha]
```

O script escreve os GLB em `modelos/` e os 50 PNG de cada pintura na pasta temporária (0–47 rotação, 48 perfil, 49 topo). Converte-os depois para `webp` em `<Pintura>/`.

## Fica por fazer

- **Render no Unreal.** As imagens são do Blender (Eevee), por isso a preview é provisória. Na integração renderiza-se a mesma rotação no Unreal com a câmara da `Fuga.Showroom`.
- **Portas e interior.** As portas ainda não estão separadas (`Porta_E` e `Porta_D`) e os vidros são opacos, sem habitáculo. Depois da aprovação, separam-se as portas de tesoura e faz-se o interior.
- **Integração.** Faltam o exportador `.fvc`, o perfil de condução, a altura por categoria, o catálogo da frota e o Menu de Administrador (`K`).
