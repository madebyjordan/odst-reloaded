#!/usr/bin/env python3
"""Bake the approved SVG keycaps into native font-cache records for the PC port."""
import argparse
import hashlib
import itertools
import string
import struct
import subprocess
import tempfile
from pathlib import Path
from xml.etree import ElementTree as ET

from PIL import Image
from generate_keycap import HEIGHT, keycap

# Compact labels from keyboard_mouse.c, plus the unbound-to-a-button mouse-look prompt.
LABELS = (*string.ascii_uppercase, *string.digits, *(f'F{i}' for i in range(1, 13)),
          *'Esc Tab Space Enter Bksp Up Down Left Right Shift RShift Ctrl RCtrl Alt RAlt'.split(),
          *'Caps Home End Ins Del PgUp PgDn LMB RMB MMB M4 M5 WheelUp WheelDn Wheel Mouse'.split(),
          *"`-=[]\\;',./")
HEIGHTS = (14, 18, 21, 24, 30, 42)


def packed_pixels(image):
    """Retail literal ARGB4444 followed by transparent or opaque repeat runs."""
    data = bytearray()
    for pixel, group in itertools.groupby(image.getdata(), lambda p:
            ((p[3] >> 4) << 12 | (p[0] >> 4) << 8 | (p[1] >> 4) << 4 | p[2] >> 4) if p[3] >= 16 else 0):
        count = sum(1 for _ in group)
        if pixel >> 12 in (0, 15):
            if pixel:
                data.extend(struct.pack('>BH', 0, pixel))
                count -= 1
            while count:
                n = min(count, 63)
                data.append(n | (64 if pixel else 0))
                count -= n
        else:
            data.extend(struct.pack('>BH', 0, pixel) * count)
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output_dir', type=Path)
    output = parser.parse_args().output_dir
    assets = {label: keycap(label) for label in LABELS}
    labels = sorted(assets)
    assert len(labels) <= 128
    # Render every key at 3x once, then downsample each strike with premultiplied alpha. Every action shares one
    # style, so e_port_keycap_color no longer selects a record.
    row = []
    for i, label in enumerate(labels):
        row.append(f'<g transform="translate(0 {HEIGHT*i})">{assets[label]}</g>')
    width, height = max(int(ET.fromstring(svg).get('width')) for svg in assets.values()), HEIGHT*len(labels)
    sheet = f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">' + ''.join(row) + '</svg>'
    with tempfile.TemporaryDirectory() as tmp:
        src, png = Path(tmp)/'sheet.svg', Path(tmp)/'sheet.png'
        src.write_text(sheet)
        subprocess.run(['rsvg-convert', '-w', str(width * 3), '-o', str(png), str(src)], check=True)
        master = Image.open(png).convert('RGBA')
    header = struct.pack('<HH', len(labels), len(HEIGHTS)) + bytes(HEIGHTS)
    header += b''.join(struct.pack('12s', label.encode('ascii')) for label in labels)
    header += bytes(-len(header) % 4)
    records = bytearray()
    offsets = []
    start = len(header) + 4*len(HEIGHTS)*len(labels)
    for h, (i, label) in itertools.product(HEIGHTS, enumerate(labels)):
        w = int(ET.fromstring(assets[label]).get('width'))
        y = 3*HEIGHT*i
        glyph = master.crop((0,y,3*w,y+3*HEIGHT)).resize((round(w*h/HEIGHT),h), getattr(Image, 'Resampling', Image).LANCZOS)
        pixels = packed_pixels(glyph)
        offsets.append(start + len(records))
        records.extend(struct.pack('<hH4h', glyph.width+1, len(pixels), glyph.width, h, 0, round(h*.81)))
        records.extend(pixels)
        records.extend(bytes(-len(records)%2))
    pack = header + struct.pack(f'<{len(offsets)}I', *offsets) + records
    output.mkdir(parents=True, exist_ok=True)
    (output/'keycaps.bin').write_bytes(pack)
    # Compiler caches also see the digest when their dependency scanner omits #embed.
    digest = hashlib.sha256(pack).hexdigest()
    (output/'keycaps.inc').write_text(f'/* {digest} */\n#embed "keycaps.bin"\n')


if __name__ == '__main__':
    main()
