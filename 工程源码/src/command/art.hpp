#pragma once
#include "battle.hpp"
#include "../gl_text_art.hpp"
namespace march {
using crown::GfxRenderer;
using crown::Rect;
using C = crown::Color4;
constexpr C rgb(unsigned v, float alpha = 1) {
    return {((v >> 16) & 255) / 255.f, ((v >> 8) & 255) / 255.f, (v & 255) / 255.f, alpha};
}
// Refined Hollow-Obsidian & Royal Gold Palette (matching V4 title & UI aesthetic)
constexpr C ink    = rgb(0x090e18),
            mid    = rgb(0x131d2d),
            paper  = rgb(0xf0eadc),
            gold   = rgb(0xe8c46d),
            edge   = rgb(0x4b5c73),
            blue   = rgb(0x4dc8ff),
            red    = rgb(0xf06154),
            mint   = rgb(0x52de9b),
            muted  = rgb(0x9aa8ba),
            violet = rgb(0xc394ff);

inline C fade(C c, float a) { c.a *= a; return c; }
inline C shade(C c, float k) { return {std::min(1.f, c.r * k), std::min(1.f, c.g * k), std::min(1.f, c.b * k), c.a}; }
struct Pt { float x, y; };

inline void factionPalette(int side, C &team, C &light, C &dark, C &trim) {
    switch (side) {
    case 0: team = rgb(0x1b79d6); light = rgb(0x7be0ff); dark = rgb(0x103c6c); trim = rgb(0xf0c965); break;
    case 1: team = rgb(0xcf3834); light = rgb(0xff9b7a); dark = rgb(0x5e161b); trim = rgb(0xe8a84a); break;
    case 2: team = rgb(0x23a05d); light = rgb(0x88f2b4); dark = rgb(0x12472b); trim = rgb(0xd9c278); break;
    case 3: team = rgb(0x8546cf); light = rgb(0xd4a8ff); dark = rgb(0x3a1c63); trim = rgb(0xebca70); break;
    default: team = rgb(0x6e7885); light = rgb(0xb8c2ce); dark = rgb(0x323944); trim = rgb(0xc8bfa8); break;
    }
}

struct Artboard {
    GfxRenderer &g;
    float now = 0, mx = 0, my = 0;
    bool moeMode = false;

