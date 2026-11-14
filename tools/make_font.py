"""Generate the small bitmap subset used by the firmware (requires Pillow).
Usage: python make_font.py /path/to/NotoSansCJKjp-Regular.otf
The Noto glyphs are distributed under FONT-LICENSE.txt (SIL OFL 1.1).
"""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont

root = Path(__file__).resolve().parents[1]
sources = list((root / 'NekoPocket').glob('*.h')) + list((root / 'NekoPocket').glob('*.ino'))
chars = set(chr(i) for i in range(32, 127))
for path in sources:
    if path.name != 'Font.h':
        chars.update(c for c in path.read_text() if ord(c) > 127)
font = ImageFont.truetype(sys.argv[1], 13)
lines = ['// Noto Sans CJK JP bitmap subset; see ../FONT-LICENSE.txt.', '#pragma once',
         '#include <stdint.h>', 'namespace neko {',
         'struct Glyph { uint32_t code; uint16_t rows[16]; };', 'static const Glyph glyphs[] = {']
for char in sorted(chars):
    image = Image.new('L', (14, 16))
    ImageDraw.Draw(image).text((0, 13), char, font=font, fill=255, anchor='ls')
    rows = [sum((1 << (13-x)) for x in range(14) if image.getpixel((x,y)) > 90) for y in range(16)]
    lines.append('  {%d,{%s}},' % (ord(char), ','.join(hex(v) for v in rows)))
lines.extend(['};', 'static const unsigned glyphCount=sizeof(glyphs)/sizeof(glyphs[0]);', '}'])
(root / 'NekoPocket' / 'Font.h').write_text('\n'.join(lines)+'\n')
print(f'{len(chars)} glyphs generated')
