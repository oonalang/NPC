#!/usr/bin/env python3
"""Prepare the local manga eye strip and its native PNG byte include."""
from io import BytesIO
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parents[1]
assets = root / 'src/main/jni/Assets/sakuga-comic'
source = assets / 'manga-eye.png'
target = BytesIO()
image = Image.open(source).convert('RGB')
image = image.resize((640, 213), Image.Resampling.LANCZOS)
image = image.quantize(colors=64, method=Image.Quantize.MEDIANCUT)
image.save(target, format="PNG", optimize=True)
data = target.getvalue()
lines = [','.join(f'0x{byte:02x}' for byte in data[index:index + 20]) + ','
         for index in range(0, len(data), 20)]
(root / 'src/main/jni/Lite/ComicEyeData.inc').write_text('\n'.join(lines) + '\n')
print(f'ComicEyeData.inc: {len(data)} bytes, 640 x 213, 64 colors')
