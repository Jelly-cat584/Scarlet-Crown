#pragma once
#include "game_logic.hpp"
#include "gl_text_art.hpp"
#include "audio_engine.hpp"
#include "battle_view.hpp"
#include <cmath>
#include <functional>

namespace crown {

struct UIAction {
    Rect rect;
    std::function<void()> onClick;
    std::string hoverSfx;
};

struct SliderWidget {
    Rect track;
    float* valuePtr = nullptr;
    std::function<void(float)> onChange;
};

class ScreensAndOverlays {
public:
    std::vector<UIAction> actions;
    std::vector<SliderWidget> sliders;
    int draggingSliderIdx = -1;

    void clearInteractives() {
        actions.clear();
        sliders.clear();
    }

    // ==================== 1. OPTIMIZED V3.0 TITLE SCREEN (KR1 EMBLEM + MOON EASTER EGG + ACHIEVEMENTS!) ====================
    void renderTitle(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my, float t,
                     std::function<void()> onQuit, std::function<void()> onToggleFullscreen) {
        (void)onToggleFullscreen;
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
        if (gs.overlay==OverlayKind::None) {
            if (moonR.contains(mx,my)) {
                float r=radius+4*std::sin(t*5.f);
                gfx.drawCircleOutline(moonX,moonY,r,r,{.72f,.90f,1,.45f},1.4f,32);
            }
            actions.push_back({moonR,[&](){
                audio.playSfx("crystal_chime",.85f);
                gs.unlockAchievement("ach_moon_secret");
                gs.showToast("月亮上没有兔子，只有碎晶在夜空中回响……");
            },"ui_hover"});
        }

        // The crest, title and all menu hit areas share the original oscillation.
        const float embY = top + (900.f * .068f + std::sin(t * 2.1f) * 4.5f) * scale;
        const float aura = .55f + .45f * std::sin(t * 2.8f);
        const float halo = (76.f + aura * 8.f) * scale;
        gfx.fillCircle(cx,embY+66*scale,halo,halo,{.42f,.78f,1,.10f*aura},28);
        gfx.fillCircle(cx,embY+66*scale,56*scale,56*scale,{.96f,.78f,.34f,.12f*aura},24);
        gfx.drawTexture(gfx.getTexture("ui/app_icon_emblem.png"),cx-68*scale,embY-2*scale,136*scale,136*scale);

        const float topY = embY + 146.f * scale;
        gfx.drawText("CROWN  EXPEDITION  ·  V4.0  典藏版",cx,topY,13.5f*scale,Palette::SilverMuted,1,true);
        gfx.drawText("王 棋 远 征",cx,topY+46*scale,54*scale,Palette::IvoryText,1,true);
        gfx.drawHollowDivider(cx,topY+86*scale,205*scale,Palette::GoldAccent);
        gfx.drawText("碎 晶 纪 元 · 王 冠 的 代 价",cx,topY+112*scale,19*scale,Palette::GoldAccent,1,true);

        struct MenuItem { std::string label; std::function<void()> fn; };
        std::vector<MenuItem> items;
        if (gs.hasSaveFile) {
            items.push_back({"继 续 征 途", [&]() {
                audio.playSfx("ui_click");
                gs.screen = ScreenMode::WorldMap; gs.overlay = OverlayKind::None;
                audio.playBgm(gs.timeOfDay == TimeOfDay::Night ? "bgm_night" : "bgm_map");
            }});
        }
        items.push_back({"开 启 远 征", [&]() {
            audio.playSfx("ui_click"); gs.requestCampaign();
        }});
        items.push_back({"回 顾 序 章", [&]() {
            audio.playSfx("page_flip");
            gs.previewPrologue = true;
            gs.cgSlideIdx = 0;
            gs.cgFlipProgress = gs.cgElapsed = 0;
            gs.screen = ScreenMode::Prologue;
        }});
        items.push_back({"远 征 典 籍", [&]() {
            audio.playSfx("page_flip"); gs.triggerBookFlip(1); gs.overlay = OverlayKind::Bestiary;
        }});
        items.push_back({"远 征 成 就  (" + std::to_string(gs.unlockedAchievements.size()) + "/" + std::to_string(gs.db.achievements.size()) + ")", [&]() {
            audio.playSfx("ui_click"); gs.overlay = OverlayKind::Achievements;
        }});
        items.push_back({"游 戏 设 置", [&]() {
            audio.playSfx("ui_click"); gs.overlay = OverlayKind::EscSettings;
        }});
        items.push_back({"退 出 游 戏", onQuit});

        const float menuY = topY + 150.f*scale;
        const float step = (items.size()>=7 ? 42.f : 46.f)*scale;
        for (size_t i=0; i<items.size(); ++i) {
            Rect r{cx-156*scale,menuY+i*step,312*scale,36*scale};
            bool hover = r.contains(mx,my) && gs.overlay==OverlayKind::None;
            if (hover) {
                gfx.fillRect(r.x,r.y,r.w,r.h,{.92f,.84f,.62f,.11f});
                gfx.drawHollowDivider(cx,r.y+r.h,126*scale,Palette::GoldAccent);
                for (int side : {-1,1})
                    gfx.drawDiamond(cx+108*scale*side,r.y+r.h*.5f,4.2f*scale,Palette::GoldAccent,Palette::HairlineBright);
            }
            gfx.drawText(items[i].label,cx,r.y+r.h*.5f,(hover?19.5f:18.f)*scale,
                         hover?Palette::GoldAccent:Palette::IvoryText,1,true);
            if (gs.overlay==OverlayKind::None) actions.push_back({r,items[i].fn,"book_tick"});
        }
        if (gs.invalidSave) gfx.drawText("进度读取失败，开启新远征前请备份存档。",cx,top+771*scale,14*scale,Palette::GoldAccent,1,true);
        gfx.drawText("F11  全屏      ·      Esc  设置      ·      B  典籍",cx,view.y+H-38*scale,14*scale,Palette::SilverMuted,1,true);
        Rect badge{view.x+W-310*scale,view.y+H-72*scale,286*scale,44*scale};
        gfx.fillRect(badge.x,badge.y,badge.w,badge.h,{.03f,.04f,.07f,.82f});
        gfx.drawRectOutline(badge.x,badge.y,badge.w,badge.h,{.92f,.77f,.44f,.55f});
        gfx.drawText("★ 成就进度 "+std::to_string(gs.unlockedAchievements.size())+" / "+
                     std::to_string(gs.db.achievements.size())+"  ·  实录管弦配乐",
                     badge.x+badge.w*.5f,badge.y+badge.h*.5f,12.2f*scale,Palette::GoldAccent,1,true);
        if (gs.overlay==OverlayKind::None)
            actions.push_back({badge,[&](){audio.playSfx("ui_click");gs.overlay=OverlayKind::Achievements;},"ui_hover"});
    }

    void renderCGSequence(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my, float dt, bool isEnding) {
        int W = gfx.width(), H = gfx.height();
        const auto& slides = isEnding ? gs.db.endingSlides : gs.db.prologueSlides;
        int idx = std::clamp(gs.cgSlideIdx, 0, (int)slides.size() - 1);
        auto slide = slides[idx];
        if (isEnding && gs.endingChoice != 2 && idx > 0) {
            const bool crown = gs.endingChoice == 0;
            if (idx == 1) {
                slide.chapterTag = crown ? "王国黎明  ·  加冕" : "破碎王座  ·  断誓";
                slide.caption = crown ? "艾琳把最后一枚星晶放回王冠。「答应我，哥哥，明年春天，把城门外那片地留给麦子。」" :
                    "艾德里克把王冠置于石阶上，一剑劈开。星光像雪一样落下来。自初代国王起，王座第一次空了。";
            } else if (idx == 2) {
                slide.chapterTag = crown ? "王国黎明  ·  告别" : "破碎王座  ·  重逢";
                slide.caption = crown ? "封印闭合前，艾德里克最后一次握住妹妹的手。城里响起了久违的晨钟。他站在那里，等到最后一缕星光从指间消失。" :
                    "「他们会叫你什么？」艾琳伸出手。\n「随便。」他接过她的行囊，「你还是叫我哥哥。」";
            } else if (idx == 3) {
                slide.chapterTag = crown ? "王国黎明  ·  麦田" : "破碎王座  ·  归途";
                slide.caption = crown ? "翌年，城外的麦子长到齐腰。每到收割那天，国王总会留下一小垄，任风把金色的穗子吹向北方。" :
                    "各城推选了自己的守夜人。罗兰把旧王旗裁成两件斗篷，送那对兄妹走过最后一座关隘。";
            } else if (idx == 4) {
                slide.chapterTag = crown ? "结局  ·  王国黎明" : "结局  ·  破碎王座";
                slide.caption = "感谢游玩《王棋远征：碎晶纪元》\n王棋远征制作组   ·   配乐  Kevin MacLeod";
            }
        } else if (isEnding && idx == 4) slide.chapterTag = "结局  ·  星辰重生";

        if (gs.overlay == OverlayKind::None) {
            gs.cgElapsed += dt;
            if (gs.cgFlipProgress > 0.0f) gs.cgFlipProgress = std::max(0.0f, gs.cgFlipProgress - dt * 1.45f);
            if (isEnding && gs.cgElapsed >= slide.durationSec && idx + 1 < (int)slides.size()) {
                gs.cgPrevSlideIdx = idx; gs.cgSlideIdx++; gs.cgElapsed = 0; gs.cgFlipProgress = 1.0f;
                audio.playSfx("page_flip", 0.9f, 0.04f);
            }
        }
        float p = std::clamp(gs.cgElapsed / std::max(1.0f, slide.durationSec), 0.0f, 1.0f);
        const Rect view=gfx.frame();
        gfx.drawTextureCover(gfx.getTexture(slide.imagePath),view.x,view.y,view.w,view.h,
                             slide.zoomStart + (slide.zoomEnd - slide.zoomStart) * p,
                             slide.panStartX + (slide.panEndX - slide.panStartX) * p,
                             slide.panStartY + (slide.panEndY - slide.panStartY) * p);

        if (gs.cgFlipProgress > 0.01f && gs.cgPrevSlideIdx >= 0 && gs.cgPrevSlideIdx < (int)slides.size()) {
            const auto& prev = slides[gs.cgPrevSlideIdx];
            float ease = gs.cgFlipProgress * gs.cgFlipProgress * (3.0f - 2.0f * gs.cgFlipProgress);
            float pageW = view.w * ease;
            glEnable(GL_SCISSOR_TEST);
            GLint viewport[4];
            glGetIntegerv(GL_VIEWPORT, viewport);
            glScissor(viewport[0], viewport[1], int(viewport[2] * ease), viewport[3]);
            gfx.drawTextureCover(gfx.getTexture(prev.imagePath), view.x-(view.w-pageW)*.25f,view.y,view.w,view.h,prev.zoomEnd, prev.panEndX, prev.panEndY);
            glDisable(GL_SCISSOR_TEST);
            gfx.fillRect(view.x+pageW-4,view.y,6,view.h, {0.96f, 0.92f, 0.84f, 0.72f * ease});
            gfx.fillRect(view.x+pageW+2,view.y,34,view.h, {0, 0, 0, 0.52f * ease});
        }

        gfx.fillGradV(view.x,view.y,view.w,95-view.y, {0.02f, 0.025f, 0.04f, 0.86f}, {0.02f, 0.025f, 0.04f, 0.0f});
        float veilH = isEnding ? 325.0f : 415.0f;
        gfx.fillGradV(view.x, H - veilH, view.w, veilH * .48f, {.01f,.02f,.04f,0}, {.01f,.02f,.04f,.50f});
        gfx.fillRect(view.x, H - veilH * .52f, view.w, veilH * .52f-view.y, {.01f,.02f,.04f,.50f});
        gfx.fillGradV(view.x, (float)H - veilH, view.w, veilH-view.y, {0.02f, 0.025f, 0.04f, 0.0f}, {0.02f, 0.025f, 0.04f, 0.96f});
        gfx.drawText(slide.chapterTag, W * 0.5f, 36.0f, 22.0f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, 60.0f, 180.0f, Palette::HairlineSilver);
        std::string caption = slide.caption;
        if (!isEnding) {
            size_t end = 0;
            int remaining = int(gs.cgElapsed * 24);
            while (end < caption.size() && remaining-- > 0) {
                ++end;
                while (end < caption.size() && (caption[end] & 0xc0) == 0x80) ++end;
            }
            caption.resize(end);
        }
        gfx.drawText(caption, W * 0.5f, isEnding ? ((float)H - 197.0f) : ((float)H - 226.0f), isEnding ? 19.0f : 20.0f,
                     {Palette::IvoryText.r, Palette::IvoryText.g, Palette::IvoryText.b, std::clamp(gs.cgElapsed * 1.1f, 0.0f, 1.0f)}, 1, false, std::min(1060.0f, W - 180.0f));

        if (slides.size() > 1) {
            float dotSpan = (slides.size() - 1) * 24.0f;
            for (int i = 0; i < (int)slides.size(); ++i) {
                gfx.drawDiamond(W * 0.5f - dotSpan * 0.5f + i * 24.0f, (float)H - 54.0f, i == idx ? 5.5f : 3.5f,
                                i == idx ? Palette::GoldAccent : Palette::ObsidianDark, Palette::HairlineBright, 1.2f);
            }
        }
        if (gs.overlay == OverlayKind::None) {
            if (!isEnding) {
                Rect sb{W * 0.5f - 115.0f, (float)H - 68.0f, 230.0f, 44.0f};
                gfx.drawHollowButton(sb, gs.previewPrologue ? "返回主界面" : "踏上远征地图  ›", sb.contains(mx, my), true, false, 17.0f);
                actions.push_back({sb, [&]() { audio.playSfx("page_flip"); gs.finishPrologue(); }, "ui_hover"});
            } else {
                if (idx > 0) {
                    Rect pb{64.0f, (float)H - 66.0f, 128.0f, 38.0f};
                    gfx.drawHollowButton(pb, "‹  上一幕", pb.contains(mx, my), false, false, 15.0f);
                    actions.push_back({pb, [&, idx]() { audio.playSfx("page_flip"); gs.cgPrevSlideIdx = idx; gs.cgSlideIdx = idx - 1; gs.cgElapsed = 0; gs.cgFlipProgress = 1.0f; }, "ui_hover"});
                }
                if (idx + 1 < (int)slides.size()) {
                    Rect nb{(float)W - 196.0f, (float)H - 66.0f, 132.0f, 38.0f};
                    gfx.drawHollowButton(nb, "翻页  ›", nb.contains(mx, my), true, false, 15.0f);
                    actions.push_back({nb, [&, idx]() { audio.playSfx("page_flip"); gs.cgPrevSlideIdx = idx; gs.cgSlideIdx = idx + 1; gs.cgElapsed = 0; gs.cgFlipProgress = 1.0f; }, "ui_hover"});
                } else {
                    Rect fb{W * 0.5f - 210.0f, (float)H - 68.0f, 195.0f, 42.0f};
                    Rect ab{W * 0.5f + 15.0f,  (float)H - 68.0f, 195.0f, 42.0f};
                    gfx.drawHollowButton(fb, "返回主界面", fb.contains(mx, my), false, false, 16.0f);
                    gfx.drawHollowButton(ab, "开启新远征", ab.contains(mx, my), true, false, 16.0f);
                    actions.push_back({fb, [&]() { audio.playSfx("ui_click"); gs.screen = ScreenMode::Title; audio.playBgm("bgm_title"); }, "ui_hover"});
                    actions.push_back({ab, [&]() { audio.playSfx("ui_click"); gs.requestCampaign(); }, "ui_hover"});
                }
            }
        }
    }

