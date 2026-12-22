// Stand-alone Big Puff: guitar in -> fuzz -> headphones, no DAW needed.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#include "../third_party/miniaudio.h"
#include "Application.hpp"
#include "StandaloneWindow.hpp"
#include "../ui/GLView.h"
#include "../dsp/Processor.h"
#include <chrono>
USE_NAMESPACE_DGL

struct Audio {
    ma_context ctx{}; ma_device dev{}; bool ctxOk=false,devOk=false; std::vector<ma_device_info> in,out;
    int iIn=0,iOut=0,iCh=0,iBuf=1,excl=0; std::string err="STARTING"; std::atomic<bool> live{false}; Processor proc; std::atomic<float> par[pCount]; float gate=0;
    static constexpr int bufs[4]={64,128,256,512};
    Audio(){ const float d[pCount]={5,5,5,0,(float)kDefaultVersion,0,0,0,0,0}; for(int i=0;i<pCount;i++) par[i]=d[i]; }
    Params params() const { Params p; p.sustain=par[pSustain];p.tone=par[pTone];p.volume=par[pVolume];p.toneBypass=par[pToneBypass]>.5f;p.version=(int)std::lround(par[pVersion]);p.inTrim=par[pInTrim];p.outTrim=par[pOutTrim];p.bypass=par[pBypass]>.5f; return p; }
    static void cb(ma_device*d,void*o,const void*i,ma_uint32 n){ ((Audio*)d->pUserData)->run((float*)o,(const float*)i,n); }
    void run(float*o,const float*i,ma_uint32 n){
        const int nc=dev.capture.channels, c=std::min(iCh,nc-1), no=dev.playback.channels; const Params p=params(); const bool on=live;
        for(ma_uint32 s=0;s<n;s+=256){ const int m=std::min<ma_uint32>(256,n-s); float a[256],b[256],l[256],r[256]; for(int k=0;k<m;k++) a[k]=b[k]=i?i[(s+k)*nc+c]:0;
            const float*ip[2]={a,b}; float*op[2]={l,r}; proc.run(ip,op,m,p);
            for(int k=0;k<m;k++){ gate+=((on?1.f:0.f)-gate)*.002f; for(int q=0;q<no;q++) o[(s+k)*no+q]=q<2||no==1?std::max(-1.f,std::min(1.f,l[k]*gate)):0; } }
    }
    void scan(){ in.clear();out.clear(); if(!ctxOk) return; ma_device_info*a,*b; ma_uint32 na,nb; if(ma_context_get_devices(&ctx,&b,&nb,&a,&na)!=MA_SUCCESS) return;
        in.assign(a,a+na); out.assign(b,b+nb); for(size_t i=0;i<in.size();i++) if(in[i].isDefault) iIn=i; for(size_t i=0;i<out.size();i++) if(out[i].isDefault) iOut=i; }
    void init(){ ctxOk=ma_context_init(nullptr,0,nullptr,&ctx)==MA_SUCCESS; scan(); open(); }
    void open(){
        if(devOk){ ma_device_uninit(&dev); devOk=false; } gate=0;
        if(!ctxOk){ err="NO AUDIO SYSTEM FOUND"; return; } if(in.empty()){ err="NO INPUT DEVICE FOUND"; return; } if(out.empty()){ err="NO OUTPUT DEVICE FOUND"; return; }
        ma_device_config c=ma_device_config_init(ma_device_type_duplex); c.capture.pDeviceID=&in[iIn].id; c.capture.format=ma_format_f32; c.capture.channels=0; c.playback.pDeviceID=&out[iOut].id; c.playback.format=ma_format_f32; c.playback.channels=2;
        c.capture.shareMode=c.playback.shareMode=excl?ma_share_mode_exclusive:ma_share_mode_shared; c.sampleRate=0; c.periodSizeInFrames=bufs[iBuf]; c.periods=2; c.performanceProfile=ma_performance_profile_low_latency; c.wasapi.noAutoConvertSRC=MA_TRUE; c.dataCallback=cb; c.pUserData=this; c.noPreSilencedOutputBuffer=MA_FALSE;
        const ma_result r=ma_device_init(&ctx,&c,&dev); if(r!=MA_SUCCESS){ err=excl?"CANNOT OPEN - TRY SHARED MODE":"CANNOT OPEN THIS DEVICE PAIR"; return; }
        if(iCh>=(int)dev.capture.channels) iCh=0; proc.prepare(dev.sampleRate,params()); devOk=true;
        if(ma_device_start(&dev)!=MA_SUCCESS){ ma_device_uninit(&dev); devOk=false; err="CANNOT START THIS DEVICE PAIR"; }
    }
    ~Audio(){ if(devOk) ma_device_uninit(&dev); if(ctxOk) ma_context_uninit(&ctx); }
};
constexpr int Audio::bufs[4];

