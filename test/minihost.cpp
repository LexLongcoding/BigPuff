// Tiny Windows VST3 host: loads the plugin, sends audio through it, opens its editor.
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include "travesty/component.h"
#include "travesty/edit_controller.h"
#include "travesty/audio_processor.h"
#include "travesty/view.h"
#include "travesty/factory.h"
#include "travesty/host.h"
template<class T> static T*vt(void**o){ return *(T**)o; }
static v3_result V3_API qi(void*s,const v3_tuid i,void**o){ if(v3_tuid_match(i,v3_funknown_iid)||v3_tuid_match(i,v3_host_application_iid)){*o=s;return V3_OK;} *o=nullptr; return V3_NO_INTERFACE; }
static uint32_t V3_API one(void*){return 1;}
static v3_result V3_API hn(void*,v3_str_128 n){ const char*t="minihost"; int i=0; for(;t[i];i++) n[i]=t[i]; n[i]=0; return V3_OK; }
static v3_result V3_API ci(void*,v3_tuid,v3_tuid,void**o){ *o=nullptr; return V3_NOT_IMPLEMENTED; }
struct App{ v3_funknown u; v3_host_application a; } app;
static App*appv=&app; static void**happ=(void**)&appv;
// usage: minihost.exe [scale] [width height]   scale mimics Windows display scaling, width/height a later host resize
int main(int argc,char**argv){ for(int i=0;i<argc;i++) printf("arg %d [%s]\n",i,argv[i]); const float sc=argc>1?atof(argv[1]):1; setvbuf(stdout,0,_IONBF,0);
 app.u.query_interface=qi;app.u.ref=one;app.u.unref=one;app.a.get_name=hn;app.a.create_instance=ci;
 HMODULE m=LoadLibraryA("C:\\bp\\BigPuff.vst3\\Contents\\x86_64-win\\BigPuff.vst3"); printf("dll %p\n",m); if(!m) return 1;
 if(auto*f=(bool(*)())GetProcAddress(m,"InitDll")) f();
 auto gf=(void**(*)())GetProcAddress(m,"GetPluginFactory"); void**fac=gf(); auto*F=(v3_plugin_factory*)((char*)*fac+sizeof(v3_funknown));
 v3_class_info ci2; F->get_class_info(fac,0,&ci2); printf("class %s\n",ci2.name);
 void**comp=nullptr; F->create_instance(fac,ci2.class_id,v3_component_iid,(void**)&comp); printf("comp %p\n",comp);
 auto*U=(v3_funknown*)*comp; auto*B=(v3_plugin_base*)(U+1); printf("init %d\n",(int)B->initialize(comp,(v3_funknown**)happ));
 void**proc=nullptr; U->query_interface(comp,v3_audio_processor_iid,(void**)&proc);
 void**ctl=nullptr; U->query_interface(comp,v3_edit_controller_iid,(void**)&ctl); printf("proc %p ctl %p\n",proc,ctl); auto*K0=(v3_component*)(B+1);
 if(!ctl){ v3_tuid cid; printf("cid %d\n",(int)K0->get_controller_class_id(comp,cid)); F->create_instance(fac,cid,v3_edit_controller_iid,(void**)&ctl); if(!ctl) return 2; auto*CB=(v3_plugin_base*)((v3_funknown*)*ctl+1); printf("ctl init %d\n",(int)CB->initialize(ctl,(v3_funknown**)happ));
   void**p1=nullptr,**p2=nullptr; U->query_interface(comp,v3_connection_point_iid,(void**)&p1); ((v3_funknown*)*ctl)->query_interface(ctl,v3_connection_point_iid,(void**)&p2); if(p1&&p2){ ((v3_connection_point*)((v3_funknown*)*p1+1))->connect(p1,(v3_connection_point**)p2); ((v3_connection_point*)((v3_funknown*)*p2+1))->connect(p2,(v3_connection_point**)p1); } }
 auto*A=(v3_audio_processor*)((v3_funknown*)*proc+1); auto*K=(v3_component*)(B+1);
 v3_process_setup su{V3_REALTIME,V3_SAMPLE_32,512,48000}; A->setup_processing(proc,&su); K->set_active(comp,1); A->set_processing(proc,1);
 std::vector<float> l(512),r(512),a(512),b(512); double e=0,ei=0; for(int k=0;k<100;k++){ for(int i=0;i<512;i++) l[i]=r[i]=.1f*sin(2*M_PI*110*(k*512+i)/48000.); float*in[2]={l.data(),r.data()},*ou[2]={a.data(),b.data()}; v3_audio_bus_buffers ib{},ob{}; ib.num_channels=ob.num_channels=2; ib.channel_buffers_32=in; ob.channel_buffers_32=ou; v3_process_data d{}; d.process_mode=V3_REALTIME; d.symbolic_sample_size=V3_SAMPLE_32; d.nframes=512; d.num_input_buses=d.num_output_buses=1; d.inputs=&ib; d.outputs=&ob; A->process(proc,&d); if(k>50) for(int i=0;i<512;i++){ e+=a[i]*a[i]; ei+=l[i]*l[i]; } }
 printf("audio in rms %.4f out rms %.4f\n",sqrt(ei/49/512),sqrt(e/49/512));
 auto*C=(v3_edit_controller*)((v3_plugin_base*)((v3_funknown*)*ctl+1)+1); void**view=(void**)C->create_view(ctl,"editor"); printf("view %p\n",view); if(!view) return 3;
 { void**cs=nullptr; ((v3_funknown*)*view)->query_interface(view,v3_plugin_view_content_scale_iid,(void**)&cs); if(cs) ((v3_plugin_view_content_scale*)((v3_funknown*)*cs+1))->set_content_scale_factor(cs,sc); }
 v3_view_rect vr{}; auto*V=(v3_plugin_view*)((v3_funknown*)*view+1); V->get_size(view,&vr);
 WNDCLASSA wc{}; wc.hbrBackground=(HBRUSH)GetStockObject(GRAY_BRUSH); wc.lpfnWndProc=DefWindowProcA; wc.hInstance=GetModuleHandle(0); wc.lpszClassName="mh"; RegisterClassA(&wc); RECT q{0,0,vr.right,vr.bottom}; AdjustWindowRect(&q,WS_OVERLAPPEDWINDOW,0);
 HWND w=CreateWindowA("mh","Mini VST3 host",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_VISIBLE,20,20,q.right-q.left,q.bottom-q.top,0,0,wc.hInstance,0);
 printf("size %dx%d\n",(int)(vr.right-vr.left),(int)(vr.bottom-vr.top)); printf("attached %d\n",(int)V->attached(view,w,"HWND"));
 if(argc>3){ v3_view_rect n{0,0,atoi(argv[2]),atoi(argv[3])}; V->check_size_constraint(view,&n); printf("resize to %dx%d\n",(int)n.right,(int)n.bottom); RECT z{0,0,n.right,n.bottom}; AdjustWindowRect(&z,WS_OVERLAPPEDWINDOW,0); SetWindowPos(w,0,0,0,z.right-z.left,z.bottom-z.top,SWP_NOMOVE|SWP_NOZORDER); V->on_size(view,&n); }
 DWORD t=GetTickCount(); int n=0; while(GetTickCount()-t<12000){ MSG x; while(PeekMessage(&x,0,0,0,PM_REMOVE)){ TranslateMessage(&x); DispatchMessage(&x); n++; if(GetTickCount()-t>12000) break; } Sleep(2); } printf("ran 12s, %d messages\n",n);
 V->removed(view); ((v3_funknown*)*view)->unref(view); printf("closed cleanly\n"); return 0; }
