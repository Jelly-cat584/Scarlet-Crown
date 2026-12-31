#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>
#include <GL/gl.h>

#include "../third_party/stb_image.h"

#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <algorithm>
#include <memory>
#include <random>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#endif

namespace crown {

struct Texture2D {
    GLuint id = 0;
    int w = 0;
    int h = 0;
};

struct Color4 {
    float r = 1, g = 1, b = 1, a = 1;
};

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    bool contains(float px, float py) const {
        return px >= x && px <= x + w && py >= y && py <= y + h;
    }
};

// Hollow Knight Refined Palette Constants
namespace Palette {
    inline constexpr Color4 ObsidianDark   {0.043f, 0.051f, 0.075f, 0.92f};
    inline constexpr Color4 ObsidianPanel  {0.055f, 0.067f, 0.098f, 0.88f};
    inline constexpr Color4 ObsidianSoft   {0.082f, 0.096f, 0.135f, 0.80f};
    inline constexpr Color4 IvoryText      {0.935f, 0.918f, 0.875f, 1.00f};
    inline constexpr Color4 SilverMuted    {0.680f, 0.695f, 0.735f, 0.92f};
    inline constexpr Color4 HairlineSilver {0.820f, 0.800f, 0.745f, 0.58f};
    inline constexpr Color4 HairlineBright {0.950f, 0.925f, 0.840f, 0.92f};
    inline constexpr Color4 CrystalCyan    {0.460f, 0.840f, 0.960f, 1.00f};
    inline constexpr Color4 GoldAccent     {0.920f, 0.770f, 0.440f, 1.00f};
    inline constexpr Color4 CrimsonDanger  {0.890f, 0.300f, 0.330f, 1.00f};
    inline constexpr Color4 EmeraldAlly    {0.340f, 0.840f, 0.680f, 1.00f};
    inline constexpr Color4 VoidPurple     {0.660f, 0.440f, 0.920f, 1.00f};
}

class GfxRenderer {
public:
    bool boldUI = false;
    bool init(const std::string& artRoot) {
        artRoot_ = artRoot;
        Gdiplus::GdiplusStartupInput gdipIn;
        Gdiplus::GdiplusStartup(&gdipToken_, &gdipIn, nullptr);

        // Load refined Chinese Serif font (NotoSerifSC -> STZhongsong -> SimSun fallback)
        if (GetFileAttributesW(L"C:\\Windows\\Fonts\\NotoSerifSC-VF.ttf") != INVALID_FILE_ATTRIBUTES) {
            fontFamilyName_ = L"Noto Serif SC";
            privateFonts_.AddFontFile(L"C:\\Windows\\Fonts\\NotoSerifSC-VF.ttf");
        } else if (GetFileAttributesW(L"C:\\Windows\\Fonts\\STZHONGS.TTF") != INVALID_FILE_ATTRIBUTES) {
            fontFamilyName_ = L"STZhongsong";
            privateFonts_.AddFontFile(L"C:\\Windows\\Fonts\\STZHONGS.TTF");
        } else {
            fontFamilyName_ = L"Microsoft YaHei";
        }
        return true;
    }

    void shutdown() {
        for (auto& kv : texCache_) if (kv.second.id) glDeleteTextures(1, &kv.second.id);
        for (auto& kv : textCache_) if (kv.second.id) glDeleteTextures(1, &kv.second.id);
        if (frostedTex_) { glDeleteTextures(1, &frostedTex_); frostedTex_ = 0; }
        texCache_.clear();
        textCache_.clear();
        if (gdipToken_) {
            Gdiplus::GdiplusShutdown(gdipToken_);
            gdipToken_ = 0;
        }
    }

