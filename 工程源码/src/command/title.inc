    // Title composition adapted from the original title scene in this project.
    enum Leaf {HomePage,Story,Comic,Archive,Honors,Options,Restart};
    Leaf leaf=HomePage;
    int slide=0,entry=0,row=-1,optTab=0;
    int comicPage=0,comicPrev=0,comicDir=1;
    float comicAnim=1.f;
    bool comicClean=false,returnToMap=false;
    bool hasJourney=false,moonFound=false,storyStarts=false;
    float lastMoveX=-999,lastMoveY=-999;
    void frontPage(){
        returnToMap=false;leaf=HomePage;row=-1;scene(Title);
    }
    void leaveTitleLeaf(){
        if(returnToMap){returnToMap=false;leaf=HomePage;scene(Map);}
        else frontPage();
    }
    void openComicFromMap(){
        returnToMap=true;comicClean=false;comicPage=comicPrev=0;comicAnim=1.f;
        leaf=Comic;row=-1;scene(Title);sound("page_flip");
    }
    void openJukeboxFromMap(){
        returnToMap=true;optTab=1;leaf=Options;row=-1;scene(Title);sound("page_flip");
    }
    void comicJump(int target){
        target=std::clamp(target,0,comicEpisodeCount-1);
        if(target==comicPage)return;
        comicPrev=comicPage;
        comicDir=target>comicPage?1:-1;
        comicPage=target;
        comicAnim=0.f;
        sound("page_flip");
    }
    void comicStep(int delta){
        int next=comicPage+delta;
        if(next<0)next=comicEpisodeCount-1;
        if(next>=comicEpisodeCount)next=0;
        comicPrev=comicPage;
        comicDir=delta>=0?1:-1;
        comicPage=next;
        comicAnim=0.f;
        sound("page_flip");
    }
    void openLeaf(Leaf page){
        leaf=page;row=-1;alertTime=0;
        if(page==Story)slide=0;
        if(page==Comic){comicClean=false;comicAnim=1.f;}
        if(page==Archive||page==Story||page==Comic)sound("page_flip");
    }
    void startJourney(){
        if(saveError){msg("请先检查存档和目录权限");return;}
        if(hasJourney&&!testing){
            // Never replace an existing journey without a verified backup.
            const wchar_t *old=GetFileAttributesW(L"march_v6.dat")!=INVALID_FILE_ATTRIBUTES?L"march_v6.dat":L"march_v5.dat";
            CreateDirectoryW(L"存档备份",nullptr);
            FILETIME time{};GetSystemTimeAsFileTime(&time);
            auto file=L"存档备份\\march_"+std::to_wstring(time.dwHighDateTime)+L"_"+std::to_wstring(time.dwLowDateTime)+L".dat";
            if(!CopyFileW(old,file.c_str(),TRUE)){msg("无法备份，已保留当前进度");return;}
        }
        Profile previous=p;
        p=Profile{};p.volume=previous.volume;p.difficulty=previous.difficulty;p.moeDlc=previous.moeDlc;
        if(jukeboxTrack>=0 && !p.hasMusic(jukeboxTrack)) jukeboxTrack=-1;
        save();
        if(saveError){p=previous;return;}
        stage=page=focus=0;walking=-1;travel=0;hasJourney=true;
        storyStarts=true;openLeaf(Story);
    }
    void storyNext(){
        if(slide<2){++slide;sound("page_flip");return;}
        if(storyStarts){leaf=HomePage;startTutorial();}else frontPage();
    }
    void homeAction(int index){
        if(hasJourney&&index==0){stage=frontier();scene(Map);return;}
        switch(index-int(hasJourney)){
        case 0:if(hasJourney)openLeaf(Restart);else startJourney();break;
        case 1:returnToMap=false;comicPage=comicPrev=0;openLeaf(Comic);break;
        case 2:storyStarts=false;openLeaf(Story);break;
        case 3:openLeaf(Archive);break;
        case 4:openLeaf(Honors);break;
        case 5:returnToMap=false;optTab=0;openLeaf(Options);break;
        case 6:running=false;break;
        }
    }
    void titleKey(int k){
        if(k==VK_ESCAPE){
            if(leaf==HomePage){returnToMap=false;optTab=0;openLeaf(Options);}
            else if(leaf==Story&&storyStarts){leaf=HomePage;scene(Map);}
            else leaveTitleLeaf();
            return;
        }
        if(leaf==HomePage){
            int n=hasJourney?8:7;
            if(k==VK_UP||k==VK_DOWN){
                row=row<0?(k==VK_DOWN?0:n-1):(row+n+(k==VK_UP?-1:1))%n;
                sound("book_tick");
            }else if(k==VK_RETURN||k==VK_SPACE)homeAction(std::max(0,row));
            else if(k=='B')openLeaf(Archive);
            else if(k=='C'){returnToMap=false;comicPage=comicPrev=0;openLeaf(Comic);}
        }else if(leaf==Story){
            if(k==VK_RETURN||k==VK_SPACE||k==VK_RIGHT)storyNext();
            else if(k==VK_LEFT&&slide>0){--slide;sound("page_flip");}
        }else if(leaf==Comic){
            if(k==VK_RIGHT||k==VK_SPACE||k==VK_RETURN)comicStep(1);
            else if(k==VK_LEFT)comicStep(-1);
            else if(k=='H')comicClean=!comicClean;
        }else if(leaf==Archive){
            if(k=='B')frontPage();
            if(k>=VK_LEFT&&k<=VK_DOWN){
                int d=k==VK_UP?-4:k==VK_DOWN?4:k==VK_LEFT?-1:1;
                entry=(entry+16+d)%16;sound("book_tick");
            }
        }
    }
    bool honor(int i)const{
        if(i<9)return p.best[i]>0;
        if(i==13)return moonFound;
        if(i==12)return p.cleared>=1||*std::max_element(p.level.begin(),p.level.end())>0;
        return p.best[(i-9)*3]==3&&p.best[(i-9)*3+1]==3&&p.best[(i-9)*3+2]==3;
    }
    int trophies()const{int n=0;for(int i=0;i<14;i++)n+=honor(i);return n;}
    void classicButton(Rect r,string name,std::function<void()> action,bool primary=false){
        g.drawHollowButton(r,name,hover(r),primary,false,21);
        bind(r,action);
    }
    void titleScreen(){
        using namespace crown;
        auto &gfx=g;float t=now;
        g.boldUI=false;
        const Rect view = gfx.frame();
        const float W = view.w, H = view.h;
        const float scale = std::min(H / 900.f, W / 1200.f);
        const float cx = view.x + std::max(W * .255f, 303.f * scale);
        const float top = view.y + (H - 900.f * scale) * .5f;
        const auto bg = gfx.getTexture("cg/title_bg.png");
        const float zoom = 1.035f + .025f * std::sin(t * .25f);
        const float pan = .015f * std::sin(t * .18f);
        gfx.drawTextureCover(bg,view.x,view.y,W,H,zoom,pan,0);
        gfx.fillGradV(view.x,view.y,W,H,{.018f,.025f,.048f,.22f},{.010f,.014f,.028f,.66f});
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor4f(.022f,.028f,.048f,.88f); glVertex2f(view.x,view.y);
        glColor4f(.022f,.028f,.048f,0); glVertex2f(view.x+W*.54f,view.y);
        glVertex2f(view.x+W*.54f,view.y+H);
        glColor4f(.022f,.028f,.048f,.92f); glVertex2f(view.x,view.y+H);
        glEnd();
        gfx.mist(view.x,view.y,W,H,t,{.34f,.49f,.68f,.115f});
        for (int i=0;i<36;++i) {
            float fx=view.x+std::fmod(i*137.5f+t*(11.f+(i%5)*4.f),W);
            float fy=view.y+H-std::fmod(i*89.3f+t*(16.f+(i%4)*5.5f),H);
            float pulse=.35f+.55f*std::sin(t*2.2f+i);
            Color4 mc=i%3==0?Palette::GoldAccent:Palette::CrystalCyan;
            float r=2.f+(i%3)*.8f;
            gfx.fillCircle(fx,fy,r,r,{mc.r,mc.g,mc.b,pulse*.70f},10);
        }

        const float imageScale=std::max(W/std::max(1,bg.w),H/std::max(1,bg.h))*zoom;
        const float moonX=view.x+W*.5f+(.102f-pan)*bg.w*imageScale;
        const float moonY=view.y+H*.5f-.318f*bg.h*imageScale;
        const float radius=54.f*scale;
        Rect moonR{moonX-radius,moonY-radius,radius*2,radius*2};

        if(leaf==HomePage){
            if(hover(moonR))g.drawCircleOutline(moonX,moonY,radius+3*sinf(t*5),radius+3*sinf(t*5),{.72f,.9f,1,.45f},1.4f,32);
            bind(moonR,[this]{
                moonFound=true;sound("crystal_chime");
                if(!testing){std::ofstream moon("moon.dat");moon<<1;}
                msg("月亮上没有兔子，只有一座走慢了半拍的钟。");
            });
        }
        float crest=top+(61.f+4.5f*sinf(t*2.1f))*scale,aura=.55f+.45f*sinf(t*2.8f);
        float halo=(76+8*aura)*scale;
        oval(cx,crest+66*scale,halo,halo,{.42f,.78f,1,.1f*aura});
        oval(cx,crest+66*scale,56*scale,56*scale,{.96f,.78f,.34f,.12f*aura});
        g.drawTexture(g.getTexture("ui/app_icon_emblem.png"),cx-68*scale,crest-2*scale,136*scale,136*scale);
        float y=crest+146*scale;
        label("SCARLET  CROWN   ·   暗影戒律",cx,y,15*scale,Palette::SilverMuted);
        label("绯   冕",cx,y+46*scale,58*scale,Palette::IvoryText);
        g.drawHollowDivider(cx,y+88*scale,205*scale,Palette::GoldAccent);
        label("九 戒 寻 踪  ·  绯 纱 纪 事",cx,y+114*scale,19.5f*scale,Palette::GoldAccent);
        string count=to_string(trophies())+" / 14";
        vector<string> names={"开 启 远 征","剧 情 漫 画  ·  绯纱手记","回 顾 序 章","远 征 典 籍","远 征 成 就  ("+count+")","游 戏 设 置  ·  音乐盒","退 出 游 戏"};
        if(hasJourney)names.insert(names.begin(),"继 续 征 途");
        if(mx!=lastMoveX||my!=lastMoveY){row=-1;lastMoveX=mx;lastMoveY=my;}
        for(int i=0;i<int(names.size());i++){
            Rect r{cx-162*scale,y+(142+i*(hasJourney?40:44))*scale,324*scale,38*scale};
            bool hot=leaf==HomePage&&(row>=0?i==row:hover(r));
            if(hot){
                box(r.x,r.y,r.w,r.h,{.92f,.84f,.62f,.11f});
                g.drawHollowDivider(cx,r.y+r.h,132*scale,Palette::GoldAccent);
                for(int s:{-1,1})g.drawDiamond(cx+s*130*scale,r.y+r.h*.5f,4*scale,Palette::GoldAccent,Palette::HairlineBright);
            }
            bool comicRow=(names[i].find("漫 画")!=string::npos);
            C rowCol=hot?Palette::GoldAccent:(comicRow?rgb(0xffb8ca):Palette::IvoryText);
            label(names[i],cx,r.y+r.h*.5f,(hot?21.5f:19.5f)*scale,rowCol);
            bind(r,[this,i]{homeAction(i);});
        }
        label("F11 全屏   ·   C 剧情漫画   ·   Esc 设置与音乐盒   ·   ♪ "+currentTrackLabel(),cx,view.y+H-38*scale,14.5f*scale,Palette::SilverMuted);
        // Quick 1-Click DLC Toggle Pill right above Difficulty Box on Title Screen!
        {
            float dw = 354*scale, dx = view.x + W - dw - 25*scale, dy = view.y + H - 208*scale;
            Rect dlcR{dx, dy, dw, 42*scale};
            bool hot = (leaf == HomePage && hover(dlcR));
            bool on = p.moeDlc;
            box(dlcR.x, dlcR.y, dlcR.w, dlcR.h, on ? rgb(0x3a182c, .92f) : hot ? rgb(0x241628, .90f) : rgb(0x0b101e, .82f));
            g.drawRectOutline(dlcR.x, dlcR.y, dlcR.w, dlcR.h, on ? rgb(0xff9eb8) : hot ? Palette::GoldAccent : fade(rgb(0xff9eb8), .52f), on ? 1.6f : 1.1f);
            label(on ? "★ DLC · 全员娘化整合包  [已开启]" : "☆ DLC · 全员娘化整合包  [点击开启]", dlcR.x + dlcR.w * .5f, dlcR.y + dlcR.h * .5f, 15.5f*scale, on ? rgb(0xffc6d6) : Palette::IvoryText);
            if (leaf == HomePage) bind(dlcR, [this] {
                p.moeDlc = !p.moeDlc; moeMode = p.moeDlc; save();
                sound(p.moeDlc ? "moe_enable" : "book_tick");
                msg(p.moeDlc ? "已开启全员娘化整合包 · 原创二次元头像与日语萌音已启用" : "已关闭全员娘化整合包，恢复原版美术与音效");
            });
        }
        // Main Menu Difficulty Gradient Selector (AI节奏与行为梯度，而非机械数值碾压!)
        {
            float dw = 354*scale, dx = view.x + W - dw - 25*scale, dy = view.y + H - 156*scale;
            box(dx, dy, dw, 70*scale, {.03f, .05f, .09f, .78f});
            g.drawRectOutline(dx, dy, dw, 70*scale, {.92f, .77f, .44f, .48f});
            label("战役难度", dx + 14*scale, dy + 17*scale, 13*scale, Palette::SilverMuted, 0);
            label(Profile::diffDesc(p.difficulty), dx + dw - 12*scale, dy + 17*scale, 11*scale, Palette::GoldAccent, 2);
            for (int d = 0; d < 4; ++d) {
                Rect dr{dx + (10 + d * 84)*scale, dy + 31*scale, 78*scale, 30*scale};
                bool sel = (p.difficulty == d);
                bool hot = (leaf == HomePage && hover(dr));
                box(dr.x, dr.y, dr.w, dr.h, sel ? rgb(0x3a2c12, .94f) : hot ? rgb(0x1b283b, .92f) : rgb(0x0b121e, .82f));
                g.drawRectOutline(dr.x, dr.y, dr.w, dr.h, sel ? Palette::GoldAccent : hot ? Palette::HairlineBright : fade(edge, .6f), sel ? 1.5f : 1.f);
                label(Profile::diffName(d), dr.x + dr.w * .5f, dr.y + dr.h * .5f, 14*scale, sel ? Palette::GoldAccent : Palette::IvoryText);
                if (leaf == HomePage) bind(dr, [this, d] { p.difficulty = d; save(); sound("book_tick"); msg(string("已切换战役难度：") + Profile::diffName(d) + " · " + Profile::diffDesc(d)); });
            }
        }
        Rect badge{view.x+W-337*scale,view.y+H-75*scale,312*scale,46*scale};
        box(badge.x,badge.y,badge.w,badge.h,{.03f,.04f,.07f,.82f});
        g.drawRectOutline(badge.x,badge.y,badge.w,badge.h,{.92f,.77f,.44f,.55f});
        label("★ 成就  "+count+"    ·    通关  "+to_string(p.cleared)+" / 9",badge.x+badge.w*.5f,badge.y+badge.h*.5f,16*scale,Palette::GoldAccent);
        bind(badge,[this]{openLeaf(Honors);});
        if(leaf!=HomePage){actions.clear();titleLeaf();}
        g.boldUI=true;
    }
    void titleLeaf(){
        using namespace crown;
        C pale=Palette::IvoryText,accent=Palette::GoldAccent;
        if(leaf==Story){
            static const char* sceneArt[]{"cg/cg_prologue.png","cg/title_bg.png","cg/cg_ending_2.png"};
            static const char* titles[]{"黑塔王戒失窃事件","酒馆欠条与寻冕远征","旷工潜逃的淡蓝发小恶魔"};
            static const char* text[]{
                "黑暗主宰墨渊麾下的「烬渊黑塔收容总署」突发全网暴走，总控权限环【绯冕王戒】被叛逃高管偷走！霜铁考勤部、苍鸦 996 熔炉与荒原兽兵外包队瞬间乱成一团，连青穗村的苹果酒窖都被劫了个精光。",
                "王戒的异常信号正一路向东方烬渊逃逸，荒野里沉睡的僵尸、渡鸦骷髅、独眼巨人也纷纷苏醒并守起了古代秘宝。唯有举起绯冕王旗、从紧凑小关一步步成长，才能杀穿烬渊夺回王戒！",
                "出征前夜，一名淡蓝卷发、戴着白色樱花软帽与漆黑蝠翼的少女端着空酒杯跳到你面前：“呜哇，领主大人嘛～叫我绯纱就好！姐姐只是旷工来青穗村喝酒的（绝对不是第九影灵！），先找座最简单的哨所手把手教你拉小旗打仗吧♪”"};
            auto view=g.frame();g.drawTextureCover(g.getTexture(sceneArt[slide]),view.x,view.y,view.w,view.h);
            g.fillGradV(0,345,1600,555,fade(ink,0),rgb(0x030810,.99f));
            g.fillGradV(0,598,1600,302,fade(ink,0),rgb(0x030810));
            if(slide==2){
                drawGuideStandee(1285, 665, 480, 0, true);
            }
            label("魔 戒 序 章    ·    "+to_string(slide+1)+" / 3",132,588,19,accent,0);
            label(titles[slide],132,646,41,pale,0);
            paragraph(slide==2 && wraithChatterTime>0 ? wraithChatter : string(text[slide]),130,693,slide==2?940:1060,22.5f,pale);
            if(slide)classicButton({1240,680,230,57},"上一页",[this]{--slide;sound("page_flip");});
            classicButton({1240,761,230,57},slide<2?"下一页   →":storyStarts?"进入新手试炼":"返回主菜单",[this]{storyNext();},true);
            classicButton({1340,45,190,52},storyStarts?"跳过直接出征":"返回主菜单",[this]{titleKey(VK_ESCAPE);});
            return;
        }
        if(leaf==Comic){
            box(0,0,1600,900,rgb(0x050811,0.96f));
            // Subtle atmospheric particles synced to current chapter's mood!
            const auto &ep=comicEpisodes[std::clamp(comicPage,0,comicEpisodeCount-1)];
            for(int i=0;i<34;++i){
                float fx=std::fmod(i*151.3f+now*(10.f+(i%4)*5.f)+(ep.weatherFx==4?-now*26.f:0.f)+3200.f,1600.f);
                float fy=(ep.weatherFx==4)?std::fmod(i*97.7f+now*(62.f+(i%3)*24.f),900.f)
                                          :(900.f-std::fmod(i*89.1f+now*(14.f+(i%4)*6.f),900.f));
                float a=0.22f+0.38f*sinf(now*2.3f+i);
                C mc=(ep.weatherFx==5||ep.weatherFx==2)?(i%2?rgb(0xffb4c8):Palette::CrystalCyan)
                    :(ep.weatherFx==1)?(i%2?rgb(0xffae52):Palette::GoldAccent)
                    :(ep.weatherFx==3)?(i%2?Palette::CrystalCyan:rgb(0xffb060))
                    :(ep.weatherFx==4)?rgb(0xc6e2ff)
                    :(i%3?Palette::GoldAccent:rgb(0xffc2d4));
                if(ep.weatherFx==4 && i%2==0) line(fx,fy,fx-6,fy+18,fade(mc,a*0.55f),1.3f);
                else g.fillCircle(fx,fy,2.3f+(i%2)*1.1f,1.8f+(i%2)*0.8f,{mc.r,mc.g,mc.b,a},8);
            }
            // Smooth 60FPS cubic-eased slide & crossfade comic stage!
            Rect stageR=comicClean?Rect{68,54,1464,792}:Rect{126,64,1348,608};
            g.drawHollowPanel({stageR.x-6,stageR.y-6,stageR.w+12,stageR.h+12},rgb(0x0c101b,0.96f),Palette::GoldAccent);
            float t=std::clamp(comicAnim,0.f,1.f);
            float ease=1.f-(1.f-t)*(1.f-t)*(1.f-t);
            float breath=1.008f+0.010f*sinf(now*0.6f);
            auto drawComicPage=[&](int idx,float offsetX,float alpha){
                if(alpha<=0.01f)return;
                auto tex=g.getTexture("cg/comic_happy"+to_string(idx+1)+".png");
                if(!tex.id)return;
                glEnable(GL_SCISSOR_TEST);
                float sx1=stageR.x, sy1=stageR.y, sw=stageR.w, sh=stageR.h;
                // Convert logical rect to viewport scissor safely via drawTextureCover inside full rect when static
                glDisable(GL_SCISSOR_TEST);
                float padX=(sw*(breath-1.f))*0.5f, padY=(sh*(breath-1.f))*0.5f;
                float drawX=sx1+offsetX-padX*0.25f, drawY=sy1-padY*0.25f;
                float drawW=sw+padX*0.5f, drawH=sh+padY*0.5f;
                // Clamp horizontally during slide so it glides neatly inside the frame
                if(std::abs(offsetX)>1.f){drawX=sx1+offsetX*0.35f; drawW=sw; drawY=sy1; drawH=sh;}
                g.drawTexture(tex,drawX,drawY,drawW,drawH,{1.f,1.f,1.f,alpha});
            };
            if(t<0.999f && comicPrev!=comicPage){
                drawComicPage(comicPrev,-comicDir*76.f*ease,1.f-ease);
                drawComicPage(comicPage, comicDir*76.f*(1.f-ease),ease);
            }else{
                drawComicPage(comicPage,0.f,1.f);
            }
            // Click left/right side of the manga stage to turn pages smoothly
            bind({stageR.x,stageR.y,stageR.w*0.28f,stageR.h},[this]{comicStep(-1);});
            bind({stageR.x+stageR.w*0.72f,stageR.y,stageR.w*0.28f,stageR.h},[this]{comicStep(1);});

            // Top sleek Hollow-Knight theater header + live music indicator
            label("绯纱手记  ·  "+string(ep.epTag)+" 《"+ep.title+"》",126,32,19.5f,Palette::IvoryText,0);
            tile({714,17,208,30},rgb(0x161224,0.88f),4);
            g.drawRectOutline(714,17,208,30,fade(rgb(0xffa8bc),0.55f),1.f);
            label(ep.moodTag,818,32,13.5f,rgb(0xffb8ca));

            Rect musPill{934,15,286,34};
            bool mHot=hover(musPill);
            tile(musPill,mHot?rgb(0x282012,0.94f):rgb(0x0d1424,0.90f),5);
            g.drawRectOutline(musPill.x,musPill.y,musPill.w,musPill.h,mHot?Palette::GoldAccent:fade(Palette::CrystalCyan,0.55f),1.f);
            for(int b=0;b<5;++b){
                float bh=5.f+11.f*std::abs(sinf(now*4.6f+b*1.15f));
                box(musPill.x+14+b*5.f,musPill.y+25-bh,3.f,bh,b%2?Palette::GoldAccent:Palette::CrystalCyan);
            }
            label(currentTrackLabel(),musPill.x+48,musPill.y+17,13,mHot?Palette::GoldAccent:Palette::IvoryText,0);
            bind(musPill,[this]{optTab=1;leaf=Options;sound("page_flip");});

            Rect cleanBtn{1232,15,112,34};
            g.drawHollowButton(cleanBtn,comicClean?"显示旁白 H":"纯净赏图 H",hover(cleanBtn),comicClean,false,13.5f);
            bind(cleanBtn,[this]{comicClean=!comicClean;sound("book_tick");});
            Rect backBtn{1354,15,120,34};
            g.drawHollowButton(backBtn,"返回 Esc",hover(backBtn),false,false,14);
            bind(backBtn,[this]{leaveTitleLeaf();});

            if(!comicClean){
                Rect cap{126,684,1348,196};
                g.drawHollowPanel(cap,rgb(0x090d18,0.96f),Palette::HairlineBright);
                paragraph(ep.narration,156,700,1288,18.f,Palette::IvoryText);
                g.drawHollowDivider(800,774,580,fade(Palette::HairlineSilver,0.42f));
                label(ep.feishaQuote,800,796,17.f,rgb(0xffb4c8));

                // Smooth Chapter Strip & Prev/Next controls
                Rect prevR{156,826,156,40}, nextR{1288,826,156,40};
                g.drawHollowButton(prevR,"←  上一话",hover(prevR),false,false,16);
                bind(prevR,[this]{comicStep(-1);});
                g.drawHollowButton(nextR,comicPage<comicEpisodeCount-1?"下一话  →":"回到第一话 ↺",hover(nextR),true,false,16);
                bind(nextR,[this]{comicStep(1);});

                float epW=138.f, epGap=12.f, epStart=800.f-(comicEpisodeCount*epW+(comicEpisodeCount-1)*epGap)*0.5f;
                for(int i=0;i<comicEpisodeCount;++i){
                    Rect er{epStart+i*(epW+epGap),828,epW,36};
                    bool sel=(i==comicPage);
                    g.drawHollowButton(er,string(comicEpisodes[i].epTag)+" · "+to_string(i+1)+"/"+to_string(comicEpisodeCount),hover(er),sel,false,13.5f);
                    bind(er,[this,i]{comicJump(i);});
                }
            }else{
                label("滚轮 / 方向键翻页   ·   点击画面左右切换   ·   按 H 显示旁白   ·   第 "+to_string(comicPage+1)+"/"+to_string(comicEpisodeCount)+" 话",800,872,15,Palette::SilverMuted);
            }
            return;
        }
        // Hollow Knight / Silksong ethereal backdrop with drifting pale luminous motes for Settings / Archive / Honors!
        box(0,0,1600,900,rgb(0x04070e,.78f));
        for(int i=0;i<24;++i){
            float fx=std::fmod(i*163.7f+now*(8.f+(i%4)*3.f),1600.f);
            float fy=900.f-std::fmod(i*97.3f+now*(11.f+(i%3)*4.f),900.f);
            float a=.18f+.30f*sinf(now*2.f+i);
            C mc=(i%3==0)?Palette::GoldAccent:Palette::CrystalCyan;
            g.fillCircle(fx,fy,2.f,2.f,{mc.r,mc.g,mc.b,a},8);
        }
        bool compact=leaf==Restart;
        Rect r=compact?Rect{433,212,734,476}:(leaf==Options?Rect{198,74,1204,752}:Rect{185,84,1230,732});
        g.drawHollowPanel(r,Palette::ObsidianDark,Palette::HairlineBright);
        label(leaf==Options?(optTab==0?"游  戏  设  置":"点  播  音  乐  盒"):leaf==Restart?"开  启  新  远  征":leaf==Archive?"猎  人  兵  种  典  籍":"远  征  成  就    "+to_string(trophies())+" / 14",800,r.y+58,32,Palette::IvoryText);
        g.drawHollowDivider(800,r.y+98,r.w*.425f,Palette::GoldAccent);
        if(leaf==Restart){
            label("当前进度已通关 "+to_string(p.cleared)+" 关，拥有 "+to_string(p.medals)+" 枚勋章。",800,387,23);
            paragraph("重新开始会重置关卡、勋章和编队。原存档将保留在游戏目录的「存档备份」文件夹中。",531,437,538,21,muted);
            classicButton({500,565,273,65},"取消并返回",[this]{frontPage();},true);
            classicButton({825,565,273,65},"备份并重新开始",[this]{startJourney();});return;
        }
        if(leaf==Options){
            // Two Hollow-Knight Engraved Tabs: [ 系统设置 ] & [ 点播音乐盒 (已解锁 X / 11) ]
            Rect t0{436,192,340,46}, t1{824,192,340,46};
            g.drawHollowButton(t0,"系  统  设  置",hover(t0),optTab==0,false,19);
            bind(t0,[this]{optTab=0;sound("book_tick");});
            g.drawHollowButton(t1,"♪ 点 播 音 乐 盒   ("+to_string(p.unlockedMusicCount())+"/"+to_string(musicTrackCount)+")",hover(t1),optTab==1,false,18);
            bind(t1,[this]{optTab=1;sound("page_flip");});
            classicButton({1208,108,158,48},returnToMap?"返回地图 Esc":"返回 Esc",[this]{leaveTitleLeaf();});

            if(optTab==0){
                label("战役难度",420,308,21,Palette::SilverMuted);
                for(int d=0;d<4;++d){
                    Rect dr{524+d*158.f,283,144,48};
                    bool sel=(p.difficulty==d);
                    g.drawHollowButton(dr,Profile::diffName(d),hover(dr),sel,false,18);
                    bind(dr,[this,d]{p.difficulty=d;save();sound("book_tick");});
                }
                label(Profile::diffDesc(p.difficulty),832,350,15,Palette::GoldAccent);

                label("游戏音量",420,418,21,Palette::SilverMuted);
                classicButton({524,390,66,54},"−",[this]{p.volume=std::max(0,p.volume-1);save();});
                for(int i=0;i<10;i++){
                    bool lit = i < p.volume;
                    float dx=640.f+44.f*i;
                    Rect pipHit{dx-16,398,32,38};
                    g.drawDiamond(dx,417.f,lit?8.f:5.f,lit?Palette::GoldAccent:rgb(0x101724),lit?Palette::IvoryText:Palette::HairlineSilver,1.1f);
                    bind(pipHit,[this,nv=i+1]{p.volume=nv;save();sound("book_tick");});
                }
                classicButton({1078,390,66,54},"+",[this]{p.volume=std::min(10,p.volume+1);save();});

                label("画面显示",420,492,21,Palette::SilverMuted);
                classicButton({524,464,620,52},full?"切换到窗口模式    F11":"切换到全屏模式    F11",[this]{fullscreen();});

                // Prominent DLC「全员娘化整合包」Toggle Card inside Game Settings!
                Rect dlcCard{348,532,904,76};
                bool dHot=hover(dlcCard);
                bool dOn=p.moeDlc;
                plate(dlcCard,dOn?rgb(0x2a1426,0.96f):dHot?rgb(0x1b1526,0.94f):rgb(0x0c1120,0.92f),dOn?rgb(0xff9eb8):dHot?Palette::GoldAccent:Palette::HairlineSilver,6);
                label(dOn?"★ DLC 扩展包 · 全员娘化整合包（已启用）":"☆ DLC 扩展包 · 全员娘化整合包（未启用）",376,554,18.5f,dOn?rgb(0xffc2d4):Palette::IvoryText,0);
                label("21 位原创二次元少女头像与日语萌音  ·  10 种野怪语音  ·  典籍/军营/战局内一键试听",376,584,13.5f,Palette::SilverMuted,0);
                Rect dlcBtn{1066,548,166,44};
                g.drawHollowButton(dlcBtn,dOn?"已开启 · 关闭":"点击开启 ♪",hover(dlcBtn),dOn,false,15.5f);
                bind(dlcCard,[this]{
                    p.moeDlc=!p.moeDlc; moeMode=p.moeDlc; save();
                    sound(p.moeDlc?"moe_enable":"book_tick");
                    msg(p.moeDlc?"已开启全员娘化整合包 · 原创二次元头像与萌音已启用":"已关闭全员娘化整合包");
                });

                label("♪ 当前配乐："+currentTrackLabel()+(jukeboxTrack>=0?"  （音乐盒点播中）":"  （进入设置/漫画自动伴奏：Enchanted Valley）"),800,626,15,Palette::CrystalCyan);
                classicButton({368,654,390,56},"进入点播音乐盒   ("+to_string(p.unlockedMusicCount())+"/"+to_string(musicTrackCount)+" 首)",[this]{optTab=1;sound("page_flip");},true);
                classicButton({842,654,390,56},"阅读剧情漫画 · 绯纱手记 (6话)",[this]{leaf=Comic;comicClean=false;comicAnim=1.f;sound("page_flip");});
            }else{
                // Dedicated Music Box (点播音乐盒) — Live Equalizer + 11 Collectible Tracks + Random Drop Info!
                Rect npBox{244,254,1112,64};
                g.drawHollowPanel(npBox,rgb(0x0c1322,0.96f),Palette::GoldAccent);
                for(int b=0;b<10;++b){
                    float bh=6.f+24.f*std::abs(sinf(now*(3.8f+0.25f*b)+b*0.92f));
                    box(268+b*9.f,304-bh,5.f,bh,b%2?Palette::GoldAccent:Palette::CrystalCyan);
                }
                label(jukeboxTrack>=0?"正在点播唱片":"自动配乐模式",378,274,13.5f,jukeboxTrack>=0?Palette::GoldAccent:Palette::CrystalCyan,0);
                label("♪  "+currentTrackLabel(),378,298,19,Palette::IvoryText,0);
                Rect autoBtn{1096,266,240,40};
                g.drawHollowButton(autoBtn,jukeboxTrack>=0?"切回关卡自动配乐":"当前为自动配乐",hover(autoBtn),jukeboxTrack>=0,false,15);
                bind(autoBtn,[this]{jukeboxTrack=-1;sound("book_tick");msg("已恢复随场景与关卡自动切换配乐");});

                for(int i=0;i<musicTrackCount;++i){
                    const auto &mt=musicTracks[i];
                    bool unl=p.hasMusic(i);
                    bool playing=(track()==mt.id);
                    bool manual=(jukeboxTrack==i);
                    int col=i/6, rowI=i%6;
                    float cx=244.f+col*566.f, cy=334.f+rowI*70.f;
                    Rect cr{cx,cy,546,62};
                    bool hot=hover(cr);
                    C fill=manual?rgb(0x282112,0.96f):playing?rgb(0x122234,0.94f):unl?(hot?rgb(0x162234,0.94f):rgb(0x0c1320,0.90f)):rgb(0x080b12,0.82f);
                    C bd=manual?Palette::GoldAccent:playing?Palette::CrystalCyan:(unl?(hot?Palette::GoldAccent:Palette::HairlineSilver):fade(edge,0.45f));
                    tile(cr,fill,5);
                    g.drawRectOutline(cr.x,cr.y,cr.w,cr.h,bd,(manual||playing||hot)?1.4f:0.9f);
                    // Track index diamond
                    g.drawDiamond(cx+26,cy+31,11.f,unl?(manual||playing?Palette::GoldAccent:rgb(0x182538)):rgb(0x0c1018),bd,1.1f);
                    label(unl?to_string(i+1):"?",cx+26,cy+31,13,unl&&(manual||playing)?ink:unl?Palette::IvoryText:muted);
                    if(unl){
                        label(string(mt.title)+"  —  "+mt.artist,cx+50,cy+21,16.5f,manual?Palette::GoldAccent:Palette::IvoryText,0);
                        label(mt.sceneTag,cx+50,cy+44,12.5f,Palette::SilverMuted,0);
                        tile({cx+438,cy+15,94,32},manual?rgb(0x3a2c12):playing?rgb(0x123244):rgb(0x121b2c),4);
                        label(manual?"♪ 点播中":playing?"自动播放":"▶ 点播",cx+485,cy+31,13.5f,manual?Palette::GoldAccent:playing?Palette::CrystalCyan:Palette::IvoryText);
                        bind(cr,[this,i]{jukeboxTrack=i;sound("crystal_chime");msg(string("音乐盒点播：《")+musicTracks[i].title+"》");});
                    }else{
                        label("未解锁唱片  ·  推进关卡随机掉落",cx+50,cy+21,16,muted,0);
                        label("曲风提示："+string(mt.sceneTag),cx+50,cy+44,12.5f,fade(muted,0.75f),0);
                        tile({cx+438,cy+15,94,32},rgb(0x14131c),4);
                        label("待掉落",cx+485,cy+31,13,muted);
                    }
                }
                label("全部曲目采用 Kevin MacLeod (CC BY 4.0) 免费可商用原声；每次推进通关随机掉落 1 首新唱片存入音乐盒。",800,778,14.5f,Palette::GoldAccent);
            }
            return;
        }
        classicButton({1161,117,199,57},"返回    Esc",[this]{frontPage();});
        if(leaf==Honors){
            const char* more[]={"青穗无缺","深炉无缺","烬渊无缺","初试锋芒","月下回声"};
            for(int i=0;i<14;i++){
                float x=252+572*(i/7),y=252+(i%7)*81;
                bool won=honor(i);
                seal(won?34:32,x+29,y,23,won?accent:edge);
                label(i<9?chapter[i].title:more[i-9],x+75,y,23,won?accent:pale,0);
                string condition=i<9?"通过第 "+to_string(i+1)+" 关":i<12?"第 "+to_string(i-8)+" 章全部三星":i==12?"取得第一场胜利":"在主菜单寻找月亮";
                label(won?"已达成":condition,x+509,y,19,won?mint:muted,2);
                if(i%7<6)box(x,y+39,517,1,fade(edge,.46f));
            }
            return;
        }
        for(int i=0;i<16;i++){
            float x=254+(i%4)*147,y=232+(i/4)*136;
            Rect area{x,y,131,119};
            bool lock=!p.troopUnlocked(i);
            if(hover(area)||entry==i)g.drawRectOutline(x,y,area.w,area.h,accent,1.5f);
            face(i,{x+24,y+5,83,83},lock);
            label(troopDisplayName(i,moeMode),x+65,y+102,16.5f,lock?muted:pale);
            bind(area,[this,i]{entry=i;sound("book_tick");});
        }
        auto &d=troop[entry];
        bool showVoice = moeMode && hasVoice(entry);
        face(entry,{979,showVoice?224.f:246.f,204,204});
        label(string(troopDisplayName(entry,moeMode))+"  ·  "+d.role,1081,showVoice?462.f:492.f,27,accent);
        if(showVoice){
            const auto &mv=mandarinVoices[entry];
            label(string("♪ ")+mv.charName+"  ·  "+mv.langTag,1081,498,16.5f,rgb(0xffb8ca));
        }
        label("招募 "+to_string(strategic?delta::Match::unitCost(entry):d.cost)+" 金     满编 "+to_string(strategic?delta::ranks(entry):formation(entry))+" 人",1081,showVoice?536.f:545.f,20,pale);
        label(strategic&&entry==8?"扩展视野，修复速度加倍":d.ability,1081,showVoice?576.f:593.f,19.5f,pale);
        label(p.troopUnlocked(entry)?"已解锁":"通过第 "+to_string(d.unlock)+" 关解锁",1081,showVoice?618.f:662.f,19,p.troopUnlocked(entry)?mint:muted);
        if(showVoice){
            for(int vi=0;vi<3;++vi){
                auto order=static_cast<VoiceOrder>(vi);
                Rect vr{910.f+vi*118.f,652.f,106.f,38.f};
                g.drawHollowButton(vr,string("♪ ")+voiceOrderNames[vi],hover(vr),true,false,15.f);
                bind(vr,[this,k=entry,order]{
                    sound(dispatchSound(k,order));
                    msg(string(mandarinVoices[k].charName)+"：「"+dispatchLine(k,order)+"」");
                });
            }
            label(string("试听台词：「")+dispatchLine(entry,VoiceOrder::Move)+"」",1081,712,15,Palette::SilverMuted);
        }
        label("点击头像或按方向键翻阅",1081,showVoice?752.f:732.f,17,muted);
    }



