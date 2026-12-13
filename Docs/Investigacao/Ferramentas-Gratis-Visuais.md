# Ferramentas grátis para criar visuais fora do FUGA

Investigação de 13 de dezembro de 2026, a partir de uma lista de 20 repositórios do GitHub para jogos. O objetivo é gerar coisas visualmente apelativas fora da base Unreal e depois migrar o resultado para o FUGA. Nada aqui substitui o motor.

## O que migra para o Unreal

| Ferramenta | Licença | O que cria | Como migra |
| --- | --- | --- | --- |
| [blender-mcp](https://github.com/ahujasid/blender-mcp) | MIT | Modelos, luz e cenas no Blender a partir de pedidos. Puxa HDRIs, texturas e modelos do Poly Haven (CC0, sem chave). Também tem geração de texto para 3D com o Hyper3D Rodin (limite diário grátis) e pesquisa no Sketchfab. | FBX ou GLB, importados pelo Unreal. Os assets do Poly Haven são CC0. |
| MCP do Blender Lab | Oficial do Blender | O mesmo fluxo no Blender, com o servidor oficial. | Igual. |
| [three.js](https://github.com/mrdoob/three.js) + [Postprocessing](https://github.com/pmndrs/postprocessing) | MIT | Cenas e estudos de ambiente, luz, nevoeiro e bloom no browser, com iteração muito rápida. | Geometria por GLB (`GLTFExporter`). Luz e pós-processamento não passam pelo glTF: servem de referência visual para recriar no Unreal. |
| [Tone.js](https://github.com/Tonejs/Tone.js) / [ZzFX](https://github.com/KilledByAPixel/ZzFX) | MIT | Música e efeitos sonoros gerados por código. | Gravar para WAV e importar. Antes de entrar no jogo, passa pela identidade sonora das armas e pelo Astra 6.3, como manda o `AGENTS.md`. |
| [Playwright](https://github.com/microsoft/playwright) | Apache 2.0 | Abre as previews HTML no Chrome, clica, tira capturas e verifica som e downloads automaticamente. | Não migra. Valida as previews antes de as entregar. |

## O que só serve como referência

- **Babylon.js, PlayCanvas, React Three Fiber, Drei e uikit:** alternativas ao three.js para protótipos no browser. Só vale a pena usá-las se o three.js não chegar.
- **Godot, Phaser e PixiJS:** motores próprios. Servem para outros projetos, como protótipos 2D, mas não migram para o Unreal.
- **Rapier, Colyseus e Zustand:** física, rede e estado. O Unreal já faz isto, por isso não há nada a migrar.

## Limites conhecidos

- O glTF não guarda tudo o que o three.js faz. Perdem-se as luzes hemisféricas e os materiais personalizados, e o Unreal converte tudo para o modelo metal/rugosidade. Convém testar primeiro uma cena pequena e confirmar a escala (metros no glTF, centímetros no Unreal).
- No blender-mcp, o Hunyuan3D e algumas fontes premium precisam de chaves próprias. Os modelos do Sketchfab podem precisar de conta e têm licenças variáveis, por isso confirma a licença de cada modelo.

## Próximos ensaios sugeridos

1. Uma peça da Baía feita no Blender com materiais e HDRI do Poly Haven, exportada e comparada no Unreal com o guia C2 · Barro mate.
2. Um estudo de luz e atmosfera em three.js, recriado depois no pós-processamento do Unreal.
3. Validação automática das previews com Playwright.
