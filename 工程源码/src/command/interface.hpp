#pragma once
#include "province.hpp"
#include "../crossing/model.hpp"
#include "../crossing/footwork.hpp"
#include <functional>
#include <memory>
namespace march {
enum Screen {Map,Camp,Briefing,Field,Report,Title};
enum MapModal {NoModal,CastleUpModal,RegionalModal,LoreModal};
struct Hot {Rect area;std::function<void()> click;};
struct Front:Province{
    Profile p;
    int page=0,town=-1,walking=-1,loreStage=0;
    float scroll=0,travel=0,pan=0,menuClock=0;
    float mapZoom=1.f,mapPanX=0.f,mapPanY=0.f;
    bool mapGrabbing=false,mapPanArmed=false;
    float mapDragX=0.f,mapDragY=0.f,mapStartX=0.f,mapStartY=0.f,mapVelX=0.f,mapVelY=0.f;
    MapModal mapModal=NoModal;
    bool follow=true;
    int frontier()const{
        int f=std::min(p.cleared,stages-1);
        return p.reached(f)?f:f-1;
    }
    bool pending()const{return p.cleared>0&&p.cleared<stages&&!p.reached(p.cleared);}
    void choose(int choice){
        if(!pending()||walking>=0)return;
        stage=p.cleared;p.route[stage]=choice; mapZoom=1;mapPanX=mapPanY=mapVelX=mapVelY=0;
        walking=stage;travel=0;save();sound("step_left");
    }
    void tick(float dt,int dx=0){
        menuClock+=dt;
        if(wraithSpin>0.f){
            float prev=wraithSpin;
            wraithSpin=std::max(0.f,wraithSpin-dt*2.4f);
            if(prev>0.5f && wraithSpin<=0.5f) wraithPose=wraithNextPose;
        }
        if(wraithChatterTime>0.f) wraithChatterTime=std::max(0.f,wraithChatterTime-dt);
        if(comicAnim<1.f) comicAnim=std::min(1.f,comicAnim+dt*3.2f);
        if(paused)return;
        now+=dt;
        if(screen==Map&&walking>=0){
            int prev=int(travel);travel+=dt*3.6f;
            if(travel>=steps){walking=-1;sound("crystal_chime");}
            else if(int(travel)>prev)sound("step_left");
        }
        if(screen!=Field)return;
        if(strategic)return;
        if(town>=0&&b->flags[town].owner!=1)town=-1;
        if(follow)pan=scroll;
        if(dx){follow=false;pan=std::clamp(pan+dx*dt*900,0.f,b->width-1600);}
        auto *u=b->find(b->possess);
        float target=follow?(u?u->x:b->lead())-692:pan;
        scroll+=(std::clamp(target,0.f,b->width-1600)-scroll)*std::min(1.f,dt*6);
    }
    void zoomMapAt(float deltaWheel){
        float oldZ = mapZoom;
        float factor = (deltaWheel < 0) ? 1.18f : (1.f / 1.18f);
        mapZoom = std::clamp(mapZoom * factor, 1.f, 2.2f);
        float wx = (mx + mapPanX) / oldZ;
        float wy = (my + mapPanY) / oldZ;
        mapPanX = std::clamp(wx * mapZoom - mx, 0.f, std::max(0.f, 1600.f * mapZoom - 1600.f));
        mapPanY = std::clamp(wy * mapZoom - my, 0.f, std::max(0.f, 900.f * mapZoom - 900.f));
    }
    void moveMapPan(float x, float y){
        if(mapPanArmed && !mapGrabbing && screen==Map && !paused && mapModal==NoModal && mapZoom>1.01f){
            if(range(x-mapStartX, y-mapStartY)>6.f){
                mapGrabbing=true; mapDragX=x; mapDragY=y;
            }
        }
        if(!mapGrabbing)return;
        if(screen==Map&&!paused&&mapModal==NoModal){
            float dx=mapDragX-x, dy=mapDragY-y;
            mapPanX = std::clamp(mapPanX + dx, 0.f, std::max(0.f, 1600.f * mapZoom - 1600.f));
            mapPanY = std::clamp(mapPanY + dy, 0.f, std::max(0.f, 900.f * mapZoom - 900.f));
            mapVelX = dx * 28.f; mapVelY = dy * 28.f;
        }
        mapDragX=x;mapDragY=y;
    }
    void mapPanMotion(int dx, int dy, float dt){
        if(screen!=Map||paused||mapModal!=NoModal||mapZoom<=1.01f)return;
        if(dx||dy){
            float spd=760.f;
            mapPanX=std::clamp(mapPanX+dx*dt*spd,0.f,std::max(0.f,1600.f*mapZoom-1600.f));
            mapPanY=std::clamp(mapPanY+dy*dt*spd,0.f,std::max(0.f,900.f*mapZoom-900.f));
        }else if(!mapGrabbing&&(std::abs(mapVelX)>1.f||std::abs(mapVelY)>1.f)){
            mapPanX=std::clamp(mapPanX+mapVelX*dt,0.f,std::max(0.f,1600.f*mapZoom-1600.f));
            mapPanY=std::clamp(mapPanY+mapVelY*dt,0.f,std::max(0.f,900.f*mapZoom-900.f));
            float damp=std::exp(-dt*9.5f); mapVelX*=damp; mapVelY*=damp;
        }
    }
    void panBy(float d){
        if(screen==Title&&leaf==Comic){if(d>0)comicStep(1);else if(d<0)comicStep(-1);return;}
        if(screen==Map&&!paused&&mapModal==NoModal){zoomMapAt(d);return;}
        if(screen==Field&&strategic&&!paused){if(!worksOpen)zoomAt(d);return;}
        if(screen==Field&&!paused&&town<0){follow=false;pan=std::clamp(pan+d,0.f,b->width-1600);}
    }
    void pickTown(int i){
        auto &f=b->flags[i];
        if(f.owner==1){town=town==i?-1:i;b->aim=-1;}
        else if(f.known||b->visible(f.x))b->command(2,f.x);
        else b->say("先派部队侦察");
    }
    int stage=0,focus=0,earned=0,speed=1,tutStep=0,jukeboxTrack=-1;
    int wraithPose=0,wraithNextPose=0,wraithLineIdx=0;
    float wraithSpin=0.f,wraithChatterTime=0.f;
    string wraithChatter;
    Screen screen=Title;
    bool paused=false,running=true,full=false,testing=false,saveError=false,first=false,tutorialRun=false,tutGoldGifted=false;
    void triggerWraithSpin(int pose){
        wraithNextPose = std::clamp(pose, 0, 3);
        wraithSpin = 1.f;
    }
    void pokeWraith(){
        static constexpr const char* lines[] = {
            "“呜哇！别戳啦领主大人～樱花帽都要转飞出去啦♪”",
            "“领主大人嘛～打完这一仗能请姐姐喝两杯青穗苹果酒不？拜托拜托～”",
            "“哼哼！本小姐可是前黑塔王牌向导（自称），听我的保准大获全胜！”",
            "“……咦？刚才脑子里好像响了一下『编号W-09』？算啦，肯定是饿晕了！”",
            "“偷偷告诉你哦……领主大人认真拉小旗指挥的样子，还蛮帅的嘛（小声）♪”"
        };
        int nextP = (wraithPose + 1) % 3;
        triggerWraithSpin(nextP);
        wraithChatter = lines[wraithLineIdx % 5];
        wraithLineIdx++;
        wraithChatterTime = 4.2f;
        sound("crystal_chime");
    }
    // Live Animated Standee ("绯纱"): 3D spin/turn (转动), cute pout wiggle (撒娇), drifting petals/sparkles & click interactivity!
    void drawGuideStandee(float cx, float bottomY, float size, int forcedPose = -1, bool clickable = true){
        int pose = (forcedPose >= 0 && wraithSpin <= 0.f && wraithChatterTime <= 0.f) ? forcedPose : wraithPose;
        float spinPhase = wraithSpin > 0.f ? (1.f - wraithSpin) * 3.141593f : 0.f;
        float sx = wraithSpin > 0.f ? cosf(spinPhase) : 1.f;
        if (std::abs(sx) < 0.08f) sx = (sx >= 0.f ? 0.08f : -0.08f);
        float bob = (pose == 1) ? (3.5f * std::abs(sinf(now * 6.2f)))
                  : (pose == 3) ? (5.5f * sinf(now * 1.7f))
                  : (4.0f * sinf(now * 2.8f));
        float tilt = (pose == 1) ? (4.6f * sinf(now * 5.8f))
                   : (pose == 2) ? (2.6f * cosf(now * 4.2f))
                   : (pose == 0) ? (1.8f * sinf(now * 2.4f)) : 0.f;
        float sy = (pose == 1) ? (1.0f + 0.024f * sinf(now * 12.4f)) : 1.0f;

        C haloCol = (pose == 3) ? crown::Palette::CrystalCyan : (pose == 1 ? rgb(0xff8ca8) : violet);
        oval(cx, bottomY - size * 0.48f, size * 0.44f, size * 0.46f, fade(haloCol, 0.14f));
        oval(cx, bottomY - size * 0.48f, size * 0.30f, size * 0.34f, fade(crown::Palette::IvoryText, 0.07f));

        push(cx, bottomY - bob, 1.f, tilt);
        glScalef(sx, sy, 1.f);
        guidePoseArt(pose, {-size * 0.5f, -size, size, size});
        pop();

        for (int i = 0; i < (pose == 3 ? 10 : 5); ++i) {
            float p = fmodf(now * (pose == 3 ? 0.32f : 0.55f) + i * 0.21f, 1.f);
            float px = cx + sinf(i * 2.3f + now * 1.6f) * size * 0.42f;
            float py = bottomY - size * (0.15f + p * 0.85f);
            float a = sinf(p * 3.14159f) * 0.80f;
            if (pose == 3) {
                oval(px, py, 3.5f, 2.2f, fade(i % 2 ? rgb(0xffb4c8) : crown::Palette::CrystalCyan, a));
            } else if (pose == 1) {
                star(px, py, 4.5f, fade(rgb(0xffa4be), a), 4);
            } else {
                star(px, py, 3.8f, fade(crown::Palette::GoldAccent, a * 0.8f), 4);
            }
        }
        if (clickable) {
            Rect hit{cx - size * 0.40f, bottomY - size * 0.94f, size * 0.80f, size * 0.92f};
            if (hover(hit)) hint = "点击绯纱立牌：让她转圈换动作、撒娇卖萌♪";
            bind(hit, [this] { pokeWraith(); });
        }
    }
    string alert,hint;
    float alertTime=0;
    std::unique_ptr<Battle> b;
    vector<Hot> actions;
    std::function<void(string)> sound;
    std::function<void()> fullscreen;
    Front(GfxRenderer &renderer):Province{{renderer}}{}
    void load(){
        moonFound=bool(std::ifstream("moon.dat"));
        std::ifstream file("march_v6.dat");
        if(!file)file.open("march_v5.dat");
        if(file&&!p.read(file)){saveError=true;return;}
        hasJourney=bool(file);stage=frontier();
    }
    void save(){
        if(testing||saveError)return;
        std::ofstream f("march_v6.tmp");p.write(f);f.close();
        saveError=!f||!MoveFileExW(L"march_v6.tmp",L"march_v6.dat",MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    void msg(string t){alert=t;alertTime=2;}
    void scene(Screen s){screen=s;paused=false;alertTime=0;g.invalidateFrostedBackdrop();if(s!=Map){mapModal=NoModal;mapGrabbing=mapPanArmed=false;}}
    void enterBriefing(){save();scene(Briefing);sound("page_flip");}
    void start(){
        tutorialRun=false;tutStep=0;tutGoldGifted=false;
        town=-1;scroll=pan=0;follow=true;save();b=std::make_unique<Battle>(stage,p);scene(Field);if(strategic)beginWar(false);speed=1;sound("horn_battle");
    }
    void startTutorial(){
        tutorialRun=true;tutStep=0;tutGoldGifted=false;
        stage=0;town=-1;scroll=pan=0;follow=true;save();b=std::make_unique<Battle>(0,p);scene(Field);if(strategic)beginWar(true);speed=1;sound("crystal_chime");
    }
    void finish(){
        scene(Report);
        hasJourney=true;
        if(tutorialRun){
            first=false;earned=0;
            sound(b->result>0?"victory_fanfare":"defeat_toll");
            return;
        }
        first=b->result>0&&!p.best[stage];
        if(b->result>0){earned=p.reward(stage,b->stars());save();sound("victory_fanfare");}
        else {earned=0;sound("defeat_toll");}
    }
    void advance(){
        if(tutorialRun){tutorialRun=false;tutStep=0;stage=0;scene(Map);return;}
        if(stage+1<stages&&b->result>0&&p.reached(stage+1))++stage;
        scene(Map);
    }
    void bind(Rect r,std::function<void()> action){actions.push_back({r,action});}
    bool hover(Rect r)const{return r.contains(mx,my);}
    bool button(Rect r,string title,std::function<void()> action,C bg=mid,int icon=-1,int size=21){
        bool hot=hover(r);bool primary=(bg.r>0.82f&&bg.g>0.68f&&bg.b<0.50f);
        float x=r.x,y=r.y,w=r.w,h=r.h;
        C fill = primary ? (hot ? rgb(0x3a2e1a, 0.96f) : rgb(0x231d12, 0.94f))
                         : (hot ? rgb(0x1b2638, 0.95f) : rgb(0x0c1320, 0.90f));
        C bd   = primary ? (hot ? rgb(0xffe79a) : crown::Palette::GoldAccent)
                         : (hot ? crown::Palette::HairlineBright : crown::Palette::HairlineSilver);
        g.fillRect(x,y,w,h,fill);
        if(hot) g.fillGradV(x+1,y+1,w-2,h-2,fade(bd,0.14f),fade(bd,0.02f));
        g.drawRectOutline(x,y,w,h,bd,hot?1.5f:1.0f);
        g.drawRectOutline(x+3,y+3,w-6,h-6,fade(bd,0.22f),1.0f);
        if(hot||primary){
            g.drawDiamond(x+9,y+h*.5f,3.f,bd,bd,1.f);
            g.drawDiamond(x+w-9,y+h*.5f,3.f,bd,bd,1.f);
        }
        C fg = primary ? rgb(0xfce6a8) : (hot ? rgb(0xfffdf5) : crown::Palette::IvoryText);
        float glyph=std::min(32.f,h*.58f);
        if(icon>=0)mark(icon,x+(w>240?36:26),y+h*.5f,glyph,primary?gold:fg,fill);
        label(title,x+w*.5f+(icon>=0?14:0),y+h*.5f,size,fg);
        bind(r,action);return hot;
    }
    void click(){
        for(auto i=actions.rbegin();i!=actions.rend();++i)if(hover(i->area)){
            auto act=i->click;sound("ui_click");act();return;
        }
        if(screen==Field&&strategic&&!paused){mapInput();return;}
        if(screen!=Field||paused||my<90||my>671)return;
        if(town>=0){town=-1;return;}
        float wx=mx+scroll;
        if(b->aim>=0){b->cast(std::clamp(wx,155.f,b->width-155));return;}
        int id=0;float d=53;
        for(auto &u:b->units)if(!u.side){
            float distance=range(wx-u.x,my-u.y+36);
            if(distance<d){id=u.id;d=distance;}
        }
        if(id){follow=true;b->possess=b->possess==id?0:id;sound("crystal_chime");b->duration=0;return;}
        for(int i=0;i<3;i++)if(std::abs(wx-b->flags[i].x)<90&&my>200&&my<450){pickTown(i);return;}
        b->say("点蓝军附身，点旗帜集结或建设");
    }
    void cancel(){
        if(screen==Field&&!paused){
            if(strategic){unpick();return;}
            if(town>=0)town=-1;
            else if(b->aim>=0)b->aim=-1;
            else b->possess=0;
        }
    }
#include "title.inc"
    void key(int k){
        if(k==VK_F11){fullscreen();return;}
        if(screen==Title){titleKey(k);return;}
        if(k==VK_ESCAPE){
            if(paused){paused=false;g.invalidateFrostedBackdrop();}
            else if(screen==Map&&mapModal!=NoModal)mapModal=NoModal;
            else if(screen==Briefing)scene(Camp);
            else if(screen==Camp){save();scene(Map);}
            else if(screen==Report)advance();
            else if(screen==Field&&(town>=0||b->aim>=0||(strategic&&(chosen||cityMenu>=0||bridgeMenu>=0||aimSpell>=0||worksOpen)))){cancel();g.invalidateFrostedBackdrop();}
            else {g.captureFrostedBackdrop();paused=true;}
            return;
        }
        if(k==VK_SPACE&&screen==Field){
            if(strategic&&worksOpen){worksOpen=false;g.invalidateFrostedBackdrop();return;}
            if(town>=0){town=-1;return;}
            paused=!paused;
            if(paused)g.captureFrostedBackdrop(); else g.invalidateFrostedBackdrop();
            return;
        }
        if(paused)return;
        if(screen==Map&&walking>=0)return;
        if(screen==Field&&town>=0&&k==VK_RETURN){town=-1;return;}
        if(k==VK_RETURN){
            if(screen==Briefing)start();
            else if(screen==Camp){if(strategic)enterBriefing();else start();}
            else if(screen==Map&&mapModal==NoModal){if(pending())msg("请选择路线 1 或 2");else enterBriefing();}
            else if(screen==Report)advance();
            return;
        }
        if(screen==Map){
            if(k==VK_HOME){mapZoom=1.f;mapPanX=mapPanY=0.f;return;}
            if(mapModal!=NoModal)return;
            if(pending()&&(k=='1'||k=='2'))choose(k-'0');
            if(mapZoom<=1.02f){
                if(k==VK_LEFT&&stage>0)--stage;
                if(k==VK_RIGHT&&stage<frontier())++stage;
            }
        }
        if(screen!=Field)return;
        if(town>=0)return;
        if(strategic){warKey(k);return;}
        if(k>='1'&&k<='5')b->recruit(k-'1');
        if(k=='M')b->hire();
        if(k=='V')b->garrison(mineGuard);
        if(k=='C'||k==VK_END){follow=true;town=-1;}
        if(k==VK_HOME){follow=false;pan=0;town=-1;}
        if(k=='Q'||k=='E'){town=-1;b->select(k=='Q'?0:1);}
        if(k=='Z'||k=='X')b->command(k=='Z'?0:1);
        if(k=='F')cancel();
    }
    bool isCounterattack()const{
        if(!strategic||!war||war->tutorial)return false;
        auto &m=*war;
        int activeTotal=0;
        for(int i=0;i<delta::N;++i) activeTotal+=m.activeCity[i];
        int owned=m.ownedCities(0);
        if(owned>=3 && owned*2>=activeTotal)return true;
        for(int s=1;s<m.numFactions;++s){
            if(!m.factionAlive(s))return true;
            if(m.t[m.home(s)].besiegers>0 && m.t[m.home(s)].owner==s)return true;
        }
        return false;
    }
    string currentTrackLabel()const{
        string id=track();
        for(int i=0;i<musicTrackCount;++i)if(id==musicTracks[i].id)return string(musicTracks[i].title)+" - "+musicTracks[i].artist;
        return id;
    }
    string track()const{
        if(jukeboxTrack>=0&&jukeboxTrack<musicTrackCount)return musicTracks[jukeboxTrack].id;
        // 开始游戏、进入设置、阅读剧情漫画 → Enchanted Valley (CC BY 4.0)
        if(screen==Title)return "bgm_lost";
        if(screen==Report){
            if(stage==8&&b&&b->result==1)return "bgm_angel";
            return "bgm_prep";
        }
        // 备战区 / 远征大地图 / 军营编队 / 战前简报 → Folk Round (CC BY 4.0)
        if(screen!=Field)return "bgm_prep";
        // 战场动态配乐：普通冒险大反击时无缝切入 Celtic Impulse (CC BY 4.0)!
        if(isCounterattack())return "bgm_hanabi";
        if(tutorialRun||stage==0)return "bgm_mallow";     // 新手 & 第1关青穗：Windswept
        if(stage==1||stage==3)return "bgm_subtitle";      // 第2关寒鸦岭 & 第4关深炉：Touching Moments
        if(stage==2||stage==4||stage==6)return "bgm_imagine"; // 第3/5/7关：Crusade
        return "bgm_angel";                               // 第6/8/9关雨雪终局：Heartbreaking
    }
    void backdrop(bool atlas){
        const char *file=atlas?"atlas":stage<3?"green":stage<6?"mine":"snow";
        auto tex=g.getTexture(string("command/")+file+".png");
        g.drawTexture(tex,0,0,1600,atlas?900:800);
    }
    void points(float x,float y,int n,float s){
        for(int i=0;i<3;i++){
            float X=x+(i-1)*s*2.1f,Y=y+(i==1?-s*.23f:0);
            star(X,Y,s+3,ink);star(X,Y,s,n>i?gold:edge);
        }
    }
    void awards(float x,float y,bool compact=false){
        float step=compact?104.f:126.f;
        float bSz=compact?38.f:48.f;
        int fSz=compact?15:19;
        auto item=[&](int icon,C a,string name){
            badge(icon,x+bSz*.45f,y,bSz,a);label(name,x+bSz+.06f*step,y,fSz,paper,0);x+=step;
        };
        for(int i=0;i<classes;i++)if(troop[i].unlock==stage+1){
            float fs=compact?36.f:46.f;
            plate({x-2,y-fs*.5f-2,fs+4,fs+4},ink,blue,6);face(i,{x,y-fs*.5f,fs,fs});
            label(troop[i].name,x+fs+6,y,fSz,paper,0);x+=step;
        }
        for(int i=0;i<6;i++)if(passives[i].unlock==stage+1){talent(i,x+bSz*.45f,y,bSz,false);label(passives[i].name,x+bSz+.06f*step,y,fSz,paper,0);x+=step;}
        for(int i=0;i<6;i++)if(spells[i].unlock==stage+1)item(i+20,violet,spells[i].name);
        if(stage==8)item(31,gold,"归乡王冠");
    }
    // Completely Frameless, Borderless Floating Hand-Painted Icon Button (NO black tray, NO circle rings, NO text box!)
    // Rich interactive hover aura, smooth scale-up & upward float lift directly over the painted continent map!
    void mapIcon(float cx, float cy, float rad, int icon, string caption, C accent, std::function<void()> action, bool lit = false, int artEmblem = -1) {
        Rect hit{cx - rad - 10, cy - rad - 10, (rad + 10) * 2, (rad + 10) * 2 + 24};
        bool hot = hover(hit);
        float lift = hot ? -6.f : (lit ? -3.f : 0.f);
        float iy = cy + lift;
        float es = rad * (hot ? 2.48f : lit ? 2.30f : 2.12f);

        // Soft natural contact shadow + warm radiant aura ONLY on hover/active (ZERO solid circles or black boxes!)
        oval(cx, cy + rad * 0.72f, rad * 0.92f, rad * 0.28f, fade(ink, hot ? 0.42f : 0.30f));
        if (hot || lit) {
            float pulse = 0.5f + 0.5f * sinf(now * 4.5f);
            oval(cx, iy, rad * (1.35f + 0.14f * pulse), rad * (1.35f + 0.14f * pulse), fade(hot ? gold : accent, 0.22f));
            oval(cx, iy, rad * 0.98f, rad * 0.98f, fade(hot ? rgb(0xfff1b8) : accent, 0.18f));
            star(cx + rad * 0.85f, iy - rad * 0.78f, 5.5f + 2.f * pulse, gold, 4);
        }

        // Pure transparent hand-painted artwork icon floating seamlessly over the map!
        C tint = hot ? rgb(0xffffff) : lit ? rgb(0xfff8e2) : rgb(0xf6f3ea);
        if (artEmblem >= 0) {
            uiEmblem(artEmblem, {cx - es * 0.5f, iy - es * 0.5f, es, es}, tint);
        } else if (icon == 36) {
            g.drawTexture(g.getTexture("ui/app_icon_emblem.png"), cx - es * 0.46f, iy - es * 0.46f, es * 0.92f, es * 0.92f, tint);
        } else {
            mark(icon, cx, iy, rad * 1.45f, (hot || lit) ? gold : accent, ink);
        }

        // Clean borderless shadowed label directly below the icon (zero opaque black pill!)
        float ly = cy + rad + 15.f;
        label(caption, cx + 1.2f, ly + 1.5f, hot ? 18.f : 17.f, fade(ink, 0.90f));
        label(caption, cx, ly, hot ? 18.f : 17.f, (hot || lit) ? gold : paper);
        if (hot || lit) box(cx - 22.f, ly + 11.f, 44.f, 1.8f, fade(gold, 0.85f));
        bind(hit, action);
    }

    void mapModalView() {
        actions.clear();
        box(0, 0, 1600, 900, fade(ink, .74f));
        bind({0, 0, 1600, 900}, [this] { mapModal = NoModal; });
        Rect panel{210, 92, 1180, 716};
        g.drawHollowPanel(panel, crown::Palette::ObsidianPanel, crown::Palette::GoldAccent);
        bind(panel, [] {});
        button({1232, 122, 126, 48}, "返回 Esc", [this] { mapModal = NoModal; }, mid, -1, 18);

        if (mapModal == CastleUpModal) {
            label("战地研究手册",800,147,31,gold);
            g.drawHollowDivider(800,189,510,gold);
            castleTierArt(2,{327,219,260,190});
            wonderTempleArt({991,201,270,222});
            label("主城研究所",459,444,26,blue);
            label("太阳古殿",1120,444,26,gold);
            label("点击主城 → 研究所 → 选择兵种",459,491,20,paper);
            label("占领、重建至五级并守住古殿",1120,491,20,paper);
            for(int j=0;j<4;j++){
                float x=337+j*304.f;
                g.drawDiamond(x,552,18,j<2?blue:gold,paper,1);
                label(to_string(j+1),x,552,17,ink);
                label("攻击 +"+to_string((j+1)*15)+"%",x,603,22,j<2?blue:gold);
                label(to_string(delta::researchCost(j))+" 金   ·   "+to_string(delta::researchSeconds(j))+" 秒",x,643,18,paper);
            }
            label("研究和训练可以同时进行。主城被围时暂停研究，失去古殿时暂停高级研究。",800,707,18,paper);
            label("已完成的研究保留到本局结束。下次出征时，每个兵种都从零级开始。",800,746,18,muted);
        } else if (mapModal == RegionalModal) {
            label("不同地形城堡  ·  地域特产兵种图鉴", 800, 146, 32, gold);
            g.drawHollowDivider(800, 188, 510, crown::Palette::GoldAccent);
            label("在战场中占领并派兵驻守重建至 I 阶 后，对应地形子城将解锁专属特产兵种（[R] 快捷键生产）", 800, 224, 18, paper);
            for (int i = 0; i < int(std::size(regionalCodex)); ++i) {
                const auto &rc = regionalCodex[i];
                bool unl = p.regionUnlocked(i);
                float y = 258 + i * 98.f;
                Rect r{254, y, 1092, 84};
                plate(r, unl ? rgb(0x102030) : rgb(0x0b1019), unl ? gold : edge, 5);
                face(rc.specialKind, {268, y + 10, 64, 64}, !unl);
                label(string(rc.terrain) + "  ·  " + rc.cityName, 354, y + 28, 21, unl ? gold : muted, 0);
                label("特产兵种：" + string(rc.specialName), 648, y + 28, 20, unl ? mint : muted, 0);
                label(rc.desc, 354, y + 58, 16, unl ? paper : muted, 0);
                tile({1154, y + 22, 172, 40}, unl ? rgb(0x14332a) : rgb(0x1c1518), 4);
                label(unl ? "已解锁 · 占城可产" : ("过第" + to_string(rc.unlockStage) + "关"), 1240, y + 42, 14, unl ? mint : muted);
            }
            label("通关可解锁更多特产。太阳古殿独有的圣殿骑在重建后即可招募。", 800, 766, 17, muted);
        } else if (mapModal == LoreModal) {
            label("远征编年史  ·  战役剧情卷轴", 800, 146, 32, gold);
            g.drawHollowDivider(800, 188, 510, crown::Palette::GoldAccent);
            for (int i = 0; i < stages; ++i) {
                bool unl = (i <= frontier());
                float x = 252 + i * 122.f;
                Rect tab{x, 210, 112, 42};
                bool sel = (loreStage == i);
                plate(tab, sel ? rgb(0x282012) : unl ? rgb(0x0e1827) : rgb(0x0a0d14), sel ? gold : unl ? blue : edge, 4);
                label("第 " + to_string(i + 1) + " 关", x + 56, 231, 17, sel ? gold : unl ? paper : muted);
                if (unl) bind(tab, [this, i] { loreStage = i; sound("page_flip"); });
            }
            int s = std::clamp(loreStage, 0, frontier());
            chapterArt(s, {254, 268, 1092, 196});
            g.fillGradV(254, 340, 1092, 124, fade(ink, 0), rgb(0x090f1a));
            label(stageStories[s].actName, 282, 412, 18, gold, 0);
            label("第 " + to_string(s + 1) + " 关  ·  " + chapter[s].title, 282, 444, 30, paper, 0);
            paragraph(stageStories[s].chronicle, 268, 486, 1064, 20, paper);
            plate({254, 650, 1092, 92}, rgb(0x14120c, .96f), gold, 5);
            paragraph(stageStories[s].fogIntel, 276, 668, 1048, 18, gold);
        }
    }

#include "briefing.inc"
    void map() {
        int end = frontier();
        // Soft ambient top/bottom edge feathering so floating icons & typography read cleanly with ZERO heavy black boxes!
        chartCamera(end, walking < 0 ? steps : travel, mapZoom, mapPanX, mapPanY);
        atlas(p, end, walking < 0 ? steps : int(travel));
        g.fillGradV(0,0,1600,148,rgb(0x04070e,.84f),fade(ink,0));
        g.fillGradV(0,664,1600,236,fade(ink,0),rgb(0x04070e,.90f));
        for (int i = 0; i < 28; ++i) {
            float fx = std::fmod(i * 173.3f + now * (9.f + (i % 4) * 3.f), 1600.f);
            float fy = 900.f - std::fmod(i * 107.1f + now * (12.f + (i % 3) * 4.f), 900.f);
            float a = 0.22f + 0.35f * sinf(now * 2.1f + i);
            C mc = (i % 3 == 0) ? crown::Palette::GoldAccent : crown::Palette::CrystalCyan;
            g.fillCircle(fx, fy, 1.8f + (i % 2) * 0.7f, 1.8f + (i % 2) * 0.7f, {mc.r, mc.g, mc.b, a}, 8);
        }
        // The painted landmarks themselves are the destinations.
        for (int i=0;i<=end && i<stages;++i) {
            if (i==walking) continue;
            auto [x,y]=chart(ports[i]);
            float s=std::min(1.5f,mapZoom);
            Rect hit{x-73*s,y-83*s,146*s,122*s};
            if (y<74 || x<-90 || y>940 || x>1690) continue;
            bool hot=hover(hit)&&mapModal==NoModal, active=stage==i;
            float fy=y+6+3*sinf(now*3+i);
            flag(x+35*s,fy,active?rgb(0xe8961c):blue,(hot?.87f:.69f)*s);
            if (active||hot) {
                for(int j=0;j<9;++j){
                    float t=fmodf(now*.38f+j*.31f,1.f);
                    star(x+(48*sinf(13.f*j+now*.35f))*s,y-t*84*s,1+4*sinf(3.14f*t),fade(gold,1.f-t),4);
                }
                float cy=y+28*s;
                string name=to_string(i+1)+"  "+chapter[i].title;
                for(int dx:{-2,0,2})for(int dy:{-2,0,2})label(name,x+dx,cy+dy,21,ink);
                label(name,x,cy,21,hot?paper:gold);
                if(p.best[i]) points(x,cy+14,p.best[i],10);
            }
            bind(hit,[this,i]{stage=i;enterBriefing();});
        }
        // Hollow Knight Minimal Engraved Top-Left Header (matching Title Screen elegance!)
        g.drawTexture(g.getTexture("ui/app_icon_emblem.png"), 24, 14, 64, 64);
        label("绯  冕", 100, 38, 29, crown::Palette::IvoryText, 0);
        g.drawHollowDivider(168, 56, 70, fade(crown::Palette::GoldAccent, 0.72f));
        string subTitle = string("SCARLET CROWN   ·   ") + Profile::diffName(p.difficulty);
        label(subTitle, 100, 70, 13.f, crown::Palette::SilverMuted, 0);

        // Seamless Floating Top-Right Progress & Minimal Glass Zoom Controls (NO black bar!)
        Rect homeBtn{962, 28, 102, 34};
        bool homeHot = hover(homeBtn);
        tile(homeBtn, homeHot ? rgb(0x282012, 0.80f) : rgb(0x090f1a, 0.56f), 6);
        g.drawRectOutline(homeBtn.x, homeBtn.y, homeBtn.w, homeBtn.h, homeHot ? gold : fade(paper, 0.35f), 1.0f);
        label("主菜单", homeBtn.x + homeBtn.w * 0.5f, homeBtn.y + homeBtn.h * 0.5f, 14.5f, homeHot ? gold : paper);
        bind(homeBtn, [this] { frontPage(); });
        mark(36, 1086, 46, 26, blue, ink);
        label("通关 " + to_string(p.cleared) + "/9", 1108, 46, 17, paper, 0);
        mark(34, 1212, 46, 26, gold, ink);
        label("勋章 " + to_string(p.medals), 1234, 46, 17, gold, 0);
        Rect zm{1342, 28, 36, 34}, zr{1386, 28, 134, 34}, zp{1528, 28, 36, 34};
        auto glassZoomBtn = [&](Rect r, string txt, bool lit, int sz) {
            bool h = hover(r);
            tile(r, h ? rgb(0x282012, 0.78f) : lit ? rgb(0x16263a, 0.74f) : rgb(0x090f1a, 0.50f), 6);
            g.drawRectOutline(r.x, r.y, r.w, r.h, h || lit ? gold : fade(paper, 0.35f), 1.0f);
            label(txt, r.x + r.w * 0.5f, r.y + r.h * 0.5f, sz, h || lit ? gold : paper);
        };
        glassZoomBtn(zm, "−", false, 18);
        bind(zm, [this] { zoomMapAt(300.f); });
        glassZoomBtn(zr, mapZoom <= 1.03f ? "大陆全景" : "缩放 " + to_string(int(roundf(mapZoom * 100))) + "%", mapZoom > 1.03f, 14);
        bind(zr, [this] { mapZoom = 1.f; mapPanX = mapPanY = 0.f; });
        glassZoomBtn(zp, "+", false, 18);
        bind(zp, [this] { zoomMapAt(-300.f); });

        if (walking >= 0) {
            label("开拓道路    " + to_string(int(travel) + 1) + " / 6", 800, 802, 24, gold);
            actions.clear();
            return;
        }

        // Seamless Translucent Right Editorial Stage Vignette (NO heavy black obsidian wall blocking the painted continent!)
        if (pending()) {
            label("选择下一段行军路线",944,774,20,gold);
            for(int j=1;j<=2;++j) {
                auto d=perks[forkBonus(p.cleared,j)];
                float x=710+420*(j-1);
                Rect r{x,792,398,91};
                bool hot=hover(r);
                C col=(j==1?gold:mint);
                mark(d.icon,x+42,835,hot?64:52,col,ink);
                label(to_string(j)+"   "+d.name,x+86,816,23,hot?gold:paper,0);
                label(d.desc,x+86,853,16,paper,0);
                if(hot)box(x+86,873,220,2,col);
                bind(r,[this,j]{choose(j);});
            }
        } else {
            float ax=1360,ay=815;
            Rect startHit{1154,765,412,114};
            bool hot=hover(startHit);
            float ay2=ay-(hot?6:0);
            string name=string(p.best[stage]?"重访  ·  ":"出征  ·  ")+chapter[stage].title;
            for(int dx:{-2,0,2})for(int dy:{-2,0,2})label(name,ax+dx,ay2+dy,29,ink);
            label(name,ax,ay2,29,hot?paper:gold);
            mark(30,ax+159,ay2,34,hot?paper:gold,ink);
            g.drawHollowDivider(ax,ay2+26,164,fade(gold,hot?1.f:.8f));
            bind(startHit,[this]{enterBriefing();});
        }

        // COMPLETELY FRAMELESS FLOATING PAINTED ICON DOCK (ZERO black dock box, ZERO circle frames!)
        mapIcon(76,  816, 32, 0,  "出战编队", blue,   [this] { scene(Camp); }, false, 0);
        mapIcon(168, 816, 32, 31, "研究手册", gold,   [this] { mapModal = CastleUpModal; sound("page_flip"); }, mapModal == CastleUpModal, 1);
        mapIcon(260, 816, 32, 49, "地域特产", mint,   [this] { mapModal = RegionalModal; sound("page_flip"); }, mapModal == RegionalModal, 2);
        mapIcon(352, 816, 32, 34, "编年长卷", violet, [this] { loreStage = stage; mapModal = LoreModal; sound("page_flip"); }, mapModal == LoreModal, 3);
        mapIcon(444, 816, 32, 30, "剧情漫画", rgb(0xff9eb8), [this] { openComicFromMap(); }, false, 4);
        mapIcon(536, 816, 32, 23, "音乐盒",   gold,   [this] { openJukeboxFromMap(); }, false, 5);
        mapIcon(628, 816, 32, 36, "新手试炼", red,    [this] { startTutorial(); }, false, -1);

        if(!pending())label("点旗帜看情报  ·  滚轮缩放  ·  ♪ " + currentTrackLabel(), 1564, 874, 13.5f, fade(paper, 0.86f), 2);

        if (mapModal != NoModal) mapModalView();
    }
    int slot(const vector<int>&v,int i){
        auto it=std::find(v.begin(),v.end(),i);return it==v.end()?0:1+int(it-v.begin());
    }
    void toggle(vector<int>&v,int i,int max){
        auto pos=slot(v,i);
        if(pos){
            if(v.size()==1){msg("至少保留一项");return;}
            v.erase(v.begin()+pos-1);
        }else{
            if(int(v.size())==max){msg("已满，先点选带编号的图标卸下");return;}
            v.push_back(i);
        }
        save();
    }
#include "muster.inc"
    void right(){
        if(paused)return;
        if(screen==Title&&leaf!=HomePage){titleKey(VK_ESCAPE);return;}
        if(screen==Map&&mapModal!=NoModal){mapModal=NoModal;return;}
        if(screen==Briefing){scene(Map);return;}
        if(screen==Field)cancel();
        if(screen==Camp)for(int j=0;j<4;j++)if(groups[page][j]>=0&&hover(troopCard(j)))focus=groups[page][j];
    }
    void burst(const Effect &f){
        float p=f.age/f.life,a=1-p,r=f.r,x=f.x,y=f.y;
        constexpr C colors[]={gold,blue,mint,red,blue,gold,violet,gold,paper,ink,mint,blue};
        C c=colors[f.type];
        if(f.type==Spark||f.type==Parry||f.type==Death){
            for(int i=0;i<7;i++){
                float t=i*.898f;
                float X=x+r*cosf(t)*p*1.4f,Y=y+r*sinf(t)*p*1.4f;
                if(f.type==Death)oval(X,Y-20*p,10*a,9*a,fade(c,a*.6f));
                else line(X,Y,X+cosf(t)*10*a,Y+sinf(t)*10*a,fade(i%2?c:paper,a),4*a);
            }return;
        }
        if(f.type==Dash){line(x-r,y-29,x+r,y-41,fade(mint,a),13*a);return;}
        oval(x,y,r,80,fade(c,a*.3f));
        ring(x,y,r*(.3f+p*.8f),90*(p+.34f),fade(c,a),6*a);
        for(int j=0;j<15;j++){
            float X=x+sinf(j*78.f)*r*.89f,Y=y+cosf(j*17.f)*65;
            if(f.type==Fire){
                oval(X,Y-34*p,20*a,58*a,fade(red,a));oval(X,Y-23*p,14*a,35*a,fade(gold,a));
            }else if(f.type==Frost)poly(fade(blue,a),{{X-13,Y},{X,Y-100*a},{X+12,Y}});
            else if(f.type==Heal)mark(21,X,Y-81*p,25,fade(mint,a),ink);
            else star(X,Y-130*p,14*a,fade(paper,a),4);
        }
        if(f.type==Stars||f.type==Fire){
            for(int j=0;j<3;j++){
                float X=x+(j-1)*r*.73f;
                line(X+54,109,X-22,y-167,fade(c,a),25*a);line(X-22,y-167,X,y,fade(paper,a),11*a);
            }
        }
    }
    void strip(){
        auto &m=*b;
        for(int t=0;t<2;t++){
            float x=t?1243:20;C c=t?red:blue;
            plate({x,19,337,73},ink,edge);
            mark(31,x+36,55,48,c,ink);
            label(t?"灰甲军":"远征军",x+69,41,20,c,0);
            bool seen=!t||m.visible(m.home(1));
            label(t?(seen?"敌城":"迷雾"):to_string(m.count(0))+" / 36",x+305,41,17,muted,2);
            float h=std::clamp(m.hp[t]/m.maxhp[t],0.f,1.f);
            box(x+72,63,239,13,mid);
            if(seen)box(x+72,63,239*h,13,c);
            if(!t)bind({x,19,337,73},[this]{follow=false;pan=0;});
        }
        plate({373,19,854,73},ink,edge);
        Rect track{398,27,555,56};
        auto pin=[&](float x){return track.x+x*track.w/m.width;};
        for(int i=0;i<111;i++)box(track.x+5*i,50,5,13,m.visible(i*m.width/111)?edge:rgb(0x263049));
        for(auto &u:m.units)if(!u.side||m.visible(u.x))oval(pin(u.x),u.side?65:49,4,4,u.side?red:blue);
        for(auto &f:m.flags){
            bool vis=m.visible(f.x);
            if(vis||f.known)mark(36,pin(f.x),46,30,!vis?edge:f.owner>0?blue:f.owner<0?red:paper,ink);
        }
        g.drawRectOutline(pin(scroll),32,track.w*1600/m.width,46,fade(gold,.86f),2);
        if(hover(track))hint="点击战线移动镜头，按 C 跟随部队";
        bind(track,[this,track]{follow=false;pan=std::clamp((mx-track.x)*b->width/track.w-800,0.f,b->width-1600);});
        int t=int(m.time);
        label(to_string(t/60)+":"+(t%60<10?"0":"")+to_string(t%60),1016,55,20,paper);
        button({1075,32,67,46},to_string(speed)+"x",[this]{speed=3-speed;},mid,-1,19);
        button({1152,32,58,46},"",[this]{paused=true;},mid,35);
        button({20,107,134,43},"回城",[this]{follow=false;pan=0;},mid,49,18);
        button({167,107,190,43},follow?"跟随中  C":"追前线  C",[this]{follow=true;},follow?rgb(0x16618a):mid,30,18);
        button({1243,107,169,43},m.stationed(mineGuard)?"撤卫  V":"护矿  V",[this]{b->garrison(mineGuard);},m.stationed(mineGuard)?rgb(0x16618a):mid,1,18);
        label(chapter[stage].title,1576,128,20,paper,2);
    }
    void townMenu(){
        if(town<0)return;
        actions.clear();
        auto &m=*b;auto &f=m.flags[town];
        box(0,0,1600,900,fade(ink,.48f));
        plate({341,176,918,591},rgb(0x112339,.99f),gold,16);
        label(string("城镇 ")+char('A'+town)+"    "+buildings[f.building],380,228,30,paper,0);
        mark(10,960,227,40,gold,ink);label(to_string(m.gold[0]),1029,228,22,gold);
        button({1121,202,102,48},"返回",[this]{town=-1;},mid,-1,18);
        label(!m.connected(town,0)?"后方道路中断，夺回沿途据点才能从这里出兵":"建造需要 3 秒，改建会替换原设施。下令期间战场暂停。",380,286,20,muted,0);
        const char* desc[]={"","在最前方连通的兵营直接派兵，缩短行军。","自动射击附近敌人，扩大周围视野。","每 1.6 秒治疗周围友军 19 点生命。"};
        for(int i=1;i<=3;i++){
            float x=379+286*(i-1);
            bool same=f.building==i,active=!same&&f.works<=0;
            Rect r{x,332,270,205};
            bool can=active&&m.gold[0]>=m.cost(i);
            plate(r,same?rgb(0x244d68):mid,hover(r)&&can?gold:same?mint:edge);
            badge(i==1?6:i==2?49:4,x+48,380,64,i==1?blue:i==2?gold:mint);
            label(buildings[i],x+107,379,24,paper,0);
            paragraph(desc[i],x+18,428,235,18);
            label(same?(f.works>0?"施工中":"已建成"):f.works>0?"等待完工":(string(can?"建造   ":"还差   ")+to_string(can?m.cost(i):m.cost(i)-m.gold[0])+" 金"),x+135,509,20,can?gold:same?mint:muted);
            bind(r,[this,can,i]{if(can){b->construct(town,i);town=-1;}});
        }
        button({379,571,398,64},"全军在此集结",[this]{b->command(2,b->flags[town].x);town=-1;},mid,36);
        int n=m.stationed(town);
        button({802,571,420,64},n?"撤回驻军  "+to_string(n)+" 人":"分兵驻守  ·  最多 3 人",[this]{b->garrison(town);town=-1;},gold,1);
        bool connected=m.connected(town,0);
        bool room=m.count(0)+3<=capacity;
        bool usable=connected&&room&&m.raidCD[0]<=0&&m.gold[0]>=raidCost;
        string txt=!connected?"先打通后方":!room?"需要 3 个空位":m.raidCD[0]>0?"恢复中  "+to_string(int(ceilf(m.raidCD[0])))+" 秒":"奇袭敌矿   90 金";
        button({379,663,330,64},txt,[this,usable]{if(usable&&b->raid(town)){town=-1;follow=true;}},usable?rgb(0xb34133):mid,6);
        label("花费 90 金，派 3 人走地道绕过前线。",745,680,18,paper,0);
        label("7 秒后抵达敌矿，迫使矿工避难。",745,708,18,muted,0);
    }
#include "../crossing/view.inc"
    void field(){
        if(strategic){warField();return;}
        auto &m=*b;
        auto tex=g.getTexture(stage<3?"command/green.png":stage<6?"command/mine.png":"command/snow.png");
        g.drawTexture(tex,-370*scroll/(m.width-1600),0,1970,800);
        if(stage%3==1)box(0,0,1600,700,rgb(0x333361,.13f));
        if(stage%3==2)box(0,0,1600,700,rgb(0xed6624,.1f));
        float wx=mx+scroll;
        push(-scroll+m.impact*19*sinf(m.time*96),m.impact*13*cosf(m.time*84));
        for(int i=0;i<163;i++){
            float x=fmodf(65+817*i+m.time*(20+i%40),m.width),y=fmodf(93*i+m.time*(stage<6?23:46),653);
            oval(x,y,2+i%3,2,fade(stage<6?gold:paper,.45f));
            float X=i*27.f,Y=434+((i*47)%176);
            oval(X,Y,3+i%6,1.8f,rgb(0x774730,.22f));
            if(i%4==0){
                for(int j=-1;j<=1;j++){
                    float y=395+(i%3)*4;
                    line(X,y,X+6*j,y-9+i%4,stage==0?rgb(0x769d36):fade(ink,.48f),3);
                }
            }
        }
        for(int t=0;t<2;t++){
            float x=m.mine(t);
            if(!t||m.visible(m.home(t)))fort(t?m.width-85:85,t,m.hp[t]/m.maxhp[t],m.blink[t]);
            if(!t||m.visible(x)){
                vein(x,t);
                plate({x-78,267,156,46},ink,gold);mark(48,x-51,289,32,gold,ink);
                label(t?"敌方金矿":"金矿  "+to_string(m.workers(0))+"/5",x+18,290,18,gold);
            }
        }
        for(auto &workerUnit:m.miners)if(!workerUnit.side||m.visible(workerUnit.x))worker(workerUnit);
        for(auto &d:m.deliveries)if(m.visible(d.x)){
            float y=d.y-78-d.age*62;
            oval(d.x,y,33,16,fade(ink,.87f));label("+"+to_string(d.amount),d.x,y,19,gold);
        }
        for(int i=0;i<3;i++){
            auto &f=m.flags[i];float x=f.x;
            if(!m.visible(x))continue;
            bool rally=m.order&&m.line()==x;
            C c=f.owner==1?blue:f.owner==-1?red:paper;
            oval(x,512,123,92,fade(c,.13f));ring(x,512,123,92,fade(ink,.35f),4);ring(x,512,123,92,fade(c,.89f),2);
            village(f);
            bool over=std::abs(wx-x)<90&&my>200&&my<450;
            plate({x-88,203,176,60},ink,rally||over?gold:c);
            string name=f.works>0?"施工中":f.building?buildings[f.building]:f.owner>0?"点击建设":f.owner<0?"敌城":"中立城";
            label(string(1,char('A'+i))+"   "+name,x,226,19,rally?gold:c);
            box(x-76,246,152,6,edge);box(x-76,246,152*std::abs(f.control),6,f.control>0?blue:red);
            if(over&&m.aim<0)hint=f.owner>0?"点击城镇建设设施或分兵驻守":"点击城镇，让大军在此集结";
        }
        if(m.strikeAt>=0){
            oval(m.strikeAt,510,108,113,fade(red,.31f));ring(m.strikeAt,510,108,113,red,5);ring(m.strikeAt,510,108*m.warning/2.4f,113*m.warning/2.4f,paper,3);
        }
        vector<const Soldier*> layer;for(auto &u:m.units)if(u.alive()&&(!u.side||m.visible(u.x)))layer.push_back(&u);
        std::stable_sort(layer.begin(),layer.end(),[](auto a,auto b){return a->y<b->y;});
        for(auto u:layer){
            if(!u->side&&range(wx-u->x,my-u->y+36)<43&&m.aim<0&&!paused){
                ring(u->x,u->y,28,9,paper,2);hint=string(troop[u->kind].name)+"    "+to_string(int(u->hp))+" / "+to_string(int(u->maxhp))+"    点击附身";
            }
            soldier(*u,u->id==m.possess);
        }
        for(auto &s:m.shots){
            float p=s.t/s.duration;
            float x=s.x+(s.tx-s.x)*p,y=s.y+(s.ty-s.y)*p-100*p*(1-p);
            if(!m.visible(x))continue;
            if(s.kind==2||s.kind==9||s.kind==13){
                push(x,y,1,atan2f(s.ty-s.y-100+200*p,s.tx-s.x)*57.296f);
                line(-23,0,0,0,ink,4);line(-23,0,0,0,gold,2);poly(ink,{{-2,-5},{8,0},{-2,5}});pop();
            }else{oval(x,y,11,11,fade(violet,.5f));star(x,y,9,paper,4);}
        }
        for(auto &f:m.effects)if(m.visible(f.x))burst(f);
        for(auto &h:m.hits)if(m.visible(h.x)){
            label(to_string(h.value),h.x,h.y-54*(.62f-h.life),h.value>=90?26:19,fade(h.value>=90?gold:paper,std::min(1.f,4*h.life)));
        }
        pop();
        float boundary[101];
        for(int i=0;i<=100;i++)boundary[i]=m.fogDistance(scroll+i*16);
        shroud([&](float x,float y){return boundary[int(x/16)]+std::max(0.f,350-y)*.3f;},701,now);
        for(int i=0;i<3;i++){
            auto &f=m.flags[i];
            if(!m.visible(f.x)&&f.known){mark(49,f.x-scroll,405,61,edge,ink);label(string("城镇 ")+char('A'+i),f.x-scroll,455,18,muted);}
        }
        if(m.aim>=0){
            float r=m.aim==4?90:155,x=std::clamp(wx,155.f,m.width-155)-scroll;
            C c=(m.aim==1||m.aim==3||m.aim==5)?mint:red;
            oval(x,513,r,113,fade(c,.29f));ring(x,513,r,113,c,4);mark(m.aim+20,x,511,61,paper,c);
        }
        g.fillGradV(0,0,1600,189,fade(ink,.72f),fade(ink,0));strip();
        string tip;
        if(m.aim>=0)tip=string(spells[m.aim].name)+(m.visible(mx+scroll)?"   ·   点击战场施放    /    右键取消":"   ·   迷雾内不能施放，先派兵侦察");
        else if(m.tunnel[1]>0)tip="地道警报！"+to_string(int(ceilf(m.tunnel[1])))+" 秒后红军突袭金矿，按 V 调兵回防";
        else if(m.tunnel[0]>0)tip="奇袭队将在 "+to_string(int(ceilf(m.tunnel[0])))+" 秒后抵达敌矿";
        else if(m.siege[0]>0||m.siege[1]>0){
            int t=m.siege[1]>0;
            tip=string(t?"敌方掌控三城，快夺回据点！":"三城在手，守住阵地！")+to_string(int(ceilf(holdTime-m.siege[t])))+" 秒后"+(t?"战败":"获胜");
        }
        else if(m.duration>0)tip=m.notice;
        else if(m.time<13&&m.workers(0)==1)tip="按 M 招矿工，运回黄金才能继续派兵";
        else if(m.time<15)tip="派兵夺城，点蓝旗修兵营。守住三城 22 秒或攻破红塔";
        else if(m.time<32&&m.held(0)&&m.flags[0].building==0)tip="点击蓝色城镇建造前线兵营，让增援更快抵达";
        else if(m.miners.front().fleeing)tip="矿区遭袭，矿工已避难！按 Home 查看主城";
        if(m.chainTime>0&&m.chain>=3){
            plate({22,174,174,55},ink,gold);
            mark(6,54,201,38,gold,ink);label(to_string(m.chain)+" 连破",126,200,22,gold);
            box(32,220,154*m.chainTime/2.65f,3,red);
        }
        if(!tip.empty()){plate({473,105,654,46},fade(ink,.91f),gold);label(tip,800,128,20,gold);}
        hud();
    }
    void hud(){
        auto &m=*b;
        g.fillGradV(0,604,1600,83,fade(ink,0),ink);box(0,687,1600,213,ink);
        box(0,687,1600,3,edge);
        auto *u=m.find(m.possess);
        if(u){
            plate({168,615,1264,56},fade(ink,.97f),gold);
            label(string("附身  ")+troop[u->kind].name+"   "+to_string(int(u->hp))+" / "+to_string(int(u->maxhp)),194,643,19,gold,0);
            label("WASD 移动   Shift 跑   J 攻击   K 格挡",648,643,19);
            label(u->kind>=4?string("L  ")+troop[u->kind].ability+(u->skill>0?"  "+to_string(int(ceilf(u->skill)))+"s":""):"普通兵种",1046,643,17,mint);
            button({1267,622,153,41},"退出  F",[this]{b->possess=0;},mid,-1,18);
        }else{
            label("点蓝军附身    /    点城镇建设或集结    /    方向键移动镜头    /    空格暂停",800,650,18,paper);
        }
        mark(10,49,721,42,gold,ink);label("黄金  "+to_string(m.gold[0]),80,720,23,gold,0);
        label("累计运回  "+to_string(m.banked[0]),294,722,17,muted);
        for(int i=0;i<3;i++){
            auto &f=m.flags[i];
            Rect r{398.f+71*i,701,61,40};
            bool vis=m.visible(f.x);
            C c=!vis?edge:f.owner>0?blue:f.owner<0?red:paper;
            plate(r,mid,hover(r)?gold:c,7);
            label(f.known||vis?string(1,char('A'+i)):"?",r.x+30,721,18,c);
            if(hover(r))hint=vis&&f.owner>0?"管理该城镇":"移到对应位置侦察";
            bind(r,[this,i]{auto &f=b->flags[i];follow=false;pan=f.x-800;if(f.owner>0)pickTown(i);});
        }
        for(int i=0;i<int(p.aura.size());i++){
            float x=634+91*i;
            mark(10+p.aura[i],x,721,30,mint,ink);label(passives[p.aura[i]].name,x+40,721,16,mint);
        }
        label("战场法术",963,721,21,violet);
        label(m.order==2?"军令  ·  据点集结":m.order==1?"军令  ·  据点防守":"军令  ·  全军推进",1340,721,22,gold);
        Rect mr{23,753,126,122};
        plate(mr,rgb(0x493728),hover(mr)?paper:gold);
        badge(48,85,797,72,m.gold[0]>=hireCost?gold:edge);
        label("M",40,772,17);label(to_string(m.workers(0))+"/5",124,772,14);
        label("矿工",62,851,18);label("35",119,851,18,gold);
        if(m.training[0]>0){oval(85,797,30,30,fade(ink,.9f));label("招募",85,797,19,gold);}
        if(hover(mr))hint="矿工每次运回 "+to_string(25+(p.has(4)?5:0)+(m.boon==0?3:0))+" 金。敌人逼近会停工避难";
        bind(mr,[this]{b->hire();});
        for(int i=0;i<7;i++){
            bool sp=i>=5;int slot=sp?i-5:i;
            float x=sp?845+129*slot:164+132*i;
            Rect r{x,753,122,122};
            auto &v=sp?p.magic:p.deck;
            if(slot>=int(v.size())){tile(r,rgb(0x19273c));label("—",x+61,814,23,edge);continue;}
            int k=v[slot];auto d=troop[k];
            float cd=sp?m.spellCD[k]:m.ready[k];
            bool can=cd<=0&&(sp||m.gold[0]>=d.cost);
            C a=sp?violet:blue;
            plate(r,sp&&m.aim==k?rgb(0x584582):mid,hover(r)||sp&&m.aim==k?gold:can?a:edge);
            badge(sp?k+20:emblem(k),x+61,797,72,can?a:edge);
            if(!sp&&formation(k)>1)label("×"+to_string(formation(k)),x+101,774,16,paper);
            label(sp?(slot==0?"Q":"E"):to_string(slot+1),x+16,773,17,paper);
            if(cd>0){oval(x+61,797,29,29,fade(ink,.86f));label(to_string(int(ceilf(cd))),x+61,796,23,paper);}
            label(sp?spells[k].name:d.name,x+(sp?61:43),851,18,can?paper:muted);
            if(!sp)label(to_string(d.cost),x+96,851,18,can?gold:red);
            if(hover(r))hint=sp?spells[k].desc:to_string(formation(k))+" 人一队   ·   "+d.ability;
            bind(r,[this,sp,slot]{if(sp)b->select(slot);else b->recruit(slot);});
        }
        for(int o=0;o<2;o++){
            float x=1118+234*o;bool active=m.order==o;
            Rect r{x,753,222,122};
            plate(r,active?rgb(0x125886):mid,hover(r)||active?gold:edge);
            mark(o?1:30,x+43,813,58,active?gold:muted,mid);
            label(o?"防守   X":"进攻   Z",x+145,798,24,active?gold:paper);
            label(o?"退守最前蓝旗":"直取敌军城塔",x+144,838,17,muted);
            bind(r,[this,o]{b->command(o);});
        }
        if(!hint.empty()&&!paused&&town<0){plate({480,159,640,40},ink,edge);label(hint,800,179,19);}
        townMenu();
    }
    void report(){
        backdrop(false);box(0,0,1600,900,rgb(0x04070e,.86f));
        if(tutorialRun){
            g.drawHollowPanel({430,136,960,628},crown::Palette::ObsidianDark,crown::Palette::HairlineBright);
            drawGuideStandee(305, 675, 455, 2, true);
            label("新手试炼通关",525,212,42,crown::Palette::GoldAccent,0);
            label("绯纱的小课堂 · 圆满结业（点我转圈庆祝♪）",525,264,18,rgb(0xffa8bc),0);
            g.drawHollowDivider(910,298,385,fade(crown::Palette::HairlineSilver,.65f));
            paragraph("“耶！干得太漂亮啦小领主～拉小旗直拖行军、矿兵采金、打野怪开宝箱还有陨火法术，你全都会了嘛！而且没有敌军守城时拆墙是不是超爽快♪”",525,326,810,22,crown::Palette::IvoryText);
            paragraph("“好啦，热身结束！快去大地图开启第一关【青穗风车村】吧——前面几关都是小巧爽快的小格局，越往后地图越宏大。走吧，一起把黑塔那帮讨厌鬼掀翻，顺便替姐姐抢回青穗苹果酒！”",525,428,810,20,rgb(0xd8e0ec));
            g.drawHollowPanel({525,546,810,76},rgb(0x0c101d,.94f),fade(violet,.55f));
            label("（微弱杂音：『收容单元 W-09，请牢记主戒契约……』绯纱轻晃酒杯，假装什么也没听见。）",930,584,15.5f,violet);
            button({525,658,240,64},"重温新手试炼",[this]{startTutorial();},mid,36,19);
            button({805,658,530,64},"踏上远征大地图   →",[this]{advance();},gold,30,23);
            return;
        }
        bool win=b->result==1;
        bool finaleSacrifice = (win && stage == 8);
        g.drawHollowPanel({320,71,960,759},crown::Palette::ObsidianDark,win?crown::Palette::GoldAccent:red);
        chapterArt(stage,{331,82,938,252});
        gradient({331,82,938,252},fade(ink,.37f),rgb(0x090e18),9);
        tile({623,103,354,44},rgb(0x060a14,0.90f),4);
        g.drawRectOutline(623,103,354,44,fade(win?gold:red,0.75f),1.1f);
        label(string("第 ")+to_string(stage+1)+" 关    "+chapter[stage].title,800,125,21,crown::Palette::IvoryText);
        label(win?(stage==8?"明日晨光 · 献给绯纱":b->conquest?"三城归顺":"战旗升起"):b->conquest?"三城失守":"城塔失守",800,195,44,win?crown::Palette::GoldAccent:red);
        points(800,278,b->stars(),30);
        label("用时  "+to_string(int(b->time))+" 秒     击败  "+to_string(b->kills)+" 人     城塔  "+to_string(std::max(0,int(100*b->hp[0]/b->maxhp[0])))+"%     勋章  +"+to_string(earned),800,355,20,crown::Palette::IvoryText);
        g.drawHollowDivider(800,398,390,fade(crown::Palette::HairlineSilver,0.55f));
        int rPose = finaleSacrifice ? 3 : (!win ? 1 : stage >= 6 ? 3 : 2);
        drawGuideStandee(198, 760, 345, rPose, !finaleSacrifice);
        paragraph(win?chapter[stage].end:"绯纱鼓起腮帮子晃着小扇子安慰你：“呜哇，这波不算数啦领主大人～回军营换个编队、拉小旗先去清野怪练级，咱们马上把场子找回来♪”",389,412,824,finaleSacrifice?18.5f:20.f,crown::Palette::IvoryText);
        if(win){
            label(first?"首次解锁":"已解锁",389,592,20,gold,0);awards(544,592);
            if(p.lastDroppedTrack>=0 && p.lastDroppedTrack<musicTrackCount){
                const auto &mt=musicTracks[p.lastDroppedTrack];
                Rect dropR{389,628,824,38};
                tile(dropR,rgb(0x161228,0.94f),5);
                g.drawRectOutline(dropR.x,dropR.y,dropR.w,dropR.h,fade(violet,0.85f),1.2f);
                label("♪ 进度掉落新唱片：《"+string(mt.title)+"》— "+mt.artist+"   [点击立刻点播]",801,647,15.5f,rgb(0xffe7a8));
                bind(dropR,[this,idx=p.lastDroppedTrack]{jukeboxTrack=idx;sound("crystal_chime");msg(string("正在点播：")+musicTracks[idx].title);});
            }
        }else paragraph((strategic?delta::tips[stage]:chapter[stage].scout),389,565,824,21,mint);
        label("通关获一星   ·   城塔保留 60% 生命加一星   ·   "+to_string(b->starLimit)+" 秒内获胜加一星",800,686,17,muted);
        button({392,724,222,66},"再战一次",[this]{start();});
        button({633,724,222,66},"调整编队",[this]{scene(Camp);});
        button({874,724,334,66},win&&stage<8?"返回远征地图":"返回地图",[this]{advance();},gold,30,23);
    }
    // AAA SCULPTED FORGED-METAL & FROSTED-GLASS HEXAGONAL PAUSE BUTTON PLATE (pause_plates14.png + sweeping specular sheen!)
    void pauseFrameBtn(Rect r, int icon, string title, string sub, string keyTag, int style, std::function<void()> action) {
        using namespace crown;
        bool hot = hover(r);
        Rect drawR = hot ? Rect{r.x - 4.f, r.y - 2.5f, r.w + 8.f, r.h + 5.f} : r;

        // Warm ambient backlight bloom behind hovered or primary forged-metal plate
        C glowCol = (style == 0) ? rgb(0xffd66e) : (style == 1) ? rgb(0x64c8ff) : rgb(0xff7062);
        if (hot || style == 0) {
            oval(drawR.x + drawR.w * 0.5f, drawR.y + drawR.h * 0.5f, drawR.w * 0.54f, drawR.h * 0.68f, fade(glowCol, hot ? 0.24f : 0.10f));
        }

        // Render bespoke hand-painted 3D sculpted forged-metal + frosted-glass hexagonal plate!
        C tint = hot ? rgb(0xffffff) : rgb(0xdde2ec, 0.96f);
        if (!pausePlateArt(style, drawR, tint)) {
            plate(drawR, rgb(0x161d2b), glowCol, 6);
        }

        // Animated diagonal additive metallic light sheen sweeping smoothly across hovered / primary plates!
        if (hot || style == 0) {
            float cyc = fmodf(menuClock * (hot ? 0.85f : 0.32f) + style * 0.37f, 1.8f);
            if (cyc < 1.0f) {
                float sx = drawR.x + 36.f + cyc * (drawR.w - 72.f);
                float halfS = hot ? 42.f : 28.f;
                glDisable(GL_TEXTURE_2D);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                glBegin(GL_QUADS);
                glColor4f(glowCol.r, glowCol.g, glowCol.b, 0.0f);
                glVertex2f(sx - halfS, drawR.y + 12); glVertex2f(sx - halfS + 24, drawR.y + drawR.h - 12);
                glColor4f(1.f, 0.96f, 0.84f, hot ? 0.26f : 0.12f);
                glVertex2f(sx + 24, drawR.y + drawR.h - 12); glVertex2f(sx, drawR.y + 12);
                glEnd();
                glBegin(GL_QUADS);
                glColor4f(1.f, 0.96f, 0.84f, hot ? 0.26f : 0.12f);
                glVertex2f(sx, drawR.y + 12); glVertex2f(sx + 24, drawR.y + drawR.h - 12);
                glColor4f(glowCol.r, glowCol.g, glowCol.b, 0.0f);
                glVertex2f(sx + halfS + 24, drawR.y + drawR.h - 12); glVertex2f(sx + halfS, drawR.y + 12);
                glEnd();
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            }
        }

        // Crisp centered typography + subtle flanking diamond accents inside the sculpted glass core!
        float cy = drawR.y + drawR.h * 0.5f;
        C txtCol = (style == 0) ? (hot ? rgb(0xfff7d6) : rgb(0xfbe2a0))
                 : (style == 1) ? (hot ? rgb(0xffffff) : rgb(0xe4effc))
                 : (hot ? rgb(0xffd0c8) : rgb(0xf0d6d2));
        mark(icon, drawR.x + 76.f, cy, 22.f, (style == 0 || hot) ? gold : glowCol, rgb(0x090e18));
        label(title, drawR.x + drawR.w * 0.5f, cy - 8.f, hot ? 25 : 23, txtCol);
        label(sub,   drawR.x + drawR.w * 0.5f, cy + 16.f, 12, fade(paper, hot ? 0.84f : 0.58f));
        if (!keyTag.empty()) {
            label(keyTag, drawR.x + drawR.w - 64.f, cy, 13, fade(gold, hot ? 0.95f : 0.65f));
        }
        bind(r, action);
    }

    // V14 AAA TOP-TIER STRATEGY PAUSE SANCTUARY:
    //  - Live 3-Pass Gaussian-Blurred Frosted-Glass Battlefield Backdrop + Volumetric God-Rays & Bokeh Embers!
    //  - Sculpted Hand-Painted Gothic Bronze & Frosted-Glass Cathedral Frame (pause_frame14.png)!
    //  - 3 Hand-Painted 3D Forged-Metal Hexagonal Action Plates (pause_plates14.png) with Animated Light Sheen!
    //  - Integrated Speed / Interactive Volume Bar / Fullscreen Alcove (declutters main HUD completely!)
    void menu(){
        using namespace crown;
        actions.clear();
        float t = menuClock;

        // 1. REAL LIVE FROSTED-GLASS GAUSSIAN-BLURRED BATTLEFIELD BACKDROP!
        if (!g.hasFrostedBackdrop()) g.captureFrostedBackdrop();
        g.drawFrostedBackdrop({0.62f, 0.70f, 0.84f, 1.0f});

        // Cinematic dark sapphire-obsidian frosted glass tint + deep vignette edges
        g.fillGradV(0, 0, 1600, 900, rgb(0x060b16, 0.48f), rgb(0x03060d, 0.72f));
        glDisable(GL_TEXTURE_2D);
        // Subtle volumetric diagonal sunlit god-rays across the frosted glass
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        for (int r = 0; r < 3; ++r) {
            float shift = 28.f * sinf(t * 0.45f + r * 1.7f);
            float x0 = 260.f + r * 430.f + shift;
            float alpha = (0.042f + 0.015f * sinf(t * 0.8f + r));
            glBegin(GL_QUADS);
            glColor4f(0.88f, 0.80f, 0.56f, alpha); glVertex2f(x0, 0); glVertex2f(x0 + 180.f, 0);
            glColor4f(0.42f, 0.68f, 0.96f, 0.0f);  glVertex2f(x0 - 110.f, 900); glVertex2f(x0 - 290.f, 900);
            glEnd();
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        g.mist(0, 0, 1600, 900, t * 0.75f, {.52f, .68f, .88f, .075f});

        // Softly glowing floating bokeh & golden dust particles across frosted glass
        for (int i = 0; i < 34; ++i) {
            float fx = std::fmod(i * 151.7f + t * (8.f + (i % 5) * 3.f), 1600.f);
            float fy = 900.f - std::fmod(i * 93.3f + t * (13.f + (i % 4) * 4.f), 900.f);
            float pulse = 0.25f + 0.55f * sinf(t * 2.0f + i);
            Color4 mc = (i % 3 == 0) ? Palette::GoldAccent : Palette::CrystalCyan;
            float rad = (i % 5 == 0) ? 5.5f : (1.8f + (i % 3) * 0.8f);
            g.fillCircle(fx, fy, rad, rad, {mc.r, mc.g, mc.b, pulse * (rad > 4.f ? 0.14f : 0.62f)}, 12);
        }

        // 2. BESPOKE HAND-PAINTED SCULPTED GOTHIC CATHEDRAL-SHIELD FRAME (pause_frame14.png!)
        float fw = 708.f, fh = 864.f;
        Rect frameR{800.f - fw * 0.5f, 450.f - fh * 0.5f, fw, fh};
        // Soft ambient sapphire-gold halo radiating gently behind sculpted sanctuary crown
        float aura = 0.58f + 0.42f * sinf(t * 2.2f);
        oval(800, frameR.y + 112, 138, 84, fade(rgb(0x4cb8ff), 0.14f * aura));
        if (!pauseFrameArt(frameR)) {
            g.drawHollowPanel({504, 102, 592, 696}, rgb(0x080d17, 0.95f), Palette::GoldAccent);
        }

        // 3. REGAL ENGRAVED HEADER + LIVE TACTICAL VITALS RIBBON
        label(screen == Field ? "战  斗  暂  停" : "远  征  菜  单", 800, frameR.y + 216, 33, rgb(0xfce6a6));
        g.drawHollowDivider(800, frameR.y + 250, 148, fade(Palette::GoldAccent, 0.82f));
        string vitals = "第 " + to_string(stage + 1) + " 关 · " + chapter[stage].title;
        if (screen == Field && strategic && war) {
            int tt = int(war->clock), ss = tt % 60;
            vitals += "  |  " + to_string(war->ownedCities(0)) + " 城 · " + to_string(war->size(0)) + " 队  |  " +
                      to_string(tt / 60) + ":" + (ss < 10 ? "0" : "") + to_string(ss);
        }
        label(vitals, 800, frameR.y + 273, 12, Palette::SilverMuted);

        // 4. THREE MONUMENTAL HAND-PAINTED FORGED-METAL ACTION PLATES (seated cleanly inside the glass!)
        float bw = 372.f, bh = 78.f, bx = 800.f - bw * 0.5f;
        pauseFrameBtn({bx, frameR.y + 300, bw, bh}, 30,
                      screen == Field ? "继  续  战  斗" : "继  续  远  征",
                      "恢复实时战局指挥",
                      "Space", 0, [this] { paused = false; g.invalidateFrostedBackdrop(); });

        if (screen == Field) {
            pauseFrameBtn({bx, frameR.y + 390, bw, bh}, 36,
                          "撤  回  军  营",
                          "返回编队整军或切换关卡",
                          "", 1, [this] { scene(Camp); });
        } else {
            pauseFrameBtn({bx, frameR.y + 390, bw, bh}, 31,
                          "返  回  大  厅",
                          "回到《绯冕》主菜单",
                          "", 1, [this] { frontPage(); });
        }

        pauseFrameBtn({bx, frameR.y + 480, bw, bh}, 32,
                      "退  出  游  戏",
                      "保存进度并结束游戏",
                      "", 2, [this] { running = false; });

        // 5. INTEGRATED COMPACT SETTINGS ALCOVE (cleanly centered inside tapered lower frosted-glass!)
        g.drawHollowDivider(800, frameR.y + 580, 136, fade(Palette::GoldAccent, 0.52f));

        // Row A: Game Speed Selector
        float sy = frameR.y + 602.f;
        label("倍速", 666, sy + 13, 13, Palette::SilverMuted);
        static constexpr const char *spdLbl[] = {"×0.5", "×1.0", "×1.5", "×2.0"};
        for (int sp = 0; sp < 4; ++sp) {
            Rect sr{694.f + sp * 62.f, sy, 56.f, 26.f};
            bool act = (speed == sp);
            g.drawHollowButton(sr, spdLbl[sp], hover(sr), act, false, 12);
            bind(sr, [this, sp] { speed = sp; });
        }

        // Row B: Interactive Clickable Volume Bar + Fullscreen Pill
        float vy = frameR.y + 644.f;
        label("音量", 666, vy + 13, 13, Palette::SilverMuted);
        for (int i = 0; i < 10; ++i) {
            Rect barR{694.f + i * 15.f, vy + 3, 11.f, 20.f};
            bool lit = (i < p.volume);
            bool bHot = hover(barR);
            box(barR.x, barR.y, barR.w, barR.h, lit ? (bHot ? rgb(0xffeaa2) : Palette::GoldAccent) : (bHot ? rgb(0x3a4860) : rgb(0x182334)));
            bind(barR, [this, nv = (i + 1 == p.volume && i == 0) ? 0 : (i + 1)] { p.volume = nv; save(); });
        }
        Rect fsBtn{852, vy, 86, 26};
        g.drawHollowButton(fsBtn, full ? "窗口 F11" : "全屏 F11", hover(fsBtn), full, false, 12);
        bind(fsBtn, [this] { fullscreen(); });
    }
    void draw(){
        moeMode = p.moeDlc;
        if (war) war->profile.moeDlc = p.moeDlc;
        actions.clear();hint.clear();
        switch(screen){case Title:titleScreen();break;case Map:map();break;case Camp:camp();break;case Briefing:briefingScreen();break;case Field:field();break;case Report:report();break;}
        if(paused)menu();
        if((alertTime>0&&!(screen==Field&&strategic&&!paused&&!worksOpen))||saveError){
            plate({472,14,656,61},ink,red);
            label(saveError?"存档异常，已停止写入。请检查 march_v6.dat 和目录权限":alert,800,45,19,gold);
        }
    }
};
}















