    // Real-time Frosted-Glass Gaussian-Blurred Battlefield Backdrop Capture (captures current GL framebuffer,
    // downsamples & runs 3-pass separable Gaussian blur for creamy AAA depth-of-field frosted glass!)
    void captureFrostedBackdrop() {
        int sw = std::max(1, surfaceW_), sh = std::max(1, surfaceH_);
        std::vector<unsigned char> raw(sw * sh * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, sw, sh, GL_RGB, GL_UNSIGNED_BYTE, raw.data());

        // Downsample to 240 x 135 (and flip Y from GL bottom-up to logical top-down)
        const int bw = 240, bh = 135;
        std::vector<float> a(bw * bh * 3), b(bw * bh * 3);
        for (int y = 0; y < bh; ++y) {
            int sy = std::clamp(sh - 1 - (y * sh) / bh, 0, sh - 1);
            for (int x = 0; x < bw; ++x) {
                int sx = std::clamp((x * sw) / bw, 0, sw - 1);
                int si = (sy * sw + sx) * 3;
                int di = (y * bw + x) * 3;
                a[di + 0] = raw[si + 0];
                a[di + 1] = raw[si + 1];
                a[di + 2] = raw[si + 2];
            }
        }
        // 3 passes of separable 7-tap Gaussian blur -> buttery smooth frosted glass!
        static constexpr float wts[4] = {0.22f, 0.19f, 0.13f, 0.07f};
        for (int pass = 0; pass < 3; ++pass) {
            for (int y = 0; y < bh; ++y) {
                for (int x = 0; x < bw; ++x) {
                    float r = a[(y * bw + x) * 3 + 0] * wts[0];
                    float g = a[(y * bw + x) * 3 + 1] * wts[0];
                    float bl= a[(y * bw + x) * 3 + 2] * wts[0];
                    for (int k = 1; k <= 3; ++k) {
                        int x0 = std::max(0, x - k), x1 = std::min(bw - 1, x + k);
                        r  += (a[(y * bw + x0) * 3 + 0] + a[(y * bw + x1) * 3 + 0]) * wts[k];
                        g  += (a[(y * bw + x0) * 3 + 1] + a[(y * bw + x1) * 3 + 1]) * wts[k];
                        bl += (a[(y * bw + x0) * 3 + 2] + a[(y * bw + x1) * 3 + 2]) * wts[k];
                    }
                    int di = (y * bw + x) * 3;
                    b[di + 0] = r; b[di + 1] = g; b[di + 2] = bl;
                }
            }
            for (int y = 0; y < bh; ++y) {
                for (int x = 0; x < bw; ++x) {
                    float r = b[(y * bw + x) * 3 + 0] * wts[0];
                    float g = b[(y * bw + x) * 3 + 1] * wts[0];
                    float bl= b[(y * bw + x) * 3 + 2] * wts[0];
                    for (int k = 1; k <= 3; ++k) {
                        int y0 = std::max(0, y - k), y1 = std::min(bh - 1, y + k);
                        r  += (b[(y0 * bw + x) * 3 + 0] + b[(y1 * bw + x) * 3 + 0]) * wts[k];
                        g  += (b[(y0 * bw + x) * 3 + 1] + b[(y1 * bw + x) * 3 + 1]) * wts[k];
                        bl += (b[(y0 * bw + x) * 3 + 2] + b[(y1 * bw + x) * 3 + 2]) * wts[k];
                    }
                    int di = (y * bw + x) * 3;
                    a[di + 0] = r; a[di + 1] = g; a[di + 2] = bl;
                }
            }
        }
        std::vector<unsigned char> out(bw * bh * 4);
        for (int i = 0; i < bw * bh; ++i) {
            out[i * 4 + 0] = static_cast<unsigned char>(std::clamp(a[i * 3 + 0], 0.f, 255.f));
            out[i * 4 + 1] = static_cast<unsigned char>(std::clamp(a[i * 3 + 1], 0.f, 255.f));
            out[i * 4 + 2] = static_cast<unsigned char>(std::clamp(a[i * 3 + 2], 0.f, 255.f));
            out[i * 4 + 3] = 255;
        }
        if (!frostedTex_) glGenTextures(1, &frostedTex_);
        glBindTexture(GL_TEXTURE_2D, frostedTex_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, bw, bh, 0, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
        frostedReady_ = true;
    }

    void invalidateFrostedBackdrop() { frostedReady_ = false; }
    bool hasFrostedBackdrop() const { return frostedReady_ && frostedTex_ != 0; }

    void drawFrostedBackdrop(Color4 tint = {0.74f, 0.80f, 0.90f, 1.0f}) {
        if (!frostedReady_ || !frostedTex_) return;
        Rect v = frame_;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, frostedTex_);
        glColor4f(tint.r, tint.g, tint.b, tint.a);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(v.x, v.y);
        glTexCoord2f(1, 0); glVertex2f(v.x + v.w, v.y);
        glTexCoord2f(1, 1); glVertex2f(v.x + v.w, v.y + v.h);
        glTexCoord2f(0, 1); glVertex2f(v.x, v.y + v.h);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    // Keep the 1600 x 900 game layout centered. Extend the scene to cover the
    // physical surface, using the same transform for drawing and pointer input.
    void resizeSurface(int width, int height) {
        surfaceW_ = std::max(1,width);
        surfaceH_ = std::max(1,height);
        const float units = std::max(float(winW_) / surfaceW_,float(winH_) / surfaceH_);
        frame_.w = surfaceW_ * units;
        frame_.h = surfaceH_ * units;
        frame_.x = (winW_ - frame_.w) * .5f;
        frame_.y = (winH_ - frame_.h) * .5f;
    }

    Rect frame() const { return frame_; }
    float logicalX(int pixel) const { return frame_.x + pixel * frame_.w / surfaceW_; }
    float logicalY(int pixel) const { return frame_.y + pixel * frame_.h / surfaceH_; }

    void beginFrame(int w, int h) {
        winW_ = std::max(1, w);
        winH_ = std::max(1, h);
        resizeSurface(surfaceW_,surfaceH_);
        glViewport(0, 0, surfaceW_, surfaceH_);
        glClearColor(0.035f, 0.042f, 0.062f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(frame_.x, frame_.x + frame_.w, frame_.y + frame_.h, frame_.y, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_DEPTH_TEST);
    }

    Texture2D getTexture(const std::string& relPath) {
        auto it = texCache_.find(relPath);
        if (it != texCache_.end()) return it->second;

        Texture2D tex{};
        std::string full = artRoot_ + "/" + relPath;
        int w = 0, h = 0, ch = 0;
        unsigned char* data = stbi_load(full.c_str(), &w, &h, &ch, 4);
        if (data) {
            glGenTextures(1, &tex.id);
            glBindTexture(GL_TEXTURE_2D, tex.id);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            const auto wrap = relPath.starts_with("field/") && !relPath.starts_with("field/pine")
                ? GL_REPEAT : GL_CLAMP_TO_EDGE;
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
            // Battle sprites are often drawn at one tenth of their source size.
            // Use a full mip chain on GL 1.1 too. Weight RGB by coverage so a
            // transparent texel cannot give an adjacent feather a black rim.
            if (relPath.ends_with("10.png") || relPath.ends_with("11.png") || relPath.ends_with("13.png") || relPath.ends_with("14.png") || relPath.ends_with("15.png")) {
                int sw=w,sh=h,level=0;
                while(sw>1||sh>1){
                    int dw=std::max(sw/2,1),dh=std::max(sh/2,1);
                    for(int y=0;y<dh;++y)for(int x=0;x<dw;++x){
                        unsigned sum[4]={};
                        for(int j=0;j<2;j++)for(int i=0;i<2;i++){
                            auto src=data+4*(std::min(y*2+j,sh-1)*sw+std::min(x*2+i,sw-1));
                            for(int c=0;c<3;c++)sum[c]+=src[c]*src[3];
                            sum[3]+=src[3];
                        }
                        auto dst=data+4*(y*dw+x);
                        for(int c=0;c<3;c++)dst[c]=static_cast<unsigned char>(sum[c]/std::max(1u,sum[3]));
                        dst[3]=static_cast<unsigned char>((sum[3]+2)/4);
                    }
                    glTexImage2D(GL_TEXTURE_2D,++level,GL_RGBA,dw,dh,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
                    sw=dw;sh=dh;
                }
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            }
            stbi_image_free(data);
            tex.w = w; tex.h = h;
        }
        texCache_[relPath] = tex;
        return tex;
    }

    // A tileable layer of soft clouds shared by the map, title and battlefield.
    Texture2D basalt() {
        auto& tex = texCache_["#basalt"];
        if (tex.id) return tex;
        // Periodic Voronoi fracture field. The gaps expose the animated lava layer below.
        constexpr int side = 384, cells = 14;
        struct Seed { float x,y,albedo; };
        Seed points[cells][cells];
        std::mt19937 rng(819);
        auto sample = [&](){ return (rng()%10000)*.0001f; };
        for (auto& row:points) for(auto& p:row)
            p={.1f+.8f*sample(),.1f+.8f*sample(),.76f+sample()*.34f};
        std::vector<unsigned char> pixels(side*side*4);
        for (int y=0;y<side;++y) for(int x=0;x<side;++x) {
            const float phase=6.2831853f/side;
            float u=x*float(cells)/side+.11f*std::sin(6*y*phase)+.025f*std::sin(27*y*phase);
            float v=y*float(cells)/side+.13f*std::sin(8*x*phase)+.029f*std::sin(30*x*phase);
            float first=99,second=99,light=0,stone=0;
            int ix=int(std::floor(u)),iy=int(std::floor(v));
            for(int j=iy-1;j<=iy+1;++j) for(int i=ix-1;i<=ix+1;++i) {
                const auto& p=points[(j+cells)%cells][(i+cells)%cells];
                float dx=p.x+i-u,dy=p.y+j-v,d=dx*dx+dy*dy;
                if(d<first) {
                    second=first; first=d; light=dx+dy; stone=p.albedo;
                } else second=std::min(d,second);
            }
            float gap=std::sqrt(second)-std::sqrt(first)+.028f*(sample()-.5f);
            float shade=118*stone+18*light+33*(sample()-.5f);
            if(gap<.18f) shade+=light>0?65.f:-47.f;
            auto p=&pixels[(y*side+x)*4];
            p[0]=p[1]=p[2]=(unsigned char)std::clamp(shade,0.f,255.f);
            p[3]=(unsigned char)std::clamp((gap-.025f)*1860,0.f,255.f);
        }
        tex.w=tex.h=side;
        glGenTextures(1,&tex.id);
        glBindTexture(GL_TEXTURE_2D,tex.id);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        return tex;
    }

    Texture2D clouds(bool mapFog = false) {
        auto& tex = texCache_[mapFog ? "#mapFog" : "#clouds"];
        if (tex.id) return tex;
        constexpr int side = 256;
        std::vector<unsigned char> pixels(side * side);
        std::mt19937 random(417);
        std::vector<float> noise(side * side);
        for (int cells = 4; cells <= 64; cells *= 2) {
            std::vector<float> values(cells * cells);
            for (auto& v : values) v = float(random() % 256);
            auto value = [&](int x, int y) { return values[(y % cells) * cells + x % cells]; };
            auto smooth = [](float a) { return a * a * (3 - 2 * a); };
            for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
                float u = float(x * cells) / side, v = float(y * cells) / side;
                int i = int(u), j = int(v);
                float a = smooth(u - i), b = smooth(v - j);
                float top = std::lerp(value(i,j), value(i+1,j), a);
                float bottom = std::lerp(value(i,j+1), value(i+1,j+1), a);
                noise[y * side + x] += std::lerp(top, bottom, b) * (2.0f / cells);
            }
        }
        for (size_t i = 0; i < pixels.size(); ++i) {
            if (mapFog) {
                // Warp the transition with cloud noise. Solid end columns allow
                // the sampler to extend both sides across any window width.
                const float u = float(i % side) / (side - 1);
                const float drift = std::clamp((noise[i] - 124.f) * .00245f, -.22f, .22f);
                const float a = std::clamp((u - .5f + drift) * 2.f + .5f, 0.f, 1.f);
                pixels[i] = static_cast<unsigned char>(255.f * a * a * (3.f - 2.f * a));
            } else {
                pixels[i] = static_cast<unsigned char>(std::clamp((noise[i] - 54) * 1.8f, 0.f, 255.f));
            }
        }
        tex.w = tex.h = side;
        glGenTextures(1, &tex.id);
        glBindTexture(GL_TEXTURE_2D, tex.id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        if (mapFog) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, side, side, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels.data());
        return tex;
    }

    void mist(float x, float y, float width, float height, float t, Color4 color) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, clouds().id);
        float u = t * .009f;
        glColor4f(color.r, color.g, color.b, color.a);
        glBegin(GL_QUADS);
        glTexCoord2f(u,0); glVertex2f(x,y);
        glTexCoord2f(u+1.6f,0); glVertex2f(x+width,y);
        glTexCoord2f(u+1.6f,1); glVertex2f(x+width,y+height);
        glTexCoord2f(u,1); glVertex2f(x,y+height);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    // ---------- Basic Hardware-Accelerated Primitives ----------
    void fillRect(float x, float y, float w, float h, Color4 c) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_QUADS);
        glVertex2f(x, y); glVertex2f(x + w, y);
        glVertex2f(x + w, y + h); glVertex2f(x, y + h);
        glEnd();
    }

    void fillGradV(float x, float y, float w, float h, Color4 top, Color4 bot) {
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        glColor4f(top.r, top.g, top.b, top.a); glVertex2f(x, y); glVertex2f(x + w, y);
        glColor4f(bot.r, bot.g, bot.b, bot.a); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
        glEnd();
    }

    void drawRectOutline(float x, float y, float w, float h, Color4 c, float lw = 1.0f) {
        glDisable(GL_TEXTURE_2D);
        glLineWidth(lw);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x + 0.5f, y + 0.5f);
        glVertex2f(x + w - 0.5f, y + 0.5f);
        glVertex2f(x + w - 0.5f, y + h - 0.5f);
        glVertex2f(x + 0.5f, y + h - 0.5f);
        glEnd();
    }

    void drawLine(float x0, float y0, float x1, float y1, Color4 c, float lw = 1.2f) {
        glDisable(GL_TEXTURE_2D);
        glLineWidth(lw);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_LINES);
        glVertex2f(x0, y0);
        glVertex2f(x1, y1);
        glEnd();
    }

    void fillCircle(float cx, float cy, float rx, float ry, Color4 c, int segs = 28) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segs; ++i) {
            float a = (float)i / segs * 6.2831853f;
            glVertex2f(cx + std::cos(a) * rx, cy + std::sin(a) * ry);
        }
        glEnd();
    }

    void drawCircleOutline(float cx, float cy, float rx, float ry, Color4 c, float lw = 1.5f, int segs = 36) {
        glDisable(GL_TEXTURE_2D);
        glLineWidth(lw);
        glColor4f(c.r, c.g, c.b, c.a);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < segs; ++i) {
            float a = (float)i / segs * 6.2831853f;
            glVertex2f(cx + std::cos(a) * rx, cy + std::sin(a) * ry);
        }
        glEnd();
    }

    void drawDiamond(float cx, float cy, float r, Color4 fill, Color4 stroke, float lw = 1.2f) {
        glDisable(GL_TEXTURE_2D);
        if (fill.a > 0.01f) {
            glColor4f(fill.r, fill.g, fill.b, fill.a);
            glBegin(GL_QUADS);
            glVertex2f(cx, cy - r); glVertex2f(cx + r, cy);
            glVertex2f(cx, cy + r); glVertex2f(cx - r, cy);
            glEnd();
        }
        if (stroke.a > 0.01f) {
            glLineWidth(lw);
            glColor4f(stroke.r, stroke.g, stroke.b, stroke.a);
            glBegin(GL_LINE_LOOP);
            glVertex2f(cx, cy - r); glVertex2f(cx + r, cy);
            glVertex2f(cx, cy + r); glVertex2f(cx - r, cy);
            glEnd();
        }
    }

    // Hollow Knight signature minimal ornamental divider: ────── ◇ ──────
    void drawHollowDivider(float cx, float y, float halfWidth, Color4 c = Palette::HairlineSilver) {
        float gap = 12.0f;
        // Fade-out tapered lines using gradient vertex colors!
        glDisable(GL_TEXTURE_2D);
        glLineWidth(1.2f);
        glBegin(GL_LINES);
        glColor4f(c.r, c.g, c.b, 0.0f); glVertex2f(cx - halfWidth, y);
        glColor4f(c.r, c.g, c.b, c.a);  glVertex2f(cx - gap, y);
        glColor4f(c.r, c.g, c.b, c.a);  glVertex2f(cx + gap, y);
        glColor4f(c.r, c.g, c.b, 0.0f); glVertex2f(cx + halfWidth, y);
        glEnd();
        drawDiamond(cx, y, 4.5f, {c.r, c.g, c.b, c.a * 0.45f}, c, 1.2f);
        drawDiamond(cx - halfWidth * 0.48f, y, 2.0f, c, {0,0,0,0});
        drawDiamond(cx + halfWidth * 0.48f, y, 2.0f, c, {0,0,0,0});
    }

    // Hollow Knight minimalist refined obsidian panel with double-hairline filigree corners!
    void drawHollowPanel(Rect r, Color4 bg = Palette::ObsidianPanel, Color4 border = Palette::HairlineSilver) {
        // Subtle outer soft shadow
        fillRect(r.x - 4, r.y - 4, r.w + 8, r.h + 8, {0.0f, 0.0f, 0.0f, 0.34f});
        fillGradV(r.x, r.y, r.w, r.h, bg, {bg.r * 0.78f, bg.g * 0.78f, bg.b * 0.85f, bg.a});
        // Outer hairline
        drawRectOutline(r.x, r.y, r.w, r.h, border, 1.0f);
        // Inner delicate inset hairline
        drawRectOutline(r.x + 4, r.y + 4, r.w - 8, r.h - 8, {border.r, border.g, border.b, border.a * 0.32f}, 1.0f);
        // 4 Minimalist corner diamond studs + L-ticks
        float cLen = 11.0f;
        Color4 bright{border.r, border.g, border.b, std::min(1.0f, border.a * 1.45f)};
        // Top-left
        drawLine(r.x, r.y, r.x + cLen, r.y, bright, 1.6f);
        drawLine(r.x, r.y, r.x, r.y + cLen, bright, 1.6f);
        // Top-right
        drawLine(r.x + r.w - cLen, r.y, r.x + r.w, r.y, bright, 1.6f);
        drawLine(r.x + r.w, r.y, r.x + r.w, r.y + cLen, bright, 1.6f);
        // Bottom-left
        drawLine(r.x, r.y + r.h, r.x + cLen, r.y + r.h, bright, 1.6f);
        drawLine(r.x, r.y + r.h - cLen, r.x, r.y + r.h, bright, 1.6f);
        // Bottom-right
        drawLine(r.x + r.w - cLen, r.y + r.h, r.x + r.w, r.y + r.h, bright, 1.6f);
        drawLine(r.x + r.w, r.y + r.h - cLen, r.x + r.w, r.y + r.h, bright, 1.6f);

        drawDiamond(r.x + r.w * 0.5f, r.y, 4.0f, Palette::ObsidianDark, bright, 1.2f);
        drawDiamond(r.x + r.w * 0.5f, r.y + r.h, 4.0f, Palette::ObsidianDark, bright, 1.2f);
    }

    // Hollow Knight minimalist button (glows subtly with silver filigree on hover!)
    void drawHollowButton(Rect r, const std::string& label, bool hovered, bool primary = false, bool disabled = false, float fontSize = 18.0f) {
        Color4 bg = disabled ? Color4{0.07f, 0.08f, 0.10f, 0.55f}
                  : primary  ? (hovered ? Color4{0.18f, 0.16f, 0.12f, 0.94f} : Color4{0.11f, 0.11f, 0.12f, 0.90f})
                             : (hovered ? Color4{0.13f, 0.15f, 0.21f, 0.92f} : Color4{0.06f, 0.07f, 0.11f, 0.82f});
        Color4 bd = disabled ? Color4{0.4f, 0.4f, 0.45f, 0.3f}
                  : primary  ? (hovered ? Color4{0.98f, 0.86f, 0.54f, 1.0f} : Color4{0.86f, 0.72f, 0.42f, 0.82f})
                             : (hovered ? Palette::HairlineBright : Palette::HairlineSilver);
        fillRect(r.x, r.y, r.w, r.h, bg);
        drawRectOutline(r.x, r.y, r.w, r.h, bd, hovered ? 1.5f : 1.0f);
        if (hovered && !disabled) {
            // Subtle inner luminescence
            fillGradV(r.x + 1, r.y + 1, r.w - 2, r.h - 2, {bd.r, bd.g, bd.b, 0.12f}, {bd.r, bd.g, bd.b, 0.02f});
            drawDiamond(r.x + 10.0f, r.y + r.h * 0.5f, 3.2f, bd, bd, 1.0f);
            drawDiamond(r.x + r.w - 10.0f, r.y + r.h * 0.5f, 3.2f, bd, bd, 1.0f);
        }
        Color4 tc = disabled ? Color4{0.5f, 0.5f, 0.55f, 0.65f}
                  : primary  ? Color4{0.98f, 0.90f, 0.66f, 1.0f}
                             : (hovered ? Color4{1.0f, 0.99f, 0.95f, 1.0f} : Palette::IvoryText);
        drawText(label, r.x + r.w * 0.5f, r.y + r.h * 0.5f, fontSize, tc, 1, true);
    }

    // Draw smooth quadratic bezier silk-thread arc (replaces messy combat declaration!)
    void drawSilkArc(float x0, float y0, float x1, float y1, float lift, Color4 c, float lw = 1.8f, float dashOffset = 0.0f) {
        float cx = (x0 + x1) * 0.5f;
        float cy = (y0 + y1) * 0.5f - lift;
        const int N = 26;
        glDisable(GL_TEXTURE_2D);
        glLineWidth(lw);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= N; ++i) {
            float t = (float)i / N;
            float inv = 1.0f - t;
            float px = inv * inv * x0 + 2 * inv * t * cx + t * t * x1;
            float py = inv * inv * y0 + 2 * inv * t * cy + t * t * y1;
            float pulse = 0.65f + 0.35f * std::sin((t * 8.0f - dashOffset * 5.0f));
            float edgeFade = std::sin(t * 3.14159f);
            glColor4f(c.r, c.g, c.b, c.a * (0.28f + 0.72f * edgeFade) * pulse);
            glVertex2f(px, py);
        }
        glEnd();
    }

    void drawTexture(const Texture2D& tex, float x, float y, float w, float h, Color4 tint = {1,1,1,1}) {
        if (!tex.id) return;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex.id);
        glColor4f(tint.r, tint.g, tint.b, tint.a);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(x, y);
        glTexCoord2f(1, 0); glVertex2f(x + w, y);
        glTexCoord2f(1, 1); glVertex2f(x + w, y + h);
        glTexCoord2f(0, 1); glVertex2f(x, y + h);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    void drawTextureCover(const Texture2D& tex, float x, float y, float w, float h, float zoom = 1.0f, float panX = 0.0f, float panY = 0.0f, Color4 tint = {1,1,1,1}) {
        if (!tex.id || tex.w <= 0 || tex.h <= 0) return;
        float texAspect = (float)tex.w / (float)tex.h;
        float dstAspect = w / std::max(1.0f, h);
        float uSpan = 1.0f, vSpan = 1.0f;
        if (texAspect > dstAspect) uSpan = dstAspect / texAspect;
        else vSpan = texAspect / dstAspect;
        uSpan /= std::max(1.0f, zoom);
        vSpan /= std::max(1.0f, zoom);
        float u0 = std::clamp(0.5f - uSpan * 0.5f + panX, 0.0f, 1.0f - uSpan);
        float v0 = std::clamp(0.5f - vSpan * 0.5f + panY, 0.0f, 1.0f - vSpan);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex.id);
        glColor4f(tint.r, tint.g, tint.b, tint.a);
        glBegin(GL_QUADS);
        glTexCoord2f(u0, v0);               glVertex2f(x, y);
        glTexCoord2f(u0 + uSpan, v0);       glVertex2f(x + w, y);
        glTexCoord2f(u0 + uSpan, v0 + vSpan); glVertex2f(x + w, y + h);
        glTexCoord2f(u0, v0 + vSpan);       glVertex2f(x, y + h);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    // Draw sprite rotated around its bottom-center pivot (for expressive WADDLING!)
    void drawSpritePivoted(const Texture2D& tex, float pivotX, float pivotY, float drawW, float drawH, float rollDeg, float scaleX = 1.0f, float scaleY = 1.0f, Color4 tint = {1,1,1,1}) {
        if (!tex.id) return;
        glPushMatrix();
        glTranslatef(pivotX, pivotY, 0.0f);
        glRotatef(rollDeg, 0.0f, 0.0f, 1.0f);
        glScalef(scaleX, scaleY, 1.0f);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex.id);
        glColor4f(tint.r, tint.g, tint.b, tint.a);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(-drawW * 0.5f, -drawH);
        glTexCoord2f(1, 0); glVertex2f( drawW * 0.5f, -drawH);
        glTexCoord2f(1, 1); glVertex2f( drawW * 0.5f, 0.0f);
        glTexCoord2f(0, 1); glVertex2f(-drawW * 0.5f, 0.0f);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        glPopMatrix();
    }

    // ---------- Crisp High-DPI Chinese Serif Text Cache via GDI+ ----------
    // align: 0 = left, 1 = center, 2 = right
    void drawText(const std::string& utf8, float x, float y, float pxSize, Color4 color, int align = 0, bool vCenter = false, float maxWidth = 0.0f) {
        if (utf8.empty()) return;
        int szKey = (int)std::round(pxSize);
        int mwKey = (int)std::round(maxWidth);
        std::string key = (boldUI?"ui|":"classic|") + std::to_string(szKey) + "|" + std::to_string(mwKey) + "|" + std::to_string(align) + "|" + utf8;

        auto it = textCache_.find(key);
        Texture2D tex{};
        if (it != textCache_.end()) {
            tex = it->second;
        } else {
            if (textCache_.size() > 700) {
                for (auto& kv : textCache_) if (kv.second.id) glDeleteTextures(1, &kv.second.id);
                textCache_.clear();
            }
            tex = rasterizeText(utf8, (float)szKey, maxWidth, align);
            textCache_[key] = tex;
        }
        if (!tex.id) return;

        float dx = x;
        if (align == 1) dx -= tex.w * 0.5f;
        else if (align == 2) dx -= (float)tex.w;
        float dy = vCenter ? (y - tex.h * 0.5f) : y;

        // Subtle crisp shadow for legibility
        drawTexture(tex, std::round(dx) + 1.0f, std::round(dy) + 1.5f, (float)tex.w, (float)tex.h, {0.0f, 0.0f, 0.0f, color.a * (boldUI && color.r<.15f ? 0.f : .65f)});
        drawTexture(tex, std::round(dx), std::round(dy), (float)tex.w, (float)tex.h, color);
    }

    int width() const { return winW_; }
    int height() const { return winH_; }

