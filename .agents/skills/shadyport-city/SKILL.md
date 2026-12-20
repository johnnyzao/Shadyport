---
name: shadyport-city
description: Usar no Shadyport para localizar recursos urbanos, planear ou construir ruas, fachadas, interiores e quarteirões modulares, ou testar módulos na plantação da base. Exclui economia da plantação, HUD e mapa da interface.
---

# Construção modular do Shadyport

Lê o [AGENTS.md](../../../AGENTS.md), as regras aplicáveis, o [índice](../../../RESOURCE_INDEX.md) e, quando presente, a skill local `shadyport-graphics`. Usa a Cave da base privada como referência de ensaio. Para acabamentos de interiores e exteriores aplica o [método da Cave](../../../Docs/Regras/Assets.md#método-da-cave) na área pedida. Uma investigação não autoriza produção, importação, preview, direção artística ou gastos.

## Pesquisa e ensaio estático

1. Identifica o objeto, distância de observação, quantidade, dimensões, partes móveis e função jogável. Pesquisa por função e nome interno na raiz, por exemplo `rg --files Assets Content | rg -i "prateleira|SM_Shelf|ShopShelf"`. Cruza com `rg -n "ShelfPlus|ShopShelf" Source Docs`. Verifica também nomes compostos em tempo de execução.
2. Corre `python .agents/skills/shadyport-city/scripts/cave.py` para cruzar o catálogo com GLB, FBX e pacotes locais e identificar as fases dos vasos em Refresh. Uma falha pede inspeção do caminho ou mudança de formato. Não corras import_farm.py para reparar o inventário.
3. Compara os candidatos por função. Por exemplo, a prateleira da Cave passa de 140 para 220 cm. Confirma o espaço da variante larga, os pontos dos sacos e o acesso ao cacifo antes de propor ShopShelf. Distingue original, pacote, referência no código, validação em execução e aprovação artística.
4. Apresenta a opção mais simples que cumpre os requisitos, o que falta e o teste que decidirá. Prioriza a reutilização local, depois adaptações, materiais, módulos e bibliotecas licenciadas. Mantém as decisões no README da família e os atalhos no índice quando houver novidades.

Na criação, redesenho ou acabamento de cenário corrente segue [Blender + VTD](../blender-vtd-pbr/SKILL.md) sem Nano Banana por defeito. Confirma as exceções no AGENTS.md pela função da peça.

## Quando houver pedido de implementação

- Mede em cm a partir dos encaixes existentes. Regista largura, profundidade, altura, pivô, frente, posição das ligações e volume livre. Testa duas peças contíguas e um canto para detetar frestas, sobreposição, UV descontínuas ou colisão duplicada. Separa decoração instanciável de portas, obstáculos e objetos com estado.
- Começa na Cave. No Unreal Development, compara antes e depois com o mesmo perfil isolado, câmara e resolução, mantendo a luz fixa quando só mudarem os materiais. Percorre alçapão, escadas, mesas, bancadas, prateleira, cacifo e regresso. Confirma interação e câmara nos dois ombros, mesa inicial e expansão completa, rega, rotor e prateleira grande. Regista obstruções, tempos CPU/GPU, chamadas de desenho e memória em output/ por execução. Segue as regras de fila, Bulk e testes da raiz.
- Só passa ao Porto/Gaia ou à Marina mediante pedido para intervir no mapa. Repete as medições no exterior, a pé e de carro, perto e longe, com dois clientes em zonas distintas. Os dois mapas carregam inteiros, sem grelha de streaming. A Cave não valida tráfego, carregamento do mapa ou replicação.
