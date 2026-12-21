"""Canal District / after hours. Original 120 bpm instrumental, stereo at 48 kHz.

The bass generator speaks in 100 ms steps. This track uses 125 ms sixteenths.
All editorial events stay on the source frame clock, including the faster cut.
"""
from functools import lru_cache
from importlib.util import module_from_spec, spec_from_file_location
import json
import struct
import sys

import numpy as np

from track import HERE, ROOT, WORK, TICK, HZ, FPS, SIZES, edit

spec = spec_from_file_location('instruments', HERE.parent/'crossfire'/'score.py')
v = module_from_spec(spec)
spec.loader.exec_module(v)
clock, sine, hz, fade, norm, colour, noise = v.clock, v.sine, v.hz, v.fade, v.norm, v.colour, v.noise
assert HZ == v.HZ
STEP = FPS/8


def bank():
    """Use the same six loop sources that the game plays at street level."""
    out = {}
    with (ROOT/'assets/ambience.dca').open('rb') as src:
        tag, rate, count = struct.unpack('<4sHH', src.read(8))
        assert (tag,rate,count) == (b'DCA1',22050,6)
        for key in ['leaves','draft','lapping','tin roof','compressor','idle']:
            n, = struct.unpack('<I', src.read(4))
            raw = np.frombuffer(src.read(n*2),dtype='<i2').astype(float)/32768
            out[key] = norm(np.interp(np.arange(0,n,rate/HZ), np.arange(n), raw))
        assert not src.read(1)
    return out


@lru_cache(None)
def glass(note, length=.74, bright=1):
    """Soft bell attack with a detuned reed under the tail."""
    t = clock(length)
    sides = []
    for side in (-1,1):
        p = hz(note)*(1+side*.00146)*t + .007*sine(4.3*t+.06*side)
        trem = (.63*np.exp(-11*t)+.035)*sine(2.003*p)
        tone = sine(p+trem*bright) + .165*sine(2.004*p+side*.17)
        tone += .16*v.soft_saw(.5*p + .007*sine(t*4.7))*(1-np.exp(-8*t))
        sides.append(tone*fade(t,.004,length*.58)*np.exp(-1.96*t/length))
    return norm(colour(np.stack(sides,axis=1),124,6290))


@lru_cache(None)
def tape(chord,seconds):
    t = clock(seconds+.46)
    sides = []
    for side in (-1,1):
        z = np.zeros_like(t)
        for i,k in enumerate(chord):
            w = t*hz(k)*(1+.0019*side)+.008*sine(t*5.14+.13*i)
            w += .041*sine(t*.313+.22*i+.07*side)
            z += (.57*v.soft_saw(w+.17*i)+.36*v.soft_saw(w*1.005+.17*side)
                  +.37*sine(w*2.001+.26*i)+.15*sine(w*.5))
        sides.append(np.tanh(.67*z)*fade(t,.16,.6))
    return norm(colour(np.stack(sides,axis=1),127,1790,2))


def gesture(length, rise=True, pencil=False):
    t = clock(length)
    s = t/length
    d = s if rise else 1-s
    if pencil:
        nib = noise(t,1440,4400)*.5+noise(t,570,2160)
        drag = (.45+.16*sine(2.81*t+.07*sine(4*t))+.1*sine(14.1*t))
        x = nib*drag*(1.0+.14*sine(59*t)+.08*sine(9.3*t))
    else:
        pitch = np.cumsum(56+160*d**2)/HZ
        x = (noise(t,85,410)+.38*noise(t,420,2800)+.32*sine(pitch))*d**1.55
    return norm(x*fade(t,min(length*.23,.019),min(length*.16,.086)))


def click(pitch=1, heavy=False):
    t = clock(.20)
    latch = noise(t,900,6640)*np.exp(-285*t)
    latch += .8*noise(t,590,2240)*np.exp(-np.abs(t-.013)*294)
    body = sum(sine(t*hz0*pitch)*np.exp(-d*t)*q for hz0,d,q in
               [(184,63,.79),(479,81,.56),(1142,95,.26),(1783,156,.22)])
    x = .6*latch+body
    if heavy:
        x += (1.56*sine(80*t+.69*(1-np.exp(-165*t)))+.31*noise(t,134,580))*np.exp(-31*t)
    return norm(x*fade(t,.00035,.025))


