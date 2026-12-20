# Prompt · Refazer a animação do medkit

Cola numa sessão nova, na raiz do Shadyport, tudo o que está abaixo da linha.

---

Refaz de raiz a animação de usar o medkit (`Posto`, "Medkit" no jogo), em terceira pessoa. A atual está má e não serve de base. Quero ver uma pessoa a tratar-se à pressa no meio de uma fuga, sem parar de se mexer. Quem olha de fora tem de perceber em menos de um segundo que aquele jogador se está a curar.

O trabalho é só a animação. Não mexas no som, no ícone, no inventário, no HUD, nos valores de cura nem na câmara. Segue o `AGENTS.md`, sobretudo a anatomia e a validação de animações.

## O que existe hoje

Confirma no código antes de mexer:

- `EGesture::Kit`, em `Source/Shadyport/Visuals/Characters/ShadyportConsume.cpp`, é uma fórmula: leva cada mão entre dois pontos e soma oscilações. Não há poses autoradas, dedos a agarrar nem princípio e fim reconhecíveis.
- `Dress()`, no mesmo ficheiro, mostra o medkit como um cubo vermelho preso à mão direita. Nunca abre e nada sai de lá.
- `BodySupply` é um único adereço. O gesto novo precisa do kit na mão esquerda e do artigo de tratamento na direita.

Para o gesto ter onde agarrar, faz no Blender um kit simples, com tampa que abre, e uma compressa. Parte de `Assets/Equipamento/Revisao-03/modelos/socorro.glb`, que tem cerca de 22 × 19 × 11 cm. É um adereço de apoio à animação: não uses o Tripo nem gastes créditos.

## Regras do jogo que ficam iguais

- O jogador cura-se em movimento: pode andar, correr, fazer sprint e saltar. Nunca ajoelha nem pousa o kit.
- A cura dura 5 s, ou 5,5 s com a mochila Mareta muito carregada. A vida só sobe no fim e o servidor manda.
- Levar dano interrompe e conserva o medkit.
- Disparar devolve as mãos à arma por instantes, sem parar o tempo. O gesto retoma na fase certa.
- A arma fica guardada durante o uso e volta a ser sacada no fim.

## Usa o GASPALS

O [GASPALS](https://github.com/PolygonHive/GASPALS) é a referência técnica obrigatória para pôr o gesto por cima da locomoção. Estuda como separa e mistura as camadas do corpo e adapta o princípio ao sistema de animação do Shadyport, em UE 5.9. Não importes o projeto inteiro nem substituas a locomoção atual.

Já há dois precedentes no projeto. Lê-os primeiro:

- a reparação por camadas, aprovada, em `Assets/Equipamento/Estiva/ReparacaoGASP.md`;
- o porte A/B, ainda em avaliação, em `Docs/Identidade/Gesto11.md` e `ShadyportCarryLayers.h`.

No medkit, as camadas funcionam assim:

- **Pernas, bacia e raiz:** são sempre da locomoção GASP. O gesto não altera a passada nem o apoio dos pés.
- **Coluna:** o gesto soma-se ao balanço da corrida, sem o apagar. Em sprint, o tronco continua a ser o de alguém em sprint.
- **Cabeça e olhar:** têm uma curva própria. Descem para o kit ao abrir e voltam à frente durante o tratamento.
- **Braço esquerdo:** segura o kit contra a barriga e acompanha o tronco.
- **Braço direito, mãos e dedos:** seguem o gesto autorado, com pesos independentes do lado esquerdo.
- **Contactos:** resolvem-se na pose final, depois de todas as misturas, para as mãos não escorregarem com a passada.

O GASPALS resolve a mistura, mas não traz o gesto de cura. Procura primeiro mocap utilizável. Se não houver, autora a parte de cima no Clay Graph a partir de poses-chave. Para gravar e ler o clipe, aproveita o caminho da cocaína: `BakeCheirar.cjs` → `Cheirar.bin` → `ShadyportSnortClip`.

## O gesto

Os tempos são um ponto de partida. Ajusta-os se o movimento pedir:

| Tempo | Momento | O que se vê |
| --- | --- | --- |
| 0,0–0,6 s | Sacar | A esquerda traz o kit de trás da anca e encosta-o à barriga. |
| 0,6–1,2 s | Abrir | A direita solta o fecho e a tampa abre. Os olhos descem. |
| 1,2–1,9 s | Escolher | A direita entra no kit e sai com a compressa. |
| 1,9–4,0 s | Tratar | Rasga o pacote com os dentes, aperta a compressa contra as costelas e alisa-a. O corpo reage. |
| 4,0–4,6 s | Fechar | A direita fecha a tampa. O alívio nota-se nos ombros e na cabeça. |
| 4,6–5,0 s | Guardar | O kit vai para trás do corpo e as mãos seguem para a arma. |

O que o separa do atual:

- **Peso e intenção:** cada ação tem antecipação, contacto e recuperação, com ritmo variado. Nada de oscilações em ciclo a fingir trabalho.
- **Contactos reais:** os dedos fecham sobre a pega, o fecho e a compressa. O kit não flutua nem atravessa a barriga.
- **Leitura de costas:** a câmara está atrás do ombro. Os cotovelos, o tronco e o kit têm de contar a história a partir daí.
- **Identidade própria:** distingue-se da placa e da seringa até em silhueta.

## Como avançar

1. **Primeira passagem.** Mostra-me no Chrome cinco interpretações do tratamento, numa preview com ações na base do Estaleiro 07. A da tabela é a primeira e as outras quatro são tuas. Mostra cada uma parada, a correr e em sprint, com a animação atual à parte. Diz qual escolherias e **pára aqui** até eu decidir.
2. **Jogo.** Integra a escolhida como alternativa à atual, com um script de troca A/B ao estilo de `Tools/Atelier/Reparar.ps1`. Só passa a predefinição depois de eu a aprovar no jogo.

## Testes no Pátio da Foz

- Parado, a andar, a correr, em sprint, a saltar, agachado e a deslizar, com transições entre eles a meio da cura.
- Ombro direito e esquerdo, e troca de ombro a meio.
- Dano em cada uma das seis fases, sem adereços presos à mão.
- Disparo a meio e regresso ao gesto, nas durações de 5,0 e 5,5 s.
- Corpos masculino e feminino, Lean e Slim, com e sem mochila e colete.
- Dois clientes: o observador vê o mesmo gesto, os mesmos adereços e a mesma fase.

## Está pronto quando

- As pernas, a bacia e os pés coincidem com a mesma corrida sem medkit. Mede-o como `Tests/repair_layers.py` faz na reparação.
- `Tests/amplitudes.py` e `Tests/pele.py` passam em todos os fotogramas. Se faltar um ensaio do medkit, cria-o à imagem de `-PoseRepair`.
- As mãos mantêm o contacto com o kit, o fecho, a compressa e o corpo nas fases previstas, também em sprint.
- Viste cada fase no Unreal, pela câmara de jogo. Números certos não salvam um movimento feio.
- Abriste o Pátio em Development para eu comparar A e B.

No fim, diz-me o que mudou, como alterno as versões, o que testaste, o que ficou por testar e em que momentos o som atual deixou de coincidir com o gesto. Não faças commit sem eu pedir.
