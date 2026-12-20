#!/usr/bin/env python3
"""Read-only audit of private reference files, potential duplicates and Git history."""
from pathlib import Path
import hashlib
import os
import subprocess
import tempfile

root=Path(__file__).resolve().parents[2]
os.chdir(root)
private=[Path('art/reference'),Path('art/references'),Path('references'), Path('tools/studio-rs/assets/refs'), Path('captures/world-studio-demo')]

def restricted(name):
    p=Path(name)
    return (any(d==p or d in p.parents for d in private) or
            p.name in {'.env','MARKETING.md'} or
            (p.name.startswith('.env.') and p.name!='.env.example') or
            '.fal-jobs' in p.parts or
            p.name.startswith('codex-clipboard-') or
            (p.name.startswith('Screenshot') and p.suffix.lower() in {'.png','.jpg','.jpeg'}))

def audit():
    refs=[p for d in private for p in d.rglob('*') if p.is_file() and p.name!='.DS_Store']
    failures=[]
    def git(*args):
        return subprocess.check_output(['git',*args],text=True).strip()
    actual=subprocess.run(['git','rev-parse','--is-inside-work-tree'],capture_output=True,text=True)
    with tempfile.TemporaryDirectory() as t:
        fixture=Path(t)/'fixture'
        # Repository-specific environment from hooks or release worktrees must
        # never change where the disposable fixture is initialised.
        fixture_env={k:v for k,v in os.environ.items() if not k.startswith('GIT_')}
        subprocess.run(['git','init','--quiet',fixture],check=True,env=fixture_env)
        def inspect(*args):
            return subprocess.check_output(['git',*args],text=True,env=fixture_env)
        flags=('--git-dir',str(fixture/'.git'),'--work-tree',str(root))
        probes=[str(f) for f in refs]+['art/reference/probe.png','Screenshot test.png','codex-clipboard-test.png',
                 '.env','.env.local','art/models/.fal-jobs/probe.json','MARKETING.md']
        ignored=set(inspect(*flags,'check-ignore','--no-index','--',*probes).splitlines())
        failures.extend(f'Ignore rule missing for {p}' for p in probes if p not in ignored)
        candidates=inspect(*flags,'ls-files','--others','--exclude-standard','-z').split(chr(0))
    fmt='sha1'
    if actual.returncode==0 and actual.stdout.strip()=='true':
        fmt=git('rev-parse','--show-object-format')
    ids=set()
    sizes={p.stat().st_size for p in refs}
    for p in refs:
        ids.add(hashlib.new(fmt,b'blob '+str(p.stat().st_size).encode()+b'\0'+p.read_bytes()).hexdigest())
    for name in candidates:
        if not name: continue
        p=Path(name)
        if restricted(name) or (p.is_symlink() and any(p.resolve().is_relative_to((root/d).resolve()) for d in private)):
            failures.append(f'Reference path eligible for staging: {p}')
        elif p.is_file() and p.stat().st_size in sizes:
            key=hashlib.new(fmt,b'blob '+str(p.stat().st_size).encode()+b'\0'+p.read_bytes()).hexdigest()
            if key in ids: failures.append(f'Renamed copy eligible for staging: {p}')
    if actual.returncode==0 and actual.stdout.strip()=='true':
        def verify(name, key):
            if restricted(name) or key in ids: failures.append(f'Reference in index or local history: {name}')
        for line in git('ls-files','--stage','-z').split(chr(0)):
            if line:
                details,name=line.split('\t',1)
                verify(name,details.split()[1])
        for row in git('rev-list','--objects','--all','--reflog').splitlines():
            key,_,name=row.partition(' ')
            verify(name,key)
        # rev-list reports just one name per object. Also check historical
        # names independently, even when the same blob had several names.
        for name in git('log','--all','--reflog','--format=','--name-only','--no-renames').splitlines():
            if restricted(name): failures.append(f'Private path in local history: {name}')
        print('Checked local Git index, refs and reflogs.')
    else:
        print('No local Git worktree. No index, history or configured remote available to inspect.')
    print(f'{len(refs)} private files checked against ignore rules and addable files.')
    if failures: raise SystemExit('\n'.join(sorted(set(failures))))
if __name__=='__main__':
    audit()
