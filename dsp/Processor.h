#pragma once
#include "Engine.h"
#include <atomic>
#include <memory>
#if defined(__SSE2__) || defined(_M_X64)
 #include <immintrin.h>
 struct NoDenormals { unsigned o; NoDenormals():o(_mm_getcsr()){ _mm_setcsr(o|0x8040); } ~NoDenormals(){ _mm_setcsr(o); } };
#elif defined(__aarch64__)
 struct NoDenormals { uint64_t o; NoDenormals(){ asm volatile("mrs %0, fpcr":"=r"(o)); asm volatile("msr fpcr, %0"::"r"(o|(1ull<<24))); } ~NoDenormals(){ asm volatile("msr fpcr, %0"::"r"(o)); } };
#else
 struct NoDenormals {};
#endif

// Polyphase allpass half-band (elliptic): steep, and effectively zero latency for live playing.
template<int NC> struct HalfBand {
    double c[NC], x1[NC]={}, y1[NC]={};
    explicit HalfBand(double tr) {
        double k=std::tan((1-tr*2)*M_PI/4); k*=k;
        const double kk=std::pow(1-k*k,.25), e=.5*(1-kk)/(1+kk), e4=e*e*e*e, q=e*(1+e4*(2+e4*(15+150*e4)));
        const int ord=NC*2+1;
        for(int i=0;i<NC;i++){ const int ci=i+1; double n=0,d=0,t; int j=1,m=0;
            do{ t=std::pow(q,m*(m+1))*std::sin((m*2+1)*ci*M_PI/ord)*j; n+=t; j=-j; m++; }while(std::fabs(t)>1e-100);
            j=-1; m=1; do{ t=std::pow(q,m*m)*std::cos(m*2*ci*M_PI/ord)*j; d+=t; j=-j; m++; }while(std::fabs(t)>1e-100);
            const double w=n*std::pow(q,.25)/(d+.5), w2=w*w, x=std::sqrt((1-w2*k)*(1-w2/k))/(1+w2); c[i]=(1-x)/(1+x); }
    }
    inline double path(int s,double x){ for(int i=s;i<NC;i+=2){ const double y=c[i]*(x-y1[i])+x1[i]; x1[i]=x; y1[i]=y; x=y; } return x; }
    inline void up(double in,double&a,double&b){ a=path(0,in); b=path(1,in); }
    inline double down(double a,double b){ return .5*(path(0,b)+path(1,a)); }
};

struct Params { double sustain=5,tone=5,volume=5,inTrim=0,outTrim=0; bool toneBypass=false,bypass=false; int version=kDefaultVersion; };

// Static make-up so changing version changes the tone, not the loudness. Filled in from test/levels.
static const double kMakeup[kNumVersions] = {.694,.621,.664,.793,.945,.849,.525,.526,.530,.971};

struct Channel {
    Engine e[2]; int act=0; double xf=1;         // xf: 1 = fully on the active engine
    HalfBand<8> u1{.04},d1{.04}; HalfBand<3> u2{.25},d2{.25};
    double fs=48000; int os=4; double su=.5,to=.5,vo=.5,ig=1,og=1,wet=1; int cnt=0;
    void prepare(double rate,const Params&p){
        fs=rate; os=rate<80000?4:(rate<160000?2:1);
        su=p.sustain/10; to=p.tone/10; vo=p.volume/10; wet=p.bypass?0:1;
        ig=std::pow(10,p.inTrim/20); og=std::pow(10,p.outTrim/20);
        u1=HalfBand<8>(.04); d1=u1; u2=HalfBand<3>(.25); d2=u2;
        e[act].configure(p.version,p.toneBypass,fs*os,su,to,vo); xf=1;
    }
    inline double pedal(double x){
        const double y=e[act].tick(x)*kMakeup[e[act].ver];
        if(xf>=1) return y;
        const double z=e[1-act].tick(x)*kMakeup[e[1-act].ver]; xf+=1/(fs*os*.03);
        const double w=xf>=1?1:.5-.5*std::cos(M_PI*xf); return z+(y-z)*w;
    }
    void run(const float*in,float*out,int n,const Params&p){
        if(xf>=1 && (e[act].ver!=p.version||e[act].toneByp!=p.toneBypass)){
            act=1-act; e[act].configure(p.version,p.toneBypass,fs*os,su,to,vo); xf=0; }
        const double tIg=std::pow(10,p.inTrim/20), tOg=std::pow(10,p.outTrim/20), a=1-std::exp(-16/(fs*.012)), b=1-std::exp(-1/(fs*.005));
        for(int i=0;i<n;i++){
            if((cnt++&15)==0){
                auto go=[&](double&v,double t){ v+=a*(t-v); if(std::fabs(t-v)<1e-4) v=t; };
                go(su,p.sustain/10); go(to,p.tone/10); go(vo,p.volume/10);
                e[act].setPots(su,to,vo); if(xf<1) e[1-act].setPots(su,to,vo);
            }
            ig+=b*(tIg-ig); og+=b*(tOg-og);
            const double t=p.bypass?0:1; wet+=b*(t-wet); if(std::fabs(t-wet)<1e-5) wet=t;
            double x=in[i]; if(!(std::fabs(x)<100)) x=0;
            const double v=x*ig; double y;
            if(os==1) y=pedal(v);
            else if(os==2){ double q,r; u1.up(v,q,r); q=pedal(q); r=pedal(r); y=d1.down(q,r); }
            else { double q,r,q1,q2,r1,r2; u1.up(v,q,r); u2.up(q,q1,q2); u2.up(r,r1,r2);
                q1=pedal(q1);q2=pedal(q2);r1=pedal(r1);r2=pedal(r2);
                q=d2.down(q1,q2); r=d2.down(r1,r2); y=d1.down(q,r); }
            if(!(std::fabs(y)<1000)){ prepare(fs,p); y=0; }   // never let a blown-up solve through
            out[i]=(float)(x+(y*og-x)*wet);
        }
    }
};

struct Processor {
    Channel ch[2]; bool linked=true; double fs=48000;
    std::atomic<float> inPk{0},outPk{0};
    void prepare(double rate,const Params&p){ fs=rate; ch[0].prepare(rate,p); ch[1]=ch[0]; linked=true; }
    void run(const float*const*in,float**out,int n,const Params&p){
        NoDenormals nd;
        float a=0,b=0;
        // work in small blocks so in-place buffers are safe
        for(int o=0;o<n;o+=64){
            const int m=std::min(64,n-o); float l[64],r[64];
            std::memcpy(l,in[0]+o,m*4); std::memcpy(r,in[1]+o,m*4);
            const bool same=std::memcmp(l,r,m*4)==0;
            if(!same&&linked){ ch[1]=ch[0]; linked=false; }
            for(int i=0;i<m;i++) a=std::max(a,std::max(std::fabs(l[i]),std::fabs(r[i])));
            ch[0].run(l,out[0]+o,m,p);
            if(linked) std::memcpy(out[1]+o,out[0]+o,m*4); else ch[1].run(r,out[1]+o,m,p);
            for(int i=0;i<m;i++) b=std::max(b,std::max(std::fabs(out[0][o+i]),std::fabs(out[1][o+i])));
        }
        auto up=[&](std::atomic<float>&t,float v){ const float d=t.load()*std::exp(-n/(float)(fs*.18)); t.store(std::max(v,d)); };
        up(inPk,a*(float)std::pow(10,p.inTrim/20)); up(outPk,b);
    }
};
