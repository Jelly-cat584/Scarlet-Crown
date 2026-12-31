    // A mining squad occupies one roster slot. Each member owns their route, ore and delivery.
    void startShift(Unit &u){
        u.shift=true;u.mineNode=u.at;u.mState=MinerDigging;
        u.dropNode=nearestDropCastle(u.at,u.side);u.rendezvous=u.nextDuty=-1;
        for(auto &m:u.men){
            m.stop=u.at;m.legTo=-1;m.legProgress=m.dig=0;m.load=0;
        }
    }
    bool depot(int i,int s)const{
        return i>=0&&i<N&&t[i].owner==s&&city[i].kind!=GoldMine&&t[i].level>=5&&!t[i].rebuilding;
    }
    void recallWorkers(Unit &u,int dest){
        u.rendezvous=depot(dest,u.side)?dest:nearestDropCastle(u.mineNode,u.side);
        u.nextDuty=dest;u.prey=0;u.post={};u.posted=false;u.escape=1.5f;
    }
    void deliver(Unit &u,Man &m){
        int s=u.side,owed=std::min(m.load,minerWages[s]),net=m.load-owed;
        minerWages[s]-=owed;cash[s]+=net;income[s]+=net;
        m.delivered+=m.load;m.load=0;++m.trips;
        if(net && (!s||visible(m.x,m.y))){
            popGold(city[m.stop].x+((m.idx%3)-1)*75,city[m.stop].y-64-16*(m.idx%2),net,s);
            cueAt("loot_drop",m.x,m.y,.42f);
        }
    }
    void workerStep(Unit &u,Man &m,float dt,float &gx,float &gy){
        int mine=u.mineNode,s=u.side;
        if(m.legTo>=0){
            if(!open(m.stop,m.legTo)&&!m.retreat){
                int b=bridgeIndex(m.stop,m.legTo);
                if(b>=0){
                    float cut=m.stop==spans[b].a?bridges[b].at:1-bridges[b].at;
                    if(m.legProgress<cut){std::swap(m.stop,m.legTo);m.legProgress=1-m.legProgress;}
                }
                m.retreat=true;
            }
            auto target=centerLine(m.stop,m.legTo,m.legProgress);
            if(range(target.x-m.x,target.y-m.y)<26){
                float pace=squad[minerKind].pace*moveBonus(s)*Unit::vetSpdMult(u.vetRank)*(m.load?.8f:.97f);
                m.legProgress=std::min(1.f,m.legProgress+dt*pace/distance(m.stop,m.legTo));
            }
            target=centerLine(m.stop,m.legTo,m.legProgress);
            gx=target.x;gy=target.y+(m.load?-7:7);
            if(m.legProgress<1 || range(city[m.legTo].x-m.x,city[m.legTo].y-m.y)>25)return;
            m.stop=m.legTo;m.legTo=-1;m.retreat=false;m.legProgress=0;
        }
        if(m.load&&depot(m.stop,s)&&range(m.x-city[m.stop].x,m.y-city[m.stop].y)<=26)deliver(u,m);
        int dst=u.rendezvous>=0?u.rendezvous:m.load?nearestDropCastle(m.stop,s):mine;
        if(dst!=m.stop){
            m.legTo=hop(m.stop,dst,s);m.legProgress=0;
            gx=city[m.stop].x;gy=city[m.stop].y;
            return;
        }
        if(dst!=mine||u.rendezvous>=0||m.load){
            gx=city[dst].x+((m.idx%4)-1.5f)*14;gy=city[dst].y+15*(m.idx/4);
            return;
        }
        auto &q=city[mine];auto &pit=t[mine];
        float a=.12f+2.9f*m.idx/7.f;
        gx=q.x+cosf(a)*69;gy=q.y-7+sinf(a)*44;
        if(range(m.x-gx,m.y-gy)>17 || !safe(mine,s)||pit.depleted())return;
        m.aimX=q.x-m.x;m.aimY=q.y-24-m.y;
        if(m.cd<=0){
            m.swing=.39f;m.cd=.64f+.05f*(m.idx%3);
            if(visible(gx,gy)&&m.idx%3==0)cueAt("hammer_build",gx,gy,.27f);
        }
        float duration=2.65f+((m.idx*3)%8)*.42f;
        m.dig+=dt*(!s&&profile.has(0)?1.35f:1.f)/duration;
        if(m.dig<1)return;
        int amount=bag(s),count=ranks(minerKind);
        int capacity=amount/count+((m.idx+m.trips)%count<amount%count?1:0);
        m.load=std::min(pit.oreLeft,capacity);pit.oreLeft-=m.load;m.dig=0;
        if(pit.depleted()&&(!s||visible(gx,gy)))logEvent(string(q.name)+"已采尽，矿兵将各自返回城镇");
    }
    void updateShift(Unit &u){
        int i=u.mineNode;
        if(u.rendezvous<0&&(t[i].depleted()||t[i].owner!=u.side))recallWorkers(u,-1);
        if(u.rendezvous>=0&&!depot(u.rendezvous,u.side))u.rendezvous=nearestDropCastle(i,u.side);
        bool together=u.rendezvous>=0;
        u.cartGold=0;u.mineProg=0;
        for(auto &m:u.men)if(m.alive()){
            u.cartGold+=m.load;u.mineProg=std::max(u.mineProg,m.dig);
            if(m.legTo>=0||m.stop!=u.rendezvous||m.load)together=false;
        }
        u.hasBag=u.cartGold>0;
        u.mState=u.hasBag?MinerCartHome:MinerDigging;
        if(!together)return;
        int dest=u.nextDuty;
        u.at=u.goal=u.rendezvous;u.shift=false;u.rendezvous=u.nextDuty=u.mineNode=u.dropNode=-1;
        u.mState=MinerIdle;u.mineProg=0;
        for(auto &m:u.men){m.stop=-1;m.dig=0;}
        if(dest==-2)marchToPoint(u,u.freeX,u.freeY);
        else if(dest>=0&&dest!=u.at)order(u,dest);
    }

