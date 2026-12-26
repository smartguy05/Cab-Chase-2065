import json,struct,glob,os
from pathlib import Path
os.chdir(Path(__file__).parent)
manifest={}
for p in sorted(glob.glob('*/*.glb')):
 b=open(p,'rb').read()
 assert struct.unpack_from('<I',b,8)[0]==len(b)
 g=json.loads(b[20:20+struct.unpack_from('<I',b,12)[0]])
 keys=sorted(set(t for m in g['meshes'] for t in m.get('extras',{}).get('targetNames',[])))
 weights=[v for m in g['meshes'] for v in m.get('weights',[])]
 tris=sum(g['accessors'][q['indices']]['count']//3 for m in g['meshes'] for q in m['primitives'])
 if keys:print(p,len(keys),max(weights),tris)
 if p.startswith('damage/'):
    assert len(keys)==20 and tris<=120000
 if p in ('gear/plate_flipper.glb','cabin/tick.glb'):assert len(g['animations'])==1
 if not p.startswith('signs/') or Path(p).stem in ('beacon','deco','crown'):
    for ext in ['.blend','.png']+([] if p.startswith('damage/') else ['.fbx']):assert Path(p).with_suffix(ext).stat().st_size>1000
 manifest[p]=dict(triangles=tris,controls=keys,animations=len(g.get('animations',[])),initial_weights=sorted(set(weights)))
assert len(manifest)==52,len(manifest)
assert all(not any(m['initial_weights']) for m in manifest.values())
for p in glob.glob('damage/*.glb'):
 assert len(json.load(open('signs/'+Path(p).stem+'.json')))==21
Path('manifest.json').write_text(json.dumps(manifest,indent=2))
print('Verified',len(manifest),'GLBs')
