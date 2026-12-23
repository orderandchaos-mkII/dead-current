"""Seven Warnings. The Channel Seven instruments, recut for 30 fps.
The film and the mixer share one cue sheet. All sounds are either generated
here or isolated 48 kHz mono effects rendered by the game sampler.
"""
import sys
import wave
from pathlib import Path
import numpy as np

work = Path("captures/local/throughborn")
cut = sys.argv[1]
if cut == "escape":
    frames, title, lineup = 360, 312, []
elif cut == "hart":
    work=work/'cameras'
    frames, title, lineup = 180, 132, [(2,12,60,73,96,-1,132)]
elif cut in ("blackout","lights"):
    from edit_angles import FILMS, markers
    work=work/'cameras'
    film="Lights-Out" if cut=="lights" else "Blackout"
    frames=FILMS[film][0]
    cues=markers(film)
    title=cues[8 if cut=="lights" else 6,'title']
    encounters=([(5,0,22,84),(4,84,116,192)] if cut=="lights" else
                [(5,0,16,60),(1,60,78,120),(4,120,141,180),(7,180,203,240),(2,240,252,300)])
    lineup=[(k,start,gate,cues[k,'attack'],cues[k,'hit'],-1,end)
            for k,start,gate,end in encounters]
elif cut == "square":
    frames, title, lineup = 600, 564, []
else:
    cues = [list(map(int, row.split())) for row in (work / (cut+".cues")).read_text().splitlines()]
    (frames, title), *lineup = cues

HZ, F = 48000, 1600
B, N = 12*F, frames*F
rng = np.random.default_rng(867144)
sin, exp, tau = np.sin, np.exp, 2*np.pi

def bus():
    return np.zeros((N,2))

def clock(s):
    return np.arange(round(s*HZ))/HZ

def note(key):
    return 440*2**((key-69)/12)

def env(t, attack=.003, release=.009):
    return np.minimum(1,t/attack)*np.minimum(1,(t[-1]-t)/release)

def contour(t, *points):
    x,y = zip(*points)
    return np.interp(t,x,y)

def put(track, beat, sound, gain=1, pan=0., time=0):
    pos = round(B*beat+HZ*time)
    n = min(len(sound),N-pos)
    a = max(0,-pos)
    if a>=n:
        return
    left = np.array([np.sqrt(1-pan),np.sqrt(1+pan)])
    if sound.ndim == 1:
        sound=sound[:,None]
    track[pos+a:pos+n]+=gain*sound[a:n]*left

def noise(t,low,high):
    x = rng.normal(size=len(t))
    f = np.fft.rfftfreq(len(t),1/HZ)
    k = 1/np.sqrt((1+(low/(1.+f))**6)*(1+(f/high)**8))
    x = np.fft.irfft(np.fft.rfft(x)*k,len(t))
    return x/(np.std(x)+1e-9)

def delay(track, seconds, gain, stereo=True):
    a = round(HZ*seconds)
    source = track[:,::-1] if stereo else track
    track[a:]+=source[:-a]*gain

def sweep(t,hz,spread,width,speed):
    return hz*t + spread*width*(1-exp(-t/width)) + speed*t*t

def soften(x,hi=9000,lo=35):
    f=np.fft.rfftfreq(len(x),1/HZ)
    k = 1/np.sqrt((1+(f/hi)**6)*(1+(lo/(f+.2))**6))
    y=np.fft.irfft(np.fft.rfft(x,axis=0)*(k[:,None] if x.ndim==2 else k),len(x),axis=0)
    return y

def air(track,seconds,wet,brightness=4600,low=230):
    # A gated plate. Decorrelated early reflections, no smeared bass.
    n = 1 << (len(track)+round(seconds*HZ)).bit_length()
    t = clock(seconds)
    out=np.zeros_like(track)
    m=(track+track[:,::-1]*.29)/1.1
    for ch in range(2):
        body=exp(-5.62*t/seconds)*np.minimum(1,t/.034)
        ir=body*noise(t,low,brightness)
        ir/=np.linalg.norm(ir)
        ir[:876]=0
        out[:,ch]=np.fft.irfft(np.fft.rfft(m[:,ch],n)*np.fft.rfft(ir,n),n)[:N]
    return track+out*wet

