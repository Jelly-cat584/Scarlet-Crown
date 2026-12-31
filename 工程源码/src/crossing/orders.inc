    int annexSlotSel = 0;

    void construct(delta::Works kind) {
        using namespace delta;
        auto &m = *war;
        if (m.t[inspect].works == kind) { msg("当前已是" + string(worksName[kind])); return; }
        if (!m.safe(inspect, 0) || !m.linked(inspect, 0)) { msg("需先击退敌军并连通补给线"); return; }
        if (city[inspect].kind != GoldMine && m.t[inspect].level < 5) { msg("需先重建至 I 阶"); return; }
        if (!m.build(inspect, 0, kind)) { msg("黄金不足（需 " + to_string(m.price(kind)) + " 金）"); return; }
        string tag = (city[inspect].kind == GoldMine && kind == CrystalTower) ? "矿区冶炼坊" : worksName[kind];
        m.logEvent(string(city[inspect].name) + " 已改造为【" + tag + "】");
        if (m.barracks(inspect, 0)) station = inspect;
        else if (!m.barracks(station, 0)) station = m.nextCamp(station, 0);
        marching = true; sound("hammer_build");
    }

    void upgradeCity(int i) {
        using namespace delta;
        auto &m = *war;
        auto &t = m.t[i];
        if (city[i].kind == GoldMine) { msg("金矿据点不可升级城防"); return; }
        if (t.owner != 0) { msg("只能升级我方城堡"); return; }
        if (t.level < 5) { msg("请先派矿兵驻守重建至 I 阶"); return; }
        if (t.upgrading) { msg("扩建施工中"); return; }
        int capLv = m.maxAllowedLevel(i, 0);
        if (t.level >= capLv) {
            msg(i == Keep ? "原母城已达最高 V 阶！" : "此据点已达战略上限 " + tier(capLv));
            return;
        }
        int cost = m.upgradeCost(i);
        if (!m.startUpgrade(i, 0)) { msg("黄金不足或补给中断（需 " + to_string(cost) + " 金）"); return; }
        marching = true; worksOpen = false; sound("hammer_build");
    }

    static int annexIconIndex(delta::Annex a) {
        using namespace delta;
        switch (a) {
        case PoultryFarm:   return 0;
        case WaterMill:     return 1;
        case CannonFoundry: return 2;
        case Quarry:        return 3;
        case Stables:       return 4;
        default:            return 0;
        }
    }

    // V14 ULTRA-CLEAN, REFRESHING, ICON-FIRST FLOATING CASTLE CARD!
    // Zero giant messy spreadsheets! Compact frosted-glass floating sanctuary:
    //  1) Compact Level Bar + 1-click Upgrade   2) 3 Crisp Remodel Icon Cards   3) 2-3 Terrain-Specific Local Buildings (1-click!)
    void worksPanel() {
        using namespace delta;
        auto &m = *war;
        auto &t = m.t[inspect];
        auto &q = city[inspect];
        actions.clear();

        // Live Gaussian-blurred Frosted-Glass Battlefield Backdrop behind floating castle drawer!
        if (!g.hasFrostedBackdrop()) g.captureFrostedBackdrop();
        g.drawFrostedBackdrop({0.64f, 0.72f, 0.84f, 1.0f});
        g.fillGradV(0, 0, 1600, 900, rgb(0x050912, 0.42f), rgb(0x04070e, 0.62f));
        bind({0, 0, 1600, 900}, [this] { worksOpen = false; });

        bool isMine = (q.kind == GoldMine);
        auto localAnnexes = allowedAnnexesForCity(inspect);
        float ph = isMine ? 390.f : 562.f;
        float py = (900.f - ph) * 0.5f;
        Rect panel{420, py, 760, ph};
        g.drawHollowPanel(panel, rgb(0x0a111e, 0.94f), crown::Palette::GoldAccent);
        bind(panel, [] {});

        // --- CLEAN HEADER (Icon + Name + Terrain Pill + Gold/Crystal + Close) ---
        if (m.isMother(inspect)) castleTierArt(std::clamp((t.level - 5) / 5, 0, 4), {444, py + 16, 56, 52});
        else uiEmblem(isMine ? 5 : 4, {446, py + 16, 50, 50});
        label(q.name, 512, py + 32, 26, paper, 0);
        tile({512, py + 50, 96, 22}, rgb(0x142234), 4);
        label(cityTerrainLabel(inspect), 560, py + 61, 12, blue);
        if (!isMine) {
            label(tier(t.level) + " / " + tier(m.maxAllowedLevel(inspect, 0)), 622, py + 61, 14, gold, 0);
        } else {
            label(t.depleted() ? "矿脉已采尽" : ("余矿 " + to_string(t.oreLeft) + "/" + to_string(t.oreMax)), 622, py + 61, 14, t.depleted() ? red : gold, 0);
        }

        // Compact Gold & Crystal chips + Close X
        mark(10, 944, py + 42, 24, gold, ink);
        label(to_string(m.cash[0]), 966, py + 42, 18, gold, 0);
        uiEmblem(4, {1024, py + 28, 28, 28});
        label(to_string(m.crystal[0]) + "/" + to_string(m.crystalCap(0)), 1058, py + 42, 16, violet, 0);
        Rect closeR{1122, py + 22, 38, 38};
        g.drawHollowButton(closeR, "×", hover(closeR), false, false, 20);
        bind(closeR, [this] { worksOpen = false; });
        g.drawHollowDivider(800, py + 84, 336, fade(crown::Palette::GoldAccent, 0.72f));

        bool connected = m.safe(inspect, 0) && m.linked(inspect, 0);
        float cy = py + 102.f;

        // --- ROW 1: ULTRA-CLEAN 1-CLICK UPGRADE BAR (NO CLUTTERED 5-BOX SPREADSHEET!) ---
        if (!isMine) {
            int capLv = m.maxAllowedLevel(inspect, 0);
            int nextLv = std::min(capLv, t.level + 5);
            Rect upStrip{452, cy, 696, 62};
            plate(upStrip, rgb(0x0f1828, 0.92f), fade(gold, 0.60f), 6);

            // Clean 5-pip level progress dots
            int maxPips = capLv / 5;
            int curPips = t.level / 5;
            for (int p = 0; p < 5; ++p) {
                float px = 482.f + p * 34.f;
                bool done = (p < curPips);
                bool avail = (p < maxPips);
                g.drawDiamond(px, cy + 31, done ? 8.f : 6.f,
                              done ? gold : avail ? rgb(0x1b2b40) : rgb(0x14161c),
                              done ? paper : avail ? fade(gold, 0.55f) : rgb(0x3a404c), 1.3f);
            }
            label("城头减伤 " + to_string(int(m.defenseReduction(inspect) * 100)) + "%", 662, cy + 31, 14, mint, 0);

            if (m.barracks(inspect, 0) && station != inspect) {
                Rect stB{760, cy + 12, 114, 38};
                g.drawHollowButton(stB, "设为出兵城", hover(stB), false, false, 14);
                bind(stB, [this] { station = inspect; worksOpen = false; });
            }

            Rect uBtn{886, cy + 10, 246, 42};
            bool canUp = connected && t.level >= 5 && !t.upgrading && t.level < capLv && m.cash[0] >= m.upgradeCost(inspect);
            string uTxt = t.upgrading ? ("施工 " + to_string(int(100 * t.upgradeProg / std::max(0.1f, t.upgradeTotal))) + "%")
                        : t.level >= capLv ? ("已达上限 " + tier(capLv))
                        : ("升至 " + tier(nextLv) + " · " + to_string(m.upgradeCost(inspect)) + "金");
            g.drawHollowButton(uBtn, uTxt, hover(uBtn), canUp, !canUp && !t.upgrading, 16);
            bind(uBtn, [this] { upgradeCity(inspect); });
            cy += 80.f;
        }

        // --- ROW 2: 3 CRISP ICON-FIRST REMODEL CARDS (守护箭塔 / 重壁堡垒 / 魔法水晶塔) ---
        label(isMine ? "据点改造" : "据点形态改造（三选一）", 456, cy + 8, 14, muted, 0);
        cy += 24.f;
        const char *rName[3] = {"守护箭塔", "重壁堡垒", isMine ? "冶炼坊" : "魔法水晶塔"};
        const char *rTag[3]  = {"远程火力", "高血高防", isMine ? "矿金 +7" : "低防·产水晶"};
        for (int j = 0; j < 3; ++j) {
            auto k = Works(j + 1);
            float x = 452 + j * 238.f;
            bool cur = (t.works == k);
            bool canB = !cur && connected && m.cash[0] >= m.price(k) && (isMine || t.level >= 5);
            C col = (k == Turret) ? blue : (k == Bastion) ? gold : (isMine ? gold : violet);
            Rect card{x, cy, 220, 148};
            bool hot = hover(card);
            plate(card, cur ? rgb(0x142a40) : hot ? rgb(0x152032) : rgb(0x0d1522), cur ? col : hot ? gold : edge, 6);
            if (k == CrystalTower && !isMine) castleTierArt(5, {x + 74, cy + 10, 72, 78});
            else {
                static constexpr Rect tiles[] = {{.032f, .018f, .43f, .473f}, {.468f, .001f, .531f, .49f}, {.003f, .506f, .489f, .479f}};
                if (!sprite("works10", {x + 74, cy + 14, 72, 70}, tiles[j])) badge(worksMark[k], x + 110, cy + 48, 52, col);
            }
            label(rName[j], x + 110, cy + 100, 18, cur ? col : paper);
            label(rTag[j],  x + 110, cy + 122, 13, (k == CrystalTower && !isMine) ? violet : muted);
            // Compact top-right price/check badge
            tile({x + 146, cy + 8, 66, 22}, cur ? rgb(0x14382c) : rgb(0x18130a), 4);
            label(cur ? "已选" : (to_string(m.price(k)) + "金"), x + 179, cy + 19, 12, cur ? mint : (m.cash[0] >= m.price(k) ? gold : red));
            bind(card, [this, k] { construct(k); });
        }
        cy += 168.f;

        // --- ROW 3: TERRAIN-SPECIFIC LOCAL BUILDINGS (1-CLICK DIRECT BUILD, ZERO SLOT CHORES!) ---
        if (!isMine && !localAnnexes.empty()) {
            int maxSl = m.unlockedAnnexSlots(inspect);
            int usedSl = m.builtAnnexCount(inspect);
            label(string(cityTerrainLabel(inspect)) + "专属设施   (" + to_string(usedSl) + "/" + to_string(maxSl) + " 已建)", 456, cy + 8, 14, gold, 0);
            if (maxSl == 0) label("升至 II 阶 起解锁", 1144, cy + 8, 13, muted, 2);
            cy += 24.f;
            int cnt = int(localAnnexes.size());
            float gap = 16.f;
            float cardW = (696.f - gap * (cnt - 1)) / cnt;
            for (int idx = 0; idx < cnt; ++idx) {
                Annex a = localAnnexes[idx];
                float x = 452.f + idx * (cardW + gap);
                bool built = m.hasAnnexInCity(inspect, a);
                bool canAdd = !built && connected && usedSl < maxSl && m.cash[0] >= annexCost[a];
                Rect r{x, cy, cardW, 132};
                bool hot = hover(r);
                plate(r, built ? rgb(0x123028) : hot && canAdd ? rgb(0x1a2638) : rgb(0x0c1320),
                      built ? mint : (hot && canAdd) ? gold : edge, 6);
                terrainIcon(annexIconIndex(a), {x + 14, cy + 20, 82, 82}, (built || maxSl > 0) ? rgb(0xffffff) : rgb(0x6d7888));
                float tx = x + 108.f;
                label(annexName[a], tx, cy + 36, 19, built ? mint : paper, 0);
                label(annexShort[a], tx, cy + 64, 15, gold, 0);
                tile({tx, cy + 86, 86, 26}, built ? rgb(0x14382c) : canAdd ? rgb(0x2e2310) : rgb(0x151820), 4);
                int nextSlotLv = (usedSl + 2) * 5;
                string bTag = built ? "✓ 已建"
                            : (maxSl <= usedSl ? (nextSlotLv > m.maxAllowedLevel(inspect, 0) ? "槽位已满" : (tier(nextSlotLv) + " 阶解锁"))
                                               : (to_string(annexCost[a]) + " 金"));
                label(bTag, tx + 43, cy + 99, 13, built ? mint : canAdd ? gold : muted);
                bind(r, [this, a, built, maxSl, usedSl] {
                    if (built) { msg("本城已建成【" + string(annexName[a]) + "】"); return; }
                    if (usedSl >= maxSl) { msg("升级城堡解锁更多设施位（II 至 V 阶）"); return; }
                    if (war->buildAnnex(inspect, -1, a, 0)) { marching = true; sound("hammer_build"); }
                    else msg("黄金不足（需 " + to_string(annexCost[a]) + " 金）");
                });
            }
        }
    }

    // Use the simulation's own route choice, including alternate crossings, for drag previews.
    void roadPreview(const delta::Unit &old,int cityId,delta::Post post={}){
        using namespace delta;
        auto &m=*war;
        Unit u=old;
        if(cityId>=0)m.orderRaw(u,cityId);
        else if(!m.intercept(u,post))return;
        auto segment=[&](int a,int b,float begin,float end){
            auto last=centerLine(a,b,begin);
            int count=std::max(1,int(ceilf(distance(a,b)*fabsf(end-begin)/20)));
            for(int j=1;j<=count;++j){
                auto p=centerLine(a,b,std::lerp(begin,end,float(j)/count));
                line(last.x,last.y,p.x,p.y,fade(ink,.72f),6);
                line(last.x,last.y,p.x,p.y,gold,2.7f);
                if(j%3==0)oval(p.x,p.y,4,4,paper);
                last=p;
            }
        };
        int here=u.at;
        if(u.road>=0){
            if(post.valid() && post.on(here,u.road) && post.from(here)>=u.walk){
                segment(here,u.road,u.walk,post.from(here));return;
            }
            segment(here,u.road,u.walk,1);here=u.road;
        }
        for(int j=0;j<N && here!=u.goal;j++){
            int next=m.hop(here,u.goal,u.side);
            if(next<0){
                hint="所有渡口已断，修桥后方可通行";
                ring(city[here].x,city[here].y,34,22,red,4);
                return;
            }
            segment(here,next,0,1);here=next;
        }
        if(post.valid()&&(here==post.a||here==post.b))segment(here,here==post.a?post.b:post.a,0,post.from(here));
    }

    void previewOrders() {
        using namespace delta;
        if (!drag && chosen>0 && hover(memberPanel)) return;
        if (!chosen || my < 79 || my > 851) return;
        auto &m = *war;
        int cityId = targetCity(mx, my);
        if (auto *v = hostileAt()) {
            auto where = unitPoint(*v);
            for (auto &u : m.units) if (u.side == 0 && selected(u.id)) {
                auto src = unitPoint(u);
                trail(src.x, src.y, where.x, where.y, red);
            }
            hint = "追击 " + string(factions[std::clamp(v->side, 0, 4)].shortName) + troop[v->k].name;
            return;
        }
        if (cityId >= 0) {
            for (auto &old : m.units) if (old.side == 0 && selected(old.id)) {
                auto src = unitPoint(old);
                if(old.freeMove)trail(src.x, src.y, city[cityId].x, city[cityId].y, gold);
                else roadPreview(old,cityId);
            }
            return;
        }
        // DIRECT DRAG-THE-FLAG PREVIEW: Pull any squad's little flag anywhere -> march straight there (City, Wild Monster, or Any Spot!)
        int wildId = targetWild(mx, my);
        if (wildId > 0) {
            if (auto *wc = m.wildById(wildId)) {
                for (auto &old : m.units) if (old.side == 0 && selected(old.id)) {
                    auto src = unitPoint(old);
                    this->trail(src.x, src.y, wc->x, wc->y, gold);
                }
                flag(wc->x, wc->y, gold, 0.56f);
                hint = string("松手讨伐【") + wildCatalog[wc->species].name + "】并开启宝箱（+" + to_string(wc->goldLoot) + "金 +" + to_string(wc->crystalLoot) + "晶）";
                return;
            }
        }
        float wx = std::clamp(worldX(mx), m.mapMinX + 65.f, m.mapMaxX - 65.f);
        float wy = std::clamp(worldY(my), m.mapMinY + 55.f, m.mapMaxY - 45.f);
        bool forestSpot = inForest(wx, wy);
        C col = forestSpot ? mint : crown::Palette::GoldAccent;
        for (auto &old : m.units) if (old.side == 0 && selected(old.id)) {
            auto src = unitPoint(old);
            auto u = old; m.dragFlagTo(u, wx, wy);
            Point toward{}; m.trailTarget(u, toward);
            if (u.crossing >= 0) {
                auto &b = m.bridges[u.crossing];
                auto first = u.fromWest ? b.left : b.right, last = u.fromWest ? b.right : b.left;
                this->trail(src.x, src.y, first.x, first.y, col);
                this->trail(first.x, first.y, last.x, last.y, col);
                this->trail(last.x, last.y, u.freeX, u.freeY, col);
            } else if (west(u.freeAnchorX, u.freeAnchorY) != west(u.freeX, u.freeY)) {
                hint = "河上渡桥已断，先修桥才能过河";
            } else {
                this->trail(src.x, src.y, u.freeX, u.freeY, col);
            }
        }
        // Fluttering miniature destination flag directly at cursor (NO big circle!)
        flag(wx, wy, col, 0.52f);
        if (drag) {
            tile({wx - 52, wy + 14, 104, 24}, rgb(0x070c16, 0.90f), 4);
            g.drawRectOutline(wx - 52, wy + 14, 104, 24, fade(col, 0.72f), 1.f);
            label(forestSpot ? "潜入密林" : "行军至此", wx, wy + 26, 13, col);
        }
    }

    void posts() {
        using namespace delta;
        auto &m = *war;
        for (auto &enemy : m.units) if (enemy.side != 0 && enemy.hp > 0 && m.visible(enemy.x(), enemy.y())) {
            bool locked = false;
            for (auto &u : m.units) if (u.side == 0 && u.prey == enemy.id) locked = true;
            if (!locked && hostileAt() != &enemy) continue;
            auto a = unitPoint(enemy);
            ring(a.x, a.y, 46, 34, red, 3);
            for (int j : {-1, 1}) {
                line(a.x + 36 * j, a.y, a.x + 52 * j, a.y, red, 4);
                line(a.x, a.y + 28 * j, a.x, a.y + 42 * j, red, 4);
            }
        }
        vector<Post> drawn;
        for (auto &u : m.units) if (!u.prey && u.hp > 0 && u.post.valid() && (u.side == 0 || m.visible(u.x(), u.y()))) {
            float x = u.post.x(), y = u.post.y();
            C c = u.side == 0 ? mint : rgb(factions[std::clamp(u.side, 0, 4)].colorHex);
            if (!u.posted) {
                if (u.side == 0) { ring(x, y, 18, 12, fade(c, .75f), 3); flag(x, y, c, .38f); }
                continue;
            }
            bool duplicate = false;
            for (auto &other : drawn) if (range(x - other.x(), y - other.y()) < 48) duplicate = true;
            if (duplicate) continue;
            drawn.push_back(u.post);
            for (float k : {-1.f, 1.f}) {
                float X = x + 56 * k;
                for (float sign : {-1.f, 1.f}) {
                    line(X - 8 * sign, y + 17, X + 8 * sign, y - 11, ink, 8);
                    line(X - 8 * sign, y + 17, X + 8 * sign, y - 11, rgb(0xd79549), 4);
                }
                oval(X, y + 3, 4.5f, 4.5f, c);
            }
        }
    }