    // ==================== 3. PROGRESSIVE DAY/NIGHT/RAIN WORLD MAP + HUB TOOLS (Req #3, #8, #9!) ====================
    void renderWorldMap(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my, float dt, float t) {
        int W = gfx.width(), H = gfx.height();
        // Smooth Day/Night visual sky interpolation! (Req #9!)
        float targetTod = (float)gs.timeOfDay;
        float diff = targetTod - gs.visualTimeOfDay;
        if (diff < -2.0f) diff += 4.0f;
        if (diff >  2.0f) diff -= 4.0f;
        gs.visualTimeOfDay = std::fmod(gs.visualTimeOfDay + diff * std::min(1.0f, dt * 2.2f) + 4.0f, 4.0f);

        // Compute smooth tint from Dawn(0) -> Day(1) -> Dusk(2) -> Night(3)
        Color4 mapTint{1, 1, 1, 1};
        Color4 skyVeil{0, 0, 0, 0};
        if (gs.timeOfDay == TimeOfDay::Dawn)      { mapTint = {0.96f, 0.88f, 0.84f, 1.0f}; skyVeil = {0.22f, 0.12f, 0.10f, 0.14f}; }
        else if (gs.timeOfDay == TimeOfDay::Day)  { mapTint = {1.00f, 0.99f, 0.95f, 1.0f}; skyVeil = {0.0f, 0.0f, 0.0f, 0.0f}; }
        else if (gs.timeOfDay == TimeOfDay::Dusk) { mapTint = {0.88f, 0.72f, 0.58f, 1.0f}; skyVeil = {0.28f, 0.10f, 0.06f, 0.22f}; }
        else                                      { mapTint = {0.42f, 0.48f, 0.68f, 1.0f}; skyVeil = {0.04f, 0.06f, 0.18f, 0.42f}; }

        const Rect view=gfx.frame();
        gfx.drawTextureCover(gfx.getTexture("ui/world_map_bg.png"),view.x,view.y,view.w,view.h, 1.02f, 0, 0, mapTint);
        if (skyVeil.a > 0.01f) gfx.fillRect(view.x,view.y,view.w,view.h,skyVeil);

        // Twinkling night stars across upper map when Night!
        if (gs.timeOfDay == TimeOfDay::Night) {
            for (int i = 0; i < 36; ++i) {
                float sx = std::fmod(i * 191.7f, (float)W);
                float sy = 60.0f + std::fmod(i * 83.3f, H * 0.45f);
                float tw = 0.35f + 0.65f * std::sin(t * 2.8f + i);
                gfx.fillCircle(sx, sy, 1.8f, 1.8f, {0.88f, 0.94f, 1.0f, tw * 0.75f}, 8);
            }
        }

        if (gs.overlay == OverlayKind::StageBriefing) gs.briefingTime += dt;
        if (gs.toastTimer > 0) gs.toastTimer = std::max(0.0f, gs.toastTimer - dt);
        const float mX = 48.f, mY = 98.f, mW = W - 96.f, mH = H - 230.f;
        auto isNodeRevealed = [&](int nid) {
            if (nid == 11) return gs.rainMirageActive;
            return gs.clearedNodes.count(nid) > 0 || gs.unlockedNodes.count(nid) > 0;
        };

        if (!isNodeRevealed(10)) {
            gfx.mist(view.x, view.y, view.w, view.h, t, {.38f, .46f, .57f, .08f});
            const auto fog = gfx.clouds(true);
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, fog.id);
            glColor4f(.03f, .038f, .06f, .86f);
            glBegin(GL_QUAD_STRIP);
            constexpr int rows = 48;
            for (int row = 0; row <= rows; ++row) {
                const float y = view.y + view.h * row / rows;
                // Each outpost clears a wider area along its own route.
                // The temporary rain encounter never advances the campaign.
                float edge = mX;
                for (const auto& node : gs.db.mapNodes) {
                    if (node.kind == NodeKind::RainMirage || !isNodeRevealed(node.id)) continue;
                    const float dy = (y - (mY + node.mapY * mH)) / 210.f;
                    const float reach = 92.f + 84.f * std::exp(-dy * dy);
                    edge = std::max(edge, mX + node.mapX * mW + reach);
                }
                edge += 26.f * std::sin(y * .012f - 1.1f) + 13.f * std::sin(y * .027f + .4f);
                const float v = y / 810.f + .035f;
                for (float x : {view.x, view.x + view.w}) {
                    glTexCoord2f(.5f + (x - edge) / 520.f, v);
                    glVertex2f(x, y);
                }
            }
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }

        // Extend the toolbar shadows smoothly into the extra space on tall windows.
        const Color4 clear{.03f, .035f, .05f, 0.f};
        const Color4 dark{.03f, .035f, .05f, .92f};
        const Color4 outer{.03f, .035f, .05f, .60f};
        gfx.fillGradV(view.x, 0, view.w, 108.f, dark, clear);
        gfx.fillGradV(view.x, H - 138.f, view.w, 138.f, clear, dark);
        if (view.y < 0) {
            gfx.fillGradV(view.x, view.y, view.w, -view.y, outer, dark);
            gfx.fillGradV(view.x, H, view.w, -view.y, dark, outer);
        }

        // --- TOP BAR: Day/Night Clock + Resources + Persistent Hub Tools (Tavern / Blacksmith / Backpack / Sleep / Bestiary / ESC!) ---
        Color4 timeCol = (gs.timeOfDay == TimeOfDay::Night) ? Palette::VoidPurple : (gs.timeOfDay == TimeOfDay::Dusk ? Palette::GoldAccent : Palette::CrystalCyan);
        gfx.drawText("金币 " + std::to_string(gs.gold) + "   ◇   ★星星 " + std::to_string(gs.stars) + "   ◇   星晶 " + std::to_string(gs.crystalsCollected) + "/3   ◇   " + timeOfDayName(gs.timeOfDay),
                     24.0f, 26.0f, 14.5f, timeCol, 0, true);

