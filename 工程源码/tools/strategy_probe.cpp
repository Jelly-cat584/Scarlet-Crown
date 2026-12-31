// Compare the same V6 scenario with different player inputs; never touch saves.
#include "../src/command/battle.hpp"
#include <iostream>
using namespace march;
void run(int stage,Profile p,int mode){
    if(mode<2){
        p=Profile{};
        p.cleared=stage;
        if(stage)p.route[stage]=1;
        if(mode==0)p.deck={0};
    }
    Battle m(stage,p);
    int slot=mode==0?0:1;
    for(int i=0;i<60*375&&!m.result;i++){
        if(i%60==0){
            if(m.workers(0)<5&&m.gold[0]>=hireCost)m.hire();
            if(mode==4||mode==5)for(int f=0;f<3;f++)
                if(m.flags[f].owner==1&&!m.flags[f].building&&m.gold[0]>95)
                    m.construct(f,f==1?Campfire:Watch);
            int k=p.deck[slot];
            if(m.gold[0]>=troop[k].cost&&m.ready[k]<=0){
                m.recruit(slot);slot=(slot+1)%p.deck.size();
            }
            if(mode==3||mode==5){
                for(auto &u:m.units)if(u.side&&m.visible(u.x)&&u.x<m.lead()+175&&m.spellCD[p.magic[0]]<=0){m.select(0);m.cast(u.x);break;}
                if(stage==8)for(auto &u:m.units)if(u.side&&m.visible(u.x)&&m.spellCD[2]<=0){m.select(1);m.cast(u.x);break;}
            }
        }
        m.step(1.f/60);
    }
    std::cout<<","<<(m.result==1?(m.conquest?"C":"W"):m.result==-1?"L":"T")<<int(m.time);
}
int main(){
    Profile p;
    std::cout<<"level,swords,starters,deck,deck_spell,deck_build,deck_both\n";
    for(int s=0;s<stages;++s){
        if(s==1)p.deck.push_back(3);
        if(s==2)p.deck.push_back(4);
        if(s==3)p.deck[0]=5;
        if(s==4)p.aura.push_back(3);
        if(s==6)p.magic[0]=4;
        if(s==7)p.deck[2]=7;
        if(s==8){p.magic={4,2};p.aura={4,3};}
        if(s)p.route[s]=1;
        std::cout<<s+1;
        for(int mode=0;mode<6;mode++)run(s,p,mode);
        std::cout<<"\n";
        p.reward(s,3);p.upgrade(p.deck[s%p.deck.size()]);
    }
}
