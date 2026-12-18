"""Upper-storey ironwork. Wall fittings sit against local Z=0."""
from form import Form
from math import cos,sin,tau
from flood import band


def elevation():
    m=Form('balcony','Washday balcony','elevation',
        'Corbels and rails share the same four holes in the wall. One wet towel is still out.',-31,12)
    m.box(0,.594,.659,3.28,.227,1.366,'cast')
    m.box(0,.663,.682,3.357,.082,1.394,'enamel')
    for s in (-1,1):
        x=s*1.532
        m.cut([(0,0),(.244,0),(.482,.298),(.981,.458),(1.17,.591),(0,.591)],s*.964-.192,s*.964+.192,'stone',axis=0,edge='cast')
        m.box(x,.691,.043,.26,1.399,.089,'steel')
        for j in range(5):
            m.box(x,.817,.071+j*.286,.047,1.101,.051,'red')
        for y in (.913,1.906):m.box(x,y,.633,.083,.071,1.234,'rust')
    for j in range(11):
        m.box((j-5)*.253,.817,1.224,.043,1.086,.044,'red')
    for y in (.913,1.906):m.box(0,y,1.224,3.119,.071,.091,'rust')
    with m.part('trim'):
        m.box(-.419,1.142,1.31,.679,.88,.081,'tide')
        m.box(-.419,1.552,1.154,.675,.481,.047,'pine')
        m.box(-.419,1.975,1.247,.682,.059,.193,'tide')
        for i in range(3):
            m.plate(-.419,1.189+i*.316,1.373,.677,.149,'bleached' if i!=1 else 'salmon')
        for i in range(9):m.plate(i*.078-.732,1.031,1.287,.041,.119,'metal')

    m=Form('dormer','Attic light','elevation',
        'Blue tiles lap over the roof pitch. The little round window looks out of the loft.',-31,13)
    m.cut([(-1,0),(1,0),(0,1.985)],-1.783,0,'fuel',edge='teal')
    m.box(0,0,.022,2.154,.168,.221,'enamel')
    for s in (-1,1):
        m.cut([(0,1.906),(s*1.099,.021),(s*1.229,.084),(0,2.232)],-1.867,.187,'enamel',edge='marine')
        for i in range(5):
            t=i/5
            m.rail((s*1.227*(1-t),.102+t*2.151,-1.877),(s*1.227*(1-t),.102+t*2.151,.14),.067,'steel')
    m.rod((0,2.205,-1.884),(0,2.205,.218),.121,'zinc',7)
    band(m,0,.747,.106,.498,.112,.081,['bleached'],16)
    m.rod((0,.747,.009),(0,.747,.068),.413,'glass',16)
    m.box(0,.708,.1,.842,.069,.071,'cast')
    m.box(0,.342,.11,.052,.813,.062,'enamel')

    m=Form('awning','Scalloped blind','elevation',
        'A hand crank folds the two steel arms. The replacement canvas stops short of the last stripe.',-25,13)
    m.box(0,1.239,.091,3.704,.221,.216,'enamel')
    for s in (-1,1):
        x=s*1.667
        m.box(x,0,.04,.204,1.249,.103,'teal')
        for a,b in [((x,.091,.039),(x,.802,1.572)),((x,1.236,.075),(x,.373,.71)),
                    ((x,.373,.071),(x,.946,.807)),((x,.945,.804),(x,.631,1.46))]:
            m.rail(a,b,.058,'steel')
        for y,z in ((.134,.102),(.386,.12),(.373,.71),(.945,.804)):
            m.rod((x-.063,y,z),(x+.063,y,z),.077,'metal',7)
    for i in range(9):
        x=(i-4)*.396
        c='cab' if i%2 else 'bleached'
        m.cut([(.141,1.343),(.141,1.249),(1.678,.613),(1.678,.72)],x-.198,x+.198,c,axis=0)
        m.cut([(x-.198,.712),(x-.198,.499),(x-.147,.416),(x-.073,.352),
               (x+.073,.352),(x+.147,.416),(x+.198,.499),(x+.198,.712)],1.647,1.699,c)
    m.box(0,.54,1.48,3.421,.093,.066,'steel')

    m=Form('bay-window','Corner oriel','elevation',
        'Copper over steel. The angled panes gave the dockers a view up and down the street.',-26,9)
    def ring(w,z,y):
        return [(-w,y,0),(-w*.491,y,z),(w*.491,y,z),(w,y,0)]
    for y,w,z,h,c in ((.448,1.32,1.076,.127,'enamel'),(.574,1.277,1.012,.484,'pine'),
                        (1.064,1.33,1.116,.121,'metal'),(1.168,1.25,1.017,1.678,'glass'),
                        (2.841,1.279,1.075,.182,'teal')):
        m.cut([(i,j) for i,_,j in ring(w,z,y)],y,y+h,c,axis=1)
    roof=ring(1.368,1.136,2.991)
    top=ring(.361,.337,3.669)
    for i in range(3):
        m.face([roof[i],roof[i+1],top[i+1],top[i]],'leafglass' if i!=1 else 'fuel',(0,1,0))
        m.rail(roof[i],top[i],.057,'rust')
    m.rail(roof[3],top[3],.057,'rust')
    m.box(0,3.629,.147,.771,.093,.427,'bronze')
    m.rod((0,3.723,.187),(0,4.017,.187),.142,'metal',8,.027)
    for x,y,z in ring(1.287,1.044,0):
        m.box(x,.507,z,.113,2.42,.123,'enamel')
    for x in (-.634,.634):
        m.cut([(0,0),(.186,0),(.424,.235),(.842,.336),(1.01,.461),(0,.467)],x-.092,x+.092,'teal',axis=0)
    m.flat([(-.511,1.486),(.244,2.761),(.443,2.761),(-.511,1.215)],1.039,'pane')

    m=Form('northlight','Weaving shed light','elevation',
        'A row of these ridge windows faces away from the sun. Mint glass survives only in the upper panes.',-28,14)
    m.cut([(-1.881,0),(1.881,0),(1.086,2.274),(.978,2.274)],-3.022,3.022,'steel',axis=0,edge='teal')
    m.cut([(-1.977,.026),(.996,2.246),(1.09,2.359),(.956,2.378),(-2.07,.139)],-3.031,3.031,'marine',axis=0,edge='zinc')
    for i in range(4):
        x=(i-1.5)*1.471
        m.face([(x-.704,.164,1.849),(x+.704,.164,1.849),(x+.704,2.238,1.128),(x-.704,2.238,1.128)],
               'jade' if i==1 else 'leafglass',(0,.33,1))
    for i in range(5):
        x=(i-2)*1.472
        m.rail((x,.112,1.884),(x,2.276,1.133),.136,'bleached')
    m.box(0,.024,1.882,6.146,.227,.163,'enamel')
    m.box(0,2.207,1.086,6.146,.203,.254,'enamel')

    m=Form('roof-tank','Header tank','elevation',
        'Four spread feet sit over the workshop columns. The feed curls over the lip of the catch tray.',-22,9)
    for s in (-1,1):
        for t in (-1,1):
            x,z=s*1.297,t*1.267
            m.box(x,0,z,.511,.142,.536,'zinc')
            m.rail((x,.14,z),(x*.728,2.446,z*.728),.248,'teal')
            m.rail((x,.341,z),(x*-.717,2.365,z*.728),.136,'steel')
    m.rod((0,2.236,0),(0,2.394,0),1.873,'steel',14)
    m.rod((0,2.395,0),(0,4.723,0),1.752,'brick',14)
    for y in (2.45,3.374,4.326):
        m.rod((0,y,0),(0,y+.083,0),1.794,'metal',14)
    m.rod((0,4.689,0),(0,5.642,0),2.053,'steel',14,.289)
    m.rod((0,5.619,0),(0,5.978,0),.262,'red',8)
    for j in range(14):
        a=tau*j/14
        m.rail((2.039*cos(a),4.695,2.039*sin(a)),(.283*cos(a),5.641,.283*sin(a)),.047,'zinc')
    m.chain([(1.587,3.018,.398),(2.193,3.018,.398),(2.358,2.851,.398),
             (2.358,1.429,.398),(2.262,1.223,.398),(1.287,1.223,.398),(1.287,.007,.398)],.121,'zinc',7)
    for y in (1.548,2.647):
        m.rod((2.357,y,.398),(2.357,y+.106,.398),.16,'metal',8)
