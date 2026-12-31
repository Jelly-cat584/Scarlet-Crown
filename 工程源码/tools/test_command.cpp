#include "../src/command/battle.hpp"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace march;
void mechanics(){
    Profile p;
    Battle empty(0,p);
    for(int i=0;i<18000&&!empty.result;i++)empty.step(1.f/60);
    assert(empty.result==-1&&empty.stars()==0);
    Profile q;q.cleared=9;q.deck={1,0};q.aura={2,4};
    Battle guard(1,q);
    auto &unit=guard.units[0];assert(unit.kind==1);
    unit.block=true;guard.hit(unit,50);float blocked=unit.maxhp-unit.hp;
    unit.block=false;guard.hit(unit,50);assert(unit.maxhp-unit.hp>blocked*5);
    unit.x=850;guard.occupy(2);assert(guard.held(0)==1&&guard.gold[0]==135);
    assert(guard.construct(0,Campfire));guard.facilities(4);assert(guard.muster(0)==850);
    guard.garrison(0);assert(guard.stationed(0)==1);
    guard.garrison(0);assert(!guard.stationed(0));
    guard.flags[0].owner=-1;assert(guard.muster(0)==155);guard.flags[0].owner=1;
    Battle econ(0,p);
    econ.hire();assert(econ.gold[0]==100);
    for(int i=0;i<200;i++)econ.harvest(1.f/60);
    assert(econ.gold[0]==100&&econ.workers(0)==2);
    for(int i=0;i<200;i++)econ.harvest(1.f/60);
    assert(econ.gold[0]>100&&econ.gold[0]==100+econ.banked[0]);
    econ.miners.clear();int locked=econ.gold[0];
    for(int i=0;i<600;i++)econ.step(1.f/60);
    assert(econ.gold[0]==locked);
    Battle assault(4,p);
    assert(!assault.raid(0));assert(!assault.raid(1));
    assault.flags[0].owner=1;assault.flags[2].owner=-1;
    assert(!assault.connected(1,0)&&assault.raid(0)&&assault.gold[0]==45&&!assault.raid(0));
    assert(assault.reserved(0)==3&&assault.stationed(mineGuard)==0);
    assault.garrison(mineGuard);assert(assault.stationed(mineGuard)==1);
    assault.sortiesStep(7.1f);assault.harvest(.016f);
    assert(assault.miners[1].fleeing&&!assault.miners[0].fleeing&&assault.count(0)==4);
    assert(assault.raid(2,1));assault.sortiesStep(7.1f);assault.harvest(.016f);
    assert(assault.miners[0].fleeing&&assault.stationed(mineGuard)==1);
    Battle towns(0,p);
    towns.flags[0].owner=1;towns.flags[1].owner=1;
    assert(towns.construct(1,Watch));
    assert(towns.construct(0,Infirmary));
    towns.units[1].x=1700;towns.units[0].hp-=45;towns.units[0].x=850;
    towns.facilities(3.5f);towns.facilities(.01f);
    assert(towns.shots.size()==1&&towns.units[0].hp==towns.units[0].maxhp-26);
    towns.flags[1].building=Campfire;assert(towns.muster(0)==1700);
    towns.flags[0].owner=0;assert(towns.muster(0)==155);
    Profile imported;
    std::istringstream old("MARCH5 1 6 7 3 0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0 4 0 1 2 3 2 0 1 2 0 1");
    assert(imported.read(old)&&imported.medals==6&&imported.deck.size()==4&&!imported.reached(1));
    Battle win(0,p);for(auto &f:win.flags){f.owner=1;f.control=1;}
    win.units.clear();win.delay=99;
    for(int i=0;i<1400;i++)win.step(1.f/60);
    assert(win.result==1&&win.conquest);
    guard.command(1);assert(guard.line()==850);
    guard.command(2,425);assert(guard.line()==425);
    guard.possess=unit.id;guard.hit(unit,1000,true);assert(guard.possess==0);
    for(int k=4;k<16;k++){
        q.deck[0]=k;Battle m(1,q);
        auto &a=m.units[0],&v=m.units[1];m.possess=a.id;
        a.x=680;v.x=750;a.skill=0;a.hp-=48;
        m.step(1.f/60,{0,0,false,false,true});
        assert(a.skill>6);
        if(k==8){assert(m.light>0&&m.visible(1720));continue;}
        if(k==11){assert(a.fury>0);continue;}
        if(k==14){assert(a.ward>0);continue;}
        if(k==4)assert(a.hp==a.maxhp);
        else assert(v.hp<v.maxhp);
        if(k==5)assert(v.stun>0);
        if(k==6)assert(a.x>=830);
    }
    for(int k=0;k<6;k++){
        q.magic={k};Battle m(1,q);m.units[0].hp-=21;
        m.units[0].x=m.units[1].x=800;
        m.select(0);m.cast(800);assert(m.spellCD[k]>0&&m.aim<0);
        if(k==0||k==4)assert(!m.units[1].alive());
        if(k==1)assert(m.units[0].hp==m.units[0].maxhp);
        if(k==2)assert(m.units[1].stun>0);
        if(k==3)assert(m.units[0].fury>0);
        if(k==5)assert(m.count(0)==3);
    }
    std::istringstream bad("MARCH5 27 15 8");assert(!p.read(bad)&&!p.cleared);
    assert(p.rank(0)==0);assert(p.reward(0,1)==4);assert(p.reward(0,3)==3);
    assert(p.medals==7 && p.rank(0)==0 && p.startMotherLevel()==10);
}
int main(){
    mechanics();
    Profile p;
    Battle b(0,p);
    assert(b.units.size()==2);b.recruit(1);b.recruit(1);assert(b.count(0)==3);
    b.possess=1;
    for(int i=0;i<120;i++)b.step(1.f/60,{1,0,false,false,false,true});
    assert(b.units.front().x>425);
    b.step(.01f,{0,0,false,true});assert(b.units.front().block);
    b.select(0);b.cast(3240);assert(b.aim==0);b.cast(660);assert(b.spellCD[0]>0);
    b.command(1);b.possess=0;
    for(int i=0;i<600;i++)b.step(1.f/60);
    assert(b.units.front().x<600);
    int wins=0;
    for(int s=0;s<stages;++s){
        if(s==1){p.deck.push_back(1);p.deck.push_back(3);}
        if(s==2)p.deck.push_back(4);
        if(s==3)p.deck[0]=5;
        if(s==4)p.aura.push_back(3);
        if(s==6)p.magic[0]=4;
        if(s==7)p.deck[3]=7;
        if(s==8){p.magic={4,2};p.aura={4,3};}
        if(s)p.route[s]=1;
        Battle m(s,p);
        int slot=1;
        for(int i=0;i<22500&&!m.result;i++){
            if(i%60==0){
                if(m.workers(0)<5&&m.gold[0]>=hireCost)m.hire();
                for(int f=0;f<3;f++)if(m.flags[f].owner==1&&!m.flags[f].building&&m.gold[0]>95)m.construct(f,f==1?Campfire:Watch);
                int k=p.deck[slot];
                if(m.gold[0]>=troop[k].cost&&m.ready[k]<=0){
                    m.recruit(slot);slot=(slot+1)%p.deck.size();
                }
                for(auto &u:m.units)if(u.side&&m.visible(u.x)&&u.x<m.lead()+175&&m.spellCD[p.magic[0]]<=0){m.select(0);m.cast(u.x);break;}
                if(s==8)for(auto &u:m.units)if(u.side&&m.visible(u.x)&&m.spellCD[2]<=0){m.select(1);m.cast(u.x);break;}
            }
            m.step(1.f/60);
            for(int t=0;t<2;t++)assert(m.gold[t]==(t?120:135)+m.banked[t]-m.spent[t]);
        }
        std::cout<<s+1<<" : "<<m.result<<" in "<<int(m.time)<<"s, HP "<<int(m.hp[0])<<"/"<<int(m.hp[1])<<" kills "<<m.kills<<" flags "<<m.held(0)<<"\n";
        wins+=m.result==1;
        if(m.result!=1)return 1;
        p.reward(s,m.stars());
        assert(p.rank(p.deck[0])==0);
        std::stringstream out;p.write(out);Profile other;assert(other.read(out));assert(other.deck==p.deck&&other.best==p.best&&other.level==p.level&&other.route==p.route);
    }
    return wins!=stages;
}







