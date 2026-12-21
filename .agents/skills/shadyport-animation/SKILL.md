---
name: shadyport-animation
description: Preparar, criar, corrigir, integrar e validar animações do Shadyport. Usar em poses, locomoção, mocap, gestos, equipamento, pegas, contactos, IK, transições, estudos e testes de movimento de personagens e objetos animados.
---

# Animação do Shadyport

Parte da ação pedida. Só procura, imita ou adapta outra animação como modelo se o jogador a indicar, e apenas no aspeto pedido. Sem indicação, avança sem pedir uma referência. Ao corrigir uma ação, observa a própria ação e preserva tudo o que estiver fora do pedido.

Lê o [AGENTS.md](../../../AGENTS.md) e as regras aplicáveis, incluindo [Animação](../../../Docs/Regras/Animacao.md) e [Assets](../../../Docs/Regras/Assets.md). Mantém o processo técnico de mocap, a composição de camadas, a transição da arma e os controlos de regressão exigidos. Nenhum destes determina a coreografia do novo gesto. Respeita os limites de estudo, preview, direção artística e integração.

## Preparar

Antes de animar, executa a partir da raiz `python -B .agents/skills/shadyport-animation/scripts/preflight.py`. Acrescenta `--unreal` para preparar testes no motor e `--require caminho` por recurso necessário identificado. O script verifica ficheiros, sem abrir o jogo. Resolve faltas relevantes antes da etapa dependente.

Preenche a [ficha de preparação](references/preparation.md) no plano de trabalho. Para uma correção localizada basta identificar o defeito, a fase, a camada responsável e o teste que o deteta. Numa auditoria, aplica os mesmos critérios ao que existe sem modificar a ação.

## Construir e corrigir

1. Marca os eventos de jogo e os instantes de contacto. Experimenta primeiro a pose mais restrita com as proporções reais. Se for impossível, muda o apoio, o alcance ou a trajetória antes de polir.
2. Para mãos, chão, objetos e pares de personagens aplica [Contactos e IK](references/contacts-ik.md). Para movimento simultâneo, retargeting ou rotações inesperadas usa [Camadas](references/locomotion-layers.md). Se a ação ocupar as mãos com arma equipada, segue [Transições de arma](references/weapon-transitions.md).
3. Liga as fases. Observa o movimento à velocidade de jogo e depois percorre os fotogramas, incluindo as misturas. Localiza a primeira divergência, corrige a origem e repete a sequência completa e os casos afetados.
4. Segue a [validação](references/validation.md). Distingue preparação, estudo, integração na raiz, verificação no Unreal e aprovação do jogador. Entrega o resultado observado, a evidência e as lacunas.
