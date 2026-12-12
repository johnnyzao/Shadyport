# FUGA · Som das Facetas 03

**Direto** é a mistura aprovada de Vórtice, Dueto e Vazante. Os 20 WAV em [Exports](Exports/) são os da [audição aprovada](../../../../Docs/Identidade/Facetas03/index.html#dueto), em PCM mono de 16 bits a 48 kHz. O [arquivo original](Direto/Facetas03.zip) preserva as amostras e os créditos. [Fontes.zip](Direto/Fontes.zip) inclui o gerador, as referências e os hashes das gravações.

## Volume no jogo

O [importador](../../../../Tools/import_facetas02.py) lê [mix.json](Direto/mix.json) e aplica **−4 dB** ao volume de cada SoundWave das Facetas, um multiplicador de 0,630957. O som local e o dos observadores partilham este ajuste. O volume geral, as armas do Estaleiro e a relação entre os gestos e os contactos mantêm os valores anteriores. Aplica o ajuste uma só vez na importação.

## Sons e sincronização

Cada modelo tem um som próprio para sacar e outro para inspecionar. Draw e Inspect começam com o gesto correspondente. A Vórtice destaca o giro e o toque do anel, a Dueto alterna os cliques de abertura e a Vazante combina tecido e metal.

SwingL e SwingR têm duas variantes cada. No ar ouve-se só o movimento. Um contacto acrescenta um impacto no instante de colisão. Cada superfície tem duas variantes partilhadas pelos três modelos. Body corresponde à personagem, Stone à parede, Metal à chapa, Wood à madeira e Glass ao vidro.

## Restauro e verificação

1. Na raiz do projeto, executa `python -B Tools/facetas_audio.py` para verificar o SHA-256 e repor os WAV e os [créditos](../../../../Content/Credits/Facetas/CREDITOS.txt). A distribuição inclui estes créditos e a ficha de fontes, com a atribuição de Super Foley Pack a dklon sob CC BY 3.0.
2. Para reimportar apenas o áudio, executa o comando Python do Unreal com `-run=pythonscript -script=<caminho absoluto de Tools/import_facetas02.py> -FacetasAudioOnly -NullRHI -NoSound`.
3. Executa `python -B Tests/test_facetas_sfx.py` para conferir as amostras e os picos dos contactos. Usa `Tests/Facetas.ps1 -DebugGame -WithAudio` para comparar a gravação do jogo com as fontes.

A opção `--audition <destino.wav>` do script de restauro permite ouvir as fontes ao nível original, antes da redução aplicada pelo Unreal.
