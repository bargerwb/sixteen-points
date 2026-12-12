#!/usr/bin/env python3
"""Sixteen Points / sound negative. Python 3 + NumPy, SciPy and FFmpeg.
Run python3 score.py beside contact.csv to rebuild 48 kHz stereo PCM.
Everything here starts with noise, impulses or oscillators. No recordings.
"""
import io, json, subprocess, wave
from pathlib import Path
import numpy as np
from scipy import signal as s

ROOT = Path(__file__).resolve().parent
SR = 48000
N = 25 * SR
T = np.arange(N) / SR
room = np.zeros((N, 2))
stage = np.zeros_like(room)
resonance = np.zeros_like(room)
rng = np.random.default_rng(243711)
pi = np.pi
u = rng.uniform
white = rng.standard_normal


def clock(d):
    return np.arange(round(d * SR)) / SR


def shape(x, *pairs):
    return np.interp(x, pairs[::2], pairs[1::2])


def ease(x):
    return .5 - .5*np.cos(pi*np.clip(x, 0, 1))


def drift(t, rate):
    """A continuous random function, about unit variance."""
    times = np.arange(0., t[-1]+2/rate, 1/rate)
    return np.interp(t, times, white(len(times)))


def filter_band(x, low, high, n=2):
    return s.sosfilt(s.butter(n, [low, high], 'bandpass', fs=SR, output='sos'), x, axis=0)


def normalize(x):
    return x / (np.mean(x*x)**.5 + 1e-10)


def hiss(t, low, high, n=2):
    return normalize(filter_band(white(len(t)), low, high, n))


def mode(x, freq, q):
    return s.lfilter(*s.iirpeak(freq, q, fs=SR), x)


