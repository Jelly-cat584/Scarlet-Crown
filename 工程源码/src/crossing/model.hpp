#pragma once
#include "../command/battle.hpp"
#include <deque>
namespace delta {
using namespace march;

constexpr int MAX_FACTIONS = 4;
constexpr float WORLD_W = 3200.f;
constexpr float WORLD_TOP = 78.f;
constexpr float WORLD_H = 1210.f;
constexpr float WORLD_BOT = WORLD_TOP + WORLD_H;

struct FactionMeta {
    const char *name, *shortName, *title;
    unsigned colorHex, lightHex, darkHex;
};
inline constexpr FactionMeta factions[MAX_FACTIONS + 1] = {
    {"绯冕王庭", "蓝军", "王庭", 0x45c2ff, 0x9ce8ff, 0x154d78},
    {"烬渊铁军", "红军", "铁军", 0xff5c52, 0xffa694, 0x7e2024},
    {"迷雾兽兵", "绿军", "兽兵", 0x49de8b, 0xa1f7c4, 0x195e3a},
    {"暗影影灵", "紫军", "影灵", 0xbf7eff, 0xe2c2ff, 0x4d257a},
    {"远古炎龙", "火龙", "炎龙", 0xff8024, 0xffd778, 0x73200a}
};

// Progressive Enemy Count per Campaign Stage (Scarlet Crown Expedition):
// Stage 0, 1: 1 enemy; Stage 2, 3: 2 enemies; Stage 4: 3 enemies;
// Stage 5: 2 enemies; Stage 6: 1 powerhouse + Dragon;
// Stage 7: 2 enemies; Stage 8: 3 enemies + Dragon!
inline int stageEnemyCount(int stage) {
    static constexpr int tbl[9] = {1, 1, 2, 2, 3, 2, 1, 2, 3};
    return tbl[std::clamp(stage, 0, 8)];
}
inline bool stageHasWonder(int stage) { return stage == 2 || stage == 6 || stage == 8; }
inline bool stageHasDragon(int stage) { return stage == 2 || stage == 6 || stage == 8; }
inline const char* stageFactionName(int stage, int side) {
    if (side == 0) return "绯冕王庭";
    if (side == 4) return "末日炎龙";
    switch (std::clamp(stage, 0, 8)) {
    case 0: return side == 1 ? "黑骑先锋" : "迷雾斥候";
    case 1: return side == 1 ? "霜铁斥候" : "荒野狼骑";
    case 2: return side == 1 ? "焦铁狼骑" : "灰洞地精";
    case 3: return side == 1 ? "深炉兽兵" : "深渊巨魔";
    case 4: return side == 1 ? "铁甲蛮族" : side == 2 ? "黑蛮地部族" : "暗影秘法团";
    case 5: return side == 1 ? "铁甲蛮族" : "苍鸦攻城军";
    case 6: return "烬渊远征军";
    case 7: return side == 1 ? "烬冠禁卫" : "赤沙南军";
    case 8: return side == 1 ? "墨渊亲卫" : side == 2 ? "霜铁督军" : "暗影影灵团";
    default: return factions[std::clamp(side, 0, MAX_FACTIONS)].name;
    }
}

enum CityId {
    Keep = 0, Spire = 1, WolfKeep = 2, StarKeep = 3,
    Grove = 4, Ford = 5, Pass = 6, CrownHub = 7, DuskFort = 8, PoplarFort = 9,
    WestMine = 10, JadeMine = 11, CopperMine = 12, StarMine = 13,
    N = 14
};
enum CityKind { MotherCity, SubCity, GoldMine };

struct Place {
    float x, y;
    CityKind kind;
    const char *name, *desc;
};

constexpr Place city[N] = {
    {300,  1085, MotherCity, "青帆主城", "我方原母城 · 上限 V 阶，决定全境子城最高等级"},
    {2900,  340, MotherCity, "赤钟主城", "红军原母城 · 铁壁钟楼，攻陷即覆灭赤钟铁垒"},
    {310,   345, MotherCity, "苍狼主城", "绿军原母城 · 北林要塞，攻陷即覆灭苍狼林堡"},
    {2890, 1080, MotherCity, "晦星主城", "紫军原母城 · 秘法尖塔，攻陷即覆灭晦星圣塔"},
    {940,   645, SubCity,    "风松山村", "山村子城 · 重建至 I 阶 后可训练地域特产【山村游侠】"},
    {1250,  975, SubCity,    "石桥水镇", "河谷子城 · 驻军回复加快，重建后可产【水驿祈灯师】"},
    {1590,  390, SubCity,    "鹰眼要塞", "高崖子城 · 广域侦察，重建可产【鹰崖劲弩手】"},
    {1610,  725, SubCity,    "太阳古殿", "远古奇观 · 占领重建后可招募极强奇观兵种【太阳圣殿骑】"},
    {2260,  550, SubCity,    "暮钟炉城", "铜炉子城 · 东线咽喉，重建后可打造【铁炉破城锤】"},
    {2180,  955, SubCity,    "白杨炉城", "东南炉城 · 连通紫军与中枢，重建可打造【铁炉破城锤】"},
    {760,  1130, GoldMine,   "西岭金矿", "金矿据点 · 矿兵围矿挥镐采掘后推矿车回城入账"},
    {970,   305, GoldMine,   "翠谷金矿", "金矿据点 · 西北富矿，矿兵进洞采矿并推车回城"},
    {2260,  295, GoldMine,   "赤铜金矿", "金矿据点 · 东北富矿，矿车运抵己方城堡即入账"},
    {1740, 1135, GoldMine,   "星晶金矿", "金矿据点 · 南境晶矿，群雄争抢的经济命脉"}
};

// Balanced, uncluttered scenic road network (respects the Whispering Forest & Central Mirror Lake!)
struct Edge { int a, b; };
constexpr Edge roads[] = {
    {Keep, Grove}, {Keep, WestMine}, {WestMine, Ford}, {Grove, Ford},
    {WolfKeep, JadeMine}, {WolfKeep, Grove}, {JadeMine, Pass}, {Grove, Pass}, {Grove, CrownHub},
    {Ford, CrownHub}, {CrownHub, StarMine}, {CrownHub, Pass},
    {Spire, CopperMine}, {Spire, DuskFort}, {CopperMine, Pass}, {CopperMine, DuskFort}, {CrownHub, DuskFort},
    {StarKeep, PoplarFort}, {StarKeep, StarMine}, {PoplarFort, DuskFort}
};

// Natural Organic Battlefield Landmarks: Whispering Forests (stealth + ranged cover!) & Central Mirror Lake!
struct ForestZone { float x, y, rx, ry; const char *name; };
constexpr ForestZone forests[] = {
    {1200.f, 520.f, 175.f, 102.f, "翡翠密林"},
    {1985.f, 770.f, 150.f, 92.f,  "暮松林地"}
};
inline bool inForest(float x, float y) {
    for (auto &f : forests) {
        float dx = (x - f.x) / f.rx, dy = (y - f.y) / f.ry;
        if (dx * dx + dy * dy <= 1.0f) return true;
    }
    return false;
}
struct LakeZone { float x, y, rx, ry; };
constexpr LakeZone centralLake{1440.f, 935.f, 118.f, 68.f};
inline bool inDeepWater(float x, float y) {
    float dx = (x - centralLake.x) / (centralLake.rx * 0.88f);
    float dy = (y - centralLake.y) / (centralLake.ry * 0.88f);
    return dx * dx + dy * dy <= 1.0f;
}
inline string tier(int level){
    static constexpr const char* titles[]={"废墟","I","II","III","IV","V"};
    return titles[std::clamp(level/5,0,5)];
}
inline bool isWonder(int i) { return i == CrownHub; }

inline float distance(int i, int j) { return range(city[i].x - city[j].x, city[i].y - city[j].y); }

constexpr float tempo = 0.42f;

#include "routes.hpp"
inline int formationWidth(int count){
    return count<=2?count:count<=4?2:count<=6?3:4;
}
inline int ranks(int k) {
    static constexpr int counts[]={16,12,12,12,6,4,8,5,6,8,10,6,6,5,8,4,1,8,1,2,6};
    return counts[std::clamp(k,0,wonderKind)];
}
enum Works { Bare = 0, Turret = 1, Bastion = 2, CrystalTower = 3, DrillHall = 2, Smelter = 3 };
inline constexpr const char *worksName[] = {"未改造", "守护箭塔", "重壁堡垒", "魔法水晶塔"};
inline constexpr int worksMark[] = {36, 2, 1, 7};

// Terrain-Specific Castle Auxiliary Buildings (因地制宜，按地形划分！)
// Plains/Villages: PoultryFarm (养鸡场), Stables (练兵马厩)
// Riverbanks: WaterMill (水力磨坊), PoultryFarm (养鸡场)
// Mountains/Forge Peaks: CannonFoundry (炮弹工坊 - 造大炮炮丸!), Quarry (采石场)
enum Annex { NoAnnex = 0, PoultryFarm = 1, Quarry = 2, CannonFoundry = 3, WaterMill = 4, Stables = 5, Blacksmith = 3, GrainMill = 4 };
inline constexpr const char *annexName[] = {"空位", "养鸡场", "采石场", "炮弹工坊", "水力磨坊", "练兵马厩"};
inline constexpr const char *annexShort[] = {"—", "上限+2", "城防+18%", "炮火+15%", "血量+14%", "移速+12%"};
inline constexpr const char *annexDesc[] = {
    "点击建造本地形专属设施",
    "平原农牧 · 编队上限 +2，驻军补给",
    "山地采石 · 城防血量 +18%，建造 +25%",
    "山脉锻炮 · 制造炮丸，全军攻击与攻城 +15%",
    "临河水车 · 全军生命 +14%，加速养伤",
    "林原马厩 · 全军移速 +12%，训练 -12%"
};
inline constexpr int annexCost[] = {0, 65, 70, 85, 75, 80};
inline constexpr int annexMark[] = {36, 14, 48, 47, 4, 30};

inline const char* cityTerrainLabel(int cityId) {
    switch (cityId) {
    case Keep: return "平原王都";
    case CrownHub: return "远古奇观";
    case Grove: case WolfKeep: return "翠岭林村";
    case Ford: return "临河水镇";
    case Pass: return "高崖山脉";
    case DuskFort: case PoplarFort: case Spire: case StarKeep: return "铜矿山脉";
    default: return "山谷矿脉";
    }
}

inline vector<Annex> allowedAnnexesForCity(int cityId) {
    switch (cityId) {
    case Keep: case CrownHub: return {PoultryFarm, Stables, CannonFoundry};
    case Grove: case WolfKeep: return {PoultryFarm, Stables};
    case Ford: return {WaterMill, PoultryFarm};
    case Pass: case DuskFort: case PoplarFort: case Spire: case StarKeep: return {CannonFoundry, Quarry};
    default: return {};
    }
}

inline bool annexAllowedAt(int cityId, Annex a) {
    for (auto x : allowedAnnexesForCity(cityId)) if (x == a) return true;
    return false;
}

struct Post {
    int a = -1, b = -1;
    float f = 0;
    bool valid() const { return a >= 0 && b >= 0 && a < N && b < N && a != b; }
    bool on(int i, int j) const { return (i == a && j == b) || (i == b && j == a); }
    float from(int i) const { return i == a ? f : 1 - f; }
    float x() const { return centerLine(a,b,f).x; }
    float y() const { return centerLine(a,b,f).y; }
};

struct ProdOrder {
    int kind = 0;
    float progress = 0;
    float total = 8.f;
    int paid = 0;
};

struct Town {
    int owner = -1, claim = -1;
    int level = 0, origLevel = 0;
    int oreLeft = 0, oreMax = 0; // Finite Gold Mine ore deposit (depletes to 0 to prevent stalemates!)
    bool rebuilding = false, hasBuilder = false;
    float rebuildProg = 0;
    bool upgrading = false;
    float upgradeProg = 0, upgradeTotal = 10.f;
    float wall = 0, repair = 0, gate = 0;
    float hitX=0,hitY=0,hitTime=0,shake=0,collapse=0;
    bool ember=false;
    int impacts=0;
    float crystalTimer = 0;
    bool disputed = false, breached = false;
    Works works = Bare;
    array<Annex, 4> annexes{};
    bool tower() const { return works == Turret; }
    bool bastion() const { return works == Bastion; }
    bool crystalSite() const { return works == CrystalTower && owner >= 0; }
    bool depleted() const { return oreMax > 0 && oreLeft <= 0; }
    int besiegers = 0, shot = 0, defenderCount = 0;
    vector<ProdOrder> queue;
};

// Every soldier inside a squad is an INDEPENDENT INDIVIDUAL with their own world position,
// own health pool, own kills/XP/rank, own accuracy scaling, own target duel, and own death location!
struct Man {
    int idx = 0;
    float x = 0, y = 0, vx = 0, vy = 0;
    float hp = 30.f, maxhp = 30.f;
    float cd = 0.f, swing = 0.f, flash = 0.f;
    float aimX = 1.f, aimY = 0.f;
    int tgtUnit = 0, tgtMan = -1;
    int attacks = 0, hits = 0, encounters = 0, lastOpponent = -1;
    int kills = 0, exp = 0, rank = 0; // Individual soldier kills, experience & veterancy rank!
    float deathAge = 0.f; // >0 once slain so individual falls right where they fought
    int stop=-1,legTo=-1,load=0,trips=0,delivered=0;
    float legProgress=0,dig=0;
    bool atWall=false;
    int wallHits=0;
    bool retreat=false;
    bool inTunnel = false;
    bool alive() const { return hp > 0.f; }

    static float accuracy(int k, int r) {
        int rr = std::clamp(r, 0, 3);
        bool ranged = (k >= 0 && k <= wonderKind && troop[k].reach > 170);
        static constexpr float rAcc[4] = {0.64f, 0.78f, 0.89f, 0.97f};
        static constexpr float mAcc[4] = {0.78f, 0.88f, 0.94f, 0.99f};
        return ranged ? rAcc[rr] : mAcc[rr];
    }
    static float statMult(int r) {
        static constexpr float mult[4] = {1.00f, 1.14f, 1.28f, 1.46f};
        return mult[std::clamp(r, 0, 3)];
    }
    static const char* rankTitle(int r) {
        static constexpr const char* t[4] = {"新兵", "老兵", "精锐", "黄金英雄"};
        return t[std::clamp(r, 0, 3)];
    }
};

enum MinerState { MinerIdle = 0, MinerToMine = 1, MinerDigging = 2, MinerCartHome = 3 };

struct Unit {
    int id, side, k, at, goal, road = -1;
    float hp, walk = 0, cd = 0, swing = 0, flash = 0;
    bool fighting = false;
    float stun = 0, buff = 0, ward = 0, skill = 0, escape = 0;
    int target = 0;
    bool guard = false;
    Post post{};
    bool posted = false;
    // Free-form arbitrary point march (drag anywhere into fog, forests, or bypassing enemy towns!)
    bool freeMove = false, freeHold = false;
    int crossing=-1, leg=0; bool fromWest=false;
    float freeX = 0.f, freeY = 0.f, freeAnchorX = 0.f, freeAnchorY = 0.f;
    int prey = 0;
    float repath = 0;
    // Physical Miner Cart Cycle
    bool shift=false;
    int rendezvous=-1,nextDuty=-1;
    MinerState mState = MinerIdle;
    int mineNode = -1, dropNode = -1, cartGold = 0;
    float mineProg = 0, animWork = 0;
    bool hasBag = false; // true while physically pushing gold minecarts back to castle!
    // Veteran Experience & Rank Promotion (0=新兵, 1=百战老兵, 2=精锐士兵, 3=黄金士兵!)
    int exp = 0, unitKills = 0, vetRank = 0;
    int huntWild = 0;
    float aimX = 1, aimY = 0;
    bool defending = false;
    vector<Man> men;

    static const char* vetTitle(int rank) {
        static constexpr const char* titles[4] = {"新兵", "老兵", "精锐", "黄金士兵"};
        return titles[std::clamp(rank, 0, 3)];
    }
    static float vetAtkMult(int rank) { static constexpr float m[4] = {1.f, 1.15f, 1.32f, 1.55f}; return m[std::clamp(rank, 0, 3)]; }
    static float vetHpMult(int rank)  { static constexpr float m[4] = {1.f, 1.15f, 1.32f, 1.55f}; return m[std::clamp(rank, 0, 3)]; }
    static float vetSpdMult(int rank) { static constexpr float m[4] = {1.f, 1.06f, 1.10f, 1.15f}; return m[std::clamp(rank, 0, 3)]; }

