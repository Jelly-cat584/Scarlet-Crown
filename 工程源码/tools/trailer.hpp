// Developer-only capture of a scripted session. Build with -DMARCH_TRAILER.
bool trailer(){
    std::filesystem::create_directory("qa6");
    auto out=_popen("ffmpeg.exe -loglevel error -y -f rawvideo -pixel_format bgr24 -video_size 1600x900 -framerate 30 -i - -vf vflip -an -pix_fmt yuv420p -c:v libx264 -crf 17 -preset veryfast -movflags +faststart qa6/demo.mp4","wb");
    if(!out)return false;
    vector<unsigned char> pixels(1600*900*3);
    auto frame=[&]{
        app.tick(1.f/30);
        g_gfx.beginFrame(1600,900);app.draw();
        glReadPixels(0,0,1600,900,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixels.data());
        fwrite(pixels.data(),1,pixels.size(),out);
    };
    app.mx=app.my=0;
    auto frames=[&](int n){while(n--)frame();};
    app.p.reward(0,3);app.mx=1260;app.my=658;frames(68);
    app.choose(1);app.mx=app.my=0;frames(108);
    app.p.cleared=8;app.p.medals=19;app.p.deck={0,1,2,4,7};app.p.aura={0,3};
    app.scene(Camp);app.focus=4;frames(45);app.page=1;app.focus=14;frames(65);
    app.stage=1;app.start();
    auto &m=*app.b;
    auto advance=[&](int frames,bool draw=true){
        for(int i=0;i<frames;i++){
            m.step(1.f/60);m.step(1.f/60);
            if(draw)frame();else app.tick(1.f/30);
        }
    };
    m.hire();advance(50);m.hire();advance(34);
    m.recruit(1);advance(57);m.recruit(0);advance(57);m.hire();advance(102);
    if(m.flags[0].owner==1){
        app.pickTown(0);app.mx=543;app.my=414;frames(67);app.mx=app.my=0;
        m.construct(0,Campfire);app.town=-1;
    }
    advance(90);m.recruit(2);advance(20);m.recruit(0);advance(80);
    for(int i=0;i<470;i++){
        if(i%44==0)m.recruit((i/44)%3);
        if(i==160){m.select(0);app.mx=m.lead()-app.scroll+50;app.my=520;}
        if(i==179){m.cast(m.lead()+50);app.mx=app.my=0;}
        if(i==290&&m.flags[0].owner==1&&m.gold[0]>=90)m.raid(0);
        advance(1,i>96&&i<306);
    }
    advance(159);
    for(int s:{4,8}){
        app.p.deck=s==4?vector<int>{0,1,9,10,5}:vector<int>{0,14,2,12,15};
        app.p.magic={2,4};app.p.aura={0,4};app.stage=s;app.start();
        auto &fight=*app.b;int idx=1;
        for(int i=0;i<1320;++i){
            if(i%60==0){
                if(i<300)fight.hire();
                if(fight.gold[0]>=troop[fight.build.deck[idx]].cost){
                    fight.recruit(idx);idx=(idx+1)%5;
                }
            }
            if(i==1010||i==1180){
                fight.select(i==1010?0:1);fight.cast(fight.lead()+40);
            }
            fight.step(1.f/60);fight.step(1.f/60);
            if(i>=1070-(s==8?90:160))frame();
            else app.tick(1.f/30);
        }
    }
    return _pclose(out)==0;
}


