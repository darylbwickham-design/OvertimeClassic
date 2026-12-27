from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, hashlib, shutil

work = Path(__file__).resolve().parent
out = work.parents[1] / 'output/Overtime-Dev'
base = out / 'SMM-8.2.0/Ficsit'
dest = out / 'SMM-8.2.1-candidate'
dest.mkdir(exist_ok=True)
pending = dest / 'Highwater.pending'
final = dest / 'Highwater.zip'
assert not final.exists()
hashes = json.loads((base / 'payload.json').read_text())
def digest(b):
    return hashlib.sha256(b).hexdigest()
def filehash(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for block in iter(lambda:f.read(2**21), b''):
            h.update(block)
        return h.hexdigest()
changes = {}
for name in ('Steam','EGS'):
    dll = f'FactoryGame{name}-Highwater-Win64-Shipping.dll'
    key = 'Windows/Binaries/Win64/' + dll
    binary = work / name / dll
    assert filehash(work.parent / 'RiftQC/Alignment' / name / dll) == hashes[key]
    for unit in ('MineHead.cpp', 'MineHead.h', 'FieldStand.cpp', 'SteamBase.cpp'):
        copy = work / name / unit
        assert filehash(copy) == filehash(work.parents[1] / 'mods/OvertimeDev/Source/Highwater/Private' / unit)
        assert binary.stat().st_mtime > copy.stat().st_mtime
    changes[key] = binary.read_bytes()
    assert changes[key][:2] == b'MZ' and digest(changes[key]) != hashes[key]
plugin = 'Windows/Highwater.uplugin'
with ZipFile(base / 'Highwater.zip') as src:
    assert len(src.infolist()) == len(hashes) == 124
    changes[plugin] = src.read(plugin).replace(b'"8.2.0"', b'"8.2.1"')
    desc = json.loads(changes[plugin])
    assert desc['SemVersion'] == desc['VersionName'] == '8.2.1'
    with ZipFile(pending,'w',compression=ZIP_DEFLATED,compresslevel=6,allowZip64=False) as dst:
        for name in src.namelist():
            if name in changes:
                dst.writestr(name,changes[name])
                hashes[name] = digest(changes[name])
            else:
                with src.open(name) as r, dst.open(name,'w') as w:
                    shutil.copyfileobj(r,w,2**21)
assert pending.stat().st_size < 1_000_000_000
with ZipFile(pending) as check:
    assert len(check.infolist()) == 124 and set(check.namelist()) == set(hashes)
    for name in check.namelist():
        with check.open(name) as f:
            h = hashlib.sha256()
            for block in iter(lambda:f.read(2**21), b''):
                h.update(block)
            assert h.hexdigest() == hashes[name], name
pending.rename(final)
(dest / 'payload.json').write_text(json.dumps(hashes,indent=2))
(dest / 'Highwater.sha256').write_text(filehash(final)+'  Highwater.zip\n')
print('Validated all 124 entries, including 121 unchanged files.',final,final.stat().st_size)
