#pragma once
#include "art.hpp"
namespace march {
struct Province:Artboard{
    static constexpr Pt ports[]={{177,542},{340,304},{661,504},{881,400},{1124,345},{832,221},{1010,145},{1271,119},{1482,165}};
    static constexpr int steps=6;
    float zoom=1,mapTop=0,mapLeft=0;
    Pt chart(Pt pt)const{return {pt.x*zoom-mapLeft,pt.y*zoom-mapTop};}
    void chartCamera(int end,float walk,float userZoom=1.f,float panX=0.f,float panY=0.f){
        zoom=std::clamp(userZoom,1.f,2.2f);
        mapLeft=std::clamp(panX,0.f,std::max(0.f,1600.f*zoom-1600.f));
        mapTop=std::clamp(panY,0.f,std::max(0.f,900.f*zoom-900.f));
        auto tex = g.getTexture("command/atlas_silksong.png");
        if (!tex.id) tex = g.getTexture("command/atlas.png");
        g.drawTexture(tex,-mapLeft,-mapTop,1600*zoom,900*zoom);
    }
    Pt stone(int stage,float step,int choice){
        Pt a=stage?ports[stage-1]:Pt{264,766},b=ports[stage];
        float p=step/steps,dx=b.x-a.x,dy=b.y-a.y;
        float bend=(choice==2?-1:1)*sinf(p*3.141593f)*((stage==4||stage==5)?24:stage?55:39)/range(dx,dy);
        return chart({a.x+p*dx-dy*bend,a.y+p*dy+dx*bend});
    }
    // Translucent WHITE Cloud War Fog (薄薄的白云层 · 透视地形，但无友军视野处完全隐蔽敌方动向！)
    // Active vision = 100% crisp clear; Explored-out-of-sight = thin airy white mist; Unexplored = layered translucent white clouds!
    template<typename VisDist, typename ExpDist>
    void shroud3State(VisDist visDist, ExpDist expDist, float h, float phase, float w, float y0) {
        const int nx = 112, ny = 48;

        // Pass 1: Silky translucent pearl-white cloud veil (semi-transparent so mountains/roads/terrain silhouettes peek through!)
        glDisable(GL_TEXTURE_2D);
        for (int j = 0; j < ny; ++j) {
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= nx; ++i) for (int t = 0; t < 2; ++t) {
                float x = i * w / nx, y = y0 + (j + t) * h / ny;
                float ripple = 18.f * sinf(x * .010f + y * .015f + phase * .38f)
                             + 11.f * cosf(x * .025f - y * .022f - phase * .24f);
                float dv = visDist(x, y) + ripple;
                float de = expDist(x, y) + ripple * 0.72f;
                float unexp = std::clamp((de + 16.f) / 108.f, 0.f, 1.f);
                float dim   = std::clamp((dv + 18.f) / 118.f, 0.f, 1.f);
                // Thin airy translucent opacity: 0 inside vision, ~0.22 explored fog, ~0.36 unexplored base veil
                float baseAlpha = std::max(unexp * 0.36f, dim * 0.22f);
                float wave = 0.04f * cosf(x * 0.008f + y * 0.007f + phase * 0.16f)
                           + 0.03f * sinf(x * 0.019f - y * 0.014f - phase * 0.12f);
                float alpha = std::clamp(baseAlpha + baseAlpha * wave * 2.4f, 0.f, 0.50f);
                // Pure pearl-cloud white with subtle sky-silver depth in wisps
                float r = std::clamp(0.93f + wave, 0.86f, 1.0f);
                float g2= std::clamp(0.955f + wave, 0.89f, 1.0f);
                float b = std::clamp(0.985f + wave * 0.8f, 0.93f, 1.0f);
                glColor4f(r, g2, b, alpha);
                glVertex2f(x, y);
            }
            glEnd();
        }

