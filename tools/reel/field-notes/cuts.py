#!/usr/bin/env python3
"""The final frame ranges, at 30 frames per second. Out points are exclusive."""
import argparse
import csv

from edit import Edit, PACK

H, I, K = "@Horrors", "@Incidents", "@Raider"
D, P = "Districts/", "Playthroughs/"


def crossfire():
    e=Edit("Militia-Crossfire", "Clips")
    e.shot(I,528,649).shot(I,672,769).shot(I,960,1019).shot(I,816,951).shot(I,1104,1227)
    return e


def abyss():
    return Edit("Undertide", "Clips").shot(I,288,528)


def field():
    e=Edit("Field-Kit")
    # Match the Relay mantle to the clothing in the following world shot.
    e.label("raider",65,2).shot(K,9,83,2)
    closet="Clips/Fitting-Room"
    e.shot(closet,54,91).shot(closet,102,214).shot(closet,214,338)
    e.shot(closet,340,370).shot(closet,373,422).shot(closet,433,481)
    e.label("look",64).shot(K,480,549)
    e.shot(closet,483,562,-2)
    e.label("load",81)
    # Four passes on the same arc, cut on matching camera coordinates.
    e.shot(K,96,119,2).shot(K,192+23,192+45,2).shot(K,288+45,288+68,2)
    e.shot(K,384+68,480,2)
    e.shot(K,576+2,576+58,2).shot(K,864,913,1)
    e.shot(K,769,814,-2).shot(K,963,1088,-1)
    e.label("end",78).shot(K,683,763)
    return e


def earshot():
    e=Edit("Within-Earshot")
    e.shot(D+"Breakwater",378,443,-5)
    e.label("listener",67).shot(I,0,125)
    e.shot(H,386,465,-1)
    e.label("bell",62,1).shot(H,288,367)
    e.shot(H,101,158,-1).shot(H,864,900).shot(H,1163,1199)
    e.shot(I,157,210).shot(H,202,237)
    e.shot(I,816,847).label("ox",47).shot(H,1248,1301)
    e.shot(H,576,612,-1).shot(H,704,749,-4)
    # Hold the low rumble through the breach, then cut from the jaws to
    # the empty street. No frozen frames or resynthesised monster sounds.
    e.label("tide",64,35).shot(I,325,482)
    e.label("end",86).shot(D+"Meridian-Ward",270,358,-2)
    return e


def four():
    e=Edit("Four-Seconds")
    y,b,m,h,p=[P+name for name in ("Switchyard","Breakwater","Meridian-Ward","Highcross","Blackpine-Works")]
    e.label("four",63,5).shot("@Gate",37,109,0)
    e.shot(D+"Highcross",635,706,-3)
    e.shot(D+"Blackpine-Works",92,154,-1)
    e.shot(p,85,166,3)
    e.shot(m,739,805,2).shot(m,884,978,1).shot(m,991,1057)
    e.shot(b,1161,1233).shot(I,529,591).shot(b,1411,1511,-2)
    e.shot(h,4413,4474).shot(p,3748,3820,-1).shot(p,3858,3924)
    e.shot(I,842,896).shot(H,684,750,-2)
    e.shot(K,779,811,-2).shot(m,494,541).shot(I,981,1017)
    e.shot(y,4150,4244,-1)
    e.shot(y,4658,4729,2).shot(y,4750,4951,3)
    e.label("end",84).shot(D+"Switchyard",540,626,-2)
    return e


def vertical():
    # Dedicated native portrait exposures. Each social film has its own cut.
    ear=Edit("Within-Earshot","Vertical")
    ear.label("v-listener",58).shot("V-Ear",8,113)
    ear.shot("V-Stalk",123,148).shot("V-Ear",163,208)
    ear.shot("V-Wings",2,38).shot("V-Wings",386,425)
    ear.shot("V-Arc",6,36,-2).shot("V-Ear",385,472)
    ear.label("short",80).shot("V-Ear",472,520).shot("V-Ear",1,36,-6)

    kit=Edit("Field-Kit","Vertical")
    closet="V-Closet"
    kit.label("wardrobe",199)
    kit.shot(closet,56,90).shot(closet,102,127).shot(closet,137,162).shot(closet,176,204)
    kit.shot(closet,214,232).shot(closet,249,269).shot(closet,272,291).shot(closet,295,325)
    assert kit.frame==199
    kit.shot("V-Kit",103,118).shot("V-Kit",317,338).shot("V-Kit",437,470)
    kit.shot("V-Kit",491,508).shot("V-Kit",607,633)
    kit.shot("V-Kit",772,797,-2).shot("V-Kit",980,1026)
    kit.label("short",68).shot("V-Kit",693,761,-2)

    game=Edit("Four-Seconds","Vertical")
    game.label("v-four",53,3).shot("V-Escape",200,256,2)
    game.shot("V-Street",0,33,1).shot("V-Factory",24,91)
    game.shot("V-Factory",141,182).shot("V-Arc",113,165,-2)
    game.shot("V-Escape",65,112).shot("V-Escape",233,317,2)
    game.label("short",68).shot("V-Street",264,334,-4)
    assert ear.frame==kit.frame==game.frame==15*30
    return [ear,kit,game]


def films():
    return [crossfire(),abyss(),field(),earshot(),four(),*vertical()]


def sheet():
    dest=PACK/"Guide"
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/"Cut-List.csv").open("w",encoding="utf-8",newline="") as f:
        writer=csv.writer(f, lineterminator="\n")
        writer.writerow(["Section","Film","Timeline in","Timeline out","Source","Source in","Source out","Trim dB"])
        for e in films():
            e.describe(writer)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("only",nargs="*")
    options=parser.parse_args()
    if "sheet" in options:
        sheet()
    for e in films():
        if not options.only or e.name in options.only or e.section in options.only:
            e.export()
