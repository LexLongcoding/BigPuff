// One transistor stage solved as a complete circuit (nodal DK method):
// trapezoidal capacitors, Ebers-Moll transistor, antiparallel diodes, Newton.
#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
#include <algorithm>

static inline double fexp(double x) {            // ~1e-9 relative error
    x = x < -700 ? -700 : (x > 700 ? 700 : x);
    const double t = x * 1.4426950408889634;
    const double fl = std::floor(t + 0.5);
    const double y = (t - fl) * 0.6931471805599453;
    double p = 1.0 + y*(1.0 + y*(0.5 + y*(1.0/6 + y*(1.0/24 + y*(1.0/120 + y*(1.0/720 + y*(1.0/5040 + y/40320)))))));
    uint64_t b = (uint64_t)((int64_t)fl + 1023) << 52;
    double s; std::memcpy(&s, &b, 8);
    return p * s;
}

struct Stage {
    enum { MN = 16, MC = 7, MJ = 3 };            // nodes+sources, caps, junction ports
    enum { VIN = 0, VCC = 1 };
    struct Res { int a,b; double g; } res[16]; int nr = 0;
    struct Cap { int a,b; double c, g, v, h; } cap[MC]; int nc = 0;
    struct Jn  { int a,b; double is, vt, vcrit; bool pair; double inj[MN]; double v; } jn[MJ]; int nj = 0;
    int nn = 0, outA = 0;
    struct Amp { int p,m,g,o; } amp[1]; int na = 0;
    // reduced system
    double Jv[MJ][MC+2], Kj[MJ][MJ], Cv[MC][MC+2], Kc[MC][MJ], Ov[MC+2], Ko[MJ];

    // node -1 = ground, 0 = input source, 1 = +9V, others free
    void begin(int nodes) { nr = nc = nj = na = 0; nn = nodes; }
    int  R(int a,int b,double r) { res[nr] = {a,b,1.0/r}; return nr++; }
    void C(int a,int b,double c) { cap[nc] = {a,b,c,0,0,0}; nc++; }
    void diodes(int a,int b,double is,double n) {
        Jn &j = jn[nj++]; std::memset(&j,0,sizeof j);
        j.a=a; j.b=b; j.is=is; j.vt=n*0.025852; j.pair=true; j.v=0;
        j.vcrit = j.vt*std::log(j.vt/(1.4142*is));
        if(a>=0) j.inj[a]-=1; if(b>=0) j.inj[b]+=1;
    }
    void npn(int c,int b,int e,double bf) {
        const double is=1e-14, br=4;
        Jn &f = jn[nj++]; std::memset(&f,0,sizeof f);
        f.a=b; f.b=e; f.is=is; f.vt=0.025852; f.v=0.6;
        f.inj[b]-=1/bf; f.inj[c]-=1; f.inj[e]+=1+1/bf;
        Jn &r = jn[nj++]; std::memset(&r,0,sizeof r);
        r.a=b; r.b=c; r.is=is; r.vt=0.025852; r.v=-3;
        r.inj[b]-=1/br; r.inj[c]+=1+1/br; r.inj[e]-=1;
        f.vcrit=r.vcrit=f.vt*std::log(f.vt/(1.4142*is));
    }
    // op-amp: gain 1e5, output swing softly limited to +-swing volts around its bias (0 = no limit needed)
    void opamp(int p,int m,int out,int g,double swing) {
        amp[na++]={p,m,g,out}; R(g,-1,1e5);
        if(swing>0) diodes(g,-1,.02*std::exp(-swing/.05),.05/.025852);
    }
    void setR(int i,double r) { res[i].g = 1.0/r; }

