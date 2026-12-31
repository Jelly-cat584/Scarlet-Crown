    // Refined V4 Hollow-Obsidian Battlefield HUD: Top multi-faction strip, production queue & miner troop cards, always-on minimap.
    int hoverUnit = 0;
    void pointAtCard() { hoverUnit = 0; }
    void focusCamera(float factor) {
        auto *u = war->byId(chosen);
        Pt pt = u ? unitPoint(*u) : Pt{worldX(800), worldY(380)};
        if (factor <= MIN_ZOOM + 0.02f) {
            tracking = 0;
            magnify = targetMagnify = MIN_ZOOM;
            camX = 0; camY = delta::WORLD_TOP;
            boundCamera();
            return;
        }
        if (!u && magnify <= MIN_ZOOM + 0.05f) pt = {delta::city[inspect].x, delta::city[inspect].y};
        magnify = targetMagnify = std::clamp(factor, MIN_ZOOM, MAX_ZOOM);
        camX = pt.x - 800.f / magnify;
        camY = pt.y - 387.f / magnify;
        boundCamera();
    }

    // V14 ICON-FIRST, VISUAL-DRIVEN, UNCLUTTERED BATTLEFIELD TOP BAR!
    // Resource bars (Gold / Magic Crystal Capacity / Provisions Supply) + Sculpted Faction Crests & Territory Gauge!
    // Redundant Speed / Tactical Pause / Menu text buttons tucked cleanly inside Spacebar/Esc Pause Sanctuary!
    void commandBar() {
        using namespace delta;
        auto &m = *war;
        // Sleek floating obsidian-glass top header strip
        g.fillGradV(0, 0, 1600, 74, rgb(0x0b1220, 0.94f), rgb(0x060b14, 0.90f));
        box(0, 73, 1600, 1.5f, fade(crown::Palette::GoldAccent, 0.78f));
        g.fillGradV(0, 74, 1600, 14, fade(ink, .44f), fade(ink, 0));

        // 1. LEFT: ICON + VISUAL GAUGE RESOURCE BARS (黄金 / 魔法水晶储量 / 粮草编队上限)
        // Gold Treasure Bar
        Rect rGold{16, 12, 162, 50};
        plate(rGold, rgb(0x111722, 0.92f), fade(gold, 0.62f), 5);
        mark(10, 40, 37, 28, gold, ink);
        label(to_string(m.cash[0]), 64, 29, 20, gold, 0);
        float gPct = std::clamp(m.cash[0] / 400.f, 0.f, 1.f);
        box(64, 46, 102, 6, rgb(0x1b2230));
        box(64, 46, 102 * gPct, 6, gold);
        label("+"+to_string(m.taxYield(0)),160,29,15,mint,2);
        if (hover(rGold)) hint="每 12 秒收取 "+to_string(m.taxYield(0))+" 金 · 主城 2 金，其他建成城镇各 1 金 · 矿车单独结算";

        // Magic Crystal Storage Capacity Gauge (segmented violet crystal bar!)
        int cNow = m.crystal[0], cCap = m.crystalCap(0);
        Rect rCrys{188, 12, 174, 50};
        plate(rCrys, rgb(0x131124, 0.92f), fade(violet, 0.66f), 5);
        uiEmblem(4, {194, 18, 38, 38});
        label(to_string(cNow) + " / " + to_string(cCap), 240, 29, 17, violet, 0);
        int segs = std::min(10, cCap);
        float segW = 108.f / std::max(1, segs);
        for (int i = 0; i < segs; ++i) {
            bool lit = (i * cCap < cNow * segs);
            box(240 + i * segW, 46, std::max(2.f, segW - 2.f), 6, lit ? violet : rgb(0x221b38));
        }
        if (hover(rCrys)) hint = "魔法水晶储量 " + to_string(cNow) + "/" + to_string(cCap) + " · 建【魔法水晶塔】产水晶并扩容 +4";

        // Provisions / Army Supply Gauge (粮草 & 小队名额条: 主城4 + 子城1 + 养鸡场2!)
        int uNow = m.size(0) + m.queuedCount(0), uCap = m.cap(0);
        Rect rSup{372, 12, 168, 50};
        plate(rSup, rgb(0x0f1a1c, 0.92f), fade(mint, 0.62f), 5);
        terrainIcon(7, {378, 18, 38, 38});
        label(to_string(uNow) + " / " + to_string(uCap), 424, 29, 18, uNow >= uCap ? gold : mint, 0);
        float sPct = std::clamp(float(uNow) / std::max(1, uCap), 0.f, 1.f);
        box(424, 46, 102, 6, rgb(0x182628));
        box(424, 46, 102 * sPct, 6, uNow >= uCap ? gold : mint);
        if (hover(rSup)) hint = "军需小队上限 " + to_string(uNow) + "/" + to_string(uCap) + "（主城4 + 每子城1 + 养鸡场+2）";

        // Optional Radiant Dragon Soul Blessing Emblem when Fire Dragon BOSS has been slain!
        if(m.labs[0].kind>=0){
            auto &l=m.labs[0];Rect r{549,11,50,52};face(l.kind,{553,12,42,42});box(551,57,46,5,edge);box(551,57,46*l.progress/l.duration,5,m.researching(0)?mint:red);
            if(hover(r))hint=string(troop[l.kind].name)+(m.researching(0)?" · 研究中":" · 研究暂停")+"，点击查看";
            bind(r,[this]{unpick();inspect=station=cityMenu=Keep;focusCamera(1.f);labOpen=true;});
        }else if (m.dragonBlessing[0]) {
            Rect rDrg{548, 14, 46, 46};
            oval(571, 37, 23, 23, rgb(0x2c140a));
            ring(571, 37, 23, 23, gold, 1.8f);
            uiEmblem(7, {552, 18, 38, 38});
            if (hover(rDrg)) hint = "【龙魂祝福】已激活：全军攻击力 +20% · 生命上限 +20%！";
        }

        // 2. CENTER: HERALDIC FACTION CRESTS + TERRITORY DOMINANCE BAR (图片为主导，文字放小！)
        float stripX = 610.f, stripW = 808.f;
        plate({stripX, 10, stripW, 54}, rgb(0x0a111d, 0.90f), fade(gold, 0.45f), 6);

        // Visual multi-faction territory tug-of-war bar along bottom of crest strip
        float barX = stripX + 14.f, barW = stripW - 28.f, curX = barX;
        int totalOwned = 0;
        for (int s = 0; s < m.numFactions; ++s) totalOwned += m.ownedCities(s);
        box(barX, 55, barW, 4, rgb(0x1c2534));
        if (totalOwned > 0) {
            for (int s = 0; s < m.numFactions; ++s) {
                float w = barW * (float(m.ownedCities(s)) / float(totalOwned));
                if (w > 0.5f) { box(curX, 55, w, 4, rgb(factions[s].colorHex)); curX += w; }
            }
        }

        float slotW = (stripW - 20.f) / m.numFactions;
        for (int s = 0; s < m.numFactions; ++s) {
            bool alive = m.factionAlive(s);
            C fc = rgb(factions[s].colorHex);
            float sx = stripX + 10.f + s * slotW;
            Rect fHit{sx, 12, slotW - 4, 42};
            // Sculpted Heraldic Crest Medallion (Blue Winged Lion Shield for Player, Crimson Horned Helm for Enemies!)
            oval(sx + 24, 33, 19, 19, alive ? rgb(0x0d1726) : rgb(0x141216));
            ring(sx + 24, 33, 19, 19, alive ? fc : edge, 1.5f);
            terrainIcon(s == 0 ? 5 : 6, {sx + 7, 16, 34, 34}, alive ? (s >= 2 ? fc : rgb(0xffffff)) : rgb(0x666d78));
            // Compact miniature pips for cities & squads + small unobtrusive faction caption
            string fLabel = (m.tutorial && s == 1) ? "荒原斥候" : stageFactionName(stage, s);
            label(fLabel, sx + 48, 24, 12, alive ? muted : red, 0);
            if (alive) {
                int cities = m.ownedCities(s), squads = m.size(s);
                mark(49, sx + 55, 40, 13, fc, ink);
                label(to_string(cities), sx + 66, 40, 14, paper, 0);
                mark(0, sx + 96, 40, 13, gold, ink);
                label(to_string(squads), sx + 107, 40, 14, gold, 0);
            } else {
                label("覆灭", sx + 48, 40, 12, red, 0);
            }
            if (hover(fHit)) hint = string(stageFactionName(stage, s)) + " · 点击镜头跳转至其母城";
            bind(fHit, [this, s] {
                tracking = 0;
                magnify = targetMagnify = std::max(magnify, 1.0f);
                camX = delta::city[war->home(s)].x - 800.f / magnify;
                camY = delta::city[war->home(s)].y - 387.f / magnify;
                boundCamera();
            });
        }

        // 3. FAR-RIGHT: ULTRA-CLEAN SINGLE COMPACT PAUSE / CLOCK PILL (Speed & Settings cleanly tucked inside Space/Esc Pause!)
        int tt = int(m.clock), ss = tt % 60;
        static constexpr const char *spdChip[] = {"×0.5", "×1", "×1.5", "×2"};
        Rect rPause{1432, 13, 152, 48};
        bool pHot = hover(rPause);
        plate(rPause, pHot ? rgb(0x282114) : rgb(0x0c1320, 0.94f), pHot ? gold : fade(gold, 0.58f), 6);
        mark(35, 1456, 37, 20, pHot ? gold : paper, ink);
        label(to_string(tt / 60) + ":" + (ss < 10 ? "0" : "") + to_string(ss), 1502, 28, 16, paper);
        label(string("Space · ") + spdChip[std::clamp(speed, 0, 3)], 1506, 47, 11, pHot ? gold : muted);
        if (hover(rPause)) hint = "按 Space 空格键 或 Esc 打开高阶暂停与设置（调速 / 音量 / 全屏）";
        bind(rPause, [this] { g.captureFrostedBackdrop(); paused = true; });
    }

    string activity(const delta::Unit &u) const {
        if (u.stun > 0) return "眩晕";
        if (u.fighting) return u.defending ? "守城交战" : "道路交战";
        if (war->storm(u)) return "火把攻城";
        if(u.shift)return u.rendezvous>=0?"回城集合":"分头采运";
        if (u.k == minerKind && u.mState == delta::MinerDigging) return "进洞挖矿";
        if (u.k == minerKind && u.mState == delta::MinerCartHome) return "推车回城";
        if (u.k == minerKind && u.mState == delta::MinerToMine) return "前往金矿";
        if (u.k == minerKind) return "待命";
        if (u.prey) return "追击";
        if (u.freeMove) return u.freeHold ? "原地驻守" : "自由行军";
        if (u.posted) return "设卡";
        if (u.post.valid()) return "拦截";
        if (u.road >= 0 || u.goal != u.at) return "行军";
        if (war->t[u.at].owner < 0 && war->t[u.at].rebuilding) return "重建";
        if (war->t[u.at].owner < 0) return "占领";
        if (u.hp < war->health(u) * 0.96f) return "养伤中";
        return u.vetRank >= 3 ? "黄金精锐" : "驻守";
    }

