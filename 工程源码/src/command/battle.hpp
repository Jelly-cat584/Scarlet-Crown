#pragma once
#include "campaign.hpp"
namespace march {
inline float sq(float x){return x*x;}
inline float range(float dx,float dy){return std::sqrt(dx*dx+dy*dy);}
struct Keys {int dx=0,dy=0;bool strike=false,guard=false,skill=false,run=false;};
struct Soldier {
    int id,kind,side;
    float x,y,hp,maxhp,damage,home;
    float face=1,phase=0,pace=0,wind=0,cd=0,skill=0,stun=0,flash=0,parry=0,fury=0,guardTime=0,blockCd=0,dash=0;
    bool block=false;
    int station=-1;
    float ward=0;
    int viewDir=0; // 0=Side, 1=Front(South), 2=Back(North)
    int vetRank=0; // 0=Recruit, 1=Veteran(老兵), 2=Elite(精锐), 3=Golden Champion(黄金士兵!)
    bool defending=false,mining=false,hasBag=false,pushingCart=false,sieging=false,building=false;
    bool alive()const{return hp>0;}
};
enum Facility {Empty,Campfire,Watch,Infirmary};
inline constexpr int priceList[]={0,85,70,60};
inline constexpr const char* buildings[]={"空地","兵营","箭塔","医馆"};
struct Flag {
    float x,control=0;
    int owner=0,building=0;
    float timer=0,works=0;
    bool known=false;
};
struct Miner {
    int side,index;
    float x,y,progress=0,stride=0;
    int bag=0;
    bool fleeing=false;
};
constexpr int hireCost=35,capacity=36,raidCost=90,mineGuard=3;
constexpr float holdTime=22;
struct Delivery {float x,y,age;int amount;};

struct Shot {float x,y,tx,ty,power,t,duration;int target,kind,team;};
enum Fx {Spark,Parry,Heal,Fire,Frost,Shock,Stars,Haste,Dust,Death,Dash,Claim,Meteor};
struct Effect {Fx type;float x,y,r,age,life;};
struct Battle {
    Profile build;
    int stage,possess=0,serial=0,next=0,spawned[2]{},kills=0,order=0,aim=-1,result=0;
    float width;
    bool boss=false;
    float time=0,delay=2,post=0,gun[2]{},hp[2],maxhp[2],blink[2]{};
    float strikeAt=-1, warning=0,enemyMagic=33;
    array<Flag,3> flags;
    array<float,classes> ready{};
    array<float,6> spellCD{};
    vector<Soldier> units;
    vector<Shot> shots;
    vector<Effect> effects;
    vector<string> sounds;
    string notice;float duration=0;
    vector<Miner> miners;
    vector<Delivery> deliveries;
    int gold[2]{135,120},banked[2]{},spent[2]{};
    float training[2]{},siege[2]{},light=0,beacon=0,plan=10;
    bool conquest=false;
    float redLight=0,redBeacon=0;
    float tunnel[2]{},raidCD[2]{},aiRaid=43;
    int sorties[2]{},chain=0,record=0;
    float chainTime=0,impact=0;
    struct Number {float x,y,life;int value;};
    vector<Number> hits;
    int boon;
    Battle(int s,const Profile &p):build(p),stage(s),width(3400+400*(s/3)),boon(p.bonus(s)){
        hp[0]=maxhp[0]=1500+(boon==2?400:0);hp[1]=maxhp[1]=1650+stage*182;
        units.reserve(84);
        for(int i=0;i<3;++i)flags[i].x=width*(i+1)*.25f;
        deploy(p.deck.front(),0);deploy(chapter[s].wave[0],1);next=1;
        // Both towns begin with one working miner and a finite treasury.
        for(int t=0;t<2;++t)addMiner(t);
    }
    void say(const string &s){notice=s;duration=2.25f;}
    void fx(Fx type,float x,float y,float r,float life=.42f){effects.push_back({type,x,y,r,0,life});}
    int count(int team)const{int n=0;for(auto &u:units)n+=u.alive()&&u.side==team;return n;}
    int held(int team)const{int n=0;for(auto &f:flags)n+=f.owner==(team?-1:1);return n;}
    float home(int t)const{return t?width-155:155;}
    float mine(int t)const{return t?width-405:405;}
    int workers(int t)const{int n=0;for(auto &w:miners)n+=w.side==t;return n;}
    void addMiner(int t){
        int i=workers(t);
        miners.push_back({t,i,home(t),454.f+32*(i%5)});
    }
    bool pay(int t,int amount){
        if(gold[t]<amount){
            if(!t)say("金币不够，等矿工把金矿运回城");
            return false;
        }
        gold[t]-=amount;spent[t]+=amount;return true;
    }
    void hire(int t=0){
        if(workers(t)>=5){if(!t)say("矿区已有 5 名矿工");return;}
        if(training[t]>0||!pay(t,hireCost))return;
        training[t]=1.45f;
        if(!t)sounds.push_back("step_left");
    }
    void harvest(float dt){
        for(auto &d:deliveries)d.age+=dt;
        std::erase_if(deliveries,[](auto &d){return d.age>1.2f;});
        bool raid[2]{};
        for(int t=0;t<2;t++){
            if(training[t]>0&&(training[t]-=dt)<=0){training[t]=0;addMiner(t);}
            for(auto &v:units)if(v.side!=t&&v.alive()&&std::abs(v.x-home(t))<350)raid[t]=true;
        }
        for(auto &m:miners){
            const int t=m.side;
            m.fleeing=raid[t];
            float dest=m.bag||m.fleeing?home(t):mine(t)+(t?1:-1)*(14+(m.index%3)*16);
            if(std::abs(m.x-dest)>1){
                m.x+=std::clamp(dest-m.x,-dt*144,dt*144);m.stride+=dt*13;
            }else if(m.bag){
                gold[t]+=m.bag;banked[t]+=m.bag;
                deliveries.push_back({m.x,m.y,0,m.bag});
                if(t==0)sounds.push_back("loot_drop");
                m.bag=0;
            }else if(!m.fleeing){
                m.progress+=dt/(t==0&&build.has(0)?1.45f:2.24f);
                if(m.progress>=1){
                    m.bag=25+(!t?(build.has(4)?5:0)+(boon==0?3:0):0);
                    m.progress=0;
                }
            }
        }
    }
    int reach(int k,int t)const{return troop[k].reach+(!t&&boon==5&&troop[k].reach>170?40:0);}
    float fogDistance(float x,int t=0)const{
        float d=(t?width-x:x)-690;
        if((t?redLight:light)>0)d=std::min(d,std::abs(x-(t?redBeacon:beacon))-700);
        for(auto &f:flags)if(f.owner==(t?-1:1))d=std::min(d,std::abs(f.x-x)-(f.building==Watch&&f.works<=0?620:380));
        for(auto &u:units)if(u.side==t&&u.alive())d=std::min(d,std::abs(u.x-x)-(u.kind==8?580:420)-(!t&&boon==1?140:0));
        return d;
    }
    bool visible(float x,int t=0)const{return fogDistance(x,t)<=0;}
    float lead()const{
        float x=155;
        for(auto &u:units)if(!u.side&&u.alive())x=std::max(x,u.x);
        return x;
    }
    bool connected(int idx,int side)const{
        if(idx<0||idx>=3)return false;
        for(int i=side?2:0;;i+=side?-1:1){
            if(flags[i].owner!=(side?-1:1))return false;
            if(i==idx)return true;
        }
    }
    float muster(int side)const{
        float x=home(side);
        for(int n=0;n<3;n++){
            int i=side?2-n:n;
            auto &f=flags[i];if(!connected(i,side))break;
            if(f.building==Campfire&&f.works<=0)x=f.x;
        }
        return x;
    }
    int cost(int kind,int side=0)const{return priceList[kind]-(side==0&&boon==3?25:0);}
    bool construct(int index,int kind,int side=0){
        if(index<0||index>2||kind<1||kind>3)return false;
        auto &f=flags[index];
        if(f.owner!=(side?-1:1)||f.works>0||kind==f.building)return false;
        if(!pay(side,cost(kind,side)))return false;
        f.building=kind;f.works=3;f.timer=0;
        if(!side){sounds.push_back("heavy_slam");say(string(buildings[kind])+" 施工中，守住据点 3 秒");}
        return true;
    }
    int stationed(int index)const{
        int n=0;for(auto &u:units)if(!u.side&&u.station==index&&u.alive())++n;return n;
    }
    void garrison(int index){
        if(stationed(index)){
            for(auto &u:units)if(!u.side&&u.station==index)u.station=-1;
            say("驻军重新归队");return;
        }
        for(int i=0;i<3;++i){
            Soldier *nearest=nullptr;float gap=width;
            for(auto &u:units)if(!u.side&&u.station<0&&u.id!=possess&&u.alive()){
                float d=std::abs(u.x-(index==mineGuard?450:flags[index].x));
                if(d<gap){gap=d;nearest=&u;}
            }
            if(nearest)nearest->station=index;
        }
        say(stationed(index)?(index==mineGuard?"分兵护矿，按 V 撤回守卫":"驻军独立守城，主力继续执行军令"):"暂无可调动部队");
    }
    bool raid(int source,int side=0){
        if(tunnel[side]>0||raidCD[side]>0||!connected(source,side)||count(side)+3>capacity)return false;
        if(!pay(side,raidCost))return false;
        tunnel[side]=7;raidCD[side]=49;
        ++sorties[side];
        if(side){
            sounds.push_back("bestiary_alert");
        }
        else{
            // Pull a portion of the enemy field army back to protect its mine.
            int defenders=0;
            for(auto &u:units)if(u.side&&u.kind!=keeper&&u.x>width*.52f&&defenders<2){
                u.station=mineGuard;defenders++;
            }
        }
        return true;
    }
    int reserved(int t)const{return tunnel[t]>0?3:0;}
    void sortiesStep(float dt){
        for(int t=0;t<2;t++){
            raidCD[t]=std::max(0.f,raidCD[t]-dt);
            if(tunnel[t]>0&&(tunnel[t]-=dt)<=0){
                tunnel[t]=0;
                for(int i=0;i<3;i++)deploy(i==0?8:0,t,t?466+24*i:width-466-24*i);
                fx(Dust,mine(1-t),515,122,.56f);
                sounds.push_back("heavy_slam");
                say(t?"红军突入矿区！按 Home 查看，V 调兵回防":"奇袭队已抵敌矿，敌军矿工正在撤离");
            }
        }
        if(raidCD[0]<31)for(auto &u:units)if(u.side)u.station=-1;
        if(stage>=4&&(aiRaid-=dt)<=0){
            if(raid(2,1))aiRaid=57;else aiRaid=2;
        }
    }
    void facilities(float dt){
        for(auto &f:flags){
            if(visible(f.x))f.known=true;
            if(!f.owner||!f.building)continue;
            if(f.works>0){
                f.works-=dt;
                if(f.works<=0){fx(Claim,f.x,455,78);if(f.owner>0)sounds.push_back("bonfire_lit");}
                continue;
            }
            if((f.timer-=dt)>0)continue;
            int t=f.owner<0;
            if(f.building==Watch){
                Soldier *closest=nullptr;float best=346;
                for(auto &u:units)if(u.side!=t&&u.alive()&&std::abs(u.x-f.x)<best){
                    closest=&u;best=std::abs(u.x-f.x);
                }
                if(closest){shoot(f.x,324,*closest,43,2,t);f.timer=.9f;}
            }else if(f.building==Infirmary){
                bool healed=false;
                for(auto &v:units)if(v.alive()&&v.side==t&&v.hp<v.maxhp&&std::abs(v.x-f.x)<190){
                    v.hp=std::min(v.maxhp,v.hp+19);healed=true;
                }
                if(healed)fx(Heal,f.x,514,180,.68f);
                f.timer=1.6f;
            }
        }
    }
    Soldier* find(int id){for(auto &u:units)if(u.id==id&&u.alive())return &u;return nullptr;}
    void deploy(int k,int team,float x=0){
        auto &d=troop[k];float strength=team?(.81f+.046f*std::min(stage,5)+.013f*std::max(0,stage-5)):1.f;
        float life=d.hp*strength*(k==keeper&&stage==8?2:1);
        float lane=440+36*((spawned[team]++*3+2)%5);
        units.push_back({++serial,k,team,x?x:muster(team),lane,life,life,d.power*strength,lane,team?-1.f:1.f});
        units.back().skill=1.5f;
    }
    void sendSquad(int k,int side){
        float source=muster(side);
        for(int i=0;i<formation(k);i++){
            deploy(k,side,source+i*(side?-19:19));
            units.back().phase=i*1.75f;
        }
        if(!side||visible(source))fx(Claim,source,510,70,.41f);
    }
    void recruit(int slot){
        if(slot<0||slot>=int(build.deck.size()))return;
        int k=build.deck[slot];auto &d=troop[k];
        if(ready[k]>0)return;
        
        if(count(0)+reserved(0)+formation(k)>capacity){say("没有足够的空位召集整队");return;}
        if(!pay(0,d.cost))return;
        ready[k]=d.cooldown;sendSquad(k,0);sounds.push_back("step_left");
    }
    void command(int mode,float x=0){
        order=mode;post=x;
        sounds.push_back("horn_battle");
        say(mode==0?"全军推进，摧毁红塔":mode==1?"守住最前方的蓝旗，无旗时退守蓝塔":"全军集结，控制此处");
    }
    float line()const{
        if(order==2)return post;
        float x=490;for(auto &f:flags)if(f.owner==1)x=f.x;return x;
    }
    void select(int slot){
        if(slot>=int(build.magic.size()))return;
        int k=build.magic[slot];if(spellCD[k]>0){say("法术正在恢复");return;}
        aim=aim==k?-1:k;duration=0;
    }
    void hit(Soldier &v,float amount,bool pierce=false,float stun=0){
        if(!v.alive())return;
        if(!v.side&&build.has(2))amount*=.84f;
        if(v.id==possess)amount*=build.has(5)?.5f:.78f;
        if(v.ward>0)amount*=.5f;
        if(v.block&&!pierce&&v.stun<=0){
            amount*=(v.kind==1||v.kind==14)?.18f:.34f;v.parry=.24f;
            fx(Parry,v.x+v.face*19,v.y-32,19,.23f);sounds.push_back("shield_parry");
        }else{
            v.stun=std::max(v.stun,stun*(v.kind==keeper?.45f:1.f));v.flash=.14f;
            fx(Spark,v.x,v.y-35,16,.22f);
        }
        if(amount>=40&&visible(v.x)){
            hits.push_back({v.x,v.y-(v.kind==keeper?162.f:100.f),.62f,int(amount)});
            if(amount>=90)impact=std::max(impact,.16f);
        }
        v.hp-=amount;
        if(!v.alive()){
            if(v.side){
                ++kills;
                chain=chainTime>0?chain+1:1;chainTime=2.65f;record=std::max(record,chain);
                if(chain==4||chain==8)sounds.push_back("achievement_ding");
            }
            if(possess==v.id){possess=0;say("附身结束，点击另一名蓝军士兵可继续操控");}
            fx(Death,v.x,v.y-22,34,.52f);
        }
    }
    void cast(float x){
        if(aim<0||spellCD[aim]>0)return;
        if(!visible(x)){say("视野不足，派斥候探路");return;}
        int k=aim;aim=-1;
        if(k==5&&count(0)+reserved(0)>capacity-2){say("援兵需要两个空位");return;}
        float radius=k==4?90:155;
        if(k==5){deploy(0,0,x);deploy(0,0,std::max(145.f,x-18));}
        for(auto &v:units)if(v.alive()&&std::abs(v.x-x)<=radius){
            if(k==0&&v.side)hit(v,95,true);
            if(k==1&&!v.side)v.hp=std::min(v.maxhp,v.hp+110);
            if(k==2&&v.side)hit(v,38,true,3);
            if(k==3&&!v.side)v.fury=7;
            if(k==4&&v.side)hit(v,170,true,1);
        }
        constexpr Fx types[]={Fire,Heal,Frost,Haste,Stars,Claim};
        const char* audio[]={"fire_burn","holy_heal","frost_cast","horn_battle","thunder_strike","summon_imp"};
        fx(types[k],x,515,radius,.88f);sounds.push_back(audio[k]);spellCD[k]=spells[k].cd;
    }
    void special(Soldier &u,Soldier *target,bool manual){
        if(u.kind<4||u.skill>0||u.block||u.stun>0)return;
        float x=u.x,r=138;
        if(u.kind>=8&&u.kind<keeper){
            int k=u.kind;
            if(k!=8&&(!target||std::abs(target->x-x)>reach(k,u.side)+(k==11||k==14?240:55))){
                if(manual&&duration<=0)say("靠近敌军再使用技能");
                return;
            }
            if(k==8){
                if(!u.side){light=5;beacon=x+560;fx(Claim,x,505,132);}
                else {redLight=5;redBeacon=x-560;}
            }else if(k==11||k==14){
                for(auto &v:units)if(v.side==u.side&&v.alive()&&std::abs(v.x-x)<204){
                    if(k==11)v.fury=std::max(v.fury,4.f);else v.ward=4;
                }
                fx(k==11?Haste:Claim,x,509,204,.65f);
            }else if(k==9||k==13){
                hit(*target,u.damage*(k==9?1.45f:2.1f),true,k==9?1.55f:0);
                fx(Stars,target->x,target->y,40,.32f);
            }else{
                float center=k==10?x:target->x;
                for(auto &v:units)if(v.side!=u.side&&v.alive()&&std::abs(v.x-center)<145)
                    hit(v,u.damage*(k==12?.85f:1.64f),true,k==12?2:0);
                fx(k==10?Shock:k==12?Frost:Fire,center,510,145,.6f);
            }
            if(!u.side||visible(x))sounds.push_back(k==12?"frost_cast":k==8?"crystal_chime":k==13?"rifle_shot":k==15?"fire_burn":k==11?"horn_battle":"heavy_slam");
            u.wind=.34f;u.skill=k==8?10:8;return;
        }
        if(u.kind==4){
            bool need=false;
            for(auto &v:units)if(v.side==u.side&&v.alive()&&std::abs(v.x-x)<185&&v.maxhp-v.hp>=26)need=true;
            if(!need&&!manual)return;
            for(auto &v:units)if(v.side==u.side&&v.alive()&&std::abs(v.x-x)<185)v.hp=std::min(v.hp+56,v.maxhp);
            fx(Heal,x,512,185,.69f);sounds.push_back("holy_heal");
        }else{
            if(u.kind==7)r=300;
            if(u.kind==6)r=175;
            if(!target||std::abs(target->x-x)>r){if(manual&&duration<=0)say("靠近敌军再使用技能");return;}
            if(u.kind==7){x=target->x;r=107;}
            if(u.kind==6){
                u.face=target->x>u.x?1.f:-1.f;
                float dest=std::clamp(x+160*u.face,155.f,width-155.f);
                x=(x+dest)*.5f;u.x=dest;u.dash=.35f;r=105;
            }
            for(auto &v:units)if(v.side!=u.side&&v.alive()&&std::abs(v.x-x)<r)
                hit(v,u.damage*(u.kind==6?2.2f:1.4f),u.kind==7,u.kind==5||u.kind==keeper?1.3f:0);
            fx(u.kind==7?Stars:u.kind==6?Dash:Shock,x,u.y,r,.5f);
            sounds.push_back(u.kind==7?"thunder_strike":u.kind==6?"sword_slash":"heavy_slam");
        }
        u.wind=.33f;u.skill=u.kind==keeper?5:7;
    }
    void shoot(float x,float y,Soldier &v,float power,int k,int side){
        float duration=range(x-v.x,y-v.y)/635;
        shots.push_back({x,y,v.x,v.y-36,power,0,std::max(.12f,duration),v.id,k,side});
        sounds.push_back(k==2?"arrow_loose":"void_bolt");
    }
    void attack(Soldier &u,Soldier *v){
        auto &d=troop[u.kind];float power=u.damage;
        if(u.id==possess)power*=build.has(5)?2:1.45f;
        if(u.fury>0)power*=1.35f;
        if(u.kind==10&&u.hp<u.maxhp*.5f)power*=1.7f;
        if(!u.side&&boon==4&&d.reach<=170)power*=1.16f;
        u.wind=.36f;u.cd=d.interval/(u.fury>0?1.55f:1)/(u.side==0&&build.has(3)?1.22f:1);
        if(!v){
            int i=1-u.side;
            if(d.reach>170){
                float x=i?width-140:140;
                shots.push_back({u.x,u.y-37,x,u.y-44,power*(u.kind==15?2.f:.66f),0,std::max(.12f,std::abs(x-u.x)/635),0,u.kind,u.side});
                sounds.push_back(u.kind==2?"arrow_loose":"void_bolt");return;
            }
            hp[i]-=power*(u.kind==5?2.5f:1.f);
            blink[i]=.15f;fx(Spark,i?width-140:140,u.y-44,33);
            sounds.push_back("heavy_slam");
        }else if(d.reach>170)shoot(u.x,u.y-37,*v,power,u.kind,u.side);
        else{
            hit(*v,power*((u.kind==3&&(v->kind==1||v->kind==14))?1.8f:1.f),u.kind==3);
            sounds.push_back("sword_slash");
        }
    }
    void act(Soldier &u,const Keys &key,float dt){
        auto &d=troop[u.kind];bool manual=u.id==possess;
        float dir=u.side?-1:1, goal=u.side?145:width-145;
        bool defend=!manual&&((!u.side&&order)||u.station>=0);
        float anchor=defend?(u.station==mineGuard?(u.side?width-450:450):u.station>=0?flags[u.station].x:line()):goal;
        for(float *t:{&u.ward,&u.wind,&u.cd,&u.skill,&u.stun,&u.flash,&u.fury,&u.parry,&u.blockCd,&u.dash})
            *t=std::max(0.f,*t-dt);
        u.pace=0;u.block=false;
        if(u.stun>0)return;
        Soldier *target=nullptr;float dist=width+200;
        for(auto &v:units)if(u.side!=v.side&&v.alive()){
            float h=range(u.x-v.x,(u.y-v.y)*.73f);
            if(h<dist){target=&v;dist=h;}
        }
        int radius=reach(u.kind,u.side);
        bool engaged=dist<=radius;
        bool tower=std::abs(u.x-goal)<=radius;
        if(manual){
            u.block=key.guard&&u.wind<.18f;
            if(key.dx)u.face=key.dx;
            else if(target&&dist<330)u.face=target->x>u.x?1:-1;
        }else{
            if(target&&dist<radius+32&&u.blockCd<=0&&u.wind<=0&&u.cd>.12f){
                u.guardTime=(u.kind==1||u.kind==14)?.64f:.26f;u.blockCd=u.kind==1?1.2f:2.9f;
            }
            u.guardTime-=dt;u.block=u.guardTime>0;
            u.face=(target&&dist<radius+50)?(target->x>=u.x?1:-1):dir;
        }
        if(!manual||key.skill)special(u,target,manual);
        if(u.wind>.18f||u.dash>0)return;
        if((!manual||key.strike)&&!u.block&&u.cd<=0){
            if(engaged&&target->alive()){u.face=target->x>=u.x?1:-1;attack(u,target);return;}
            if(tower){u.face=dir;attack(u,nullptr);return;}
            if(manual){u.wind=.3f;u.cd=.38f;sounds.push_back("sword_slash");}
        }
        float dx=0,dy=0;bool run=false;
        if(manual){dx=key.dx;dy=key.dy;run=key.run;}
        else{
            bool fallBack=defend&&(u.x-anchor)*dir>104;
            bool chase=target&&(!defend||std::abs(target->x-anchor)<150)&&dist<340;
            if(fallBack||(!engaged&&(!tower||defend))){
                float gx=anchor,gy=u.home;
                if(chase&&!fallBack){gx=target->x;gy=target->y;}
                else if(defend)gx-=d.reach>150?92*dir:0;
                dx=gx-u.x;dy=gy-u.y;
                if(range(dx,dy)<6){dx=dy=0;}
                run=fallBack||(!defend&&dist>175)||std::abs(dx)>190;
                if(std::abs(dx)>4)u.face=dx>0?1:-1;
            }
            if(defend&&dx==0&&dy==0&&!engaged)u.block=true;
        }
        float len=range(dx,dy);
        if(len>0){
            float speed=1.18f*d.speed*(run?1:.56f)*(u.block?.45f:1)*(manual?1.55f:1)*(u.side==0&&build.has(1)?1.22f:1);
            u.pace=run?1:.56f;u.phase+=dt*(run?14:8);
            u.x+=speed*dx/len*dt;u.y+=speed*dy/len*dt;
        }
    }
    void occupy(float dt){
        for(auto &f:flags){
            int blue=0,red=0;
            for(auto &u:units)if(u.alive()&&std::abs(f.x-u.x)<123)(u.side?red:blue)+=u.kind==8?2:1;
            float prev=f.control;
            if(blue!=red)f.control=std::clamp(prev+std::clamp(blue-red,-3,3)*dt*.68f,-1.f,1.f);
            int was=f.owner;
            if(f.control>=1)f.owner=1;
            else if(f.control<=-1)f.owner=-1;
            else if(f.control*f.owner<=0)f.owner=0;
            if(was!=f.owner&&was){
                if(was==1){
                    for(auto &u:units)if(u.station>=0&&u.station<3&&flags[u.station].x==f.x)u.station=-1;
                    say("据点失守，检查兵营的补给线");
                }
                f.works=0;f.building=Empty;
            }
            if(was!=f.owner&&f.owner!=0){
                fx(Claim,f.x,500,94,.62f);
                if(f.owner==1)sounds.push_back("crystal_chime");
            }
        }
    }
    void waves(float dt){
        delay-=dt;plan-=dt;
        int k=chapter[stage].wave[next%8];
        int desired=2+(stage>=1)+(stage>=4)+(stage>=7);
        if(time>2+workers(1)*4&&workers(1)<desired&&gold[1]>=hireCost)hire(1);
        if(plan<=0){
            plan=9;
            for(int i=0;i<3;i++)if(flags[i].owner==-1&&!flags[i].building){
                int kind=i==2?Campfire:(stage%2?Watch:Infirmary);
                if(gold[1]>=cost(kind,1)+20&&stage>0){construct(i,kind,1);break;}
            }
        }
        bool saving=stage>=4&&aiRaid<4&&flags[2].owner<0&&count(1)>=3;
        if(!saving&&delay<=0&&gold[1]>=troop[k].cost&&count(1)+reserved(1)+formation(k)<=capacity-(stage%3==2&&!boss)){
            pay(1,troop[k].cost);
            sendSquad(k,1);++next;delay=3.15f-stage*.225f;
        }
        if(stage%3==2&&!boss&&time>=35){
            deploy(keeper,1);boss=true;say("守钟人登场！避开他的重锤");sounds.push_back("dragon_breath");
        }

        if(stage<3)return;
        enemyMagic-=dt;
        if(enemyMagic<0&&strikeAt<0){
            int best=0;
            for(auto &v:units)if(!v.side&&visible(v.x,1)){
                int n=0;for(auto &u:units)if(!u.side&&std::abs(u.x-v.x)<108)n++;
                if(n>best){best=n;strikeAt=v.x;}
            }
            if(strikeAt>=0){warning=2.4f;sounds.push_back("bestiary_alert");say("敌军炮击！离开红圈或格挡");}
        }
        if(strikeAt>=0&&(warning-=dt)<=0){
            for(auto &u:units)if(!u.side&&std::abs(u.x-strikeAt)<108)hit(u,55+stage*4);
            fx(Fire,strikeAt,510,108,.8f);strikeAt=-1;enemyMagic=24-stage;sounds.push_back("fire_burn");
        }
    }
    void step(float dt,const Keys &key={}){
        if(result)return;
        sounds.clear();time+=dt;duration-=dt;chainTime-=dt;impact=std::max(0.f,impact-dt);
        for(auto &h:hits)h.life-=dt;
        std::erase_if(hits,[](auto &h){return h.life<=0;});
        for(auto &f:effects)f.age+=dt;
        std::erase_if(effects,[](auto &f){return f.age>f.life;});
        for(float &t:ready)t=std::max(0.f,t-dt);
        for(float &t:spellCD)t=std::max(0.f,t-dt);
        redLight-=dt;light-=dt;harvest(dt);facilities(dt);sortiesStep(dt);
        waves(dt);
        for(int i=0;i<2;i++){
            blink[i]-=dt;gun[i]-=dt;
            float x=i?width-105:105;
            if(gun[i]<=0)for(auto &u:units)if(u.alive()&&u.side!=i&&std::abs(x-u.x)<(boon==2&&!i?495:385)){
                shoot(x,369,u,24+stage*.8f,2,i);gun[i]=1.15f;break;
            }
        }
        for(auto &b:shots){
            if(!b.target){
                if((b.t+=dt)>=b.duration){
                    int tower=1-b.team;hp[tower]-=b.power;blink[tower]=.15f;
                    fx(Spark,b.tx,b.ty,28);sounds.push_back("heavy_slam");
                }
            }else if(auto v=find(b.target)){
                b.tx=v->x;b.ty=v->y-36;
                if((b.t+=dt)>=b.duration)hit(*v,b.power,b.kind==9);
            }else b.t=b.duration;
        }
        std::erase_if(shots,[](auto &b){return b.t>=b.duration;});
        for(auto &u:units)if(u.alive())act(u,key,dt);
        std::erase_if(units,[](auto &u){return !u.alive();});
        // Spread ranks along the depth axis while keeping targets within weapon reach.
        for(size_t i=0;i<units.size();i++){
            auto &u=units[i];
            for(size_t j=i+1;j<units.size();j++){
                auto &v=units[j];float dx=v.x-u.x,dy=(v.y-u.y)*1.52f;
                float len=range(dx,dy);
                if(len>=43)continue;
                if(len<.01f){dy=1;len=1;}
                float shift=(43-len)*std::min(.4f,dt*6)/len;
                u.x-=dx*shift;u.y-=dy*shift;v.x+=dx*shift;v.y+=dy*shift;
            }
        }
        for(auto &u:units){u.x=std::clamp(u.x,145.f,width-145.f);u.y=std::clamp(u.y,426.f,597.f);}
        occupy(dt);
        for(int t=0;t<2;t++){
            siege[t]=held(t)==3?siege[t]+dt:0;
            if(siege[t]>=holdTime){result=t?-1:1;conquest=true;}
        }
        if(hp[0]<=0)result=-1;else if(hp[1]<=0)result=1;
    }
    int starLimit=155;
    int stars()const{return result==1?1+(hp[0]>=maxhp[0]*.6f)+(time<=starLimit):0;}
};
}














