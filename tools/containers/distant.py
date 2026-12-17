"""Small in-raid meshes. Keep hinges, handles and solid colour panels intact.

At distance, collapsing the lid and the lining together smears the panel
edge. Build the lining as an inset and rotate it about the real hinge.
"""
from math import cos, sin, pi

from forms import (Shape, case_styles, outline, limp_straps, ink, night, slate,
                   steel, cream, brass, rose, teal, red, tint)


def panel(m,y,w,d,c,x=0,z=0,*,under=False):
    # Under the lid, point the normal into the tray so the panel lights
    # like the full-size lining when rotated into view.
    if under:d=-d
    m.face([(x-w/2,y,z+d/2),(x+w/2,y,z+d/2),
            (x+w/2,y,z-d/2),(x-w/2,y,z-d/2)],c)


def lining(entry):
    """Additional faces that must survive the textured shell's simplifier."""
    m=Shape(entry['size'],True)
    pool=entry['pool']
    if pool=='Duffel':
        limp_straps(m,.624)
        return m.faces
    cut=entry['split']
    freight=pool=='Freight'
    panel(m,cut-.021,.782,.733,slate,under=True)
    panel(m,cut-.037,.713,.623,ink,under=True)
    if pool.startswith('Weapon'):
        m.emblem(cut-.045,w=.134 if pool=='WeaponCrate' else .222)
    for x in (-.275,.275):
        panel(m,cut-.048,.033,.671,'b78756' if freight else slate,x,under=True)
    m.swing(0,(0,cut,-.461),97 if freight else 100)
    if not freight:
        # Fold the three-sided divider into the dark floor.
        for x in ([-.22,.06,.216] if pool=='WeaponCrate' else [-.106]):
            m.face([(x,.159,-.356),(x,.159,.356),(x,.39,.356),(x,.39,-.356)],slate)
            panel(m,.39,.019,.713,steel,x)
    return m.faces


def handle(m,y,w,h,c):
    for x in (-w/2,w/2):m.box(x,y,0,.05,h,.09,c)
    m.box(0,y+h-.001,0,w+.05,.045,.091,c)


def hinged(m,pool):
    cut,c,cap=case_styles[pool]
    produce=pool=='Produce'
    # Keep the lip above a dark open cavity and preserve every major
    # division. No raised label can drift away during mesh collapse.
    m.tray(0,cut,c,.963,.963,.042)
    if produce:
        for y in (.047,.33,.617):
            m.join(outline(0,y,0,1,.992,0),outline(0,y+.215,0,1,.992,0),cream)
        m.stripe(-.454,.015,.156,.508,.811,.72,brass)
        m.stripe(-.344,.395,.301,.512,.169,0,ink)
        m.stripe(-.33,.417,.273,.516,.125,0,cream)
    if pool=='Medic':
        m.stripe(-.118,.204,.236,.487,.088,0,teal)
        m.stripe(-.037,.095,.074,.491,.306,0,teal)
    if pool=='Cash':
        m.stripe(.13,.062,.096,.488,.514,.13,rose)
        m.stripe(.226,.062,.096,.488,.514,.13,'c8e53b')
        m.pipe((0,.315,.47),(0,.315,.528),.071,brass,6)
        m.stripe(-.016,.24,.032,.53,.132,0,ink)
    if pool=='Cooler':
        m.pipe((0,.15,.473),(0,.15,.513),.04,cream,5)
        for x in (-.525,.525):
            for z in (-.269,.269):
                m.face([(.88*x,.623,z),(x,.425,z),(x,.35,z),(.88*x,.542,z)],cream)
            m.face([(x,y,z) for y,z in [(.351,-.269),(.422,-.269),(.422,.269),(.351,.269)]],cream)
    if m.opened and pool in ('Tackle','Medic','Cash'):
        for x in (-.2,.123):m.box(x,.045,0,.021,cut-.087,.839,steel)
        m.box(0,.045,-.09,.86,cut-.1,.023,steel)
    start=len(m.faces)
    top={'Medic':.835,'Tackle':.819,'Cash':.841,'Cooler':.95}.get(pool,.995)
    m.box(0,cut,0,1,top-cut,.998,cap,.053)
    if m.opened:
        panel(m,cut-.016,.846,.826,tint(cap,.62),under=True)
        panel(m,cut-.022,.791,.717,tint(cap,.42),under=True)
    if pool=='Cooler':m.box(0,top,0,.68,.05,.684,cream)
    if pool=='Medic':
        m.join(outline(0,cut,0,1.008,1.012,.057),outline(0,cut+.07,0,1.008,1.012,.057),'139588')
        for x in (-.17,.17):panel(m,top+.003,.092,.17,ink,x)
        handle(m,top,.337,.124,cream)
    if pool=='Cash':
        panel(m,top+.003,.49,.266,night)
        handle(m,top,.34,.116,cream)
    if pool=='Tackle':
        for x in (-.261,0,.261):panel(m,top+.003,.053,.746,'c3f9bb',x)
        for x in (-.17,.17):panel(m,top+.003,.092,.17,ink,x)
        handle(m,top,.34,.14,brass)
    if produce:
        for z in (-.3,-.1,.1,.3):panel(m,top+.007,.964,.015,teal,z=z)
    m.swing(start,(0,cut,-.464))
    if pool in ('Medic','Tackle'):
        for x in ((-.303,.303) if pool=='Medic' else (0,)):
            y=cut-.124 if m.opened else cut
            m.stripe(x-.074,y-.11,.148,.512,.22,0,ink)
            m.stripe(x-.05,y-.08,.10,.516,.16,0,red if pool=='Medic' else rose)


def reliquary(m):
    m.tray(0,.61,night,.95,.95,.025)
    for y in (.086,.552):
        m.join(outline(0,y,0,.992,.989,0),outline(0,y+.06,0,.992,.989,0),brass)
    for x in (-.365,.365):
        m.stripe(x-.026,.08,.052,.495,.48,0,brass)
        m.stripe(x-.026,.08,.052,-.495,.48,0,brass)
    m.face([(-.236,.349,.503),(0,.264,.503),(.236,.349,.503),(0,.448,.503)],cream)
    m.pipe((0,.367,.466),(0,.367,.521),.061,ink,6)
    start=len(m.faces)
    def arch(x,r):
        return [(x,.614+(.362+r)*sin(pi*i/7),(.458+r)*cos(pi*i/7)) for i in range(8)]
    ends=[arch(x,0) for x in (-.472,.472)]
    for side in ends:m.face(side,'292338')
    m.join(*ends,'292338')
    for x in (-.366,0,.366):
        a,b=arch(x-.032,.012),arch(x+.032,.012)
        for j in range(7):m.face([a[j],b[j],b[j+1],a[j+1]],brass)
    m.box(0,.595,0,.974,.039,.961,brass)
    if m.opened:panel(m,.585,.863,.841,night,under=True)
    m.swing(start,(0,.607,-.46),97)
    m.stripe(-.048,.463 if m.opened else .521,.096,.501,.141,0,brass)


def design(entry,opened):
    pool=entry['pool']
    m=Shape(entry['size'],opened)
    if pool in ('Cooler','Medic','Tackle','Cash','Produce'):hinged(m,pool)
    elif pool=='Reliquary':reliquary(m)
    else:return None
    return m.faces