        // Pass 2 & 3: Scrolling painterly WHITE billowing cloud puffs (g.clouds() GL_ALPHA texture masked STRICTLY outside vision!)
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, g.clouds().id);
        for (int layer = 0; layer < 2; ++layer) {
            float scaleU = (layer == 0) ? 0.00145f : 0.00235f;
            float scaleV = (layer == 0) ? 0.00165f : 0.00255f;
            float driftU = (layer == 0) ? (phase * 0.012f) : (-phase * 0.008f + 0.37f);
            float driftV = (layer == 0) ? (phase * 0.004f) : (phase * 0.005f + 0.61f);
            float strength = (layer == 0) ? 0.42f : 0.24f;
            for (int j = 0; j < ny; ++j) {
                glBegin(GL_TRIANGLE_STRIP);
                for (int i = 0; i <= nx; ++i) for (int t = 0; t < 2; ++t) {
                    float x = i * w / nx, y = y0 + (j + t) * h / ny;
                    float ripple = 16.f * sinf(x * .010f + y * .015f + phase * .38f);
                    float dv = visDist(x, y) + ripple;
                    float de = expDist(x, y) + ripple * 0.72f;
                    float unexp = std::clamp((de + 16.f) / 108.f, 0.f, 1.f);
                    float dim   = std::clamp((dv + 18.f) / 118.f, 0.f, 1.f);
                    float a = std::max(unexp, dim * 0.68f) * strength;
                    glColor4f(1.0f, 1.0f, 1.0f, a);
                    glTexCoord2f(x * scaleU + driftU, (y - y0) * scaleV + driftV);
                    glVertex2f(x, y);
                }
                glEnd();
            }
        }
        glDisable(GL_TEXTURE_2D);
    }
    template<typename Dist> void shroud(Dist dist,float h,float phase,bool battlefield=false,float w=1600.f,float y0=0.f){
        const int nx=battlefield?120:100;
        const int ny=battlefield?52:int(h/16)+1;
        glDisable(GL_TEXTURE_2D);
        for(int j=0;j<ny;++j){
            glBegin(GL_TRIANGLE_STRIP);
            for(int i=0;i<=nx;i++)for(int t=0;t<2;t++){
                float x=i*w/nx,y=y0+(j+t)*h/ny;
                float ripple=14*sinf(x*.012f+y*.018f+phase*.46f)+10*cosf(x*.032f-y*.028f-phase*.3f)+6*sinf(y*.062f+x*.045f);
                float d=dist(x,y)+ripple;
                float alpha=std::clamp((d+24)/135.f,0.f,1.f);
                float rim=std::clamp((180-d)/200.f,0.f,1.f);
                float n=.035f*cosf(.008f*x+.005f*y+phase*.13f)+.015f*sinf(.019f*x-.017f*y);
                if(battlefield){
                    float edgeLight=std::max(0.f,1-std::abs(d-24)*.024f);
                    glColor4f(.055f+n+.18f*rim+.28f*edgeLight,.105f+n+.22f*rim+.34f*edgeLight,
                              .23f+n+.22f*rim+.26f*edgeLight,alpha*(.58f+.06f*rim));
                }else glColor4f(.065f+n+.32f*rim,.115f+n+.36f*rim,.20f+n+.40f*rim,alpha);
                glVertex2f(x,y);
            }
            glEnd();
        }
        g.mist(0,y0,w,h,phase,fade(rgb(0xa4c8d8),battlefield?.11f:.17f));
    }
    void compass(float x,float y){
        C c=fade(rgb(0xa1cedf),.24f);
        for(float r:{110.f,123.f,152.f})ring(x,y,r,r,c,1);
        for(int i=0;i<32;i++){
            push(x,y,1,i*11.25f);
            line(0,-123,0,-(i%4?132:147),c,i%4?1:3);
            if(i%4==0){
                float r=i%8?90:166;
                poly(c,{{0,-r},{0,-18},{-19,-34}});
                line(0,-r,19,-34,c,1);
            }
            pop();
        }
        mark(31,x,y,51,c,ink);
    }
    void atlas(const Profile &p,int end,int walk){
        // Show the full painted continent clearly (no ugly massive dark cloud wall blocking the map!)
        // Draw elegant spaced dotted paths between stages instead of the ugly thick rope!
        auto frontierDist = [&](float x,float y) {
            float d=5000;
            for(int i=0;i<=end && i<stages;i++){
                auto a=chart(ports[i]);
                if(i==end && walk<steps) a=stone(i,float(walk),p.route[i]);
                d=std::min(d,range(x-a.x,y-a.y)-zoom*228);
            }
            return d;
        };
        if(end<stages-1)shroud3State(frontierDist,frontierDist,900,now,1600,0);
        // Luminous Hollow Knight / Silksong starlight constellation routes across the painted continent!
        for(int i=0;i<=end&&i<stages;i++){
            bool unlocked = (i <= end);
            bool activeWalk = (i == end && walk < steps);
            int ch = i <= end ? p.route[i] : 1;
            int subDots = 18;
            for(int d=1; d<subDots; ++d){
                float st = float(d) * steps / subDots;
                if (activeWalk && st > walk) break;
                auto pt = stone(i, st, ch);
                bool reached = unlocked && (!activeWalk || st <= walk);
                float r = reached ? (3.0f * std::min(1.25f, zoom)) : (2.2f * std::min(1.2f, zoom));
                oval(pt.x, pt.y, r + 2.8f, r + 2.8f, fade(reached ? crown::Palette::CrystalCyan : crown::Palette::IvoryText, reached ? 0.20f : 0.10f));
                g.drawDiamond(pt.x, pt.y, r, reached ? crown::Palette::IvoryText : fade(paper, 0.45f), reached ? crown::Palette::GoldAccent : fade(ink, 0.5f), 0.9f);
            }
        }
        if(walk<steps){
            auto pt=stone(end, float(walk), p.route[end]);
            flag(pt.x,pt.y,blue,.65f);
            oval(pt.x,pt.y,11,6,ink);oval(pt.x,pt.y,8,3.5f,blue);
        }
    }
    void ore(float x,float y,float s){
        push(x,y,s);
        poly(ink,{{-19,0},{-12,-20},{6,-26},{19,-15},{21,-1},{8,7}});
        poly(rgb(0xd58120),{{-15,-2},{-9,-17},{6,-23},{16,-14},{17,-3},{6,4}});
        poly(gold,{{-15,-2},{-9,-17},{6,-23},{8,-9}});
        poly(paper,{{-9,-17},{6,-23},{8,-15}});pop();
    }
    void vein(float x,int side){
        oval(x,426,80,11,fade(ink,.45f));
        if(sprite("ruins10",{x-81,316,162,117},{.005f,.535f,.49f,.429f})){
            star(x+12,341,7+3*sinf(now*6),paper,4);star(x-42,378,7+4*sinf(3*now),paper,4);
            return;
        }
        C rock=rgb(0x5f5660);
        push(x,426,1,0,side?-1:1);
        oval(0,1,86,14,fade(ink,.45f));
        for(int i=-2;i<=2;i++){
            float a=i*25.f,h=87-std::abs(i)*23;
            poly(ink,{{a-32,2},{a-17,-h+4},{a+3,-h},{a+25,-h*.58f},{a+31,4}});
            poly(rock,{{a-27,0},{a-13,-h+8},{a+3,-h+4},{a+20,-h*.55f},{a+27,0}});
            poly(edge,{{a-13,-h+8},{a+3,-h+4},{a+16,-h*.55f},{a-4,-h*.45f}});
        }
        for(float dx:{-35.f,35.f}){line(dx,-3,dx*.76f,-58,ink,16);line(dx,-3,dx*.76f,-58,rgb(0xa4542d),9);}
        box(-43,-63,86,16,ink);box(-40,-60,80,9,rgb(0xbd703a));
        oval(0,-13,23,30,ink);box(-22,-15,44,15,ink);
        for(int i=0;i<7;i++)ore(i*19-56,-5-std::abs(i-3)*5,.6f+(i%2)*.34f);
        ore(2,-64,.72f);ore(22,-54,.6f);ore(49,-35,.6f);
        star(33,-64,7+3*sinf(now*6),paper,4);star(-42,-31,7+4*sinf(3*now),paper,4);
        pop();
    }
    void worker(const Miner &m){
        float s=m.side?-1:1;
        bool work=m.progress>0&&!m.fleeing;
        float arm=work?cosf(m.progress*25):0;
        float gait=work?0:sinf(m.stride);
        push(m.x,m.y,.94f,0,(m.bag||m.fleeing)?-s:s);
        oval(0,0,21,6,fade(ink,.36f));
        for(float r:{-1.f,1.f}){
            float X=r*(6+gait*8);
            line(r*5,-21,X,-4,ink,9);oval(X+2,-4,7,4,ink);
        }
        push(0,-std::abs(gait)*3,1,arm*10+4);
        tile({-13,-36,26,24},ink,5);box(-10,-34,20,17,m.side?red:blue);
        box(-10,-24,20,4,ink);
        if(m.bag){tile({-24,-33,19,21},ink,4);box(-22,-30,15,15,rgb(0xae6026));ore(-18,-31,.55f);ore(-10,-33,.48f);}
        sprite("works10",{-21,-71,43,40},{.524f,.538f,.45f,.42f},m.side?rgb(0xff9b80):rgb(0xffffff));
        line(-6,-29,14,-25,ink,8);
        push(12,-26,1,work?52+arm*59:12+gait*10);
        line(0,10,0,-29,ink,7);line(0,10,0,-29,rgb(0xc67f43),3);
        poly(ink,{{-19,-20},{-10,-33},{8,-33},{19,-20},{0,-24}});
        poly(muted,{{-15,-24},{-9,-31},{7,-31},{14,-24},{0,-27}});
        pop();pop();
        if(work){box(-20,-75,40,7,ink);box(-18,-73,36*m.progress,3,gold);if(arm>.7f)star(47,-16,9,gold,5);}
        pop();
    }
    void village(const Flag &f){
        float x=f.x;C a=f.owner<0?red:f.owner>0?blue:muted;
        push(x,423,1);
        oval(0,0,79,12,fade(ink,.42f));
        if(f.building&&f.works<=0){
            bool watch=f.building==Watch,med=f.building==Infirmary;
            Rect uv=watch?Rect{.035f,.484f,.433f,.493f}:med?Rect{.5f,.042f,.496f,.391f}:Rect{0,.129f,.497f,.295f};
            float w=watch?126:171,h=watch?148:med?126:102;
            if(sprite("outposts10",{-w*.5f,9-h,w,h},uv)){
                pop();flag(x-56,420,shade(a,.86f),.94f,f.owner<0?-1:1);return;
            }
        }
        if(f.building==Watch&&f.works<=0){
            tile({-35,-120,70,123},ink,6);box(-31,-115,62,115,edge);
            for(int i=0;i<6;i++)box(-31,-i*17,62,3,fade(ink,.6f));
            for(float j:{-34.f,-11.f,12.f}){box(j,-134,19,25,ink);box(j+3,-131,13,21,muted);}
            box(-8,-92,16,43,ink);box(-25,-49,50,37,shade(a,.75f));mark(2,0,-31,36,paper,ink);
        }else if(f.building&&f.works<=0){
            tile({-55,-56,110,59},ink,5);box(-49,-49,98,48,rgb(0xe0ac70));
            poly(ink,{{-72,-49},{0,-106},{72,-49}});
            poly(shade(a,.79f),{{-58,-54},{0,-99},{58,-54}});
            tile({-16,-42,32,43},ink,7);
            for(float q:{-40.f,25.f})box(q,-34,14,17,ink);
            mark(f.building==Infirmary?4:6,0,-69,33,paper,a);
        }else{
            for(int i=-3;i<=3;i++){
                float q=i*15.f;
                poly(ink,{{q-8,0},{q-8,-19},{q,-30},{q+8,-19},{q+8,0}});
                box(q-5,-19,10,17,rgb(0xb57243));
            }
        }
        pop();flag(x-(f.building?44:0),418,shade(a,.79f),1.19f,f.owner<0?-1:1);
    }
};
}