private:
    static std::wstring utf8ToWide(const std::string& s) {
        if (s.empty()) return L"";
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
        std::wstring ws(n, 0);
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &ws[0], n);
        return ws;
    }

    Texture2D rasterizeText(const std::string& utf8, float pxSize, float maxWidth, int align) {
        std::wstring ws = utf8ToWide(utf8);
        Gdiplus::FontFamily* fam = nullptr;
        Gdiplus::FontFamily sysFam(fontFamilyName_.c_str(), &privateFonts_);
        Gdiplus::FontFamily fallbackFam(L"Microsoft YaHei");
        fam = !boldUI && pxSize >= 21.0f && sysFam.IsAvailable() ? &sysFam : &fallbackFam;
        if (pxSize < 17.0f) pxSize = std::max(12.0f, pxSize + 0.75f);
        Gdiplus::Font font(fam, pxSize, boldUI && pxSize>=18 && maxWidth<=0 ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(align == 1 ? Gdiplus::StringAlignmentCenter : (align == 2 ? Gdiplus::StringAlignmentFar : Gdiplus::StringAlignmentNear));
        fmt.SetLineAlignment(Gdiplus::StringAlignmentNear);
        if (maxWidth <= 0.0f) fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        // Measure
        Gdiplus::Bitmap dummy(1, 1, PixelFormat32bppARGB);
        Gdiplus::Graphics mg(&dummy);
        mg.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        Gdiplus::RectF layout(0, 0, maxWidth > 0.0f ? maxWidth - 4.0f : 2400.0f, 2000.0f);
        Gdiplus::RectF bounds;
        mg.MeasureString(ws.c_str(), (INT)ws.size(), &font, layout, &fmt, &bounds);

        int bw = std::max(4, (int)std::ceil(maxWidth > 0.0f ? std::min(maxWidth, bounds.Width + 10.0f) : bounds.Width + 10.0f));
        int bh = std::max(4, (int)std::ceil(bounds.Height + 6.0f));
        if (maxWidth > 0.0f) bw = std::max(bw, (int)std::ceil(maxWidth));

        Gdiplus::Bitmap bmp(bw, bh, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&bmp);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::RectF drawRect(2.0f, 2.0f, (float)bw - 4.0f, (float)bh - 2.0f);
        g.DrawString(ws.c_str(), (INT)ws.size(), &font, drawRect, &fmt, &whiteBrush);

        Gdiplus::BitmapData bdata;
        Gdiplus::Rect lockR(0, 0, bw, bh);
        Texture2D tex{};
        if (bmp.LockBits(&lockR, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bdata) == Gdiplus::Ok) {
            std::vector<unsigned char> rgba(bw * bh * 4);
            for (int y = 0; y < bh; ++y) {
                const unsigned char* src = (const unsigned char*)bdata.Scan0 + y * bdata.Stride;
                unsigned char* dst = &rgba[y * bw * 4];
                for (int x = 0; x < bw; ++x) {
                    dst[x * 4 + 0] = src[x * 4 + 2]; // R
                    dst[x * 4 + 1] = src[x * 4 + 1]; // G
                    dst[x * 4 + 2] = src[x * 4 + 0]; // B
                    dst[x * 4 + 3] = src[x * 4 + 3]; // A
                }
            }
            bmp.UnlockBits(&bdata);

            glGenTextures(1, &tex.id);
            glBindTexture(GL_TEXTURE_2D, tex.id);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, bw, bh, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            tex.w = bw; tex.h = bh;
        }
        return tex;
    }

    ULONG_PTR gdipToken_ = 0;
    Gdiplus::PrivateFontCollection privateFonts_;
    std::wstring fontFamilyName_;
    std::string artRoot_;
    int winW_ = 1600, winH_ = 900;
    int surfaceW_ = 1600, surfaceH_ = 900;
    Rect frame_{0,0,1600,900};
    GLuint frostedTex_ = 0;
    bool frostedReady_ = false;
    std::unordered_map<std::string, Texture2D> texCache_;
    std::unordered_map<std::string, Texture2D> textCache_;
};

} // namespace crown