class MainWindow : public StandaloneWindow, public IdleCallback, PuffHost {
    Audio au; PuffUI ui; GLView view; std::chrono::steady_clock::time_point t0=std::chrono::steady_clock::now(); double last=0;
    double t() const { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); }
public:
    MainWindow(Application&app) : StandaloneWindow(app), ui(*this) {
        std::srand((unsigned)std::chrono::steady_clock::now().time_since_epoch().count());
        setTitle("Big Puff - Fuzzstortion"); setResizable(true); const double s=getScaleFactor(); setGeometryConstraints(480,360,true); setSize(960*s,720*s); au.init(); addIdleCallback(this,30); done(); }
    ~MainWindow() override { removeIdleCallback(this); }
protected:
    void uiSet(int i,float v) override { au.par[i]=v; }
    bool hasAudioPage() const override { return true; } int audioRows() override {
       #ifdef _WIN32
        return 5;
       #else
        return 4;
       #endif
    }
    std::string audioLabel(int i) override { const char*l[]={"INPUT DEVICE","INPUT CHANNEL","OUTPUT DEVICE","BUFFER SIZE","WINDOWS MODE"}; return l[i]; }
    std::string audioValue(int i) override { switch(i){ case 0: return au.in.empty()?"NONE":au.in[au.iIn].name; case 1: return "CHANNEL "+std::to_string(au.iCh+1); case 2: return au.out.empty()?"NONE":au.out[au.iOut].name; case 3: return std::to_string(Audio::bufs[au.iBuf])+" SAMPLES"; default: return au.excl?"EXCLUSIVE - LOWEST DELAY":"SHARED"; } }
    void audioStep(int i,int d) override { auto w=[&](int&x,int n){ if(n>0) x=((x+d)%n+n)%n; };
        if(i==1){ w(au.iCh,au.devOk?au.dev.capture.channels:2); return; }
        au.live=false;                              // never re-open a new device already live
        if(i==0) w(au.iIn,au.in.size()); if(i==2) w(au.iOut,au.out.size()); if(i==3) w(au.iBuf,4); if(i==4) au.excl=!au.excl; au.open(); }
    std::string audioStatus() override { return au.devOk?"READY AT "+std::to_string(au.dev.sampleRate)+" HZ":au.err; }
    bool live() override { return au.live; } void setLive(bool b) override { if(b&&!au.devOk){ ui.page=PuffUI::AUDIO; return; } au.live=b; }
    void idleCallback() override { if(t()-last>.028){ last=t(); repaint(); } }
    void onDisplay() override { ui.v[pInMeter]=au.proc.inPk; ui.v[pOutMeter]=au.live?au.proc.outPk.load():0; ui.render(t()); view.draw(ui,getWidth(),getHeight()); }
    bool onMouse(const MouseEvent&e) override { if(e.button!=1) return false; view.fit(getWidth(),getHeight()); ui.fine=e.mod&kModifierShift; ui.mouse(e.press,view.X(e.pos.getX()),view.Y(e.pos.getY())); return true; }
    bool onMotion(const MotionEvent&e) override { view.fit(getWidth(),getHeight()); ui.motion(view.X(e.pos.getX()),view.Y(e.pos.getY())); return true; }
    bool onScroll(const ScrollEvent&e) override { const double d=e.delta.getY(); if(d==0) return false; ui.fine=e.mod&kModifierShift; ui.scrollBy(view.X(e.pos.getX()),view.Y(e.pos.getY()),d); return true; }
    bool onKeyboard(const KeyboardEvent&e) override { return e.press&&(e.key==8||e.key==127||e.key==13||e.key==27)&&ui.key(e.key); }
    bool onCharacterInput(const CharacterInputEvent&e) override { return e.character>=32&&e.character<127&&ui.key(e.character); }
};
int main(){ Application app(true); std::unique_ptr<MainWindow> w(new MainWindow(app)); w->show(); app.exec(); return 0; }
#ifdef _WIN32
#include <windows.h>
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int){ return main(); }
#endif
