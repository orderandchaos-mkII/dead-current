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
  '': {'.nojekyll','index.html','style.css','catalogue.js','profiles.js','models.js','site.js'},
  'play': {'index.html','runtime.js','play.js','play.css','dead-current.wasm','manifest.json'},
  'media': {'the-last-broadcast.mp4','trailer.vtt','floodline.webp','airwaves.webp','vespers.webp',
            'wordmark.svg','fibre.svg','title.svg','mark.svg'}
}
TYPES={'media/items':{'.webp'},'media/heads':{'.webp'},'media/figures':{'.webp'},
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
    require('dead-current.wasm' in assets and 'data/kestrel.bin.gz' in assets and
            'data/silt.bin.gz' in assets,'Missing game files')
    files=[]
    for p in sorted(DOCS.rglob('*')):
        require(not p.is_symlink(),'Links cannot be deployed '+str(p))
        if p.is_dir() or p.name=='.DS_Store': continue
        rel=p.relative_to(DOCS).as_posix()
        parent=rel.rpartition('/')[0]
        if parent in VALID: require(p.name in VALID[parent],rel)
        elif parent=='play/data': require('data/'+p.name in assets,rel)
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

    class Links(HTMLParser):
        def handle_starttag(self, tag, attrs):
            for key,value in attrs:
                if key in ('href','src','poster','data-src') and value:
                    checklink(value)
    for file in files:
        def checklink(url):
            dest=urlsplit(url).path
            if not dest: return
            require(not dest.startswith('/') and not urlsplit(url).scheme,'Nonlocal resource '+url)
            target=os.path.normpath(os.path.join(os.path.dirname(file),dest))
            require(target in files,file+' refers to '+target)
        if file.endswith('.html'): Links().feed((DOCS/file).read_text())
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
    files,manifest=verify()
    if options.check:
        print(len(files),'published files verified')
    else:
        BUILD.mkdir(exist_ok=True)
        offline(manifest)
        package(files)