def neon(length):
    t = clock(length)
    hum = (.62*sine(100*t)+.3*sine(200*t)+.13*sine(300*t)+.08*sine(1200*t))
    hum += .16*noise(t,810,2960)
    hum *= .7+.3*sine(t*5.25)
    x = .38*hum
    for a in (.005,.048,.16,.24,.26):
        x += noise(t,900,7800)*np.exp(-113*np.abs(t-a))*.5
    return norm(x*fade(t,.002,.22))


# C# minor. The upper voices keep ringing through the changes of plan.
HARMONY = [
    (37, (52,56,59,63), (64,71,75,76,68,63)),
    (33, (52,56,59,61), (64,68,71,76,73,71)),
    (40, (51,56,59,66), (68,71,78,80,75,68)),
    (35, (51,54,59,61), (66,71,73,78,75,71)),
    (30, (49,52,57,61), (69,73,76,80,76,73)),
    (32, (51,54,56,59), (68,71,75,78,75,66)),
]
FORM = {
    'wide': [0,0,1,2,3,0,1,2,3,0,4,1,5,3,3,1,2,3,0,1,0,0],
    'tall': [0,0,1,2,3,0,4,1,3,1,0,0],
}


class Mix:
    def __init__(self,cut):
        self.cut = cut
        self.at = edit(cut)
        self.tall = cut == 'tall'
        self.events = []
        self.num = self.at['end']*TICK
        v.rng = np.random.default_rng(44771)
        for item in vars(v).values():
            if hasattr(item,'cache_clear'):
                item.cache_clear()
        self.tex = bank()
        self.plan = {q['id']:q for q in json.loads((WORK/(cut+'.json')).read_text())[3]}
        self.keys,self.pad,self.rhythm,self.bass,self.fx,self.air = [
            np.zeros((self.num,2),dtype=np.float32) for _ in range(6)]
        self.gate = np.ones(self.num,dtype=np.float32)
        self.tx = np.arange(self.num,dtype=float) / TICK

    @staticmethod
    def put(bus,frame,x,amount,pan=0):
        v.add(bus, frame*TICK, x, amount, pan)

    def duck(self,frame,amount=.60,length=.211):
        j = int(round(frame*TICK))
        i,k = max(0,j-180),min(j+round(HZ*length),self.num)
        dt = (np.arange(i,k)-j)/HZ
        self.gate[i:k] *= 1 - amount*v.s(dt,-.0037,0)*v.s(dt,length,.02)

    def sound(self,frame,label,x,amount,pan=0):
        self.events.append((frame,label))
        self.put(self.fx,frame,x,amount,pan)

    def outside(self,key,start,end,level,pan=0,where=.0,tail=.36):
        pos = int(where*HZ)
        m = self.tex[key]
        t = clock((end-start)/FPS)
        clip = m[np.arange(pos,pos+len(t))%len(m)]
        self.put(self.air,start,clip*fade(t,.12,tail),level,pan)
        self.events.append((start,key))

    def rhythm_bar(self,b,base,root,loud,outline):
        kick = [0,8] if outline else ([0,6,10,14] if b%4==3 else [0,6,8])
        if b==0:
            kick=[0]
        if b in (1,2):
            kick = [0,10]
        for j in kick:
            frame=base+j*STEP
            amount = (.78 if j%4==0 else .52)*loud
            self.put(self.rhythm,frame,v.synth_kick(not outline),amount)
            self.duck(frame,amount*.75)
        if b==0:
            return
        for j in [4,12] if not outline else [8]:
            self.put(self.rhythm,base+j*STEP, v.synth_snare(False), (.49 if not outline else .27)*loud)
            if not outline:
                self.put(self.rhythm,base+j*STEP+.23, v.synth_clap(),.145*loud,-.16)
        for j in range((2 if outline else 0),16,4 if outline else 2):
            strong = j%4==2
            opened = not outline and j in (6,14) and b%2
            self.put(self.rhythm,base+j*STEP+(.24 if strong else 0), v.synth_hat('open' if opened else 'closed'),
                     (.155 if strong else .082)*loud, -.26 if j%8==2 else .24)
        if not outline and b%4 in (1,3):
            for j in (3,7,11,15):
                self.put(self.rhythm,base+j*STEP+.26,v.synth_rim(),.042*loud,(-1)**(j//4)*.31)
        cells = [(0,6,0),(7,2,12),(10,4,0)] if outline else [
            (0,2.9,0),(3,1.9,0),(6,1.5,12),(8,1.6,0),(10,2.1,7),(13,1.3,12),(14.6,1.35,0)]
        for j,d,k in cells:
            accent=j in (0,8)
            sub,attack=v.synth_motor(root+k,d*1.25,accent,0 if outline else 1)
            self.put(self.bass,base+j*STEP,sub,.315*loud)
            self.put(self.bass,base+j*STEP,attack,(.25 if accent else .19)*loud)

    def music(self):
        form=FORM[self.cut]
        assert self.num==len(form)*HZ*2
        down = self.at['dive']
        close = self.at['close']
        self.put(self.pad,0,v.synth_sub_drop(37,1.83),.38)
        self.put(self.pad,0,v.synth_horn(49,1.39),.114)
        for j,n in enumerate([76,75,71,68]):
            self.put(self.keys, (0,7.5,11.25,22.5)[j],glass(n,1.24),.165,.24-.17*j)
        for i,index in enumerate(form):
            base=i*60
            root,chord,motif=HARMONY[index]
            if base>=close:
                break
            lifted = (base>=down)
            outline = i<3 or (down-60<=base<down)
            loud = .77 if outline else 1.08 if lifted else .97
            self.put(self.pad,base,tape(chord,1.91),.225 if lifted else .184)
            self.rhythm_bar(i,base,root,loud,outline)
            if i==0:
                continue
            if i%4==3 or abs(base-down)<29:
                self.put(self.rhythm,base,v.synth_hat('crash'),.16*loud,-.21)
            # The five-note figure is assembled from the pitches of the
            # opening sign. The bass answers it before the snare lands.
            if outline:
                beats = [(0,0),(6,1),(12,2)] if i==1 else [(0,1),(3,2),(8,3),(11,1),(14,0)]
            elif i%2==0:
                beats = [(0,0),(3,1),(6,2),(8,3),(10,4),(13,1)]
            else:
                beats = [(0,1),(4,2),(7,3),(11,4),(14,5)]
            for j,n in beats:
                pan=.33*np.cos(j*.411+base)
                self.put(self.keys,base+j*STEP,glass(motif[n],.64,1.15 if lifted else .8),
                         (.119 if j else .157)*loud,pan)
            if not outline:
                for j in range(1,16,2):
                    note=chord[(j//2+(1 if i%2 else 2))%4]+12
                    self.put(self.keys,base+j*STEP+.1,v.synth_pendulum(note,.24),.045*loud,.42 if j%4==3 else -.42)
            if lifted:
                for j,n,d in [(0,2,6),(6,3,3),(10,4,5)]:
                    self.put(self.keys,base+j*STEP,v.synth_cry_lead(motif[n]-12,d*1.25,grit=.36),.106,.02)
        for point in [self.at['shops'],down,close]:
            self.put(self.pad,point-30,v.synth_riser(.986),.129)
            for j,n in enumerate((54,52,49)):
                self.put(self.rhythm,point-(3-j)*STEP, v.synth_tom(n),.107+.055*j, .3*j-.3)
        # The sign takes power and the arrangement opens up to street sound.
        for pt in [down,close]:
            dip = .81*v.s(self.tx,pt-10,pt-2)*v.s(self.tx,pt+.2,pt-1.5)
            for bus in (self.rhythm,self.keys,self.bass):
                bus *= (1-dip)[:,None]
        self.put(self.rhythm,close,v.synth_kick(True),.73)
        self.put(self.rhythm,close,v.synth_hat('crash'),.22)
        self.put(self.bass,close,v.synth_sub_drop(37,2.11),.4)
        self.put(self.pad,close,tape((49,52,56,59,63),1.9 if self.tall else 2.85),.272)
        for j,n in enumerate([68,71,75,76,83,80]):
            self.put(self.keys,close+[0,5.625,7.5,15,22.5,30][j],glass(n,1.84),.132,.33-.12*j)

    def film(self):
        a=self.at
        def when(label,predicate):
            i=a[label]
            end=next(j for j in a.values() if j>i)
            return next(f for f in range(i,end) if predicate(self.plan[f]))

        self.sound(0,'ignition',neon(1.28),.32,.38 if not self.tall else .06)
        self.outside('tin roof',0,a['land']+4,.148,-.27,.68)
        self.outside('compressor',0,a['land'],.127,.45)
        self.outside('draft',0,a['land']+7,.11,-.45,2)
        for i in range(6):
            self.sound(i*1.6,'title draw',click(.86+.1*i),.112,.10*i-.25)
        self.sound(a['land']-11,'slide',gesture(.39),.373,-.22)
        self.sound(a['land']+.15,'grid',click(1.11,True),.345,.19)
        for i,time in enumerate([2.35,3.95,6.8,10.4,13.2,16.,21.0,24.1,28.,33.4,37.]):
            name=['land','land','water','main','roads','roads','curve','shops','houses','yard','ridge'][i]
            if name not in a:
                continue
            frame=when(name,lambda q:q['time']>=time)
            x=[-.48,.48,-.06,.47,.23,-.31,.12,.19,.21,-.32,-.21][i]
            if self.tall:
                x *= .62
            self.sound(frame,name+' commit',click([.82,1.2,1.35,.88,1.,1.21,1.45,1.,.94,.82,1.12][i],True),.472,x)
            self.duck(frame,.3,.134)
            if i>=7:
                # Solve the whole block on the release, not its first corner.
                self.sound(frame-6,'populate',gesture(.205),.212,x)
                self.sound(frame,'masonry', v.synth_tom([47,49,44,52][i-7]),.252,x)
                for k,p in enumerate([1.1,.84,1.43]):
                    self.sound(frame+.97+k*1.37,'lock',click(p),.176,x+.19-.19*k)
                self.outside('idle' if i==7 else 'leaves',frame,frame+24,.12,x,1.3,tail=.4)
            if i>=2:
                start=when(name,lambda q:q['time']>=[0,0,4.6,8.0,10.9,13.7,16.75,21.7,25.7,31.2,35.][i])
                self.sound(start,'pen down',click(1.5),.21,-x)
                self.sound(start,'draw',gesture((frame-start)/FPS,pencil=True),.135,-x*.33)
            if i<3:
                self.sound(frame,'contour',v.synth_pendulum([76,80,71][i],.57),.162,x)
                self.outside('leaves' if i<2 else 'lapping',frame-3,frame+(33 if i<2 else 58),.168,x,.44*i)
        roof=when('section',lambda q:q['roofs_off'])
        self.outside('compressor',a['yard']+14,a['sign']+9,.114,.31,1.02)
        self.outside('tin roof',a['section']-6,roof+11,.21,-.34,.32,tail=.245)
        self.sound(roof-7,'lift',gesture(.23),.27,-.13)
        self.sound(roof,'roof',click(.79,True),.535)
        self.sound(roof+.65,'bay',gesture(.33,False),.238,.14)
        self.sound(a['sign'],'power',neon(1.51),.282,-.12)
        self.sound(a['sign']+7,'grab',click(1.4),.275,-.15)
        for j in range(13):
            phase=(j+.5)/13
            f=when('sign',lambda q:q['time']>=38.9+4*(np.arccos(1-2*phase)/np.pi))
            self.sound(f,'turn',click(.93+.39*phase),.089,.59*(phase-.5))
        self.sound(when('sign',lambda q:q['time']>=42.9),'sign set',click(.87,True),.428,.06)
        if 'check' in a:
            self.sound(a['check']+1,'validate',click(1.13),.346,-.24)
            for i,pitch in enumerate((66,71)):
                self.sound(a['check']+3+i*3.75,'success',glass(pitch,.46),.106,-.22)
        dive=a['dive']
        self.sound(dive-9,'descent',gesture(.322),.43,-.14)
        self.sound(dive,'release',gesture(.644,False),.34,.21)
        self.outside('draft',dive-11,a['lights']+26,.234,-.23)
        self.outside('leaves',dive+12,a['lights']+5,.195,.47,.94)
        self.outside('lapping',dive+22,a['lights']+8,.237,-.37,1.12)
        if 'cross' in a:
            self.outside('idle',a['cross']-15,a['lights']+11,.17,-.44,.7)
        for j in [1,2]:
            frame=when('lights',lambda q:q['light']==j)
            self.sound(frame,'relay '+str(j),click(1.26-j*.17,True),.57,.12-.22*j)
            self.duck(frame,.52,.24)
            self.sound(frame+.7,'ballast',neon(1.39),.33,-.24)
        night=when('lights',lambda q:q['light']==2)
        self.outside('tin roof',night-7,a['close']+5,.202,.45,.74)
        self.outside('compressor',night-3,a['close'],.177,-.54,1.78)
        self.outside('draft',a['close']-17,a['end']-1,.14,.26,2.23,tail=1.08)
        self.outside('lapping',a['close'],a['end']-3,.198,-.42,1.73,tail=.82)
        self.sound(a['close']-7,'card',gesture(.258),.38,-.09)
        self.sound(a['close'],'atlas',click(.92,True),.42,.18)

    def render(self):
        self.music()
        self.film()
        (WORK/(self.cut+'.events')).write_text(''.join(f'{t:.2f}\t{q}\n' for t,q in sorted(self.events)))
        keys=v.dark_delay(self.keys,.375,[.245,.134,.078,.034])
        # Short reflections for the switch and longer tails over water.
        prev=v.N
        try:
            v.N=self.num
            long=v.plate(self.pad*.81+keys*.64+self.air*.43,1.78,3910)
            short=v.plate(self.rhythm*.28+self.fx*.57,.524,3610)
        finally:
            v.N=prev
        # Give the final chord room if the portrait edit cuts mid-bar.
        if self.tall:
            self.rhythm *= (1-.62*v.s(self.tx,self.at['close']+2,self.at['close']+8))[:,None]
            self.bass *= (1-.62*v.s(self.tx,self.at['close']+2,self.at['close']+8))[:,None]
        gate=self.gate[:,None]
        music=self.pad*(.68+.32*gate)+self.bass*gate+keys+.31*long+.28*short+self.rhythm
        opening=v.s(self.tx,self.at['land']-4,self.at['land']+2)
        music*= (.8+.2*opening[:,None])
        # Listen down at the canal for a bar. Hold back the rhythm until
        # the first lighting switch, without gating the game recordings.
        d,l=self.at['dive'],self.at['lights']
        low=d+(18 if self.tall else 44)
        high=l+(1 if self.tall else 7)
        air=(v.s(self.tx,low,low+16)*v.s(self.tx,high,high-10))[:,None]
        music -= air*(.5*self.rhythm+.26*keys+.27*self.bass)
        score=music + 1.08*self.fx + (1.0+.53*air)*self.air
        score *= (v.s(self.tx,0,.14)*v.s(self.tx,self.at['end']-.02,self.at['end']-26))[:,None]
        return score


def print_mix(source):
    # Bass stays centred. Soft clipping is in parallel with the clean bus.
    p = colour(source,25,16100)
    mid = (p[:,0]+p[:,1])*.5
    side = colour((p[:,0]-p[:,1])*.5,126,16050)
    x = np.stack([mid+side,mid-side],axis=1)
    x *= .178/np.sqrt(np.mean(x*x))
    x = .74*x + .26*.54*np.tanh(2.13*x)
    # Propagate gain reduction backwards 20ms, then release over 160 ms.
    peaks=np.max(abs(x).reshape(-1,96,2),axis=(1,2))
    limit=np.minimum(1., .768/np.maximum(peaks,1.e-6))
    for j in range(len(limit)-2,-1,-1):
        limit[j]=min(limit[j],limit[j+1]+.064)
    for j in range(1,len(limit)):
        limit[j]=min(limit[j],limit[j-1]+.012)
    smooth=np.minimum(limit,np.minimum(np.r_[limit[0],limit[:-1]],np.r_[limit[1:],limit[-1]]))
    x *= np.interp(np.arange(len(x)),np.arange(len(limit))*96+48,smooth)[:,None]
    assert np.isfinite(x).all() and abs(x).max()<.769
    return x


if __name__ == '__main__':
    for cut in sys.argv[1:] or SIZES:
        print('Scoring',cut,flush=True)
        song=Mix(cut)
        master=print_mix(song.render())
        v.save(WORK/(cut+'.wav'),master)
        print(cut,len(master),len(song.events),'sound cues',flush=True)
