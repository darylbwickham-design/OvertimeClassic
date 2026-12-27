import pathlib,json,zipfile
base=pathlib.Path('tmp/Overtime-Stream-20261222-181536/ot/Windows')
out=pathlib.Path('tmp/ot825test')
file=out/'Overtime-8.2.5-test-Steam.zip'
dll=next(out.glob('FactoryGameSteam*.dll'))
with zipfile.ZipFile(file,'w') as z:
 for f in base.rglob('*'):
  if not f.is_file() or f.name.startswith('FactoryGameEGS'):continue
  key='Windows/'+f.relative_to(base).as_posix()
  if f.name=='Highwater.uplugin':
   d=json.loads(f.read_bytes())
   d['VersionName']=d['SemVersion']='8.2.5-test'
   z.writestr(key,json.dumps(d,indent=2))
  else:z.write(dll if f.name==dll.name else f,key)
with zipfile.ZipFile(file) as z:
 assert z.testzip() is None
 assert z.read('Windows/Binaries/Win64/'+dll.name)==dll.read_bytes()
 print(len(z.namelist()),file.stat().st_size)
