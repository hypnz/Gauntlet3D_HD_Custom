"""Run with Python 3.9+ from any working directory."""
import hashlib, json, pathlib, re
root = pathlib.Path(__file__).resolve().parent
entries = (root/'SHA256SUMS').read_text().splitlines()
for line in entries:
    digest,name=line.split('  ',1)
    f=root/name
    if hashlib.sha256(f.read_bytes()).hexdigest()!=digest:
        raise SystemExit('Changed file '+name)
    if f.suffix=='.json':
        json.loads(f.read_text(encoding='utf-8-sig'))
    if f.suffix in ('.hpp','.cpp','.inl','.hlsl','.hlsli'):
        for path in re.findall(r'^\s*#include\s*"([^"]+)"',f.read_text(),re.M):
            if not (f.parent/path).is_file() and not (root/'Shaders'/path).is_file() and not (root/path).is_file():
                raise SystemExit('Unresolved include '+name+' '+path)
print('Verified',len(entries),'snapshot files, JSON and quoted includes.')
