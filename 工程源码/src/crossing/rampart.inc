    // The masonry shares its width and walking surface with the combat simulation.
    void rampart(int i,float x,float y){
        using namespace delta;
        auto &m=*war;auto &t=m.t[i];
        int stage=m.damageStage(i);
        float w=m.frontage(i),top=y+m.parapet(i),base=y+7;
        C dark=rgb(0x403635),stone=rgb(0x968675),cap=rgb(0xe2cca1),lit=rgb(0xb8aa90);
        C cloth=t.owner>=0?rgb(factions[t.owner].colorHex):rgb(0xac7739);
        float shake=t.shake*t.hitTime*4;
        x+=shake*sinf(64*t.hitTime);
        base+=shake*cosf(51*t.hitTime)*.6f;
        auto rock=[&](float a,float b,float size){
            poly(dark,{{a-size,b+2},{a-size*.7f,b-size*.7f},{a+size*.35f,b-size},{a+size,b+2}});
            poly(stone,{{a-size+2,b},{a-size*.55f,b-size*.6f},{a+size*.3f,b-size*.8f},{a+size-2,b}});
            line(a-size*.55f,b-size*.6f,a+size*.3f,b-size*.8f,lit,1.8f);
        };
        if(stage<3){
            int cols=int(w/10);
            float step=2*w/cols;
            for(int j=0;j<cols;j++){
                float a=x-w+j*step;
                bool notch=stage>=1&&(j==1||j==cols-2);
                bool crack=stage==2&&(j==2||j==cols-3||j==0);
                float yy=top+(crack?21.f:notch?9.f:0.f);
                box(a,yy,step+1,base-yy,dark);
                for(int row=0;row<4;row++){
                    float b=base-9*(row+1);
                    if(b<yy)continue;
                    C face=rgb((j*7+row*5)%4==0?0x907f6a:(j+row)%3?0x9e917e:0xa99e89);
                    box(a+1,b,step-1,8,face);
                    box(a+1,b,step-1,1.5f,lit);
                    box(a+1,b+6,step-1,2,fade(dark,.32f));
                    box(a+2,b+2,2,4,fade(cap,.36f));
                    if((j+row)%2)box(a+step*.53f,b,1,8,dark);
                    if((j*3+row)%4==1)oval(a+6,b+4,2,1,fade(dark,.43f));
                }
                box(a,yy-1,step+1,6,dark);box(a+1,yy,step-1,3,cap);
                if(!crack&&!notch){
                    box(a+2,yy-9,step*.6f+2,10,dark);
                    box(a+3,yy-8,step*.6f,8,stone);box(a+3,yy-8,step*.6f,2,cap);
                }
                if(crack||notch)rock(a+7,base+4,6+j%6);
            }
            box(x-w,base-4,w*2,5,fade(dark,.72f));
            for(float dir:{-1.f,1.f}){
                float a=x+dir*w*.67f;
                if(stage<2){
                    poly(dark,{{a-8,top+6},{a+8,top+6},{a+8,top+21},{a,top+28},{a-8,top+21}});
                    poly(cloth,{{a-6,top+7},{a+6,top+7},{a+6,top+20},{a,top+25},{a-6,top+20}});
                    line(a-5,top+9,a+5,top+9,gold,2);
                }
                if(stage){
                    float b=x+dir*w*.44f;
                    line(b,top,b+dir*6,top+10,dark,3);
                    line(b+dir*6,top+10,b-dir*2,top+16,dark,3);
                    line(b-dir*2,top+16,b+dir*4,base-1,dark,2);
                    line(b-dir*2,top+16,b-dir*10,top+14,dark,2);
                }
            }
        }
        if(stage<4){
            for(int j=-5;j<=5;j++){float a=j*.29f;push(x+20*sinf(a),base-16-19*cosf(a),1,16.62f*j);box(-3,-4,7,9,dark);box(-2,-3,5,7,j%2?stone:lit);pop();}
            oval(x,base-17,19,18,dark);box(x-19,base-17,38,18,dark);
            oval(x,base-16,15,15,rgb(0x37241e));box(x-15,base-16,30,17,ink);
            for(int j=-2;j<=2;++j){
                float dy=stage==3?float(abs(j-1)*3):0;
                box(x+j*5-2,base-27+abs(j)*2+dy,4,27-abs(j)*2-dy,rgb(0x815032));
            }
            for(float b:{base-17,base-6}){box(x-14,b,28,3,dark);for(int j:{-11,0,11})oval(x+j,b+1,1,1,cap);}
            if(stage==3)box(x-6,base-14,6,14,ink);
        }
        if(stage>=2){
            for(int j=0;j<23;++j){
                float a=(j*53%101)*.02f-1;
                if(fabsf(a)<.24f || (stage==2&&fabsf(a)<.52f))continue;
                rock(x+a*w,base+3+sinf(j*9)*6,5+(j*13%10));
            }
        }
        if(t.collapse>0){
            float f=1-t.collapse/.70f;
            for(int j=0;j<15;++j){
                float a=(j*47%101)*.02f-1,b=base-13-(28+5*(j%8))*sinf(f*3.14159f);
                push(x+a*w*(.47f+f),b,1-f*.65f,a*f*410);
                rock(0,0,6+(j%5));pop();
            }
        }
    }

    void wallSparks(){
        for(int i=0;i<delta::N;++i){
            auto &t=war->t[i];
            if(t.hitTime<=0||!war->visible(t.hitX,t.hitY))continue;
            float f=1-t.hitTime*4, x=t.hitX,y=t.hitY;
            for(int j=0;j<6;++j){
                float dx=cosf(4.5f*j)*f*(15+t.shake*5);
                float dy=-(12+4*j)*sinf(f*2.6f)+f*f*(t.ember?-25:24);
                float s=(1-f)*(t.ember?3.8f:2.3f+t.shake);
                oval(x+dx,y+dy,s,s*(t.ember?1.8f:.85f),t.ember?rgb(0xff8325):rgb(0x947859));
                oval(x+dx,y+dy-1,s*.63f,s*.56f,t.ember?gold:rgb(0xe7d5b6));
            }
        }
    }