    float anchorX() const { return freeMove ? freeAnchorX : centerLine(at,road,walk).x; }
    float anchorY() const { return freeMove ? freeAnchorY : centerLine(at,road,walk).y; }
    float x() const {
        float sx = 0; int n = 0;
        for (auto &m : men) if (m.alive()) { sx += m.x; ++n; }
        return n ? sx / n : anchorX();
    }
    float y() const {
        float sy = 0; int n = 0;
        for (auto &m : men) if (m.alive()) { sy += m.y; ++n; }
        return n ? sy / n : anchorY();
    }
    int livingCount() const {
        int n = 0;
        for (auto &m : men) n += m.alive();
        return n;
    }
};

struct Projectile {
    float x0, y0, x1, y1, age = 0, dur = 0.42f;
    int side = 0;
    bool heavy = false;
    bool missed = false;
};

struct SightStamp {
    float x, y, r;
};

struct SoundCue {
    string name;
    float x, y;
    float gain = 1.f;
};

struct GoldPop {
    float x, y, age = 0;
    int amount = 0, side = 0;
    bool isCrystal = false;
};

struct MoeBubble {
    int unitId = 0, kind = 0;
    float x = 0, y = 0, age = 0, dur = 3.2f;
    string text;
};

// Per-stage distinct Dark-Fantasy Wild Monsters guarding Treasure Chests (XP + Gold + Crystals!)
struct WildMeta {
    const char *name, *title;
    float hp, atk, reach;
    int gold, crystal, xp;
    unsigned colHex;
};
inline constexpr WildMeta wildCatalog[10] = {
    {"腐苔史莱姆", "荒野初阶魔物",    95.f,  4.5f, 44.f,  55, 1,  85, 0x76c893}, // Tutorial
    {"荒丘僵尸",   "古冢游荡行尸",   135.f,  6.0f, 46.f,  75, 2,  95, 0x89a878}, // Stage 0
    {"渡鸦骷髅",   "鸦骨魂火亡灵",   165.f,  7.5f, 92.f,  85, 2, 105, 0x9aa8d6}, // Stage 1
    {"幽林巨蛛",   "织网剧毒魔蛛",   205.f,  9.0f, 64.f,  95, 3, 115, 0xa874d6}, // Stage 2
    {"独眼巨人",   "矿坑巨石蛮徒",   280.f, 12.5f, 58.f, 125, 3, 140, 0xc7a278}, // Stage 3
    {"暗影霜狼人", "狂野荒原狼魔",   245.f, 11.5f, 52.f, 115, 3, 130, 0xb87676}, // Stage 4
    {"暴雨石像鬼", "石翼尖塔魔像",   310.f, 13.0f, 58.f, 130, 4, 145, 0x8ea8bd}, // Stage 5
    {"冻土骸骨领主","冰原王陵骨王",  360.f, 15.0f, 62.f, 145, 4, 160, 0x80d4f0}, // Stage 6
    {"魔门三头犬", "炼狱熔骸恶犬",   410.f, 17.5f, 58.f, 165, 5, 175, 0xe87452}, // Stage 7
    {"末日熔岩泰坦","火山黑曜石魔神",490.f, 21.0f, 68.f, 210, 6, 210, 0xff8c42}  // Stage 8
};

struct WildCamp {
    int id = 0, species = 0;
    float x = 0, y = 0;
    float hp = 160.f, maxhp = 160.f;
    float atk = 15.f, reach = 50.f, cd = 0.f, swing = 0.f, flash = 0.f;
    int goldLoot = 80, crystalLoot = 2, xpReward = 95;
    bool alive = true, looted = false;
    float deathAge = 0.f;
    float face = -1.f;
    int aggroUnit = 0;
    bool challenged = false;
};

struct Power {
    float hp, atk, pace, wall, trainSec;
    int cost;
};
// Balanced combat & siege stats: melee durable & responsive, archers fair (no longer god-mode!), miners break empty walls briskly!
constexpr Power squad[21] = {
    // 0: Swordsman  1: Shieldguard  2: Archer       3: Pikeman
    {340, 25, 66, 34,  5.2f,  45},
    {500, 17, 52, 28,  8.0f,  55},
    {195, 20, 54, 12,  6.5f,  50},
    {355, 28, 58, 30,  8.2f,  55},
    // 4: Healer     5: Ram          6: Rogue        7: Archmage
    {235, 14, 54, 14,  9.5f,  65},
    {590, 25, 42, 108, 12.8f,  95},
    {280, 34, 88, 28, 10.8f,  70},
    {225, 34, 50, 26, 14.5f, 100},
    // 8: Scout      9: Arbalest    10: Berserker   11: Drummer
    {245, 18, 94, 20,  4.4f,  35},
    {240, 26, 50, 16,  9.5f,  65},
    {405, 32, 64, 34, 10.5f,  75},
    {270, 15, 60, 16, 10.0f,  68},
    // 12: Frost     13: Musketeer  14: Paladin     15: Sapper
    {215, 20, 54, 16, 12.0f,  85},
    {225, 46, 46, 18, 12.8f,  80},
    {640, 33, 56, 36, 15.0f, 110},
    {245, 33, 44, 82, 15.5f, 105},
    // 16: Keeper    17: Miner (矿兵)  18: Fire Dragon BOSS   19: Siege Engine   20: Wonder Sun-Paladin (奇观圣殿骑!)
    {860, 44, 42, 64, 15.0f,   0},
    {210, 13, 58, 26,  5.6f,  40},
    {1950, 74, 54, 52, 20.0f,  0},
    {700, 52, 44, 155, 18.0f, 125},
    {760, 55, 68, 60, 12.5f, 115}
};

constexpr const char* tips[] = {
    "开局全图未知迷雾！在主城生产【矿兵】向东探明西岭金矿，挖矿后推矿车回城入账。",
    "占领不同地形子城可生产地域特产兵！例如重建【风松山村】后可直接训练山村游侠。",
    "军队在路上相遇会散开为真实个体捉对厮杀，注意用盾卫掩护后排弓手与运金矿车。",
    "控制桥头或派兵靠近，点击桥面就能修桥或炸桥。断桥会切断双方的这条补给线。",
    "滚轮缩小可俯瞰四方势力态势，滚轮放大可近距离观赏矿工入洞采矿与道路白刃战。",
    "主城可研究两级攻击，拿下太阳古殿并重建后可继续研究至四级。",
    "城头射手享有射程优势，守门近战最多减伤 12%，先用破城锤砸开外墙！",
    "各方独立NPC会彼此混战并争夺矿路与中枢，趁敌军在东线血战时截击其矿车！",
    "群雄终局：探明全境迷雾、稳固矿车补给线，逐一攻破所有敌方原母城！"
};

struct Match {
    Profile profile;
    int stage = 0, bonus = -1, numFactions = 4;
    bool tutorial = false, compactMode = true;
    bool activeCity[N]{true,true,true,true,true,true,true,true,true,true,true,true,true,true};
    int homeNode[MAX_FACTIONS]{Keep, Spire, WolfKeep, StarKeep};
    float mapMinX = 0.f, mapMaxX = WORLD_W, mapMinY = WORLD_TOP, mapMaxY = WORLD_BOT;
    bool hasWonder() const { return !tutorial && activeCity[CrownHub] && (!compactMode || stageHasWonder(stage)); }
    bool isWonderCity(int i) const { return i == CrownHub && hasWonder(); }
    Town t[N];
    vector<Unit> units;
    vector<WildCamp> wilds;
    vector<Effect> effects;
    vector<Projectile> projectiles;
    vector<SoundCue> cues;
    vector<string> sounds;
    vector<GoldPop> pops;
    vector<MoeBubble> moeBubbles;
    vector<SightStamp> exploredStamps;
    std::deque<string> worldLog;
    float moeHitVoiceCd = 0.f;

    void playMoeHitVoice(int kind, float x, float y) {
        if (!profile.moeDlc || moeHitVoiceCd > 0.f || !hasVoice(kind)) return;
        moeHitVoiceCd = 1.15f;
        cueAt("moe_hit_" + to_string(kind), x, y, 0.72f);
    }

    void triggerMoeDispatch(const Unit &u, VoiceOrder order) {
        if (!profile.moeDlc || !hasVoice(u.k)) return;
        const auto &line = dispatchLine(u.k, order);
        std::erase_if(moeBubbles, [&](const MoeBubble &b) { return b.unitId == u.id; });
        if (moeBubbles.size() >= 6) moeBubbles.erase(moeBubbles.begin());
        moeBubbles.push_back({u.id, u.k, u.x(), u.y() - 62.f, 0.f, 1.35f, line});
        cueAt(dispatchSound(u.k, order), u.x(), u.y(), 1.08f);
        moeHitVoiceCd = 1.05f;
    }

    int nextId = 1;
    int cash[MAX_FACTIONS]{145, 145, 145, 145};
    int crystal[MAX_FACTIONS]{}; // Magic Crystals harvested ONLY from Crystal Towers (魔法水晶塔)!
    bool dragonBlessing[MAX_FACTIONS]{}; // Permanent Dragon Soul Blessing (+20% Atk/HP) earned by slaying the Fire Dragon BOSS!
    int dragonLair = CrownHub;
    int income[MAX_FACTIONS]{};
    int debit[MAX_FACTIONS]{};
    int serial[MAX_FACTIONS]{};
    float think[MAX_FACTIONS]{1.4f, 1.8f, 2.3f, 2.8f};
    int minerWages[MAX_FACTIONS]{};
    float exploreTimer = 0.f;


    int result = 0, kills = 0, leader = 0;
    float rally = 0, smite = 0, clock = 0, cool[6]{}, gun[N]{}, buildSfxCd[N]{};
    bool boss = false, dragonSpawned = false;
    string event;
    float ttl = 0;

    static int unitCost(int k) {
        if (k < 0 || k > wonderKind) return 50;
        return squad[k].cost;
    }

    static int reclassCost(int targetKind) {
        return std::max(15, unitCost(targetKind) - unitCost(minerKind) / 2);
    }

    static float builderWeight(int k) {
        if (k == minerKind) return 3.0f;            // Miners/Artisans rebuild 3x faster!
        if (k == 8 || k == 5) return 2.15f;         // Field engineers & sappers rebuild fast!
        return 0.55f;                               // Combat soldiers rebuild slowly!
    }

    int unlockedAnnexSlots(int i) const {
        if (i < 0 || i >= N || city[i].kind == GoldMine) return 0;
        int lv = t[i].level;
        return lv >= 25 ? 4 : lv >= 20 ? 3 : lv >= 15 ? 2 : lv >= 10 ? 1 : 0;
    }

    int countAnnex(int s, Annex a) const {
        if (s < 0 || s >= numFactions || a == NoAnnex) return 0;
        int n = 0;
        for (int i = 0; i < N; ++i) {
            if (t[i].owner == s && city[i].kind != GoldMine && t[i].level >= 10) {
                int slots = unlockedAnnexSlots(i);
                for (int sl = 0; sl < slots; ++sl) if (t[i].annexes[sl] == a) ++n;
            }
        }
        return n;
    }

    bool canProduceSiegeCart(int cityId, int s = 0) const {
        if (cityId < 0 || cityId >= N || !barracks(cityId, s)) return false;
        return t[cityId].level >= 20;
    }

    bool buildAnnex(int cityId, int slot, Annex a, int s = 0) {
        if (cityId < 0 || cityId >= N || city[cityId].kind == GoldMine || a == NoAnnex || a > Stables) return false;
        if (!annexAllowedAt(cityId, a)) return false; // Strictly terrain-restricted!
        if (!safe(cityId, s) || !linked(cityId, s)) return false;
        int maxSl = unlockedAnnexSlots(cityId);
        if (slot < 0) {
            // Auto-pick first empty unlocked slot (super clean 1-click build!)
            for (int i = 0; i < maxSl; ++i) if (t[cityId].annexes[i] == a) return false; // already built here
            for (int i = 0; i < maxSl; ++i) if (t[cityId].annexes[i] == NoAnnex) { slot = i; break; }
            if (slot < 0) return false;
        }
        if (slot >= maxSl || t[cityId].annexes[slot] == a) return false;
        if (!pay(s, annexCost[a])) return false;
        float oldMax = maximum(cityId);
        t[cityId].annexes[slot] = a;
        float newMax = maximum(cityId);
        if (newMax > oldMax) t[cityId].wall += (newMax - oldMax);
        cueAt("hammer_build", city[cityId].x, city[cityId].y, 0.9f);
        if (s == 0) logEvent(string(city[cityId].name) + " 建成【" + annexName[a] + "】：" + annexShort[a]);
        return true;
    }

    bool hasAnnexInCity(int cityId, Annex a) const {
        int slots = unlockedAnnexSlots(cityId);
        for (int i = 0; i < slots; ++i) if (t[cityId].annexes[i] == a) return true;
        return false;
    }

    int builtAnnexCount(int cityId) const {
        int n = 0, slots = unlockedAnnexSlots(cityId);
        for (int i = 0; i < slots; ++i) if (t[cityId].annexes[i] != NoAnnex) ++n;
        return n;
    }

    int home(int s) const {
        if (s < 0 || s >= MAX_FACTIONS) return Keep;
        return homeNode[s];
    }

    bool isMother(int i) const {
        for (int s = 0; s < numFactions; ++s) if (homeNode[s] == i) return true;
        return false;
    }

    bool factionAlive(int s) const {
        if (s < 0 || s >= numFactions) return false;
        return t[home(s)].owner == s;
    }

    int enemyAliveCount() const {
        int n = 0;
        for (int s = 1; s < numFactions; ++s) n += factionAlive(s);
        return n;
    }

    int ownedCities(int s) const {
        int n = 0;
        for (int i = 0; i < N; ++i) if (t[i].owner == s) ++n;
        return n;
    }

    int ownedSubCities(int s) const {
        int n = 0;
        for (int i = 0; i < N; ++i)
            if (t[i].owner == s && city[i].kind != GoldMine && i != home(s) && t[i].level >= 5) ++n;
        return n;
    }

    // Regional / Ancient Wonder special troop producible at a captured & rebuilt I 阶+ terrain sub-city!
    int regionalSpecialKind(int cityId, int s = 0) const {
        if (cityId < 0 || cityId >= N || t[cityId].owner != s || t[cityId].level < 5) return -1;
        // Capturing the Ancient Wonder (太阳古殿) immediately unlocks the elite Wonder Sun-Paladin!
        if (cityId == CrownHub) return hasWonder() ? wonderKind : -1;
        int codexIdx = -1;
        if (cityId == Grove) codexIdx = 0;
        else if (cityId == Ford) codexIdx = 1;
        else if (cityId == Pass) codexIdx = 2;
        else if (cityId == DuskFort || cityId == PoplarFort) codexIdx = 3;
        if (codexIdx < 0) return -1;
        if (s == 0 && !profile.regionUnlocked(codexIdx)) return -1;
        return regionalCodex[codexIdx].specialKind;
    }

    const char* regionalSpecialName(int cityId) const {
        if (cityId == Grove) return "山村游侠";
        if (cityId == Ford) return "水驿祈灯";
        if (cityId == Pass) return "鹰崖劲弩";
        if (cityId == DuskFort || cityId == PoplarFort) return "铁炉攻城";
        if (cityId == CrownHub) return "太阳圣殿骑";
        return "";
    }

    int crystalCap(int s) const {
        if (s < 0 || s >= numFactions) return 6;
        int towers = 0;
        for (int i = 0; i < N; ++i)
            if (t[i].owner == s && city[i].kind != GoldMine && t[i].works == CrystalTower && linked(i, s)) ++towers;
        return std::min(24, 6 + towers * 4);
    }

    // Strategic Outpost Level Caps: Sub-cities are tactical resource points and ALWAYS stay strictly below Mother City!
    // Mother City: V 阶 | CrownHub: max IV 阶 | Border Forts (Pass/Dusk/Poplar): max III 阶 | Villages (Grove/Ford): max II 阶
    int maxAllowedLevel(int i, int s) const {
        if (city[i].kind == GoldMine) return 1;
        if (s < 0 || s >= numFactions) return 20;
        if (i == home(s)) return 25;
        int typeCap = (i == Grove || i == Ford) ? 10 : (i == CrownHub ? 20 : 15);
        int motherLv = t[home(s)].owner == s ? t[home(s)].level : 15;
        return std::clamp(std::min(typeCap, std::max(5, motherLv - 5)), 5, typeCap);
    }

    int upgradeCost(int i) const {
        int lv = t[i].level;
        int base = lv < 10 ? 85 : lv < 15 ? 130 : lv < 20 ? 190 : 260;
        if (t[i].owner == 0 && bonus == 3) base = std::max(55, base - 25);
        return base;
    }

    float upgradeDuration(int i) const {
        int lv = t[i].level;
        return (lv < 10 ? 18.f : lv < 15 ? 24.f : lv < 20 ? 30.f : 38.f) * tempo;
    }

    void stampExploration(float x, float y, float r) {
        for (auto &s : exploredStamps) {
            if (range(s.x - x, s.y - y) < 55.f && s.r >= r - 15.f) return;
        }
        if (exploredStamps.size() < 260) exploredStamps.push_back({x, y, r});
    }

    void updateExploration() {
        for (int i = 0; i < N; ++i) {
            if (activeCity[i] && t[i].owner == 0) {
                float r = (i == Pass ? 760.f : isMother(i) ? 500.f : 420.f) + (bonus == 1 ? 150.f : 0.f);
                stampExploration(city[i].x, city[i].y, r);
            }
        }
        for (auto &u : units) {
            if (u.side == 0 && u.hp > 0) {
                float r = (u.k == 8 ? 520.f : 330.f) + (bonus == 1 ? 140.f : 0.f);
                stampExploration(u.x(), u.y(), r);
            }
        }
    }

