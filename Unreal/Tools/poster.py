"""Optional fal.ai film-poster concept. Default operation is offline and free."""

from pathlib import Path
import argparse, os, json, urllib.request, urllib.parse, io

ENDPOINT = "https://fal.run/fal-ai/flux/schnell"
PROMPT = (
    "Portrait movie poster artwork, night in Euljiro Seoul after rain, "
    "an old cinema seen through a rain streaked bus window, one bright "
    "tangerine umbrella, elegant 35mm film grain, dark indigo, no text, no logos."
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generate-paid", action="store_true", help="Submit one paid image request")
    parser.add_argument("--apply", type=Path, help="Use an approved local image as the billboard")
    args = parser.parse_args()
    if args.generate_paid and args.apply:
        parser.error("Review a generated image before applying it.")
    if not (args.generate_paid or args.apply):
        print("Preview only. No API calls.\n" + ENDPOINT + "\n" + PROMPT)
        return
    from PIL import Image, ImageOps

    base = Path(__file__).resolve().parent
    if args.apply:
        output = base.parent / "Art/Film.png"
        source = args.apply
    else:
        key = os.environ.get("FAL_KEY")
        if not key:
            parser.error("Set FAL_KEY in the environment. Do not store credentials in this project.")
        output = base / "_work" / "poster-candidate.png"
        output.parent.mkdir(exist_ok=True)
        if output.exists():
            parser.error("There is an existing candidate. Move it before another paid generation.")
        payload = {
            "prompt": PROMPT,
            "image_size": {"width": 768, "height": 1152},
            "num_images": 1,
            "num_inference_steps": 4,
        }
        req = urllib.request.Request(
            ENDPOINT,
            json.dumps(payload).encode(),
            headers={"Content-Type": "application/json", "Authorization": "Key " + key},
        )
        with urllib.request.urlopen(req, timeout=150) as stream:
            url = json.load(stream)["images"][0]["url"]
        if urllib.parse.urlparse(url).scheme != "https":
            raise ValueError("Unexpected image URL")
        with urllib.request.urlopen(url, timeout=45) as stream:
            source = io.BytesIO(stream.read(16 * 1024 * 1024))
    with Image.open(source) as img:
        ImageOps.fit(img.convert("RGB"), (1024, 1536)).save(output)
    print("Wrote", output.name)


if __name__ == "__main__":
    main()
