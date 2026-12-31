#pragma once
#include "game_logic.hpp"
#include "gl_text_art.hpp"
#include "audio_engine.hpp"
#include "battle_art.hpp"
#include <cmath>
#include <sstream>
#include <iomanip>

namespace crown {

inline Color4 rarityColor(Rarity r) {
    switch (r) {
        case Rarity::Common:    return {0.82f, 0.82f, 0.84f, 0.95f};
        case Rarity::Uncommon:  return {0.36f, 0.88f, 0.52f, 0.98f};
        case Rarity::Rare:      return {0.36f, 0.72f, 1.00f, 1.00f};
        case Rarity::Epic:      return {0.78f, 0.44f, 0.98f, 1.00f};
        case Rarity::Legendary: return {1.00f, 0.78f, 0.24f, 1.00f};
    }
    return Palette::IvoryText;
}

struct AmbientMote {
    float x, y, vx, vy, r, alpha, phase;
};

struct BoardMetrics {
    float left = 0, top = 0, tileW = 72, tileH = 60;
    float boardW = 1008, boardH = 600;
    float centerX = 800, centerY = 420;
    float shakeX = 0, shakeY = 0;

    // 14x10 slightly angled tabletop battlefield projection
    void boardToScreen(float bx, float by, float& sx, float& sy) const {
        float ny = by / (float)BOARD_H;
        float persp = 0.90f + 0.10f * ny;
        float relX = (bx - BOARD_W * 0.5f) * tileW * persp;
        float relY = (by - BOARD_H * 0.5f) * tileH * (0.94f + 0.06f * ny);
        sx = centerX + relX + shakeX;
        sy = centerY + relY + shakeY;
    }

    bool screenToTile(float sx, float sy, Vec2i& outTile) const {
        float bestD = 1e9f;
        Vec2i best{-1, -1};
        for (int y = 0; y < BOARD_H; ++y) {
            for (int x = 0; x < BOARD_W; ++x) {
                float cx, cy;
                boardToScreen(x + 0.5f, y + 0.5f, cx, cy);
                float d = std::hypot((sx - cx) / std::max(1.0f, tileW), (sy - cy) / std::max(1.0f, tileH));
                if (d < 0.62f && d < bestD) { bestD = d; best = {x, y}; }
            }
        }
        if (best.x >= 0) { outTile = best; return true; }
        return false;
    }
};

struct BattleHUDRects {
    Rect startBtn, pauseBtn, bestiaryBtn, menuBtn, retreatBtn, retryBtn, mapBtn, bestiaryAlertBtn;
    Rect skipLessonBtn, crownBtn;
    Rect easterRingRect, easterSheepRect; // Hidden classic movie/game Easter Egg props on Battlefield!
    std::vector<Rect> spellRects;      // 5 manual drag-and-drop player spells!
    std::vector<Rect> beltRects;       // 4 consumables
    std::vector<std::pair<Rect, int>> portraitRects; // LoL-style hero portraits -> unit uid!
};

class BattleView {
public:
    void initMotes() {
        motes_.clear();
        for (int i = 0; i < 48; ++i) {
            motes_.push_back({
                (float)(std::rand() % 1000) / 1000.0f,
                (float)(std::rand() % 1000) / 1000.0f,
                (((float)(std::rand() % 100) / 100.0f) - 0.5f) * 0.015f,
                -0.010f - ((float)(std::rand() % 100) / 100.0f) * 0.018f,
                1.5f + ((float)(std::rand() % 100) / 100.0f) * 2.4f,
                0.22f + ((float)(std::rand() % 100) / 100.0f) * 0.42f,
                (float)(std::rand() % 628) / 100.0f
            });
        }
    }

    BoardMetrics computeMetrics(int winW, int winH, const GameState& gs) const {
        BoardMetrics m;
        float availW = winW - 340.0f;  // Leaves room for right LoL Champion Inspector!
        float availH = winH - 245.0f;  // Room for top objective header & bottom LoL Party + Spell Dock!
        m.tileW = std::clamp(availW / (float)BOARD_W, 56.0f, 84.0f);
        m.tileH = std::clamp(availH / (float)BOARD_H, 48.0f, 68.0f);
        m.tileW = std::min(m.tileW, m.tileH * 1.24f);
        m.boardW = m.tileW * BOARD_W;
        m.boardH = m.tileH * BOARD_H;
        m.centerX = (winW - 255.0f) * 0.5f + 10.0f;
        m.centerY = winH * 0.468f;
        m.left = m.centerX - m.boardW * 0.5f;
        m.top  = m.centerY - m.boardH * 0.5f;
        if (gs.shakeTimer > 0.0f) {
            float k = gs.shakeTimer * 4.5f;
            m.shakeX = std::sin(k * 23.0f) * gs.shakeAmp * std::min(1.0f, gs.shakeTimer * 5.0f);
            m.shakeY = std::cos(k * 19.0f) * gs.shakeAmp * std::min(1.0f, gs.shakeTimer * 5.0f);
        }
        return m;
    }

    void update(GameState& gs, AudioEngine& audio, float rawDt, float totalTime) {
        if (gs.toastTimer > 0.0f) gs.toastTimer = std::max(0.0f, gs.toastTimer - rawDt);
        if (gs.bestiaryAlertTimer > 0.0f) gs.bestiaryAlertTimer = std::max(0.0f, gs.bestiaryAlertTimer - rawDt);

        for (auto& m : motes_) {
            m.x += m.vx * rawDt; m.y += m.vy * rawDt;
            if (m.y < -0.05f) { m.y = 1.05f; m.x = (float)(std::rand() % 1000) / 1000.0f; }
            if (m.x < -0.05f) m.x = 1.05f;
            if (m.x > 1.05f) m.x = -0.05f;
        }

        if (gs.overlay != OverlayKind::None) return;
        if (gs.shakeTimer > 0.0f) gs.shakeTimer = std::max(0.0f, gs.shakeTimer - rawDt);
        if (gs.hitstopTimer > 0.0f) { gs.hitstopTimer = std::max(0.0f, gs.hitstopTimer - rawDt); return; }

        float dt = rawDt * gs.settings.gameSpeed;

        for (auto& u : gs.units) {
            if (u.flashTimer > 0.0f) u.flashTimer = std::max(0.0f, u.flashTimer - rawDt);
            u.attackLungeX *= std::exp(-12.0f * rawDt);
            u.attackLungeY *= std::exp(-12.0f * rawDt);
            if (!gs.hasActiveWalk || gs.activeWalk.uid != u.uid) {
                u.rollDeg *= std::exp(-14.0f * rawDt);
                u.hopHeight *= std::exp(-14.0f * rawDt);
                u.scaleX += (1.0f - u.scaleX) * std::min(1.0f, rawDt * 12.0f);
                u.scaleY += (1.0f - u.scaleY) * std::min(1.0f, rawDt * 12.0f);
            }
        }

        for (auto& ft : gs.floatTexts) ft.age += rawDt;
        gs.floatTexts.erase(std::remove_if(gs.floatTexts.begin(), gs.floatTexts.end(),
            [](const FloatingText& f) { return f.age >= f.maxAge; }), gs.floatTexts.end());

        for (auto& v : gs.vfx) v.age += rawDt;
        gs.vfx.erase(std::remove_if(gs.vfx.begin(), gs.vfx.end(),
            [](const BoardVFX& v) { return v.age >= v.maxAge; }), gs.vfx.end());

        // Expressive Multi-Size Waddling Animator (1x1 nimble hops, 2x2 sturdy marches, 3x3 earth-shaking stomps!)
        if (gs.hasActiveWalk) {
            BattleUnit* u = gs.findUnit(gs.activeWalk.uid);
            if (!u || gs.activeWalk.stepIdx + 1 >= (int)gs.activeWalk.path.size()) {
                gs.hasActiveWalk = false;
            } else {
                const float secPerTile = (u->size >= 3) ? 0.54f : (u->size == 2 ? 0.44f : 0.36f);
                gs.activeWalk.stepProgress += dt / secPerTile;
                float t = std::min(1.0f, gs.activeWalk.stepProgress);
                Vec2i a = gs.activeWalk.path[gs.activeWalk.stepIdx];
                Vec2i b = gs.activeWalk.path[gs.activeWalk.stepIdx + 1];

                float ease = t * t * (3.0f - 2.0f * t);
                u->visX = a.x + (b.x - a.x) * ease;
                u->visY = a.y + (b.y - a.y) * ease;

                float gait = t * 6.2831853f;
                float tiltMax = (u->size >= 3) ? 8.5f : (u->size == 2 ? 11.5f : 14.5f);
                float hopMax  = u->isFlying ? 24.0f : ((u->size >= 3) ? 11.0f : 17.0f);
                u->rollDeg = std::sin(gait) * tiltMax;
                float bounce = std::abs(std::sin(gait));
                u->hopHeight = bounce * hopMax;
                u->scaleX = 1.0f + (1.0f - bounce) * 0.08f - bounce * 0.04f;
                u->scaleY = 1.0f - (1.0f - bounce) * 0.07f + bounce * 0.06f;

                if (!gs.activeWalk.soundPlayedHalf && t >= 0.48f) {
                    gs.activeWalk.soundPlayedHalf = true;
                    u->stepSfxToggle = !u->stepSfxToggle;
                    audio.playSfx(u->size >= 3 ? "heavy_slam" : (u->stepSfxToggle ? "step_left" : "step_right"), u->size >= 3 ? 0.35f : 0.5f, 0.07f);
                    gs.vfx.push_back({BoardVFX::DustPuff, u->centerX(), u->visY + u->size * 0.85f, u->centerX(), u->visY + u->size * 0.85f, 0.82f, 0.78f, 0.70f, 0, 0.35f, 0.35f * u->size});
                }
                if (!gs.activeWalk.soundPlayedEnd && t >= 0.96f) {
                    gs.activeWalk.soundPlayedEnd = true;
                    u->stepSfxToggle = !u->stepSfxToggle;
                    audio.playSfx(u->size >= 3 ? "heavy_slam" : (u->stepSfxToggle ? "step_left" : "step_right"), u->size >= 3 ? 0.40f : 0.55f, 0.07f);
                    if (u->size >= 3) { gs.shakeTimer = 0.08f; gs.shakeAmp = 2.8f; }
                }

                if (gs.activeWalk.stepProgress >= 1.0f) {
                    u->visX = (float)b.x; u->visY = (float)b.y;
                    gs.activeWalk.stepIdx++;
                    gs.activeWalk.stepProgress = 0.0f;
                    gs.activeWalk.soundPlayedHalf = false;
                    gs.activeWalk.soundPlayedEnd = false;
                    if (gs.updateFogAndDiscoveries()) audio.playSfx("bestiary_alert", 0.85f);
                    if (gs.activeWalk.stepIdx + 1 >= (int)gs.activeWalk.path.size()) {
                        u->rollDeg = 0; u->hopHeight = 0;
                        gs.hasActiveWalk = false;
                    }
                }
            }
        }

        if (gs.battlePhase == BattlePhase::MoveWaddle && !gs.paused) {
            if (!gs.hasActiveWalk) {
                if (!gs.walkQueue.empty()) {
                    gs.activeWalk = gs.walkQueue.front(); gs.walkQueue.pop();
                    gs.hasActiveWalk = true;
                } else {
                    if (gs.updateFogAndDiscoveries()) audio.playSfx("bestiary_alert", 0.85f);
                    gs.enterTacticalWindow();
                }
            }
        } else if (gs.battlePhase == BattlePhase::TacticalWindow && !gs.paused && !gs.hasActiveWalk) {
            const float pace = gs.tacticalSlowdown() ? 0.25f : 1.0f;
            gs.phaseTimer -= rawDt * pace;
            if (gs.phaseTimer <= 0.0f) gs.beginStrikePhase();
        } else if (gs.battlePhase == BattlePhase::StrikeResolve && !gs.paused) {
            gs.strikeTimer -= dt;
            if (gs.strikeTimer <= 0.0f) {
                std::string sfx = gs.resolveNextStrike();
                if (!sfx.empty()) audio.playSfx(sfx, 0.85f);
                if (gs.battlePhase == BattlePhase::Victory) audio.playSfx("victory_fanfare", 0.9f, 0.0f);
                else if (gs.battlePhase == BattlePhase::Defeat) audio.playSfx("defeat_toll", 0.9f, 0.0f);
                gs.strikeTimer = 0.48f;
            }
        }
        (void)totalTime;
    }

