"""Render a catalogue of short stereo/mono foley source clips with local CUDA."""

import argparse
import json
import os
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / ".runtime/audio"
MODEL_DIR = RUNTIME / "stable-audio-3-small-sfx-base"
MODEL_REVISION = "b332479a012f83c24c4381f331ce594284ec8a81"
MODEL_ID = "stabilityai/stable-audio-3-small-sfx-base"
SAMPLER = "dpmpp"
CFG_SCALE = 4.0


def load_model(torch):
    os.environ["HF_HUB_OFFLINE"] = "1"
    from stable_audio_3 import StableAudioModel
    from stable_audio_3.loading_utils import load_diffusion_cond

    config = json.loads((MODEL_DIR / "model_config.json").read_text(encoding="utf-8"))
    for component in config["model"]["conditioning"]["configs"]:
        if component["type"] == "t5gemma":
            settings = component["config"]
            encoder = MODEL_DIR / settings.pop("subfolder")
            settings["model_path"] = str(encoder.resolve(strict=True))

    # Keep the FP32 assembly on CPU so a transient full-precision copy never fills VRAM.
    checkpoint = str((MODEL_DIR / "model.safetensors").resolve(strict=True))
    model = load_diffusion_cond(config, checkpoint, device="cpu", model_half=True)
    model.pretransform.float()
    model.to(device="cuda")
    text_encoder = next(c for c in model.conditioner.conditioners.values() if hasattr(c, "tokenizer"))
    text_encoder.model.to(dtype=torch.float16)
    model.use_lora = False
    model.lora_names = []
    return StableAudioModel(model, config, "cuda", True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("catalogue", type=Path, help="JSON object mapping clip names to prompts")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--seconds", type=float, default=3.0)
    parser.add_argument("--steps", type=int, default=32)
    parser.add_argument("--seed", type=int, default=2713)
    parser.add_argument("--stereo", action="store_true", help="Keep the generated stereo channels")
    args = parser.parse_args()
    if not 1 <= args.seconds <= 15 or not 1 <= args.steps <= 100:
        parser.error("Use 1–15 seconds and 1–100 diffusion steps")
    clips = json.loads(args.catalogue.read_text(encoding="utf-8-sig"))
    if not isinstance(clips, dict) or not clips or not all(
        re.fullmatch(r"[a-z0-9][a-z0-9_-]*", key) and isinstance(prompt, str) and prompt.strip()
        for key, prompt in clips.items()
    ):
        parser.error("Expected a non-empty object with lowercase clip IDs and text prompts")

    import soundfile as sf
    import torch

    if not torch.cuda.is_available():
        raise SystemExit("CUDA is unavailable. Use the Shadyport Stable Audio environment on an NVIDIA GPU.")
    device = torch.cuda.get_device_name()
    print(f"Loading {MODEL_ID} on {device}", flush=True)
    model = load_model(torch)
    rate = model.model_config["sample_rate"]
    args.out.mkdir(parents=True, exist_ok=True)
    for index, (key, prompt) in enumerate(clips.items()):
        seed = args.seed + index
        waveform = model.generate(
            prompt=prompt,
            duration=args.seconds,
            steps=args.steps,
            cfg_scale=CFG_SCALE,
            sampler_type=SAMPLER,
            seed=seed,
            disable_tqdm=True,
        )[0].float().cpu()
        if not torch.isfinite(waveform).all() or waveform.abs().max().item() < 1e-4:
            raise RuntimeError(f"Invalid or silent output for {key}")
        if (waveform.abs() >= .999).float().mean().item() > .005:
            raise RuntimeError(f"Excessive clipping in {key}, try a different seed or prompt")
        if not args.stereo:
            waveform = waveform.mean(dim=0, keepdim=True)
        path = args.out / f"{key}.wav"
        sf.write(path, waveform.T.numpy(), rate, subtype="PCM_24")
        print(f"Rendered {path.name} at {rate} Hz on CUDA, seed {seed}", flush=True)

    metadata = {
        "model": MODEL_ID,
        "revision": MODEL_REVISION,
        "device": device,
        "seconds": args.seconds,
        "steps": args.steps,
        "cfg_scale": CFG_SCALE,
        "sampler": SAMPLER,
        "clips": [{"id": key, "seed": args.seed + i, "prompt": prompt} for i, (key, prompt) in enumerate(clips.items())],
    }
    (args.out / "generation.json").write_text(json.dumps(metadata, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Peak allocated VRAM: {torch.cuda.max_memory_allocated() / 1024**3:.2f} GiB", flush=True)


if __name__ == "__main__":
    main()
