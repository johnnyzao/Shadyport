# Local FLUX · Series B with hair A

The installation in C:\Users\guiga\FLUX-local uses [stable-diffusion.cpp](https://github.com/leejet/stable-diffusion.cpp/releases/tag/master-1243-999f489) with CUDA 12, [FLUX.1-schnell](https://huggingface.co/black-forest-labs/FLUX.1-schnell) (Apache 2.0) in [GGUF Q3_K_S](https://huggingface.co/city96/FLUX.1-schnell-gguf), [T5 XXL Q4_K_S](https://huggingface.co/city96/t5-v1_1-xxl-encoder-gguf), [CLIP-L](https://huggingface.co/comfyanonymous/flux_text_encoders) and the autoencoder ae.safetensors. The installer checked the SHA-256 hashes, including that of the autoencoder obtained from a mirror against the original Schnell (afc8e28272cd15db3919bacdb6918ce9c1ed22e96cb12c4d5ed0fba823529e38).

In the vistas folder, run with Python 3.13 in PowerShell. Execution is local, without a token or a server. The diffusion model uses the RTX 3060 Ti and the text encoders use the CPU. Close heavy applications if video memory runs short.

```powershell
python local.py model-23 heist-23 double-23 trio-41
```

[local.py](local.py) contains the dimensions, prompts and parameters and reads the descriptions in [direction-ba.py](direction-ba.py) without running the remote client. Each name ends in the seed. Existing files are preserved. To repeat, use a copy of the folder without the output PNGs. Euler, CFG 1, four steps. For heist, six steps, strength 0.88 and [mask](area-scarf.png) applied to the front modelo-23. The remaining renders use a textual description of the references.

## Assessment

- [Front 23](local-model-23.png) keeps the palette, the strap and the cargo trousers. The face came out more severe, the stripe wider, and the hands out of the pockets are missing. Remove symbols from the sneakers in production.
- [Double 23](local-double-23.png) is useful for the shape of the face and the locks of hair. The scarf still leaves the mouth visible. In double 7 the glasses disappear.
- [Trio 41](local-trio-41.png) comes close on the haircut and the stripe. The bag changes and the back strap is missing. There is no strict profile.
- Front 7 loses the stripe. Model 58 cuts off the foot. Face 7 and detail 41 vary the scarf and the hair colour. Sheet 7 swaps the trousers, and six 58 repeats the front and omits the scarf on several figures.
- Sheet six 23 changes the scale and the length of the jacket. Face 23 has two napes and loses the scarf at the front.
- [Heist 23](local-heist-23.png) keeps the more discreet pattern. [Heist 41](local-heist-41.png) rises higher, but exaggerates the pattern.
- For the portraits with the scarf raised, run `python local.py double-23 pair-23 pair-41`. They use the same strength and steps as heist, with a [portrait mask](area-portrait.png). The order matters so that the base image is created first.
