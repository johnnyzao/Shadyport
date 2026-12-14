# Conceito de personagem · FLUX.1-schnell (14 de dezembro de 2026)

`ladrao_frente.png`: ladrão original de corpo inteiro, em 768 × 1024 (proporção adulta, silhueta forte, blocos de cor e saco às costas).

## Onde

- **Modelo:** FLUX.1-schnell, da Black Forest Labs. Licença Apache 2.0, que permite uso comercial.
- **Space grátis no Hugging Face:** https://huggingface.co/spaces/black-forest-labs/FLUX.1-schnell
- **Custo:** zero. Usa a quota diária de GPU do Hugging Face, que é maior com conta.
- Foi chamado por API com o `gradio_client` em Python (`api_name="/infer"`). Também se pode usar diretamente na página do Space.

## Parâmetros

- Largura 768, altura 1024, 4 passos.
- Semente 7, sem aleatoriedade (`randomize_seed=False`), para repetir a mesma imagem.

## Prompt

```
Full-body character concept for a stylised 3D heist game, single adult male thief standing in a relaxed A-pose, front view, centred, plain light grey background, whole figure visible head to shoes. Realistic adult proportions about 7.5 heads tall. Shaved sides with a tall swept quiff of dyed copper hair, small round glasses pushed up, a teal bandana tied over the lower face with the knot behind the neck. Oversized mustard-yellow utility bomber jacket with a cobalt blue stripe across the chest and sleeves, white piping, rolled sleeves showing forearm tattoos, dark navy cargo trousers with double-stitched pockets, chunky white sneakers. A dark rounded duffel bag strapped diagonally across the back. Clean stylised game-art surfaces, soft studio lighting, high quality 3D render, no text, no logo.
```

## Seguinte

O [prompt para o Astra 6.3](PROMPT-ASTRA.md) completa as vistas no FLUX e leva a personagem para 3D no FUGA.

## Notas dos testes 3D (já apagados)

- **Hunyuan3D-2:** deu a forma mais fiel, mas a licença exclui a União Europeia.
- **TRELLIS (MIT):** livre de usar, mas mais fraco. Com o conceito projetado na frente aproxima-se do original, mas precisa de alinhamento.
- **Vista de costas:** ajuda qualquer gerador 3D a não inventar as costas.