kick, snare, hats, fill, pads, bass, sub, seq, solo, stamp, fx = [bus() for _ in range(11)]

def thud():
    t=clock(.385)
    a=sin(tau*(sweep(t,47.2,113,.03,-4.7)+.91*(1-exp(-t/.0022))))
    x=a*exp(-9.4*t)+.32*a**3*exp(-22*t)
    x+=.19*noise(t,1600,6700)*exp(-134*t)+.18*sin(tau*94*t)*exp(-60*t)
    return np.tanh(2.28*x)*env(t,.00043,.072)*exp(-2.39*t)

def crack():
    t=clock(.445)
    f=sweep(t,177,128,.011,-14)
    x=.75*sin(f*tau)*exp(-15*t)+.39*sin(1.472*f*tau)*exp(-20*t)
    x+=noise(t,1000,9800)*(.56*exp(-11*t)+.29*exp(-79*t))
    for j in [0,.011,.0185,.03]:
        y=np.maximum(0,t-j)
        x+=.36*noise(t,660,2240)*exp(-47*y)*(t>=j)
    gate=contour(t,(0,0),(.033,.2),(.147,.158),(.209,.102),(.226,0))
    x+=noise(t,380,6800)*gate
    return np.tanh(1.96*x)*env(t,.0005,.065)

def tom(beat, pitch, gain, pan):
    t=clock(.445)
    p=sweep(t,pitch,pitch*.74,.051,-12)
    x=.89*sin(tau*p+.46*sin(tau*2*p)*exp(-22*t))
    x+=.24*noise(t,1580,6350)*exp(-51*t)
    put(fill,beat,np.tanh(x*1.72)*exp(-6.94*t)*env(t,.001,.056),gain,pan)

def cymbal(beat, size, power, pan):
    t=clock(size)
    tone=sum(sin(tau*t*f)*sin(tau*t*g) for f,g in [(7401,1831),(3546,2611),(4421,3107),(6128,1547)])
    y=(noise(t,5270,13900)+.16*tone)*exp(-t*5.6/size)
    put(hats,beat,y*env(t,.0007,.017),power,pan)

def roll(start):
    for j,freq in enumerate([217,190,167,119,92]):
        tom(start+[0,.25,.5,1,1.5][j],freq,.19+.022*j,-.57+.28*j)

# A short resonant pulse with a moving cutoff, over a dry mono fundamental.
def motor(b,key,accent,octave):
    t=clock(.153 if accent else .12)
    hz=note(key)
    p=hz*t + .055*(1-exp(-t/.0019))
    env1=env(t,.002,.041)
    if not octave:
        put(sub,b,sin(tau*p)*env1*(.68+.32*exp(-14*t)),.296 if accent else .227)
    else:
        put(sub,b,sin(tau*p)*env1,.12)
    hz*=2 if octave else 1
    p*=2 if octave else 1
    cut=240+(1825 if accent else 907)*exp(-(16 if accent else 29)*t)
    y=np.zeros_like(t)
    for h in range(1,31):
        a=h*hz/cut
        g=1/(1+a**5)+.42*exp(-18*(a-1)**2)
        osc=sin(tau*p*h)+.74*sin(tau*(p*(h*1.009)+.124*h))
        y+=osc*g/h
    x=np.tanh(y*1.93+.29*sin(4*tau*p))
    x=soften(x,4040,77)*env1*(.43+.63*exp(-16*t))
    put(bass,b,x,.342 if accent else .268)

def saw(p):
    # Softened corners keep the bright notes under the hiss of the hats.
    return np.arctan(6*sin(tau*p)/(1.61+6*(1+np.cos(tau*p))))*1.05

def brass(b,key,duration,gain,pan,drop=0,open_ms=29):
    t=clock(duration)
    hz=note(key)
    p=hz*(t+(.016-.041*exp(-t/.036))*.03+.00046*sin(17.1*t)+.00017*sin(29*t))
    p-=drop*hz*t*(t/duration)**4/5
    gate=env(t,open_ms*.001,min(.31,.4*duration))
    edge=contour(t,(0,.24),(.043,1),(.178,.65),(.44,.31),(1.2,.13))
    x=.39*sin(tau*p+.86*edge*sin(2*tau*p))
    for cents in [-.0097,-.0031,.0049,.011]:
        q=p*(1+cents)+rng.random()
        x+=.3*saw(q)
        x+=.205*edge*saw(2*q)
    put(pads,b,soften(x,3880,113)*gate*(.72+.31*edge),gain,pan)

