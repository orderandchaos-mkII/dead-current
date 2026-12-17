"""Channel Seven. Original score, drum machine and final dub for Throughborn.
48 kHz stereo. A beat at 144 bpm is exactly ten picture frames at 24 fps.
No production sound from the raids enters the mix. Every sample is selected
individually in samples.cpp. The instrumental print is fully synthetic.
"""
import wave
from pathlib import Path
import numpy as np

work = Path("captures/local/seven")
HZ, F, B = 48000, 2000, 20000
N = F*720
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

kick, snare, hats, fill, pads, bass, sub, seq, solo, stamp, fx, cries = [bus() for _ in range(12)]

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
# Four-beat pickup, seven eight-beat portraits, six-beat chase, six for the logo.
# The kick and saw bass share an envelope so the buckle of each kick clears.
parts=[3,2,1,4,7,9,5]
roots=[30,30,26,26,31,31,29,29,30,30,26,26,31,25,30,30]
squeeze=np.ones(N)
def beat(n,gain=1.):
    put(kick,n,bd,.67*gain)
    t=clock(.185)
    a=round(n*B)
    squeeze[a:a+len(t)]*=contour(t,(0,.36),(.042,.40),(.109,.89),(.18,1))

def back(n,gain=1.):
    put(snare,n,sd,.36*gain,.04,.0032)

beat(0,.94)
reverse(4,.93,.192)
roll(2)
for n in range(4,66):
    if n not in (30,31,50,51,63,65):
        beat(n)
    if n in (11,19,26,35,43,54,59,64):
        beat(n+.5,.66)
    if n%2==1 and n not in (15,25,31,47,51,65):
        back(n,.97 if n%4==1 else .847)
    if n in (14,24,46):
        back(n+.5,.62)
        back(n+1.5,.57)
    if n in (10,14,24,32,39,43,48,56,62):
        back(n+.75,.16)
    if n in (16,30,31,46,50,51,65):
        continue
    for j in range(4):
        openhat=(j==2)
        cymbal(n+j*.25+.004*(j%2),.283 if openhat else .075,
               [.069,.031,.102,.046][j]*(1+rng.normal()*.05),
               [.07,.58,-.23,.16][j])
for n in (4,16,24,32,44,52,60,66):
    cymbal(n,1.74,.139,-.27)
    cymbal(n+.018,1.28,.064,.54)
for n in (18,30,42,50,58,63):
    roll(n)
for j in range(4):
    back(64.75+.25*j,.36+.18*j)
beat(66,1.23)
back(66,.85)

# Main figure. The flattened second keeps slipping back into the tonic.
for bar,root in enumerate(roots):
    b=4+4*bar
    for j in range(16):
        tick=b+j*.25
        if tick>=65.5 or 30<=tick<32 or 50<=tick<52:
            continue
        n=root
        if (bar%2) and j==15:
            n=roots[min(bar+1,len(roots)-1)]-1
        if j==11 and bar in (0,2,4,8,10,12,14):
            n+=7
        if j==14 and bar in (1,5,7,11,13):
            n+=1
        motor(tick,n,j%4 in (0,2),j in (3,6,9,13))
    if b<64:
        shape={30:(0,7,12,15),26:(0,7,12,16),31:(0,7,12,16),29:(0,7,12,16),25:(0,7,12,16)}[root]
        for voice,offset in enumerate(shape):
            length=1.95 if bar%2==0 else 1.23
            brass(b,root+12+offset,length,.143-.009*voice,[-.35,.54,.19,-.7][voice],
                  drop=.038 if bar%2 else 0,open_ms=86 if bar%2 else 48)
    for j in range(8):
        at=b+j*.5
        if at>64.5 or (30<at<32) or (50<at<52):
            continue
        octave=12 if bar>=8 and j in (1,4) else 0
        # Pendulum figure over the changing bass
        motif=[66,73,78,79,78,73,69,67] if not bar%2 else [66,73,78,81,79,78,73,67]
        glass(at,motif[j]+octave,.107 if j%2==0 else .086,(-.34,.38,-.49,.27)[j%4])
for j,n in enumerate([54,66,67,73,67,66,61,55]):
    glass(j*.5,n,.11,-.28+.08*j,.782)
for n in [30,42,49,55,66]:
    brass(0,n,1.9,.123,-.4 if n%2 else .4,.105)
for i,root in enumerate(roots[::2][:7]):
    at=6+i*8
    reverse(at,.334+.083*(i%3),.192)
    snap(at,root+12,.292,-.21 if i%2 else .21)
    brass(at,root+19,.809,.171,.58,.111)
    glass(at,root+48,.112,-.42,.75)

for b,shift in [(6,0),(22,0),(38,12),(54,12)]:
    for start,n,length,slide in [(0,66,1.5,-5),(1.5,67,.49,0),(2,66,1,1),(3,61,1.,3),
                                (4.5,64,.5,0),(5,62,1.,-2),(6,61,1.75,1.5)]:
        if b+start<61:
            cry(b+start,n+shift,length,slide,-.1 if start<3 else .14,.145)
