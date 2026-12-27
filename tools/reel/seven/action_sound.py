"""Conform the Channel Seven instrumental and native creature calls to the moving cut."""
import subprocess
import wave
import numpy as np
from edit_angles import FF, ROOT, WORK, FILMS, MIX, markers

TITLE = 'Throughborn'
HZ = 48000
STEP = HZ // 30
SIZE = FILMS[TITLE][0] * STEP
TIME = np.arange(SIZE) / STEP
CUES = markers(TITLE)
rng = np.random.default_rng(20261221)
effects = np.zeros((SIZE, 2))
duck = np.ones(SIZE)


def load_score():
    # MP4 stores an edit list for the AAC encoder delay. Trim trailing frame
    # padding only, preserving sample zero and the edit's precise duration.
    samples = subprocess.check_output([
        FF, '-nostdin', '-v', 'error', '-xerror', '-i', ROOT/'captures/audio/Channel-Seven.m4a',
        '-f', 's16le', '-ac', '2', '-ar', str(HZ), '-',
    ])
    if not SIZE * 4 <= len(samples) < (SIZE + 1024) * 4:
        raise ValueError('Expected the 30-second stereo Channel Seven print')
    return np.frombuffer(samples, '<i2', count=2 * SIZE).reshape(SIZE, 2)/32768.


def write(part, audio):
    if audio.shape != (SIZE, 2) or not np.isfinite(audio).all() or abs(audio).max()>=1:
        raise ValueError(f'Invalid {part} print')
    with wave.open(str(MIX/f'{TITLE}-{part}.wav'), 'wb') as wav:
        wav.setparams((2, 2, HZ, SIZE, 'NONE', ''))
        wav.writeframes(np.rint(audio*32766).astype('<i2').tobytes())


def band(x, low, high):
    f = np.fft.rfftfreq(len(x), 1/HZ)
    k = 1/np.sqrt((1+(f/high)**6)*(1+(low/(f+.2))**6))
    return np.fft.irfft(np.fft.rfft(x)*k, len(x))


def layer(f, x, level, pan=0):
    pos = round(f * STEP)
    lo, hi = max(-pos, 0), min(SIZE-pos, len(x))
    if hi<=lo:
        return
    effects[pos+lo:pos+hi] += level * x[lo:hi,None] * np.sqrt([1-pan, 1+pan])


def clip(name, f, level, pan=0, speed=1):
    raw = np.fromfile(WORK/'samples'/(name+'.f32'), '<f4')
    x = np.interp(np.arange(0, len(raw)-1, speed), np.arange(len(raw)), raw)
    x = band(x, 43, 12200)
    x = np.tanh(1.46*x/(np.quantile(np.abs(x), .999)+1e-8))
    t = np.arange(len(x))/HZ
    layer(f, x*np.minimum(1, t/.0013)*np.minimum(1, (t[-1]-t)/.047), level, pan)


def space(f, floor=.69, release=9):
    # Let the music recover under the moving titles and between impacts.
    a, b = max(0, (f-5)*STEP), min(SIZE, (f+release)*STEP)
    gain = np.interp(TIME[a:b], [f-5, f-.45, f+2.5, f+release], [1, floor, floor, 1])
    np.minimum(duck[a:b], gain, out=duck[a:b])


def pass_by(f, length, level, pan):
    # Incoming movement starts on the outgoing picture. Let the stereo
    # tail continue across the edit at reduced level on the opposite side.
    n = round(length*STEP)
    u = np.linspace(0, 1, n)
    air = band(rng.normal(size=n), 160, 3600)
    low = np.sin(2*np.pi*(176*u-83*u*u)*n/HZ)
    x = (.5*low+air*1.4)*np.sin(np.pi*u)**2
    layer(f-.65*length, x*(1-u), level, -pan)
    layer(f-.65*length, x*u, level, pan)


def impact(f, tone, level, pan=0):
    t = np.arange(round(.41*HZ))/HZ
    thump = np.sin(2*np.pi*(tone*t+3.62*(1-np.exp(-t/.022))))
    layer(f, thump*np.exp(-t*13)*np.minimum(1,t/.0012), level, pan)
    clip('hit-5', f, level, -pan, .79+tone/265)
    space(f, .61, 11)


