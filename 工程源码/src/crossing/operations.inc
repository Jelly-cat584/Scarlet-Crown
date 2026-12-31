    Bridge bridges[spanCount];
    Lab labs[MAX_FACTIONS];
    float revenue[MAX_FACTIONS]{};
    bool hasTemple(int s)const{
        if(!hasWonder())return false;
        const auto &c=t[CrownHub];
        return c.owner==s && c.level>=5 && !c.disputed && !c.rebuilding;
    }
    int ceiling(int s)const{
        if(hasWonder())return hasTemple(s)?4:2;
        return (t[home(s)].owner==s && t[home(s)].level>=20)?4:2;
    }
    bool researching(int s)const{
        auto &l=labs[s];
        return l.kind>=0 && safe(home(s),s) && l.level[l.kind]<ceiling(s);
    }
    bool research(int k,int s=0){
        if(s<0||s>=numFactions||k<0||k>wonderKind||k==keeper||k==minerKind||k==dragonKind)return false;
        auto &l=labs[s];
        if(!safe(home(s),s)||l.kind>=0||l.level[k]>=ceiling(s))return false;
        if(!s && std::find(profile.deck.begin(),profile.deck.end(),k)==profile.deck.end()){
            bool eligible=k==siegeCartKind && canProduceSiegeCart(Keep);
            for(int i=0;i<N;i++)eligible|=regionalSpecialKind(i)==k;
            if(!eligible)return false;
        }
        int cost=researchCost(l.level[k]);
        if(!pay(s,cost))return false;
        l.kind=k;l.paid=cost;l.progress=0;l.duration=researchSeconds(l.level[k])*tempo;
        return true;
    }
    void cancelStudy(){
        auto &l=labs[0]; if(l.kind<0)return;
        cash[0]+=l.paid;debit[0]-=l.paid;l.kind=-1;l.paid=0;l.progress=0;
    }
    int taxYield(int s)const{
        int n=0;
        for(int i=0;i<N;i++)if(t[i].owner==s && city[i].kind!=GoldMine && t[i].level>=5 && !t[i].rebuilding)
            n+=(i==home(s)?2:1);
        return n;
    }
    bool access(int i,int s)const{
        auto [a,b]=spans[i];
        if(!routeExists(a,b))return false;
        if(safe(a,s)||safe(b,s))return true;
        auto c=bridges[i].center;
        for(auto &u:units)if(u.side==s && u.livingCount()>0 && range(c.x-u.x(),c.y-u.y())<=275)return true;
        return false;
    }
    bool bridgeWork(int i,int s=0){
        if(i<0||i>=spanCount||s<0||s>=numFactions||!access(i,s))return false;
        auto &b=bridges[i];
        if(b.work>0||b.lock>0||!pay(s,b.intact?30:20))return false;
        b.crew=s;b.duration=b.work=tempo*(b.intact?5.f:14.f);
        return true;
    }
    void economy(float dt){
        for(int s=0;s<numFactions;++s)if(factionAlive(s)){
            revenue[s]+=dt;
            if(revenue[s]>=12*tempo){
                revenue[s]-=12*tempo;
                int coins=taxYield(s);cash[s]+=coins;income[s]+=coins;
                if(!s)popGold(city[Keep].x+70,city[Keep].y-90,coins,s);
            }
            auto &l=labs[s];
            if(researching(s) && (l.progress+=dt)>=l.duration){
                int k=l.kind; l.kind=-1;l.progress=0;l.paid=0;++l.level[k];
                if(!s){
                    logEvent(string(troop[k].name)+" · 研究完成，攻击提高 "+to_string(15*l.level[k])+"%");
                    cueAt("achievement_ding",city[Keep].x,city[Keep].y,.7f);
                }
            }
        }
        for(int i=0;i<spanCount;i++){
            auto &b=bridges[i]; b.lock=std::max(0.f,b.lock-dt);
            if(b.work<=0 || (b.work-=dt)>0)continue;
            int crew=b.crew;b.crew=-1;b.work=0;
            b.intact=!b.intact;b.lock=tempo*18.f;
            if(!b.intact)for(auto &u:units){
                if(u.post.valid()&&bridgeIndex(u.post.a,u.post.b)==i){u.post={};u.posted=false;}
                if(u.road<0||bridgeIndex(u.at,u.road)!=i)continue;
                float fraction=u.at==spans[i].a?b.at:1-b.at;
                if(u.walk<fraction){std::swap(u.at,u.road);u.walk=1-u.walk;}
                u.escape=1.4f;
            }
            if(crew==0||visible(b.center.x,b.center.y)){
                logEvent(string(factions[crew].shortName)+(b.intact?"修复了":"拆毁了")+bridgeNames[i]);
                fx(b.intact?Claim:Fire,b.center.x,b.center.y,92);
                cueAt(b.intact?"hammer_build":"fire_burn",b.center.x,b.center.y,1.f);
            }
        }
    }
    void engineerAI(int s){
        if(clock<70 || cash[s]<70)return;
        for(int i=0;i<spanCount;i++){
            auto &b=bridges[i];if(b.work>0||b.lock>0||!access(i,s))continue;
            if(!b.intact){if(bridgeWork(i,s))return;continue;}
            if(profile.difficulty==0||cash[s]<100)continue;
            int enemies=0,friends=0;
            for(auto &u:units) if(u.road>=0&&bridgeIndex(u.at,u.road)==i){
                if(u.side==s)friends++;
                else if(t[u.road].owner==s && visible(u.x(),u.y(),s))enemies++;
            }
            if(enemies>=2&&!friends&&bridgeWork(i,s))return;
        }
        if(cash[s]>=125 && labs[s].kind<0)for(auto &u:units)
            if(u.side==s&&u.k<classes&&research(u.k,s))break;
    }
    bool nearBridge(float x,float y) const {
        for(int j=0;j<spanCount;j++)if(open(spans[j].a,spans[j].b)){
            auto &b=bridges[j];
            if(fabsf(x-b.center.x)<117 && fabsf(y-b.center.y-(x-b.center.x)*tanf(b.angle))<55)return true;
        }
        return false;
    }
    // Off-road detachments still have to use a crossing. Replan if it falls mid-march.
    bool trailTarget(Unit &u,Point &target){
        target={u.freeX,u.freeY};
        bool left=west(u.freeAnchorX,u.freeAnchorY);
        if(u.crossing>=0&&!bridges[u.crossing].intact){
            u.crossing=-1;u.leg=0;
        }
        if(u.crossing<0 && left!=west(u.freeX,u.freeY)){
            float best=1e9f;
            for(int i=0;i<spanCount;i++)if(open(spans[i].a,spans[i].b)){
                auto &b=bridges[i];
                float d=range(b.center.x-u.freeAnchorX,b.center.y-u.freeAnchorY)+range(target.x-b.center.x,target.y-b.center.y);
                if(d<best){best=d;u.crossing=i;}
            }
            if(u.crossing<0)return false;
            u.fromWest=left;u.leg=0;
        }
        if(u.crossing>=0){
            auto &b=bridges[u.crossing];
            target=(u.fromWest!=(u.leg==1))?b.left:b.right;
            if(range(target.x-u.freeAnchorX,target.y-u.freeAnchorY)<12){
                if(++u.leg>=2){u.crossing=-1;u.leg=0;}
                return false;
            }
        }
        return true;
    }
