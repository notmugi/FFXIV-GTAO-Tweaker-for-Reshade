"""Package by allowlist; reject embedded DXBC containers, not the parser's literal tag."""
from pathlib import Path
from struct import unpack_from
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
addon = root / 'dist/XIVGTAO_Tweaker.addon64'
files = [addon, root/'README.md', root/'LICENSE', *sorted((root/'notices').glob('*.txt'))]
for path in files:
    data = path.read_bytes()
    i = data.find(b'DXBC')
    while i >= 0:
        if i + 32 <= len(data):
            version, size, chunks = unpack_from('<III', data, i + 20)
            if version == 1 and 0 < chunks <= 64 and 32 + 4*chunks <= size <= len(data)-i:
                raise ValueError(f'embedded shader container in {path.name}')
        i = data.find(b'DXBC', i+4)
with ZipFile(root/'dist/FFXIV GTAO Tweaker for Reshade.zip','w',ZIP_DEFLATED) as z:
    for p in files:
        z.write(p, p.name if p == addon else p.relative_to(root))