    void spawnStageWilds() {
        wilds.clear();
        int sp = tutorial ? 0 : (1 + std::clamp(stage, 0, 8));
        const auto &wm = wildCatalog[sp];
        // Curated scenic off-road monster lairs across the continent (filtered to each stage's active map scale!)
        static constexpr Point lairs[] = {
            {620, 820}, {1135, 1145}, {650, 485}, {1270, 560},
            {1580, 995}, {1930, 430}, {1990, 745}, {2520, 765},
            {2560, 1125}, {2590, 390}
        };
        vector<Point> pool;
        for (auto &pt : lairs) {
            if (pt.x < mapMinX + 180.f || pt.x > mapMaxX - 180.f || pt.y < mapMinY + 90.f || pt.y > mapMaxY - 90.f) continue;
            // On compact early stages without CrownHub, keep wild lairs on the west bank or north pass!
            if (!activeCity[CrownHub] && !west(pt.x, pt.y) && pt.y > 680.f) continue;
            bool clear = true;
            for (int i = 0; i < N; ++i) if (activeCity[i] && range(pt.x - city[i].x, pt.y - city[i].y) < 175.f) { clear = false; break; }
            if (clear) pool.push_back(pt);
        }
        if (pool.empty()) pool.push_back({630.f, 830.f});
        static unsigned rng = 2463534242u;
        rng = rng * 1664525u + 1013904223u + unsigned(stage * 977 + (tutorial ? 13 : 53));
        int count = tutorial ? 1 : (stage <= 1 ? 2 : 3);
        count = std::min(count, int(pool.size()));
        for (int n = 0; n < count; ++n) {
            rng = rng * 1664525u + 1013904223u;
            int idx = tutorial ? 0 : int((rng >> 16) % pool.size());
            Point p = tutorial ? Point{620.f, 820.f} : pool[idx];
            pool.erase(pool.begin() + idx);
            WildCamp wc{};
            wc.id = 1000 + n + 1;
            wc.species = sp;
            wc.x = p.x; wc.y = p.y;
            wc.hp = wc.maxhp = wm.hp;
            wc.atk = wm.atk; wc.reach = wm.reach;
            wc.goldLoot = wm.gold; wc.crystalLoot = wm.crystal; wc.xpReward = wm.xp;
            wc.alive = true; wc.looted = false;
            wilds.push_back(wc);
        }
    }

    WildCamp *wildById(int id) {
        for (auto &w : wilds) if (w.id == id && w.alive) return &w;
        return nullptr;
    }

    void orderHunt(Unit &u, int wildId) {
        auto *w = wildById(wildId);
        if (!w) return;
        u.prey = 0; u.post = {}; u.posted = false; u.shift = false; u.mState = MinerIdle;
        marchToPoint(u, w->x, w->y, true);
        u.huntWild = wildId;
    }

    void dragFlagTo(Unit &u, float wx, float wy) {
        u.huntWild = 0; u.prey = 0; u.post = {}; u.posted = false; u.shift = false;
        if (u.k == minerKind) u.mState = MinerIdle;
        wx = std::clamp(wx, mapMinX + 65.f, mapMaxX - 65.f);
        wy = std::clamp(wy, mapMinY + 55.f, mapMaxY - 45.f);
        marchToPoint(u, wx, wy, true);
    }

    float expFog(float x, float y) const {
        float d = 9999.f;
        for (auto &s : exploredStamps) d = std::min(d, range(x - s.x, y - s.y) - s.r);
        return d;
    }

    bool isExplored(float x, float y) const { return expFog(x, y) <= 20.f; }

    Match(int level = 0, const Profile &p = {}, int npcCount = 0, bool isTutorial = false)
        : profile(p), stage(level), bonus(p.bonus(level)),
          numFactions(isTutorial ? 2 : std::clamp((npcCount <= 0 ? stageEnemyCount(level) : npcCount) + 1, 2, MAX_FACTIONS)),
          tutorial(isTutorial), compactMode(npcCount <= 0) {
        // Stage-scaled map sizing: Early stages are crisp & super-simple; Wonders appear only on rare landmark stages (3, 7, 9)!
        bool compact = compactMode;
        for (int i = 0; i < N; ++i) activeCity[i] = true;
        homeNode[0] = Keep; homeNode[1] = Spire; homeNode[2] = WolfKeep; homeNode[3] = StarKeep;
        mapMinX = 0.f; mapMaxX = WORLD_W; mapMinY = WORLD_TOP; mapMaxY = WORLD_BOT;
        if (tutorial) {
            for (int i = 0; i < N; ++i) activeCity[i] = false;
            for (int i : {Keep, WestMine, Grove}) activeCity[i] = true;
            homeNode[1] = Grove;
            mapMaxX = 1480.f; mapMinY = 388.f;
        } else if (compact && stage == 0) {
            // Stage 1 (青穗风车村): Ultra-clean 4-city west-bank map — zero river clutter, instant clarity!
            for (int i = 0; i < N; ++i) activeCity[i] = false;
            for (int i : {Keep, WestMine, Grove, Ford}) activeCity[i] = true;
            homeNode[1] = Ford;
            mapMaxX = 1580.f; mapMinY = 390.f;
        } else if (compact && stage == 1) {
            // Stage 2 (寒鸦岭雾林): Simple 5-city single-bridge crossing (introduces river bridge cleanly, no Wonder!)
            for (int i = 0; i < N; ++i) activeCity[i] = false;
            for (int i : {Keep, WestMine, Grove, Ford, Pass}) activeCity[i] = true;
            homeNode[1] = Pass;
            mapMaxX = 1960.f; mapMinY = 180.f;
        } else if (compact && stage == 2) {
            // Stage 3 (银叶谷渡口 ★ 首个奇观关): Clean 8-city valley with Ancient Wonder Temple & 2 factions!
            for (int i = 0; i < N; ++i) activeCity[i] = false;
            for (int i : {Keep, WestMine, Grove, Ford, WolfKeep, Pass, CrownHub, DuskFort}) activeCity[i] = true;
            homeNode[1] = DuskFort; homeNode[2] = WolfKeep;
            mapMaxX = 2660.f;
        } else if (compact && stage == 3) {
            // Stage 4 (深炉矿窟 · 无奇观): 9-city dwarven mining frontier (no Wonder)
            for (int i = 0; i < N; ++i) activeCity[i] = false;
            for (int i : {Keep, WestMine, Grove, Ford, WolfKeep, JadeMine, Pass, CopperMine, DuskFort}) activeCity[i] = true;
            homeNode[1] = DuskFort; homeNode[2] = WolfKeep;
            mapMaxX = 2660.f;
        } else if (compact && stage == 4) {
            // Stage 5 (焦铁黑塔 · 无奇观): 13-city 4-way war without Wonder
            activeCity[CrownHub] = false;
        } else if (compact && stage == 5) {
            // Stage 6 (听雨谷霜角堡 · 无奇观): 10-city rainy crossing defense without Wonder
            for (int i : {CrownHub, StarKeep, PoplarFort, StarMine}) activeCity[i] = false;
        } else if (compact && stage == 7) {
            // Stage 8 (烬渊黑门 · 无奇观): 13-city Black Gate siege without Wonder
            activeCity[CrownHub] = false;
        }

        for(int i=0;i<spanCount;i++)bridges[i].locate(i);
        if(!tutorial && stage==1 && !compact)bridges[1].intact=false;
        if(!tutorial && stage==2)bridges[3].intact=false;
        int playerStartGold = tutorial ? 220 : 155;
        for (int s = 0; s < MAX_FACTIONS; ++s) {
            cash[s] = (s == 0) ? playerStartGold : (tutorial ? 40 : (140 + (stage >= 6 && numFactions == 2 ? 40 : 0)));
            crystal[s] = (tutorial && s == 0) ? 3 : 0;
            income[s] = debit[s] = serial[s] = 0;
            think[s] = tutorial ? 99999.f : (1.5f + s * 0.60f);
        }
        auto initCity = [&](int id, int owner, int lv) {
            Town &c = t[id];
            c = Town{};
            c.owner = owner;
            c.level = lv;
            c.origLevel = lv;
            c.wall = lv > 0 ? maximum(id) : 0;
            c.gate = lv > 0 ? inner(id) : 0;
            c.repair = owner >= 0 ? 1.f : 0.f;
        };

        // Initialize all active neutral sub-cities first, then apply faction Mother Cities cleanly!
        for (int i = 0; i < N; ++i) initCity(i, -1, city[i].kind == GoldMine ? 0 : 5);
        int enemyMotherLv = std::min(25, 10 + (stage / 2) * 5);
        if (stage >= 6 && numFactions == 2) enemyMotherLv = 25;
        initCity(Keep, 0, 10);
        if (!tutorial) {
            initCity(homeNode[1], 1, enemyMotherLv);
            if (numFactions >= 3) initCity(homeNode[2], 2, enemyMotherLv);
            if (numFactions >= 4) initCity(homeNode[3], 3, enemyMotherLv);
            if (activeCity[Pass] && !isMother(Pass)) initCity(Pass, numFactions >= 3 ? (stage % 2 == 1 ? 2 : 1) : (stage >= 1 ? 1 : -1), stage >= 4 ? 15 : 10);
            if (activeCity[CrownHub] && !isMother(CrownHub)) initCity(CrownHub, stage >= 2 ? 1 : -1, stage <= 1 ? 10 : 20);
            if (activeCity[DuskFort] && !isMother(DuskFort)) initCity(DuskFort, 1, 10 + (stage >= 5 ? 5 : 0));
            if (activeCity[PoplarFort] && !isMother(PoplarFort)) initCity(PoplarFort, numFactions >= 4 ? 3 : -1, numFactions >= 4 ? 10 : 5);
        }

        // Finite Depletable Gold Mine Outposts
        for (int m : {WestMine, JadeMine, CopperMine, StarMine}) {
            initCity(m, -1, 0);
            t[m].oreMax = t[m].oreLeft = (m == WestMine || m == JadeMine) ? 480 : 580;
        }

        // Start with translucent cloud war fog + spawn this stage's unique random wild monsters & treasure chests!
        exploredStamps.reserve(128);
        updateExploration();
        spawnStageWilds();

        units.reserve(48);
        if (tutorial) {
            t[Grove].owner = 1;
            t[Grove].level = 5;
            t[Grove].origLevel = 5;
            t[Grove].wall = 150.f;
            t[Grove].gate = 0.f;
            t[Grove].repair = 1.f;
            stampExploration(city[WestMine].x, city[WestMine].y, 380.f);
            stampExploration(city[Grove].x, city[Grove].y, 440.f);
            for (auto &w : wilds) stampExploration(w.x, w.y, 260.f);
            spawn(1, 0, Grove);
            if (!units.empty()) {
                auto &orc = units.back();
                for (size_t mi = 0; mi < orc.men.size(); ++mi) {
                    if (mi >= 6) orc.men[mi].hp = 0.f;
                    else { orc.men[mi].maxhp *= 0.45f; orc.men[mi].hp = orc.men[mi].maxhp; }
                }
                syncSquadHp(orc);
            }
            logEvent("新手试炼开始：跟着绯纱学采矿、拉小旗、打野怪拿宝箱，轻松踏平北边敌营吧！");
        } else {
            string introLog = "【" + string(wildCatalog[1 + std::clamp(stage, 0, 8)].name) + "】正在荒野镇守秘宝！拉动小队旗帜讨伐野怪可快速练级夺宝！";
            logEvent(introLog);
        }
    }

#include "operations.inc"
    bool open(int a,int b)const{
        int i=bridgeIndex(a,b);
        return routeExists(a,b) && (i<0||bridges[i].intact);
    }
    bool routeExists(int a, int b) const {
        if (a < 0 || b < 0 || a >= N || b >= N || !activeCity[a] || !activeCity[b]) return false;
        if (a > b) std::swap(a, b);
        if (stage == 4 && a == Pass && b == CrownHub) return false;
        if (stage == 5 && a == Pass && b == DuskFort) return false;
        if (stage == 7 && a == CrownHub && b == DuskFort) return false;
        return true;
    }

    float scale(int s, int k) const {
        if (k == minerKind) return 1.f;
        if (k == dragonKind) return 1.f + 0.08f * stage;
        float base = s ? (0.86f + 0.032f * stage) : 1.f;
        if (s >= 0 && s < numFactions) {
            base *= (1.f + 0.15f * countAnnex(s, CannonFoundry));
            base *= 1.f+.15f*labs[s].level[k];
            if (dragonBlessing[s]) base *= 1.20f;
        }
        return base;
    }

    float hpScale(int s, int k) const {
        if (k == minerKind) return 1.f;
        if (k == dragonKind) return 1.f + 0.12f * stage;
        float base = s ? (0.86f + 0.032f * stage) : 1.f;
        if (s >= 0 && s < numFactions) {
            base *= (1.f + 0.14f * countAnnex(s, WaterMill));
            if (dragonBlessing[s]) base *= 1.20f;
        }
        return base;
    }

    float moveBonus(int s) const {
        if (s < 0 || s >= numFactions) return 1.f;
        return (1.f + (!s && profile.has(1) ? 0.18f : 0.f) + 0.12f * countAnnex(s, Stables));
    }

    int strength(const Unit &u) const { return u.livingCount(); }

    float efficiency(const Unit &u) const {
        return 0.56f + 0.44f * strength(u) / std::max(1, ranks(u.k));
    }

    float maximum(int i) const {
        if (tutorial && i == Grove && t[i].owner == 1) return 150.f;
        if (city[i].kind == GoldMine) return 160.f + (t[i].tower() ? 110.f : t[i].bastion() ? 190.f : 0.f);
        int lv = std::max(0, t[i].level);
        if (lv == 0) return 0.f;
        // Rebalanced wall HP so undefended/early towns break briskly instead of stalling!
        float base = isMother(i)
            ? (520.f + lv * 28.f + (i == Keep && bonus == 2 ? 220.f : 0.f))
            : (140.f + lv * 18.f);
        if (t[i].bastion()) base *= 1.65f;
        else if (t[i].tower()) base += 95.f;
        else if (t[i].works == CrystalTower) base *= 0.62f;
        if (t[i].owner >= 0 && t[i].owner < numFactions) {
            base *= (1.f + 0.18f * countAnnex(t[i].owner, Quarry));
        }
        return base;
    }

    float inner(int i) const {
        if (city[i].kind == GoldMine) return 0.f;
        int lv = std::max(0, t[i].level);
        if (lv == 0) return 0.f;
        float base = isMother(i) ? (240.f + lv * 14.f) : (lv >= 10 ? (70.f + lv * 7.f) : 0.f);
        if (t[i].bastion()) base *= 1.50f;
        else if (t[i].works == CrystalTower) base *= 0.55f;
        return base;
    }

    float condition(int i) const {
        float denom = inner(i) + maximum(i);
        return denom > 1.f ? (t[i].gate + t[i].wall) / denom : 0.f;
    }

    float defenseReduction(int i) const {
        if (i < 0 || i >= N || city[i].kind == GoldMine || t[i].level < 5 || t[i].rebuilding) return 0.f;
        float red = (t[i].wall > 0) ? (0.16f + std::min(0.16f, t[i].level * 0.008f)) : 0.08f;
        if (t[i].bastion()) red += 0.12f;
        else if (t[i].works == CrystalTower) red -= 0.12f;
        if (t[i].upgrading) red *= 0.45f;
        return std::clamp(red, 0.04f, 0.46f);
    }

    bool defendingUnit(const Unit &u) const {
        return !u.freeMove && u.road < 0 && !u.posted && t[u.at].owner == u.side && city[u.at].kind != GoldMine && t[u.at].level >= 5 && !t[u.at].rebuilding;
    }

    // Garrisoned units station neatly INSIDE their castle walls (no messy troop pile sprawling outside!)
    // Represented visually by Stackable Circular Blue Liquid Medallions!
    // Automatically emerges onto battlements when firing outward (u.fighting) or under siege (besiegers > 0)!
    bool isGarrisoned(const Unit &u) const {
        if (u.side >= numFactions || u.k == dragonKind || u.freeMove) return false;
        if (u.road >= 0 || u.posted || u.fighting || u.at != u.goal) return false;
        if (t[u.at].owner != u.side || city[u.at].kind == GoldMine || t[u.at].level < 5 || t[u.at].rebuilding) return false;
        if (t[u.at].besiegers > 0) return false;
        if (u.k == minerKind && (u.mState == MinerDigging || u.mState == MinerCartHome)) return false;
        return true;
    }

    #include "walls.inc"
    bool storm(const Unit &u) const {
        return u.k!=dragonKind && !u.freeMove && u.road < 0 && !u.posted && t[u.at].owner != u.side && (t[u.at].wall > 0 || t[u.at].gate > 0);
    }

    float health(const Unit &u) const { return squad[std::clamp(u.k, 0, wonderKind)].hp * hpScale(u.side, u.k) * Unit::vetHpMult(u.vetRank); }

    // Award Combat Experience to surviving veteran squads -> promote Recruit -> 老兵 -> 精锐 -> 黄金士兵!
    void grantExp(Unit &u, int amount) {
        if (u.k == minerKind || u.k == dragonKind || u.k == keeper || u.livingCount() == 0) return;
        u.exp += amount;
        int newRank = (u.exp >= 190) ? 3 : (u.exp >= 100) ? 2 : (u.exp >= 40) ? 1 : 0;
        if (newRank > u.vetRank) {
            float oldMult = Unit::vetHpMult(u.vetRank);
            u.vetRank = newRank;
            float ratio = Unit::vetHpMult(newRank) / std::max(0.1f, oldMult);
            for (auto &m : u.men) {
                m.maxhp *= ratio;
                if (m.alive()) m.hp = std::min(m.maxhp, m.hp * ratio + m.maxhp * 0.12f);
            }
            syncSquadHp(u);
            if (u.side == 0 || visible(u.x(), u.y())) {
                fx(Claim, u.x(), u.y(), 54.f);
                if (u.side == 0) {
                    cueAt("achievement_ding", u.x(), u.y(), 0.9f);
                    logEvent("【百战晋升】" + string(troop[u.k].name) + " 击杀积累晋升为【" + Unit::vetTitle(newRank) + "】！");
                }
            }
        }
    }

    void fx(Fx type, float x, float y, float radius) {
        if (effects.size() < 96) effects.push_back({type, x, y, radius, 0, 0.56f});
    }

    void cueAt(const string &name, float x, float y, float gain = 1.f) {
        if (cues.size() < 28) cues.push_back({name, x, y, gain});
        if (sounds.size() < 16) sounds.push_back(name);
    }

    void cue(const string &name) { cueAt(name, city[Keep].x, city[Keep].y, 1.f); }