    void render(GfxRenderer& gfx, const GameState& gs, float mx, float my, float t, BattleHUDRects& outRects) {
        int W = gfx.width(), H = gfx.height();
        BoardMetrics bm = computeMetrics(W, H, gs);

        renderAtmosphereBackdrop(gfx, gs, t);
        renderLivingBattlefield(gfx, bm, gs, mx, my, t);
        renderMinimalistTelegraphs(gfx, bm, gs, t);
        renderMultiSizeUnits(gfx, bm, gs, t);
        renderFogOverlay(gfx, bm, gs, t);
        renderVfxAndRain(gfx, bm, gs, t);
        renderBoardTopOverlays(gfx, bm, gs, mx, my);
        renderBattleHUD(gfx, gs, mx, my, t, outRects);
        if(gs.battlePhase!=BattlePhase::Defeat && gs.battlePhase!=BattlePhase::Victory) {
            renderBattleEasterEggs(gfx, bm, gs, mx, my, t, outRects);
            renderOrders(gfx, bm, gs, mx, my, t, outRects);
        }
    }

private:
    std::vector<AmbientMote> motes_;

    void renderOrders(GfxRenderer& gfx, const BoardMetrics& board, const GameState& gs,
                      float mx, float my, float t, BattleHUDRects& hud) {
        const bool teaching = gs.lesson != Lesson::Off;
        const bool tactical = gs.battlePhase == BattlePhase::TacticalWindow;
        const bool prep = gs.battlePhase == BattlePhase::Prep;
        const Rect card{1334, 548, 248, 215};
        const auto gold = Palette::GoldAccent;
        gfx.drawHollowPanel(card, Palette::ObsidianPanel, teaching ? gold : Palette::HairlineSilver);
        std::string heading, body;
        auto mark = [&](int x, int y, int width, int height) {
            float left, top, right, bottom;
            board.boardToScreen(float(x),float(y),left,top);
            board.boardToScreen(float(x+width),float(y+height),right,bottom);
            gfx.fillRect(left,top,right-left,bottom-top,{1,.76f,.18f,.12f+.06f*std::sin(5*t)});
            gfx.drawRectOutline(left,top,right-left,bottom-top,{1,.83f,.31f,1},3);
            gfx.drawDiamond((left+right)/2,top-10+3*std::sin(4*t),6,gold,Palette::IvoryText);
        };
        switch (gs.lesson) {
            case Lesson::Move:
                heading = "1 / 4    移动孤王";
                body = "已选中孤王。点击金框内的空地，将他移到前线。也可以直接拖动棋子。";
                mark(3,4,2,2);
                break;
            case Lesson::Ignite:
                heading = "2 / 4    烧出通路";
                body = gs.draggingSpellIdx == 0 ? "点击金框中的密林。烈焰会同时点燃周围的树木。" :
                    "孤王无法穿林。按 Q 或点击下方的烈焰流星，再点击金框中的树木。";
                mark(6,4,1,2);
                break;
            case Lesson::March:
                heading = "3 / 4    向哨站进军";
                body = "按空格开战。树木会化成焦土，孤王将自动前进。发现敌人时会暂停。";
                break;
            case Lesson::Strike:
                heading = "4 / 4    迎击劫匪";
                body = tactical ? "按 Q 再点击劫匪，用烈焰削弱敌军。也可按空格直接交锋。" :
                    "孤王正在前进。等敌人进入视野后，再施放一次烈焰流星。";
                if (tactical) for (const auto& u : gs.units)
                    if (u.enemy && u.alive() && gs.isUnitVisible(u)) mark(u.x,u.y,u.size,u.size);
                break;
            case Lesson::Off: {
                const char* phase = prep ? "布阵" : tactical ? "战术时机" :
                    (gs.battlePhase == BattlePhase::MoveWaddle ? "行军" : "交锋");
                heading = "第 " + std::to_string(gs.turn) + " 轮  ·  " + phase;
                if (gs.paused) heading += "  已暂停";
                if (prep) body = "拖动友军调整站位。可提前使用魔法改变地形。按空格开战。";
                else if (tactical) body = "点选友军后可移动一格，或选择魔法施放。按空格立即交锋。";
                else body = "选中友军后点击目标即可行军或集火。按空格暂停或继续。";
                if (prep && gs.currentNodeId==4 && !gs.bridgeReady()) {
                    heading = "熔岩河  ·  水冷造桥";
                    body = "按 W，再点击金框内的熔岩。让罗兰和孤王踏上黑曜石，靠近右岸星晶。";
                    mark(6,4,2,2);
                } else if (prep && gs.currentNodeId==4) {
                    body = gs.mana>=55 ? "桥面已凝固。对敌人先用 W 再用 E 可冰封。按空格出征，接近右岸星晶。" :
                        "按空格向星晶进军。每轮恢复法力，攒够 55 点可用水冰连招。";
                } else if (tactical && gs.dangerBoss>=0) {
                    heading = "首领蓄力  ·  闪避";
                    body = gs.crystalsCollected>0 && !gs.crownUsed ?
                        "按 C 打断蓄力并治疗全军。也可选中孤王，向左或向上移出红格。" :
                        "选中孤王，点击其左上角相邻的空格闪避。交锋时红格内的友军会受伤。";
                } else if (tactical && gs.paused) {
                    body = "战术暂停中。可先施法或移动，按空格继续交锋。";
                } else if (tactical && gs.unlockedSpells.count(1)) {
                    body = gs.unlockedSpells.count(3) ? "W 浸湿敌人，接 E 冻结或 R 传导雷击。按空格进入交锋。" :
                           gs.unlockedSpells.count(2) ? "对敌人先用 W 浸湿，再用 E 冻结。按空格进入交锋。" :
                           "用 W 冷却熔岩或减速敌人。按空格进入交锋。";
                }
                if (tactical) {
                    if (gs.tacticalSlowdown())
                        gfx.drawText(gs.draggingSpellIdx >= 0 || gs.activeConsumableSlot >= 0 ?
                            "瞄准中   ·   计时减速至 25%" : "查看中   ·   移开鼠标恢复计时",
                            1352, 711, 13, Palette::CrystalCyan, 0, true);
                    gfx.fillRect(1354,738,208,6,{.14f,.20f,.26f,1});
                    gfx.fillRect(1354,738,208 * std::clamp(gs.phaseTimer/(gs.dangerBoss>=0 ? 6.f : 3.2f),0.f,1.f),6,Palette::CrystalCyan);
                }
                break;
            }
        }
        if (gs.dangerBoss>=0) {
            float x,y;
            board.boardToScreen(gs.danger.x+.5f,gs.danger.y+.5f,x,y);
            const float pulse = .5f+.5f*std::sin(t*7);
            gfx.fillRect(x-33,y-29,66,58,{1,.1f,.08f,.18f+.22f*pulse});
            gfx.drawRectOutline(x-33,y-29,66,58,{1,.32f,.21f,1},2);
            gfx.drawCircleOutline(x,y,16+6*pulse,16+6*pulse,{1,.83f,.67f,1},2);
            gfx.drawLine(x-26,y,x+26,y,{1,.91f,.87f,1},2);
            gfx.drawLine(x,y-23,x,y+23,{1,.91f,.87f,1},2);
        }
        if (gs.crystalsCollected>0) {
            hud.crownBtn={25,45,202,35};
            bool hover=hud.crownBtn.contains(mx,my);
            gfx.drawHollowButton(hud.crownBtn,gs.crownUsed?"王冠已使用":"王冠共鸣   [C]",hover,
                                 tactical&&!gs.crownUsed,gs.crownUsed,15);
            if (hover) {
                std::string desc="每战一次，在战术阶段打断蓄力，全军恢复 8 生命，法力 +25。";
                if (gs.crystalsCollected>=2) desc+="全军护甲 +2。";
                if (gs.crystalsCollected>=3) desc+="可见敌军受到 10 点伤害。";
                gfx.drawHollowPanel({30,94,334,112},Palette::ObsidianDark,gold);
                gfx.drawText(desc,47,111,15,Palette::IvoryText,0,false,301);
            }
        }
        gfx.drawText(heading,1350,579,17,gs.dangerBoss>=0?Palette::CrimsonDanger:gold,0,true);
        gfx.drawHollowDivider(1458,602,98);
        gfx.drawText(body,1350,616,15,Palette::IvoryText,0,false,216);
        if (teaching) {
            hud.skipLessonBtn = {1354,704,208,38};
            gfx.drawHollowButton(hud.skipLessonBtn, "跳过教学   [G]", hud.skipLessonBtn.contains(mx,my), false,false,14);
            if (gs.lesson == Lesson::March || gs.lesson == Lesson::Ignite || (gs.lesson == Lesson::Strike && tactical)) {
                const Rect& target = gs.lesson == Lesson::March ? hud.startBtn : hud.spellRects[0];
                gfx.drawRectOutline(target.x-3,target.y-3,target.w+6,target.h+6,gold,2.5f);
            }
        }
    }

    void renderBattleEasterEggs(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float mx, float my, float t, BattleHUDRects& out) {
        out.easterRingRect = {};
        out.easterSheepRect = {};
        const auto& node = gs.db.mapNodes[std::clamp(gs.currentNodeId, 0, (int)gs.db.mapNodes.size() - 1)];

        // 1) Lord of the Rings Easter Egg: Glinting Golden One Ring on volcanic ledge in Lava stages!
        if (node.terrainPreset == "lava_obsidian" || node.terrainPreset == "golem_boss" || node.terrainPreset == "dragon_boss") {
            float rx, ry;
            bm.boardToScreen(6.5f, 9.45f, rx, ry);
            float pulse = 0.55f + 0.45f * std::sin(t * 4.5f);
            out.easterRingRect = {rx - 22.0f, ry - 22.0f, 44.0f, 44.0f};
            bool hov = out.easterRingRect.contains(mx, my);
            gfx.fillCircle(rx, ry, 14.0f + pulse * 4.0f, 9.0f + pulse * 2.5f, {1.0f, 0.78f, 0.18f, (hov ? 0.36f : 0.18f) * pulse}, 18);
            gfx.drawCircleOutline(rx, ry, 8.5f, 5.5f, {1.0f, 0.86f, 0.28f, 0.96f}, hov ? 3.2f : 2.2f, 20);
            gfx.drawCircleOutline(rx, ry - 1.0f, 6.2f, 3.8f, {1.0f, 0.96f, 0.68f, 0.85f}, 1.2f, 16);
            if (hov) {
                Rect tip{rx - 105.0f, ry - 48.0f, 210.0f, 26.0f};
                gfx.fillRect(tip.x, tip.y, tip.w, tip.h, {0.03f, 0.04f, 0.07f, 0.95f});
                gfx.drawRectOutline(tip.x, tip.y, tip.w, tip.h, Palette::GoldAccent, 1.2f);
                gfx.drawText("一枚刻满古铭文的金戒（点击）", rx, tip.y + 13.0f, 11.5f, Palette::GoldAccent, 1, true);
            }
        }

        // 2) Kingdom Rush Classic Clickable Sheep Easter Egg in Emerald Village / Village Defend!
        if ((node.terrainPreset == "emerald_village" || node.terrainPreset == "village_defend") && !gs.sheepPopped) {
            float sx, sy;
            bm.boardToScreen(1.5f, 9.35f, sx, sy);
            float hop = (gs.sheepBounceTimer > 0.0f) ? std::abs(std::sin(gs.sheepBounceTimer * 24.0f)) * 18.0f : (std::sin(t * 2.4f) * 2.0f);
            out.easterSheepRect = {sx - 26.0f, sy - 38.0f, 52.0f, 44.0f};
            bool hov = out.easterSheepRect.contains(mx, my);
            gfx.fillCircle(sx, sy + 2.0f, 18.0f, 6.0f, {0, 0, 0, 0.42f}, 16);
            gfx.drawTexture(gfx.getTexture("ui/easter_sheep.png"), sx - 24.0f, sy - 42.0f - hop, 48.0f, 48.0f);
            if (hov) {
                Rect tip{sx - 80.0f, sy - 68.0f, 160.0f, 24.0f};
                gfx.fillRect(tip.x, tip.y, tip.w, tip.h, {0.03f, 0.04f, 0.07f, 0.95f});
                gfx.drawRectOutline(tip.x, tip.y, tip.w, tip.h, Palette::GoldAccent, 1.1f);
                gfx.drawText("偷懒的小绵羊（点我！）", sx, tip.y + 12.0f, 11.0f, Palette::IvoryText, 1, true);
            }
        }
    }

