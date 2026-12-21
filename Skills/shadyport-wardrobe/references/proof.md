# Ficha de prova

Regista ID, versão, original, licença, destino, evidência de aprovação e referências. Por detalhe anota vista, região, dimensão, material, defeito inicial, correção, antes/depois e estado. Mantém vistas comparáveis de frente, perfil, costas, interior e em movimento.

## Controlos locais

Na raiz executa python Skills/shadyport-wardrobe/scripts/measure.py para medir os dois corpos de referência. Os dados Rua locais não são redistribuíveis. Para um novo molde deriva a forma dos FBX atuais e confirma que correspondem à cache.

Os comandos seguintes são regressões do conjunto original. O importador wardrobe.py substitui as peças originais e não serve para estrear outro ID.

- python Tools/Street/Clothing/fit_stage.py --check-only verifica as entradas do estudo original.
- python Tools/Street/Clothing/fit_stage.py mede as poses base do casaco e máscara originais.
- python Tools/RunTest.py -n 1 -- Tests/StreetWardrobe.ps1 testa o Vestuário existente. Para outra peça acrescenta verificações do ID real F/M, componente, Leader Pose, visibilidade e combinações. Confirma as capturas e pesquisa avisos de material e esqueleto.
- python Tests/languages.py valida textos.

## Matriz por peça nova

Regista cada corpo F/M, forma corporal e rosto aplicável, ação, instante, combinação de roupa, ombro, profundidade máxima em mm, contacto proibido, captura e resultado. Conta os casos em falta. Mede na malha deformada após reimportar. Em contactos de pele aplica o teto de 12 mm do projeto. Rejeita sempre pele visível através do tecido, olhos tapados, objetos suspensos ou perda de detalhe.

Inclui repouso, corrida, agachamento, sprint, mira bilateral e rotação da cabeça, com transições. Para o rosto verifica pálpebras, sobrancelhas, têmporas, cabelo, orelhas e correias. Para mangas verifica cotovelos, axilas, mãos e pegas. Para calças verifica anca, entrepernas, joelhos e calçado. Mede triângulos, materiais e LOD do conjunto vestido. A referência de LOD0 da personagem completa é 35–65 mil triângulos. Assinala desvios e não extrapoles uma aprovação do Vestuário para partida.

## Prova estática no Blender

Abre uma cópia com corpo Rua e peça ligados à mesma armadura na pose de referência. Os nomes das chaves Corpo_ e Cara_ têm de corresponder nas duas malhas quando a peça segue essas variações. Executa a partir da raiz, substituindo caminhos e nomes. Repete para M.

```powershell
blender -b output/wardrobe-onda-01/SK_Onda_F.blend --python-exit-code 1 -P Skills/shadyport-wardrobe/scripts/contacts.py -- --piece SK_Onda_F --csv output/wardrobe-onda-01/F.csv
```

O teste soma os deltas de corpo e rosto na pose de ligação e cruza as superfícies trianguladas. Cada linha conta pares de triângulos em interseção. Investiga contactos intencionais. Zero pares não mede folga, objetos totalmente contidos, cabelo separado, modificadores, animação ou fidelidade do FBX. Verifica cada um à parte.

## Regressão da Onda

Em malhas esqueléticas não concluas que um material está aplicado por existir o respetivo ficheiro. Uma primeira importação da Onda deixou os três slots vazios. Atribui por material_slot_name, confirma material_interface por slot e guarda a malha. Reabre num novo processo, verifica o nome e a cor em cada tamanho, com e sem casaco. Espera pela compilação dos shaders e repete a primeira seleção. Um teste que apenas confere o esqueleto também passa com o material cinzento de substituição.

A Onda ocupa o mesmo lugar da máscara de tecido. O teste RuaWardrobe inclui a sequência adicional só quando existem ambas as malhas SK_Onda_F e SK_Onda_M. Exige as quatro capturas wave-0, wave-1, wave-coat-0 e wave-coat-1 para validar essa instalação. Não confundas o sucesso do percurso antigo com cobertura do novo acessório.