def place(bus, when, x, pan, vol=1.0):
    """Constant power, with sub-millisecond interaural delay for stationary sources."""
    if bus is not room and when>13.45:
        lo,hi=when,when+1
        for _ in range(18):
            q=(lo+hi)*.5
            a=np.clip((q-13.45)/1.82,0,1)
            if q-a*a*(3-2*a)<when:lo=q
            else:hi=q
        when=(lo+hi)*.5
    for side in [-1, 1]:
        shift = (max(0, -pan * side)*.00057 if np.isscalar(pan) else 0)
        i = round((when + shift)*SR)
        j, n = max(0, -i), min(len(x), N-i)
        if n > j:
            g = np.sqrt(.5*(1+side*pan)) * vol
            bus[i+j:i+n,(side+1)//2] += (x*g)[j:n]


def roomtone():
    """Diffuse weather on the far side of the glass and a few close drips on the sill."""
    for pan in [-.96,.96,0.]:
        low = hiss(T, 54, 190) + .48*hiss(T, 172,520)
        droplets = hiss(T, 680, 3900) * (1 + .18*drift(T,17))
        place(room, 0, (.54*low + .21*droplets + .05*hiss(T,4500,8100)) *
              (1+.13*drift(T, .6)), pan, .014)
    for i in range(1120):
        t = clock(.061)
        f = u(600, 3200)
        drop = np.exp(-t/u(.002,.007)) * (np.sin(2*pi*f*t*(1+9*t))
                + .47*hiss(t,900,4800)) * ease(t/.00055)
        place(room, u(0,25), drop, u(-.97,.97), .009*u(.26, 1.7)**2)
    for when, pan, f in [(1.43,-.66,1550),(3.95,.8,1190),(5.69,-.2,1920),
                         (7.27,.36,2250),(9.88,-.5,1280),(16.85,.58,1250),
                         (19.61,.8,1175),(22.89,-.69,1520)]:
        for dt, amp in [(0,1), (u(.041,.145),.38)]:
            t = clock(.21)
            pane = .63*np.sin(2*pi*f*t*(1+1.8*t)) + .24*np.sin(2*pi*f*2.61*t)
            h = .5*hiss(t, 1530,4910)*np.exp(-t/.006)
            place(room, when+dt, (h + pane*np.exp(-t/.012)) * ease(t/.0011),
                  pan, .041*amp)
            f *= 1.21
    room[:] *= shape(T,0,1,5.2,.84,7.7,1,9.3,.48,10,.65,12,.46,
                    15.8,.28,16.6,.13,17.3,.46,20,.67,21,.5,23,.76,25,.96)[:,None]


def cloth(when, d, pan, vol, freq=1.):
    t = clock(d)
    x = .73*hiss(t, 136*freq, 490*freq)+.39*hiss(t, 630*freq,1350*freq)
    x += .16*hiss(t,1900*freq,4200*freq)*(1+.31*drift(t,91))
    place(stage, when, x*np.sin(pi*t/d)**1.8 * (1+.2*drift(t,22)), pan, vol)


def crease(when, d, pan, vol):
    """Pulses as compressed fibres and then the whole sheet let go."""
    for _ in range(int(d*123)+3):
        t = clock(.033)
        off = u(0,1)
        f = u(1550,5200)
        x = np.exp(-t/u(.0011,.0041))*ease(t/.0003)
        x *= .6*hiss(t,600,6600)+np.sin(2*pi*t*f*(1-4*t))
        place(stage, when+off*d, x, pan+u(-.05,.05), vol*(.1+u()**3)*(1-off)**.7)


def knock(when, pan, vol, hard=0., tune=1.):
    """Wax, hoof and twig all excite the same table. Hardness changes the attack."""
    t = clock(.33)
    wood = np.zeros_like(t)
    for hz, amp, tau in [(106,.29,.063),(181,.5,.038),(299,.34,.033),
                         (488,.39,.021),(741,.24,.019),(989,.22,.011),
                         (1714,.19,.008),(2861,.23,.006),(3860,.15,.005)]:
        f = hz * u(.992,1.008) * tune
        if hz > 900:
            amp *= .4 + 1.7*hard
        wood += u(.73,1.27)*amp*np.sin(2*pi*f*t+u(-.6,.6))*np.exp(-t/tau)
    wood *= ease(t/(.0018-.0015*hard))
    wood += hiss(t, 950,3300+4800*hard)*(.19+.43*hard)*np.exp(-t/.0037)*ease(t/.0004)
    wood += .23*hiss(t, 143,790)*np.exp(-t/.019)*ease(t/.0013)
    place(stage, when, wood, pan, vol)


def contacts():
    file = ROOT/'contact.csv'
    if file.exists():
        t,x,y,p = np.loadtxt(file, skiprows=1, delimiter=',', unpack=True)
        assert np.all(np.diff(t)>0) and len(t)>800 and t[-1]>13.43
        print('Scoring crayon trajectory:',len(t),'rows')
    else:
        print('Timing rehearsal. Rebuild with contact.csv before final mix.')
        t = np.arange(0,24,1/96)
        x = 23*np.sin(13*t) + 59*ease((t-6.36)*2)
        y = 23*np.cos(t*12 + .4*np.sin(21*t))
        p = (.4+.46*abs(np.sin(7*t))) * (np.sin(t*16)<.9)
        p[(t>6.3)&(t<6.86) | (t>9.12)&(t<10.26) | (t>13.44)] = 0
    p = np.clip(p,0,1)
    vx, vy = np.gradient(x,t), np.gradient(y,t)
    v = np.hypot(vx,vy)
    angle_change = (vx*np.roll(vx,1)+vy*np.roll(vy,1))/(v*np.roll(v,1)+.01)
    # Slow down through corners over a few 96 Hz samples. The crayon
    # rebounds into the new stroke just after reversing.
    bends = np.maximum(0,.74-angle_change)
    turn = np.minimum(1,np.convolve(bends, [.18,.58,.79,.41,.16], mode='same'))
    pan = np.clip(x/118,-.66,.66)
    def render(a):
        return np.interp(T,t,a)
    # Sparse grain impulses proportional to distance traveled, broader paper
    # hiss at higher speeds, hollow wax sound as pressure builds.
    speed = render(np.minimum(1,v/360))
    pressure = render(p)
    weight = pressure**.81 * speed**.48
    grit = white(N)*(rng.random(N)<(.014+.21*speed))
    grit = np.tanh(grit*1.3)*2.4
    # Revisit the same paper grain when the tip retraces a line. A skewed
    # tooth carries the same pair of scales from ear to branch.
    px, py = render(x), render(y)
    tooth = np.sin(2*pi*(.61*px+.19*py)+1.63*np.sin(py*.76))
    crossgrain = np.sin(2*pi*(.36*py-.17*px)+1.44*np.cos(px*1.28))
    texture = np.clip(.91+.19*drift(T,93)+.08*drift(T,467)
                      +.15*tooth+.16*crossgrain+.20*drift(T,18),.06,1.79)
    rough = normalize(filter_band(grit,1090,6100))*.40
    rough += (.27+speed*.26)*hiss(T,1950,6230)+.19*speed*hiss(T,5400,10200)
    rough += .26*normalize(mode(grit, 2680, 4.9))
    wax = .64*normalize(mode(grit, 770, 2.12)) + .31*normalize(mode(grit,1210,4.9))
    wax += .34*hiss(T,195,515)+.2*normalize(mode(grit,327,3.7))
    angle = render(vy/(v+.1))
    scratch = (wax*(1-angle*.24) + rough*(.85+angle*.42)) * texture * weight
    # A reversal takes the pressure off the tip momentarily.
    scratch *= (1-render(turn)*.9)
    scratch += .22*mode((tooth+crossgrain)*weight,172,1.1)
    scratch += .18*normalize(mode(grit,532,8.5))*render(np.roll(turn,2))*weight
    scratch *= shape(T,0,1,7,.95,9.15,1,10.2,.93,13.5,.63,24,0)
    place(stage, 0, scratch, render(pan), .065)
    # Let the wax contact excite the tabletop itself.
    place(stage, 0, mode(scratch, 183, 4.1)+mode(scratch, 489, 5.8), .03, .087)
    starts = np.where(np.diff((p>.025).astype(int), prepend=0)==1)[0]
    prev = -.4
    for i in starts:
        if t[i]-prev < .072:
            continue
        prev = t[i]
        strength = np.max(p[i:i+8])**.6
        knock(t[i], pan[i], u(.088,.149)*strength, .14)
        if u()<.41:
            crease(t[i],u(.04,.092), pan[i], .064)
    print('contact starts:',np.round(t[starts],3))
    return t,p


def squeak(t,p):
    # Squeak sounds on the tip's *last* contact, just ahead of the ear.
    end = t[(p>0)&(t<9.24)][-1]
    d = .128
    z = clock(d)
    f = shape(z,0,860,.037,1080,.057,1210,.076,1165,.105,1420,.128,1380)
    phase = 2*pi*np.cumsum(f + 18*drift(z,145)+42*white(len(z)))/SR
    sound = .79*np.sin(phase)+.17*np.sin(phase*2)+.08*np.sin(phase*3)
    env = shape(z,0,0,.04,.4,.054,.29,.074,1,.09,.48,.109,.84,d,0)
    place(stage,end-d+.005,(sound+.18*hiss(z,900,3400))*env,.39,.124)
    print('squeak ends', end+.005)


def inhale(when, d, pan, vol, animal=False):
    """Turbulence through a small aperture. Open the vowel, close it on a catch."""
    t = clock(d)
    a = t/d
    flow = shape(a,0,0,.09,.71,.14,.84,.18,.56,.31,1,.48,.79,.71,.58,.91,.14,1,0)
    flow *= 1 + .091*drift(t,36) + .046*drift(t,90)
    wind = white(len(t))
    f = 1.59 if animal else 1.
    air = .27*hiss(t,1330*f,5630*f)
    air += .51*normalize(mode(wind, 1550*f, 3.3))*(1-.57*a)
    air += .37*normalize(mode(wind, 2390*f, 6.2))*(1-.71*a)
    air += .64*normalize(mode(wind, 748*f, 3.9))*(.39+flow*.78)
    air += .53*normalize(mode(wind, 428*f, 4.2))*a
    air += .27*hiss(t,202*f,620*f)
    if not animal:
        ph = 2*pi*np.cumsum(261 + 51*flow + 4*drift(t,22))/SR
        air += (.24*np.sin(ph)+.11*np.sin(2*ph))*np.exp(-((a-.28)/.118)**2)
    place(stage,when,air*flow,pan,vol)


def action():
    # Readjust the pin, rub the paper, stop at the first sound.
    for event in [(1.65,.36,-.48,.017), (3.58,.33,.5,.015),
                  (6.23,.55,.36,.029),(8.52,.25,-.41,.012),
                  (9.217,.128,-.27,.021,1.9),(9.314,.074,-.25,.013,1.68),
                  (10.02,.39,.35,.017),(10.37,.65,-.22,.014),
                  (11.28,.52,-.21,.019),(12.34,.48,.17,.013),
                  (13.28,.46,.58,.019),(13.84,.63,-.56,.024),
                  (14.23,.38,.06,.022), (14.75,.45,-.12,.036,.69),
                  (15.19,.413,-.21,.019,.51), (15.57,.36,-.31,.024),
                  (16.,.47,.14,.014), (17.43,.56,-.11,.012),
                  (19.35,.74,-.06,.018),(20.31,.128,-.13,.014,1.74),
                  (21.8,.38,.52,.012),(21.18,.44,-.38,.019,1.73),(22.19,.58,-.53,.021,1.52),(22.64,.46,-.72,.014,2.1)]:
        cloth(*event)
    for event in [(1.83,.116,-.46,.054),(6.42,.17,.16,.086),
                  (9.277,.063,-.25,.068),(10.73,.29,-.2,.072),
                  (11.58,.16,-.14,.13),(12.43,.14,.08,.081),
                  (13.16,.22,.15,.093),(14.05,.23,-.51,.08),
                  (14.775,.162,.02,.125),(15.619,.12,-.27,.097),
                  (15.790,.098,.11,.087),(18.523,.102,-.47,.049)]:
        crease(*event)
    # Load, push, unweight, catch. Imperfectly paired edges on each cloven hoof.
    for when,pan,vel in [(13.29,-.26,.134),(14.51,-.14,.072),
                         (14.961,.18,.182),(15.620,-.31,.315),
                         (15.680,-.24,.190),(15.790,.10,.174),(15.840,.18,.254)]:
        knock(when,pan,vel,.87)
        knock(when+u(.005,.012),pan-.018,vel*.39,.96,1.39)
    # A low sweep as the antlers pull, then a pair of tentative forefeet.
    crease(10.76,.134,-.26,.051)
    cloth(12.155,.36,-.25,.017,1.36)
    knock(12.710,-.18,.116,.54,1.28)
    knock(12.721,-.195,.056,.47,1.57)
    crease(12.967,.222,-.28,.071)
    knock(13.17,.12,.071,.34,1.18)
    knock(13.797,.12,.047,.31,1.33)
    knock(13.802,-.31,.046,.47,1.21)
    inhale(13.56,.288,-.29,.034,True)
    cloth(14.22,.372,-.6,.018,.83)
    inhale(18.19,.17,-.52,.031,True)
    inhale(18.44,.23,-.52,.036,True)
    knock(18.50,-.49,.081,.81,1.65)
    knock(18.57,-.54,.032,.53,2.17)
    inhale(20.43,1.53,.17,.043)
    cloth(21.89,.67,.32,.009,.72)


def filament(when, hz, loudness, pan, tau, attack, wood):
    """A note that forks. One strand rings like the table, the other like glass."""
    z = clock(min(25-when,5.5*tau))
    x = np.zeros_like(z)
    for i, amp in enumerate([1,.32,.23,.12,.07,.034],1):
        f = hz*i*(1+.00052*i*i)
        phase = 2*pi*f*(z+.00020*drift(z,3.1)/(i**.5))
        x += amp*np.sin(phase) * np.exp(-z*i**.58/tau)
    x *= ease(z/attack)
    place(resonance,when,x,pan,loudness)
    shiver = np.exp(-z/(tau*1.11)) * ease(z/(attack+.14))
    x = .26*np.sin(2*pi*hz*z*.9976) + .15*np.sin(2*pi*hz*z*2.0072)
    place(resonance,when,x*shiver,-pan*.95,loudness)
    if wood:
        knock(when,pan,loudness*.53,.12)
        mallet = 0.
        for ratio, strength in [(2.704,.24),(5.573,.09),(8.61,.047)]:
            mallet += np.sin(2*pi*z*hz*ratio)*strength*np.exp(-z/(tau*.16))
        place(resonance,when,mallet*ease(z/.004),pan,loudness)


def music():
    # B and E are buried in the weather until the ear flinches. Let the
    # vibrating wood spell out the harmony. Leave a pocket for the leap.
    for note in [
        (5.49,123.47,.022,-.34,3.3,1.57,False),
        (7.19,329.63,.011,.48,2.1,1.2,False),
        (9.31,493.88,.035,-.26,1.24,.044,True),
        (9.37,246.94,.031,-.18,1.6,.073,False),
        (10.28,164.81,.046,.22,2.04,.17,False),
        (10.77,369.99,.043,.33,1.48,.031,True),
        (11.38,293.66,.057,.08,2.01,.024,True),
        (11.43,146.83,.061,-.31,2.18,.22,False),
        (11.93,220.,.051,-.39,1.74,.25,False),
        (12.46,440.,.031,-.4,1.53,.15,False),
        (12.83,554.37,.024,.26,1.04,.026,True),
        (13.25,659.26,.034,.48,1.25,.037,True),
        (13.28,110.,.081,-.05,1.79,.17,False),
        (13.54,329.63,.032,.27,1.32,.31,False),
        (13.806,987.766,.038,-.33,1.61,.012,False),
        (13.924,493.883,.032,-.31,1.11,.066,True),
        (14.148,739.989,.022,-.21,.87,.038,False),
        (14.67,246.94,.042,-.26,.93,.14,False),
        (15.04,739.99,.018,-.46,.59,.11,False),
        (15.63,146.83,.059,-.17,2.02,.016,True),
        (15.84,220.,.041,.24,1.54,.019,True),
        (16.24,293.66,.031,-.31,1.83,.31,False),
        (17.01,369.99,.023,.23,1.42,.07,True),
        (18.52,493.88,.025,-.42,1.51,.036,True),
        (19.24,659.26,.018,.31,1.28,.097,False),
        (19.69,164.81,.041,-.12,2.14,.28,False),
        (19.81,246.94,.028,.04,1.79,.22,False),
        (21.89,293.66,.018,-.22,1.26,.21,False),
        (22.04,146.83,.029,.18,1.32,.26,False),
    ]:
        filament(*note)
    resonance[:] *= shape(T,0,1,13.2,1,13.709,.43,13.819,.98,15.25,.78,15.58,.68,16.09,.73,16.57,.21,
                          16.65,.84,20.97,.85,21.61,.47,22.8,.59,25,.61)[:,None]


def space(bus, rt, wet):
    """Stereo room response. Early bounces off wood, plaster and the window."""
    mono = bus.mean(axis=1)
    for side in (0,1):
        z = clock(rt*1.2)
        tail = filter_band(white(len(z)),123,4800) * np.exp(-6.91*z/rt)*ease(z/.042)
        tail /= np.linalg.norm(tail)
        for delay, amp in [(.0045,.52),(.0081,.36),(.012,.22),(.018,.17),(.028,.09)]:
            tail[int((delay+u(-.0014,.0014))*SR)] += amp
        room[:,side] += s.oaconvolve(mono,tail)[:N]*wet


def loudness(x):
    check = subprocess.run(['ffmpeg','-loglevel','info','-f','f32le','-ar',str(SR),
        '-ac','2','-i','pipe:0','-af','loudnorm=I=-17:TP=-1.7:print_format=json',
        '-f','null','-'], input=x.astype('<f4').tobytes(),capture_output=True,check=True)
    txt = check.stderr.decode()
    result = json.loads(txt[txt.rfind('{'):txt.rfind('}')+1])
    return float(result['input_i']), float(result['input_tp'])


def write():
    # Quieten the rain and friction as the tip of the muzzle comes to rest.
    contraction=shape(T,0,1,13.25,1,13.73,.36,14.88,.38,15.72,1,25,1)
    room[:] *= contraction[:,None]
    space(stage,.41,.24)
    space(resonance,2.35,.48)
    out = filter_band(room+stage+resonance,41,16400)
    out *= (ease(T/.045) * ease((25-T)/.85))[:,None]
    lufs, tp = loudness(out)
    out *= 10**((-17.2-lufs)/20)
    # Look ahead 5 ms for isolated, hard impacts. No clipping.
    peak = np.max(abs(out.reshape(-1,48,2)),axis=(1,2))
    gain = np.minimum(1,.77/(peak+1e-12))
    for i in range(len(gain)-2,-1,-1):
        gain[i] = min(gain[i], gain[i+1]+.064)
    for i in range(1,len(gain)):
        gain[i] = min(gain[i], gain[i-1]+.006)
    out *= np.interp(T*1000,np.arange(len(gain))+.5,gain)[:,None]
    lufs, tp = loudness(out)
    print(f'{lufs:.2f} LUFS, {tp:.2f} dBTP, peak reduction {20*np.log10(gain.min()):.2f} dB')
    if tp>-1.5:
        out *= 10**((-1.6-tp)/20)
    samples = np.rint(out*8388607+u(-.5,.5,out.shape)+u(-.5,.5,out.shape)).astype('<i4')
    assert np.max(abs(samples))<8388607
    data = io.BytesIO()
    with wave.open(data,'wb') as w:
        w.setparams((2,3,SR,N,'NONE','not compressed'))
        w.writeframes(np.ascontiguousarray(samples).view('u1').reshape(-1,4)[:,:3].tobytes())
    (ROOT/'mix.wav').write_bytes(data.getvalue())


if __name__ == '__main__':
    roomtone()
    squeak(*contacts())
    action()
    music()
    write()