    void push(float x, float y, float s = 1, float angle = 0, float mirror = 1) {
        glPushMatrix();
        glTranslatef(x, y, 0);
        glScalef(s * mirror, s, 1);
        if (angle) glRotatef(angle, 0, 0, 1);
    }
    void pop() { glPopMatrix(); }
    void poly(C c, std::initializer_list<Pt> pts) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_TRIANGLE_FAN);
        for (auto p : pts) glVertex2f(p.x, p.y);
        glEnd();
    }
    void box(float x, float y, float w, float h, C c) { g.fillRect(x, y, w, h, c); }
    void oval(float x, float y, float w, float h, C c) { g.fillCircle(x, y, w, h, c, 20); }
    void ring(float x, float y, float w, float h, C c, float thick = 2) { g.drawCircleOutline(x, y, w, h, c, thick, 48); }
    void line(float x, float y, float X, float Y, C c, float w = 3) {
        float len = std::max(.01f, range(X - x, Y - y)), a = (Y - y) * w * .5f / len, b = (X - x) * w * .5f / len;
        poly(c, {{x - a, y + b}, {x + a, y - b}, {X + a, Y - b}, {X - a, Y + b}});
    }
    void tile(Rect r, C c, float a = 6) {
        float x = r.x, y = r.y, X = x + r.w, Y = y + r.h;
        a = std::clamp(a, 0.f, std::min(r.w, r.h) * .5f);
        poly(c, {{x + a, y}, {X - a, y}, {X, y + a}, {X, Y - a}, {X - a, Y}, {x + a, Y}, {x, Y - a}, {x, y + a}});
    }
    Rect inset(Rect r, float n) { return {r.x + n, r.y + n, r.w - n * 2, r.h - n * 2}; }
    void gradient(Rect r, C a, C b, float cut) {
        float x = r.x, y = r.y, X = x + r.w, Y = y + r.h;
        cut = std::clamp(cut, 0.f, std::min(r.w, r.h) * .5f);
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_TRIANGLE_STRIP);
        auto row = [&](float h, float m) {
            float t = h / std::max(1.f, r.h);
            glColor4f(std::lerp(a.r, b.r, t), std::lerp(a.g, b.g, t), std::lerp(a.b, b.b, t), std::lerp(a.a, b.a, t));
            glVertex2f(x + m, y + h);
            glVertex2f(X - m, y + h);
        };
        row(0, cut); row(cut, 0); row(r.h - cut, 0); row(r.h, cut);
        glEnd();
    }

    // Refined V4 Hollow-Obsidian panel with delicate double hairlines & filigree corners
    void plate(Rect r, C fill = mid, C trim = edge, float radius = 6) {
        bool large = r.h >= 190 && r.w >= 260;
        C dark = rgb(0x04070e, 0.88f);
        if (large) {
            g.fillRect(r.x - 4, r.y - 3, r.w + 8, r.h + 8, fade(dark, 0.42f));
            C topFill{fill.r * 0.65f + 0.02f, fill.g * 0.65f + 0.025f, fill.b * 0.70f + 0.035f, std::max(0.92f, fill.a)};
            C botFill{topFill.r * 0.68f, topFill.g * 0.68f, topFill.b * 0.76f, topFill.a};
            g.fillGradV(r.x, r.y, r.w, r.h, topFill, botFill);
            g.drawRectOutline(r.x, r.y, r.w, r.h, fade(trim, 0.82f), 1.2f);
            g.drawRectOutline(r.x + 4, r.y + 4, r.w - 8, r.h - 8, fade(trim, 0.28f), 1.0f);
            float cLen = 12.f;
            C bright = shade(trim, 1.18f);
            g.drawLine(r.x, r.y, r.x + cLen, r.y, bright, 1.6f);
            g.drawLine(r.x, r.y, r.x, r.y + cLen, bright, 1.6f);
            g.drawLine(r.x + r.w - cLen, r.y, r.x + r.w, r.y, bright, 1.6f);
            g.drawLine(r.x + r.w, r.y, r.x + r.w, r.y + cLen, bright, 1.6f);
            g.drawLine(r.x, r.y + r.h, r.x + cLen, r.y + r.h, bright, 1.6f);
            g.drawLine(r.x, r.y + r.h - cLen, r.x, r.y + r.h, bright, 1.6f);
            g.drawLine(r.x + r.w - cLen, r.y + r.h, r.x + r.w, r.y + r.h, bright, 1.6f);
            g.drawLine(r.x + r.w, r.y + r.h - cLen, r.x + r.w, r.y + r.h, bright, 1.6f);
            g.drawDiamond(r.x + r.w * .5f, r.y, 4.f, ink, bright, 1.2f);
            g.drawDiamond(r.x + r.w * .5f, r.y + r.h, 4.f, ink, bright, 1.2f);
        } else {
            float cut = std::min(radius, 5.f);
            tile({r.x - 1, r.y + 1, r.w + 2, r.h + 2}, fade(dark, 0.65f), cut + 1);
            gradient(r, fade(shade(trim, 1.12f), 0.85f), fade(shade(trim, 0.65f), 0.85f), cut);
            C innerTop{fill.r * 0.78f + 0.015f, fill.g * 0.78f + 0.02f, fill.b * 0.82f + 0.028f, std::max(0.90f, fill.a)};
            C innerBot{innerTop.r * 0.72f, innerTop.g * 0.72f, innerTop.b * 0.80f, innerTop.a};
            gradient(inset(r, 1.5f), innerTop, innerBot, std::max(0.f, cut - 1));
            box(r.x + cut + 2, r.y + 1.5f, std::max(0.f, r.w - 2 * cut - 4), 1.f, fade(paper, 0.14f));
        }
    }

    bool sprite(const string &file, Rect r, Rect uv, C tint = rgb(0xffffff), float cut = 0) {
        auto t = g.getTexture("command/" + file + ".png");
        if (!t.id) return false;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, t.id);
        glColor4f(tint.r, tint.g, tint.b, tint.a);
        glBegin(GL_TRIANGLE_STRIP);
        auto row = [&](float h, float m) {
            float v = uv.y + h / r.h * uv.h, du = m / r.w * uv.w;
            glTexCoord2f(uv.x + du, v); glVertex2f(r.x + m, r.y + h);
            glTexCoord2f(uv.x + uv.w - du, v); glVertex2f(r.x + r.w - m, r.y + h);
        };
        row(0, cut); if (cut > 0) { row(cut, 0); row(r.h - cut, 0); } row(r.h, cut);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        return true;
    }

    void uiEmblem(int idx, Rect r, C tint = rgb(0xffffff)) {
        int col = idx % 4, row = idx / 4;
        Rect uv{col * 0.25f + 0.008f, row * 0.50f + 0.015f, 0.234f, 0.470f};
        if (!sprite("ui_emblems13", r, uv, tint)) {
            mark(idx == 0 ? 0 : idx == 1 ? 31 : idx == 2 ? 49 : idx == 3 ? 34 : idx == 4 ? 7 : idx == 5 ? 14 : idx == 6 ? 5 : 20,
                 r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.78f, gold, ink);
        }
    }

    // 8 Bespoke Terrain-Specific Annex & Faction Crest Icons (terrain_annex14.png: 4x2 grid)
    // 0:养鸡场 1:水力磨坊 2:炮弹工坊 3:采石场 | 4:练兵马厩 5:青帆王庭徽章 6:敌军徽章 7:粮草补给
    void terrainIcon(int idx, Rect r, C tint = rgb(0xffffff)) {
        int col = idx % 4, row = idx / 4;
        Rect uv{col * 0.25f + 0.008f, row * 0.50f + 0.015f, 0.234f, 0.470f};
        if (!sprite("terrain_annex14", r, uv, tint)) {
            mark(idx == 5 ? 31 : idx == 6 ? 0 : 14, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.78f, gold, ink);
        }
    }

    // Bespoke Hand-Painted AAA Sculpted Gothic Sanctuary Frame & 3 Forged-Metal Button Plates!
    bool pauseFrameArt(Rect r, C tint = rgb(0xffffff)) {
        return sprite("pause_frame14", r, {0.11f, 0.02f, 0.78f, 0.96f}, tint);
    }
    bool pausePlateArt(int row, Rect r, C tint = rgb(0xffffff)) {
        float y0 = (row == 0) ? 0.04f : (row == 1) ? 0.355f : 0.675f;
        return sprite("pause_plates14", r, {0.03f, y0, 0.94f, 0.285f}, tint);
    }

    void castleTierArt(int cellIdx, Rect r, C tint = rgb(0xffffff)) {
        int col = cellIdx % 3, row = cellIdx / 3;
        Rect uv{col / 3.f + 0.008f, row * 0.50f + 0.012f, 1.f / 3.f - 0.016f, 0.476f};
        sprite("castle_tiers13", r, uv, tint);
    }

    // Bespoke Ancient Sun-Clockwork Wonder Temple (left half of wonder15.png) & Wonder Sun-Paladin Crest (right half!)
    bool wonderTempleArt(Rect r, C tint = rgb(0xffffff)) {
        return sprite("wonder15", r, {0.03f, 0.12f, 0.44f, 0.78f}, tint);
    }
    bool wonderCrestArt(Rect r, C tint = rgb(0xffffff)) {
        return sprite("wonder15", r, {0.53f, 0.12f, 0.43f, 0.76f}, tint);
    }
    // Cheongsam / Gothic-Lace Demon-Wraith Guide ("绯纱") multi-pose portrait helper!
    bool guidePoseArt(int pose, Rect r, C tint = rgb(0xffffff), Rect uv = {0.f, 0.f, 1.f, 1.f}) {
        int p = std::clamp(pose, 0, 3);
        if (sprite("guide_pose" + to_string(p), r, uv, tint)) return true;
        return sprite("guide_wraith", r, uv, tint);
    }
    bool guideWraithArt(Rect r, C tint = rgb(0xffffff), Rect uv = {0.f, 0.f, 1.f, 1.f}) {
        return guidePoseArt(0, r, tint, uv);
    }

    void moePalette(int k, C &hair, C &eye, C &ribbon) const {
        static constexpr unsigned hHex[21] = {
            0xffd47a, 0xdfe9f5, 0xffa6c2, 0xb8e0ff,
            0xfff0d4, 0xff9b78, 0x2f2842, 0xc7a2ff,
            0xe8d0a8, 0xf2b5d4, 0xff6e7f, 0xffdf78,
            0xa8ecff, 0x8fa6c9, 0xfff3c8, 0xff6b57,
            0xbfd8ff, 0xffca7a, 0xff5a42, 0xffb3c8, 0xfff0b2
        };
        static constexpr unsigned eHex[21] = {
            0x3c9eff, 0xe8b048, 0xe84878, 0x45c8ff,
            0x4cd99c, 0xff6b38, 0xff66a3, 0xa864ff,
            0x58c978, 0x9c64ff, 0xe82c48, 0xff80a8,
            0x40d4ff, 0xe84862, 0x4ec8ff, 0xff3b3b,
            0xe82c58, 0xe87a24, 0xffd040, 0xe85a88, 0x52d4ff
        };
        static constexpr unsigned rHex[21] = {
            0xff6b8b, 0x6ec8ff, 0xff4d7a, 0xf0c965,
            0x72e6b0, 0xffc857, 0xff6ba0, 0xffd870,
            0xff94b4, 0x9ce8ff, 0xffd166, 0xff7096,
            0xffffff, 0xff5c77, 0xf2c95e, 0xfff0d4,
            0xe8385c, 0xff7088, 0xffc84a, 0xffd166, 0xff9ec4
        };
        int idx = std::clamp(k, 0, 20);
        hair = rgb(hHex[idx]); eye = rgb(eHex[idx]); ribbon = rgb(rHex[idx]);
    }

    // Real 21-Character Official Anime Girl Portrait Atlas (`company_moe.png`, 7x3 grid) used when DLC「全员娘化整合包」is ON!
    void moePortrait(int k, Rect r, bool locked = false) {
        int idx = std::clamp(k, 0, 20);
        C hair, eye, ribbon;
        moePalette(idx, hair, eye, ribbon);
        C bd = locked ? edge : (idx == wonderKind || idx == minerKind ? gold : ribbon);
        plate(r, locked ? rgb(0x10141c) : rgb(0x151122), bd, 5);
        int col = idx % 7, row = idx / 7;
        Rect uv{col / 7.f + 0.002f, row / 3.f + 0.004f, 1.f / 7.f - 0.004f, 1.f / 3.f - 0.008f};
        C tint = locked ? rgb(0x707d92) : rgb(0xffffff);
        if (!sprite("company_moe", inset(r, 2.f), uv, tint, 4.f)) {
            badge(emblem(idx), r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.8f, ribbon);
        }
        // Subtle Hollow Knight inner frame + corner class emblem badge so unit class stays 100% readable at a glance!
        g.drawRectOutline(r.x + 2, r.y + 2, r.w - 4, r.h - 4, fade(bd, locked ? 0.35f : 0.78f), 1.1f);
        if (r.w >= 46.f) {
            float bs = std::min(20.f, r.w * 0.27f);
            float bx = r.x + r.w - bs * 0.65f, by = r.y + r.h - bs * 0.65f;
            oval(bx, by, bs * 0.64f, bs * 0.64f, rgb(0x090d18, 0.90f));
            ring(bx, by, bs * 0.64f, bs * 0.64f, locked ? edge : gold, 1.1f);
            mark(emblem(idx), bx, by, bs * 0.92f, locked ? muted : gold, ink);
        }
    }

    void face(int k, Rect r, bool locked = false) {
        if (moeMode) { moePortrait(k, r, locked); return; }
        if (k == minerKind) {
            plate(r, rgb(0x282115), locked ? edge : gold, 5);
            if (!sprite("works10", {r.x + r.w * .08f, r.y + r.h * .08f, r.w * .84f, r.h * .84f},
                        {.524f, .538f, .45f, .42f}, locked ? rgb(0x7996af) : rgb(0xffffff)))
                badge(48, r.x + r.w * .5f, r.y + r.h * .5f, r.w * .8f, gold);
            return;
        }
        if (k == siegeCartKind) {
            plate(r, rgb(0x1f1912), locked ? edge : gold, 5);
            uiEmblem(6, inset(r, 3.f), locked ? rgb(0x7996af) : rgb(0xffffff));
            return;
        }
        if (k == dragonKind) {
            plate(r, rgb(0x2a120d), red, 5);
            uiEmblem(7, inset(r, 3.f), rgb(0xffffff));
            return;
        }
        if (k == wonderKind) {
            plate(r, rgb(0x2b220f), locked ? edge : gold, 5);
            if (!wonderCrestArt(inset(r, 2.f), locked ? rgb(0x7996af) : rgb(0xffffff)))
                badge(31, r.x + r.w * .5f, r.y + r.h * .5f, r.w * .8f, gold);
            return;
        }
        Rect uv{(k % 4) * .25f + .003f, (k / 4) * .25f + .003f, .244f, .244f};
        if (k >= 16 || !sprite("company10", r, uv, locked ? rgb(0x7996af) : rgb(0xffffff), 5)) {
            badge(emblem(k), r.x + r.w * .5f, r.y + r.h * .5f, r.w, blue);
        }
    }

    void chapterArt(int chapterId, Rect r) {
        int id = std::clamp(chapterId, 0, 8);
        int col = id % 3, row = id / 3;
        Rect uv{col / 3.f + 0.004f, row / 3.f + 0.006f, 1.f / 3.f - 0.008f, 1.f / 3.f - 0.012f};
        if (sprite("chapters13", r, uv, rgb(0xffffff), 6)) return;
        int zone = id / 3;
        Rect uvOld{.003f, zone / 3.f + .012f, .994f, .309f};
        if (!sprite("legends10", r, uvOld, rgb(0xffffff), 6))
            g.drawTextureCover(g.getTexture(string("command/") + (zone == 0 ? "green" : zone == 1 ? "mine" : "snow") + ".png"), r.x, r.y, r.w, r.h);
    }

    void seal(int icon, float x, float y, float rad, C a = gold) {
        oval(x, y + 2, rad + 2, rad + 2, rgb(0x040812, 0.85f));
        oval(x, y, rad + 1, rad + 1, shade(a, .65f));
        oval(x, y, rad - 0.5f, rad - 0.5f, a);
        oval(x, y, rad - 2.2f, rad - 2.2f, ink);
        oval(x, y, rad - 3.8f, rad - 3.8f, rgb(0x142236));
        ring(x, y, rad - 5.5f, rad - 5.5f, fade(a, .55f), 1.2f);
        mark(icon, x, y, rad * 1.38f, a, ink);
    }

    void label(const string &t, float x, float y, float size = 20, C c = paper, int align = 1) {
        g.drawText(t, x, y, size, c, align, true);
    }
    void paragraph(const string &t, float x, float y, float w, float sz, C c = paper) {
        g.drawText(t, x, y, sz, c, 0, false, w);
    }
    void star(float x, float y, float r, C c, int spikes = 5) {
        push(x, y, r);
        for (int i = 0; i < spikes; i++) {
            float a = 6.283185f / spikes * i, b = 3.141593f / spikes;
            poly(c, {{0, 0}, {.51f * sinf(a - b), -.51f * cosf(a - b)}, {sinf(a), -cosf(a)}, {.51f * sinf(a + b), -.51f * cosf(a + b)}});
        }
        pop();
    }
    void shield(C c) {
        poly(c, {{0, -26}, {23, -19}, {20, 6}, {13, 19}, {0, 28}, {-13, 19}, {-20, 6}, {-23, -19}});
    }
    void blade(C c) {
        poly(c, {{-6, 9}, {-6, -19}, {0, -31}, {6, -19}, {6, 9}});
        box(-14, 7, 28, 6, c); box(-3, 12, 6, 13, c); oval(0, 25, 5, 4, c);
    }
    void mark(int icon, float x, float y, float size, C c, C cut) {
        push(x, y, size / 64);
        switch (icon) {
        case 0: push(0, 0, 1, 42); blade(c); poly(c, {{0, -23}, {2, 4}, {0, 4}}); pop(); break;
        case 1: case 12: shield(c); push(0, 0, .74f); shield(cut); pop(); push(-1, 0, .59f); shield(c); pop(); box(-3, -15, 6, 30, cut); box(-11, -6, 22, 5, cut); break;
        case 2:
            for (int i = -5; i < 5; i++) line(10 - .82f * i * i, i * 5, 10 - .82f * (i + 1) * (i + 1), (i + 1) * 5, c, 5);
            line(-11, -25, -11, 25, c, 2); line(-22, 0, 17, 0, c, 4); poly(c, {{14, -8}, {29, 0}, {14, 8}}); break;
        case 3: push(0, 0, 1, 40); box(-3, -8, 6, 41, c); poly(c, {{-10, -9}, {0, -34}, {10, -9}, {0, -3}}); box(-8, -4, 16, 4, c); pop(); break;
        case 4: case 21: box(-8, -24, 16, 48, c); box(-24, -8, 48, 16, c); star(16, -17, 11, c, 4); break;
        case 5: push(0, 0, 1, 36); box(-5, -10, 10, 40, c); tile({-23, -23, 46, 22}, c, 4); box(10, -23, 3, 22, cut); pop(); break;
        case 6: for (int j : {-1, 1}) { push(0, 2, .91f, 43.f * j); blade(c); pop(); } break;
        case 25: for (int i = -1; i < 2; i++) { float z = i == 0 ? 5 : -3; oval(i * 18, z - 9, 8, 9, c); oval(i * 18, z + 11, 10, 12, c); } break;
        case 7: star(0, 0, 31, c, 4); star(16, -16, 10, c, 4); star(-18, 17, 9, c, 4); break;
        case 14: for (int i = -1; i < 2; i++) { push(0, 4, .91f, 35 * i); line(0, 21, 0, -20, c, 4); oval(0, -20, 5, 10, c); pop(); } break;
        case 10: oval(0, 7, 22, 18, c); poly(c, {{-12, -23}, {14, -23}, {7, -9}, {-7, -9}}); box(-12, -11, 24, 5, c); star(0, 7, 12, cut, 4); break;
        case 11: case 30: for (float a : {-26.f, -3.f}) {
                poly(c, {{a, -22}, {a + 12, -22}, {a + 30, 0}, {a + 18, 0}});
                poly(c, {{a + 18, 0}, {a + 30, 0}, {a + 12, 22}, {a, 22}});
            } break;
        case 13: case 23: poly(c, {{-25, -5}, {-9, -5}, {20, -21}, {20, 21}, {-9, 6}, {-25, 6}}); line(-9, 5, -5, 21, c, 8); box(23, -24, 5, 48, c); break;
        case 15: case 31:
            poly(c, {{-20, 13}, {-26, -17}, {12, 13}}); poly(c, {{20, 13}, {26, -17}, {-12, 13}});
            poly(c, {{0, -27}, {18, 6}, {-18, 6}}); box(-20, 17, 40, 5, c); star(0, 1, 8, cut, 4); break;
        case 20: oval(-6, 7, 18, 18, c); poly(c, {{-23, 0}, {1, -24}, {-3, -9}, {25, -27}, {14, 3}, {24, -1}, {7, 18}}); star(-6, 7, 11, cut, 4); break;
        case 22: for (int i = 0; i < 6; i++) { push(0, 0, 1, i * 60); box(-2, -27, 4, 28, c); line(-9, -22, 0, -13, c, 4); line(9, -22, 0, -13, c, 4); pop(); } break;
        case 24: poly(c, {{-1, -26}, {21, -26}, {0, 0}, {-21, 5}}); poly(c, {{-21, 5}, {20, -6}, {-12, 30}, {-4, 5}}); break;
        case 32: box(-17, -5, 34, 29, c); oval(0, -6, 13, 19, c); oval(0, -6, 8, 13, cut); box(-14, -5, 28, 12, c); oval(0, 7, 4, 4, cut); box(-2, 8, 4, 9, cut); break;
        case 33: line(-22, 0, -6, 18, c, 9); line(-8, 18, 23, -17, c, 9); break;
        case 34: star(0, 0, 29, c); break;
        case 35: box(-17, -21, 12, 42, c); box(5, -21, 12, 42, c); break;
        case 40: oval(0, 0, 27, 16, c); oval(0, 0, 13, 13, cut); oval(0, 0, 8, 8, c); break;
        case 41: line(0, -26, 0, 27, c, 7); line(-25, -19, 25, -19, c, 7); line(-23, -19, 0, 13, c, 3); line(23, -19, 0, 13, c, 3); break;
        case 42: for (int s : {-1, 1}) { push(0, 0, 1, s * 37); box(-3, -21, 6, 49, c); tile({-14, -22, 28, 14}, c, 3); pop(); } break;
        case 43: box(-21, -10, 42, 26, c); oval(0, 15, 21, 8, c); oval(0, -10, 21, 8, c); oval(0, -10, 17, 5, cut); line(-23, -26, 5, -10, c, 4); line(23, -26, -5, -10, c, 4); break;
        case 44: star(0, -8, 22, c, 6); box(-3, 6, 6, 22, c); break;
        case 45: push(0, 0, 1, -36); box(-31, -5, 63, 8, c); box(-32, -4, 19, 13, c); box(-7, -12, 24, 6, c); box(-12, 0, 6, 14, c); pop(); break;
        case 46: shield(c); box(-4, -19, 8, 35, cut); box(-15, -10, 30, 8, cut); break;
        case 47: oval(-4, 6, 21, 21, c); line(5, -10, 16, -22, c, 6); star(17, -22, 10, c, 5); oval(-10, 0, 5, 4, cut); break;
        case 48: push(0, 0, 1, 37); box(-4, -19, 8, 49, c); poly(c, {{-30, -5}, {-20, -17}, {0, -22}, {20, -17}, {30, -5}, {0, -13}}); pop(); break;
        case 49: box(-19, -12, 38, 36, c); for (int i = -1; i <= 1; i++) box(i * 16 - 5, -23, 10, 14, c); box(-6, 8, 12, 19, cut); break;
        case 36: box(-17, -26, 5, 54, c); poly(c, {{-13, -24}, {25, -16}, {-13, -2}}); break;
        }
        pop();
    }

    void badge(int icon, float x, float y, float size, C a) {
        float h = size / 2;
        Rect r{x - h, y - h, size, size};
        tile(r, ink, h * .22f);
        tile(inset(r, 1.5f), shade(a, .65f), h * .20f);
        tile({r.x + 2.5f, r.y + 2.5f, size - 5, size - 7}, a, h * .18f);
        poly(fade(paper, .20f), {{x - h + 4, y - h + 8}, {x - h + 8, y - h + 4}, {x + h - 6, y - h + 4}, {x - h + 4, y + 4}});
        mark(icon, x, y - 1, size * .84f, ink, a);
    }

    void flag(float x, float y, C a, float s, float dir = 1) {
        push(x, y, s, 0, dir);
        line(0, 0, 0, -119, ink, 7);
        line(-1, -1, -1, -118, rgb(0xc88d4e), 3.5f);
        float f = 4 * sinf(now * 4 + x);
        poly(ink, {{1, -115}, {66, -109 + f}, {51, -89 + f}, {66, -72 + f}, {1, -76}});
        poly(a, {{2, -112}, {60, -106 + f}, {46, -89 + f}, {60, -75 + f}, {2, -79}});
        star(25, -95 + f * .4f, 12, paper, 4);
        oval(0, -120, 6.5f, 6.5f, ink);
        oval(-1, -121, 4.5f, 4.5f, gold);
        pop();
    }

    void fort(float x, int side, float health, float flash) {
        C a, light, dark, trim;
        factionPalette(side, a, light, dark, trim);
        push(x, 533, 1, 0, side ? -1 : 1);
        oval(0, 0, 103, 26, fade(ink, .4f));
        if (sprite(health < .50f ? "ruins10" : "crowns10", {-107, -192, 214, 218}, {side ? .505f : 0.f, .001f, .495f, .48f},
                   flash > 0 ? rgb(0xffc897) : rgb(0xffffff))) {
            if (health < .5f) for (int i = 0; i < 9; i++) {
                float p = fmodf(now * .68f + i * .11f, 1.f);
                oval(48 + p * 45, -34 - p * 131, 10 + p * 15, 17, fade(ink, .64f * (1 - p)));
                oval(54 + p * 8, -38 - p * 42, 9 * (1 - p), 17 * (1 - p), fade(i % 2 ? gold : red, .8f));
            }
            pop();
            return;
        }
        pop();
    }

    // 3-view weapon renderer (Side / Front / Back) supporting swords, bows, crossbows, spears, axes, hammers, staves, muskets, pickaxes,
    // PLUS siege torches (siegeTool=1), heavy siege hammers (siegeTool=2), mason builder hammers (siegeTool=3), and flaming arrows!
    void weapon3View(int k, int viewDir, float swing, float anim, C team, C light, int siegeTool = 0, bool flaming = false) {
        float draw = 10.f * anim;
        if (siegeTool == 1) {
            // BLAZING SIEGE TORCH (火把攻城 — used against fortress walls & wooden gates in all 3 views!)
            float ang = viewDir == 0 ? (10 + 92 * swing - 26 * anim) : viewDir == 1 ? (20 + 115 * swing - 20 * anim) : (-22 - 90 * swing + 18 * anim);
            float flick = 0.85f + 0.30f * sinf(now * 26.f + swing * 12.f);
            push(0, 0, 1, ang);
            line(0, 10, 0, -24, ink, 7.f); line(0, 9, 0, -23, rgb(0x8e562c), 3.4f);
            tile({-5.5f, -29, 11, 7}, ink, 2); box(-4, -27.5f, 8, 4, rgb(0x52463f));
            // Multi-layered flickering torch flame + warm aura
            oval(0, -34, 12.f * flick, 13.f * flick, fade(rgb(0xff781f), 0.36f));
            poly(rgb(0xe83b12), {{-7.5f, -28}, {-4.5f, -40 * flick}, {0, -47 * flick}, {5.f, -39 * flick}, {7.5f, -28}});
            poly(rgb(0xff9f1a), {{-5.5f, -28}, {-3.f, -37 * flick}, {0, -43 * flick}, {3.5f, -36 * flick}, {5.5f, -28}});
            poly(rgb(0xfff4b0), {{-3.f, -29}, {0, -38 * flick}, {3.f, -29}});
            if (swing > 0.3f) {
                star(5, -45, 7.f * swing, gold, 4);
                oval(-6, -42 - swing * 8, 2.5f, 2.5f, rgb(0xffd04a));
            }
            oval(0, 0, 4.2f, 4.2f, ink); oval(0, 0, 2.6f, 2.6f, team);
            pop();
            return;
        }
        if (siegeTool == 2 || siegeTool == 3) {
            // HEAVY SIEGE MAUL (siegeTool=2) or MASON BUILDER HAMMER (siegeTool=3) across all 3 views!
            bool build = (siegeTool == 3);
            float ang = viewDir == 0 ? (14 + 106 * swing - 32 * anim) : viewDir == 1 ? (22 + 124 * swing - 24 * anim) : (-26 - 98 * swing + 20 * anim);
            push(0, 0, 1, ang);
            float hLen = build ? 26.f : 34.f;
            line(0, 12, 0, -hLen, ink, 6.8f); line(0, 11, 0, -hLen + 1, rgb(0xb8763e), 3.2f);
            float hw = build ? 11.f : 15.f, hh = build ? 9.5f : 13.f;
            tile({-hw, -hLen - hh * 0.5f, hw * 2.f, hh}, ink, 2.5f);
            tile({-hw + 2.f, -hLen - hh * 0.5f + 2.f, hw * 2.f - 4.f, hh - 4.f}, build ? rgb(0x9cb0c4) : rgb(0x6c7a8c), 2.f);
            box(-3.f, -hLen - hh * 0.5f + 1.5f, 6.f, hh - 3.f, build ? gold : rgb(0xd49a45));
            if (swing > 0.55f) star(build ? 10.f : 14.f, -hLen, (build ? 7.f : 10.f) * swing, build ? gold : paper, 5);
            oval(0, 0, 4.2f, 4.2f, ink); oval(0, 0, 2.6f, 2.6f, team);
            pop();
            return;
        }
        if (k == minerKind) {
            float ang = viewDir == 0 ? (15 + 88 * swing - 30 * anim) : viewDir == 1 ? (-25 + 115 * swing) : (-35 - 95 * swing);
            push(0, 0, 1, ang);
            line(0, 12, 0, -28, ink, 6.5f); line(0, 11, 0, -27, rgb(0xc28044), 3.f);
            poly(ink, {{-17, -18}, {-9, -30}, {8, -30}, {17, -18}, {0, -22}});
            poly(rgb(0xc8d4e0), {{-13, -21}, {-8, -28}, {7, -28}, {13, -21}, {0, -24}});
            pop();
            return;
        }
        bool isBow = (k == 2);
        bool isCrossbow = (k == 9);
        bool isGun = (k == 13 || k == 15);
        bool isPole = (k == 3 || k == 4 || k == 12 || k == 7 || k == keeper || k == 5);

        if (isBow) {
            if (viewDir == 0) {
                // Side view: classic recurve bow profile with string pull (+ flaming siege arrowhead!)
                for (int i = -4; i < 4; i++) {
                    float xx = i * i * .68f, xx2 = (i + 1) * (i + 1) * .68f;
                    line(6 - xx, 4.8f * i, 6 - xx2, 4.8f * (i + 1), ink, 5.5f);
                    line(6 - xx, 4.8f * i, 6 - xx2, 4.8f * (i + 1), rgb(0xd99b4e), 2.2f);
                }
                line(-6, -19, -7 - draw * 0.85f, 0, paper, 1.5f);
                line(-6, 19, -7 - draw * 0.85f, 0, paper, 1.5f);
                line(-10 - draw * 0.8f, 0, 20 - draw * 0.35f, 0, ink, 2.8f);
                poly(flaming ? gold : paper, {{17 - draw * 0.35f, -3.5f}, {25 - draw * 0.35f, 0}, {17 - draw * 0.35f, 3.5f}});
                if (flaming) {
                    oval(23 - draw * 0.35f, 0, 6.5f, 5.f, fade(rgb(0xff6b1a), 0.72f));
                    star(24 - draw * 0.35f, 0, 5.5f, gold, 4);
                }
            } else if (viewDir == 1) {
                // Front view: bow angled downward/forward toward viewer
                for (int i = -4; i < 4; i++) {
                    float yy = i * i * .45f, yy2 = (i + 1) * (i + 1) * .45f;
                    line(4.2f * i, 8 - yy, 4.2f * (i + 1), 8 - yy2, ink, 5.5f);
                    line(4.2f * i, 8 - yy, 4.2f * (i + 1), 8 - yy2, rgb(0xd99b4e), 2.2f);
                }
                line(-17, 1, 0, -4 - draw * 0.65f, paper, 1.5f);
                line(17, 1, 0, -4 - draw * 0.65f, paper, 1.5f);
                line(0, -6 - draw * 0.55f, 0, 22 - draw * 0.25f, ink, 2.8f);
                poly(flaming ? gold : paper, {{-4, 18 - draw * 0.25f}, {0, 26 - draw * 0.25f}, {4, 18 - draw * 0.25f}});
                if (flaming) {
                    oval(0, 24 - draw * 0.25f, 5.5f, 6.5f, fade(rgb(0xff6b1a), 0.72f));
                    star(0, 25 - draw * 0.25f, 5.5f, gold, 4);
                }
            } else {
                // Back view: bow held up aiming north/away over left shoulder!
                for (int i = -4; i < 4; i++) {
                    float yy = i * i * .48f, yy2 = (i + 1) * (i + 1) * .48f;
                    line(4.2f * i, -12 + yy, 4.2f * (i + 1), -12 + yy2, ink, 5.5f);
                    line(4.2f * i, -12 + yy, 4.2f * (i + 1), -12 + yy2, rgb(0xd99b4e), 2.2f);
                }
                line(-17, -4, 0, 2 + draw * 0.65f, paper, 1.5f);
                line(17, -4, 0, 2 + draw * 0.65f, paper, 1.5f);
                line(0, 4 + draw * 0.5f, 0, -24 + draw * 0.2f, ink, 2.8f);
                poly(flaming ? gold : paper, {{-3.5f, -21 + draw * 0.2f}, {0, -29 + draw * 0.2f}, {3.5f, -21 + draw * 0.2f}});
                if (flaming) {
                    oval(0, -27 + draw * 0.2f, 5.5f, 6.5f, fade(rgb(0xff6b1a), 0.72f));
                    star(0, -28 + draw * 0.2f, 5.5f, gold, 4);
                }
            }
            return;
        }

        if (isCrossbow || isGun) {
            if (viewDir == 0) {
                tile({-14, -5, 42, k == 15 ? 12.f : 9.f}, ink, 2);
                box(3, -3, 27, 4, rgb(0x9bb0c4)); box(26, -5, 3, 9, gold);
                if (isCrossbow) { line(20, -15, 20, 15, ink, 4.5f); line(20, -15, 0, 0, paper, 1.5f); line(20, 15, 0, 0, paper, 1.5f); }
                if (draw > 4) star(33, 0, draw * 1.15f, gold, 5);
            } else {
                float dy = viewDir == 1 ? 1.f : -1.f;
                tile({-4.5f, dy > 0 ? -6.f : -26.f, 9.f, 32.f}, ink, 2);
                box(-2.5f, dy > 0 ? 0.f : -23.f, 5.f, 23.f, rgb(0x9bb0c4));
                if (isCrossbow) { line(-15, dy * 15, 15, dy * 15, ink, 4.5f); line(-15, dy * 15, 0, 0, paper, 1.5f); line(15, dy * 15, 0, 0, paper, 1.5f); }
                if (draw > 4) star(0, dy * 28, draw * 1.15f, gold, 5);
            }
            return;
        }

        if (k == 11) {
            oval(0, 0, 13, 13, ink); oval(0, 0, 10.5f, 10.5f, gold); oval(0, 0, 8, 8, team);
            line(-3, -3, 9, -24 + draw, ink, 4);
            return;
        }

        float ang = 0;
        if (viewDir == 0) ang = (k == 3 ? 52 + 34 * swing : 12 + 102 * swing - 36 * anim);
        else if (viewDir == 1) ang = (k == 3 ? 130 + 38 * swing : 28 + 132 * swing - 28 * anim);
        else ang = (k == 3 ? -12 - 26 * swing : -28 - 95 * swing + 24 * anim);

        push(0, 0, 1, ang);
        if (k == 10) {
            line(0, 8, 0, -28, ink, 6); line(0, 7, 0, -26, rgb(0xc48745), 2.5f);
            poly(ink, {{-4, -30}, {14, -34}, {17, -18}, {-4, -18}});
            poly(paper, {{-1, -28}, {11, -31}, {13, -20}, {-1, -20}});
        } else if (isPole) {
            float len = (k == 3) ? 58.f : 38.f;
            line(0, 16, 0, -len, ink, 6); line(0, 15, 0, -len, rgb(0xc48745), 2.6f);
            if (k == 3) {
                poly(ink, {{-6, -len}, {0, -len - 21}, {6, -len}, {0, -len + 5}});
                poly(paper, {{-3.5f, -len}, {0, -len - 16}, {3.5f, -len}});
            } else if (k == 5 || k == keeper) {
                tile({-17, -44, 34, 21}, ink, 3); tile({-14, -41, 28, 15}, rgb(0x8899ab), 2);
                box(-9, -41, 3.5f, 15, gold); box(5.5f, -41, 3.5f, 15, gold);
            } else {
                oval(0, -37, 9.5f, 9.5f, ink);
                oval(0, -37, 7, 7, k == 4 ? mint : k == 12 ? blue : violet);
                star(0, -37, 7, paper, 4);
            }
        } else {
            // Heroic realistic medieval broadsword
            float sLen = (k == 6) ? 26.f : 36.f;
            poly(ink, {{-4.5f, 6}, {-4.2f, -sLen + 8}, {0, -sLen - 5}, {4.2f, -sLen + 8}, {4.5f, 6}});
            poly(paper, {{-2.5f, 5}, {-2.2f, -sLen + 8}, {0, -sLen - 2}, {2.2f, -sLen + 8}, {2.5f, 5}});
            line(0, 4, 0, -sLen + 10, fade(light, 0.65f), 1.4f);
            box(-10, 5, 20, 4.5f, ink); box(-8.5f, 6, 17, 2.5f, gold);
            box(-2.5f, 9, 5, 9, ink); oval(0, 18.5f, 3.8f, 3.2f, gold);
        }
        oval(0, 0, 4.2f, 4.2f, ink); oval(0, 0, 2.6f, 2.6f, team);
        pop();
    }

    // Proportional semi-realistic medieval helmet/head in all 3 views (Side=0, Front=1, Back=2)
    void head3View(int k, int viewDir, int side, C team, C light, C dark, C steel, C trim) {
        C skin = (side == 0 || k == minerKind) ? rgb(0xf0c299) : (side == 2 ? rgb(0xdfb088) : rgb(0x1a1d28));
        bool maskedEnemy = (side == 1 || side == 3) && k != minerKind;
        C eyeCol = (side == 1) ? rgb(0xffd24a) : (side == 3) ? rgb(0xd99eff) : ink;

        // Head base oval (proportional heroic 1:5 scale!)
        oval(0, -10, 9.8f, 10.6f, ink);
        oval(0, -10, 7.8f, 8.6f, (k == 2 || k == 4 || k == 8 || k == 10 || k == 11 || k == 12 || k == minerKind) ? skin : steel);

        // Class-specific headwear & 3-view face/back details
        if (k == minerKind) {
            // Miner: yellow lamp hard-hat + goggles (front/side) or helmet strap (back)
            poly(ink, {{-12, -11}, {-10, -22}, {0, -24.5f}, {10, -22}, {12, -11}, {13, -9}, {-13, -9}});
            poly(rgb(0xf2bc2e), {{-10, -11}, {-8.5f, -20.5f}, {0, -22.5f}, {8.5f, -20.5f}, {10, -11}});
            box(-11.5f, -12, 23, 3.2f, rgb(0xd48e1a));
            if (viewDir == 0) {
                oval(8.5f, -15.5f, 4.2f, 4.2f, ink); oval(9, -15.5f, 2.8f, 2.8f, paper);
                oval(4, -7.5f, 1.5f, 1.8f, ink);
            } else if (viewDir == 1) {
                oval(0, -16, 4.5f, 4.2f, ink); oval(0, -16, 3.f, 2.8f, paper);
                oval(-3.2f, -7.5f, 1.4f, 1.7f, ink); oval(3.2f, -7.5f, 1.4f, 1.7f, ink);
            } else {
                // Back of miner helmet + brown hair nape
                box(-7, -10, 14, 5, rgb(0x6e4326));
                line(-8, -12, 8, -12, ink, 2.5f);
            }
            return;
        }

        if (k == keeper) {
            // Boss clockwork crowned giant helm
            oval(0, -12, 12.5f, 13.f, ink); oval(0, -12, 10.2f, 10.8f, rgb(0xc9833a));
            mark(31, 0, -27, 24, gold, ink);
            if (viewDir != 2) {
                box(viewDir == 1 ? -7 : 0, -12, viewDir == 1 ? 14 : 9, 4.5f, ink);
                oval(viewDir == 1 ? -3.5f : 5.5f, -10, 1.8f, 2.f, rgb(0xffda63));
                if (viewDir == 1) oval(3.5f, -10, 1.8f, 2.f, rgb(0xffda63));
            }
            return;
        }

        bool hooded = (k == 2 || k == 4 || k == 6 || k == 12);
        bool pointyHat = (k == 7);
        bool cavalier = (k == 13 || k == 8);
        bool plumed = (k == 0 || k == 14);
        bool horned = (k == 5 || k == 10);

        if (hooded) {
            C hc = (k == 4) ? paper : (k == 12 ? rgb(0x9be2ff) : team);
            poly(ink, {{-11, -3}, {-11.5f, -16}, {0, -24}, {11.5f, -16}, {11, -3}});
            poly(hc, {{-9, -4}, {-9.5f, -15}, {0, -21.5f}, {9.5f, -15}, {9, -4}});
            if (viewDir == 0) {
                oval(4.2f, -9, 4.5f, 5.8f, maskedEnemy ? ink : skin);
                oval(6.f, -9.5f, 1.4f, 1.6f, eyeCol);
            } else if (viewDir == 1) {
                oval(0, -9, 5.6f, 6.2f, maskedEnemy ? ink : skin);
                oval(-2.4f, -9.5f, 1.3f, 1.6f, eyeCol); oval(2.4f, -9.5f, 1.3f, 1.6f, eyeCol);
            } else {
                // Back of hood with shadow folds
                poly(dark, {{-6, -6}, {0, -18}, {6, -6}});
            }
        } else if (pointyHat) {
            // Arcane wizard cone hat
            if (viewDir != 2) {
                oval(viewDir == 0 ? 3 : 0, -8, 5.5f, 5.5f, maskedEnemy ? ink : skin);
                if (viewDir == 0) oval(5.5f, -8.5f, 1.4f, 1.6f, eyeCol);
                else { oval(-2.4f, -8.5f, 1.3f, 1.6f, eyeCol); oval(2.4f, -8.5f, 1.3f, 1.6f, eyeCol); }
            }
            oval(0, -15, 14.5f, 4.f, ink); oval(0, -15, 12.5f, 2.8f, team);
            poly(ink, {{-9, -15}, {-1, -33}, {9, -15}});
            poly(team, {{-7, -15}, {-1, -30}, {7, -15}});
            star(0, -21, 3.8f, gold, 4);
        } else {
            // Steel helmet (Greathelm, Knight Sallet, Kettle, Winged Paladin, Horned)
            poly(ink, {{-10.5f, -5}, {-10.5f, -17}, {-6, -22}, {6, -22}, {10.5f, -17}, {10.5f, -5}});
            poly(steel, {{-8.5f, -6}, {-8.5f, -16}, {-5, -20}, {5, -20}, {8.5f, -16}, {8.5f, -6}});
            poly(fade(paper, 0.35f), {{-4, -19}, {4, -19}, {5, -12}, {-4, -12}});
            if (cavalier) {
                oval(0, -17, 13.5f, 3.8f, ink); oval(0, -17, 11.5f, 2.5f, team);
                poly(light, {{viewDir == 0 ? -9.f : 6.f, -19}, {viewDir == 0 ? -15.f : 13.f, -27}, {viewDir == 0 ? -5.f : 4.f, -22}});
            }
            if (plumed) {
                float px = (viewDir == 0) ? -10.f : 0.f;
                poly(ink, {{px - 3, -21}, {px - (viewDir == 0 ? 11 : 4), -29}, {px + 5, -24}});
                poly(k == 14 ? gold : team, {{px - 2, -21}, {px - (viewDir == 0 ? 9 : 3), -27}, {px + 3, -23}});
                if (k == 14) {
                    for (float s : {-1.f, 1.f}) poly(gold, {{s * 8, -16}, {s * 14, -24}, {s * 10, -12}});
                }
            }
            if (horned) {
                for (float s : {-1.f, 1.f}) {
                    poly(ink, {{s * 7, -17}, {s * 14, -25}, {s * 9, -12}});
                    poly(paper, {{s * 8, -16}, {s * 12.5f, -23}, {s * 9, -13}});
                }
            }
            if (viewDir == 0) {
                // Profile visor / face opening
                box(2, -13, 7.5f, 4.2f, ink);
                if (!maskedEnemy && (k == 0 || k == 3 || k == 9 || k == 10 || k == 11 || k == 13 || k == 15)) {
                    box(3, -12.2f, 5.5f, 3.f, skin);
                    oval(6.2f, -10.8f, 1.3f, 1.5f, ink);
                } else {
                    oval(6.0f, -10.8f, 1.6f, 1.4f, eyeCol);
                }
                if (k == 1) line(5, -18, 5, -5, trim, 2.2f);
            } else if (viewDir == 1) {
                // Front visor slit / golden cross visor
                box(-7, -13, 14, 4.2f, ink);
                if (!maskedEnemy && (k == 0 || k == 3 || k == 9 || k == 10 || k == 11 || k == 13 || k == 15)) {
                    box(-5.8f, -12.2f, 11.6f, 3.2f, skin);
                    oval(-2.8f, -10.7f, 1.3f, 1.5f, ink); oval(2.8f, -10.7f, 1.3f, 1.5f, ink);
                } else {
                    oval(-3.0f, -10.8f, 1.6f, 1.4f, eyeCol); oval(3.0f, -10.8f, 1.6f, 1.4f, eyeCol);
                }
                if (k == 1 || k == 14) { box(-1.2f, -18, 2.4f, 13, trim); box(-6.5f, -11.5f, 13, 2.f, trim); }
            } else {
                // Back of helmet: riveted neck guard & crest ridge!
                box(-8.5f, -9, 17, 4.5f, dark);
                line(0, -20, 0, -6, trim, 2.f);
            }
        }
    }

    // 3-View Wooden Gold Minecart pushed by Miners returning ore to the Castle!
    void mineCart3View(int viewDir, float phase) {
        C wood = rgb(0x8c562c), woodLit = rgb(0xb87842), iron = rgb(0x3a4352);
        if (viewDir == 0) {
            // Side view: wheeled wooden ore cart ahead of outstretched hands (+14 .. +44)
            float wheelRot = phase * 32.f;
            oval(28, 1, 18, 5, fade(ink, .35f));
            // Gold nugget heap brimming out of cart
            poly(ink, {{14, -22}, {21, -34}, {31, -36}, {41, -29}, {44, -22}});
            poly(rgb(0xe5a422), {{16, -22}, {22, -32}, {31, -33}, {39, -28}, {42, -22}});
            poly(gold, {{19, -23}, {24, -31}, {33, -31}, {36, -24}});
            star(28, -32, 4.5f, paper, 4);
            // Wooden cart body + iron strapping + push handle
            line(10, -24, 17, -21, ink, 5); line(10, -24, 17, -21, woodLit, 2.5f);
            poly(ink, {{13, -24}, {45, -24}, {42, -6}, {16, -6}});
            poly(wood, {{15, -22}, {43, -22}, {40, -8}, {18, -8}});
            box(16, -21, 26, 4, woodLit);
            box(22, -22, 3, 14, iron); box(34, -22, 3, 14, iron);
            for (float wx : {20.f, 38.f}) {
                push(wx, -5, 1, wheelRot);
                oval(0, 0, 6.5f, 6.5f, ink); oval(0, 0, 4.5f, 4.5f, iron);
                line(-4, 0, 4, 0, woodLit, 1.5f); line(0, -4, 0, 4, woodLit, 1.5f);
                oval(0, 0, 1.8f, 1.8f, gold);
                pop();
            }
        } else {
            // Front / Back view: centered wide wooden minecart filled with gold nuggets!
            float dy = (viewDir == 1) ? 10.f : -36.f;
            oval(0, dy + 10, 18, 5, fade(ink, .35f));
            poly(ink, {{-14, dy - 10}, {-8, dy - 22}, {3, dy - 24}, {13, dy - 17}, {14, dy - 10}});
            poly(rgb(0xe5a422), {{-12, dy - 10}, {-7, dy - 20}, {3, dy - 21}, {11, dy - 16}, {12, dy - 10}});
            poly(gold, {{-8, dy - 11}, {-3, dy - 19}, {6, dy - 19}, {8, dy - 12}});
            star(1, dy - 20, 4.2f, paper, 4);
            tile({-16, dy - 12, 32, 19}, ink, 3);
            box(-14, dy - 10, 28, 15, wood);
            box(-14, dy - 10, 28, 4, woodLit);
            box(-11, dy - 10, 3, 15, iron); box(8, dy - 10, 3, 15, iron);
            for (float wx : {-13.f, 13.f}) {
                oval(wx, dy + 7, 3.6f, 6.f, ink); oval(wx, dy + 7, 2.f, 4.f, iron);
            }
        }
    }

    // Ancient Fire Dragon BOSS Renderer (炽焰火龙 — huge flapping crimson wings, horned skull, fire breath!)
    void fireDragon(const Soldier &u, float scale = 1.f) {
        float flap = sinf(now * 6.2f + u.id);
        float hoverY = -66.f + 8.f * sinf(now * 3.1f + u.id);
        float anim = std::clamp(u.wind / 0.38f, 0.f, 1.f);
        float mirror = (u.face < 0) ? -1.f : 1.f;
        push(u.x, u.y, scale * 1.82f, 0, mirror);
        // Dark ominous ground shadow below hovering dragon
        oval(0, 6, 46, 13, fade(ink, 0.44f));
        oval(0, 6, 36, 9, fade(rgb(0xff5214), 0.16f + 0.08f * flap));

        push(0, hoverY);
        C crimson = u.flash > 0 ? paper : rgb(0xc4261c);
        C darkRed = rgb(0x6e1210);
        C belly   = rgb(0xf0b84a);
        C wingMem = rgb(0x8c1914);

        // Far wing (back)
        float wLift = flap * 26.f;
        poly(ink, {{-6, -10}, {-46, -44 - wLift}, {-28, -5}, {-54, -18 - wLift * 0.6f}, {-14, 6}});
        poly(darkRed, {{-8, -10}, {-42, -40 - wLift}, {-26, -7}, {-48, -17 - wLift * 0.6f}, {-14, 4}});

        // Sinuous spiked fiery tail
        float tw = 8.f * sinf(now * 5.f);
        line(-16, 4, -44, 14 + tw, ink, 11.f); line(-16, 4, -44, 14 + tw, crimson, 6.5f);
        line(-44, 14 + tw, -64, 4 - tw, ink, 7.f); line(-44, 14 + tw, -64, 4 - tw, crimson, 4.f);
        poly(gold, {{-64, 4 - tw}, {-74, -2 - tw}, {-68, 12 - tw}});

        // Muscular dragon torso & golden armored belly scales + fiery rim glow
        oval(0, -6, 38, 28, fade(rgb(0xff7818), 0.22f));
        oval(0, 0, 24, 14, ink);
        oval(0, 0, 21, 11.5f, crimson);
        oval(3, 5, 16, 6, belly);

        // Arched muscular neck & fierce horned dragon skull
        line(14, -4, 30, -20, ink, 14.f); line(14, -4, 30, -20, crimson, 9.5f);
        poly(ink, {{24, -28}, {46, -24}, {48, -14}, {32, -11}, {22, -17}});
        poly(crimson, {{26, -26}, {44, -22}, {45, -16}, {33, -13}, {24, -18}});
        // Curved horns
        poly(ink, {{27, -26}, {16, -42}, {23, -24}});
        poly(gold, {{26, -26}, {18, -39}, {23, -25}});
        // Glowing golden predator eye
        oval(36, -21, 3.0f, 2.5f, rgb(0xfff176));

        // Near giant leathery wing with bright flame-gold wing ribs for unmistakable silhouette!
        poly(ink, {{-4, -6}, {-36, -54 - wLift}, {-10, -22 - wLift * 0.4f}, {-44, -30 - wLift * 0.7f}, {-12, 6}, {10, -4}});
        poly(rgb(0xe8481c), {{-4, -6}, {-32, -49 - wLift}, {-10, -21 - wLift * 0.4f}, {-39, -28 - wLift * 0.7f}, {-12, 4}, {8, -4}});
        line(-4, -6, -32, -49 - wLift, gold, 3.8f);
        line(-4, -6, -38, -28 - wLift * 0.7f, rgb(0xffb84d), 2.8f);

        // Blazing fire breath cone when attacking!
        if (anim > 0.12f) {
            float bl = 46.f + 56.f * sinf(anim * 3.14159f);
            poly(fade(rgb(0xff420e), 0.75f), {{44, -17}, {44 + bl, -38}, {44 + bl * 1.15f, -15}, {44 + bl, 8}});
            poly(fade(rgb(0xffa91f), 0.85f), {{44, -17}, {44 + bl * 0.78f, -30}, {44 + bl * 0.92f, -15}, {44 + bl * 0.78f, 0}});
            poly(fade(rgb(0xfff5b8), 0.90f), {{44, -17}, {44 + bl * 0.48f, -22}, {44 + bl * 0.56f, -16}, {44 + bl * 0.48f, -10}});
            star(44 + bl * 0.8f, -16, 14.f * anim, gold, 6);
        }
        pop();
        // Boss HP Bar
        float r = std::clamp(u.hp / std::max(1.f, u.maxhp), 0.f, 1.f);
        tile({-34, -106, 68, 10}, ink, 3);
        box(-32, -104, 64 * r, 6, rgb(0xff6b1f));
        pop();
    }

    // Heavy Armored Siege Engine / Catapult Carriage (攻城工程车 — unlocked at high Castle IV 阶 / Tier 5!)
    void siegeCart3View(const Soldier &u, float scale = 1.f) {
        C team, light, dark, trim;
        factionPalette(u.side, team, light, dark, trim);
        C wood = rgb(0x7c4a24), woodLit = rgb(0xb07038), iron = rgb(0x454f5e);
        float anim = std::clamp(u.wind / 0.38f, 0.f, 1.f);
        float swing = sinf(anim * 3.14159f);
        float wheelRot = u.phase * 22.f;
        float mirror = (u.viewDir == 0) ? u.face : 1.f;
        push(u.x, u.y, scale * 1.15f, 0, mirror);
        oval(0, 4, 34, 10, fade(ink, 0.42f));
        if (u.defending) ring(0, 4, 38, 12, fade(trim, 0.65f), 2.f);

        // Heavy timber chassis + iron armor plates + faction heraldic shield
        tile({-28, -28, 56, 20}, ink, 4);
        box(-25, -25, 50, 14, wood);
        box(-25, -25, 50, 4, woodLit);
        box(-22, -25, 6, 14, iron); box(16, -25, 6, 14, iron);
        // Slanted iron-shod siege roof shield on front
        poly(ink, {{-20, -28}, {-6, -48}, {24, -44}, {26, -28}});
        poly(team, {{-17, -28}, {-5, -45}, {21, -42}, {23, -28}});
        star(4, -36, 6, trim, 4);
        // Swinging catapult throwing arm + blazing fiery boulder!
        push(-8, -26, 1, -42.f + swing * 86.f);
        line(0, 0, -28, -32, ink, 8.f); line(0, 0, -28, -32, woodLit, 4.f);
        oval(-29, -34, 10, 8, ink); oval(-29, -34, 8, 6, iron);
        if (swing < 0.65f) {
            oval(-29, -36, 7.5f, 7.5f, rgb(0xe84814));
            oval(-29, -36, 5.f, 5.f, gold);
            star(-29, -39, 6.f, paper, 4);
        }
        pop();
        // Big iron-rimmed spoked wheels
        for (float wx : {-18.f, 18.f}) {
            push(wx, -5, 1, wheelRot);
            oval(0, 0, 11, 11, ink); oval(0, 0, 8.5f, 8.5f, iron); oval(0, 0, 6.f, 6.f, wood);
            line(-7, 0, 7, 0, woodLit, 2.f); line(0, -7, 0, 7, woodLit, 2.f);
            oval(0, 0, 2.6f, 2.6f, gold);
            pop();
        }
        pop();
    }

    // === DLC「全员娘化整合包」3-View Anime Chibi Warrior Girl Renderer (ALL Units, Miners, Dragon & Bosses!) ===
    void moeHead3View(int k, int viewDir, C team, C light, C trim, float phase) {
        C hair, eye, ribbon;
        moePalette(k, hair, eye, ribbon);
        C hairDark = shade(hair, 0.72f);
        C skin = rgb(0xfff1e8);
        float sway = 2.6f * sinf(now * 6.5f + phase);

        // Flowing back hair / twin-tails / high ponytail!
        if (k == 0 || k == 11 || k == 15 || k == 19) {
            // Bouncy Twin-tails!
            if (viewDir == 0) {
                oval(-10, -8 + sway * 0.4f, 6.5f, 12.f, ink); oval(-10, -8 + sway * 0.4f, 5.f, 10.2f, hairDark);
                oval(-7, -17, 4.2f, 3.f, ribbon);
            } else {
                for (float s : {-1.f, 1.f}) {
                    oval(s * 13.5f + sway * 0.25f, -6, 5.8f, 12.5f, ink);
                    oval(s * 13.5f + sway * 0.25f, -6, 4.4f, 10.8f, hairDark);
                    oval(s * 10.5f, -16, 4.f, 3.f, ribbon);
                }
            }
        } else if (k == 2 || k == 9 || k == 13) {
            // High flowing ponytail with giant ribbon bow!
            float px = (viewDir == 0) ? -12.f : sway * 0.4f;
            oval(px, -9, 6.5f, 13.f, ink); oval(px, -9, 5.f, 11.2f, hairDark);
            oval(px * 0.6f, -18, 5.f, 3.2f, ribbon);
        } else if (viewDir != 1) {
            oval(viewDir == 0 ? -4.f : 0.f, -8, 12.5f, 13.5f, ink);
            oval(viewDir == 0 ? -4.f : 0.f, -8, 10.5f, 11.8f, hairDark);
        } else {
            oval(0, -8, 13.f, 13.f, ink); oval(0, -8, 11.f, 11.2f, hairDark);
        }

        // Round cute anime head
        oval(0, -11, 10.8f, 10.5f, ink);
        oval(0, -11, 9.2f, 9.0f, viewDir == 2 ? hair : skin);

        // Front / Side adorable big sparkling anime eyes & pink blush cheeks!
        if (viewDir == 0) {
            oval(4.5f, -10.5f, 2.7f, 3.1f, paper);
            oval(5.0f, -10.2f, 2.0f, 2.4f, eye);
            oval(5.2f, -10.7f, 1.1f, 1.3f, ink);
            oval(4.2f, -11.6f, 0.9f, 0.9f, paper);
            line(2.0f, -13.3f, 7.2f, -12.9f, ink, 1.5f);
            oval(3.2f, -6.8f, 2.5f, 1.3f, fade(rgb(0xff84a4), 0.62f));
        } else if (viewDir == 1) {
            for (float s : {-1.f, 1.f}) {
                float ex = s * 3.8f, ey = -10.2f;
                oval(ex, ey, 2.6f, 3.0f, paper);
                oval(ex, ey + 0.3f, 1.9f, 2.3f, eye);
                oval(ex, ey - 0.3f, 1.1f, 1.3f, ink);
                oval(ex - 0.7f, ey - 1.1f, 0.8f, 0.8f, paper);
                line(ex - 2.6f, ey - 2.6f, ex + 2.6f, ey - 2.3f, ink, 1.4f);
                oval(s * 6.0f, -6.8f, 2.2f, 1.2f, fade(rgb(0xff84a4), 0.58f));
            }
        }

        // Anime hair crown & bangs!
        if (viewDir == 2) {
            oval(0, -12, 10.2f, 10.f, hair);
            line(-7, -14, 7, -14, fade(paper, 0.35f), 1.8f);
            oval(0, -2, 6.f, 3.2f, ribbon); // cute back ribbon!
        } else {
            poly(hair, {{-10, -10}, {-9, -20}, {0, -22}, {9, -20}, {10, -10}, {6, -15}, {2, -10}, {-2, -15}, {-6, -10}});
            line(-7, -17, 7, -17, fade(paper, 0.35f), 1.5f);
        }

        // Iconic Class Headgear: Cat Ears, Bunny Ears, Miner Goggles+Ahoge, Witch Hat, Halo, Sakura Bonnet!
        if (k == 6 || k == 10) {
            for (float s : {-1.f, 1.f}) { poly(ink, {{s*4,-19},{s*10,-28},{s*10,-16}}); poly(hair, {{s*5,-19},{s*9,-26},{s*9,-17}}); }
        } else if (k == 8 || k == 9) {
            for (float s : {-1.f, 1.f}) { oval(s*5.5f, -25, 3.f, 7.5f, ink); oval(s*5.5f, -25, 2.f, 6.2f, paper); oval(s*5.5f, -24, 1.f, 3.8f, rgb(0xffa4be)); }
        } else if (k == minerKind) {
            oval(viewDir == 0 ? 3.f : -3.5f, -18, 3.6f, 2.8f, gold);
            if (viewDir != 0) oval(3.5f, -18, 3.6f, 2.8f, gold);
            oval(viewDir == 0 ? 3.f : -3.5f, -18, 2.1f, 1.7f, rgb(0x88ebff));
            if (viewDir != 0) oval(3.5f, -18, 2.1f, 1.7f, rgb(0x88ebff));
            line(0, -21, 4 + sway * 0.4f, -29, hair, 2.2f); // bouncy ahoge (呆毛)!
        } else if (k == 7 || k == 12) {
            oval(0, -18, 14.5f, 3.8f, ink); oval(0, -18, 12.5f, 2.6f, team);
            poly(ink, {{-9, -18}, {0, -34}, {9, -18}}); poly(team, {{-7, -18}, {0, -31}, {7, -18}});
            star(0, -23, 3.5f, gold, 4);
        } else if (k == wonderKind || k == 14) {
            ring(0, -25, 10.f, 3.2f, gold, 2.f);
            star(0, -24, 4.f, light, 4);
        } else if (k == keeper) {
            // Gothic sakura lace mobcap + crimson ribbon crown!
            oval(0, -20, 12.f, 4.8f, paper);
            mark(31, 0, -27, 20, ribbon, ink);
        } else {
            // White ruffled gothic lace headband + cute bow!
            oval(0, -19.5f, 9.5f, 3.f, paper);
            oval(-6.5f, -19.5f, 3.2f, 2.5f, ribbon); oval(6.5f, -19.5f, 3.2f, 2.5f, ribbon);
        }
    }

    // 炽焰赤龙娘 (Crimson Anime Dragon-Girl BOSS when DLC「全员娘化整合包」is ON!)
    void moeFireDragon(const Soldier &u, float scale = 1.f) {
        float flap = sinf(now * 6.2f + u.id);
        float hoverY = -64.f + 8.f * sinf(now * 3.1f + u.id);
        float anim = std::clamp(u.wind / 0.38f, 0.f, 1.f);
        float mirror = (u.face < 0) ? -1.f : 1.f;
        push(u.x, u.y, scale * 1.55f, 0, mirror);
        oval(0, 6, 42, 12, fade(ink, 0.42f));
        oval(0, 6, 34, 9, fade(rgb(0xff6b8b), 0.22f + 0.08f * flap));

        push(0, hoverY);
        C dress = u.flash > 0 ? paper : rgb(0xc9263e);
        C hair  = u.flash > 0 ? paper : rgb(0xff6b4a);
        float wLift = flap * 24.f;
        // Twin giant glowing crimson-gold dragon wings behind her!
        for (float s : {-1.f, 1.f}) {
            poly(ink, {{s*4, -8}, {s*48, -46 - wLift}, {s*34, -4 - wLift*0.4f}, {s*52, 8 - wLift*0.6f}, {s*12, 14}});
            poly(rgb(0xd93828), {{s*5, -8}, {s*44, -42 - wLift}, {s*31, -6 - wLift*0.4f}, {s*46, 6 - wLift*0.6f}, {s*12, 11}});
            line(s*5, -8, s*43, -41 - wLift, gold, 3.f);
        }
        // Cute sweeping spiked dragon tail with heart tip!
        float tw = 7.f * sinf(now * 5.2f);
        line(-6, 14, -34, 24 + tw, ink, 7.5f); line(-6, 14, -34, 24 + tw, rgb(0xd93828), 4.2f);
        oval(-37, 23 + tw, 5.5f, 5.f, gold);
        // Flowing flame-crimson anime hair
        oval(0, -14, 20, 26, ink); oval(0, -14, 17.5f, 23.5f, shade(hair, 0.78f));
        // Slender legs + dark thigh-high stockings
        for (float sx : {-5.f, 5.f}) {
            line(sx, 14, sx + 2, 34, ink, 6.f); line(sx, 14, sx + 2, 34, rgb(0xffe8de), 3.6f);
            line(sx + 1, 22, sx + 2, 34, rgb(0x281826), 3.8f);
        }
        // Crimson-gold cheongsam / gothic battle skirt
        poly(ink, {{-12, -8}, {12, -8}, {20, 18}, {-20, 18}});
        poly(dress, {{-10, -6}, {10, -6}, {17, 16}, {-17, 16}});
        line(-16, 14, 16, 14, gold, 2.5f);
        star(0, 3, 5.5f, gold, 4);
        // Cute Anime Dragon-Girl Head + Curved Gold Horns!
        oval(0, -22, 13.5f, 13.f, ink); oval(0, -22, 11.8f, 11.4f, rgb(0xfff1e8));
        for (float s : {-1.f, 1.f}) {
            oval(s * 4.6f, -21, 3.0f, 3.4f, paper); oval(s * 4.6f, -20.8f, 2.2f, 2.5f, rgb(0xffb824));
            oval(s * 4.6f, -21.2f, 1.2f, 1.4f, ink); oval(s * 4.0f, -22.2f, 0.9f, 0.9f, paper);
            oval(s * 7.6f, -17.5f, 2.6f, 1.4f, fade(rgb(0xff749c), 0.65f));
            poly(ink, {{s*6, -30}, {s*17, -46}, {s*12, -28}});
            poly(gold, {{s*7, -30}, {s*15, -43}, {s*11, -29}});
        }
        poly(hair, {{-13,-22},{-11,-34},{0,-36},{11,-34},{13,-22},{7,-27},{2,-21},{-2,-27},{-7,-21}});
        // Blazing fire breath when attacking!
        if (anim > 0.12f) {
            float bl = 46.f + 54.f * sinf(anim * 3.14159f);
            poly(fade(rgb(0xff420e), 0.72f), {{16, -12}, {16 + bl, -32}, {16 + bl * 1.15f, -10}, {16 + bl, 12}});
            poly(fade(rgb(0xffb830), 0.85f), {{16, -12}, {16 + bl * 0.72f, -24}, {16 + bl * 0.88f, -10}, {16 + bl * 0.72f, 4}});
            star(16 + bl * 0.8f, -10, 14.f * anim, rgb(0xffa4be), 6);
        }
        pop();
        float r = std::clamp(u.hp / std::max(1.f, u.maxhp), 0.f, 1.f);
        tile({-34, -108, 68, 10}, ink, 3);
        box(-32, -106, 64 * r, 6, rgb(0xff6b8b));
        pop();
    }

    // Full Moe-Girl Soldier Renderer (replaces ALL soldiers, miners & bosses when DLC「全员娘化整合包」is ON!)
    void moeSoldier(const Soldier &u, bool selected = false, float scale = 1) {
        int k = u.kind;
        if (k == dragonKind) { moeFireDragon(u, scale); return; }
        if (k == siegeCartKind) {
            siegeCart3View(u, scale);
            // Tiny cheering twin-tail artillery girl riding atop the floral siege carriage!
            push(u.x - u.face * 10.f * scale, u.y - 34.f * scale, scale * 0.72f, 0, u.face);
            moeHead3View(19, 0, rgb(0xff7ba4), paper, gold, u.phase);
            pop();
            return;
        }
        int viewDir = u.viewDir;
        float stride = sinf(u.phase) * u.pace;
        float bob = std::abs(cosf(u.phase)) * 3.4f * u.pace;
        float anim = std::clamp(u.wind / .38f, 0.f, 1.f);
        float swing = sinf(anim * 3.14159f);

        C team, light, dark, trim;
        factionPalette(u.side, team, light, dark, trim);
        C hair, eye, ribbon;
        moePalette(k, hair, eye, ribbon);
        C steel = u.flash > 0 ? paper : (u.vetRank >= 3 ? rgb(0xf5cd5c) : u.vetRank == 2 ? rgb(0xd4ecff) : rgb(0xeef2f8));
        if (u.vetRank >= 3) { trim = rgb(0xfff1a8); scale *= 1.09f; }
        else if (u.vetRank == 2) { trim = rgb(0x88ebff); scale *= 1.04f; }
        if (k == keeper) scale *= 1.48f;
        if (k == wonderKind) scale *= 1.22f;
        if (k == 1 || k == 14 || k == 5) scale *= 1.08f;

        float mirror = (viewDir == 0) ? u.face : 1.f;
        push(u.x, u.y, scale, 0, mirror);

        oval(0, 0, 20, 6.2f, fade(ink, .36f));
        if (u.vetRank >= 3 || k == wonderKind) {
            oval(0, 0, 25, 8.2f, fade(gold, 0.28f + 0.08f * sinf(now * 4.5f + u.id)));
            ring(0, 0, 24, 8.f, fade(rgb(0xffe990), 0.84f), 1.8f);
        } else if (u.vetRank == 2) ring(0, 0, 21, 7.f, fade(rgb(0x88ebff), 0.55f), 1.4f);
        if (selected) { ring(0, 0, 25, 8.2f, rgb(0xff9eb8), 2.6f); ring(0, 0, 28, 9.5f, ink, 1.1f); }
        if (u.defending) ring(0, 0, 22, 7.2f, fade(trim, .72f), 1.7f);
        if (u.ward > 0) { oval(0, -38, 28, 44, fade(mint, .18f)); ring(0, -38, 28, 44, mint, 1.8f); }

        bool ranged = (k == 2 || k == 9 || k == 13 || k == 15);
        int siegeTool = u.building ? 3 : (u.sieging && k == 5) ? 2 : (u.sieging && !ranged && k != keeper) ? ((u.id % 2 == 0) ? 1 : 2) : 0;
        bool flaming = (u.sieging && ranged);
        bool shielded = !u.building && !u.sieging && (k == 1 || k == 14 || k == wonderKind || u.block || (u.defending && !ranged && k != minerKind));
        float wave = 3.2f * sinf(now * 7.2f + u.id);

        // Slender Anime Legs + Thigh-High Stockings + Cute Boots!
        C skin = rgb(0xfff1e8);
        C stock = (u.side == 0) ? rgb(0x232638) : rgb(0x361d2b);
        for (float s : {-1.f, 1.f}) {
            float footX = (viewDir == 0) ? (s * (4.5f + stride * 9.5f)) : (s * 4.5f);
            float lift = (viewDir == 0) ? (std::max(0.f, s * cosf(u.phase)) * u.pace * 8.5f) : (std::max(0.f, s * stride) * 8.f);
            float hipX = (viewDir == 0) ? (s * 2.5f) : (s * 4.5f);
            float midX = (hipX + footX) * 0.5f;
            line(hipX, -28 - bob, midX, -15 - lift * 0.5f, ink, 6.4f);
            line(hipX, -28 - bob, midX, -15 - lift * 0.5f, skin, 3.8f);
            line(midX, -15 - lift * 0.5f, footX, -3 - lift, ink, 6.0f);
            line(midX, -15 - lift * 0.5f, footX, -3 - lift, stock, 3.6f);
            oval(footX + (viewDir == 0 ? 2.f : 0.f), -2.5f - lift, 4.8f, 2.8f, ink);
        }

        float leanX = (viewDir == 0) ? (u.block ? -2.5f : swing * 5.f) : 0.f;
        float leanRot = (viewDir == 0) ? (u.pace * 5.5f + swing * 6.5f - u.flash * 42.f) : (swing * (viewDir == 1 ? 4.f : -4.f));
        push(leanX, -bob + (u.block ? 2.5f : 0), 1, leanRot);

        // Back view weapons & cart drawn behind body
        if (viewDir == 2) {
            if (u.pushingCart) mineCart3View(2, u.phase);
            else {
                float handY = -43 - swing * 8.f, handX = ranged ? -10.f : 12.f;
                line(8, -48, handX, handY, ink, 5.8f); line(8, -48, handX, handY, skin, 3.2f);
                push(handX, handY); weapon3View(k, 2, swing, anim, team, light, siegeTool, flaming); pop();
                if (shielded) { push(-12, -41, .56f, -8); shield(ink); push(0,0,.82f); shield(k==14?gold:steel); pop(); pop(); }
            }
        }

        // Cute Fluttering Ribbon Sash / Gothic Bat-Wings (for Keeper/Dark classes) behind torso!
        if (k == keeper || k == 6 || k == 7) {
            for (float s : {-1.f, 1.f}) {
                poly(ink, {{s*4,-46},{s*22,-58+wave*0.6f},{s*16,-38+wave*0.3f}});
                poly(rgb(0x281e34), {{s*5,-46},{s*19,-55+wave*0.6f},{s*14,-40+wave*0.3f}});
            }
        } else if (viewDir == 0) {
            poly(ribbon, {{-5, -36}, {-21 - u.pace * 5, -20 + wave}, {-14, -15 + wave}, {-2, -31}});
        }

        // Fluffy Gothic-Lolita Pleated Battle Skirt with White Lace Hem!
        C dressCol = (k == minerKind) ? rgb(0x8c5a3c) : (k == wonderKind) ? rgb(0xe8c46d) : (u.flash > 0 ? paper : team);
        float skW = (viewDir == 0) ? 14.5f : 16.5f;
        poly(ink, {{-9, -39}, {9, -39}, {skW + 2, -21}, {-skW - 2, -21}});
        poly(dressCol, {{-7.5f, -38}, {7.5f, -38}, {skW, -23}, {-skW, -23}});
        // White ruffled lace petticoat edge
        for (int r = -3; r <= 3; ++r) oval(r * (skW * 0.28f), -22.5f, 3.8f, 2.5f, paper);
        // Cute cinched upper bodice + chest bow!
        float tw = (viewDir == 0) ? 8.2f : 9.8f;
        poly(ink, {{-tw - 1.5f, -55}, {tw + 1.5f, -55}, {7.5f, -37}, {-7.5f, -37}});
        poly(k == 4 || k == 14 ? paper : dressCol, {{-tw, -53.5f}, {tw, -53.5f}, {6.2f, -38}, {-6.2f, -38}});
        if (viewDir != 2) {
            poly(paper, {{-5.5f, -53.5f}, {0, -45}, {5.5f, -53.5f}});
            oval(-3.2f, -47, 3.f, 2.2f, ribbon); oval(3.2f, -47, 3.f, 2.2f, ribbon); oval(0, -47, 1.8f, 1.8f, gold);
        } else {
            // Giant back waist ribbon bow!
            oval(-5.5f, -38, 5.f, 3.2f, ribbon); oval(5.5f, -38, 5.f, 3.2f, ribbon); oval(0, -38, 2.6f, 2.6f, gold);
        }

        // Adorable Expressive Anime Girl Head!
        push(0, -54, 1.08f, viewDir == 0 ? (-u.pace * 3.5f + stride * 2.2f + swing * 4.f) : 0);
        moeHead3View(k, viewDir, team, light, trim, u.phase);
        pop();

        // Front / Side weapon hand + shield or wooden gold minecart!
        if (u.pushingCart && viewDir != 2) {
            if (viewDir == 0) {
                line(4, -48, 15, -28, ink, 5.8f); line(4, -48, 15, -28, skin, 3.2f);
                mineCart3View(0, u.phase);
            } else {
                line(-9, -48, -9, -8, ink, 5.4f); line(9, -48, 9, -8, ink, 5.4f);
                mineCart3View(1, u.phase);
            }
        } else if (viewDir == 0) {
            float handX = 11.f + swing * 5.5f - stride * 2.f, handY = -43.f + (u.block ? 3.f : 0.f);
            line(4, -49, handX, handY, ink, 5.8f); line(4, -49, handX, handY, skin, 3.2f);
            push(handX, handY); weapon3View(k, 0, swing, anim, team, light, siegeTool, flaming); pop();
            if (shielded) {
                push(u.block || u.defending ? 13 : -4, -41, .58f, u.block ? -7 : 4);
                shield(ink); push(0,0,.84f); shield(k==14?gold:steel); pop(); push(0,0,.68f); shield(team); pop(); star(0,0,8,ribbon,4); pop();
            }
        } else if (viewDir == 1) {
            float handX = 12.f - swing * 6.f, handY = -43.f + swing * 5.f;
            line(9, -49, handX, handY, ink, 5.8f); line(9, -49, handX, handY, skin, 3.2f);
            push(ranged && siegeTool == 0 ? 0.f : handX, ranged && siegeTool == 0 ? -42.f : handY);
            weapon3View(k, 1, swing, anim, team, light, siegeTool, flaming); pop();
            if (shielded) {
                push(u.defending || u.block ? -3 : -10, -40, .60f, 0);
                shield(ink); push(0,0,.84f); shield(k==14?gold:steel); pop(); push(0,0,.68f); shield(team); pop(); star(0,0,8,ribbon,4); pop();
            }
        }

        if (swing > 0.42f && !ranged) {
            C arcCol = (siegeTool == 1) ? rgb(0xff9c2a) : rgb(0xffb8d0);
            for (int j = 0; j < 8; j++) {
                if (viewDir == 0) {
                    float a = j * .22f - .55f;
                    line(8 + cosf(a) * 36, -42 + sinf(a) * 36, 8 + cosf(a + .22f) * 36, -42 + sinf(a + .22f) * 36, fade(arcCol, swing * .90f), j * .5f);
                } else {
                    float a = (viewDir == 1 ? 0.25f : -2.75f) + j * .34f;
                    line(cosf(a) * 28, (viewDir == 1 ? -34 : -54) + sinf(a) * 18, cosf(a + .34f) * 28, (viewDir == 1 ? -34 : -54) + sinf(a + .34f) * 18, fade(arcCol, swing * .90f), j * .5f);
                }
            }
        }
        if (k == minerKind && u.mining && swing > 0.5f) star(viewDir == 0 ? 22.f : 0.f, -30.f, 8.f * swing, gold, 5);
        pop();
        if (u.stun > 0) { oval(0, -42, 22, 36, fade(blue, .35f)); mark(22, 0, -76, 26, paper, blue); }
        pop();
    }

    // Semi-realistic 3-View Soldier Renderer (Side=0, Front=1, Back=2) with full 3-view combat, defense & mining!
    void soldier(const Soldier &u, bool selected = false, float scale = 1) {
        if (moeMode) { moeSoldier(u, selected, scale); return; }
        int k = u.kind;
        if (k == dragonKind) { fireDragon(u, scale); return; }
        if (k == siegeCartKind) { siegeCart3View(u, scale); return; }
        int viewDir = u.viewDir; // 0=Side, 1=Front, 2=Back
        float stride = sinf(u.phase) * u.pace;
        float bob = std::abs(cosf(u.phase)) * 3.2f * u.pace;
        float anim = std::clamp(u.wind / .38f, 0.f, 1.f);
        float swing = sinf(anim * 3.14159f);

        C team, light, dark, trim;
        factionPalette(u.side, team, light, dark, trim);
        C steel = u.flash > 0 ? paper : (u.side == 1 ? rgb(0x5d6270) : u.side == 2 ? rgb(0x708074) : u.side == 3 ? rgb(0x6c6582) : rgb(0xa8bdd2));
        // Veteran Visual Evolution: Veteran (silver sheen) -> Elite (radiant bright silver-cyan) -> Golden Champion (gilded gold plate!)
        if (u.flash <= 0 && u.vetRank >= 3) {
            steel = rgb(0xf2c64d);
            trim = rgb(0xfff1a8);
            light = rgb(0xffe785);
            scale *= 1.09f;
        } else if (u.flash <= 0 && u.vetRank == 2) {
            steel = rgb(0xd4ecff);
            trim = rgb(0x88ebff);
            scale *= 1.04f;
        } else if (u.flash <= 0 && u.vetRank == 1) {
            steel = rgb(0xc4d4e4);
        }
        if (k == keeper) { steel = rgb(0xcf813b); scale *= 1.55f; }
        if (k == wonderKind) {
            if (u.flash <= 0) { steel = rgb(0xf8e5a0); trim = rgb(0xfff5c0); light = rgb(0x9ce8ff); }
            scale *= 1.24f;
        }
        if (k == 1 || k == 14 || k == 5) scale *= 1.12f;
        if (k == minerKind) scale *= 0.96f;

        float mirror = (viewDir == 0) ? u.face : 1.f;
        push(u.x, u.y, scale, 0, mirror);

        // Ground shadow & status auras
        oval(0, 0, 21, 6.5f, fade(ink, .38f));
        if (u.vetRank >= 3 || k == wonderKind) {
            oval(0, 0, 26, 8.5f, fade(gold, 0.28f + 0.08f * sinf(now * 4.5f + u.id)));
            ring(0, 0, 25, 8.2f, fade(k == wonderKind ? rgb(0xffe990) : gold, 0.84f), 1.9f);
        } else if (u.vetRank == 2) {
            ring(0, 0, 22, 7.2f, fade(rgb(0x88ebff), 0.55f), 1.4f);
        }
        if (selected) { ring(0, 0, 26, 8.5f, gold, 2.8f); ring(0, 0, 29, 10, ink, 1.2f); }
        if (u.defending) {
            // Castle defense advantage golden rampart aura!
            oval(0, 0, 23, 7.5f, fade(trim, .20f));
            ring(0, 0, 23, 7.5f, fade(trim, .72f), 1.8f);
        }
        if (u.ward > 0) { oval(0, -38, 28, 44, fade(mint, .18f)); ring(0, -38, 28, 44, mint, 1.8f); }
        if (u.station >= 0) mark(36, -18, -84, 22, gold, ink);
        if (u.fury > 0) ring(0, 0, 24, 8, red, 2);
        if (u.dash > 0) for (int i = 0; i < 4; i++) line(-80, -24 - i * 6, 0, -24 - i * 6, mint, 2);

        bool ranged = (k == 2 || k == 9 || k == 13 || k == 15);
        int siegeTool = 0;
        if (u.building) siegeTool = 3; // Builder / Mason hammer when reconstructing castles!
        else if (u.sieging && k==5) siegeTool=2;
        else if (u.sieging && !ranged && k != keeper) siegeTool = (u.id % 2 == 0) ? 1 : 2; // Torches & Siege Hammers!
        bool flaming = (u.sieging && ranged);
        bool shielded = !u.building && !u.sieging && (k == 1 || k == 14 || k == wonderKind || u.block || (u.defending && !ranged && k != minerKind));
        float wave = 2.8f * sinf(now * 6.5f + u.id);

        // --- FLOWING HOLLOW-KNIGHT / SILKSONG SILK CLOAK TRAIL (graceful dynamic cloth, never stiff!) ---
        if (k != minerKind && k != 5) {
            float sway = (3.5f + 7.5f * u.pace + 5.f * swing) * sinf(now * 7.2f + u.id * 1.3f);
            float trailX = (viewDir == 0) ? (-16.f - 9.f * u.pace - 4.f * swing) : (sway * 0.45f);
            C cloakBase = (u.vetRank >= 3) ? rgb(0xd9a844) : shade(team, 0.72f);
            C cloakEdge = (u.vetRank >= 3) ? rgb(0xfff0b2) : shade(light, 0.92f);
            if (viewDir == 0) {
                poly(ink, {{-4, -49 - bob}, {trailX - 4, -15 + sway * 0.35f}, {trailX + 7, -11 + sway * 0.25f}, {4, -34 - bob}});
                poly(cloakBase, {{-3, -47 - bob}, {trailX - 2, -17 + sway * 0.35f}, {trailX + 5, -13 + sway * 0.25f}, {2, -35 - bob}});
                line(-3, -47 - bob, trailX - 2, -17 + sway * 0.35f, fade(cloakEdge, 0.72f), 1.6f);
            } else {
                poly(ink, {{-10, -49 - bob}, {10, -49 - bob}, {14 + sway * 0.3f, -13}, {-14 + sway * 0.3f, -13}});
                poly(cloakBase, {{-8, -47 - bob}, {8, -47 - bob}, {12 + sway * 0.3f, -15}, {-12 + sway * 0.3f, -15}});
            }
        }

        // --- LEGS (proportional semi-realistic boots & greaves) ---
        if (viewDir == 0) {
            for (float s : {-1.f, 1.f}) {
                float foot = s * (5.5f + stride * 10.f);
                float lift = std::max(0.f, s * cosf(u.phase)) * u.pace * 9.f;
                float knee = foot * .48f + 3.5f + lift * .35f;
                line(s * 3.f, -31 - bob, knee, -16 - lift * .55f, ink, 8.5f);
                line(knee, -16 - lift * .55f, foot, -3 - lift, ink, 7.5f);
                line(s * 3.f, -31 - bob, knee, -16 - lift * .55f, dark, 4.5f);
                line(knee, -16 - lift * .55f, foot, -5 - lift, steel, 4.f);
                oval(foot + 2.5f, -3 - lift, 6.f, 3.4f, ink);
            }
        } else {
            for (float s : {-1.f, 1.f}) {
                float lift = std::max(0.f, s * stride) * 8.5f;
                float hipX = s * 5.2f;
                line(hipX, -31 - bob, hipX, -16 - lift * .6f, ink, 8.5f);
                line(hipX, -16 - lift * .6f, hipX, -3 - lift, ink, 7.8f);
                line(hipX, -31 - bob, hipX, -16 - lift * .6f, dark, 4.8f);
                line(hipX, -16 - lift * .6f, hipX, -5 - lift, viewDir == 2 ? dark : steel, 4.2f);
                oval(hipX, -2.5f - lift, 5.f, 3.2f, ink);
            }
        }

        // --- TORSO + ARMS + HEAD (z-ordered per view!) ---
        float leanX = (viewDir == 0) ? (u.block ? -3.f : swing * 5.5f) : 0.f;
        float leanRot = (viewDir == 0) ? (u.pace * 6.5f + swing * 7.f - u.flash * 48.f) : (swing * (viewDir == 1 ? 4.f : -4.f));
        push(leanX, -bob + (u.block ? 3 : 0), 1, leanRot);

        if (viewDir == 2) {
            // BACK VIEW: weapon & shield (or gold minecart!) live in front of body (drawn BEFORE torso/cloak!)
            if (u.pushingCart) {
                mineCart3View(2, u.phase);
            } else {
                float handY = -44 - swing * 8.f;
                float handX = ranged ? -11.f : 13.f;
                line(9, -50, handX, handY, ink, 7.f);
                line(9, -50, handX, handY, steel, 3.8f);
                push(handX, handY);
                weapon3View(k, 2, swing, anim, team, light, siegeTool, flaming);
                pop();
                if (shielded) {
                    push(-13, -42, (k == 1 || k == 14) ? .68f : .54f, -8);
                    shield(ink); push(0, 0, .82f); shield(k == 14 ? gold : steel); pop();
                    pop();
                }
            }
        }

        // Back cloak behind torso (in Front & Side views)
        if (viewDir == 0) {
            poly(ink, {{-5, -56}, {-23 - u.pace * 6, -24 + wave}, {-14, -18 + wave}, {2, -32}});
            poly(team, {{-5, -54}, {-20 - u.pace * 6, -25 + wave}, {-14, -21 + wave}, {1, -33}});
            line(-18 - u.pace * 5, -25 + wave, -6, -46, light, 1.8f);
        } else if (viewDir == 1) {
            poly(ink, {{-12, -56}, {-17, -20 + wave * .5f}, {17, -20 - wave * .5f}, {12, -56}});
            poly(dark, {{-10, -54}, {-14.5f, -22 + wave * .5f}, {14.5f, -22 - wave * .5f}, {10, -54}});
        }

        // Heroic Armored Torso (broad shoulders -> tapered waist -> tassets)
        float sw = (viewDir == 0) ? 10.5f : 13.f;
        float ww = (viewDir == 0) ? 8.5f : 9.5f;
        poly(ink, {{-sw - 2, -58}, {sw + 2, -58}, {ww + 2, -30}, {-ww - 2, -30}});
        poly(k == minerKind ? rgb(0x7c5433) : team, {{-sw, -56}, {sw, -56}, {ww, -32}, {-ww, -32}});
        if (viewDir != 2) {
            // Chestplate sheen & faction heraldic surcoat stripe
            poly(fade(steel, 0.72f), {{-sw + 2, -55}, {sw - 2, -55}, {ww - 2, -40}, {-ww + 2, -40}});
            if (viewDir == 1) {
                box(-2.2f, -55, 4.4f, 22, team);
                star(0, -47, 4.2f, trim, 4);
            } else {
                line(-5, -53, 5, -53, light, 2.2f);
            }
        }
        // Belt & buckle
        box(-ww - 1, -36, (ww + 1) * 2, 4.2f, ink);
        box(viewDir == 0 ? 1 : -2.5f, -35.5f, 5, 3.2f, trim);

        // Pauldrons (shoulders)
        if (viewDir == 0) {
            oval(-5, -53, 7.2f, 6.2f, ink); oval(-5, -53, 5.2f, 4.4f, steel);
        } else {
            for (float s : {-1.f, 1.f}) {
                oval(s * 12.f, -53, 6.5f, 5.8f, ink);
                oval(s * 12.f, -53, 4.6f, 4.0f, steel);
                oval(s * 12.f, -54.5f, 2.5f, 1.6f, light);
            }
        }

        // Back View: full billowing faction cape, quiver, or miner ore sack!
        if (viewDir == 2) {
            if (k == minerKind) {
                tile({-9.5f, -54, 19, 21}, ink, 4);
                box(-7.5f, -52, 15, 17, rgb(0x9b5a27));
                if (u.hasBag) {
                    oval(-3, -52, 4.5f, 4.f, gold); oval(3.5f, -51, 4.2f, 3.8f, rgb(0xffe77a));
                    star(0, -54, 4, paper, 4);
                }
            } else {
                poly(ink, {{-12.5f, -56}, {12.5f, -56}, {16.f, -18 + wave}, {0, -14 + wave * .5f}, {-16.f, -18 - wave}});
                poly(team, {{-10.5f, -54}, {10.5f, -54}, {13.8f, -20 + wave}, {0, -16.5f + wave * .5f}, {-13.8f, -20 - wave}});
                line(-12.5f, -21 - wave, 12.5f, -21 + wave, trim, 2.f);
                star(0, -40, 5.5f, trim, 4);
                if (k == 2 || k == 9) {
                    // Quiver strapped across back!
                    line(-6, -55, 7, -34, ink, 7); line(-6, -55, 7, -34, rgb(0x8e5630), 4);
                    for (int a = -1; a <= 1; a++) oval(-7 + a * 2.2f, -57, 1.8f, 2.8f, paper);
                }
            }
        } else if (viewDir == 0 && k == minerKind && u.hasBag) {
            // Miner side ore sack on back
            tile({-20, -53, 15, 19}, ink, 3); box(-18, -51, 11, 15, rgb(0x9b5a27));
            oval(-14, -52, 4.2f, 3.8f, gold); oval(-10, -50, 3.5f, 3.2f, paper);
        }

        // Head & Helmet (proportional, 3-view!)
        push(0, -58, 1, viewDir == 0 ? (-u.pace * 4 + stride * 2.5f + swing * 4) : 0);
        head3View(k, viewDir, u.side, team, light, dark, steel, trim);
        pop();

        // Front & Side weapon arm + shield (or wooden gold minecart!)
        if (u.pushingCart && viewDir != 2) {
            if (viewDir == 0) {
                line(4, -50, 15, -28, ink, 7.f); line(4, -50, 15, -28, rgb(0xc28a5c), 3.6f);
                mineCart3View(0, u.phase);
            } else {
                line(-10, -50, -10, -8, ink, 6.5f); line(10, -50, 10, -8, ink, 6.5f);
                mineCart3View(1, u.phase);
            }
        } else if (viewDir == 0) {
            float handX = 12.f + swing * 5.5f - stride * 2.5f;
            float handY = -44.f + (u.block ? 3.f : 0.f);
            line(4, -51, handX, handY, ink, 7.2f);
            line(4, -51, handX, handY, steel, 3.6f);
            push(handX, handY);
            weapon3View(k, 0, swing, anim, team, light, siegeTool, flaming);
            pop();
            if (shielded) {
                push(u.block || u.defending ? 14 : -4, -42, (k == 1 || k == 14) ? .70f : .56f, u.block ? -7 : 4);
                shield(ink); push(0, 0, .84f); shield(k == 14 ? gold : steel); pop();
                push(0, 0, .68f); shield(team); pop(); star(0, 0, 9, trim, 4);
                pop();
            } else if ((k == 6 || k == 10) && siegeTool == 0) {
                push(-8, -44); weapon3View(k, 0, swing * 0.85f, anim, team, light); pop();
            }
        } else if (viewDir == 1) {
            // Front view weapon hand + shield across front
            float handX = 13.f - swing * 6.f;
            float handY = -44.f + swing * 5.f;
            line(11, -51, handX, handY, ink, 7.f);
            line(11, -51, handX, handY, steel, 3.5f);
            push(ranged && siegeTool == 0 ? 0.f : handX, ranged && siegeTool == 0 ? -43.f : handY);
            weapon3View(k, 1, swing, anim, team, light, siegeTool, flaming);
            pop();
            if (shielded) {
                // Castle wall front shield-wall posture!
                push(u.defending || u.block ? -3 : -11, -41, (k == 1 || k == 14) ? .72f : .58f, 0);
                shield(ink); push(0, 0, .84f); shield(k == 14 ? gold : steel); pop();
                push(0, 0, .68f); shield(team); pop(); star(0, 0, 9, trim, 4);
                pop();
            } else if ((k == 6 || k == 10) && siegeTool == 0) {
                push(-13, -44); weapon3View(k, 1, swing * 0.8f, anim, team, light); pop();
            }
        }

        // Dynamic 3-View Melee Slash Arc (fire-gold arc when torching walls, steel-white otherwise!)
        if (swing > 0.42f && !ranged) {
            C arcCol = (siegeTool == 1) ? rgb(0xff9c2a) : (siegeTool >= 2) ? gold : paper;
            for (int j = 0; j < 8; j++) {
                if (viewDir == 0) {
                    float a = j * .22f - .55f;
                    line(8 + cosf(a) * 38, -44 + sinf(a) * 38, 8 + cosf(a + .22f) * 38, -44 + sinf(a + .22f) * 38, fade(arcCol, swing * .90f), j * .52f);
                } else if (viewDir == 1) {
                    float a = 0.25f + j * .34f;
                    line(cosf(a) * 30, -34 + sinf(a) * 19, cosf(a + .34f) * 30, -34 + sinf(a + .34f) * 19, fade(arcCol, swing * .90f), j * .52f);
                } else {
                    float a = -2.75f + j * .34f;
                    line(cosf(a) * 30, -56 + sinf(a) * 19, cosf(a + .34f) * 30, -56 + sinf(a + .34f) * 19, fade(arcCol, swing * .90f), j * .52f);
                }
            }
        }

        // Mining spark when miner swings pickaxe!
        if (k == minerKind && u.mining && swing > 0.5f) {
            float sx = viewDir == 0 ? 22.f : 0.f;
            float sy = viewDir == 1 ? -16.f : viewDir == 2 ? -64.f : -30.f;
            star(sx, sy, 8.f * swing, gold, 5);
        }

        pop(); // end torso push

        if (u.stun > 0) { oval(0, -42, 22, 36, fade(blue, .35f)); mark(22, 0, -76, 26, paper, blue); }
        if (u.block || (u.defending && swing <= 0.1f && !ranged)) {
            ring(viewDir == 0 ? 15 : 0, -42, viewDir == 0 ? 9 : 17, 22, fade(light, .55f), 1.8f);
        }
        if (u.hp < u.maxhp || selected || k == keeper) {
            box(-17, -92, 34, 6, ink);
            box(-15, -90, 30 * std::clamp(u.hp / std::max(1.f, u.maxhp), 0.f, 1.f), 2.5f, u.side == 0 ? mint : team);
        }
        if (selected) {
            float y = -102 + sinf(6 * now) * 3;
            poly(gold, {{-9, y - 9}, {9, y - 9}, {0, y + 2}});
        }
        pop();
    }

    // Glossy Circular Liquid-Level Squad Medallion (圆形液体水平面兵力徽章 — stacks neatly like cards!)
    // As soldier count / HP drops, the luminous liquid surface lowers smoothly with an animated water meniscus wave!
    void liquidOrb(float cx, float cy, float rad, float fillRatio, C liquidCol, int icon, int count,
                   bool active, bool hot, int stackBadge = 0, bool isMiner = false, int vetRank = 0) {
        float fill = std::clamp(fillRatio, 0.f, 1.f);
        float rIn = std::max(4.f, rad - 2.6f);

        // Card-stack drop shadow so overlapping medallions read cleanly like stacked tokens
        oval(cx + 2.2f, cy + 3.2f, rad + 2.4f, rad + 2.4f, fade(ink, 0.72f));
        if (active) oval(cx, cy, rad + 4.5f, rad + 4.5f, fade(gold, 0.34f));

        // Dark crystal-vial interior backing
        oval(cx, cy, rad, rad, rgb(0x070d18, 0.96f));
        oval(cx, cy, rIn, rIn, rgb(0x0c1626, 0.96f));

        // Luminous Liquid Volume clipped precisely inside the circular vessel with animated horizontal wave!
        if (fill > 0.01f) {
            float baseWy = cy + rIn - 2.f * rIn * fill;
            float waveAmp = (fill > 0.05f && fill < 0.95f) ? std::min(2.2f, rad * 0.10f) : 0.f;
            C deepCol = shade(liquidCol, 0.52f);
            C midCol  = shade(liquidCol, 0.88f);
            C topCol  = {std::min(1.f, liquidCol.r + 0.24f), std::min(1.f, liquidCol.g + 0.26f), std::min(1.f, liquidCol.b + 0.22f), 0.96f};
            const int segs = 24;
            glDisable(GL_TEXTURE_2D);
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= segs; ++i) {
                float u = -1.f + 2.f * i / float(segs);
                float dx = u * rIn;
                float chord = std::sqrt(std::max(0.f, rIn * rIn - dx * dx));
                float yBot = cy + chord;
                float yTop = cy - chord;
                float wave = waveAmp * sinf(u * 4.4f + now * 4.6f + cx * 0.04f);
                float ySurf = std::clamp(baseWy + wave, yTop, yBot);
                glColor4f(deepCol.r, deepCol.g, deepCol.b, 0.95f);
                glVertex2f(cx + dx, yBot);
                glColor4f(midCol.r, midCol.g, midCol.b, 0.93f);
                glVertex2f(cx + dx, ySurf);
            }
            glEnd();

            // Crisp bright meniscus waterline ("水平面" shimmer) across the liquid surface!
            if (fill < 0.98f) {
                glLineWidth(std::max(1.4f, rad * 0.09f));
                glBegin(GL_LINE_STRIP);
                for (int i = 0; i <= segs; ++i) {
                    float u = -1.f + 2.f * i / float(segs);
                    float dx = u * rIn;
                    float chord = std::sqrt(std::max(0.f, rIn * rIn - dx * dx));
                    float yBot = cy + chord, yTop = cy - chord;
                    float wave = waveAmp * sinf(u * 4.4f + now * 4.6f + cx * 0.04f);
                    float ySurf = baseWy + wave;
                    if (ySurf >= yTop + 0.4f && ySurf <= yBot - 0.4f) {
                        glColor4f(topCol.r, topCol.g, topCol.b, 0.95f);
                        glVertex2f(cx + dx, ySurf);
                    }
                }
                glEnd();
            }

            // Delicate rising liquid bubbles inside fluid
            if (fill > 0.24f && rad >= 13.f) {
                for (int b = 0; b < 3; ++b) {
                    float bp = fmodf(now * (0.45f + b * 0.17f) + b * 0.37f + cx * 0.01f, 1.f);
                    float bx = cx + (b - 1) * rIn * 0.36f + sinf(now * 3.f + b) * 1.4f;
                    float by = cy + rIn * 0.72f - bp * (rIn * 1.35f * fill);
                    float bd = range(bx - cx, by - cy);
                    if (by > baseWy + 2.f && bd < rIn - 2.5f) {
                        oval(bx, by, 1.5f, 1.5f, fade(paper, 0.42f * (1.f - bp)));
                    }
                }
            }
        }

        // Glass vial specular reflection arc at upper-left
        oval(cx - rad * 0.26f, cy - rad * 0.34f, rad * 0.36f, rad * 0.19f, fade(paper, 0.20f));

        // Metallic circular bezel ring (upgrades to radiant gold bezel for Golden Champion veterans!)
        C rimCol = (vetRank >= 3) ? rgb(0xffe070) : active ? gold : hot ? paper : isMiner ? gold : fade(liquidCol, 0.92f);
        ring(cx, cy, rad, rad, ink, 3.2f);
        ring(cx, cy, rad, rad, rimCol, (active || vetRank >= 3) ? 2.4f : 1.7f);
        ring(cx, cy, rIn, rIn, fade(paper, active ? 0.42f : 0.22f), 1.0f);

        // Crisp Veteran Rank Stars gleaming along top arc (★ 老兵 / ★★ 精锐 / ★★★ 黄金士兵!)
        if (vetRank > 0 && rad >= 14.f) {
            int stars = std::clamp(vetRank, 1, 3);
            C stCol = (vetRank >= 3) ? rgb(0xffe46b) : (vetRank == 2 ? rgb(0x8beeff) : paper);
            for (int si = 0; si < stars; ++si) {
                float sx = cx + (si - (stars - 1) * 0.5f) * (rad * 0.42f);
                float sy = cy - rad - 1.5f + std::abs(si - (stars - 1) * 0.5f) * 2.5f;
                star(sx, sy, 5.2f, ink, 5);
                star(sx, sy, 3.8f, stCol, 5);
            }
        }

        // Crisp unit emblem silhouette centered inside orb
        mark(icon, cx, cy - rad * 0.06f, rad * 0.96f, paper, fade(ink, 0.85f));

        // Compact remaining soldier count pill at bottom rim
        if (count >= 0 && rad >= 14.f) {
            float pw = std::max(22.f, rad * 1.05f), ph = std::max(13.f, rad * 0.58f);
            tile({cx - pw * 0.5f, cy + rad - ph * 0.58f, pw, ph}, rgb(0x060b14, 0.94f), 4.f);
            g.drawRectOutline(cx - pw * 0.5f, cy + rad - ph * 0.58f, pw, ph, fade(rimCol, 0.85f), 1.f);
            label(to_string(count), cx, cy + rad - ph * 0.08f, std::max(10.f, rad * 0.55f), active ? gold : paper);
        }

        // Optional stacked-card count badge (×N) at upper-right!
        if (stackBadge > 1) {
            float bx = cx + rad * 0.72f, by = cy - rad * 0.72f;
            oval(bx, by, 10.5f, 10.5f, ink);
            oval(bx, by, 9.0f, 9.0f, gold);
            label("×" + to_string(stackBadge), bx, by, 11.f, ink);
        }
    }

    // Hollow Knight / Silksong Miniature Draggable Squad Pennant Flag (小旗子 — 取代笨重大圆框，拉到哪里走哪里!)
    void squadPennant(float cx, float cy, float fillRatio, C silkCol, int icon, int count,
                      bool active, bool hot, bool isMiner = false, int vetRank = 0, float tiltDeg = 0.f) {
        float fl = std::clamp(fillRatio, 0.f, 1.f);
        float wv = 3.2f * sinf(now * 5.6f + cx * 0.04f);
        C rim = (vetRank >= 3) ? rgb(0xffe484) : active ? crown::Palette::GoldAccent : hot ? crown::Palette::IvoryText : isMiner ? gold : fade(silkCol, 0.92f);
        C clothDark = shade(silkCol, 0.42f);
        C clothMid  = shade(silkCol, 0.76f);

        push(cx, cy, (active || hot) ? 1.12f : 1.0f, tiltDeg);
        // Subtle contact anchor shadow + tiny luminous selection pin (NO big round circles!)
        oval(0, 12, 10.f, 3.2f, fade(ink, 0.48f));
        if (active || hot) {
            oval(12, -18, 22.f, 16.f, fade(active ? gold : silkCol, 0.22f));
        }

        // Slender ink & silver flagpole + Hollow-Knight diamond finial
        line(-10, 12, -10, -40, ink, 4.2f);
        line(-10, 11, -10, -39, active ? gold : crown::Palette::IvoryText, 1.8f);
        g.drawDiamond(-10, -42, 4.2f, active ? gold : rgb(0x101826), rim, 1.2f);

        // Graceful waving swallowtail silk pennant cloth
        poly(ink, {{-9, -39}, {30, -35 + wv * 0.7f}, {22, -23 + wv * 0.5f}, {30, -11 + wv * 0.7f}, {-9, -13}});
        poly(clothDark, {{-8, -37}, {27, -33 + wv * 0.7f}, {20, -23 + wv * 0.5f}, {27, -13 + wv * 0.7f}, {-8, -15}});
        poly(clothMid,  {{-8, -37}, {25, -33 + wv * 0.7f}, {18, -23 + wv * 0.5f}, {14, -18 + wv * 0.3f}, {-8, -21}});
        // Delicate ivory/gold hairline banner trim
        line(-8, -37, 27, -33 + wv * 0.7f, fade(rim, 0.85f), 1.3f);
        line(-8, -15, 27, -13 + wv * 0.7f, fade(rim, 0.65f), 1.1f);

        // Crisp troop weapon glyph inside pennant
        mark(icon, 5.f, -25.f + wv * 0.25f, 17.5f, crown::Palette::IvoryText, clothDark);

        // Slender HP silk filament tucked cleanly right under the banner
        box(-8, -9, 32, 3.5f, rgb(0x060a12, 0.90f));
        box(-7, -8.2f, 30 * fl, 2.0f, fl > 0.35f ? (active ? gold : silkCol) : red);

        // Compact remaining count tag at bottom-left of pole
        if (count >= 0) {
            tile({-16, 1, 22, 13}, rgb(0x070c16, 0.92f), 3.f);
            g.drawRectOutline(-16, 1, 22, 13, fade(rim, 0.72f), 0.9f);
            label(to_string(count), -5, 7.5f, 10.5f, active ? gold : crown::Palette::IvoryText);
        }

        // Tiny Veteran Stars gleaming above the flagpole
        if (vetRank > 0) {
            int st = std::clamp(vetRank, 1, 3);
            C sc = (vetRank >= 3) ? rgb(0xffe578) : (vetRank == 2 ? rgb(0x88ebff) : crown::Palette::IvoryText);
            for (int i = 0; i < st; ++i) star(4.f + i * 9.f, -44.f, 3.8f, sc, 4);
        }
        pop();
    }

    // Hand-inked Hollow Knight / Silksong stylized Treasure Chest behind every Wild Monster!
    void drawTreasureChest(float x, float y, bool looted, C accent) {
        push(x, y, 1.f);
        oval(0, 6, 22, 7, fade(ink, 0.45f));
        if (!looted) {
            float glow = 0.55f + 0.45f * sinf(now * 3.8f + x * 0.05f);
            oval(0, -8, 28, 18, fade(gold, 0.16f * glow));
            oval(0, -8, 18, 12, fade(accent, 0.18f * glow));
            // Chest body (aged oak + antique iron/gold straps)
            tile({-16, -15, 32, 20}, ink, 3);
            tile({-14, -13, 28, 16}, rgb(0x4b2f21), 2);
            box(-14, -14, 28, 7, rgb(0x69422e));
            for (float bx : {-10.f, 7.f}) box(bx, -14, 3.5f, 17, gold);
            box(-15, -7, 30, 2.5f, ink);
            tile({-4, -9, 8, 7}, gold, 1.5f);
            star(-12, -20 - 4 * glow, 5.f * glow, gold, 4);
            star(13, -17 + 3 * glow, 4.f * glow, rgb(0xa8e8ff), 4);
        } else {
            // Opened empty relic chest
            tile({-15, -8, 30, 12}, fade(ink, 0.65f), 2);
            tile({-13, -6, 26, 8}, rgb(0x28201c, 0.72f), 2);
            box(-13, -11, 26, 4, rgb(0x4a3428, 0.7f));
        }
        pop();
    }

    // All 10 Wild Monsters transformed into Monster Girls (史莱姆娘/僵尸娘/渡鸦娘/蛛丝娘/独眼大姐头/狼耳娘/石像鬼娘/冰冠女王/三头犬娘/熔岩龙姬)!
    void moeWildMonster(int species, float x, float y, float hpRatio, float face, float swing, float flash, C accent) {
        float bob = 3.2f * sinf(now * 3.8f + x * 0.03f);
        float lunge = sinf(std::clamp(swing / 0.42f, 0.f, 1.f) * 3.14159f);
        C dress = flash > 0 ? paper : shade(accent, 0.62f);
        C hair  = flash > 0 ? paper : accent;
        C eye   = (species == 2 || species == 7) ? rgb(0x7ae8ff) : (species == 9 || species == 8) ? rgb(0xff8c38) : rgb(0xff5e8a);
        float sc = (species == 4 || species == 9) ? 1.28f : 1.05f;

        push(x + face * lunge * 10.f, y, sc, 0, face);
        oval(0, 4, 28, 9, fade(ink, 0.44f));
        oval(0, -24, 34, 28, fade(accent, 0.16f));

        // Species wings / spider ribbons / wolf tail behind body
        if (species == 2 || species == 6) {
            float fl = 11.f * sinf(now * 6.5f);
            for (float s : {-1.f, 1.f}) {
                poly(ink, {{s*4,-38+bob},{s*34,-54-fl},{s*22,-22-fl*0.4f}});
                poly(shade(accent, 0.45f), {{s*5,-38+bob},{s*30,-50-fl},{s*20,-24-fl*0.4f}});
            }
        } else if (species == 5 || species == 8) {
            float tw = 6.f * sinf(now * 7.f);
            oval(-18, -18 + bob + tw * 0.4f, 11, 6, ink); oval(-18, -18 + bob + tw * 0.4f, 9, 4.5f, hair);
        }

        // Flowing monster-girl hair behind back
        oval(0, -40 + bob, 19, 22, ink); oval(0, -40 + bob, 16.5f, 19.5f, shade(hair, 0.72f));
        // Slender legs + dark stockings
        for (float lx : {-5.5f, 5.5f}) {
            line(lx, -18 + bob, lx, 2, ink, 6.2f);
            line(lx, -18 + bob, lx, -9 + bob, rgb(0xfff1e8), 3.8f);
            line(lx, -9 + bob, lx, 2, rgb(0x231d2c), 3.8f);
        }
        // Cute gothic monster-girl dress + ruffled hem
        poly(ink, {{-12, -39 + bob}, {12, -39 + bob}, {19, -15 + bob}, {-19, -15 + bob}});
        poly(dress, {{-10, -37 + bob}, {10, -37 + bob}, {16, -17 + bob}, {-16, -17 + bob}});
        for (int r = -3; r <= 3; ++r) oval(r * 4.5f, -16.5f + bob, 3.6f, 2.4f, paper);
        oval(0, -32 + bob, 4.2f, 3.2f, rgb(0xff9eb8));

        // Outstretched arms (Jiangshi hopping pose for Zombie Girl; big club for Cyclops/Titan Girl!)
        if (species == 1) {
            line(6, -34 + bob, 22 + lunge * 6, -34 + bob, ink, 5.5f);
            line(6, -34 + bob, 22 + lunge * 6, -34 + bob, rgb(0xfff1e8), 3.2f);
        } else if (species == 4 || species == 9) {
            push(14, -34 + bob, 1.f, -24.f + lunge * 75.f);
            line(0, 6, 8, -32, ink, 9.5f); line(0, 4, 8, -30, species == 9 ? rgb(0xff7224) : rgb(0x8c5a38), 5.5f);
            pop();
        }

        // Cute Monster-Girl Head + Eyes + Blush!
        oval(0, -49 + bob, 13.f, 12.2f, ink);
        oval(0, -49 + bob, 11.2f, 10.6f, species == 0 ? rgb(0xe4fff0) : rgb(0xfff1e8));
        if (species == 4) {
            // Adorable One-Eyed Cyclops Girl (single giant sparkling anime eye!)
            oval(2, -48 + bob, 4.8f, 4.6f, paper); oval(2.2f, -48 + bob, 3.4f, 3.4f, eye);
            oval(2.2f, -48.5f + bob, 1.8f, 1.8f, ink); oval(0.8f, -49.8f + bob, 1.2f, 1.2f, paper);
        } else {
            for (float s : {-1.f, 1.f}) {
                oval(s * 4.2f, -48 + bob, 2.8f, 3.2f, paper); oval(s * 4.2f, -47.8f + bob, 2.0f, 2.4f, eye);
                oval(s * 4.2f, -48.3f + bob, 1.1f, 1.3f, ink); oval(s * 3.6f, -49.4f + bob, 0.8f, 0.8f, paper);
                oval(s * 7.2f, -44.6f + bob, 2.3f, 1.3f, fade(rgb(0xff7ca4), 0.62f));
            }
        }
        poly(hair, {{-12,-49+bob},{-10,-60+bob},{0,-62+bob},{10,-60+bob},{12,-49+bob},{6,-54+bob},{0,-49+bob},{-6,-54+bob}});
        // Unique Monster-Girl Head Feature!
        if (species == 1) { // Yellow Taoist talisman on Jiangshi girl's forehead!
            box(-3, -62 + bob, 6, 13, rgb(0xffe066)); line(0, -60 + bob, 0, -51 + bob, red, 1.5f);
        } else if (species == 5 || species == 8) { // Fluffy Wolf / Hellhound ears!
            for (float s : {-1.f, 1.f}) { poly(ink, {{s*5,-58+bob},{s*13,-72+bob},{s*12,-54+bob}}); poly(hair, {{s*6,-58+bob},{s*11,-69+bob},{s*11,-55+bob}}); }
        } else if (species == 7) { // Ice Queen Crown!
            poly(gold, {{-9,-59+bob},{-6,-70+bob},{0,-61+bob},{6,-70+bob},{9,-59+bob}});
        } else if (species == 9) { // Flame Dragon Horns!
            for (float s : {-1.f, 1.f}) { poly(ink, {{s*6,-58+bob},{s*15,-72+bob},{s*12,-55+bob}}); poly(rgb(0xff8c38), {{s*7,-58+bob},{s*13,-69+bob},{s*11,-56+bob}}); }
        } else { // Cute monster-girl ribbon!
            oval(-7, -60 + bob, 4.5f, 3.2f, rgb(0xff9eb8)); oval(7, -60 + bob, 4.5f, 3.2f, rgb(0xff9eb8));
        }
        pop();

        if (hpRatio < 0.995f) {
            float bw = 48.f;
            box(x - bw * 0.5f - 1, y - 88, bw + 2, 6, ink);
            box(x - bw * 0.5f, y - 87, bw * std::clamp(hpRatio, 0.f, 1.f), 4, accent);
        }
    }

    // Hand-inked Hollow Knight / Silksong Stylized Wild Monster Renderer (10 unique species across stages!)
    void drawWildMonster(int species, float x, float y, float hpRatio, float face, float swing, float flash, C accent) {
        if (moeMode) { moeWildMonster(species, x, y, hpRatio, face, swing, flash, accent); return; }
        float bob = 2.6f * sinf(now * 3.4f + x * 0.03f);
        float lunge = sinf(std::clamp(swing / 0.42f, 0.f, 1.f) * 3.14159f);
        C bodyCol = flash > 0 ? paper : shade(accent, 0.58f);
        C hiCol   = flash > 0 ? paper : accent;
        C eyeCol  = (species == 2 || species == 7) ? rgb(0x7ae8ff) : (species == 9 || species == 8) ? rgb(0xff9238) : rgb(0xffe680);

        push(x + face * lunge * 10.f, y, 1.0f, 0, face);
        oval(0, 4, 30, 10, fade(ink, 0.48f));
        oval(0, -18, 34, 24, fade(accent, 0.12f));

        switch (species) {
        case 0: { // 腐苔史莱姆 (Moss Slime)
            float sq = 1.f + 0.08f * sinf(now * 5.f);
            oval(0, -14 * sq, 26 / sq, 18 * sq, ink);
            oval(0, -14 * sq, 23 / sq, 15 * sq, bodyCol);
            oval(-5, -19 * sq, 10, 5, fade(hiCol, 0.7f));
            oval(6, -15 * sq, 3.2f, 3.2f, eyeCol); oval(14, -15 * sq, 2.8f, 2.8f, eyeCol);
            break;
        }
        case 1: { // 荒丘僵尸 (Barrow Zombie)
            for (float dx : {-10.f, 8.f}) {
                float b = bob * (dx < 0 ? 1.f : -0.8f);
                line(dx, -22 + b, dx + 3, 2, ink, 7);
                tile({dx - 9, -40 + b, 18, 22}, ink, 4);
                tile({dx - 7, -38 + b, 14, 18}, bodyCol, 3);
                oval(dx + 1, -46 + b, 8, 8, ink); oval(dx + 1, -46 + b, 6.5f, 6.5f, hiCol);
                line(dx + 4, -34 + b, dx + 17 + lunge * 6, -32 + b, ink, 5);
                oval(dx + 4, -47 + b, 2.2f, 2.2f, eyeCol);
            }
            break;
        }
        case 2: { // 渡鸦骷髅 (Raven Skeleton — skeletal black-winged bone crow!)
            float flap = 14.f * sinf(now * 7.f);
            poly(ink, {{0, -34 + bob}, {-36, -46 - flap}, {-24, -22 - flap * 0.4f}});
            poly(ink, {{0, -34 + bob}, {34, -48 - flap}, {22, -24 - flap * 0.4f}});
            line(0, -34 + bob, -32, -44 - flap, rgb(0xd8e0ec), 2.5f);
            line(0, -34 + bob, 30, -46 - flap, rgb(0xd8e0ec), 2.5f);
            oval(0, -32 + bob, 13, 15, ink); oval(0, -32 + bob, 10, 12, rgb(0xc8d2e2));
            poly(ink, {{8, -36 + bob}, {24, -31 + bob}, {8, -27 + bob}});
            oval(7, -35 + bob, 3.2f, 3.2f, eyeCol);
            break;
        }
        case 3: { // 幽林织网巨蛛 (Giant Spider)
            for (int l = -2; l <= 2; ++l) {
                if (l == 0) continue;
                float a = l * 9.f + sinf(now * 8.f + l) * 3.f;
                line(0, -16 + bob, l * 14, -26 + a * 0.2f, ink, 4.5f);
                line(l * 14, -26 + a * 0.2f, l * 19, 2, ink, 3.5f);
            }
            oval(-10, -22 + bob, 18, 14, ink); oval(-10, -22 + bob, 15, 11, bodyCol);
            oval(9, -18 + bob, 11, 9, ink); oval(9, -18 + bob, 8.5f, 7, hiCol);
            for (float ey : {-21.f, -16.f}) { oval(14, ey + bob, 2.3f, 2.3f, eyeCol); oval(10, ey - 1 + bob, 1.8f, 1.8f, eyeCol); }
            break;
        }
        case 4: { // 独眼巨人 (Cyclops — massive stone brute with one glowing eye & giant club!)
            line(-9, -24, -12, 3, ink, 11); line(9, -24, 12, 3, ink, 11);
            tile({-20, -64 + bob, 40, 42}, ink, 10);
            tile({-17, -61 + bob, 34, 36}, bodyCol, 8);
            oval(0, -72 + bob, 15, 14, ink); oval(0, -72 + bob, 12.5f, 11.5f, hiCol);
            // Iconic single giant glowing eye!
            oval(3, -73 + bob, 5.5f, 4.5f, ink); oval(3, -73 + bob, 3.8f, 3.2f, eyeCol);
            // Giant wooden/stone club swinging forward
            push(18, -46 + bob, 1.f, -24.f + lunge * 75.f);
            line(0, 6, 8, -36, ink, 11); line(0, 4, 8, -34, rgb(0x7c5438), 6.5f);
            pop();
            break;
        }
        case 5: { // 暗影霜狼人 (Shadow Frostwolf)
            line(-12, -18, -16, 2, ink, 8); line(10, -18, 16, 2, ink, 8);
            poly(ink, {{-22, -24 + bob}, {0, -48 + bob}, {20, -32 + bob}, {14, -14 + bob}, {-16, -14 + bob}});
            poly(bodyCol, {{-18, -24 + bob}, {0, -44 + bob}, {16, -31 + bob}, {11, -16 + bob}, {-13, -16 + bob}});
            poly(ink, {{6, -46 + bob}, {12, -58 + bob}, {16, -44 + bob}}); // Wolf ears
            oval(14, -36 + bob, 3.2f, 2.5f, rgb(0xff5252));
            break;
        }
        case 6: { // 暴雨石像鬼 (Stone Gargoyle)
            float fl = 8.f * sinf(now * 5.5f);
            poly(ink, {{-6, -38 + bob}, {-36, -58 - fl}, {-28, -26 - fl * 0.4f}});
            poly(ink, {{6, -38 + bob}, {36, -58 - fl}, {28, -26 - fl * 0.4f}});
            poly(hiCol, {{-6, -38 + bob}, {-32, -54 - fl}, {-24, -29 - fl * 0.4f}});
            poly(hiCol, {{6, -38 + bob}, {32, -54 - fl}, {24, -29 - fl * 0.4f}});
            tile({-14, -52 + bob, 28, 36}, ink, 6); tile({-11, -49 + bob, 22, 30}, bodyCol, 5);
            oval(0, -58 + bob, 11, 10, ink); oval(0, -58 + bob, 8.5f, 8, hiCol);
            oval(-3, -59 + bob, 2.4f, 2.2f, eyeCol); oval(5, -59 + bob, 2.4f, 2.2f, eyeCol);
            break;
        }
        case 7: { // 冻土骸骨领主 (Crowned Bone Lord)
            poly(ink, {{-18, -56 + bob}, {18, -56 + bob}, {24, 0}, {-24, 0}});
            poly(rgb(0x162638), {{-15, -54 + bob}, {15, -54 + bob}, {20, -2}, {-20, -2}});
            oval(0, -64 + bob, 12, 13, ink); oval(0, -64 + bob, 9.5f, 10.5f, rgb(0xe6eef6));
            // Crown spikes
            poly(gold, {{-10, -73 + bob}, {-7, -85 + bob}, {-2, -74 + bob}, {0, -87 + bob}, {2, -74 + bob}, {7, -85 + bob}, {10, -73 + bob}});
            oval(-3, -64 + bob, 2.6f, 2.4f, eyeCol); oval(5, -64 + bob, 2.6f, 2.4f, eyeCol);
            push(18, -40 + bob, 1.f, -20.f + lunge * 80.f);
            line(0, 12, 0, -44, ink, 7); line(0, 10, 0, -42, rgb(0x88ebff), 3.2f);
            pop();
            break;
        }
        case 8: { // 魔门三头犬 (Three-Headed Hellhound)
            tile({-22, -32 + bob, 44, 24}, ink, 8); tile({-19, -29 + bob, 38, 18}, bodyCol, 6);
            for (int h = -1; h <= 1; ++h) {
                float hx = 14 + h * 5, hy = -38 + h * 8 + bob;
                oval(hx, hy, 9, 8, ink); oval(hx, hy, 7, 6, hiCol);
                oval(hx + 3, hy - 1, 2.3f, 2.1f, eyeCol);
            }
            break;
        }
        default: { // 末日熔岩泰坦 (Magma Titan)
            tile({-24, -68 + bob, 48, 48}, ink, 10);
            tile({-20, -64 + bob, 40, 40}, rgb(0x281a18), 8);
            // Glowing lava magma core cracks!
            line(-10, -56 + bob, 4, -38 + bob, rgb(0xff6b1a), 4.f);
            line(10, -54 + bob, -6, -34 + bob, gold, 3.f);
            oval(0, -74 + bob, 14, 13, ink);
            oval(-4, -75 + bob, 3.f, 2.6f, gold); oval(5, -75 + bob, 3.f, 2.6f, gold);
            push(22, -46 + bob, 1.f, -18.f + lunge * 70.f);
            tile({-8, -28, 16, 36}, ink, 4); tile({-5, -25, 10, 30}, rgb(0xff7224), 3);
            pop();
            break;
        }
        }
        pop();

        // Compact slender Hollow Knight HP bar above wild monster
        if (hpRatio < 0.995f) {
            float bw = 48.f;
            box(x - bw * 0.5f - 1, y - 88, bw + 2, 6, ink);
            box(x - bw * 0.5f, y - 87, bw * std::clamp(hpRatio, 0.f, 1.f), 4, accent);
        }
    }
};
}