for b in (14,30,46):
    for d,n,l in [(0,69,1.55),(1.5,67,.55),(2,66,.68),(3,61,1.72),(5,62,.54),(5.5,61,.46),(6,55,1.6)]:
        if b==46 and d>=3:continue   # Give the held masks the answer.
        cry(b+d,n,l,1.08,.16,.131)
for j,n in enumerate([66,67,69,72,73,78,79,81,84,85,90]):
    cry(60+.5*j,n,.49,-1.1,.18*(-1)**j,.115)
reverse(66,1.5,.267)
snap(66,42,.31,.16)
for j,n in enumerate([30,42,49,54,61,66,67,78]):
    brass(66,n,2.55,.218 if j<4 else .137,(-.14,.21,-.67,.21,-.59,.46,.71,-.57)[j],
          drop=.061 if j%2 else -.007)
    if j>=4:glass(66+.37*(j-4),n,.15,(-1)**j*.26,.956)
t=clock(2.5)
put(sub,66,sin(tau*sweep(t,note(30),31,.017,-3.4))*exp(-1.23*t)*env(t,.01,.25),.56)

# Sound edit. A scrape before the cut, a different mechanical animal on it.
# No continuous gameplay recordings, so off-camera barks cannot bleed in.
def cue(name,frame,gain,pan=0,speed=1,voice=False,low=57,high=10500):
    path=work/'samples'/(name+'.f32')
    if voice and not path.is_file():
        print('No player take',name)
        return
    x=np.fromfile(path,'<f4').astype(float)
    step=speed*(.5 if voice else 1.)
    x=np.interp(np.arange(0,len(x)-1,step),np.arange(len(x)),x)
    x=soften(x,high,low)
    peak=np.quantile(abs(x),.999)
    if peak<1e-6:
        raise ValueError("Silent cue "+name)
    x=np.tanh(1.33*x/peak)
    t=np.arange(len(x))/HZ
    x*=env(t,.003,min(.052,.19*t[-1]))
    put(cries if voice else fx,frame/10,x,gain,pan)
    if voice:
        put(cries,frame/10,x,gain*.15,-pan-.18,.078)

cue("rustle",1,.22,.22,.84)
cue("hit-7",11,.31,-.14,.68)
cue("hit-13",18,.33,.35,.81)
cue("hit-0",17,.28,-.44,.78)
cue("visitor-3-0",15,.21,.08,.93)
cue("mire-fight-02",7,.54,.02,1,True)
for j,k in enumerate(parts):
    a=40+80*j
    pan=.22 if j%2==0 else -.23
    if k==9:
        # One breath across the empty station, all mouths open together.
        # The cry resolves the interrupted synth phrase into the drum break.
        cue("choir-sob-1",a-5,.126,.35,1.09,high=5300)
        cue("choir-wail-1",a+13,.315,-.22,.982)
        cue("choir-wail-3",a+31,.181,.29,1.03)
    else:
        cue(f"visitor-{k}-2",a-.8,.298,pan,.95)
    cue("hit-8",a+17,.22,-pan,.75+.071*j)
    cue("hit-1",a+20,.315,pan,.63+.103*(j%4))
    if k==9:
        cue("hit-7",a+44,.205,.35,.716)
        cue("hit-1",a+60,.271,-.17,.573)
        cue("rustle",a+60,.244,-.16,.8)
        cue("choir-wail-2",a+66,.403,.064,1.023)
        continue
    cue(f"visitor-{k}-3",a+39,.248,-pan,.99)
    cue(f"visitor-{k}-4",a+{3:51,2:52,1:57,4:57,7:56,5:53}[k],.36,pan,.98)
    at=a+70
    cue("hit-5",at,.285,-pan,.79+.037*j)
    cue("hit-14",at+1,.234,-pan,.91)
    cue(f"visitor-{k}-5",at+.5,.296,-pan,.94)
cue('wire-terror-01',110,.391,.09,.96,True)
cue('hit-12',192,.23,.03,.83)
cue('mire-terror-05',349,.42,.21,1.,True)
cue('hit-7',424,.23,-.36,1.37)
cue('wire-fight-04',491,.427,.085,1.,True)
cue('hit-13',500,.254,-.08,.59)
cue('switch-terror-04',591,.426,.07,.93,True)
for f,k,p in [(601,3,.31),(611,2,-.32),(623,7,.41),(645,5,-.08)]:
    cue(f"visitor-{k}-4",f,.29,p,.87)
    cue("hit-7" if f<640 else "hit-8",f,.27,-p,.81)
cue('hit-7',631,.32,.28,.836)
cue('choir-wail-3',630,.183,.36,1.14)
cue("hit-13",660,.356,.3,.74)
cue("hit-1",660,.316,-.32,.57)
cue("visitor-5-0",664,.137,.55,.77)

