#pragma once
#include "../../third_party/rvo2/RVOSimulator.h"
#include "../../third_party/rvo2/Vector2.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace delta {
// An agent is identified by its squad and its place in the 4 x 4 formation.
// The solver only sees preferred velocities. The game owns orders and damage.
class Footwork {
    using V=RVO::Vector2;
    struct Person {
        V desired{},pos{},velocity{};
        unsigned stamp=0;
        bool fresh=true;
    };
    std::vector<Person> members;
    std::vector<int> active;
    unsigned frame=0;
    std::unique_ptr<RVO::RVOSimulator> sim;
    static constexpr float aspect=1.36f;
    static int key(int id,int place){return id*16+place;}
public:
    struct Location {float x,y,speed;};
    void reset(){sim.reset();members.clear();active.clear();frame=0;}
    void begin(){
        if(!sim)sim=std::make_unique<RVO::RVOSimulator>(1.f/30,44,12,.24f,.4f,6.4f,174);
        ++frame;active.clear();
    }
    void aim(int id,int place,float x,float y){
        int k=key(id,place);
        if(k>=int(members.size()))members.resize(k+16);
        auto &p=members[k];
        V prior=p.desired;
        p.desired=V(x,y*aspect);
        // A new formation, a newly filled rank or a return from fog has no
        // visible previous trajectory. Start at the assigned place.
        if(p.fresh||p.stamp+1!=frame||RVO::abs(prior-p.desired)>320){
            p.pos=p.desired+V(.011f*(id%37),.016f*(k%43));
            p.velocity=V();p.fresh=false;
        }
        p.stamp=frame;active.push_back(k);
    }
    void advance(float seconds){
        if(active.empty()||seconds<=0)return;
        const int count=int(active.size());
        while(int(sim->getNumAgents())<count)sim->addAgent(V());
        // Slots are recycled after a casualty. Unused slots cannot influence
        // the living ranks and each sits outside every other neighbor radius.
        for(int j=count;j<int(sim->getNumAgents());++j){
            sim->setAgentPosition(j,V(-500.f-j*75.f,-500.f));
            sim->setAgentVelocity(j,V());sim->setAgentPrefVelocity(j,V());
        }
        for(int j=0;j<count;++j){
            auto &p=members[active[j]];
            sim->setAgentPosition(j,p.pos);sim->setAgentVelocity(j,p.velocity);
        }
        float elapsed=std::min(.25f,seconds);
        int steps=std::max(1,int(ceilf(elapsed*30-.0001f)));
        sim->setTimeStep(elapsed/steps);
        for(int step=0;step<steps;++step){
            for(int j=0;j<count;j++){
                auto &p=members[active[j]];
                V delta=p.desired-sim->getAgentPosition(j);
                float d=RVO::abs(delta);
                V pref=delta*std::min(10.f,170.f/std::max(.001f,d));
                // Small clockwise preference resolves mirrored trajectories.
                if(d>9)pref+=V(-pref.y(),pref.x())*.073f;
                sim->setAgentPrefVelocity(j,pref);
            }
            sim->doStep();
        }
        for(int j=0;j<count;j++){
            auto &p=members[active[j]];
            p.pos=sim->getAgentPosition(j);p.velocity=sim->getAgentVelocity(j);
            if(!std::isfinite(p.pos.x()+p.pos.y()+p.velocity.x()+p.velocity.y())){
                p.pos=p.desired;p.velocity=V();
            }
        }
    }
    Location location(int id,int place)const{
        auto &p=members.at(key(id,place));
        return {p.pos.x(),p.pos.y()/aspect,RVO::abs(p.velocity)};
    }
    int size()const{return int(active.size());}
};
}
