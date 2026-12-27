from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, hashlib, shutil

work = Path(__file__).resolve().parent
out = work.parents[1] / 'output/Overtime-Dev'
base = out / 'SMM-8.2.0/Ficsit'
dest = out / 'SMM-8.2.2-candidate'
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
    for unit in ('MineHead.cpp', 'MineHead.h', 'FieldStand.cpp', 'SteamBase.cpp','RiftTiers.inl','RiftReward.inl','RiftList.inl','Works.cpp','Expedition.cpp','Station.cpp','Fieldwork.cpp','LanceRuntime.inl'):
        copy = work / name / unit
        assert filehash(copy) == filehash(work.parents[1] / 'mods/OvertimeDev/Source/Highwater/Private' / unit)
        assert binary.stat().st_mtime > copy.stat().st_mtime
    changes[key] = binary.read_bytes()
    assert changes[key][:2] == b'MZ' and digest(changes[key]) != hashes[key]
hardware = work.parent / 'OTDrill'
models = json.loads((hardware / 'meshes.json').read_text())
assert set(['SM_FieldDrill','SM_GridDrill','SM_FieldAuger','I_FieldDrill','I_GridDrill']).issubset(models)
listing = (hardware/'Rift.csv').read_text(encoding='utf-8-sig')
for asset in models:
    assert asset+'.uasset' in listing, asset
for ext in ['ucas','utoc','pak']:
    file = hardware / 'package' / ('HighwaterDrillFactoryGame-Windows.' + ext)
    key = 'Windows/Content/Paks/Windows/'+file.name
    assert key in hashes and file.stat().st_mtime > (hardware/'Raw'/'SM_GridDrill.json').stat().st_mtime
    changes[key] = file.read_bytes()
    assert digest(changes[key]) != hashes[key]
plugin = 'Windows/Highwater.uplugin'
with ZipFile(base / 'Highwater.zip') as src:
    assert len(src.infolist()) == len(hashes) == 124
    changes[plugin] = src.read(plugin).replace(b'"8.2.0"', b'"8.2.2"')
    desc = json.loads(changes[plugin])
    assert desc['SemVersion'] == desc['VersionName'] == '8.2.2'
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
print('Validated all 124 entries, including 118 unchanged files.',final,final.stat().st_size)
