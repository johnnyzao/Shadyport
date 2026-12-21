# FLUX local · Série B com cabelo A

A instalação em C:\Users\guiga\FLUX-local usa [stable-diffusion.cpp](https://github.com/leejet/stable-diffusion.cpp/releases/tag/master-1243-999f489) com CUDA 12, [FLUX.1-schnell](https://huggingface.co/black-forest-labs/FLUX.1-schnell) (Apache 2.0) em [GGUF Q3_K_S](https://huggingface.co/city96/FLUX.1-schnell-gguf), [T5 XXL Q4_K_S](https://huggingface.co/city96/t5-v1_1-xxl-encoder-gguf), [CLIP-L](https://huggingface.co/comfyanonymous/flux_text_encoders) e o autoencoder ae.safetensors. O instalador verificou os SHA-256, incluindo o do autoencoder obtido por espelho contra o original Schnell (afc8e28272cd15db3919bacdb6918ce9c1ed22e96cb12c4d5ed0fba823529e38).

Na pasta vistas, correr com Python 3.13 em PowerShell. A execução é local, sem token nem servidor. O modelo de difusão usa a RTX 3060 Ti e os codificadores de texto usam CPU. Fechar aplicações pesadas se faltar memória de vídeo.

```powershell
python local.py model-23 heist-23 double-23 trio-41
```

[local.py](local.py) contém as dimensões, prompts e parâmetros e lê as descrições de [direction-ba.py](direction-ba.py) sem executar o cliente remoto. Cada nome termina na semente. Ficheiros existentes são preservados. Para repetir, usar uma cópia da pasta sem os PNG de saída. Euler, CFG 1, quatro passos. Para assalto, seis passos, força 0,88 e [máscara](area-scarf.png) aplicada à frente modelo-23. Os restantes renders usam descrição textual das referências.

## Avaliação

- [Frente 23](local-model-23.png) mantém a paleta, a alça e as cargo. O rosto ficou mais severo, a faixa mais larga e faltam as mãos fora dos bolsos. Remover símbolos dos ténis em produção.
- [Dupla 23](local-double-23.png) é útil para a forma da cara e as mechas. O lenço ainda deixa a boca à vista. Na dupla 7 os óculos desaparecem.
- [Trio 41](local-trio-41.png) aproxima o corte e a faixa. O saco muda e falta a alça de costas. Não há perfil estrito.
- Frente 7 perde a faixa. Modelo 58 corta o pé. Rosto 7 e detalhe 41 variam o lenço e a cor do cabelo. Folha 7 troca as calças e seis 58 repete a frente e omite o lenço em várias figuras.
- A folha seis 23 altera a escala e o comprimento do casaco. Rosto 23 tem duas nucas e perde o lenço à frente.
- [Assalto 23](local-heist-23.png) mantém o padrão mais discreto. [Assalto 41](local-heist-41.png) sobe mais, mas exagera o padrão.
- Para os retratos com o lenço levantado, executar `python local.py double-23 pair-23 pair-41`. Usam a mesma força e passos de assalto, com [máscara de retrato](area-portrait.png). A ordem importa para criar primeiro a imagem de base.
