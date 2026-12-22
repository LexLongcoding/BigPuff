#pragma once
#include "Stage.h"
#include "Versions.h"
// The whole pedal at the oversampled rate. Volts in, volts out.
// Each stage is driven by the previous collector and carries the next stage's
// input network as its load, so inter-stage loading is kept.
struct Engine {
    Stage s1,s2,s3,s4;
    int ver=-1; bool toneByp=false; double fs=0;
    int rSusU,rSusL,rToU=-1,rToL=-1,rVoU,rVoL, l1U,l1L, l3U=-1,l3L=-1;
    double sus=.5,tone=.5,vol=.5;                // pot positions 0..1
    static double pot(double x){ return 100e3*std::min(1.0,std::max(0.0,x))+20.0; }

    static double pot10(double x){ return 10e3*std::min(1.0,std::max(0.0,x))+5.0; }
    bool op=false; int oSU,oSL,oTU=-1,oTL=-1;
    // 1978 op-amp pedal. Op-amp outputs are voltage sources, so this four-way split is exact.
    // Bias (about 4.4 V) is taken as 0 V.
    void configureOp(){
        const auto&p=kOp; const int G=-1,I=Stage::VIN;
        s1.begin(6); s1.C(I,2,p.C1); s1.R(2,3,p.R1); s1.R(3,4,p.R2); s1.opamp(G,3,4,5,3.15); s1.outA=4;          // IC1A
        s2.begin(8); s2.R(I,2,p.R3); s2.R(2,3,p.R4); s2.C(3,G,p.C2); s2.C(2,4,p.C3); s2.R(4,5,p.R5); s2.R(5,6,p.R6); s2.C(6,G,p.C4);
        s2.opamp(3,5,4,7,3.15); s2.outA=4;                                                                       // IC1B, resonant low-pass
        s3.begin(8); oSU=s3.R(I,2,pot10(1-sus)); oSL=s3.R(2,3,pot10(sus)); s3.R(3,G,p.R8); s3.C(2,4,p.C6); s3.R(4,5,p.R9);
        s3.R(5,6,p.R10); s3.C(5,6,p.C7); s3.diodes(5,6,kVersions[ver].diodeIs,3*kVersions[ver].diodeN); s3.opamp(G,5,6,7,0); s3.outA=6; // IC2
        s4.begin(7);
        if(!toneByp){ s4.C(I,2,p.C9); s4.R(2,G,p.R12); s4.C(I,5,p.C8); s4.R(5,3,p.R11); s4.C(3,G,p.C10);
            oTU=s4.R(2,4,pot10(1-tone)); oTL=s4.R(4,3,pot10(tone)); }
        else { s4.C(I,2,p.C11); s4.R(2,4,p.R13); s4.R(4,G,p.R14); s4.R(3,G,1e6); s4.R(5,G,1e6); }
        rVoU=s4.R(4,6,pot(1-vol)); rVoL=s4.R(6,G,pot(vol)); s4.R(6,G,1/(1/p.R15+1e-6)); s4.outA=6;
        const double c1=s1.dc(0,fs),c2=s2.dc(c1,fs),c3=s3.dc(c2,fs); s4.dc(c3,fs);
    }
    void configure(int version,bool toneBypass,double rate,double su,double to,double vo) {
        ver=version; toneByp=toneBypass; fs=rate; sus=su; tone=to; vol=vo;
        const PuffVersion&p=kVersions[version]; op=p.opamp!=0; if(op){ configureOp(); return; }
        const int G=-1, I=Stage::VIN, V=Stage::VCC;
        // --- stage 1: Q4. nodes 2=base 3=coll 4=emit 5=after R2 6=pot top 7=wiper 8=pot floor 9=C5/R19
        s1.begin(10);
        s1.R(I,5,p.R2); s1.C(5,2,p.C1); s1.R(2,G,p.R14); s1.R(2,3,p.R9); s1.C(2,3,p.C10);
        s1.R(V,3,p.R13); s1.R(4,G,p.R22);
        s1.C(3,6,p.C4); l1U=s1.R(6,7,pot(1-sus)); l1L=s1.R(7,8,pot(sus)); s1.R(8,G,p.R23);
        s1.C(7,9,p.C5); s1.R(9,G,p.R19);
        s1.npn(3,2,4,p.hfe); s1.outA=3;
        // --- stage 2: Q3 driven from Q4 collector through C4/sustain/C5/R19
        s2.begin(12);                            // 2=b 3=c 4=e 5=pot top 6=wiper 7=floor 8=C5/R19 9=C6/diodes 10=C13/R12
        s2.C(I,5,p.C4); rSusU=s2.R(5,6,pot(1-sus)); rSusL=s2.R(6,7,pot(sus)); s2.R(7,G,p.R23);
        s2.C(6,8,p.C5); s2.R(8,2,p.R19); s2.R(2,G,p.R20); s2.R(2,3,p.R17); s2.C(2,3,p.C12);
        s2.C(2,9,p.C6); s2.diodes(9,3,p.diodeIs,p.diodeN);
        s2.R(V,3,p.R18); s2.R(4,G,p.R21); s2.C(3,10,p.C13); s2.R(10,G,p.R12);
        s2.R(9,3,1e9); s2.nn=11;
        s2.npn(3,2,4,p.hfe); s2.outA=3;
        // --- stage 3: Q2, loaded by the tone network
        s3.begin(11);                            // 2=b 3=c 4=e 5=C13/R12 6=C7/diodes 7=treble leg 8=bass leg 9=wiper
        s3.C(I,5,p.C13); s3.R(5,2,p.R12); s3.R(2,G,p.R16); s3.R(2,3,p.R15); s3.C(2,3,p.C11);
        s3.C(2,6,p.C7); s3.diodes(6,3,p.diodeIs,p.diodeN); s3.R(6,3,1e9);
        s3.R(V,3,p.R11); s3.R(4,G,p.R10);
        const double qin=1/(1/p.R3+1/p.R7+1/(p.hfe*p.R4));
        if(!toneByp){ s3.C(3,7,p.C9); s3.R(7,G,p.R5); s3.R(3,8,p.R8); s3.C(8,G,p.C8);
            l3U=s3.R(7,9,pot(1-tone)); l3L=s3.R(9,8,pot(tone)); s3.R(9,G,qin); s3.nn=10; }
        else { s3.R(3,7,150e3+qin); s3.R(7,G,100); s3.nn=8; }
        s3.npn(3,2,4,p.hfe); s3.outA=3;
        // --- stage 4: tone network + Q1 + volume
        s4.begin(12);                            // 2=b 3=c 4=e 5=treble 6=bass 7=tone wiper 8=vol top 9=out
        if(!toneByp){ s4.C(I,5,p.C9); s4.R(5,G,p.R5); s4.R(I,6,p.R8); s4.C(6,G,p.C8);
            rToU=s4.R(5,7,pot(1-tone)); rToL=s4.R(7,6,pot(tone)); s4.C(7,2,p.C3); }
        else {                                   // EHX '79 bypass: .1uF - 150k - .1uF into C3
            s4.C(I,5,.1e-6); s4.R(5,6,150e3); s4.C(6,7,.1e-6); s4.C(7,2,p.C3);
            s4.R(7,G,1e9); s4.R(6,G,1e9); }
        s4.R(V,2,p.R7); s4.R(2,G,p.R3); s4.R(V,3,p.R6); s4.R(4,G,p.R4);
        s4.C(3,8,p.C2); rVoU=s4.R(8,9,pot(1-vol)); rVoL=s4.R(9,G,pot(vol)); s4.R(9,G,1e6); s4.nn=10;
        s4.npn(3,2,4,p.hfe); s4.outA=9;
        const double c1=s1.dc(0,fs), c2=s2.dc(c1,fs), c3=s3.dc(c2,fs); s4.dc(c3,fs);
    }
    void setPots(double su,double to,double vo) {   // tone 1 = treble, as on the pedal
        if(op){ if(su!=sus){ sus=su; s3.setR(oSU,pot10(1-sus)); s3.setR(oSL,pot10(sus)); s3.build(fs); }
            const bool t=to!=tone&&!toneByp, v=vo!=vol; tone=to; vol=vo;
            if(t){ s4.setR(oTU,pot10(1-tone)); s4.setR(oTL,pot10(tone)); } if(v){ s4.setR(rVoU,pot(1-vol)); s4.setR(rVoL,pot(vol)); }
            if(t||v) s4.build(fs); return; }
        if(su!=sus){ sus=su; s1.setR(l1U,pot(1-sus)); s1.setR(l1L,pot(sus)); s1.build(fs);
                     s2.setR(rSusU,pot(1-sus)); s2.setR(rSusL,pot(sus)); s2.build(fs); }
        const bool t=to!=tone, v=vo!=vol; tone=to; vol=vo;
        if(t&&!toneByp){ s3.setR(l3U,pot(1-tone)); s3.setR(l3L,pot(tone)); s3.build(fs);
                         s4.setR(rToU,pot(1-tone)); s4.setR(rToL,pot(tone)); }
        if(v){ s4.setR(rVoU,pot(1-vol)); s4.setR(rVoL,pot(vol)); }
        if(v||(t&&!toneByp)) s4.build(fs);
    }
    inline double tick(double x){ return s4.tick(s3.tick(s2.tick(s1.tick(x)))); }
};
