import re,subprocess,numpy as np,sys,os,tempfile
src=open('dsp/Versions.h').read()
u={'K':1e3,'U':1e-6,'N':1e-9,'P':1e-12}
names="R2 C1 R14 R9 C10 R13 R22 C4 R23 C5 R19 R20 R17 C12 C6 R18 R21 C13 R12 R16 R15 C11 C7 R11 R10 C9 R5 R8 C8 C3 R7 R3 R6 R4 C2 hfe Is N".split()
vers=[]
for m in re.finditer(r'\{"([^"]+)","(\d+)","[^"]*",(.*?)"[^"]*","[^"]*"\}',src,re.S):
    t=[x.strip() for x in m[3].replace('SI914','2.52e-9,1.752').replace('\n','').split(',') if x.strip()]
    val=[float(x.split()[0])*(u[x.split()[1]] if ' ' in x else 1) for x in t]
    assert len(val)==len(names),(m[1],len(val)); vers.append((m[1],dict(zip(names,val))))
def pot(x): return 1e5*x+20
def spice(p,byp,su,to,vo,A,f):
    g=lambda k:repr(p[k]); T=1.0 if 1 else 0
    tone=(f"C9 c2 t {g('C9')}\nR5 t 0 {g('R5')}\nR8 c2 b {g('R8')}\nC8 b 0 {g('C8')}\nRt1 t w2 {pot(1-to)}\nRt2 w2 b {pot(to)}\n" if not byp else
      "C15 c2 x1 .1u\nR28 x1 x2 150k\nC16 x2 w2 .1u\nRz1 x2 0 1g\nRz2 w2 0 1g\n")
    n=f"""* muff
Vcc vcc 0 9
Vin in 0 SIN(0 {A} {f})
R2 in a {g('R2')}
C1 a b4 {g('C1')}
R14 b4 0 {g('R14')}
R9 b4 c4 {g('R9')}
C10 b4 c4 {g('C10')}
R13 vcc c4 {g('R13')}
R22 e4 0 {g('R22')}
Q4 c4 b4 e4 QM
C4 c4 s1 {g('C4')}
Rs1 s1 w1 {pot(1-su)}
Rs2 w1 s2 {pot(su)}
R23 s2 0 {g('R23')}
C5 w1 a3 {g('C5')}
R19 a3 b3 {g('R19')}
R20 b3 0 {g('R20')}
R17 b3 c3 {g('R17')}
C12 b3 c3 {g('C12')}
C6 b3 d3 {g('C6')}
D1 d3 c3 DM
D2 c3 d3 DM
R18 vcc c3 {g('R18')}
R21 e3 0 {g('R21')}
Q3 c3 b3 e3 QM
C13 c3 a2 {g('C13')}
R12 a2 b2 {g('R12')}
R16 b2 0 {g('R16')}
R15 b2 c2 {g('R15')}
C11 b2 c2 {g('C11')}
C7 b2 d2 {g('C7')}
D3 d2 c2 DM
D4 c2 d2 DM
R11 vcc c2 {g('R11')}
R10 e2 0 {g('R10')}
Q2 c2 b2 e2 QM
{tone}C3 w2 b1 {g('C3')}
R7 vcc b1 {g('R7')}
R3 b1 0 {g('R3')}
R6 vcc c1 {g('R6')}
R4 e1 0 {g('R4')}
Q1 c1 b1 e1 QM
C2 c1 v1 {g('C2')}
Rv1 v1 out {pot(1-vo)}
Rv2 out 0 {pot(vo)}
RL out 0 1meg
.model QM NPN(IS=1e-14 BF={p['hfe']} BR=4)
.model DM D(IS={p['Is']} N={p['N']})
.options reltol=1e-5 vntol=1e-8 abstol=1e-13 temp=27
.control
tran 5.2083333u 1 0.98 2.6u
linearize v(out)
wrdata OUT v(out)
.endc
.end
"""
    d=tempfile.mkdtemp(); open(d+'/a.cir','w').write(n.replace('OUT',d+'/o.txt'))
    subprocess.run(['ngspice','-b',d+'/a.cir'],capture_output=True); return np.loadtxt(d+'/o.txt')
from concurrent.futures import ThreadPoolExecutor
jobs=[]
for i,(nm,p) in enumerate(vers):
    for byp,su,to,vo,A,f in [(0,.8,.5,.7,.1,220),(0,.2,.8,.5,.02,440),(1,1,.5,1,.3,110)]+([(0,1,0,.5,.5,82),(0,.5,1,.5,.1,1500)] if i in(1,8) else []):
        jobs.append((i+(i>3),nm,p,byp,su,to,vo,A,f))
def run(j):
    i,nm,p,byp,su,to,vo,A,f=j
    s=spice(p,byp,su,to,vo,A,f)
    o=np.array(subprocess.run(['test/bench']+[str(x) for x in(i,byp,su,to,vo,A,f)],capture_output=True,text=True).stdout.split(),float)
    t=.98+np.arange(len(o))/192e3; ref=np.interp(t,s[:,0],s[:,1]); k=slice(20,-20)
    o=o-o.mean(); ref=ref-ref.mean()
    e=np.sqrt(((o-ref)[k]**2).mean()/(ref[k]**2).mean())
    return f"{nm:15s} byp={byp} sus={su} tone={to} {A}V {f}Hz  ref {np.ptp(ref):.3f}Vpp mine {np.ptp(o):.3f}Vpp  error {20*np.log10(e):.1f} dB"
with ThreadPoolExecutor(2) as ex:
    for r in ex.map(run,jobs): print(r,flush=True)
