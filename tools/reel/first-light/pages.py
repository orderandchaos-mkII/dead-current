"""Read First Light as manga. Reuse the actual shot art, with no film effects over the ink."""
from pathlib import Path
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfbase import pdfmetrics as fonts
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from reportlab import rl_config
import os, subprocess
rl_config.useA85 = False

ROOT=Path(__file__).resolve().parents[3]
os.chdir(ROOT)
t=Path('tmp/pdfs/first-light')
t.mkdir(exist_ok=True,parents=True)
printer=Path('build/first-light/print')
if not printer.exists():subprocess.run(['bash','tools/reel/first-light/compile.sh'],check=True)
subprocess.run([printer,'1584','cleanproof',str(t)+'/', 'beam','73'],check=True)
plates='lab blackout extension eye bells knot hold tram passengers breach sea refuge shelter proof infall umbra shower broadcast chapel seized foundry trial null cassette highstreet mara offer streak impact four'.split()
subprocess.run([printer,'1584','plates',str(t)+'/',*plates],check=True)
out=Path('output/pdf/Dead-Current-First-Light-Storyboard.pdf')
out.parent.mkdir(exist_ok=True, parents=True)
for name,path in [('Title','docs/fonts/Anton-Regular.ttf'),('Code','assets/fonts/OverpassMono-Bold.ttf'),('Text','assets/fonts/Inter-SemiBold.ttf')]:
    fonts.registerFont(TTFont(name,path))

width,height=840,1260
k,paper,hot,ice='#07080a','#fff0df','#ff0060','#36ecfd'
doc=Canvas(str(out),pagesize=(width,height),pageCompression=1,invariant=1)
doc.setTitle('First Light   /   Dead Current   /   Opening storyboard')
doc.setAuthor('Dead Current')
def rect(x,y,w,h,c):
    doc.setFillColor(HexColor(c))
    doc.rect(x,height-y-h,w,h,fill=1,stroke=0)
def poly(pts,c):
    p=doc.beginPath()
    p.moveTo(pts[0][0],height-pts[0][1])
    for x,y in pts[1:]:p.lineTo(x,height-y)
    p.close()
    if c:
        doc.setFillColor(HexColor(c))
        doc.drawPath(p,fill=1,stroke=0)
    else: doc.clipPath(p,fill=0,stroke=0)
def text(x,y,copy,size,col,face='Code',tilt=0,right=False,maxW=2000):
    doc.saveState()
    doc.translate(x,height-y)
    doc.setFillColor(HexColor(col))
    doc.setFont(face,size)
    actual=fonts.stringWidth(copy,face,size)
    doc.transform(min(1,maxW/actual),0,tilt,1,0,0)
    doc.drawString(-actual if right else 0,0,copy)
    doc.restoreState()
def panel(name,x,y,w,h,edges=(0,0,0,0),focus=(.5,.5),source=None):
    a,b,c,d=edges
    corners=[(x+a,y),(x+w-b,y),(x+w-c,y+h),(x+d,y+h)]
    doc.saveState()
    poly(corners,None)
    f=source or (t/(name+'.jpg'))
    src=ImageReader(str(f))
    iw,ih=src.getSize()
    scale=max(w/iw,h/ih)
    ow,oh=iw*scale,ih*scale
    L=x+(w-ow)*focus[0];T=y+(h-oh)*focus[1]
    doc.drawImage(str(f),L,height-T-oh,ow,oh)
    doc.restoreState()

def strip(x,y,txt,fg=paper,bg=k,size=18):
    w=fonts.stringWidth(txt,'Code',size)+33
    poly([(x,y),(x+w+6,y),(x+w-1,y+size+14),(x,y+size+14)],bg)
    rect(x,y,5,size+14,hot)
    text(x+14,y+size+4,txt,size,fg)

def quote(x,y,copy,size=29,col=paper):
    w=fonts.stringWidth(copy,'Title',size)+45
    doc.saveState()
    doc.translate(x,height-y)
    doc.rotate(1.4)
    doc.translate(-x,y-height)
    for off,color in [(7,k),(0,col)]:
        poly([(x+off+10,y+off),(x+off+w,y+off),(x+off+w-10,y+size+20+off),(x+off,y+size+20+off)],color)
    text(x+18,y+size+5,copy,size,k if col==paper else paper,'Title',.105)
    doc.restoreState()

def start(id,name,tc):
    rect(0,0,width,height,k)
    doc.bookmarkPage(str(id))
    doc.addOutlineEntry(name,str(id))
    if id==1:
        text(21,84,'FIRST LIGHT',87,hot,'Title',.12)
        text(814,45,'DEAD CURRENT',30,paper,'Title',.11,True)
        text(814,76,'OPENING STORYBOARD',16,ice,'Code',0,True)
    else:
        text(24,52,'FIRST LIGHT',43,hot,'Title',.12)
        text(813,48,name.upper(),23,paper,'Title',.12,True)
    text(21,1244,'DEAD CURRENT    /    '+tc,15,paper)
    text(817,1244,'0'+str(id)+'  /  09',16,ice,right=True)