    void popGold(float x, float y, int amount, int side, bool isCrystal = false) {
        if (pops.size() < 36) pops.push_back({x, y, 0, amount, side, isCrystal});
    }

    void logEvent(const string &s) {
        worldLog.push_front(s);
        while (worldLog.size() > 4) worldLog.pop_back();
        event = s;
        ttl = 4.2f;
    }

    void tell(string s) { event = s; ttl = 3.5f; }

    int price(Works kind = Turret, int s = 0) const {
        int base = (kind == Turret ? 80 : kind == Bastion ? 95 : 90);
        return std::max(45, base - (!s && bonus == 3 ? 25 : 0));
    }

    bool barracks(int i, int s = 0) const {
        if (i < 0 || i >= N || city[i].kind == GoldMine) return false;
        if (t[i].owner != s || t[i].level < 5 || t[i].disputed) return false;
        return i == home(s) || linked(i, s);
    }

    int nextCamp(int first, int s = 0) const {
        for (int k = 1; k <= N; ++k) if (barracks((first + k) % N, s)) return (first + k) % N;
        return home(s);
    }

    bool pay(int s, int cost) {
        if (s < 0 || s >= MAX_FACTIONS || cash[s] < cost) return false;
        cash[s] -= cost;
        debit[s] += cost;
        return true;
    }

    bool build(int i, int s = 0, Works kind = Turret) {
        if (i < 0 || i >= N || kind == Bare || kind > CrystalTower || !safe(i, s) || !linked(i, s) ||
            (city[i].kind != GoldMine && t[i].level < 5) || t[i].works == kind || !pay(s, price(kind, s)))
            return false;
        float oldRatio = condition(i);
        t[i].works = kind;
        t[i].crystalTimer = 0.f;
        t[i].wall = std::min(maximum(i), std::max(t[i].wall, maximum(i) * std::max(0.75f, oldRatio)));
        t[i].gate = std::min(inner(i), std::max(t[i].gate, inner(i) * std::max(0.75f, oldRatio)));
        cueAt("hammer_build", city[i].x, city[i].y, 0.9f);
        return true;
    }

    bool startUpgrade(int i, int s = 0) {
        if (i < 0 || i >= N || city[i].kind == GoldMine) return false;
        if (!safe(i, s) || !linked(i, s) || t[i].level < 5 || t[i].upgrading) return false;
        int capLv = maxAllowedLevel(i, s);
        if (t[i].level >= capLv) return false;
        int cost = upgradeCost(i);
        if (!pay(s, cost)) return false;
        t[i].upgrading = true;
        t[i].upgradeProg = 0;
        t[i].upgradeTotal = upgradeDuration(i);
        if (s == 0) tell(string(city[i].name) + " 开始扩建至 " + tier(std::min(capLv, t[i].level + 5)));
        cueAt("hammer_build", city[i].x, city[i].y, 0.95f);
        return true;
    }

    float trainDuration(int c, int k) const {
        float base = trainingTime(k,squad[std::clamp(k, 0, wonderKind)].trainSec,t[c].owner==0 && profile.has(3)) * tempo;
        int owner = t[c].owner;
        if (owner >= 0 && owner < numFactions) {
            base *= std::max(0.60f, 1.f - 0.12f * countAnnex(owner, Stables));
        }
        float lvFactor = 1.f - std::min(0.22f, (t[c].level / 5) * 0.04f);
        if (tutorial && owner == 0) return std::max(0.95f, base * lvFactor * 0.38f);
        return std::max(1.6f, base * lvFactor);
    }

    int size(int s) const {
        int n = 0;
        for (auto &u : units) n += (u.side == s && u.livingCount() > 0);
        return n;
    }

    int queuedCount(int s) const {
        int n = 0;
        for (int i = 0; i < N; ++i) if (t[i].owner == s) n += int(t[i].queue.size());
        return n;
    }

    int minerCount(int s) const {
        int n = 0;
        for (auto &u : units) n += (u.side == s && u.livingCount() > 0 && u.k == minerKind);
        for (int i = 0; i < N; ++i)
            if (t[i].owner == s)
                for (auto &q : t[i].queue) n += (q.kind == minerKind);
        return n;
    }

    // Authentic Squad Capacity: Mother City starts at 4, each captured sub-city adds +1,
    // high Mother City tiers add +1/+2, and Poultry Farms/Pastures add +2 each!
    int cap(int s) const {
        if (s < 0 || s >= numFactions) return 4;
        int motherLv = (t[home(s)].owner == s) ? t[home(s)].level : 0;
        int lvBonus = (motherLv >= 25 ? 2 : motherLv >= 20 ? 1 : 0);
        int poultryBonus = 2 * countAnnex(s, PoultryFarm);
        return std::min(18, 4 + ownedSubCities(s) + lvBonus + poultryBonus);
    }

    // A faction with no miners can pay the balance from its next deliveries.
    int trainingPrice(int k, int s=0) const {
        return k==minerKind && !minerCount(s) ? std::min(cash[s],unitCost(k)) : unitCost(k);
    }
    bool enqueue(int c, int k, int s = 0) {
        if(k<0 || k>wonderKind || k==dragonKind || k==keeper)return false;
        if (!barracks(c, s) || t[c].queue.size() >= 5) return false;
        if (size(s) + queuedCount(s) >= cap(s)) return false;
        if (k == siegeCartKind && !canProduceSiegeCart(c, s)) return false;
        int cost = trainingPrice(k, s);
        if (!pay(s, cost)) return false;
        t[c].queue.push_back({k, 0.f, trainDuration(c, k),cost});
        if (s == 0) cueAt("step_left", city[c].x, city[c].y, 0.75f);
        return true;
    }

    bool cancelQueue(int c, int index, int s = 0) {
        if (c < 0 || c >= N || t[c].owner != s || index < 0 || index >= int(t[c].queue.size())) return false;
        int refund = t[c].queue[index].paid;
        t[c].queue.erase(t[c].queue.begin() + index);
        cash[s] += refund;
        debit[s] -= refund;
        return true;
    }

    bool canReclassMiner(const Unit &u, int s = 0) const {
        if (u.side != s || u.k != minerKind || u.livingCount() == 0) return false;
        if (u.shift || u.hasBag || u.freeMove || u.posted || u.goal != u.at || u.road >= 0 || u.fighting || u.at < 0 || u.at >= N) return false;
        return t[u.at].owner == s && city[u.at].kind != GoldMine && t[u.at].level >= 5 && !t[u.at].disputed;
    }

    // Re-train / promote a Miner squad garrisoned inside a friendly castle into ANY unlocked combat unit in-place!
    // Works even when squad cap is 100% full, settling the fair gold cost difference!
    bool reclassMiner(int unitId, int targetKind, int s = 0) {
        Unit *u = byId(unitId);
        if (!u || !canReclassMiner(*u, s)) return false;
        if (targetKind < 0 || targetKind > wonderKind || targetKind == minerKind || targetKind == dragonKind || targetKind == keeper) return false;
        if (targetKind == siegeCartKind && !canProduceSiegeCart(u->at, s)) return false;
        if (targetKind == wonderKind && !isWonderCity(u->at)) return false;
        if (!s && targetKind != siegeCartKind && targetKind != regionalSpecialKind(u->at, s)
            && std::find(profile.deck.begin(), profile.deck.end(), targetKind) == profile.deck.end()) return false;
        int cost = reclassCost(targetKind);
        if (!pay(s, cost)) return false;

        int c = u->at;
        int keepExp = u->exp;
        int keepKills = u->unitKills;
        u->k = targetKind;
        u->mState = MinerIdle;
        u->hasBag = false;
        u->cartGold = 0;
        u->mineNode = u->dropNode = -1;
        u->mineProg = 0.f;
        u->freeMove = u->freeHold = false;
        u->road = -1;
        u->goal = c;

        u->prey=0;u->post={};u->posted=false;
        float totalHp = squad[std::clamp(targetKind, 0, wonderKind)].hp * hpScale(s, targetKind) * Unit::vetHpMult(u->vetRank);
        u->hp = totalHp;
        int cnt = ranks(targetKind);
        float perHp = totalHp / std::max(1, cnt);
        int cols = formationWidth(cnt);
        int rows = (cnt + cols - 1) / cols;
        u->men.clear();
        u->men.reserve(cnt);
        for (int i = 0; i < cnt; ++i) {
            Man m{};
            m.idx = i;
            int col = i % cols, row = i / cols;
            m.x = city[c].x + (col - (std::min(cols,cnt-row*cols) - 1) * 0.5f) * 26.f;
            m.y = city[c].y + (row - (rows - 1) * 0.5f) * 20.f;
            m.hp = m.maxhp = perHp;
            m.cd = (i % 5) * 0.14f;
            m.aimX = u->aimX; m.aimY = u->aimY;
            u->men.push_back(m);
        }
        u->exp = keepExp;
        u->unitKills = keepKills;
        fx(Claim, city[c].x, city[c].y, 64.f);
        if (s == 0) {
            cueAt("achievement_ding", city[c].x, city[c].y, 0.9f);
            logEvent("【矿兵转职】" + string(city[c].name) + " 矿兵结算 " + to_string(cost) + " 金，已转职为【" + troop[targetKind].name + "】！");
        }
        return true;
    }

    void spawn(int s, int k, int c) {
        Unit u{};
        u.id = nextId++;
        u.side = s;
        u.k = k;
        u.at = u.goal = c;
        u.road = -1;
        float totalHp = squad[std::clamp(k, 0, wonderKind)].hp * hpScale(s, k);
        u.hp = totalHp;
        u.aimX = (s == 1 || s == 3) ? -1.f : 1.f;
        u.aimY = (s == 1 || s == 2) ? 0.5f : -0.5f;

        int cnt = ranks(k);
        float perHp = totalHp / cnt;
        int cols = formationWidth(cnt);
        int rows = (cnt + cols - 1) / cols;
        u.men.reserve(cnt);
        for (int i = 0; i < cnt; ++i) {
            Man m{};
            m.idx = i;
            int col = i % cols, row = i / cols;
            m.x = city[c].x + (col - (std::min(cols,cnt-row*cols) - 1) * 0.5f) * 26.f;
            m.y = city[c].y + (s < MAX_FACTIONS && t[c].owner == s ? 0.f : 42.f) + (row - (rows - 1) * 0.5f) * 20.f;
            m.hp = m.maxhp = perHp;
            m.cd = (i % 5) * 0.14f;
            m.aimX = u.aimX; m.aimY = u.aimY;
            u.men.push_back(m);
        }
        units.push_back(std::move(u));
    }

    void spawnFireDragon() {
        if (dragonSpawned) return;
        dragonSpawned = true;
        // The neutral dragon always guards the central temple.
        dragonLair = CrownHub;
        spawn(4, dragonKind, dragonLair);
        units.back().men.front().y=city[CrownHub].y; // Side 4 = Independent Neutral Ancient Fire Dragon BOSS!
        logEvent("【巨龙降临】远古炽焰火龙盘踞 " + string(city[dragonLair].name) + "！击杀可获【龙魂祝福】与全军大幅晋升！");
        fx(Fire, city[dragonLair].x, city[dragonLair].y - 30.f, 160.f);
        cueAt("dragon_breath", city[dragonLair].x, city[dragonLair].y, 1.3f);
    }

    Unit *byId(int id) {
        for (auto &u : units) if (u.id == id && u.livingCount() > 0) return &u;
        return nullptr;
    }

    bool safe(int i, int s) const { return t[i].owner == s && !t[i].disputed; }

    bool blocked(int a, int b, int s) const {
        for (auto &u : units) if (u.posted && u.side != s && u.livingCount() > 0 && u.post.on(a, b)) return true;
        return false;
    }

    bool linked(int c, int s) const {
        if (s < 0 || s >= numFactions) return false;
        bool found[N]{};
        int h = home(s);
        found[h] = (t[h].owner == s);
        for (int j = 0; j < N; ++j)
            for (auto [a, b] : roads)
                if (open(a, b) && !blocked(a, b, s)) {
                    if (found[a] && safe(b, s)) found[b] = true;
                    if (found[b] && safe(a, s)) found[a] = true;
                }
        return found[c];
    }

    bool flank(int i) const {
        int s = t[i].owner;
        if (s < 0) return false;
        for (auto [a, b] : roads)
            if ((a == i || b == i) && open(a, b) && !blocked(a, b, s) && safe(a == i ? b : a, s)) return true;
        return false;
    }

    float fog(float x, float y, int s = 0) const {
        float d = 9999.f;
        for (int i = 0; i < N; ++i)
            if (activeCity[i] && t[i].owner == s) {
                float r = (i == Pass ? 760.f : isMother(i) ? 500.f : 420.f);
                d = std::min(d, range(x - city[i].x, y - city[i].y) - r);
            }
        for (auto &u : units)
            if (u.side == s && u.livingCount() > 0) {
                float r = (u.k == 8 ? 520.f : 330.f);
                d = std::min(d, range(x - u.x(), y - u.y()) - r);
            }
        if (tutorial && s == 0) {
            d = std::min(d, range(x - city[WestMine].x, y - city[WestMine].y) - 260.f);
            d = std::min(d, range(x - city[Grove].x, y - city[Grove].y) - 320.f);
            for (auto &w : wilds) d = std::min(d, range(x - w.x, y - w.y) - 220.f);
        }
        return d - (!s && bonus == 1 ? 150.f : 0.f);
    }

    bool visible(float x, float y, int s = 0) const { return fog(x, y, s) <= 0; }

    // Crystal-Powered Magic System: Spells cost Magic Crystals harvested from Crystal Towers (魔法水晶塔), NOT free cooldowns!
    bool cast(int k, float x, float y) {
        if (k < 0 || k >= 6 || cool[k] > 0 || !visible(x, y)) return false;
        int cost = spellCrystalCost[k];
        if (crystal[0] < cost) {
            tell("魔法水晶不足（需 " + to_string(cost) + " 水晶）！请占领据点改建【魔法水晶塔】产水晶！");
            return false;
        }
        if (k == 5) {
            int best = -1;
            float r = 190.f;
            for (int i = 0; i < N; ++i) {
                float d = range(x - city[i].x, y - city[i].y);
                if (d < r && t[i].owner == 0) { r = d; best = i; }
            }
            if (best < 0 || size(0) + queuedCount(0) >= cap(0)) return false;
            spawn(0, 0, best);
        }
        crystal[0] -= cost;
        for (auto &u : units) {
            for (auto &m : u.men) {
                if (!m.alive() || range(x - m.x, y - m.y) >= 195.f) continue;
                if (u.side == 0) {
                    if (k == 1) m.hp = std::min(m.maxhp, m.hp + m.maxhp * 0.55f);
                    if (k == 3) u.buff = 8.f;
                } else if (k == 0 || k == 2 || k == 4) {
                    float dmg = (k == 0 ? 125.f : k == 2 ? 54.f : 210.f) / std::max(1, ranks(u.k)) * 1.35f;
                    hitMan(u, m, dmg, k == 2 ? 3.2f : k == 4 ? 1.4f : 0.f, 0);
                }
            }
            syncSquadHp(u);
        }
        constexpr Fx type[] = {Meteor, Heal, Frost, Haste, Shock, Claim};
        fx(type[k], x, y, 195.f);
        cueAt(k == 1 ? "holy_heal" : k == 2 ? "frost_cast" : k == 0 ? "fire_burn" : k == 4 ? "thunder_strike" : "crystal_chime", x, y, 1.15f);
        cool[k] = 3.5f * tempo; // Brief cast lock; primary resource gate is Magic Crystals!
        return true;
    }

    int hop(int src, int dst, int side) const {
        float d[N];
        std::fill_n(d, N, 1.e7f);
        d[dst] = 0;
        int via[N];
        std::fill_n(via, N, -1);
        for (int j = 0; j < N; ++j)
            for (auto [a, b] : roads)
                if (open(a, b))
                    for (int r = 0; r < 2; ++r) {
                        float penalty = (b == dst || t[b].owner == side || t[b].owner < 0) ? 0.f : 720.f;
                        float alt = d[b] + distance(a, b) + penalty;
                        if (alt < d[a]) { d[a] = alt; via[a] = b; }
                        std::swap(a, b);
                    }
        return via[src];
    }

    #include "workers.inc"
    void orderRaw(Unit &u, int dst) {
        u.huntWild = 0;
        if(u.shift){recallWorkers(u,dst);return;}
        u.post = {};
        u.posted = false;
        u.prey = 0;
        u.repath = 0;
        if (u.freeMove) {
            // A ground order can be redirected to a gate without teleporting to the nearest road.
            beginFreeMarch(u, city[dst].x, city[dst].y);
            u.goal = dst;
            return;
        }
        if (u.goal != dst && (u.fighting || (u.road < 0 && t[u.at].owner != u.side && dst != u.at))) u.escape = 1.6f;
        u.goal = dst;
        if (u.road >= 0 && open(u.at,u.road) && (dst == u.at || (dst != u.road && hop(u.at, dst, u.side) != u.road && u.walk < 0.5f))) {
            std::swap(u.at, u.road);
            u.walk = 1.f - u.walk;
        }
    }

    // Free-form RTS movement to ANY coordinate (including deep inside unexplored fog, inside forests, or bypassing enemy towns!)
    void marchToPoint(Unit &u, float wx, float wy, bool allowFree = false) {
        if (!allowFree && !u.freeMove && !u.shift && !trailUnit(u.k)) {
            auto post=nearestPost(wx,wy,1.e6f);
            if(post.valid())intercept(u,post);
            return;
        }
        beginFreeMarch(u, wx, wy);
    }

