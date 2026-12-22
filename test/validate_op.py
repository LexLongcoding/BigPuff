# 1978 op-amp circuit: whole pedal in ngspice vs the plugin engine
import subprocess,tempfile,numpy as np
def amp(n,p,m,o,clamp): return f"G{n} 0 g{n} {p} {m} 1\nRg{n} g{n} 0 1e5\n"+(f"Dc{n}a g{n} 0 DC\nDc{n}b 0 g{n} DC\n" if clamp else "")+f"E{n} {o} 0 g{n} 0 1\n"
P=lambda x:1e4*x+5; Q=lambda x:1e5*x+20
for byp,su,to,vo,A,f in [(0,.8,.5,.7,.1,220),(0,.2,.8,.5,.02,440),(1,1,.5,1,.3,110),(0,1,0,.5,.9,82),(0,.5,1,.5,.1,1500)]:
    tone=(f"C9 c t .1u\nR12 t 0 1.2k\nC8 c y 1u\nR11 y b 5.6k\nC10 b 0 .12u\nRt1 t w {P(1-to)}\nRt2 w b {P(to)}\n" if not byp else "C11 c t .15u\nR13 t w 47k\nR14 w 0 47k\n")
    d=tempfile.mkdtemp()
    open(d+'/a.cir','w').write(f"""* op-amp muff
Vin in 0 SIN(0 {A} {f})
C1 in a .15u
R1 a n1 56k
R2 n1 o1 330k
{amp(1,'0','n1','o1',1)}R3 o1 x 10k
R4 x p2 47k
C2 p2 0 10n
C3 x o2 4.7n
R5 o2 n2 560k
R6 n2 z 62k
C4 z 0 10u
{amp(2,'p2','n2','o2',1)}Rs1 o2 s {P(1-su)}
Rs2 s sf {P(su)}
R8 sf 0 47
C6 s q 1u
R9 q n3 8.2k
C7 n3 c 330p
R10 n3 c 470k
D2 n3 d1 DM
D3 d1 d2 DM
D4 d2 c DM
D5 c d3 DM
D6 d3 d4 DM
D7 d4 n3 DM
{amp(3,'0','n3','c',0)}{tone}Rv1 w out {Q(1-vo)}
Rv2 out 0 {Q(vo)}
R15 out 0 100k
RL out 0 1meg
.model DM D(IS=2.52e-9 N=1.752)
.model DC D(IS={float(.02*np.exp(-3.15/.05))!r} N={float(.05/.025852)!r})
.options reltol=1e-5 vntol=1e-8 abstol=1e-13 temp=27
.control
tran 5.2083333u 1 0.98 2.6u
linearize v(out)
wrdata {d}/o.txt v(out)
.endc
.end
"""); r=subprocess.run(['ngspice','-b',d+'/a.cir'],capture_output=True,text=True)
    s=np.loadtxt(d+'/o.txt'); o=np.array(subprocess.run(['test/bench']+[str(x) for x in(4,byp,su,to,vo,A,f)],capture_output=True,text=True).stdout.split(),float)
    ref=np.interp(.98+np.arange(len(o))/192e3,s[:,0],s[:,1])[20:-20]; o=o[20:-20]; o=o-o.mean(); ref=ref-ref.mean()
    print(f"byp={byp} sus={su} tone={to} {A}V {f}Hz ref {np.ptp(ref):.3f}Vpp mine {np.ptp(o):.3f}Vpp error {10*np.log10(((o-ref)**2).mean()/(ref**2).mean()):.1f} dB",flush=True)