        // Persistent Hub Tools Row Top-Right! (Req #3, #9, #10!)
        float bx = (float)W - 20.0f;
        auto placeTopBtn = [&](float w, const std::string& lab, bool hi, std::function<void()> fn) {
            bx -= w;
            Rect r{bx, 14.0f, w, 34.0f};
            gfx.drawHollowButton(r, lab, r.contains(mx, my) && gs.overlay == OverlayKind::None, hi, false, 13.0f);
            if (gs.overlay == OverlayKind::None) actions.push_back({r, fn, "ui_hover"});
            bx -= 8.0f;
        };
        placeTopBtn(88.0f, "设置 [ESC]", false, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::EscSettings; });
        placeTopBtn(112.0f, gs.unreadBestiaryAlerts > 0 ? "典籍[B]·新" : "典籍 [B]", gs.unreadBestiaryAlerts > 0, [&]() { audio.playSfx("page_flip"); gs.unreadBestiaryAlerts = 0; gs.triggerBookFlip(1); gs.overlay = OverlayKind::Bestiary; });
        placeTopBtn(106.0f, "成就 " + std::to_string(gs.unlockedAchievements.size()) + "/" + std::to_string(gs.db.achievements.size()), false, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::Achievements; });
        placeTopBtn(104.0f, "行囊 [I]", false, [&]() { audio.playSfx("page_flip"); gs.overlay = OverlayKind::Backpack; });
        placeTopBtn(108.0f, "铁匠铺 ★" + std::to_string(gs.stars), gs.stars > 0, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::Blacksmith; });
        placeTopBtn(96.0f, "王国酒馆", false, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::Tavern; });
        if (gs.timeOfDay == TimeOfDay::Night || gs.timeOfDay == TimeOfDay::Dusk) {
            placeTopBtn(122.0f, "✦ 营地安眠", true, [&]() {
                audio.playSfx("sleep_dawn", 0.85f);
                gs.sleepSkipNight();
                gs.saveProgress();
                audio.playBgm("bgm_map");
            });
        }

        // Day/Night progress pips beneath header
        const char* todPips[4] = {"黎明", "白昼", "黄昏", "黑夜"};
        for (int i = 0; i < 4; ++i) {
            float px = 26.0f + i * 54.0f;
            bool cur = ((int)gs.timeOfDay == i);
            gfx.drawDiamond(px, 52.0f, cur ? 5.0f : 3.0f, cur ? timeCol : Palette::ObsidianDark, Palette::HairlineSilver, 1.0f);
            gfx.drawText(todPips[i], px + 10.0f, 52.0f, 11.0f, cur ? timeCol : Palette::SilverMuted, 0, true);
        }

        // --- PROGRESSIVE MAP ROADS & NODES (ONLY show cleared + unlocked frontier nodes! Req #8!) ---
        for (const auto& node : gs.db.mapNodes) {
            if (!isNodeRevealed(node.id)) continue;
            float x0 = mX + node.mapX * mW, y0 = mY + node.mapY * mH;
            for (int nxtId : node.nextNodes) {
                if (!isNodeRevealed(nxtId)) continue;
                const auto& dst = gs.db.mapNodes[nxtId];
                float x1 = mX + dst.mapX * mW, y1 = mY + dst.mapY * mH;
                float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f + ((y1 < y0) ? -22.0f : 22.0f);
                glDisable(GL_TEXTURE_2D);
                glLineWidth(2.6f);
                glBegin(GL_LINES);
                for (int s = 0; s < 16; s += 2) {
                    float t0 = s / 16.0f, t1 = (s + 1) / 16.0f;
                    auto pt = [&](float u, float& ox, float& oy) {
                        float iu = 1 - u; ox = iu*iu*x0 + 2*iu*u*cx + u*u*x1; oy = iu*iu*y0 + 2*iu*u*cy + u*u*y1;
                    };
                    float ax, ay, bxp, byp; pt(t0, ax, ay); pt(t1, bxp, byp);
                    glColor4f(0.96f, 0.82f, 0.45f, 0.92f);
                    glVertex2f(ax, ay); glVertex2f(bxp, byp);
                }
                glEnd();
            }
        }

        int next = -1;
        for (int id : gs.unlockedNodes) {
            if (id < 11 && !gs.clearedNodes.count(id)) next = id;
        }
        if (gs.clearedNodes.count(10)) next = -1;
        const std::string lead = next == 0 ? "解救被困的老队长罗兰" :
            (next < 0 ? "晨星归来，可重访旧战场" : "点击亮起的据点查看简报");
        gfx.fillGradV(36, 91, 318, 100, {.04f,.08f,.13f,.95f}, {.03f,.05f,.09f,.76f});
        gfx.fillRect(36, 91, 3, 100, Palette::GoldAccent);
        gfx.drawText(next < 0 ? "远征完成" : "下一站  ·  " + gs.db.mapNodes[next].name,
                     56, 120, 19, Palette::GoldAccent, 0, true);
        gfx.drawText(lead, 56, 159, 15, Palette::IvoryText, 0, true);
        int hoveredNode = -1;
        for (const auto& node : gs.db.mapNodes) {
            if (!isNodeRevealed(node.id)) continue;
            float nx = mX + node.mapX * mW, ny = mY + node.mapY * mH;
            bool cleared = gs.clearedNodes.count(node.id) > 0;
            bool isBoss = (node.kind == NodeKind::ActBoss || node.kind == NodeKind::FinalBoss);
            bool isRain = (gs.rainNodes.count(node.id) > 0 || node.kind == NodeKind::RainMirage);
            float rad = isBoss ? 28.0f : 23.0f;
            bool hov = (std::hypot(mx - nx, my - ny) <= rad + 8.0f) && gs.overlay == OverlayKind::None;
            if (hov) hoveredNode = node.id;

            // Animated localized rain cloud + raindrops over Rain nodes! (Req #9!)
            if (isRain) {
                gfx.fillCircle(nx - 10, ny - rad - 18, 16, 9, {0.26f, 0.34f, 0.48f, 0.85f}, 14);
                gfx.fillCircle(nx + 10, ny - rad - 16, 14, 8, {0.30f, 0.38f, 0.54f, 0.85f}, 14);
                for (int r = 0; r < 5; ++r) {
                    float rx = nx - 16 + r * 8;
                    float ry = ny - rad - 8 + std::fmod(t * 55.0f + r * 11.0f, 34.0f);
                    gfx.drawLine(rx, ry, rx - 3, ry + 8, {0.55f, 0.86f, 1.0f, 0.85f}, 1.3f);
                }
            }

            if (!cleared) {
                float pr = rad + 6.0f + 4.0f * std::sin(t * 4.2f + node.id);
                Color4 pc = isRain ? Palette::CrystalCyan : (isBoss ? Palette::CrimsonDanger : Palette::GoldAccent);
                gfx.drawCircleOutline(nx, ny, pr, pr, {pc.r, pc.g, pc.b, 0.78f}, 2.0f, 28);
            }
            Color4 fill = cleared ? Color4{0.10f, 0.24f, 0.20f, 0.94f}
                        : (node.kind == NodeKind::RainMirage ? Color4{0.08f, 0.20f, 0.34f, 0.95f}
                        : (isBoss ? Color4{0.28f, 0.08f, 0.12f, 0.95f} : Color4{0.08f, 0.10f, 0.15f, 0.94f}));
            Color4 rim = cleared ? Palette::EmeraldAlly : (hov ? Palette::HairlineBright : (isBoss ? Palette::CrimsonDanger : Palette::GoldAccent));
            gfx.fillCircle(nx, ny, rad, rad, fill, 26);
            gfx.drawCircleOutline(nx, ny, rad, rad, rim, hov ? 2.6f : 1.6f, 26);

            if (cleared) {
                gfx.drawLine(nx-10,ny,nx-3,ny+8,Palette::EmeraldAlly,3);
                gfx.drawLine(nx-3,ny+8,nx+11,ny-9,Palette::EmeraldAlly,3);
            } else if (isBoss) {
                auto boss = gs.db.getUnit(node.enemyWave.substr(0, node.enemyWave.find(':')));
                gfx.drawTexture(gfx.getTexture(boss.spritePath), nx-24, ny-25, 48, 48);
            } else if (node.kind == NodeKind::Event || node.kind == NodeKind::RainMirage) {
                gfx.drawText(node.id == 11 ? "雨" : "碑", nx,ny,19,rim,1,true);
            } else if (node.victoryRule == VictoryRule::FindCrystal) {
                gfx.drawDiamond(nx,ny,13, {.13f,.51f,.68f,1}, Palette::CrystalCyan,2);
                gfx.drawLine(nx,ny-12,nx-4,ny+1,Palette::IvoryText,2);
                gfx.drawLine(nx-4,ny+1,nx,ny+12,Palette::IvoryText,2);
            } else {
                for (int side : {-1,1}) {
                    gfx.fillRect(nx+side*9-3, ny-7, 6, 16, Palette::GoldAccent);
                    gfx.fillRect(nx+side*9-4, ny-10, 8, 4, Palette::IvoryText);
                }
                gfx.fillRect(nx-6,ny-3,12,12,Palette::IvoryText);
                gfx.fillRect(nx-3,ny+2,6,7,Palette::ObsidianDark);
                gfx.drawLine(nx,ny-4,nx,ny-16,rim,1.5f);
                gfx.fillRect(nx,ny-16,8,5,Palette::CrimsonDanger);
            }
            if (node.id == next) {
                float armyX = nx - 86, armyY = ny - 45 + 2 * std::sin(3*t);
                gfx.fillCircle(armyX + 27, armyY + 50, 21, 6, {.03f,.03f,.06f,.6f});
                gfx.drawTexture(gfx.getTexture("units/hero_king.png"),armyX,armyY,54,54);
                float py = ny - rad - 19 + 3 * std::sin(3 * t);
                if (isRain) py -= 25;
                gfx.drawDiamond(nx,py,6,Palette::GoldAccent,Palette::IvoryText);
            }

            // Kingdom Rush 1 Star Rating badge under cleared nodes!
            if (cleared && gs.nodeStars.count(node.id)) {
                int st = gs.nodeStars[node.id];
                std::string sstr; for (int k = 0; k < 3; ++k) sstr += (k < st ? "★" : "☆");
                gfx.drawText(sstr, nx, ny - rad - 10.0f, 12.0f, Palette::GoldAccent, 1, true);
            }

            Rect cap{nx - 62.0f, ny + rad + 5.0f, 124.0f, 22.0f};
            gfx.fillRect(cap.x, cap.y, cap.w, cap.h, {0.03f, 0.04f, 0.06f, 0.84f});
            gfx.drawText(node.name, nx, cap.y + 11.0f, 12.0f, Palette::IvoryText, 1, true);

            if (gs.overlay == OverlayKind::None) {
                int nid = node.id;
                actions.push_back({{nx - rad - 6, ny - rad - 6, (rad + 6) * 2, (rad + 6) * 2}, [&, nid]() {
                    audio.playSfx("page_flip");
                    gs.openStageBriefing(nid);
                }, "ui_hover"});
            }
        }

        // ==================== HIDDEN CLASSIC GAME & MOVIE EASTER EGGS ON WORLD MAP! (V3.0!) ====================
        // 1) Dark Souls Coiled-Sword Bonfire tucked in foothills (0.35, 0.35)
        {
            float bx0 = mX + 0.355f * mW, by0 = mY + 0.355f * mH;
            Rect r{bx0 - 20, by0 - 26, 40, 44};
            bool hov = r.contains(mx, my) && gs.overlay == OverlayKind::None;
            float fl = 0.72f + 0.28f * std::sin(t * 9.5f);
            float radF = gs.bonfireLit ? 18.0f : 10.0f;
            gfx.fillCircle(bx0, by0 + 2, radF * fl, radF * 0.75f * fl, {1.0f, 0.45f, 0.12f, gs.bonfireLit ? 0.55f : 0.28f}, 16);
            gfx.fillCircle(bx0, by0, (gs.bonfireLit ? 9.0f : 5.0f) * fl, (gs.bonfireLit ? 12.0f : 6.0f) * fl, {1.0f, 0.85f, 0.35f, 0.92f}, 12);
            // Coiled sword silhouette planted in ash pile
            gfx.fillCircle(bx0, by0 + 10, 12, 4, {0.25f, 0.22f, 0.20f, 0.88f}, 12);
            gfx.drawLine(bx0 - 2, by0 + 8, bx0 + 5, by0 - 17, {0.82f, 0.82f, 0.86f, 0.92f}, 2.2f);
            gfx.drawLine(bx0 - 3, by0 - 11, bx0 + 11, by0 - 8, {0.82f, 0.82f, 0.86f, 0.92f}, 1.8f);
            if (hov) {
                gfx.fillRect(bx0 - 76, by0 - 44, 152, 22, {0.03f, 0.04f, 0.07f, 0.94f});
                gfx.drawRectOutline(bx0 - 76, by0 - 44, 152, 22, Palette::GoldAccent, 1.0f);
                gfx.drawText(gs.bonfireLit ? "篝火正旺 · 薪火相传" : "螺旋剑篝火（点击点燃）", bx0, by0 - 33, 10.8f, Palette::GoldAccent, 1, true);
            }
            if (gs.overlay == OverlayKind::None) {
                actions.push_back({r, [&]() {
                    audio.playSfx("bonfire_lit", 0.9f);
                    if (gs.bonfireLit) { gs.showToast("火光仍在照亮归途。"); return; }
                    gs.bonfireLit = true;
                    gs.gold += 3;
                    gs.saveProgress();
                    gs.unlockAchievement("ach_bonfire_lit");
                    gs.showToast("篝火已点燃。灰烬里留下了 3 枚金币。");
                }, "ui_hover"});
            }
        }
        // 2) Hollow Knight Iron Bench in Emerald Misty Woods (0.125, 0.785)
        {
            float hx = mX + 0.125f * mW, hy = mY + 0.785f * mH;
            Rect r{hx - 24, hy - 22, 48, 36};
            bool hov = r.contains(mx, my) && gs.overlay == OverlayKind::None;
            float lp = 0.65f + 0.35f * std::sin(t * 3.5f);
            // Wrought-iron Hollow Knight bench & glowing Lumafly lamp
            gfx.drawLine(hx - 16, hy + 4, hx + 16, hy + 4, {0.72f, 0.78f, 0.86f, 0.92f}, 2.2f);
            gfx.drawLine(hx - 14, hy - 6, hx + 14, hy - 6, {0.72f, 0.78f, 0.86f, 0.82f}, 1.6f);
            gfx.drawLine(hx - 14, hy - 6, hx - 14, hy + 10, {0.72f, 0.78f, 0.86f, 0.88f}, 1.8f);
            gfx.drawLine(hx + 14, hy - 6, hx + 14, hy + 10, {0.72f, 0.78f, 0.86f, 0.88f}, 1.8f);
            gfx.fillCircle(hx + 19, hy - 12, 8 * lp, 8 * lp, {0.82f, 0.95f, 1.0f, 0.25f * lp}, 14);
            gfx.fillCircle(hx + 19, hy - 12, 3.2f, 3.2f, {0.96f, 0.99f, 1.0f, 0.96f}, 10);
            if (hov) {
                gfx.fillRect(hx - 74, hy - 42, 148, 22, {0.03f, 0.04f, 0.07f, 0.94f});
                gfx.drawRectOutline(hx - 74, hy - 42, 148, 22, Palette::CrystalCyan, 1.0f);
                gfx.drawText("孤寂的林间长椅（小憩）", hx, hy - 31, 10.8f, Palette::CrystalCyan, 1, true);
            }
            if (gs.overlay == OverlayKind::None) {
                actions.push_back({r, [&]() {
                    audio.playSfx("crystal_chime", 0.8f);
                    gs.hollowBenchRested = true;
                    gs.unlockAchievement("ach_hollow_bench");
                    gs.showToast("在林间长椅小憩片刻，灵魂与旅途归于宁静……");
                }, "ui_hover"});
            }
        }
        // 3) Kingdom Rush Classic Clickable Sheep grazing on Emerald Pasture (0.275, 0.615)
        if (!gs.sheepPopped) {
            float sx0 = mX + 0.272f * mW, sy0 = mY + 0.612f * mH;
            float hop = (gs.sheepBounceTimer > 0.0f) ? std::abs(std::sin(gs.sheepBounceTimer * 24.0f)) * 16.0f : (std::sin(t * 2.5f) * 2.0f);
            Rect r{sx0 - 24, sy0 - 26, 48, 44};
            bool hov = r.contains(mx, my) && gs.overlay == OverlayKind::None;
            gfx.fillCircle(sx0, sy0 + 13, 15, 5, {0, 0, 0, 0.42f}, 14);
            gfx.drawTexture(gfx.getTexture("ui/easter_sheep.png"), sx0 - 22, sy0 - 26 - hop, 44, 44);
            if (hov) {
                gfx.fillRect(sx0 - 66, sy0 - 46, 132, 20, {0.03f, 0.04f, 0.07f, 0.94f});
                gfx.drawRectOutline(sx0 - 66, sy0 - 46, 132, 20, Palette::GoldAccent, 1.0f);
                gfx.drawText("草原小绵羊 (" + std::to_string(gs.sheepClickCount) + "/5)", sx0, sy0 - 36, 10.5f, Palette::IvoryText, 1, true);
            }
            if (gs.overlay == OverlayKind::None) {
                actions.push_back({r, [&]() {
                    audio.playSfx("sheep_baa", 0.88f, 0.09f);
                    gs.sheepBounceTimer = 0.45f;
                    gs.sheepClickCount++;
                    if (gs.sheepClickCount >= 5) {
                        gs.sheepPopped = true;
                        gs.gold += 2;
                        gs.saveProgress();
                        gs.unlockAchievement("ach_kr_sheep");
                        gs.showToast("咩——！小绵羊化成漫天绒毛并掉出 2 金币");
                    } else {
                        gs.showToast("咩~！小绵羊不满地摇了摇铃铛 (" + std::to_string(gs.sheepClickCount) + "/5)");
                    }
                }, "book_tick"});
            }
        }
        // 4) Warcraft III / Star Wars Frostmourne Runeblade on Northern Icy Crags (0.525, 0.155)
        {
            float fx = mX + 0.525f * mW, fy = mY + 0.155f * mH;
            Rect r{fx - 20, fy - 26, 40, 46};
            bool hov = r.contains(mx, my) && gs.overlay == OverlayKind::None;
            float gp = 0.6f + 0.4f * std::sin(t * 4.0f);
            gfx.fillCircle(fx, fy, 14 * gp, 18 * gp, {0.36f, 0.78f, 1.0f, 0.24f * gp}, 16);
            gfx.drawLine(fx - 3, fy + 14, fx + 4, fy - 18, {0.72f, 0.92f, 1.0f, 0.95f}, 3.0f);
            gfx.drawLine(fx - 8, fy - 7, fx + 12, fy - 4, {0.58f, 0.86f, 1.0f, 0.95f}, 2.4f);
            if (hov) {
                gfx.fillRect(fx - 76, fy - 44, 152, 22, {0.03f, 0.04f, 0.07f, 0.94f});
                gfx.drawRectOutline(fx - 76, fy - 44, 152, 22, Palette::CrystalCyan, 1.0f);
                gfx.drawText("插在寒崖的符文巨剑（触碰）", fx, fy - 33, 10.5f, Palette::CrystalCyan, 1, true);
            }
            if (gs.overlay == OverlayKind::None) {
                actions.push_back({r, [&]() {
                    audio.playSfx("frost_cast", 0.82f);
                    gs.frostmourneClicked = true;
                    gs.unlockAchievement("ach_frostmourne");
                    gs.showToast("「北境的誓言，仍被封在冰里。」");
                }, "ui_hover"});
            }
        }

        if (hoveredNode >= 0) {
            const auto& node = gs.db.mapNodes[hoveredNode];
            float tx = std::clamp(mx + 22.0f, 24.0f, (float)W - 350.0f);
            float ty = std::clamp(my - 30.0f, 82.0f, (float)H - 270.0f);
            Rect tip{tx, ty, 330.0f, 128.0f};
            gfx.drawHollowPanel(tip, Palette::ObsidianDark, Palette::GoldAccent);
            gfx.drawText(node.name + " · " + node.subtitle, tip.x + 14.0f, tip.y + 12.0f, 14.0f, Palette::GoldAccent, 0, false, tip.w - 28.0f);
            gfx.drawText(node.objectiveText, tip.x + 14.0f, tip.y + 42.0f, 12.5f, Palette::IvoryText, 0, false, tip.w - 28.0f);
            if (gs.rainNodes.count(node.id) || node.kind == NodeKind::RainMirage) {
                gfx.drawText("◆ 当前局部降雨：暴雨潮灵出没，必掉稀有装备！", tip.x + 14.0f, tip.y + 84.0f, 12.0f, Palette::CrystalCyan);
            } else if (gs.timeOfDay == TimeOfDay::Night) {
                gfx.drawText("✦ 当前黑夜：暗夜炎魔潜伏（金币+40%、掉稀宝）", tip.x + 14.0f, tip.y + 84.0f, 12.0f, Palette::VoidPurple);
            }
            gfx.drawText(node.kind == NodeKind::Event ? "点击查看古碑上的文字" : "点击阅览战前漫画与任务简报 ›", tip.x + 14.0f, tip.y + 104.0f, 11.5f, Palette::EmeraldAlly);
        }

        // Bottom Army Strip (with Clear Origin & Affix Rarity Border!)
        Rect ab{28.0f, (float)H - 108.0f, (float)W - 56.0f, 92.0f};
        gfx.drawHollowPanel(ab, {0.04f, 0.05f, 0.075f, 0.90f}, Palette::HairlineSilver);
        gfx.drawText("远征联军 (" + std::to_string(gs.roster.size()) + "/" + std::to_string(gs.armyCap) + ")  ·  地图随推进逐步显露  ·  在酒馆招募战友，在铁匠铺强化部队，按 I 穿戴装备",
                     ab.x + 16.0f, ab.y + 14.0f, 12.5f, Palette::GoldAccent);
        for (size_t i = 0; i < gs.roster.size(); ++i) {
            const auto& ru = gs.roster[i];
            const auto& arch = gs.db.getUnit(ru.archetypeId);
            const auto& af = gs.db.affixes[std::clamp(ru.affixIdx, 0, (int)gs.db.affixes.size() - 1)];
            Rect uc{ab.x + 16.0f + i * 190.0f, ab.y + 36.0f, 182.0f, 46.0f};
            if (uc.x + uc.w > ab.x + ab.w - 10) break;
            gfx.fillRect(uc.x, uc.y, uc.w, uc.h, {0.075f, 0.092f, 0.135f, 0.88f});
            gfx.drawRectOutline(uc.x, uc.y, uc.w, uc.h, rarityColor(af.rarity), af.rarity >= Rarity::Rare ? 1.5f : 1.0f);
            gfx.drawTexture(gfx.getTexture(arch.spritePath), uc.x + 4.0f, uc.y + 3.0f, 40.0f, 40.0f);
            gfx.drawText(arch.name, uc.x + 48.0f, uc.y + 6.0f, 12.5f, rarityColor(af.rarity));
            gfx.drawText(std::to_string(arch.footprint) + "×" + std::to_string(arch.footprint) + " · " + af.name, uc.x + 48, uc.y + 24, 12, Palette::SilverMuted);
        }
    }

    // ==================== 4. ALL INTERACTIVE OVERLAYS ====================
    void renderOverlay(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my,
                       std::function<void()> onToggleFullscreen) {
        if (gs.overlay == OverlayKind::None) return;
        const Rect view=gfx.frame();
        gfx.fillRect(view.x,view.y,view.w,view.h, {0.015f, 0.018f, 0.028f, 0.80f});

        switch (gs.overlay) {
            case OverlayKind::CrownChoice: renderCrownChoice(gfx,gs,audio,mx,my); break;
            case OverlayKind::ConfirmNew: {
                gfx.drawHollowPanel({502, 323, 596, 254}, Palette::ObsidianDark, Palette::GoldAccent);
                gfx.drawText("重新开启远征？", 800, 376, 26, Palette::GoldAccent, 1, true);
                gfx.drawText("当前战役进度将被覆盖。已解锁的成就将保留。", 800, 436, 17, Palette::IvoryText, 1, true);
                const Rect cancel{576, 482, 208, 52}, start{816, 482, 208, 52};
                gfx.drawHollowButton(cancel, "取消", cancel.contains(mx,my), true, false, 17);
                gfx.drawHollowButton(start, "覆盖并开始", start.contains(mx,my), false, false, 17);
                actions.push_back({cancel, [&]() { gs.overlay = OverlayKind::None; }, "ui_hover"});
                actions.push_back({start, [&]() {
                    gs.startNewCampaign();
                    audio.playBgm("bgm_title");
                    audio.playSfx("horn_battle", .7f);
                }, "ui_hover"});
                break;
            }
            case OverlayKind::EscSettings:   renderEscSettings(gfx, gs, audio, mx, my, onToggleFullscreen); break;
            case OverlayKind::Bestiary:      renderBestiaryBook(gfx, gs, audio, mx, my); break;
            case OverlayKind::Achievements:  renderAchievementsShowcase(gfx, gs, audio, mx, my); break;
            case OverlayKind::StageBriefing: renderStageBriefingComic(gfx, gs, audio, mx, my); break;
            case OverlayKind::Tavern:        renderTavern(gfx, gs, audio, mx, my); break;
            case OverlayKind::Blacksmith:    renderBlacksmithStarTree(gfx, gs, audio, mx, my); break;
            case OverlayKind::Backpack:      renderBackpack(gfx, gs, audio, mx, my); break;
            case OverlayKind::StoryEvent:    renderStoryEvent(gfx, gs, audio, mx, my); break;
            case OverlayKind::VictorySpoils: renderVictorySpoils(gfx, gs, audio, mx, my); break;
            default: break;
        }
    }

    // ==================== GLOBAL STEAM-STYLE ACHIEVEMENT POPUP TOAST (SLIDES IN, DINGS, SLIDES OUT!) ====================
    void renderAchievementToast(GfxRenderer& gfx, const GameState& gs) {
        if ((gs.screen == ScreenMode::WorldMap || gs.screen == ScreenMode::Title) && gs.toastTimer > 0 && gs.overlay == OverlayKind::None) {
            gfx.fillRect(510, 724, 580, 42, Palette::ObsidianDark);
            gfx.drawText(gs.toastText, 800, 745, 15, Palette::GoldAccent, 1, true);
        }
        if (!gs.hasActiveAchToast) return;
        const auto& at = gs.activeAchToast;
        int W = gfx.width(), H = gfx.height();
        float slide = 1.0f; // 0 = offscreen right, 1 = fully shown!
        if (at.elapsed < 0.42f) {
            float u = at.elapsed / 0.42f;
            // Smooth easeOutBack pop-in!
            float c1 = 1.70158f, c3 = c1 + 1.0f;
            slide = 1.0f + c3 * std::pow(u - 1.0f, 3.0f) + c1 * std::pow(u - 1.0f, 2.0f);
        } else if (at.elapsed > at.duration - 0.52f) {
            float u = std::clamp((at.duration - at.elapsed) / 0.52f, 0.0f, 1.0f);
            slide = u * u * (3.0f - 2.0f * u);
        }

        float w = 382.0f, h = 96.0f;
        float targetX = (float)W - w - 18.0f;
        float x = (float)W + 24.0f + (targetX - ((float)W + 24.0f)) * slide;
        float y = (float)H - h - 18.0f;
        if (gs.screen == ScreenMode::Battle) y = 106;
        if (gs.screen == ScreenMode::WorldMap) y -= 102;

        // Steam dark-slate obsidian card with golden achievement rim & subtle shimmer sweep
        gfx.fillRect(x - 4, y - 4, w + 8, h + 8, {0, 0, 0, 0.52f});
        gfx.fillGradV(x, y, w, h, {0.075f, 0.098f, 0.145f, 0.98f}, {0.042f, 0.056f, 0.088f, 0.98f});
        gfx.drawRectOutline(x, y, w, h, Palette::GoldAccent, 1.8f);
        gfx.drawRectOutline(x + 3, y + 3, w - 6, h - 6, {Palette::CrystalCyan.r, Palette::CrystalCyan.g, Palette::CrystalCyan.b, 0.35f}, 1.0f);

        // Moving golden light sheen across card shortly after landing!
        if (at.elapsed > 0.35f && at.elapsed < 1.35f) {
            float sp = (at.elapsed - 0.35f);
            float sx = x + sp * w;
            gfx.fillRect(std::clamp(sx - 24.0f, x, x + w), y + 2, 32.0f, h - 4, {1.0f, 0.90f, 0.55f, 0.14f * (1.0f - sp)});
        }

        // Golden circular achievement badge on left
        float bx = x + 42.0f, by = y + h * 0.5f;
        gfx.fillCircle(bx, by, 27.0f, 27.0f, {0.16f, 0.12f, 0.05f, 0.98f}, 24);
        gfx.drawCircleOutline(bx, by, 27.0f, 27.0f, Palette::GoldAccent, 2.2f, 24);
        gfx.drawCircleOutline(bx, by, 22.0f, 22.0f, {1.0f, 0.94f, 0.68f, 0.65f}, 1.0f, 24);
        gfx.drawText(at.badgeTag, bx, by, 22.0f, Palette::GoldAccent, 1, true);

        gfx.drawText("✦ 成就已解锁 · ACHIEVEMENT", x + 82.0f, y + 11.0f, 11.0f, Palette::CrystalCyan);
        gfx.drawText(at.title, x + 82.0f, y + 29.0f, 15.5f, Palette::GoldAccent, 0, false, w - 96.0f);
        gfx.drawText(at.desc,  x + 82.0f, y + 51.0f, 11.2f, Palette::IvoryText, 0, false, w - 96.0f);
    }

