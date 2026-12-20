# Polimento de assets do Tripo no Shadyport

Aplica este procedimento tanto a uma geração nova como a um GLB fornecido pelo jogador. A primeira versão entregue para jogar já deve passar por todo o ciclo de acabamento. Faz quantas iterações internas forem necessárias. Se o pedido for apenas para estudar proporções, identifica o resultado como estudo e mantém-no fora da frota ou do catálogo final.

O [pipeline do projeto](../AGENTS.md#pipeline-de-assets-2d-e-3d) define ferramentas, orçamentos por família, LODs, colisão e integração. O Lambo é a referência de separação, limpeza e inspeção. Para a forma, a cor e a resposta dos materiais, usa o exemplar aprovado da mesma família. Nos veículos, compara também com o Maré GT verde.

## 1. Antes de reduzir, desmonta o objeto no papel

1. Guarda o original intacto em `Assets/`, com origem, licença conhecida, SHA-256, escala e orientação. Trabalha numa cópia. Se a exportação do Tripo estiver disponível, aplica Smart Mesh antes de exportar. Se só recebeste uma malha densa, guarda um LOD0 intermédio reproduzível. Conserva a versão densa para transferir detalhe.
2. Observa frente, trás, dois lados, topo e fundo. Examina também o interior das cavidades. Alterna entre malha, cor base sem luz, material cinzento uniforme e material final. Faz uma volta com luz rasante. Regista onde a silhueta, os reflexos e as cores se desviam da referência.
3. Cria no README uma linha por peça com nome, peça-mãe, movimento, pivô, material, contacto e estado que expõe a face escondida. Exemplo do Lambo abaixo.

| Peça | Ligação e movimento | O que tem de ficar separado | Verificação |
|---|---|---|---|
| Porta | Dobradiça da porta | Chapa, forro, vidro e junta | Ao abrir, o vidro e o forro sobem. O espelho e o triângulo dianteiro ficam no carro |
| Mala | Eixo da tampa | Tampa, cobertura, lâmina, pés e remates do spoiler | Ao abrir, o spoiler sobe inteiro. Paredes e fundo ficam no carro |
| Roda | Centro do eixo | Pneu, jante e travão conforme o movimento real | Virar e rodar expõe a banda de rolamento. A cava fica fixa |
| Entrada de ar | Carroçaria | Rebordo, cavidade e lâminas | O preto acaba no rebordo sem atravessar a chapa |

Para cada peça pergunta o que muda quando roda, abre, se parte, muda de cor ou é removida. Se tiver movimento, destruição, substituição ou interação própria, dá-lhe uma peça funcional com pivô e ligação explícitos. Se só precisar de edição independente, separa-a no Blender e conserva a hierarquia no GLB. No Unreal, agrupa os acabamentos fixos por material e movimento quando isso preservar os estados e reduzir chamadas de desenho. Um grupo de vértices só facilita a seleção.

## 2. Diagnostica o defeito antes de mexer na cor

| Sintoma observado no Lambo | Como distinguir a causa | Correção e contraprova |
|---|---|---|
| Triângulos pretos no capô branco | Desliga o atlas e observa em cinzento. Se o fundo transparecer, verifica arestas abertas e faces invertidas. Se piscar ao mover a câmara, procura faces coincidentes | Volta a unir a superfície antes de reduzir, corrige a orientação ou elimina a sobreposição. Se desaparecer apenas sem a textura, verifica as UV e a secção do material. Repete com outra distância |
| Superfície com aspeto de barro ou reflexo aos saltos | Desliga primeiro o mapa de normais e depois observa a silhueta com luz rasante | Se a ondulação persistir, corrige a superfície e recalcula as normais. Se desaparecer, refaz o bake ou neutraliza o mapa nessa superfície lisa. Confirma com o brilho a atravessar a peça inteira |
| Dentes ou manchas nos limites entre preto, branco e vidro | Mostra uma cor plana por material e sobrepõe as arestas. Procura triângulos que cruzam o contorno | Corta os triângulos na fronteira. Atribui materiais distintos aos fragmentos. Verifica as duas extremidades, ambos os lados e o canto onde três materiais se encontram |
| Uma risca dupla sob o vidro | Isola o friso e compara o percurso da sua base com o fim da pintura | Calcula o corte e o friso a partir da mesma curva na superfície. Une os cantos e revê de cima e de perfil |
| Pneu branco só com a direção virada | Inspeciona o material efetivamente carregado e as UV da banda interior | No FVC2, uma secção com UV de textura pode carregar o atlas mesmo com o nome `rubber`. Usa a convenção descrita abaixo e testa as quatro rodas |
| Branco na base do spoiler ou preto solto na mala | Mede a altura da tampa por baixo de cada apoio em várias secções | Recorta os pés segundo o perfil curvo da tampa. Um corte horizontal único deixou uma faixa branca. Verifica a tampa fechada e aberta |
| Triângulos sob os farolins ou frestas nas cavas | Oculta o fundo da mala e os forros um a um, mantendo a pintura igual | Encurta o fundo que atravessa o para-choques. Prolonga o forro até à saia e recolhe a extremidade do lado do para-choques. Confirma com a direção nos dois extremos |
| Comandos a flutuar ou interior vazio | Abre as peças e observa da altura do encaixe e pelo lado oposto | Mede a superfície de apoio, dá espessura à base e fecha o verso. Volta a observar com as peças abertas |

## 3. Reconstrói as superfícies e as juntas

1. **Solda antes de reduzir.** Une apenas posições coincidentes da mesma superfície contínua. Mantém as UV por canto e as arestas duras intencionais. Preserva folgas, aberturas, vidro e peças distintas. No Lambo, reduzir ilhas UV independentemente abria fendas. Na malha fechada intermédia, cada aresta geométrica deve ter duas faces incidentes. Numa folha ou abertura deliberada, valida o perímetro esperado em vez de tapar o vão.
2. **Recupera a forma antes do brilho.** Compara secções transversais com a referência. Corrige a curvatura das zonas amplas. Separa o forro da pele exterior antes de suavizar. No tejadilho do Lambo, a altura da coroa e a direção das normais vêm da mesma superfície. Ao transferir normais do original, filtra por proximidade, orientação e distância ao plano local para não puxar detalhe do verso. Preserva vincos, arestas de portas e quinas maquinadas.
3. **Corta no referencial da peça fechada.** Traça a fronteira com amostras da própria malha. Para cada aresta com distâncias assinadas de sinais opostos, calcula `t = d0 / (d0 - d1)` e cria o ponto `p0 + t * (p1 - p0)`. Interpola normais e UV por canto com o mesmo parâmetro. Guarda os dois lados e triangula-os sem inverter a orientação. Nos cantos, aplica cada plano sucessivamente. Um triângulo comprido pode atravessar uma peça sem ter nenhum vértice dentro dela.
4. **Verifica cada corte.** Compara a soma das áreas dos fragmentos com a face inicial no mesmo espaço. Verifica a área UV quando houver textura. Duas faces vizinhas devem partilhar a mesma posição na interseção. Remove fragmentos de área nula após converter para a precisão de exportação. Procura duplicados, normais invertidas, interseções e fendas. Selecionar faces pelo centro ou exigir os três vértices dentro do recorte deixa dentes.
5. **Dá espessura ao que abre.** Cria rebordo, junta, verso e interior a partir do contorno recortado. Mantém a junta no referencial certo. Não deixes uma cópia da pele original por baixo. Confirma que as paredes fixas não atravessam o exterior. Só depois subtrai os pivôs locais e liga os filhos ao pai.
6. **Reduz sem estragar o trabalho.** Se os cortes fizerem ultrapassar o orçamento, começa por superfícies internas e planas. Bloqueia perímetros, vincos, juntas, silhuetas e encaixes. Rejeita colapsos que invertam faces ou mudem a ligação entre superfícies. Compara os contornos antes e depois. Conta a soma de todas as peças visíveis, incluindo forros e acabamentos.

## 4. Impede a contaminação entre materiais

- Dá secções distintas a pintura, borracha, vidro, metal, interior, óticas e cavidades onde os limites são físicos. Mantém a pintura lisa uniforme. Remove reflexos, sombras, sujidade e fissuras inventados pelo Tripo. Ajusta rugosidade e metalicidade por material sob a mesma luz da referência.
- Conserva texturas onde existe detalhe real, como tecido, madeira, inscrições, borracha com desenho ou desgaste aprovado. Separa ilhas, preenche a margem com a cor da própria ilha e inspeciona os mipmaps à distância de jogo. Se o detalhe desaparecer ao remover o atlas, recupera-o com geometria ou uma textura própria. No Lambo o emblema passou a ter face e contorno separados.
- Verifica a atribuição no ficheiro exportado e no motor. No [carregador FVC2](../Source/Shadyport/Visuals/Vehicles/ShadyportFleetMeshes.cpp), o primeiro par de UV da secção pode selecionar o material do atlas. Uma secção sólida do Lambo usa `(-1,-1)` em **todos** os vértices. Nunca mistures os dois regimes na mesma secção. Só as jantes mantêm o atlas. Esta sentinela é específica do FVC2. Em GLB, FBX ou Static Mesh comum verifica os índices de material e as texturas ligadas a cada secção.

## 5. Repete a inspeção por família

| Família | Separar e observar | Exercício obrigatório quando aplicável |
|---|---|---|
| Veículo | Painéis, para-choques, grelhas, lâminas, pilares, tejadilho, vidros, óticas, espelhos, cavas, pneus, jantes, tablier, consola, bancos e forros | Percorre os dois lados. Abre e fecha portas, capô e mala. Vira nos dois sentidos, roda os pneus, conduz, entra e sai. Observa a vista exterior de cada lugar, o dano e a quebra de vidro |
| Arma ou ferramenta | Corpo, pega, lâmina, mira, carregador, gatilho e peças que deslizam | Equipa, guarda, usa e recarrega. Observa a mão, o lado oculto, o alojamento vazio e os extremos do movimento. Confirma o pivô e os contactos |
| Item, saque ou equipamento | Tampa, fechos, alça, costuras, etiquetas, fundo, peças removíveis | Inspeciona no chão, na mão, equipado e largado. Abre ou remove componentes. Verifica apoio no solo, escala, colisão, pega e leitura no inventário |
| Objeto do mapa ou edifício | Base, molduras, portas, janelas, caixilhos, ferragens, vidro, interior e costas visíveis | Percorre o objeto no mapa real. Inspeciona cantos, contacto com piso e paredes, peças repetidas, colisão, sombras e mudança de LOD. Testa portas e destruição pelos dois lados |
| Personagem ou roupa | Pele, cabelo, olhos, tecido, acessórios e limites entre módulos | Testa corpos compatíveis, poses e gestos em movimento. Verifica pesos, costuras e interpenetrações. Aplica ainda as regras de anatomia e animação do projeto |

## 6. Fecho antes de mostrar ao jogador

- Reabre o Blender e o ficheiro exportado. Confere hierarquia, pivôs, materiais, texturas, orientação, escala, triângulos e LODs. A contagem pode mudar por deduplicação na exportação. Explica a diferença antes de aceitar o resultado.
- No Unreal, recolhe as seis vistas possíveis, vistas a três quartos de ambos os lados e pormenores das juntas. Faz uma passagem à distância normal, outra próxima e outra a atravessar os LODs. Move a câmara e a luz para distinguir reflexo de defeito fixo. Revê os estados intermédios e os extremos de cada mecanismo. Usa o mapa e a iluminação de destino além da TestZone quando aplicável.
- Uma face com cor alheia, uma fresta involuntária, uma peça a atravessar outra ou um filho que fica para trás obriga a corrigir e repetir a vista que revelou o problema, a vista simétrica e a inspeção do conjunto. Um teste de geometria não valida o aspeto no motor.
- Guarda em `output/<execução>/` as capturas, logs e medições. Regista no README origem, passos reproduzíveis, peças e ligações, materiais que conservam mapas, orçamento, testes executados e limites. Confirma a versão carregada pela Live e identifica ao jogador a janela e o local. Se faltar uma verificação, indica-a explicitamente.

## Caso reproduzível do Lambo

Consulta a [ficha do Lambo](../Assets/Veiculos/Lambo/README.md) para a ordem de reconstrução. [LamboReduce.py](../Tools/Atelier/LamboReduce.py) prepara a malha. [Lambo.py](../Tools/Atelier/Lambo.py) trata das normais, painéis, juntas e cavas. [LamboTopology.py](../Tools/Atelier/LamboTopology.py) corta os materiais e simplifica o interior. [LamboCabin.py](../Tools/Atelier/LamboCabin.py) monta o habitáculo. [LamboBlend.py](../Tools/Atelier/LamboBlend.py) exporta a hierarquia. Reutiliza o método. As coordenadas e os raios destes scripts são exclusivos deste modelo.

Na raiz, após exportar o Lambo, executa estes testes em Development, um de cada vez.

```powershell
python Tests/lambo_uv.py
./Tests/Lambo.ps1 -CloseUp
./Tests/Lambo.ps1 -Tyres
./Tests/Lambo.ps1 -Panels
./Tests/Lambo.ps1 -Cabin
./Tests/Lambo.ps1 -Inspect
./Tests/Lambo.ps1
```

O [teste geométrico](../Tests/lambo_uv.py) verifica a hierarquia, a restrição do atlas às jantes, os 4 pneus, os frisos, as cavas, o capô em 301 101 amostras e a subida do spoiler. O [teste no Unreal](../Tests/Lambo.ps1) inclui 10 aproximações, as rodas dianteiras viradas a 32° para cada lado, painéis abertos, interior, dano e condução. Compara com `./Tests/Lambo.ps1 -Reference` para o Maré GT. Para outro asset cria testes equivalentes nas suas medidas e estados.

A referência revista ficou com 77 objetos editáveis, 14 conjuntos FVC e 74 641 triângulos no jogo. Estes números descrevem o Lambo. O critério para os próximos assets é que cada limite de material e cada encaixe se mantenham limpos nos estados em que o jogador os vê.
