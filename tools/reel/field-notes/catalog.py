"""Editorial inventory shared by the gallery, contact sheets and CSV."""
import json
import re

from photos import CLOTHING, CLOSE, MONSTERS, PATROLS, RUNS, schedule
from record import PACK, WORK

DISTRICTS = ["Switchyard", "Breakwater", "Meridian-Ward", "Highcross", "Blackpine-Works"]
RAIDS = [(1889, 1), (2762, 1), (3199, 3), (772, 2), (5119, 1)]
CLIPS = [
    ("Yard-Approach", 0, 300, 612, 1),
    ("The-Crossing", 0, 4582, 5037, 1),
    ("Dockside-Contact", 1, 1194, 1644, 1),
    ("First-Find", 2, 821, 1115, 1),
    ("Cross-Street", 3, 4336, 4618, 1),
    ("Inside-the-Depot", 4, 3726, 4344, 1),
    ("Clear-Sight", 2, 405, 756, 0),
]
POSTERS = {
    "Promos": [
        ("Four-Seconds", 682, "Gameplay", "Search a district, fight through a patrol and jump through the extraction ring."),
        ("Within-Earshot", 603, "Horrors", "A footstep draws the Listener. The warning calls get closer until the Undertide breaks the road."),
        ("Field-Kit", 635, "Raider customisation", "Build a look in the character editor. See the same mantle under found gear and over the first-person arms."),
    ],
    "Vertical": [
        ("Four-Seconds", 73, "Gameplay", "A raid in fifteen seconds, from first contact to the open ring."),
        ("Within-Earshot", 79, "Horrors", "The Listener, the Choir and an Undertide breach."),
        ("Field-Kit", 243, "Raider customisation", "From bare face to respirator, helmet and pack."),
    ],
    "Textures": [
        ("After-Rain", 450, "Weather", "Six synchronised camera moves. Watch the rain change paving, puddles and reflected light."),
        ("Surface-Layers", 36, "Materials", "Read the three channels of seven texture plates alongside the surfaces they shade."),
        ("Lived-In", 412, "Interiors and signs", "CRT displays, industrial machinery, worn cabinets and wall posters across the five districts."),
        ("Blackpine-Canopy", 470, "Foliage", "Follow the crown silhouettes as the camera passes between the trees, ending at ground level with a weapon."),
    ],
    "Clips": [
        ("Militia-Crossfire", 39, "Faction combat", "Militia engage Hollows and a Kiln Ox. The camera follows the fight without drawing their attention."),
        ("Inside-the-Depot", 71, "Blackpine Works", "A close engagement between loading bays, with the Shrike running low."),
        ("Dockside-Contact", 383, "Breakwater", "A dockside shootout and a reload under the gantry lights."),
        ("Yard-Approach", 210, "Switchyard", "The approach to the first firefight through freight lanes."),
        ("First-Find", 151, "Meridian Ward", "Search a sidearm case, choose an item and leave the room."),
        ("Clear-Sight", 185, "Meridian Ward", "An early firefight replayed with the interface hidden."),
        ("Cross-Street", 109, "Highcross", "The Vesper on a rain-darkened road."),
        ("The-Crossing", 330, "Switchyard", "Charge the portal, clear the ring and see the raid report."),
        ("Fitting-Room", 307, "Character editor", "Try on a mask, change your outerwear and inspect the equipment slots."),
        ("Undertide", 118, "Horror encounter", "The breach opens on a Highcross crossing. The Undertide lunges and catches the camera."),
    ]
}
DISTRICT_NOTES = [
    "Freight lanes, pump controls and the loading crane beneath the black sun.",
    "Cold stores, fish counters and warehouse fronts along the quay.",
    "An arcade, a chapel and the rooms above the shop fronts.",
    "Look up from flooded pavements to the bridges between towers.",
    "From the forest perimeter to the mill, cold furnace and barracks."
]
HEROES = {
    "Porter":"Lost Property Man", "Hart":"Relay Hart", "Moth":"Transformer Moth",
    "Bell":"Night Bell", "Negative":"The Negative", "Collector":"Toll Collector",
    "Operator":"Night Operator", "Listener":"The Listener", "Kiln":"Kiln Ox",
    "Choir":"The Choir", "Undertide":"The Undertide", "Arc-Light":"Rasp at the arcade",
    "Prism":"Halo at the arcade", "Toxic":"Venin at the checkpoint",
    "Rush":"Rasp in flight", "Discharge":"Plasma discharge",
    "Block-03":"Block 03", "On-Call":"On call", "Last-Voice":"Last Voice",
    "Circuit-Hood":"Circuit hood", "Lumen-Fire":"Lumen discharge",
    "Four-Seconds":"Ring charging", "Emergency":"Extraction pad", "Under-Eclipse":"Under the eclipse",
    "Crossfire":"Crossfire at Highcross", "Firing":"Checkpoint firefight",
    "Web-Rig":"Web rig", "Weave-Vest":"Weave armour", "Cable-Wraps":"Cable wraps",
    "Sidearm-Case":"Patrol sidearm case", "Search":"Cold-store shelves",
    "Gantry-Fight":"Fight at the gantry", "Kiln-Ox-Ambush":"Kiln Ox ambush",
    "Mantle":"Relay mantle", "Signal-Aerial":"Signal aerial", "Courier-Pack":"Courier pack",
    "Full-Kit":"Full kit", "Shell-Helmet":"Shell helmet", "Smelter":"Smelter in a storm",
}


def words(s):
    return s.replace("-", " ")


