# Foley local do Shadyport

O gerador produz fontes curtas de foley para montagem com as gravações e os tempos das animações do jogo. O código do Stable Audio 3 fica em `.runtime/audio/stable-audio-3`, separado dos assets Unreal. Os pesos e o ambiente Python também ficam em `.runtime/audio/`.

## Instalar no Windows

Na raiz do Shadyport, em PowerShell 7, com `git`, `uv` e uma NVIDIA com driver CUDA disponível, corre `./Tools/Audio/Install-StableAudio.ps1`. O instalador fixa a revisão do código e dos pesos e verifica o acesso à GPU.

## Gerar fontes de foley

Prepara um objeto JSON com um identificador por tomada e a sua descrição em inglês. Cada entrada produz um WAV e o ficheiro `generation.json` regista o modelo, a GPU, a seed e as descrições.

```powershell
.\.runtime\audio\.venv\Scripts\python.exe -B .\Tools\Audio\generate_foley.py .\output\foley\prompts.json --out .\output\foley\takes --seconds 3 --steps 32
```

Os WAV saem em PCM de 24 bits, em mono por defeito. O script carrega os pesos locais e exige CUDA durante a geração. A duração, os pontos de contacto com a animação e o nível final são tratados na montagem.

O código do gerador usa a licença MIT. Os pesos Small-SFX Base seguem a licença Stability AI Community e incluem componentes Gemma. As condições para uso comercial estão no repositório dos pesos e na página de licenciamento do fornecedor. [Código](https://github.com/Stability-AI/stable-audio-3) · [Pesos e licença](https://huggingface.co/stabilityai/stable-audio-3-small-sfx-base) · [Licenciamento Stability AI](https://stability.ai/license)
