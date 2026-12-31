#include "../src/crossing/model.hpp"
#include "../src/crossing/footwork.hpp"
#include <iostream>
#include <sstream>
#include <cassert>
using namespace delta;

void testV13CoreMechanics() {
    // 1. Opening roster ONLY Miner + Swordsman(0) + Archer(2)! Shield(1) & Scout(8) locked until upgrade/clear!
    Profile p{};
    assert(p.castleLv == 1 && p.startMotherLevel() == 10);
    assert(p.deck.size() == 2 && p.deck[0] == 0 && p.deck[1] == 2);
    assert(p.deckCap() == 2);
    assert(p.troopUnlocked(0) && p.troopUnlocked(2) && p.troopUnlocked(minerKind));
    assert(!p.troopUnlocked(1) && !p.troopUnlocked(8) && !p.troopUnlocked(3));

    // Progressive Stage Factions: Stage 0 (Wildlands) = 1 enemy, Stage 2 = 2 enemies, Stage 4 = 3 enemies, Stage 6 (Snowlands) = 1 powerhouse + Fire Dragon!
    Match wild(0, p, 0);
    assert(wild.numFactions == 2 && wild.units.empty());
    assert(stageEnemyCount(2) == 2 && stageEnemyCount(4) == 3 && stageEnemyCount(6) == 1 && stageHasDragon(6));
    assert(wild.t[Keep].level == 10 && wild.maxAllowedLevel(Keep, 0) == 25);
    assert(wild.isExplored(city[Keep].x, city[Keep].y));
    assert(!wild.isExplored(city[CrownHub].x, city[CrownHub].y));

    // 2. Physical Miner Cycle: Train -> Walk to WestMine -> Dig -> Push Cart Home -> Gold deposited ONLY at Castle!
    assert(wild.enqueue(Keep, minerKind, 0));
    for (int i = 0; i < 60 * 12; ++i) wild.tick(1.f / 60);
    assert(wild.size(0) == 1 && wild.units.front().k == minerKind);
    int minerId = wild.units.front().id;
    assert(wild.isGarrisoned(wild.units.front())); // Garrisoned cleanly inside castle!
    wild.order(*wild.byId(minerId), WestMine);

    bool sawDigging = false, sawCartHome = false, sawDeposit = false;
    int incomeWhenCartLoaded = 0;
    for (int i = 0; i < 60 * 90; ++i) {
        wild.tick(1.f / 60);
        auto *u = wild.byId(minerId);
        assert(u != nullptr);
        if (u->mState == MinerDigging) sawDigging = true;
        if (u->mState == MinerCartHome && u->hasBag && !sawCartHome) {
            sawCartHome = true;
            incomeWhenCartLoaded = wild.income[0];
        }
        if (sawCartHome && !u->hasBag && wild.income[0] >= incomeWhenCartLoaded + 25) {
            sawDeposit = true;
            break;
        }
    }
    assert(sawDigging && sawCartHome && sawDeposit);
    assert(wild.isExplored(city[WestMine].x, city[WestMine].y));

    // 3. Individual Soldier Road Duel: distinct separated coordinates on road!
    Match duel(0, p, 2);
    for (int s = 1; s < 3; ++s) duel.think[s] = 9999.f;
    duel.spawn(0, 0, Keep);
    auto &a = duel.units.back();
    a.road = Grove; a.goal = Grove; a.walk = 0.45f;
    for (auto &man : a.men) { man.x = a.anchorX() + (man.idx % 4 - 1.5f) * 24; man.y = a.anchorY() + (man.idx / 4 - 1.f) * 20; }
    duel.spawn(1, 0, Grove);
    auto &b = duel.units.back();
    b.road = Keep; b.goal = Keep; b.walk = 0.45f;
    for (auto &man : b.men) { man.x = b.anchorX() + (man.idx % 4 - 1.5f) * 24; man.y = b.anchorY() + (man.idx / 4 - 1.f) * 20; }
    bool sawRoadFight = false, sawIndividualSpread = false;
    for (int i = 0; i < 60 * 15; ++i) {
        duel.tick(1.f / 60);
        if (duel.units.size() >= 2 && duel.units[0].fighting && duel.units[1].fighting) {
            sawRoadFight = true;
            float minSep = 999.f;
            for (size_t x = 0; x < duel.units[0].men.size(); ++x)
                for (size_t y = x + 1; y < duel.units[0].men.size(); ++y)
                    if (duel.units[0].men[x].alive() && duel.units[0].men[y].alive())
                        minSep = std::min(minSep, range(duel.units[0].men[x].x - duel.units[0].men[y].x, duel.units[0].men[x].y - duel.units[0].men[y].y));
            if (minSep > 12.f) sawIndividualSpread = true;
        }
    }
    assert(sawRoadFight && sawIndividualSpread);

    // 4. Differentiated Rebuild Speed: Miner rebuilds Lv.0 ruins MUCH faster than a Combat Swordsman!
    Match rMiner(0, p, 1), rSword(0, p, 1);
    rMiner.think[1] = rSword.think[1] = 9999.f;
    rMiner.t[Grove].owner = rSword.t[Grove].owner = -1;
    rMiner.t[Grove].level = rSword.t[Grove].level = 0;
    rMiner.t[Grove].wall = rSword.t[Grove].wall = 0;
    rMiner.t[Grove].gate = rSword.t[Grove].gate = 0;
    rMiner.spawn(0, minerKind, Grove);
    rSword.spawn(0, 0, Grove);
    for (int i = 0; i < 60 * 14; ++i) { rMiner.tick(1.f / 60); rSword.tick(1.f / 60); }
    assert(rMiner.t[Grove].owner == 0 && rMiner.t[Grove].level == 5); // Miner finished in < 14s!
    assert(rSword.t[Grove].level == 0 && rSword.t[Grove].rebuildProg < 0.35f); // Combat troop still slowly building!

    // 5. Neutral Site 3-Way Remodeling + Crystal Capacity Expansion + Terrain-Specific Annexes + Strict Outpost Caps!
    Match mag(0, p, 1);
    mag.think[1] = 9999.f;
    mag.cash[0] = 900;
    assert(mag.cap(0) == 4); // Mother City starts strictly at 4 squad slots!
    assert(mag.crystal[0] == 0 && mag.crystalCap(0) == 6);
    assert(!mag.cast(1, city[Keep].x, city[Keep].y)); // Cannot cast magic with 0 crystals!
    mag.t[Grove].owner = 0; mag.t[Grove].level = 5;
    mag.t[Ford].owner = 0;  mag.t[Ford].level = 10;
    mag.t[Pass].owner = 0;  mag.t[Pass].level = 10;
    assert(mag.cap(0) == 7); // 4 base + 3 captured sub-cities (1 each)!
    // Strict Strategic Sub-City Caps (always strictly below Mother City!)
    mag.t[Keep].level = 25;
    assert(mag.maxAllowedLevel(Grove, 0) == 10);    // Small Village strictly capped at Lv.10
    assert(mag.maxAllowedLevel(Pass, 0) == 15);     // Mountain Fort strictly capped at Lv.15
    assert(mag.maxAllowedLevel(CrownHub, 0) == 20); // Central Citadel strictly capped at Lv.20 < Mother Lv.25
    // Terrain-Specific Annex Restrictions: River Ford allows WaterMill, rejects Quarry; Mountain Pass allows CannonFoundry, rejects WaterMill!
    assert(mag.buildAnnex(Ford, -1, WaterMill, 0));
    assert(!mag.buildAnnex(Ford, -1, Quarry, 0));
    assert(mag.buildAnnex(Pass, -1, CannonFoundry, 0));
    assert(!mag.buildAnnex(Pass, -1, WaterMill, 0));
    assert(mag.build(Ford, 0, Bastion));
    assert(mag.build(Grove, 0, CrystalTower));
    assert(mag.crystalCap(0) == 10); // CrystalTower expands crystal storage cap from 6 -> 10!
    assert(mag.maximum(Ford) > mag.maximum(Grove) * 1.8f);
    assert(mag.defenseReduction(Ford) > mag.defenseReduction(Grove) + 0.25f);
    for (int i = 0; i < 60 * 26; ++i) mag.tick(1.f / 60);
    assert(mag.crystal[0] >= 2);
    assert(mag.cast(1, city[Keep].x, city[Keep].y));
    assert(mag.crystal[0] == 0);

    // 6. Finite Gold Mine Depletion + Veteran XP Promotion -> Golden Champion + Ranged Siege Wall Floor + Smart Fire Dragon AI!
    Match fin(0, p, 1);
    fin.think[1] = 9999.f;
    assert(fin.t[WestMine].oreMax > 0 && fin.t[WestMine].oreLeft == fin.t[WestMine].oreMax);
    fin.t[WestMine].owner = 0; fin.t[WestMine].oreLeft = 20;
    fin.spawn(0, minerKind, WestMine);
    for (int i = 0; i < 60 * 25; ++i) fin.tick(1.f / 60);
    assert(fin.t[WestMine].depleted()); // Gold mine finite ore runs dry!

    // Veteran XP Promotion & Golden Champion stat boost!
    fin.spawn(0, 0, Keep);
    auto &vet = fin.units.back();
    float recruitHp = fin.health(vet);
    fin.grantExp(vet, 200);
    assert(vet.vetRank == 3 && fin.health(vet) > recruitHp * 1.5f);

    // Ranged-only Archers CANNOT fully breach a castle wall below 25% HP!
    Match rSiege(0, p, 1);
    rSiege.think[1] = 9999.f;
    rSiege.t[Grove].owner = 1; rSiege.t[Grove].level = 5;
    rSiege.t[Grove].wall = rSiege.maximum(Grove) * 0.30f;
    rSiege.spawn(0, 2, Grove); // Pure Archers besieging!
    for (int i = 0; i < 60 * 15; ++i) rSiege.tick(1.f / 60);
    assert(rSiege.t[Grove].owner == 1 && rSiege.t[Grove].wall >= rSiege.maximum(Grove) * 0.24f); // Pure arrows stop at 25% wall floor!

    Match snow(6,p,0);snow.think[1]=9999;
    snow.spawnFireDragon();
    assert(snow.dragonLair==CrownHub);
    snow.spawn(0,2,CrownHub);
    auto &dragon=snow.units.front();
    auto &arch=snow.units.back();
    for(auto &man:arch.men){man.x=city[CrownHub].x-155;man.y=city[CrownHub].y;}
    snow.tick(1.f/60);
    assert(dragon.men[0].attacks>0 && !dragon.prey);
    snow.marchToPoint(arch,100,800);
    for(int i=0;i<60*9;++i)snow.tick(1.f/60);
    assert(dragon.x()==city[CrownHub].x && dragon.y()==city[CrownHub].y && dragon.prey==0);
    
    // Castle Annex Slots (PoultryFarm +2 Cap) + Late-Game Siege Engine Unlock + Distinct Train Times!
    Match anx(0, p, 1);
    anx.think[1] = 9999.f;
    anx.cash[0] = 1000;
    assert(anx.unlockedAnnexSlots(Keep) == 1);
    assert(!anx.canProduceSiegeCart(Keep, 0));
    assert(anx.trainDuration(Keep, 8) < anx.trainDuration(Keep, 0));
    assert(anx.trainDuration(Keep, 0) < anx.trainDuration(Keep, 1));
    int baseCap = anx.cap(0);
    assert(anx.buildAnnex(Keep, -1, PoultryFarm, 0));
    assert(anx.cap(0) == baseCap + 2);
    anx.t[Keep].level = 25;
    assert(anx.unlockedAnnexSlots(Keep) == 4);
    assert(anx.canProduceSiegeCart(Keep, 0));
    assert(anx.enqueue(Keep, siegeCartKind, 0));
    assert(anx.trainDuration(Keep, siegeCartKind) > anx.trainDuration(Keep, 0) * 2.5f);

    // Campaign victories unlock rosters independently of in-battle research.
    Profile prog{};
    prog.medals = 20;
    prog.cleared=1; assert(prog.startMotherLevel()==10);
    assert(prog.troopUnlocked(1) && prog.troopUnlocked(8) && prog.deckCap() == 3);

    Match world(4, p, 0);
    assert(world.numFactions == 4);
    bool npcClashed = false;
    for (int i = 0; i < 60 * 240; ++i) {
        world.tick(1.f / 60);
        for (auto &u : world.units) {
            if (u.side >= 1 && u.fighting) {
                auto *v = world.byId(u.target);
                if (v && v->side >= 1 && v->side != u.side) npcClashed = true;
            }
        }
    }
    std::cout << "V17 Multi-NPC war check: units=" << world.units.size()
              << " npc1=" << world.ownedCities(1) << " npc2=" << world.ownedCities(2)
              << " npc3=" << world.ownedCities(3) << " npcClashed=" << npcClashed << std::endl;
    assert(world.size(1) + world.size(2) + world.size(3) >= 4 && npcClashed);
    std::cout << "ALL V17 FINITE MINES, VETERANS, RANGED SIEGE FLOOR, TERRAIN ANNEX, CRYSTAL CAP & TEMPLE GUARD TESTS PASSED!" << std::endl;
}

