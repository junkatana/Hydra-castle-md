"""Objects of each room read from the original data: lista() -> [(level, x, y, room, [type, parameters...])]."""
import re
from pathlib import Path
O = Path(__file__).resolve().parent.parent / 'original'
def lista():
    src = re.sub(r'//.*', '', (O / 'src/stagedata.c').read_text()); n = list(map(int, re.findall(r'-?\d+', src.split('{', 1)[1])))
    res = []
    for L in range(9):
        for k, r in enumerate(n[L * 96:L * 96 + 96]):
            f = O / f'data/obj/{r:03d}.dat'
            if r < 0 or not f.exists(): continue
            d = f.read_bytes()
            res += [(L, k % 12, k // 12, r, list(d[i:i + 16])) for i in range(0, len(d) - 15, 16)]
    return res
