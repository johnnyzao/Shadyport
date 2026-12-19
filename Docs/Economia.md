# Shadyport · Comércio na Baía

**Referência do projeto.** [Saque e venda](#saque-e-venda) · [Preços e capacidade](#catálogo) · [Arte e capturas](#arte-e-capturas) · [Persistência e ensaios](#persistência-e-ensaios)

## Regras aprovadas

O saque de um assalto só rende créditos quando o vendes. O equipamento compra-se na Casa da Maré e fica associado ao jogador, mesmo que morra. Só o saque pode passar de mão em mão. As mochilas aumentam a capacidade e não são opções de personalização. Não há equipamento espalhado pelo mapa.

A visita começa com o equipamento do teu cofre. Um jogador novo tem dois bolsos e zero créditos. As três profissões partilham as compras do perfil local. Abre o mapa com **M** para ver os quatro pontos de comércio. O verde indica a loja, o coral assinala os dois assaltos e o dourado assinala a venda.

## A primeira mochila

1. Entra na Bahia como ladrão. A seda e o relógio rendem 1 400 créditos em duas visitas. Também podes juntar saldo com detenções ou entregas.
2. Permanece a pé durante dois segundos na faixa marcada do cais de carga ou junto ao balcão lateral. O anfitrião fica na cidade e o cliente regressa à base.
3. Na próxima visita encontra a **Casa da Maré** em frente à garagem de Poente. Aproxima-te do balcão verde e usa **E**. Escolhe a Bica e confirma a compra. O saldo desce 1 200 créditos e os dois espaços passam a quatro. A mochila acompanha a personagem.
4. Consulta a carga com **B**. Podes usar artigos de consumo. Na loja, as **setas** e a roda do rato percorrem as peças, **Tab** e **Shift+Tab** mudam de categoria e **Enter** confirma. **Backspace** guarda um artigo na reserva ou desequipa a peça. **Esc** fecha. Podes também clicar no artigo e na ação.

## Saque e venda

| Origem | Carga | Espaços | Venda no cais |
| --- | --- | ---: | ---: |
| Retrosaria | Seda | 1 | 450 cr |
| Ourivesaria | Relógio | 2 | 950 cr |

Usa **E** ao balcão de uma loja assaltável com o perfil de ladrão. O servidor só atribui a mercadoria se couber. O assalto marca o jogador como procurado e esgota o balcão por 60 segundos para toda a cidade. Um relógio e seda juntos ocupam três espaços e valem 1 400 créditos. A Bica consegue transportar ambos e uma Dobra.

Sem mala na mão, **G** larga a mercadoria. Se o jogador cair a pé, a mercadoria pode ficar numa caixa por dois minutos. Outro ladrão pode usar **E** para recolher o que couber. A detenção apreende o saque. **Home** abandona a visita sem depósito. Nenhuma destas ações retira as compras. A mala amarela continua a usar as regras próprias do banco, incluindo a bagageira. Não há itens espalhados pelo mapa nem receitas de fabrico.

## Catálogo

| Mochila | Espaços totais | Compra |
| --- | ---: | ---: |
| Common (`Bica`) | 4 | 1 200 cr |
| Uncommon (`Vazante`) | 5 | 5 000 cr |
| Rare (`Giro`) | 6 | 9 000 cr |
| Epic (`Mareta`) | 8 | 15 000 cr |
| Legendary (`Calafate`) | 5 | 40 000 cr |

Os consumíveis iguais empilham e cada pilha ocupa o espaço de uma unidade, tanto na grelha como na carga: 5 placas, 5 ligaduras (Dobra), 3 kits médicos (Posto), 3 kits de reparação (Estiva) e 10 doses de cocaína. A seringa e os restantes artigos não empilham. Podes levar até 10 unidades de cada consumível.

Desde 19 de dezembro de 2026, os cinco níveis são a mesma mala, a [Duffel bag](../Assets/Equipamento/Mochilas/Duffel/README.md), e distinguem-se pela cor da raridade. Os preços, os espaços e os identificadores são os de sempre. Os modelos antigos saíram do jogo.

A primeira pilha de Estivas ocupa só um espaço na Legendary. O Lota acrescenta um à capacidade de qualquer conjunto. Se a carga exceder a capacidade da nova combinação, a troca fica bloqueada. Guarda artigos no balcão ou vende o saque. Uma peça comprada volta a ser equipada sem novo pagamento. Levantar uma unidade na reserva tem prioridade sobre adquirir outra.

Os valores de 5 000, 15 000 e 40 000, Bica, Giro, os assaltos a lojas e os restantes preços são valores iniciais para testar no Shadyport. A tabela usada pelo servidor está em [ShadyportTradeRules.h](../Source/Shadyport/Gameplay/ShadyportTradeRules.h).

| Categoria | Artigos e preços em créditos |
| --- | --- |
| Coletes | Lota 4 000 · Barra 7 500 · Turno 10 000 · Vigia 15 000 · Ribeira 40 000 |
| Utilitários | Escuta 2 700 · Norteiro 12 000 · Estiva 750 |
| Consumíveis | Fonte 50 · Dobra 75 · Conserva 125 · Posto 9 350 · Meia-noite 180 · Placa 180 |

### Proteção dos coletes

Todos os coletes dão até 100 pontos de proteção, separados da vida. A raridade determina quantas aplicações precisas de completar para encher um colete vazio. A mesma placa serve em todos os modelos e cada pilha de até cinco ocupa um espaço de carga.

| Raridade | Colete | Placas | Custo para encher |
| --- | --- | ---: | ---: |
| Comum | Lota e Barra | 4 | 720 |
| Raro | Turno | 3 | 540 |
| Épico | Vigia | 2 | 360 |
| Lendário | Ribeira | 1 | 180 |

Na Casa da Maré, equipa o colete e compra placas em **Consumíveis**. Abre o inventário com **B** e atribui uma placa à barra rápida. Um toque na tecla desse número começa logo a aplicação, sem clicar. O mesmo vale para os outros consumíveis. A seringa usa-se em knock, ao manter Interagir, mesmo que esteja só no inventário. A aplicação demora dois segundos, mesmo em movimento ou com a Mareta cheia. Se tiveres pouco espaço, podes comprar e aplicar uma de cada vez.

Cada aplicação completa o próximo segmento. O Turno passa por 33, 67 e 100 pontos. Se tiveres 60 pontos, a próxima placa leva-te aos 67. O dano consome primeiro a proteção e o excesso desconta na vida. Se a aplicação for interrompida ou o colete já estiver cheio, conservas a placa. Ao renascer ou trocar de colete, recomeças sem proteção.

O preço de 180 créditos é um valor inicial de teste. A [Carvão](../Assets/Equipamento/Carvao/SM_Carvao.fbx) é o único modelo aprovado para o artigo **Placa balística**. A inscrição Porto lê-se «NO PORTO / FAZEMOS DAS TRIPAS / CORAÇÃO». Todas as raridades usam o mesmo artigo, ícone e modelo.

O HUD Cápsula mostra a proteção acima da vida, com a mesma largura. Cada colete divide a barra no número de segmentos indicado na tabela. O preenchimento ciano avança durante dois segundos. A proteção só entra em vigor quando o servidor confirma a aplicação. O dano desconta de imediato e a zona perdida mostra uma fratura vermelha durante 0,6 segundos.

O equipamento fica associado ao jogador. Os artigos de uso único saem da carga quando o uso termina com sucesso. A Estiva exige que fiques parado e com os pés no chão. Atribui o kit ao slot 3 ou 4 da barra rápida, fecha o inventário e prime a tecla desse slot junto ao carro. Se começares a andar ou te afastares mais de 1,8 m da carroçaria, a reparação é interrompida e conservas o kit. O dano recebido interrompe a aplicação. Para vestir coletes abaixo de épico, fica parado. Ao vestir Vigia ou Ribeira podes andar junto ao balcão. As regras gerais de regeneração do jogo mantêm-se. O café dá mais 8% de velocidade a correr durante 15 segundos. O Norteiro indica o cais de carga e a Estiva repara um carro danificado e parado, antes do regresso à garagem.

**Limites desta fase.** As cinco mochilas usam as malhas aprovadas. A aquisição e a carga dos restantes artigos são funcionais. Ainda faltam a apresentação dos coletes no corpo, os grupos privados e a voz do Escuta, o sinal do Ribeira, a flutuação do Barra e a proteção rodoviária do Vigia. Estes efeitos aparecem identificados na loja. A regra antiga de uma Vazante a boiar como loot foi retirada. Facho e Volta permanecem fora da venda.

## Arte e capturas

As regras e os preços atuais estão nesta página. Os estudos guardam a evolução das ideias, incluindo hipóteses entretanto descartadas.

| Revisão | Decisão | Materiais |
| --- | --- | --- |
| [01 · Coleção](Identidade/Equipamento.md) | Identidade visual aprovada para as 20 peças. | [Vista de conjunto](../Assets/Equipamento/Colecao.png) |
| [02 · Utilização](Identidade/Equipamento-02.md) | Revisão dos efeitos e do acabamento da Dobra. | [Ver a ligadura](../Assets/Equipamento/Revisao-02/index.html#penso) |
| [03 · Mochilas](Identidade/Equipamento-03.md) | Cinco mochilas aprovadas. A loja tem 18 artigos. Facho e Volta ficam em reserva. | [Galeria](../Assets/Equipamento/Revisao-03/index.html#mareta) · [Inventário CSV](../Assets/Equipamento/Revisao-03/inventario.csv) · [Kit original](../Assets/Equipamento/Revisao-03/kit.zip) |

**No jogo** · [Mapa](Economia/Mapa.png) · [Fachada da Casa da Maré](Economia/Fachada.png) · [Loja](Economia/Loja.png) · [Carga](Economia/Carga.png) · [Recibo](Economia/Recibo.png)

**Mochilas antigas, retiradas a 19 de dezembro de 2026** · [Bica](Economia/Bica.png) · [Vazante](Economia/Vazante.png) · [Giro](Economia/Giro.png) · [Mareta](Economia/Mareta.png) · [Calafate](Economia/Calafate.png)

O [guia do jogador](Economia/Guia.md) e o [arquivo da entrega](Historico/FUGA-Economia-2026-12-12.zip) registam a versão de 12 de dezembro de 2026. O [importador do Unreal](../Tools/import_equipamento.py) lê o kit da revisão 03 guardado neste projeto.

## Questão em aberto

Quantas extrações bem-sucedidas deve exigir cada melhoria? A primeira Bica custa o equivalente a uma mala do banco. Para avaliar o salto até à Vazante, convém medir quantas visitas demora a juntar 5 000 créditos depois de pagar os consumíveis e contar também as visitas em que se perdeu o saque. Os preços atuais mantêm-se até revermos esses resultados.

## Persistência e ensaios

Cada visita lê uma vez o perfil do cofre local. O servidor valida o balcão, o perfil, os preços, a capacidade, a aplicação dos artigos e a permanência no cais. A base grava o extrato recebido pelo canal do dono e recusa substituir um ficheiro que mudou noutra janela. O formato aceita o cofre original com quatro campos. As compras acrescentam propriedade, mochila, colete, carga e reserva. A conta inicial depende do ficheiro local. Uma economia pública requer ainda autenticação e armazenamento fora do PC do jogador.

Em Unreal 5.9 DebugGame, executa estes testes em sequência. Usam perfis descartáveis, posicionamento controlado e comandos do jogo. A queda é induzida no servidor de teste.

```powershell
Tests/check.ps1
python -B Tests/economia_solo.py --capture output/economia/solo
python -B Tests/economia.py --port 18842 --capture output/economia/rede
python -B Tests/mochilas.py --port 18843 --capture output/economia/modelos
python -B Tests/baia_aberta.py --port 18844
python -B Tests/placas_rede.py --port 18845
```

O ensaio das placas usa três máquinas: servidor, ladrão e um segundo jogador que observa. Compra e aplica placas nos cinco coletes, troca de câmara com **Z** a meio de cada gesto e interrompe a aplicação com dano na vida, dano na proteção e eliminação. Confirma nos dois ecrãs a Carvão na mão, a entrada no colete, a barra Cápsula e a conservação da placa. Com `--capture output/<pasta>` guarda as duas vistas. `Tests/plate_interrupt.py --consumables` repete a interrupção a solo e `Tests/PlatePose.ps1` verifica as poses. A inscrição Porto fica virada para fora, por isso lê-se na vista dos outros jogadores. O dono vê o verso da placa.
