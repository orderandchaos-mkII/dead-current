#!/usr/bin/env python3
"""Package the GitHub Pages tree and an optional local-only game archive."""
from pathlib import Path, PurePosixPath
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from html.parser import HTMLParser
from urllib.parse import urlsplit
import argparse
import base64
import hashlib
import json
import os
import re
import subprocess

ROOT=Path(__file__).resolve().parents[2]
DOCS=ROOT/'docs'
BUILD=ROOT/'build'
VALID={
  '': {'.nojekyll','index.html','style.css','catalogue.js','profiles.js','models.js','site.js','navigation.css','navigation.js'},
  'world-builder': {'index.html','studio.css','studio.js','canal.jpg','plan.webp',
                    'world-studio.mp4','world-studio.vtt','world-studio.webp',
                    'world-studio-short.mp4','world-studio-short.vtt','world-studio-short.webp',
                    'roads.webp','buildings.webp','roof.webp','benches.webp','day.webp','night.webp'},
  'armoury': {'index.html','armoury.css','database.js','solver.js','model.js','bench.js','counter.jpg',
              'overdrive.css','overdrive.js','overdrive.mp4','overdrive.vtt','overdrive.webp',
              'overdrive-short.mp4','overdrive-short.vtt','overdrive-short.webp'},
  'armoury/live-fire': {'films.js'} | {
      key+ext for key in ('live-fire','live-fire-vertical','blackout','vesper','lumen','kite',
                          'breaker','keel','morrow','shrike','toll','kiln-ox')
      for ext in ('.mp4','.webp','.vtt')},
  'atlas': {'index.html','atlas.css','viewer.css','archive.js','map.js','blocks.js','props.js',
            'turntables.js','shelf.js','cast.js','data-Y.js','data-B.js','data-M.js','placements.js',
            'model.js','library.js','new-props.js','atlas.jpg','topology.webp',
            'topology.css','topology.js','topology-render.js'},
  'play': {'index.html','runtime.js','play.js','play.css','dead-current.wasm','manifest.json'},
  'media/districts': {key+light+'.webp' for key in ('H-avenue','P-works') for light in ('','-night')},
  'media': {'the-last-broadcast.mp4','trailer.vtt','floodline.webp','airwaves.webp','vespers.webp',
            'wordmark.svg','fibre.svg','title.svg','mark.svg','floodplain.jpg','solo-raid.jpg'}
}
TYPES={'armoury/rig':{'.js'},'armoury/plates':{'.webp'},'armoury/sheets':{'.webp'},
       'armoury/audio':{'.mp3'},'atlas/tiles':{'.webp'},'atlas/ink':{'.webp'},'atlas/views':{'.webp'},
       'atlas/plans':{'.json'},'atlas/turns':{'.mp4','.webp'},'atlas/topology':{'.js'},
       'media/items':{'.webp'},'media/heads':{'.webp'},'media/figures':{'.webp'},
       'media/stills':{'.webp'},'media/audio':{'.wav','.mp3'},'media/models':{'.js'},
       'fonts':{'.woff2','.ttf','.txt'}}

def require(condition, message):
    if not condition:
        raise ValueError(str(message))

