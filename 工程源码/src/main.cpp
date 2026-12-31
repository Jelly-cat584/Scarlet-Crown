#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <GL/gl.h>
#include <chrono>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>

#include "game_data.hpp"
#include "game_logic.hpp"
#include "audio_engine.hpp"
#include "gl_text_art.hpp"
#include "battle_view.hpp"
#include "screens_and_overlays.hpp"

using namespace crown;

namespace {
    HWND g_hwnd = nullptr;
    HDC  g_hdc = nullptr;
    HGLRC g_hrc = nullptr;
    bool g_running = true;
    constexpr int g_winW = 1600, g_winH = 900;
    float g_mouseX = 800, g_mouseY = 450;
    bool g_mouseDown = false;
    bool g_mouseClicked = false;
    bool g_mouseRightClicked = false;
    bool g_draggingPrepUnit = false;
    bool g_draggingSpellActive = false;
    int  g_dragUnitUid = -1;
    WINDOWPLACEMENT g_wpPrev = { sizeof(g_wpPrev) };

    GameState g_gs;
    AudioEngine g_audio;
    GfxRenderer g_gfx;
    BattleView g_battleView;
    ScreensAndOverlays g_ui;
    BattleHUDRects g_hud;

    void updatePointer(LPARAM lp) {
        g_mouseX = g_gfx.logicalX(GET_X_LPARAM(lp));
        g_mouseY = g_gfx.logicalY(GET_Y_LPARAM(lp));
    }