    void build(double fs) {                      // fs == 0: DC (capacitors open)
        for (int i=0;i<nc;i++) cap[i].g = fs>0 ? 2*fs*cap[i].c : 1e-12;
        const int M = nn + 2 + na;               // ideal sources, then op-amp outputs
        double A[MN][2*MN]; std::memset(A,0,sizeof A);
        auto st=[&](int a,int b,double g){ if(a>=0)A[a][a]+=g; if(b>=0)A[b][b]+=g; if(a>=0&&b>=0){A[a][b]-=g;A[b][a]-=g;} };
        for (int i=0;i<nr;i++) st(res[i].a,res[i].b,res[i].g);
        for (int i=0;i<nc;i++) st(cap[i].a,cap[i].b,cap[i].g);
        for (int s=0;s<2;s++) { A[nn+s][s]=1; A[s][nn+s]=1; }
        for (int k=0;k<na;k++) { const Amp&q=amp[k]; const int r=nn+2+k;
            if(q.p>=0) A[q.g][q.p]-=1; if(q.m>=0) A[q.g][q.m]+=1;       // 1 S into 100k
            A[q.o][r]+=1; A[r][q.o]=1; A[r][q.g]=-1; }                   // V(out) = V(g)
        for (int i=0;i<M;i++) A[i][M+i]=1;
        for (int c=0;c<M;c++) {
            int p=c; for(int r=c+1;r<M;r++) if(std::fabs(A[r][c])>std::fabs(A[p][c])) p=r;
            if(p!=c) for(int k=0;k<2*M;k++) std::swap(A[p][k],A[c][k]);
            const double d=1.0/A[c][c]; for(int k=0;k<2*M;k++) A[c][k]*=d;
            for(int r=0;r<M;r++) if(r!=c && A[r][c]!=0){ const double m=A[r][c]; for(int k=c;k<2*M;k++) A[r][k]-=m*A[c][k]; }
        }
        auto S=[&](int a,int k){ return a<0||k<0 ? 0.0 : A[a][M+k]; };
        auto row=[&](int a,int b,double*lin,double*nl){   // voltage a-b from sources, cap history, junction currents
            lin[0]=S(a,nn)-S(b,nn); lin[1]=S(a,nn+1)-S(b,nn+1);
            for(int i=0;i<nc;i++) lin[2+i]=(S(a,cap[i].a)-S(a,cap[i].b))-(S(b,cap[i].a)-S(b,cap[i].b));
            for(int j=0;j<nj;j++){ double t=0; for(int k=0;k<nn;k++) if(jn[j].inj[k]!=0) t+=jn[j].inj[k]*(S(a,k)-S(b,k)); nl[j]=t; }
        };
        for(int j=0;j<nj;j++) row(jn[j].a,jn[j].b,Jv[j],Kj[j]);
        for(int i=0;i<nc;i++) row(cap[i].a,cap[i].b,Cv[i],Kc[i]);
        row(outA,-1,Ov,Ko);
    }
    static double lim(double vn,double vo,double vt,double vc) {
        if (vn>vc && std::fabs(vn-vo)>2*vt) {
            if (vo>0) { const double a=1+(vn-vo)/vt; return a>0 ? vo+vt*std::log(a) : vc; }
            return vt*std::log(vn/vt);
        }
        return vn;
    }
    inline double solve(double vin,int maxIt,double tol,double *cur) {
        double p[MJ], u[MC+2]; u[0]=vin; u[1]=9.0; for(int i=0;i<nc;i++) u[2+i]=cap[i].h;
        for(int j=0;j<nj;j++){ double s=0; for(int k=0;k<nc+2;k++) s+=Jv[j][k]*u[k]; p[j]=s; }
        double f[MJ], d[MJ];
        auto ev=[&](){ for(int j=0;j<nj;j++){ const Jn&q=jn[j]; const double e=fexp(q.v/q.vt);
            if(q.pair){ const double m=1/e; f[j]=q.is*(e-m); d[j]=q.is*(e+m)/q.vt; }
            else { f[j]=q.is*(e-1); d[j]=q.is*e/q.vt; } } };
        for(int it=0;it<maxIt;it++) {
            ev();
            double J[MJ][MJ+1];
            for(int a=0;a<nj;a++){ double s=p[a]-jn[a].v; for(int b=0;b<nj;b++){ s+=Kj[a][b]*f[b]; J[a][b]=-Kj[a][b]*d[b]; } J[a][a]+=1; J[a][nj]=s; }
            for(int c=0;c<nj;c++){                 // small pivoted elimination
                int pv=c; for(int r=c+1;r<nj;r++) if(std::fabs(J[r][c])>std::fabs(J[pv][c])) pv=r;
                if(pv!=c) for(int k=c;k<=nj;k++) std::swap(J[pv][k],J[c][k]);
                const double iv=1/J[c][c];
                for(int r=c+1;r<nj;r++){ const double m=J[r][c]*iv; for(int k=c+1;k<=nj;k++) J[r][k]-=m*J[c][k]; }
            }
            double dx[MJ], mx=0;
            for(int c=nj-1;c>=0;c--){ double s=J[c][nj]; for(int k=c+1;k<nj;k++) s-=J[c][k]*dx[k]; dx[c]=s/J[c][c]; }
            for(int j=0;j<nj;j++){ Jn&q=jn[j]; double nv=q.v+dx[j];
                nv = q.pair ? (nv>=0 ? lim(nv,std::max(q.v,0.0),q.vt,q.vcrit) : -lim(-nv,std::max(-q.v,0.0),q.vt,q.vcrit))
                            : lim(nv,q.v,q.vt,q.vcrit);
                mx=std::max(mx,std::fabs(nv-q.v)); q.v=nv; }
            if(mx<tol) break;
        }
        ev(); for(int j=0;j<nj;j++) cur[j]=f[j];
        double o=0; for(int k=0;k<nc+2;k++) o+=Ov[k]*u[k]; for(int j=0;j<nj;j++) o+=Ko[j]*f[j];
        return o;
    }
    inline void advance(double vin,const double*cur,double (&nv)[MC]) const {
        double u[MC+2]; u[0]=vin; u[1]=9.0; for(int i=0;i<nc;i++) u[2+i]=cap[i].h;
        for(int i=0;i<nc;i++){ double s=0; for(int k=0;k<nc+2;k++) s+=Cv[i][k]*u[k]; for(int j=0;j<nj;j++) s+=Kc[i][j]*cur[j]; nv[i]=s; }
    }
    double dc(double vin,double fs) {            // settle on the bias point, return output
        for(int i=0;i<nc;i++) cap[i].h=0;
        build(0); double cur[MJ], nv[MC];
        const double o=solve(vin,400,1e-10,cur); advance(vin,cur,nv);
        build(fs);
        for(int i=0;i<nc;i++){ cap[i].v=nv[i]; cap[i].h=cap[i].g*nv[i]; }
        return o;
    }
    inline double tick(double vin) {
        double cur[MJ], nv[MC];
        const double o=solve(vin,12,2e-6,cur); advance(vin,cur,nv);
        for(int i=0;i<nc;i++) cap[i].h = 2*cap[i].g*nv[i]-cap[i].h;   // trapezoidal
        return o;
    }
};
