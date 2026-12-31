    // Contextual actions are bound after the world so clicks never pass through a card.
    void townActions() {
        using namespace delta;
        auto &m = *war;
        int i = cityMenu;
        if (i < 0 || i >= N || chosen || aimSpell >= 0) return;
        auto &t = m.t[i];
        auto &q = city[i];
        float cx = (q.x-camX)*magnify, cy = 78+(q.y-camY)*magnify;
        if (cx < -60 || cx > 1660 || cy < 75 || cy > 970) {cityMenu=-1; retrainId=0; return;}
        bool owned = t.owner == 0, mine = q.kind == GoldMine;
        bool lab=owned && (i==Keep||m.isWonderCity(i));
        if(labOpen && lab){laboratory(cx,cy);return;}
        labOpen=false;
        int worker = 0;
        for (auto &u:m.units) if (u.at == i && m.canReclassMiner(u)) {
            worker = u.id; if (worker == retrainId) break;
        }
        if (retrainId != worker) retrainId = 0;
        vector<int> kinds;
        if (owned && !mine && t.level>=5) {
            if (!retrainId) kinds.push_back(minerKind);
            for (int k:p.deck) kinds.push_back(k);
            int special=m.regionalSpecialKind(i);
            if (special>=0 && std::find(kinds.begin(),kinds.end(),special)==kinds.end()) kinds.push_back(special);
            if (m.canProduceSiegeCart(i)) kinds.push_back(siegeCartKind);
        }
        float w=std::max(lab?426.f:338.f,16.f+80.f*kinds.size()), h=kinds.empty()?104.f:186.f;
        float x=std::clamp(cx-w*.5f,12.f,1588.f-w);
        float top=78+(cityLabel(i).y-camY)*magnify-12-36*cityLabel(i).scale*magnify;
        float y=top-h;
        if(y<84) y=std::min(842-h,cy+std::clamp(94*magnify,62.f,160.f));
        townPanel={x,y,w,h};
        bind(townPanel,[]{});
        plate(townPanel,rgb(0x0c1827,.96f),fade(gold,.86f),8);
        cx=std::clamp(cx,x+14,x+w-14);
        if (y+h<cy) poly(gold,{{cx-9,y+h},{cx+9,y+h},{cx,y+h+8}});
        else poly(gold,{{cx-9,y},{cx+9,y},{cx,y-8}});
        auto chip=[&](Rect r,string s,auto fn,bool on=false){
            g.drawHollowButton(r,s,hover(r),on,false,15);bind(r,fn);
        };
        label(retrainId?"矿兵转职":q.name,x+14,y+21,18,gold,0);
        if(owned) {
            if(lab)chip({x+w-310,y+6,82,30},"研究所",[this]{labOpen=true;retrainId=0;},true);
            if(worker) chip({x+w-222,y+6,84,30},retrainId?"返回征兵":"矿兵转职",[this,worker]{retrainId=retrainId?0:worker;},retrainId!=0);
            chip({x+w-132,y+6,86,30},mine?"改造":"城建",[this,i]{inspect=i;worksOpen=true;g.captureFrostedBackdrop();});
        }
        chip({x+w-37,y+6,30,30},"×",[this]{unpick();});
        if(kinds.empty()){
            string state=mine?(t.depleted()?"矿脉已枯竭":("余矿 "+to_string(t.oreLeft)+" 金")):
                !m.visible(q.x,q.y)?"需要侦察": t.level==0?"废墟 · 矿兵可重建": "城防 "+tier(t.level);
            label(state,x+14,y+68,15,paper,0);
            chip({x+w-153,y+49,140,39},mine?"调派矿兵":owned?"派兵驻守":t.level==0?"派人重建":"派兵进攻",[this,i,mine]{
                auto &m=*war;
                delta::Unit *best=nullptr;
                float bestD=1e8f;
                for(auto &u:m.units) if(u.side==0 && u.livingCount() && !u.fighting && !u.hasBag &&
                    (!mine||u.k==minerKind) && (mine||m.t[i].level==0||u.k!=minerKind)) {
                    float d=range(u.x()-delta::city[i].x,u.y()-delta::city[i].y);
                    if(m.t[i].level==0 && u.k==minerKind) d-=5000;
                    if(!m.isGarrisoned(u) && !u.freeHold) d+=9000;
                    if(d<bestD){bestD=d;best=&u;}
                }
                if(mine && m.t[i].depleted()){msg("矿脉已枯竭，请选择其他矿区");return;}
                if(!best){msg(mine?"先点主城训练矿兵":"没有可调派的小队");return;}
                pick(best->id); sendOrder(i);
            });
            return;
        }
        float step=(w-16)/kinds.size();
        for(int j=0;j<int(kinds.size());++j) {
            int k=kinds[j], cost=retrainId?Match::reclassCost(k):m.trainingPrice(k);
            Rect r{x+11+j*step,y+43,step-6,96};
            bool hot=hover(r), ready=m.cash[0]>=cost && (retrainId || (m.barracks(i) && m.size(0)+m.queuedCount(0)<m.cap(0) && t.queue.size()<5));
            C c=k==minerKind?gold:k==siegeCartKind?red:k==m.regionalSpecialKind(i)?mint:blue;
            float mid=r.x+r.w*.5f;
            plate(r,hot?rgb(0x224059):rgb(0x122438),hot?gold:fade(c,ready?.88f:.36f),5);
            if(moeMode){
                face(k,{mid-23.f,r.y+4.f,46.f,46.f},!ready);
            }else{
                tile({mid-21,r.y+5,42,42},fade(c,ready?1.f:.54f),5);
                mark(emblem(k),mid,r.y+26,39,ink,c);
            }
            label(troopDisplayName(k,moeMode),mid,r.y+59,(k==siegeCartKind||moeMode)?11.5f:15,ready?paper:muted);
            mark(10,mid-16,r.y+80,17,gold,ink);
            label(cost==0?"后付":to_string(cost),mid+9,r.y+80,16,m.cash[0]>=cost?gold:red);
            if(hot) hint=string(retrainId?"原队转职 · 保留队位":"训练约 "+to_string(int(ceilf(m.trainDuration(i,k)/tempo)))+" 秒")+"   "+troop[k].name+" · "+troop[k].ability;
            if(hot && k==minerKind && cost<Match::unitCost(k))hint="暂无矿兵 · 先付 "+to_string(cost)+" 金，其余 "+to_string(Match::unitCost(k)-cost)+" 金从后续交矿中扣除";
            bind(r,[this,i,k]{station=i;tryEnqueue(k);});
        }
        if(retrainId) label("选择新兵种 · 就地转职，不占额外队位",x+w*.5f,y+162,15,mint);
        else if(t.queue.empty()) label(!m.barracks(i)?"受围或补给中断":m.size(0)+m.queuedCount(0)>=m.cap(0)?"编队已满 · 可转职或增建养鸡场":"点击武器训练小队",x+w*.5f,y+162,15,muted);
        else {
            auto &job=t.queue.front();
            float ratio=std::clamp(job.progress/job.total,0.f,1.f);
            label(!m.barracks(i)?"暂停":ratio>=1?"待编":to_string(int(ceilf((job.total-job.progress)/tempo)))+"秒",x+34,y+160,15,gold);
            float bw=w-80-34*t.queue.size();
            box(x+62,y+157,bw,7,ink);box(x+62,y+157,bw*ratio,7,mint);
            for(int j=0;j<int(t.queue.size());++j){
                Rect r{x+w-6-(int(t.queue.size())-j)*34,y+146,30,30};
                int k=t.queue[j].kind;
                tile(r,hover(r)?red:j?mid:blue,4); mark(emblem(k),r.x+15,r.y+15,23,j?paper:ink,blue);
                if(hover(r))hint="点击取消 "+string(troop[k].name)+"，退回 "+to_string(t.queue[j].paid)+" 金";
                bind(r,[this,i,j]{war->cancelQueue(i,j);});
            }
        }
    }

    // Compact Hollow-Knight "Hunter's Journal" Squad Detail Ribbon docked cleanly at bottom-left (never blocks the battlefield!)
    void squadInspector() {
        using namespace delta;
        auto &m=*war;
        auto *u=m.byId(chosen);
        if (!u || u->men.empty() || (drag && range(mx-grabX,my-grabY)>12)) return;
        float x = 16.f, y = 656.f, w = 556.f, h = 186.f;
        memberPanel = {x, y, w, h};
        g.drawHollowPanel(memberPanel, crown::Palette::ObsidianDark, crown::Palette::HairlineBright);
        bind(memberPanel, []{});
        face(u->k, {x + 16, y + 14, 52, 52});
        label(string(troopDisplayName(u->k, moeMode)) + "   ·   " + to_string(u->livingCount()) + " / " + to_string(u->men.size()) + " 人", x + 80, y + 26, 18, crown::Palette::IvoryText, 0);
        string subLine = activity(*u) + "  ·  击败 " + to_string(u->unitKills) + "  ·  研究 +" + to_string(15 * m.labs[0].level[u->k]) + "%";
        if (moeMode && hasVoice(u->k)) subLine += string("  ·  ") + mandarinVoices[u->k].langTag;
        if (!extra.empty()) subLine += "  ·  联选 " + to_string(extra.size() + 1) + " 队";
        label(subLine, x + 80, y + 52, 13.f, moeMode ? rgb(0xffb4c8) : crown::Palette::GoldAccent, 0);
        auto cmd = [&](Rect r, string name, auto fn, bool lit = false) {
            g.drawHollowButton(r, name, hover(r), lit, false, 13); bind(r, fn);
        };
        cmd({x + w - 42, y + 12, 28, 28}, "×", [this]{ unpick(); });
        g.drawHollowDivider(x + w * 0.5f, y + 76, w * 0.45f, fade(crown::Palette::HairlineSilver, 0.55f));

        member = std::clamp(member, 0, int(u->men.size()) - 1);
        for (int i = 0; i < int(u->men.size()); ++i) {
            const auto &a = u->men[i];
            Rect r{x + 16 + 34 * (i % 8), y + 86 + 30 * (i / 8), 30, 26};
            bool sel = (i == member);
            tile(r, sel ? rgb(0x28364a) : a.alive() ? rgb(0x101824) : rgb(0x1b1318), 3);
            g.drawRectOutline(r.x, r.y, r.w, r.h, sel || hover(r) ? crown::Palette::GoldAccent : fade(crown::Palette::HairlineSilver, 0.35f), sel ? 1.3f : 0.8f);
            label((i < 9 ? "0" : string("")) + to_string(i + 1), r.x + 15, r.y + 11, 11.5f, sel ? gold : a.alive() ? crown::Palette::IvoryText : muted);
            if (a.alive()) {
                box(r.x + 4, r.y + 20, 22, 2.5f, ink);
                box(r.x + 4, r.y + 20, 22 * std::clamp(a.hp / a.maxhp, 0.f, 1.f), 2.5f, a.hp < a.maxhp * .3f ? red : mint);
            }
            if (a.rank) star(r.x + 25, r.y + 5, 3.5f, gold);
            bind(r, [this, i]{ member = i; });
        }
        const auto &a = u->men[member];
        float tx = x + 302;
        label("第 " + to_string(member + 1) + " 号 · " + Man::rankTitle(a.rank), tx, y + 96, 14.5f, crown::Palette::GoldAccent, 0);
        label("生命 " + (a.alive() ? to_string(int(ceilf(a.hp))) + "/" + to_string(int(ceilf(a.maxhp))) : string("阵亡")), tx, y + 118, 13, crown::Palette::IvoryText, 0);
        if (u->k == minerKind) {
            label("交矿 " + to_string(a.trips) + " 趟 · " + to_string(a.delivered) + " 金", tx, y + 138, 13, gold, 0);
        } else {
            label("击败 " + to_string(a.kills) + "  ·  命中 " + to_string(a.hits) + "/" + to_string(a.attacks) + "  ·  经验 " + to_string(a.exp), tx, y + 138, 12.5f, crown::Palette::SilverMuted, 0);
        }
        cmd({x + 16, y + 148, 92, 28}, "回防  X", [this]{ warKey('X'); });
        cmd({x + 116, y + 148, 98, 28}, m.leader == chosen ? "退出亲征" : "亲征  F", [this]{ warKey('F'); }, m.leader == chosen);
        if (m.canReclassMiner(*u)) cmd({x + 222, y + 148, 86, 28}, "转职", [this, i = u->at, id = u->id]{
            unpick(); inspect = station = cityMenu = i; retrainId = id; tracking = 0;
        }, true);
        else cmd({x + 222, y + 148, 86, 28}, tracking == chosen ? "停跟" : "跟随", [this]{
            if (tracking == chosen) tracking = 0; else { tracking = chosen; focusCamera(1.35f); }
        });
        if (moeMode && hasVoice(u->k)) {
            // Audition directly, even when the simulation is paused for planning.
            for (int i = 0; i < 3; ++i) {
                auto order = static_cast<VoiceOrder>(i);
                Rect r{x + 315 + i * 76.f, y + 148, 71, 28};
                cmd(r, string("♪ ") + voiceOrderNames[i], [this, k = u->k, order] {
                    sound(dispatchSound(k, order));
                    msg(dispatchLine(k, order));
                }, true);
                if (hover(r)) hint = string("试听 ") + mandarinVoices[u->k].charName + " (" + mandarinVoices[u->k].langTag + ")  ·  " + dispatchLine(u->k, order);
            }
        } else {
            label("直接拖动小队旗帜至任意目标行军", x + 542, y + 162, 12, crown::Palette::SilverMuted, 2);
        }
    }




    void laboratory(float cx,float cy){
        using namespace delta;
        auto &m=*war;auto &l=m.labs[0];
        vector<int> ks=p.deck;
        for(int i=0;i<N;i++){
            int k=m.regionalSpecialKind(i);
            if(k>=0 && std::find(ks.begin(),ks.end(),k)==ks.end())ks.push_back(k);
        }
        if(m.canProduceSiegeCart(Keep))ks.push_back(siegeCartKind);
        float h=211+91*((ks.size()+3)/4);
        float x=std::clamp(cx+114,16.f,1018.f), y=std::clamp(cy-h*.63f,88.f,840-h);
        if(cx>950)x=std::max(16.f,cx-672);
        townPanel={x,y,562,h};
        bind(townPanel,[]{});
        plate(townPanel,rgb(0x0a1727,.98f),gold,8);
        uiEmblem(3,{x+14,y+7,58,58});
        label("军械研究所",x+83,y+27,24,gold,0);
        label(m.hasWonder()?(m.hasTemple(0)?"古殿已接通  ·  最高四级":"主城研究  ·  最高二级"):(m.ceiling(0)>=4?"主城 IV 阶  ·  已开放四级":"主城研究  ·  升至 IV 阶开放四级"),x+83,y+55,16,mint,0);
        button({x+437,y+16,106,42},"返回征兵",[this]{labOpen=false;},mid,-1,16);
        for(int j=0;j<int(ks.size());j++){
            int k=ks[j],lv=l.level[k],cost=researchCost(lv);
            Rect r{x+16+133*(j%4),y+78+91*(j/4),126,83};
            bool active=l.kind==k,cap=lv>=m.ceiling(0);
            plate(r,active?rgb(0x18445c):rgb(0x11253a),hover(r)||active?gold:edge,5);
            face(k,{r.x+4,r.y+5,46,46});
            label(troopDisplayName(k,moeMode),r.x+86,r.y+17,moeMode?12.5f:15,paper);
            for(int n=0;n<4;n++)g.drawDiamond(r.x+62+n*15,r.y+38,5,n<lv?gold:ink,n<m.ceiling(0)?gold:edge,1);
            label(active?"研究中":cap?(lv==4?"已满级":(m.hasWonder()?"需古殿":"需主城IV阶")):to_string(cost)+" 金 · "+to_string(researchSeconds(lv))+"秒",r.x+63,r.y+65,15,cap?muted:active?mint:gold);
            if(hover(r))hint=string(troop[k].name)+"  ·  当前攻击 +"+to_string(15*lv)+"%"+(lv<4?"   下一级 +"+to_string(15*(lv+1))+"%":"");
            bind(r,[this,k]{
                auto &m=*war;auto &l=m.labs[0];
                if(l.kind>=0){msg("研究所正在工作，请先完成或取消当前项目");return;}
                if(l.level[k]>=m.ceiling(0)){msg(l.level[k]>=4?"已达到最高等级":(m.hasWonder()?"占领太阳古殿并重建至 I 阶，才能继续研究":"将青帆主城升至 IV 阶即可解锁三、四级研究"));return;}
                if(!m.research(k)){msg("研究需要足够黄金，主城受围时无法开工");return;}
                marching=true;sound("hammer_build");
            });
        }
        float bottom=y+h;
        g.drawHollowDivider(x+281,bottom-122,250,fade(gold,.57f));
        if(l.kind>=0){
            float ratio=l.progress/l.duration;
            label(string(troop[l.kind].name)+"  "+to_string(l.level[l.kind]+1)+" 级   "+(m.researching(0)?to_string(int(ceilf((l.duration-l.progress)/tempo)))+" 秒":!m.safe(Keep,0)?"主城受围，暂停":"夺回古殿后继续"),x+20,bottom-94,18,mint,0);
            box(x+20,bottom-75,382,9,mid);box(x+20,bottom-75,382*ratio,9,mint);
            button({x+430,bottom-108,112,44},"取消退款",[this]{war->cancelStudy();},mid,-1,15);
        }else{
            label("每级攻击 +15%    ·    已部署与新训练的同类小队同时生效",x+18,bottom-90,17,paper,0);
        }
        label(m.hasWonder()?"研究仅限本局。重建太阳古殿可研究三级和四级。":"研究仅限本局。本关无奇观，主城升至 IV 阶即可开放三级和四级。",x+18,bottom-35,17,gold,0);
    }

    void bridgeActions(){
        using namespace delta;
        if(chosen || aimSpell>=0 || cityMenu>=0)return;
        auto &m=*war;
        for(int i=0;i<spanCount;i++){
            auto &b=m.bridges[i];auto c=b.center;
            if(!m.routeExists(spans[i].a,spans[i].b) || (!m.access(i,0)&&!m.isExplored(c.x,c.y)))continue;
            float x=(c.x-camX)*magnify,y=78+(c.y-camY)*magnify;
            if(x<0||x>1600||y<88||y>832)continue;
            Rect hit{x-54,y-20,108,40};
            if(hover(hit)||!b.intact||b.work>0||bridgeMenu==i){
                plate({x-51,y-15,102,30},rgb(0x101b29,.94f),hover(hit)?gold:b.intact?mint:red,5);
                label(b.work>0?(b.intact?"拆除 ":"修建 ")+to_string(int(ceilf(b.work/tempo)))+"秒":string(bridgeNames[i])+(b.intact?"":" · 断"),x,y,15,b.intact?paper:gold);
            }
            if(hover(hit))hint=string(bridgeNames[i])+" · 点击修桥或拆桥，断桥会同时切断双方补给";
            bind(hit,[this,i]{bridgeMenu=bridgeMenu==i?-1:i;tracking=0;camVelX=camVelY=0;});
        }
        if(bridgeMenu<0)return;
        int i=bridgeMenu;auto &b=m.bridges[i];
        float x=std::clamp((b.center.x-camX)*magnify-170,10.f,1250.f),y=78+(b.center.y-camY)*magnify;
        y=y<660?y+35:y-177;
        plate({x,y,336,137},rgb(0x0b1726,.98f),gold,7);bind({x,y,336,137},[]{});
        label(bridgeNames[i],x+18,y+25,21,paper,0);
        label(b.intact?"可以通行":"补给中断",x+310,y+25,17,b.intact?mint:red,2);
        bool access=m.access(i,0);
        label(!access?"先占领任一桥头据点或派兵抵近":b.intact?"断桥后，双方须绕行其他渡口":"修复后，双方均可过河",x+18,y+56,16,muted,0);
        button({x+14,y+80,228,42},b.work>0?"施工中  "+to_string(int(ceilf(b.work/tempo)))+" 秒":b.lock>0?"冷却  "+to_string(int(ceilf(b.lock/tempo)))+" 秒":b.intact?"炸桥   30 金 · 5 秒":"修桥   20 金 · 14 秒",[this,i]{
            if(war->bridgeWork(i)){marching=true;sound("hammer_build");}
            else msg(!war->access(i,0)?"需要控制一侧据点或让部队靠近":"请检查黄金和施工冷却");
        },access&&b.work<=0&&b.lock<=0?gold:mid,5,16);
        button({x+250,y+80,72,42},"收起",[this]{bridgeMenu=-1;},mid,-1,16);
    }





