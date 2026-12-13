# FUGA · Lambda

## Impactos 02 · Rutura

[Gilo · tarefa no roadmap](../../../../../ROADMAP.md#gilo--escolher-os-sons-de-cabeça-e-corpo) · [Galeria HTML](../../../../../Docs/Identidade/Impactos02/index.html#vaga) · [Créditos](../../../../../Docs/Identidade/Impactos02/creditos.txt)

Abre o ficheiro HTML no Chrome a partir do repositório. **Ouvir 25 s** apresenta cabeça e corpo isolados, repete os dois com a Vaga e termina com corpo seguido de cabeça na segunda tomada. Em **Ouvir par**, os seletores permitem cruzar propostas com qualquer arma. **Comparar 5** percorre a mesma zona nas cinco versões. **Anterior** conserva o par Seco apenas para comparação. As versões anteriores estão fora da escolha.

| Início | Par | Cabeça | Corpo |
| --- | --- | --- | --- |
| 0 s | Rutura | Estalo e projeção curta | Compressão e tecido |
| 5 s | Pressão | Rebentamento grave mais longo | Pancada funda |
| 10 s | Rasgo | Quebra rápida com fibras | Tecido a rasgar |
| 15 s | Polpa | Salpicos e gotas mais longas | Impacto húmido e abafado |
| 20 s | Bruto | Dois estalos próximos | Pancada pesada com rasgo |

## Integração e fontes

O jogo usa o Estalo nos disparos das sete armas e nos quatro materiais. A Polpa foi aprovada para cabeça e corpo. Os nove sons de recarga combinam gravações mecânicas e a textura da Polpa. A recarga mantém a velocidade original do WAV e ajusta o início à duração da animação. O estúdio combina [polpa](Polpa/README.md), [tecido](Tecido/README.md), [foley](Foley/README.md), [amostras](Samples/README.md) e [gravações de referência](Impactos/README.md).

Para voltar a gerar o banco da partida, corre `polpa_reload.py --out` com uma pasta de trabalho em `output/`. Define `FUGA_POLPA_WAV` com o caminho dessa pasta e executa `import_polpa.py` com o commandlet `pythonscript` do Unreal. O importador lê os quatro WAV de impacto do banco aprovado em `Docs/Identidade/Impactos02/banco.js`.

O banco de treino e o banco da galeria têm formatos diferentes. O treino importa 200 recursos através de `Assets/Armas/Estaleiro/Audio/Lambda/import_ue.py` a partir do banco criado por `Assets/Armas/Estaleiro/Audio/Lambda/studio.py`. A galeria partilha as faixas do Estalo entre as cinco propostas e muda apenas as duas tomadas de cada zona. Os ficheiros em `Assets/Armas/Estaleiro/Audio/Lambda/Galeria/` são moldes de produção.

## Verificação

A partir da raiz do FUGA, usa Python 3.11 ou superior com NumPy e SciPy. O teste do navegador requer Playwright e Google Chrome.

```powershell
python -B Tests/test_lambda_audio.py
python -B Tests/test_impactos.py
node Tests/ecos_preview.cjs Docs/Identidade/Impactos02
```

As [instruções de reprodução](../../../../../Docs/Identidade/Impactos02/reproduzir.txt) explicam como repetir a captura da Doca 07 e gerar o áudio numa pasta de trabalho. As 56 sequências do Unreal ficam em `seq/` e o índice em `frames.js`.
