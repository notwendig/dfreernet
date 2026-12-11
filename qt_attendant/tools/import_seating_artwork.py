#!/usr/bin/env python3
"""Import the user's verified guide into a local build; no CAN operations."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

SOURCE_SHA256 = "623f2576276bc50efe93ac883c716f9ab64f3c38bc051889ae93e6beff08dc5b"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pdf", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        from vectorize_seating_artwork import vectorize
    except ImportError as error:
        parser.error(f"Vector import needs Pillow, NumPy, SciPy and fontTools: {error}")
    digest = hashlib.sha256(args.pdf.read_bytes()).hexdigest()
    if digest != SOURCE_SHA256:
        parser.error("This PDF is not the verified Assignable buttons Quick start reference.")
    tool = shutil.which("pdfimages")
    if not tool:
        parser.error("Install Poppler's pdfimages to import the seating reference.")
    tracer = shutil.which("potrace")
    if not tracer:
        parser.error("Install potrace to vectorize the seating reference.")
    names = {1: "lift.png", 2: "recline.png", 3: "tilt.png", 4: "legs.png"}
    with tempfile.TemporaryDirectory(prefix="rnet-seating-") as folder:
        prefix = Path(folder) / "page2"
        subprocess.run([tool, "-f", "2", "-l", "2", "-png", str(args.pdf), str(prefix)], check=True)
        images = {}
        for index, name in names.items():
            data = Path(f"{prefix}-{index:03d}.png").read_bytes()
            if data[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", data[16:24]) != (159, 213):
                parser.error(f"Unexpected reference image: {name}")
            images[name] = data
    args.output.mkdir(parents=True, exist_ok=True)
    for name, data in images.items():
        (args.output / name).write_bytes(data)
    layers = vectorize(images, args.output, tracer)
    manifest = {
        "source": "Permobil Assignable buttons Quick start.pdf, page 2, Chart A",
        "source_sha256": digest,
        "images": {name: hashlib.sha256(data).hexdigest() for name, data in images.items()},
        "provenance": "User-supplied third-party reference artwork; outside the original-code GPL grant.",
        "vector_layers": layers,
        "vector_scene_sha256": hashlib.sha256((args.output / "seating-vectors.json").read_bytes()).hexdigest(),
    }
    (args.output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Imported and vectorized four page-2 reference images into {args.output}")


if __name__ == "__main__":
    main()