    // The destination has already been resolved. Never project it back onto
    // a road here: intercepting from open ground would recurse indefinitely.
    void beginFreeMarch(Unit &u, float wx, float wy) {
        u.huntWild = 0;
        if(u.shift){u.freeX=wx;u.freeY=wy;recallWorkers(u,-2);return;}
        u.crossing=-1;u.leg=0;
        wx = std::clamp(wx, mapMinX + 65.f, mapMaxX - 65.f);
        wy = std::clamp(wy, mapMinY + 55.f, mapMaxY - 45.f);
        // Gently push target onto lake shoreline if player clicked inside deep central lake
        if (inDeepWater(wx, wy)) {
            float dx = wx - centralLake.x, dy = wy - centralLake.y;
            float ang = atan2f(dy, dx);
            wx = centralLake.x + cosf(ang) * (centralLake.rx + 18.f);
            wy = centralLake.y + sinf(ang) * (centralLake.ry + 18.f);
        }
        if(fabsf(wx-riverX(wy))<68 && !nearBridge(wx,wy))wx=riverX(wy)+(west(wx,wy)?-77:77);
        float curX = u.x(), curY = u.y();
        u.freeMove = true;
        u.freeHold = false;
        u.freeX = wx;
        u.freeY = wy;
        u.freeAnchorX = curX;
        u.freeAnchorY = curY;
        u.road = -1;
        u.walk = 0.f;
        u.post = {};
        u.posted = false;
        u.prey = 0;
        u.repath = 0;
        u.escape = 1.5f;
        if (u.k == minerKind) { u.mState = MinerIdle; u.mineNode = -1; }
        u.aimX = wx - curX;
        u.aimY = wy - curY;
    }

    void order(Unit &u, int dst) {
        if(u.shift){if(dst!=u.mineNode||u.rendezvous>=0)recallWorkers(u,dst);return;}
        orderRaw(u, dst);
        if (u.k == minerKind) {
            if (city[dst].kind == GoldMine) {
                u.mineNode = dst;
                u.mState = u.hasBag ? MinerCartHome : MinerToMine;
                if (u.hasBag) {
                    u.dropNode = nearestDropCastle(u.at, u.side);
                    orderRaw(u, u.dropNode);
                }
            } else if (u.hasBag && t[dst].owner == u.side && city[dst].kind != GoldMine && t[dst].level >= 5) {
                u.dropNode = dst;
                u.mineNode = -1; // An explicit recall must keep the miner in town after unloading.
                u.mState = MinerCartHome;
            } else {
                u.mState = MinerIdle;
            }
        }
    }

    // Exploratory click into uncharted fog: pick the adjacent road node closest to the clicked direction!
    int exploreToward(const Unit &u, float wx, float wy) const {
        int cur = (u.road >= 0 && u.walk > 0.5f) ? u.road : u.at;
        float tx = wx - city[cur].x, ty = wy - city[cur].y;
        float tlen = range(tx, ty);
        if (tlen < 30.f) return -1;
        tx /= tlen; ty /= tlen;
        int best = -1;
        float bestDot = 0.20f;
        for (auto [a, b] : roads) {
            if (!open(a, b) || (a != cur && b != cur)) continue;
            int nb = (a == cur ? b : a);
            float dx = city[nb].x - city[cur].x, dy = city[nb].y - city[cur].y;
            float dl = std::max(1.f, range(dx, dy));
            float dot = (dx * tx + dy * ty) / dl;
            if (dot > bestDot) { bestDot = dot; best = nb; }
        }
        return best;
    }

    Post nearestPost(float x, float y, float maxGap = 58.f) const {
        Post found;
        for (auto [a, b] : roads)
            if (open(a, b)) {
                float minF=std::min(.22f,66.f/distance(a,b));
                for(int n=0;n<=36;n++){
                    Post test{a,b,std::lerp(minF,1-minF,float(n)/36)};
                    float gap=range(test.x()-x,test.y()-y);
                    if(gap<maxGap){found=test;maxGap=gap;}
                }
            }
        return found;
    }

    float marchCost(int src, int dst, int side) const {
        float d = 0;
        for (int j = 0; src != dst && j < N; ++j) {
            int k = hop(src, dst, side);
            if (k < 0) return 1.e7f;
            d += distance(src, k) + (t[k].owner == side ? 0.f : 260.f);
            src = k;
        }
        return d;
    }

    bool intercept(Unit &u, Post p) {
        if (!p.valid() || !open(p.a, p.b) || p.f <= 0 || p.f >= 1) return false;
        if (u.freeMove||u.shift) {beginFreeMarch(u,p.x(),p.y());return true;}
        if (u.road >= 0 && p.on(u.at, u.road)) {
            int to = p.from(u.at) < u.walk ? u.at : u.road;
            orderRaw(u, to);
        } else {
            int src = (u.road >= 0 && u.walk > 0.5f) ? u.road : u.at;
            float path = distance(p.a, p.b);
            float left = marchCost(src, p.a, u.side) + p.f * path;
            float right = marchCost(src, p.b, u.side) + (1.f - p.f) * path;
            int entry = left < right ? p.a : p.b;
            orderRaw(u, entry);
            if (u.road >= 0 && open(u.at,u.road) && u.road != src && hop(src, entry, u.side) != u.road) {
                std::swap(u.at, u.road);
                u.walk = 1.f - u.walk;
            }
        }
        u.post = p;
        return true;
    }

    bool pursue(Unit &u, const Unit &v) {
        if (v.side == u.side || v.livingCount() == 0 || !visible(v.x(), v.y(), u.side)) return false;
        if (v.freeMove || (u.freeMove && v.road >= 0)) marchToPoint(u, v.x(), v.y());
        else if (v.road < 0) orderRaw(u, v.at);
        else intercept(u, {v.at, v.road, std::clamp(v.walk, 0.02f, 0.98f)});
        u.prey = v.id;
        u.repath = 0.4f;
        u.escape = 0;
        return true;
    }

    void steer(int dx, int dy) {
        auto *u = byId(leader);
        if (!u) return;
        int src = u->at, dst = -1;
        float best = 0.25f;
        if (u->road >= 0) {
            auto &n = city[u->road], &c = city[u->at];
            order(*u, (n.x - c.x) * dx + (n.y - c.y) * dy > 0 ? u->road : u->at);
            return;
        }
        for (auto [a, b] : roads)
            if (open(a, b) && (a == src || b == src)) {
                int k = (a == src ? b : a);
                float dot = ((city[k].x - city[src].x) * dx + (city[k].y - city[src].y) * dy) / distance(src, k);
                if (dot > best) { best = dot; dst = k; }
            }
        if (dst >= 0) order(*u, dst);
    }

    int bag(int s) const {
        int amount = 34 + (!s && profile.has(4) ? 6 : 0) + (!s && bonus == 0 ? 4 : 0);
        for (int j = 0; j < N; ++j)
            if (city[j].kind == GoldMine && t[j].works == Smelter && safe(j, s) && linked(j, s)) amount += 7;
        return amount;
    }

    int nearestDropCastle(int from, int s) const {
        int best = home(s);
        float bd = 1e9f;
        for (int i = 0; i < N; ++i) {
            if (t[i].owner == s && city[i].kind != GoldMine && t[i].level >= 5) {
                float d = marchCost(from, i, s);
                if (d < bd) { bd = d; best = i; }
            }
        }
        return best;
    }

    int nearestMine(int from, int s) const {
        int best = -1;
        float bd = 1e9f;
        for (int m : {WestMine, JadeMine, CopperMine, StarMine}) {
            if (!activeCity[m] || t[m].depleted()) continue; // Skip inactive or exhausted gold mines!
            if (t[m].owner >= 0 && t[m].owner != s) continue;
            float d = marchCost(from, m, s) + (t[m].owner == s ? -120.f : 0.f);
            if (d < bd) { bd = d; best = m; }
        }
        return best;
    }

    void syncSquadHp(Unit &u) {
        float sum = 0.f;
        for (auto &m : u.men) if (m.alive()) sum += m.hp;
        u.hp = sum;
    }

    void hitMan(Unit &u, Man &m, float damage, float stun = 0, int attackerSide = -1) {
        if (!m.alive()) return;
        if (u.side == 0 && profile.has(2)) damage *= 0.85f;
        if (u.ward > 0 || u.guard || (u.id == leader && profile.has(5))) damage *= 0.52f;
        if (defendingUnit(u)){
            float cover=defenseReduction(u.at);
            if(troop[u.k].reach<=170)cover=std::min(cover,t[u.at].wall>0?.12f:.05f);
            damage*=1.f-cover;
        }
        m.hp -= damage;
        m.flash = 0.16f;
        u.flash = 0.12f;
        u.stun = std::max(u.stun, stun);
        if (m.hp <= 0.f) {
            m.hp = 0.f;
            m.deathAge = 0.01f;
            if (u.side != 0 && attackerSide == 0) ++kills;
            if (visible(m.x, m.y)) {
                fx(Death, m.x, m.y, 24.f);
                cueAt("unit_fall", m.x, m.y, 0.55f);
            }
        }
    }

    // Legacy squad-level hit (distributes damage to frontmost living individual!)
    void hit(Unit &u, float damage, float stun = 0, int attackerSide = -1) {
        for (auto &m : u.men) {
            if (m.alive()) {
                hitMan(u, m, damage, stun, attackerSide);
                break;
            }
        }
        syncSquadHp(u);
    }

    void rewardDefenseKill(int defenderSide, int cityId, float x, float y) {
        if (defenderSide < 0 || defenderSide >= numFactions) return;
        int bounty = 20 + std::min(16, t[cityId].level / 2);
        cash[defenderSide] += bounty;
        income[defenderSide] += bounty;
        if (defenderSide == 0 || visible(x, y)) {
            popGold(x, y - 36, bounty, defenderSide);
            if (defenderSide == 0) {
                tell(string(city[cityId].name) + " 守城歼敌！获守城赏金 +" + to_string(bounty) + " 金");
                cueAt("loot_drop", x, y, 0.85f);
            }
        }
        for (auto &w : units) if (w.side == defenderSide && !w.freeMove && w.road < 0 && w.at == cityId && w.livingCount() > 0) w.buff = std::max(w.buff, 4.f);
    }

    void individualStrike(Unit &u, Man &m, Unit &v, Man &em) {
        int k = u.k;
        bool ranged = troop[k].reach > 170;
        bool special = (u.skill <= 0 && k != minerKind);
        if (special) u.skill = 5.2f;

        // Individual Soldier Accuracy Scaling (新兵弓手会有可见偏射，随着参战与击杀升级，命中精度/血量/战力同步跃升!)
        float acc = (k == dragonKind || k == siegeCartKind) ? 0.96f : Man::accuracy(k, m.rank);
        unsigned h = unsigned(u.id * 977 + m.idx * 131 + em.idx * 37 + int(clock * 60.f) * 17);
        h ^= (h >> 13); h *= 1274126177u; h ^= (h >> 16);
        float roll = float(h & 0xFFFFu) / 65535.f;
        bool hitLanded = roll <= acc;
        if (m.lastOpponent != v.id) { ++m.encounters; m.lastOpponent = v.id; }
        ++m.attacks;
        m.hits += hitLanded;

        float defSpeed = defendingUnit(u) ? 1.04f : 1.0f;
        float baseCd = (u.buff > 0 ? 0.92f : 1.38f) / (defSpeed * (!u.side && profile.has(3) ? 1.18f : 1.f));
        m.cd = baseCd * (0.86f + 0.28f * ((m.idx * 37 + int(clock * 13)) % 10) * 0.1f);
        m.swing = 0.42f;
        m.aimX = em.x - m.x;
        m.aimY = em.y - m.y;
        u.swing = 0.36f;
        u.target = v.id;

        if (!hitLanded) {
            // Visible Off-Target Shot / Glancing Miss (rookies gradually learn through combat experience!)
            m.exp += 2;
            if (ranged && projectiles.size() < 90 && (visible(m.x, m.y) || visible(em.x, em.y))) {
                float sx = ((h & 1) ? 1.f : -1.f) * (24.f + float((h >> 3) % 22));
                float sy = ((h & 2) ? 1.f : -1.f) * (14.f + float((h >> 6) % 16));
                projectiles.push_back({m.x, m.y - 22.f, em.x + sx, em.y - 6.f + sy, 0.f, 0.40f, u.side, false, true});
                if (k == 2 || k == 9) cueAt("arrow_loose", m.x, m.y, 0.48f);
            }
            return;
        }

        float perManAtk = squad[std::clamp(k, 0, wonderKind)].atk * scale(u.side, k) * Unit::vetAtkMult(u.vetRank) * Man::statMult(m.rank) / std::max(1, ranks(k)) * 1.22f;
        if (u.side == 0 && bonus == 4 && !ranged) perManAtk *= 1.15f;
        if (u.id == leader && profile.has(5)) perManAtk *= 1.85f;
        if (ranged && inForest(em.x, em.y)) perManAtk *= 0.70f; // Forest canopy gives -30% ranged arrow cover!
        if (ranged && (v.k == 1 || v.k == 5 || v.k == wonderKind) && k != 9 && k != 13) perManAtk *= 0.45f;
        if ((k == 3 && (v.k == 1 || v.k == 14 || v.k == wonderKind)) || (k == 8 && troop[v.k].reach > 170) || (k == 10 && m.hp < m.maxhp * 0.5f)) perManAtk *= 1.62f;
        if (k == 6 && special) perManAtk *= 1.55f;
        if (k == 13 && special) perManAtk *= 1.38f;
        if (v.k == minerKind && k != minerKind) perManAtk *= 1.18f;

        if (special) {
            for (auto &w : units) {
                if (w.livingCount() == 0) continue;
                if (w.side == u.side && range(w.x() - m.x, w.y() - m.y) < 190.f) {
                    if (k == 4) { for (auto &am : w.men) if (am.alive()) am.hp = std::min(am.maxhp, am.hp + am.maxhp * 0.25f); syncSquadHp(w); }
                    if (k == 11) w.buff = 4.5f;
                    if (k == 14 || k == wonderKind) w.ward = 4.5f;
                }
                if (w.side != u.side && range(w.x() - em.x, w.y() - em.y) < 105.f) {
                    if (k == 12 || k == keeper || k == 5) w.stun = (k == 12 ? 2.0f : 1.0f);
                    if (k == 7 || k == 15 || k == 10 || k == 6 || k == wonderKind) {
                        for (auto &om : w.men) if (om.alive() && &om != &em && range(om.x - em.x, om.y - em.y) < 58.f)
                            hitMan(w, om, perManAtk * 0.65f, 0, u.side);
                        syncSquadHp(w);
                    }
                }
            }
        }

        bool manAliveBefore = em.alive();
        bool squadAliveBefore = v.livingCount() > 0;
        hitMan(v, em, perManAtk, (special && k == 9) ? 0.85f : 0.f, u.side);
        syncSquadHp(v);
        // Individual battle XP & personal promotion (each soldier levels their own accuracy, HP & damage!)
        m.exp += 4;
        if (manAliveBefore && !em.alive()) {
            m.kills++;
            m.exp += 16;
            u.unitKills++;
            grantExp(u, (v.k == dragonKind || v.k == keeper) ? 80 : 14);
        }
        int newManRank = (m.kills >= 9 || m.exp >= 120) ? 3 : (m.kills >= 5 || m.exp >= 65) ? 2 : (m.kills >= 2 || m.exp >= 28) ? 1 : 0;
        if (newManRank > m.rank && k != minerKind && k != dragonKind) {
            float ratio = Man::statMult(newManRank) / std::max(0.1f, Man::statMult(m.rank));
            m.rank = newManRank;
            m.maxhp *= ratio;
            m.hp = std::min(m.maxhp, m.hp * ratio + m.maxhp * 0.14f);
            syncSquadHp(u);
        }

        if (squadAliveBefore && v.livingCount() == 0) {
            grantExp(u, 22);
            if (v.k == dragonKind && u.side >= 0 && u.side < numFactions) {
                // Slaying the Neutral Fire Dragon BOSS grants HUGE 3rd-party rewards:
                // 1) Permanent Dragon Soul Blessing (+20% All-Army Atk & HP)
                // 2) Instant Massive Veteran Promotion (+120 XP) to all surviving troops!
                // 3) +160 Gold & +4 Magic Crystals!
                dragonBlessing[u.side] = true;
                cash[u.side] += 160;
                income[u.side] += 160;
                crystal[u.side] = std::min(crystalCap(u.side), crystal[u.side] + 4);
                for (auto &ally : units) {
                    if (ally.side == u.side && ally.livingCount() > 0) grantExp(ally, 120);
                }
                if (u.side == 0 || visible(em.x, em.y)) {
                    popGold(em.x - 24, em.y - 44, 160, u.side, false);
                    popGold(em.x + 28, em.y - 60, 4, u.side, true);
                    logEvent("【屠龙赐福】" + string(stageFactionName(stage, u.side)) + " 斩杀炽焰火龙！全军获【龙魂祝福 +20% 攻血】并大幅晋升！");
                    cueAt("victory_fanfare", em.x, em.y, 1.0f);
                }
            } else if (defendingUnit(u)) {
                rewardDefenseKill(u.side, u.at, em.x, em.y);
            }
        }

        // Fire Dragon BOSS & Siege Engine AoE fire splash!
        if (k == dragonKind || k == siegeCartKind) {
            fx(Fire, em.x, em.y - 14.f, k == dragonKind ? 88.f : 52.f);
            for (auto &w : units) {
                if (w.side == u.side || w.livingCount() == 0) continue;
                for (auto &om : w.men) if (om.alive() && &om != &em && (k!=dragonKind||range(om.x-city[CrownHub].x,om.y-city[CrownHub].y)<=205) && range(om.x - em.x, om.y - em.y) < (k == dragonKind ? 82.f : 56.f))
                    hitMan(w, om, perManAtk * (k == dragonKind ? 0.55f : 0.45f), 0.f, u.side);
                syncSquadHp(w);
            }
            if (k == dragonKind) cueAt("dragon_breath", m.x, m.y, 0.95f);
        }

        if ((ranged || k == siegeCartKind || k == dragonKind) && projectiles.size() < 90 && (visible(m.x, m.y) || visible(em.x, em.y))) {
            projectiles.push_back({m.x, m.y - 22.f, em.x, em.y - 16.f, 0.f, 0.38f, u.side, k == 15 || k == 7 || k == dragonKind || k == siegeCartKind, false});
        }
        if (visible(em.x, em.y) || visible(m.x, m.y)) {
            float mx = (m.x + em.x) * 0.5f, my = (m.y + em.y) * 0.5f - 18.f;
            if (!ranged) fx((v.k == 1 || defendingUnit(v)) ? Parry : Spark, mx, my, 18.f);
            else if (special) fx(k == 12 ? Frost : Fire, em.x, em.y - 16, 40.f);
            if (k == 2 || k == 9) cueAt(((m.idx + int(clock * 10)) % 2 == 0) ? "bow_draw" : "arrow_loose", m.x, m.y, 0.62f);
            else if (k == 13 || k == 15) cueAt("rifle_shot", m.x, m.y, 0.72f);
            else if (k == 7) cueAt("void_bolt", em.x, em.y, 0.72f);
            else if (k == 12) cueAt("frost_cast", em.x, em.y, 0.68f);
            else if (k == 5 || k == keeper) cueAt("heavy_slam", em.x, em.y, 0.78f);
            else if (k == minerKind) cueAt("pickaxe_mine", em.x, em.y, 0.60f);
            else if (v.k == 1 || v.k == 14 || v.k == wonderKind || defendingUnit(v)) cueAt("shield_parry", mx, my, 0.72f);
            else cueAt(((m.idx + em.idx + int(clock * 7)) % 3 != 0) ? "steel_clang" : "sword_slash", mx, my, 0.72f);
            playMoeHitVoice(k, mx, my);
        }
    }

