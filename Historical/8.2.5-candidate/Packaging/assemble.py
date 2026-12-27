from pathlib import Path as P
import hashlib,sys,json,zipfile
sys.path.insert(0,'tmp/ot825repo/BuildTools')
import build
out=P('tmp/ot825test/Distribution')
stage=P('tmp/ot825test/stage')
owner=P('OT822/SDK/Mods/Highwater')
for t in build.TARGETS:
 log=P('OT822/Build',t+'.log')
 assert 'Result: Succeeded' in log.read_text() and log.stat().st_mtime> (owner/'Highwater.uplugin').stat().st_mtime
assert (owner/'Highwater.uplugin').read_bytes()==(build.ROOT/'Highwater.uplugin').read_bytes()
build.package(owner,stage,out)
old=json.loads(P('OT822/Original822/payload.json').read_text())
with zipfile.ZipFile(out/'Overtime-8.2.5-Windows.zip') as z:
 assert set(z.namelist())==set(old) and len(z.namelist())==97
 diff=[]
 for n in z.namelist():
  with z.open(n) as f:
   if hashlib.file_digest(f,'sha256').hexdigest()!=old[n]:diff.append(n)
 assert all(n.endswith(('.dll','.uplugin','.pak','.utoc','.ucas')) for n in diff),diff
 assert len([x for x in diff if x.endswith('.dll')])==2
 print('Verified 97 files, changes:',diff)
for f in out.glob('*.modules'):
 print('metadata',f.name)
