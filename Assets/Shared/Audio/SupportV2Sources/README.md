# FUGA · Fontes de Apoio V2

As treze tomadas mono PCM de 24 bits a 44,1 kHz desta pasta são as fontes de montagem. A saída para o jogo fica na pasta irmã `ApoioV2`, com 28 WAV mono PCM de 16 bits a 48 kHz. Só `EngineLoop`, `GT_Skid` e `SFX_Harbour` usam reprodução contínua.

## Voltar a montar

Na raiz do FUGA, executa `python -B Tools/Audio/render_support.py`. Para comparar com o banco publicado, acrescenta `--out output/apoio-verificacao` e compara os SHA-256 dos WAV com os da pasta `ApoioV2`. A montagem usa Python, NumPy e SciPy, o filtro de ponderação K de `Tools/Audio/master_loudness.py` e as [gravações CC0 de objetos e tecido](../../../Weapons/Shipyard/Audio/Lambda/Foley/README.md) de Brian MacIntosh e Iochi Glaucus. A geração de vento usa a semente fixa 987.

Cada efeito tem um alvo de volume momentâneo máximo numa janela de 400 ms. O gerador apresenta esse valor, o pico estimado por sobreamostragem a 4× e o início do SHA-256. Os efeitos curtos incluem silêncio de preenchimento na medição. O render não acrescenta esse silêncio ao WAV. A junção dos três ciclos faz-se com sobreposição em potência constante no interior do clip.

## Geração das tomadas

`foley.json` e `porto.json` guardam as descrições, sementes por tomada, revisão dos pesos, GPU e parâmetros de Stable Audio 3 Small-SFX Base. A primeira sessão gerou também uma buzina de automóvel, descartada porque o evento Horn assinala o ferry. O ficheiro usado é `ferry.wav` da segunda sessão. Para regenerar as sessões, segue a [instalação e as condições de licença](../../../../Tools/Audio/README.md) e executa na raiz do FUGA em PowerShell.

```powershell
.runtime/audio/.venv/Scripts/python.exe -B Tools/Audio/generate_foley.py Tools/Audio/support_prompts.json --out output/apoio-verificacao/foley --seconds 4 --steps 32 --seed 4180
.runtime/audio/.venv/Scripts/python.exe -B Tools/Audio/generate_foley.py Tools/Audio/support_porto.json --out output/apoio-verificacao/porto --seconds 4 --steps 32 --seed 4305
```

A inferência pode variar entre ambientes CUDA. Usa as tomadas arquivadas para reconstruir o banco original. O gerador mantém os sons de arma, recargas, eliminações e impactos balísticos. `Equip` e `Hurt` são independentes de `Latch`. Os contactos dos veículos usam `GT_Glass` e `GT_Metal`. A destruição usa `GT_Wreck` e a aterragem usa `GT_Landing`.
