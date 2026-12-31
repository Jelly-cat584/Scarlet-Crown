#pragma once
#include <string>
#include <vector>
#include <unordered_map>

namespace crown {

constexpr int BOARD_W = 14;
constexpr int BOARD_H = 10;

enum class TerrainType {
    Grass = 0,
    Village,       // Walkable rural cobbles / cottages
    Forest,        // Cover for 1x1; blocks size>=2; Fire -> BurningForest!
    BurningForest, // Deals burn dmg/turn, turns into Ash after 2 turns!
    Ash,           // Cleared scorched walkable ground
    River,         // Impassable water; Frost -> IceBridge!
    IceBridge,     // Frozen walkable bridge over river
    Lava,          // Impassable molten chasm; Water -> ObsidianRoad!
    ObsidianRoad,  // Solidified walkable obsidian bridge across lava!
    Storm,         // Crackling tempest zone (+lightning spell dmg, periodic zap)
    CastleGate,    // Allied fortress objective tile (has Castle HP!)
    BuriedCrystal  // Hidden Crystal Shard tile under Fog of War!
};

enum class AttackPattern {
    KingCleave8,
    FrontFan3,
    LinePierce5,
    DiagSnipe4,
    LeapStrike3,
    PaladinMace,
    CrossNova4,
    LineCrush3,
    FlameBreath5,
    QuakeSlam8,
    VoidRiftCross,
    WitchHexSummon // Ranged bolt + summons 1x1 minion token!
};

enum class UnitCategory {
    Infantry = 0, // 步兵盾墙 (King, Footman, Paladin, Golem)
    Ranged   = 1, // 远程神射 (Rifleman, Ranger, Griffin)
    Arcane   = 2, // 奥术元素 (Archmage, Sprite)
    Summoner = 3, // 召唤巫术 (Witch, Imp)
    Royal    = 4  // 王室圣法 (Global Mana/Spell/King buffs)
};

enum class Rarity {
    Common = 0,    // 普通 · 白
    Uncommon = 1,  // 精良 · 绿
    Rare = 2,      // 稀有 · 蓝
    Epic = 3,      // 史诗 · 紫
    Legendary = 4  // 传说 · 金
};

enum class EquipSlot {
    Weapon = 0,
    Armor  = 1,
    Relic  = 2
};

enum class TimeOfDay {
    Dawn  = 0, // 黎明
    Day   = 1, // 白昼
    Dusk  = 2, // 黄昏
    Night = 3  // 黑夜 (强力恶魔出没，可于地图营地安眠跳过！)
};

enum class VictoryRule {
    EliminateAll,  // 全歼敌军 / 讨伐头目
    FindCrystal,   // 拨开战争迷雾，寻获埋藏星晶！
    DefendCastle,  // 守护城堡血条，坚守数波敌军进攻！
    BossLair       // 借助元素地形通路直捣头目老巢！
};

enum class SpellKind {
    FlameMeteor = 0, // 火魔法：烧毁密林 -> 燃林 -> 焦土通路！
    TidalSurge  = 1, // 水魔法：冷却熔岩 -> 黑曜石通路！
    FrostNova   = 2, // 冰魔法：冻结河流 -> 寒冰浮桥！
    StormCall   = 3, // 雷魔法：风暴/降雨中威力暴涨，无视护甲！
    StarlightWard=4  // 星光魔法：全域驱散迷雾 + 全队治疗护盾！
};

enum class ConsumableKind {
    HolyElixir,
    TempestScroll,
    DwarvenSnare,
    WarhornBrew,
    FrostFlask,
    CrystalAegis
};

enum class NodeKind {
    Battle,
    Event,
    ActBoss,
    FinalBoss,
    RainMirage // 局部降雨触发的秘密雨境奇遇关！
};

struct UnitArchetype {
    std::string id;
    std::string name;
    std::string title;
    std::string spritePath;
    int footprint = 1; // 1 = 1x1, 2 = 2x2, 3 = 3x3! (Req #2!)
    bool isBoss = false;
    bool isAllyPool = false;
    bool isSummon = false;
    bool isFlying = false;
    bool isRareSpecial = false; // Night Demon / Rain Spirit
    UnitCategory category = UnitCategory::Infantry;
    AttackPattern pattern = AttackPattern::FrontFan3;
    int maxHp = 14;
    int atk = 4;
    int speed = 5;
    int guard = 2;
    int cost = 4;
    int vision = 4;
    int armorPierce = 0;
    int healPower = 0;
    int chillAmount = 0;
    std::string summonId; // Non-empty for Summoner Witch!
    int threatStars = 2;  // 1..5 (6 = 灾厄级)
    std::string chapterTag;
    std::string skillName;
    std::string skillDesc;
    std::string weakness;
    std::string lore;
    std::string attackSfx;
};

struct HeroAffix {
    std::string name;
    Rarity rarity;
    int bonusHp = 0;
    int bonusAtk = 0;
    int bonusSpeed = 0;
    int bonusGuard = 0;
    int bonusPierce = 0;
    int lifesteal = 0;
    int extraCost = 0;
    std::string desc;
};

struct EquipmentDef {
    std::string id;
    std::string name;
    EquipSlot slot = EquipSlot::Weapon;
    Rarity rarity = Rarity::Common;
    int bonusHp = 0;
    int bonusAtk = 0;
    int bonusSpeed = 0;
    int bonusGuard = 0;
    int bonusPierce = 0;
    int lifesteal = 0;
    int bonusManaRegen = 0;
    std::string desc;
};

struct SpellDef {
    SpellKind kind;
    std::string id;
    std::string name;
    int manaCost = 25;
    int radius = 1; // Chebyshev radius (1 => 3x3)
    int unlockAct = 0; // Automatically unlocked as player progresses!
    std::string elementTag;
    std::string shortDesc;
    std::string terrainCombo;
    std::string lore;
    std::string sfx;
};

struct ConsumableDef {
    ConsumableKind kind;
    std::string id;
    std::string name;
    std::string desc;
    int price = 4;
    bool needsTileTarget = false;
    bool targetAlly = false;
    std::string sfx;
};

struct BlacksmithUpgrade {
    int branch; // 0..4 matches UnitCategory
    int tier;   // 1..3
    std::string name;
    int starCost;
    int goldCost;
    std::string desc;
};

struct MapNodeDef {
    int id;
    int act;
    float mapX, mapY;
    NodeKind kind;
    VictoryRule victoryRule = VictoryRule::EliminateAll;
    bool hasFog = true;
    int castleMaxHp = 0;
    int defendWaves = 0;
    int unlockSpellIdx = -1; // -1 none, 0..4 announces newly unlocked Player Spell!
    std::string name;
    std::string subtitle;
    std::string comicPath;   // Progressive dramatic comic strip shown before stage!
    std::string storyBrief;  // Kingdom Rush pre-stage story card + Lobotomy-Corp bittersweet depth!
    std::string objectiveText;
    std::string terrainPreset; // "emerald_village", "forest_crystal", "goblin_boss", "lava_obsidian", "crags_defend", "golem_boss", "cinder_storm", "dragon_boss", "night_fortress", "void_spire", "rain_mirage"
    std::vector<int> nextNodes;
    std::string enemyWave;     // "id:x:y ..."
    std::string wave2Enemies;  // Reinforcements for DefendCastle stages!
    std::string rescueUnitId;
    std::string rescueOrigin;
    std::string rescueDialogue;
};

struct StoryEventChoice {
    std::string label;
    std::string outcomeText;
    int goldDelta = 0;
    int starDelta = 0;
    int hpBonusAll = 0;
    int atkBonusAll = 0;
    std::string recruitUnitId;
    std::string recruitOrigin;
    std::string grantEquipId;
};

struct StoryEventDef {
    std::string id;
    std::string title;
    std::string narrative;
    std::vector<StoryEventChoice> choices;
};

struct CGSlide {
    std::string imagePath;
    std::string chapterTag;
    std::string caption;
    float durationSec = 7.5f;
    float panStartX = 0.0f, panEndX = 0.0f;
    float panStartY = 0.0f, panEndY = 0.0f;
    float zoomStart = 1.02f, zoomEnd = 1.12f;
};

struct TerrainGuideEntry {
    std::string title;
    std::string combo;
    std::string desc;
};

struct AchievementDef {
    std::string id;
    std::string title;
    std::string desc;
    std::string hint;
    std::string badgeTag;
    bool isSecret = false;
};

struct GameDatabase {
    std::vector<UnitArchetype> units;
    std::unordered_map<std::string, int> unitIndex;
    std::vector<HeroAffix> affixes;
    std::vector<EquipmentDef> equipments;
    std::unordered_map<std::string, int> equipIndex;
    std::vector<SpellDef> spells;
    std::vector<ConsumableDef> consumables;
    std::vector<BlacksmithUpgrade> upgrades;
    std::vector<MapNodeDef> mapNodes;
    std::vector<StoryEventDef> storyEvents;
    std::vector<CGSlide> prologueSlides;
    std::vector<CGSlide> endingSlides;
    std::vector<TerrainGuideEntry> terrainGuides;
    std::vector<AchievementDef> achievements;
    std::unordered_map<std::string, int> achievementIndex;
    std::vector<std::string> actNames;
    std::vector<std::string> actBgms;
    std::vector<std::string> shardNames;

