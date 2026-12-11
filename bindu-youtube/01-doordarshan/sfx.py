# Synthesises the effects track from the film's cue list. Usage: python sfx.py cues.json out.wav
import sys,json,numpy as np,wave
SR=48000
d=json.load(open(sys.argv[1]));DUR=d['dur'];N=int(DUR*SR)+SR
L=np.zeros(N);R=np.zeros(N);rng=np.random.default_rng(7)
def env(n,a=.005,r=.2,curve=3):
    t=np.arange(n)/SR;e=np.minimum(1,t/a)*np.exp(-t/r*curve);return e
def lp(x,fc):
    a=np.exp(-2*np.pi*fc/SR);y=np.empty_like(x);z=0.
    for i in range(len(x)):z=(1-a)*x[i]+a*z;y[i]=z
    return y
def lpf(x,fc):  # fast one-pole via cumulative trick is unstable; use FFT brickwall-ish shelf
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/SR);X*=1/np.sqrt(1+(f/fc)**4);return np.fft.irfft(X,len(x))
def hpf(x,fc):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/SR);X*=(f/fc)**2/np.sqrt(1+(f/fc)**4);return np.fft.irfft(X,len(x))
def noise(n):return rng.standard_normal(n)
def sine(f,n,ph=0):return np.sin(2*np.pi*np.cumsum(np.broadcast_to(f,(n,)))/SR+ph)
def sweep(f0,f1,n):return np.sin(2*np.pi*np.cumsum(np.geomspace(f0,f1,n))/SR)
def T(s):return int(s*SR)
def gen(k):
    if k=='whoosh':n=T(.45);x=hpf(lpf(noise(n),np.linspace(1,1,1)[0]*2600),300);e=np.sin(np.linspace(0,np.pi,n))**2;return x*e*.22
    if k=='pop':n=T(.12);return sweep(520,180,n)*env(n,.002,.05)*.5
    if k=='tick':n=T(.04);return hpf(noise(n),3000)*env(n,.001,.012)*.35+sine(2200,n)*env(n,.001,.01)*.15
    if k=='click':n=T(.05);return sine(1400,n)*env(n,.001,.012)*.3+hpf(noise(n),2000)*env(n,.001,.008)*.2
    if k=='thud':n=T(.5);return sweep(120,42,n)*env(n,.004,.22)*.85+lpf(noise(n),400)*env(n,.002,.05)*.3
    if k=='ping':n=T(.9);return (sine(1318,n)+.5*sine(2637,n)+.25*sine(3951,n))*env(n,.003,.45)*.16
    if k=='swipe':n=T(.22);return hpf(noise(n),1500)*np.sin(np.linspace(0,np.pi,n))**3*.22
    if k=='split':n=T(.7);return lpf(noise(n),1800)*np.linspace(0,1,n)**2*np.exp(-np.linspace(0,6,n)[::-1]*0+0)*.0+sweep(300,90,n)*env(n,.05,.5)*.4+hpf(noise(n),900)*np.sin(np.linspace(0,np.pi,n))**2*.15
    if k=='static':n=T(1.1);x=hpf(noise(n),1200)*(.6+.4*np.sign(sine(23,n)));return x*np.minimum(1,np.arange(n)/T(.05))*np.minimum(1,(n-np.arange(n))/T(.4))*.09
    if k=='tvon':n=T(.9);return sweep(9000,15000,n)*env(n,.3,.9)*.03+sweep(60,220,n)*env(n,.05,.5)*.25
    if k=='radio':n=T(1.6);return sine(np.linspace(500,1700,n)+200*np.sin(np.linspace(0,40,n)),n)*.05*np.sin(np.linspace(0,np.pi,n))+hpf(noise(n),2500)*.03*np.sin(np.linspace(0,np.pi,n))
    if k=='hum':n=T(3.0);return (sine(55,n)+.4*sine(110,n))*np.sin(np.linspace(0,np.pi,n))*.2
    if k=='rise':n=T(.9);return sweep(110,440,n)*np.linspace(0,1,n)**2*np.minimum(1,(n-np.arange(n))/T(.08))*.22+hpf(noise(n),2000)*np.linspace(0,1,n)**3*np.minimum(1,(n-np.arange(n))/T(.05))*.1
    if k=='paper':n=T(.3);return hpf(lpf(noise(n),5000),900)*np.sin(np.linspace(0,np.pi,n))*(.6+.4*sine(31,n))*.18
    if k=='draw':n=T(1.0);return hpf(lpf(noise(n),4200),1100)*np.sin(np.linspace(0,np.pi,n))**.7*(.7+.3*sine(47,n))*.14
    if k=='scribble':n=T(2.0);return hpf(lpf(noise(n),4200),1100)*np.sin(np.linspace(0,np.pi,n))**.5*(.5+.5*np.abs(sine(9,n)))*.14
    if k=='blink':n=T(.18);return sweep(900,300,n)*env(n,.002,.06)*.25
    if k=='stamp':n=T(.4);return sweep(180,60,n)*env(n,.002,.12)*.8+hpf(noise(n),1500)*env(n,.001,.03)*.3
    if k=='turn':n=T(.8);return sweep(240,520,n)*np.sin(np.linspace(0,np.pi,n))**2*.14
    if k=='spin':n=T(1.8);return sine(np.linspace(140,330,n),n)*(.5+.5*sine(np.linspace(4,11,n),n))*np.sin(np.linspace(0,np.pi,n))*.13
    if k=='shutter':n=T(.09);return hpf(noise(n),1800)*env(n,.001,.02)*.4+sine(380,n)*env(n,.001,.03)*.25
    if k=='drone':n=T(5.6);e=np.minimum(1,np.arange(n)/T(.8))*np.minimum(1,(n-np.arange(n))/T(1.2));v=1+.004*sine(5.2,n);return (sine(146.8*v,n)+.6*sine(220.2*v,n)+.35*sine(293.7*v,n)+.2*sine(440*v,n))*e*.085
    if k=='lock':n=T(.5);return (sine(880,n)+.5*sine(1320,n))*env(n,.003,.25)*.18
    if k=='bloom':n=T(1.6);return sum(sine(f,n)*env(n,.02+i*.06,.9) for i,f in enumerate([523,659,784,1047,1319]))*.06+hpf(noise(n),5000)*env(n,.2,1.0)*.04
    if k=='steps':n=T(1.9);x=np.zeros(n);
    if k=='door':n=T(.3);return sweep(140,70,n)*env(n,.002,.09)*.7
    if k=='tone':n=T(1.75);e=np.minimum(1,np.arange(n)/T(.01))*np.minimum(1,(n-np.arange(n))/T(.01));return sine(1000,n)*e*.07
    if k=='fall':n=T(1.2);return sweep(520,110,n)*np.sin(np.linspace(0,np.pi,n))*.14
    if k=='heart':n=T(.5);x=np.zeros(n);a=sweep(90,45,T(.12))*env(T(.12),.003,.05);x[:len(a)]+=a;x[T(.24):T(.24)+len(a)]+=a*.7;return x*.8
    if k=='blip':n=T(.11);return sine(740,n)*env(n,.002,.04)*.25
    if k=='note':n=T(.6);return (sine(392,n)+.4*sine(784,n))*env(n,.004,.3)*.16
    if k=='pause':n=T(.2);return sine(330,n)*env(n,.002,.08)*.3+sine(220,n)*env(n,.002,.1)*.2
    if k=='tap':n=T(.07);return sine(1100,n)*env(n,.001,.02)*.3+lpf(noise(n),900)*env(n,.001,.02)*.4
    if k=='send':n=T(.9);return hpf(noise(n),1400)*np.sin(np.linspace(0,np.pi,n))**2*.15+sweep(500,1500,n)*np.sin(np.linspace(0,np.pi,n))**2*.06
    if k=='bell':n=T(1.6);return sum(a*sine(f,n) for f,a in [(1568,1),(3136,.45),(4704,.2),(2349,.3)])*env(n,.002,.7)*.12
    if k=='creak':n=T(.6);return sine(np.linspace(300,420,n)+40*sine(13,n),n)*np.sin(np.linspace(0,np.pi,n))*.08
    if k=='knock':n=T(.25);return sweep(260,140,n)*env(n,.002,.06)*.6
    if k=='end':n=T(2.0);return sum(sine(f,n)*env(n,.01,1.2) for f in [196,293.7,392,587.3])*.09
    return np.zeros(1)