    void toggleFullscreen() {
        DWORD style = GetWindowLongW(g_hwnd, GWL_STYLE);
        if (!g_gs.settings.fullscreen) {
            MONITORINFO mi = { sizeof(mi) };
            if (GetWindowPlacement(g_hwnd, &g_wpPrev) && GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
                SetWindowLongW(g_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                    mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                    SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
                g_gs.settings.fullscreen = true;
            }
        } else {
            SetWindowLongW(g_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
            SetWindowPlacement(g_hwnd, &g_wpPrev);
            SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_gs.settings.fullscreen = false;
        }
    }

    void saveFramebufferBMP(const std::string& path, int w, int h) {
        std::vector<unsigned char> pixels(w * h * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_BGR_EXT, GL_UNSIGNED_BYTE, pixels.data());
        int rowStride = (w * 3 + 3) & ~3;
        int imgSize = rowStride * h;
        unsigned char hdr[54] = {};
        hdr[0] = 'B'; hdr[1] = 'M';
        int fileSize = 54 + imgSize;
        memcpy(hdr + 2, &fileSize, 4);
        hdr[10] = 54; hdr[14] = 40;
        memcpy(hdr + 18, &w, 4);
        memcpy(hdr + 22, &h, 4);
        hdr[26] = 1; hdr[28] = 24;
        memcpy(hdr + 34, &imgSize, 4);
        std::ofstream f(path, std::ios::binary);
        f.write((char*)hdr, 54);
        std::vector<unsigned char> pad(rowStride - w * 3, 0);
        for (int y = 0; y < h; ++y) {
            f.write((char*)&pixels[y * w * 3], w * 3);
            if (!pad.empty()) f.write((char*)pad.data(), pad.size());
        }
    }

    void triggerConsumableSlot(int slot) {
        if (g_gs.screen != ScreenMode::Battle || g_gs.overlay != OverlayKind::None) return;
        if (g_gs.battlePhase != BattlePhase::Prep && g_gs.battlePhase != BattlePhase::TacticalWindow) return;
        if (g_gs.lesson != Lesson::Off) {
            g_gs.showToast("教学中请使用烈焰流星。按 G 可进入自由作战。");
            return;
        }
        if (slot < 0 || slot >= (int)g_gs.belt.size()) return;
        g_gs.draggingSpellIdx = -1;
        const auto& cdef = g_gs.db.getConsumable(g_gs.belt[slot].kind);
        if (!cdef.needsTileTarget) {
            std::string sfx;
            if (g_gs.useConsumable(slot, {0, 0}, sfx)) {
                g_audio.playSfx(sfx, 0.9f);
                g_gs.showToast("已施用【" + cdef.name + "】！");
            }
        } else {
            g_gs.activeConsumableSlot = (g_gs.activeConsumableSlot == slot) ? -1 : slot;
            g_audio.playSfx("ui_click", 0.7f);
            if (g_gs.activeConsumableSlot >= 0) g_gs.showToast("请点击战场施放【" + cdef.name + "】（右键取消）");
        }
    }

    void triggerSpellSelect(int idx) {
        if (g_gs.screen != ScreenMode::Battle || g_gs.overlay != OverlayKind::None) return;
        if (g_gs.battlePhase != BattlePhase::Prep && g_gs.battlePhase != BattlePhase::TacticalWindow) return;
        if (idx < 0 || idx >= (int)g_gs.db.spells.size()) return;
        if (g_gs.lesson == Lesson::Move) {
            g_gs.showToast("先点击棋盘上的金色方格，将孤王移到前线。");
            return;
        }
        if (!g_gs.unlockedSpells.count(idx)) { g_gs.showToast("该魔法尚未解锁，继续推进章节即可掌握！"); return; }
        const auto& sp = g_gs.db.spells[idx];
        if (g_gs.mana < sp.manaCost) { g_gs.showToast("法力不足！需要 " + std::to_string(sp.manaCost) + " 蓝量"); return; }
        g_gs.activeConsumableSlot = -1;
        if (sp.kind == SpellKind::StarlightWard) {
            std::string sfx;
            if (g_gs.castPlayerSpell(idx, {7, 5}, sfx)) g_audio.playSfx(sfx, 0.9f);
            return;
        }
        g_gs.draggingSpellIdx = (g_gs.draggingSpellIdx == idx) ? -1 : idx;
        g_audio.playSfx("ui_click", 0.75f);
        if (g_gs.draggingSpellIdx >= 0) g_gs.showToast("拖拽或点击战场施放【" + sp.name + "】（" + sp.elementTag + "）");
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_CLOSE:
            case WM_DESTROY:
                g_running = false;
                PostQuitMessage(0);
                return 0;
            case WM_SIZE:
                g_gfx.resizeSurface(LOWORD(lp), HIWORD(lp));
                return 0;
            case WM_MOUSEMOVE:
                updatePointer(lp);
                return 0;
            case WM_LBUTTONDOWN:
                updatePointer(lp);
                SetCapture(hwnd);
                g_mouseDown = true;
                g_mouseClicked = true;
                return 0;
            case WM_LBUTTONUP:
                updatePointer(lp);
                if (GetCapture() == hwnd) ReleaseCapture();
                g_mouseDown = false;
                g_ui.draggingSliderIdx = -1;
                // Release Drag-and-Drop Player Spell directly onto battlefield! (Req #7!)
                if (g_draggingSpellActive && g_gs.draggingSpellIdx >= 0 && g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) {
                    BoardMetrics bm = g_battleView.computeMetrics(g_winW, g_winH, g_gs);
                    Vec2i tile;
                    if (bm.screenToTile(g_mouseX, g_mouseY, tile)) {
                        std::string sfx;
                        if (g_gs.castPlayerSpell(g_gs.draggingSpellIdx, tile, sfx)) {
                            g_audio.playSfx(sfx, 0.9f);
                        }
                    }
                    g_draggingSpellActive = false;
                }
                if (g_draggingPrepUnit) {
                    if (g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None && g_gs.battlePhase == BattlePhase::Prep) {
                        BoardMetrics bm = g_battleView.computeMetrics(g_winW, g_winH, g_gs);
                        Vec2i tile;
                        if (bm.screenToTile(g_mouseX, g_mouseY, tile) && g_gs.repositionPrepUnit(g_dragUnitUid, tile)) {
                            g_audio.playSfx("step_left", 0.75f);
                        }
                    }
                    g_draggingPrepUnit = false;
                    g_dragUnitUid = -1;
                }
                return 0;
            case WM_RBUTTONDOWN:
                g_mouseRightClicked = true;
                return 0;
            case WM_KEYDOWN:
                if (lp & (1L << 30)) return 0;
                if (wp == VK_F11) { toggleFullscreen(); return 0; }
                if (wp == 'C' && g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) {
                    if (g_gs.useCrown()) g_audio.playSfx("crystal_chime");
                    else g_gs.showToast(g_gs.crystalsCollected==0 ? "夺回首枚星晶后解锁王冠共鸣。" :
                        g_gs.crownUsed ? "本场已使用王冠共鸣。" : "在战术阶段按 C 可发动王冠共鸣。");
                    return 0;
                }
                if (wp == 'G'  && g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) {
                    g_gs.skipLesson();
                    return 0;
                }
                if (wp == VK_ESCAPE) {
                    if (g_gs.overlay == OverlayKind::VictorySpoils || g_gs.overlay == OverlayKind::CrownChoice) return 0;
                    if (g_gs.overlay != OverlayKind::None) {
                        g_gs.overlay = OverlayKind::None;
                    } else if (g_gs.screen == ScreenMode::Prologue && g_gs.previewPrologue) {
                        g_gs.finishPrologue();
                    } else if (g_gs.draggingSpellIdx >= 0 || g_gs.activeConsumableSlot >= 0) {
                        g_gs.draggingSpellIdx = g_gs.activeConsumableSlot = -1;
                        g_draggingSpellActive = false;
                    } else {
                        g_gs.overlay = OverlayKind::EscSettings;
                    }
                    g_audio.playSfx("ui_click", 0.7f);
                    return 0;
                }
                if (g_gs.overlay != OverlayKind::None && g_gs.overlay != OverlayKind::Bestiary &&
                    !(wp == 'I' && g_gs.overlay == OverlayKind::Backpack)) return 0;
                if (wp == 'B') {
                    if (g_gs.overlay == OverlayKind::Bestiary) g_gs.overlay = OverlayKind::None;
                    else { g_gs.unreadBestiaryAlerts = 0; g_gs.triggerBookFlip(1); g_gs.overlay = OverlayKind::Bestiary; }
                    g_audio.playSfx("page_flip", 0.85f);
                    return 0;
                }
                if (wp == VK_LEFT && g_gs.overlay == OverlayKind::Bestiary) {
                    if (g_gs.bookPage > 0) {
                        g_gs.bookPage--; g_gs.bestiarySelectedIdx = g_gs.bookPage * 6;
                        g_gs.triggerBookFlip(-1); g_audio.playSfx("page_flip", 0.9f);
                    }
                    return 0;
                }
                if (wp == VK_RIGHT && g_gs.overlay == OverlayKind::Bestiary) {
                    g_gs.bookPage++; g_gs.bestiarySelectedIdx = g_gs.bookPage * 6;
                    g_gs.triggerBookFlip(1); g_audio.playSfx("page_flip", 0.9f);
                    return 0;
                }
                if (wp == 'I' && g_gs.screen == ScreenMode::WorldMap) {
                    g_gs.overlay = (g_gs.overlay == OverlayKind::Backpack) ? OverlayKind::None : OverlayKind::Backpack;
                    g_audio.playSfx("page_flip", 0.8f);
                    return 0;
                }
                if (wp == 'Q') { triggerSpellSelect(0); return 0; }
                if (wp == 'W') { triggerSpellSelect(1); return 0; }
                if (wp == 'E') { triggerSpellSelect(2); return 0; }
                if (wp == 'R') { triggerSpellSelect(3); return 0; }
                if (wp == 'T') { triggerSpellSelect(4); return 0; }
                if (wp >= '1' && wp <= '4') { triggerConsumableSlot((int)(wp - '1')); return 0; }
                if (wp >= VK_F1 && wp <= VK_F8 && g_gs.screen == ScreenMode::Battle) {
                    int idx = (int)(wp - VK_F1);
                    if (idx < (int)g_hud.portraitRects.size()) {
                        g_gs.selectedUnitUid = g_hud.portraitRects[idx].second;
                        g_audio.playSfx("ui_hover", 0.8f);
                    }
                    return 0;
                }
                if ((wp == VK_LEFT || wp == VK_RIGHT) && g_gs.screen == ScreenMode::EndingCG &&
                    g_gs.overlay == OverlayKind::None) {
                    const int next = g_gs.cgSlideIdx + (wp == VK_LEFT ? -1 : 1);
                    if (next >= 0 && next < int(g_gs.db.endingSlides.size())) {
                        g_gs.cgPrevSlideIdx = g_gs.cgSlideIdx;
                        g_gs.cgSlideIdx = next;
                        g_gs.cgElapsed = 0;
                        g_gs.cgFlipProgress = 1;
                        g_audio.playSfx("page_flip");
                    }
                    return 0;
                }
                if (wp == VK_SPACE) {
                    if (g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) {
                        if (g_gs.battlePhase == BattlePhase::Prep) { g_audio.playSfx("horn_battle", 0.7f); g_gs.beginMovePhase(); }
                        else if (g_gs.battlePhase == BattlePhase::TacticalWindow) { g_audio.playSfx("ui_click"); g_gs.beginStrikePhase(); }
                        else { g_gs.paused = !g_gs.paused; g_audio.playSfx("ui_click"); }
                    } else if (g_gs.screen == ScreenMode::Prologue && g_gs.overlay == OverlayKind::None) {
                        g_gs.finishPrologue();
                    }
                    return 0;
                }
                return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void processBattleInput() {
        BoardMetrics bm = g_battleView.computeMetrics(g_winW, g_winH, g_gs);
        Vec2i hoverTile{-1, -1};
        bool onBoard = bm.screenToTile(g_mouseX, g_mouseY, hoverTile);
        if (onBoard) {
            BattleUnit* hu = g_gs.unitAt(hoverTile);
            g_gs.hoveredUnitUid = (hu && g_gs.isUnitVisible(*hu)) ? hu->uid : -1;
        } else {
            g_gs.hoveredUnitUid = -1;
        }

        if (g_mouseRightClicked) {
            g_gs.draggingSpellIdx = -1;
            g_gs.activeConsumableSlot = -1;
            g_draggingSpellActive = false;
        }
        if (!g_mouseClicked) return;
        if (g_hud.crownBtn.w>0 && g_hud.crownBtn.contains(g_mouseX,g_mouseY)) {
            if (g_gs.useCrown()) g_audio.playSfx("crystal_chime");
            else g_gs.showToast(g_gs.crownUsed ? "本场已使用王冠共鸣。" : "在战术阶段可发动王冠共鸣。");
            return;
        }
        if (g_gs.lesson != Lesson::Off && g_hud.skipLessonBtn.contains(g_mouseX, g_mouseY)) {
            g_gs.skipLesson();
            return;
        }

        // Hidden Battlefield Easter Eggs: Lord of the Rings One Ring & Kingdom Rush Sheep!
        if (g_gs.draggingSpellIdx<0 && g_gs.activeConsumableSlot<0 && g_hud.easterRingRect.w > 0 && g_hud.easterRingRect.contains(g_mouseX, g_mouseY)) {
            g_audio.playSfx("crystal_chime", 0.92f);
            if (!g_gs.oneRingFound) {
                g_gs.oneRingFound = true;
                g_gs.mana = std::min(g_gs.maxMana, g_gs.mana + 15);
            }
            g_gs.unlockAchievement("ach_one_ring");
            g_gs.showToast("熔岩中浮现一圈金光。古老的指环回应了你。");
            return;
        }
        if (g_gs.draggingSpellIdx<0 && g_gs.activeConsumableSlot<0 && g_hud.easterSheepRect.w > 0 && g_hud.easterSheepRect.contains(g_mouseX, g_mouseY)) {
            g_audio.playSfx("sheep_baa", 0.90f, 0.08f);
            g_gs.sheepBounceTimer = 0.45f;
            g_gs.sheepClickCount++;
            if (g_gs.sheepClickCount >= 5) {
                g_gs.sheepPopped = true;
                g_gs.gold += 2;
                g_gs.unlockAchievement("ach_kr_sheep");
                g_gs.showToast("咩——！战地小绵羊爆成漫天绒毛并掉出 2 金币");
            } else {
                g_gs.showToast("咩~！别戳了，羊也要躲战火！(" + std::to_string(g_gs.sheepClickCount) + "/5)");
            }
            return;
        }

        // Top HUD buttons & Encounter Bestiary Alert Banner!
        if (g_hud.menuBtn.contains(g_mouseX, g_mouseY)) { g_audio.playSfx("ui_click"); g_gs.overlay = OverlayKind::EscSettings; return; }
        if (g_hud.bestiaryBtn.contains(g_mouseX, g_mouseY) || g_hud.bestiaryAlertBtn.contains(g_mouseX, g_mouseY)) {
            g_audio.playSfx("page_flip"); g_gs.unreadBestiaryAlerts = 0; g_gs.bestiaryTab = 1; g_gs.bookPage = 0; g_gs.triggerBookFlip(1); g_gs.overlay = OverlayKind::Bestiary; return;
        }
        if (g_hud.retreatBtn.contains(g_mouseX, g_mouseY)) {
            g_audio.playSfx("page_flip"); g_gs.screen = ScreenMode::WorldMap;
            g_audio.playBgm(g_gs.timeOfDay == TimeOfDay::Night ? "bgm_night" : "bgm_map");
            return;
        }
        if (g_gs.battlePhase == BattlePhase::Defeat) {
            if (g_hud.retryBtn.contains(g_mouseX, g_mouseY)) {
                g_audio.playSfx("horn_battle", 0.6f);
                g_gs.setupBattleForNode(g_gs.currentNodeId);
                return;
            }
            if (g_hud.mapBtn.contains(g_mouseX, g_mouseY))   { g_audio.playSfx("page_flip"); g_gs.screen = ScreenMode::WorldMap; g_audio.playBgm("bgm_map"); return; }
            return;
        }
        if (g_gs.battlePhase == BattlePhase::Prep && g_hud.startBtn.contains(g_mouseX, g_mouseY)) {
            g_audio.playSfx("horn_battle", 0.72f); g_gs.beginMovePhase(); return;
        }
        if (g_gs.battlePhase != BattlePhase::Prep && g_hud.pauseBtn.contains(g_mouseX, g_mouseY)) {
            if (g_gs.battlePhase == BattlePhase::TacticalWindow) { g_audio.playSfx("ui_click"); g_gs.beginStrikePhase(); }
            else { g_gs.paused = !g_gs.paused; g_audio.playSfx("ui_click"); }
            return;
        }

        // LoL-Style Party Portraits Click -> Immediately Select Champion! (Req #6!)
        for (const auto& pr : g_hud.portraitRects) {
            if (pr.first.contains(g_mouseX, g_mouseY)) {
                g_gs.selectedUnitUid = pr.second;
                g_audio.playSfx("ui_click", 0.75f);
                return;
            }
        }

        // Draggable Player Spell Bar! (Start drag on mousedown!) (Req #7!)
        for (int i = 0; i < (int)g_hud.spellRects.size(); ++i) {
            if (g_hud.spellRects[i].contains(g_mouseX, g_mouseY)) {
                triggerSpellSelect(i);
                if (g_gs.draggingSpellIdx == i) g_draggingSpellActive = true;
                return;
            }
        }

        // Consumables Belt (1-4)
        for (int i = 0; i < (int)g_hud.beltRects.size(); ++i) {
            if (g_hud.beltRects[i].contains(g_mouseX, g_mouseY)) { triggerConsumableSlot(i); return; }
        }

        // Battlefield Board Clicks
        if (onBoard) {
            if (g_gs.draggingSpellIdx >= 0) {
                std::string sfx;
                if (g_gs.castPlayerSpell(g_gs.draggingSpellIdx, hoverTile, sfx)) g_audio.playSfx(sfx, 0.9f);
                g_draggingSpellActive = false;
                return;
            }
            if (g_gs.activeConsumableSlot >= 0) {
                std::string sfx;
                if (g_gs.useConsumable(g_gs.activeConsumableSlot, hoverTile, sfx)) g_audio.playSfx(sfx, 0.9f);
                else g_gs.showToast("此格无法施放该消耗品（右键取消）");
                return;
            }
            BattleUnit* clicked = g_gs.unitAt(hoverTile);
            if (g_gs.battlePhase == BattlePhase::Prep) {
                if (clicked && !clicked->enemy) {
                    g_gs.selectedUnitUid = clicked->uid;
                    g_draggingPrepUnit = true; g_dragUnitUid = clicked->uid;
                    g_audio.playSfx("ui_hover", 0.8f);
                } else if (g_gs.selectedUnitUid >= 0 && hoverTile.x <= 5) {
                    if (g_gs.repositionPrepUnit(g_gs.selectedUnitUid, hoverTile)) g_audio.playSfx("step_right", 0.7f);
                }
            } else {
                if (clicked && !clicked->enemy) {
                    g_gs.selectedUnitUid = clicked->uid;
                    g_audio.playSfx("ui_hover", 0.8f);
                } else if (g_gs.selectedUnitUid >= 0) {
                    if (g_gs.commandSidestepOrOrder(g_gs.selectedUnitUid, hoverTile)) g_audio.playSfx("ui_click", 0.7f);
                }
            }
        }
    }

    // ==================== 12-SCREEN V2.0 VISUAL QA SHOWCASE ====================
    void runVisualQACapture(const std::string& outDir) {
        std::filesystem::create_directories(outDir);
        auto capture = [&](const std::string& name, float mx = -10.0f, float my = -10.0f) {
            g_gfx.beginFrame(g_winW, g_winH);
            g_ui.clearInteractives();
            if (g_gs.screen == ScreenMode::Title) g_ui.renderTitle(g_gfx, g_gs, g_audio, mx, my, 2.0f, [](){}, [](){});
            else if (g_gs.screen == ScreenMode::Prologue) g_ui.renderCGSequence(g_gfx, g_gs, g_audio, mx, my, 0.0f, false);
            else if (g_gs.screen == ScreenMode::WorldMap) g_ui.renderWorldMap(g_gfx, g_gs, g_audio, mx, my, 0.0f, 2.0f);
            else if (g_gs.screen == ScreenMode::Battle) g_battleView.render(g_gfx, g_gs, mx, my, 2.0f, g_hud);
            else if (g_gs.screen == ScreenMode::EndingCG) g_ui.renderCGSequence(g_gfx, g_gs, g_audio, mx, my, 0.0f, true);
            g_ui.renderOverlay(g_gfx, g_gs, g_audio, mx, my, [](){});
            g_ui.renderAchievementToast(g_gfx, g_gs);
            glFinish();
            saveFramebufferBMP(outDir + "/" + name + ".bmp", g_winW, g_winH);
            SwapBuffers(g_hdc);
        };

        // 1. Optimized V3.0 Title Screen (KR1 Emblem + Achievements + Moon)
        g_gs.screen = ScreenMode::Title; g_gs.overlay = OverlayKind::None;
        g_gfx.resizeSurface(g_winW,g_winH);
        capture("01_title");
        auto titleSample = [&](int w, int h, float t, const std::string& name) {
            g_gfx.resizeSurface(w,h);
            g_gfx.beginFrame(g_winW,g_winH);
            g_ui.clearInteractives();
            g_ui.renderTitle(g_gfx,g_gs,g_audio,-1,-1,t,[](){},[](){});
            glFinish();
            saveFramebufferBMP(outDir+"/"+name+".bmp",w,h);
        };
        titleSample(1000,680,.748f,"high");
        titleSample(1000,680,2.244f,"low");
        titleSample(1200,900,0,"classic");
        titleSample(1600,680,0,"wide");
        g_gfx.resizeSurface(g_winW,g_winH);
        std::string sound;
        g_gs.overlay = OverlayKind::CrownChoice;
        capture("choice");
        g_gs.clearedNodes={1,2,4,5};
        g_gs.chooseEnding(2);
        g_gs.cgSlideIdx=3;
        g_gs.cgElapsed=4;
        capture("ending");
        g_gs.overlay = OverlayKind::None;

        g_gs.startNewCampaign();
        g_gs.cgElapsed = 9;
        capture("17_prologue");
        g_gs.finishPrologue();
        auto sampleWindow = [&](const std::string& name) {
            g_gfx.resizeSurface(1000,680);
            g_gfx.beginFrame(g_winW,g_winH);
            g_ui.clearInteractives();
            if (g_gs.screen==ScreenMode::WorldMap)
                g_ui.renderWorldMap(g_gfx,g_gs,g_audio,-1,-1,0,2);
            else
                g_battleView.render(g_gfx,g_gs,-1,-1,2,g_hud);
            glFinish();
            saveFramebufferBMP(outDir+"/"+name+".bmp",1000,680);
            g_gfx.resizeSurface(g_winW,g_winH);
        };
        capture("13_first_map");
        sampleWindow("map_window");
        g_gs.setupBattleForNode(0);
        capture("14_lesson_move");
        sampleWindow("battle_window");
        g_gs.repositionPrepUnit(g_gs.selectedUnitUid, {3,4});
        g_gs.draggingSpellIdx = 0;
        capture("15_lesson_fire", 644, 390);
        g_gs.castPlayerSpell(0,{6,4},sound);
        for (auto& v : g_gs.vfx) v.age = .37f;
        capture("fire");
        g_gs.beginMovePhase();
        if (g_gs.battlePhase==BattlePhase::MoveWaddle) g_gs.enterTacticalWindow();
        g_gs.castPlayerSpell(0,{8,4},sound);
        for(int n=0; n<90 && g_gs.battlePhase!=BattlePhase::Victory; ++n) {
            if (g_gs.battlePhase==BattlePhase::MoveWaddle) g_gs.enterTacticalWindow();
            if (g_gs.battlePhase==BattlePhase::TacticalWindow) g_gs.beginStrikePhase();
            if (g_gs.battlePhase==BattlePhase::StrikeResolve) g_gs.resolveNextStrike();
        }
        capture("spoils");
        g_gs.unlockedSpells.insert(1);
        g_gs.unlockedSpells.insert(2);
        g_gs.unlockedSpells.insert(3);
        g_gs.setupBattleForNode(4);
        capture("river");
        g_gs.castPlayerSpell(1,{6,4},sound);
        for (auto& v : g_gs.vfx) v.age = .48f;
        capture("bridge");
        g_gs.fogDispelled=true;
        g_gs.updateFogAndDiscoveries();
        g_gs.mana=100;
        g_gs.vfx.clear();
        g_gs.castPlayerSpell(1,{10,2},sound);
        g_gs.vfx.clear();
        g_gs.floatTexts.clear();
        g_gs.castPlayerSpell(2,{10,2},sound);
        for(auto& v:g_gs.vfx)v.age=.25f;
        capture("frost");
        g_gs.crystalsCollected=2;
        g_gs.rainNodes.insert(9);
        g_gs.setupBattleForNode(9);
        g_gs.fogDispelled=true;
        g_gs.updateFogAndDiscoveries();
        g_gs.castPlayerSpell(1,{11,4},sound);
        g_gs.vfx.clear();
        g_gs.floatTexts.clear();
        g_gs.castPlayerSpell(3,{11,4},sound);
        for(auto& v:g_gs.vfx)v.age=.24f;
        capture("chain");
        g_gs.turn=2;
        g_gs.enterTacticalWindow();
        g_gs.vfx.clear();
        g_gs.floatTexts.clear();
        g_gs.toastTimer=0;
        capture("warning");

        g_gs.setupBattleForNode(3);
        g_gs.fogDispelled=true;
        g_gs.updateFogAndDiscoveries();
        capture("woods");
        g_gs.castPlayerSpell(2,{6,2},sound);
        for (auto& v : g_gs.vfx) v.age = .28f;
        capture("frozen");
        g_gs.setupBattleForNode(11);
        capture("storm");
        g_gs.unlockedSpells.insert(4);
        g_gs.castPlayerSpell(4,{0,0},sound);
        for (auto& v : g_gs.vfx) v.age = .25f;
        capture("stars");

        // 2. Progressive World Map at Night with Local Rainfall + Hidden Easter Eggs + Live Steam Achievement Toast!
        g_gs.startNewCampaign();
        g_gs.clearedNodes.insert(0); g_gs.nodeStars[0] = 3;
        g_gs.unlockedNodes.insert(1); g_gs.unlockedNodes.insert(2);
        g_gs.timeOfDay = TimeOfDay::Night;
        g_gs.rainNodes.insert(2);
        g_gs.rainMirageActive = true; g_gs.unlockedNodes.insert(11);
        g_gs.bonfireLit = true;
        g_gs.recruitHero("hero_footman", "焦木哨站囚笼解救", 0);
        g_gs.recruitHero("hero_sprite", "迷雾古径星辉响应", 2);
        g_gs.recruitHero("hero_witch", "乡村渡口暗影结盟", 4);
        g_gs.unlockAchievement("ach_bonfire_lit");
        g_gs.updateAchievementToasts(0.65f); // Fully slid in Steam Achievement Toast!
        g_gs.screen = ScreenMode::WorldMap; g_gs.overlay = OverlayKind::None;
        capture("02_v3_map_easter_steam_toast");
        g_gs.hasActiveAchToast = false;

        // 3. Steam Achievements Showcase Overlay
        g_gs.unlockAchievement("ach_kr_sheep");
        g_gs.unlockAchievement("ach_obsidian_builder");
        g_gs.unlockAchievement("ach_three_stars");
        g_gs.hasActiveAchToast = false;
        while (!g_gs.achQueue.empty()) g_gs.achQueue.pop();
        g_gs.overlay = OverlayKind::Achievements;
        capture("03_v3_achievements_showcase");

        // 4. Flipping Leather-Bound Illustrated Book Bestiary (Allies Portrait Frames + Story Dossier!)
        g_gs.overlay = OverlayKind::Bestiary; g_gs.bestiaryTab = 0; g_gs.bookPage = 0; g_gs.bestiarySelectedIdx = 0; g_gs.bookFlipAnim = 0.0f;
        capture("04_v3_book_bestiary_allies");

        // 5. Flipping Book Bestiary (Encounter-Gated Enemies + Mid-Page-Flip Sweep Preview!)
        g_gs.bestiaryTab = 1; g_gs.bookPage = 0; g_gs.bestiarySelectedIdx = 0; g_gs.bookFlipAnim = 0.0f;
        capture("05_v3_book_bestiary_enemies");

        // 6. Pre-Stage Comic Briefing Card (Act II Water+Lava Comic!)
        g_gs.briefingTime = 1;
        g_gs.briefingNodeId = 4; g_gs.overlay = OverlayKind::StageBriefing;
        capture("06_v3_stage_comic_briefing");

        // 7. Tavern (with Refresh + Rare Affix Heroes!)
        g_gs.overlay = OverlayKind::Tavern;
        capture("07_v3_tavern_affixes");

        // 8. Blacksmith Kingdom Rush 1 Star Upgrade Tree!
        g_gs.stars = 5; g_gs.gold = 24; g_gs.upgradeTier[0] = 1; g_gs.upgradeTier[2] = 1;
        g_gs.overlay = OverlayKind::Blacksmith;
        capture("08_v3_blacksmith_stars");

        // 9. 造梦西游4 5-Rarity Equipment Backpack!
        g_gs.grantEquipment("eq_dwarf_musket");
        g_gs.grantEquipment("eq_demon_fang");
        g_gs.grantEquipment("eq_dragon_scale");
        g_gs.grantEquipment("eq_dawnstar_gem");
        g_gs.equipItemToHero(2, g_gs.roster[0].uid);
        g_gs.equipItemToHero(4, g_gs.roster[0].uid);
        g_gs.overlay = OverlayKind::Backpack;
        capture("09_v3_backpack_loot");
        for (int i = 0; i < 10; ++i) g_gs.grantEquipment(g_gs.db.equipments[i].id);
        capture("16_second_page");

        // 10. 14x10 Battlefield: Water Spell on Lava -> Obsidian Road + LOTR One Ring Easter Egg + LoL HUD!
        g_gs.overlay = OverlayKind::None;
        g_gs.timeOfDay = TimeOfDay::Day;
        g_gs.unlockedSpells.insert(0); g_gs.unlockedSpells.insert(1); g_gs.unlockedSpells.insert(2); g_gs.unlockedSpells.insert(3);
        g_gs.recruitHero("hero_rifleman", "哭泣矿道解围加入", 3);
        g_gs.recruitHero("hero_paladin", "裂岩祭坛圣光誓约", 6);
        g_gs.setupBattleForNode(6);
        std::string dummySfx;
        g_gs.castPlayerSpell(1, {6, 5}, dummySfx);
        g_gs.mana = 75;
        g_gs.draggingSpellIdx = 1;
        BoardMetrics bm = g_battleView.computeMetrics(g_winW, g_winH, g_gs);
        float lx, ly; bm.boardToScreen(6.5f, 3.5f, lx, ly);
        capture("10_v3_battle_obsidian_ring_lolhud", lx, ly);

        // 11. Defend Castle Battle with Rain + Castle HP + Battle Sheep Easter Egg + Waddle!
        g_gs.draggingSpellIdx = -1;
        g_gs.setupBattleForNode(2);
        g_gs.beginMovePhase();
        for (int k = 0; k < 20; ++k) g_battleView.update(g_gs, g_audio, 0.016f, k * 0.016f);
        capture("11_v3_battle_defend_castle_sheep");

        // 12. ESC Settings Modal
        g_gs.overlay = OverlayKind::EscSettings;
        capture("12_v3_esc_settings");
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int) {
    SetProcessDPIAware();
    wchar_t exePathW[MAX_PATH];
    GetModuleFileNameW(nullptr, exePathW, MAX_PATH);
    std::filesystem::path exeDir = std::filesystem::path(exePathW).parent_path();
    SetCurrentDirectoryW(exeDir.c_str());

    std::string cmd = lpCmdLine ? lpCmdLine : "";
    bool qaMode = (cmd.find("--qa-capture") != std::string::npos);
    std::string qaDir;
    if (qaMode) {
        qaDir = cmd.substr(cmd.find("--qa-capture") + 12);
        while (!qaDir.empty() && (qaDir[0] == ' ' || qaDir[0] == '\"')) qaDir.erase(qaDir.begin());
        while (!qaDir.empty() && (qaDir.back() == ' ' || qaDir.back() == '\"')) qaDir.pop_back();
    }

    WNDCLASSW wc{};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"CrownExpeditionV2Wnd";
    RegisterClassW(&wc);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    float fit = std::min({1.0f, (workArea.right - workArea.left - 32) / float(g_winW),
                          (workArea.bottom - workArea.top - 64) / float(g_winH)});
    if (qaMode || fit <= 0) fit = 1;
    RECT wr = {0, 0, LONG(g_winW * fit), LONG(g_winH * fit)};
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"王棋远征：碎晶纪元 V4.0  ·  Crown Expedition",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top, nullptr, nullptr, hInst, nullptr);

    if (!g_hwnd) return 1;
    if (GetFileAttributesW(L"assets/art/cg/title_bg.png") == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(g_hwnd, L"请先解压完整游戏文件夹，并将 assets 与程序放在一起。", L"无法读取游戏资源", MB_ICONERROR);
        return 1;
    }
    g_hdc = GetDC(g_hwnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd); pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA; pfd.cColorBits = 32; pfd.cDepthBits = 24;
    SetPixelFormat(g_hdc, ChoosePixelFormat(g_hdc, &pfd), &pfd);
    g_hrc = wglCreateContext(g_hdc);
    if (!g_hrc || !wglMakeCurrent(g_hdc, g_hrc)) {
        MessageBoxW(g_hwnd, L"无法初始化 OpenGL，请检查显卡驱动。", L"王棋远征", MB_ICONERROR);
        return 1;
    }

    typedef BOOL(WINAPI* PFNWGLSWAPINTERVALEXTPROC)(int);
    auto wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if (wglSwapIntervalEXT) wglSwapIntervalEXT(1);

    g_gs.readOnlyDemo = qaMode;
    g_gs.initDatabase();
    if (!qaMode) g_gs.loadProgress();
    g_gfx.init("assets/art");
    g_battleView.initMotes();
    if (!qaMode) {
        g_audio.init("assets/audio");
        g_audio.setVolumes(g_gs.settings.masterVol, g_gs.settings.bgmVol, g_gs.settings.sfxVol, g_gs.settings.muted);
        g_audio.playBgm("bgm_title");
    }

    if (qaMode && !qaDir.empty()) {
        runVisualQACapture(qaDir);
        g_gfx.shutdown(); wglMakeCurrent(nullptr, nullptr); wglDeleteContext(g_hrc);
        ReleaseDC(g_hwnd, g_hdc); DestroyWindow(g_hwnd);
        return 0;
    }

    auto lastTime = std::chrono::steady_clock::now();
    float totalTime = 0.0f, screenFade = 1.0f;
    ScreenMode lastScreen = ScreenMode::Title;

    while (g_running) {
        g_mouseClicked = false; g_mouseRightClicked = false;
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) g_running = false;
            TranslateMessage(&msg); DispatchMessageW(&msg);
            // Consume the press before a queued move or release can change its coordinates.
            if (msg.message == WM_LBUTTONDOWN) break;
        }
        if (!g_running) break;
        if (IsIconic(g_hwnd)) {
            MsgWaitForMultipleObjectsEx(0, nullptr, 500, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            lastTime = std::chrono::steady_clock::now();
            continue;
        }

        auto now = std::chrono::steady_clock::now();
        float dt = std::min(0.05f, std::chrono::duration<float>(now - lastTime).count());
        lastTime = now; totalTime += dt;

        if (g_gs.screen != lastScreen) {
            screenFade = 1.0f;
            if (g_gs.screen == ScreenMode::EndingCG) g_audio.playBgm("bgm_ending");
            else if (g_gs.screen == ScreenMode::Title) g_audio.playBgm("bgm_title");
            else if (g_gs.screen == ScreenMode::WorldMap) g_audio.playBgm(g_gs.timeOfDay == TimeOfDay::Night ? "bgm_night" : "bgm_map");
            lastScreen = g_gs.screen;
        }
        if (screenFade > 0.0f) screenFade = std::max(0.0f, screenFade - dt * 2.8f);
        if (g_gs.screen == ScreenMode::Title && g_gs.toastTimer > 0) g_gs.toastTimer -= dt;
        g_gs.updateAchievementToasts(dt);
        if (g_gs.pendingAchDing) {
            g_gs.pendingAchDing = false;
            g_audio.playSfx("achievement_ding", 0.96f, 0.0f);
        }
        if (g_gs.screen == ScreenMode::Battle) g_battleView.update(g_gs, g_audio, dt, totalTime);

        g_gfx.beginFrame(g_winW, g_winH);
        g_ui.clearInteractives();

        if (g_gs.screen == ScreenMode::Title) g_ui.renderTitle(g_gfx, g_gs, g_audio, g_mouseX, g_mouseY, totalTime, [](){ g_running = false; }, toggleFullscreen);
        else if (g_gs.screen == ScreenMode::Prologue) g_ui.renderCGSequence(g_gfx, g_gs, g_audio, g_mouseX, g_mouseY, dt, false);
        else if (g_gs.screen == ScreenMode::WorldMap) g_ui.renderWorldMap(g_gfx, g_gs, g_audio, g_mouseX, g_mouseY, dt, totalTime);
        else if (g_gs.screen == ScreenMode::Battle) g_battleView.render(g_gfx, g_gs, g_mouseX, g_mouseY, totalTime, g_hud);
        else if (g_gs.screen == ScreenMode::EndingCG) g_ui.renderCGSequence(g_gfx, g_gs, g_audio, g_mouseX, g_mouseY, dt, true);

        g_ui.renderOverlay(g_gfx, g_gs, g_audio, g_mouseX, g_mouseY, toggleFullscreen);
        g_ui.renderAchievementToast(g_gfx, g_gs);

        static int s_lastHover = -1;
        int curHover = -1;
        for (int i = (int)g_ui.actions.size() - 1; i >= 0; --i) if (g_ui.actions[i].rect.contains(g_mouseX, g_mouseY)) { curHover = i; break; }
        if (curHover >= 0 && curHover != s_lastHover && !g_ui.actions[curHover].hoverSfx.empty()) g_audio.playSfx(g_ui.actions[curHover].hoverSfx, 0.45f, 0.04f);
        s_lastHover = curHover;

        if (g_mouseClicked) {
            bool consumed = false;
            for (int i = 0; i < (int)g_ui.sliders.size(); ++i) {
                if (g_ui.sliders[i].track.contains(g_mouseX, g_mouseY)) {
                    g_ui.draggingSliderIdx = i;
                    float nv = (g_mouseX - (g_ui.sliders[i].track.x + 10.0f)) / std::max(1.0f, g_ui.sliders[i].track.w - 20.0f);
                    g_ui.sliders[i].onChange(nv); consumed = true; break;
                }
            }
            if (!consumed) {
                for (int i = (int)g_ui.actions.size() - 1; i >= 0; --i) {
                    if (g_ui.actions[i].rect.contains(g_mouseX, g_mouseY)) { g_ui.actions[i].onClick(); consumed = true; break; }
                }
            }
            if (!consumed && g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) processBattleInput();
        } else if (g_mouseDown && g_ui.draggingSliderIdx >= 0 && g_ui.draggingSliderIdx < (int)g_ui.sliders.size()) {
            auto& sl = g_ui.sliders[g_ui.draggingSliderIdx];
            sl.onChange((g_mouseX - (sl.track.x + 10.0f)) / std::max(1.0f, sl.track.w - 20.0f));
        } else if (g_gs.screen == ScreenMode::Battle && g_gs.overlay == OverlayKind::None) {
            processBattleInput();
        }

        if (g_gs.saveFailed) {
            g_gfx.drawText("存档写入失败，请确认游戏目录可写。", 800, 870, 18, Palette::CrimsonDanger, 1, true);
        }
        const auto frame = g_gfx.frame();
        if (screenFade > 0.01f) g_gfx.fillRect(frame.x,frame.y,frame.w,frame.h, {0.015f, 0.018f, 0.028f, screenFade});
        SwapBuffers(g_hdc);
        if (!wglSwapIntervalEXT) {
            const auto elapsed = std::chrono::steady_clock::now() - now;
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
            if (ms < 16) Sleep(DWORD(16 - ms));
        }
    }

    g_gs.saveProgress(); g_audio.shutdown(); g_gfx.shutdown();
    wglMakeCurrent(nullptr, nullptr); wglDeleteContext(g_hrc);
    ReleaseDC(g_hwnd, g_hdc); DestroyWindow(g_hwnd);
    return 0;
}
