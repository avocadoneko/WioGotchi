"""Generate the small bitmap subset used by the firmware (requires Pillow).
Usage: python make_font.py /path/to/MPLUSRounded1c-Medium.ttf
The M PLUS Rounded 1c glyphs are distributed under FONT-LICENSE.txt (SIL OFL 1.1).
"""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
sources = list((root / 'Gopher').glob('*.h')) + list((root / 'Gopher').glob('*.ino'))
chars = set(chr(i) for i in range(32, 127))
for path in sources:
    if path.name != 'Font.h':
        chars.update(c for c in path.read_text() if ord(c) > 127)
font = ImageFont.truetype(sys.argv[1], 13)
lines = ['// Rounded bitmap subset derived from M PLUS Rounded 1c Medium.',
         '// Copyright 2016 The Rounded M+ Project Authors; see ../FONT-LICENSE.txt.', '#pragma once',
         '#include <stdint.h>', 'namespace gopher {',
         'struct Glyph { uint32_t code; uint16_t rows[16]; };', 'static const Glyph glyphs[] = {']
for char in sorted(chars):
    image = Image.new('L', (14, 16))
    ImageDraw.Draw(image).text((0, 13), char, font=font, fill=255, anchor='ls')
    rows = [sum((1 << (13-x)) for x in range(14) if image.getpixel((x,y)) > 90) for y in range(16)]
    lines.append('  {%d,{%s}},' % (ord(char), ','.join(hex(v) for v in rows)))
lines.extend(['};', 'static const unsigned glyphCount=sizeof(glyphs)/sizeof(glyphs[0]);', '}'])
(root / 'Gopher' / 'Font.h').write_text('\n'.join(lines)+'\n')
print(f'{len(chars)} glyphs generated')
