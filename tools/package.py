"""Pack a completed build for offline use with credits and Korean controls."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

root = Path(__file__).resolve().parents[1]
readme = (root / 'README.md').read_text(encoding='utf-8')
keys = readme.split('| 조작 | 동작 |')[1].split('![')[0]
instructions = (
    '비 온 뒤의 서울 | AFTER RAIN\n\n'
    '압축을 풀고 index.html을 Chrome 또는 Edge에서 여세요. '
    'WebGL 2와 하드웨어 가속이 필요합니다.\n\n조작 방법'
    + keys.replace('| --- | --- |', '').replace('|', ' ').replace('## ', '')
    + '\nhttps://github.com/yj-yu/seoulplay\n'
)
out = root / 'dist'
with ZipFile(out / 'AfterRain.zip', 'w', compression=ZIP_DEFLATED) as bundle:
    bundle.write(out / 'index.html', 'index.html')
    bundle.write(root / 'NOTICE.txt', 'NOTICE.txt')
    bundle.writestr('게임 방법.txt', instructions.encode('utf-8-sig'))