    void renderBoardTopOverlays(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float mx, float my) {
        // Castle Gate HP Bar floats cleanly ABOVE units & Fog over the CastleGate wall!
        if (gs.victoryRule == VictoryRule::DefendCastle && gs.castleMaxHp > 0) {
            float gx, gy; bm.boardToScreen(0.5f, 3.0f, gx, gy);
            float bw = 114.0f, bh = 9.0f;
            float ratio = std::clamp((float)gs.castleHp / (float)gs.castleMaxHp, 0.0f, 1.0f);
            float boxX = std::max(14.0f, gx - 54.0f);
            float boxY = gy - 46.0f;
            gfx.fillRect(boxX, boxY, bw + 14.0f, 38.0f, {0.03f, 0.04f, 0.07f, 0.96f});
            gfx.drawRectOutline(boxX, boxY, bw + 14.0f, 38.0f, Palette::GoldAccent, 1.4f);
            gfx.drawText("要塞血量 " + std::to_string(gs.castleHp) + "/" + std::to_string(gs.castleMaxHp), boxX + (bw + 14.0f) * 0.5f, boxY + 12.0f, 11.5f, Palette::GoldAccent, 1, true);
            gfx.fillRect(boxX + 7.0f, boxY + 23.0f, bw, bh, {0.14f, 0.14f, 0.18f, 0.95f});
            gfx.fillRect(boxX + 7.0f, boxY + 23.0f, bw * ratio, bh, Palette::EmeraldAlly);
        }

        // Elemental Terrain Reaction cursor tooltip floats cleanly ABOVE units & Fog of War!
        Vec2i hoverTile{-1, -1};
        if (gs.draggingSpellIdx >= 0 && gs.draggingSpellIdx < (int)gs.db.spells.size() && bm.screenToTile(mx, my, hoverTile)) {
            const auto& sp = gs.db.spells[gs.draggingSpellIdx];
            TerrainType ht = gs.terrain[hoverTile.y][hoverTile.x];
            std::string reaction;
            if (sp.kind == SpellKind::FlameMeteor && ht == TerrainType::Forest) reaction = "【火】元素反应：密林 → 烈火焚林（烧出通路！）";
            else if (sp.kind == SpellKind::TidalSurge && ht == TerrainType::Lava) reaction = "【水】元素反应：熔岩 → 黑曜石之路（可通行！）";
            else if (sp.kind == SpellKind::FrostNova && ht == TerrainType::River) reaction = "【冰】元素反应：河流 → 寒冰浮桥（可通行！）";
            else if (sp.kind == SpellKind::StormCall && (ht == TerrainType::Storm || gs.battleIsRain)) reaction = "【雷】导电增幅：雷霆真实伤害 +5！";
            for(const auto& u:gs.units) {
                if(!u.enemy || !u.alive() || !gs.isUnitVisible(u) || !u.occupies(hoverTile)) continue;
                if (sp.kind==SpellKind::FlameMeteor && u.resistsFire()) reaction="抗火   ·   仅造成 1 点伤害";
                if (sp.kind==SpellKind::TidalSurge) reaction="浸湿   ·   接冰冻结，接雷导电";
                if (u.wetUntil>=gs.turn && sp.kind==SpellKind::FrostNova) reaction="冰封   ·   冻结本轮行动并打断蓄力";
                if (u.wetUntil>=gs.turn && sp.kind==SpellKind::StormCall) reaction="水雷连锁   ·   追加 6 点，向外传导 7 点";
            }
            if (!reaction.empty()) {
                float tipW = 326.0f;
                float tipX = std::clamp(mx + 49.0f, 16.0f, (float)gfx.width() - tipW - 280.0f);
                float tipY = std::clamp(my - 85.0f, 70.0f, (float)gfx.height() - 140.0f);
                Rect rTip{tipX, tipY, tipW, 30.0f};
                gfx.fillRect(rTip.x, rTip.y, rTip.w, rTip.h, {0.03f, 0.04f, 0.07f, 0.98f});
                gfx.drawRectOutline(rTip.x, rTip.y, rTip.w, rTip.h, Palette::CrystalCyan, 1.6f);
                gfx.drawText(reaction, rTip.x + rTip.w * 0.5f, rTip.y + 15.0f, 12.8f, Palette::GoldAccent, 1, true);
            }
        }
    }

    void renderAtmosphereBackdrop(GfxRenderer& gfx, const GameState& gs, float t) {
        int W = gfx.width(), H = gfx.height();
        Color4 top, bot;
        if (gs.battleIsNight) {
            top = {0.018f, 0.022f, 0.056f, 1.0f};
            bot = {0.008f, 0.010f, 0.026f, 1.0f};
        } else if (gs.currentAct == 0) {
            top = {0.036f, 0.068f, 0.058f, 1.0f};
            bot = {0.016f, 0.030f, 0.030f, 1.0f};
        } else if (gs.currentAct == 1) {
            top = {0.055f, 0.052f, 0.068f, 1.0f};
            bot = {0.022f, 0.022f, 0.030f, 1.0f};
        } else if (gs.currentAct == 2) {
            top = {0.092f, 0.034f, 0.028f, 1.0f};
            bot = {0.030f, 0.014f, 0.016f, 1.0f};
        } else {
            top = {0.042f, 0.030f, 0.072f, 1.0f};
            bot = {0.015f, 0.012f, 0.028f, 1.0f};
        }
        const auto view=gfx.frame();
        gfx.fillGradV(view.x,view.y,view.w,view.h,top,bot);
        const char* vistas[]={"ui/world_map_bg.png","cg/title_bg.png","cg/cg_prologue.png","cg/cg_ending_1.png"};
        const Color4 light[]={{.60f,.76f,.64f,.70f},{.79f,.84f,.98f,.80f},{1,.59f,.37f,.78f},{.75f,.54f,.97f,.84f}};
        gfx.drawTextureCover(gfx.getTexture(vistas[gs.currentAct]),view.x,view.y,view.w,view.h,1.16f,0,.02f,light[gs.currentAct]);
        gfx.fillGradV(view.x,view.y,view.w,230-view.y,{.012f,.03f,.06f,.97f},{.012f,.03f,.06f,.04f});
        gfx.fillGradV(view.x,H-240,view.w,240-view.y,{0,0,0,0},{.015f,.02f,.03f,.96f});
        if(gs.battleIsNight) gfx.fillRect(view.x,view.y,view.w,view.h,{.03f,.05f,.14f,.45f});
        gfx.mist(view.x,180,view.w,620,t,{.52f,.74f,.87f,.17f});

        for (const auto& m : motes_) {
            float px = m.x * W + std::sin(t * 0.9f + m.phase) * 14.0f;
            float py = m.y * H;
            float pulse = 0.5f + 0.5f * std::sin(t * 1.8f + m.phase);
            Color4 mc = gs.battleIsNight ? Palette::VoidPurple : (gs.currentAct == 2 ? Color4{1.0f, 0.55f, 0.22f, 1} : Palette::EmeraldAlly);
            gfx.fillCircle(px, py, m.r, m.r, {mc.r, mc.g, mc.b, m.alpha * pulse * 0.65f}, 10);
        }
    }

