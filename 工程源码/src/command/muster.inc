    // Unit groups are independent of campaign unlock order.
    static constexpr int groups[5][4]={{0,1,3,10},{2,9,13,-1},{4,12,7,-1},{8,6,-1,-1},{5,11,14,15}};
    Rect troopCard(int j)const{
        int count=groups[page][2]<0?2:groups[page][3]<0?3:4;
        float step=856.f/count;
        return {63.f+j*step,212,step-13,207};
    }
    void talent(int i,float x,float y,float size,bool locked){
        constexpr unsigned tint[]={0xffba57,0x70dcfb,0x7aa5ff,0xff9062,0x91e8a7,0xd5afff};
        C a=locked?rgb(0x657588):rgb(tint[i]),light=locked?muted:paper;
        push(x,y,size/74);
        auto crest=[&](C col,float z){
            push(0,0,z);poly(col,{{0,-35},{30,-25},{28,12},{15,26},{0,35},{-15,26},{-28,12},{-30,-25}});pop();
        };
        crest(ink,1.07f);crest(a,1);crest(rgb(0x111e32),.94f);crest(fade(a,.16f),.88f);
        poly(fade(a,.14f),{{0,-30},{25,-21},{24,9},{0,30}});
        if(i==0){
            push(0,-2,1,40);box(-3,-12,6,35,a);box(-1,-12,2,35,light);
            poly(a,{{-23,-5},{-14,-15},{0,-19},{14,-15},{23,-5},{0,-11}});pop();
            star(13,8,7,light,4);
        }else if(i==1){
            for(int j=0;j<3;j++){
                float t=j*10.f-12;
                poly(j==0?light:a,{{-22+t*.25f,t},{19-5.f*j,t-4},{10-4.f*j,t+4},{-12,t+4}});
            }
        }else if(i==2){
            push(0,-2,.61f);shield(a);push(0,0,.8f);shield(ink);pop();box(-3,-19,6,38,light);box(-16,-9,32,6,a);pop();
        }else if(i==3){
            for(int s:{-1,1}){push(0,0,1,s<0?180:0);box(-17,15,34,4,light);
                poly(a,{{-14,12},{0,-1},{14,12}});pop();}
            box(-1,-7,2,17,gold);star(15,-9,5,light,4);
        }else if(i==4){
            line(0,-19,0,20,a,3);
            for(int n=0;n<3;n++)for(int s:{-1,1}){
                push(s*8.f,n*9.f-12,1,42.f*s);
                oval(0,0,4,8,n==0?light:a);pop();
            }
        }else{
            mark(31,0,-3,38,a,ink);star(0,11,8,light,4);
        }
        if(locked){oval(21,20,11,11,ink);mark(32,21,20,16,paper,ink);}
        pop();
    }
    string perkText(bool spell,int k)const{
        if(!strategic)return (spell?spells:passives)[k].desc;
        static const char* traits[]={"采矿速度提高 35%","全军移速提高 18%","全军受到的伤害降低 15%","训练用时缩短 26%，攻击加快 18%","每车多运 6 金","亲征时强化攻防"};
        static const char* magic[]={"范围轰击","回复范围内友军 55% 生命","冻结敌军 3 秒","范围内友军攻击加快","雷击并短暂眩晕","在己方据点召来一队剑士"};
        return spell?magic[k]:traits[k];
    }
    void loadout(bool spell,float y){
        auto &v=spell?p.magic:p.aura;
        auto &db=spell?spells:passives; C c=spell?violet:mint;
        label(spell?"战场法术":"被动天赋",982,y,23,c,0);
        label(to_string(v.size())+" / 2",1518,y,17,muted,2);
        for(int j=0;j<6;j++){
            auto d=db[j]; int pos=slot(v,j);
            bool locked=d.unlock>p.cleared;
            float x=1014+j*94.f;
            Rect r{x-42,y+24,84,106};
            if(pos||hover(r))plate(r,pos?rgb(0x1b354a):mid,hover(r)?gold:c,5);
            if(spell){
                badge(j+20,x,y+62,62,locked?edge:violet);
                if(locked)mark(32,x+19,y+77,22,paper,ink);
            }else talent(j,x,y+62,68,locked);
            label(d.name,x,y+111,17,locked?muted:paper);
            if(pos){g.drawDiamond(x-28,y+37,13,gold,ink,1);label(spell?(pos==1?"Q":"E"):to_string(pos),x-28,y+37,14,ink);}
            if(hover(r))hint=string(d.name)+"   ·   "+perkText(spell,j)+(locked?"   ·   通过第 "+to_string(d.unlock)+" 关解锁":"");
            bind(r,[this,j,spell,locked,d]{if(locked)msg("通过第 "+to_string(d.unlock)+" 关解锁");else toggle(spell?p.magic:p.aura,j,2);});
        }
        int n=0;
        for(int k:v){
            label(db[k].name,982,y+150+26*n,16,c,0);
            label(perkText(spell,k),1048,y+150+26*n,16,paper,0);
            if(spell&&strategic)label(to_string(spellCrystalCost[k])+" 晶",1520,y+150+26*n,16,violet,2);
            n++;
        }
    }
    void camp(){
        g.drawTextureCover(g.getTexture("cg/title_bg.png"),0,0,1600,900,1.04f,0,0);
        box(0,0,1600,900,rgb(0x04070e,.84f));
        for(int i=0;i<24;++i){
            float fx=std::fmod(i*167.3f+now*(8.f+(i%4)*3.f),1600.f);
            float fy=900.f-std::fmod(i*93.7f+now*(11.f+(i%3)*4.f),900.f);
            float a=.18f+.30f*sinf(now*2.f+i);
            C mc=(i%3==0)?crown::Palette::GoldAccent:crown::Palette::CrystalCyan;
            g.fillCircle(fx,fy,2.f,2.f,{mc.r,mc.g,mc.b,a},8);
        }
        button({42,34,140,50},"返回地图",[this]{scene(Map);},mid,-1,18);
        label("出 战 编 队",215,56,30,crown::Palette::IvoryText,0);
        label("第 "+to_string(stage+1)+" 关   ·   "+chapter[stage].title,395,58,19,crown::Palette::GoldAccent,0);
        button({884,34,193,50},strategic?"群雄夺城  ⇄":"横向战线  ⇄",[this]{strategic=!strategic;},mid,-1,17);
        if(strategic)button({1090,34,252,50},npcCount?"敌方势力  "+to_string(npcCount)+" 路  ⇄":"剧情势力  "+to_string(delta::stageEnemyCount(stage))+" 路  ⇄",[this]{npcCount=(npcCount+1)%4;},mid,-1,17);
        button({1355,34,200,50},"研究手册",[this]{scene(Map);mapModal=CastleUpModal;},mid,34,17);
        g.drawHollowPanel({38,111,896,643},crown::Palette::ObsidianDark,crown::Palette::HairlineBright);
        g.drawHollowPanel({950,111,610,643},crown::Palette::ObsidianDark,crown::Palette::HairlineBright);
        static const char* titles[]={"近战","远程","术法","侦察与刺杀","攻城与支援"};
        static const int symbols[]={0,2,7,40,5};
        for(int j=0;j<5;j++){
            Rect r{63+j*170.f,133,162,54};
            bool sel=page==j;C col=sel?gold:hover(r)?paper:muted;
            if(sel||hover(r))g.fillGradV(r.x,r.y,r.w,r.h,fade(col,0),fade(col,.17f));
            mark(symbols[j],r.x+23,160,26,col,ink);
            label(titles[j],r.x+94,160,18,col);
            box(r.x,184,r.w,sel?3:1,sel?gold:edge);
            bind(r,[this,j]{page=j;focus=groups[j][0];});
        }
        for(int j=0;j<4;j++){
            int k=groups[page][j];if(k<0)continue;
            Rect r=troopCard(j);
            auto d=troop[k];int pos=slot(p.deck,k);
            bool locked=!p.troopUnlocked(k),hot=hover(r);
            float x=r.x+r.w*.5f;
            g.fillGradV(r.x,r.y,r.w,r.h,pos?rgb(0x101c2d,0.92f):rgb(0x090e18,0.90f),rgb(0x060a12,0.94f));
            g.drawRectOutline(r.x,r.y,r.w,r.h,hot||focus==k?crown::Palette::GoldAccent:pos?crown::Palette::CrystalCyan:fade(crown::Palette::HairlineSilver,0.40f),hot||focus==k?1.5f:1.0f);
            if(focus==k) g.drawDiamond(x,r.y,4.f,crown::Palette::GoldAccent,crown::Palette::IvoryText,1.f);
            face(k,{x-53,228,106,106},locked);
            if(pos){g.drawDiamond(r.x+23,238,15,gold,ink,1.5f);label(to_string(pos),r.x+23,238,16,ink);}
            if(locked)mark(32,r.x+22,238,22,muted,ink);
            label(troopDisplayName(k,moeMode),x,357,moeMode?18:21,locked?muted:crown::Palette::IvoryText);
            label(locked?"通过第 "+to_string(d.unlock)+" 关":string(d.role)+"   ·   "+to_string(strategic?delta::ranks(k):formation(k))+" 人",x,392,16,locked?muted:crown::Palette::CrystalCyan);
            if(hot)hint="点选查看猎人兵种详情   ·   "+string(troopDisplayName(k,moeMode))+"   ·   "+d.ability;
            bind(r,[this,k]{focus=k;});
        }
        int k=focus; auto d=troop[k];
        int count=strategic?delta::ranks(k):formation(k);
        bool carried=slot(p.deck,k),locked=!p.troopUnlocked(k);
        g.drawHollowPanel({63,447,844,280},rgb(0x070b14,0.94f),fade(crown::Palette::HairlineSilver,0.65f));
        oval(172,679,86,18,fade(crown::Palette::CrystalCyan,.16f));
        ring(172,679,79,14,fade(crown::Palette::GoldAccent,.72f),1.4f);
        Soldier actor{1,k,0,176,675,1,1,0,0};actor.phase=now*5; actor.pace=.3f; actor.viewDir=0;
        soldier(actor,false,1.86f);
        label(troopDisplayName(k,moeMode),317,486,26,crown::Palette::IvoryText,0);
        label(d.role,moeMode?508.f:466.f,489,16.5f,crown::Palette::CrystalCyan,0);
        if(moeMode&&hasVoice(k)){
            const auto &mv=mandarinVoices[k];
            label(string("♪ ")+mv.charName+" · "+mv.langTag,876,489,14.5f,rgb(0xffb8ca),2);
        }
        g.drawHollowDivider(592,512,272,fade(crown::Palette::GoldAccent,0.55f));
        label(d.ability,318,536,17.5f,crown::Palette::IvoryText,0);
        int atk=strategic?int(delta::squad[k].atk):d.power;
        int hp=strategic?int(delta::squad[k].hp):d.hp;
        label("人数  "+to_string(count)+"      "+(strategic?"全队":"个人")+"生命  "+to_string(hp)+(strategic?"      全队攻击  ":"      攻击  ")+to_string(atk),318,578,18,crown::Palette::IvoryText,0);
        label(strategic?"招募  "+to_string(delta::Match::unitCost(k))+" 金   ·   训练约 "+to_string(int(ceilf(.92f*delta::trainingTime(k,delta::squad[k].trainSec,p.has(3)))))+" 秒":"招募  "+to_string(d.cost)+" 金",318,616,17,crown::Palette::GoldAccent,0);
        label(strategic?(moeMode?"拉旗行军 · 清野练级":"拉动小队旗帜直拖行军 · 清野怪练级"):"横向战线",318,672,15,crown::Palette::SilverMuted,0);
        if(moeMode&&hasVoice(k)){
            Rect vBtn{486,650,144,48};
            g.drawHollowButton(vBtn,"♪ 试听语音",hover(vBtn),true,false,16);
            if(hover(vBtn))hint=string("点击试听 ")+mandarinVoices[k].charName+" ("+mandarinVoices[k].langTag+") 行军/进攻/矿区语音";
            bind(vBtn,[this,k]{
                static int step=0;
                auto order=static_cast<VoiceOrder>(step%3); ++step;
                sound(dispatchSound(k,order));
                msg(string(mandarinVoices[k].charName)+"（"+voiceOrderNames[static_cast<int>(order)]+"）：「"+dispatchLine(k,order)+"」");
            });
        }
        button({642,647,235,55},locked?"通过第 "+to_string(d.unlock)+" 关解锁":carried?"移出编队":"加入编队",[this,k,locked]{
            if(!locked)toggle(p.deck,k,p.deckCap());else msg("通关后可用");
        },locked||carried?mid:gold,-1,18);
        label("随军兵种",982,149,23,gold,0);
        label(to_string(p.deck.size())+" / "+to_string(p.deckCap())+"   ·   矿兵常驻",1520,149,17,paper,2);
        for(int j=0;j<5;j++){
            Rect r{984.f+j*110,181,86,86};
            if(j<int(p.deck.size())){
                int k=p.deck[j];face(k,r);if(hover(r))hint=string(troop[k].name)+" · 点头像移出编队";
                bind(r,[this,k]{toggle(p.deck,k,p.deckCap());});
            }else{plate(r,ink,edge,5);if(j>=p.deckCap())mark(32,r.x+43,224,32,muted,ink);else label("+",r.x+43,224,26,blue);}
        }
        g.drawHollowDivider(1255,294,260,edge);loadout(false,328);
        g.drawHollowDivider(1255,523,260,edge);loadout(true,550);
        label(hint.empty()?(strategic?"点击主城进入研究所。占领并重建太阳古殿，可研发更高等级的武器。":chapter[stage].scout):hint,62,820,19,paper,0);
        button({1174,779,382,81},strategic?"查看战前简报    Enter":"拔营出征    Enter",[this]{if(strategic)enterBriefing();else start();},gold,30,22);
    }

