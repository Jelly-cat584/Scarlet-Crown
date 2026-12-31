    // Expanded 3200 x 1210 continental battlefield terrain & roads.
    // Every single stage (0..8 + Tutorial) renders its own distinct Lord of the Rings scenery, river/lava, lighting & atmosphere!
    void scenery() {
        using namespace delta;
        Rect field{0, WORLD_TOP - 8, WORLD_W, WORLD_H + 16};
        int st = war && war->tutorial ? 0 : std::clamp(stage, 0, 8);
        bool drawn = false;
        if (st == 3) {
            // Stage 4: Mines of Moria subterranean dwarven hall
            drawn = sprite("moria_field", field, {0, 0, 1, 1}, rgb(0xf5f8ff));
        } else if (st == 7 || st == 8) {
            // Stage 8 (Black Gate) & Stage 9 (Mount Doom): Mordor volcanic wasteland
            drawn = sprite("mordor_field", field, {0, 0, 1, 1}, st == 7 ? rgb(0xc4cee0) : rgb(0xffffff));
        } else if (st == 4) {
            // Stage 5: Isengard scorched red-ochre foundry canyon
            drawn = sprite("seasons10", field, {0, .001f, 1, .498f}, rgb(0xe6b59a));
        } else if (st == 6) {
            // Stage 7: Minas Tirith snowy white highlands
            drawn = sprite("seasons10", field, {0, .501f, 1, .498f}, rgb(0xf5faff));
        } else {
            // Stage 0 (Shire), 1 (Weathertop), 2 (Rivendell), 5 (Helm's Deep storm)
            C tint = st == 0 ? rgb(0xf0fff6)
                   : st == 1 ? rgb(0x9bb5c7)
                   : st == 2 ? rgb(0xffe6b0)
                   :           rgb(0x708fa6);
            drawn = sprite("valley10", field, {0, 0, 1, 1}, tint);
        }
        if (!drawn) box(field.x, field.y, field.w, field.h, rgb(0x88aa54));

        // Subtle stage mood wash on the terrain floor
        if (st == 1) box(field.x, field.y, field.w, field.h, rgb(0x131e36, 0.20f)); // Weathertop twilight mist
        else if (st == 2) box(field.x, field.y, field.w, field.h, rgb(0xffa838, 0.08f)); // Rivendell golden autumn light
        else if (st == 4) box(field.x, field.y, field.w, field.h, rgb(0x2e120a, 0.14f)); // Isengard foundry soot
        else if (st == 5) box(field.x, field.y, field.w, field.h, rgb(0x0c1b2e, 0.26f)); // Helm's Deep rainstorm dusk
        else if (st == 8) box(field.x, field.y, field.w, field.h, rgb(0xff3810, 0.07f + 0.03f * sinf(now * 2.2f))); // Mount Doom volcanic glow

        auto trees = [&](float x, float y, float w, int kind) {
            bool stone = (kind == 2) || (st == 3) || (st >= 7);
            if ((st == 1 || st == 5 || st == 6) && !stone) kind = 0;
            Rect uv = stone ? Rect{.50f, .5f, .50f, .5f}
                            : kind ? Rect{.477f, .5f, .523f, .492f} : Rect{.025f, .501f, .44f, .493f};
            float h = w * (stone ? .66f : kind ? .88f : 1.02f);
            oval(x + w * .07f, y - .1f * w, w * .46f, w * .145f, fade(ink, .22f));
            C tint = st == 0 ? rgb(0xffffff)
                   : st == 1 ? rgb(0x88a8b8)
                   : st == 2 ? rgb(0xffd078)
                   : st == 3 ? rgb(0x7c9cb0)
                   : st == 4 ? rgb(0xd99068)
                   : st == 5 ? rgb(0x6c8ca3)
                   : st == 6 ? rgb(0xb8e2ff)
                   : st == 7 ? rgb(0x8c8a96)
                   :           rgb(0x8c5a52);
            sprite(stone ? "ruins10" : "crowns10", {x - w * .5f, y - h, w, h}, uv, tint);
            if (stone && (st == 3 || st == 4 || st >= 7)) {
                float flick = 0.78f + 0.22f * sinf(now * 9.f + x * 0.05f);
                C glow = st == 3 ? rgb(0x4ee6ff) : rgb(0xff7224);
                oval(x, y - h * 0.28f, w * 0.18f * flick, w * 0.12f * flick, fade(glow, 0.34f));
                oval(x, y - h * 0.28f, w * 0.07f * flick, w * 0.06f * flick, fade(st == 3 ? paper : gold, 0.75f));
            }
        };

        static constexpr struct Prop { float x, y, w; int k; } props[] = {
            {95, 680, 190, 0}, {165, 740, 130, 1}, {220, 650, 88, 2},
            {580, 180, 145, 0}, {670, 175, 115, 1}, {1320, 185, 145, 0}, {1410, 190, 110, 2},
            {1890, 185, 150, 1}, {1980, 190, 115, 0}, {2610, 180, 135, 0},
            {3095, 680, 195, 0}, {3015, 740, 135, 1}, {2970, 645, 92, 2},
            {530, 845, 115, 1}, {610, 825, 90, 0}, {570, 875, 68, 2},
            {2550, 740, 120, 1}, {2620, 710, 95, 0}, {2580, 775, 70, 2},
            {480, 1245, 155, 1}, {1220, 1245, 165, 0}, {1340, 1240, 120, 1},
            {2140, 1245, 165, 1}, {2270, 1240, 135, 0}, {2540, 1235, 115, 2}
        };

        // 1. NATURAL WINDING RIVER & CENTRAL MIRROR LAKE (Adapts per LOTR stage: Shire brook -> Rivendell silver river -> Moria chasm -> Mount Doom MOLTEN LAVA!)
        {
            auto center=[](float y){return riverX(y);};
            auto bank=[](float y){return 58.f+4.4f*sinf(y*.072f)+3.2f*cosf(y*.041f);};
            C sand = st==8 ? rgb(0x4a1d14) : st==7 ? rgb(0x4c4850) : st==6 ? rgb(0xd8f2ff) : st==5 ? rgb(0x6c7c85) : st==3 ? rgb(0x526470) : st==4 ? rgb(0x7c5a46) : rgb(0xe0bf87);
            C water= st==8 ? rgb(0xff6a1a) : st==7 ? rgb(0x8c341a) : st==6 ? rgb(0x6db4d2) : st==5 ? rgb(0x3a6f8c) : st==3 ? rgb(0x286a82) : st==4 ? rgb(0x4d6b75) : st==2 ? rgb(0x5adce8) : st==1 ? rgb(0x458096) : rgb(0x48c7be);
            C deep = st==8 ? rgb(0xffcf3d) : st==7 ? rgb(0xd95e22) : st==6 ? rgb(0x3570a6) : st==5 ? rgb(0x183c57) : st==3 ? rgb(0x123247) : st==4 ? rgb(0x243b45) : st==2 ? rgb(0x1d78b8) : st==1 ? rgb(0x1b465e) : rgb(0x1c82ac);
            C foam = st==8 ? rgb(0xfff096,.85f) : st==7 ? rgb(0xff9c48,.65f) : rgb(0xe5ffff,.79f);
            for(int j=0;j<6;++j){
                float offset[]={12,8,5,2,-4,-18};
                C col[]={rgb(0x243826,.27f),st>=7?rgb(0x2b1d1c):rgb(0x725238),sand,foam,water,deep};
                glDisable(GL_TEXTURE_2D);glBegin(GL_TRIANGLE_STRIP);
                auto c=col[j];glColor4f(c.r,c.g,c.b,c.a);
                for(float y=WORLD_TOP-10;y<WORLD_BOT+18;y+=5){
                    float x=center(y),r=bank(y)+offset[j];
                    glVertex2f(x-r+2*sinf(y*.237f),y);
                    glVertex2f(x+r+2*cosf(y*.18f),y);
                }
                glEnd();
            }
            auto &lake=centralLake;
            for(int j=0;j<7;++j){
                C col[]={rgb(0x293c35,.34f),st>=7?rgb(0x301b18):rgb(0x8f603e),sand,foam,water,deep,st==8?rgb(0xfff2a8,.62f):rgb(0x23689b,.59f)};
                float offset[]={12,9,7,2,0,-9,-25};
                auto c=col[j];
                glBegin(GL_TRIANGLE_FAN);glColor4f(c.r,c.g,c.b,c.a);glVertex2f(lake.x,lake.y);
                for(int k=0;k<=112;++k){
                    float a=k*6.283185f/112;
                    float r=offset[j]+6*sinf(3*a+.3f)+4*cosf(7*a)+2*sinf(14*a);
                    glVertex2f(lake.x+(lake.rx+r)*cosf(a),lake.y+(lake.ry+r*.65f)*sinf(a));
                }
                glEnd();
            }
            for(int k=0;k<86;++k){
                float y=91+fmodf(k*37.58f,1185.f);
                float x=center(y)+(k%2?1:-1)*(bank(y)+6+4*cosf(k));
                if(fabsf(y-lake.y)<79) continue;
                float w=2+float(k%5);
                oval(x,y,w+1,w*.63f+1,rgb(0x4e563f));oval(x-.8f,y-1,w,w*.6f,rgb(0xa8a484));
                oval(x-1,y-2,w*.66f,w*.26f,sand);
                if(k%3 && st<7 && st!=3)for(float a:{-4.f,0.f,3.f})line(x+4,y,x+4+a,y-6-(k%6)+fabsf(a),st==6?paper:st==2?rgb(0xd49b38):rgb(0x597437),2);
            }
            for(int k=0;k<68;++k){
                float y=WORLD_TOP+fmodf(k*53.1f+now*14,WORLD_H);
                float x=center(y)+sinf(k*32.4f)*35;
                if(fabsf(y-lake.y)<65)continue;
                line(x-4,y,x+4,y-1,fade(foam,.48f+.25f*sinf(k+now)),1.5f);
            }
            for(int k=0;k<28;++k){
                float a=k*1.81f;
                float x=lake.x+cosf(a)*86+6*sinf(now+k),y=lake.y+sinf(1.47f*a)*36;
                line(x-6,y,x+6+k%8,y,fade(foam,.5f+.35f*cosf(now*1.6f+k)),1.8f);
            }
        }

        // 2. NATURAL WHISPERING FORESTS (Adapts to Elven Mallorn Woods / Moria Pillar Groves / Mordor Crags!)
        for (int fi = 0; fi < int(std::size(forests)); ++fi) {
            const auto &fz = forests[fi];
            C floorCol = st>=7 ? rgb(0x3b1f1c, 0.44f) : st==6 ? rgb(0x3a6475, 0.46f) : st==3 ? rgb(0x283a4a, 0.45f) : st==2 ? rgb(0x6e5420, 0.40f) : rgb(0x23592f, 0.44f);
            C rimCol = st>=7 ? rgb(0x7a3420, 0.28f) : st==6 ? rgb(0x6496ad, 0.28f) : st==3 ? rgb(0x4c7c8e, 0.28f) : st==2 ? rgb(0xb88c32, 0.30f) : rgb(0x398042, 0.32f);
            oval(fz.x, fz.y + 8, fz.rx * .92f, fz.ry * .78f, fade(floorCol,.28f));
            oval(fz.x, fz.y + 6, fz.rx * 0.82f, fz.ry * 0.65f, rimCol);
            for (int ti = 0; ti < 15; ++ti) {
                float ang = ti * 0.419f + fi * 0.9f;
                float rDist = (ti % 3 == 0) ? 0.42f : 0.78f;
                float tx = fz.x + cosf(ang) * fz.rx * rDist;
                float ty = fz.y + sinf(ang) * fz.ry * rDist;
                float tw = 78.f + (ti % 4) * 16.f;
                trees(tx, ty, tw, (ti + fi) % 2);
            }
            if (war->isExplored(fz.x, fz.y)) {
                const char* zoneTag = st>=7 ? "黑曜石林" : st==3 ? "矮人石柱阵" : st==2 ? "黄金精灵林" : fz.name;
                oval(fz.x, fz.y + fz.ry + 12, 68, 13, fade(ink, 0.52f));
                label(string(zoneTag) + " · 隐蔽", fz.x, fz.y + fz.ry + 12, 13, mint);
            }
        }

        for (auto &pr : props) trees(pr.x, pr.y, pr.w, pr.k);

        for (auto [a, b] : roads) if (!war->routeExists(a, b)) {
            auto &p = city[a], &q = city[b];
            trees(.5f * (p.x + q.x), .5f * (p.y + q.y) + 28, 120, 2);
        }

        // Territory halos ONLY for explored cities!
        auto &m = *war;
        float macroAlpha = std::clamp((1.05f - magnify) * 0.24f, 0.05f, 0.16f);
        for (int i = 0; i < N; ++i) {
            int s = m.t[i].owner;
            if (s < 0) continue;
            if (s != 0 && !m.visible(city[i].x, city[i].y)) continue;
            C fc = rgb(factions[s].colorHex);
            float rad = m.isMother(i) ? 255.f : city[i].kind == GoldMine ? 145.f : (165.f + m.t[i].level * 3.5f);
            oval(city[i].x, city[i].y - 10, rad, rad * 0.62f, fade(fc, macroAlpha));
            ring(city[i].x, city[i].y - 10, rad, rad * 0.62f, fade(fc, macroAlpha * 2.1f), 2.2f);
        }
    }

    void roadArt(int a, int b) {
        using namespace delta;
        auto &m = *war;
        auto &l = city[a], &r = city[b];
        int supplySide = -1;
        for (int s = 0; s < m.numFactions; ++s) {
            if (m.open(a,b) && m.linked(a, s) && m.linked(b, s) && !m.blocked(a, b, s)) {
                if (s == 0 || (m.visible(l.x, l.y) && m.visible(r.x, r.y))) { supplySide = s; break; }
            }
        }
        float len = distance(a, b), seed = 2.81f * a + 4.2f * b;
        int st = war && war->tutorial ? 0 : std::clamp(stage, 0, 8);
        C edgeSoil = st >= 7 ? rgb(0x3a2a28) : st == 6 ? rgb(0x506791) : st == 5 ? rgb(0x40505c) : st == 3 ? rgb(0x3f4c58) : rgb(0x7c482c);
        C soil     = st >= 7 ? rgb(0x6e5a52) : st == 6 ? rgb(0x94b2d8) : st == 5 ? rgb(0x7c8e99) : st == 3 ? rgb(0x8899a6) : st == 4 ? rgb(0xd49658) : rgb(0xdfb372);
        C grit     = st >= 7 ? rgb(0xffa466) : st == 6 ? rgb(0xd8eaff) : st == 3 ? rgb(0xc4d8e6) : rgb(0xffe4a3);

        push(l.x, l.y, 1, atan2f(r.y - l.y, r.x - l.x) * 57.2958f);
        auto midline = [&](float x) { return bend(a,b,x/len); };
        glDisable(GL_TEXTURE_2D);
        for (int layer = 0; layer < 4; layer++) {
            C tint = layer < 2 ? edgeSoil : layer == 2 ? soil : grit;
            float opacity = layer == 0 ? .14f : layer == 1 ? .52f : layer == 2 ? .80f : .18f;
            float width = layer == 0 ? 22 : layer == 1 ? 17 : layer == 2 ? 14.5f : 9;
            glColor4f(tint.r, tint.g, tint.b, opacity);
            glBegin(GL_TRIANGLE_STRIP);
            for (float x = 0; x < len + 10; x += 10) {
                float y = midline(x);
                glVertex2f(x, y - width - 2.2f * sinf(x * .35f + seed));
                glVertex2f(x, y + width + 2.2f * cosf(x * .11f + seed));
            }
            glEnd();
        }
        for (float x = 22; x < len - 20; x += 18) {
            float y = midline(x), s = sinf(x * seed + 1);
            for (int sign : {-1, 1}) {
                float w = sign * (8.5f + s * 2.5f);
                line(x - 6, y + w, x + 7, y + w + 1, fade(edgeSoil, .18f), 2.5f);
                if (s * sign > .24f) {
                    float off = sign * (19 + 4 * cosf(seed + x));
                    oval(x, y + off, 4, 2.5f, edgeSoil);
                    oval(x - .8f, y + off - 1, 3.2f, 1.8f, grit);
                }
            }
            box(x + s * 3, y + s * 10, 4 + s, 2.2f, fade(grit, .75f));
        }
        if (supplySide >= 0) {
            C sc = rgb(factions[supplySide].colorHex);
            C sdark = rgb(factions[supplySide].darkHex);
            for (float x = 12; x < len - 12; x += 12) {
                line(x - 12, midline(x - 12), x, midline(x), fade(sdark, .92f), 9);
                line(x - 12, midline(x - 12), x, midline(x), sc, 4.2f);
            }
            for (float x = 18 + fmodf(now * 26, 62); x < len - 18; x += 62) {
                oval(x, midline(x), 4.2f, 4.2f, paper);
            }
        }
        pop();
    }

    void fieldRoads() {
        using namespace delta;
        auto &m = *war;
        scenery();
        for (auto [a, b] : roads) if (m.routeExists(a,b)) roadArt(a,b);
        for(int i=0;i<spanCount;++i){
            auto &b=m.bridges[i];
            if(!m.routeExists(spans[i].a,spans[i].b))continue;
            float w=88.f/cosf(b.angle);
            push(b.center.x,b.center.y,1.f,b.angle*57.2958f);
            if(!b.intact){
                // Water / magma and scattered timbers fill the break in the road.
                int st = war && war->tutorial ? 0 : std::clamp(stage, 0, 8);
                C brW = st==8 ? rgb(0xff6a1a) : st==7 ? rgb(0x8c341a) : st==6 ? rgb(0x6db4d2) : st==5 ? rgb(0x3a6f8c) : st==3 ? rgb(0x286a82) : rgb(0x48c7be);
                C brD = st==8 ? rgb(0xffcf3d) : st==7 ? rgb(0xd95e22) : st==6 ? rgb(0x3570a6) : st==5 ? rgb(0x183c57) : st==3 ? rgb(0x123247) : rgb(0x1c82ac);
                tile({-w*.77f,-32,1.54f*w,64},brW,8);
                tile({-w*.5f,-37,w,74},brD,6);
                for(int j=-2;j<3;j++){
                    float x=14.f*j+sinf(j+now)*5,y=j*9.f;
                    line(x-10,y,x+8,y-5,fade(st>=7?gold:paper,.65f),2);
                }
            } else tile({-w,-20,2*w,52},rgb(0x17252e,.51f),6);
            int cnt=int(w/6);
            for(int j=-cnt;j<=cnt;++j){
                float x=j*w/cnt;
                if(!b.intact && std::abs(j)<cnt-3)continue;
                box(x-3.2f,-22,6.5f,46,rgb(0x5b3827));
                box(x-2.8f,-19,5.7f,38,j%3?rgb(0xc38953):rgb(0xdbab69));
                box(x-2.8f,-18,1.3f,34,rgb(0xf1c78b));
                for(float side:{-1.f,1.f}){
                    box(x-3.2f,side*21-2,6.5f,3.5f,rgb(0x633b27));
                    if(j%4==0){oval(x,side*21,4,5,ink);oval(x,side*21-2,3,3,gold);}
                }
            }
            for(float side:{-1.f,1.f})for(float dir:{-1.f,1.f}){
                float x=w*side,y=dir*21;
                tile({x-9,y-9,18,20},rgb(0x554e49),2);
                tile({x-8,y-10,16,15},rgb(0xa49c8e),3);
                tile({x-7,y-11,14,9},rgb(0xf6dbac),2);
            }
            pop();
        }
    }
    void fogOverlay() {
        using namespace delta;
        auto &m = *war;
        // Thin translucent WHITE Cloud War Fog (薄薄的白云层 · 透视地形但无视野完全隐藏敌方动向！)
        shroud3State(
            [&](float x, float y) { return m.fog(x, y, 0); },
            [&](float x, float y) { return m.expFog(x, y); },
            WORLD_H, now, WORLD_W, WORLD_TOP);

        // Stage-themed atmospheric weather & ambient particles inside explored vision!
        int st = war && war->tutorial ? 0 : std::clamp(stage, 0, 8);
        if (st == 5) {
            // Helm's Deep: Driving diagonal rainstorm streaks + occasional distant lightning pulse!
            for (int j = 0; j < 130; j++) {
                float x = fmodf(j * 391.7f - now * (190 + (j % 4) * 35) + 4000.f, WORLD_W);
                float y = WORLD_TOP + fmodf(j * 273.3f + now * (460 + (j % 5) * 45), WORLD_H);
                if (m.visible(x, y, 0)) {
                    line(x, y, x - 9.f, y + 24.f, rgb(0xbadcff, 0.34f), 1.4f);
                }
            }
            float flash = fmodf(now * 0.27f, 1.f);
            if (flash > 0.965f) box(0, WORLD_TOP, WORLD_W, WORLD_H, rgb(0xd8ecff, (1.f - flash) * 3.8f));
        } else {
            int pCount = (st == 8 || st == 2 || st == 6) ? 105 : 72;
            for (int j = 0; j < pCount; j++) {
                float h = now * (.28f + (j % 6) * .024f) + j * 4.7f;
                float vx = (st == 2) ? (18 + j % 9) : (st >= 7 ? (12 + j % 8) : (8 + j % 5));
                float vy = (st >= 7 || st == 4) ? -(18 + j % 14) : (st == 6 ? (26 + j % 12) : (st == 2 ? (14 + j % 9) : 7));
                float x = fmodf(j * 493.47f + now * vx + 22 * sinf(h) + 4000.f, WORLD_W + 60) - 30;
                float y = WORLD_TOP + fmodf(j * 364.2f + now * vy + 16 * cosf(h) + 4000.f, WORLD_H);
                if (m.visible(x, y, 0)) {
                    float s = 1.6f + 1.3f * sinf(h * 2);
                    if (st == 2) {
                        oval(x, y, s * 2.1f, s * 1.1f, fade(j % 2 ? gold : rgb(0xff9a38), .72f));
                    } else if (st == 1) {
                        oval(x, y, s * 2.4f, s * 1.6f, fade(j % 2 ? violet : blue, .36f));
                    } else if (st == 3) {
                        oval(x, y, s * 1.2f, s * 1.2f, fade(j % 3 == 0 ? blue : gold, .62f));
                    } else if (st == 4 || st >= 7) {
                        oval(x, y, s * 1.4f, s * 1.9f, fade(j % 2 ? rgb(0xff641a) : gold, st == 8 ? .82f : .64f));
                    } else if (st == 6) {
                        oval(x, y, s * 1.35f, s * 1.35f, fade(paper, .72f));
                    } else {
                        oval(x, y, s, s, fade(gold, .58f));
                    }
                }
            }
        }
        previewOrders();
    }

    void battlefieldEffect(const Effect &f) {
        if (!war->visible(f.x, f.y, 0)) return;
        if (f.type != Meteor && f.type != Fire && f.type != Dust && f.type != Frost) { burst(f); return; }
        float t = std::clamp(f.age / f.life, 0.f, 1.f);
        if (f.type == Dust) {
            for (int i = 0; i < 20; i++) {
                float d = i % 2 ? -1 : 1, dx = d * (45 + 32 * sinf(i * 13.f));
                float x = f.x + dx * (1 + .48f * t), y = f.y - 17 - 55 * sinf(t * 3.14f) + t * 21 * sinf(i * 7.f);
                oval(x, y, 7 + 7 * t, 9 + 9 * t, fade(rgb(0xb38e76), .46f * (1 - t)));
                push(x, y, (1 - t) * .85f, t * 310 + i * 90);
                tile({-6, -6, 12, 12}, ink, 3); tile({-4, -5, 9, 9}, muted, 2); pop();
            }
            return;
        }
        if (f.type==Fire){
            for(int j=0;j<12;++j){
                float x=f.x+cosf(j*2.4f)*f.r*.55f*t,y=f.y-sinf(t*1.6f)*f.r*(.14f+.12f*(j%5));
                float size=std::min(11.f,f.r*.18f)*(1-t);
                oval(x,y,size,size*1.7f,fade(rgb(0xff6b21),1-t));
                oval(x,y+size*.6f,size*.57f,size,fade(gold,1-t));
            }
            return;
        }
        if (f.type == Frost) {
            ring(f.x, f.y, t * f.r, 82 * t, fade(blue, 1 - t), 4);
            for (int j = 0; j < 13; j++) {
                float x = f.x + f.r * .76f * sinf(j * 4.9f), y = f.y + 57 * cosf(j * 4.9f);
                float h = sinf(3.1415f * t) * (24 + j % 4 * 12);
                poly(fade(blue, .66f), {{x - 10, y}, {x + 3, y - h}, {x + 10, y}});
                poly(fade(paper, .84f), {{x - 6, y}, {x + 3, y - h}, {x, y - 3}});
            }
            return;
        }
        for (int i = -1; i <= 1; i++) {
            float x = f.x + i * f.r * .62f, y = f.y + (i == 0 ? .18f : -.1f) * f.r;
            float p = std::clamp(t * 1.4f - .18f * (i + 1), 0.f, 1.f);
            if (p <= 0 || p >= 1) continue;
            if (p < .35f) {
                float h = 1 - p / .35f;
                push(x + 61 * h, y - 147 * h, 1, 23);
                poly(fade(red, .75f), {{-13, 0}, {0, -83}, {13, 0}});
                poly(gold, {{-8, 1}, {0, -53}, {8, 1}});
                oval(0, 0, 12, 15, rgb(0xff6d25)); oval(0, 0, 9, 11, paper); pop();
            } else {
                float u = (p - .35f) / .65f, a = 1 - u;
                oval(x, y, 37 * u, 19 * u, fade(red, .36f * a));
                ring(x, y, 50 * u, 27 * u, fade(gold, a), 5 * a);
                star(x, y - 8, a * 27, fade(paper, a), 6);
                for (int k = 0; k < 11; k++) {
                    float X = x + u * 48 * cosf(k * 2.4f), Y = y - 34 * sinf(3.14f * u) + u * 34 * sinf(k * 2.4f);
                    oval(X, Y, 6 * a, 11 * a, fade(red, a)); oval(X, Y, 3.4f * a, 7 * a, fade(gold, a));
                }
            }
        }
    }






