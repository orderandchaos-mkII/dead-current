"""Check catalogue, selective plans, cache stability and publication without a GPU.

Run with --blender to additionally edit a throwaway mesh and render it through
the artist workflow. The ordinary CTest target only needs Python 3.9+.
"""
import argparse
import gzip
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools/stash'))
import catalog as cat

CLI=ROOT/'tools/render-icons.py'
LIBRARY=ROOT/'art/models/Dead Current - Stash.blend'
PLATES=cat.ART/'plates'
TORCH=['Torch',*[frame+'.Torch' for frame in sorted(cat.FRAMES)]]

def command(*args,ok=True,env=None):
    p=subprocess.run([sys.executable,'-B',CLI,*args],capture_output=True,text=True,env=env)
    if (p.returncode==0)!=ok:
        raise RuntimeError(f'Unexpected result {args}   {p.stdout} {p.stderr}')
    return p.stdout if ok else p.stderr

def plan(*args):
    text=command(*args,'--dry-run')
    status=next(line for line in text.splitlines() if line.startswith('Render '))
    count,_,names=status.partition('plates')
    keys=names.strip().split(', ') if names.strip() else []
    assert count==f'Render {len(keys)} of {len(cat.job_keys())} ',status
    return keys

def snapshot(directory):
    return {f.name:(f.stat().st_mtime_ns,cat.digest(f.read_bytes())) for f in directory.glob('*.png')}

def catalogue(exporter,temp):
    if not exporter:
        return
    subprocess.run([exporter,temp],check=True)
    assert json.loads((temp/'catalogue.json').read_text())==cat.CATALOGUE, 'Re-export the catalogue'
    assert json.loads((temp/'mounts.json').read_text())==json.loads((cat.ART/'mounts.json').read_text()), 'Re-export device mounts'
    native=json.loads(gzip.decompress((temp/'devices.json.gz').read_bytes()))
    reference=cat.mesh_source().copy()
    for folder,meshes in ((temp,native),(cat.ART,reference)):
        hands=json.loads(gzip.decompress((folder/'hands.json.gz').read_bytes()))
        assert len(hands)==28 and meshes.keys().isdisjoint(hands)
        meshes.update(hands)
    assert set(native)==set(reference)
    for k,mesh in reference.items():
        assert len(mesh)==len(native[k]), k
        for a,b in zip(mesh,native[k]):
            # Allow the final decimal place of a trig operation to vary across libm versions.
            assert a[9:]==b[9:] and all(abs(x-y)<=1 for x,y in zip(a[:9],b[:9])), k

def edits(temp,cache,output):
    changed=temp/'change.blend'
    blender=next((x for x in (os.environ.get('BLENDER'),'blender',
                      '/Applications/Blender.app/Contents/MacOS/Blender') if x and shutil.which(x)),None)
    if not blender:
        raise RuntimeError('Set BLENDER for the optional authoring test')
    env={**os.environ,'HOME':str(temp),'BLENDER_USER_RESOURCES':str(temp/'resources')}
    script="""import bpy,sys
mesh=bpy.data.objects['Torch'].data
for vertex in mesh.vertices:
    vertex.co.z*=1.22
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1],compress=True)
"""
    subprocess.run([blender,'--background','--factory-startup','--disable-autoexec',LIBRARY,
                    '--python-exit-code','1','--python-expr',script,'--',changed],check=True,env=env)
    args=['--cache',cache,'--output',output]
    before=snapshot(cache)
    assert plan(*args,'--changed','--blend',LIBRARY)==[]
    assert plan(*args,'--changed','--blend',changed)==TORCH
    command(*args,'--changed','--blend',changed)
    after=snapshot(cache)
    delta={name for name in before if before[name]!=after[name]}
    assert delta=={cat.filename(k) for k in TORCH}, delta
    assert all(before[k][1]!=after[k][1] for k in delta)
    command(*args,'--check','--blend',changed)
    command(*args,'--items','torch','--blend',LIBRARY)
    assert all(before[k][1]==v[1] for k,v in snapshot(cache).items())
    command(*args,'--check','--blend',LIBRARY)
    assert gzip.decompress(output.read_bytes())==gzip.decompress(cat.RUNTIME.read_bytes())
    preview=temp/'preview'
    command('--cache',preview,'--no-pack','--items','Patch','Torch')
    assert set(snapshot(preview))=={cat.filename(k) for k in TORCH+['Patch']}
    print(f'Verified one edited source, {len(delta)} rerenders, {len(before)-len(delta)} untouched plates, restoration and isolated previews')