    void runAI(int s) {
        if (!factionAlive(s)) return;
        // Difficulty Gradient Behavioral Tuning (0=休闲, 1=标准, 2=困难, 3=炼狱 — adjusts AI pace, garrison preference & expansion cap!)
        int diff = std::clamp(profile.difficulty, 0, 3);
        engineerAI(s);
        int myHome = home(s);
        int force[N]{}, threat[N]{};
        for (auto &u : units) {
            if (u.livingCount() == 0) continue;
            if (u.side == s) force[u.goal]++;
            else if (visible(u.x(),u.y(),s)) {
                if (!u.freeMove) ++threat[u.road < 0 ? u.at : u.road];
                else for(int j=0;j<N;++j) if(range(city[j].x-u.x(),city[j].y-u.y())<310.f) ++threat[j];
            }
        }

        int aiSquadBudget = (diff == 0) ? std::min(cap(s), 3 + stage / 4)
                          : (diff == 1) ? std::min(cap(s), 5 + stage / 2)
                          : cap(s);
        int desiredMiners = (diff == 0) ? 1 : 2;

        if (size(s) + queuedCount(s) < aiSquadBudget) {
            if (minerCount(s) < desiredMiners && nearestMine(myHome,s)>=0 && cash[s] >= trainingPrice(minerKind,s) && t[myHome].queue.size() < 2) {
                enqueue(myHome, minerKind, s);
            } else {
                static constexpr int redWave[8]    = {0, 1, 2, 9, 5, 3, 1, 15};
                static constexpr int greenWave[8]  = {8, 0, 2, 6, 10, 3, 1, 5};
                static constexpr int violetWave[8] = {1, 2, 4, 12, 7, 14, 13, 5};
                const int *roster = (s == 1) ? redWave : (s == 2) ? greenWave : violetWave;
                int pool = std::min(8, 3 + stage);
                int kind = roster[serial[s] % pool];
                int src = myHome;
                if (!threat[myHome]) {
                    float bestDist = -1.f;
                    for (int i = 0; i < N; ++i) {
                        if (barracks(i, s) && t[i].queue.size() < 2) {
                            float d = distance(myHome, i);
                            if (d > bestDist) { bestDist = d; src = i; }
                        }
                    }
                }
                if (t[src].queue.size() < 2 && enqueue(src, kind, s)) ++serial[s];
            }
        }

        // Dispatch idle NPC miners to nearest gold mine outpost (do NOT pull them off active Lv.0 ruin reconstruction!)
        for (auto &u : units) {
            if (u.side == s && u.k == minerKind && u.mState == MinerIdle && u.road < 0 && !u.fighting) {
                if (t[u.at].owner < 0 && t[u.at].level == 0 && t[u.at].rebuilding && t[u.at].claim == s) continue;
                int m = nearestMine(u.at, s);
                if (compactMode && stage == 0 && m == WestMine && clock < 85.f) continue;
                if (m >= 0) order(u, m);
            }
        }

        int upCashMin = (diff == 0) ? 290 : (diff == 1) ? 225 : 175;
        if (cash[s] > upCashMin) {
            for (int i = 0; i < N; ++i) {
                if (t[i].owner == s && city[i].kind != GoldMine && t[i].level >= 5 && t[i].level < maxAllowedLevel(i, s) && !t[i].upgrading) {
                    if (cash[s] >= upgradeCost(i) + 60 && startUpgrade(i, s)) break;
                }
            }
        }
        int bldCashMin = (diff == 0) ? 260 : (diff == 1) ? 195 : 155;
        if (cash[s] > bldCashMin) {
            for (int i = 0; i < N; ++i) {
                if (safe(i, s) && linked(i, s) && t[i].works == Bare && (city[i].kind == GoldMine || t[i].level >= 5)) {
                    Works w = (city[i].kind == GoldMine) ? Turret : (i == CrownHub || i == Pass) ? Bastion : (i == Ford ? CrystalTower : Turret);
                    if (build(i, s, w)) break;
                }
            }
        }

        // Easy/Normal AI keeps more defensive garrisons in owned towns instead of hyper-APM rushing every tick!
        int homeKeepGuard = (diff == 0) ? 2 : (diff == 1) ? 2 : 1;
        int maxOwnedFocus = (diff == 0) ? 3 : (diff == 1) ? 5 : 14;
        bool holdTerritory = (diff <= 1 && ownedCities(s) >= maxOwnedFocus && !threat[myHome]);

        int bestTarget = -1;
        float bestScore = -1e9f;
        if (threat[myHome] && force[myHome] < threat[myHome] + 1) {
            bestTarget = myHome;
        } else {
            for (int i = 0; i < N; ++i) {
                if (!activeCity[i] || i == myHome) continue;
                float dist = marchCost(myHome, i, s);
                if (dist > 1e6f) continue;
                float score = 1400.f - dist * 0.45f;
                if (t[i].owner == s) {
                    if (threat[i] && force[i] <= threat[i]) score += 900.f;
                    else if (holdTerritory && force[i] == 0) score += 260.f; // Garrison owned sub-cities calmly
                    else continue;
                } else if (holdTerritory) {
                    continue;
                } else if (t[i].owner < 0) {
                    if (city[i].kind == GoldMine) score += 620.f;
                    else if (t[i].level == 0) score += 580.f;
                    else score += 500.f;
                } else {
                    if (i == CrownHub || i == Pass) score += 480.f;
                    else if (city[i].kind == GoldMine) score += 460.f;
                    else if (isMother(i)) score += (size(s) >= (diff == 0 ? 6 : 5) ? 360.f : -350.f);
                    else score += 380.f;
                    if (t[i].owner > 0 && clock < 130.f) score += 160.f;
                }
                if(t[i].owner!=s){
                    if(compactMode && stage==0 && i==WestMine && clock<85.f)score-=1200.f;
                    if(s==1 && (city[i].kind==GoldMine || i==DuskFort))score+=125;
                    if(s==2 && (i==Pass || city[i].kind==GoldMine))score+=230;
                    if(s==3 && (i==CrownHub || i==StarMine))score+=275;
                }
                score -= force[i] * 260.f;
                if (score > bestScore) { bestScore = score; bestTarget = i; }
            }
        }
        if (bestTarget < 0) return;

        for (auto &u : units) {
            if (u.side != s || u.k == minerKind || u.road >= 0 || u.fighting || u.livingCount() == 0 || u.goal != u.at) continue;
            if (t[u.at].owner < 0 && t[u.at].claim == s && t[u.at].rebuilding) continue;
            if (threat[u.at] && force[u.at] <= threat[u.at]) continue;
            if (u.hp < health(u) * 0.50f || u.at == bestTarget) continue;
            if (u.at == myHome && force[myHome] <= homeKeepGuard && size(s) <= homeKeepGuard + 1) continue;
            order(u, bestTarget);
            break;
        }
    }

    // Independent individual-level simulation: organic road clashes, personal separation,
    // mine-tunnel digging & mine-cart pushing!
    void simulateIndividuals(float dt, const Keys &keys) {
        // Count how many allies are targeting each enemy individual to prevent blobbing
        for (auto &u : units) {
            u.fighting = false;
            bool ranged = troop[u.k].reach > 170;
            // Rebalanced Ranged & Garrison Archery:
            // Shortened global ranged reach, removed crazy 330px sniper floor, and restricted wall defenders to road/siege targets ONLY!
            bool garrisonRanged=mounted(u);
            bool gateGuard=u.defending&&u.at==u.goal&&!ranged;
            float rangeMult = garrisonRanged ? (t[u.at].wall > 0 ? 1.10f : 1.0f) : 1.0f;
            float weaponReach = ranged ? (troop[u.k].reach * 0.56f + (!u.side && bonus == 5 ? 34.f : 0.f)) * rangeMult
                                       : (u.k == 3 || u.k == wonderKind ? 54.f : 36.f);
            float engageSense = (u.k == dragonKind) ? 212.f : (garrisonRanged ? weaponReach + 12.f : (ranged ? std::max(185.f, weaponReach + 28.f) : 195.f));
            float moveSpd = squad[std::clamp(u.k, 0, wonderKind)].pace * 1.18f * moveBonus(u.side) * Unit::vetSpdMult(u.vetRank);
            if(u.k==dragonKind)weaponReach=210.f; // One approach radius for the stationary guardian.
            if (u.shift) moveSpd *= 1.12f; // heavier loaded gold minecart!

            // Macro road orientation for formation column when marching
            float ax = u.anchorX(), ay = u.anchorY();
            float fwdX = u.aimX, fwdY = u.aimY;
            float fl = range(fwdX, fwdY);
            if (fl > 0.1f) { fwdX /= fl; fwdY /= fl; } else { fwdX = 1.f; fwdY = 0.f; }
            float rightX = -fwdY, rightY = fwdX;

            int cnt = int(u.men.size());
            bool onBridge=(u.road>=0||u.freeMove)&&nearBridge(ax,ay);
            int cols = onBridge?std::min(2,cnt):formationWidth(cnt);
            int rows = (cnt + cols - 1) / cols;

            for (int mi = 0; mi < cnt; ++mi) {
                Man &m = u.men[mi];
                if (!m.alive()) { m.deathAge += dt; continue; }
                m.cd -= dt;
                m.swing -= dt;
                m.flash -= dt;
                m.inTunnel = false;
                if (u.stun > 0) continue;

                // 1. Search for closest living enemy individual (prefer spreading across enemy line!)
                // For Fire Dragon BOSS: prioritize locked aggro attacker (e.g. archers shooting from afar!) so it NEVER stands passively!
                Unit *bestU = nullptr;
                Man *bestM = nullptr;
                float bestScore = engageSense;

                if (!bestM && u.escape <= 0) {
                    for (auto &e : units) {
                        if (e.side == u.side || e.livingCount() == 0) continue;
                        if (!e.shift && range(e.x() - m.x, e.y() - m.y) > engageSense + 150.f) continue;
                        for (auto &em : e.men) {
                            if (!em.alive()) continue;
                            if(!ranged&&mounted(e))continue;
                            if(garrisonRanged){
                                // Wall archers can ONLY shoot enemies advancing along a connected road or directly attacking this city!
                                bool onConnectedRoad = (!e.freeMove && e.road >= 0 && (e.at == u.at || e.road == u.at));
                                bool atThisCity = (!e.freeMove && e.road < 0 && e.at == u.at);
                                if (!onConnectedRoad && !atThisCity) continue;
                            }
                            if(gateGuard&&range(em.x-city[u.at].x,em.y-city[u.at].y)>frontage(u.at)+47)continue;
                            if(u.k==dragonKind && range(em.x-city[CrownHub].x,em.y-city[CrownHub].y)>205)continue;
                            if(e.k==dragonKind && range(m.x-city[CrownHub].x,m.y-city[CrownHub].y)>205)continue;
                            if(!ranged && west(m.x,m.y)!=west(em.x,em.y) && !nearBridge(m.x,m.y))continue;
                            float d = range(em.x - m.x, em.y - m.y);
                            // Forest Stealth: enemy squads hidden inside Whispering Forest can only be spotted close-up unless firing!
                            if (inForest(em.x, em.y) && !e.fighting && d > 165.f) continue;
                            float spreadBias = ((mi * 13 + em.idx * 7) % 5) * 4.5f;
                            if (d + spreadBias < bestScore) {
                                bestScore = d + spreadBias;
                                bestU = &e;
                                bestM = &em;
                            }
                        }
                    }
                }

                // Check nearby or hunted Wild Monster Lair if no enemy soldier is engaged!
                WildCamp *bestWild = nullptr;
                if (!bestM && !garrisonRanged && !gateGuard && u.escape <= 0 && u.k != dragonKind) {
                    float wSense = (u.huntWild > 0) ? 260.f : std::min(155.f, engageSense);
                    for (auto &wc : wilds) {
                        if (!wc.alive) continue;
                        if (u.huntWild > 0 && u.huntWild != wc.id) continue;
                        float d = range(wc.x - m.x, wc.y - m.y);
                        if (d < wSense) { wSense = d; bestWild = &wc; }
                    }
                }

                if(bestM||bestWild||!storm(u))m.atWall=false;
                float goalX = ax, goalY = ay;
                if (u.shift && (m.load || !bestM || u.rendezvous>=0)) {
                    workerStep(u,m,dt,goalX,goalY);
                    if(m.legTo>=0||m.stop!=u.mineNode){m.aimX=goalX-m.x;m.aimY=goalY-m.y;}
                } else if (bestWild) {
                    u.fighting = true;
                    float dx = bestWild->x - m.x, dy = bestWild->y - m.y;
                    float dist = std::max(1.f, range(dx, dy));
                    m.aimX = dx; m.aimY = dy;
                    float wReach = ranged ? weaponReach : std::max(weaponReach, 64.f);
                    if (dist <= wReach) {
                        goalX = m.x; goalY = m.y;
                        if (m.cd <= 0 && !u.guard && bestWild->alive) {
                            m.cd = (u.buff > 0 ? 0.90f : 1.30f);
                            m.swing = 0.40f;
                            u.swing = 0.35f;
                            ++m.attacks; ++m.hits; m.exp += 4;
                            float dmg = squad[std::clamp(u.k, 0, wonderKind)].atk * scale(u.side, u.k) * Unit::vetAtkMult(u.vetRank) * Man::statMult(m.rank) / std::max(1, ranks(u.k)) * 2.35f;
                            bestWild->hp -= dmg;
                            bestWild->flash = 0.16f;
                            bestWild->aggroUnit = u.id;
                            if (ranged && projectiles.size() < 90)
                                projectiles.push_back({m.x, m.y - 22.f, bestWild->x, bestWild->y - 18.f, 0.f, 0.34f, u.side, false, false});
                            if (visible(bestWild->x, bestWild->y)) {
                                fx(Spark, bestWild->x, bestWild->y - 16.f, 18.f);
                                cueAt(ranged ? "arrow_loose" : "sword_slash", bestWild->x, bestWild->y, 0.65f);
                                if (!profile.moeDlc || bestWild->challenged)
                                    playMoeHitVoice(u.k, bestWild->x, bestWild->y);
                            }
                            if (bestWild->hp <= 0.f) {
                                bestWild->hp = 0.f;
                                bestWild->alive = false;
                                bestWild->looted = true;
                                bestWild->deathAge = 0.01f;
                                u.huntWild = 0;
                                if (u.side >= 0 && u.side < numFactions) {
                                    cash[u.side] += bestWild->goldLoot;
                                    income[u.side] += bestWild->goldLoot;
                                    crystal[u.side] = std::min(std::max(crystalCap(u.side), crystal[u.side] + bestWild->crystalLoot), 24);
                                    grantExp(u, bestWild->xpReward);
                                    for (auto &allyMan : u.men) if (allyMan.alive()) {
                                        allyMan.exp += 32;
                                        if (allyMan.kills < 20) allyMan.kills += 1;
                                        int nr = (allyMan.kills >= 9 || allyMan.exp >= 120) ? 3 : (allyMan.kills >= 5 || allyMan.exp >= 65) ? 2 : (allyMan.kills >= 2 || allyMan.exp >= 28) ? 1 : 0;
                                        if (nr > allyMan.rank && u.k != minerKind) {
                                            float r = Man::statMult(nr) / std::max(0.1f, Man::statMult(allyMan.rank));
                                            allyMan.rank = nr; allyMan.maxhp *= r; allyMan.hp = std::min(allyMan.maxhp, allyMan.hp * r + allyMan.maxhp * 0.20f);
                                        }
                                    }
                                    syncSquadHp(u);
                                    if (u.side == 0 || visible(bestWild->x, bestWild->y)) {
                                        popGold(bestWild->x - 22, bestWild->y - 36, bestWild->goldLoot, u.side, false);
                                        popGold(bestWild->x + 26, bestWild->y - 54, bestWild->crystalLoot, u.side, true);
                                        fx(Claim, bestWild->x, bestWild->y - 12.f, 72.f);
                                        cueAt("loot_drop", bestWild->x, bestWild->y, 1.0f);
                                        cueAt("achievement_ding", bestWild->x, bestWild->y, 0.8f);
                                        logEvent("斩杀【" + string(wildCatalog[bestWild->species].name) + "】！开启宝箱获 +" + to_string(bestWild->goldLoot) + "金 +" + to_string(bestWild->crystalLoot) + "晶，小队大幅升级！");
                                    }
                                }
                            }
                        }
                    } else {
                        goalX = bestWild->x - (dx / dist) * (wReach * 0.80f);
                        goalY = bestWild->y - (dy / dist) * (wReach * 0.80f);
                    }
                } else if (bestU && bestM) {
                    u.fighting = true;
                    float dx = bestM->x - m.x, dy = bestM->y - m.y;
                    float dist = std::max(1.f, range(dx, dy));
                    m.aimX = dx; m.aimY = dy;
                    if (u.k==dragonKind) {
                        goalX=city[CrownHub].x;goalY=city[CrownHub].y;
                        if(dist<=weaponReach && m.cd<=0)individualStrike(u,m,*bestU,*bestM);
                    } else if (garrisonRanged) {
                        auto slot=wallSlot(u,mi);goalX=slot.x;goalY=slot.y;
                        if (dist <= weaponReach && m.cd <= 0 && !u.guard && bestM->alive()) {
                            individualStrike(u, m, *bestU, *bestM);
                        }
                    } else if(gateGuard){
                        auto &q=city[u.at];
                        goalX=std::clamp(bestM->x,q.x-frontage(u.at),q.x+frontage(u.at));
                        goalY=std::clamp(bestM->y-18,q.y-7,q.y+22);
                        if(dist<=weaponReach+6 && !u.guard&&m.cd<=0)individualStrike(u,m,*bestU,*bestM);
                    } else if (dist <= weaponReach) {
                        // In weapon range! Stand ground and duel / loose arrows!
                        goalX = m.x; goalY = m.y;
                        if (u.id == leader && keys.strike && !u.guard && smite <= 0) {
                            hitMan(*bestU, *bestM, 62.f, 0.35f, u.side);
                            syncSquadHp(*bestU);
                            m.swing = 0.42f;
                            smite = 4.5f * tempo;
                            fx(Shock, bestM->x, bestM->y, 55.f);
                            cueAt("heavy_slam", bestM->x, bestM->y, 1.0f);
                        }
                        if (m.cd <= 0 && !u.guard && bestM->alive()) {
                            individualStrike(u, m, *bestU, *bestM);
                        }
                    } else {
                        // Charge directly toward THIS enemy individual on the road!
                        goalX = bestM->x - (dx / dist) * (weaponReach * 0.82f);
                        goalY = bestM->y - (dy / dist) * (weaponReach * 0.82f);
                    }

                } else if (storm(u)) {
                    beginBlow(u,m,goalX,goalY);
                } else if (!u.freeMove && u.road < 0 && !u.posted && t[u.at].owner < 0 && t[u.at].level == 0 && t[u.at].rebuilding && t[u.at].claim == u.side) {
                    // Rebuilding Lv.0 sub-city ruin: surround scaffolding and swing mason hammers (Miners swing much faster!)
                    auto &cq = city[u.at];
                    float rad = 74.f;
                    float ang = 0.25f + (float(mi) / std::max(1, cnt - 1)) * 2.65f;
                    goalX = cq.x + cosf(ang) * rad;
                    goalY = cq.y + 8.f + sinf(ang) * (rad * 0.58f);
                    m.aimX = cq.x - m.x;
                    m.aimY = (cq.y - 24.f) - m.y;
                    if (range(goalX - m.x, goalY - m.y) < 22.f && m.cd <= 0) {
                        m.swing = 0.40f;
                        m.cd = (u.k == minerKind) ? (0.58f + (mi % 3) * 0.12f) : (1.18f + (mi % 3) * 0.18f);
                        if (visible(m.x, m.y) && mi % 2 == 0) {
                            fx(Spark, std::lerp(m.x, cq.x, 0.5f), std::lerp(m.y, cq.y - 18.f, 0.5f), 12.f);
                        }
                    }
                } else if (garrisonRanged){
                    auto slot=wallSlot(u,mi);goalX=slot.x;goalY=slot.y;
                    m.aimX=0;m.aimY=1;
                } else if (u.defending && t[u.at].besiegers > 0) {
                    // Garrisoned defenders line the castle front battlements facing outward!
                    auto &cq = city[u.at];
                    float spread = (mi - (cnt - 1) * 0.5f) * 18.f;
                    goalX = cq.x + spread;
                    goalY = cq.y + 24.f + (mi % 2) * 12.f;
                    m.aimX = 0.f; m.aimY = 1.f;
                } else if (isGarrisoned(u)) {
                    // Garrisoned cleanly INSIDE the castle walls (no messy crowd sprawling around the outside!)
                    goalX = city[u.at].x + ((mi % 4) - 1.5f) * 10.f;
                    goalY = city[u.at].y - 10.f + (mi / 4) * 8.f;
                    m.aimX = 0.f; m.aimY = 1.f;
                } else {
                    // Organized marching column along road tangent
                    int col = mi % cols, row = mi / cols;
                    float localFwd = ((rows - 1) * 0.5f - row) * 26.f;
                    float localSide = (col - (std::min(cols,cnt-row*cols) - 1) * 0.5f) * 24.f;
                    goalX = ax + fwdX * localFwd + rightX * localSide;
                    goalY = ay + fwdY * localFwd + rightY * localSide;
                    m.aimX = fwdX; m.aimY = fwdY;
                }

                // Smooth steering toward individual goal
                float gx = goalX - m.x, gy = goalY - m.y;
                float gd = range(gx, gy);
                float desVx = 0.f, desVy = 0.f;
                if (gd > 3.f) {
                    float spd = std::min(moveSpd * 1.45f, gd * 4.2f);
                    desVx = (gx / gd) * spd;
                    desVy = (gy / gd) * spd;
                    if (!bestM && !u.shift && u.mState != MinerDigging && !storm(u)) { m.aimX = gx; m.aimY = gy; }
                }
                m.vx = std::lerp(m.vx, desVx, std::min(1.f, dt * 8.f));
                m.vy = std::lerp(m.vy, desVy, std::min(1.f, dt * 8.f));
            }
        }

        // 2. Pairwise personal separation across ALL nearby living individuals (no clumping / no gluing!)
        for (size_t i = 0; i < units.size(); ++i) {
            for (size_t j = i; j < units.size(); ++j) {
                auto &ua = units[i], &ub = units[j];
                if (!ua.shift&&!ub.shift&&range(ua.anchorX() - ub.anchorX(), ua.anchorY() - ub.anchorY()) > 360.f && i != j) continue;
                for (size_t a = 0; a < ua.men.size(); ++a) {
                    Man &ma = ua.men[a];
                    if (!ma.alive() || ma.inTunnel) continue;
                    size_t bStart = (i == j) ? a + 1 : 0;
                    for (size_t b = bStart; b < ub.men.size(); ++b) {
                        Man &mb = ub.men[b];
                        if (!mb.alive() || mb.inTunnel) continue;
                        float dx = ma.x - mb.x, dy = ma.y - mb.y;
                        float minDist = (ua.side == ub.side) ? ((ua.shift||ub.shift)?13.f:20.f) : 23.f;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < minDist * minDist) {
                            float d = std::max(0.5f, std::sqrt(d2));
                            float push = (minDist - d) * 3.8f;
                            float nx = dx / d, ny = dy / d;
                            ma.vx += nx * push; ma.vy += ny * push;
                            mb.vx -= nx * push; mb.vy -= ny * push;
                        }
                    }
                }
            }
        }

