// Shared centre lines used by the simulation, input, route overview and renderer.
struct Point {float x,y;};
inline bool trailUnit(int k){return k==8||k==minerKind;}
inline float riverX(float y){return 1388.f + 15*sinf(y*.021f)+44*expf(-powf((y-950)/156,2));}
inline bool west(float x,float y){return x<riverX(y);}
inline float bend(int a,int b,float t){
    if(a==b)return 0;
    if(a>b)return -bend(b,a,1-t);
    float phase=2.81f*a+4.2f*b;
    // Keep the two north crossings separated and the path aligned with the deck.
    float arc=sinf(t*3.141593f);
    if(a==Pass&&b==JadeMine)return 44*arc;
    if(a==Grove&&b==Pass)return 49*arc;
    if(b==CrownHub&&a==Grove)return -23*arc;
    if(b==CrownHub&&a==Ford)return 5*arc;
    float span=std::min(52.f,distance(a,b)*.085f);
    return span*sinf(t*3.141593f)*(.84f*sinf(t*7.8f+phase)+.34f*cosf(t*14.2f+phase));
}
inline Point centerLine(int a,int b,float t){
    if(a==b||b<0)return {city[a].x,city[a].y};
    float q=bend(a,b,t)/distance(a,b);
    float dx=city[b].x-city[a].x,dy=city[b].y-city[a].y;
    return {city[a].x+dx*t-dy*q,city[a].y+dy*t+dx*q};
}
constexpr Edge spans[]={{JadeMine,Pass},{Grove,Pass},{Grove,CrownHub},{Ford,CrownHub}};
constexpr int spanCount=int(std::size(spans));
constexpr const char* bridgeNames[]={"翠谷桥","鹰峡桥","日轮桥","石湾桥"};
inline int bridgeIndex(int a,int b){
    for(int i=0;i<spanCount;i++)if((spans[i].a==a&&spans[i].b==b)||(spans[i].a==b&&spans[i].b==a))return i;
    return -1;
}
struct Bridge{
    bool intact=true;
    float work=0, duration=0, lock=0;
    int crew=-1;
    float at=0, angle=0;
    Point center{},left{},right{};
    void locate(int i){
        auto [a,b]=spans[i];
        float l=0,r=1;
        for(int step=0; step<16;step++){
            float t=(l+r)*.5f;auto pt=centerLine(a,b,t);
            if(west(pt.x,pt.y))l=t;else r=t;
        }
        at=(l+r)*.5f;center=centerLine(a,b,at);
        auto p=centerLine(a,b,at-.012f),q=centerLine(a,b,at+.012f);
        angle=std::clamp(atan2f(q.y-p.y,q.x-p.x),-.72f,.72f);
        float slope=tanf(angle);
        left={center.x-97,center.y-97*slope};right={center.x+97,center.y+97*slope};
    }
};
struct Lab {
    int level[21]{};
    int kind=-1;
    float progress=0,duration=0;
    int paid=0;
};
inline int researchCost(int current){return 35+current*20;}
inline int researchSeconds(int current){return 15+current*7;}
inline float paceFactor(int k){return k==minerKind?.48f:k==8?1.16f:0.f;}
inline float trainingTime(int k,float base,bool drill){return base*(k==minerKind?1.50f:1.82f)*(drill?.74f:1.f);}


