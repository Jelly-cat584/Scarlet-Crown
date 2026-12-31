#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <GL/gl.h>
#include <chrono>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>

#include "../audio_engine.hpp"
#include "interface.hpp"
using namespace crown;
using namespace march;
namespace {
    HWND g_hwnd = nullptr;
    HDC g_hdc = nullptr;
    HGLRC g_hrc = nullptr;
    constexpr int g_winW = 1600, g_winH = 900;
    WINDOWPLACEMENT g_wpPrev = {sizeof(g_wpPrev)};
    GfxRenderer g_gfx;
    AudioEngine audio;
    Front app(g_gfx);
    bool keys[256]{};
    bool released = false, pressed = false, rightClick = false;

    void pointer(LPARAM lp) {
        app.mx = g_gfx.logicalX(GET_X_LPARAM(lp));
        app.my = g_gfx.logicalY(GET_Y_LPARAM(lp));
        app.movePan(app.mx, app.my);
        app.moveMapPan(app.mx, app.my);
    }

    HCURSOR cursorForScene() {
        static HCURSOR arrow = LoadCursor(nullptr, IDC_ARROW), hand = LoadCursor(nullptr, IDC_HAND),
                       aim = LoadCursor(nullptr, IDC_CROSS), pan = LoadCursor(nullptr, IDC_SIZEALL);
        if (app.grabbing || app.mapGrabbing) return pan;
        if (!app.paused && app.screen == Field && app.strategic && !app.worksOpen && app.my > 78 && app.my < 852) {
            if (app.aimSpell >= 0 || app.drag || app.chosen) return aim;
            if (app.targetCity(app.mx, app.my) >= 0) return hand;
        }
        for (auto &a : app.actions) if (app.hover(a.area) && a.area.w < 1500 && a.area.h < 540) return hand;
        return arrow;
    }

