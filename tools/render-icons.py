#!/usr/bin/env python3
"""Render the Dead Current stash with local Blender. No filters rebuilds changed plates.
Examples
  python3 tools/render-icons.py --list
  python3 tools/render-icons.py --items lumen prism
  python3 tools/render-icons.py --group medical ammo --dry-run
  python3 tools/render-icons.py --items Torch --blend art/my-edits.blend
  python3 tools/render-icons.py --changed
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent/'stash'))
import catalog as cat

def executable():
    for candidate in (os.getenv('BLENDER'),'blender','/Applications/Blender.app/Contents/MacOS/Blender'):
        if candidate and shutil.which(candidate):
            return shutil.which(candidate)
    raise ValueError('Install Blender or set BLENDER to its executable.')

def install(path,data):
    if path.is_file() and path.read_bytes()==data:
        return False
    path.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:
        f.write(data)
    tmp=Path(f.name)
    try:
        tmp.chmod(0o644)
        tmp.replace(path)
    finally:
        tmp.unlink(missing_ok=True)
    return True

def blender(args,temp,keys,scan=False):
    options={'keys':keys, 'lighting':str(args.lighting.resolve()), 'out':str(temp), 'scan':scan,
             'blend':str(args.blend.resolve()) if args.blend else None,
             'library':str(temp/'shelf.blend') if args.library else None}
    request=temp/'request.json'
    request.write_text(json.dumps(options))
    cmd=[executable(),'--background','--factory-startup','--disable-autoexec','--python-exit-code','1',
         '--python',str(cat.SRC/'bake.py'),'--',str(request)]
    subprocess.run(cmd,check=True,env={**os.environ, 'BLENDER_USER_RESOURCES':str(temp/'blender'), 'HOME':str(temp)})
    return json.loads((temp/'signatures.json').read_text())

def main():
    parser=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--items','--only','--item',nargs='+',action='extend',default=[],metavar='NAME',
                        help='Catalogue names, IDs, or comma-separated keys. Includes dependent fitted layers.')
    parser.add_argument('--group','--groups',nargs='+',action='extend',default=[],metavar='SET',
                        help='Union of sets, e.g. weapons mods ammo medical packs')
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument('--all',action='store_true',help='Render everything including unchanged items')
    mode.add_argument('--changed',action='store_true',help='Skip fresh plates within the selection')
    mode.add_argument('--check',action='store_true',help='Verify cache and runtime bytes. Blender is only needed with --blend.')
    mode.add_argument('--pack-only',action='store_true',help='Rebuild the runtime atlas from cached plates')
    parser.add_argument('--dry-run',action='store_true',help='Show the render plan without writing files')
    parser.add_argument('--list',action='store_true',help='List valid item selectors, groups and IDs')
    parser.add_argument('--cache',type=Path,default=cat.ART/'plates')
    parser.add_argument('--output',type=Path,default=cat.RUNTIME,help='Runtime items.bin.gz')
    parser.add_argument('--no-pack',action='store_true',help='Render PNGs only, even into an empty cache')
    parser.add_argument('--lighting',type=Path,default=cat.ART/'studio.json')
    parser.add_argument('--blend',type=Path,help='Use named mesh overrides from a saved Blender file')
    parser.add_argument('--library',type=Path,help='Write an editable Blender shelf to a new file')
    args=parser.parse_args()
    if args.pack_only and args.blend:
        parser.error('--pack-only uses cached artwork. Omit --blend.')
    if args.list:
        for item in cat.CATALOGUE:
            print(f"{item['id']:2}   {item['key']:<15} {item['name']:<18} {item['group']}")
        print('Groups   '+', '.join(cat.groups()))
        return
    filtered=bool(args.group or args.items)
    if (args.all or args.check or args.pack_only) and filtered:
        parser.error('Use filters with --changed or alone.')
    if (args.check or args.pack_only) and (args.no_pack or args.library):
        parser.error('Use --check or --pack-only without rendering flags.')
    if args.library and (filtered or args.changed or args.blend or args.library.exists() or args.library.suffix!='.blend'):
        parser.error('--library requires a new .blend path and a full, original catalogue.')
    keys=cat.job_keys()
    cache=args.cache.resolve()
    target=args.output.resolve()
    selected=cat.select(args.items,args.group)
    existing=cat.read_manifest(cache)
    fingerprint={} if args.pack_only else cat.fingerprints(args.lighting)
    if args.check or args.changed or not (filtered or args.all or args.pack_only or args.library):
        # A Blender save can change hundreds of unrelated bytes. Compare the
        # evaluated meshes and only the materials that are actually visible.
        signatures={}
        if args.blend:
            with tempfile.TemporaryDirectory(prefix='dc-scan-') as directory:
                signatures=blender(args,Path(directory),selected,scan=True)
        selected=[k for k in selected if not cat.fresh(cache,existing,k,fingerprint[k]) or
                  (args.blend and signatures[k]!=existing[k].get('mesh'))]
    if args.check and selected:
        raise ValueError('Stale or missing plates   '+', '.join(selected))
    if args.pack_only:
        selected=[]
    print(f'Render {len(selected)} of {len(keys)} plates   '+', '.join(selected),flush=True)
    if args.dry_run:
        return
    if not args.no_pack:
        missing=[k for k in keys if k not in selected and (k not in existing or not (cache/cat.filename(k)).is_file())]
        if missing:
            raise ValueError('Incomplete cache. Use --no-pack for isolated previews or --all to populate it. Missing '+', '.join(missing))
    with tempfile.TemporaryDirectory(prefix='dc-icons-') as tmp:
        temp=Path(tmp)
        if selected:
            signatures=blender(args,temp,selected)
            info=json.loads((temp/'result.json').read_text())
            for key in selected:
                raw=(temp/cat.filename(key)).read_bytes()
                cat.pixels(raw)
                existing[key]={'source':fingerprint[key],'mesh':signatures[key],'offset':info[key],'sha256':cat.digest(raw)}
        if not args.no_pack:
            files={k:(temp if k in selected else cache)/cat.filename(k) for k in keys}
            blob,rows=cat.pack(files,existing)
            print(f'{len(cat.ITEMS)} items, {len(keys)-len(cat.ITEMS)} fitted layers, {rows}/{cat.HEIGHT} rows, {len(blob):,} bytes')
            if args.check:
                import gzip
                if gzip.decompress(target.read_bytes())!=gzip.decompress(blob):
                    raise ValueError('Stale runtime atlas. Run --pack-only.')
                print('Verified complete icon atlas')
                return
        # A failed Blender run or invalid atlas cannot replace a working build.
        if args.library:
            if args.library.exists():
                raise ValueError('Library already exists   '+str(args.library))
            install(args.library,(temp/'shelf.blend').read_bytes())
            print('Created '+str(args.library))
        for key in selected:
            name=cat.filename(key)
            install(cache/name,(temp/name).read_bytes())
        if selected:
            install(cache/'index.json',(json.dumps(existing,indent=2,sort_keys=True)+'\n').encode())
        if not args.no_pack:
            print(('Updated ' if install(target,blob) else 'Unchanged ')+str(target))
if __name__=='__main__':
    try:
        main()
    except (ValueError,OSError,KeyError,subprocess.CalledProcessError) as e:
        sys.exit('Icon studio   '+str(e))
