    int cityMenu = -1, retrainId = 0, member = 0, bridgeMenu=-1;
    bool labOpen=false;
    bool roadModifier = false;
    Rect memberPanel{}, townPanel{};
    bool strategic = true, marching = false, drag = false;
    int npcCount = 0; // 0 = Auto Campaign Progression (1 Wildland tribe -> 2 Border -> 3 Crossroads -> Snowlands + Fire Dragon!)
    std::unique_ptr<delta::Match> war;
    int chosen = 0, inspect = 0, aimSpell = -1, station = 0;
    float grabX = 0, grabY = 0;
    float magnify = 0.64f, targetMagnify = 0.64f, camX = 0, camY = delta::WORLD_TOP;
    bool planning = false, worksOpen = false, additive = false, grabbing = false;
    bool fieldPanArmed = false;
    float panStartX = 0, panStartY = 0, camVelX = 0, camVelY = 0;
    int tracking = 0;
    float dragCamX = 0, dragCamY = 0;
    float pingTime = -1, pingX = 0, pingY = 0;
    string commandText;
    vector<delta::SoundCue> spatialCues;

    static constexpr float MIN_ZOOM = 0.64f;
    static constexpr float MAX_ZOOM = 2.60f;

    void echo(float x, float y, string order) {
        pingX = x; pingY = y; pingTime = now; commandText = order; alertTime = 0;
    }

    void cardPick(int id) {
        // A quick second press can be the start of a drag. Following is an explicit inspector action.
        pick(id,true);
        if (tracking && !additive) tracking=id;
    }

    bool onUnitHandle() const {
        for (auto &a : actions) if (hover(a.area) && a.area.w < 1500) return true;
        return false;
    }
    void movePan(float x, float y) {
        if (fieldPanArmed && !grabbing && !paused && !worksOpen && screen == Field && strategic && !chosen && aimSpell < 0) {
            if (range(x - panStartX, y - panStartY) > 6.f) {
                grabbing = true;
                drag = false;
                dragCamX = x;
                dragCamY = y;
            }
        }
        if (!grabbing) return;
        if (!paused && !worksOpen && screen == Field && strategic) {
            tracking = 0;
            float dx = (dragCamX - x) / magnify;
            float dy = (dragCamY - y) / magnify;
            camX += dx;
            camY += dy;
            camVelX = dx * 28.f;
            camVelY = dy * 28.f;
            boundCamera();
        }
        dragCamX = x; dragCamY = y;
    }

    vector<int> extra;
    bool selected(int id) const {
        return chosen == -1 || chosen == id || std::find(extra.begin(), extra.end(), id) != extra.end();
    }

    struct Position { int id; float x, y; float halfW = 46, halfH = 24; };
    vector<Position> screens, anchors;
    float lastPose = 0;
    delta::Footwork feet;

    Pt unitPoint(const delta::Unit &u) const {
        for (auto &w : screens) if (w.id == u.id) return {w.x, w.y - 20};
        return {u.x(), u.y()};
    }

    Pt spellPoint() {
        Pt v{worldX(mx), worldY(my)};
        float best = 52;
        for (auto &w : screens) {
            float d = range(worldX(mx) - w.x, worldY(my) - w.y + 20);
            if (d < best) if (auto *u = war->byId(w.id)) { v = {u->x(), u->y()}; best = d; }
        }
        return v;
    }

    float worldX(float x) const { return camX + x / magnify; }
    float worldY(float y) const { return camY + (y - 78.f) / magnify; }

    void boundCamera() {
        float visW = 1600.f / magnify;
        float visH = 774.f / magnify;
        float minX = war ? war->mapMinX : 0.f;
        float maxX = war ? war->mapMaxX : delta::WORLD_W;
        float minY = war ? war->mapMinY : delta::WORLD_TOP;
        float maxY = war ? war->mapMaxY : delta::WORLD_BOT;
        camX = std::clamp(camX, minX, std::max(minX, maxX - visW));
        camY = std::clamp(camY, minY, std::max(minY, maxY - visH));
    }

    void zoomAt(float deltaWheel) {
        float wx = worldX(mx), wy = worldY(my);
        float factor = (deltaWheel < 0) ? 1.22f : (1.f / 1.22f);
        targetMagnify = std::clamp(targetMagnify * factor, MIN_ZOOM, MAX_ZOOM);
        magnify = std::clamp(magnify * factor, MIN_ZOOM, MAX_ZOOM);
        camX = wx - mx / magnify;
        camY = wy - (my - 78.f) / magnify;
        tracking = 0;
        boundCamera();
    }

    void cameraMotion(int x, int y, float dt) {
        if (!strategic || screen != Field || paused || worksOpen) return;
        if (drag && range(mx-grabX,my-grabY)>12 && my > 78 && my < 852) {
            if (mx < 30 || mx > 1570) x = mx < 30 ? -1 : 1;
            if (my < 103 || my > 825) y = my < 103 ? -1 : 1;
        }
        if (x || y) tracking = 0;
        if (tracking) {
            if (auto *u = war->byId(tracking)) {
                auto center = unitPoint(*u);
                float f = 1 - std::exp(-dt * 9.f);
                camX += (center.x - 800.f / magnify - camX) * f;
                camY += (center.y - 387.f / magnify - camY) * f;
            } else tracking = 0;
        }
        camX += x * dt * 880.f / magnify;
        camY += y * dt * 880.f / magnify;
        if (!grabbing && (std::abs(camVelX) > 1.f || std::abs(camVelY) > 1.f)) {
            camX += camVelX * dt;
            camY += camVelY * dt;
            float damp = std::exp(-dt * 9.5f);
            camVelX *= damp;
            camVelY *= damp;
        }
        boundCamera();
    }

    void beginWar(bool isTutorial = false) {
        war = std::make_unique<delta::Match>(stage, p, npcCount, isTutorial);
        tracking = 0;
        grabbing = false;
        pingTime = -10;
        extra.clear();
        planning = worksOpen = additive = false;
        if (isTutorial) {
            magnify = targetMagnify = 0.88f;
            camX = war->mapMinX;
            camY = war->mapMinY;
        } else {
            // Compact small stages zoom naturally to fill the viewport crisply; large stages frame the whole continent!
            float fitX = 1600.f / std::max(800.f, war->mapMaxX - war->mapMinX);
            float fitY = 774.f / std::max(500.f, war->mapMaxY - war->mapMinY);
            float z = std::clamp(std::max(MIN_ZOOM, std::min(fitX, fitY)), MIN_ZOOM, 1.05f);
            magnify = targetMagnify = z;
            camX = war->mapMinX;
            camY = war->mapMinY;
        }
        boundCamera();
        lastPose = 0;
        screens.clear(); anchors.clear(); spatialCues.clear();
        feet.reset();
        unpick(); marching = drag = false; camVelX = camVelY = 0;
        chosen = 0;
        inspect = station = delta::Keep;
        aimSpell = -1;
    }

    void tutorialUpdate() {
        using namespace delta;
        if (!tutorialRun || !war || !war->tutorial || tutStep <= 0) return;
        auto &m = *war;
        bool minerQueued = false, minerSpawned = false, minerSent = false;
        for (auto &q : m.t[Keep].queue) if (q.kind == minerKind) minerQueued = true;
        int combatTotal = 0;
        for (auto &q : m.t[Keep].queue) if (q.kind != minerKind) ++combatTotal;
        for (auto &u : m.units) {
            if (u.side != 0 || u.livingCount() <= 0) continue;
            if (u.k == minerKind) {
                minerSpawned = true;
                if (u.goal == WestMine || u.mineNode == WestMine || u.mState != MinerIdle || u.shift) minerSent = true;
            } else {
                ++combatTotal;
            }
        }
        if (tutStep == 1 && (cityMenu == Keep || minerQueued || minerSpawned)) {
            tutStep = 2; triggerWraithSpin(2); sound("book_tick");
        }
        if (tutStep == 2 && (minerQueued || minerSpawned)) {
            tutStep = 3; triggerWraithSpin(1); sound("book_tick");
        }
        if (tutStep == 3 && minerSent) {
            tutStep = 4; triggerWraithSpin(0);
            if (!tutGoldGifted) {
                tutGoldGifted = true;
                m.cash[0] += 80;
                m.popGold(city[Keep].x + 40, city[Keep].y - 110, 80, 0);
                msg("绯纱从酒袋里掏出 80 金赞助你！再点主城招募剑士与弓手吧");
                sound("crystal_chime");
            }
        }
        if (tutStep == 4 && combatTotal >= 2) {
            tutStep = 5; triggerWraithSpin(2);
            sound("crystal_chime");
        }
    }

    void tutorialWorldGuides() {
        using namespace delta;
        if (!tutorialRun || !war || !war->tutorial || tutStep <= 0) return;
        auto &m = *war;
        float pulse = 0.5f + 0.5f * sinf(now * 5.2f);
        float bob = 14.f * sinf(now * 5.8f);
        auto beacon = [&](int ci, C col, string tag) {
            float x = city[ci].x, y = city[ci].y;
            ring(x, y, 118 + 22 * pulse, 54 + 10 * pulse, fade(col, 0.85f), 4.5f);
            ring(x, y, 142 + 26 * pulse, 66 + 12 * pulse, fade(col, 0.40f), 2.5f);
            // Animated downward chevron arrow above target
            float ay = y - (ci == Keep ? 235.f : 190.f) + bob;
            poly(ink, {{x - 28, ay - 28}, {x + 28, ay - 28}, {x, ay + 12}});
            poly(col, {{x - 22, ay - 24}, {x + 22, ay - 24}, {x, ay + 6}});
            plate({x - 94, ay - 62, 188, 30}, rgb(0x160d18, 0.94f), col, 5);
            label(tag, x, ay - 47, 16, col);
        };
        if (tutStep == 1) {
            beacon(Keep, gold, "① 点此打开主城");
        } else if (tutStep == 2) {
            beacon(Keep, gold, "② 招募一队矿兵 (M)");
        } else if (tutStep == 3) {
            bool minerReady = false;
            for (auto &u : m.units) if (u.side == 0 && u.k == minerKind) minerReady = true;
            if (minerReady) {
                trail(city[Keep].x + 65, city[Keep].y + 15, city[WestMine].x - 65, city[WestMine].y, gold);
                beacon(WestMine, gold, "③ 拖矿兵或点此采矿");
            } else {
                beacon(Keep, mint, "矿兵训练中...");
            }
        } else if (tutStep == 4) {
            beacon(Keep, blue, "④ 招剑士(1)与弓手(2)");
        } else if (tutStep == 5) {
            trail(city[Keep].x + 50, city[Keep].y - 45, city[Grove].x - 55, city[Grove].y + 45, red);
            beacon(Grove, red, "⑤ 全军进攻此敌营！");
        }
    }

    void tutorialOverlay() {
        using namespace delta;
        tutorialUpdate();
        if (!tutorialRun || !war || !war->tutorial || paused || worksOpen) return;
        auto &m = *war;

        if (tutStep == 0) {
            // Hollow-Knight styled theatrical opening stage with cute animated pale-blue-haired demon girl "绯纱"!
            box(0, 0, 1600, 900, fade(ink, 0.66f));
            bind({0, 0, 1600, 900}, [] {});
            Rect card{470, 232, 896, 434};
            g.drawHollowPanel(card, crown::Palette::ObsidianDark, crown::Palette::HairlineBright);
            drawGuideStandee(315, 675, 430, 0, true);
            label("新手试炼  ·  绯纱的酒馆统兵小课堂", 532, 286, 29, crown::Palette::GoldAccent, 0);
            label("旷工潜逃的第九影灵 · 绯纱（点击立牌可以戳她转圈撒娇哦♪）", 532, 324, 15, rgb(0xffa8bc), 0);
            g.drawHollowDivider(918, 348, 385, fade(crown::Palette::HairlineSilver, 0.65f));
            string intro1 = wraithChatterTime > 0
                ? wraithChatter
                : "“呜哇！终于找到靠谱的领主大人啦～黑塔那边的【绯冕王戒】被人偷跑了，连青穗村的苹果酒都被荒原兽兵抢光！正式出征前，先借北边最弱的【风松山村前哨】带你练练手嘛～”";
            paragraph(intro1, 532, 372, 776, 20.5f, crown::Palette::IvoryText);
            paragraph("“操作超简单哦：点城招矿兵 → 直接拉动小队【小旗子】拖去挖金矿或打野怪拿宝箱 → 招剑士与弓手拉旗攻城！而且现在无人守城拆墙飞快，这一关闭着眼睛都能赢♪”", 532, 468, 776, 18.5f, rgb(0xd8e0ec));
            button({532, 574, 360, 60}, "开始手把手教学   →", [this] {
                tutStep = 1; triggerWraithSpin(1);
                sound("crystal_chime");
            }, gold, 30, 21);
            button({920, 574, 210, 60}, "跳过试炼", [this] {
                tutorialRun = false; tutStep = 0; scene(Map);
            }, mid, -1, 18);
            return;
        }

        // Non-blocking Hollow-Knight top-right floating guide panel with live animated standee (spins & pouts on click!)
        Rect card{1074, 88, 506, 224};
        bind(card, [] {});
        g.drawHollowPanel(card, rgb(0x090d18, 0.94f), fade(crown::Palette::HairlineBright, 0.78f));
        drawGuideStandee(994, 314, 236, -1, true);

        label("绯纱 · 新手试炼", 1106, 114, 18, rgb(0xffa8bc), 0);
        for (int s = 1; s <= 5; ++s) {
            float dx = 1286.f + (s - 1) * 22.f;
            bool done = s < tutStep, cur = s == tutStep;
            g.drawDiamond(dx, 114, cur ? 6.5f : 4.5f, done ? mint : cur ? gold : ink, done ? mint : crown::Palette::HairlineBright, 1.2f);
        }
        Rect skipR{1474, 98, 92, 28};
        g.drawHollowButton(skipR, "跳过试炼", hover(skipR), false, false, 12.5f);
        bind(skipR, [this] { tutorialRun = false; tutStep = 0; scene(Map); });
        g.drawHollowDivider(1328, 136, 222, fade(crown::Palette::HairlineSilver, 0.50f));

        string title, body, sub;
        bool minerReady = false;
        int combatCount = 0;
        for (auto &q : m.t[Keep].queue) if (q.kind != minerKind) ++combatCount;
        for (auto &u : m.units) {
            if (u.side != 0 || u.livingCount() <= 0) continue;
            if (u.k == minerKind) minerReady = true;
            else ++combatCount;
        }
        switch (tutStep) {
        case 1:
            title = "第 1 步：点击左下方【青帆主城】";
            body = "“领主大人嘛～先用左键点一下发光的青帆主城打开征兵栏，首次下令前时间不会走，慢慢来不急哦♪”";
            sub = "提示：直接点击左下角蓝旗主城 · 点我可以转圈撒娇";
            break;
        case 2:
            title = "第 2 步：招募一队【矿兵】";
            body = "“打仗哪能没酒钱！点最左边的金色【矿兵】（或按 M 键）招一队掘金工匠出来，眨眼就训好！”";
            sub = "提示：矿兵采金推车回城，无人守城时拆墙也超快";
            break;
        case 3:
            title = "第 3 步：拉动矿兵【小旗子】去西岭金矿";
            body = minerReady
                ? "“看！城下插出矿兵小旗子啦～按住小旗直接拖到右边的【西岭金矿】松手，他们就会乖乖挖矿运金咯♪”"
                : "“矿兵马上就要出城啦（约 2 秒）～趁现在试试滚轮缩放地图，或者戳一下我的立牌看看嘛！”";
            sub = minerReady ? "提示：按住小旗子拉到西岭金矿，拉哪走哪！" : "等待矿兵出城中...";
            break;
        case 4:
            title = "第 4 步：招募【剑士】与【弓手】(" + to_string(std::min(2, combatCount)) + "/2)";
            body = "“耶！我再塞给你 80 金私房钱～再点【青帆主城】招一队剑士和一队弓手（按 1、2），顺便可以去打荒野【腐苔史莱姆】拿宝箱哦！”";
            sub = "提示：招满 2 队战兵即可准备总攻";
            break;
        default:
            title = "第 5 步：拉小旗总攻【风松山村】敌营！";
            body = "“按住【全军×N】或小队旗帜直接拖到北边红旗【风松山村】（或拖去打史莱姆拿宝箱练级），按 Q 还能放【陨火】轰炸哦♪”";
            sub = "提示：攻破风松山村即刻通关！";
            break;
        }
        if (wraithChatterTime > 0.f) body = wraithChatter;
        label(title, 1106, 156, 17, crown::Palette::GoldAccent, 0);
        paragraph(body, 1106, 178, 458, 15.5f, crown::Palette::IvoryText);
        tile({1104, 272, 460, 28}, rgb(0x0f1422, 0.90f), 4);
        g.drawRectOutline(1104, 272, 460, 28, fade(crown::Palette::HairlineSilver, 0.35f), 0.9f);
        label(sub, 1116, 286, 12.5f, mint, 0);
    }

    void warStep(float dt, const Keys &keys) {
        b->sounds.clear();
        spatialCues.clear();
        if (!marching || planning || worksOpen) return;
        auto &m = *war;
        m.tick(dt, keys);
        b->sounds.swap(m.sounds);
        m.sounds.clear();
        spatialCues.swap(m.cues);
        m.cues.clear();
        std::erase_if(extra, [&](int id) { return !m.byId(id); });
        if (chosen > 0 && !m.byId(chosen)) {
            if (extra.empty()) { chosen = 0; drag = false; }
            else { chosen = extra.back(); extra.pop_back(); }
        }
        if (retrainId && !m.byId(retrainId)) retrainId = 0;
        if (m.result) {
            b->starLimit = 600;
            b->time = m.clock;
            b->result = m.result;
            b->kills = m.kills;
            b->hp[0] = m.result < 0 ? 0 : m.t[delta::Keep].wall + m.t[delta::Keep].gate;
            b->maxhp[0] = m.maximum(delta::Keep) + m.inner(delta::Keep);
        }
    }

    void unpick() { labOpen=false;bridgeMenu=-1;cityMenu = -1; retrainId = member = 0; chosen = 0; aimSpell = -1; drag = worksOpen = false; extra.clear(); }

    void pick(int id, bool group = false) {
        memberPanel = {};
        labOpen=false;bridgeMenu=-1;cityMenu = -1; retrainId = member = 0;
        if (group && additive && chosen > 0 && id > 0) {
            if (chosen == id) {
                if (extra.empty()) { unpick(); return; }
                chosen = extra.back(); extra.pop_back();
            } else if (selected(id)) std::erase(extra, id);
            else extra.push_back(id);
        } else if (!group || id < 0 || !selected(id)) {
            chosen = id; extra.clear();
        }
        if(auto *current=war->byId(chosen)) for(auto &soldier:current->men) if(soldier.alive()){member=soldier.idx;break;}
        aimSpell = -1; drag = true; grabX = mx; grabY = my;
    }

    // One-click / drag selection of an entire card-stacked group of liquid medallions!
    void selectStack(const vector<int> &ids) {
        if (ids.empty()) return;
        labOpen=false;bridgeMenu=-1;cityMenu = -1; retrainId = member = 0;
        chosen = ids.front();
        extra.clear();
        for (size_t i = 1; i < ids.size(); ++i) extra.push_back(ids[i]);
        if(auto *current=war->byId(chosen)) for(auto &soldier:current->men) if(soldier.alive()){member=soldier.idx;break;}
        aimSpell = -1; drag = true; grabX = mx; grabY = my;
        sound("ui_click");
    }

    struct Nameplate { float x, y, scale; };
    Nameplate cityLabel(int i) const {
        using namespace delta;
        auto &q = city[i];
        bool mother = war->isMother(i);
        float s = std::clamp(0.95f / std::sqrt(magnify), 0.72f, 1.38f);
        float y = q.y - (war->isWonderCity(i)?332.f:mother ? 182.f : q.kind == GoldMine ? 132.f : 148.f);
        float left = camX + 112 * s, right = worldX(1600) - 112 * s;
        return {std::clamp(q.x, left, right), std::max(worldY(84) + 46 * s, y), s};
    }

    bool captionVisible(float x, float y) const {
        return y - 160 <= worldY(851) && y + 40 >= worldY(78) && x + 160 >= camX && x - 160 <= worldX(1600);
    }

    int targetWild(float x, float y) {
        if (!war || y < 79 || y > 851) return 0;
        float wx = worldX(x), wy = worldY(y);
        for (auto &wc : war->wilds) {
            if (!wc.alive) continue;
            if (!war->visible(wc.x, wc.y) && !war->isExplored(wc.x, wc.y) && !war->tutorial) continue;
            if (range(wx - wc.x, wy - (wc.y - 24.f)) < 68.f) return wc.id;
        }
        return 0;
    }

    int targetCity(float x, float y) {
        if (y < 79 || y > 851) return -1;
        x = worldX(x); y = worldY(y);
        for (int i = 0; i < delta::N; i++) {
            if (!war->activeCity[i]) continue;
            auto &q = delta::city[i];
            if (!war->isExplored(q.x, q.y) && war->t[i].owner != 0) continue;
            auto r = cityLabel(i);
            if (captionVisible(q.x, q.y) && std::abs(x - r.x) < 108 * r.scale && y >= r.y - 34 * r.scale && y <= r.y + 44 * r.scale) return i;
            if (std::abs(x - q.x) < (war->isWonderCity(i)?157:105) && y > q.y - (war->isWonderCity(i)?289:war->isMother(i) ? 190 : 145) && y < q.y + 42) return i;
        }
        return -1;
    }

    void sendOrder(int i) {
        using namespace delta;
        auto &m = *war;
        bool manage = !chosen;
        labOpen=false;bridgeMenu=-1;
        if (chosen) {
            int n = 0;
            const Unit *leadOrdered = nullptr;
            for (auto &u : m.units) if (u.side == 0 && selected(u.id)) {
                m.order(u, i); ++n;
                if (!leadOrdered) leadOrdered = &u;
            }
            if (leadOrdered) {
                VoiceOrder mode = city[i].kind == GoldMine ? VoiceOrder::Mine :
                    (m.t[i].owner != 0 && m.t[i].level > 0) ? VoiceOrder::Attack : VoiceOrder::Move;
                m.triggerMoeDispatch(*leadOrdered, mode);
            }
            string verb = city[i].kind == GoldMine ? "前往矿区" : m.t[i].owner == 0 ? "回防驻守"
                        : m.t[i].level == 0 ? "驻守重建"
                        : "进军攻打";
            echo(city[i].x, city[i].y, to_string(n) + " 支小队已接令，" + verb + city[i].name);
            marching = true;
            if (!p.moeDlc) sound("step_left");
            unpick();
        }
        inspect = i;
        if (m.barracks(i, 0)) station = i;
        if (manage) {
            cityMenu = (cityMenu == i ? -1 : i);
            retrainId = 0; tracking = 0; camVelX = camVelY = 0;
            station = i;
        }
    }

    delta::Post postTarget() const {
        if (my < 79 || my > 851) return {};
        return war->nearestPost(worldX(mx), worldY(my), std::clamp(56.f / magnify, 28.f, 75.f));
    }

    delta::Unit *hostileAt() {
        if (!chosen || my < 79 || my > 851) return nullptr;
        float x = worldX(mx), y = worldY(my), best = std::clamp(52.f / std::sqrt(magnify), 34.f, 70.f);
        delta::Unit *target = nullptr;
        for (auto &w : screens) {
            auto *v = war->byId(w.id);
            if (!v || v->side == 0 || !war->visible(v->x(), v->y())) continue;
            float d = range(w.x - x, (w.y - 20 - y) * 1.2f);
            if (d < best) { best = d; target = v; }
        }
        return target;
    }

    void routeInput() {
        if (auto *enemy = hostileAt()) {
            const delta::Unit *firstU = nullptr;
            for (auto &u : war->units) if (u.side == 0 && selected(u.id)) { war->pursue(u, *enemy); if (!firstU) firstU = &u; }
            if (firstU) war->triggerMoeDispatch(*firstU, VoiceOrder::Attack);
            auto xy = unitPoint(*enemy);
            echo(xy.x, xy.y, "追击 " + string(delta::factions[enemy->side].shortName) + troopDisplayName(enemy->k, moeMode));
            marching = true; if (!p.moeDlc) sound("step_left"); unpick(); return;
        }
        int wildId = targetWild(mx, my);
        if (wildId > 0 && chosen) {
            if (auto *wc = war->wildById(wildId)) {
                const delta::Unit *firstU = nullptr;
                for (auto &u : war->units) if (u.side == 0 && selected(u.id)) { war->orderHunt(u, wildId); if (!firstU) firstU = &u; }
                if (firstU) war->triggerMoeDispatch(*firstU, VoiceOrder::Attack);
                const char *wn = wildDisplayName(wc->species, moeMode);
                echo(wc->x, wc->y, "讨伐野怪【" + string(wn ? wn : delta::wildCatalog[wc->species].name) + "】夺取宝箱！");
                marching = true; if (!p.moeDlc) sound("step_left"); unpick(); return;
            }
        }
        int i = targetCity(mx, my);
        if (i >= 0) { sendOrder(i); return; }
        float wx = worldX(mx), wy = worldY(my);
        if (!chosen) { unpick(); return; }
        if (my < 79 || my >= 852) return;
        // Direct Drag-the-Flag Movement: drag any squad's little flag anywhere -> it marches right there!
        const delta::Unit *firstU = nullptr;
        for (auto &u : war->units) if (!u.side && selected(u.id)) { war->dragFlagTo(u, wx, wy); if (!firstU) firstU = &u; }
        if (firstU) war->triggerMoeDispatch(*firstU, VoiceOrder::Move);
        echo(wx, wy, delta::inForest(wx, wy) ? "小队已潜入林地隐蔽" : "小队正沿旗帜指引行军至此");
        marching = true; if (!p.moeDlc) sound("step_left"); unpick();
    }
    void release() {
        if (screen == Field && strategic && !paused && drag && range(mx - grabX, my - grabY) > 24) {
            routeInput();
        }
        drag = false;
    }

    void mapInput() {
        if (my < 79 || my > 851) return;
        auto &m = *war;
        if (aimSpell >= 0) {
            auto pt = spellPoint();
            if (m.cast(aimSpell, pt.x, pt.y)) { marching = true; unpick(); }
            else msg(aimSpell == 5 ? "请点己方城镇，并留出一个队位" : "迷雾内无法施法，先派斥候探路");
            return;
        }
        routeInput();
    }

    void tryEnqueue(int kind) {
        using namespace delta;
        auto &m = *war;
        if (cityMenu < 0 || cityMenu != station || m.t[station].owner != 0) return;
        if (retrainId) {
            auto *u = m.byId(retrainId);
            if (!u || u->at != cityMenu || !m.canReclassMiner(*u)) { msg("请先让矿兵回城卸矿"); retrainId=0; return; }
            if (m.reclassMiner(retrainId, kind)) {
                int id = retrainId;
                pick(id); drag = false; marching = true;
                echo(city[station].x, city[station].y, string("转职完成  ·  ") + troop[kind].name);
            } else msg("转职需 " + to_string(Match::reclassCost(kind)) + " 金，请确认城镇与兵种条件");
            return;
        }
        if (m.enqueue(station, kind, 0)) {
            marching = true;
            echo(city[station].x, city[station].y - 50, string(city[station].name) + " 开始生产 " + troop[kind].name);
            sound("step_left");
        } else {
            msg(m.size(0) + m.queuedCount(0) >= m.cap(0) ? "编队上限已满，夺取子城或鹰眼要塞可扩容"
              : m.t[station].queue.size() >= 5 ? "该城堡生产队列已满 (5/5)"
              : m.cash[0] < Match::unitCost(kind) ? "黄金不足，需 " + to_string(Match::unitCost(kind)) + " 金"
              : !m.barracks(station, 0) ? "当前据点未建成 I 阶 或补给中断"
              : "无法加入生产队列");
        }
    }

    void warKey(int k) {
        if (worksOpen) {
            if (k == 'B') construct(delta::Turret);
            if (k == 'U') upgradeCity(inspect);
            return;
        }
        using namespace delta;
        auto &m = *war;
        if (k == VK_HOME) { tracking = 0; magnify = targetMagnify = MIN_ZOOM; camX = 0; camY = WORLD_TOP; boundCamera(); }
        if ((k == 'W' || k == 'A' || k == 'S' || k == 'D') && m.leader) {
            m.steer((k == 'D') - (k == 'A'), (k == 'S') - (k == 'W'));
            marching = true;
        }
        if ((k=='G'||k=='R'||k=='M'||k=='B'||k=='U'||(k>='1'&&k<='5')) &&
            (cityMenu < 0 || m.t[cityMenu].owner != 0)) { msg("请先点击己方城镇"); return; }
        if (retrainId && k=='M') return;
        if(labOpen && k!=VK_HOME)return;
        if (k == 'G') {
            if (m.canProduceSiegeCart(station, 0)) tryEnqueue(siegeCartKind);
            else msg("需将当前城堡升至 IV 阶方可生产【攻城工程车】！");
        }
        if (k == 'Z' && m.size(0)) { pick(-1); drag = false; }
        if (k == 'X' && chosen) { if(selected(m.leader)) { m.leader=0; tracking=0; } sendOrder(Keep); }
        if (k == 'M') {
            tryEnqueue(minerKind);
        }
        if (k == 'R') {
            int sp = m.regionalSpecialKind(station, 0);
            if (sp >= 0) tryEnqueue(sp);
            else msg("该城堡暂无已解锁的地域特产兵种（占领风松山村等子城并重建至 I 阶）");
        }
        if (k == 'U') {
            upgradeCity(inspect);
        }
        if (k == 'F') {
            if (m.leader && (!chosen || chosen == m.leader)) { m.leader = 0; tracking = 0; }
            else if (chosen > 0) { m.leader = chosen; tracking = chosen; marching = true; }
            else msg("先选一支蓝军小队，再按 F 亲征");
        }
        if (k == 'B') construct(Turret);
        if (k == 'Q' || k == 'E') {
            unsigned i = (k == 'Q' ? 0 : 1);
            if (i >= p.magic.size()) return;
            int spell = p.magic[i];
            if (m.cool[spell] > 0) { msg("法术冷却中"); return; }
            if(m.crystal[0]<spellCrystalCost[spell]){msg("法术需要 "+to_string(spellCrystalCost[spell])+" 水晶，先点己方城镇的城建，改造水晶塔");return;}
            bool cancelAim = aimSpell == spell; unpick();
            aimSpell = cancelAim ? -1 : spell;
        }
        if (k >= '1' && k <= '5' && k - '1' < int(p.deck.size())) {
            tryEnqueue(p.deck[k - '1']);
        }
    }

    void trail(float x, float y, float X, float Y, C tint) {
        line(x, y, X, Y, fade(ink, .65f), 9);
        line(x, y, X, Y, tint, 3.6f);
        float dist = std::max(1.f, range(X - x, Y - y)), a = (X - x) / dist, b = (Y - y) / dist;
        for (float d = fmodf(now * 82, 68); d < dist; d += 68) {
            float A = x + d * a, B = y + d * b;
            poly(tint, {{A + 11 * a, B + 11 * b}, {A - 6 * a + 7 * b, B - 6 * b - 7 * a}, {A - 6 * a - 7 * b, B - 6 * b + 7 * a}});
        }
    }

