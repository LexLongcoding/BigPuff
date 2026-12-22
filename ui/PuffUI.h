// Big Puff front panel: a 480x360 software pixel buffer, shared by the plugin and the standalone.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include "Assets.h"
#include "../dsp/Versions.h"

enum PuffParam { pSustain, pTone, pVolume, pToneBypass, pVersion, pInTrim, pOutTrim, pBypass, pInMeter, pOutMeter, pCount };

struct PuffHost {
    virtual ~PuffHost() {}
    virtual void uiBegin(int) {}  virtual void uiSet(int id,float v)=0;  virtual void uiEnd(int) {}
    // standalone only
    virtual bool hasAudioPage() const { return false; }
    virtual int  audioRows() { return 0; }
    virtual std::string audioLabel(int) { return ""; }
    virtual std::string audioValue(int) { return ""; }
    virtual void audioStep(int,int) {}
    virtual std::string audioStatus() { return ""; }
    virtual bool live() { return true; }
    virtual void setLive(bool) {}
};

struct PuffUI {
    enum { W=480, H=360 };
    enum Page { MAIN, PARTS, LOAD, SAVE, AUDIO };
    uint32_t px[W*H]; float v[pCount]={5,5,5,0,(float)kDefaultVersion,0,0,0,0,0};
    PuffHost &host; Page page=MAIN; int mx=-1,my=-1,drag=-1,hot=-1,press=-1; float dragV=0; int dragY=0; bool fine=false;
    double now=0,lastClick=-1; int lastTgt=-1;
    explicit PuffUI(PuffHost&h):host(h){ scanPresets(); curName="NYC STANDARD"; }

    // colors / primitives
    static constexpr uint32_t rgb(int r,int g,int b){ return 0xff000000u|(b<<16)|(g<<8)|r; }  // RGBA byte order
    static uint32_t mul(uint32_t c,float k){ int r=(c&255)*k,g=(c>>8&255)*k,b=(c>>16&255)*k; return rgb(std::min(r,255),std::min(g,255),std::min(b,255)); }
    const uint32_t BLACK=rgb(0,0,0),WHITE=rgb(244,240,255),RED=rgb(238,28,36),TEAL=rgb(32,178,164),MAG=rgb(255,26,204),
        YEL=rgb(255,224,32),BLUE=rgb(76,104,232),GREEN=rgb(40,190,60),GREY=rgb(120,118,126),ORNG=rgb(255,150,20),CREAM=rgb(250,240,214);
    void dot(int x,int y,uint32_t c){ if((unsigned)x<W&&(unsigned)y<H) px[y*W+x]=c; }
    void rect(int x,int y,int w,int h,uint32_t c){ for(int j=std::max(0,y);j<std::min<int>(H,y+h);j++) for(int i=std::max(0,x);i<std::min<int>(W,x+w);i++) px[j*W+i]=c; }
    void box(int x,int y,int w,int h,int t,uint32_t c){ rect(x,y,w,t,c);rect(x,y+h-t,w,t,c);rect(x,y,t,h,c);rect(x+w-t,y,t,h,c); }
    int text(int x,int y,const std::string&s,uint32_t c,int sx=1,int sy=1){
        for(unsigned char ch:s){ for(int r=0;r<8;r++) for(int b=0;b<8;b++) if(kFont[ch&127][r]>>b&1) rect(x+b*sx,y+r*sy,sx,sy,c); x+=8*sx; } return x; }
    void ctext(int cx,int y,const std::string&s,uint32_t c,int sx=1,int sy=1){ text(cx-(int)s.size()*4*sx,y,s,c,sx,sy); }
    bool in(int x,int y,int w,int h) const { return mx>=x&&my>=y&&mx<x+w&&my<y+h; }