    void renderLivingBattlefield(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float mx, float my, float t) {
        // Outer oak-and-iron diorama border
        float tlx, tly, trx, try_, brx, bry, blx, bly;
        bm.boardToScreen(-0.32f, -0.32f, tlx, tly);
        bm.boardToScreen(BOARD_W + 0.32f, -0.32f, trx, try_);
        bm.boardToScreen(BOARD_W + 0.32f, BOARD_H + 0.32f, brx, bry);
        bm.boardToScreen(-0.32f, BOARD_H + 0.32f, blx, bly);

        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor4f(.06f,.036f,.024f,1);
        glVertex2f(blx,bly); glVertex2f(brx,bry);
        glVertex2f(brx-3,bry+10);glVertex2f(blx+3,bly+10);
        glEnd();
        Texture2D wood = gfx.getTexture("ui/oak_wood.jpg");
        if (wood.id) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, wood.id);
            float tint = gs.battleIsNight ? 0.32f : 0.45f;
            glColor4f(tint, tint * 0.88f, tint * 0.80f, 1.0f);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(tlx, tly);
            glTexCoord2f(1, 0); glVertex2f(trx, try_);
            glTexCoord2f(1, 1); glVertex2f(brx, bry);
            glTexCoord2f(0, 1); glVertex2f(blx, bly);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }
        glLineWidth(1.5f);
        glColor4f(Palette::HairlineSilver.r, Palette::HairlineSilver.g, Palette::HairlineSilver.b, 0.58f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(tlx, tly); glVertex2f(trx, try_); glVertex2f(brx, bry); glVertex2f(blx, bly);
        glEnd();

        auto edge=[&](float ax,float ay,float bx,float by){
            gfx.drawLine(ax,ay,bx,by,{.11f,.065f,.04f,1},7);
            gfx.drawLine(ax,ay,bx,by,{.73f,.52f,.24f,1},3);
            gfx.drawLine(ax,ay-1,bx,by-1,{1,.9f,.57f,.85f});
        };
        edge(tlx,tly,trx,try_); edge(blx,bly,brx,bry);
        edge(tlx,tly,blx,bly); edge(trx,try_,brx,bry);
        for(int side:{-1,1}) for(int end:{-1,1}) {
            float x=end<0?(side<0?tlx:trx):(side<0?blx:brx), y=end<0?tly:bly;
            edge(x,y,x-side*78,y);
            edge(x,y,x-side*end*4,y-end*64);
            for(int k=1;k<=4;k++) {
                gfx.drawDiamond(x-side*k*18,y-end*9,3,{.23f,.13f,.06f,1},Palette::GoldAccent);
                gfx.drawDiamond(x-side*10,y-end*k*14,3,{.26f,.15f,.07f,1},Palette::GoldAccent);
            }
            gfx.drawDiamond(x,y,17,{.21f,.13f,.08f,1},Palette::GoldAccent,2.2f);
            gfx.drawDiamond(x,y,10,{.05f,.26f,.33f,1},Palette::GoldAccent,1.6f);
            gfx.drawDiamond(x-1,y-2,5,Palette::CrystalCyan,Palette::IvoryText);
        }
        const auto basalt = gfx.basalt();
        const auto meadow = gfx.getTexture("field/meadow.png");
        const auto paving = gfx.getTexture("field/paving.png");
        const auto current = gfx.getTexture("field/current.png");
        const auto caustics = gfx.getTexture("field/caustics.png");
        const auto ice = gfx.getTexture("field/ice.png");
        const auto magma = gfx.getTexture("field/magma.png");
        const auto obsidian = gfx.getTexture("field/obsidian.png");
        const Texture2D pines[] = {
            gfx.getTexture("field/pine0.png"), gfx.getTexture("field/pine1.png"),
            gfx.getTexture("field/pine2.png"), gfx.getTexture("field/pine3.png")
        };
        const bool horizontalRiver = gs.db.mapNodes[gs.currentNodeId].terrainPreset == "village_defend";
        Vec2i hoverTile{-1, -1};
        bool hasHover = bm.screenToTile(mx, my, hoverTile);

        const auto cloud = gfx.clouds();
        // Ground grain follows the projected edges of each board square.
        for (int y = 0; y < BOARD_H; ++y) {
            for (int x = 0; x < BOARD_W; ++x) {
                float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;
                bm.boardToScreen((float)x,     (float)y,     p0x, p0y);
                bm.boardToScreen((float)(x+1), (float)y,     p1x, p1y);
                bm.boardToScreen((float)(x+1), (float)(y+1), p2x, p2y);
                bm.boardToScreen((float)x,     (float)(y+1), p3x, p3y);
                float cx = (p0x + p2x) * 0.5f, cy = (p0y + p2y) * 0.5f;

                TerrainType tt = gs.terrain[y][x];
                bool chk = ((x + y) % 2 == 0);
                Color4 c{0.18f, 0.25f, 0.18f, 0.96f};
                switch (tt) {
                    case TerrainType::Grass:
                        c = (gs.currentAct == 1)
                            ? (chk ? Color4{0.22f, 0.22f, 0.24f, 0.96f} : Color4{0.17f, 0.17f, 0.19f, 0.96f})
                            : (gs.currentAct == 2)
                            ? (chk ? Color4{0.24f, 0.17f, 0.15f, 0.96f} : Color4{0.18f, 0.13f, 0.12f, 0.96f})
                            : (chk ? Color4{0.20f, 0.29f, 0.20f, 0.96f} : Color4{0.16f, 0.24f, 0.17f, 0.96f});
                        break;
                    case TerrainType::Village:
                        c = chk ? Color4{0.34f, 0.29f, 0.23f, 0.96f} : Color4{0.28f, 0.24f, 0.19f, 0.96f};
                        break;
                    case TerrainType::Forest:
                        c = chk ? Color4{0.11f, 0.22f, 0.13f, 0.98f} : Color4{0.09f, 0.19f, 0.11f, 0.98f};
                        break;
                    case TerrainType::BurningForest: {
                        float fl = 0.75f + 0.25f * std::sin(t * 9.0f + x * 3 + y);
                        c = {0.65f * fl, 0.22f * fl, 0.08f, 0.98f};
                        break;
                    }
                    case TerrainType::Ash:
                        c = chk ? Color4{0.16f, 0.15f, 0.15f, 0.96f} : Color4{0.13f, 0.12f, 0.13f, 0.96f};
                        break;
                    case TerrainType::River: {
                        float wv = 0.06f * std::sin(t * 3.0f + y * 0.9f + x);
                        c = {0.10f, 0.30f + wv, 0.46f + wv, 0.98f};
                        break;
                    }
                    case TerrainType::IceBridge:
                        c = {0.52f, 0.80f, 0.94f, 0.96f};
                        break;
                    case TerrainType::Lava: {
                        float lv = 0.12f * std::sin(t * 4.5f + x * 1.4f + y * 0.8f);
                        c = {.97f+lv, .42f+lv, .07f, .99f};
                        break;
                    }
                    case TerrainType::ObsidianRoad:
                        c = chk ? Color4{0.16f, 0.14f, 0.24f, 0.98f} : Color4{0.12f, 0.11f, 0.20f, 0.98f};
                        break;
                    case TerrainType::Storm: {
                        float zp = 0.10f * std::sin(t * 7.0f + x * 2 + y);
                        c = {0.18f + zp, 0.24f + zp, 0.38f + zp, 0.98f};
                        break;
                    }
                    case TerrainType::CastleGate:
                        c = {0.30f, 0.34f, 0.44f, 0.98f};
                        break;
                    case TerrainType::BuriedCrystal:
                        c = {0.18f, 0.40f, 0.46f, 0.98f};
                        break;
                }

                // Night tinting!
                if (gs.battleIsNight && tt != TerrainType::Lava && tt != TerrainType::BurningForest) {
                    c.r *= 0.62f; c.g *= 0.68f; c.b = std::min(1.0f, c.b * 0.86f + 0.05f);
                }

                glDisable(GL_TEXTURE_2D);
                glColor4f(c.r, c.g, c.b, c.a);
                glBegin(GL_QUADS);
                glVertex2f(p0x, p0y); glVertex2f(p1x, p1y); glVertex2f(p2x, p2y); glVertex2f(p3x, p3y);
                glEnd();

                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, cloud.id);
                const float scroll = tt == TerrainType::River ? .16f * t : 0;
                float u = x*.51f, v = y*.43f + scroll;
                glColor4f(.04f,.06f,.10f,tt==TerrainType::Lava?.12f:.42f);
                glBegin(GL_QUADS);
                glTexCoord2f(u,v); glVertex2f(p0x,p0y);
                glTexCoord2f(u+.51f,v); glVertex2f(p1x,p1y);
                glTexCoord2f(u+.51f,v+.43f); glVertex2f(p2x,p2y);
                glTexCoord2f(u,v+.43f); glVertex2f(p3x,p3y);
                glEnd();
                glDisable(GL_TEXTURE_2D);
                const float light = gs.battleIsNight ? .68f : 1.f;
                const float value = light * (chk ? 1.f : .88f);
                auto surface = [&](Texture2D tex,float span,float du,float dv,Color4 tint) {
                    if (!tex.id) return;
                    const float u=x*span+du, v=y*span+dv;
                    glEnable(GL_TEXTURE_2D);
                    glBindTexture(GL_TEXTURE_2D,tex.id);
                    glColor4f(tint.r,tint.g,tint.b,tint.a);
                    glBegin(GL_QUADS);
                    glTexCoord2f(u,v); glVertex2f(p0x,p0y);
                    glTexCoord2f(u+span,v); glVertex2f(p1x,p1y);
                    glTexCoord2f(u+span,v+span); glVertex2f(p2x,p2y);
                    glTexCoord2f(u,v+span); glVertex2f(p3x,p3y);
                    glEnd();
                    glDisable(GL_TEXTURE_2D);
                };
                const int seed = x*71+y*113;
                auto borders = [&](Color4 rim,float width) {
                    if (y==0 || gs.terrain[y-1][x]!=tt) art::bank(p0x,p0y,p1x,p1y,rim,width,seed);
                    if (x==BOARD_W-1 || gs.terrain[y][x+1]!=tt) art::bank(p1x,p1y,p2x,p2y,rim,width,seed+1);
                    if (y==BOARD_H-1 || gs.terrain[y+1][x]!=tt) art::bank(p2x,p2y,p3x,p3y,rim,width,seed+2);
                    if (x==0 || gs.terrain[y][x-1]!=tt) art::bank(p3x,p3y,p0x,p0y,rim,width,seed+3);
                };
                const Color4 tint{value,value,value,.90f};
                if (tt==TerrainType::Grass && gs.currentAct==0) {
                    surface(meadow,.25f,0,0,art::fade(tint,.87f));
                } else if (tt==TerrainType::Village || tt==TerrainType::CastleGate) {
                    surface(paving,.25f,0,0,tt==TerrainType::Village ? tint : Color4{.52f,.65f,.86f,.85f});
                    borders({.98f,.75f,.38f,.65f},10);
                } else if (tt==TerrainType::River) {
                    const float du = horizontalRiver ? -.145f*t : 0;
                    const float dv = horizontalRiver ? 0 : -.155f*t;
                    surface(current,.25f,du,dv,tint);
                    surface(caustics,.32f,du*.78f+.031f*std::sin(t),dv*.75f+.023f*std::cos(t),{1,1,1,.68f});
                    surface(caustics,.19f,du*.43f,dv*.36f,{.5f,.97f,1,.46f});
                    borders({.78f,.99f,1,.95f},18);
                    art::water(cx,cy,seed,t,horizontalRiver);
                } else if (tt==TerrainType::IceBridge) {
                    surface(ice,.25f,0,0,tint);
                    surface(caustics,.21f,0,0,{1,1,1,.32f});
                    borders({.91f,1,1,1},13);
                    const float pulse = std::max(0.f,std::sin(3*t+seed));
                    art::glint(cx-19+seed%39,cy-13+seed%29,pulse*8,{.94f,1,1,pulse});
                } else if (tt==TerrainType::Lava) {
                    const float heat = .84f+.09f*std::sin(3*t+x+.8f*y);
                    surface(magma,.25f,.012f*std::sin(.8f*t),-.016f*t,{1,heat,heat,.98f});
                    surface(cloud,.34f,.05f*t,0,{1,.23f,.01f,.28f});
                    borders({1,.32f,.08f,.62f},11);
                    for (int i=0;i<6;++i) {
                        const float p=std::fmod(.53f*t+.09f*seed+.29f*i,1.f);
                        const float px=cx+(29*i+seed)%57-28+std::sin(t+i)*4;
                        const float py=cy+23-62*p;
                        art::glow(px,py,8,9,{1,.34f,.05f,.64f*(1-p)});
                        gfx.fillCircle(px,py,1.3f,2.2f,{1,.84f,.35f,1-p},7);
                    }
                } else if (tt==TerrainType::ObsidianRoad) {
                    surface(obsidian,.25f,0,0,tint);
                    borders({.62f,.8f,1,.97f},14);
                    const float shimmer=.5f+.36f*std::sin(2.2f*t-x*.86f+y*.35f);
                    if (gs.currentAct!=3) {
                        art::glow(cx,cy,28,17,{.31f,.48f,1,.43f*shimmer});
                        gfx.drawDiamond(cx,cy,10,{.10f,.12f,.24f,.60f},{.62f,.86f,1,shimmer},1.3f);
                        art::glint(cx,cy,6,{.66f,.95f,1,shimmer});
                    }
                } else if (tt==TerrainType::Storm) {
                    surface(obsidian,.25f,0,0,{.70f,.56f,1,.88f});
                    const float pulse=.62f+.33f*std::sin(4*t+seed);
                    art::glow(cx,cy,43,34,{.52f,.24f,1,pulse});
                    art::ring(cx,cy,22,.76f,4,{.72f,.50f,1,.65f*pulse},t*3,0,art::tau,2);
                    glBegin(GL_TRIANGLES);
                    art::vertex(cx+8,cy-18,{1,1,1,pulse});
                    art::vertex(cx-10,cy+3,{.71f,.55f,1,pulse});
                    art::vertex(cx+2,cy+3,{1,1,1,pulse});
                    art::vertex(cx-2,cy-3,{.71f,.55f,1,pulse});
                    art::vertex(cx+10,cy-3,{1,1,1,pulse});
                    art::vertex(cx-8,cy+18,{.64f,.84f,1,pulse});
                    glEnd();
                } else if (tt==TerrainType::Grass || tt==TerrainType::Ash) {
                    const Color4 rock = gs.currentAct==2 ? Color4{.63f,.38f,.28f,.42f} : Color4{.48f,.53f,.68f,.52f};
                    surface(basalt,.267f,0,0,tt==TerrainType::Ash ? Color4{.36f,.32f,.30f,.77f} : rock);
                    if (tt==TerrainType::Ash) {
                        for (int i=0;i<7;++i)
                            art::glow(cx+(seed+i*23)%55-27,cy+(seed+i*11)%40-20,5,2,
                                      {1,.32f,.08f,.48f+.34f*std::sin(3*t+i)});
                    }
                }
                if (tt==TerrainType::Grass || tt==TerrainType::ObsidianRoad) {
                    if (y>0) art::verge(gfx,p0x,p0y,p1x,p1y,seed,gs.terrain[y-1][x],t,light);
                    if (x+1<BOARD_W) art::verge(gfx,p1x,p1y,p2x,p2y,seed+1,gs.terrain[y][x+1],t,light);
                    if (y+1<BOARD_H) art::verge(gfx,p2x,p2y,p3x,p3y,seed+2,gs.terrain[y+1][x],t,light);
                    if (x>0) art::verge(gfx,p3x,p3y,p0x,p0y,seed+3,gs.terrain[y][x-1],t,light);
                }
                if (tt==TerrainType::Forest || tt==TerrainType::BurningForest)
                    art::trees(gfx,pines,x,y,cx,cy,t,gs.battleIsNight,tt==TerrainType::BurningForest);
                if (gs.battlePhase==BattlePhase::Prep && x>=1 && x<=4) {
                    glColor4f(.37f,.75f,1,.065f);
                    glBegin(GL_QUADS);
                    glVertex2f(p0x,p0y); glVertex2f(p1x,p1y); glVertex2f(p2x,p2y); glVertex2f(p3x,p3y);
                    glEnd();
                }
                glLineWidth(1.f);
                glColor4f(.92f,.93f,.84f,.145f);
                glBegin(GL_LINE_LOOP);
                glVertex2f(p0x,p0y); glVertex2f(p1x,p1y); glVertex2f(p2x,p2y); glVertex2f(p3x,p3y);
                glEnd();

                if (tt == TerrainType::CastleGate) {
                    gfx.drawRectOutline(p0x + 4, p0y + 4, (p1x - p0x) - 8, (p3y - p0y) - 8, Palette::GoldAccent, 1.8f);
                    if (y == 4) gfx.drawText("要塞", cx, cy, 13.0f, Palette::GoldAccent, 1, true);
                } else if (tt == TerrainType::BuriedCrystal && (!gs.battleHasFog || gs.fogExplored[y][x])) {
                    float pr = 12.0f + 3.0f * std::sin(t * 4.5f);
                    gfx.drawDiamond(cx, cy, pr, {0.42f, 0.92f, 1.0f, 0.78f}, Palette::HairlineBright, 2.0f);
                    gfx.drawText("星晶", cx, cy - 22.0f, 12.5f, Palette::CrystalCyan, 1, true);
                }

                // Live Player Spell / Consumable AoE + TERRAIN CHEMISTRY PREVIEW! (Req #5 & #7!)
                if (hasHover && gs.draggingSpellIdx >= 0 && gs.draggingSpellIdx < (int)gs.db.spells.size()) {
                    const auto& sp = gs.db.spells[gs.draggingSpellIdx];
                    if (chebyshev({x, y}, hoverTile) <= sp.radius) {
                        Color4 sc = (sp.kind == SpellKind::FlameMeteor) ? Color4{1.0f, 0.45f, 0.14f, 0.34f}
                                  : (sp.kind == SpellKind::TidalSurge)  ? Color4{0.28f, 0.76f, 1.0f, 0.34f}
                                  : (sp.kind == SpellKind::FrostNova)   ? Color4{0.58f, 0.94f, 1.0f, 0.34f}
                                  : (sp.kind == SpellKind::StormCall)   ? Color4{0.82f, 0.75f, 1.0f, 0.34f}
                                                                        : Color4{1.0f, 0.90f, 0.50f, 0.34f};
                        glColor4f(sc.r, sc.g, sc.b, sc.a);
                        glBegin(GL_QUADS);
                        glVertex2f(p0x, p0y); glVertex2f(p1x, p1y); glVertex2f(p2x, p2y); glVertex2f(p3x, p3y);
                        glEnd();
                        glLineWidth(1.6f);
                        glColor4f(sc.r, sc.g, sc.b, 0.92f);
                        glBegin(GL_LINE_LOOP);
                        glVertex2f(p0x+1, p0y+1); glVertex2f(p1x-1, p1y+1); glVertex2f(p2x-1, p2y-1); glVertex2f(p3x+1, p3y-1);
                        glEnd();
                        if (x==hoverTile.x && y==hoverTile.y) {
                            sc.a=.96f;
                            art::ring(cx,cy,26+2*std::sin(t*5),.78f,4,sc,t*4);
                            for (int k=0;k<4;++k) {
                                const float angle=t*1.4f+k*art::tau*.25f;
                                art::glint(cx+26*std::cos(angle),cy+20*std::sin(angle),6,sc);
                            }
                        }
                    }
                } else if (hasHover && gs.activeConsumableSlot >= 0) {
                    if (chebyshev({x, y}, hoverTile) <= 1) {
                        glColor4f(0.45f, 0.88f, 1.0f, 0.22f);
                        glBegin(GL_QUADS);
                        glVertex2f(p0x, p0y); glVertex2f(p1x, p1y); glVertex2f(p2x, p2y); glVertex2f(p3x, p3y);
                        glEnd();
                    }
                }
            }
        }

