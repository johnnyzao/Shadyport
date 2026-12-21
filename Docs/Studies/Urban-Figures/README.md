# Figuras urbanas

Estudo autónomo. Nenhum ficheiro de jogo, cenário, personagem ou animação de outro projeto entra nos modelos. As imagens de conceito são ilustrações geradas e existem separadamente das cenas editáveis de Blender.

## Arte

- [Íris](references/Iris.png) usa um corta-vento violeta com encaixes claros, calças de bolsos laterais e saco de nylon preto. O cabelo apanhado prolonga a silhueta acima da gola.
- [Nico](references/Nico.png) tem um lenço de linhas topográficas, camisa com hibiscos e um saco de pele. Na vista de costas, o nó do lenço e os reflexos da ferragem ficam em planos diferentes.
- [Nilo](references/Nilo.png) segura a alça de uma bolsa compacta. O casaco verde tem punhos canelados. A configuração da alça nas imagens geradas pode variar entre vistas.
- [Vista em terceira pessoa](references/Third-person.png) e [poses de transporte](references/Iris-cargo.png) são estudos de enquadramento e peso. As quatro poses ilustram o transporte e não constituem uma sequência articulada pronta para reprodução.

## Modelo independente

Abrir [Nilo-Walk.blend](Nilo-Walk.blend) no Blender 5.2.5. Espaço reproduz a marcha no lugar. A ação tem chaves entre 1 e 25 e o intervalo de reprodução vai de 1 a 24, a 24 imagens por segundo. O último fotograma de referência coincide com o primeiro. A rotação da apresentação pertence ao vídeo. O esqueleto tem 28 ossos. O apoio muda entre o calcanhar e a parte dianteira do pé. A inclinação da cabeça compensa parcialmente o movimento dos ombros. A mão direita acompanha a passada, a esquerda fica junto da alça.

O [vídeo](Nilo-360.mp4) mostra a geometria real. A cena de partida [Nilo.blend](Nilo.blend) tem a pose estática, duas câmaras, materiais procedimentais e iluminação de estúdio. Os renders [corpo](Nilo-Body.png) e [retrato](Nilo-Portrait.png) são dessa versão. O [script da marcha](Walk.py) acrescenta o troço traseiro da alça, oculta costuras rígidas e calcula a pose das pernas. Para voltar a gerar os ficheiros da marcha, numa cópia da pasta, usar `blender -b Nilo.blend -P Walk.py -- --filme`.

O modelo é um protótipo. O rosto, cabelo, mãos, pregas e ombros têm menos detalhe do que a ilustração. A roupa não tem simulação de tecido. O movimento é uma caminhada original, sem corrida ou transporte de caixa. Íris e Nico só existem como propostas visuais.
