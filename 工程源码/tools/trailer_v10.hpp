// Capture the same game surfaces and commands as the playable executable.
// Run the MARCH_TRAILER build with the game directory as working directory.
// No progression writes, no background soundtrack, no separate set of models.
bool trailer(){
    std::filesystem::create_directory("qa6");
    auto out=_popen("ffmpeg.exe -hide_banner -loglevel error -y -f rawvideo -pixel_format bgr24 -video_size 1600x900 -framerate 30 -i - -vf vflip -an -pix_fmt yuv420p -c:v libx264 -crf 16 -preset veryfast -movflags +faststart qa6/field_v10.mp4","wb");
    if(!out)return false;
    vector<unsigned char> raw(1600*900*3);
    auto render=[](){g_gfx.beginFrame(1600,900);app.draw();};
    bool success=true;
    auto frame=[&]{
        render();
        glReadPixels(0,0,1600,900,GL_BGR_EXT,GL_UNSIGNED_BYTE,raw.data());
        if(fwrite(raw.data(),1,raw.size(),out)!=raw.size())success=false;
    };
    auto tick=[]{
        app.tick(1.f/60);
        app.alertTime-=1.f/60;
        app.cameraMotion(0,0,1.f/60);
        if(app.screen==Field&&!app.b->result)app.warStep(1.f/60,{});
    };
    auto wait=[&](int n){for(int i=0;i<n;i++){tick();tick();frame();}};
    auto at=[](float x,float y){app.mx=x;app.my=y;};
    auto click=[&](float x,float y){at(x,y);render();app.click();app.release();};
    auto look=[&](float x,float y,int steps){
        app.key(VK_HOME);at(x,y);
        for(int k=0;k<steps;k++)app.panBy(-300);
        at(0,0);
    };
    app.hasJourney=true;at(407,380);wait(62);app.key(VK_RETURN);
    at(1295,821);wait(52);click(1295,821);
    at(370,229);wait(29);at(1382,812);wait(27);click(1382,812);
    at(73,827);wait(24);render();app.click();
    for(int i=0;i<25;i++){
        float t=(i+1.f)/25;t=t*t*(3-2*t);at(73+302*t,827-581*t);
        wait(1);
    }
    wait(12);app.release();
    click(300,815);click(686,507);click(503,815);click(686,507);
    app.key('M');app.key('1');app.key('F');click(686,507);at(0,0);
    int breach=-1,closing=-1;
    for(int j=0;success&&j<60*240&&!app.b->result;j++){
        auto &m=*app.war;
        if(j==12)look(215,520,3);
        if(j==224)look(549,506,2);
        if(j==820)look(0,0,0);
        if(j==1150){app.key('Z');click(1368,240);at(0,0);}
        if(j%180==0&&j>1160){
            if(m.barracks(app.station)&&m.size(0)<m.cap(0)&&m.cash[0]>=troop[0].cost&&m.drill[app.station]<=0){
                app.key('1');app.key('Z');app.sendOrder(delta::Spire);
            }
            for(auto &u:m.units)if(u.side&&u.fighting&&m.visible(u.x(),u.y())&&m.cool[0]<=0){
                m.cast(0,u.x(),u.y());break;
            }
        }
        if(j==1870)look(990,454,2);
        if(j==2410)look(0,0,0);
        auto &t=m.t[delta::Spire];
        if(t.wall<785&&breach<0){
            breach=j;look(1368,245,2);
        }
        if(t.wall<155&&closing<0){closing=j;look(1368,245,3);}
        if(t.gate<=0&&app.magnify>1.01f)look(0,0,0);
        bool show=j>=12&&j<190||j>=230&&j<409||
                  j>=1540&&j<1780||j>=1870&&j<2150||
                  breach>=0&&j<breach+180||closing>=0&&j<closing+340||
                  t.owner<0&&t.repair>.68f;
        if(show&&j%2==0)frame();else if(!show&&j%6==0)render();
        tick();
    }
    bool win=app.b&&app.b->result==1;
    if(win){app.finish();wait(67);}
    auto status=_pclose(out);
    return status==0&&win&&success;
}