    void toggleFullscreen() {
        DWORD style = GetWindowLongW(g_hwnd, GWL_STYLE);
        if (!app.full) {
            MONITORINFO mi = {sizeof(mi)};
            if (GetWindowPlacement(g_hwnd, &g_wpPrev) && GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
                SetWindowLongW(g_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
                SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                    mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                    SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
                app.full = true;
            }
        } else {
            SetWindowLongW(g_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
            SetWindowPlacement(g_hwnd, &g_wpPrev);
            SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            app.full = false;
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

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
        case WM_CLOSE: case WM_DESTROY: app.running = false; PostQuitMessage(0); return 0;
        case WM_SIZE: g_gfx.resizeSurface(LOWORD(lp), HIWORD(lp)); return 0;
        case WM_MOUSEWHEEL: app.panBy(-GET_WHEEL_DELTA_WPARAM(wp) * 2.5f); return 0;
        case WM_SETCURSOR:
            if (LOWORD(lp) == HTCLIENT) { SetCursor(cursorForScene()); return TRUE; } break;
        case WM_MOUSEMOVE: pointer(lp); return 0;
        case WM_MBUTTONDOWN:
            pointer(lp);
            if (app.screen == Map && !app.paused && app.mapModal == NoModal && app.mapZoom > 1.01f) {
                app.mapDragX = app.mx; app.mapDragY = app.my; app.mapGrabbing = true; SetCapture(hwnd);
            } else if (app.screen == Field && app.strategic && !app.paused && !app.worksOpen && !app.drag) {
                app.dragCamX = app.mx; app.dragCamY = app.my; app.grabbing = true; SetCapture(hwnd);
            }
            return 0;
        case WM_MBUTTONUP:
            if (app.grabbing) { pointer(lp); app.grabbing = false; ReleaseCapture(); }
            if (app.mapGrabbing) { pointer(lp); app.mapGrabbing = false; ReleaseCapture(); }
            return 0;
        case WM_CAPTURECHANGED: app.grabbing = app.fieldPanArmed = false; app.mapGrabbing = app.mapPanArmed = false; return 0;
        case WM_LBUTTONDOWN:
            pointer(lp); app.additive = (wp & MK_CONTROL) != 0; SetCapture(hwnd);
            if (app.screen == Map && !app.paused && app.mapModal == NoModal && app.mapZoom > 1.01f &&
                app.my > 92 && !(app.pending() && app.mx > 1005 && app.my > 330) && !(app.mx < 660 && app.my > 760)) {
                app.mapPanArmed = true; app.mapStartX = app.mapDragX = app.mx; app.mapStartY = app.mapDragY = app.my;
            } else if (app.screen == Field && app.strategic && !app.paused && !app.worksOpen &&
                       !app.chosen && app.aimSpell < 0 && app.hoverUnit == 0 && app.my > 76 && app.my < 852 &&
                       !app.onUnitHandle()) {
                app.fieldPanArmed = true; app.panStartX = app.dragCamX = app.mx; app.panStartY = app.dragCamY = app.my;
            } else {
                pressed = true;
            }
            return 0;
        case WM_LBUTTONUP:
            pointer(lp);
            if (app.mapPanArmed) {
                bool dragged = app.mapGrabbing;
                app.mapPanArmed = app.mapGrabbing = false;
                if (!dragged) pressed = true;
            } else if (app.fieldPanArmed) {
                bool dragged = app.grabbing;
                app.fieldPanArmed = app.grabbing = false;
                if (!dragged) pressed = true;
            } else {
                released = true;
            }
            ReleaseCapture();
            return 0;
        case WM_RBUTTONDOWN:
            pointer(lp);
            if (app.screen == Map && !app.paused && app.mapModal == NoModal && app.mapZoom > 1.01f) {
                app.mapDragX = app.mx; app.mapDragY = app.my; app.mapGrabbing = true; SetCapture(hwnd);
            } else if (app.screen == Field && app.strategic && !app.paused && !app.worksOpen && !app.chosen && app.cityMenu < 0 && app.aimSpell < 0) {
                app.dragCamX = app.mx; app.dragCamY = app.my; app.grabbing = true; SetCapture(hwnd);
            } else {
                rightClick = true;
            }
            return 0;
        case WM_RBUTTONUP:
            if (app.grabbing) { pointer(lp); app.grabbing = false; ReleaseCapture(); }
            if (app.mapGrabbing) { pointer(lp); app.mapGrabbing = false; ReleaseCapture(); }
            return 0;
        case WM_KILLFOCUS:
            app.drag = app.grabbing = false;
            std::fill_n(keys, 256, false);
            if (app.screen == Field) app.paused = true; return 0;
        case WM_KEYDOWN:
            if (wp < 256) keys[wp] = true;
            if (!(lp & (1L << 30))) app.key(int(wp)); return 0;
        case WM_KEYUP: if (wp < 256) keys[wp] = false; return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

#ifdef MARCH_TRAILER
#include "../../tools/trailer_v10.hpp"
#endif

    // Silent review reel. Only available inside the non-saving QA mode.
    bool motionCapture(){
        using namespace delta;
        app.strategic=true;app.stage=0;app.mx=app.my=0;
        std::filesystem::create_directory("qa6");
        std::ofstream video("qa6/review.bgr",std::ios::binary);
        std::vector<unsigned char> pixels(1600*900*3);
        auto frame=[&](int steps){
            for(int k=0;k<steps;k++){app.tick(1.f/60);app.warStep(1.f/60,{});}
            g_gfx.beginFrame(1600,900);app.draw();glFinish();
            glPixelStorei(GL_PACK_ALIGNMENT,1);
            glReadPixels(0,0,1600,900,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixels.data());
            video.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
        };
        auto scene=[&](int ci,float zoom,float dx,float dy){
            app.start();app.marching=true;app.war->think[1]=9999;
            app.magnify=app.targetMagnify=zoom;
            app.camX=city[ci].x+dx-800/zoom;app.camY=city[ci].y-dy/zoom;
            app.boundCamera();app.war->updateExploration();
        };
        scene(WestMine,1.93f,-220,485);
        auto &mine=*app.war;mine.t[WestMine].owner=0;mine.spawn(0,minerKind,WestMine);
        for(int n=0;n<210;n++)frame(10);
        scene(Keep,2.1f,0,470);
        auto &def=*app.war;def.spawn(0,2,Keep);def.spawn(0,0,Keep);
        for(int n=0;n<35;n++)frame(3);
        def.spawn(1,0,Keep);
        for(auto &v:def.units.back().men)v.y+=125;
        for(int n=0;n<133;n++)frame(3);
        scene(Pass,2.15f,0,455);
        auto &attack=*app.war;attack.spawn(0,5,Pass);attack.spawn(0,0,Pass);
        for(int n=0;n<490;n++){
            frame(5);
            if(attack.t[Pass].owner==0)break;
        }
        return video.good();
    }

    bool capture() {
        app.strategic = true;
        std::filesystem::create_directory("qa6");
        auto snap = [](string name) {
            g_gfx.beginFrame(1600, 900); app.draw(); glFinish();
            saveFramebufferBMP("qa6/" + name + ".bmp", 1600, 900);
        };
        auto press = [](float x, float y) { app.mx = x; app.my = y; g_gfx.beginFrame(1600, 900); app.draw(); app.click(); };
        app.now = 1; app.mx = 0; app.my = 0; snap("title");
        if (app.screen != Title || app.hasJourney) return false;
        press(1248,791);
        if(app.p.difficulty!=0)return false;
        press(1328,791);if(app.p.difficulty!=1)return false;
        press(405, 380); press(1345, 792); press(1345, 792); press(1345, 792);
        if (app.screen != Field || !app.tutorialRun || !app.war || !app.war->tutorial) return false;
        // 0. Capture interactive Tutorial with new adorable pale-blue-haired demon girl ("绯纱") + click-to-spin/pout!
        app.mx = app.my = 0; snap("tutorial_welcome");
        press(700, 605); // Click "开始手把手教学"
        if (app.tutStep != 1) return false;
        app.wraithSpin = 0; app.wraithPose = 1; // Show cute Pout pose!
        app.mx = app.my = 0; snap("tutorial_step1");
        // Skip tutorial into Silksong Grand Map!
        press(1515, 112);
        if (app.screen != Map || app.tutorialRun) return false;
        // 1. Capture Hollow-Knight/Silksong Overworld Atlas + Hollow-Knight Settings + Music Box + 6-Chapter Story Manga!
        app.mx = app.my = 0; snap("atlas");
        app.openLeaf(Front::Options); app.scene(Title); app.leaf = Front::Options; app.optTab = 0; snap("options_hk");
        app.optTab = 1; snap("options_jukebox");
        app.leaf = Front::Comic; app.comicPage = 0; app.comicAnim = 1.f; app.comicClean = false; snap("comic_ep1");
        app.comicPage = 1; app.comicAnim = 1.f; snap("comic_ep2");
        app.comicPage = 5; app.comicAnim = 1.f; snap("comic_ep6");
        // Capture DLC「全员娘化整合包」live Archive + Camp + Recruit Bar with all 21 real anime girl portraits!
        app.p.moeDlc = true; app.p.cleared = 9;
        app.leaf = Front::Archive; app.scene(Title); app.leaf = Front::Archive; app.entry = 0; snap("archive_moe");
        app.leaf = Front::HomePage; app.scene(Camp); app.page = 0; app.focus = 0; snap("camp_moe");
        app.p.moeDlc = false; app.p.cleared = 0; app.scene(Map);
        press(177,542);if(app.screen!=Briefing)return false;
        app.scene(Map);
        app.p.cleared=1;app.p.best[0]=3;app.p.route[1]=0; snap("fork15");
        press(810,830); if(app.walking!=1)return false;
        app.tick(1.9f);if(app.walking!=-1||app.frontier()!=1)return false;
        app.stage=0;app.p=Profile{};
        // 2. Capture Castle Upgrade & Regional Special Troops circular-dock modals!
        app.mapModal = CastleUpModal; snap("castle_upgrade");
        app.mapModal = RegionalModal; snap("regional_codex");
        app.mapModal = NoModal;
        // 3. Enter Camp then Pre-Stage Story & Fog Intel Briefing!
        press(86,816); if(app.screen!=Camp)return false; snap("camp");
        press(290,154);snap("ranged");
        app.stage=4;app.p.cleared=5;press(762,284);snap("camp_late");
        app.enterBriefing();snap("brief_late");app.stage=2;snap("brief_dragon");
        app.p=Profile{};app.stage=0;app.scene(Camp);press(150,158);
        app.enterBriefing(); if (app.screen != Briefing) return false;
        snap("briefing");

        // 4. Enter battlefield -> TRUE 100% opaque unexplored black storm fog around Keep + 0 starting troops!
        app.start();
        if (app.screen != Field || !app.war || !app.war->units.empty()) return false;
        app.mx = app.my = 0; snap("fog_start");

        // 5. Produce Miner & Swordsman at Keep -> overhead production bar!
        app.warKey('M'); if (!app.war->t[0].queue.empty()) return false; app.alertTime=0;
        float keepSx = (delta::city[delta::Keep].x - app.camX) * app.magnify;
        float keepSy = 78.f + (delta::city[delta::Keep].y - app.camY) * app.magnify;
        press(keepSx, keepSy);
        if(app.cityMenu!=delta::Keep) return false;
        snap("recruit");
        press(app.townPanel.x+app.townPanel.w-267,app.townPanel.y+21);
        if(!app.labOpen)return false;
        snap("lab");press(app.townPanel.x+70,app.townPanel.y+114);
        if(app.war->labs[0].kind!=0)return false;
        for(int j=0;j<120;j++)app.warStep(1.f/60,{});
        snap("studying");app.war->cancelStudy();app.labOpen=false;
        snap("recruit");
        for(int j=0;j<3;++j)press(app.townPanel.x+8+(j+.5f)*(app.townPanel.w-16)/3,app.townPanel.y+80);
        if(app.war->t[0].queue.size()!=3 || app.war->cash[0]!=20) return false;
        for (int i = 0; i < 160; i++) { app.tick(1.f / 60); app.warStep(1.f / 60, {}); }
        app.magnify = app.targetMagnify = 1.25f;
        app.camX = delta::city[delta::Keep].x - 500.f / app.magnify;
        app.camY = delta::city[delta::Keep].y - 340.f / app.magnify;
        app.boundCamera();
        app.mx=app.my=0;snap("produce");app.unpick();

        // 6. Send Miner into fog -> discovers WestMine -> surrounds & digs with pickaxe -> pushes wooden GOLD MINECARTS back to Castle!
        for (int i = 0; i < 60 * 14; i++) { app.tick(1.f / 60); app.warStep(1.f / 60, {}); }
        for (auto &u : app.war->units) if (u.side == 0 && u.k == minerKind) app.war->order(u, delta::WestMine);
        bool snappedDig = false, snappedCart = false;
        for (int i = 0; i < 60 * 55; i++) {
            app.tick(1.f / 60); app.warStep(1.f / 60, {});
            for (auto &u : app.war->units) {
                if (u.side == 0 && u.k == minerKind && !snappedDig && u.mState == delta::MinerDigging && u.mineProg > 0.45f) {
                    snappedDig = true;
                    app.magnify = app.targetMagnify = 1.85f;
                    app.camX = delta::city[delta::WestMine].x - 800.f / app.magnify;
                    app.camY = delta::city[delta::WestMine].y - 387.f / app.magnify;
                    app.boundCamera();
                    snap("miner_dig");
                }
                if (u.side == 0 && u.k == minerKind && !snappedCart && u.shift && std::any_of(u.men.begin(),u.men.end(),[](const auto &v){return v.load && v.legTo>=0&&v.legProgress>.36f;})) {
                    snappedCart = true;
                    app.magnify = app.targetMagnify = 2.0f;
                    app.camX = 530 - 800.f / app.magnify;
                    app.camY = 1080 - 387.f / app.magnify;
                    app.boundCamera();
                    snap("miner_cart");
                }
            }
            if (snappedDig && snappedCart) break;
        }
        if (!snappedDig || !snappedCart) return false;

        // 7. Capture TRUE INDIVIDUAL ROAD DUEL (armies break formation & clash 1v1 on the road between Keep and Grove!)
        app.war->spawn(0, 0, delta::Keep);
        auto &blueSq = app.war->units.back();
        blueSq.road = delta::Grove; blueSq.goal = delta::Grove; blueSq.walk = 0.44f;
        for (auto &man : blueSq.men) { man.x = blueSq.anchorX() + (man.idx % 4 - 1.5f) * 24; man.y = blueSq.anchorY() + (man.idx / 4 - 1.f) * 20; }
        app.war->spawn(1, 0, delta::Grove);
        auto &redSq = app.war->units.back();
        redSq.road = delta::Keep; redSq.goal = delta::Keep; redSq.walk = 0.44f;
        for (auto &man : redSq.men) { man.x = redSq.anchorX() + (man.idx % 4 - 1.5f) * 24; man.y = redSq.anchorY() + (man.idx / 4 - 1.f) * 20; }
        app.war->updateExploration();
        for (int i = 0; i < 210; i++) {
            app.tick(1.f / 60); app.warStep(1.f / 60, {});
        }
        app.magnify = app.targetMagnify = 2.05f;
        float duelX = (delta::city[delta::Keep].x + delta::city[delta::Grove].x) * 0.5f;
        float duelY = (delta::city[delta::Keep].y + delta::city[delta::Grove].y) * 0.5f;
        app.camX = duelX - 800.f / app.magnify;
        app.camY = duelY - 387.f / app.magnify;
        app.boundCamera();
        snap("road_duel");

        // 8. Capture V14 AAA SCULPTED FROSTED-GLASS COMBAT PAUSE SANCTUARY!
        // First render live zoomed battlefield so captureFrostedBackdrop() blurs the real live scene!
        app.paused = false;
        g_gfx.beginFrame(1600, 900); app.draw(); glFinish();
        g_gfx.captureFrostedBackdrop();
        app.paused = true; app.menuClock = 1.6f; app.mx = 800; app.my = 365;
        snap("pause_v14");
        app.paused = false; g_gfx.invalidateFrostedBackdrop();

        // 9. Capture CARD-STACKED CIRCULAR BLUE LIQUID-LEVEL GARRISON MEDALLIONS + VETERAN GOLDEN CHAMPION STARS!
        app.war->units.clear();
        app.war->spawn(0, 0, delta::Keep);
        app.war->spawn(0, 2, delta::Keep);
        app.war->spawn(0, minerKind, delta::Keep);
        // Promote squad 0 to Golden Champion (黄金士兵 ★★★), squad 1 to Elite (精锐 ★★)!
        app.war->grantExp(app.war->units[0], 210);
        app.war->grantExp(app.war->units[1], 110);
        for (int idx = 0; idx < 4; ++idx) app.war->units[0].men[idx].hp = 0;
        for (int idx = 0; idx < 7; ++idx) app.war->units[1].men[idx].hp = 0;
        for (auto &u : app.war->units) app.war->syncSquadHp(u);
        for (int i = 0; i < 30; ++i) { app.tick(1.f / 60); app.warStep(1.f / 60, {}); }
        app.magnify = app.targetMagnify = 1.45f;
        app.camX = delta::city[delta::Keep].x - 800.f / app.magnify;
        app.camY = delta::city[delta::Keep].y - 387.f / app.magnify;
        app.boundCamera();
        app.mx = app.my = 0;
        snap("garrison_liquid");
        float gx=(delta::city[0].x-app.camX)*app.magnify;
        float gy=78+(delta::city[0].y-app.camY)*app.magnify;
        press(gx,gy+40*app.magnify);
        if(app.chosen!=app.war->units[1].id)return false;
        app.release();snap("individual");
        press(app.memberPanel.x+16+34*3+15,app.memberPanel.y+86+30+13);
        if(app.member!=11)return false;
        snap("member");
        app.p.moeDlc = true;
        snap("mandarin_panel");
        for (int i = 0; i < 3; ++i) {
            press(app.memberPanel.x+350+i*76.f, app.memberPanel.y+162);
            if (app.alert != dispatchLine(2, static_cast<VoiceOrder>(i))) return false;
        }
        app.alertTime = 0;
        app.p.moeDlc = false;
        app.unpick();
        app.war->cash[0]=300;
        app.war->spawn(0,0,delta::Keep);
        press(gx,gy-48);snap("full");
        press(app.townPanel.x+app.townPanel.w-180,app.townPanel.y+20);
        if(!app.retrainId)return false;
        snap("reclass");
        press(app.townPanel.x+76,app.townPanel.y+72);
        if(app.war->units[2].k!=0 || app.war->size(0)!=4 || app.war->cash[0]!=300-delta::Match::reclassCost(0))return false;
        app.unpick();app.focusCamera(Front::MIN_ZOOM);
        float flag1x = (delta::city[0].x - 24.f * std::clamp(1.f/std::sqrt(app.magnify),0.78f,1.38f) - app.camX) * app.magnify;
        float flag1y = 78.f + (delta::city[0].y + 38.f - app.camY) * app.magnify;
        press(flag1x, flag1y);
        if(!app.chosen || !app.drag)return false;
        app.mx=1172;app.my=300;
        snap("drag_fog");
        app.release();
        if(!app.war->units[1].freeMove && !app.war->units[0].freeMove)return false;
        // Reissue a town order to the same off-road squad as in the crash reports.
        app.p.moeDlc = app.war->profile.moeDlc = true;
        auto &dragged = app.war->units[app.war->units[1].freeMove ? 1 : 0];
        app.pick(dragged.id);
        app.sendOrder(delta::Keep);
        if (dragged.goal != delta::Keep || app.war->moeBubbles.empty()) return false;
        for (int j = 0; j < 30; ++j) app.warStep(1.f/60, {});
        snap("mandarin_return");
        app.p.moeDlc = false;
        app.unpick();
        app.stage=2;app.start();app.war->t[delta::Grove].owner=0;app.war->updateExploration();
        auto pos=app.war->bridges[2].center;
        float bx=(pos.x-app.camX)*app.magnify,by=78+(pos.y-app.camY)*app.magnify;
        press(bx,by);
        if(app.bridgeMenu!=2)return false;
        snap("bridge");press(bx-65,by+135);
        if(app.war->bridges[2].work<=0)return false;
        app.war->economy(6*delta::tempo);snap("broken");
        app.war->economy(19*delta::tempo);
        press(bx-65,by+135);if(app.war->bridges[2].work<=0)return false;
        snap("repairs");app.war->economy(15*delta::tempo);
        if(!app.war->bridges[2].intact)return false;
        app.unpick();
        app.stage=0;app.start();

        // 10. Capture V14 ULTRA-CLEAN FLOATING FROSTED-GLASS CASTLE UI (Plains Keep + Riverbank WaterMill!)
        app.war->t[delta::Keep].level = 25;
        app.war->cash[0] = 600;
        app.war->buildAnnex(delta::Keep, -1, delta::PoultryFarm, 0);
        app.war->t[delta::Ford].owner = 0; app.war->t[delta::Ford].level = 10;
        app.war->buildAnnex(delta::Ford, -1, delta::WaterMill, 0);
        g_gfx.beginFrame(1600, 900); app.draw(); glFinish();
        g_gfx.captureFrostedBackdrop();
        app.inspect = delta::Keep; app.worksOpen = true;
        snap("works_clean_v14");
        app.inspect = delta::Ford;
        snap("works_river_v14");
        app.worksOpen = false; g_gfx.invalidateFrostedBackdrop();

        // 11. Capture Siege Torches/Hammers + Crystal Tower + Golden Veteran + Fire Dragon BOSS + Siege Engine!
        app.stage = 2; app.start();
        app.war->t[delta::Grove].owner = 0; app.war->t[delta::Grove].level = 10;
        app.war->build(delta::Grove, 0, delta::CrystalTower);
        app.war->t[delta::CrownHub].owner = 1; app.war->t[delta::CrownHub].level = 15;
        app.war->t[delta::CrownHub].wall = 600;
        app.war->spawn(0, 0, delta::CrownHub);
        app.war->grantExp(app.war->units.back(), 220); // Radiant Golden Champion besieging with torches/hammers!
        app.war->spawn(0, siegeCartKind, delta::CrownHub);
        app.war->spawnFireDragon();
        for (auto &u : app.war->units) if (u.k == dragonKind) {
            for (auto &man : u.men) { man.x += 195.f; man.y -= 10.f; man.swing = 0.25f; }
        }
        app.war->updateExploration();
        for (int i = 0; i < 45; ++i) { app.tick(1.f / 60); app.warStep(1.f / 60, {}); }
        app.magnify = app.targetMagnify = 1.25f;
        app.camX = delta::city[delta::CrownHub].x + 40.f - 800.f / app.magnify;
        app.camY = delta::city[delta::CrownHub].y - 387.f / app.magnify;
        app.boundCamera();
        snap("siege_dragon");
        // Run a full siege against a neutral fort (Grove on compact Stage 0), photographing real damage transitions.
        app.stage = 0; app.start(); app.marching = true;
        auto &fort = *app.war; fort.think[1] = 9999;
        int place = delta::Grove;
        fort.spawn(0,5,place);fort.spawn(0,0,place);
        app.magnify=app.targetMagnify=2.1f;
        app.camX=delta::city[place].x-800/app.magnify;
        app.camY=delta::city[place].y-485/app.magnify;
        app.boundCamera();app.mx=app.my=0;
        int last=-1;bool done=false;
        for(int j=0;j<90*60;j++){
            app.warStep(1.f/60,{});
            auto &c=fort.t[place];int stage=fort.damageStage(place);
            if(stage>last && (stage>0||c.impacts>0)){
                snap("wall"+to_string(stage));last=stage;
            }
            if(c.rebuilding&&c.rebuildProg>.3f){snap("works17");done=true;break;}
        }
        if(last!=4||!done)return false;
        app.start();app.marching=true;
        auto &guard=*app.war;guard.think[1]=9999;
        guard.spawn(0,2,delta::Keep);guard.spawn(0,0,delta::Keep);
        app.magnify=app.targetMagnify=2.1f;
        app.camX=0;app.camY=delta::city[0].y-485/app.magnify;
        app.boundCamera();
        for(int j=0;j<75;j++)app.warStep(1.f/60,{});
        snap("wall_watch");
        guard.spawn(1,0,delta::Keep);
        for(auto &v:guard.units.back().men)v.y+=60;
        for(int j=0;j<300;j++){
            app.warStep(1.f/60,{});
            if(j>120&&!guard.projectiles.empty())break;
        }
        snap("wall_guard");
        // Capture new Middle-earth stage sceneries + Finale Tearful Sacrifice Report!
        app.stage = 3; app.start(); app.mx = app.my = 0; snap("scene_moria");
        app.stage = 5; app.start(); app.mx = app.my = 0; snap("scene_helmsdeep");
        app.stage = 8; app.start(); app.mx = app.my = 0; snap("scene_mordor");
        app.b->result = 1; app.finish(); app.mx = app.my = 0; snap("finale_sacrifice");
        app.stage = 0;
        return true;
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int) {
    SetProcessDPIAware();
    wchar_t exePathW[MAX_PATH]; GetModuleFileNameW(nullptr, exePathW, MAX_PATH);
#ifndef MARCH_TRAILER
    SetCurrentDirectoryW(std::filesystem::path(exePathW).parent_path().c_str());
#endif
    bool qaMode = std::string(lpCmdLine ? lpCmdLine : "").find("--qa-capture") != string::npos;
    app.testing = qaMode;
    app.fullscreen = toggleFullscreen;
    app.sound = [](string name) { audio.playSfx(name, .65f); };

    WNDCLASSW wc{};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"CrownMarchWindow";
    RegisterClassW(&wc);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    float fit = std::min({1.0f, (workArea.right - workArea.left - 32) / float(g_winW),
                          (workArea.bottom - workArea.top - 64) / float(g_winH)});
    if (qaMode || fit <= 0) fit = 1;
    RECT wr = {0, 0, LONG(g_winW * fit), LONG(g_winH * fit)};
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"绯冕  ·  Scarlet Crown",
        WS_OVERLAPPEDWINDOW | (qaMode ? 0 : WS_VISIBLE), CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top, nullptr, nullptr, hInst, nullptr);

    if (!g_hwnd) return 1;
    bool missing = false;
    for (auto file : {L"atlas", L"atlas_silksong", L"green", L"mine", L"snow", L"company10", L"crowns10", L"embers10", L"helmets10",
                      L"legends10", L"outposts10", L"ruins10", L"seasons10", L"valley10", L"works10",
                      L"wonder15", L"factions11", L"subruin11", L"chapters13", L"ui_emblems13", L"castle_tiers13",
                      L"pause_frame14", L"pause_plates14", L"terrain_annex14",
                      L"guide_wraith", L"guide_pose0", L"guide_pose1", L"guide_pose2", L"guide_pose3", L"moria_field", L"mordor_field", L"company_moe"}) {
        auto path = std::wstring(L"assets/art/command/") + file + L".png";
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) missing = true;
    }
    for (auto file : {L"cg/title_bg.png", L"cg/cg_ending_2.png", L"cg/cg_ending_4.png", L"ui/app_icon_emblem.png",
                      L"cg/comic_happy1.png", L"cg/comic_happy2.png", L"cg/comic_happy3.png",
                      L"cg/comic_happy4.png", L"cg/comic_happy5.png", L"cg/comic_happy6.png"}) {
        if (GetFileAttributesW((std::wstring(L"assets/art/") + file).c_str()) == INVALID_FILE_ATTRIBUTES) missing = true;
    }
    if (missing) {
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
        MessageBoxW(g_hwnd, L"无法初始化 OpenGL，请检查显卡驱动。", L"绯冕", MB_ICONERROR);
        return 1;
    }

    typedef BOOL(WINAPI* PFNWGLSWAPINTERVALEXTPROC)(int);
    auto wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    if (wglSwapIntervalEXT) wglSwapIntervalEXT(1);

    g_gfx.boldUI = false;
    g_gfx.init("assets/art");
    bool success = true;
#ifdef MARCH_TRAILER
    if (qaMode) success = trailer();
#else
    if (qaMode) {
        if (string(lpCmdLine).find("--load-profile") != string::npos) {
            app.load();
            std::filesystem::create_directory("qa6");
            g_gfx.beginFrame(1600, 900); app.draw(); glFinish();
            saveFramebufferBMP("qa6/title_saved.bmp", 1600, 900);
            app.key(VK_RETURN);
            if (app.screen != Map) return 2;
            g_gfx.beginFrame(1600, 900); app.draw(); glFinish();
            saveFramebufferBMP("qa6/continue.bmp", 1600, 900);
            std::ofstream check("qa6/roundtrip.dat");
            app.p.write(check); check.close(); success = !app.saveError && bool(check);
        } else if(string(lpCmdLine).find("--motion")!=string::npos)success=motionCapture();
        else success = capture();
    }
#endif
    else {
        app.load(); audio.init("assets/audio");
        using Clock = std::chrono::steady_clock;
        auto last = Clock::now();
        float lag = 0;
        while (app.running) {
            released = pressed = rightClick = false;
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_QUIT) app.running = false;
                TranslateMessage(&msg); DispatchMessageW(&msg);
                if (released || pressed || rightClick) break;
            }
            if (!app.running) break;
            if (IsIconic(g_hwnd)) {
                MsgWaitForMultipleObjectsEx(0, nullptr, 500, QS_ALLINPUT, MWMO_INPUTAVAILABLE); last = Clock::now(); continue;
            }
            auto now = Clock::now();
            float dt = std::min(.12f, std::chrono::duration<float>(now - last).count()); last = now;
            app.alertTime -= dt;
            bool panWithWASD = (app.screen == Map) || (app.screen == Field && app.strategic && (!app.war || app.war->leader == 0));
            int panX = (keys[VK_RIGHT] || (panWithWASD && keys['D']) ? 1 : 0) - (keys[VK_LEFT] || (panWithWASD && keys['A']) ? 1 : 0);
            int panY = (keys[VK_DOWN]  || (panWithWASD && keys['S']) ? 1 : 0) - (keys[VK_UP]   || (panWithWASD && keys['W']) ? 1 : 0);
            app.tick(dt, keys[VK_RIGHT] - keys[VK_LEFT]);
            app.cameraMotion(panX, panY, dt);
            app.mapPanMotion(panX, panY, dt);
            audio.setVolumes(app.p.volume * .1f, .52f, .82f, app.p.volume == 0);
            if (!app.p.moeDlc) audio.stopVoice();
            audio.playBgm(app.track());
            if (app.screen == Field && !app.paused && app.town < 0) {
                Keys input{keys['D'] - keys['A'], keys['S'] - keys['W'], keys['J'], keys['K'], keys['L'], keys[VK_SHIFT]};
                static constexpr float spds[] = {0.5f, 1.0f, 1.5f, 2.0f};
                float mult = app.strategic ? spds[std::clamp(app.speed, 0, 3)] : float(std::max(1, app.speed));
                lag += dt * mult;
                while (lag >= 1.f / 60) {
                    auto &m = *app.b;
                    if (app.strategic) {
                        app.warStep(1.f / 60, input);
                        for (size_t i = 0; i < app.spatialCues.size(); ++i) {
                            auto &c = app.spatialCues[i];
                            bool dup = false;
                            for (size_t j = 0; j < i; ++j) if (app.spatialCues[j].name == c.name) { dup = true; break; }
                            if (dup) continue;
                            float sx = (c.x - app.camX) * app.magnify;
                            float sy = 78.f + (c.y - app.camY) * app.magnify;
                            float pan = std::clamp((sx - 800.f) / 800.f, -0.82f, 0.82f);
                            float offX = std::max(0.f, std::max(-sx, sx - 1600.f));
                            float offY = std::max(0.f, std::max(78.f - sy, sy - 852.f));
                            float offDist = range(offX, offY);
                            float falloff = 1.f / (1.f + offDist / 420.f);
                            float zoomBoost = std::clamp(0.45f + 0.30f * app.magnify, 0.50f, 1.0f);
                            if (c.name.starts_with("moe_") && !app.p.moeDlc) continue;
                            if (c.name.starts_with("moe_move_") || c.name.starts_with("moe_attack_") || c.name.starts_with("moe_mine_"))
                                audio.playSfxAt(c.name, pan * .35f, .85f);
                            else audio.playSfxAt(c.name, pan, c.gain * falloff * zoomBoost, 0.08f);
                        }
                    } else {
                        for (size_t i = 0; i < m.sounds.size(); ++i) {
                            auto &s = m.sounds[i];
                            if (std::find(m.sounds.begin(), m.sounds.begin() + i, s) == m.sounds.begin() + i)
                                audio.playSfx(s, s == "horn_battle" ? .55f : .29f);
                        }
                        m.step(1.f / 60, input);
                    }
                    lag -= 1.f / 60;
                    if (m.result) { app.finish(); lag = 0; break; }
                }
            }
            g_gfx.beginFrame(1600, 900);
            app.roadModifier=keys[VK_CONTROL];
            app.draw();
            if (pressed) { app.click(); app.additive = false; }
            POINT pt{}; GetCursorPos(&pt);
            if (WindowFromPoint(pt) == g_hwnd && ScreenToClient(g_hwnd, &pt)) {
                RECT client{}; GetClientRect(g_hwnd, &client);
                if (PtInRect(&client, pt)) SetCursor(cursorForScene());
            }
            if (released) app.release();
            if (rightClick) app.right();
            SwapBuffers(g_hdc);
            if (!wglSwapIntervalEXT) {
                auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - now).count();
                if (ms < 16) Sleep(DWORD(16 - ms));
            }
        }
        audio.shutdown();
    }
    g_gfx.shutdown(); wglMakeCurrent(nullptr, nullptr); wglDeleteContext(g_hrc);
    ReleaseDC(g_hwnd, g_hdc); DestroyWindow(g_hwnd); return success ? 0 : 2;
}