def check(temp,args):
    assert LIBRARY.is_file() and len(cat.ITEMS)==173 and len(cat.job_keys())==377
    catalogue(args.exporter,temp)
    assert 'Groups' in command('--list')
    assert plan('--all')==cat.job_keys()
    assert not plan('--changed')
    assert plan('--items','tOrCh')==plan('--items','27')==TORCH
    assert plan('--items','glow stick,Patch','2')==['Patch','Glowstick']
    assert plan('--items','Glass')==['Glass','Breaker.Prism.Glass','Keel.Oracle.Glass','Keel.Prism.Glass',
                                    'Lumen.Oracle.Glass','Lumen.Prism.Glass','Shrike.Prism.Glass',
                                    'Toll.Prism.Glass','Vesper.Prism.Glass']
    assert plan('--items','Choke')==['Choke','Breaker.Choke','Breaker.Choke.Lance','Toll.Choke','Toll.Choke.Lance']
    assert len(plan('--items','Lance'))==27
    assert len(plan('--items','Torch','Lumen'))==43
    for key in ('DuskCoil','RedlineCoil'):
        assert plan('--items',key)==[key]+[frame+'.'+key for frame in ('Keel','Lumen','Shrike','Vesper')]
    assert plan('--items','Pull tab')==['QuickMag','Keel.QuickMag','Kite.QuickMag','Lumen.QuickMag',
                                       'Morrow.QuickMag','Shrike.QuickMag','Vesper.QuickMag']
    assert plan('--items','104')==['WellMag','Keel.WellMag','Lumen.WellMag']
    assert plan('--items','Spine')==['SpineMag','Shrike.SpineMag','Vesper.SpineMag']
    assert plan('--items','Heel')==['HeelMag','Kite.HeelMag','Morrow.HeelMag']
    assert len(plan('--group','medical','ammo'))==22
    assert len(plan('--group','weapons,mods'))==246
    assert plan('--group','paper')==list(cat.ITEMS)[61:69]
    assert plan('--group','packs')==['Satchel','Courier','Survey','Hauler','Webbing']
    assert 'Unknown inventory item' in command('--dry-run','--items','missing',ok=False)
    assert 'Unknown group' in command('--group','missing',ok=False)
    assert 'requires a new' in command('--library',LIBRARY,ok=False)
    assert 'Verified complete' in command('--check')
    cache=temp/'plates'
    output=temp/'atlas.gz'
    params=['--cache',cache,'--output',output]
    assert 'Incomplete cache' in command(*params,'--items','Patch',ok=False)
    assert not cache.exists() and not output.exists()
    shutil.copytree(PLATES,cache)
    fresh=snapshot(cache)
    command(*params,'--pack-only')
    good=output.read_bytes()
    assert gzip.decompress(good)==gzip.decompress(cat.RUNTIME.read_bytes())
    assert fresh==snapshot(cache)
    bad=temp/'bad.json'
    rig=cat.read_lighting(cat.ART/'studio.json')
    rig['key_direction']=[0,0,0]
    bad.write_text(json.dumps(rig))
    assert 'nonzero' in command(*params,'--items','Patch','--lighting',bad,ok=False)
    assert fresh==snapshot(cache) and output.read_bytes()==good
    output.write_bytes(gzip.compress(b'corrupt'))
    assert 'Stale runtime' in command(*params,'--check',ok=False)
    command(*params,'--pack-only')
    plate=cache/cat.filename('Water')
    data=plate.read_bytes()
    plate.write_bytes(b'damaged')
    assert plan(*params,'--changed')==['Water']
    assert not plan(*params,'--changed','--group','medical')
    assert 'Water' in command(*params,'--pack-only',ok=False)
    assert 'Water' in command(*params,'--check',ok=False)
    assert output.read_bytes()==good
    plate.write_bytes(data)
    command(*params,'--check')
    if args.blender:
        edits(temp,cache,output)
    print('Verified source catalogue, batch selectors, lighting validation and safe atlas publishing')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('exporter',nargs='?',type=Path)
    parser.add_argument('--blender',action='store_true')
    with tempfile.TemporaryDirectory(prefix='dc-batch-test-') as tmp:
        check(Path(tmp),parser.parse_args())