def location_id(sheet, frame):
    for row in schedule(sheet):
        if frame < int(row[2]):
            return int(row[1])
        frame -= int(row[2])
    raise ValueError(frame)


def district(i):
    return words(DISTRICTS[i])


def as_time(frame, precise=False):
    minutes, seconds = divmod(frame//30,60)
    return f"{minutes:02}:{seconds:02}"+(f":{frame%30:02}" if precise else "")


def photos():
    result=[]
    def add(section, name, area, mode, source, frame=""):
        file=f"Screenshots/{section}/{name}.png"
        ordinal=len(result)+1
        result.append(dict(id=f"S{ordinal:02}",title=HEROES.get(name,words(name).capitalize()),
                           section=section,area=district(area),mode=mode,source=source,frame=frame,
                           file=file,thumb=f"Guide/Previews/{name}.webp",width=2560,height=1440,
                           bytes=(PACK/file).stat().st_size))
    for row in schedule("Places"):
        add("Places",row[0],int(row[1]),"Environment","Places")
    for i,picks in enumerate(RUNS):
        for frame,name in picks.items():
            add("Raids",name,i,"Raid with HUD",DISTRICTS[i],frame)
    for section,picks,sheet,mode in [
            ("Horrors",MONSTERS,"Encounters","Directed encounter"),
            ("Horrors",CLOSE,"Incidents","Directed encounter"),
            ("Skirmishes",PATROLS,"Incidents","AI skirmish"),
            ("Raider",CLOTHING,"Raider","Equipment study")]:
        for frame,name in picks.items():
            add(section,name,location_id(sheet,frame),mode,sheet,frame)
    paths={it["file"] for it in result}
    if paths!={p.relative_to(PACK).as_posix() for p in (PACK/"Screenshots").rglob("*.png")}:
        raise ValueError("Photography inventory mismatch")
    if len({it["thumb"] for it in result})!=len(paths):
        raise ValueError("Duplicate photo stem")
    return result


def chapters(i):
    name=DISTRICTS[i]
    log=WORK/"timelogs"/(name+".txt")
    if not log.exists():
        log=WORK/(name+".txt")
    text=log.read_text()
    route=[(0,"Deployment")]
    used=set()
    point=""
    for line in text.splitlines():
        event=re.match(r"^\s*(\d+)\s+(.+?)\s+(-?\d+)\s+-?[\d.]+\s+-?[\d.]+\s+-?[\d.]+\s+\d+\s+\d+$",line)
        if not event:
            continue
        t,key,_=event.groups()
        f=int(t)//2
        if key[:1].isupper():
            point=key
        elif key in ("inspect","picked up"):
            route.append((f,point))
        elif key in ("shot","reload","extract","crossing") and key not in used:
            cue={"shot":"First shots","reload":"First reload","extract":"Route to extraction",
                 "crossing":"Portal crossing"}[key]
            route.append((f,cue))
            used.add(key)
    report=re.search(r"End 1 (\d+)m (\d+) searches (\d+) pickups (\d+) shots (\d+) hits",text)
    if len(route)<7 or not report:
        raise ValueError("Incomplete run "+name)
    metres,_,_,shots,_=report.groups()
    info=f"{metres} m on foot, three searches and {shots} shots fired. From deployment through extraction in one take."
    return [dict(frame=t,text=tag,at=as_time(t)) for t,tag in sorted(route)],info


def movies():
    checks=json.loads((WORK/"probes.json").read_text())
    result=[]
    def add(section,name,frame,category,copy,mode,marks=None):
        key=section+"/"+name
        filename=key+".mp4"
        stats=checks[filename]
        if stats["bytes"]!=(PACK/filename).stat().st_size or stats["peak"]>-.95:
            raise ValueError(f"Recheck {filename}")
        ordinal=len(result)+1
        result.append(dict(id=f"V{ordinal:02}",title=words(name),category=category,section=section,
                           text=copy,mode=mode,poster=frame,file=filename,thumb="Thumbnails/"+key+".jpg",
                           duration=as_time(stats["frames"]+15),chapters=marks or [],**stats))
    for section in ("Promos","Vertical","Districts","Playthroughs","Textures","Clips"):
        if section=="Districts":
            for i,item in enumerate(DISTRICTS):
                add(section,item,[40,33,39,39,48][i],"District reveal",DISTRICT_NOTES[i],"Camera tour")
        elif section=="Playthroughs":
            for i,item in enumerate(DISTRICTS):
                marks,info=chapters(i)
                add(section,item,[1083,1487,331,1425,1878][i],"Full raid",info,"Automated solo raid",marks)
        else:
            for name,at,label,info in POSTERS[section]:
                mode={"Vertical":"Portrait edit","Promos":"Trailer edit","Textures":"Visual study"}.get(section)
                if not mode:
                    mode={"Militia-Crossfire":"AI skirmish","Fitting-Room":"Editor demonstration",
                          "Undertide":"Directed encounter"}.get(name,"Automated solo raid")
                add(section,name,at,label,info,mode)
    if {s["file"] for s in result}!={p.relative_to(PACK).as_posix() for p in PACK.rglob("*.mp4")}:
        raise ValueError("Film inventory mismatch")
    return result


def weather():
    titles=["Freight apron","Cold store","Arcade","Block 03","Market","Checkpoint"]
    out=[]
    for i,entry in enumerate(schedule("Rain")):
        stem="Textures/Comparison/"+entry[0]
        out.append(dict(title=titles[i],area=district(int(entry[1])),
                        dry=stem+"-Dry.png",wet=stem+"-Rain.png",frame=i*180))
    return out