#include "landscape.inc"
#include "orders.inc"

    void cityArt(int i) {
        using namespace delta;
        auto &m = *war;
        auto &q = city[i];
        auto &t = m.t[i];
        float x = q.x, y = q.y;
        bool explored = m.isExplored(x, y) || t.owner == 0;
        bool mother = m.isMother(i);
        bool visible = m.visible(x, y) || t.owner == 0;
        int team = visible ? t.owner : -1;
        bool hot = explored && (targetCity(mx, my) == i);

        if (hot) {
            if (q.kind == GoldMine)
                hint = t.depleted()
                    ? string(q.name) + " · 矿脉已采尽！请向远处争夺未枯竭的金矿"
                    : string(q.name) + " · 余矿 " + to_string(t.oreLeft) + "/" + to_string(t.oreMax) + " 金 · 派矿兵采掘推车回城";
            else if (visible && t.level == 0)
                hint = string(q.name) + " · 废墟，派【矿兵】重建快 3 倍！（战兵重建较慢）";
            else if (visible && team == 0) {
                hint = string(q.name) + " [" + cityTerrainLabel(i) + "] " + tier(t.level) + " / " + tier(m.maxAllowedLevel(i, 0)) +
                       " · 点击打开精简城防管理";
            } else
                hint = string(q.name) + (visible && t.level > 0 ? " " + tier(t.level) : "") + " · " + q.desc;
        }

        bool firstHint = !marching && i == Keep;
        bool target = hot && chosen && aimSpell < 0;
        bool callout = explored && (target || hot || firstHint || (cityMenu == i));
        if (callout) {
            float w = mother ? 128 : 96, h = mother ? 38 : 30, r = 3.5f * sinf(now * 4);
            oval(x, y, w, h, fade(gold, .28f));
            ring(x, y, w + r, h + r * .6f, fade(ink, .55f), 6);
            ring(x, y, w + r, h + r * .6f, gold, 3);
        }

        // Static landmark silhouette always renders under thin white cloud fog (translucent terrain peek-through),
        // while live flags / fire / damage / crystal sparkles strictly require active vision (visible == true)!
        cityBuilding(i, visible);
    }

    void cityCaption(int i) {
        using namespace delta;
        auto &m = *war;
        auto &q = city[i];
        auto &t = m.t[i];
        float x = q.x, y = q.y;
        bool explored = m.isExplored(x, y) || t.owner == 0;
        if (!explored) return; // True Fog of War: hide unexplored city nameplates!
        bool mother = m.isMother(i);
        bool visible = m.visible(x, y) || t.owner == 0;
        int team = visible ? t.owner : -1;
        bool hot = (targetCity(mx, my) == i);
        C col = team < 0 ? paper : rgb(factions[team].colorHex);
        bool firstHint = !marching && i == Keep;
        bool target = hot && chosen && aimSpell < 0;

        if (!captionVisible(x, y)) return;
        auto caption = cityLabel(i);
        push(caption.x, caption.y, caption.scale);
        float Y = 0;

        // 1. OVERHEAD PRODUCTION PROGRESS BAR (士兵生产进度条 directly above castle!)
        if (visible && team >= 0 && !t.queue.empty()) {
            auto &job = t.queue.front();
            float pct = std::clamp(job.progress / std::max(0.1f, job.total), 0.f, 1.f);
            Rect pb{-106, Y - 34, 212, 30};
            plate(pb, rgb(0x0b121e, .95f), team == 0 ? gold : col, 4);
            box(-102, Y - 10, 204, 4, rgb(0x172436));
            box(-102, Y - 10, 204 * pct, 4, team == 0 ? blue : col);
            mark(emblem(job.kind), -90, Y - 21, 18, team == 0 ? gold : col, ink);
            string ptxt = "生产 " + string(troop[job.kind].name) + " " + to_string(int(pct * 100)) + "%";
            if (t.queue.size() > 1) ptxt += "  ×" + to_string(t.queue.size());
            label(ptxt, 4, Y - 21, 15, paper);
        } else if (visible && t.level == 0 && q.kind != GoldMine) {
            // 2. OVERHEAD SUB-CITY RECONSTRUCTION BAR (Differentiated Speed: Miners/Builders x3 vs Combat Slow!)
            Rect rb{-116, Y - 34, 232, 30};
            plate(rb, rgb(0x14120c, .95f), t.hasBuilder ? mint : gold, 4);
            if (t.rebuilding && t.rebuildProg > 0.f) {
                box(-112, Y - 10, 224, 4, rgb(0x28231a));
                box(-112, Y - 10, 224 * std::clamp(t.rebuildProg, 0.f, 1.f), 4, t.hasBuilder ? mint : gold);
                string rTxt = (t.hasBuilder ? "矿兵快建 ×3  " : "战兵缓建  ") + to_string(int(t.rebuildProg * 100)) + "%";
                label(rTxt, 0, Y - 21, 15, t.hasBuilder ? mint : gold);
            } else {
                label("废墟 · 派矿兵重建更快", 0, Y - 21, 15, muted);
            }
        } else if (visible && t.upgrading && team >= 0) {
            // 3. OVERHEAD LEVEL UPGRADE BAR (I 阶->10->15->20->25 扩建进度条!)
            float pct = std::clamp(t.upgradeProg / std::max(0.1f, t.upgradeTotal), 0.f, 1.f);
            int nextLv = std::min(m.maxAllowedLevel(i, team), t.level + 5);
            Rect ub{-106, Y - 34, 212, 30};
            plate(ub, rgb(0x0d1a18, .95f), mint, 4);
            box(-102, Y - 10, 204, 4, rgb(0x182b27));
            box(-102, Y - 10, 204 * pct, 4, mint);
            label("扩建 " + tier(t.level) + " → " + tier(nextLv) + "  " + to_string(int(pct * 100)) + "%", 0, Y - 21, 15, mint);
        }

        // Main City Nameplate (V4 Obsidian-Gold style + Level Pill!)
        C base = team >= 0 ? rgb(factions[team].darkHex, 0.94f) : (visible ? rgb(0x2c2620, 0.93f) : rgb(0x141d2b, 0.90f));
        C trim = (target || hot || firstHint) ? gold : (team >= 0 ? rgb(factions[team].lightHex) : rgb(0x8899ad));
        float w = mother ? 214.f : 196.f, left = -w * .5f;
        plate({left, Y, w, 36}, base, trim, 5);
        int sign = mother ? 31 : q.kind == GoldMine ? 48 : i == Pass ? 40 : i == Ford ? 4 : 49;
        mark(sign, left + 21, Y + 18, 22, team >= 0 ? gold : paper, base);
        label(q.name, -10, Y + 18, 19, paper);

        // Right pill: City Level (IV 阶, I 阶, Lv.0) or Mine/Fog tag
        float rx = left + w - 34;
        if (!visible && !mother) {
            label("?", rx + 12, Y + 18, 18, muted);
        } else if (q.kind == GoldMine) {
            tile({rx - 22, Y + 6, 54, 24}, t.depleted() ? rgb(0x28161a) : rgb(0x1d180e), 4);
            label(t.depleted() ? "已采尽" : (to_string(t.oreLeft) + "金"), rx + 5, Y + 18, 13, t.depleted() ? red : gold);
        } else {
            int showLv = visible ? t.level : (mother ? 20 : t.origLevel);
            C lvBg = showLv == 0 ? rgb(0x2a1d1a) : showLv >= 20 ? rgb(0x3a2a10) : rgb(0x132030);
            C lvFg = showLv == 0 ? red : showLv >= 20 ? gold : paper;
            tile({rx - 22, Y + 6, 50, 24}, lvBg, 4);
            label(tier(showLv), rx + 3, Y + 18, showLv?19:14, lvFg);
        }

        // Wall / Gate HP bar (or Finite Gold Mine Ore Gauge!) right below nameplate
        if (visible && q.kind == GoldMine && t.oreMax > 0) {
            float bw = w - 24;
            float ratio = std::clamp(float(t.oreLeft) / float(t.oreMax), 0.f, 1.f);
            box(-bw * .5f - 2, Y + 36, bw + 4, 8, ink);
            box(-bw * .5f, Y + 38, bw * ratio, 4, t.depleted() ? red : gold);
        } else if(visible && t.level>0){
            float total=m.maximum(i)+m.inner(i),bw=w-8;
            float gate=bw*m.inner(i)/total,wall=bw-gate;
            float ratio=std::clamp(t.wall/std::max(1.f,m.maximum(i)),0.f,1.f);
            float gx=-bw*.5f;
            tile({gx-3,Y+35,bw+6,16},rgb(0x111521,.97f),3);
            if(gate>0){
                box(gx,Y+38,gate-2,9,rgb(0x503b26));
                box(gx,Y+38,(gate-2)*std::clamp(t.gate/m.inner(i),0.f,1.f),9,gold);
            }
            C health=ratio>.66f?mint:ratio>.33f?rgb(0xffb440):red;
            box(gx+gate,Y+38,wall,9,rgb(0x462c35));
            box(gx+gate,Y+38,wall*ratio,9,health);
            box(gx+gate,Y+38,wall*ratio,2,fade(paper,.57f));
            for(int j=1;j<3;j++)box(gx+gate+wall*j/3,Y+38,2,9,fade(ink,.75f));
            if(t.besiegers>0||hot){
                static const char* states[]={"外墙","裂损","危墙","内门"};
                string sTag=mother&&team>=0&&t.besiegers<2&&t.besiegers>0&&t.wall>0?"需两队合围":
                    string(states[m.damageStage(i)])+"  "+to_string(int(ceilf(t.wall+t.gate)))+" / "+to_string(int(total));
                plate({-83,Y+53,166,26},rgb(0x180e12,.94f),gold,4);
                label(sTag,0,Y+66,14,gold);
            }
        }
        pop();
    }

    void drawGoldPops() {
        for (auto &gp : war->pops) {
            if (gp.side != 0 && !war->visible(gp.x, gp.y, 0)) continue; // Strict no-leak fog!
            float a = std::clamp(1.f - gp.age / 1.4f, 0.f, 1.f);
            float py = gp.y - gp.age * 46.f;
            C c = gp.isCrystal ? violet : (gp.side == 0 ? gold : rgb(delta::factions[std::clamp(gp.side, 0, 4)].lightHex));
            tile({gp.x - 42, py - 14, 84, 28}, fade(ink, 0.85f * a), 5);
            label("+" + to_string(gp.amount) + (gp.isCrystal ? " 水晶" : " 金"), gp.x, py, 18, fade(c, a));
        }
        // Floating Anime Catchphrase Speech Bubbles above dispatched squads when DLC「全员娘化整合包」is ON!
        if (moeMode && war) {
            for (auto &mb : war->moeBubbles) {
                float a = std::clamp((mb.dur - mb.age) / 0.55f, 0.f, 1.f) * std::clamp(mb.age / 0.14f, 0.f, 1.f);
                float by = mb.y - 38.f - mb.age * 10.f;
                C ac = rgb(mandarinVoices[mb.kind].color);
                string full = "[" + string(troopDisplayName(mb.kind, true)) + "] " + mb.text;
                float bw = std::clamp(float(full.size()) * 6.4f + 26.f, 195.f, 355.f);
                Rect br{mb.x - bw * 0.5f, by - 16.f, bw, 30.f};
                tile(br, fade(rgb(0x160e1e), 0.92f * a), 7);
                g.drawRectOutline(br.x, br.y, br.w, br.h, fade(ac, 0.90f * a), 1.4f);
                poly(fade(ac, 0.90f * a), {{mb.x - 6, by + 14}, {mb.x + 6, by + 14}, {mb.x, by + 21}});
                label(full, mb.x, by - 1.f, 13.f, fade(paper, a));
            }
        }
    }

#include "siege.inc"
#include "deck.inc"















