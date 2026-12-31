    // Windup is measured on the same clock as the impact frame or arrow flight.
    struct Strike {
        int cityId,side,unit,member,kind;
        float x,y,delay,damage;
        bool projectile;
    };
    vector<Strike> strikes;
    float frontage(int i)const{return isWonderCity(i)?135.f:isMother(i)?94.f:72.f;}
    float parapet(int i)const{return isWonderCity(i)?-38.f:isMother(i)?-37.f:-28.f;}
    int damageStage(int i)const{
        if(!t[i].level)return 4;
        float p=t[i].wall/std::max(1.f,maximum(i));
        return p<=0?3:p<=.33f?2:p<=.67f?1:0;
    }
    bool mounted(const Unit &u)const{
        return defendingUnit(u)&&u.at==u.goal&&troop[u.k].reach>170&&t[u.at].wall>0;
    }
    Point wallSlot(const Unit &u,int j)const{
        int i=u.at,row=0;
        for(auto &v:units){
            if(v.id==u.id)break;
            if(v.at==i&&mounted(v))row+=int((v.men.size()+5)/6);
        }
        int cols=std::min(6,int(u.men.size())-j/6*6);
        float dx=(j%6-(cols-1)*.5f)*frontage(i)*.30f;
        return {city[i].x+dx,city[i].y+parapet(i)-((row+j/6)%5)*19.f};
    }
    void beginBlow(Unit &u,Man &v,float &gx,float &gy){
        int i=u.at,k=u.k;
        auto &q=city[i];int n=int(u.men.size());
        bool shot=troop[k].reach>170;
        bool hammer=k==5||k==siegeCartKind;
        float width=frontage(i),slot=(v.idx+.5f)/n*2-1;
        float hitX=q.x+slot*width,hitY=q.y-8-8*fabsf(slot);
        if(t[i].wall<=0)hitX=q.x+slot*std::min(34.f,width);
        gx=hitX+slot*(shot?90.f:20.f);
        gy=q.y+(shot?108.f:hammer?30.f:44.f)-fabsf(slot)*(shot?36.f:14.f)+(v.idx%2)*10;
        if(!v.atWall){
            v.cd=std::max(v.cd,.10f+float((v.idx*7+u.id*3)%17)*.073f);
            v.atWall=true;
        }
        v.aimX=hitX-v.x;v.aimY=hitY-v.y;
        if(range(gx-v.x,gy-v.y)>(shot?42:30)||v.cd>0||u.guard||u.stun>0)return;
        float beat=(hammer?1.92f:shot?1.56f:1.32f)+.08f*(v.idx%4);
        v.cd=beat/((u.buff>0?1.26f:1.f)*(u.side==0&&profile.has(3)?1.18f:1.f));
        v.swing=.38f;
        float windup=shot?.42f:.19f;
        float damage=.86f*squad[k].wall*beat*scale(u.side,k)*Unit::vetAtkMult(u.vetRank)*Man::statMult(v.rank)/ranks(k);
        strikes.push_back({i,u.side,u.id,v.idx,k,hitX,hitY,windup,damage,shot});
        if(shot && (visible(v.x,v.y)||visible(q.x,q.y))){
            projectiles.push_back({v.x,v.y-22,hitX,hitY,0,windup,u.side,k==siegeCartKind||k==15});
        }
    }
    void resolveBlows(int i,int side,int groups){
        Town &c=t[i];
        bool mother=isMother(i)&&c.owner>=0;
        for(auto &h:strikes){
            if(h.cityId!=i||h.side!=side||h.delay>0)continue;
            bool wall=c.wall>0;
            // Only enforce 2-squad siege gate if the Mother City is actively defended!
            if(mother&&groups<2&&wall&&c.defenderCount>0)continue;
            auto *u=byId(h.unit);
            if(!h.projectile&&(!u||h.member>=int(u->men.size())||u->road>=0||u->at!=i||u->freeMove||u->guard||u->stun>0||
                !u->men[h.member].alive()||!u->men[h.member].atWall))continue;
            float &hp=wall?c.wall:c.gate;
            bool light=h.projectile&&h.kind!=siegeCartKind&&h.kind!=15;
            float floor=light&&city[i].kind!=GoldMine?(wall?maximum(i)*.25f:inner(i)*.2f):0;
            if(hp<=floor){
                if(!side&&light&&ttl<=0)tell("箭矢无法破开最后一段城防，派近战或攻城器械支援");
                continue;
            }
            // Undefended walls crumble much faster for regular troops & miners (while heavy rams still show every damage stage!)
            bool isHeavySiege = (h.kind == 5 || h.kind == siegeCartKind);
            float uncontested = (c.defenderCount == 0) ? (isHeavySiege ? 1.25f : 2.35f) : 1.0f;
            float soloMother = (mother && groups < 2 && wall) ? 0.72f : 1.0f;
            float damage=h.damage*uncontested*soloMother*(c.upgrading?1.55f:1.f);
            if(mother)damage*=(flank(i)?.65f:1.f)*(wall?1.f:.90f);
            int before=damageStage(i);
            hp=std::max(floor,hp-damage);
            if(u&&h.member<int(u->men.size()))++u->men[h.member].wallHits;
            ++c.impacts;
            bool heavy=h.kind==5||h.kind==siegeCartKind;
            bool fracture=damageStage(i)!=before;
            if(heavy||fracture||c.hitTime<=0){
                c.hitX=h.x;c.hitY=h.y;c.hitTime=.25f;
                c.shake=fracture?5.f:heavy?3.2f:.9f;
                c.ember=!heavy&&!h.projectile&&h.member%2==0;
            }
            if(visible(city[i].x,city[i].y)){
                if(heavy||fracture||h.member==0)cueAt(heavy||fracture?"heavy_slam":"hammer_build",h.x,h.y,fracture?.91f:.48f);
                if(h.member==0)playMoeHitVoice(h.kind,h.x,h.y);
                if(fracture)fx(Dust,h.x,h.y,60);
                else if(heavy||h.member%3==1)fx(Spark,h.x,h.y,14);
            }
            if(wall&&hp<=0&&inner(i)>0){
                c.breached=true;
                if(!side||c.owner==0||visible(city[i].x,city[i].y))logEvent(string(city[i].name)+" 外墙崩塌，内门暴露");
            }
        }
    }