#include "context.inc"
    void tacticalMap() {
        using namespace delta;
        auto &m = *war;
        constexpr Rect area{1378, 741, 208, 98};
        constexpr float pad = 6.f;
        float spanW = std::max(400.f, m.mapMaxX - m.mapMinX);
        float spanH = std::max(300.f, m.mapMaxY - m.mapMinY);
        float sx = (area.w - pad * 2) / spanW;
        float sy = (area.h - pad * 2) / spanH;
        auto mxp = [&](float wx) { return area.x + pad + (wx - m.mapMinX) * sx; };
        auto myp = [&](float wy) { return area.y + pad + (wy - m.mapMinY) * sy; };

        g.drawHollowPanel(area, rgb(0x0a101b, 0.94f), hover(area) ? crown::Palette::GoldAccent : crown::Palette::HairlineSilver);
        for (auto &st : m.exploredStamps) {
            if (st.x < m.mapMinX || st.x > m.mapMaxX || st.y < m.mapMinY || st.y > m.mapMaxY) continue;
            oval(mxp(st.x), myp(st.y), st.r * sx, st.r * sy, rgb(0x1f2f44, .75f));
        }
        for (auto [a, b] : roads) if (m.open(a, b)) {
            bool friendly = m.linked(a, 0) && m.linked(b, 0) && !m.blocked(a, b, 0);
            auto last=centerLine(a,b,0);
            for(int n=1;n<=8;n++){
                auto q=centerLine(a,b,n/8.f);
                line(mxp(last.x),myp(last.y),mxp(q.x),myp(q.y),friendly?blue:fade(paper,.28f),1.4f);
                last=q;
            }
        }
        for(int bi=0;bi<spanCount;++bi){
            if(!m.routeExists(spans[bi].a,spans[bi].b))continue;
            auto &b=m.bridges[bi];
            float x=mxp(b.center.x),y=myp(b.center.y);
            if(b.intact)line(x-3,y,x+3,y,gold,2);
            else {line(x-2,y-2,x+2,y+2,red,2);line(x+2,y-2,x-2,y+2,red,2);}
        }
        // Highlight Wild Monster & Treasure Lairs on minimap!
        for (auto &wc : m.wilds) if (wc.alive) {
            float X = mxp(wc.x), Y = myp(wc.y);
            g.drawDiamond(X, Y, 3.5f, gold, ink, 0.8f);
        }
        for (int i = 0; i < N; i++) {
            if (!m.activeCity[i]) continue;
            float X = mxp(city[i].x), Y = myp(city[i].y);
            bool vis = m.visible(city[i].x, city[i].y) || m.t[i].owner == 0;
            C team = (!vis || m.t[i].owner < 0) ? (city[i].kind == GoldMine ? fade(gold, .65f) : fade(paper, .55f))
                                                : rgb(factions[std::clamp(m.t[i].owner, 0, 4)].colorHex);
            float r = m.isMother(i) ? 4.8f : city[i].kind == GoldMine ? 3.2f : 3.6f;
            box(X - r - 1, Y - r - 1, r * 2 + 2, r * 2 + 2, ink);
            box(X - r, Y - r, 2 * r, 2 * r, team);
            if (m.t[i].disputed && vis) ring(X, Y, 6 + 2 * sinf(now * 7), 6 + 2 * sinf(now * 7), gold, 1.3f);
        }
        for (auto &u : m.units) if (u.side == 0 || m.visible(u.x(), u.y())) {
            C tag = (u.side == 0 && (selected(u.id) || tracking == u.id)) ? gold : rgb(factions[std::clamp(u.side, 0, 4)].colorHex);
            float X = mxp(u.x()), Y = myp(u.y());
            oval(X, Y, 3.0f, 3.0f, ink); oval(X, Y, 2.2f, 2.2f, tag);
            if (u.fighting) ring(X, Y, 5 + 2 * sinf(now * 6), 5 + 2 * sinf(now * 6), gold, 1.1f);
        }
        float l = mxp(camX), t = myp(camY), w = (1600.f / magnify) * sx, h = (774.f / magnify) * sy;
        box(l, t, w, h, fade(paper, .08f));
        g.drawRectOutline(l, t, w, h, fade(crown::Palette::IvoryText, .82f), 1.2f);

        if (hover(area)) hint = "战略小地图 · 金色菱形为野怪秘宝巢穴 · 点击快速跳转视角";
        bind(area, [this, area, pad, sx, sy] {
            tracking = 0;
            float wx = war->mapMinX + (mx - area.x - pad) / sx;
            float wy = war->mapMinY + (my - area.y - pad) / sy;
            camX = wx - 800.f / magnify;
            camY = wy - 387.f / magnify;
            boundCamera();
        });
    }

    void warHud() {
        using namespace delta;
        auto &m=*war;
        commandBar();
        if(!drag && !chosen && cityMenu<0 && aimSpell<0)tacticalMap();
        box(0,852,1600,48,rgb(0x081322,.98f));
        box(0,852,1600,1.5f,fade(gold,.75f));
        for(int j=0;j<int(p.magic.size());++j){
            int k=p.magic[j], cost=spellCrystalCost[k];
            Rect r{1285.f+153*j,858,145,36};
            bool ready=m.cool[k]<=0&&m.crystal[0]>=cost;
            plate(r,rgb(0x19172f),hover(r)||aimSpell==k?gold:ready?violet:edge,5);
            mark(20+k,r.x+20,876,26,ready?violet:muted,ink);
            label(string(j?"E  ":"Q  ")+spells[k].name,r.x+39,876,15,ready?paper:muted,0);
            label(m.cool[k]>0?to_string(int(ceilf(m.cool[k]/tempo)))+"s":to_string(cost)+"晶",r.x+136,876,14,violet,2);
            if(hover(r))hint=string(spells[k].desc)+" · 改建水晶塔获取水晶";
            bind(r,[this,j]{warKey(j?'E':'Q');});
        }
        for(int j=0;j<3;++j){
            Rect r{1076.f+65*j,858,60,36};
            g.drawHollowButton(r,j==0?"−":j==2?"+":tracking?"停跟":to_string(int(roundf(magnify*100)))+"%",hover(r),false,false,15);
            bind(r,[this,j]{if(j==1&&tracking)tracking=0;else focusCamera(j==0?magnify/1.25f:j==2?magnify*1.25f:MIN_ZOOM);});
        }
        bridgeActions();townActions(); squadInspector();
        bool warning=alertTime>0&&!paused&&!worksOpen;
        string help=warning?alert:aimSpell>=0?"点击视野内目标施法 · 右键取消":
            !hint.empty()?hint:now-pingTime<2.4f?commandText:
            m.leader?"亲征中 · WASD 行军，按 F 结束亲征":
            chosen?"普通兵走主路 · 斥候与矿兵可越野 · 点城驻扎，右键取消":
            cityMenu>=0?"点击空地收起 · 生产和战斗会同时进行":
            !marching?"点击左下方的青帆主城，训练矿兵，再把矿兵拖到西岭金矿":
            m.ttl>0?m.event:!m.worldLog.empty()?m.worldLog.front():"拖动地图 · 滚轮缩放 · 空格暂停";
        mark(warning?35:chosen?30:36,30,876,24,gold,ink);
        label(help,54,876,17,warning?gold:paper,0);
    }
    void warField() {
        using namespace delta;
        auto &m = *war;
        pointAtCard();
        push(-camX * magnify, 78.f - camY * magnify, magnify);
        fieldRoads();
        for (int i = 0; i < N; i++) if (m.activeCity[i]) cityArt(i);
        drawWildCamps();
        if (tutorialRun && war && war->tutorial) tutorialWorldGuides();
        formations();
        posts();
        fogOverlay();
        if (now - pingTime < .82f) {
            float t = (now - pingTime) / .82f;
            for (int i = 0; i < 2; i++) {
                float w = 22 + i * 16 + t * 88;
                ring(pingX, pingY, w, w * .54f, fade(ink, 1 - t), 5);
                ring(pingX, pingY, w, w * .54f, fade(gold, 1 - t), 3);
            }
        }
        for (int i = 0; i < N; i++) if (m.activeCity[i]) cityCaption(i);
        squadLabels();
        for (auto &f : m.effects) battlefieldEffect(f);
        drawGoldPops();
        if (aimSpell >= 0 && my > 79 && my < 852) {
            auto [x, y] = spellPoint();
            C a = m.visible(x, y) ? mint : red;
            oval(x, y, 185, 185, fade(a, .18f));
            ring(x, y, 185, 185, a, 3);
            ring(x, y, 18, 18, a, 3);
            mark(20 + aimSpell, x, y, 26, a, ink);
        }
        pop();
        warHud();
        if (worksOpen) worksPanel();
        if (tutorialRun && war && war->tutorial) tutorialOverlay();
    }








