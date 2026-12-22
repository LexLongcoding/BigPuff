// Renders the figures used in docs/manual.html
#include "../ui/PuffUI.h"
struct H:PuffHost{ bool sa=false,lv=true; void uiSet(int,float)override{} bool hasAudioPage()const override{return sa;} int audioRows()override{return 5;}
 std::string audioLabel(int i)override{const char*l[]={"INPUT DEVICE","INPUT CHANNEL","OUTPUT DEVICE","BUFFER SIZE","WINDOWS MODE"};return l[i];} std::string audioValue(int i)override{const char*l[]={"YOUR AUDIO INTERFACE","CHANNEL 1","YOUR AUDIO INTERFACE","128 SAMPLES","SHARED"};return l[i];}
 std::string audioStatus()override{return "READY AT 48000 HZ";} bool live()override{return lv;} };
static std::string D; static void ppm(PuffUI&u,const char*f){ static uint32_t o[960*720]; u.present(o); FILE*p=fopen((D+f).c_str(),"wb"); fprintf(p,"P6 960 720 255\n"); for(uint32_t c:o){ fputc(c&255,p);fputc(c>>8&255,p);fputc(c>>16&255,p);} fclose(p); }
int main(int,char**a){ D=a[1]; D+="/"; H h; static PuffUI u(h); u.v[pInMeter]=.25;u.v[pOutMeter]=.5;
 u.apply(1); u.render(3.1); ppm(u,"main.ppm");
 u.v[pToneBypass]=1; u.render(6.1); ppm(u,"byp.ppm"); u.v[pToneBypass]=0;
 u.page=PuffUI::PARTS; u.render(7.1); ppm(u,"parts.ppm"); u.page=PuffUI::LOAD; u.render(8.1); ppm(u,"load.ppm"); u.page=PuffUI::SAVE; for(char c:std::string("MY LEAD")) u.key(c); u.render(9.1); ppm(u,"save.ppm");
 h.sa=true; h.lv=true; u.page=PuffUI::MAIN; u.render(10.1); ppm(u,"live.ppm"); u.page=PuffUI::AUDIO; u.render(11.1); ppm(u,"audio.ppm"); }
