from pathlib import Path as P
import shutil,hashlib,zipfile,json
root=P('tmp/ot825repo')
base=P('OT822')
mod=base/'SDK/Mods/Highwater'
for name in ['Source','Tools','Design','Resources']:
 src=mod/name
 old=[str(f) for f in (root/name).rglob('*') if f.is_file() and not (src/f.relative_to(root/name)).exists()]
 print(name,len(old),old[:2])
 shutil.copytree(src,root/name,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__','*.pyc','Intermediate','Binaries','Saved'))
shutil.copy2(mod/'Highwater.uplugin',root)
with zipfile.ZipFile(base/'Distribution/Overtime-8.2.2-Windows.zip') as z:
 for n in z.namelist():
  if n.endswith('.md') or n.startswith('Windows/Resources/'):
   f=root/n[8:]
   f.parent.mkdir(exist_ok=True,parents=True)
   f.write_bytes(z.read(n))
for sub in ('Updater','Checks','OnlineCheck'):
 shutil.copytree(base/sub,root/'Installer'/sub,dirs_exist_ok=True,ignore=shutil.ignore_patterns('bin','obj'))
for item in ['LICENSE','Sign.ps1']:shutil.copy2(base/item,root/'Installer')
shutil.copytree(base/'Art/Mods/Highwater/Content',root/'Content',dirs_exist_ok=True)
rig=P('OvertimeModular/tmp/RigCheck/Extracted/Lance.bin')
dest=root/'BuildTools/Rig'
dest.mkdir(parents=True,exist_ok=True)
with rig.open('rb') as f:
 i=0
 while chunk:=f.read(44*1024*1024):
  (dest/f'Lance.{i:02}').write_bytes(chunk)
  i+=1
(dest/'sha256.txt').write_text(hashlib.file_digest(rig.open('rb'),'sha256').hexdigest())
print('rig',i)
