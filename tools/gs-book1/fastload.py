#!/usr/bin/env python3
"""fastload.py SHEET NAME... : start a new Book 1 game at each scene (entrance 1) by patching
Book1TestStart in a copy of the built ROM, and tile the screenshots."""
import subprocess, sys, struct, re
from PIL import Image
sheet, names = sys.argv[1], sys.argv[2:]
nm = subprocess.run(['arm-none-eabi-nm', 'out/gs-en/gs-en.elf'], capture_output=True, text=True).stdout
sym = {m.group(2): int(m.group(1), 16) for m in re.finditer(r'^([0-9a-f]+) \w (\w+)$', nm, re.M)}
rom = open('out/gs-en/gs-en.gba', 'rb').read()
off = sym['Book1TestStart'] - 0x08000000
cols = 6
im = Image.new('RGB', (240 * cols, 160 * ((len(names) + cols - 1) // cols)))
for i, n in enumerate(names):
    scene = sym['SceneIdB1' + n]
    patched = rom[:off] + struct.pack('<HH', scene, 1) + rom[off + 4:]
    open('out/gs-en/test-start.gba', 'wb').write(patched)
    shot = f'out/gs-en/shots/fl_{n}.png'
    r = subprocess.run(['tools/out/gs-shot', 'out/gs-en/test-start.gba', 'wait:300', 'mash:START:600',
                        'wait:120', 'press:A', 'wait:60', 'press:START', 'wait:20', 'press:A',
                        'wait:700', 'hold:DOWN:20', 'wait:60', f'shot:{shot}', 'pc:1'],
                       capture_output=True, text=True)
    pc = r.stdout.strip().split('\n')[-1][:14]
    if '0801353c' not in pc:
        print(n, pc)
    try:
        im.paste(Image.open(shot), (240 * (i % cols), 160 * (i // cols)))
    except Exception as e:
        print(n, e)
im.save(f'out/gs-en/shots/{sheet}.png')
print('done', len(names))
