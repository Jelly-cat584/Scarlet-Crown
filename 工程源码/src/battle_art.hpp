#pragma once
#include "gl_text_art.hpp"
#include "game_logic.hpp"

namespace crown::art {
constexpr float tau = 6.2831853f;

inline Color4 fade(Color4 color, float alpha) {
    color.a *= alpha;
    return color;
}

inline void vertex(float x, float y, Color4 c) {
    glColor4f(c.r,c.g,c.b,c.a);
    glVertex2f(x,y);
}

// A soft falloff keeps halos on the tabletop rather than over the whole screen.
inline void glow(float x, float y, float rx, float ry, Color4 c) {
    glBegin(GL_TRIANGLE_FAN);
    vertex(x,y,c);
    for (int k=0; k<=24; ++k) {
        const float a = tau*k/24;
        vertex(x+rx*std::cos(a),y+ry*std::sin(a),fade(c,0));
    }
    glEnd();
}

inline void glint(float x, float y, float r, Color4 c) {
    glow(x,y,r*1.6f,r*1.6f,fade(c,.44f));
    glBegin(GL_TRIANGLE_FAN);
    vertex(x,y,{1,1,1,c.a});
    for (int i=0; i<=8; ++i) {
        const float a = tau*i/8;
        const float len = (i%2 ? .2f : 1.f)*r;
        vertex(x+len*std::cos(a),y+1.4f*len*std::sin(a),fade(c,i%2 ? 1.f : .35f));
    }
    glEnd();
}

// A tapered, faceted shard. Both the airborne ice and the ground crystals
// use this light direction to stay consistent with the terrain.
inline void shard(float x,float y,float dx,float dy,float width,Color4 c) {
    const float k = width/std::max(1.f,std::hypot(dx,dy));
    const float mx = x+.32f*dx, my = y+.32f*dy;
    glBegin(GL_TRIANGLE_FAN);
    vertex(mx,my,{.87f,1,1,c.a});
    vertex(x,y,fade(c,.28f));
    vertex(mx+dy*k,my-dx*k,c);
    vertex(x+dx,y+dy,{1,1,1,c.a});
    vertex(mx-dy*k,my+dx*k,{.12f,.49f,.95f,.83f*c.a});
    vertex(x,y,fade(c,.28f));
    glEnd();
}

inline void flame(float x,float y,float h,float phase) {
    glBegin(GL_QUAD_STRIP);
    for (int j=0; j<=9; ++j) {
        const float u = j/9.f;
        const float offset = h*.135f*u*std::sin(phase+u*5);
        const float w = h*(.11f+.12f*std::sin(u*3.14f))*(1-u);
        Color4 c{1,.91f-.76f*u,.21f*(1-u),.96f-u*.57f};
        vertex(x+offset-w,y-h*u,c);
        vertex(x+offset+w,y-h*u,c);
    }
    glEnd();
}

inline void trees(GfxRenderer& gfx,const Texture2D* pines,int x,int y,float cx,float cy,
                  float t,bool night,bool burning) {
    const int tile = x*47+y*103;
    const float light = night ? .65f : 1.f;
    for (int j=0;j<10;++j) {
        const float px=cx-31+(tile+j*19)%62;
        const float py=cy-23+(tile+j*j*7)%47;
        glow(px,py,17,12,{.18f,.42f,.14f,.65f*light});
    }
    for (int i=0; i<5; ++i) {
        const int seed = (tile+37*i+13*i*i)%113;
        const float px = cx + (i<2 ? i*33-16 : (i-3)*23) + seed%8-4;
        const float py = cy + (i<2 ? 4 : 27) - seed%7;
        const float h = (i<2 ? (y==0 ? 28.f : 42.f) : 36.f) + seed%13;
        const float sway = 1.5f*std::sin(1.8f*t+px*.024f+seed*.18f);
        glow(px+4,py,25,9,{.01f,.04f,.025f,.97f});
        const Color4 tint = burning ? Color4{.84f,.38f,.19f,1} : Color4{light,light,.2f+.8f*light,1};
        gfx.drawSpritePivoted(pines[seed%4],px,py,h*.96f,h,sway,1,1,tint);
        if (burning) {
            const float phase = t*8+seed;
            glow(px,py-16,31,40,{1,.24f,.015f,.74f});
            for (int j=-1;j<=1;++j)
                flame(px+7*j,py-3,34+10*std::sin(phase+j*2)-7*std::abs(j),phase+j);
            glow(px,py-8,15,15,{1,1,.42f,.95f});
        }
    }
    for (int i=0; i<(burning?14:3); ++i) {
        const float p = std::fmod(t*(burning?.69f:.22f)+i*.373f+tile*.09f,1.f);
        const float px = cx-31+(tile+i*17)%61+6*std::sin(t+i);
        const float py = cy+23-66*p;
        const float f = std::sin(3.14159f*p);
        const Color4 c = burning ? Color4{1,.57f,.09f,f} : Color4{.92f,1,.35f,.8f*f};
        glow(px,py,6,6,fade(c,.5f));
        gfx.fillCircle(px,py,1.2f,burning ? 2.4f : 1.2f,c,6);
    }
}

// Shade exposed edges only. Adjacent cells share one continuous surface.
inline void bank(float x,float y,float endX,float endY,Color4 rim,float width,int seed) {
    const float k = width/std::max(1.f,std::hypot(endX-x,endY-y));
    const float nx = (y-endY)*k, ny = (endX-x)*k;
    for (int band=0; band<2; ++band) {
        glBegin(GL_QUAD_STRIP);
        for (int j=0;j<=16;++j) {
            const float u=j/16.f;
            const float px=std::lerp(x,endX,u), py=std::lerp(y,endY,u);
            const float w=std::sin(u*3.14159f)*(.72f+.21f*std::sin(j*3.3f+seed)+.18f*std::sin(j*1.2f));
            if (band==0) {
                vertex(px,py,{.012f,.025f,.048f,.95f});
                vertex(px+nx*w,py+ny*w,fade(rim,0));
            } else {
                vertex(px+nx*w*.22f,py+ny*w*.22f,rim);
                vertex(px+nx*w*.55f,py+ny*w*.55f,fade(rim,0));
            }
        }
        glEnd();
    }
}

inline void water(float cx,float cy,int seed,float t,bool horizontal) {
    for (int j=0;j<6;++j) {
        const float phase = std::fmod(t*.41f+seed*.18f+j*.381f,1.f);
        const float offset = (seed*7+j*29)%49-24.f;
        const float px=cx+(horizontal?54*(phase-.5f):offset);
        const float py=cy+(horizontal?offset:49*(phase-.5f));
        const float a=.74f*std::sin(phase*3.14159f);
        glBegin(GL_QUAD_STRIP);
        for (int n=-6;n<=6;++n) {
            const float u=n/6.f;
            const float sx=px+u*(7+j%3*3);
            const float sy=py+1.45f*std::sin(u*3+phase*6+j);
            vertex(sx,sy,{.68f,1,1,a*(1-u*u)});
            vertex(sx,sy+2.5f,{.18f,.9f,1,0});
        }
        glEnd();
        if (j==0) glint(px,py,6*a,{.82f,1,1,a});
    }
}

// Blend the field into the path at the bank without changing the walkable area.
inline void verge(GfxRenderer& gfx,float x,float y,float endX,float endY,int seed,
                  TerrainType neighbor,float t,float light) {
    const float length=std::max(1.f,std::hypot(endX-x,endY-y));
    const float nx=(y-endY)/length, ny=(endX-x)/length;
    if (neighbor==TerrainType::Lava || neighbor==TerrainType::BurningForest) {
        const float heat=.44f+.09f*std::sin(t*4+seed);
        glBegin(GL_QUADS);
        vertex(x,y,{1,.27f,.03f,heat});
        vertex(endX,endY,{1,.27f,.03f,heat});
        vertex(endX+nx*26,endY+ny*26,{1,.14f,0,0});
        vertex(x+nx*26,y+ny*26,{1,.14f,0,0});
        glEnd();
        return;
    }
    if (neighbor==TerrainType::Forest) {
        bank(x,y,endX,endY,{.015f,.06f,.04f,.64f},29,seed);
        return;
    }
    if (neighbor!=TerrainType::Village && neighbor!=TerrainType::River) return;
    for(int k=0;k<9;++k) {
        const int n=(seed*17+k*53+k*k*7)%113;
        const float u=(k+.5f)/9.f;
        const float px=std::lerp(x,endX,u)+nx*(n%6+1);
        const float py=std::lerp(y,endY,u)+ny*(n%6+1);
        glow(px,py,11,7,{.09f,.13f,.06f,.8f});
        if (n%3==0 || (neighbor==TerrainType::River && k%2==0)) {
            const float r=2+n%5;
            gfx.fillCircle(px,py,r,r*.68f,{.18f,.18f,.16f,.96f},7);
            gfx.fillCircle(px-1,py-1,r*.82f,r*.47f,{.49f*light,.48f*light,.36f*light,1},6);
        } else {
            const float sway=1.8f*std::sin(t*2+px*.03f);
            glBegin(GL_TRIANGLES);
            for (int j=-2;j<=2;++j) {
                vertex(px+j-1,py+1,{.12f,.20f,.08f,1});
                vertex(px+j+2,py+1,{.18f,.31f,.14f,1});
                vertex(px+j*3+sway,py-4-(n+j*3)%9,{.78f*light,.79f*light,.32f*light,.87f});
            }
            glEnd();
        }
    }
}

// Feathered elliptical ribbon with an independently rotating energy crest.
inline void ring(float x,float y,float r,float tilt,float width,Color4 tint,float spin,
                 float start=0,float sweep=tau,float ripple=0) {
    constexpr int segments = 72;
    for (int side : {-1,1}) {
        glBegin(GL_QUAD_STRIP);
        for (int i=0;i<=segments;++i) {
            const float u=float(i)/segments;
            const float a=start+sweep*u;
            const float vx=std::cos(a), vy=tilt*std::sin(a);
            const float w=ripple*(std::sin(a*7+spin)+.53f*std::cos(a*13-spin*2));
            const float strength=(sweep<tau ? std::sin(u*tau*.5f) : 1.f)*(.8f+.2f*std::cos(3*a-spin));
            const float inner=r+w;
            const float outer=inner+side*width*(.68f+.32f*std::sin(a*5+spin));
            vertex(x+vx*inner,y+vy*inner,fade(tint,strength));
            vertex(x+vx*outer,y+vy*outer,fade(tint,0));
        }
        glEnd();
    }
}

inline void tide(GfxRenderer& gfx,float x,float y,float radius,float p) {
    const float life=1-p;
    const float r=radius*(1-.94f*life*life);
    const float opacity=1-p*p;
    glow(x,y,r*1.1f,r*.64f,{.04f,.67f,1,.36f*opacity});
    for (int i=0;i<3;++i) {
        const float a=p*3.8f+i*tau/3;
        ring(x,y,r*.78f,.60f,24,{.10f,.63f,1,opacity},p*9,a,2.45f,3);
        ring(x,y-5,r*.86f,.60f,8,{.44f,.98f,1,opacity},p*9,a,2.45f,3);
        ring(x,y-6,r*.87f,.60f,3,{.94f,1,1,opacity},p*9,a,2.45f,3);
    }
    ring(x,y,r,.61f,4,{.48f,.97f,1,opacity},p*8,0,tau,2.8f);
    ring(x,y,r*.48f,.62f,4,{.75f,1,1,.76f*opacity},p*4,0,tau,2);
    for (int i=0;i<56;++i) {
        const float a=i*2.4f+p*.7f;
        const float reach=r*(.57f+.06f*(i%11));
        const float px=x+std::cos(a)*reach;
        const float py=y+std::sin(a)*reach*.62f-p*life*(22+18*(i%7));
        glow(px,py,5,7,{.13f,.77f,1,.65f*opacity});
        gfx.fillCircle(px,py,1.5f,1.8f+life*2,{.8f,1,1,opacity},7);
    }
}

inline void frost(float x,float y,float radius,float p) {
    const float life=1-p;
    const float rise=std::min(1.f,p*4);
    const float r=radius*(.25f+.63f*(1-life*life));
    glow(x,y,r,r*.76f,{.33f,.82f,1,life*.8f});
    ring(x,y,r,.65f,9,{.65f,1,1,1-p*p},p*4,0,tau,3);
    for (int i=0;i<16;++i) {
        const float a=tau*i/16+.25f;
        const float dx=std::cos(a),dy=std::sin(a);
        const float h=(i%2?48.f:80.f)*rise*(1-.46f*p);
        const float sx=x+dx*r*.62f, sy=y+dy*r*.39f;
        shard(sx,sy,dx*h*.63f,dy*h*.32f-h*.85f,h*.15f,{.36f,.92f,1,1-p*p});
        glint(sx+dx*h*.63f,sy+dy*h*.32f-h*.85f,8*life,{.8f,1,1,1-p*p});
        const float distance = r*(1+i%5*.11f);
        shard(x+distance*dx,y+distance*dy*.64f,dx*10,dy*10-5,3,{.75f,.98f,1,life});
    }
}

inline void fireStrike(float ax,float ay,float x,float y,float radius,float p) {
    const float u=std::min(1.f,p*4.5f);
    const float impact=std::max(0.f,(p-.18f)/.82f);
    const float life=1-impact;
    const float px=std::lerp(ax,x,u),py=std::lerp(ay,y,u);
    const float length=std::max(1.f,std::hypot(x-ax,y-ay));
    const float nx=(y-ay)/length, ny=(ax-x)/length;
    for (int i=0;i<3;++i) {
        const float w=(28-9*i)*life;
        const float tail=std::max(0.f,u-.8f*life);
        const float tx=std::lerp(ax,x,tail),ty=std::lerp(ay,y,tail);
        glBegin(GL_TRIANGLES);
        vertex(tx,ty,{1,.16f,0,0});
        vertex(px+w*nx,py+w*ny,{1,.25f+i*.3f,.07f,life});
        vertex(px-w*nx,py-w*ny,{1,.25f+i*.3f,.07f,life});
        glEnd();
    }
    glow(px,py,72*life,72*life,{1,.25f,.02f,life});
    glow(px,py,35*life,35*life,{1,.94f,.47f,life});
    if (impact<=0) return;
    const float r=radius*(1-life*life)*.87f;
    ring(x,y,r,.60f,21,{1,.30f,.03f,life},p*9,0,tau,5);
    ring(x,y,r,.60f,5,{1,.83f,.26f,life},p*9,0,tau,5);
    for (int i=0;i<48;++i) {
        const float a=i*2.4f;
        const float dx=std::cos(a),dy=.62f*std::sin(a);
        const float distance=r*(.36f+.082f*(i%11));
        const float sx=x+distance*dx, sy=y+distance*dy-(54+(i%7)*23)*impact*life;
        glow(sx,sy,10,10,{1,.27f,.01f,.87f*life});
        glBegin(GL_TRIANGLES);
        vertex(sx,sy,{1,1,.59f,life});
        vertex(sx+2,sy+2,{1,.73f,.18f,life});
        vertex(sx-dx*26*life,sy+(8-dy*16)*life,{1,.21f,0,0});
        glEnd();
    }
    glint(x,y,44*life,{1,.8f,.16f,life});
}

inline void lightning(GfxRenderer& gfx,float ax,float ay,float x,float y,float p) {
    const float flicker=std::floor(p*9.f);
    const float power=(1-p*p)*(.85f+.15f*std::cos(46*p));
    const float length=std::max(1.f,std::hypot(x-ax,y-ay));
    const float nx=(y-ay)/length, ny=(ax-x)/length;
    const Color4 bloom{.34f,.25f,1,.26f*power};
    const Color4 arc{.26f,.77f,1,.93f*power};
    float prevX=ax,prevY=ay;
    for (int i=1; i<=17; ++i) {
        const float u=i/17.f;
        const float offset=std::sin(u*tau*.5f)*std::min(23.f,.14f*length)*
                           (std::sin(i*11.7f+flicker)+.46f*std::cos(i*14+flicker));
        const float px=std::lerp(ax,x,u)+nx*offset;
        const float py=std::lerp(ay,y,u)+ny*offset;
        glow(px,py,28,28,bloom);
        gfx.drawLine(prevX,prevY,px,py,bloom,14);
        gfx.drawLine(prevX,prevY,px,py,arc,5);
        gfx.drawLine(prevX,prevY,px,py,{1,1,1,power},2.4f);
        if (i%4==2 && i<15) {
            float sx=px, sy=py;
            const float side=i%8==2?1.f:-1.f;
            for (int j=0;j<5;++j) {
                const float dx=side*(8+6*std::sin(i*42+j+flicker));
                const float dy=6+7*std::cos(i+3*j-flicker);
                const float ex=sx+nx*dx-ny*dy, ey=sy+ny*dx+nx*dy;
                gfx.drawLine(sx,sy,ex,ey,fade(arc,1.f-j*.17f),2.5f-j*.4f);
                sx=ex; sy=ey;
            }
        }
        prevX=px; prevY=py;
    }
    glow(x,y,72,52,{.28f,.51f,1,.87f*power});
    glint(x,y,31*power,{.63f,.99f,1,power});
    ring(x,y,15+46*p,.52f,5,arc,p*8,0,tau,4);
}

inline void blessing(float x,float y,float radius,float p,Color4 color) {
    const float power=1-p*p;
    const float r=radius*(.34f+.29f*std::sin(p*2.4f));
    const float h=74+86*p;
    glow(x,y,r*1.3f,r*.7f,fade(color,.56f*power));
    ring(x,y,r,.48f,6,fade(color,power),p*7);
    ring(x,y,r*.79f,.48f,3,fade(color,power),-p*7);
    for(int i=0;i<12;++i) {
        const float a=tau*i/12+p*1.4f;
        const float px=x+r*std::cos(a),py=y+r*.48f*std::sin(a);
        const float top=py-h*(.52f+.12f*(i%5));
        glBegin(GL_TRIANGLES);
        vertex(px-5,py,fade(color,.35f*power));
        vertex(px+5,py,fade(color,.35f*power));
        vertex(px,top,fade(color,0));
        glEnd();
        glint(px,py-(py-top)*p,4+5*(i%2),fade(color,power));
    }
    glint(x,y-h*.56f,18*power,fade(color,power));
}

} // namespace crown::art
