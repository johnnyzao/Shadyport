# Fase 1 · Em produção · 14 de dezembro de 2026

[Original](../ladrao_frente.png) · [Folha rejeitada](rotacao-7.png) · [Prompts e reprodução](gerar.py)

FLUX.1-schnell, Apache 2.0, Space black-forest-labs/FLUX.1-schnell via gradio_client 2.7.2, /infer, 4 passos, randomize_seed=False. Executar python gerar.py nesta pasta. O script lê o prompt base do registo original e salta os PNG existentes.

Folha 2048 × 832, semente 7. Rejeições da esquerda para a direita.

1. Frente com máscara separada do lenço, casaco longo e sem alça.
2. Perfil com boca descoberta, mão no bolso e mangas compridas.
3. Falta a cabeça e o saco passou para a frente.
4. Frente repetida com a boca descoberta e sem alça.
5. Três quartos traseiro sem nó visível e sem o volume do saco.
6. Casaco aberto, faixa incompleta e lenço baixo.

Faltam o perfil oposto e as costas direitas. Nenhuma vista elegível para recorte ou 3D. Na próxima série reforçar o cós à cintura, a máscara contínua e a alça no ombro esquerdo.

A quota anónima ZeroGPU bloqueou a cabeça (1536 × 768, semente 7) e a folha 41. Ficam por gerar as cabeças 7, 41 e 113 e as folhas 41 e 113. Comparação e aprovação pendentes.

## Segunda série · Fase 1 em revisão parcial

O jogador escolheu o perfil e os três quartos traseiros da primeira folha (figuras 2 e 5) como referências visuais. Usar o topete alto com degradé escuro, o blusão curto, a faixa cobalto, o emblema triangular e a alça única. O lenço ao pescoço é uma hipótese de trabalho.

Com autenticação, o mesmo Space produziu cinco imagens antes de esgotar a quota ZeroGPU. Ver serie.py para os prompts exatos, 4 passos, randomize_seed=False. Retratos 1536 × 704 e corpos 2048 × 768. recortes.py extrai os PNG sem reamostragem.

- retrato-7 mostra o volume do topete e o padrão. Dois perfis, sem nuca.
- retrato-41 mostra o nó e a armação. A primeira vista é oblíqua e o lenço desaparece à frente e de lado.
- retrato-113 separa a máscara do nó e corta o cabelo. Rejeitado.
- estudo-7 transforma o blusão numa gabardina. Rejeitado.
- estudo-41 tem a melhor continuidade da silhueta nesta série. As sete vistas recortadas servem apenas para comparação. Todas perdem a faixa e alongam o casaco. As vistas 3 e 4 repetem o ângulo e a alça desaparece atrás.

O pedido estudo-113 ficou bloqueado. As sementes 82 e 309 não foram executadas. Próxima tentativa preparada em bomber.py (2048 × 832, 4 passos, sementes 7, 23 e 58), ainda sem render. Sem conjunto aprovado para 3D.
## Direção escolhida pelo jogador · Fase 1

Esta decisão prevalece sobre as hipóteses anteriores.

- Usar o [rosto B](retrato-41.png) para a forma da cara, maxilar, nariz e óculos. Substituir apenas o cabelo pelo [cabelo A](retrato-7.png), com topete acobreado alto, madeixas curvas separadas e laterais escuras em degradé.
- Manter a roupa do [perfil](rotacao-7-perfil-escolhido.png) e dos [três quartos traseiros](rotacao-7-costas-escolhidas.png). Blusão mostarda à cintura, mangas compridas, faixa cobalto, emblema triangular, costas lisas com alça preta diagonal sobre o ombro esquerdo, relógio preto, cargo azul-marinho até aos tornozelos e ténis brancos. Não adotar o casaco comprido do estudo 41.
- O mesmo lenço verde-azulado com padrão fica ao pescoço em repouso e sobe para cobrir a parte inferior do rosto durante o assalto. Preservar o nó na nuca e a posição dos óculos nos dois estados.

[Gerador da combinação](direcao-ba.py) com sementes 7, 23 e 58, 4 passos, sem aleatoriedade, 1536 × 704 e 2048 × 832. O Space recebe descrições textuais. Conferir cada resultado contra os quatro PNG. O primeiro pedido autenticado foi recusado por quota ZeroGPU esgotada. Faltam os renders combinados, a comparação das vistas e a aprovação do jogador antes do 3D.

## Geração local na RTX 3060 Ti

A [série local](LOCAL.md) continua o estudo sem depender da quota do Space. As referências escolhidas mantêm-se. A aprovação para 3D continua pendente.

## Seis vistas em revisão

[Rosto aprovado, faixa estreita e seis ângulos](seis-vistas/README.md). O jogador ainda não aprovou a passagem ao 3D.
