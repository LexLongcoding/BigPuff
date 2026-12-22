#include "DistrhoUI.hpp"
#include "../ui/GLView.h"
#include <chrono>
START_NAMESPACE_DISTRHO
class BigPuffUI : public UI, PuffHost {
    PuffUI ui; GLView view; std::chrono::steady_clock::time_point t0=std::chrono::steady_clock::now(); double last=0;
    double t() const { return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count(); }
    // With display scaling the window can already have its final size when the panel is created, so no resize
    // event arrives and the panel would stay at 100%. Always match the real window.
    void followWindow() { const auto w=getWindow().getSize(); if(w.getWidth()>1&&w.getHeight()>1&&(w.getWidth()!=getWidth()||w.getHeight()!=getHeight())) Widget::setSize(w); }
public:
    BigPuffUI() : UI(960,720), ui(*this) {
        std::srand((unsigned)std::chrono::steady_clock::now().time_since_epoch().count());
        const double s=getScaleFactor(); setGeometryConstraints(480,360,true); if(s!=1.0) setSize(960*s,720*s); followWindow();
    }
    ~BigPuffUI() override { if(ui.drag>=0) editParameter(ui.drag,false); }
protected:
    void uiBegin(int i) override { editParameter(i,true); } void uiEnd(int i) override { editParameter(i,false); }
    void uiSet(int i,float v) override { setParameterValue(i,v); }
    void parameterChanged(uint32_t i,float v) override { if(i<pCount&&(int)i!=ui.drag) ui.v[i]=v; }
    void uiIdle() override { followWindow(); if(t()-last>.03){ last=t(); repaint(); } }
    void onDisplay() override { ui.render(t()); view.draw(ui,getWidth(),getHeight()); }
    bool onMouse(const MouseEvent&e) override { if(e.button!=1) return false; view.fit(getWidth(),getHeight()); ui.fine=e.mod&kModifierShift; ui.mouse(e.press,view.X(e.pos.getX()),view.Y(e.pos.getY())); return true; }
    bool onMotion(const MotionEvent&e) override { view.fit(getWidth(),getHeight()); ui.motion(view.X(e.pos.getX()),view.Y(e.pos.getY())); return ui.drag>=0; }
    bool onScroll(const ScrollEvent&e) override { const double d=e.delta.getY(); if(d==0) return false; view.fit(getWidth(),getHeight()); ui.fine=e.mod&kModifierShift; ui.scrollBy(view.X(e.pos.getX()),view.Y(e.pos.getY()),d); return true; }
    bool onKeyboard(const KeyboardEvent&e) override { return e.press&&(e.key==8||e.key==127||e.key==13||e.key==27)&&ui.key(e.key); }
    bool onCharacterInput(const CharacterInputEvent&e) override { return e.character>=32&&e.character<127&&ui.key(e.character); }
    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BigPuffUI)
};
UI*createUI(){ return new BigPuffUI(); }
END_NAMESPACE_DISTRHO