    const UnitArchetype& getUnit(const std::string& id) const {
        auto it = unitIndex.find(id);
        return (it != unitIndex.end()) ? units[it->second] : units[0];
    }
    const EquipmentDef& getEquip(const std::string& id) const {
        auto it = equipIndex.find(id);
        return (it != equipIndex.end()) ? equipments[it->second] : equipments[0];
    }
    const ConsumableDef& getConsumable(ConsumableKind k) const {
        for (const auto& c : consumables) if (c.kind == k) return c;
        return consumables[0];
    }
    const SpellDef& getSpell(SpellKind k) const {
        for (const auto& s : spells) if (s.kind == k) return s;
        return spells[0];
    }
    const AchievementDef* findAchievement(const std::string& id) const {
        auto it = achievementIndex.find(id);
        return (it != achievementIndex.end()) ? &achievements[it->second] : nullptr;
    }
};

inline std::string rarityName(Rarity r) {
    switch (r) {
        case Rarity::Common:    return "普通";
        case Rarity::Uncommon:  return "精良";
        case Rarity::Rare:      return "稀有";
        case Rarity::Epic:      return "史诗";
        case Rarity::Legendary: return "传说";
    }
    return "普通";
}

inline std::string timeOfDayName(TimeOfDay t) {
    switch (t) {
        case TimeOfDay::Dawn:  return "黎明 · 晨曦";
        case TimeOfDay::Day:   return "白昼 · 晴朗";
        case TimeOfDay::Dusk:  return "黄昏 · 暮色";
        case TimeOfDay::Night: return "黑夜 · 恶魔苏醒";
    }
    return "白昼";
}

inline GameDatabase buildGameDatabase() {
    GameDatabase db;
    db.actNames = {
        "第一章 · 翡翠荒林",
        "第二章 · 裂岩山脉",
        "第三章 · 熔火龙脊",
        "终章 · 黑曜王座"
    };
    db.actBgms = {"bgm_emerald", "bgm_crags", "bgm_cinder", "bgm_boss"};
    db.shardNames = {"翠绿风晶", "琥珀地晶", "赤红炎晶"};

    // ==================== 27 KINGDOM-RUSH HAND-DRAWN MULTI-SIZE UNITS (1x1 / 2x2 / 3x3!) ====================
    db.units = {
        // --- 10 ALLIED HEROES + 1 SUMMON ---
        {
            "hero_king", "孤王·艾德里克", "星晶王庭末裔", "units/hero_king.png",
            2, false, false, false, false, false, UnitCategory::Infantry, AttackPattern::KingCleave8,
            38, 8, 5, 4, 0, 5, 0, 0, 0, "", 5, "王室孤军 · 2×2 统帅",
            "王剑回旋斩", "占 2×2 格。横扫周身一圈敌军，鼓舞邻格友军招架 +1。",
            "自身阵亡即败北；切忌孤身冲入夜魔或 3×3 头目的包围圈。",
            "星晶破碎之夜，艾德里克从焦土中独自提剑站起。他起初以为这只是一场夺回公主的英雄远征——直到真相如刀刃般一寸寸剖开旧王朝的秘密。",
            "sword_slash"
        },
        {
            "hero_footman", "王庭重步兵·罗兰", "铁壁盾卫", "units/hero_footman.png",
            2, false, true, false, false, false, UnitCategory::Infantry, AttackPattern::FrontFan3,
            26, 5, 5, 4, 5, 4, 0, 0, 0, "", 2, "人族旧部 · 2×2 前排",
            "铁壁盾墙", "占 2×2 格。正面扇形劈砍，宽大体型可卡住桥口与村道护卫后排。",
            "移动较慢且怕魔法穿甲，适合顶在 2×2 隘口替远程挡刀。",
            "老队长罗兰曾亲手把年轻的艾德里克抱上马背。在焦木哨站的铁笼里，他死死攥着半面王旗等待国王归来，哪怕明知此去或许再难回乡。",
            "sword_slash"
        },
        {
            "hero_sprite", "翡翠小精灵", "林冠灵翼", "units/hero_sprite.png",
            1, false, true, false, true, false, UnitCategory::Arcane, AttackPattern::DiagSnipe4,
            13, 6, 10, 1, 4, 6, 1, 2, 0, "", 2, "翡翠密林 · 1×1 飞行斥候",
            "星尘飞刃", "仅占 1×1 格且可飞越河流与树林！拥有 6 格超大视野，点杀敌人并微幅治愈邻近友军。",
            "身板极脆，切忌停留在火龙吐息或投弹手范围中。",
            "生于翡翠林冠的微小精灵，能穿越密林与河流侦破战争迷雾。它们记得每一颗被撕裂的树心，也记得公主曾在月下为森林唱过的安魂曲。",
            "arrow_loose"
        },
        {
            "hero_rifleman", "矮人火枪手", "铁炉堡火药老兵", "units/hero_rifleman.png",
            1, false, true, false, false, false, UnitCategory::Ranged, AttackPattern::LinePierce5,
            16, 8, 5, 1, 5, 4, 3, 0, 0, "", 3, "铁炉氏族 · 1×1 穿甲远程",
            "重铅穿甲铳", "占 1×1 格。沿直线轰击 5 格，无视 3 点护甲，专克石头人与重甲守卫。",
            "怕高速狼骑兵与夜魔突脸，务必躲在 2×2 重步兵背后输出。",
            "铁炉堡矿道崩塌后幸存的老枪手。他把亡友的名字刻在枪托上，每扣动一次扳机，都是一次对裂岩山脉的告别。",
            "rifle_shot"
        },
        {
            "hero_ranger", "银月精灵游侠", "迷雾猎手", "units/hero_ranger.png",
            1, false, true, false, false, false, UnitCategory::Ranged, AttackPattern::DiagSnipe4,
            15, 7, 8, 1, 5, 6, 1, 0, 0, "", 3, "银月哨塔 · 1×1 侦察射手",
            "星落狙击", "占 1×1 格，可穿行密林且视野达 6 格，射程 4 格精准狙杀残血敌军。",
            "近身脆皮，需配合地形卡位与照明视野。",
            "银月议会派出的最后一位游侠。她不信王室的誓言，却无法对漫山遍野燃烧的枯林视而不见。",
            "arrow_loose"
        },
        {
            "hero_witch", "秘影女巫·维斯珀", "唤灵巫师", "units/hero_witch.png",
            1, false, true, false, false, false, UnitCategory::Summoner, AttackPattern::WitchHexSummon,
            16, 6, 6, 1, 6, 5, 1, 0, 0, "summon_imp", 4, "荒野沼泽 · 1×1 召唤法师",
            "唤影巫术", "占 1×1 格！远距暗影箭攻击，且每 2 回合在空位召唤 1 枚 1×1【暗影小鬼】衍生物参战！",
            "本体脆弱；衍生物可用来踩陷阱、探迷雾和卡住大型 2×2 敌军！",
            "被王庭驱逐多年的流放女巫。她收集战场上未散的执念，捏成一个个摇摇摆摆的幽影小鬼——「连死者的怨念都想保护艾琳公主呢，陛下。」",
            "summon_imp"
        },
        {
            "summon_imp", "暗影小鬼", "女巫衍生物", "units/summon_imp.png",
            1, false, false, true, false, false, UnitCategory::Summoner, AttackPattern::FrontFan3,
            9, 4, 7, 1, 0, 3, 0, 0, 0, "", 1, "召唤衍生物 · 1×1",
            "幽影突袭", "由女巫召唤的 1×1 小型衍生物，可独立摇摆寻敌、分担伤害并揭开战争迷雾。",
            "单兵血量有限，但阵亡不计入主力战损。",
            "由残存星辉与古林执念凝聚而成的小巧灵体，摇摇晃晃却悍不畏死。",
            "void_bolt"
        },
        {
            "hero_griffin", "狮鹫骑士", "蛮锤雷霆空骑", "units/hero_griffin.png",
            2, false, true, false, true, false, UnitCategory::Ranged, AttackPattern::LeapStrike3,
            23, 8, 9, 2, 7, 6, 1, 0, 0, "", 4, "蛮锤高地 · 2×2 飞行突击",
            "风暴俯冲", "占 2×2 格且无视河流熔岩飞行！极速突袭残血敌军掷出雷霆战锤。",
            "孤军深入易被防空集火，需配合玩家星光魔法续航。",
            "乘风暴而来的高地空骑，能越过滚烫熔岩与湍急河水直击敌方后排法师。",
            "thunder_strike"
        },
        {
            "hero_paladin", "白银圣骑士", "圣光护佑者", "units/hero_paladin.png",
            2, false, true, false, false, false, UnitCategory::Infantry, AttackPattern::PaladinMace,
            28, 6, 5, 4, 7, 4, 0, 6, 0, "", 4, "白银修道院 · 2×2 圣盾治疗",
            "圣光战锤", "占 2×2 格。挥锤重击近敌，同时为周身血量最低友军恢复 6 点生命！",
            "需紧贴孤王或前排才能最大化治疗与盾墙价值。",
            "目睹过星晶仪式的老圣骑士。他一直沉默着替全军疗伤，因为只有他知道：每复原一枚星晶，公主在牢笼中的痛楚便加深一分。",
            "holy_heal"
        },
        {
            "hero_archmage", "冰霜大法师", "北境秘法使", "units/hero_archmage.png",
            1, false, true, false, false, false, UnitCategory::Arcane, AttackPattern::CrossNova4,
            16, 8, 7, 1, 7, 5, 2, 0, 2, "", 4, "紫罗兰尖塔 · 1×1 控场法师",
            "寒冰新星", "占 1×1 格。4 格内十字霜爆，破甲 +2 并使目标攻速 -2！火龙与夜魔克星。",
            "护甲极薄，必须站在步兵或黑曜石桥后排施法。",
            "来自冰封尖塔的奥术学者，曾在古籍中读到过前任持冠者坠入虚空的预言，却没来得及寄出警告信。",
            "frost_cast"
        },
        {
            "hero_golem", "铁炉攻城傀儡", "矮人符文机甲", "units/hero_golem.png",
            2, false, true, false, false, false, UnitCategory::Infantry, AttackPattern::LineCrush3,
            34, 8, 4, 5, 8, 4, 1, 0, 0, "", 4, "铁炉深窖 · 2×2 重装堡垒",
            "裂地冲撞", "占 2×2 格。直线粉碎 3 格敌阵，坐拥全军最高 5 点钢铁招架！",
            "移动迟缓，适合配合潮汐涌流铺出的黑曜石通路正面推进。",
            "矮人匠师耗尽最后秘银唤醒的战争机甲，沉重铁拳专砸敌军堡垒与巨兽。",
            "heavy_slam"
        },

        // --- 12 ENEMIES + NIGHT DEMON + RAIN SPIRIT + ENEMY WITCH ---
        {
            "enemy_goblin", "哥布林掠夺者", "荒林劫匪", "units/enemy_goblin.png",
            1, false, false, false, false, false, UnitCategory::Infantry, AttackPattern::FrontFan3,
            10, 3, 5, 1, 0, 4, 0, 0, 0, "", 1, "第一章 · 1×1 轻步",
            "锈刀乱砍", "占 1×1 格，可钻进树林伏击，单兵脆弱但数量众多。",
            "弱点：用【烈焰流星】直接火烧树林可将藏身林中的哥布林一网打尽！",
            "趁王国战乱涌入翡翠村庄的绿皮强盗，喜欢把村民与逃兵关进木笼换取酒肉。",
            "sword_slash"
        },
        {
            "enemy_sapper", "哥布林投弹手", "疯癫爆破工", "units/enemy_sapper.png",
            1, false, false, false, false, false, UnitCategory::Ranged, AttackPattern::CrossNova4,
            10, 5, 6, 0, 0, 4, 1, 0, 0, "", 2, "第一/二章 · 1×1 爆破",
            "黑火药桶", "占 1×1 格，投掷十字爆炸炸弹，专炸扎堆阵型与城堡大门！",
            "弱点：零护甲！优先指挥【翡翠小精灵】或【银月游侠】在射程外抢先点杀。",
            "背着摇晃火药桶狂笑的爆破哥布林，在守城关卡中对城堡血条威胁极大。",
            "rifle_shot"
        },
        {
            "enemy_wolfrider", "荒原狼骑兵", "嗜血突袭者", "units/enemy_wolfrider.png",
            2, false, false, false, false, false, UnitCategory::Ranged, AttackPattern::LeapStrike3,
            17, 5, 8, 1, 0, 5, 0, 0, 0, "", 3, "第一/二章 · 2×2 骑兵",
            "饿狼扑杀", "占 2×2 格的高速骑兵，专扑我方脆弱的 1×1 射手与女巫！",
            "弱点：2×2 体型无法穿行密林！利用树林与【矮人捕兽夹】卡死其冲锋路线。",
            "骑乘巨狼在暮色中狩猎的兽人斥候，嗅觉敏锐，专挑落单法师下手。",
            "sword_slash"
        },
        {
            "enemy_orc", "兽人狂战士", "鲜血战斧手", "units/enemy_orc.png",
            2, false, false, false, false, false, UnitCategory::Infantry, AttackPattern::FrontFan3,
            23, 6, 5, 2, 0, 4, 0, 0, 0, "", 3, "第二/三章 · 2×2 重步",
            "狂怒裂斧", "占 2×2 格的魁梧兽人，重斧扇扫破坏力惊人。",
            "弱点：缺乏远程手段，用【霜星冻结】减速后由火枪手与游侠从容集火。",
            "被暗影战鼓蛊惑的部落战士，魁梧体格足以正面硬撼王庭盾卫。",
            "heavy_slam"
        },
        {
            "enemy_sentinel", "裂岩守卫", "玄武岩盾兵", "units/enemy_sentinel.png",
            2, false, false, false, false, false, UnitCategory::Infantry, AttackPattern::FrontFan3,
            25, 5, 3, 4, 0, 4, 0, 0, 0, "", 3, "第二章 · 2×2 高甲",
            "磐石重锤", "占 2×2 格，高达 4 点护甲招架，普通刀剑几乎难伤分毫。",
            "弱点：惧怕穿甲与雷法！【矮人火枪手】【冰霜大法师】与【雷霆召引】可瞬间击穿石甲。",
            "原本守卫旧王国山脉边界的符文石卫，如今只听从破碎琥珀地晶的狂暴指令。",
            "heavy_slam"
        },
        {
            "enemy_gargoyle", "符文石像鬼", "石翼掠食者", "units/enemy_gargoyle.png",
            1, false, false, false, true, false, UnitCategory::Ranged, AttackPattern::LeapStrike3,
            15, 5, 8, 2, 0, 5, 0, 0, 0, "", 3, "第二/四章 · 1×1 飞行",
            "石爪俯冲", "占 1×1 格且可飞越河流与熔岩！直接越过前排袭击后排。",
            "弱点：血量偏低，用【雷霆召引】或【银月游侠】可在空中击落。",
            "栖息于高塔檐角的古老石翼守卫，在迷雾中悄无声息地俯冲。",
            "sword_slash"
        },
        {
            "enemy_witch", "荒野唤魔巫婆", "沼泽死灵师", "units/enemy_witch.png",
            1, false, false, false, false, false, UnitCategory::Summoner, AttackPattern::WitchHexSummon,
            14, 5, 6, 1, 0, 5, 1, 0, 0, "summon_imp", 3, "第一/三章 · 1×1 召唤敌军",
            "枯骨唤灵", "占 1×1 格，每隔 2 回合召唤 1×1 衍生物源源不断骚扰阵线！",
            "弱点：切忌拖入消耗战！立即指挥狮鹫骑士或施放【烈焰流星】将其斩首。",
            "潜伏在荒林与火山废墟间的诅咒巫婆，擅长用无尽衍生物淹没孤王军队。",
            "summon_imp"
        },
        {
            "enemy_whelp", "熔火幼龙", "赤焰掠空者", "units/enemy_whelp.png",
            1, false, false, false, true, false, UnitCategory::Ranged, AttackPattern::LinePierce5,
            16, 6, 7, 1, 0, 5, 1, 0, 0, "", 3, "第三章 · 1×1 飞行火龙",
            "炽焰火线", "占 1×1 格且可飞越熔岩，直线喷射灼热火舌。",
            "弱点：惧怕寒冰与潮汐！使用【霜星冻结】或【潮汐涌流】可迅速浇灭其威势。",
            "龙巢中孵化出的凶猛幼龙，盘旋在炽热熔岩河上方守护母龙。",
            "dragon_breath"
        },
        {
            "enemy_shaman", "暗影萨满", "虚空咒术师", "units/enemy_shaman.png",
            1, false, false, false, false, false, UnitCategory::Arcane, AttackPattern::CrossNova4,
            15, 6, 6, 1, 0, 5, 2, 0, 1, "", 4, "第三/四章 · 1×1 法系",
            "虚空蚀星", "占 1×1 格，远程十字破甲法术并附带减速。",
            "弱点：本体极脆，用【狮鹫骑士】或【翡翠小精灵】速杀！",
            "痴迷于虚空碎晶低语的堕落祭司，常隐藏在迷雾边缘偷袭。",
            "void_bolt"
        },
        {
            "enemy_deathknight", "亡灵死骑", "霜寒堕落骑士", "units/enemy_deathknight.png",
            2, false, false, false, false, false, UnitCategory::Infantry, AttackPattern::KingCleave8,
            28, 7, 6, 3, 0, 4, 1, 0, 0, "", 4, "终章 · 2×2 精锐近战",
            "霜刃环斩", "占 2×2 格，高血高甲且环斩周身，阵前杀伤力极大。",
            "弱点：避免多人围贴吃满环斩，利用穿甲枪手与霜法风筝消耗。",
            "曾是前代持冠者的近卫团长，如今化作空壳铠甲继续守护着堕落的旧主。",
            "sword_slash"
        },
        {
            "enemy_night_demon", "暗夜炎魔领主", "黑夜限定稀有恶魔", "units/enemy_night_demon.png",
            2, false, false, false, true, true, UnitCategory::Infantry, AttackPattern::QuakeSlam8,
            30, 8, 7, 3, 0, 6, 1, 0, 0, "", 5, "黑夜出没 · 2×2 稀有强敌",
            "地狱烈焰叉", "仅在【黑夜】降临战场的 2×2 强力恶魔！可飞行且周身八格狱火横扫。击杀必掉稀有/史诗/传说装备！",
            "弱点：前期实力不足可在大地图点击【营地安眠】跳过黑夜避战；若迎战，善用【潮汐涌流】与【圣光灵药】反杀夺宝！",
            "当白昼退去、星晶余晖熄灭，裂隙中便会爬出这些身披狱火的暗夜恶魔。它们身上常缠绕着被吞噬英雄的传说遗物。",
            "dragon_breath"
        },
        {
            "enemy_rain_spirit", "暴雨潮汐元素", "降雨限定秘宝潮灵", "units/enemy_rain_spirit.png",
            2, false, false, false, true, true, UnitCategory::Arcane, AttackPattern::CrossNova4,
            26, 7, 6, 2, 0, 5, 2, 0, 2, "", 5, "局部降雨触发 · 2×2 秘宝元素",
            "雷雨涡流", "仅在大地图【局部降雨】关卡现身的稀有元素巨灵！击杀必掉高品质蓝/紫/金装备与大量金币！",
            "弱点：在雨天对其施放【雷霆召引】可触发导电暴击（额外 +5 真实伤害）！",
            "只在倾盆大雨冲刷碎晶古地时凝聚成形的古老潮灵，通体透明的水流中沉浮着失落王国的稀世珍宝。",
            "water_obsidian"
        },

        // --- 4 COLOSSAL MULTI-SIZE BOSSES (2x2 & 3x3!) ---
        {
            "boss_goblin_giant", "哥布林巨酋·格鲁姆", "第一章头目 · 翠绿风晶持有者", "bosses/boss_goblin_giant.png",
            2, true, false, false, false, false, UnitCategory::Infantry, AttackPattern::QuakeSlam8,
            36, 6, 4, 2, 0, 5, 0, 0, 0, "enemy_goblin", 5, "第一章终战 · 2×2 巨型头目",
            "巨木震地 / 喽啰呼哨", "占 2×2 格！挥舞巨木横扫周身；半血狂怒召唤哥布林喽啰。曾是守护古林的温和巨人，吞下受染翠绿风晶后陷入疯狂。",
            "弱点：用【烈焰流星】烧毁周围树林断其掩护，再以【矮人捕兽夹】困住重击回合集火！",
            "格鲁姆临终时浑浊的眼中短暂恢复清明，轻声吐出那枚沾泪的翠绿风晶——「树在哭……公主把光分给了我们，她自己却冷透了……」",
            "heavy_slam"
        },
        {
            "boss_stone_golem", "远古岩魔·石头人", "第二章头目 · 琥珀地晶守护者", "bosses/boss_stone_golem.png",
            3, true, false, false, false, false, UnitCategory::Infantry, AttackPattern::QuakeSlam8,
            52, 7, 3, 5, 0, 5, 0, 0, 0, "", 5, "第二章终战 · 3×3 泰坦巨像",
            "泰坦震地 / 符文石壳", "占整整 3×3 格的巍峨岩魔！坐拥 5 点磐石护甲与超大范围震地重击；半血强化石壳。必须先用水魔法凝固熔岩造桥方能接近！",
            "弱点：物理轻兵完全刮痧！务必用【潮汐涌流】铺出黑曜石通路，再由【矮人火枪手】【冰霜大法师】与【雷霆召引】破甲轰杀！",
            "它并非入侵者，而是先王亲手铸造、用以封锁黑曜山谷的守门泰坦。艾德里克不得不亲手击碎忠诚的古王国最后一道防线——石像倒下时，胸口铭刻着一句残缺的劝诫：「陛下，请回头……」",
            "heavy_slam"
        },
        {
            "boss_fire_dragon", "烬翼火龙·伊格尼萨", "第三章头目 · 赤红炎晶霸主", "bosses/boss_fire_dragon.png",
            3, true, false, false, true, false, UnitCategory::Ranged, AttackPattern::FlameBreath5,
            60, 8, 7, 3, 0, 6, 2, 0, 0, "", 6, "第三章终战 · 3×3 烈焰巨龙",
            "龙炎焚道 / 炽翼狂风", "占 3×3 格且盘踞熔岩之上的太古火龙！喷射 5 格穿甲龙息；抗火，半血时灼烧全场。",
            "弱点：畏惧寒冰与潮汐！利用【霜星冻结】压制其先手，用【潮汐涌流】冷却熔岩逼近，切忌纵列排站吃满龙息。",
            "火龙燃烧自己的心脏只为把虚空污染挡在龙脊之外。临死前她用最后一缕火光映出了令人心碎的真相：晨星公主艾琳并非被强行掳走，而是为了封锁黑曜王座，自愿步入了紫晶牢笼……",
            "dragon_breath"
        },
        {
            "boss_void_overlord", "虚空霸主·玛尔戈斯", "永夜之主 · 堕落持冠者", "bosses/boss_void_overlord.png",
            3, true, false, false, false, false, UnitCategory::Arcane, AttackPattern::VoidRiftCross,
            78, 9, 7, 4, 0, 6, 2, 0, 0, "enemy_shaman", 6, "终章 · 3×3 灾厄之主",
            "虚空裂星 / 轮回觉醒", "占 3×3 格的漆黑霸主！释放十字虚空雷暴；半血卸下面甲步入二阶段，强化攻防并召唤暗影侍卫。",
            "弱点：集齐三枚星晶与全套铁匠铺天赋、传奇装备，用【星光启示】驱散终章迷雾与保命，全军合围终结宿命轮回！",
            "面甲碎裂的那一刻，艾德里克终于认出了那张苍白熟悉的面容——那是十年前「战死」在北境的兄长、上一任王冠持冠者。为了不让妹妹艾琳成为新的燃料，他曾试图吞噬虚空，却反被吞噬成空壳。",
            "void_bolt"
        },
        {
            "princess_elara", "晨星公主·艾琳", "自愿镇渊的星晶继承者", "units/princess_elara.png",
            1, false, false, false, false, false, UnitCategory::Royal, AttackPattern::PaladinMace,
            24, 0, 6, 4, 0, 5, 0, 8, 0, "", 1, "核心剧情 · 紫晶牢笼",
            "晨星咏叹", "以自身星光维系王国屏障。唯有打破旧循环、以联军众志重铸星晶，才能真正把她带回阳光之下。",
            "正被困于黑曜王座之巅——她一直在祈祷哥哥不要前来，却又比任何人都渴望听见那声熟悉的脚步。",
            "「如果每一代王冠都需要一人的灵魂作燃料，那么就由我来做最后一个吧，哥哥……」——写在紫晶内壁的一行细小刻痕。",
            "crystal_chime"
        }
    };
    for (int i = 0; i < (int)db.units.size(); ++i) db.unitIndex[db.units[i].id] = i;

    // ==================== RARE HERO AFFIXES FOR TAVERN REFRESH (Req #10!) ====================
    db.affixes = {
        {"常规",       Rarity::Common,    0, 0, 0, 0, 0, 0, 0, "训练有素的常规义士"},
        {"精锐老兵",   Rarity::Uncommon,  4, 1, 0, 0, 0, 0, 2, "生命 +4、攻击 +1"},
        {"疾风迅影",   Rarity::Rare,      2, 1, 3, 0, 0, 0, 4, "攻速 +3、攻击 +1、生命 +2"},
        {"磐石壁垒",   Rarity::Rare,      8, 0, 0, 2, 0, 0, 4, "生命 +8、护甲招架 +2"},
        {"炽焰血脉",   Rarity::Epic,      5, 3, 1, 0, 1, 0, 7, "攻击 +3、破甲 +1、攻速 +1、生命 +5"},
        {"噬魂契约",   Rarity::Epic,      6, 2, 1, 0, 0, 4, 7, "攻击 +2、击杀/命中吸血 +4、生命 +6"},
        {"星晶天选者", Rarity::Legendary,10, 4, 2, 2, 2, 3,11, "传说词条！全属性大幅飙升 + 破甲 +2 + 吸血 +3！"}
    };

    // ==================== 造梦西游4-STYLE 5-RARITY EQUIPMENT LOOT TABLE (Req #10!) ====================
    db.equipments = {
        // Common (White)
        {"eq_rust_sword",   "旧营铁剑",     EquipSlot::Weapon, Rarity::Common,    0, 2, 0, 0, 0, 0, 0, "普通武器：攻击 +2"},
        {"eq_leather_vest", "硬皮护胸",     EquipSlot::Armor,  Rarity::Common,    5, 0, 0, 1, 0, 0, 0, "普通防具：生命 +5、护甲 +1"},
        {"eq_wood_charm",   "旅人木符",     EquipSlot::Relic,  Rarity::Common,    3, 0, 1, 0, 0, 0, 4, "普通饰品：攻速 +1、生命 +3、蓝量回复 +4"},
        // Uncommon (Green)
        {"eq_steel_blade",  "精钢长刃",     EquipSlot::Weapon, Rarity::Uncommon,  0, 3, 1, 0, 1, 0, 0, "精良武器：攻击 +3、攻速 +1、破甲 +1"},
        {"eq_iron_mail",    "王庭锁子甲",   EquipSlot::Armor,  Rarity::Uncommon,  9, 0, 0, 2, 0, 0, 0, "精良防具：生命 +9、护甲 +2"},
        {"eq_elf_feather",  "翡翠灵羽坠",   EquipSlot::Relic,  Rarity::Uncommon,  4, 1, 2, 0, 0, 0, 6, "精良饰品：攻速 +2、攻击 +1、回蓝 +6"},
        // Rare (Blue)
        {"eq_dwarf_musket", "铁炉秘银火铳", EquipSlot::Weapon, Rarity::Rare,      0, 5, 0, 0, 3, 0, 0, "稀有武器：攻击 +5、破甲 +3（石头人克星）"},
        {"eq_golem_plate",  "岩魔核盾甲",   EquipSlot::Armor,  Rarity::Rare,     14, 0, 0, 3, 0, 0, 0, "稀有防具：生命 +14、护甲 +3"},
        {"eq_rain_orb",     "暴雨潮汐宝珠", EquipSlot::Relic,  Rarity::Rare,      6, 2, 2, 0, 1, 0,10, "稀有饰品：雨灵珍宝！回蓝 +10、攻击 +2、攻速 +2"},
        // Epic (Purple)
        {"eq_demon_fang",   "暗夜恶魔角刃", EquipSlot::Weapon, Rarity::Epic,      4, 6, 2, 0, 2, 4, 0, "史诗武器：暗夜恶魔掉落！攻 +6、速 +2、破甲 +2、吸血 +4"},
        {"eq_dragon_scale", "烬翼火龙鳞甲", EquipSlot::Armor,  Rarity::Epic,     20, 2, 1, 4, 0, 0, 0, "史诗防具：火龙逆鳞锻造！生命 +20、护甲 +4、攻击 +2"},
        {"eq_witch_lantern","幽魂提灯挂坠", EquipSlot::Relic,  Rarity::Epic,     10, 3, 2, 1, 1, 3,14, "史诗饰品：回蓝 +14、吸血 +3、全维增强"},
        // Legendary (Gold)
        {"eq_void_breaker", "碎晶弑神大剑", EquipSlot::Weapon, Rarity::Legendary, 8, 9, 2, 1, 4, 5, 0, "传说神器！攻击 +9、破甲 +4、吸血 +5、生命 +8"},
        {"eq_aegis_crown",  "永耀晨星圣铠", EquipSlot::Armor,  Rarity::Legendary,28, 3, 1, 5, 0, 0,10, "传说神器！生命 +28、护甲 +5、攻 +3、回蓝 +10"},
        {"eq_dawnstar_gem", "艾琳的晨星吊坠",EquipSlot::Relic, Rarity::Legendary,16, 4, 3, 2, 2, 4,18, "传说神器！回蓝 +18、全属性大幅提升，寄托着公主的守护星光"}
    };
    for (int i = 0; i < (int)db.equipments.size(); ++i) db.equipIndex[db.equipments[i].id] = i;

    // ==================== 5 PLAYER MANUAL DRAG-AND-DROP SPELLS + MANA BAR (Req #7!) ====================
    db.spells = {
        {
            SpellKind::FlameMeteor, "spell_fire", "烈焰流星", 25, 1, 0, "火元素 · 地形燃烧",
            "范围火伤 7 点。首领、幼龙及裂岩守卫只受 1 点。离开哨站后每轮限用一次。",
            "【元素交互】命中【密林】立即点燃成烈火，次回合即化作可行走的焦土开辟奇袭通道！",
            "王庭古法卷轴。烈焰既可焚尽林中伏兵，也能烧出一条连重装步兵都可穿行的焦土走廊。",
            "fire_burn"
        },
        {
            SpellKind::TidalSurge, "spell_water", "潮汐涌流", 25, 1, 1, "水元素 · 黑曜石造桥",
            "潮浪造成 5 点伤害，减速并浸湿至下一轮结束。接冰可冻结，接雷可导电。",
            "【元素交互】浇向【熔岩】瞬间冷却凝结为可行走的【黑曜石之路】！并可扑灭林火。",
            "铁炉矮人与水灵签订的古老契约：当汹涌寒潮倾泻入火山熔浆，滚烫深渊便会化作通往敌酋老巢的漆黑坦途。",
            "water_obsidian"
        },
        {
            SpellKind::FrostNova, "spell_frost", "霜星冻结", 30, 1, 1, "冰元素 · 寒冰浮桥",
            "冰爆伤害 6 点，攻速减 3。消耗浸湿可追加 4 点伤害并冻结本轮行动。",
            "【元素交互】命中【河流】立刻凝结为【寒冰浮桥】，让地面主力直渡河岸！",
            "北境极寒奥术，既能冻结火龙烈焰，也能令湍急溪流瞬间化为行军冰桥。",
            "frost_cast"
        },
        {
            SpellKind::StormCall, "spell_storm", "雷霆召引", 35, 1, 2, "雷元素 · 雨暴增幅",
            "雷伤 9 点。消耗浸湿追加 6 点，向四格内的范围外敌军传导 7 点雷伤。",
            "【元素交互】在【风暴区】或【局部降雨】天气下触发导电暴击，额外 +5 真实雷伤！",
            "蛮锤山巅的雷神怒吼，在暴风雨中足以一击击穿 3×3 泰坦岩魔的厚重石壳。",
            "thunder_strike"
        },
        {
            SpellKind::StarlightWard, "spell_star", "星光启示", 30, 2, 3, "星晶圣法 · 破雾治愈",
            "点击立即释放：全域揭开【战争迷雾】，并为所有友军回复 7 血、刷新 +2 护盾！",
            "【战术奇效】在黑夜恶魔突袭或寻晶迷雾关中堪称扭转乾坤的底牌。",
            "由三枚星晶共鸣唤醒的王室秘法，让艾琳的微光短暂驱散笼罩大地的永夜。",
            "crystal_chime"
        }
    };

    // ==================== 6 CONSUMABLES ====================
    db.consumables = {
        {ConsumableKind::HolyElixir,    "elixir",  "圣光灵药", "为目标友军恢复 12 点生命并净化减速。", 4, true,  true,  "elixir_drink"},
        {ConsumableKind::TempestScroll, "tempest", "风暴卷轴", "不耗蓝！十字轰击 7 点无视护甲真伤。", 5, true,  false, "thunder_strike"},
        {ConsumableKind::DwarvenSnare,  "snare",   "矮人捕兽夹","布设陷阱禁锢首个踏入敌军 1 回合。", 3, true,  false, "snare_snap"},
        {ConsumableKind::WarhornBrew,   "warhorn", "号角战鼓", "本战全体友军攻击 +2、攻速 +1。", 5, false, false, "horn_battle"},
        {ConsumableKind::FrostFlask,    "frost",   "极寒霜瓶", "不耗蓝！3×3 冰冻减速敌军并破甲 -1。", 4, true,  false, "frost_cast"},
        {ConsumableKind::CrystalAegis,  "aegis",   "晶石护符", "孤王及周围友军本战招架 +3 并刷新护盾。", 5, false, false, "crystal_chime"}
    };

    // ==================== KINGDOM RUSH 1 STAR BLACKSMITH UPGRADE TREE (5 Branches x 3 Tiers!) ====================
    db.upgrades = {
        // Branch 0: 步兵盾墙 (Infantry)
        {0, 1, "铁壁锻甲",   1, 4, "所有步兵/骑士/傀儡 生命 +4、护甲 +1"},
        {0, 2, "反伤荆棘盾", 2, 6, "步兵类触发招架时反弹 3 点伤害给攻击者！"},
        {0, 3, "不屈王庭魂", 3, 9, "步兵类 生命 +8、攻击 +2，护甲再 +1"},
        // Branch 1: 远程神射 (Ranged)
        {1, 1, "淬毒羽箭",   1, 4, "所有火枪/游侠/狮鹫 攻击 +2、射程视野 +1"},
        {1, 2, "秘银穿甲弹", 2, 6, "远程与空骑类 破甲额外 +2（重甲噩梦）"},
        {1, 3, "鹰眼连射",   3, 9, "远程与空骑类 攻速 +2、攻击 +3"},
        // Branch 2: 奥术元素 (Arcane)
        {2, 1, "灵泉法脉",   1, 4, "所有法师/小精灵 攻击 +2、每回合额外回蓝 +6"},
        {2, 2, "元素增幅",   2, 6, "玩家手动拖拽魔法伤害 +3！"},
        {2, 3, "大魔导共鸣", 3, 9, "法力上限 +30、每回合额外回蓝 +10"},
        // Branch 3: 召唤巫术 (Summoner)
        {3, 1, "幽影壮大",   1, 4, "女巫召唤的【暗影小鬼】生命 +5、攻击 +2"},
        {3, 2, "灵魂收割",   2, 6, "我方召唤物阵亡时为孤王恢复 3 点生命并 +8 蓝量！"},
        {3, 3, "双影秘仪",   3, 9, "女巫首回合立刻召唤 1 只强化暗影小鬼！"},
        // Branch 4: 王室圣法 (Royal / Economy)
        {4, 1, "战利品搜寻", 1, 4, "每关胜利额外 +4 金币，装备掉率大幅提升"},
        {4, 2, "星晶视野",   2, 6, "全军战争迷雾视野 +1，守城关城堡血量 +15"},
        {4, 3, "王冠觉醒",   3, 9, "孤王艾德里克 生命 +12、攻击 +3、开局满蓝 100！"}
    };

    // ==================== 10 PROGRESSIVE REVEAL CAMPAIGN NODES + 1 RAIN MIRAGE ====================
    // Notice: Progressive Reveal — only Node 0 visible at start; beating each node unfurls new inked roads!
    db.mapNodes = {
        // ACT I: 翡翠荒林
        {
            0, 0, 0.09f, 0.54f, NodeKind::Battle, VictoryRule::EliminateAll, true, 0, 0, 0,
            "焦木哨站", "序幕 · 孤王破雾救旧部", "cg/comic_act1.png",
            "【第一章 · 破碎的余温】\n「陛下，我在这儿！」老队长的声音从浓烟后传来。两名劫匪堵住了通往囚笼的小路。\n\n孤王占据四格，无法穿过密林。将他移至前线，再用烈焰流星烧出通道。",
            "获胜条件：拨开战争迷雾，全歼劫匪并解救【王庭重步兵·罗兰】",
            "emerald_village", {1, 2},
            "enemy_goblin:9:3 enemy_goblin:10:6", "",
            "hero_footman", "焦木哨站囚笼解救",
            "铁笼断落！2×2 重步兵【老队长罗兰】举盾护在身前：「陛下，公主临走前让我转告您……别去追她。但老臣绝不能看着您孤身赴死！」"
        },
        {
            1, 0, 0.21f, 0.31f, NodeKind::Battle, VictoryRule::FindCrystal, true, 0, 0, -1,
            "迷雾密林古径", "上路岔口 · 寻获埋藏星晶", "cg/comic_act1.png",
            "【林中哭声】\n精灵斥候报信：密林深处埋藏着一块散落的星晶碎屑，但森林被哥布林与荒野巫婆占据。\n小巧思：2×2 重步兵无法穿过密林，但 1×1 【翡翠小精灵】可自由穿林，或直接拖拽【烈焰流星】烧穿密林！",
            "获胜条件：在战争迷雾中寻获并触碰【埋藏星晶】矿脉！（或全歼敌军）",
            "forest_crystal", {3},
            "enemy_goblin:7:2 enemy_witch:11:4 enemy_sapper:9:7", "",
            "hero_sprite", "迷雾古径星辉响应",
            "1×1 飞行斥候【翡翠小精灵】轻盈落在你肩头：「我能飞过树梢与河面，帮陛下驱散所有黑暗迷雾！」"
        },
        {
            2, 0, 0.22f, 0.74f, NodeKind::Battle, VictoryRule::DefendCastle, false, 30, 3, -1,
            "翡翠乡村渡口", "下路岔口 · 死守乡村要塞", "cg/comic_act1.png",
            "【守护炊烟】\n哥布林与狼骑兵沿着乡间河岸扑向尚未撤离的村镇要塞！河水阻隔了北侧侧翼，在村门前排兵布阵，守住要塞血条撑过 3 波猛攻！",
            "获胜条件：守护【乡村要塞】血条不归零，坚守击退 3 波敌军！",
            "village_defend", {3},
            "enemy_goblin:11:2 enemy_wolfrider:11:5", "enemy_sapper:12:3 enemy_goblin:12:7",
            "hero_witch", "乡村渡口暗影结盟",
            "1×1 召唤法师【秘影女巫·维斯珀】自雨雾走出：「守住活人可真不容易呢……让我召唤的小鬼们也来搭把手吧。」"
        },
        {
            3, 0, 0.33f, 0.52f, NodeKind::ActBoss, VictoryRule::BossLair, true, 0, 0, 1,
            "翡翠巨酋营寨", "第一章头目 · 哥布林巨人格鲁姆", "cg/comic_act1.png",
            "【失控的守林者】\n曾经温和的森林巨人格鲁姆因吞下翠绿风晶而陷入狂乱。河流隔开了正面阵地，烧穿树林或用远程火力压制他的 2×2 巨躯！\n\n★ 战后将解锁水元素魔法：【潮汐涌流】（可浇冷熔岩造黑曜石之路！）",
            "获胜条件：击败 2×2 章节头目【哥布林巨酋·格鲁姆】，夺回【翠绿风晶】！",
            "goblin_boss", {4, 5},
            "boss_goblin_giant:10:4 enemy_goblin:8:2 enemy_sapper:9:7", "",
            "hero_ranger", "翡翠营寨决战后加入",
            "格鲁姆倒下时泣声道出「公主把光分给了我们」。银月游侠收弓立誓加入，并递上第一枚星晶【翠绿风晶】！"
        },

        // ACT II: 裂岩山脉
        {
            4, 1, 0.44f, 0.30f, NodeKind::Battle, VictoryRule::FindCrystal, true, 0, 0, 2,
            "熔岩哭泣矿道", "上路巧思 · 水浇熔岩造黑曜石路！", "cg/comic_act2.png",
            "【裂岩的泪痕】\n滚烫的熔岩河横贯矿道，截断了通往埋藏晶脉与矮人孤军的唯一路径！\n★ 关卡巧思：手动拖拽【潮汐涌流】浇向熔岩，即可将熔岩凝结成可行走的【黑曜石之路】，直捣敌阵！\n★ 本关同步解锁：【霜星冻结】（可冻结河流造冰桥！）",
            "获胜条件：用水魔法铺出双格宽的桥，再让任意友军靠近对岸星晶。",
            "lava_obsidian", {6},
            "enemy_orc:10:2 enemy_sentinel:10:6 enemy_gargoyle:11:4", "",
            "hero_rifleman", "哭泣矿道解围加入",
            "黑曜石之路在滚滚白雾中成形！1×1 穿甲神射【矮人火枪手】高举火铳欢呼：「干得漂亮陛下！让我一枪轰碎前面那座石头人！」"
        },
        {
            5, 1, 0.45f, 0.72f, NodeKind::Event, VictoryRule::EliminateAll, false, 0, 0, -1,
            "铁炉古碑岔口", "下路奇遇 · 旧王朝的残碑抉择", "cg/comic_act2.png",
            "在裂岩山腰的废墟前，一块先王刻下的黑曜石碑与一队迷失的圣骑士残部出现在浓雾之中……",
            "抉择事件：揭开旧王朝秘辛并获取战友、星星或稀有装备",
            "emerald_village", {6}, "", "", "", "", ""
        },
        {
            6, 1, 0.56f, 0.49f, NodeKind::ActBoss, VictoryRule::BossLair, true, 0, 0, -1,
            "裂岩泰坦祭坛", "第二章头目 · 3×3 远古石头人", "cg/comic_act2.png",
            "【守护者的挽歌】\n横亘在熔岩裂谷尽头的 3×3 远古岩魔，胸口赫然刻着旧王国的国徽——它并非敌人，而是先王留下来封锁黑曜深渊的忠仆！为了救出公主，艾德里克不得不亲手摧毁王国最后的护盾……",
            "获胜条件：用水魔法跨过熔岩，以穿甲火力击败 3×3 头目【远古岩魔·石头人】！",
            "golem_boss", {7, 8},
            "boss_stone_golem:10:3 enemy_sentinel:8:1 enemy_gargoyle:9:7", "",
            "hero_paladin", "裂岩祭坛圣光誓约",
            "巨像轰然碎裂，铭文写着「陛下，请回头」。白银圣骑士沉默拭去泪水，携【琥珀地晶】正式并肩而行。"
        },

        // ACT III: 熔火龙脊
        {
            7, 2, 0.66f, 0.30f, NodeKind::Battle, VictoryRule::DefendCastle, false, 45, 3, 3,
            "风暴哨塔保卫战", "上路岔口 · 雷暴高地守城", "cg/comic_act3.png",
            "【灰烬与雷鸣】\n风暴肆虐山脊，熔火幼龙与暗影巫婆趁夜突袭前线哨塔！\n★ 新解锁手动魔法：【雷霆召引】—— 在风暴区或雨天劈落天雷可触发巨额导电真伤！",
            "获胜条件：守护【高地哨塔】血条不归零，顶住 3 波空陆混合进攻！",
            "cinder_storm", {9},
            "enemy_whelp:11:2 enemy_orc:11:5 enemy_witch:12:7", "enemy_whelp:12:3 enemy_shaman:12:6",
            "hero_archmage", "风暴哨塔秘法结盟",
            "1×1 控场巨匠【冰霜大法师】现身塔顶：「只有极寒冰霜能熄灭伊格尼萨的心火——愿助陛下一臂之力。」"
        },
        {
            8, 2, 0.67f, 0.72f, NodeKind::Battle, VictoryRule::EliminateAll, true, 0, 0, -1,
            "焦土龙翼隘口", "下路岔口 · 火山奇袭夺宝", "cg/comic_act3.png",
            "越过熔岩沟壑突袭暗影补给线！这里潜伏着高价值精锐，击败后必得丰厚金币与高品质装备掉落。",
            "获胜条件：拨开迷雾全歼龙脊精锐，赢取高额战利品！",
            "lava_obsidian", {9},
            "enemy_whelp:9:2 enemy_orc:10:4 enemy_shaman:11:7 enemy_gargoyle:8:6", "",
            "hero_griffin", "龙翼隘口天降空骑",
            "2×2 飞行猛将【狮鹫骑士】伴随雷鸣俯冲入列：「熔岩挡不住蛮锤的翅膀！」"
        },
        {
            9, 2, 0.77f, 0.49f, NodeKind::ActBoss, VictoryRule::BossLair, true, 0, 0, 4,
            "熔火龙巢之巅", "第三章头目 · 3×3 烬翼火龙", "cg/comic_act3.png",
            "【星辉之下的誓言】\n龙焰在裂隙边缘织成一道屏障。风里传来艾琳的声音：「哥哥，别让火熄灭。」\n伊格尼萨振翅落下，露出胸口忽明忽暗的赤红炎晶。\n★ 战后解锁终极圣法：【星光启示】（全域破雾 + 全队疗愈护盾！）",
            "获胜条件：击败 3×3 烈焰头目【烬翼火龙·伊格尼萨】，集齐三枚星晶！",
            "dragon_boss", {10},
            "boss_fire_dragon:10:3 enemy_whelp:8:1 enemy_shaman:9:7", "",
            "hero_golem", "龙巢绝境矮人驰援",
            "三枚星晶齐聚！铁炉堡最后的 2×2 重装杀器【铁炉攻城傀儡】轰鸣赶至，准备直面黑曜王座的终极宿命！"
        },

        // ACT IV: 黑曜王座 (FINAL BOSS!)
        {
            10, 3, 0.88f, 0.47f, NodeKind::FinalBoss, VictoryRule::BossLair, true, 0, 0, -1,
            "黑曜王座之巅", "终章决战 · 3×3 虚空霸主玛尔戈斯", "cg/comic_act4.png",
            "【王冠的代价 · 终章破晓】\n王座前，玛尔戈斯举剑行了一个古老的礼。艾德里克停住了脚步。那是小时候，只有他们兄弟俩才懂的暗号。\n「你来迟了。」面甲下的声音说。",
            "最终决战：击败 3×3 头目【虚空霸主·玛尔戈斯】，粉碎宿命牢笼，营救晨星公主！",
            "void_spire", {},
            "boss_void_overlord:10:3 enemy_deathknight:8:2 enemy_deathknight:8:6 enemy_shaman:11:1", "",
            "", "", ""
        },

        // BONUS RAIN MIRAGE NODE (Appears dynamically when Rainfall strikes the map!)
        {
            11, 1, 0.34f, 0.85f, NodeKind::RainMirage, VictoryRule::EliminateAll, true, 0, 0, -1,
            "雨夜秘境 · 潮灵祭坛", "降雨限定奇遇 · 必掉稀有/史诗装备！", "cg/comic_act2.png",
            "【暴雨催生的隐秘古坛】\n唯有在局部暴雨降临时才会显现的沉没神殿！2×2 稀有元素怪【暴雨潮汐元素】携带远古珍宝现身，雨天施放【雷霆召引】额外造成 5 点伤害！",
            "获胜条件：在倾盆大雨中击破【暴雨潮汐元素】，夺取稀世装备与巨额金币！",
            "rain_mirage", {},
            "enemy_rain_spirit:10:4 enemy_gargoyle:8:2 enemy_shaman:9:7", "",
            "", "", ""
        }
    };

    // ==================== STORY EVENTS ====================
    db.storyEvents = {
        {
            "ev_old_monument", "先王残碑与白银遗誓",
            "残破的黑曜石碑上刻着先王颤抖的字迹：「星晶非赐福，乃镇渊之枷。」一名伤痕累累的圣骑士跪在碑前，问你知晓代价后是否仍要前行。",
            {
                {"「我不会牺牲艾琳，也不会抛下任何一人！」（全军攻+1、获 2 颗铁匠铺★星星 + 稀有装备！）", "圣骑士深受触动，献出秘藏星辰锻印与稀世装备。", 0, 2, 0, 1, "", "", "eq_dwarf_musket"},
                {"资助修道院重燃圣火（花费 4 金币，招募【白银圣骑士】入列）", "白银圣骑士扛起金锤正式加入你的远征军！", -4, 0, 0, 0, "hero_paladin", "铁炉古碑立誓加入", ""},
                {"搜集碑下封印军费（+10 金币、全军生命 +4）", "沉甸甸的金币与星辉祝福助你整备酒馆与铁匠铺。", 10, 0, 4, 0, "", "", ""}
            }
        }
    };

    // ==================== TERRAIN & ELEMENTAL CHEMISTRY GUIDE (FOR BESTIARY TAB 4!) ====================
    db.terrainGuides = {
        {"【火】烈焰流星 × 密林", "密林 → 烈火焚林 → 焦土通路", "密林会阻挡 2×2 大型棋子通行。将【烈焰流星】拖拽到树林上，可点燃整片树林灼烧林中伏兵，次回合即化作焦土开辟奇袭大道！"},
        {"【水】潮汐涌流 × 熔岩", "熔岩深渊 → 黑曜石之路", "滚烫的熔岩无法步行跨越。将【潮汐涌流】拖拽浇在熔岩上，立刻冷却凝结成坚固的【黑曜石之路】，率领步兵与傀儡踏桥直捣敌酋老巢！"},
        {"【冰】霜星冻结 × 河流", "湍急河流 → 寒冰浮桥", "除小精灵、狮鹫与龙类外，地面部队无法渡河。拖拽【霜星冻结】至河面，即可凝出【寒冰浮桥】抢占渡口！"},
        {"【雷】雷霆召引 × 风暴 / 降雨", "导电增幅 +5 真实雷伤", "在【风暴区】或大地图触发【局部降雨】的关卡中施放【雷霆召引】，会激发导电暴击，轻松轰穿高甲石头人与暴雨潮灵！"},
        {"【雾】战争迷雾与视野", "推进探索 · 寻获埋藏星晶", "阴影迷雾遮蔽敌军与宝藏。派出 1×1 【翡翠小精灵】【银月游侠】侦察，或施放【星光启示】全域破雾！"},
        {"【夜】昼夜交替与局部降雨", "白昼 / 黄昏 / 黑夜 / 偶发暴雨", "每战结束时间推进一格。黑夜将降临 2×2【暗夜炎魔】（必掉稀有以上装备，也可在地图点击「营地安眠」跳过黑夜）；偶发局部降雨会催生【暴雨潮灵】与隐藏雨夜秘境！"}
    };

    // ==================== PROLOGUE & 5-SLIDE ENDING CG ====================
    db.prologueSlides = {
        {
            "cg/cg_prologue.png",
            "序章 · 王冠的代价",
            "血月升起的那一夜，王冠碎成三片。晨星公主艾琳消失在城楼的火光里。\n黎明前，国王在灰烬中捡到妹妹的吊坠。远处的哨站忽然响起三声号角。\n\n还有人活着。艾德里克拔出剑，独自走向迷雾。",
            11.0f, -0.02f, 0.02f, -0.01f, 0.01f, 1.02f, 1.12f
        }
    };

    db.endingSlides = {
        {
            "cg/cg_ending_1.png",
            "终章 · 第一幕 · 宿命终结",
            "面甲落地。十年前失踪的兄长，终于露出了自己的脸。\n「这一次，换你带她回家。」他松开剑，让晨光穿过了王座。",
            7.5f, -0.03f, 0.03f, 0.01f, -0.01f, 1.03f, 1.13f
        },
        {
            "cg/cg_ending_2.png",
            "终章 · 第二幕 · 众志重铸星晶",
            "翠绿风晶、琥珀地晶与赤红炎晶在穹顶旋舞交融。这一次，不再以孤魂为薪——人族、精灵、矮人、女巫与圣骑士的羁绊星火注入晶核，彻底击碎了禁锢艾琳的漆黑枷锁！",
            7.8f, 0.02f, -0.02f, 0.02f, -0.02f, 1.02f, 1.14f
        },
        {
            "cg/cg_ending_3.png",
            "终章 · 第三幕 · 晨星重逢",
            "满身战痕的艾德里克穿过漫天飘落的星光花瓣，稳稳握住了走下碎晶石台的晨星公主艾琳的双手。「这一次，哥哥没有再迟到。」",
            7.8f, -0.02f, 0.02f, -0.02f, 0.01f, 1.04f, 1.12f
        },
        {
            "cg/cg_ending_4.png",
            "终章 · 第四幕 · 凯旋归途",
            "老队长罗兰、小精灵、矮人火枪手、精灵游侠、秘影女巫、白银圣骑士、冰霜大法师与翱翔天际的狮鹫并肩护行。曾经孤身一人的国王，带着由羁绊与牺牲铸就的传奇军团，迎着真正的黎明重返白石王城。",
            8.5f, -0.035f, 0.035f, 0.0f, -0.01f, 1.02f, 1.12f
        },
        {
            "cg/title_bg.png",
            "尾声 · 碎晶纪元终结",
            "永夜已尽，王冠不再索取泪水。\n\n感谢游玩《王棋远征：碎晶纪元》\n王棋远征制作组   ·   配乐  Kevin MacLeod",
            10.0f, 0.0f, 0.0f, 0.02f, -0.02f, 1.04f, 1.09f
        }
    };

    // ==================== 14 STEAM-STYLE ACHIEVEMENTS & CLASSIC EASTER EGGS (V3.0!) ====================
    db.achievements = {
        {"ach_bonfire_lit",      "薪火相传", "在远征地图山麓点燃隐秘的螺旋剑篝火", "隐秘彩蛋：细看世界地图山腰处的微弱火光", "火", true},
        {"ach_hollow_bench",     "林间旅人",              "在翡翠密林中找到铁艺长椅小憩片刻",   "隐秘彩蛋：翡翠荒林西南方似有一张孤寂长椅", "椅", true},
        {"ach_kr_sheep",         "老铁匠的绵羊",            "连点草地偷懒的白色小绵羊 5 次",       "隐秘彩蛋：翡翠草地上有只眼神狡黠的小绵羊", "羊", true},
        {"ach_one_ring",         "熔岩中的指环",   "在熔岩裂谷边缘发现闪烁的古老金戒",       "隐秘彩蛋：熔岩战场裂谷边缘似乎闪着金光",   "戒", true},
        {"ach_frostmourne",      "北境的誓约",     "触碰北境雪岩中的寒冰符文巨剑",     "隐秘彩蛋：北境寒崖之上斜插着一柄霜蓝巨剑", "霜", true},
        {"ach_moon_secret",      "冷月之秘",                "在开始界面触碰夜空弯月，听见星晶的远古回响",               "隐秘彩蛋：抬头凝望主界面那轮孤寂的弯月",   "月", true},
        {"ach_obsidian_builder", "黑曜石建筑师",            "施放【潮汐涌流】将熔岩凝结为可行走的【黑曜石之路】",       "用元素魔法改造熔岩地形",                   "曜", false},
        {"ach_forest_pyro",      "烈焰开道",                "施放【烈焰流星】焚烧密林开辟焦土通路",                     "用火元素魔法点燃战场密林",                 "焚", false},
        {"ach_witch_legion",     "幽影军团",                "在战场中通过女巫召唤【暗影小鬼】并肩作战",                 "派遣召唤法师进入战斗",                     "影", false},
        {"ach_three_stars",      "三星统帅",                "以 3★ 满星评价完美攻克任意战斗关卡",                       "保持孤王与要塞高血量赢得胜利",             "星", false},
        {"ach_night_slayer",     "不眠之夜",                "拒绝营地安眠，在黑夜战场迎战并斩杀 2×2【暗夜炎魔】",       "于黑夜时分出征并击败暗夜恶魔",             "夜", false},
        {"ach_rain_hunter",      "雨中捉灵",                "在局部降雨或雨夜秘境中击败 2×2【暴雨潮汐元素】",           "于暴雨关卡击败稀有的暴雨潮灵",             "雨", false},
        {"ach_tavern_gambler",   "千金求贤",                "在王国酒馆招募一名【稀有/史诗/传说】词条战友",             "刷新酒馆并重金礼聘高阶词条英雄",           "贤", false},
        {"ach_crown_dawn",       "晨星破晓",                "击败 3×3 虚空霸主玛尔戈斯，击碎牢笼迎回晨星公主！",         "完成四章主线远征，见证终章结局",           "冠", false}
    };
    for (int i = 0; i < (int)db.achievements.size(); ++i) db.achievementIndex[db.achievements[i].id] = i;

    return db;
}

} // namespace crown