void testFieldOrders(){
    Profile p{};
    Match a(0,p,1);
    a.think[1]=9999;
    a.cash[0]=500;
    a.t[Grove].owner=0;
    a.t[Grove].level=5;
    assert(a.enqueue(Keep,0) && a.enqueue(Grove,2) && a.enqueue(Grove,0));
    assert(a.cancelQueue(Grove,1) && a.cash[0]==405);
    for (int n=0;n<60*13;n++) a.tick(1.f/60);
    assert(a.size(0)==2 && a.units[0].at==Keep && a.units[1].at==Grove && a.cash[0]==408);
    a.spawn(0,minerKind,Keep); while(a.size(0)<a.cap(0)) a.spawn(0,2,Keep);
    assert(a.size(0)==a.cap(0));
    auto &miner=a.units[2];
    int id=miner.id, budget=a.cash[0];
    assert(a.reclassMiner(id,2) && miner.k==2 && a.size(0)==a.cap(0));
    assert(a.cash[0]==budget-Match::reclassCost(2) && miner.men.size()==12);
    assert(!a.reclassMiner(id,0));

    Match b(0,p,1);
    b.think[1]=9999;
    b.spawn(0,8,Keep);
    auto &u=b.units.front();
    assert(!b.isExplored(1200,520));
    b.marchToPoint(u,1200,520);
    for(int j=0;j<60*65;j++) b.tick(1.f/60);
    assert(u.freeHold && inForest(u.x(),u.y()) && b.isExplored(1200,520));
    float oldX=u.anchorX();
    b.order(u,Keep);
    assert(u.freeMove && std::abs(oldX-u.anchorX())<25);
    for(int j=0;j<60*60;j++) b.tick(1.f/60);
    assert(b.isGarrisoned(u) && u.at==Keep);
    b.marchToPoint(u,1900,912);
    for(int j=0;j<60*105;j++) b.tick(1.f/60);
    assert(u.freeHold && range(u.x()-1900,u.y()-912)<22);
    Match c(0,p,1);c.think[1]=9999;
    c.spawn(0,2,Keep); c.spawn(1,1,Grove);
    auto &v=c.units.back();
    // Place enemy on the connected road approaching Keep within fair shortened wall-archer range (~140px)!
    v.freeMove=false; v.at=Grove; v.road=Keep; v.goal=Keep; v.walk=0.84f;
    for(auto &man:v.men) {man.x=city[Keep].x+115+man.idx*2;man.y=city[Keep].y-60;}
    for(int j=0;j<60*16;j++) c.tick(1.f/60);
    int shots=0,hits=0;
    for(auto &man:c.units[0].men){shots+=man.attacks;hits+=man.hits;}
    assert(shots>0 && hits>0 && shots>hits && c.units[0].defending);
    // Verify road-only wall-archer rule: off-road unit near Keep is NOT sniped by wall archers!
    Match roadOnly(0,p,1);roadOnly.think[1]=9999;
    roadOnly.spawn(0,2,Keep); roadOnly.spawn(1,1,Grove);
    auto &off=roadOnly.units.back();
    roadOnly.marchToPoint(off,city[Keep].x+135,city[Keep].y-40,true);
    off.freeAnchorX=city[Keep].x+135; off.freeAnchorY=city[Keep].y-40;
    for(auto &man:off.men){man.x=off.freeAnchorX;man.y=off.freeAnchorY;}
    for(int j=0;j<60*5;j++) roadOnly.tick(1.f/60);
    int offShots=0; for(auto &man:roadOnly.units[0].men) offShots+=man.attacks;
    assert(offShots==0);
    assert(Man::accuracy(2,0)<Man::accuracy(2,3) && Man::accuracy(3,0)<Man::accuracy(3,2));
    Match flank(0,p,1);flank.think[1]=9999;
    flank.t[Grove].owner=1;flank.gun[Grove]=9999;
    flank.spawn(0,8,Keep);
    auto &marcher=flank.units[0];
    flank.marchToPoint(marcher,1580,205);
    float nearest=9999;
    for(int j=0;j<60*90;j++) {
        flank.tick(1.f/60);
        nearest=std::min(nearest,range(marcher.x()-city[Grove].x,marcher.y()-city[Grove].y));
    }
    assert(nearest>130 && marcher.freeHold);
    Match d(0,p,1);d.cash[0]=9;
    assert(d.enqueue(Keep,minerKind)&&d.cash[0]==0);
    assert(d.cancelQueue(Keep,0)&&d.cash[0]==9);
    std::cout<<"Passed simultaneous city queues, at-cap retraining, fog movement, forest, lake, garrison volleys and refunds."<<std::endl;
}
void testCampaignRules(){
    Profile p{};p.castleLv=5;p.level[2]=5;
    Match a(0,p,1);
    a.think[1]=9999;
    assert(a.t[Keep].level==10&&a.cash[0]==155&&a.scale(0,2)==1);
    auto run=[&](int seconds){for(int i=0;i<seconds*60;i++)a.tick(1.f/60);};
    run(13);assert(a.cash[0]==157);
    a.cash[0]=2000;
    assert(a.research(2));run(16);
    assert(a.labs[0].level[2]==1&&a.scale(0,2)>1.14f&&a.scale(0,0)==1);
    assert(a.research(2));run(23);
    assert(!a.research(2));
    a.t[CrownHub].owner=0;
    assert(a.research(2));run(5);
    a.t[CrownHub].owner=1;
    float paused=a.labs[0].progress;
    run(30);assert(paused==a.labs[0].progress);
    a.t[CrownHub].owner=0;run(25);assert(a.labs[0].level[2]==3);
    assert(a.research(2));run(37);assert(a.labs[0].level[2]==4&&!a.research(2));
    a.t[Grove].owner=0;
    assert(a.linked(CrownHub,0));
    assert(a.bridgeWork(2));run(6);
    assert(!a.open(Grove,CrownHub)&&!a.linked(CrownHub,0)&&a.hop(Grove,CrownHub,0)!=CrownHub);
    run(19);assert(a.bridgeWork(2));run(15);
    assert(a.open(Grove,CrownHub)&&a.linked(CrownHub,0));
    a.spawn(0,2,Keep);auto &arch=a.units.back();
    a.marchToPoint(arch,905,420);assert(!arch.freeMove&&arch.post.valid());
    assert(paceFactor(minerKind)<.6f&&paceFactor(8)>1.f);
    assert(ranks(0)>ranks(13)&&squad[13].atk>squad[0].atk);
    p.aura={3}; Match fresh(0,p,1);
    assert(fresh.scale(0,2)==1.f&&fresh.trainDuration(Keep,0)<a.trainDuration(Keep,0));
    std::cout<<"Research, bridge supply, movement, taxes, talent and match reset passed."<<std::endl;
}
void testIndividuals(){
    Profile p{};
    assert(tier(5)=="I"&&tier(10)=="II"&&tier(15)=="III"&&tier(20)=="IV"&&tier(25)=="V"&&tier(0)=="废墟");
    Match mine(0,p,1);mine.think[1]=9999;
    mine.t[WestMine].owner=0;mine.spawn(0,minerKind,WestMine);
    auto &crew=mine.units.front();int first=-1,last=-1;bool split=false;
    for(int j=0;j<60*80;++j){
        mine.tick(1.f/60);
        int carts=0,digging=0,arrived=0,gold=0;
        for(auto &m:crew.men){
            if(m.load)carts++;
            if(m.dig>0)digging++;
            if(m.trips)arrived++;
            gold+=m.delivered+m.load;
        }
        assert(gold+mine.t[WestMine].oreLeft==mine.t[WestMine].oreMax);
        if(carts&&digging)split=true;
        if(arrived&&first<0){assert(arrived<8);first=j;}
        if(arrived==8){last=j;break;}
    }
    assert(split&&first>0&&last>first+60);
    mine.order(crew,Keep);
    for(int j=0;j<60*70&&crew.shift;++j)mine.tick(1.f/60);
    assert(!crew.shift&&crew.at==Keep&&mine.canReclassMiner(crew));
    int delivered=0;for(auto &m:crew.men)delivered+=m.delivered;
    assert(delivered+mine.t[WestMine].oreLeft==mine.t[WestMine].oreMax);
    Match walls(0,p,1);walls.think[1]=9999;walls.spawn(0,5,Pass);
    auto &c=walls.t[Pass];int stagesSeen=0,steps=0,quiet=0;
    for(int i=0;i<60*80;i++){
        auto old=c.wall+c.gate;int blows=c.impacts;
        walls.tick(1.f/60);
        stagesSeen|=1<<walls.damageStage(Pass);
        for(auto &v:walls.effects)assert(v.type!=Meteor);
        if(c.impacts==blows){assert(old==c.wall+c.gate);quiet++;}
        else {assert(c.wall+c.gate<old);steps++;}
        if(!c.level)break;
    }
    assert(stagesSeen==31&&steps>=6&&quiet>steps*6&&c.collapse>0&&!c.rebuilding);
    for(int j=0;j<180;j++)walls.tick(1.f/60);
    assert(c.rebuilding&&c.rebuildProg>0);
    Match duel(0,p,1);duel.think[1]=9999;duel.spawn(0,0,Keep);
    auto &guard=duel.units.front();
    auto hp=guard.men[0].hp;duel.hitMan(guard,guard.men[0],10);
    assert(fabsf(hp-guard.men[0].hp-8.8f)<.01f);
    duel.spawn(0,2,Keep);duel.spawn(1,0,Keep);
    for(int i=0;i<180;i++)duel.tick(1.f/60);
    int archers=0,fighters=0;
    for(auto &m:duel.units[1].men){
        assert(m.y<=city[Keep].y-30);
        archers+=m.attacks;
    }
    for(auto &m:duel.units[0].men)fighters+=m.attacks;
    assert(archers&&fighters);
    std::cout<<"Independent returns at "<<first/60.f<<" to "<<last/60.f<<"s, "<<steps<<" blows, "<<quiet<<" frames without damage, guard attacks "<<fighters<<"/"<<archers<<std::endl;
}
void testOpening(){
    Match m(0,Profile{},1);
    assert(m.enqueue(Keep,minerKind)&&m.enqueue(Keep,0)&&m.enqueue(Keep,2));
    int dug=-1,trained=-1,held=-1;
    for(int frame=0;frame<180*60;++frame){
        m.tick(1.f/60);
        if(frame%60)continue;
        int t=frame/60;
        for(auto &u:m.units)if(!u.side&&u.at==Keep&&u.road<0&&u.goal==Keep){
            if(u.k==minerKind)m.order(u,WestMine);
            else if(t>=31)m.order(u,Grove);
        }
        if(m.t[WestMine].oreLeft<m.t[WestMine].oreMax && dug<0)dug=t;
        if(m.t[Keep].queue.empty()&&trained<0)trained=t;
        if(m.cash[0]>=35&&m.labs[0].level[0]==0&&m.labs[0].kind<0)assert(m.research(0));
        if(m.t[Grove].owner==0&&held<0)held=t;
    }
    std::cout<<"First battle seconds: trained="<<trained<<" dug="<<dug<<" captured="<<held<<" gold="<<m.cash[0]<<" research="<<m.labs[0].level[0]<<std::endl;
    assert(trained>=20 && trained<31 && dug>0 && held>0 && m.labs[0].level[0]==1);
}
void testEngineering(){
    Profile p;
    for(int stage=0;stage<9;stage++){
        Match m(stage,p);
        for(int i=1;i<N;i++) if(m.activeCity[i]) assert(m.hop(Keep,i,0)>=0);
        for(auto [a,b]:roads)for(int t=0;t<=10;t++){
            auto l=centerLine(a,b,.1f*t),r=centerLine(b,a,1-.1f*t);
            assert(range(l.x-r.x,l.y-r.y)<.01f);
        }
    }
    // Verify ultra-simple early stages (4/5 cities), rare Wonders ONLY on Stages 2/6/8, + Wild Monster hunting + Jukebox drops!
    {
        Match s0(0,p,0), s1(1,p,0), s2(2,p,0), s3(3,p,0), s4(4,p,0), s5(5,p,0), s6(6,p,0), s7(7,p,0), s8(8,p,0);
        int c0=0,c1=0,c8=0; for(int i=0;i<N;i++){c0+=s0.activeCity[i];c1+=s1.activeCity[i];c8+=s8.activeCity[i];}
        assert(c0==4 && c1==5 && c8==14 && s0.mapMaxX < s8.mapMaxX);
        assert(!s0.hasWonder() && !s1.hasWonder() && s2.hasWonder() && !s3.hasWonder() && !s4.hasWonder() && !s5.hasWonder() && s6.hasWonder() && !s7.hasWonder() && s8.hasWonder());
        assert(!s0.wilds.empty() && !s3.wilds.empty() && !s8.wilds.empty());
        assert(s0.wilds[0].species != s3.wilds[0].species && s3.wilds[0].species != s8.wilds[0].species);
        s0.think[1]=9999;
        s0.spawn(0,0,Keep);
        auto &hunter=s0.units.back();
        int g0=s0.cash[0], cr0=s0.crystal[0], xp0=hunter.exp;
        s0.orderHunt(hunter, s0.wilds[0].id);
        for(int f=0;f<60*90 && s0.wilds[0].alive;++f) s0.tick(1.f/60);
        assert(!s0.wilds[0].alive && s0.wilds[0].looted);
        assert(s0.cash[0]>=g0+s0.wilds[0].goldLoot && s0.crystal[0]>=cr0+s0.wilds[0].crystalLoot && hunter.exp>xp0);

        // Verify Music Box random track drops on stage progression & MARCH9 save/load!
        Profile mp{};
        int baseTracks = mp.unlockedMusicCount();
        assert(baseTracks == 4 && mp.lastDroppedTrack == -1);
        for (int st = 0; st < 7; ++st) {
            if (st) mp.route[st] = 1;
            mp.reward(st, 3);
            assert(mp.lastDroppedTrack >= 0 && mp.hasMusic(mp.lastDroppedTrack));
            assert(mp.unlockedMusicCount() == baseTracks + st + 1);
        }
        assert(mp.unlockedMusicCount() == musicTrackCount);
        std::stringstream ss; mp.write(ss);
        Profile mp2{}; assert(mp2.read(ss) && mp2.musicMask == mp.musicMask);
        std::cout<<"Simplified maps (4/5/8..14), rare Wonders (2/6/8), Wild Monsters & Music Box random drops verified!"<<std::endl;
    }
    Match m(1,p,1);m.clock=80;m.t[Pass].owner=1;
    assert(!m.open(Grove,Pass));m.engineerAI(1);
    assert(m.bridges[1].crew==1);m.economy(15*tempo);
    assert(m.open(Grove,Pass));
    m.t[Grove].owner=0;
    m.spawn(0,0,Grove);m.spawn(1,1,CrownHub);
    auto &blue=m.units[0];auto &red=m.units[1];
    blue.goal=blue.road=CrownHub;red.goal=red.road=Grove;
    blue.walk=red.walk=.16f;
    assert(m.bridgeWork(2));m.economy(6*tempo);
    assert(blue.road==Grove&&red.road==CrownHub);
    m.order(blue,CrownHub);assert(blue.road==Grove);
    for(auto &b:m.bridges)b.intact=false;
    assert(m.hop(Keep,Spire,0)<0);
    m.spawn(0,8,Grove);auto &scout=m.units.back();
    m.marchToPoint(scout,1910,700);Point gate{};
    assert(!m.trailTarget(scout,gate));
    m.bridges[0].intact=true;
    assert(m.trailTarget(scout,gate)&&scout.crossing==0);
    Match temple(6,p,1);temple.think[1]=9999;temple.spawnFireDragon();
    temple.spawn(0,8,Pass);
    for(int i=0;i<600;i++)temple.tick(1.f/60);
    auto &dragon=temple.units.front();
    assert(!dragon.men.front().attacks&&dragon.x()==city[CrownHub].x&&!dragon.prey);
    std::cout<<"Nine route graphs, crossing interruptions, AI repairs and dragon perimeter passed."<<std::endl;
}
void testMandarinOrders(){
    assert(!hasVoice(-1) && !hasVoice(21));
    Match m(0, {}, 0, true);
    for (int k=0; k<21; ++k) {
        m.spawn(0, k, Keep);
        const auto &u=m.units.back();
        assert(u.k==k);
        m.cues.clear();
        m.moeBubbles.clear();
        m.profile.moeDlc=false;
        m.triggerMoeDispatch(u, VoiceOrder::Move);
        assert(m.cues.empty() && m.moeBubbles.empty());
        m.profile.moeDlc=true;
        const char *prefix[]={"moe_move_", "moe_attack_", "moe_mine_"};
        for(int i=0; i<3; ++i){
            m.triggerMoeDispatch(u, static_cast<VoiceOrder>(i));
            assert(m.cues.back().name==prefix[i]+std::to_string(k));
            assert(m.moeBubbles.size()==1 && m.moeBubbles[0].kind==k);
            assert(m.moeBubbles[0].text==mandarinVoices[k].lines[i]);
            m.playMoeHitVoice(k,u.x(),u.y());
            assert(m.cues.size()==size_t(i+1));
        }
        m.moeHitVoiceCd=0;
        m.playMoeHitVoice(k,u.x(),u.y());
        assert(m.cues.back().name=="moe_hit_"+std::to_string(k));
    }
    std::cout<<"Mandarin captions, command priority and audio routing passed for 21 units."<<std::endl;
    for (int sp=0; sp<10; ++sp) {
        Match hunt(0, {}, 0, true);
        hunt.profile.moeDlc=true;
        hunt.spawn(0,0,Keep);
        auto &w=hunt.wilds.front();
        w.species=sp;
        w.x=hunt.units.back().men.front().x;
        w.y=hunt.units.back().men.front().y;
        w.hp=w.maxhp=5000;
        w.cd=0;
        hunt.tick(1.f/60);
        auto call="moe_wild_"+std::to_string(sp);
        assert(w.challenged && std::count(hunt.sounds.begin(),hunt.sounds.end(),call)==1);
        hunt.sounds.clear();
        hunt.moeHitVoiceCd=w.cd=0;
        hunt.tick(1.f/60);
        assert(std::count(hunt.sounds.begin(),hunt.sounds.end(),call)==0);
    }
    std::cout<<"Single retaliation cue verified for all 10 wild species."<<std::endl;
}
void testOffRoadRetarget(){
    // A flag drag or a hunt takes even ordinary troops off the road. The next
    // city order used to recurse between marchToPoint and intercept.
    for (int k : {0, 2, 5, 8, minerKind, siegeCartKind}) {
        Match m(0, {}, 0, true);
        m.spawn(0, k, Keep);
        auto &u = m.units.back();
        m.dragFlagTo(u, 450, 1030);
        for (int frame = 0; frame < 60; ++frame) m.tick(1.f/60);
        assert(u.freeMove);
        m.order(u, Grove);
        assert(u.freeMove && !u.post.valid() && u.goal == Grove);
        assert(u.freeX == city[Grove].x && u.freeY == city[Grove].y);
        m.orderHunt(u, m.wilds.front().id);
        assert(u.huntWild && u.freeMove);
        m.order(u, WestMine);
        assert(!u.huntWild && u.goal == WestMine && u.freeX == city[WestMine].x);
        Post p{Keep, Grove, .32f};
        assert(m.intercept(u, p));
        assert(u.freeMove && std::abs(u.freeX - p.x()) < .01f && std::abs(u.freeY - p.y()) < .01f);
        m.order(u, Keep);
        for (int frame = 0; frame < 60*12 && u.freeMove; ++frame) m.tick(1.f/60);
        assert(!u.freeMove && u.at == Keep && u.road < 0);
    }
    std::cout << "Off-road drag, hunt, city, mine, intercept and return orders passed." << std::endl;
}
void testTutorial(){
    Profile p{};
    Match tut(0,p,0,true);
    assert(tut.tutorial && tut.numFactions==2 && tut.cash[0]==220 && tut.crystal[0]==3);
    assert(tut.t[Grove].owner==1 && tut.t[Grove].wall<=160.f && tut.size(1)==1);
    assert(tut.isExplored(city[WestMine].x,city[WestMine].y) && tut.isExplored(city[Grove].x,city[Grove].y));
    assert(tut.enqueue(Keep,minerKind) && tut.enqueue(Keep,0) && tut.enqueue(Keep,2));
    for(int f=0;f<60*90 && !tut.result;++f){
        tut.tick(1.f/60);
        if(f%30==0){
            for(auto &u:tut.units)if(u.side==0 && u.at==Keep && u.road<0 && u.goal==Keep){
                if(u.k==minerKind) tut.order(u,WestMine);
                else tut.order(u,Grove);
            }
        }
    }
    assert(tut.result==1);
    std::cout<<"Dedicated ultra-easy tutorial level verified (quick training, mining, easy Grove capture victory)!"<<std::endl;
}
int main() {
    testOffRoadRetarget();
    testMandarinOrders();
    testTutorial();
    testIndividuals();
    testOpening();
    testEngineering();
    testCampaignRules();
    testFieldOrders();
    testV13CoreMechanics();
    return 0;
}










