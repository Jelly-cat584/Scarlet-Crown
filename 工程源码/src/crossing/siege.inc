    // Distinct architectural castles per faction + True Individual 3-View Soldier Rendering (independent positions,
    // independent duels on roads, individual HP/deaths, individual arrows, & wooden gold minecarts!)
    #include "rampart.inc"
    void cityBuilding(int i, bool seen) {
        using namespace delta;
        auto &m = *war;
        auto &t = m.t[i];
        auto &q = city[i];
        float x = q.x, y = q.y;
        int owner = seen ? t.owner : (m.isMother(i) ? i : -1);
        int lv = seen ? t.level : (m.isMother(i) ? 20 : t.origLevel);
        bool mother = m.isMother(i) && (owner == i || !seen);
        C tint = seen ? rgb(0xffffff) : rgb(0x88a0b8, .88f);

        if (q.kind == GoldMine) {
            float w = 156, h = 120;
            oval(x + 8, y + 6, w * .52f, 20, fade(ink, .25f));
            oval(x, y, w * .48f, 16, fade(ink, .36f));
            C mineTint = t.depleted() ? rgb(0x6c727c, 0.92f) : tint;
            sprite("outposts10", {x - w * .5f, y + 16 - h, w, h}, {.497f, .532f, .497f, .429f}, mineTint);
            if (seen && !t.depleted()) {
                for (int k = 0; k < 3; k++) {
                    float p = now * 2.4f + k * 2.1f;
                    star(x - 28 + k * 28, y - 28 + 12 * cosf(k * 3), std::max(0.f, 7.f * sinf(p)), gold, 4);
                }
            }
            if (owner >= 0 && seen) {
                C fc = rgb(factions[owner].colorHex);
                flag(x - 68, y + 6, fc, .66f, -1);
                if (t.tower()) flag(x + 68, y + 6, fc, .66f, 1);
            }
            return;
        }

        if (seen && lv == 0) {
            float w = 158, h = 132;
            oval(x + 8, y + 6, w * .50f, 20, fade(ink, .25f));
            oval(x, y, w * .46f, 16, fade(ink, .36f));
            Rect uv = t.rebuilding ? Rect{.510f, .068f, .476f, .412f} : Rect{.014f, .064f, .474f, .414f};
            sprite("subruin11", {x - w * .5f, y + 18 - h, w, h}, uv, tint);
            if(t.collapse>0)rampart(i,x,y);
            if (t.rebuilding && t.claim >= 0) {
                C fc = rgb(factions[t.claim].colorHex);
                flag(x - 64, y + 8, fc, .60f, -1);
                for (int j = 0; j < 4; j++) {
                    float p = fmodf(now * 1.1f + j * .25f, 1.f);
                    oval(x - 35 + j * 24, y - 25 - p * 34, 5 * (1 - p), 5 * (1 - p), fade(paper, .65f * (1 - p)));
                    if (j % 2 == 0) star(x - 20 + j * 22, y - 48 - p * 18, 6 * (1 - p), gold, 4);
                }
            }
            return;
        }

        float maxW = std::max(1.f, m.maximum(i));
        float wallRatio = seen ? (t.wall / maxW) : 1.f;
        float gateRatio = (seen && m.inner(i) > 0) ? (t.gate / m.inner(i)) : 1.f;
        float lvScale = mother ? 1.0f : (0.82f + 0.011f * std::clamp(lv, 5, 25));
        float w = (mother ? 228.f : 186.f) * lvScale;
        float h = (mother ? 186.f : 158.f) * lvScale;

        oval(x + 10, y + 6, w * .52f, 26 * lvScale, fade(ink, .26f));
        oval(x, y, w * .48f, 22 * lvScale, fade(ink, .38f));

        C dmgTint = (seen && wallRatio <= 0.f) ? rgb(0xffd7c2) : tint;
        if (m.isWonderCity(i) && lv > 0) {
            // ANCIENT SUN-CLOCKWORK WONDER TEMPLE (太阳古殿 · 奇观 — hand-painted marble & golden armillary sanctuary!)
            float ww = 372.f, wh = 317.f;
            float pulse = 0.5f + 0.5f * sinf(now * 2.8f);
            oval(x, y - 28, 169, 76, fade(gold, 0.14f + 0.08f * pulse));
            oval(x, y - 48, 72, 46, fade(rgb(0x66e6ff), 0.16f + 0.07f * pulse));
            if (!wonderTempleArt({x - ww * 0.5f, y + 32 - wh, ww, wh}, dmgTint)) {
                castleTierArt(4, {x - ww * 0.45f, y + 24 - wh * 0.85f, ww * 0.9f, wh * 0.85f}, dmgTint);
            }
            if (seen) {
                star(x, y - 92 + 5 * sinf(now * 3.5f), 11.f + 2.f * pulse, rgb(0x9ceeff), 4);
                star(x, y - 92 + 5 * sinf(now * 3.5f), 6.f, paper, 4);
            }
        } else if (seen && owner >= 0 && t.works == CrystalTower && !mother) {
            // Remodeled MAGIC CRYSTAL TOWER (魔法水晶塔 — low HP/def, glowing arcane crystal spire!)
            float cw = 152.f, ch = 166.f;
            oval(x, y - 48, 54, 42, fade(violet, 0.20f + 0.08f * sinf(now * 3.5f)));
            castleTierArt(5, {x - cw * 0.5f, y + 20 - ch, cw, ch}, dmgTint);
            star(x, y - ch + 32 + 4 * sinf(now * 4.f), 11.f, violet, 4);
            star(x, y - ch + 32 + 4 * sinf(now * 4.f), 6.f, paper, 4);
        } else if (owner == 0) {
            if (mother) {
                // Player Mother City visually evolves across 5 bespoke architecture tiers as its level climbs!
                int tierCell = std::clamp((lv - 5) / 5, 0, 4);
                castleTierArt(tierCell, {x - w * .54f, y + 24 - h * 1.06f, w * 1.08f, h * 1.08f}, dmgTint);
            } else {
                sprite("factions11", {x - w * .5f, y + 22 - h, w, h}, {.005f, .018f, .490f, .460f}, dmgTint);
            }
        } else if (owner == 1) {
            if (mother) sprite("crowns10", {x - w * .5f, y + 24 - h, w, h}, {.505f, .001f, .495f, .48f}, dmgTint);
            else sprite("factions11", {x - w * .5f, y + 22 - h, w, h}, {.506f, .014f, .488f, .464f}, dmgTint);
        } else if (owner == 2) {
            if (mother) sprite("factions11", {x - w * .5f, y + 24 - h, w, h}, {.006f, .522f, .488f, .465f}, dmgTint);
            else sprite("subruin11", {x - w * .5f, y + 22 - h, w, h}, {.022f, .519f, .458f, .464f}, dmgTint);
        } else if (owner == 3) {
            if (mother) sprite("factions11", {x - w * .5f, y + 24 - h, w, h}, {.514f, .500f, .472f, .485f}, dmgTint);
            else sprite("subruin11", {x - w * .5f, y + 22 - h, w, h}, {.519f, .511f, .458f, .473f}, dmgTint);
        } else {
            Rect uv = (i == Grove) ? Rect{0, .129f, .497f, .295f}
                    : (i == Ford)  ? Rect{.50f, .042f, .496f, .391f}
                    : (i == Pass)  ? Rect{.035f, .484f, .433f, .493f}
                    : Rect{.014f, .064f, .474f, .414f};
            sprite((i == Grove || i == Ford || i == Pass) ? "outposts10" : "subruin11", {x - w * .46f, y + 18 - h * .76f, w * .92f, h * .76f}, uv, tint);
        }

        if(seen&&(wallRatio<.999f||t.besiegers||mother||t.defenderCount))rampart(i,x,y);

        // Bastion Fort heavy defense ring & Arrow Tower watch-emblem
        if (seen && owner >= 0 && t.bastion()) {
            ring(x, y + 4, w * 0.54f, 26, fade(gold, 0.72f), 3.f);
            seal(1, x + w * 0.42f, y - 24, 15, gold);
        } else if (seen && owner >= 0 && t.tower()) {
            seal(2, x + w * 0.42f, y - 24, 15, blue);
        }
        // Compact Castle Annex mini-tokens tucked cleanly along castle flank (养鸡场/采石场/铁匠铺/磨坊/马厩)
        if (seen && owner == 0 && m.unlockedAnnexSlots(i) > 0) {
            int slots = m.unlockedAnnexSlots(i);
            int drawn = 0;
            for (int sl = 0; sl < slots; ++sl) {
                if (t.annexes[sl] == NoAnnex) continue;
                float ax = x - w * 0.46f - 14.f + drawn * 24.f;
                float ay = y - 16.f - drawn * 16.f;
                oval(ax, ay, 11.5f, 11.5f, ink);
                oval(ax, ay, 9.5f, 9.5f, rgb(0x1b2b3e));
                ring(ax, ay, 9.5f, 9.5f, gold, 1.3f);
                mark(annexMark[t.annexes[sl]], ax, ay, 13.f, gold, ink);
                ++drawn;
            }
        }

        if (owner >= 0 && seen && !mother) {
            C fc = rgb(factions[owner].colorHex);
            flag(x - w * .44f, y + 8, fc, .56f, -1);
            if (t.tower() || lv >= 15) flag(x + w * .44f, y + 8, fc, .56f, 1);
        }
        if (seen && t.upgrading) {
            for (int j = 0; j < 5; j++) {
                float p = fmodf(now * 1.25f + j * .2f, 1.f);
                star(x - 45 + j * 22, y - 35 - p * 42, 7 * (1 - p), gold, 4);
            }
        }
        if (seen && gateRatio <= 0 && m.inner(i) > 0) {
            oval(x, y - 16, 15, 15, ink); box(x - 15, y - 16, 30, 20, ink);
        }
        if (seen && wallRatio < .35f) {
            for (int z : {-1, 1}) {
                float xx=x+z*m.frontage(i)*.69f, yy=y-10;
                for (int j = 0; j < 7; j++) {
                    float hp = fmodf(m.clock * .45f + j * .14f + z * .12f + 1, 1.f);
                    oval(xx + 16 * hp + 8 * sinf(hp * 5 + j), yy - hp * 64, 7 + 10 * hp, 9 + 9 * hp, fade(ink, .24f * (1 - hp)));
                    oval(xx + 6 * sinf(j * 4), yy + 6 - hp * 34, 6 * (1 - hp), 12 * (1 - hp), fade(hp < .4f ? gold : red, .82f));
                }
            }
        }
    }

    void volley(Pt a, Pt b, float h, C tint, bool heavy = false) {
        if (h < 0 || h > 1) return;
        float x = std::lerp(a.x, b.x, h), y = std::lerp(a.y, b.y, h) - sinf(h * 3.14159f) * (heavy ? 64 : 30);
        float dx = (b.x - a.x), dy = (b.y - a.y) - cosf(h * 3.14159f) * (heavy ? 195 : 92);
        float r = std::max(1.f, range(dx, dy));
        line(x, y, x - 17 * dx / r, y - 17 * dy / r, ink, heavy ? 6.f : 3.2f);
        line(x, y, x - 14 * dx / r, y - 14 * dy / r, tint, heavy ? 3.8f : 1.8f);
        oval(x, y, heavy ? 4.f : 2.f, heavy ? 4.f : 2.f, paper);
        if (h > .88f) star(b.x, b.y, 6, gold, 5);
    }

    void fortressFire() {
        auto &m = *war;
        for (int i = 0; i < delta::N; i++) {
            auto &c = m.t[i];
            auto &q = delta::city[i];
            auto *target = m.byId(c.shot);
            if (!target || !m.visible(q.x, q.y) || !m.visible(target->x(), target->y())) continue;
            auto v = unitPoint(*target);
            int arrows = std::clamp(1 + c.level / 6 + (c.tower() ? 1 : 0), 1, 4);
            C col = c.owner >= 0 ? rgb(delta::factions[c.owner].lightHex) : gold;
            for (int j = 0; j < arrows; j++) {
                float off = (j - (arrows - 1) * .5f) * 28.f;
                volley({q.x + off, q.y - 68}, {v.x + off * .35f, v.y}, (1.35f - m.gun[i] - .07f * j) / .56f, col, c.tower() || c.level >= 15);
            }
        }
        // Render all individual arrow/spell projectiles fired by independent soldiers!
        for (auto &pr : m.projectiles) {
            if (!m.visible(pr.x0, pr.y0) && !m.visible(pr.x1, pr.y1)) continue;
            C col = rgb(delta::factions[pr.side].lightHex);
            volley({pr.x0, pr.y0}, {pr.x1, pr.y1}, pr.age / std::max(0.05f, pr.dur), col, pr.heavy);
        }
    }

    // Circular Liquid-Level Squad Medallions + Card-Style Stacking at Castles & Marching Columns!
    // Solves garrison clutter beside castles AND lets players select & march stacked groups effortlessly!
    void squadLabels() {
        using namespace delta;
        auto &m = *war;
        float scale = std::clamp(1.f / std::sqrt(magnify), 0.78f, 1.38f);
        float orbR = 20.f;

        // Helper: compute visual liquid fill ratio (combining living soldier ratio + HP ratio)
        auto liquidFill = [&](const Unit &u) {
            float hpR = std::clamp(u.hp / std::max(1.f, m.health(u)), 0.f, 1.f);
            float cntR = float(u.livingCount()) / std::max(1, ranks(u.k));
            return std::clamp(hpR * 0.55f + cntR * 0.45f, 0.04f, 1.f);
        };

        // 1. CASTLE GARRISON MINIATURE FLAGS (取消大圆框！驻军改为一排精致小旗子，拉到哪就走到哪！)
        for (int ci = 0; ci < N; ++ci) {
            if (!m.activeCity[ci]) continue;
            vector<const Unit*> garr;
            for (auto &u : m.units) {
                if (u.livingCount() == 0 || !m.isGarrisoned(u) || u.at != ci) continue;
                if (u.side != 0 && !m.visible(city[ci].x, city[ci].y)) continue;
                garr.push_back(&u);
            }
            if (garr.empty()) continue;

            float baseX = city[ci].x, baseY = city[ci].y + 52.f;
            if (baseX + 160 < camX || baseX - 160 > worldX(1600) || baseY + 80 < worldY(78) || baseY - 80 > worldY(852)) continue;

            bool friendly = (garr.front()->side == 0);
            int n = int(garr.size());
            float step = std::min(48.f * scale, (2.f * std::min(baseX, WORLD_W - baseX) - 142.f * scale) / std::max(1, n - 1));
            float startX = baseX - (n - 1) * step * 0.5f;
            baseY = std::clamp(baseY, worldY(112) + 22 * scale, worldY(837) - 22 * scale);

            vector<int> stackIds;
            for (auto *u : garr) if (u->side == 0) stackIds.push_back(u->id);

            for (int j = 0; j < n; ++j) {
                const Unit *u = garr[j];
                float cx = startX + j * step;
                float cy = baseY;
                bool active = (u->side == 0 && selected(u->id));
                bool hot = (hoverUnit == u->id);
                Rect hit{(cx - 22.f * scale - camX) * magnify, 78.f + (cy - 44.f * scale - camY) * magnify,
                         56.f * scale * magnify, 62.f * scale * magnify};
                if (hover(hit) && my > 79 && my < 852 && !paused && !worksOpen) {
                    hot = true;
                    hoverUnit = u->id;
                    if (u->side == 0) {
                        hint = "小队旗帜 · " + string(troop[u->k].name) + " " + to_string(u->livingCount()) + "人（按住小旗直接拖向任意城池、金矿、野怪或空地！）";
                    }
                }
                C silk = (u->side == 0) ? rgb(0x4ec8ff) : rgb(factions[std::clamp(u->side, 0, 4)].colorHex);
                float tilt = (active && drag) ? 14.f : (hot ? 6.f : 0.f);
                push(cx, cy - (hot || active ? 4.f * scale : 0.f), scale);
                squadPennant(0, 0, liquidFill(*u), silk, u->k == keeper ? 31 : emblem(u->k),
                             u->livingCount(), active, hot, u->k == minerKind, u->vetRank, tilt);
                pop();
                if (u->side == 0 && aimSpell < 0 && my > 79 && my < 852) {
                    bind(hit, [this, id = u->id] { cardPick(id); });
                }
            }

            // Compact Whole-Garrison Flag Handle ("全军×N")
            if (friendly && stackIds.size() >= 2 && aimSpell < 0) {
                float sx = startX + (n - 1) * step + 56.f * scale;
                float sy = baseY - 12.f * scale;
                Rect sHit{(sx - 30.f * scale - camX) * magnify, 78.f + (sy - 14.f * scale - camY) * magnify,
                          60.f * scale * magnify, 28.f * scale * magnify};
                bool sHot = hover(sHit) && my > 79 && my < 852;
                bool allSel = true;
                for (int id : stackIds) if (!selected(id)) { allSel = false; break; }
                push(sx, sy, scale);
                g.drawHollowButton({-30, -13, 60, 26}, "全军×" + to_string(stackIds.size()), sHot, allSel, false, 12);
                pop();
                if (sHot) { hoverUnit = stackIds.front(); hint = "按住【全军×" + to_string(stackIds.size()) + "】直接拖动城内全部小队一起行军！"; }
                bind(sHit, [this, stackIds] { selectStack(stackIds); });
            }
        }

        // 2. FIELD / MARCHING / COMBAT SQUAD MINIATURE FLAGS (每队一面飘动小旗，彻底告别大圆框！)
        struct FieldItem { const Unit *u; float x, y; Position pt; };
        vector<FieldItem> field;
        for (auto &pt : screens) {
            auto *u = m.byId(pt.id);
            if (!u || m.isGarrisoned(*u)) continue;
            if (u->side != 0 && !m.visible(pt.x, pt.y)) continue;
            float liftY = (u->k == dragonKind) ? 148.f : (pt.halfH + 26.f);
            if(!u->shift&&!u->freeMove&&u->road<0&&!u->posted&&u->k!=dragonKind&&
               (u->defending||m.storm(*u)||m.t[u->at].rebuilding||m.t[u->at].collapse>0)){
                auto &q=city[u->at];
                float offset=m.frontage(u->at)+56;
                field.push_back({u,q.x+(u->defending?-offset:offset),q.y-52,pt});
            }else if(u->shift){
                auto &q=city[u->mineNode];field.push_back({u,q.x+96,q.y-22,pt});
            }else field.push_back({u, pt.x, pt.y - liftY, pt});
        }

        vector<bool> used(field.size(), false);
        for (size_t i = 0; i < field.size(); ++i) {
            if (used[i]) continue;
            used[i] = true;
            vector<size_t> grp{i};
            for (size_t j = i + 1; j < field.size(); ++j) {
                if (used[j] || field[j].u->side != field[i].u->side) continue;
                if (range(field[j].x - field[i].x, field[j].y - field[i].y) < 72.f) {
                    used[j] = true;
                    grp.push_back(j);
                }
            }
            float gx = 0, gy = 0;
            for (size_t idx : grp) { gx += field[idx].x; gy += field[idx].y; }
            gx /= grp.size(); gy /= grp.size();
            gy = std::clamp(gy, worldY(108) + 22 * scale, worldY(843) - 18 * scale);
            if (gx + 100 < camX || gx - 100 > worldX(1600)) continue;

            int gn = int(grp.size());
            float step = (gn <= 1) ? 0.f : 36.f * scale;
            float startX = gx - (gn - 1) * step * 0.5f;
            vector<int> grpIds;
            for (size_t idx : grp) if (field[idx].u->side == 0) grpIds.push_back(field[idx].u->id);

            for (int k = 0; k < gn; ++k) {
                const Unit *u = field[grp[k]].u;
                float cx = startX + k * step;
                float cy = gy;
                bool active = (u->side == 0 && selected(u->id));
                bool isLead = (m.leader == u->id);
                bool hot = (hoverUnit == u->id);
                C silk = (u->side == 0) ? rgb(0x4ec8ff) : rgb(factions[std::clamp(u->side, 0, 4)].colorHex);

                Rect hit{(cx - 22.f * scale - camX) * magnify, 78.f + (cy - 44.f * scale - camY) * magnify,
                         56.f * scale * magnify, 62.f * scale * magnify};
                if (hover(hit) && my > 79 && my < 852 && !paused && !worksOpen) { hot = true; hoverUnit = u->id; }

                float tilt = (active && drag) ? 14.f : (hot ? 6.f : 0.f);
                push(cx, cy - (active || hot ? 4.f * scale : 0.f), scale);
                squadPennant(0, 0, liquidFill(*u), silk, u->k == keeper ? 31 : emblem(u->k),
                             u->k == dragonKind ? int(u->hp) : u->livingCount(), active || isLead, hot,
                             u->k == minerKind, u->vetRank, tilt);
                if (u->shift) {
                    int carts=0;for(auto &v:u->men)if(v.alive()&&v.load)carts++;
                    label("运矿×" + to_string(carts), 8, -50, 11.5f, gold);
                } else if (u->defending) {
                    label("守城", 8, -50, 11.5f, crown::Palette::GoldAccent);
                } else if (inForest(u->x(), u->y())) {
                    label("隐蔽", 8, -50, 11.5f, mint);
                }
                if (isLead) star(-10, -52, 7.f, gold);
                pop();

                if (u->side == 0 && aimSpell < 0 && my > 79 && my < 852) {
                    bind(hit, [this, id = u->id, grpIds, isTop = (k == gn - 1 && gn > 1)] {
                        if (isTop && grpIds.size() > 1 && additive) selectStack(grpIds);
                        else cardPick(id);
                    });
                }
            }
        }
    }

    // Render Per-Stage Unique Wild Monsters & Guardian Treasure Chests!
    void drawWildCamps() {
        using namespace delta;
        auto &m = *war;
        for (auto &wc : m.wilds) {
            bool vis = m.visible(wc.x, wc.y) || m.isExplored(wc.x, wc.y);
            if (!vis && !m.tutorial) continue;
            if (wc.x + 120 < camX || wc.x - 120 > worldX(1600) || wc.y + 120 < worldY(78) || wc.y - 120 > worldY(852)) continue;
            const auto &wm = wildCatalog[std::clamp(wc.species, 0, 9)];
            C accent = rgb(wm.colHex);
            // Ornate treasure chest tucked slightly behind the guardian monster!
            drawTreasureChest(wc.x + 34.f, wc.y - 16.f, wc.looted, accent);
            if (wc.alive) {
                drawWildMonster(wc.species, wc.x, wc.y, wc.hp / std::max(1.f, wc.maxhp), wc.face, wc.swing, wc.flash, accent);
                bool hot = (targetWild(mx, my) == wc.id);
                if (hot) {
                    ring(wc.x, wc.y, 44, 20, gold, 2.2f);
                    hint = string("野怪【") + wm.name + "】· 击杀获大量升级经验并开启背后秘宝（+" + to_string(wc.goldLoot) + "金 +" + to_string(wc.crystalLoot) + "晶）！拖动小队旗帜即可讨伐";
                }
                // Minimal Hollow-Knight nameplate above wild lair
                float ny = wc.y - 96.f;
                const char *wn = wildDisplayName(wc.species, moeMode);
                tile({wc.x - 68, ny - 13, 136, 24}, rgb(0x070c16, 0.88f), 4);
                g.drawRectOutline(wc.x - 68, ny - 13, 136, 24, fade(hot ? gold : accent, 0.72f), 1.f);
                label(string(wn ? wn : wm.name) + " · " + to_string(wc.goldLoot) + "金", wc.x, ny - 1, 12.5f, hot ? gold : crown::Palette::IvoryText);
            } else if (wc.deathAge < 0.75f) {
                float a = 1.f - wc.deathAge / 0.75f;
                oval(wc.x, wc.y - 12, 28 * a, 12 * a, fade(accent, 0.45f * a));
            }
        }
    }

    void formations() {
        using namespace delta;
        auto &m = *war;
        screens.clear();

        struct DrawMan { const Unit *u; const Man *man; };
        vector<DrawMan> list;
        list.reserve(256);

        // Compute true per-squad bounding boxes from live independent individuals & bind click/hover
        for (auto &u : m.units) {
            if (u.livingCount() == 0) continue;
            // Garrisoned squads stay cleanly INSIDE the castle walls (represented by Stackable Circular Blue Liquid Medallions!)
            if (m.isGarrisoned(u)) {
                if (u.side == 0 || m.visible(city[u.at].x, city[u.at].y)) {
                    screens.push_back({u.id, city[u.at].x, city[u.at].y + 42.f, 24.f, 18.f});
                }
                if(m.mounted(u))for(auto &man:u.men)if(man.alive()&&(u.side==0||m.visible(man.x,man.y)))list.push_back({&u,&man});
                continue;
            }
            bool anyVisible = false;
            float left = 1e9f, right = -1e9f, top = 1e9f, bottom = -1e9f;
            for (auto &man : u.men) {
                if (!man.alive()) {
                    if (man.deathAge < 0.72f && (u.side == 0 || m.visible(man.x, man.y))) list.push_back({&u, &man});
                    continue;
                }
                if (u.side == 0 || m.visible(man.x, man.y)) {
                    anyVisible = true;
                    list.push_back({&u, &man});
                    left = std::min(left, man.x); right = std::max(right, man.x);
                    top = std::min(top, man.y); bottom = std::max(bottom, man.y);
                }
            }
            if (!anyVisible) continue;

            if(u.shift){
                // Give each cart a local hit box. Avoid capturing clicks along the entire road.
                for(auto &v:u.men)if(!u.side&&v.alive()&&aimSpell<0&&targetCity(mx,my)<0){
                    Rect r{(v.x-camX-14)*magnify,78+(v.y-camY-33)*magnify,28*magnify,40*magnify};
                    if(hover(r))hint="矿兵 "+to_string(v.idx+1)+" 号   ·   已交 "+to_string(v.delivered)+" 金";
                    bind(r,[this,id=u.id,j=v.idx]{pick(id,true);member=j;});
                }
                auto &q=city[u.mineNode];left=q.x-24;right=q.x+24;top=q.y;bottom=q.y+31;
            }
            Position pt{u.id, (left + right) * .5f, (top + bottom) * .5f + 12.f,
                        std::max(26.f, (right - left) * .5f + 16.f),
                        std::max(14.f, (bottom - top) * .5f + 8.f)};
            screens.push_back(pt);

            float X = pt.x, Y = pt.y - 12.f, W = pt.halfW, H = pt.halfH;
            if (X + W >= camX && X - W <= worldX(1600) && Y + H >= worldY(78) && Y - H <= worldY(852)) {
                bool active = (u.side == 0 && selected(u.id));
                Rect rect{(X - W - camX) * magnify, 78.f + (Y - H - 30 - camY) * magnify, 2 * W * magnify, (2 * H + 52) * magnify};
                if (u.side == 0 && aimSpell < 0 && my > 79 && my < 852 && (additive || targetCity(mx, my) < 0)) {
                    if (hover(rect)) {
                        hoverUnit = u.id;
                        hint = string(troop[u.k].name) + " · " + to_string(u.livingCount()) + "人  " + activity(u) +
                               (u.defending ? " [守城优势]" : "") + "  拖到金矿/城镇/迷雾探路";
                    }
                    bind(rect, [this, id = u.id] { pick(id, true); });
                }
                if (u.side != 0 && hover(rect) && !chosen && aimSpell < 0 && my >= 79 && my < 852) {
                    hint = string(factions[u.side].name) + " · " + troop[u.k].name + " " + to_string(u.livingCount()) + "人  " + activity(u);
                }
                if (active || m.leader == u.id) {
                    // Subtle soft floor sheen only (NO big ugly circle/ring around the squad!)
                    oval(X, Y + 4, std::min(28.f, W * 0.65f), 8.f, fade(gold, .16f));
                }
            }
        }

        // Depth-sort EVERY independent individual across ALL squads & factions by Y so duels interleave naturally!
        std::stable_sort(list.begin(), list.end(), [](const DrawMan &a, const DrawMan &b) {
            return a.man->y < b.man->y;
        });

        for (auto &dm : list) {
            const Unit &u = *dm.u;
            const Man &man = *dm.man;
            if (man.x + 80 < camX || man.x - 80 > worldX(1600) || man.y + 80 < worldY(78) || man.y - 100 > worldY(852)) continue;

            if (!man.alive()) {
                // Individual fallen soldier fades right where they fought!
                float h = std::clamp(1.f - man.deathAge / 0.72f, 0.f, 1.f);
                oval(man.x, man.y, 12 * h, 5 * h, fade(ink, h * .55f));
                for (int k = 0; k < 3; k++) oval(man.x + 11 * cosf(k * 2.3f) * (1 - h), man.y - (1 - h) * (10 + 7 * k), 4 * h, 4 * h, fade(paper, h));
                continue;
            }
            if (man.inTunnel) {
                // Miner ducking inside dark mine cave mouth!
                oval(man.x, man.y - 6, 7, 5, fade(gold, 0.45f));
                continue;
            }

            // Compute individual's OWN 3-view facing from their personal aim/target/walk vector!
            float adx = man.aimX, ady = man.aimY;
            if (range(adx, ady) < 0.05f) { adx = u.aimX; ady = u.aimY; }
            int viewDir = 0;
            if (std::abs(ady) > std::abs(adx) * 0.92f) viewDir = (ady > 0) ? 1 : 2;
            float dir = (adx < 0 ? -1.f : 1.f);
            float spd = range(man.vx, man.vy);

            Soldier body{u.id * 20 + man.idx, u.k, u.side, man.x, man.y, man.hp, man.maxhp, 0, 0};
            body.face = dir;
            body.viewDir = viewDir;
            body.vetRank = std::max(u.vetRank, man.rank);
            body.defending = u.defending;
            body.mining = (u.shift && man.dig>0 && !man.load);
            body.hasBag = (u.shift && man.load>0);
            body.pushingCart = (u.shift && man.load>0);
            body.sieging = man.atWall && m.storm(u) && city[u.at].kind != GoldMine;
            body.building = (!u.freeMove && u.road < 0 && !u.posted && m.t[u.at].owner < 0 && m.t[u.at].level == 0 && m.t[u.at].rebuilding && m.t[u.at].claim == u.side);
            body.phase = m.clock * 10.f + man.idx * 0.85f;
            body.pace = u.stun > 0 ? 0.f : std::clamp(spd / 45.f, 0.f, 1.f);
            body.wind = std::clamp(man.swing, 0.f, 0.38f);
            body.flash = std::max(0.f, man.flash);
            body.ward = u.ward;
            body.stun = u.stun;
            body.fury = u.buff;
            body.block = u.guard || ((u.k == 1 || u.k == 14 || (u.defending && troop[u.k].reach<=170)) && u.fighting && man.swing <= 0.f);
            if (spd < 5.f) body.y += 0.7f * sinf(m.clock * 3.5f + u.id + man.idx);

            if(chosen==u.id && man.idx==member && !drag){
                ring(man.x,man.y,15,7,gold,2.5f);
                float y=man.y-55+2*sinf(now*4);
                poly(ink,{{man.x-8,y},{man.x+8,y},{man.x,y+10}});
                poly(gold,{{man.x-6,y+1},{man.x+6,y+1},{man.x,y+8}});
            }
            soldier(body, false, m.mounted(u)?.39f:u.k == keeper ? .64f : .45f);
            if(u.shift && (man.load||man.dig>0)){
                if(man.load){oval(man.x,man.y-42,5,5,ink);oval(man.x,man.y-43,4,4,gold);}
                else{box(man.x-11,man.y-41,22,5,ink);box(man.x-10,man.y-40,20*man.dig,3,gold);}
            }
        }

        fortressFire();wallSparks();
    }