def end():doc.showPage()

start(1,'Perihelion','00:00 - 00:09')
panel('lab',20,106,800,308,focus=(.5,.51))
strip(20,106,'16 NOV 1980   /   KESTREL PARTICLE LAB',ice)
panel('twins',20,425,800,330,focus=(.5,.54),source=t/'beam-73.jpg')
strip(20,425,'PERIHELION   /   BEAM TEST',ice,size=16)
panel('blackout',20,766,800,448)
strip(20,1182,'BOTH SIGNALS LOST',paper)
end()
start(2,'North Relay','00:09 - 00:25')
panel('extension',20,73,800,258,focus=(.5,.18))
strip(20,73,'17 NOV 1980   /   02:10   /   ELI VENN   /   EXT 09',ice)
panel('eye',20,342,800,207,focus=(.5,.37))
strip(20,342,'CALLER   /   E. VENN   /   EXT 09',ice,size=16)
quote(32,473,'GET EVERYONE OFF THE GROUND FLOOR.',26)
quote(466,492,"YOU'VE GOT EIGHT MINUTES.",25,hot)
panel('bells',20,560,800,136,focus=(.5,.34))
panel('knot',20,707,800,349,focus=(.5,.613))
panel('hold',20,1067,800,147,focus=(.5,.18))
strip(20,1067,'02:17',ice)
end()
start(3,'Dredge Road','00:25 - 00:35')
panel('tram',20,73,800,326,focus=(.5,.76))
strip(20,73,'02:18',ice)
panel('passengers',20,410,800,145,focus=(.5,.4))
panel('breach',20,566,800,386,focus=(.5,.61))
panel('sea',20,963,800,251,focus=(.5,.41))
end()
start(4,'The last refuges','00:35 - 00:46')
panel('refuge',20,73,800,410,focus=(.5,.33))
strip(20,73,'03:18   /   KESTREL PARTICLE LAB',ice)
panel('shelter',20,494,800,430,focus=(.5,.50))
panel('proof',20,935,800,279,focus=(.5,.58))
strip(20,935,'WEEKS LATER',ice,size=16)
end()
start(5,'The confession','00:46 - 00:59')
panel('infall',20,73,450,337,(0,0,63,0),(.08,.54))
panel('umbra',418,73,402,337,(63,0,0,0),(.5,.5))
strip(20,73,'PERIHELION   /   RECONSTRUCTION',ice,size=15)
panel('shower',20,421,800,354,focus=(.5,.44))
panel('broadcast',20,786,800,428,focus=(.5,.22))
quote(292,1126,'OUR EXPERIMENT CAUSED THE RIP.',33)
end()
start(6,'The Flood Authority','00:59 - 01:11')
panel('chapel',20,73,800,412,focus=(.5,.46))
strip(20,73,'TIDE CHAPEL   /   FIRST WINTER',ice,size=16)
panel('seized',20,496,800,287,focus=(.5,.39))
panel('foundry',20,794,800,420,focus=(.5,.51))
strip(460,794,'1982   /   KESTREL PARTICLE LAB',ice,size=16)
end()
start(7,'The misfire','01:11 - 01:23')
panel('trial',20,73,800,361,focus=(.5,.69))
strip(20,73,'LUMEN   /   TEST 01',ice,size=16)
panel('null',20,445,800,361,focus=(.5,.69))
strip(20,445,'TEAR CLOSED   /   8 SECONDS',ice,size=16)
panel('cassette',20,817,800,397,focus=(.5,.69))
strip(20,817,'ONLY COPY   /   PULSE TIMING',ice,size=16)
end()
start(8,'Eleven years after the Rip','01:23 - 01:37')
panel('highstreet',20,73,800,421,focus=(.5,.09))
strip(20,73,'KESTREL   /   NOV 1991',ice)
panel('mara',20,505,800,349,focus=(.5,.21))
strip(20,505,'17 NOV 1991   /   02:10',ice)
quote(579,682,'MARA?',28)
quote(379,767,"WHY'D YOU LEAVE ME ON HOLD?",30)
panel('offer',20,865,800,349,focus=(.5,.48))
strip(20,865,'DEAD AIR   /   140 CR',ice)
quote(37,1142,"BRING ME MY BROTHER'S TAPE.",29,hot)
end()
start(9,'Extraction','01:37 - 01:48')
panel('streak',20,73,800,384,focus=(.5,.82))
panel('impact',20,468,800,285,focus=(.5,.29))
panel('four',20,764,800,450)
end()
doc.save()
print(out)
