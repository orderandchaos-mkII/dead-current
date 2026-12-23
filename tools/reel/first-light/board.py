"""Archive the procedural study’s shot index and stills. Use pages.py for the current board."""
from __future__ import annotations
from pathlib import Path
from dataclasses import dataclass
from reportlab.pdfgen.canvas import Canvas
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfbase import pdfmetrics
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
import subprocess, json, os

R = Path(__file__).resolve().parent
ROOT = R.parents[2]
TEMP = ROOT / "build/first-light/v1-proof"
WORK = ROOT / "build/first-light"
os.chdir(ROOT)
TEMP.mkdir(parents=True, exist_ok=True)
for alias, path in (("Body","assets/fonts/Inter-SemiBold.ttf"),
                    ("Code","assets/fonts/OverpassMono-Bold.ttf"),
                    ("Title","docs/fonts/Anton-Regular.ttf")):
    pdfmetrics.registerFont(TTFont(alias, str(ROOT/path)))

def cuts(name):
    rows=[]
    at=0
    for j,line in enumerate((R/(name+'.cut')).read_text().splitlines(),1):
        key,offset,length=line.split()
        end=at+int(length)
        rows.append(dict(id=f"{j:02}",key=key,start=at,end=end,offset=int(offset)))
        at=end
    return rows
full, short = cuts("opening"), cuts("rip")
assert full[-1]['end']==2160 and short[-1]['end']==720
def clock(n):
    return f"{int(n)//1440:02}:{int(n)//24%60:02}"

@dataclass
class Shot:
    id:str
    frame:int
    name:str
    move:str
    fx:str
    line:str=''
    def __post_init__(self):
        r=full[int(self.id[:2])-1]
        self.key=r['key']
        self.start=r['start']
        self.end=r['end']
        if len(self.id)==3:
            split={'sun':72,'earth':96,'road':54}[self.key]
            if self.id.endswith('A'):
                self.end=self.start+split
            else:
                self.start+=split
        assert self.start<=r['start']+self.frame<self.end
        self.pic=TEMP/(self.key+"-"+str(self.frame)+".jpg")
    def meta(self):
        return dict(id=self.id,key=self.key,start=self.start,end=self.end,name=self.name,
                    camera=self.move,sound=self.fx,copy=self.line)