    // ---------------------------------------------------------------- slot symbols, drawn in a 24x20 cell
    // r0..r1 clip rows; lit shades the reel drum
    struct Clip{ int y0,y1,cy; float hgt; } clip{0,H,0,0};
    void sdot(int x,int y,uint32_t c){ if(y<clip.y0||y>=clip.y1) return; if(clip.hgt>0) c=mul(c,shade(y)); dot(x,y,c); }
    float shade(int y) const { const float t=std::fabs(y+.5f-clip.cy)/clip.hgt; return t>=1?.25f:.25f+.75f*std::sqrt(1-t*t*.94f); }
    void ball(float cx,float cy,float rx,float ry,uint32_t c,uint32_t hi,uint32_t lo){
        for(int y=cy-ry-1;y<=cy+ry+1;y++) for(int x=cx-rx-1;x<=cx+rx+1;x++){ float dx=(x+.5f-cx)/rx,dy=(y+.5f-cy)/ry,d=dx*dx+dy*dy; if(d>1) continue;
            float hx=dx+.35f,hy=dy+.4f; sdot(x,y, hx*hx+hy*hy<.06f?hi : (dx*.6f+dy*.8f>.45f?lo:c)); } }
    void line(float x0,float y0,float x1,float y1,uint32_t c,int t=1){ int n=std::max(std::fabs(x1-x0),std::fabs(y1-y0))+1; for(int i=0;i<=n;i++){ int x=std::lround(x0+(x1-x0)*i/n),y=std::lround(y0+(y1-y0)*i/n); for(int a=0;a<t;a++)for(int b=0;b<t;b++) sdot(x+a,y+b,c);} }
    void stext(int x,int y,const char*s,uint32_t c,int sx,int sy){ for(;*s;s++,x+=8*sx) for(int r=0;r<8;r++)for(int b=0;b<8;b++) if(kFont[*s&127][r]>>b&1) for(int i=0;i<sx;i++)for(int j=0;j<sy;j++) sdot(x+b*sx+i,y+r*sy+j,c); }
    enum Sym { CHERRY,ORANGE,PLUM,BELL,MELON,BAR1,BAR2,BAR3,SEVEN,SEVENF,BOMB };
    void sym(int s,int x,int y,float k=1){       // top-left, scale 1 = 24x20
        auto X=[&](float a){return x+a*k;}; auto Y=[&](float a){return y+a*k;};
        const int t=k>1.2f?2:1;
        switch(s){
        case CHERRY: line(X(7),Y(11),X(13),Y(2),GREEN,t); line(X(17),Y(12),X(13),Y(2),GREEN,t);
            ball(X(17.5f),Y(4),4.5f*k,2.2f*k,GREEN,rgb(150,240,120),rgb(20,120,40));
            ball(X(7),Y(14),5*k,5*k,RED,WHITE,rgb(150,0,20)); ball(X(17),Y(15),5*k,4.8f*k,RED,WHITE,rgb(150,0,20)); break;
        case ORANGE: ball(X(12),Y(11),9*k,8.4f*k,ORNG,rgb(255,236,160),rgb(214,104,0)); ball(X(13),Y(2.5f),3*k,1.6f*k,GREEN,GREEN,GREEN); break;
        case PLUM: ball(X(12),Y(11),10*k,7.6f*k,BLUE,rgb(200,214,255),rgb(40,50,160)); line(X(12),Y(4),X(14),Y(1),GREEN,t); break;
        case BELL: ball(X(12),Y(8),6*k,6.5f*k,YEL,WHITE,ORNG); for(int j=0;j<7*k;j++){ int w=(6+j*.55f/k)*k; for(int i=-w;i<=w;i++) sdot(X(12)+i,Y(8)+j,i>w*.45f?ORNG:YEL);} line(X(2),Y(15),X(21),Y(15),ORNG,t); ball(X(12),Y(17),2.4f*k,2*k,ORNG,YEL,rgb(180,80,0)); break;
        case MELON: for(int j=0;j<15*k;j++) for(int i=-11*k;i<11*k;i++){ float a=(i+.5f)/(11*k),b=(j+.5f)/(14*k),d=a*a+b*b; if(d>1) continue; int sd=((int)(i/k+30)%5==0&&(int)(j/k)%4==2&&d<.5f); sdot(X(12)+i,Y(3)+j,d>.86f?rgb(16,130,40):d>.7f?rgb(190,240,150):sd?BLACK:RED); } break;
        case BAR1: case BAR2: case BAR3: { int n=s-BAR1+1; float h=n==1?9:n==2?8:6; for(int q=0;q<n;q++){ int y0=Y(10-(n*h+(n-1))/2+q*(h+1)),hh=h*k; for(int j=0;j<hh;j++)for(int i=0;i<24*k;i++) sdot(x+i,y0+j,(j==0||j==hh-1||i==0||i>=24*k-1)?YEL:rgb(36,30,120));
                if(n<3||k>1.2f) stext(X(12)-12,y0+(hh-8)/2,"BAR",WHITE,1,1); else for(int i=4;i<20;i++) sdot(X(i),y0+hh/2,WHITE); } } break;
        case SEVEN: case SEVENF: { if(s==SEVENF) for(int f=0;f<5;f++){ float a=std::sin(now*9+f*1.7f)*1.5f; ball(X(4+f*4),Y(5+a),2.6f*k,5*k,ORNG,YEL,RED); }
            static const char*S[]={"#############","#############","##.......####","........####.",".......####..","......####...",".....####....","....#####....","...#####.....","...#####.....","...#####.....","...#####.....","...#####.....","...#####....."};
            for(int pass=0;pass<2;pass++) for(int j=0;j<14*k;j++)for(int i=0;i<13*k;i++) if(S[(int)(j/k)][(int)(i/k)]=='#') sdot(X(6)+i+(pass?0:t),Y(3)+j+(pass?0:t),pass?(s==SEVENF?rgb(255,60,90):RED):(s==SEVENF?WHITE:rgb(110,0,20))); } break;
        case BOMB: { ball(X(12),Y(13),7*k,6.8f*k,RED,WHITE,rgb(140,0,20)); for(int i=-2*k;i<=2*k;i++)for(int j=0;j<2.5f*k;j++) sdot(X(12)+i,Y(5)+j,rgb(90,90,110)); line(X(12),Y(5),X(15),Y(1),GREEN,t); line(X(15),Y(1),X(19),Y(2),GREEN,t);
            float f=1.6f+std::sin(now*17)*.7f; ball(X(20),Y(3),(f+1)*k,(f+1)*k,ORNG,YEL,ORNG); ball(X(20),Y(3),f*k*.6f,f*k*.6f,YEL,WHITE,YEL); } break;
        }
    }
    // ---------------------------------------------------------------- buttons
    struct Btn{ int id,x,y; const char*a; std::string b; uint32_t c; bool lit; };
    enum { bParts=100,bPower,bTone,bSpin,bAudio,bLoad,bSave,bNext,bPrev,bLive, bRow=200,bDel=300,bKey=400,bOK=460,bBack=461,bRub=462,bUp=463,bDn=464,bAL=500,bAR=520,bVer=600,bRand };
    std::vector<Btn> buttons(){
        std::vector<Btn> b; const int L=5,R=419;
        const bool sa=host.hasAudioPage(); const int st=sa?68:80,y0=sa?14:26;
        b.push_back({bPower,L,y0,"POWER",v[pBypass]<.5f?"ON":"OFF",rgb(214,20,28),v[pBypass]<.5f});
        b.push_back({bTone,L,y0+st,"TONE",v[pToneBypass]<.5f?"IN":"BYPASS",rgb(30,40,214),v[pToneBypass]<.5f});
        b.push_back({bSpin,L,y0+2*st,"SPIN","",rgb(226,110,16),true});
        b.push_back({bParts,L,y0+3*st,"PARTS","",rgb(96,96,104),page==PARTS});
        if(sa) b.push_back({bAudio,L,y0+4*st,"AUDIO","SETUP",rgb(96,96,104),page==AUDIO});
        if(sa) b.push_back({bLive,R,y0,"LIVE",host.live()?"ON":"OFF",rgb(20,160,60),host.live()||std::fmod(now,1.0)<.5});
        const int o=sa?1:0;
        b.push_back({bSave,R,y0+o*st,"SAVE","",rgb(226,110,16),true}); b.push_back({bLoad,R,y0+(1+o)*st,"LOAD","",rgb(30,40,214),true});
        b.push_back({bNext,R,y0+(2+o)*st,"NEXT","",rgb(214,20,28),true}); b.push_back({bPrev,R,y0+(3+o)*st,"PREV","",rgb(214,20,28),true});
        return b;
    }
    void drawBtn(const Btn&b){
        const int w=56,h=44; const bool dn=press==b.id&&hot==b.id; const float k=(b.lit?1.f:.42f)*(hot==b.id?1.15f:1)*(dn?.8f:1);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){ const int ex=std::min(i,w-1-i),ey=std::min(j,h-1-j); if(ex+ey<4) continue;
            float s = ex<2||ey<2 ? .45f : (j<6||i<4)&&!dn ? 1.45f : j>h-7||i>w-5 ? .62f : 1.05f-.25f*j/h; dot(b.x+i,b.y+j,mul(b.c,s*k)); }
        const uint32_t c=b.lit?WHITE:rgb(168,164,170); const int d=dn?1:0;
        if(b.b.empty()) ctext(b.x+w/2+d,b.y+14+d,b.a,c,1,2);
        else { ctext(b.x+w/2+d,b.y+8+d,b.a,c,1,2); ctext(b.x+w/2+d,b.y+28+d,b.b,b.lit?YEL:c); }
    }
    // ---------------------------------------------------------------- main page
    static constexpr int RX(int i){ return 80+i*110; }                 // reels: 100 x 80
    enum { RY=207, RH=80, RWd=100, CELL=44 };
    float spinT=-1, spinTo[3]={0,0,0}, spinFrom[3]={0,0,0}; int spinVer=0; int lastTick=-1;
    float reelPos(int i) const { if(spinT<0) return v[i];
        const float dur=.7f+i*.35f, t=std::min(1.f,(float)(now-spinT)/dur), e=1-(1-t)*(1-t)*(1-t); return spinFrom[i]+(spinTo[i]+22+11*i-spinFrom[i])*e; }
    void reel(int i){
        const int x=RX(i),cy=RY+RH/2; const float pos=reelPos(i); const bool dead=(i==1&&v[pToneBypass]>.5f)||v[pBypass]>.5f;
        clip={RY,RY+RH,cy,RH/2.f+3};
        for(int y=RY;y<RY+RH;y++)for(int k=0;k<RWd;k++) dot(x+k,y,mul(CREAM,shade(y)));
        static const int order[11]={CHERRY,CHERRY,ORANGE,PLUM,BELL,MELON,BAR1,BAR2,BAR3,SEVEN,SEVENF};
        const int base=(int)std::floor(pos);
        for(int d=-2;d<=2;d++){ const int cell=base+d; if(spinT<0&&(cell<0||cell>10)) continue;
            const int n=((cell%11)+11)%11; const int yy=cy+(int)std::lround((cell-pos)*CELL);
            for(int k=4;k<RWd-4;k++) sdot(x+k,yy+CELL/2,rgb(206,190,150));
            sym(order[n],x+9,yy-16,1.6f); char t[4]; std::snprintf(t,4,"%d",n); stext(x+(n>9?58:66),yy-12,t,rgb(30,20,60),n>9?2:3,3); }
        clip={0,H,0,0};
        if(dead) for(int y=RY;y<RY+RH;y++)for(int k=0;k<RWd;k++) if((k+y)&1) dot(x+k,y,BLACK);
        for(int k=0;k<6;k++){ rect(x-6+k,cy-5+k,1,11-2*k,YEL); rect(x+RWd+5-k,cy-5+k,1,11-2*k,YEL); }
        box(x-1,RY-1,RWd+2,RH+2,1,hot==i||drag==i?YEL:GREY);
        if(i==1&&v[pToneBypass]>.5f){ rect(x+14,cy-8,72,16,BLACK); box(x+14,cy-8,72,16,1,RED); ctext(x+50,cy-4,"BYPASSED",RED); }
        static const char*nm[]={"SUSTAIN","TONE","VOLUME"}; ctext(x+RWd/2,RY-11,nm[i],WHITE);
        char t[8]; const float val=spinT<0?v[i]:std::fmod(pos,11.f); std::snprintf(t,8,"%.1f",std::min(val,10.f)); ctext(x+RWd/2,RY+RH+3,t,RED,1,2);
    }
    void rowRect(int i,int&x,int&y) const { x=i<5?74:244; y=82+(i%5)*20; }
    void meter(int x,int y,float pk){ const float db=20*std::log10(std::max(pk,1e-5f)); for(int i=0;i<18;i++){ const float th=-51+i*3; const bool on=db>=th; const uint32_t c=th>=-3?RED:th>=-12?YEL:GREEN; rect(x+i*6,y,5,6,on?c:mul(c,.2f)); } }
    void trim(int x,const char*nm,int id){
        const bool h=hot==id||drag==id; char t[16]; std::snprintf(t,16,"%+.1fDB",v[id]); text(x,321,nm,TEAL); text(x+108-8*(int)std::string(t).size(),321,t,h?YEL:RED); rect(x+48,331,60,1,h?YEL:rgb(60,20,30));
        meter(x,336,v[id==pInTrim?pInMeter:pOutMeter]); }
    void frame(){
        ctext(240,3,"FOR AMPLIFICATION ONLY",WHITE);
        // marquee
        rect(72,14,336,42,rgb(150,170,255)); rect(74,16,332,38,rgb(64,88,224)); 
        for(int x=78;x<404;x+=10){ const bool on=((int)(now*5)+x/10)%3==0; rect(x,17,2,2,on?YEL:rgb(120,110,60)); rect(x,51,2,2,on?YEL:rgb(120,110,60)); }
        const int tw=kBigW+kPuffW+54, x0=240-tw/2;
        auto big=[&](const char**g,int w,int h,int x){ const int y=35-h/2; for(int q=0;q<3;q++) for(int j=0;j<h;j++)for(int i=0;i<w;i++) if(g[j][i]=='#'){
            if(q==0){ for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++) dot(x+i+a+3,y+j+b+2,rgb(20,16,80)); } else if(q==1){ for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++) dot(x+i+a,y+j+b,rgb(190,0,40)); }
            else dot(x+i,y+j,j<h*.45f?WHITE:j<h*.55f?rgb(255,214,240):rgb(255,170,214)); } };
        big(kBig,kBigW,kBigH,x0); big(kPuff,kPuffW,kPuffH,x0+kBigW+54);
        sym(BOMB,x0+kBigW+6,18,1.65f);
        static const char*sub="F U Z Z S T O R T I O N"; ctext(240,60,sub,YEL);
    }
    void mainPage(){
        frame();
        box(70,74,340,112,2,TEAL); rect(170,72,140,8,BLACK); ctext(240,71,"PICK YOUR PUFF",WHITE);
        static const int S[]={BELL,PLUM,SEVEN,SEVENF,ORANGE,BAR3,BAR1,MELON,BAR2,CHERRY};
        for(int i=0;i<kNumVersions;i++){ int x,y; rowRect(i,x,y); const bool sel=(int)std::lround(v[pVersion])==i, h=hot==bVer+i;
            if(sel){ rect(x,y,162,20,rgb(110,8,84)); box(x,y,162,20,1,MAG); } else if(h) box(x,y,162,20,1,GREY);
            sym(S[i],x+3,y,.95f);
            text(x+32,y+2,kVersions[i].name,sel?YEL:WHITE); text(x+32,y+11,kVersions[i].year,RED); if(sel) text(x+72,y+11,"PLAYING",std::fmod(now,1.2)<.8?WHITE:MAG); }
        rect(70,191,340,121,MAG); rect(72,193,336,117,BLACK); for(int i=0;i<3;i++) reel(i);
        trim(72,"INPUT",pInTrim); trim(300,"OUTPUT",pOutTrim);
        rect(188,319,104,25,rgb(16,14,40)); box(188,319,104,25,1,BLUE); ctext(240,322,"PRESET",TEAL); ctext(240,333,curName.substr(0,12),WHITE);
        ctext(240,349,hint(),rgb(130,124,150));
    }
    std::string hint() const {
        if(flash>now) return flashMsg;
        if(host.hasAudioPage()&&!host.live()) return "PRESS LIVE TO HEAR YOUR INPUT";
        if(hot>=0&&hot<3) return "DRAG OR SCROLL. DOUBLE-CLICK = 5";
        if(hot==pInTrim) return "MATCH INPUT TO YOUR GUITAR LEVEL";
        if(hot==pOutTrim) return "OUTPUT TRIM";
        if(hot==bSpin) return "RANDOM SUSTAIN, TONE AND PEDAL";
        if(hot==bTone) return "TONE STACK IN / BYPASSED";
        if(hot==bParts) return "SHOW THIS PEDAL'S COMPONENTS";
        if(hot>=bVer&&hot<bVer+kNumVersions) return kVersions[hot-bVer].trace;
        return "TRANSISTOR-LEVEL FUZZ";
    }
    double flash=0; std::string flashMsg; void say(const std::string&s){ flashMsg=s; flash=now+2; }

    // ---------------------------------------------------------------- overlay pages
    void pageFrame(const std::string&t){ frame(); box(70,74,340,282,2,TEAL); const int w=t.size()*8+12; rect(240-w/2,72,w,8,BLACK); ctext(240,71,t,WHITE); }
    static std::string val(double x,bool cap){ char b[16]; if(cap){ if(x<9.9e-10) std::snprintf(b,16,"%gPF",std::round(x*1e13)/10); else if(x<9e-8) std::snprintf(b,16,"%gNF",std::round(x*1e11)/100); else std::snprintf(b,16,"%gUF",std::round(x*1e9)/1000);} else if(x>=1000) std::snprintf(b,16,"%gK",x/1000); else std::snprintf(b,16,"%gR",x); return b; }
    void partsPage(){
        const PuffVersion&p=kVersions[(int)std::lround(v[pVersion])]; pageFrame(std::string(p.name)+" "+p.year);
        struct E{const char*n;double x;bool c;}; const auto&o=kOp;
        auto col=[&](int x,int y,const char*t,const std::vector<E>&l){ text(x,y,t,YEL); y+=12; for(auto&q:l){ text(x,y,q.n,TEAL); text(x+32,y,val(q.x,q.c),WHITE); y+=11; } };
        const bool schottky=p.diodeN<1.3;
        auto dio=[&](int x,int y,const char*n){ text(x,y,n,TEAL); text(x+40,y,p.diode,RED); };
        auto semis=[&](const char*t,const char*n){ text(302,208,t,YEL); text(302,220,p.transistor,WHITE); text(302,236,"DIODES",YEL); text(302,248,std::string(p.diode)+" "+n,WHITE); text(302,259,schottky?"SCHOTTKY":"SILICON",GREY); text(302,275,"POTS",YEL); };
        if(p.opamp){
            col(82,88,"IC1A BOOST",{{"C1",o.C1,1},{"R1",o.R1,0},{"R2",o.R2,0}}); col(192,88,"IC1B FILTER",{{"R3",o.R3,0},{"R4",o.R4,0},{"C2",o.C2,1},{"C3",o.C3,1},{"R5",o.R5,0},{"R6",o.R6,0},{"C4",o.C4,1},{"R8",o.R8,0}});
            col(302,88,"IC2 CLIP",{{"C6",o.C6,1},{"R9",o.R9,0},{"C7",o.C7,1},{"R10",o.R10,0}}); col(82,208,"TONE",{{"C9",o.C9,1},{"R12",o.R12,0},{"C8",o.C8,1},{"R11",o.R11,0},{"C10",o.C10,1}});
            col(192,208,"BYPASS/OUT",{{"C11",o.C11,1},{"R13",o.R13,0},{"R14",o.R14,0},{"R15",o.R15,0}});
            dio(302,144,"D2-7"); semis("OP-AMPS","X6"); text(302,287,"SUS/TONE 10K",WHITE); text(302,298,"VOLUME 100K",WHITE);
            ctext(240,309,p.trace,RED); ctext(240,321,"VALUES PER AIONFX.COM SCHEMATIC",GREY); ctext(240,331,"AND TAGBOARDEFFECTS LAYOUT",GREY); ctext(240,343,"CLICK TO GO BACK",WHITE); return; }
        const std::vector<E> a={{"R2",p.R2,0},{"C1",p.C1,1},{"R14",p.R14,0},{"R9",p.R9,0},{"C10",p.C10,1},{"R13",p.R13,0},{"R22",p.R22,0},{"C4",p.C4,1},{"R23",p.R23,0}},
        b={{"C5",p.C5,1},{"R19",p.R19,0},{"R20",p.R20,0},{"R17",p.R17,0},{"C12",p.C12,1},{"C6",p.C6,1},{"R18",p.R18,0},{"R21",p.R21,0}},
        c={{"C13",p.C13,1},{"R12",p.R12,0},{"R16",p.R16,0},{"R15",p.R15,0},{"C11",p.C11,1},{"C7",p.C7,1},{"R11",p.R11,0},{"R10",p.R10,0}},
        d={{"C9",p.C9,1},{"R5",p.R5,0},{"R8",p.R8,0},{"C8",p.C8,1}}, e={{"C3",p.C3,1},{"R7",p.R7,0},{"R3",p.R3,0},{"R6",p.R6,0},{"R4",p.R4,0},{"C2",p.C2,1}};
        col(82,88,"Q4 BOOST",a); col(192,88,"Q3 CLIP",b); col(302,88,"Q2 CLIP",c); col(82,208,"TONE",d); col(192,208,"Q1 RECOVERY",e);
        dio(192,188,"D3/4"); dio(302,188,"D1/2"); semis("TRANSISTORS","X4"); text(302,287,"100K LIN X3",WHITE);
        ctext(240,309,p.trace,RED); ctext(240,321,"CIRCUIT TRACES BY KIT RAE",GREY); ctext(240,331,"BIGMUFFPAGE.COM",GREY); ctext(240,343,"CLICK TO GO BACK",WHITE);
    }
    struct Preset{ std::string name; float s,t,o; int byp,ver; std::filesystem::path file; };
    std::vector<Preset> presets; std::string curName,edit; int scroll=0,askDel=-1;
    static std::vector<Preset> factory(){ return {
        {"NYC STANDARD",5,5,5,0,9,{}},{"WALL OF PUFF",9,4,5,0,2,{}},{"VIOLET LEAD",8,5.5f,6,0,3,{}},{"TRI CREAM",7,4.5f,5,0,1,{}},{"PROTO SPIT",10,6.5f,5,0,0,{}},
        {"CHIP CRUNCH",8,6,5,0,4,{}},{"SIBERIA BASS",6,2.5f,6,0,7,{}},{"CIVIL UNREST",8.5f,6,5,0,6,{}},{"BLACK ICE",7.5f,7,5,0,8,{}},{"MIDS JACKPOT",8,5,5,1,5,{}},{"LIGHT PUFF",1.5f,5,8,0,7,{}} }; }
    static std::filesystem::path presetDir(){
        namespace fs=std::filesystem; fs::path b;
       #ifdef _WIN32
        if(const wchar_t*a=_wgetenv(L"APPDATA")) b=a;
       #elif defined(__APPLE__)
        if(const char*h=getenv("HOME")) b=fs::path(h)/"Library"/"Application Support";
       #else
        if(const char*x=getenv("XDG_CONFIG_HOME")) b=x; else if(const char*h=getenv("HOME")) b=fs::path(h)/".config";
       #endif
        return b/"Big Puff"/"Presets"; }
    void scanPresets(){
        presets=factory(); std::error_code ec; std::vector<Preset> u;
        for(std::filesystem::directory_iterator it(presetDir(),ec),end; !ec&&it!=end; it.increment(ec)){
            if(it->path().extension()!=".puff") continue; std::ifstream f(it->path()); std::string k; Preset p{"",5,5,5,0,kDefaultVersion,it->path()}; 
            while(f>>k){ if(k=="name"){ std::getline(f>>std::ws,p.name); while(!p.name.empty()&&(p.name.back()=='\r'||p.name.back()==' ')) p.name.pop_back(); } else if(k=="version"){ std::string s; std::getline(f>>std::ws,s); for(int i=0;i<kNumVersions;i++) if(s.compare(0,std::string(kVersions[i].name).size(),kVersions[i].name)==0) p.ver=i; } else { std::string s; f>>s; const float q=std::strtof(s.c_str(),nullptr);
                if(k=="sustain")p.s=q; else if(k=="tone")p.t=q; else if(k=="volume")p.o=q; else if(k=="tonebypass")p.byp=q>.5f; } }
            auto c=[](float&z){ if(!(z>=0)) z=0; if(z>10) z=10; }; c(p.s);c(p.t);c(p.o); p.ver=std::min(std::max(p.ver,0),kNumVersions-1);
            for(char&ch:p.name) if((unsigned char)ch<32||(unsigned char)ch>126) ch='?';
            if(p.name.size()>12) p.name.resize(12); if(!p.name.empty()) u.push_back(p); }
        std::sort(u.begin(),u.end(),[](const Preset&a,const Preset&b){return a.name<b.name;}); presets.insert(presets.end(),u.begin(),u.end()); }
    bool match(const Preset&p) const { return std::fabs(p.s-v[0])<.02f&&std::fabs(p.t-v[1])<.02f&&std::fabs(p.o-v[2])<.02f&&(p.byp!=0)==(v[pToneBypass]>.5f)&&p.ver==(int)std::lround(v[pVersion]); }
    int curIdx() const { for(size_t i=0;i<presets.size();i++) if(match(presets[i])&&presets[i].name==curName) return i; for(size_t i=0;i<presets.size();i++) if(match(presets[i])) return i; return -1; }
    void set(int id,float x){ v[id]=x; host.uiSet(id,x); }
    void once(int id,float x){ host.uiBegin(id); set(id,x); host.uiEnd(id); }
    void apply(int i){ if(presets.empty()) return; const int n=presets.size(); i=((i%n)+n)%n; const Preset p=presets[i]; spinT=-1; once(pSustain,p.s);once(pTone,p.t);once(pVolume,p.o);once(pToneBypass,p.byp);once(pVersion,p.ver); curName=p.name; lastIdx=i; say("LOADED "+p.name); }
    int lastIdx=0;
    bool savePreset(){
        while(!edit.empty()&&edit.back()==' ') edit.pop_back(); if(edit.empty()){ say("ENTER A NAME FIRST"); return false; }
        for(auto&f:factory()) if(f.name==edit){ say("THAT IS A FACTORY NAME"); return false; }
        std::error_code ec; std::filesystem::create_directories(presetDir(),ec); std::string fn=edit; for(char&c:fn) if(c==' ') c='_';
        const auto path=presetDir()/("P_"+fn+".puff");   // prefix avoids reserved Windows names such as CON
        { std::ofstream f(path); char b[200]; auto n=[](float x){ int q=std::lround(x*1000); char s[24]; std::snprintf(s,24,"%d.%03d",q/1000,q%1000); return std::string(s); };
          std::snprintf(b,200,"name %s\nsustain %s\ntone %s\nvolume %s\ntonebypass %d\nversion %s\n",edit.c_str(),n(v[0]).c_str(),n(v[1]).c_str(),n(v[2]).c_str(),v[pToneBypass]>.5f,kVersions[(int)std::lround(v[pVersion])].name); f<<b; f.close(); if(!f){ say("COULD NOT WRITE PRESET FILE"); return false; } }
        curName=edit; scanPresets(); for(size_t i=0;i<presets.size();i++) if(presets[i].name==edit&&!presets[i].file.empty()) lastIdx=i; say("SAVED "+edit); return true; }
    void loadPage(){
        pageFrame("LOAD PRESET"); const int n=presets.size(); scroll=std::max(0,std::min(scroll,n-13));
        for(int r=0;r<13&&r+scroll<n;r++){ const Preset&p=presets[r+scroll]; const int y=86+r*18; const bool h=hot==bRow+r;
            if(h) rect(78,y,298,16,rgb(60,10,50)); text(84,y+4,p.name,match(p)?YEL:WHITE); text(188,y+4,kVersions[p.ver].name,RED); if(p.file.empty()) text(304,y+4,"FACTORY",GREY); else text(304,y+4,askDel==r+scroll?"SURE?":"DELETE",hot==bDel+r||askDel==r+scroll?YEL:ORNG); }
        if(n>13){ text(386,88,"^",hot==bUp?YEL:WHITE,2,2); text(386,300,"v",hot==bDn?YEL:WHITE,2,2); const int th=180*13/n; rect(393,110,2,180,GREY); rect(391,110+(180-th)*scroll/(n-13),6,th,MAG); }
        ctext(240,328,flash>now?flashMsg:"CLICK A PRESET TO LOAD IT",TEAL); ctext(240,342,"BACK",hot==bBack?YEL:WHITE);
    }
    static const char*keys(){ return "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+! "; }
    void savePage(){
        pageFrame("SAVE PRESET"); ctext(240,92,"ENTER YOUR NAME",YEL); 
        for(int i=0;i<12;i++){ const int x=240-12*11+i*22; rect(x+2,132,18,2,i==(int)edit.size()&&std::fmod(now,.8)<.4?YEL:GREY); if(i<(int)edit.size()) text(x+3,112,edit.substr(i,1),RED,2,2); }
        for(int i=0;i<40;i++){ const int x=88+(i%10)*31,y=150+(i/10)*28; const bool h=hot==bKey+i; rect(x,y,26,23,h?rgb(110,8,84):rgb(24,22,60)); box(x,y,26,23,1,h?MAG:BLUE); if(i==39) rect(x+6,y+16,14,2,WHITE); else text(x+6,y+4,std::string(1,keys()[i]),WHITE,2,2); }
        auto b=[&](int id,int x,const char*t,uint32_t c){ rect(x,276,88,30,mul(c,hot==id?1:.6f)); box(x,276,88,30,1,WHITE); ctext(x+44,284,t,WHITE,1,2); };
        b(bRub,88,"RUB",ORNG); b(bBack,196,"CANCEL",GREY); b(bOK,304,"SAVE",RED);
        ctext(240,320,std::string(kVersions[(int)std::lround(v[pVersion])].name),MAG); ctext(240,336,flash>now?flashMsg:"CLICK LETTERS OR TYPE",TEAL);
    }
    void audioPage(){
        pageFrame("AUDIO SETUP"); const int n=host.audioRows();
        for(int i=0;i<n;i++){ const int y=90+i*36; text(84,y,host.audioLabel(i),TEAL); rect(84,y+10,312,18,rgb(16,14,40)); box(84,y+10,312,18,1,BLUE);
            text(90,y+15,"<",hot==bAL+i?YEL:RED); text(382,y+15,">",hot==bAR+i?YEL:RED); std::string s=host.audioValue(i); for(char&c:s) if((unsigned char)c<32||(unsigned char)c>126) c='?'; if(s.size()>33) s=s.substr(0,30)+"..."; ctext(240,y+15,s,WHITE); }
        ctext(240,276,host.audioStatus(),YEL); ctext(240,296,"USE HEADPHONES, NOT SPEAKERS, WHEN",RED); ctext(240,306,"PLAYING THROUGH A BUILT-IN MIC",RED); ctext(240,340,"BACK",hot==bBack?YEL:WHITE);
    }
    // ---------------------------------------------------------------- frame + events
    void render(double t){
        now=t; if(spinT>=0&&now-spinT>1.45){ spinT=-1; for(int i=0;i<2;i++) once(i,spinTo[i]); once(pVersion,spinVer); say(std::string(kVersions[spinVer].name)+" "+kVersions[spinVer].year); }
        if(spinT>=0){ const int k=(int)((now-spinT)*12); if(k!=lastTick){ lastTick=k; v[pVersion]=k%kNumVersions; } }
        else { const int c=curIdx(); if(c>=0) curName=presets[c].name; else if(!curName.empty()&&curName!="EDITED"){ curName="EDITED"; } }
        std::fill(px,px+W*H,rgb(8,7,10)); rect(66,0,348,H,BLACK); for(int y=0;y<H;y++){ dot(66,y,rgb(44,42,50)); dot(413,y,rgb(44,42,50)); }
        for(auto&b:buttons()) drawBtn(b);
        switch(page){ case MAIN: mainPage(); break; case PARTS: partsPage(); break; case LOAD: loadPage(); break; case SAVE: savePage(); break; case AUDIO: audioPage(); break; }
    }
    int hit(){
        for(auto&b:buttons()) if(in(b.x,b.y,56,44)) return b.id;
        if(page==MAIN){ for(int i=0;i<3;i++) if(in(RX(i)-6,RY-12,RWd+12,RH+32)) return i;
            for(int i=0;i<kNumVersions;i++){ int x,y; rowRect(i,x,y); if(in(x,y,162,20)) return bVer+i; }
            if(in(70,316,114,30)) return pInTrim; if(in(298,316,112,30)) return pOutTrim; if(in(188,319,104,25)) return bLoad; }
        else if(page==PARTS){ if(in(68,60,344,300)) return bBack; }
        else if(page==LOAD){ for(int r=0;r<13&&r+scroll<(int)presets.size();r++){ const int y=86+r*18; if(!presets[r+scroll].file.empty()&&in(300,y,56,18)) return bDel+r; if(in(78,y,300,18)) return bRow+r; }
            if(in(382,84,24,24)) return bUp; if(in(382,296,24,24)) return bDn; if(in(200,336,80,18)) return bBack; }
        else if(page==SAVE){ for(int i=0;i<40;i++) if(in(88+(i%10)*31,150+(i/10)*28,26,23)) return bKey+i; if(in(88,276,88,30)) return bRub; if(in(196,276,88,30)) return bBack; if(in(304,276,88,30)) return bOK; }
        else if(page==AUDIO){ for(int i=0;i<host.audioRows();i++){ const int y=100+i*36; if(in(84,y,156,18)) return bAL+i; if(in(240,y,156,18)) return bAR+i; } if(in(200,334,80,18)) return bBack; }
        return -1;
    }
    static bool isTrim(int d){ return d==pInTrim||d==pOutTrim; }
    static float clampP(int id,float x){ return isTrim(id)?std::min(24.f,std::max(-24.f,x)):std::min(10.f,std::max(0.f,x)); }
    void motion(int x,int y){ mx=x;my=y; if(drag>=0){ const float per=isTrim(drag)?.2f:10.f/220; set(drag,clampP(drag,dragV+(dragY-y)*per*(fine?.2f:1))); hot=drag; } else hot=hit(); }
    void scrollBy(int x,int y,float d){ mx=x;my=y; const int h=hit(); if(page==LOAD){ scroll-=d>0?1:-1; askDel=-1; return; } if(spinT<0&&page==MAIN&&((h>=0&&h<3)||isTrim(h))) once(h,clampP(h,std::round((v[h]+(d>0?1:-1)*(fine?.1f:isTrim(h)?.5f:.25f))*100)/100)); }
    void mouse(bool down,int x,int y){
        mx=x;my=y; const int h=hot=hit();
        if(!down){ if(drag>=0){ host.uiEnd(drag); drag=-1; press=-1; return; } const int p=press; press=-1; if(p>=0&&p==h) click(h); return; }
        press=h; if(page==MAIN&&spinT<0&&((h>=0&&h<3)||isTrim(h))){
            if(lastTgt==h&&now-lastClick<.35){ lastTgt=-1; once(h,isTrim(h)?0:5); press=-1; return; }
            lastTgt=h; lastClick=now; drag=h; dragV=v[h]; dragY=y; host.uiBegin(h); }
    }
    void click(int h){
        if(h!=bDel+askDel-scroll) askDel=-1;
        if(h>=bVer&&h<bVer+kNumVersions){ if(spinT<0) once(pVersion,h-bVer); return; }
        if(h>=bAL&&h<bAL+20){ host.audioStep(h-bAL,-1); return; } if(h>=bAR&&h<bAR+20){ host.audioStep(h-bAR,1); return; }
        if(h>=bKey&&h<bKey+40){ key(keys()[h-bKey]); return; }
        if(h>=bDel&&h<bDel+13){ const int i=h-bDel+scroll; if(askDel==i){ std::error_code ec; std::filesystem::remove(presets[i].file,ec); say(ec?"COULD NOT DELETE":"DELETED "+presets[i].name); scanPresets(); askDel=-1; } else askDel=i; return; }
        if(h>=bRow&&h<bRow+13){ apply(h-bRow+scroll); page=MAIN; return; }
        if(spinT>=0) return;
        switch(h){
        case bPower: once(pBypass,v[pBypass]<.5f); break; case bTone: once(pToneBypass,v[pToneBypass]<.5f); break;
        case bParts: page=page==PARTS?MAIN:PARTS; break; case bAudio: page=page==AUDIO?MAIN:AUDIO; break; case bLive: host.setLive(!host.live()); break;
        case bLoad: scanPresets(); page=page==LOAD?MAIN:LOAD; break; case bSave: if(page==SAVE) page=MAIN; else { page=SAVE; edit=""; for(size_t i=0;i<presets.size();i++) if(presets[i].name==curName&&!presets[i].file.empty()) edit=curName; } break;
        case bNext: case bPrev: { const int c=curIdx(); apply((c>=0?c:lastIdx)+(h==bNext?1:-1)); } break;
        case bSpin: page=MAIN; for(int i=0;i<3;i++){ spinFrom[i]=v[i]; spinTo[i]=i==2?v[2]:(std::rand()%101)/10.f; } spinVer=std::rand()%kNumVersions; spinT=now; lastTick=-1; break;
        case bOK: if(savePreset()) page=MAIN; break; case bBack: page=MAIN; break; case bRub: if(!edit.empty()) edit.pop_back(); break; case bUp: scroll--; break; case bDn: scroll++; break;
        }
    }
    bool key(int c){                             // true if consumed
        if(page!=SAVE){ if(c==27&&page!=MAIN){ page=MAIN; return true; } return false; }
        if(c==8||c==127){ if(!edit.empty()) edit.pop_back(); return true; } if(c==13||c==10){ if(savePreset()) page=MAIN; return true; } if(c==27){ page=MAIN; return true; }
        if(c>='a'&&c<='z') c-=32; for(const char*k=keys();*k;k++) if(*k==c){ if(edit.size()<12) edit+=(char)c; return true; } return false;
    }
    // 2x upscale with scanlines, for a 960x720 window texture
    void present(uint32_t*out) const { for(int y=0;y<H;y++) for(int x=0;x<W;x++){ const uint32_t c=px[y*W+x]; uint32_t*o=out+y*2*W*2+x*2; o[0]=o[1]=c; const bool crt=x>66&&x<413; const uint32_t d=crt?(((c&0xfefefe)>>1)+((c&0xfcfcfc)>>2))|0xff000000u:c; o[W*2]=o[W*2+1]=d; } }
};