def sound_edit():
    # Bag, pull, opening. Carry the Porter's breath under the overhead.
    clip('rustle', 0, .081, -.47)
    clip('visitor-3-0', 4, .125, .07, .83)
    clip('breach', 14, .115, .2, .96)
    pass_by(27, 13, .115, -.67)
    clip('hit-13', 29, .167, -.33, .74)
    clip('visitor-3-1', 36, .129, .28)
    impact(50, 58, .14)
    # Calls lead the picture. Strikes and contact follow the replay sheet.
    for i, subject in enumerate([3,2,1,4,7,9,5]):
        title = CUES[subject,'title']
        strike, hit = CUES[subject,'attack'], CUES[subject,'hit']
        side = .32*(-1)**i
        pass_by(title, 9+i%3*2, .095, side*1.9)
        space(title, .83)
        if subject==9:
            clip('choir-sob-2', title-19, .187, .41, .99)
            clip('choir-wail-1', title+1, .18, -.31, .94)
            clip('choir-wail-3', strike-9, .147, .29, 1.03)
            clip('choir-wail-0', hit+3, .24, -.26, .94)
            clip('choir-wail-2', hit+7, .16, .39)
        else:
            clip(f'visitor-{subject}-2', title-18, .176, side, .942)
            clip(f'visitor-{subject}-3', strike-19, .155, -side, .96)
            clip(f'visitor-{subject}-4', strike, .211, side*.76)
            clip(f'visitor-{subject}-5', hit+1, .11, -side*.7, 1.04)
        pass_by(strike-2, 12, .07, -side*1.75)
        space(strike, .82)
        impact(hit, [47,52,71,43,65,44,56][i], .205, -side*.46)
        clip('hit-14', hit+.7, .085, side, .86+i*.04)
    clip('hit-13', CUES[3,'hit'], .126, .22, .91)
    clip('hit-0', 151, .085, -.11, .84)
    clip('hit-0', 158, .084, .17, .91)
    clip('thunder', CUES[2,'hit']-9, .125, -.08, 1.22)
    pass_by(240, 11, .17, .7)
    clip('hit-12', CUES[2,'hit']+5, .097, .26, .87)
    clip('visitor-4-4', CUES[4,'repeat'], .18, -.24, .94)
    impact(CUES[4,'second'], 46, .153, .15)
    clip('hit-1', CUES[7,'attack'], .16, -.23, 1.29)
    clip('visitor-5-0', 645, .128, .37, 1.12)
    for f in [691,706,715,724,731]:
        clip('rustle', f, .092, .23*(-1)**f, 1.22)
    clip('hit-8', 731, .12, -.41, .79)
    # A rising answer on the seven inserts, then a short intake of air.
    for i, f in enumerate([753,766,779,783,CUES[9,'throw'],813]):
        pass_by(f, 7, .062, .63*(-1)**i)
        clip(['hit-13','hit-5','visitor-4-4','hit-1','hit-8','visitor-5-4'][i],
             f, .154, .3*(-1)**i, .79+i*.076)
    clip('choir-wail-3', 786, .128, -.17, 1.02)
    pass_by(818, 9, .124, -.61)
    last = CUES[0,'title']
    duck[:] *= np.interp(TIME, [last-13,last-7,last-1,last], [1,.14,.09,1])
    impact(last, 46, .205)
    clip('hit-1', last, .149, -.31, .62)
    clip('hit-13', last, .17, .23, .76)


def print_mix():
    MIX.mkdir(parents=True, exist_ok=True)
    sound_edit()
    # Short, staggered early reflections leave space for the synth bass.
    dry = effects.copy()
    for n, level in [(937,.115),(2221,.083),(3691,.072),(5527,.051),(8477,.032)]:
        effects[n:] += dry[:-n,::-1]*level
    music = load_score()*.653*duck[:,None]
    fx = effects*.93
    total = music+fx
    # Share the same smooth peak reduction between both exported stems.
    crest = np.max(abs(total), axis=1)
    gain = np.ones_like(crest)
    high = crest>.61
    gain[high] = (.61+.19*np.tanh((crest[high]-.61)/.19))/crest[high]
    gain *= np.interp(TIME,[0,.09,869,897,900],[0,1,1,.68,0])
    write('Music', music*gain[:,None])
    write('Effects', fx*gain[:,None])
    write('Mix', total*gain[:,None])


if __name__=='__main__':
    print_mix()
