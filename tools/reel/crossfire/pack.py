"""Bundle the share copy, sound captions, cover and deep links for handoff."""
from pathlib import Path
from zipfile import ZipFile
import re

root=Path(__file__).resolve().parents[3]
out=root/'captures/local/crossfire'
name='Dead-Current-Crossfire'
vtt=out/(name+'-Share.vtt')
def seconds(s):
    h,m,t=s.split(':')
    return 3600*int(h)+60*int(m)+float(t)

captions=vtt.read_text()
if captions!=Path(__file__).with_name('Crossfire.vtt').read_text():
    raise ValueError('Refresh caption files')
cues=re.findall(r'^([\d:.]+) --> ([\d:.]+)$',captions,re.MULTILINE)
if not cues: raise ValueError('Empty captions')
last=0
for a,b in cues:
    if not last<=seconds(a)<seconds(b)<=89.6:raise ValueError((a,b))
    last=seconds(b)
links="""Dead Current — Crossfire
Original score • Afterimage
1 minute 29.6 seconds • 720p • stereo

Explore the Field Atlas
https://orderandchaos-mkii.github.io/dead-current/atlas/

Build Lamplighter’s Shrike
https://orderandchaos-mkii.github.io/dead-current/armoury/index.html#v1.72.51.13.0.0.85.86.0.89.0.0.105

Play the demo
https://orderandchaos-mkii.github.io/dead-current/play/
"""
package=out/(name+'-Share.zip')
with ZipFile(package,'w') as z:
    for ext in ['-Share.mp4','-Share.vtt','.jpg']:
        source=out/(name+ext)
        z.write(source,source.name)
    z.writestr('Dead-Current.txt',links)
with ZipFile(package) as z:
    if z.testzip() is not None:raise ValueError('Damaged delivery')
print(package.name,package.stat().st_size,'bytes,',len(cues),'captions')