# Every number is an edit in opening.cut. A and B preserve the in-shot changes.
shots=[
 Shot("01",47,"The night shift",
      "Start on the flare in her glasses. The operator at Kestrel is watching data that has already travelled eight minutes.",
      "Rain on the lab windows. Four notes on a detuned synth.","16 NOV 1980   /   KESTREL PARTICLE LAB"),
 Shot("02",73,"Two probes",
      "Hold wide. One probe fires ions into a flare. Its twin counts the collisions.",
      "The beam rises in pitch.","One probe fired ions into a solar flare."),
 Shot("03",43,"The collision",
      "Cut inside the beam. The bright tracks bend away. A heavy black grain hangs there.",
      "The two tones hit together.","The collisions made superheavy particles."),
 Shot("04",98,"Beam off",
      "Lock the frame on the tracking display. The hit count drops to zero. Mass keeps rising. Both probes fall towards the same point.",
      "The counter stops. The pitch keeps climbing.","BEAM OFF"),
 Shot("05",52,"The other sky",
      "Open out to a second star. Cyan gas arrives through the gap. Follow it to the speck pulling pink gas off our Sun.",
      "A low rumble builds beneath the four notes.","They pulled in matter from other worlds."),
 Shot("06A",21,"The first thread",
      "Pull back. A flare hooks into the speck. Keep both bodies in frame.",
      "The low drums start."),
 Shot("06B",78,"Occultation",
      "The Sun draws in on itself as the black circle spreads across its face.",
      "The drums get closer together."),
 Shot("07",38,"The black sun",
      "Settle on the dark centre. The halo is still feeding. Match its rim to the single live bulb on a switchboard.",
      "One glassy note hangs in the gap before the phone rings.","17 NOV 1980   /   02:10"),
 Shot("08",39,"Eli Venn",
      "At North Relay, a lamp lights beside Eli's own extension. Hold on the reflection in his eye before cutting closer.",
      "A double ring, a pause, then a second pair.","NORTH RELAY   /   EXT 09"),
 Shot("09",81,"His own number",
      "Fill the frame with his eye. The incoming line reads E. Venn, extension 09. Print the warning in two beats.",
      "Only line noise and those four notes. The words stay on the page.","Get everyone off the ground floor. You've got eight minutes."),
 Shot("10",29,"The whole landing",
      "Eli leans on every doorbell at once, the way he did as a boy.",
      "Seven buzzers overlap."),
 Shot("11",53,"The knot",
      "Stay level with nine-year-old Mara. Eli knots her belt to the television aerial before he goes back for Mum.",
      "Hard rain. Cloth pulls tight. Keep the melody small."),
 Shot("12",36,"One minute left",
      "His wet hand reaches for the headset. The lamp on his own line is still lit.",
      "Seven knocks on the tape.","02:17"),
 Shot("13",50,"The first burst",
      "Return to the ring. Gas outside the black hole throws off another shower of heavy particles. Follow one grain towards camera.",
      "The synth opens up. Short, falling whistles cross the stereo field.","The black hole spat the particles back out."),
 Shot("14A",83,"First light",
      "Light sweeps over Earth. A second later the heavier tracks arrive. Tears open on both sides of the planet.",
      "A chime breaks into a rattle.","02:18"),
 Shot("14B",115,"One of hundreds",
      "Dive over the Atlantic. Centre one opening over Britain. Keep its tilt for the cut.",
      "Drop the bass an octave."),
 Shot("15A",21,"Dredge Road",
      "Look down from the flats. A single grain crosses the rain towards the rails.",
      "Rain replaces the rushing air.","DREDGE ROAD   /   KESTREL"),
 Shot("15B",85,"Daylight underfoot",
      "The cut runs along the rails. Show a clean sheet drying in sunshine in the city below.",
      "The road cracks from side to side."),
 Shot("16",22,"The blue tram",
      "Let the tram climb out of daylight, then cut to its headlamp at the same angle. The pole catches the overhead wire.",
      "The bell rings twice. Wheels hammer the joints in the rails."),
 Shot("17",23,"Look back",
      "At window height the carriage passes left. Every face turns right. Stay with the woman at the glass. Never show what she sees.",
      "The motor falls away. Leave a little air."),
 Shot("18",18,"A different sea",
      "Cut to the rails. Water comes up from below and lifts the parked car. Follow the white sheet to the overhead line.",
      "A wall of noise, then the dull weight of water."),
 Shot("19",12,"Under",
      "One second of black separates the flood from the city that survived it.",
      "Silence."),
 Shot("20",61,"The high street",
      "Return to the same terraces, three floors higher. Follow the pink tubes to the pump pipes in the water. The sky has gone black at the centre.",
      "The phone melody comes back over a hard bass line and gated drums.","KESTREL   /   NOV 1991     ELEVEN YEARS LATER"),
 Shot("21",115,"Mara Venn",
      "Reverse Eli's angle. Mara is twenty. A strip of her old belt is tied round the receiver. The caller has waited a minute. She has waited eleven years.",
      "The same double ring. Let the beat fall out.","Mara? Why'd you leave me on hold?"),
 Shot("22",45,"Dead air",
      "Switch to the player's side of the counter. Mara pushes over her savings. In the lid is a photograph of Eli in his work headphones.",
      "Tin on steel. A handful of coins.","140 CR   /   Bring me my brother's tape."),
 Shot("23",39,"Title",
      "Hold the name over the ring. Fade to the safehouse. The first job is to get the original recording out of Meridian Exchange.",
      "Four notes, this time in the key of the gameplay trailer.","DEAD CURRENT   /   FIRST LIGHT")]
assert all(a.end==b.start for a,b in zip(shots,shots[1:]))
byId={a.id:a for a in shots}
scenes=[
 ("Perihelion","The experiment","top",["01","02","03"],
  "Keep the flare on the right. The probe fires into the oncoming stream."),
 ("The missing mass","Tracking room","double",["04","05"],""),
 ("02:10","Solar collapse","bottom",["06A","06B","07"],
  "The time at the Sun is reconstructed later. The lab gets no advance warning."),
 ("The first ring","North Relay","double",["08","09"],""),
 ("Seven minutes","The flats","strips",["10","11","12"],""),
 ("First light","The particle shower","top",["13","14A","14B"],
  "Repeat the black centre and the bright rim at every scale, right down to the street."),
 ("The Rip","Dredge Road","bottom",["15A","15B","16"],
  "The street is still wet and dark. All the sunshine comes from the opening."),
 ("The last window","The flood","flood",["17","18","19"],""),
 ("Eleven years","Kestrel in 1991","double",["20","21"],""),
 ("The offer","First contract","double",["22","23"],"")
]
assert [i for _,_,_,keys,_ in scenes for i in keys]==[a.id for a in shots]
index=dict(rate=24,opening=[a.meta() for a in shots],rip=short,
           chapters=[dict(title=name,start=byId[keys[0]].start) for name,_,_,keys,_ in scenes])
(WORK/'v1-boards.js').write_text(
    '// Generated by tools/reel/first-light/board.py\nwindow.FirstLight = '+json.dumps(index,indent=2)+';\n')

args=[str(WORK/'print'),'1584','cleanproof',str(TEMP)+'/']
for a in shots:
    if a.key!='silence':
        args.extend([a.key,str(a.frame)])
subprocess.run(args,check=True)
