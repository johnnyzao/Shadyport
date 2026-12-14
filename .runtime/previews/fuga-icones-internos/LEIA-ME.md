# FUGA · Ícones da Baía · Sal & Cobalto

Revisão 02 para a interface do FUGA. Estudo vetorial em apreciação. A galeria não altera a versão do jogo. A vista Carta usa a textura original com posições ilustrativas para comparar a leitura dos ícones.

## Famílias

Cada pasta contém a mala, o Maré GT, o ferry, o farol e a bússola. Os desenhos usam um quadro de 96 unidades, equivalente a quatro unidades por píxel na grelha de 24 px.

- **Bruma** mantém o desenho linear. A luz passa a Branco Sal e os pormenores de orientação a Ciano Sinal.
- **Recorte 1** conserva a inclinação da primeira prova. Os vetores estão em `svg/recorte-1`.
- **Recorte 2** alinha os contornos à vertical e centra cada motivo no eixo x = 48. A pasta é `svg/recorte`. A ligação #recorte-2 também abre #recorte.
- **Barro** mantém o relevo em gradientes editáveis, com reflexos e sombras derivados da nova paleta.

São 20 desenhos e 15 variantes para fundo claro. As pastas com sufixo `-tinta` usam Cobalto Noite no traço ou na silhueta. Em Bruma sobre branco, o sinal é uma mistura de 57% de Ciano Sinal e 43% de Cobalto Noite (#2F8595). O Barro mantém os gradientes nos dois fundos.

## Cores

A referência é a paleta 04 do estudo de identidade Sal & Cobalto, também definida em `FugaBruma.h` e `FugaBrumaCanvas.h`. Branco Sal #FFFFFF, Cobalto Noite #0C1726, Ciano Sinal #4AD8E8 e Névoa #A8BDD0 estruturam a leitura. O Barro usa também Laranja Alerta #FF6B3D em pormenores pintados.

## Como comparar

Na Inspeção, seleciona um motivo para atualizar as miniaturas e as amostras de 16, 24 e 32 px. Carrega num tamanho para o aplicar à série e em Repor para voltar à ampliação. As setas esquerda e direita mudam de proposta. Com Shift, mudam de ícone. Esc sai da vista expandida ou da coleção.

## Origens e créditos

Os motivos vêm do atlas de interface do FUGA. A ordem segue `Source/Fuga/UI/FugaHUDClay.h` e `Tools/hud_barro.py`. A mala ocupa a célula 8, o Maré GT a 14, o ferry a 16, o farol a 9 e a bússola a 12, com contagem a partir de zero. A carta é `Assets/Interface/HUD/CartaBruma.png`.

Os vetores são desenhos próprios para o FUGA. A grelha e a prova de contraste tomaram por referência os [princípios de desenho de Lucide](https://lucide.dev/contribute/icons/design-principles) e as [orientações Xbox XAG 102](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/102). A prova no navegador não certifica o contraste em todas as cenas do jogo.

A galeria baseia-se no Estaleiro 07 e usa Archivo Black, Barlow e Bricolage Grotesque. As licenças estão na pasta fontes da galeria. Os desenhos em SVG não precisam de fontes.