        // 2.5 Simulate Wild Monsters retaliating against nearby hunters!
        for (auto &wc : wilds) {
            if (!wc.alive) { wc.deathAge += dt; continue; }
            wc.cd -= dt; wc.swing -= dt; wc.flash -= dt;
            Unit *tgtU = nullptr; Man *tgtM = nullptr;
            float bestD = wc.reach + 36.f;
            for (auto &u : units) {
                if (u.livingCount() == 0 || u.k == dragonKind) continue;
                for (auto &em : u.men) {
                    if (!em.alive()) continue;
                    float d = range(em.x - wc.x, em.y - wc.y);
                    if (d < bestD) { bestD = d; tgtU = &u; tgtM = &em; }
                }
            }
            if (tgtU && tgtM && wc.cd <= 0.f) {
                wc.face = (tgtM->x >= wc.x) ? 1.f : -1.f;
                wc.swing = 0.42f;
                wc.cd = 1.65f;
                hitMan(*tgtU, *tgtM, wc.atk, 0.f, -1);
                syncSquadHp(*tgtU);
                if (wc.reach > 70.f && projectiles.size() < 90)
                    projectiles.push_back({wc.x, wc.y - 24.f, tgtM->x, tgtM->y - 16.f, 0.f, 0.36f, 3, false, false});
                if (visible(wc.x, wc.y)) {
                    fx(Spark, tgtM->x, tgtM->y - 14.f, 18.f);
                    cueAt("heavy_slam", wc.x, wc.y, 0.60f);
                    if (profile.moeDlc && !wc.challenged && moeHitVoiceCd <= 0.f) {
                        cueAt("moe_wild_" + to_string(wc.species), wc.x, wc.y, 0.94f);
                        wc.challenged = true;
                        moeHitVoiceCd = 1.5f;
                    }
                }
            }
        }

        // 3. Integrate individual positions cleanly inside world bounds
        for (auto &u : units) {
            for (auto &m : u.men) {
                if (!m.alive()) continue;
                if(mounted(u)){
                    auto slot=wallSlot(u,m.idx);m.x=slot.x;m.y=slot.y;m.vx=m.vy=0;continue;
                }
                if(u.k==dragonKind){m.x=city[CrownHub].x;m.y=city[CrownHub].y;m.vx=m.vy=0;continue;}
                m.x = std::clamp(m.x + m.vx * dt, 40.f, WORLD_W - 40.f);
                m.y = std::clamp(m.y + m.vy * dt, WORLD_TOP + 40.f, WORLD_BOT - 25.f);
            }
            syncSquadHp(u);
        }
    }

