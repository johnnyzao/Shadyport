# Local Shadyport foley

The generator produces short foley sources to be assembled with the recordings and timings of the game's animations. The Stable Audio 3 code is in `.runtime/audio/stable-audio-3`, separate from the Unreal assets. The weights and the Python environment are also in `.runtime/audio/`.

## Install on Windows

In the Shadyport root, in PowerShell 7, with `git`, `uv` and an NVIDIA card with a CUDA driver available, run `./Tools/Audio/Install-StableAudio.ps1`. The installer pins the revision of the code and the weights and checks access to the GPU.

## Generate foley sources

Prepare a JSON object with one identifier per take and its description in English. Each entry produces one WAV, and the file `generation.json` records the model, the GPU, the seed and the descriptions.

```powershell
.\.runtime\audio\.venv\Scripts\python.exe -B .\Tools\Audio\generate_foley.py .\output\foley\prompts.json --out .\output\foley\takes --seconds 3 --steps 32
```

The WAV files come out in 24-bit PCM, mono by default. The script loads the local weights and requires CUDA during generation. The duration, the contact points with the animation and the final level are handled in the assembly.

The generator code uses the MIT licence. The Small-SFX Base weights follow the Stability AI Community licence and include Gemma components. The conditions for commercial use are in the weights repository and on the supplier's licensing page. [Code](https://github.com/Stability-AI/stable-audio-3) · [Weights and licence](https://huggingface.co/stabilityai/stable-audio-3-small-sfx-base) · [Stability AI licensing](https://stability.ai/license)
