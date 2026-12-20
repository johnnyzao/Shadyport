---
name: shadyport-skins
description: Criar, adaptar ou rever skins, estampados, pinturas e acabamentos PBR em peças 3D já aprovadas do Shadyport, incluindo roupa, armas, objetos e veículos. Usar quando só muda a superfície. Exclui novos modelos, alterações de forma, ajuste ao corpo, rigging e ícones.
---

# Shadyport Skins

Parte da peça aprovada. Esta skill contém o fluxo Blender necessário. Dispensa geração de conceito, reconstrução e ajuste de roupa. Segue as [regras do projeto](../../AGENTS.md), incluindo gráficos, autorizações de direção artística e preview, e [materiais](../../Docs/Regras/Assets.md). Aprovar uma skin não autoriza alterar o jogo, publicar ou gastar créditos.

## 1 · Fixar a base no Blender

- Confirma a revisão, origem, licença, medidas e utilização. Guarda o original, os hashes e uma vista inicial. Trabalha numa cópia em output/ por execução. Se o pedido exigir mudar contorno, contacto, folgas, rig ou UV, separa essa alteração da skin e identifica a decisão pendente.
- Abre a referência e a versão anterior. Regista por componente a zona, cor, orientação, dimensão real, acabamento, marcas a manter e áreas intactas. Guarda máscaras próprias para símbolos, riscos e desgaste distintivo, separadas do ruído secundário. Sem referência nova, conserva a identidade aprovada.
- Inspeciona na cópia as ilhas e o canal UV efetivamente usado, densidade, espelhos, sobreposições, margem de mipmaps, costuras, slots e comportamento em deformação. Usa uma grelha temporária para verificar distorção. Uma área UV total de 1 não exclui sobreposição. Preserva pivôs, hierarquia, índices, normais, tangentes, grupos, pesos, formas corretivas, controladores e LOD.
- Para partilhar uma textura entre variantes, compara coordenadas por canto, faces, orientação e correspondência física dos painéis. Testa cada variante vestida ou montada. Se houver conflito usa máscaras ou mapas por variante. Nunca corrige o original para fazer caber o desenho.

## 2 · Preparar e ligar os mapas

Reutiliza a base material e os canais válidos. Separa suporte, pigmento, relevo e desgaste. Orienta a trama ou o escovado na escala da peça. Evita sombras e reflexos pintados na cor. Para desgaste específico usa os mapas da própria malha e uma receita VibeTextureDesigner conforme Assets. Não confundas micro-oclusão sintética com AO da geometria. Preserva vidro, transparência, emissão e materiais fora do pedido.

### Perfil têxtil aprovado

A bandana SK_Mask_F/M de 97a2b750 usa um atlas horizontal 2048 × 512 nos cinco painéis. Frente em U 0,5, nariz em V 0,672 e união na nuca em U 0/1. Faz coincidir a repetição nas extremidades ou atenua o motivo junto à união. Compensa no desenho a compressão vertical observada na peça.

Usa Python com NumPy, Pillow e OpenCV e uma instalação local de [VibeTextureDesigner](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28). O exemplo parte da raiz com uma pasta de trabalho nova, um PNG RGB opaco já alinhado e o FBX copiado. Ajusta os caminhos. Passa --cli se o executável estiver fora de target/release.

~~~powershell
$s = "skills/shadyport-skins"
$d = "output/ensaio-skin"
python -B "$s/scripts/tecido.py" "$d/estampa.png" "$d/mapas" --preset 1 --vtd output/rua-vtd/vtd
~~~

Os perfis de [bandana.json](assets/bandana.json) seguem a ordem Azulejo, Brasa, Maré, Mordida e Solstício. Cada linha contém ciclos U/V, rugosidade do tecido, redução pela tinta e altura relativa da tinta. Para variantes passa --recipe com uma cópia ajustada. O perfil aplica trama, variação de fibra, bainha e pontos nos limites horizontais. Usa --ink-mask com máscara cinzenta branca na tinta para desenhos novos. A estimativa por luminosidade reproduz o estudo e falha em pigmentos escuros. O desenho é um input separado.

Para outros atlas adapta a receita numa cópia, mede a escala e localiza as costuras com máscaras. Para pintura, polímero, madeira ou metal usa mapas próprios da família. Evita tecido em superfícies rígidas. Metalicidade zero para tecido e tinta opaca comum, metal apenas onde o substrato metálico está exposto.

### Blender 4.5

~~~powershell
$b = @("-b","--factory-startup","--disable-autoexec","-t","3","--python-exit-code","1","-P","$s/scripts/blender_skin.py","--")
blender @b "$d/SK_Mask_F.fbx" SK_Mask_F
blender @b "$d/SK_Mask_F.fbx" SK_Mask_F --maps "$d/mapas" --slots 0 1 2 3 4 --out "$d/F.blend"
~~~

O primeiro comando inspeciona o objeto pelo nome. O segundo aplica um atlas opaco apenas aos slots indicados, empacota os três PNG, reabre e compara os dados no JSON adjacente. Usa destinos novos. Repete para M. Aceita FBX, GLB e BLEND. A comparação começa após a importação e cobre o objeto escolhido. Confere separadamente a importação, outros objetos, animações, controladores e dependências externas. Para shaders especiais duplica o material e preserva as ligações específicas em vez de substituir o slot inteiro.

No Principled BSDF usa BaseColor.png sRGB, NormalGL.png tangente via Normal Map e ORM.png linear com G rugosidade e B metalicidade. Reserva R para oclusão no destino, sem escurecer o albedo. O auxiliar não liga AO ao Principled. Para Unreal usa NormalDX.png com verde já invertido uma vez. Se exportares GLB autónomo, liga também a oclusão ao exportador, preserva a normal OpenGL, valida com Khronos e reabre para comparar canais, tangentes e geometria. Não redistribuas malhas privadas.

## 3 · Verificar e corrigir

Compara referência, versão anterior e resultado a 100% antes de aproximar a 200% e 400%. Mantém câmara, luz e exposição. Confere frente, perfil, verso, distância de jogo, luz difusa e rasante em movimento. Verifica costuras, repetição, legibilidade, cintilação, compressão, relevo, brilho e marcas em cada componente. Regista desvio, correção, antes/depois e limitações. Corrige regressões e repete as vistas afetadas após exportar.

Na preview autorizada usa Chrome desktop com rotação, zoom, luz lateral, base original e alternância de cor simples/PBR no mesmo enquadramento. Para vestuário sincroniza os dois Humanoits. Guarda em output/ as capturas, versões, receita, parâmetros, proveniência e testes. Preserva a referência anterior. Distingue estudo, aprovação artística e integração testada no Unreal Development. Só integra quando solicitado.
