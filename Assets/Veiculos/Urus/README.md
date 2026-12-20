# Urus · SUV piloto

Conceito aprovado em [Conceito/Urus.png](Conceito/Urus.png). [Dimensões reais](Medidas.md).

[Tripo Studio · geração única](https://studio.tripo3d.ai/pt/workspace/generate/95f214ef-0f1f-4e6c-8886-1cb32243efaf). O Studio atribuiu o identificador 95f214ef-0f1f-4e6c-8886-1cb32243efaf. Sem chave de idempotência visível. Recuperar pelo endereço acima, sem voltar a gerar.

Entrada multivista sem prompt textual adicional. Frente, esquerda, direita e traseira correspondem a front.png, left.png, right.png e back.png em Conceito. [Prompts 2D](Conceito/Prompts.md).

Modelo HD H3.1 Preciso, malha Ultra, limite de 2 milhões de triângulos, textura 2K, remoção de iluminação e PBR. Sem geração em partes, Smart Mesh ou retopologia. Preço apresentado e debitado de 45 créditos em 100. Licença específica por confirmar.

## SHA-256 das entradas
- back.png  C71E00DE9B8217FAA2B153727DB66E8697186D166048744024955D3CC6C7FF91
- front.png  BCDF8E1FA01E37082E6809BBB5B97B96FB078C29BD488C1F40F4630E971C88C7
- left.png  6256EFA99997D329311316191762779479B7BFFBC2573404CE64E12569FF8F72
- right.png  21E3C53E832A6E577A360FC5B603F6546F96A2D8A4193843A76F2DC50F6ECBF8
- Urus.png  8CCC2445DCEA98B2E3D6B5815124542F6977FC839E7357AC5D35CA80098629C5

## Original

Urus-original.glb · 74 947 452 bytes · SHA-256 64E432590B5D4F76C496F86E16245A51B8D0A06A8A7688D6D5AAB61D5CB20B45

Exportação GLB 2K à escala de origem, sem redução. O Studio indica 1 954 834 faces e 1 043 010 vértices.

## Inspeção da malha recebida

GLB 2.0 com uma malha e um material. 1 954 834 triângulos, 1 043 003 vértices no atributo POSITION, menos 7 do que o contador do Studio. Mapas de cor, normal e metalicidade/rugosidade com 2048 × 2048 cada. Blender com frente em -Y e vertical +Z.

Ao normalizar virtualmente o comprimento para 5112 mm, a caixa mede 2170 mm incluindo os espelhos e 1627 mm de altura. Para estimar os eixos, separar os lados e as metades longitudinais e calcular o ponto médio dos extremos longitudinais dos pneus abaixo de 35, 55, 80, 110 e 140 mm do solo. Nas dez medições, distância entre eixos de 3002 a 3005 mm, alvo 3003 mm. A largura de carroçaria sem espelhos requer medição própria.

As vistas de inspeção em output/urus-fase2 usam Blender Workbench em cinzento e com textura de cor. A secção de validação documenta o ensaio posterior no Unreal.

## Peças e movimentos

As medidas do ficheiro UrusConfig.py estão em centímetros acima do chão, com +X para a frente e −Y para o condutor. As colunas indicam as verificações a executar. O estado dos ensaios é registado à parte.

| Peça | Mãe e movimento | Pivô em cm | Material | Verificação |
|---|---|---|---|---|
| Carroçaria | chassis, fixa | 0,0,0 | pintura lisa | luz rasante, juntas e colisão |
| Capô | carroçaria, inclinação +48° | 110,0,112 | chapa e forro | para-brisas e extremidades dos amortecedores |
| Mala | carroçaria, inclinação −55° | −155,0,152 | chapa, vidro e forro | rebordo, bagageira, óticas e spoiler |
| Porta dianteira esquerda | carroçaria, rotação lateral +60° | 88,−90,84 | chapa, vidro, forro | pilar A e condutor |
| Porta dianteira direita | carroçaria, rotação lateral −60° | 88,90,84 | chapa, vidro, forro | pilar A e passageiro |
| Porta traseira esquerda | carroçaria, rotação lateral +60° | −23,−93,86 | chapa, vidro, forro | pilar B e cava |
| Porta traseira direita | carroçaria, rotação lateral −60° | −23,93,86 | chapa, vidro, forro | pilar B e passageiro |
| Rodas dianteiras | cubos, tração e direção | 146,1 / ±84,75 / 40 | borracha e jante | dois extremos da direção e rotação |
| Rodas traseiras | cubos, tração | −154,2 / ±85,5 / 40 | borracha e jante | rotação e travagem |
| Cavas | carroçaria, fixas | chassis | revestimento escuro | verso com direção virada |
| Para-brisas e vidros laterais fixos | carroçaria | chassis | vidro | quebra individual e transparência |
| Espelhos | portas dianteiras | dobradiças dianteiras | caixa e espelho | abertura e folga dos pilares |
| Grelhas e óticas | painel correspondente | local do painel | grelha, lentes e metal | fronteiras e orientação |
| Volante | coluna, rotação ±42° | 29,−37,106 | aro escuro | mãos, eixo e folga do tablier |
| Bancos dianteiros | piso | assento a 45,4 | estofos | contacto da bacia e pernas |
| Banco traseiro | piso | assento a 46,4 | estofos | folga com encostos dianteiros |
| Tablier e consola | carroçaria | chassis | plástico e metal | apoios, pés e joelhos |
| Compartimentos | carroçaria | chassis | forro e metal | tampa aberta, verso e fundo |
| Amortecedores | base no cofre, ponta no capô | 140 / ±45 / 78 e 116,5 | metal | extensão ao abrir |

## Integração

O índice 8 acrescenta o Urus à garagem e ao catálogo dinâmico de K. A curva do SportSUV corresponde à do Apex. Mantém os três lugares da classe. O passageiro de trás pode entrar pelo lado de aproximação. A carroçaria, quatro rodas, capô, quatro portas e mala ocupam onze índices de dano. O Urus usa quatro bits para a peça e quinze para a sequência de impactos. Os outros carros conservam os três e dezasseis bits originais. A tampa da mala está no conjunto principal para o vidro traseiro receber impactos.

O carregador associa os níveis LOD1 e LOD2 às peças intactas por nome e pivô. Os danos usam malhas próprias por veículo. A sentinela UV é (-1,-1) em todos os cantos das secções sólidas. Os ajustes RecessVerticeDeck e FitVerticeCabin continuam exclusivos do Apex.

## Reprodução na raiz do Shadyport

Usar Blender no PATH e Python com NumPy, trimesh, SciPy e Pillow. Guardar os FVC existentes antes de regenerar. O primeiro passo solda a malha e reduz por etapas. O segundo transfere as normais do original e monta cada nível. O terceiro lê os dados do jogo e exporta o editável e o GLB.

~~~powershell
blender -b --factory-startup -P Tools/Atelier/UrusReduce.py
python -B Tools/Atelier/Urus.py
blender -b --factory-startup -P Tools/Atelier/UrusBlend.py
python -B Tests/urus_uv.py
python -B Tests/lambo_uv.py
python Tests/idiomas.py
./Tools/Compilar.ps1
python Tools/Testar.py -n 2 -- Tests/Urus.ps1
python Tools/Testar.py -n 1 -- Tests/Lambo.ps1
./Tools/Shadyport.ps1 Live -TestZone -Urus
~~~

Repetir o teste Lambo com cada opção em separado, -CloseUp, -Tyres, -Panels, -Cabin, -Inspect e -Reference. As capturas do piloto ficam em output/urus-unreal-*. Os intermédios da redução ficam em output/urus-fase2.

| Nível no jogo | Triângulos montados |
| --- | ---: |
| LOD0 | 65 286 |
| LOD1 | 41 763 |
| LOD2 | 27 756 |

O GLB final tem 63 676 triângulos. A exportação omite 1 610 faces coincidentes do verso das cavas e paredes. Para medir o orçamento no motor contam os dois FVC de cada nível. Os níveis reduzidos são para peças intactas. O verificador geométrico amostra a folga dos pneus com a suspensão em repouso. Não mede o contacto dos ocupantes durante o movimento.

## Próximo veículo

Reutilizar os cortes, a transferência de normais e o escritor FVC2 de FleetPanels.py. Criar uma configuração equivalente a UrusConfig.py com medidas, eixos e dobradiças próprias. Redesenhar os limites dos materiais e as secções do habitáculo sobre a nova malha. Repetir a inspeção dos dois lados antes de aceitar os cortes. Os scripts do Lambo permanecem independentes. Estimar 45 créditos para uma geração com estas opções se o preço se mantiver. Confirmar no Studio antes de gastar. A redução e as correções locais não consomem créditos.

## Validação no Unreal 5.9 Development

A execução output/urus-unreal-20261220-011837-658579 passou nos oito modos. Foram revistas as 55 capturas, incluindo as 16 comparações com câmara e luz comuns na TestZone. O arquivo output/urus-integracao/Comparativo-TestZone.zip contém essas 16 imagens. Registos em output/urus-integracao/revision.log.

- Compare e Details cobrem frente, lado, três quartos, óticas, juntas, vidros e cavas. Após a primeira passagem foram revistos a grelha, os LEDs, o pilar central, as juntas do capô e o recorte dos farolins.
- Panels e Tyres mostram os quatro painéis laterais, a mala, o capô, o habitáculo e as rodas nos dois extremos da direção. As vistas de inspeção impõem os ângulos. O ensaio Drive testa separadamente a porta do condutor, capô e mala em movimento, rotação das quatro rodas, direção, deslocação, entrada, mudança de lugar, saída, deformação e oito vidros independentes.
- Admin abriu K na base, procurou Urus e gerou o veículo. O menu mostra o símbolo genérico de veículo. Bay registou quatro vistas na Baía.
- Network confirmou na TestZone a entrada de dois jogadores, a mudança do passageiro para trás e a saída de ambos com um anfitrião jogável e um cliente remoto na mesma máquina.
- Os processos de teste usam NoSound. O código seleciona o perfil de motor do Apex. As capturas permitem rever a postura, mas não quantificam o contacto de cada dedo nem a distância da pele em todos os fotogramas. O brilho em cada condição meteorológica e a ausência absoluta de interseções não foram certificados.
- Os SHA-256 de vertice, verticeBay, lambo e lamboBay coincidiram com os valores anteriores ao piloto. Os testes urus_uv e lambo_uv passaram. A geração do Urus reproduziu os seis ficheiros FVC2 byte a byte.
- O índice 8 aplica-se à raiz testada. Na integração futura com as motas 8 e 9, manter o Urus no fim da tabela, atualizar LastGarageCar e repetir a validação antes de publicar.
- Lambo passou nos sete modos pedidos, incluindo Panels e Normal após repetição. Nas primeiras tentativas desses dois modos faltou o módulo do jogo durante a compilação partilhada. Os registos de sucesso são lambo-RetryPanels.log e lambo-RetryNormal.log em output/urus-integracao. LAMBO_CHECK PASS com 295,9 cm, quatro rodas, direção, porta, capô e mala. O teste de idiomas da entrega verificou 1 364 textos sem erros.