def glass(b,key,gain,pan,life=.411):
    t=clock(life)
    phase=note(key)*(t+.00034*sin(t*26)+.000026*sin(t*67))
    m=(.35+1.15*exp(-30*t))*sin(2.01*tau*phase)
    x=sin(tau*phase+m)
    x+=.26*sin(tau*phase*2.013+.31*sin(tau*phase*4.99))+.11*sin(tau*phase*4.99)
    put(seq,b,x*env(t,.0017,.061)*exp(-t*6/life),gain,pan)

def cry(b,key,beats,lean,pan,level):
    # Unison portamento lead. A slow bend keeps climbing through each cut.
    t=clock(beats*B/HZ+.121)
    pitch=note(key+lean*exp(-t/.056)+.19*sin(t*32)*np.minimum(1,3*t))
    p=np.cumsum(pitch)/HZ
    x=.37*sin(tau*p+.48*sin(tau*2.003*p))+.28*saw(p*1.008)+.3*saw(p*.988)
    x+=.14*saw(p*2.006+.39)+.22*sin(.5*tau*p)
    put(solo,b,soften(np.tanh(x*1.64),4200,127)*env(t,.016,.134),level,pan)

def reverse(end,length,gain):
    t=clock(length)
    u=t/length
    x=(noise(t,1390,7750)*.41+noise(t,159,1132)*.32)
    x+=.47*sin(tau*(143*t+79*t*u))+.29*saw(178*t+135*t*u)
    put(stamp,end,x*env(t,.01,.005)*u**2,gain,.22,-length)

def snap(b,key,level,pan):
    # Muted low string, tailed by a rising, unstable synth overtone.
    t=clock(.87)
    p=sweep(t,note(key),63,.042,-2.61)
    x=.61*sin(tau*p+.62*sin(tau*p*4))
    x+=.32*saw(p*2)+.3*saw(p*3.011)
    x+=.15*noise(t,800,6700)*exp(-50*t)
    y=soften(np.tanh(2.87*x),2410,98)*exp(-5.1*t)
    put(stamp,b,y*env(t,.0006,.087),level,pan)
    put(stamp,b,y*env(t,.0006,.092),level*.28,-pan,.109)
    ping=sin(tau*sweep(t,950,129,.019,-165)+1.32*sin(tau*1199*t))
    put(stamp,b,ping*env(t,.002,.05)*exp(-6.5*t),.18*level,-pan)

bd=thud()
sd=crack()
squeeze=np.ones(N)
def beat(n,gain=1.):
    put(kick,n,bd,.65*gain)
    a=round(n*B)
    t=clock(.18)
    squeeze[a:a+len(t)]*=contour(t,(0,.34),(.043,.37),(.103,.86),(.178,1))

def back(n,gain=1.):
    put(snare,n,sd,.368*gain,.04,.002)

def cue(name, frame, gain, pan=0, speed=1, high=10600):
    x=np.fromfile(work/'samples'/(name+'.f32'),'<f4').astype(float)
    x=np.interp(np.arange(0,len(x)-1,speed),np.arange(len(x)),x)
    x=soften(x,high,48)
    peak=np.quantile(abs(x),.999)
    if peak<1e-6:
        raise ValueError("Silent cue "+name)
    t=np.arange(len(x))/HZ
    x=np.tanh(1.33*x/peak)*env(t,.0017,min(.052,.19*t[-1]))
    put(fx,frame/12,x,gain,pan)

def chord(b,root,life=1.32,gain=.18):
    for j,interval in enumerate((0,7,12,15 if root==30 else 16)):
        brass(b+.007*j,root+12+interval,life,gain*(1-.079*j),[-.24,.56,.17,-.56][j])