def steps():
    n=T(1.9);x=np.zeros(n)
    for i in range(16):
        a=lpf(noise(T(.05)),700)*env(T(.05),.001,.015)*.5;p=T(.05+i*.105+rng.uniform(-.02,.02));x[p:p+len(a)]+=a*(1-i/22)
    return x
cache={}
for t,k,g in d['cues']:
    if k not in cache:cache[k]=steps() if k=='steps' else gen(k)
    x=cache[k]*g;i=T(max(0,t));n=min(len(x),N-i)
    pan=.5+.3*np.sin(t*1.7) if k in('whoosh','swipe','send') else .5
    L[i:i+n]+=x[:n]*np.cos(pan*np.pi/2)*1.4142;R[i:i+n]+=x[:n]*np.sin(pan*np.pi/2)*1.4142
# room tone bed
bed=lpf(noise(N),220)*.012+np.sin(2*np.pi*50*np.arange(N)/SR)*.004
fade=np.minimum(1,np.arange(N)/T(1.5))*np.minimum(1,(N-np.arange(N))/T(2));L+=bed*fade;R+=np.roll(bed,T(.013))*fade
y=np.stack([L,R],1)[:int(DUR*SR)];pk=np.abs(y).max();print('peak',pk)
if pk>.95:y*=.95/pk
w=wave.open(sys.argv[2],'wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((y*32767).astype('<i2').tobytes());w.close()
