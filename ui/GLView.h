#pragma once
// Uploads the pixel buffer as a texture and letterboxes it into the window.
#include "OpenGL.hpp"
#include "PuffUI.h"
struct GLView {
    GLuint tex=0; std::vector<uint32_t> big=std::vector<uint32_t>(PuffUI::W*2*PuffUI::H*2);
    float ox=0,oy=0,sc=2;
    void fit(uint w,uint h){ sc=std::min(w/(float)PuffUI::W,h/(float)PuffUI::H); if(sc<=0) sc=1; ox=(w-PuffUI::W*sc)/2; oy=(h-PuffUI::H*sc)/2; }
    int X(double x) const { return (int)std::floor((x-ox)/sc); } int Y(double y) const { return (int)std::floor((y-oy)/sc); }
    void draw(const PuffUI&ui,uint w,uint h){
        fit(w,h); ui.present(big.data());
        const bool fresh=!tex; if(fresh) glGenTextures(1,&tex);
        glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,tex); glPixelStorei(GL_UNPACK_ALIGNMENT,4);
        if(fresh){ glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,960,720,0,GL_RGBA,GL_UNSIGNED_BYTE,big.data()); }
        else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,960,720,GL_RGBA,GL_UNSIGNED_BYTE,big.data());
        glDisable(GL_BLEND); glColor4f(1,1,1,1); const float x1=ox+PuffUI::W*sc,y1=oy+PuffUI::H*sc;
        glBegin(GL_QUADS); glTexCoord2f(0,0);glVertex2f(ox,oy); glTexCoord2f(1,0);glVertex2f(x1,oy); glTexCoord2f(1,1);glVertex2f(x1,y1); glTexCoord2f(0,1);glVertex2f(ox,y1); glEnd();
        glBindTexture(GL_TEXTURE_2D,0); glDisable(GL_TEXTURE_2D);
    }
};