# A second sequencer, between sixteenths. Saw through a PWM gate and
# glassy FM operator. It switches octaves as the doors hit black.
electric=bus()
drive=bus()
def volt(b,key,accent,pan):
    t=clock(.187)
    p=note(key)*t
    m=.25*sin(26*b)+.142*exp(-24*t)
    x=saw(.997*p)+.46*saw(1.006*p+.21)
    x+=.54*sin(tau*p+(m+1.9*exp(-t*31))*sin(tau*3.012*p))
    x+=.115*sin(tau*p*4.006)
    gate=env(t,.0017,.014)*exp(-(18 if accent else 29)*t)
    put(electric,b,x*gate,.131 if accent else .093,pan)

def teeth(b,key,d):
    t=clock(d*.41666)
    f=note(key)
    p=f*t+.0026*sin(17*t)
    mod=.077*sin(20*t+b*tau)+.3
    bend=tau*(p*2.02+mod)
    v=sin(p*tau*2+2.02*sin(bend*2+.27*sin(97*t)))
    osc=.63*saw(p*2.004)+.72*saw(p*1.973+mod)
    wave=np.tanh((v*.41+osc+.24*saw(p*3.99))*2.67)
    wave=soften(wave,2190,143)
    pulse=.39+.52*np.minimum(1.,np.mod(t*4.8+.63,1)*2.2)
    put(drive,b,wave*env(t,.015,.04)*pulse,.113,.18)
    put(drive,b,wave*env(t,.015,.04)*pulse,.086,-.39,.008)

for bar,root in enumerate(roots):
    b=4+4*bar
    if b>=64:break
    if b in (28,48):
        teeth(b,root,2)
    else:
        teeth(b,root,3.87)
    for step in range(16):
        time=b+step*.25
        if (29.9<time<32) or (49.9<time<52) or time>=64:continue
        interval=[12,24,19,24,12,19,24,31,12,24,19,24,12,19,27,24][step]
        if step==14 and root!=30:interval=28
        if bar%2==0 and step%4==0:continue
        volt(time,root+interval+12,step in (2,7,10,14),(.45,-.43,.24,-.32)[step%4])

for j in range(7):
    # Three falling digital chirps spin down into the print stop.
    stop=6+8*j
    for n in range(3):
        t=clock(.118)
        hz=1357+142*j
        p=hz*(1-.14*n)*t*(1-.211*t/.118)
        y=sin(tau*p+.67*sin(1.5*tau*p))
        put(electric,stop-.41+n*.168,y*exp(-34*t)*env(t,.0017,.037),.047,.66*(-1)**(j+n))
delay(electric,.15625,.43)
delay(electric,.3125,.24)
delay(seq,.3125,.39)
delay(seq,.625,.19,False)
delay(solo,.211,.261)
delay(solo,.418,.133,False)
delay(pads,.017,.245)
pulse=np.minimum(1,squeeze+.144)[:,None]
synths=air(1.07*pads+1.36*seq+1.55*solo+1.58*electric,1.78,.22)*pulse
rhythm=kick+air(.684*snare+fill,1.04,.147)+.672*hats+air(.896*stamp,1.33,.15)
# Pull the pad and lead back under the seven masks. Leave a low analogue
# pedal under the grab, then let the full sequencer hit with the wings.
bed=contour(np.arange(N)/F,(0,1),(449,1),(454,.69),(461,.81),(485,.82),
            (500,.466),(517,.47),(520,1))[:,None]
instrumental=rhythm+synths*bed+(sub+.95*bass+1.36*drive)*squeeze[:,None]
fx=air(fx,.79,.245,5140,133)
cries=air(cries,1.13,.255,5340,190)
# Short physical tape stop before the end title.
mute=contour(np.arange(N)/F,(0,1),(653,1),(654,.18),(659.84,.14),(660,1))[:,None]
instrumental*=mute
fx*=mute
mix=instrumental.copy()
for f in (8,110,349,491,591):
    duck=contour(np.arange(N)/F,(f-3,1),(f,.67),(f+14,.76),(f+21,1))
    mix*=duck[:,None]

def finish(x):
    x=soften(x,16450,25)
    x*=contour(np.arange(N)/F,(0,0),(.12,1),(696,1),(716,.48),(719.95,0))[:,None]
    x=np.tanh(1.20*x)*.787
    return x

def save(name,y):
    assert np.isfinite(y).all() and len(y)==N
    print(name,'dB peak/rms',np.round(20*np.log10([abs(y).max(),np.sqrt(np.mean(y**2))]),2))
    with wave.open(str(work/(name+'.wav')),'wb') as w:
        w.setparams((2,2,HZ,0,'NONE',''))
        w.writeframes(np.rint(np.clip(y,-1,1)*32766).astype('<i2').tobytes())
    y.astype('<f4').tofile(work/(name+'.f32'))

save('score',finish(instrumental))
save('players',cries)
save('master',finish(mix+fx+.987*cries))