private:
    // --- KINGDOM RUSH PRE-STAGE COMIC + BRIEFING + NEW SPELL UNLOCK! (Req #5, #7, #8!) ---
    void renderStageBriefingComic(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        const auto& node = gs.db.mapNodes[std::clamp(gs.briefingNodeId, 0, (int)gs.db.mapNodes.size() - 1)];
        Rect p{W * 0.5f - 520.0f, H * 0.5f - 355.0f, 1040.0f, 710.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::GoldAccent);

        gfx.drawText(node.name + "  ·  " + node.subtitle, W * 0.5f, p.y + 30.0f, 24.0f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 54.0f, 260.0f, Palette::GoldAccent);

        // 3-Panel Progressive Story Comic Strip! (Kingdom Rush × Lobotomy Corp!)
        Rect comicR{p.x + 42.0f, p.y + 68.0f, p.w - 84.0f, 345.0f};
        gfx.fillRect(comicR.x - 2, comicR.y - 2, comicR.w + 4, comicR.h + 4, Palette::GoldAccent);
        gfx.drawTextureCover(gfx.getTexture(node.comicPath), comicR.x, comicR.y, comicR.w, comicR.h, 1.0f, 0, 0);

        for (int panel = 0; panel < 3; ++panel) {
            float opacity = std::clamp(1.f - (gs.briefingTime - .17f * panel) / .45f, 0.f, 1.f);
            if (opacity > 0) gfx.fillRect(comicR.x + comicR.w/3 * panel, comicR.y, comicR.w/3,
                                           comicR.h, {.035f,.045f,.065f,opacity});
        }
        // Story Narrative + Objective + New Unlocked Manual Spell Banner!
        gfx.drawText(node.storyBrief, p.x + 48.0f, comicR.y + comicR.h + 16.0f, 14.5f, Palette::IvoryText, 0, false, p.w - 96.0f);

        Rect objBox{p.x + 48.0f, p.y + p.h - 134.0f, p.w - 96.0f, 52.0f};
        gfx.fillRect(objBox.x, objBox.y, objBox.w, objBox.h, {0.10f, 0.14f, 0.20f, 0.85f});
        gfx.drawRectOutline(objBox.x, objBox.y, objBox.w, objBox.h, Palette::CrystalCyan, 1.2f);
        gfx.drawText(node.objectiveText, objBox.x + 16.0f, objBox.y + 10.0f, 14.0f, Palette::CrystalCyan);
        std::string extra = (gs.timeOfDay == TimeOfDay::Night ? "✦ 当前为黑夜战场（将刷出强力暗夜恶魔，击杀必掉稀有装备！）" :
                            (gs.rainNodes.count(node.id) || node.kind == NodeKind::RainMirage ? "◆ 当前局部降雨（雷魔法导电+5，暴雨潮灵携宝现身！）" :
                             "提示：战场可拖拽施放玩家魔法，点击底部头像可随时指挥单兵推进！"));
        gfx.drawText(extra, objBox.x + 16.0f, objBox.y + 30.0f, 12.0f, Palette::GoldAccent);

        Rect backBtn{W * 0.5f - 220.0f, p.y + p.h - 62.0f, 180.0f, 44.0f};
        Rect goBtn  {W * 0.5f + 20.0f,  p.y + p.h - 62.0f, 220.0f, 44.0f};
        gfx.drawHollowButton(backBtn, "返回大地图", backBtn.contains(mx, my), false, false, 15.5f);
        gfx.drawHollowButton(goBtn,   "率军出征  ›", goBtn.contains(mx, my), true, false, 17.0f);
        actions.push_back({backBtn, [&]() { audio.playSfx("page_flip"); gs.overlay = OverlayKind::None; }, "ui_hover"});
        int nid = node.id;
        actions.push_back({goBtn, [&, nid]() {
            audio.playSfx("horn_battle", 0.72f);
            gs.setupBattleForNode(nid);
            audio.playBgm(gs.battleIsNight ? "bgm_night" : gs.db.actBgms[gs.currentAct]);
            if (gs.battleIsRain) audio.playSfx("rain_thunder", 0.7f);
        }, "ui_hover"});
    }

    // --- PERSISTENT WORLD MAP TAVERN (RECRUIT + REFRESH + RARE AFFIX HEROES! Req #3 & #10!) ---
    void renderTavern(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 520.0f, H * 0.5f - 305.0f, 1040.0f, 610.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::GoldAccent);

        gfx.drawText("王 国 酒 馆  ·  招 募 传 奇 战 友", W * 0.5f, p.y + 34.0f, 25.0f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 60.0f, 240.0f, Palette::GoldAccent);
        gfx.drawText("金币：" + std::to_string(gs.gold) + "    ◇    联军规模：" + std::to_string(gs.roster.size()) + "/" + std::to_string(gs.armyCap) + "    ◇    刷新可能出现【稀有/史诗/传说词条】强力英雄！",
                     W * 0.5f, p.y + 84.0f, 14.0f, Palette::IvoryText, 1, true);

        float cw = 228.0f, gap = 16.0f;
        float sx = W * 0.5f - (4 * cw + 3 * gap) * 0.5f;
        for (int i = 0; i < (int)gs.tavernPool.size(); ++i) {
            const auto& cand = gs.tavernPool[i];
            const auto& arch = gs.db.getUnit(cand.archetypeId);
            const auto& af = gs.db.affixes[std::clamp(cand.affixIdx, 0, (int)gs.db.affixes.size() - 1)];
            Color4 rc = rarityColor(af.rarity);
            Rect c{sx + i * (cw + gap), p.y + 114.0f, cw, 396.0f};
            gfx.drawHollowPanel(c, Palette::ObsidianSoft, cand.hired ? Color4{0.35f,0.35f,0.38f,0.4f} : rc);

            gfx.drawText("[" + rarityName(af.rarity) + "] " + af.name, c.x + cw * 0.5f, c.y + 18.0f, 13.0f, rc, 1, true);
            gfx.drawTexture(gfx.getTexture(arch.spritePath), c.x + cw * 0.5f - 54.0f, c.y + 32.0f, 108.0f, 108.0f);
            gfx.drawText(arch.name, c.x + cw * 0.5f, c.y + 154.0f, 17.0f, Palette::IvoryText, 1, true);
            gfx.drawText("体型 " + std::to_string(arch.footprint) + "×" + std::to_string(arch.footprint) + (arch.isFlying ? " · 飞行" : ""), c.x + cw * 0.5f, c.y + 176.0f, 12.0f, Palette::CrystalCyan, 1, true);
            gfx.drawText("血" + std::to_string(arch.maxHp + af.bonusHp) + " 攻" + std::to_string(arch.atk + af.bonusAtk) + " 速" + std::to_string(arch.speed + af.bonusSpeed) + " 甲" + std::to_string(arch.guard + af.bonusGuard),
                         c.x + cw * 0.5f, c.y + 200.0f, 12.5f, Palette::GoldAccent, 1, true);
            gfx.drawText("词条：" + af.desc, c.x + 14.0f, c.y + 220.0f, 11.5f, rc, 0, false, cw - 28.0f);
            gfx.drawText("【" + arch.skillName + "】" + arch.skillDesc, c.x + 14.0f, c.y + 260.0f, 11.2f, Palette::SilverMuted, 0, false, cw - 28.0f);

            Rect hb{c.x + 20.0f, c.y + c.h - 46.0f, cw - 40.0f, 34.0f};
            bool full = (int)gs.roster.size() >= gs.armyCap;
            bool canHire = !cand.hired && !full && gs.gold >= cand.price;
            std::string hlab = cand.hired ? "已入列" : (full ? "军力已满" : ("招募 · " + std::to_string(cand.price) + " 金币"));
            gfx.drawHollowButton(hb, hlab, hb.contains(mx, my) && canHire, canHire, !canHire, 13.5f);
            if (canHire) {
                int ci = i;
                actions.push_back({hb, [&, ci]() {
                    auto& tc = gs.tavernPool[ci];
                    gs.gold -= tc.price;
                    tc.hired = true;
                    const auto& af2 = gs.db.affixes[tc.affixIdx];
                    gs.recruitHero(tc.archetypeId, "王国酒馆重金招募(" + af2.name + ")", tc.affixIdx);
                    if (af2.rarity >= Rarity::Rare) gs.unlockAchievement("ach_tavern_gambler");
                    audio.playSfx("horn_battle", 0.65f);
                    gs.saveProgress();
                }, "ui_hover"});
            }
        }

        // Refresh Tavern Button + Close Button!
        Rect refBtn{W * 0.5f - 230.0f, p.y + p.h - 66.0f, 210.0f, 42.0f};
        Rect clsBtn{W * 0.5f + 20.0f,  p.y + p.h - 66.0f, 210.0f, 42.0f};
        bool canRef = (gs.gold >= gs.tavernRefreshCost);
        gfx.drawHollowButton(refBtn, "刷新名单 (" + std::to_string(gs.tavernRefreshCost) + " 金币)", refBtn.contains(mx, my) && canRef, false, !canRef, 15.0f);
        gfx.drawHollowButton(clsBtn, "离开酒馆", clsBtn.contains(mx, my), true, false, 15.5f);
        if (canRef) {
            actions.push_back({refBtn, [&]() {
                gs.gold -= gs.tavernRefreshCost;
                gs.rollTavernPool();
                gs.saveProgress();
                audio.playSfx("page_flip");
            }, "ui_hover"});
        }
        actions.push_back({clsBtn, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::None; }, "ui_hover"});
    }

    // --- PERSISTENT BLACKSMITH: KINGDOM RUSH 1 STAR UPGRADE TREE! (Req #3!) ---
    void renderBlacksmithStarTree(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 540.0f, H * 0.5f - 325.0f, 1080.0f, 650.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::GoldAccent);

        gfx.drawText("铁 匠 铺  ·  王 国 星 辰 强 化 树", W * 0.5f, p.y + 34.0f, 25.0f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 60.0f, 260.0f, Palette::GoldAccent);
        gfx.drawText("可用星星：★ " + std::to_string(gs.stars) + "    ◇    可用金币：" + std::to_string(gs.gold) + "    ◇    按兵种逐级强化，升级效果对全队生效。",
                     W * 0.5f, p.y + 84.0f, 13.5f, Palette::IvoryText, 1, true);

        const char* branchNames[5] = {"步兵盾墙", "远程神射", "奥术元素", "召唤巫术", "王室圣法"};
        float colW = 192.0f, gapX = 14.0f;
        float sx = W * 0.5f - (5 * colW + 4 * gapX) * 0.5f;

        for (int b = 0; b < 5; ++b) {
            float cx = sx + b * (colW + gapX);
            gfx.drawText(branchNames[b], cx + colW * 0.5f, p.y + 118.0f, 16.0f, Palette::GoldAccent, 1, true);
            gfx.drawText("当前 Lv." + std::to_string(gs.upgradeTier[b]) + "/3", cx + colW * 0.5f, p.y + 138.0f, 12.0f, Palette::CrystalCyan, 1, true);

            for (int tier = 1; tier <= 3; ++tier) {
                const BlacksmithUpgrade* up = nullptr;
                for (const auto& u : gs.db.upgrades) if (u.branch == b && u.tier == tier) { up = &u; break; }
                if (!up) continue;
                Rect ur{cx, p.y + 158.0f + (tier - 1) * 136.0f, colW, 122.0f};
                bool owned = (gs.upgradeTier[b] >= tier);
                bool nextAvail = (gs.upgradeTier[b] == tier - 1);
                bool canBuy = nextAvail && gs.stars >= up->starCost && gs.gold >= up->goldCost;
                bool hov = ur.contains(mx, my);

                Color4 bd = owned ? Palette::EmeraldAlly : (canBuy ? Palette::GoldAccent : Color4{0.42f, 0.44f, 0.50f, 0.48f});
                gfx.fillRect(ur.x, ur.y, ur.w, ur.h, owned ? Color4{0.08f, 0.18f, 0.14f, 0.90f} : (hov && canBuy ? Color4{0.15f, 0.14f, 0.10f, 0.94f} : Palette::ObsidianSoft));
                gfx.drawRectOutline(ur.x, ur.y, ur.w, ur.h, bd, owned || (hov && canBuy) ? 1.8f : 1.0f);

                gfx.drawText("T" + std::to_string(tier) + " · " + up->name, ur.x + 10.0f, ur.y + 10.0f, 13.5f, owned ? Palette::EmeraldAlly : Palette::GoldAccent);
                gfx.drawText(up->desc, ur.x + 10.0f, ur.y + 32.0f, 11.2f, Palette::IvoryText, 0, false, ur.w - 20.0f);

                std::string costStr = owned ? "✓ 已掌握" : ("★" + std::to_string(up->starCost) + "  +  " + std::to_string(up->goldCost) + "金");
                gfx.drawText(costStr, ur.x + ur.w * 0.5f, ur.y + ur.h - 18.0f, 12.0f, owned ? Palette::EmeraldAlly : (canBuy ? Palette::GoldAccent : Palette::SilverMuted), 1, true);

                if (canBuy) {
                    int bi = b, ti = tier, sc = up->starCost, gc = up->goldCost;
                    actions.push_back({ur, [&, bi, ti, sc, gc]() {
                        gs.stars -= sc; gs.gold -= gc;
                        gs.upgradeTier[bi] = ti;
                        audio.playSfx("crystal_chime", 0.85f);
                        gs.saveProgress();
                    }, "ui_hover"});
                }
            }
        }

        Rect clsBtn{W * 0.5f - 110.0f, p.y + p.h - 56.0f, 220.0f, 40.0f};
        gfx.drawHollowButton(clsBtn, "离开铁匠铺", clsBtn.contains(mx, my), true, false, 15.5f);
        actions.push_back({clsBtn, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::None; }, "ui_hover"});
    }

    // --- 造梦西游4-STYLE 5-RARITY EQUIPMENT BACKPACK! (Req #10!) ---
    void renderBackpack(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 540.0f, H * 0.5f - 335.0f, 1080.0f, 670.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::CrystalCyan);

        gfx.drawText("远 征 行 囊  ·  装 备 背 包", W * 0.5f, p.y + 34.0f, 25.0f, Palette::IvoryText, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 60.0f, 240.0f, Palette::CrystalCyan);
        gfx.drawText("品质梯度：白(普通) → 绿(精良) → 蓝(稀有) → 紫(史诗) → 金(传说)  ·  先选左侧英雄，再点右侧装备穿戴！",
                     W * 0.5f, p.y + 84.0f, 13.0f, Palette::SilverMuted, 1, true);

        // Left: Hero Selector + 3 Equipped Slots (Weapon / Armor / Relic)
        float lx = p.x + 28.0f, ly = p.y + 114.0f;
        if (gs.backpackSelectedHeroUid < 0 && !gs.roster.empty()) gs.backpackSelectedHeroUid = gs.roster[0].uid;

        RosterUnit* selHero = nullptr;
        for (size_t i = 0; i < gs.roster.size(); ++i) {
            auto& ru = gs.roster[i];
            if (ru.uid == gs.backpackSelectedHeroUid) selHero = &ru;
            const auto& arch = gs.db.getUnit(ru.archetypeId);
            Rect hr{lx, ly + i * 56.0f, 248.0f, 50.0f};
            bool sel = (ru.uid == gs.backpackSelectedHeroUid);
            gfx.fillRect(hr.x, hr.y, hr.w, hr.h, sel ? Color4{0.14f, 0.18f, 0.26f, 0.96f} : Palette::ObsidianSoft);
            gfx.drawRectOutline(hr.x, hr.y, hr.w, hr.h, sel ? Palette::GoldAccent : Palette::HairlineSilver, sel ? 1.8f : 1.0f);
            gfx.drawTexture(gfx.getTexture(arch.spritePath), hr.x + 5, hr.y + 4, 42, 42);
            gfx.drawText(arch.name, hr.x + 54, hr.y + 8, 13.5f, sel ? Palette::GoldAccent : Palette::IvoryText);
            gfx.drawText(ru.origin, hr.x + 54, hr.y + 27, 10.5f, Palette::SilverMuted, 0, false, 185.0f);
            int huid = ru.uid;
            actions.push_back({hr, [&, huid]() { audio.playSfx("ui_click", 0.7f); gs.backpackSelectedHeroUid = huid; }, "ui_hover"});
        }

        // Middle: Selected Hero's Live Computed Stats + 3 Equipment Slots
        if (selHero) {
            Rect mp{lx + 266.0f, ly, 270.0f, 480.0f};
            gfx.drawHollowPanel(mp, Palette::ObsidianSoft, Palette::GoldAccent);
            const auto& arch = gs.db.getUnit(selHero->archetypeId);
            const auto hero = gs.buildHero(*selHero);
            int eqIds[3] = {selHero->equipWeapon, selHero->equipArmor, selHero->equipRelic};
            gfx.drawTexture(gfx.getTexture(arch.spritePath), mp.x + mp.w * 0.5f - 48.0f, mp.y + 10.0f, 96.0f, 96.0f);
            gfx.drawText(arch.name, mp.x + mp.w * 0.5f, mp.y + 114.0f, 17.0f, Palette::GoldAccent, 1, true);
            gfx.drawText("血" + std::to_string(hero.maxHp) + " 攻" + std::to_string(hero.atk) + " 速" + std::to_string(hero.speed) + " 甲" + std::to_string(hero.guard)
                         + (hero.armorPierce > 0 ? (" 破" + std::to_string(hero.armorPierce)) : "") + (hero.lifesteal > 0 ? (" 吸" + std::to_string(hero.lifesteal)) : ""),
                         mp.x + mp.w * 0.5f, mp.y + 136.0f, 11.5f, Palette::CrystalCyan, 1, true);
            gfx.drawHollowDivider(mp.x + mp.w * 0.5f, mp.y + 154.0f, 95.0f);

            const char* slotNames[3] = {"武器槽", "防具槽", "饰品槽"};
            for (int s = 0; s < 3; ++s) {
                Rect sr{mp.x + 16.0f, mp.y + 168.0f + s * 96.0f, mp.w - 32.0f, 84.0f};
                const OwnedEquip* oe = nullptr;
                for (const auto& item : gs.inventory) if (item.instanceId == eqIds[s]) { oe = &item; break; }
                Color4 bd = oe ? rarityColor(gs.db.getEquip(oe->defId).rarity) : Color4{0.4f, 0.42f, 0.48f, 0.45f};
                gfx.fillRect(sr.x, sr.y, sr.w, sr.h, {0.05f, 0.06f, 0.09f, 0.92f});
                gfx.drawRectOutline(sr.x, sr.y, sr.w, sr.h, bd, oe ? 1.6f : 1.0f);
                gfx.drawText(slotNames[s], sr.x + 10.0f, sr.y + 6.0f, 11.5f, Palette::SilverMuted);
                if (oe) {
                    const auto& ed = gs.db.getEquip(oe->defId);
                    gfx.drawText("[" + rarityName(ed.rarity) + "] " + ed.name, sr.x + 10.0f, sr.y + 24.0f, 13.5f, bd);
                    gfx.drawText(ed.desc, sr.x + 10.0f, sr.y + 44.0f, 10.8f, Palette::IvoryText, 0, false, sr.w - 20.0f);
                    int eid = oe->instanceId;
                    actions.push_back({sr, [&, eid]() { gs.unequipItem(eid); audio.playSfx("ui_click"); gs.saveProgress(); }, "ui_hover"});
                } else {
                    gfx.drawText("空槽（点击右侧装备穿戴）", sr.x + 10.0f, sr.y + 34.0f, 12.0f, {0.5f, 0.52f, 0.56f, 0.65f});
                }
            }
        }

        // Right: Backpack Inventory Grid (2 columns!)
        float rx = lx + 554.0f;
        gfx.drawText("背包库存 (" + std::to_string(gs.inventory.size()) + " 件) · 点击穿戴至当前英雄", rx, ly - 4.0f, 13.5f, Palette::CrystalCyan);
        const int pages = std::max(1, (int(gs.inventory.size()) + gs.itemsPerPage - 1) / gs.itemsPerPage);
        gs.backpackPage = std::clamp(gs.backpackPage, 0, pages - 1);
        const size_t first = gs.backpackPage * gs.itemsPerPage;
        if (pages > 1) {
            const Rect prev{rx, ly + 464, 128, 34}, next{rx + 338, ly + 464, 128, 34};
            gfx.drawHollowButton(prev, "上一页", prev.contains(mx,my),false,gs.backpackPage == 0,14);
            gfx.drawHollowButton(next, "下一页", next.contains(mx,my),false,gs.backpackPage+1 >= pages,14);
            gfx.drawText(std::to_string(gs.backpackPage + 1) + " / " + std::to_string(pages),
                         rx + 233, ly + 481, 15, Palette::GoldAccent, 1, true);
            if (gs.backpackPage > 0)
                actions.push_back({prev,[&]() { --gs.backpackPage; audio.playSfx("page_flip"); },"ui_hover"});
            if (gs.backpackPage + 1 < pages)
                actions.push_back({next,[&]() { ++gs.backpackPage; audio.playSfx("page_flip"); },"ui_hover"});
        }
        for (size_t i = 0; i < gs.itemsPerPage && first+i < gs.inventory.size(); ++i) {
            const auto& oe = gs.inventory[first+i];
            const auto& ed = gs.db.getEquip(oe.defId);
            Color4 rc = rarityColor(ed.rarity);
            int col = (int)i % 2, row = (int)i / 2;
            Rect ir{rx + col * 238.0f, ly + 22.0f + row * 74.0f, 228.0f, 66.0f};
            bool hov = ir.contains(mx, my);
            gfx.fillRect(ir.x, ir.y, ir.w, ir.h, hov ? Color4{0.14f, 0.16f, 0.22f, 0.96f} : Palette::ObsidianSoft);
            gfx.drawRectOutline(ir.x, ir.y, ir.w, ir.h, rc, hov ? 1.8f : 1.1f);
            gfx.drawText("[" + rarityName(ed.rarity) + "] " + ed.name, ir.x + 10.0f, ir.y + 8.0f, 13.0f, rc);
            gfx.drawText(ed.desc, ir.x + 10.0f, ir.y + 28.0f, 10.5f, Palette::IvoryText, 0, false, ir.w - 20.0f);
            if (oe.equippedHeroUid >= 0) {
                gfx.drawText("已穿戴", ir.x + ir.w - 8.0f, ir.y + 8.0f, 10.5f, Palette::EmeraldAlly, 2, false);
            }
            if (selHero) {
                int eid = oe.instanceId, huid = selHero->uid;
                actions.push_back({ir, [&, eid, huid]() {
                    gs.equipItemToHero(eid, huid);
                    audio.playSfx("loot_drop", 0.7f);
                    gs.saveProgress();
                }, "ui_hover"});
            }
        }

        Rect clsBtn{W * 0.5f - 110.0f, p.y + p.h - 54.0f, 220.0f, 38.0f};
        gfx.drawHollowButton(clsBtn, "合上行囊 [I]", clsBtn.contains(mx, my), true, false, 15.0f);
        actions.push_back({clsBtn, [&]() { audio.playSfx("page_flip"); gs.overlay = OverlayKind::None; }, "ui_hover"});
    }

    // --- STEAM-STYLE ACHIEVEMENTS & EASTER EGGS SHOWCASE OVERLAY! (V3.0!) ---
    void renderAchievementsShowcase(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 545.0f, H * 0.5f - 345.0f, 1090.0f, 690.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::GoldAccent);

        int total = (int)gs.db.achievements.size();
        int done = (int)gs.unlockedAchievements.size();
        int pct = (total > 0) ? (done * 100 / total) : 0;

        gfx.drawText("远 征 成 就  ·  荣 誉 殿 堂", W * 0.5f, p.y + 32.0f, 24.5f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 56.0f, 260.0f, Palette::GoldAccent);

        Rect closeBtn{p.x + p.w - 116.0f, p.y + 16.0f, 96.0f, 32.0f};
        gfx.drawHollowButton(closeBtn, "关闭", closeBtn.contains(mx, my), false, false, 13.5f);
        actions.push_back({closeBtn, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::None; }, "ui_hover"});

        // Completion Progress Bar
        Rect bar{p.x + 42.0f, p.y + 72.0f, p.w - 84.0f, 22.0f};
        gfx.fillRect(bar.x, bar.y, bar.w, bar.h, {0.06f, 0.08f, 0.12f, 0.95f});
        gfx.fillRect(bar.x, bar.y, bar.w * ((float)done / std::max(1, total)), bar.h, {0.86f, 0.68f, 0.28f, 0.92f});
        gfx.drawRectOutline(bar.x, bar.y, bar.w, bar.h, Palette::GoldAccent, 1.1f);
        gfx.drawText("全局成就解锁进度：" + std::to_string(done) + " / " + std::to_string(total) + "  （" + std::to_string(pct) + "%） · 包含 6 个隐藏彩蛋",
                     bar.x + bar.w * 0.5f, bar.y + 11.0f, 12.0f, Palette::IvoryText, 1, true);

        // 2-Column x 7-Row Steam Achievement Cards
        float colW = 496.0f, rowH = 74.0f, gapX = 14.0f, gapY = 8.0f;
        float sx = p.x + 42.0f, sy = p.y + 108.0f;
        for (int i = 0; i < total; ++i) {
            const auto& a = gs.db.achievements[i];
            bool unl = gs.unlockedAchievements.count(a.id) > 0;
            int col = i % 2, row = i / 2;
            Rect c{sx + col * (colW + gapX), sy + row * (rowH + gapY), colW, rowH};
            Color4 bg = unl ? Color4{0.10f, 0.13f, 0.18f, 0.96f} : Color4{0.05f, 0.058f, 0.082f, 0.85f};
            Color4 bd = unl ? Palette::GoldAccent : Color4{0.35f, 0.37f, 0.44f, 0.45f};
            gfx.fillRect(c.x, c.y, c.w, c.h, bg);
            gfx.drawRectOutline(c.x, c.y, c.w, c.h, bd, unl ? 1.5f : 1.0f);

            float bx = c.x + 36.0f, by = c.y + c.h * 0.5f;
            gfx.fillCircle(bx, by, 23.0f, 23.0f, unl ? Color4{0.20f, 0.15f, 0.06f, 0.96f} : Color4{0.08f, 0.09f, 0.12f, 0.92f}, 20);
            gfx.drawCircleOutline(bx, by, 23.0f, 23.0f, bd, unl ? 1.8f : 1.0f, 20);
            gfx.drawText(unl ? a.badgeTag : "?", bx, by, 19.0f, unl ? Palette::GoldAccent : Palette::SilverMuted, 1, true);

            std::string tStr = (unl || !a.isSecret) ? a.title : "？？？ · 隐秘彩蛋成就";
            std::string dStr = unl ? a.desc : a.hint;
            gfx.drawText(tStr, c.x + 70.0f, c.y + 11.0f, 14.2f, unl ? Palette::GoldAccent : Palette::SilverMuted);
            gfx.drawText(dStr, c.x + 70.0f, c.y + 34.0f, 11.5f, unl ? Palette::IvoryText : Color4{0.56f, 0.58f, 0.64f, 0.85f}, 0, false, c.w - 130.0f);
            gfx.drawText(unl ? "✓ 已解锁" : "未解锁", c.x + c.w - 12.0f, c.y + 12.0f, 11.2f, unl ? Palette::EmeraldAlly : Palette::SilverMuted, 2, false);
        }
    }

    // --- INTERACTIVE FLIPPING LEATHER-BOUND ILLUSTRATED TOME BESTIARY! (V3.0!) ---
    void renderBestiaryBook(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        float bw = 1170.0f, bh = 706.0f;
        Rect book{W * 0.5f - bw * 0.5f, H * 0.5f - bh * 0.5f + 16.0f, bw, bh};
        float spineX = book.x + book.w * 0.5f;

        // 1) 5 Silk Ribbon Chapter Bookmarks sticking out TOP edge of the book!
        const char* tabs[5] = {"联军英雄谱", "魔物与头目志", "玩家魔法典籍", "地形元素交互", "漫画与剧情档案"};
        const Color4 ribCols[5] = {
            {0.18f, 0.36f, 0.58f, 0.96f},
            {0.56f, 0.16f, 0.18f, 0.96f},
            {0.22f, 0.44f, 0.54f, 0.96f},
            {0.24f, 0.46f, 0.28f, 0.96f},
            {0.50f, 0.34f, 0.16f, 0.96f}
        };
        for (int t = 0; t < 5; ++t) {
            bool act = (gs.bestiaryTab == t);
            float ry = act ? (book.y - 40.0f) : (book.y - 31.0f);
            Rect rb{book.x + 56.0f + t * 194.0f, ry, 182.0f, act ? 44.0f : 35.0f};
            bool hov = rb.contains(mx, my);
            gfx.fillRect(rb.x, rb.y, rb.w, rb.h, hov ? Color4{ribCols[t].r + 0.12f, ribCols[t].g + 0.12f, ribCols[t].b + 0.12f, 1.0f} : ribCols[t]);
            gfx.drawRectOutline(rb.x, rb.y, rb.w, rb.h, act ? Palette::GoldAccent : Color4{0.88f, 0.78f, 0.56f, 0.72f}, act ? 1.8f : 1.0f);
            gfx.drawText(tabs[t], rb.x + rb.w * 0.5f, rb.y + 18.0f, 13.5f, act ? Color4{1.0f, 0.96f, 0.82f, 1.0f} : Palette::IvoryText, 1, true);
            int tid = t;
            actions.push_back({rb, [&, tid]() {
                if (gs.bestiaryTab != tid) {
                    audio.playSfx("page_flip", 0.9f);
                    gs.triggerBookFlip(tid > gs.bestiaryTab ? 1 : -1);
                    gs.bestiaryTab = tid;
                    gs.bookPage = 0;
                    gs.bestiarySelectedIdx = 0;
                }
            }, "book_tick"});
        }

        // Close button styled as a wax-seal clasp top-right above book
        Rect closeBtn{book.x + book.w - 118.0f, book.y - 38.0f, 108.0f, 34.0f};
        gfx.drawHollowButton(closeBtn, "合上典籍 [B]", closeBtn.contains(mx, my), true, false, 13.0f);
        actions.push_back({closeBtn, [&]() { audio.playSfx("page_flip"); gs.overlay = OverlayKind::None; }, "ui_hover"});

        // 2) Embossed Medieval Leather Hardcover Jacket & Brass Corner Clasps
        gfx.fillRect(book.x - 10, book.y - 6, book.w + 20, book.h + 18, {0, 0, 0, 0.58f});
        gfx.fillGradV(book.x, book.y, book.w, book.h, {0.22f, 0.13f, 0.09f, 1.0f}, {0.14f, 0.08f, 0.055f, 1.0f});
        gfx.drawRectOutline(book.x, book.y, book.w, book.h, {0.72f, 0.56f, 0.30f, 0.92f}, 2.4f);
        // Brass decorative corners
        for (float cxp : {book.x + 2, book.x + book.w - 22}) {
            for (float cyp : {book.y + 2, book.y + book.h - 22}) {
                gfx.fillRect(cxp, cyp, 20, 20, {0.76f, 0.60f, 0.28f, 0.85f});
                gfx.drawRectOutline(cxp, cyp, 20, 20, {0.32f, 0.20f, 0.09f, 0.95f}, 1.2f);
            }
        }

        // Stacked parchment edge sheets (left & right depth!)
        for (int k = 3; k >= 1; --k) {
            float off = k * 3.5f;
            gfx.fillRect(book.x + 16 - off * 0.5f, book.y + 14 + off * 0.4f, book.w - 32 + off, book.h - 28,
                         {0.82f - k * 0.04f, 0.75f - k * 0.04f, 0.60f - k * 0.04f, 1.0f});
            gfx.drawRectOutline(book.x + 16 - off * 0.5f, book.y + 14 + off * 0.4f, book.w - 32 + off, book.h - 28, {0.48f, 0.36f, 0.22f, 0.55f}, 1.0f);
        }

        // Open Double-Page Warm Aged Parchment Spread!
        Rect leftPage {book.x + 20.0f,  book.y + 16.0f, book.w * 0.5f - 22.0f, book.h - 32.0f};
        Rect rightPage{spineX + 2.0f,   book.y + 16.0f, book.w * 0.5f - 22.0f, book.h - 32.0f};
        const Color4 paperTop{0.945f, 0.902f, 0.796f, 1.0f};
        const Color4 paperBot{0.892f, 0.832f, 0.695f, 1.0f};
        const Color4 inkDark {0.17f, 0.11f, 0.07f, 1.0f};
        const Color4 inkMid  {0.34f, 0.24f, 0.15f, 0.96f};
        const Color4 inkRed  {0.58f, 0.14f, 0.12f, 1.0f};
        const Color4 brassRim{0.54f, 0.38f, 0.18f, 0.88f};

        gfx.fillGradV(leftPage.x,  leftPage.y,  leftPage.w,  leftPage.h,  paperTop, paperBot);
        gfx.fillGradV(rightPage.x, rightPage.y, rightPage.w, rightPage.h, paperTop, paperBot);
        // Illuminated inner parchment double rule frames
        gfx.drawRectOutline(leftPage.x + 12,  leftPage.y + 12,  leftPage.w - 24,  leftPage.h - 24,  {0.52f, 0.38f, 0.22f, 0.45f}, 1.2f);
        gfx.drawRectOutline(rightPage.x + 12, rightPage.y + 12, rightPage.w - 24, rightPage.h - 24, {0.52f, 0.38f, 0.22f, 0.45f}, 1.2f);

        // Central Stitched Leather Spine Gutter Gradient Shadow!
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor4f(0.18f, 0.11f, 0.06f, 0.00f); glVertex2f(spineX - 38, leftPage.y);
        glColor4f(0.18f, 0.11f, 0.06f, 0.42f); glVertex2f(spineX,      leftPage.y);
        glColor4f(0.18f, 0.11f, 0.06f, 0.42f); glVertex2f(spineX,      leftPage.y + leftPage.h);
        glColor4f(0.18f, 0.11f, 0.06f, 0.00f); glVertex2f(spineX - 38, leftPage.y + leftPage.h);
        glColor4f(0.18f, 0.11f, 0.06f, 0.38f); glVertex2f(spineX,      rightPage.y);
        glColor4f(0.18f, 0.11f, 0.06f, 0.00f); glVertex2f(spineX + 38, rightPage.y);
        glColor4f(0.18f, 0.11f, 0.06f, 0.00f); glVertex2f(spineX + 38, rightPage.y + rightPage.h);
        glColor4f(0.18f, 0.11f, 0.06f, 0.38f); glVertex2f(spineX,      rightPage.y + rightPage.h);
        glEnd();
        gfx.drawLine(spineX, book.y + 8, spineX, book.y + book.h - 8, {0.22f, 0.13f, 0.07f, 0.92f}, 3.0f);

        // --- CHAPTER 2: PLAYER MANUAL SPELLS SPREAD ---
        if (gs.bestiaryTab == 2) {
            gfx.drawText("王室手抄魔法典籍 · 元素奥义", leftPage.x + leftPage.w * 0.5f, leftPage.y + 34.0f, 20.0f, inkDark, 1, true);
            gfx.drawHollowDivider(leftPage.x + leftPage.w * 0.5f, leftPage.y + 54.0f, 175.0f, brassRim);
            gfx.drawText("法力规则：战斗每回合自动恢复蓝量，鼠标拖拽至战场释放", rightPage.x + rightPage.w * 0.5f, rightPage.y + 34.0f, 14.5f, inkMid, 1, true);
            gfx.drawHollowDivider(rightPage.x + rightPage.w * 0.5f, rightPage.y + 54.0f, 175.0f, brassRim);
            for (int i = 0; i < (int)gs.db.spells.size(); ++i) {
                const auto& sp = gs.db.spells[i];
                bool unl = gs.unlockedSpells.count(i) > 0;
                bool onLeft = (i < 3);
                const Rect& pg = onLeft ? leftPage : rightPage;
                int row = onLeft ? i : (i - 3);
                Rect sr{pg.x + 26.0f, pg.y + 74.0f + row * 184.0f, pg.w - 52.0f, 166.0f};
                gfx.fillRect(sr.x, sr.y, sr.w, sr.h, {0.86f, 0.79f, 0.64f, 0.68f});
                gfx.drawRectOutline(sr.x, sr.y, sr.w, sr.h, unl ? brassRim : Color4{0.5f, 0.45f, 0.38f, 0.5f}, 1.5f);
                gfx.drawText(sp.name + "  [" + sp.elementTag + "]  ·  " + std::to_string(sp.manaCost) + " 蓝" + (unl ? "  ✓" : "  (待解锁)"),
                             sr.x + 14.0f, sr.y + 12.0f, 16.0f, unl ? inkRed : inkMid);
                gfx.drawText(sp.shortDesc, sr.x + 14.0f, sr.y + 42.0f, 13.0f, inkDark, 0, false, sr.w - 28.0f);
                gfx.drawText(sp.terrainCombo, sr.x + 14.0f, sr.y + 72.0f, 12.5f, {0.10f, 0.35f, 0.45f, 1.0f}, 0, false, sr.w - 28.0f);
                gfx.drawText(sp.lore, sr.x + 14.0f, sr.y + 114.0f, 11.8f, inkMid, 0, false, sr.w - 28.0f);
            }
            renderBookFlipSweep(gfx, book, spineX, gs);
            return;
        }
        // --- CHAPTER 3: TERRAIN & ELEMENTAL CHEMISTRY SPREAD ---
        if (gs.bestiaryTab == 3) {
            gfx.drawText("战场元素地形交互手札（上）", leftPage.x + leftPage.w * 0.5f, leftPage.y + 34.0f, 19.5f, inkDark, 1, true);
            gfx.drawText("战场元素地形交互手札（下）", rightPage.x + rightPage.w * 0.5f, rightPage.y + 34.0f, 19.5f, inkDark, 1, true);
            gfx.drawHollowDivider(leftPage.x + leftPage.w * 0.5f, leftPage.y + 54.0f, 175.0f, brassRim);
            gfx.drawHollowDivider(rightPage.x + rightPage.w * 0.5f, rightPage.y + 54.0f, 175.0f, brassRim);
            for (int i = 0; i < (int)gs.db.terrainGuides.size(); ++i) {
                const auto& tg = gs.db.terrainGuides[i];
                bool onLeft = (i < 3);
                const Rect& pg = onLeft ? leftPage : rightPage;
                int row = onLeft ? i : (i - 3);
                Rect tr{pg.x + 26.0f, pg.y + 74.0f + row * 184.0f, pg.w - 52.0f, 166.0f};
                gfx.fillRect(tr.x, tr.y, tr.w, tr.h, {0.86f, 0.79f, 0.64f, 0.68f});
                gfx.drawRectOutline(tr.x, tr.y, tr.w, tr.h, brassRim, 1.5f);
                gfx.drawText(tg.title, tr.x + 16.0f, tr.y + 14.0f, 17.0f, inkRed);
                gfx.drawText(tg.combo, tr.x + 16.0f, tr.y + 44.0f, 13.5f, {0.10f, 0.36f, 0.46f, 1.0f});
                gfx.drawText(tg.desc,  tr.x + 16.0f, tr.y + 72.0f, 12.8f, inkDark, 0, false, tr.w - 32.0f);
            }
            renderBookFlipSweep(gfx, book, spineX, gs);
            return;
        }
        // --- CHAPTER 4: COMIC CHRONICLE SPREAD ---
        if (gs.bestiaryTab == 4) {
            const char* comics[4] = {"cg/comic_act1.png", "cg/comic_act2.png", "cg/comic_act3.png", "cg/comic_act4.png"};
            const char* cTitles[4] = {"第一章 · 翡翠荒林 · 破碎的余温", "第二章 · 裂岩山脉 · 守护者的挽歌", "第三章 · 熔火龙脊 · 星辉之下的誓言", "终章 · 黑曜王座 · 王冠的代价"};
            gfx.drawText("远征绘卷 · 前篇", leftPage.x + leftPage.w * 0.5f, leftPage.y + 34.0f, 19.5f, inkDark, 1, true);
            gfx.drawText("远征绘卷 · 终篇", rightPage.x + rightPage.w * 0.5f, rightPage.y + 34.0f, 19.5f, inkDark, 1, true);
            for (int i = 0; i < 4; ++i) {
                const Rect& pg = (i < 2) ? leftPage : rightPage;
                int row = i % 2;
                Rect cr{pg.x + 28.0f, pg.y + 66.0f + row * 286.0f, pg.w - 56.0f, 266.0f};
                gfx.fillRect(cr.x - 2, cr.y - 2, cr.w + 4, cr.h + 4, brassRim);
                gfx.fillRect(cr.x, cr.y, cr.w, cr.h, {0.20f, 0.14f, 0.09f, 1.0f});
                gfx.drawTextureCover(gfx.getTexture(comics[i]), cr.x + 6, cr.y + 6, cr.w - 12, cr.h - 42, 1.0f, 0, 0);
                gfx.drawText(cTitles[i], cr.x + cr.w * 0.5f, cr.y + cr.h - 18.0f, 13.5f, Palette::GoldAccent, 1, true);
            }
            renderBookFlipSweep(gfx, book, spineX, gs);
            return;
        }

        // --- CHAPTER 0 (ALLIES) & CHAPTER 1 (ENCOUNTER-GATED ENEMIES/BOSSES) ---
        // Left Page: 6 Illustrated Portrait Frames per page (2 cols x 3 rows) with Hover "咔哒" (book_tick)!
        // Right Page: Full Opened Character Dossier & Story Background!
        std::vector<int> list;
        for (int i = 0; i < (int)gs.db.units.size(); ++i) {
            const auto& u = gs.db.units[i];
            bool isAlly = (u.id == "hero_king" || u.isAllyPool || u.isSummon || u.id == "princess_elara");
            if ((gs.bestiaryTab == 0 && isAlly) || (gs.bestiaryTab == 1 && !isAlly)) list.push_back(i);
        }
        const int perPage = 6;
        int totalPages = std::max(1, ((int)list.size() + perPage - 1) / perPage);
        gs.bookPage = std::clamp(gs.bookPage, 0, totalPages - 1);
        gs.bestiarySelectedIdx = std::clamp(gs.bestiarySelectedIdx, 0, std::max(0, (int)list.size() - 1));

        gfx.drawText(gs.bestiaryTab == 0 ? "联军英雄画册 · 悬停听声 / 点开阅传" : "魔物与头目图谱 · 遭遇解封",
                     leftPage.x + leftPage.w * 0.5f, leftPage.y + 34.0f, 17.5f, inkDark, 1, true);
        gfx.drawHollowDivider(leftPage.x + leftPage.w * 0.5f, leftPage.y + 52.0f, 185.0f, brassRim);

        int startIdx = gs.bookPage * perPage;
        float frameW = 236.0f, frameH = 166.0f, gapX = 24.0f, gapY = 18.0f;
        float gridX = leftPage.x + (leftPage.w - (2 * frameW + gapX)) * 0.5f;
        float gridY = leftPage.y + 68.0f;

        for (int slot = 0; slot < perPage; ++slot) {
            int i = startIdx + slot;
            if (i >= (int)list.size()) break;
            const auto& u = gs.db.units[list[i]];
            bool known = (gs.bestiaryTab == 0) || (gs.discoveredUnits.count(u.id) > 0);
            int col = slot % 2, row = slot / 2;
            Rect fr{gridX + col * (frameW + gapX), gridY + row * (frameH + gapY), frameW, frameH};
            bool hov = fr.contains(mx, my);
            bool sel = (i == gs.bestiarySelectedIdx);
            float lift = hov ? -3.5f : 0.0f;
            Rect drawR{fr.x, fr.y + lift, fr.w, fr.h};

            // Soft drop shadow on parchment
            gfx.fillRect(drawR.x + 4, drawR.y + 5 - lift * 0.5f, drawR.w, drawR.h, {0.22f, 0.14f, 0.08f, hov ? 0.34f : 0.20f});
            // Ornate brass-framed picture mat!
            Color4 matBg = sel ? Color4{0.98f, 0.94f, 0.82f, 1.0f} : (hov ? Color4{0.96f, 0.91f, 0.78f, 1.0f} : Color4{0.89f, 0.82f, 0.67f, 0.96f});
            Color4 rimCol = sel ? Color4{0.84f, 0.56f, 0.12f, 1.0f} : (hov ? Color4{0.76f, 0.48f, 0.14f, 1.0f} : (u.isBoss ? inkRed : brassRim));
            gfx.fillRect(drawR.x, drawR.y, drawR.w, drawR.h, matBg);
            gfx.drawRectOutline(drawR.x, drawR.y, drawR.w, drawR.h, rimCol, (sel || hov) ? 2.6f : 1.5f);
            gfx.drawRectOutline(drawR.x + 4, drawR.y + 4, drawR.w - 8, drawR.h - 8, {rimCol.r, rimCol.g, rimCol.b, 0.45f}, 1.0f);

            // Inner dark ink picture window holding the Kingdom Rush 1 portrait!
            Rect pic{drawR.x + 12.0f, drawR.y + 10.0f, drawR.w - 24.0f, 108.0f};
            gfx.fillGradV(pic.x, pic.y, pic.w, pic.h, {0.16f, 0.13f, 0.10f, 0.95f}, {0.09f, 0.08f, 0.07f, 0.96f});
            gfx.drawRectOutline(pic.x, pic.y, pic.w, pic.h, brassRim, 1.1f);
            Texture2D spr = gfx.getTexture(u.spritePath);
            gfx.drawTexture(spr, pic.x + pic.w * 0.5f - 50.0f, pic.y + 4.0f, 100.0f, 100.0f, known ? Color4{1,1,1,1} : Color4{0.05f, 0.04f, 0.04f, 0.94f});

            // Footprint badge inside frame top-right
            if (known) {
                gfx.fillRect(pic.x + pic.w - 38.0f, pic.y + 4.0f, 34.0f, 16.0f, {0.12f, 0.09f, 0.06f, 0.88f});
                gfx.drawText(std::to_string(u.footprint) + "×" + std::to_string(u.footprint), pic.x + pic.w - 21.0f, pic.y + 12.0f, 10.0f, Palette::GoldAccent, 1, true);
            } else {
                gfx.drawText("？", pic.x + pic.w * 0.5f, pic.y + 54.0f, 34.0f, {0.82f, 0.72f, 0.54f, 0.85f}, 1, true);
            }

            // Engraved brass nameplate underneath portrait
            gfx.drawText(known ? u.name : "？？？ (尚未遭遇)", drawR.x + drawR.w * 0.5f, drawR.y + 131.0f, 13.8f, known ? (u.isBoss ? inkRed : inkDark) : inkMid, 1, true);
            gfx.drawText(known ? u.title : "战场遭遇后解封", drawR.x + drawR.w * 0.5f, drawR.y + 151.0f, 10.8f, inkMid, 1, true);

            int idxV = i;
            // Hover triggers crisp tactile "咔哒" (book_tick.wav)!! Click opens dossier on Right Page!
            actions.push_back({fr, [&, idxV]() {
                audio.playSfx("ui_click", 0.75f);
                gs.bestiarySelectedIdx = idxV;
            }, "book_tick"});
        }

        // Bottom Left Page Flip Controls (Dog-Eared Corners + Page Numbers!)
        float footY = leftPage.y + leftPage.h - 46.0f;
        gfx.drawText("第 " + std::to_string(gs.bookPage + 1) + " / " + std::to_string(totalPages) + " 页  （支持 ← / → 翻页）",
                     leftPage.x + leftPage.w * 0.5f, footY + 14.0f, 12.0f, inkMid, 1, true);
        if (gs.bookPage > 0) {
            Rect prevB{leftPage.x + 24.0f, footY, 96.0f, 28.0f};
            bool ph = prevB.contains(mx, my);
            gfx.fillRect(prevB.x, prevB.y, prevB.w, prevB.h, ph ? Color4{0.78f, 0.66f, 0.44f, 0.92f} : Color4{0.84f, 0.75f, 0.58f, 0.85f});
            gfx.drawRectOutline(prevB.x, prevB.y, prevB.w, prevB.h, brassRim, 1.3f);
            gfx.drawText("‹ 上一页", prevB.x + prevB.w * 0.5f, prevB.y + 14.0f, 12.5f, inkDark, 1, true);
            actions.push_back({prevB, [&]() {
                audio.playSfx("page_flip", 0.9f);
                gs.bookPage = std::max(0, gs.bookPage - 1);
                gs.bestiarySelectedIdx = gs.bookPage * perPage;
                gs.triggerBookFlip(-1);
            }, "book_tick"});
        }
        if (gs.bookPage + 1 < totalPages) {
            Rect nextB{leftPage.x + leftPage.w - 120.0f, footY, 96.0f, 28.0f};
            bool nh = nextB.contains(mx, my);
            gfx.fillRect(nextB.x, nextB.y, nextB.w, nextB.h, nh ? Color4{0.78f, 0.66f, 0.44f, 0.92f} : Color4{0.84f, 0.75f, 0.58f, 0.85f});
            gfx.drawRectOutline(nextB.x, nextB.y, nextB.w, nextB.h, brassRim, 1.3f);
            gfx.drawText("下一页 ›", nextB.x + nextB.w * 0.5f, nextB.y + 14.0f, 12.5f, inkDark, 1, true);
            actions.push_back({nextB, [&]() {
                audio.playSfx("page_flip", 0.9f);
                gs.bookPage++;
                gs.bestiarySelectedIdx = gs.bookPage * perPage;
                gs.triggerBookFlip(1);
            }, "book_tick"});
        }

        // --- RIGHT PAGE: OPENED CHARACTER DOSSIER & STORY BACKGROUND ---
        if (!list.empty()) {
            const auto& u = gs.db.units[list[gs.bestiarySelectedIdx]];
            bool known = (gs.bestiaryTab == 0) || (gs.discoveredUnits.count(u.id) > 0);

            Rect pf{rightPage.x + 28.0f, rightPage.y + 28.0f, 168.0f, 168.0f};
            gfx.fillGradV(pf.x, pf.y, pf.w, pf.h, {0.16f, 0.13f, 0.10f, 0.96f}, {0.08f, 0.07f, 0.06f, 0.98f});
            gfx.drawRectOutline(pf.x - 3, pf.y - 3, pf.w + 6, pf.h + 6, u.isBoss ? inkRed : brassRim, 2.2f);
            gfx.drawTexture(gfx.getTexture(u.spritePath), pf.x + 6, pf.y + 6, pf.w - 12, pf.h - 12, known ? Color4{1,1,1,1} : Color4{0.04f, 0.04f, 0.04f, 0.95f});

            if (!known) {
                gfx.drawText("档案尚未解封", rightPage.x + 214.0f, rightPage.y + 66.0f, 23.0f, inkRed);
                gfx.drawText("在远征关卡的战争迷雾中首次遭遇该敌军后，典籍将自动记录其弱点、属性与身世档案！",
                             rightPage.x + 214.0f, rightPage.y + 114.0f, 14.0f, inkMid, 0, false, rightPage.w - 244.0f);
                // Wax seal stamp
                gfx.fillCircle(rightPage.x + rightPage.w * 0.5f, rightPage.y + 390.0f, 52, 52, {0.62f, 0.14f, 0.12f, 0.88f}, 24);
                gfx.drawCircleOutline(rightPage.x + rightPage.w * 0.5f, rightPage.y + 390.0f, 44, 44, {0.92f, 0.72f, 0.44f, 0.78f}, 1.5f, 24);
                gfx.drawText("封 印", rightPage.x + rightPage.w * 0.5f, rightPage.y + 390.0f, 24.0f, {0.96f, 0.88f, 0.72f, 0.95f}, 1, true);
            } else {
                float ix = pf.x + pf.w + 20.0f;
                gfx.drawText(u.name, ix, rightPage.y + 28.0f, 23.0f, u.isBoss ? inkRed : inkDark);
                gfx.drawText(u.title + " · 占地 " + std::to_string(u.footprint) + "×" + std::to_string(u.footprint) + (u.isFlying ? " (飞行)" : ""),
                             ix, rightPage.y + 60.0f, 13.0f, inkMid);
                std::string stars;
                if (u.threatStars >= 6) stars = "★★★★★【灾厄级】";
                else { for (int s = 0; s < 5; ++s) stars += (s < u.threatStars ? "★" : "☆"); }
                gfx.drawText("威胁等级：" + stars, ix, rightPage.y + 86.0f, 14.0f, u.threatStars >= 5 ? inkRed : Color4{0.68f, 0.42f, 0.08f, 1.0f});
                gfx.drawText("生命 " + std::to_string(u.maxHp) + "   攻击 " + std::to_string(u.atk), ix, rightPage.y + 114.0f, 13.8f, inkDark);
                gfx.drawText("攻速 " + std::to_string(u.speed) + "   护甲 " + std::to_string(u.guard) + "   视野 " + std::to_string(u.vision), ix, rightPage.y + 136.0f, 13.5f, {0.10f, 0.36f, 0.48f, 1.0f});
                gfx.drawText("专属技能：【" + u.skillName + "】", ix, rightPage.y + 166.0f, 13.2f, inkRed);

                gfx.drawHollowDivider(rightPage.x + rightPage.w * 0.5f, rightPage.y + 216.0f, rightPage.w * 0.42f, brassRim);
                gfx.drawText("【战斗机制】", rightPage.x + 28.0f, rightPage.y + 228.0f, 13.5f, inkRed);
                gfx.drawText(u.skillDesc, rightPage.x + 28.0f, rightPage.y + 250.0f, 13.2f, inkDark, 0, false, rightPage.w - 56.0f);

                Rect wb{rightPage.x + 28.0f, rightPage.y + 322.0f, rightPage.w - 56.0f, 102.0f};
                gfx.fillRect(wb.x, wb.y, wb.w, wb.h, {0.62f, 0.16f, 0.12f, 0.12f});
                gfx.drawRectOutline(wb.x, wb.y, wb.w, wb.h, {0.62f, 0.18f, 0.14f, 0.68f}, 1.3f);
                gfx.drawText("【弱点与反制手记】", wb.x + 14.0f, wb.y + 10.0f, 13.2f, inkRed);
                gfx.drawText(u.weakness, wb.x + 14.0f, wb.y + 34.0f, 12.6f, inkDark, 0, false, wb.w - 28.0f);

                gfx.drawText("【角色生平与故事背景】", rightPage.x + 28.0f, rightPage.y + 442.0f, 13.8f, {0.42f, 0.24f, 0.10f, 1.0f});
                gfx.drawText(u.lore, rightPage.x + 28.0f, rightPage.y + 468.0f, 13.2f, inkMid, 0, false, rightPage.w - 56.0f);
            }
            gfx.drawText("—— 艾瑟加德王室远征手抄本 ——", rightPage.x + rightPage.w * 0.5f, rightPage.y + rightPage.h - 28.0f, 11.5f, inkMid, 1, true);
        }

        // Animated Sweeping Page Turn Overlay across the Spine!
        renderBookFlipSweep(gfx, book, spineX, gs);
    }

    void renderBookFlipSweep(GfxRenderer& gfx, const Rect& book, float spineX, const GameState& gs) {
        if (gs.bookFlipAnim <= 0.01f) return;
        float t = gs.bookFlipAnim; // 1.0 -> 0.0
        float ease = t * t * (3.0f - 2.0f * t);
        float halfW = book.w * 0.5f - 22.0f;
        // Sweep a folded parchment sheet from right->left (dir=+1) or left->right (dir=-1)
        float signedSpan = (gs.bookFlipDir >= 0) ? (ease * 2.0f - 1.0f) : (1.0f - ease * 2.0f);
        float edgeX = spineX + signedSpan * halfW;
        float x0 = std::min(spineX, edgeX), x1 = std::max(spineX, edgeX);
        float py = book.y + 16.0f, ph = book.h - 32.0f;
        float shade = 0.88f + 0.08f * (1.0f - std::abs(signedSpan));
        gfx.fillRect(x0, py, x1 - x0, ph, {0.95f * shade, 0.89f * shade, 0.76f * shade, 0.94f});
        gfx.drawRectOutline(x0, py, x1 - x0, ph, {0.50f, 0.36f, 0.20f, 0.72f}, 1.4f);
        gfx.fillRect(edgeX - 8.0f, py, 16.0f, ph, {0.14f, 0.08f, 0.04f, 0.26f * (1.0f - std::abs(signedSpan))});
    }

    // --- VICTORY SPOILS (STARS + GOLD + 造梦西游4 LOOT + RESCUED HERO + TIME SHIFT!) ---
    void renderCrownChoice(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        gfx.drawHollowPanel({367,135,866,630},Palette::ObsidianDark,Palette::GoldAccent);
        gfx.drawTexture(gfx.getTexture("ui/app_icon_emblem.png"),750,161,100,100);
        gfx.drawText("最后一枚星晶",800,303,31,Palette::GoldAccent,1,true);
        gfx.drawText("封印只够维持一夜。重铸王冠需要一个人永远留在深渊。",800,360,18,Palette::IvoryText,1,true);
        gfx.drawText("艾琳伸出手。远处的城墙上，还有人在等天亮。",800,394,18,Palette::IvoryText,1,true);
        const char* labels[] = {"接过王冠，接受艾琳的献祭","斩断王权，带艾琳离开","召集盟友，共同承担封印"};
        for(int i=0;i<3;++i) {
            const bool locked = i==2 && !gs.canUniteKingdom();
            Rect r{495,453.f+83*i,610,58};
            gfx.drawHollowButton(r,locked?"走完荒林与裂岩的两条岔路，集结所有盟友":labels[i],r.contains(mx,my),i==2&&!locked,locked,18);
            if(!locked) actions.push_back({r,[&,i](){gs.chooseEnding(i);audio.playSfx("crystal_chime");},"book_tick"});
        }
    }

    void renderVictorySpoils(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 380.0f, H * 0.5f - 317.0f, 760.0f, 634.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::GoldAccent);

        gfx.drawText("凯 旋 战 利 品", W * 0.5f, p.y + 38.0f, 28.0f, Palette::GoldAccent, 1, true);
        std::string sstr; for (int k = 0; k < 3; ++k) sstr += (k < gs.lastStarsWon ? "★ " : "☆ ");
        gfx.drawText(sstr, W * 0.5f, p.y + 74.0f, 26.0f, Palette::GoldAccent, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 100.0f, 210.0f);

        gfx.drawText(gs.lastVictorySummary, W * 0.5f, p.y + 116.0f, 14.5f, Palette::IvoryText, 1, false, p.w - 72.0f);

        gfx.drawText("第 "+std::to_string(gs.turn)+" 回合获胜     法术伤害 "+std::to_string(gs.spellDamage)+
                     "     改造地形 "+std::to_string(gs.terrainChanges)+" 格     元素连招 "+std::to_string(gs.combos),
                     800,p.y+219,16,Palette::CrystalCyan,1,true);
        if (gs.lastStarsWon<3) {
            gfx.drawText(gs.currentNodeId==0?"三星目标   烧林开路，三轮内获胜，国王保留至少 65% 生命":
                "三星目标   十轮内全员存活，国王至少 65% 生命，守城时要塞保留三分之二",
                800,p.y+251,14,Palette::GoldAccent,1,true);
        }
        float cy = p.y + 291.0f;
        if (!gs.lastLootNames.empty()) {
            gfx.drawText("【掉落装备已存入行囊背包 [I]】", W * 0.5f, cy, 14.0f, Palette::CrystalCyan, 1, true);
            cy += 24.0f;
            for (const auto& ln : gs.lastLootNames) {
                gfx.drawText("✦ " + ln, W * 0.5f, cy, 14.5f, Palette::GoldAccent, 1, true);
                cy += 22.0f;
            }
        }
        if (!gs.lastRescueTitle.empty()) {
            cy += 10.0f;
            gfx.drawHollowDivider(W * 0.5f, cy, 180.0f);
            cy += 16.0f;
            gfx.drawTexture(gfx.getTexture(gs.lastRescueSprite), p.x + 54.0f, cy, 96.0f, 96.0f);
            gfx.drawText(gs.lastRescueTitle, p.x + 168.0f, cy + 6.0f, 16.5f, Palette::EmeraldAlly);
            gfx.drawText(gs.lastRescueBody, p.x + 168.0f, cy + 32.0f, 12.8f, Palette::IvoryText, 0, false, p.w - 210.0f);
        }

        Rect mapBtn{W * 0.5f - 230.0f, p.y + p.h - 62.0f, 210.0f, 44.0f};
        Rect bagBtn{W * 0.5f + 20.0f,  p.y + p.h - 62.0f, 210.0f, 44.0f};
        gfx.drawHollowButton(mapBtn, "返回世界地图  ›", mapBtn.contains(mx, my), true, false, 16.0f);
        gfx.drawHollowButton(bagBtn, "立即打开装备行囊", bagBtn.contains(mx, my), false, false, 15.0f);
        actions.push_back({mapBtn, [&]() {
            audio.playSfx("page_flip"); gs.overlay = OverlayKind::None; gs.screen = ScreenMode::WorldMap;
            audio.playBgm(gs.timeOfDay == TimeOfDay::Night ? "bgm_night" : "bgm_map");
        }, "ui_hover"});
        actions.push_back({bagBtn, [&]() {
            audio.playSfx("page_flip"); gs.screen = ScreenMode::WorldMap; gs.overlay = OverlayKind::Backpack;
            audio.playBgm(gs.timeOfDay == TimeOfDay::Night ? "bgm_night" : "bgm_map");
        }, "ui_hover"});
    }

    // --- STORY EVENT OVERLAY ---
    void renderStoryEvent(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my) {
        int W = gfx.width(), H = gfx.height();
        const auto& ev = gs.db.storyEvents[0];
        Rect p{W * 0.5f - 370.0f, H * 0.5f - 220.0f, 740.0f, 440.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::CrystalCyan);
        gfx.drawText("残碑奇遇 · " + ev.title, W * 0.5f, p.y + 38.0f, 23.0f, Palette::CrystalCyan, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 66.0f, 210.0f);
        gfx.drawText(ev.narrative, p.x + 42.0f, p.y + 88.0f, 15.0f, Palette::IvoryText, 0, false, p.w - 84.0f);
        if (!gs.eventResolved) {
            for (int i = 0; i < (int)ev.choices.size(); ++i) {
                const auto& ch = ev.choices[i];
                Rect b{p.x + 42.0f, p.y + 188.0f + i * 68.0f, p.w - 84.0f, 54.0f};
                bool armyFull = !ch.recruitUnitId.empty() && (int)gs.roster.size() >= gs.armyCap;
                bool ok = !armyFull && gs.gold + ch.goldDelta >= 0;
                gfx.drawHollowButton(b, armyFull ? "联军已满，无法招募圣骑士" : ch.label, b.contains(mx, my) && ok, i == 0 && ok, !ok, 14.0f);
                if (ok) {
                    actions.push_back({b, [&, ch]() {
                        if (gs.resolveEvent(ch)) audio.playSfx("crystal_chime", 0.8f);
                    }, "ui_hover"});
                }
            }
        } else {
            gfx.drawText(gs.eventResultText, W * 0.5f, p.y + 245.0f, 16.0f, Palette::GoldAccent, 1, false, p.w - 100.0f);
            Rect cb{W * 0.5f - 110.0f, p.y + 345.0f, 220.0f, 42.0f};
            gfx.drawHollowButton(cb, "继续远征 ›", cb.contains(mx, my), true, false, 16.0f);
            actions.push_back({cb, [&]() { audio.playSfx("page_flip"); gs.overlay = OverlayKind::None; }, "ui_hover"});
        }
    }

    // --- ESC INTERACTIVE SETTINGS (Game Speed lives here!) ---
    void renderEscSettings(GfxRenderer& gfx, GameState& gs, AudioEngine& audio, float mx, float my,
                           std::function<void()> onToggleFullscreen) {
        int W = gfx.width(), H = gfx.height();
        Rect p{W * 0.5f - 280.0f, H * 0.5f - 275.0f, 560.0f, 550.0f};
        gfx.drawHollowPanel(p, Palette::ObsidianDark, Palette::HairlineBright);
        gfx.drawText("游 戏 设 置", W * 0.5f, p.y + 38.0f, 26.0f, Palette::IvoryText, 1, true);
        gfx.drawHollowDivider(W * 0.5f, p.y + 66.0f, 190.0f, Palette::GoldAccent);

        float y = p.y + 92.0f;
        gfx.drawText("战斗演算速度", p.x + 42.0f, y + 16.0f, 16.0f, Palette::IvoryText, 0, true);
        float spds[3] = {1.0f, 1.5f, 2.0f};
        const char* spdLab[3] = {"1.0× 常规", "1.5× 轻快", "2.0× 疾行"};
        for (int i = 0; i < 3; ++i) {
            Rect sb{p.x + 210.0f + i * 106.0f, y, 98.0f, 34.0f};
            bool sel = std::abs(gs.settings.gameSpeed - spds[i]) < 0.1f;
            gfx.drawHollowButton(sb, spdLab[i], sb.contains(mx, my) || sel, sel, false, 13.5f);
            float v = spds[i];
            actions.push_back({sb, [&, v]() { gs.settings.gameSpeed = v; audio.playSfx("ui_click"); gs.saveProgress(); }, "ui_hover"});
        }

        auto drawSlider = [&](float rowY, const std::string& label, float& valRef) {
            gfx.drawText(label, p.x + 42.0f, rowY + 12.0f, 15.5f, Palette::IvoryText, 0, true);
            Rect track{p.x + 210.0f, rowY + 8.0f, 255.0f, 8.0f};
            gfx.fillRect(track.x, track.y, track.w, track.h, {0.14f, 0.16f, 0.22f, 0.95f});
            gfx.fillRect(track.x, track.y, track.w * valRef, track.h, Palette::GoldAccent);
            gfx.drawRectOutline(track.x, track.y, track.w, track.h, Palette::HairlineSilver, 1.0f);
            gfx.drawDiamond(track.x + track.w * valRef, track.y + 4.0f, 8.0f, Palette::IvoryText, Palette::GoldAccent, 1.4f);
            gfx.drawText(std::to_string((int)std::round(valRef * 100.0f)) + "%", p.x + 480.0f, rowY + 12.0f, 14.0f, Palette::GoldAccent, 0, true);
            sliders.push_back({{track.x - 10, track.y - 12, track.w + 20, 32}, &valRef, [&](float nv) {
                valRef = std::clamp(nv, 0.0f, 1.0f);
                audio.setVolumes(gs.settings.masterVol, gs.settings.bgmVol, gs.settings.sfxVol, gs.settings.muted);
            }});
        };
        drawSlider(y + 56.0f, "主 音 量", gs.settings.masterVol);
        drawSlider(y + 102.0f, "背 景 配 乐", gs.settings.bgmVol);
        drawSlider(y + 148.0f, "战 斗 拟 音", gs.settings.sfxVol);

        float ty = y + 204.0f;
        Rect mB{p.x + 42.0f, ty, 148.0f, 36.0f}, pB{p.x + 206.0f, ty, 152.0f, 36.0f}, hB{p.x + 374.0f, ty, 144.0f, 36.0f};
        gfx.drawHollowButton(mB, gs.settings.muted ? "静音：开" : "静音：关", mB.contains(mx, my), gs.settings.muted, false, 14.0f);
        gfx.drawHollowButton(pB, gs.settings.autoPauseTactical ? "战术自停：开" : "战术自停：关", pB.contains(mx, my), gs.settings.autoPauseTactical, false, 13.5f);
        gfx.drawHollowButton(hB, gs.settings.showHpBars ? "血条：显示" : "血条：隐藏", hB.contains(mx, my), gs.settings.showHpBars, false, 14.0f);
        actions.push_back({mB, [&]() { gs.settings.muted = !gs.settings.muted; audio.setVolumes(gs.settings.masterVol, gs.settings.bgmVol, gs.settings.sfxVol, gs.settings.muted); gs.saveProgress(); }, "ui_hover"});
        actions.push_back({pB, [&]() { gs.settings.autoPauseTactical = !gs.settings.autoPauseTactical; audio.playSfx("ui_click"); gs.saveProgress(); }, "ui_hover"});
        actions.push_back({hB, [&]() { gs.settings.showHpBars = !gs.settings.showHpBars; audio.playSfx("ui_click"); gs.saveProgress(); }, "ui_hover"});

        float ny = ty + 54.0f;
        Rect fB{p.x + 42.0f, ny, 228.0f, 38.0f}, bB{p.x + 290.0f, ny, 228.0f, 38.0f};
        gfx.drawHollowButton(fB, gs.settings.fullscreen ? "切换窗口模式" : "切换全屏模式", fB.contains(mx, my), false, false, 14.5f);
        gfx.drawHollowButton(bB, "翻阅远征全书 [B]", bB.contains(mx, my), false, false, 14.5f);
        actions.push_back({fB, [&, onToggleFullscreen]() { audio.playSfx("ui_click"); onToggleFullscreen(); }, "ui_hover"});
        actions.push_back({bB, [&]() { audio.playSfx("page_flip"); gs.unreadBestiaryAlerts = 0; gs.overlay = OverlayKind::Bestiary; }, "ui_hover"});

        gfx.drawHollowDivider(W * 0.5f, ny + 62.0f, 190.0f);
        float by = ny + 84.0f;
        Rect rB{p.x + 42.0f, by, 228.0f, 44.0f}, tB{p.x + 290.0f, by, 228.0f, 44.0f};
        gfx.drawHollowButton(rB, "继 续 游 戏 [ESC]", rB.contains(mx, my), true, false, 16.0f);
        gfx.drawHollowButton(tB, gs.screen == ScreenMode::Title ? "关闭菜单" : "保存并返回主界面", tB.contains(mx, my), false, false, 15.0f);
        actions.push_back({rB, [&]() { audio.playSfx("ui_click"); gs.overlay = OverlayKind::None; }, "ui_hover"});
        actions.push_back({tB, [&]() { audio.playSfx("ui_click"); gs.saveProgress(); gs.overlay = OverlayKind::None; if (gs.screen != ScreenMode::Title) { gs.screen = ScreenMode::Title; audio.playBgm("bgm_title"); } }, "ui_hover"});
    }
};

} // namespace crown