    void tick(float dt, const Keys &keys = {}) {
        if (result) return;
        clock += dt;
        dt *= tempo;
        ttl -= dt;
        rally -= dt;
        smite -= dt;
        for (auto &f : effects) f.age += dt;
        std::erase_if(effects, [](auto &f) { return f.age >= f.life; });
        for (auto &pr : projectiles) {
            pr.age += dt;
            if (pr.missed && pr.age >= pr.dur && visible(pr.x1, pr.y1)) fx(Dust, pr.x1, pr.y1, 10.f);
        }
        std::erase_if(projectiles, [](auto &pr) { return pr.age >= pr.dur; });
        for (auto &p : pops) p.age += dt;
        std::erase_if(pops, [](auto &p) { return p.age >= 1.4f; });
        for (auto &v : cool) v = std::max(0.f, v - dt);

        // Update true exploration fog stamps periodically
        if ((exploreTimer -= dt) <= 0.f) {
            exploreTimer = 0.25f;
            updateExploration();
        }

        std::erase_if(strikes,[](auto &h){return h.delay<=0;});
        for(auto &h:strikes)h.delay-=dt;
        moeHitVoiceCd = std::max(0.f, moeHitVoiceCd - dt);
        for (auto &mb : moeBubbles) {
            mb.age += dt;
            if (auto *u = byId(mb.unitId)) { mb.x = u->x(); mb.y = u->y() - 62.f; }
        }
        std::erase_if(moeBubbles, [](const MoeBubble &b) { return b.age >= b.dur; });
        for(auto &c:t){c.hitTime=std::max(0.f,c.hitTime-dt);c.collapse=std::max(0.f,c.collapse-dt);}
        economy(dt);
        static constexpr float diffThinkMult[4] = {2.15f, 1.45f, 1.00f, 0.72f};
        float dMult = diffThinkMult[std::clamp(profile.difficulty, 0, 3)];
        if (!tutorial) {
            for (int s = 1; s < numFactions; ++s) {
                if ((think[s] -= dt) <= 0) {
                    think[s] = std::max(1.0f, (2.8f - 0.14f * stage + 0.25f * (s - 1)) * dMult);
                    runAI(s);
                }
            }
        }

        if (!tutorial && !boss && stage % 3 == 2 && clock >= 115.f && factionAlive(1)) {
            boss = true;
            int bh = homeNode[1];
            spawn(1, keeper, bh);
            logEvent(string(stageFactionName(stage, 1)) + " 派出【影灵督军】出城督战！");
            cueAt("dragon_breath", city[bh].x, city[bh].y, 1.1f);
        }

        // Ancient Fire Dragon BOSS guards the rare Ancient Wonder stages!
        if (hasWonder() && !dragonSpawned && stageHasDragon(stage) && clock >= (stage >= 6 ? 50.f : 85.f)) {
            spawnFireDragon();
        }
        // The dragon stays at the temple. Its combat targets are filtered by the sanctuary radius.
        // 1. Update squad flags & leader rally
        for (auto &u : units) {
            u.cd -= dt; u.swing -= dt; u.flash -= dt;
            u.animWork = std::max(0.f, u.animWork - dt * 2.f);
            u.skill -= dt; u.buff -= dt; u.ward -= dt; u.stun -= dt; u.escape -= dt;
            u.guard = (u.id == leader && keys.guard);
            u.defending = defendingUnit(u);
            if (u.livingCount() == 0 || u.stun > 0) continue;

            if (u.id == leader && keys.skill && rally <= 0) {
                for (auto &w : units) if (w.side == 0 && range(w.x() - u.x(), w.y() - u.y()) < 220.f) w.buff = 5.f;
                rally = 18.f * tempo;
                fx(Haste, u.x(), u.y(), 220.f);
                cueAt("horn_battle", u.x(), u.y(), 1.1f);
            }
            Unit *priority = u.prey ? byId(u.prey) : nullptr;
            if (!priority || (u.k != dragonKind && !visible(priority->x(), priority->y(), u.side))) { u.prey = 0; }
            else if (u.k != dragonKind && (u.repath -= dt) <= 0) { pursue(u, *priority); }
        }

        // 2. Simulate all individual soldiers (road duels, separation, mine digging, siege)
        simulateIndividuals(dt, keys);

        // 3. Advance macro squad road movement & Physical Miner Cart Cycle!
        for (auto &u : units) {
            if (u.livingCount() == 0 || u.stun > 0) continue;

            if(u.shift){updateShift(u);continue;}
            if(u.k==minerKind&&!u.freeMove&&u.road<0&&!u.posted&&!u.fighting&&u.goal==u.at&&
               city[u.at].kind==GoldMine&&safe(u.at,u.side)){
                if(!t[u.at].depleted())startShift(u);
                else u.mState=MinerIdle;
            }

            if (u.fighting && u.huntWild == 0 && u.escape <= 0) continue; // Engaged in road duel — halt macro walk until duel clears!
            if (u.posted) continue;

            // FREE-FORM ARBITRARY COORDINATE MARCH (drag anywhere into fog, forests, or bypassing enemy towns!)
            if (u.freeMove) {
                if (!u.freeHold) {
                    Point target;
                    if(!trailTarget(u,target))continue;
                    float dx=target.x-u.freeAnchorX,dy=target.y-u.freeAnchorY;
                    float dist = range(dx, dy);
                    if (u.crossing<0 && dist <= 16.f) {
                        u.freeAnchorX = u.freeX;
                        u.freeAnchorY = u.freeY;
                        // Smart Arrival: if landed directly on any town/mine/wonder, attach cleanly so miners mine & troops siege/rebuild!
                        int landedCity = -1;
                        float bestC = 30.f;
                        for (int ci = 0; ci < N; ++ci) {
                            if (!activeCity[ci]) continue;
                            float dc = range(u.freeX - city[ci].x, u.freeY - city[ci].y);
                            if (dc < bestC) { bestC = dc; landedCity = ci; }
                        }
                        if (landedCity >= 0) {
                            u.freeMove = u.freeHold = false;
                            u.at = u.goal = landedCity;
                            u.road = -1;
                            u.walk = 0.f;
                            if (u.k == minerKind && u.hasBag && t[landedCity].owner == u.side && city[landedCity].kind != GoldMine) {
                                u.dropNode = landedCity; u.mState = MinerCartHome;
                            } else if (u.k == minerKind && city[landedCity].kind == GoldMine) {
                                u.mineNode = landedCity;
                                u.mState = MinerToMine;
                            }
                        } else {
                            u.freeHold = true;
                        }
                    } else {
                        float vx = dx / dist, vy = dy / dist;
                        // Remove inward motion at the perimeter, keeping the chosen flank.
                        auto skirt=[&](float x,float y,float rx,float ry) {
                            float ox=(u.freeAnchorX-x)/rx, oy=(u.freeAnchorY-y)/ry;
                            float d=range(ox,oy);
                            if(d<.001f || d>1.42f || range((target.x-x)/rx,(target.y-y)/ry)<1.03f)return;
                            float nx=ox/rx,ny=oy/ry,nn=range(nx,ny);
                            nx/=nn;ny/=nn;
                            float inward=-(vx*nx+vy*ny);
                            if(inward<=0)return;
                            float side=(-ny*vx+nx*vy>=0)?1.f:-1.f;
                            float weight=std::clamp((1.42f-d)/.42f,0.f,1.f);
                            vx+=weight*inward*(nx-ny*side);
                            vy+=weight*inward*(ny+nx*side);
                        };
                        if(u.leg!=1)for(int ci=0;ci<N;++ci){
                            if(!activeCity[ci] || city[ci].kind==GoldMine || t[ci].owner==u.side)continue;
                            float r=t[ci].owner<0?118.f:170.f;
                            skirt(city[ci].x,city[ci].y,r,r*.87f);
                        }
                        if(u.crossing<0)skirt(centralLake.x,centralLake.y,centralLake.rx+30,centralLake.ry+32);
                        float vn = std::max(0.01f, range(vx, vy));
                        vx /= vn; vy /= vn;
                        u.aimX = vx; u.aimY = vy;
                        float spd = squad[std::clamp(u.k, 0, wonderKind)].pace * moveBonus(u.side) * Unit::vetSpdMult(u.vetRank) * (u.id == leader && keys.run ? 1.32f : 1.f);
                        if (u.k == minerKind && u.hasBag) spd *= 0.86f;
                        float pf = (u.leg == 1 || u.huntWild > 0) ? 1.f : (paceFactor(u.k) > 0.f ? paceFactor(u.k) : 0.96f);
                        float step = std::min(dist, dt * 0.96f * spd * pf);
                        u.freeAnchorX = std::clamp(u.freeAnchorX + vx * step, mapMinX + 55.f, mapMaxX - 55.f);
                        u.freeAnchorY = std::clamp(u.freeAnchorY + vy * step, mapMinY + 45.f, mapMaxY - 35.f);
                        if(!u.leg && !nearBridge(u.freeAnchorX,u.freeAnchorY)){
                            float river=riverX(u.freeAnchorY);
                            bool westSide=u.crossing>=0?u.fromWest:west(u.freeX,u.freeY);
                            u.freeAnchorX=westSide?std::min(u.freeAnchorX,river-67):std::max(u.freeAnchorX,river+67);
                        }
                    }
                }
                continue;
            }

            // Allow ALL units with escape or Scouts to bypass an intermediate town toward a deeper destination!
            bool slip = (u.goal != u.at && !isMother(u.at) && !u.prey && (u.k == 8 || u.escape > 0.f));
            if (slip && u.k == 8) for (auto &g : units) if (g.side != u.side && g.livingCount() > 0 && g.road < 0 && g.at == u.at) slip = false;

            if (u.road < 0 && u.at == u.goal && u.post.valid() && open(u.post.a,u.post.b) && (t[u.at].owner == u.side || slip || (t[u.at].owner<0 && t[u.at].wall<=0))) {
                u.goal = (u.at == u.post.a ? u.post.b : u.post.a);
                u.road = u.goal;
            }
            if (u.road < 0 && u.at != u.goal && (t[u.at].owner == u.side || t[u.at].owner < 0 || u.escape > 0 || slip)) {
                if (t[u.at].owner < 0 && (t[u.at].wall > 0 || t[u.at].gate > 0) && u.escape <= 0 && !slip) {
                    // Stay to breach neutral garrison wall
                } else {
                    u.road = hop(u.at, u.goal, u.side);
                }
            }
            if (u.road >= 0) {
                auto ahead=centerLine(u.at,u.road,std::min(1.f,u.walk+.03f));
                float dx=ahead.x-u.anchorX(),dy=ahead.y-u.anchorY();
                u.aimX = dx; u.aimY = dy;
                float spd = squad[std::clamp(u.k, 0, wonderKind)].pace * moveBonus(u.side) * Unit::vetSpdMult(u.vetRank) * (u.id == leader && keys.run ? 1.32f : 1.f);
                if (u.k == minerKind && u.hasBag) spd *= 0.86f;
                u.walk += dt * 0.92f * spd / std::max(1.f, distance(u.at, u.road));
                if (u.post.valid() && u.post.on(u.at, u.road) && u.walk >= u.post.from(u.at)) {
                    u.walk = u.post.from(u.at);
                    u.posted = true;
                    u.escape = 0;
                    if (u.side == 0 && !u.prey) {
                        cueAt("step_left", u.x(), u.y(), 0.7f);
                        tell("已设路障，在此拦截敌军与矿车补给");
                    }
                } else if (u.walk >= 1.f) {
                    u.at = u.road;
                    u.walk = 0;
                    u.road = -1;
                    u.escape = 0;
                }
            }
        }

        // Remove wiped squads
        for (auto &u : units) if (u.livingCount() == 0 && u.id == leader) leader = 0;
        std::erase_if(units, [](auto &u) { return u.livingCount() == 0; });

        // 4. Update all active cities (production queue, upgrades, fortress fire, siege, Lv.0->I 阶 rebuild)
        for (int i = 0; i < N; ++i) {
            if (!activeCity[i]) continue;
            Town &c = t[i];
            gun[i] -= dt;
            buildSfxCd[i] -= dt;

            if (c.owner >= 0 && !c.queue.empty() && barracks(i, c.owner)) {
                auto &job = c.queue.front();
                job.progress = std::min(job.total, job.progress + dt);
                if (job.progress >= job.total && size(c.owner) < cap(c.owner)) {
                    int producedKind = job.kind;
                    int ownerSide = c.owner;
                    if(producedKind==minerKind) minerWages[ownerSide]+=unitCost(minerKind)-job.paid;
                    c.queue.erase(c.queue.begin());
                    if (size(ownerSide) < cap(ownerSide)) {
                        spawn(ownerSide, producedKind, i);
                        if (ownerSide == 0) {
                            cueAt("step_right", city[i].x, city[i].y, 0.85f);
                            tell(string(city[i].name) + " 生产完成：" + troop[producedKind].name);
                        }
                    }
                }
            }

            // Magic Crystal Tower Production (魔法水晶塔 — low HP/def, yields Magic Crystals & expands Crystal Storage Cap!)
            if (c.works == CrystalTower && c.owner >= 0 && c.owner < numFactions && city[i].kind != GoldMine && !c.disputed && linked(i, c.owner)) {
                c.crystalTimer += dt;
                if (c.crystalTimer >= 4.4f) { // ~10.5 real sec per crystal
                    c.crystalTimer = 0.f;
                    if (crystal[c.owner] < crystalCap(c.owner)) {
                        crystal[c.owner]++;
                        if (c.owner == 0 || visible(city[i].x, city[i].y)) {
                            popGold(city[i].x, city[i].y - 76, 1, c.owner, true);
                            if (c.owner == 0) cueAt("crystal_chime", city[i].x, city[i].y, 0.78f);
                        }
                    }
                }
            }

            if (c.upgrading && c.owner >= 0) {
                if (c.disputed) {
                    // Active enemy disruption during castle upgrade sets back fragile construction!
                    c.upgradeProg = std::max(0.f, c.upgradeProg - dt * 0.25f);
                } else {
                    float upBoost = 1.f + 0.25f * countAnnex(c.owner, Quarry);
                    for (auto &u : units) {
                        if (u.side == c.owner && u.k == minerKind && u.road < 0 && !u.freeMove && u.at == i && u.livingCount() > 0) {
                            upBoost += 0.55f; break;
                        }
                    }
                    c.upgradeProg += dt * upBoost;
                    if (buildSfxCd[i] <= 0 && visible(city[i].x, city[i].y)) {
                        buildSfxCd[i] = 1.6f;
                        cueAt("hammer_build", city[i].x, city[i].y, 0.5f);
                    }
                    if (c.upgradeProg >= c.upgradeTotal) {
                        c.upgrading = false;
                        c.upgradeProg = 0;
                        int capLv = maxAllowedLevel(i, c.owner);
                        int nextLv = std::min(capLv, c.level + 5);
                        float oldMax = maximum(i), oldInner = inner(i);
                        c.level = nextLv;
                        c.wall += std::max(0.f, maximum(i) - oldMax);
                        c.gate += std::max(0.f, inner(i) - oldInner);
                        if (c.owner == 0 || visible(city[i].x, city[i].y)) {
                            fx(Claim, city[i].x, city[i].y, 85.f);
                            cueAt("bonfire_lit", city[i].x, city[i].y, 0.85f);
                            string slotNote = (c.level >= 10) ? ("（已解锁 " + to_string(unlockedAnnexSlots(i)) + " 个附属凹槽）") : "";
                            logEvent(string(stageFactionName(stage, c.owner)) + " 将 " + city[i].name + " 升级至 " + tier(c.level) + slotNote);
                        }
                    }
                }
            }

            int n[MAX_FACTIONS]{};
            float rate[MAX_FACTIONS]{};
            bool hasBld[MAX_FACTIONS]{};
            for (auto &u : units) {
                if (u.livingCount() == 0) continue;
                if (u.side < numFactions && !u.freeMove && u.road < 0 && !u.posted && u.at == i && (!u.shift || std::any_of(u.men.begin(),u.men.end(),[i](const Man &v){return v.alive()&&v.stop==i&&v.legTo<0;}))) {
                    n[u.side]++;

                    float bw = builderWeight(u.k);
                    rate[u.side] += bw;
                    if (bw >= 2.0f) hasBld[u.side] = true;
                }
                // Under-construction ruins have ZERO tower arrows! Rebalanced range & road-only targeting so castle towers aren't oppressive snipers!
                bool armed = (!c.rebuilding && city[i].kind != GoldMine && c.level >= 5) || (city[i].kind == GoldMine && c.tower());
                bool onRoadOrGate = (!u.freeMove && u.road >= 0 && (u.at == i || u.road == i)) || (!u.freeMove && u.road < 0 && u.at == i);
                if (u.k!=dragonKind && armed && onRoadOrGate && c.owner >= 0 && u.side != c.owner && gun[i] <= 0) {
                    float fRange = (i == Keep && bonus == 2) ? 205.f : (145.f + c.level * 1.8f + (c.tower() ? 48.f : 0.f));
                    if (range(u.x() - city[i].x, u.y() - city[i].y) < fRange) {
                        c.shot = u.id;
                        float garrisonBoost = 1.f + std::min(0.35f, c.defenderCount * 0.10f) + (c.tower() ? 0.25f : 0.f);
                        gun[i] = 1.95f / garrisonBoost;
                        float dmg = (6.f + c.level * 0.42f + (c.tower() ? 12.f : c.bastion() ? 5.f : 0.f)) * (isMother(i) && flank(i) ? 1.15f : 1.f);
                        bool aliveBefore = u.livingCount() > 0;
                        hit(u, dmg, 0.f, c.owner);
                        if (aliveBefore && u.livingCount() == 0) rewardDefenseKill(c.owner, i, u.x(), u.y());
                        if (visible(city[i].x, city[i].y) || visible(u.x(), u.y())) {
                            cueAt("arrow_loose", city[i].x, city[i].y, 0.60f);
                        }
                    }
                }
            }

            int presentFactions = 0, soleFaction = -1, enemyTotal = 0;
            for (int f = 0; f < numFactions; ++f) {
                if (n[f] > 0) { ++presentFactions; soleFaction = f; }
                if (f != c.owner) enemyTotal += n[f];
            }
            c.defenderCount = (c.owner >= 0) ? n[c.owner] : 0;
            c.disputed = (presentFactions >= 2) || (c.owner >= 0 && enemyTotal > 0);
            c.besiegers = enemyTotal;

            // A ranged garrison may keep firing while the attackers break the outer wall.
            if(c.wall>0||c.gate>0)for(int f=0;f<numFactions;++f)
                if(f!=c.owner&&n[f])resolveBlows(i,f,n[f]);
            bool collapsed=c.level>0&&c.wall<=0&&c.gate<=0&&enemyTotal>0;
            if(collapsed)for(int f=0;f<numFactions;++f)if(n[f]&&f!=c.owner){soleFaction=f;break;}
            if (presentFactions >= 2 && !collapsed) {
                // Fragile Under-Construction Site: if enemy troops clash inside a Lv.0 site under construction, scaffolding degrades!
                if (c.rebuilding && c.level == 0 && c.rebuildProg > 0.f) {
                    c.rebuildProg = std::max(0.f, c.rebuildProg - dt * 0.28f);
                    c.repair = c.rebuildProg;
                }
                continue;
            }
            if (presentFactions == 0) {
                if (c.owner >= 0) {
                    if (c.gate < inner(i)) c.gate = std::min(inner(i), c.gate + dt * 3.f);
                    else if (c.wall < maximum(i)) c.wall = std::min(maximum(i), c.wall + dt * 2.f);
                }
                continue;
            }

            int s = soleFaction;
            if (c.owner == s) {
                c.rebuilding = false;
                if (c.gate < inner(i)) c.gate = std::min(inner(i), c.gate + dt * 7.f);
                else c.wall = std::min(maximum(i), c.wall + dt * 5.f);
                // Slow, realistic wound convalescence in castle (士兵养伤很慢，需撤回城中静养恢复！)
                float healRate = (2.6f + c.level * 0.14f) + (i == Ford ? 3.2f : 0.f) + 1.8f * countAnnex(s, WaterMill);
                for (auto &u : units) {
                    if (u.livingCount() > 0 && u.side == s && !u.freeMove && u.at == i && u.road < 0 && !u.fighting) {
                        for (auto &m : u.men) if (m.alive()) m.hp = std::min(m.maxhp, m.hp + dt * healRate / std::max(1, ranks(u.k)));
                        syncSquadHp(u);
                    }
                }
            } else if (c.wall > 0 || c.gate > 0 || collapsed) {
                bool mother = isMother(i) && c.owner >= 0;
                if (mother && n[s] < 2 && c.wall > 0) {
                    if (s == 0 && ttl <= 0) tell("攻破原母城外墙至少需要两支小队合围！");
                    continue;
                }

                if (c.wall <= 0 && c.gate <= 0) {
                    int oldOwner = c.owner, prevLv = c.level;
                    c.owner = -1;
                    c.level = 0;
                    c.rebuilding=false;
                    c.collapse=city[i].kind!=GoldMine?.70f:0.f;
                    c.rebuildProg = 0;
                    c.repair = 0;
                    c.upgrading = false;
                    c.upgradeProg = 0;
                    c.works = Bare;
                    c.breached = false;
                    c.queue.clear();

                    if (tutorial && i == Grove && oldOwner == 1) {
                        logEvent("已攻破风松山村敌军前哨！新手试炼大获全胜！");
                        fx(Dust, city[i].x, city[i].y, 110.f);
                        cueAt("victory_fanfare", city[i].x, city[i].y, 1.0f);
                        result = 1;
                        return;
                    }
                    if (oldOwner >= 0 && isMother(i) && i == home(oldOwner)) {
                        if (oldOwner == 0) { result = -1; logEvent("青帆主城失守，远征败北！"); return; }
                        logEvent(string(factions[s].name) + " 攻陷 " + factions[oldOwner].name + " 的原母城 " + city[i].name + "！");
                        fx(Dust, city[i].x, city[i].y, 110.f);
                        cueAt("heavy_slam", city[i].x, city[i].y, 1.2f);
                        if (enemyAliveCount() == 0) { result = 1; return; }
                    } else if (city[i].kind != GoldMine && prevLv > 0) {
                        if (s == 0 || oldOwner == 0 || visible(city[i].x, city[i].y)) {
                            logEvent(string(city[i].name) + " (原 " + tier(prevLv) + ") 沦为废墟，派兵驻守即可重建至 I 阶！");
                            fx(Dust, city[i].x, city[i].y, 82.f);
                            cueAt("heavy_slam", city[i].x, city[i].y, 1.0f);
                        }
                    }
                }
            } else {
                if (c.claim != s) { c.claim = s; c.rebuildProg = 0; c.repair = 0; }
                c.hasBuilder = hasBld[s];
                float quarryMult = 1.f + 0.25f * countAnnex(s, Quarry);
                if (city[i].kind == GoldMine) {
                    c.repair += dt * std::min(3.0f, rate[s]) * quarryMult / 3.4f;
                    if (c.repair >= 1.f) {
                        c.owner = s; c.level = 1; c.wall = maximum(i); c.repair = 1.f;
                        if (s == 0 || visible(city[i].x, city[i].y)) {
                            logEvent(string(stageFactionName(stage, s)) + " 占领了 " + city[i].name);
                            fx(Claim, city[i].x, city[i].y, 78.f);
                            cueAt("bonfire_lit", city[i].x, city[i].y, 0.9f);
                        }
                    }
                } else {
                    if(c.collapse>0)continue;
                    c.rebuilding = true;
                    // Base work is shared between garrisoned units, with a cap on simultaneous workers.
                    c.rebuildProg += dt * std::min(4.2f, rate[s]) * quarryMult / 15.f;
                    c.repair = c.rebuildProg;
                    if (buildSfxCd[i] <= 0 && visible(city[i].x, city[i].y)) {
                        buildSfxCd[i] = hasBld[s] ? 0.95f : 1.75f;
                        cueAt("hammer_build", city[i].x, city[i].y, 0.58f);
                    }
                    if (c.rebuildProg >= 1.f) {
                        c.owner = s; c.level = 5; c.rebuilding = false; c.hasBuilder = false; c.rebuildProg = 1.f; c.repair = 1.f;
                        c.annexes = {};
                        c.wall = maximum(i); c.gate = inner(i); c.breached = false;
                        if (s == 0 || visible(city[i].x, city[i].y)) {
                            string extra = (s == 0 && regionalSpecialKind(i, 0) >= 0) ? ("，解锁地域特产【" + string(regionalSpecialName(i)) + "】") : "";
                            logEvent(string(stageFactionName(stage, s)) + " 重建 " + city[i].name + " 完毕 (I 阶)" + extra + "！");
                            fx(Claim, city[i].x, city[i].y, 92.f);
                            cueAt("bonfire_lit", city[i].x, city[i].y, 1.0f);
                        }
                    }
                }
            }
        }
    }
};
}





