def verify():
    manifest=json.loads((DOCS/'play/manifest.json').read_text())
    assets=set()
    for record in manifest:
        name=record['path']
        require(re.fullmatch(r'dead-current\.wasm|data/[a-z0-9][a-z0-9.-]+',name),name)
        require(name not in assets,'Repeated game asset '+name)
        assets.add(name)
        path=DOCS/'play'/name
        require(not path.is_symlink() and path.is_file(),name)
        data=path.read_bytes()
        require(len(data)==record['bytes'] and hashlib.sha256(data).hexdigest()==record['sha256'],
                'Rebuild the solo preview for '+name)
    require({'dead-current.wasm','data/switchyard.bin.gz','data/breakwater.bin.gz',
             'data/switchyard-map.bin.gz','data/breakwater-map.bin.gz','data/meridian-map.bin.gz',
             'data/highcross.bin.gz','data/highcross-art.bin.gz','data/highcross.glsl','data/highcross-map.bin.gz',
             'data/blackpine.bin.gz','data/blackpine-art.bin.gz','data/blackpine-map.bin.gz',
             'data/meridian.bin.gz','data/ambience.dca','data/weather.dca',
             'data/window.dca','data/interiors.bin.gz',
             'data/dialogue.dcv','data/patrol.dcv','data/telephone.dcl'} <= set(assets),'Missing game files')
    require(not {'data/kestrel.bin.gz','data/silt.bin.gz'}.intersection(assets),'Retired district in manifest')
    files=[]
    for p in sorted(DOCS.rglob('*')):
        require(not p.is_symlink(),'Links cannot be deployed '+str(p))
        if p.is_dir() or p.name=='.DS_Store': continue
        rel=p.relative_to(DOCS).as_posix()
        parent=rel.rpartition('/')[0]
        if parent in VALID: require(p.name in VALID[parent],rel)
        elif parent=='play/data': require('data/'+p.name in assets,rel)
        elif rel=='atlas/ink/retro_review.svg':
            require(p.read_bytes()==(ROOT/'art/streets/concepts/retro_review.svg').read_bytes(),rel)
        else:
            require(p.suffix in TYPES.get(parent,set()) and
                    re.fullmatch(r'[A-Za-z0-9][a-zA-Z0-9_.-]*',p.name),rel)
        require(not rel.lower().startswith(('reference','art/','screenshots/')),rel)
        data=p.read_bytes()
        require(not any(s in data for s in (b'/Users/',b'/var/folders/',b'BEGIN OPENSSH PRIVATE KEY',
                    b'codex-clipboard-',b'art/reference/',b'FAL_KEY=')), 'Private metadata in '+rel)
        files.append(rel)
    for parent,names in VALID.items():
        for name in names:
            require(str(PurePosixPath(parent)/name) in files,'Missing '+name)

    base='https://orderandchaos-mkii.github.io/dead-current/'
    pages=set()
    images=set()
    class Links(HTMLParser):
        def __init__(self):
            super().__init__()
            self.fields={}
        def handle_starttag(self, tag, attrs):
            a=dict(attrs)
            if tag=='link' and a.get('rel')=='canonical':
                self.field('canonical',a.get('href'))
                return
            if tag=='meta':
                key=a.get('property',a.get('name',''))
                if key.startswith(('og:','twitter:')) or key=='description':
                    self.field(key,a.get('content'))
            for key,value in attrs:
                if key in ('href','src','poster','data-src') and value:
                    checklink(value)
        def field(self,key,value):
            require(value and key not in self.fields,file+' invalid or repeated '+key)
            self.fields[key]=value
        def cards(self):
            f=self.fields
            canonical=base+file.removesuffix('index.html')
            require(f['canonical']==f['og:url']==canonical and canonical not in pages,file+' canonical')
            require(f['og:type']=='website' and f['twitter:card']=='summary_large_image',file+' card type')
            for name in ('title','description','image','image:alt'):
                require(f['og:'+name]==f['twitter:'+name],file+' inconsistent '+name)
            require(f['description']==f['og:description'],file+' description')
            image=f['og:image']
            target=image.removeprefix(base)
            require(image.startswith(base) and target in files and target not in images,file+' share image')
            require(target.endswith('.jpg') and f['og:image:type']=='image/jpeg',file+' image type')
            # Only metadata URLs point to production. Navigation and runtime
            # resources must still work in a relocatable offline package.
            data=(DOCS/target).read_bytes()
            require(data.startswith(b'\xff\xd8') and len(data)<5*1024*1024,file+' JPEG')
            frame=re.search(rb'\xff[\xc0-\xc3].{3}(.{2})(.{2})',data,re.S)
            require(frame and [str(int.from_bytes(v,'big')) for v in frame.groups()]==
                    [f['og:image:height'],f['og:image:width']]==['630','1200'],file+' share size')
            images.add(target)
            pages.add(canonical)
    for file in files:
        def checklink(url):
            dest=urlsplit(url).path
            if not dest: return
            require(not dest.startswith('/') and not urlsplit(url).scheme,'Nonlocal resource '+url)
            target=os.path.normpath(os.path.join(os.path.dirname(file),dest))
            require(target in files,file+' refers to '+target)
        if file.endswith('.html'):
            links=Links()
            links.feed((DOCS/file).read_text())
            links.cards()
        if file.endswith('.css'):
            for url in re.findall(r'url\(([^)]+)\)',(DOCS/file).read_text()):
                checklink(url.strip('"\''))
    return files,manifest

def offline(manifest):
    # Browsers block fetch(file:). Only local previews load this out-of-tree script.
    path=BUILD/'web/offline.js'
    path.parent.mkdir(parents=True,exist_ok=True)
    tmp=path.with_suffix('.tmp')
    with tmp.open('w',encoding='ascii') as out:
        out.write('window.DCOffline={"files":'+json.dumps(manifest)+',"content":{')
        for i,f in enumerate(manifest):
            if i: out.write(',')
            out.write(json.dumps(f['path'])+':"')
            out.write(base64.b64encode((DOCS/'play'/f['path']).read_bytes()).decode('ascii'))
            out.write('"')
        out.write('}};\n')
    tmp.replace(path)
    print('Local file preview',path.relative_to(ROOT))

def package(files):
    dest=BUILD/'Dead-Current-Pages.zip'
    tmp=dest.with_suffix('.tmp')
    with ZipFile(tmp,'w') as archive:
        for file in files:
            info=ZipInfo(file)
            info.external_attr=0o100644<<16
            archive.writestr(info,(DOCS/file).read_bytes(),compress_type=ZIP_DEFLATED,compresslevel=5)
    with ZipFile(tmp) as archive:
        require(archive.testzip() is None and archive.namelist()==files,'ZIP verification failed')
    tmp.replace(dest)
    print('Verified',len(files),'files in',dest.relative_to(ROOT),'%.2f MB'%(dest.stat().st_size/1e6))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check',action='store_true',help='Only validate public files and the manifest')
    options=parser.parse_args()
    os.chdir(ROOT)
    subprocess.run(['python3','tools/site/privacy.py'],check=True)
    subprocess.run(['node','tools/site/check-atlas.cjs'],check=True)
    subprocess.run(['node','tools/site/stills.cjs','--check'],check=True)
    subprocess.run(['node','tools/site/navigation.cjs','--check'],check=True)
    files,manifest=verify()
    if options.check:
        print(len(files),'published files verified')
    else:
        BUILD.mkdir(exist_ok=True)
        offline(manifest)
        package(files)
