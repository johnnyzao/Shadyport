# Character concept · FLUX.1-schnell (14 December 2026)

`thief_front.png`: original full-body thief, at 768 × 1024, in an urban heist style (adult proportions, strong silhouette, blocks of colour and a bag on the back). It does not copy any existing character.

## Where

- **Model:** FLUX.1-schnell, by Black Forest Labs. Apache 2.0 licence, which allows commercial use.
- **Free Space on Hugging Face:** https://huggingface.co/spaces/black-forest-labs/FLUX.1-schnell
- **Cost:** zero. It uses the daily Hugging Face GPU quota, which is larger with an account.
- It was called through the API with `gradio_client` in Python (`api_name="/infer"`). It can also be used directly on the Space page.

## Parameters

- Width 768, height 1024, 4 steps.
- Seed 7, without randomisation (`randomize_seed=False`), to repeat the same image.

## Prompt

```
Full-body character concept for a stylised 3D heist game, single adult male thief standing in a relaxed A-pose, front view, centred, plain light grey background, whole figure visible head to shoes. Realistic adult proportions about 7.5 heads tall. Shaved sides with a tall swept quiff of dyed copper hair, small round glasses pushed up, a teal bandana tied over the lower face with the knot behind the neck. Oversized mustard-yellow utility bomber jacket with a cobalt blue stripe across the chest and sleeves, white piping, rolled sleeves showing forearm tattoos, dark navy cargo trousers with double-stitched pockets, chunky white sneakers. A dark rounded duffel bag strapped diagonally across the back. Clean stylised game-art surfaces, soft studio lighting, high quality 3D render, no text, no logo.
```

## Next

The [prompt for Astra 6.3](PROMPT-ASTRA.md) completes the views in FLUX and takes the character to 3D in FUGA.

## Notes from the 3D tests (already deleted)

- **Hunyuan3D-2:** gave the most faithful shape, but the licence excludes the European Union.
- **TRELLIS (MIT):** free to use, but weaker. With the concept projected on the front it comes close to the original, but it needs alignment.
- **Back view:** helps any 3D generator not to invent the back.