        // Snares
        for (const auto& sp : gs.snares) {
            float sx, sy; bm.boardToScreen(sp.x + 0.5f, sp.y + 0.5f, sx, sy);
            gfx.drawCircleOutline(sx, sy, bm.tileW * 0.28f, bm.tileH * 0.24f, Palette::GoldAccent, 1.8f, 16);
            gfx.drawText("夹", sx, sy, 11.0f, Palette::IvoryText, 1, true);
        }
    }

    void renderMinimalistTelegraphs(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float t) {
        if (gs.battlePhase != BattlePhase::TacticalWindow && gs.battlePhase != BattlePhase::StrikeResolve) return;
        for (size_t i = 0; i < gs.intents.size(); ++i) {
            if (gs.battlePhase == BattlePhase::StrikeResolve && (int)i < gs.activeStrikeIdx) continue;
            const auto& in = gs.intents[i];
            const BattleUnit* atkU = gs.findUnitConst(in.attackerUid);
            if (!atkU || !gs.isUnitVisible(*atkU)) continue;
            bool focus = (gs.hoveredUnitUid == atkU->uid || gs.selectedUnitUid == atkU->uid);
            float alpha = focus ? 0.94f : (in.enemy ? 0.50f : 0.36f);
            float sx, sy, tx, ty;
            bm.boardToScreen(atkU->centerX(), atkU->centerY(), sx, sy);
            bm.boardToScreen(in.primaryTarget.x + 0.5f, in.primaryTarget.y + 0.5f, tx, ty);
            Color4 col = in.enemy ? Color4{0.96f, 0.34f, 0.38f, alpha} : Color4{0.48f, 0.90f, 1.0f, alpha};
            gfx.drawSilkArc(sx, sy - 16.0f, tx, ty - 6.0f, 24.0f + std::hypot(tx - sx, ty - sy) * 0.14f, col, focus ? 2.4f : 1.35f, t);
            gfx.drawDiamond(tx, ty, focus ? 9.5f : 6.0f, {col.r, col.g, col.b, alpha * 0.22f}, col, focus ? 1.8f : 1.1f);
        }
    }

    void renderMultiSizeUnits(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float t) {
        std::vector<const BattleUnit*> sorted;
        for (const auto& u : gs.units) {
            if (!u.alive() || !gs.isUnitVisible(u)) continue;
            sorted.push_back(&u);
        }
        std::sort(sorted.begin(), sorted.end(), [](const BattleUnit* a, const BattleUnit* b) {
            return (a->visY + a->size) < (b->visY + b->size);
        });

        for (const BattleUnit* u : sorted) {
            const auto& arch = gs.db.getUnit(u->archetypeId);
            float cx = u->visX + u->size * 0.5f + u->attackLungeX;
            float cy = u->visY + u->size * 0.72f + u->attackLungeY;
            float px, py;
            bm.boardToScreen(cx, cy, px, py);

            // Multi-size footprint box indicator cleanly showing 1x1 vs 2x2 vs 3x3! (Req #2!)
            if (u->size >= 2) {
                float f0x, f0y, f1x, f1y, f2x, f2y, f3x, f3y;
                bm.boardToScreen(u->visX + 0.08f, u->visY + 0.08f, f0x, f0y);
                bm.boardToScreen(u->visX + u->size - 0.08f, u->visY + 0.08f, f1x, f1y);
                bm.boardToScreen(u->visX + u->size - 0.08f, u->visY + u->size - 0.08f, f2x, f2y);
                bm.boardToScreen(u->visX + 0.08f, u->visY + u->size - 0.08f, f3x, f3y);
                Color4 fc = u->enemy ? Color4{0.92f, 0.30f, 0.34f, 0.32f} : Color4{0.44f, 0.86f, 0.96f, 0.32f};
                glDisable(GL_TEXTURE_2D);
                glLineWidth(gs.selectedUnitUid == u->uid ? 2.2f : 1.2f);
                glColor4f(fc.r, fc.g, fc.b, gs.selectedUnitUid == u->uid ? 0.85f : fc.a);
                glBegin(GL_LINE_LOOP);
                glVertex2f(f0x, f0y); glVertex2f(f1x, f1y); glVertex2f(f2x, f2y); glVertex2f(f3x, f3y);
                glEnd();
            }

            // Commander Rally line if active!
            if (!u->enemy && u->hasOrder && inBoard(u->orderTile)) {
                float ox, oy; bm.boardToScreen(u->orderTile.x + 0.5f, u->orderTile.y + 0.5f, ox, oy);
                gfx.drawSilkArc(px, py - 10, ox, oy, 18.0f, {0.42f, 0.95f, 0.68f, 0.72f}, 1.5f, t);
                gfx.drawDiamond(ox, oy, 6.0f, {0.42f, 0.95f, 0.68f, 0.3f}, Palette::EmeraldAlly, 1.3f);
            }

            // Scale sprite dramatically by footprint (1x1 small nimble sprite vs 2x2 chunky warrior vs 3x3 colossal titan!)
            float scaleFactor = (u->size == 3) ? 2.55f : (u->size == 2 ? 1.72f : 1.05f);
            float drawW = bm.tileW * scaleFactor;
            float drawH = bm.tileW * scaleFactor;

            float hopShrink = std::max(0.62f, 1.0f - u->hopHeight * 0.015f);
            gfx.fillCircle(px, py + 2.0f, drawW * 0.30f * hopShrink, drawW * 0.11f * hopShrink, {0, 0, 0, 0.52f}, 24);

            // Rarity / Faction Pedestal Ring
            Color4 rim = u->enemy
                ? (u->isBoss ? Palette::GoldAccent : (u->isRareSpecial ? Palette::VoidPurple : Palette::CrimsonDanger))
                : (u->rarity >= Rarity::Rare ? rarityColor(u->rarity) : (u->archetypeId == "hero_king" ? Palette::GoldAccent : Palette::CrystalCyan));
            float pedRx = drawW * 0.31f, pedRy = pedRx * 0.34f;
            gfx.fillCircle(px, py, pedRx, pedRy, u->enemy ? Color4{0.24f, 0.08f, 0.12f, 0.84f} : Color4{0.10f, 0.18f, 0.25f, 0.84f}, 24);
            gfx.drawCircleOutline(px, py, pedRx, pedRy, rim, (gs.selectedUnitUid == u->uid || gs.hoveredUnitUid == u->uid) ? 2.5f : 1.4f, 24);

            if (gs.selectedUnitUid == u->uid) {
                float pr = pedRx * (1.16f + 0.05f * std::sin(t * 5.0f));
                gfx.drawCircleOutline(px, py, pr, pr * 0.35f, Palette::HairlineBright, 1.6f, 26);
            }

            float breath = std::sin(t * 2.5f + u->uid * 1.4f) * 0.02f;
            float flyHover = u->isFlying ? (7.0f + 4.0f * std::sin(t * 3.8f + u->uid)) : 0.0f;
            Color4 tint{1, 1, 1, 1};
            if (u->flashTimer > 0) tint = {1.0f, 0.50f, 0.50f, 1.0f};
            else if (u->chillDebuff > 0) tint = {0.70f, 0.92f, 1.0f, 1.0f};
            else if (u->snared) tint = {0.95f, 0.78f, 0.55f, 1.0f};

            Texture2D spr = gfx.getTexture(arch.spritePath);
            gfx.drawSpritePivoted(spr, px, py - 2.0f - u->hopHeight - flyHover, drawW, drawH, u->rollDeg, u->scaleX * (1 - breath * 0.4f), u->scaleY * (1 + breath), tint);

            if (u->wetUntil>=gs.turn || u->frozenTurn==gs.turn) {
                float yTag = std::max(115.f,py-drawH-7);
                gfx.fillRect(px-29,yTag-11,58,22,{.015f,.08f,.17f,.96f});
                gfx.drawRectOutline(px-29,yTag-11,58,22,Palette::CrystalCyan);
                gfx.drawText(u->frozenTurn==gs.turn?"冰封":"浸湿",px,yTag,14,Palette::CrystalCyan,1,true);
            }
            if (gs.settings.showHpBars) {
                float bw = bm.tileW * (u->size == 3 ? 1.55f : (u->size == 2 ? 1.05f : 0.68f));
                float bh = (u->size >= 3) ? 7.0f : 5.0f;
                float bx0 = px - bw * 0.5f, by0 = py + pedRy + 2.0f;
                float hpR = std::clamp((float)u->hp / std::max(1, u->maxHp), 0.0f, 1.0f);
                gfx.fillRect(bx0 - 1, by0 - 1, bw + 2, bh + 2, {0.03f, 0.04f, 0.06f, 0.92f});
                gfx.fillRect(bx0, by0, bw * hpR, bh, u->enemy ? Palette::CrimsonDanger : Palette::EmeraldAlly);
                gfx.drawRectOutline(bx0 - 1, by0 - 1, bw + 2, bh + 2, {0.88f, 0.86f, 0.80f, 0.5f}, 1.0f);
                gfx.fillRect(px - 13.0f, by0 + bh + 1.0f, 26.0f, 12.0f, {0.03f, 0.04f, 0.06f, 0.75f});
                gfx.drawText(std::to_string(u->hp), px, by0 + bh + 7.0f, 10.5f, Palette::IvoryText, 1, true);
                if (u->isBoss || u->isRareSpecial) {
                    float ny = py - drawH - u->hopHeight - flyHover - 8.0f;
                    gfx.fillRect(px - 76.0f, ny - 10.0f, 152.0f, 20.0f, {0.04f, 0.03f, 0.06f, 0.86f});
                    gfx.drawRectOutline(px - 76.0f, ny - 10.0f, 152.0f, 20.0f, u->isBoss ? Palette::GoldAccent : Palette::VoidPurple, 1.1f);
                    gfx.drawText(arch.name + " " + std::to_string(u->size) + "×" + std::to_string(u->size), px, ny, 11.5f, u->isBoss ? Palette::GoldAccent : Palette::VoidPurple, 1, true);
                }
            }
        }
    }

    // Atmospheric Swirling Fog of War! (Req #5!)
    void renderFogOverlay(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float t) {
        if (!gs.battleHasFog) return;
        const auto cloud = gfx.clouds();
        for (int y = 0; y < BOARD_H; ++y) {
            for (int x = 0; x < BOARD_W; ++x) {
                if (gs.fogVisible[y][x]) continue;
                float p0x, p0y, p1x, p1y, p2x, p2y, p3x, p3y;
                bm.boardToScreen((float)x,     (float)y,     p0x, p0y);
                bm.boardToScreen((float)(x+1), (float)y,     p1x, p1y);
                bm.boardToScreen((float)(x+1), (float)(y+1), p2x, p2y);
                bm.boardToScreen((float)x,     (float)(y+1), p3x, p3y);
                float swirl = 0.05f * std::sin(t * 1.4f + x * 0.7f + y * 0.5f);
                float alpha = gs.fogExplored[y][x] ? (0.42f + swirl) : (0.86f + swirl);
                glDisable(GL_TEXTURE_2D);
                glColor4f(0.025f, 0.032f, 0.055f, alpha);
                glBegin(GL_QUADS);
                glVertex2f(p0x, p0y); glVertex2f(p1x, p1y); glVertex2f(p2x, p2y); glVertex2f(p3x, p3y);
                glEnd();
                const float u = x * .105f + t * .025f, v = y * .10f;
                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D, cloud.id);
                glColor4f(.22f,.31f,.44f,alpha * .68f);
                glBegin(GL_QUADS);
                glTexCoord2f(u,v); glVertex2f(p0x,p0y);
                glTexCoord2f(u+.105f,v); glVertex2f(p1x,p1y);
                glTexCoord2f(u+.105f,v+.1f); glVertex2f(p2x,p2y);
                glTexCoord2f(u,v+.1f); glVertex2f(p3x,p3y);
                glEnd();
                glDisable(GL_TEXTURE_2D);
            }
        }
    }

    void renderVfxAndRain(GfxRenderer& gfx, const BoardMetrics& bm, const GameState& gs, float t) {
        // Keep strikes at the board edges out of the title and spell controls.
        const Rect frame=gfx.frame();
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT,viewport);
        const float scaleX=viewport[2]/frame.w, scaleY=viewport[3]/frame.h;
        glEnable(GL_SCISSOR_TEST);
        glScissor(viewport[0]+int((bm.left-18-frame.x)*scaleX),
                  viewport[1]+int((frame.y+frame.h-bm.top-bm.boardH-16)*scaleY),
                  int((bm.boardW+36)*scaleX),int((bm.boardH+32)*scaleY));
        glDisable(GL_TEXTURE_2D);
        for (const auto& v : gs.vfx) {
            float p = std::clamp(v.age / std::max(0.01f, v.maxAge), 0.0f, 1.0f);
            float inv = 1.0f - p;
            float x0, y0, x1, y1;
            bm.boardToScreen(v.x0, v.y0, x0, y0);
            bm.boardToScreen(v.x1, v.y1, x1, y1);
            if (v.kind == BoardVFX::DustPuff) {
                float r = bm.tileW * v.radius * (0.35f + 0.75f * p);
                gfx.fillCircle(x0, y0, r, r * 0.45f, {v.r, v.g, v.b, 0.34f * inv}, 12);
            } else if (v.kind == BoardVFX::FlameBeam) {
                art::fireStrike(x0,y0,x1,y1,bm.tileW*v.radius,p);
            } else if (v.kind == BoardVFX::WaterWave) {
                art::tide(gfx,x0,y0,bm.tileW*v.radius,p);
            } else if (v.kind == BoardVFX::FrostBurst) {
                art::frost(x0,y0,bm.tileW*v.radius,p);
            } else if (v.kind == BoardVFX::LightningBolt) {
                art::lightning(gfx,x0,y0,x1,y1,p);
            } else if (v.kind == BoardVFX::Projectile) {
                const float px=std::lerp(x0,x1,p), py=std::lerp(y0,y1,p)-84*p*inv;
                const float tail=std::max(0.f,p-.18f);
                gfx.drawLine(std::lerp(x0,x1,tail),std::lerp(y0,y1,tail)-84*tail*(1-tail),
                             px,py,{v.r,v.g,v.b,.82f},2.6f);
                art::glint(px,py,9,{1,.84f,.35f,1});
            } else if (v.kind == BoardVFX::SlashArc) {
                const float angle=std::atan2(y1-y0,x1-x0)+p*.94f-1.6f;
                art::ring(x1,y1,34+9*p,.84f,14,{v.r,v.g,v.b,inv},p,angle,2.6f);
                art::ring(x1,y1,36+9*p,.84f,4,{1,1,.93f,inv},p,angle,2.6f);
                art::glint(x1,y1,22*inv,{1,.82f,.4f,inv});
            } else if (v.kind == BoardVFX::ShieldSpark) {
                art::ring(x0,y0,38+12*p,1,8,{v.r,v.g,v.b,inv},p);
                art::glint(x0,y0,28*inv,{.78f,.97f,1,inv});
            } else {
                art::blessing(x0,y0,bm.tileW*v.radius,p,{v.r,v.g,v.b,1});
            }
        }
        glDisable(GL_SCISSOR_TEST);
        // A quick combo can hit the same unit twice before the first label fades.
        std::vector<Rect> labels;
        for (const auto& ft : gs.floatTexts) {
            const float p = ft.age / ft.maxAge;
            float sx, sy;
            bm.boardToScreen(ft.x, ft.y, sx, sy);
            sy=std::max(116.f,sy-25.f-p*40.f);
            for (const Rect& label : labels) {
                if (std::abs(label.x-sx)<85 && std::abs(label.y-sy)<21)
                    sy=label.y+22;
            }
            labels.push_back({sx,sy,0,0});
            art::glow(sx,sy,62,20,{.01f,.02f,.06f,.87f*(1-p*p)});
            gfx.drawText(ft.text,sx,sy,16.5f,{ft.r,ft.g,ft.b,1-p*p},1,true);
        }
        // Animated Battlefield Rainfall! (Req #9!)
        if (gs.battleIsRain) {
            int W = gfx.width(), H = gfx.height();
            for (int i = 0; i < 65; ++i) {
                float rx = std::fmod(i * 97.3f + t * 180.0f, (float)W);
                float ry = std::fmod(i * 63.7f + t * 720.0f, (float)H);
                gfx.drawLine(rx, ry, rx - 8.0f, ry + 26.0f, {0.62f, 0.84f, 1.0f, 0.34f}, 1.2f);
            }
        }
    }

    // ==================== V2.0 BATTLE HUD: LoL CHAMPION PORTRAITS + DRAGGABLE SPELLS + BLUE MANA BAR! ====================
    void drawSigil(GfxRenderer& gfx, int index, float x, float y, bool unlocked) {
        constexpr Color4 tones[] = {{1,.42f,.15f,1},{.12f,.70f,1,1},{.55f,.92f,1,1},
                                    {.79f,.59f,1,1},{1,.8f,.33f,1}};
        Color4 color = unlocked ? tones[index] : Color4{.28f,.32f,.39f,1};
        Color4 core = unlocked ? Palette::IvoryText : color;
        if (unlocked) {
            art::glow(x,y,26,24,art::fade(color,.42f));
            art::ring(x,y,17,1,2,art::fade(color,.64f),0);
        } else {
            gfx.fillCircle(x,y,17,17,{color.r,color.g,color.b,.13f});
        }
        if (index == 0) {
            for (int i=-1; i<=1; ++i)
                gfx.drawLine(x-3+i*4,y+3,x+7+i*4,y-12+std::abs(i)*4,color,3);
            gfx.fillCircle(x-4,y+4,8,8,color);
            gfx.fillCircle(x-6,y+6,4,4,core);
        } else if (index == 1) {
            for (int row=-1; row<=1; ++row)
                for (int i=-12; i<12; ++i)
                    gfx.drawLine(x+i,y+row*6+2.4f*std::sin(i*.25f),x+i+1,y+row*6+2.4f*std::sin((i+1)*.25f),row ? color : core,2);
        } else if (index == 2) {
            for (int k=0; k<6; ++k) {
                float dx=std::sin(k*1.0472f), dy=std::cos(k*1.0472f);
                gfx.drawLine(x,y,x+14*dx,y+14*dy,color,2);
                for (int side : {-1,1})
                    gfx.drawLine(x+7*dx,y+7*dy,x+10*dx+4*dy*side,y+10*dy-4*dx*side,core,1.5f);
            }
        } else if (index == 3) {
            glBegin(GL_TRIANGLES);
            glColor4f(color.r,color.g,color.b,1);
            glVertex2f(x+6,y-15); glVertex2f(x-10,y+2); glVertex2f(x+1,y+2);
            glColor4f(core.r,core.g,core.b,1);
            glVertex2f(x-6,y+15); glVertex2f(x+10,y-2); glVertex2f(x-1,y-2);
            glEnd();
        } else {
            gfx.drawLine(x-13,y,x+13,y,color,2);
            gfx.drawLine(x,y-15,x,y+15,color,2);
            gfx.drawDiamond(x,y,8,color,core,1.5f);
            gfx.drawDiamond(x,y,4,core,core);
        }
    }

    void renderBattleHUD(GfxRenderer& gfx, const GameState& gs, float mx, float my, float t, BattleHUDRects& out) {
        int W = gfx.width(), H = gfx.height();
        out = {};
        const auto& node = gs.db.mapNodes[std::clamp(gs.currentNodeId, 0, (int)gs.db.mapNodes.size() - 1)];

        // --- Top Bar: Stage Title + Objective + Weather/Time Badge ---
        float midX = (W - 255.0f) * 0.5f + 10.0f;
        std::string weatherTag = (gs.battleIsNight ? "  ·  【黑夜】" : "") + std::string(gs.battleIsRain ? "  ·  【局部降雨】" : "");
        const std::string title = gs.db.actNames[gs.currentAct] + " · " + node.name + weatherTag;
        gfx.drawText(title, midX, 22.0f, 19.5f, Palette::IvoryText, 1, true);
        gfx.drawHollowDivider(midX, 42.0f, 220.0f, Palette::GoldAccent);

        std::string objLine = node.objectiveText;
        if (gs.victoryRule == VictoryRule::DefendCastle) {
            objLine = "守城波次 " + std::to_string(gs.defendWaveCur) + "/" + std::to_string(gs.defendWaveMax) +
                      "  ·  要塞血量 " + std::to_string(gs.castleHp) + "/" + std::to_string(gs.castleMaxHp);
        }
        gfx.drawText(objLine, midX, 58.0f, 15.0f, Palette::GoldAccent, 1, true);

        // Top-Left compact resources
        gfx.drawText("金币 " + std::to_string(gs.gold) + "  ◇  ★" + std::to_string(gs.stars) + "  ◇  星晶 " + std::to_string(gs.crystalsCollected) + "/3",
                     22.0f, 24.0f, 14.0f, Palette::IvoryText, 0, true);

        // Top-Right utility buttons + Pulsing NEW! Bestiary Discovery Alert (Req #3!)
        out.menuBtn     = {(float)W - 108.0f, 14.0f, 90.0f, 32.0f};
        out.bestiaryBtn = {(float)W - 234.0f, 14.0f, 118.0f, 32.0f};
        out.retreatBtn  = {(float)W - 322.0f, 14.0f, 80.0f, 32.0f};
        gfx.drawHollowButton(out.retreatBtn, "回地图", out.retreatBtn.contains(mx, my), false, false, 13.0f);
        gfx.drawHollowButton(out.bestiaryBtn, gs.unreadBestiaryAlerts > 0 ? "图鉴[B]·新" : "图鉴 [B]",
                             out.bestiaryBtn.contains(mx, my) || gs.unreadBestiaryAlerts > 0, gs.unreadBestiaryAlerts > 0, false, 13.0f);
        gfx.drawHollowButton(out.menuBtn, "设置 [ESC]", out.menuBtn.contains(mx, my), false, false, 13.0f);

        // Encounter-Gated Bestiary Discovery Toast Banner! (Req #3!)
        if (gs.dangerBoss<0 && gs.toastTimer<=0 && gs.lesson == Lesson::Off && gs.bestiaryAlertTimer > 0.0f && !gs.bestiaryAlertBanner.empty()) {
            out.bestiaryAlertBtn = {midX - 240.0f, 70.0f, 480.0f, 28.0f};
            float pulse = 0.75f + 0.25f * std::sin(t * 7.0f);
            gfx.fillRect(out.bestiaryAlertBtn.x, out.bestiaryAlertBtn.y, out.bestiaryAlertBtn.w, out.bestiaryAlertBtn.h, {0.14f, 0.11f, 0.04f, 0.92f});
            gfx.drawRectOutline(out.bestiaryAlertBtn.x, out.bestiaryAlertBtn.y, out.bestiaryAlertBtn.w, out.bestiaryAlertBtn.h, {1.0f, 0.82f, 0.35f, pulse}, 1.5f);
            gfx.drawText("★ " + gs.bestiaryAlertBanner, midX, out.bestiaryAlertBtn.y + 14.0f, 13.0f, Palette::GoldAccent, 1, true);
        } else if (gs.toastTimer > 0.0f && gs.toastText != node.name + " · " + node.objectiveText && !gs.toastText.empty()) {
            Rect tr{midX - 280.0f, 70.0f, 560.0f, 26.0f};
            gfx.fillRect(tr.x, tr.y, tr.w, tr.h, {0.04f, 0.05f, 0.08f, 0.88f});
            gfx.drawLine(tr.x, tr.y, tr.x + tr.w, tr.y, Palette::GoldAccent, 1.0f);
            gfx.drawLine(tr.x, tr.y + tr.h, tr.x + tr.w, tr.y + tr.h, Palette::GoldAccent, 1.0f);
            gfx.drawText(gs.toastText, midX, tr.y + 13.0f, 12.5f, Palette::IvoryText, 1, true);
        }

        // --- Right Panel: League-of-Legends-Style Live Selected Hero / Hovered Unit Inspector! (Req #6!) ---
        const BattleUnit* inspectU = gs.findUnitConst(gs.hoveredUnitUid >= 0 ? gs.hoveredUnitUid : gs.selectedUnitUid);
        if (inspectU && gs.isUnitVisible(*inspectU)) {
            const auto& arch = gs.db.getUnit(inspectU->archetypeId);
            Rect ip{(float)W - 266.0f, 62.0f, 248.0f, 466.0f};
            Color4 rim = inspectU->enemy ? Palette::CrimsonDanger : (inspectU->rarity >= Rarity::Rare ? rarityColor(inspectU->rarity) : Palette::GoldAccent);
            gfx.drawHollowPanel(ip, {.035f,.055f,.086f,.96f}, rim);
            gfx.drawTextureCover(gfx.getTexture("ui/oak_wood.jpg"),ip.x+4,ip.y+4,ip.w-8,ip.h-8,1.3f,0,0,{.62f,.66f,.73f,.13f});
            gfx.fillGradV(ip.x+5,ip.y+5,ip.w-10,105,{rim.r,rim.g,rim.b,.19f},{rim.r,rim.g,rim.b,0});

            // Portrait + Size Badge + Affix Tag
            Rect pf{ip.x + 16.0f, ip.y + 14.0f, 84.0f, 84.0f};
            gfx.fillRect(pf.x, pf.y, pf.w, pf.h, {0.03f, 0.04f, 0.06f, 0.95f});
            gfx.drawRectOutline(pf.x, pf.y, pf.w, pf.h, rim, 1.6f);
            gfx.drawTexture(gfx.getTexture(arch.spritePath), pf.x + 3, pf.y + 3, pf.w - 6, pf.h - 6);

            gfx.drawText(arch.name, ip.x + 108.0f, ip.y + 10.0f, 14.0f, inspectU->enemy ? Palette::CrimsonDanger : Palette::IvoryText, 0, false, 128.0f);
            gfx.drawText("体型 " + std::to_string(inspectU->size) + "×" + std::to_string(inspectU->size) + (inspectU->isFlying ? " 飞行" : ""),
                         ip.x + 108.0f, ip.y + 50.0f, 12.5f, Palette::CrystalCyan);
            if (!inspectU->enemy && !inspectU->affixName.empty() && inspectU->rarity > Rarity::Common) {
                gfx.drawText("【" + inspectU->affixName + "】", ip.x + 108.0f, ip.y + 71.0f, 12.0f, rarityColor(inspectU->rarity));
            } else {
                gfx.drawText(arch.title, ip.x + 108.0f, ip.y + 71.0f, 11.5f, Palette::SilverMuted, 0, false, 128.0f);
            }

            // LoL-style crisp HP bar inside sheet
            float hbr = std::clamp((float)inspectU->hp / std::max(1, inspectU->maxHp), 0.0f, 1.0f);
            gfx.fillRect(ip.x + 16.0f, ip.y + 108.0f, ip.w - 32.0f, 14.0f, {0.10f, 0.11f, 0.14f, 0.95f});
            gfx.fillRect(ip.x + 16.0f, ip.y + 108.0f, (ip.w - 32.0f) * hbr, 14.0f, inspectU->enemy ? Palette::CrimsonDanger : Palette::EmeraldAlly);
            gfx.drawText("生命 " + std::to_string(inspectU->hp) + " / " + std::to_string(inspectU->maxHp), ip.x + ip.w * 0.5f, ip.y + 115.0f, 11.5f, Palette::IvoryText, 1, true);

            gfx.drawText(inspectU->enemy ? ("出没：" + inspectU->origin) : ("来路：" + inspectU->origin),
                         ip.x + 16.0f, ip.y + 132.0f, 12.0f, Palette::GoldAccent, 0, false, ip.w - 32.0f);

            // Stat Grid (ATK / SPD / GUARD / PIERCE / LIFESTEAL / VISION)
            gfx.drawText("攻击 " + std::to_string(inspectU->atk) + "   护甲 " + std::to_string(inspectU->effGuard()), ip.x + 16.0f, ip.y + 160.0f, 13.0f, Palette::IvoryText);
            gfx.drawText("攻速 " + std::to_string(inspectU->effSpeed()) + "   视野 " + std::to_string(inspectU->vision), ip.x + 16.0f, ip.y + 180.0f, 13.0f, Palette::CrystalCyan);
            std::string extras;
            if (inspectU->armorPierce > 0) extras += "破甲+" + std::to_string(inspectU->armorPierce) + " ";
            if (inspectU->lifesteal > 0)   extras += "吸血+" + std::to_string(inspectU->lifesteal) + " ";
            if (inspectU->healPower > 0)   extras += "治疗+" + std::to_string(inspectU->healPower) + " ";
            if (!extras.empty()) gfx.drawText(extras, ip.x + 16.0f, ip.y + 200.0f, 12.0f, Palette::EmeraldAlly);

            // Live Status tags
            std::string status = inspectU->snared ? "状态：捕夹禁锢"
                               : (inspectU->chillDebuff > 0 ? "状态：寒霜减速"
                               : (inspectU->parryReady ? "状态：招架盾就绪" : "状态：战斗交锋中"));
            if (inspectU->resistsFire()) status="烈焰抗性   ·   火伤降至 1";
            if (inspectU->wetUntil>=gs.turn) status="浸湿   ·   可冰封或导电";
            if (inspectU->frozenTurn==gs.turn) status="冰封   ·   本轮无法攻击";
            gfx.drawText(status, ip.x + 16.0f, ip.y + 220.0f, 12.0f, Palette::GoldAccent);

            gfx.drawHollowDivider(ip.x + ip.w * 0.5f, ip.y + 244.0f, 92.0f);
            gfx.drawText("【" + arch.skillName + "】", ip.x + 16.0f, ip.y + 254.0f, 13.0f, Palette::GoldAccent);
            gfx.drawText(arch.skillDesc, ip.x + 16.0f, ip.y + 273.0f, 13.0f, Palette::IvoryText, 0, false, ip.w - 32.0f);

            // Show equipped gear for allied heroes!
            if (!inspectU->enemy) {
                const RosterUnit* ru = nullptr;
                for (const auto& r : gs.roster) if (r.uid == inspectU->uid) { ru = &r; break; }
                if (ru) {
                    gfx.drawText("穿戴装备：", ip.x + 16.0f, ip.y + 344.0f, 12.0f, Palette::SilverMuted);
                    int eqs[3] = {ru->equipWeapon, ru->equipArmor, ru->equipRelic};
                    const char* sName[3] = {"武", "甲", "饰"};
                    for (int k = 0; k < 3; ++k) {
                        std::string ename = "无"; Color4 ec = Palette::SilverMuted;
                        for (const auto& oe : gs.inventory) if (oe.instanceId == eqs[k]) {
                            const auto& ed = gs.db.getEquip(oe.defId);
                            ename = ed.name; ec = rarityColor(ed.rarity); break;
                        }
                        gfx.drawText(std::string(sName[k]) + "：" + ename, ip.x + 16.0f, ip.y + 364.0f + k * 20.0f, 11.5f, ec);
                    }
                }
                gfx.drawText("提示：点选棋盘可指挥该英雄进军/集火", ip.x + 16.0f, ip.y + 436.0f, 10.5f, Palette::SilverMuted);
            } else {
                gfx.drawText(arch.weakness, ip.x + 16.0f, ip.y + 347.0f, 12.8f, Palette::GoldAccent, 0, false, ip.w - 32.0f);
            }
        }

        // --- Defeat Overlay ---
        if (gs.battlePhase == BattlePhase::Defeat) {
            Rect p{W * 0.5f - 230.0f, H * 0.5f - 105.0f, 460.0f, 210.0f};
            gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::CrimsonDanger);
            gfx.drawText("防 线 失 守", W * 0.5f, p.y + 48.0f, 28.0f, Palette::CrimsonDanger, 1, true);
            gfx.drawHollowDivider(W * 0.5f, p.y + 82.0f, 150.0f, Palette::CrimsonDanger);
            gfx.drawText("重新排兵布阵，或返回大地图整备酒馆、铁匠铺与装备！", W * 0.5f, p.y + 114.0f, 14.0f, Palette::SilverMuted, 1, true);
            out.retryBtn = {W * 0.5f - 170.0f, p.y + 144.0f, 155.0f, 42.0f};
            out.mapBtn   = {W * 0.5f + 15.0f,  p.y + 144.0f, 155.0f, 42.0f};
            gfx.drawHollowButton(out.retryBtn, "重新布阵", out.retryBtn.contains(mx, my), true, false, 16.0f);
            gfx.drawHollowButton(out.mapBtn,   "返回大地图", out.mapBtn.contains(mx, my), false, false, 16.0f);
            return;
        }

        // ==================== BOTTOM COMMAND DOCK ====================
        // Left: LoL-Style Deployed Party Portraits (Req #6!)
        // Center: Primary Battle Action + Player Manual Drag Spells + Blue Mana Bar (Req #7!)
        // Right: 4-Slot Consumables Belt (Speed stays cleanly inside ESC Menu!)
        float dockH = 104.0f;
        float dockY = (float)H - dockH - 8.0f;
        gfx.fillRect(14.0f, dockY, (float)W - 28.0f, dockH, {0.036f, 0.044f, 0.068f, 0.90f});
        gfx.drawRectOutline(14.0f, dockY, (float)W - 28.0f, dockH, {Palette::HairlineSilver.r, Palette::HairlineSilver.g, Palette::HairlineSilver.b, 0.45f}, 1.0f);

        gfx.fillGradV(15,dockY+1,W-30,dockH-2,{.19f,.24f,.33f,.55f},{.025f,.04f,.063f,.8f});
        gfx.drawLine(15,dockY,W-15,dockY,Palette::GoldAccent,2);
        for(float x : {15.f,616.f,756.f,1182.f,1585.f})
            gfx.drawDiamond(x,dockY,5,{.14f,.18f,.23f,1},Palette::GoldAccent);
        // 1) LoL-Style Party Portrait Dock (left section!)
        gfx.drawText("出战小队 [点击选中指挥]", 26.0f, dockY + 6.0f, 11.5f, Palette::GoldAccent);
        float px = 26.0f;
        int pIdx = 0;
        for (const auto& u : gs.units) {
            if (u.enemy || u.isSummon) continue;
            Rect pr{px + pIdx * 72.0f, dockY + 24.0f, 66.0f, 72.0f};
            if (pr.x + pr.w > 605.0f) break;
            out.portraitRects.push_back({pr, u.uid});
            bool sel = (gs.selectedUnitUid == u.uid);
            bool hov = pr.contains(mx, my);
            Color4 bd = !u.alive() ? Color4{0.35f, 0.35f, 0.38f, 0.5f}
                      : sel ? Palette::GoldAccent
                      : (u.rarity >= Rarity::Rare ? rarityColor(u.rarity) : (hov ? Palette::HairlineBright : Palette::HairlineSilver));
            gfx.fillRect(pr.x, pr.y, pr.w, pr.h, sel ? Color4{0.15f, 0.17f, 0.24f, 0.96f} : Color4{0.055f, 0.068f, 0.098f, 0.92f});
            gfx.fillRect(pr.x + 1.0f, pr.y + 1.0f, pr.w - 2.0f, 14.0f, {0.02f, 0.028f, 0.048f, 0.92f});
            gfx.drawRectOutline(pr.x, pr.y, pr.w, pr.h, bd, sel ? 2.0f : 1.0f);
            Texture2D spr = gfx.getTexture(gs.db.getUnit(u.archetypeId).spritePath);
            gfx.drawTexture(spr, pr.x + 11.0f, pr.y + 15.0f, 44.0f, 40.0f, u.alive() ? Color4{1,1,1,1} : Color4{0.35f,0.35f,0.38f,0.6f});
            // Mini LoL HP Bar at bottom of portrait frame!
            float hr = std::clamp((float)u.hp / std::max(1, u.maxHp), 0.0f, 1.0f);
            gfx.fillRect(pr.x + 4.0f, pr.y + 59.0f, pr.w - 8.0f, 7.0f, {0.10f, 0.10f, 0.14f, 0.95f});
            gfx.fillRect(pr.x + 4.0f, pr.y + 59.0f, (pr.w - 8.0f) * hr, 7.0f, Palette::EmeraldAlly);
            gfx.drawText("F" + std::to_string(pIdx + 1), pr.x + 4.0f, pr.y + 1.5f, 9.5f, Palette::GoldAccent);
            gfx.drawText(std::to_string(u.size) + "×" + std::to_string(u.size), pr.x + pr.w - 4.0f, pr.y + 1.5f, 9.5f, Palette::CrystalCyan, 2, false);
            pIdx++;
        }

        // 2) Center: Primary Battle Button + DRAGGABLE PLAYER SPELLS + BLUE MANA BAR! (Req #7!)
        float spStartX = 622.0f;
        gfx.drawLine(spStartX - 10.0f, dockY + 8.0f, spStartX - 10.0f, dockY + dockH - 8.0f, {0.8f, 0.8f, 0.8f, 0.35f}, 1.0f);

        // Start / Execute Button
        Rect actR{spStartX, dockY + 12.0f, 128.0f, 52.0f};
        if (gs.battlePhase == BattlePhase::Prep) {
            out.startBtn = actR;
            gfx.drawHollowButton(actR, "出征 · 开战", actR.contains(mx, my), true, false, 15.5f);
        } else {
            out.pauseBtn = actR;
            std::string pl = (gs.battlePhase == BattlePhase::TacticalWindow) ? "立即交锋" : (gs.paused ? "继续" : "暂停");
            gfx.drawHollowButton(actR, pl, actR.contains(mx, my), gs.battlePhase == BattlePhase::TacticalWindow, false, 15.0f);
        }
        gfx.drawText("[Space]", actR.x + actR.w * 0.5f, actR.y + actR.h + 14.0f, 11.0f, Palette::SilverMuted, 1, true);

        // Player Manual Spells (5 slots + Blue Mana Bar right underneath!)
        float spellsX = spStartX + 142.0f;
        float spW = 76.0f, spGap = 7.0f;
        const char* spKeys[5] = {"Q", "W", "E", "R", "T"};
        bool canCast = (gs.battlePhase == BattlePhase::Prep || gs.battlePhase == BattlePhase::TacticalWindow);
        for (int i = 0; i < (int)gs.db.spells.size(); ++i) {
            const auto& sp = gs.db.spells[i];
            Rect sr{spellsX + i * (spW + spGap), dockY + 10.0f, spW, 62.0f};
            out.spellRects.push_back(sr);
            bool unlocked = gs.unlockedSpells.count(i) > 0;
            bool enoughMana = (gs.mana >= sp.manaCost);
            bool active = (gs.draggingSpellIdx == i);
            bool hov = sr.contains(mx, my);

            Color4 bg = !unlocked ? Color4{0.04f, 0.045f, 0.06f, 0.65f}
                      : active    ? Color4{0.16f, 0.28f, 0.42f, 0.96f}
                      : (hov && enoughMana && canCast) ? Color4{0.12f, 0.16f, 0.26f, 0.94f}
                                                       : Color4{0.06f, 0.08f, 0.13f, 0.90f};
            Color4 bd = !unlocked ? Color4{0.35f, 0.35f, 0.40f, 0.30f}
                      : active    ? Palette::CrystalCyan
                      : enoughMana ? (hov ? Palette::GoldAccent : Color4{0.44f, 0.74f, 0.98f, 0.85f})
                                   : Color4{0.45f, 0.45f, 0.52f, 0.55f};
            gfx.fillRect(sr.x, sr.y, sr.w, sr.h, bg);
            gfx.drawRectOutline(sr.x, sr.y, sr.w, sr.h, bd, active ? 2.0f : 1.1f);

            drawSigil(gfx,i,sr.x+38,sr.y+22,unlocked);
            gfx.drawText(spKeys[i], sr.x + 5.0f, sr.y + 3.0f, 10.0f, Palette::SilverMuted);
            if (unlocked) {
                gfx.drawText(std::to_string(sp.manaCost) , sr.x + sr.w - 4.0f, sr.y + 3.0f, 10.0f, enoughMana ? Palette::CrystalCyan : Palette::CrimsonDanger, 2, false);
                gfx.drawText(i==0 && gs.currentNodeId!=0 && gs.lastFireTurn==gs.turn ? "下轮就绪" : sp.name, sr.x + sr.w/2, sr.y+49, 13, enoughMana ? Palette::IvoryText : Palette::SilverMuted,1,true);
                if (hov) {
                    Rect tip{sr.x - 125.0f, sr.y - 154.0f, 352.0f, 144.0f};
                    gfx.drawHollowPanel(tip, Palette::ObsidianDark, Palette::CrystalCyan);
                    gfx.drawText(sp.name + "（消耗 " + std::to_string(sp.manaCost) + " 蓝 · " + sp.elementTag + "）", tip.x + 12.0f, tip.y + 8.0f, 12.5f, Palette::GoldAccent);
                    gfx.drawText(sp.shortDesc, tip.x + 12.0f, tip.y + 35.0f, 13.0f, Palette::IvoryText, 0, false, tip.w - 24.0f);
                    gfx.drawText(sp.terrainCombo, tip.x + 12.0f, tip.y + 84.0f, 13.0f, Palette::CrystalCyan, 0, false, tip.w - 24.0f);
                }
            } else {
                gfx.drawText("未解锁", sr.x + sr.w * 0.5f, sr.y + 49.0f, 11.5f, {0.48f, 0.50f, 0.56f, 0.65f}, 1, true);
            }
        }

        // BLUE MANA BAR directly beneath the 5 Player Spells! (Req #7!)
        float manaW = 5 * spW + 4 * spGap;
        Rect mb{spellsX, dockY + 78.0f, manaW, 18.0f};
        float mr = std::clamp((float)gs.mana / std::max(1, gs.maxMana), 0.0f, 1.0f);
        gfx.fillRect(mb.x, mb.y, mb.w, mb.h, {0.06f, 0.09f, 0.16f, 0.96f});
        gfx.fillRect(mb.x, mb.y, mb.w * mr, mb.h, {0.22f, 0.56f, 0.96f, 0.96f});
        gfx.drawRectOutline(mb.x, mb.y, mb.w, mb.h, Palette::CrystalCyan, 1.1f);
        gfx.drawText("法力  " + std::to_string(gs.mana) + " / " + std::to_string(gs.maxMana) + "  （每回合 +" + std::to_string(gs.calcManaRegen()) + "）",
                     mb.x + mb.w * 0.5f, mb.y + 9.0f, 11.5f, Palette::IvoryText, 1, true);

        // 3) Right section: 4-Slot Consumables Belt (1-4)
        float beltX = spellsX + manaW + 18.0f;
        gfx.drawLine(beltX - 9.0f, dockY + 8.0f, beltX - 9.0f, dockY + dockH - 8.0f, {0.8f, 0.8f, 0.8f, 0.35f}, 1.0f);
        gfx.drawText("战术消耗品 [1-4]", beltX, dockY + 6.0f, 11.5f, Palette::SilverMuted);
        float cw = std::min(96.0f, ((float)W - 24.0f - beltX - 18.0f) / 4.0f);
        for (int i = 0; i < 4; ++i) {
            Rect sr{beltX + i * (cw + 6.0f), dockY + 24.0f, cw, 70.0f};
            out.beltRects.push_back(sr);
            bool has = (i < (int)gs.belt.size() && gs.belt[i].count > 0);
            bool act = (gs.activeConsumableSlot == i);
            bool hov = sr.contains(mx, my);
            gfx.fillRect(sr.x, sr.y, sr.w, sr.h, act ? Color4{0.14f, 0.25f, 0.32f, 0.95f} : Color4{0.055f, 0.065f, 0.095f, 0.86f});
            gfx.drawRectOutline(sr.x, sr.y, sr.w, sr.h, act ? Palette::CrystalCyan : (has && hov ? Palette::GoldAccent : Palette::HairlineSilver), act ? 1.8f : 1.0f);
            gfx.drawText("[" + std::to_string(i + 1) + "]", sr.x + 4.0f, sr.y + 3.0f, 9.5f, Palette::SilverMuted);
            if (has) {
                const auto& cd = gs.db.getConsumable(gs.belt[i].kind);
                gfx.drawText("×" + std::to_string(gs.belt[i].count), sr.x + sr.w - 4.0f, sr.y + 3.0f, 10.5f, Palette::GoldAccent, 2, false);
                gfx.drawText(cd.name, sr.x + sr.w * 0.5f, sr.y + 36.0f, 11.8f, Palette::IvoryText, 1, true);
                if (hov) {
                    Rect tip{sr.x - 130.0f, sr.y - 68.0f, 230.0f, 60.0f};
                    gfx.drawHollowPanel(tip, Palette::ObsidianDark, Palette::GoldAccent);
                    gfx.drawText(cd.name, tip.x + 10.0f, tip.y + 6.0f, 12.5f, Palette::GoldAccent);
                    gfx.drawText(cd.desc, tip.x + 10.0f, tip.y + 24.0f, 11.0f, Palette::IvoryText, 0, false, tip.w - 20.0f);
                }
            } else {
                gfx.drawText("空槽", sr.x + sr.w * 0.5f, sr.y + 36.0f, 11.0f, {0.45f, 0.47f, 0.52f, 0.55f}, 1, true);
            }
        }
    }
};

} // namespace crown
