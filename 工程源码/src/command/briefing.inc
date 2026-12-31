    void scoutChart(const delta::Match &m,Rect r){
        using namespace delta;
        const float sx=r.w/std::max(400.f,m.mapMaxX-m.mapMinX),sy=r.h/std::max(300.f,m.mapMaxY-m.mapMinY);
        auto X=[&](float x){return r.x+(x-m.mapMinX)*sx;};
        auto Y=[&](float y){return r.y+(y-m.mapMinY)*sy;};
        if(stage==3) sprite("moria_field",r,{0,0,1,1});
        else if(stage>=7) sprite("mordor_field",r,{0,0,1,1},stage==7?rgb(0xc8d2e2):rgb(0xffffff));
        else if(stage<3) sprite("valley10",r,{0,0,1,1},stage==1?rgb(0x9fb8c8):stage==2?rgb(0xffe9bd):rgb(0xffffff));
        else if(stage==5) sprite("valley10",r,{0,0,1,1},rgb(0x7694ab));
        else sprite("seasons10",r,{0,stage<6?.001f:.501f,1,.498f});
        box(r.x,r.y,r.w,r.h,fade(ink,.22f));
        C bankCol = stage==8 ? rgb(0xff9c38) : stage==7 ? rgb(0xd96b27) : stage==3 ? rgb(0x52c4d6) : stage==5 ? rgb(0x6390b0) : rgb(0x81dce2);
        C waterCol = stage==8 ? rgb(0xd93814) : stage==7 ? rgb(0x7c2818) : stage==3 ? rgb(0x1f4d68) : stage==5 ? rgb(0x224c6b) : rgb(0x2a8aaa);
        for(float y=m.mapMinY;y<m.mapMaxY-3;y+=4){
            float x=riverX(y);
            float bx0=std::max(r.x,X(x-70)), bx1=std::min(r.x+r.w,X(x+70));
            if(bx1>bx0) box(bx0,Y(y),bx1-bx0,4*sy+1,bankCol);
            float wx0=std::max(r.x,X(x-58)), wx1=std::min(r.x+r.w,X(x+58));
            if(wx1>wx0) box(wx0,Y(y),wx1-wx0,4*sy+1,waterCol);
        }
        if(1440.f+119.f<=m.mapMaxX) oval(X(1440),Y(935),119*sx,68*sy,waterCol);
        for(auto &f:forests) if(f.x>m.mapMinX+60 && f.x<m.mapMaxX-60 && f.y>m.mapMinY+40 && f.y<m.mapMaxY-40) sprite("crowns10",{X(f.x)-36,Y(f.y)-32,71,62},{.477f,.5f,.523f,.492f});
        for(auto [a,b]:roads)if(m.open(a,b)){
            auto last=centerLine(a,b,0);
            for(int j=1;j<=32;j++){
                auto to=centerLine(a,b,j/32.f);
                line(X(last.x),Y(last.y),X(to.x),Y(to.y),rgb(0x79543a),6);
                line(X(last.x),Y(last.y),X(to.x),Y(to.y),rgb(0xf1ce88),3.6f);last=to;
            }
        }
        for(int j=0;j<spanCount;j++)if(m.routeExists(spans[j].a,spans[j].b)){
            auto &b=m.bridges[j];
            push(X(b.center.x),Y(b.center.y),1,b.angle*57.2958f);
            if(!b.intact){line(-9,-9,9,9,red,5);line(9,-9,-9,9,red,5);pop();continue;}
            box(-23,-7,46,14,ink);
            for(int n=-5;n<=5;n++)box(n*4.f-1.6f,-6,3.5f,12,gold);
            pop();
        }
        for(int i=0;i<N;i++){
            if(!m.activeCity[i])continue;
            auto &q=city[i];float x=X(q.x),y=Y(q.y);
            int s=m.t[i].owner;
            C col=s<0?paper:rgb(factions[s].lightHex);
            bool main=s>=0&&m.home(s)==i;
            if(m.isWonderCity(i)){
                for(int j=4;j>0;--j)oval(x,y,33+j*6,17+j*4,fade(gold,.11f));
                ring(x,y,44+3*sinf(now*3),20,gold,2);
                wonderTempleArt({x-49,y-69,98,84});
            }else if(q.kind==GoldMine){
                sprite("outposts10",{x-21,y-25,42,34},{.497f,.532f,.497f,.429f});
            }else{
                oval(x,y,main?32:18,main?11:7,fade(ink,.66f));
                float w=main?75:46;
                castleTierArt(main?2:0,{x-w*.5f,y-w*.66f,w,w*.76f});
                flag(x-w*.23f,y-w*.35f,col,main?.4f:.27f);
            }
            if(main||i==CrownHub||i==WestMine||i==Grove||i==Ford||i==Pass){
                string name=main?string(factions[s].shortName)+"主城":q.name;
                C c=i==CrownHub?gold:q.kind==GoldMine?gold:col;
                float w=main?87:80;
                tile({x-w*.5f,y+9,w,23},fade(ink,.9f),4);
                label(name,x,y+20,15,c);
            }
        }
        g.drawRectOutline(r.x,r.y,r.w,r.h,fade(gold,.7f),1.6f);
    }

    void briefingScreen(){
        using namespace delta;
        Match m(stage,p,npcCount);
        backdrop(false);box(0,0,1600,900,fade(ink,.87f));
        chapterArt(stage,{40,22,1520,149});
        g.fillGradV(40,22,1520,149,fade(ink,.32f),fade(ink,.96f));
        label(stageStories[stage].actName,72,59,19,gold,0);
        label("第 "+to_string(stage+1)+" 关     "+chapter[stage].title,72,117,37,paper,0);
        label(string(Profile::diffName(p.difficulty))+"     /     "+to_string(m.numFactions-1)+" 路敌军",1504,67,21,paper,2);
        label("攻陷所有敌方主城，守住青帆主城",1504,120,21,gold,2);
        scoutChart(m,{44,183,876,399});
        g.drawHollowPanel({940,183,618,399},rgb(0x0c1828,.97f),fade(gold,.7f));
        label("敌情与战术",975,218,24,gold,0);
        const char* plans[]={"","剑盾掩护弓手，优先占矿和守住东线。","斥候先行，擅长抢矿与争夺鹰眼要塞。","盾卫配弓手和治疗，争夺南线与古殿。"};
        for(int s=1;s<m.numFactions;s++){
            float y=269+60*(s-1);C team=rgb(factions[s].lightHex);
            terrainIcon(6,{968,y-22,43,43},team);
            label(stageFactionName(stage,s),1020,y,17,team,0);
            label(plans[s],1156,y,15.5f,paper,0);
        }
        if(m.numFactions==2){
            label("只有一路敌军。留一队守桥，另一路保护矿车。",981,334,18,muted,0);
        }else if(m.numFactions==3)label("敌方也会互相攻击，趁交战时从另一侧过桥。",982,390,17,muted,0);
        g.drawHollowDivider(1248,402,263,fade(crown::Palette::HairlineSilver,0.55f));
        // Interactive Animated Standee ("绯纱") inside Briefing! Click her to twirl & switch cute poses!
        g.drawHollowPanel({962,414,574,158},rgb(0x0a0f1c,.95f),stage>=7?fade(violet,0.75f):fade(crown::Palette::HairlineBright,0.65f));
        int bPose = stage >= 7 ? 3 : (stage == 1 || stage == 5) ? 1 : (stage == 2 || stage == 4) ? 2 : 0;
        drawGuideStandee(1026, 566, 138, bPose, true);
        label(stage >= 7 ? "绯纱 · 最后的轻语" : "绯纱 · 点我转圈撒娇♪", 1094, 438, 16, stage >= 7 ? violet : rgb(0xffa8bc), 0);
        paragraph(wraithChatterTime > 0 ? wraithChatter : string(wraithTips[stage]), 1094, 460, 428, 15.5f, crown::Palette::IvoryText);
        // Wild Monster & Treasure Intel badge right in the briefing!
        const auto &wm = wildCatalog[1 + std::clamp(stage, 0, 8)];
        tile({1094, 534, 428, 28}, rgb(0x111726, 0.90f), 4);
        g.drawRectOutline(1094, 534, 428, 28, fade(rgb(wm.colHex), 0.55f), 1.f);
        label("本关随机野怪：" + string(wm.name) + " · 秘宝 +" + to_string(wm.gold) + "金 +" + to_string(wm.crystal) + "晶", 1308, 548, 13, rgb(wm.colHex));
        g.drawHollowPanel({44,600,1514,136},rgb(0x090e1a,.94f),fade(crown::Palette::HairlineSilver,.65f));
        if(m.hasWonder()){
            wonderTempleArt({57,610,134,112});
            label("稀有奇观   /   太阳古殿（本关开启！）",205,634,21,gold,0);
            paragraph("仅少数史诗关卡存在奇观！占领重建后可招募圣殿骑，并开放三级和四级攻击研究。",205,664,622,16.5f,paper);
        }else{
            uiEmblem(0,{78,624,84,84});
            label("轻装格局   /   荒野猎宝与直推",205,634,21,blue,0);
            paragraph("本关无古殿奇观，地图清爽简洁！拉小队旗帜清野夺宝、拆空城、升主城 IV 阶直取敌营。",205,664,622,16.5f,paper);
        }
        box(848,620,1,95,edge);
        if(m.hasWonder() && stageHasDragon(stage))uiEmblem(7,{870,626,78,78});else uiEmblem(1,{870,626,78,78});
        label((m.hasWonder() && stageHasDragon(stage))?"奇观守卫   /   炽焰火龙":stage==0?"极简首战   /   无河桥双路直推":"桥头攻防   /   断桥截粮",964,634,20,(m.hasWonder() && stageHasDragon(stage))?gold:blue,0);
        paragraph((m.hasWonder() && stageHasDragon(stage))?"火龙只守古殿。绕开神殿可安全通过，讨伐前先集结。":stage==0?"全图仅 4 座城池、全在西岸，先派矿兵挖西岭金矿，再拉小旗清僵尸顺势平推！":"派兵靠近桥头，点桥可炸断补给，也可以花金修复。",964,664,570,16.5f,paper);
        button({44,772,187,69},"返回地图",[this]{scene(Map);},mid,36,18);
        button({245,772,198,69},"调整编队",[this]{scene(Camp);},mid,0,18);
        button({459,772,198,69},"战役故事",[this]{scene(Map);mapModal=LoreModal;loreStage=stage;},mid,34,18);
        for(int j=0;j<int(p.deck.size());++j)face(p.deck[j],{713+j*78.f,774,64,64});
        button({1126,769,429,76},"拔营出征    Enter",[this]{start();},gold,30,24);
    }