def chase(b,steps,root,alter=0):
    # Alternating octaves run across the cut. Leave the half-beat before
    # the next impact empty so each call has space to decay.
    for step in range(steps):
        t=b+step*.25
        if step%16 in (7,13) or step==steps-1:
            continue
        k=root+([0,7,1,0][alter%4] if step%16==11 else 0)
        motor(t,k,step%4==0,step%8 in (3,6))
        if step%2 and step%8!=3:
            cymbal(t,.186 if step%8==5 else .081,.067 if step%4==1 else .04,.41*(-1)**(step//2))

def motif(b,root,gain,up=False):
    for j,n in enumerate([12,7,15,7,13,12,7]):
        glass(b+.25*j,root+24+n+(12 if up else 0),gain*(1-.041*j),.48*(-1)**j,.53)

def rustle(frame,amount):
    cue("rustle",frame,amount,-.39,.87)
    cue("hit-8",frame+1,.68*amount,.38,1.16)

# The eye, the shutter, the seven mouths. Each cut gets a physical sound.
beat(0,.91)
snap(0,42,.32,-.32)
glass(0,78,.22,.41,1.01)
if cut=="long":
    cue("visitor-2-0",0,.238,-.22,1.08)
    cue("visitor-7-4",12,.262,.29,1.32)
    cue("choir-sob-0",21,.27,-.13,1.08)
    beat(1,.77)
    tom(2,123,.32,.14)
    back(2.5,.57)
    reverse(3,.75,.21)
elif cut in ("short","hart"):
    cue("visitor-2-0",0,.18,-.2,1.24)
    reverse(1,.32,.21)
elif cut in ("blackout","lights"):
    cue("visitor-5-0",0,.241,.19,.89)
    rustle(9,.142)
    reverse(1.3,.286,-.18)
    if cut=="lights":
        for f in (18,24,31,40,53,66):
            rustle(f,.105)
        cue("hit-1",40,.22,-.23,1.32)
        cue("visitor-4-0",78,.23,.29,.83)
        reverse(7,.52,.22)
        chord(12,25,1.58,.138)
        chase(12,14,25,1)
        beat(13,.68)
        back(13,.73)
        beat(cues[4,'second']/12,1.18)
        back(cues[4,'second']/12,.78)
        reverse(16,.59,.24)
elif cut=="square":
    # Three beats per studio performance. Save a beat in each bar for
    # the creature's own sound, building to the rush of the seven masks.
    cast=[int(s.split()[0]) for s in (work/'square.cues').read_text().splitlines()]
    assert sorted(cast)==list(range(15))
    reverse(2,.64,.19)
    cue("choir-sob-3",0,.30,.18,1.22)
    tom(.75,143,.25,.29)
    tom(1.5,115,.28,-.27)
    for j,k in enumerate(cast):
        b=2+3*j
        pan=.30*(-1)**j
        root=[30,30,33,29,30,30,25,26,33,30,33,29,26,25,30][j]
        if k<4:
            pair=(f"hollow-{k}-call",f"hollow-{k}-strike")
        elif k==4:
            pair=("choir-sob-0","choir-wail-2")
        elif k==5:
            pair=("breach","bite")
        else:
            pair=(f"visitor-{k-6}-2",f"visitor-{k-6}-4")
        cue(pair[0],b*12,.33,pan,1.05)
        cue(pair[1],b*12+17,.39,-pan,.97)
        chord(b,root,1.03,.173)
        chase(b,9,root,j)
        if j%3==0:
            motif(b,root,.16,j%2)
            reverse(b+3,.44,.135)
        beat(b,1.1)
        beat(b+1.51,.78)
        snap(b,root+7,.26,pan)
        back(b+1,.82)
        back(b+2,.9)
        tom(b+2.5,106,.22,-pan)
        if j in (2,6,10,13):
            cymbal(b+2,.38,.11,pan)
            cue("hit-5",b*12+24,.22,pan,.94)
        if k==4:
            cue("choir-wail-1",b*12+21,.36,pan,.92)
else:
    # A more spacious counterpoint for the uncut streetlight escape.
    cue("visitor-5-0",2,.31,-.27,.88)
    cue("visitor-5-2",48,.41,-.19,.95)
    cue("visitor-5-1",108,.43,.26,1)
    for f in (55,70,86,101,116,131,145,160):
        rustle(f,.113)
    for j,b in enumerate((0,4,8,12,16,20,24)):
        root=[30,30,26,31,26,25,30][j]
        chord(b,root,1.59,.144)
        motif(b,root,.16,j%2)
        if j<6:
            chase(b,16,root,j)
            for k in (0,1.5,2,3.5):
                beat(b+k,.89 if k in (0,2) else .55)
            back(b+1,.86)
            back(b+3,.76)
        else:
            roll(b)
    for n in (4,7,9,12,16,19.5):
        snap(n,42,.208,-.3)
    reverse(9,.74,.22)
    glass(9,90,.29,.16,1.72)
    cue("hit-1",108,.25,-.24,1.36)
    cue("visitor-5-0",214,.32,.32,.95)
    cue("visitor-5-1",258,.28,-.22,1.21)
    reverse(26,1.04,.21)

keys={2:30,1:26,3:31,4:25,7:30,5:26,9:25}
for j,(k,start,action,attack,hit,release,end) in enumerate(lineup):
    b=start/12
    gate=action/12
    stop=hit/12
    root=keys[k]
    pan=.26*(-1)**j
    tight=cut=="short"
    chord(b,root,1.19 if tight else 1.57)
    snap(b,root+12,.35,pan)
    beat(b)
    cymbal(b,.74,.101,-pan)
    if cut=="blackout":
        # Five beats per encounter. Give each warning the space the
        # melody would normally occupy, then answer it on the off-beat.
        glass(b+.5,root+31,.149,-pan,.82)
        glass(b+1.25,root+24,.128,pan,.68)
    else:
        motif(b+.5,root,.165,j%2)
    chase(b,int(round(4*(stop-b)))-2,root,j)
    for t in np.arange(b+1,stop-.48,1.):
        beat(t,.94)
        if int(round(t-b))%2:
            back(t,.94)
    beat(b+1.75,.54)
    reverse(gate,.442,.155)
    beat(gate+.5,.66)
    if k!=9:
        cue(f"visitor-{k}-2",start+1,.358,pan,.97)
        cue(f"visitor-{k}-3",action-4,.295,-pan,.96)
        cue(f"visitor-{k}-4",attack,.36,pan,.988)
        cue(f"visitor-{k}-5",hit+2,.221,-pan,1.06)
        cue("hit-5",hit,.351,-pan,.81+.033*j)
        cue("hit-14",hit+1,.175,pan,.91)
        if k==4:
            encore=cut in ("blackout","lights")
            cue("visitor-4-4",cues[k,'repeat'] if encore else attack+20,.32,-pan,.91)
            cue("hit-5",cues[k,'second'] if encore else hit+20,.28,-pan,.87)
        if k==2:
            rustle(attack+5,.18)
            if cut=="hart":
                cue("hit-0",2,.086,-.27,.71)
                cue("hit-0",7,.078,.33,.89)
                cue("thunder",86,.166,-.09,1.19,7240)
                cue("hit-8",91,.184,.31,.87)
            elif cut=="blackout":
                cue("hit-0",start+2,.123,.24,.81)
                cue("hit-0",start+8,.111,-.31,.76)
                cue("thunder",hit-10,.254,-.12,1.16,6880)
                cue("hit-8",hit-5,.19,.29,.91)
            cue("hit-12",hit+5,.17,.09,.95)
        if k==3:
            cue("hit-13",hit,.24,.24,.89)
        if k==7:
            cue("hit-1",attack,.25,.24,1.42)
        if k==5:
            cue("hit-8",attack+6,.23,-.25,.83)
        if j%2==0:
            cry(gate+.01,root+36,.71,3,pan,.162)
            cry(gate+.74,root+31,.71,-2,-pan,.16)
        reverse(stop,.357,.23)
        beat(stop,1.11)
        back(stop,.99)
        snap(stop,root+7,.291,-pan)
        tom(stop+.49,155,.23,-pan)
        tom(stop+.75,124,.24,pan)
        if cut!="blackout" or stop+1.5<end/12:
            beat(stop+1,.81)
            tom(stop+1.5,96,.281,-pan)
        reverse(end/12,.243,.17)
    else:
        cue("choir-sob-2",start,.294,.32,1.07)
        cue("choir-wail-1",start+11,.361,-.26,.91)
        cue("choir-wail-3",attack-6,.292,.36,.94)
        cue("hit-5",hit,.367,-.17,.76)
        cue("choir-wail-0",hit+4,.481,-.17,.93)
        cue("choir-wail-2",hit+6,.352,.29,1.04)
        beat(stop,1.22)
        snap(stop,30,.33,-.21)
        t=clock((release-hit)/30)
        rumble=sin(tau*sweep(t,note(30),26,.059,-7.67))*exp(-1.05*t)
        put(sub,stop,rumble*env(t,.012,.084),.45)
        reverse(release/12,.49,.234)
        beat(release/12,1.06)
        back(release/12,.87)
        cue("hit-8",release,.39,.26,.65)
        cue("hit-12",release+14,.363,-.21,.96)

# A common two-note sign-off on the actual logo cut. Let the room ring.
last=title/12
beat(last,1.23)
back(last,.88)
chord(last,30,(frames-title)/30*.91,.214)
snap(last,42,.37,.18)
cymbal(last,1.36,.11,.41)
cue("hit-13",title,.297,-.19,.77)
cue("hit-1",title,.312,.28,.63)
glass(last+.02,78,.22,.21,1.39)
glass(last+.73,73,.21,-.27,1.48)
t=clock((frames-title)/30)
put(sub,last,sin(tau*sweep(t,note(30),46,.021,-3.4))*exp(-1.69*t)*env(t,.002,.15),.61)

delay(seq,.30,.33)
delay(seq,.6,.19,False)
delay(solo,.21,.25)
delay(pads,.019,.232)
synths=air(pads+seq+solo,1.7,.215)
rhythm=kick+air(.743*snare+fill,1.12,.162)+.732*hats+air(.896*stamp,1.23,.155)
music=rhythm+(synths+sub+.97*bass)*squeeze[:,None]
fx=air(fx,.83,.212,5900,168)
mix=music.copy()
for _,start,action,attack,hit,release,end in lineup:
    gain=contour(np.arange(N)/F,(start-2,1),(start+1,.85),(start+15,.93),
                 (action,.85),(attack,.74),(hit+3,.78),(end-1,1))
    mix*=gain[:,None]

def finish(x):
    x=soften(x,16450,27)
    x*=contour(np.arange(N)/F,(0,0),(.12,1),(frames-21,1),(frames-5,.51),(frames-.1,0))[:,None]
    # Leave the quiet wing beats alone. Pull the closer, more densely
    # scored vertical mix down to the same playback level as the long cut.
    return np.tanh(.91*x)*dict(short=.697,square=.675).get(cut,.751)

def save(name,y):
    assert np.isfinite(y).all() and len(y)==N
    print(cut,name,'dB peak/rms',np.round(20*np.log10([abs(y).max(),np.sqrt(np.mean(y**2))]),2))
    with wave.open(str(work/(cut+'-'+name+'.wav')),'wb') as w:
        w.setparams((2,2,HZ,0,'NONE',''))
        w.writeframes(np.rint(np.clip(y,-1,1)*32766).astype('<i2').tobytes())

if cut in ('hart','blackout','lights'):
    # Share the limiter gain so the two timeline tracks sum to the print.
    work=work/'Edit/Audio'
    work.mkdir(exist_ok=True,parents=True)
    bed,sound=soften(mix,16450,27),soften(fx,16450,27)
    envelope=contour(np.arange(N)/F,(0,0),(.12,1),(frames-21,1),(frames-5,.51),(frames-.1,0))[:,None]
    x=(bed+sound)*envelope
    gain=.772*envelope*np.divide(np.tanh(.91*x),x,out=np.full_like(x,.91),where=x!=0)
    cut='Relay-Hart' if cut=='hart' else film
    save('Music',bed*gain)
    save('Effects',sound*gain)
    save('Mix',(bed+sound)*gain)
else:
    save('score',finish(music))
    save('mix',finish(mix+fx))
