#pragma once
#include "game_data.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <random>
#include <set>
#include <sstream>
#include <fstream>
#include <filesystem>

namespace crown {

struct Vec2i {
    int x = 0, y = 0;
    bool operator==(const Vec2i& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Vec2i& o) const { return !(*this == o); }
};

inline bool inBoard(Vec2i p) { return p.x >= 0 && p.x < BOARD_W && p.y >= 0 && p.y < BOARD_H; }
inline bool inBoardRect(int x, int y, int size) {
    return x >= 0 && y >= 0 && x + size <= BOARD_W && y + size <= BOARD_H;
}
inline int chebyshev(Vec2i a, Vec2i b) { return std::max(std::abs(a.x - b.x), std::abs(a.y - b.y)); }
inline int manhattan(Vec2i a, Vec2i b) { return std::abs(a.x - b.x) + std::abs(a.y - b.y); }

// Minimum Chebyshev distance between footprint box A (ax..ax+as-1) and box B (bx..bx+bs-1)
inline int boxChebyshev(int ax, int ay, int as, int bx, int by, int bs) {
    int dx = 0;
    if (ax + as - 1 < bx) dx = bx - (ax + as - 1);
    else if (bx + bs - 1 < ax) dx = ax - (bx + bs - 1);
    int dy = 0;
    if (ay + as - 1 < by) dy = by - (ay + as - 1);
    else if (by + bs - 1 < ay) dy = ay - (by + bs - 1);
    return std::max(dx, dy);
}

inline int boxPointChebyshev(int ax, int ay, int as, Vec2i p) {
    return boxChebyshev(ax, ay, as, p.x, p.y, 1);
}

struct OwnedEquip {
    int instanceId = 0;
    std::string defId;
    int equippedHeroUid = -1; // -1 = in backpack!
};

struct RosterUnit {
    int uid = 0;
    std::string archetypeId;
    int homeX = 1, homeY = 4;
    int affixIdx = 0; // Index into db.affixes (Rare/Epic/Legendary Tavern rolls!)
    int bonusHp = 0;
    int bonusAtk = 0;
    int bonusGuard = 0;
    int bonusSpeed = 0;
    int bonusPierce = 0;
    int lifesteal = 0;
    std::string origin;
    int equipWeapon = -1; // OwnedEquip.instanceId
    int equipArmor  = -1;
    int equipRelic  = -1;
};

struct TavernCandidate {
    std::string archetypeId;
    int affixIdx = 0;
    int price = 5;
    bool hired = false;
};

struct BattleUnit {
    int uid = 0;
    std::string archetypeId;
    bool enemy = false;
    bool isBoss = false;
    bool isSummon = false;
    bool isFlying = false;
    bool isRareSpecial = false;
    int size = 1; // Footprint 1x1, 2x2, or 3x3!
    int x = 0, y = 0; // Top-left tile of footprint!

    // Smooth visual world coordinates for WADDLING walk (Req #6!)
    float visX = 0.0f, visY = 0.0f;
    float hopHeight = 0.0f;
    float rollDeg = 0.0f;
    float scaleX = 1.0f, scaleY = 1.0f;
    float flashTimer = 0.0f;
    float attackLungeX = 0.0f, attackLungeY = 0.0f;
    bool stepSfxToggle = false;

    int hp = 10, maxHp = 10;
    int atk = 4, speed = 5, guard = 2;
    int vision = 4;
    int armorPierce = 0, healPower = 0, chillAmount = 0, lifesteal = 0;
    int chillDebuff = 0, guardDebuff = 0;
    bool parryReady = true;
    bool snared = false;
    int wetUntil = 0;
    int frozenTurn = 0;

    bool resistsFire() const {
        return isBoss || archetypeId == "enemy_whelp" || archetypeId == "enemy_sentinel";
    }
    bool bossPhase2 = false;
    int summonCooldown = 1; // Normal witches summon every 2 turns (Turn 2, 4, ...); Summoner T3 unlocks Turn 1!
    Rarity rarity = Rarity::Common;
    std::string affixName;
    std::string origin;

    // Commander manual order! (Req #5)
    bool hasOrder = false;
    Vec2i orderTile{-1, -1};
    int orderTargetUid = -1;

    bool alive() const { return hp > 0; }
    int effSpeed() const { return std::max(1, speed - chillDebuff); }
    int effGuard() const { return std::max(0, guard - guardDebuff); }
    float centerX() const { return visX + size * 0.5f; }
    float centerY() const { return visY + size * 0.5f; }
    bool occupies(Vec2i p) const {
        return p.x >= x && p.x < x + size && p.y >= y && p.y < y + size;
    }
};

struct AttackIntent {
    int attackerUid = -1;
    bool enemy = false;
    Vec2i primaryTarget{0, 0};
    std::vector<Vec2i> cells;
    int atk = 0, speed = 0, armorPierce = 0, healPower = 0, chillAmount = 0;
    AttackPattern pattern = AttackPattern::FrontFan3;
};

struct WalkStepAnim {
    int uid = -1;
    std::vector<Vec2i> path;
    int stepIdx = 0;
    float stepProgress = 0.0f;
    bool soundPlayedHalf = false;
    bool soundPlayedEnd = false;
};

struct FloatingText {
    float x = 0, y = 0;
    std::string text;
    float r = 1, g = 1, b = 1;
    float age = 0, maxAge = 1.15f;
};

struct BoardVFX {
    enum Kind { SlashArc, Projectile, NovaRing, FlameBeam, DustPuff, HealRing, LightningBolt, ShieldSpark, WaterWave, FrostBurst, SummonCircle };
    Kind kind = SlashArc;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float r = 1, g = 1, b = 1;
    float age = 0, maxAge = 0.5f;
    float radius = 0.8f;
};

struct ConsumableItem {
    ConsumableKind kind;
    int count = 1;
};

enum class ScreenMode {
    Title,
    Prologue,
    WorldMap,
    Battle,
    EndingCG
};

enum class BattlePhase {
    Prep,
    MoveWaddle,
    TacticalWindow,
    StrikeResolve,
    Victory,
    Defeat
};

enum class Lesson { Off, Move, Ignite, March, Strike };

enum class OverlayKind {
    CrownChoice,
    ConfirmNew,
    None,
    EscSettings,
    Bestiary,
    Achievements,  // Steam-style Achievement & Easter Egg Showcase! (V3.0!)
    StageBriefing, // Kingdom Rush pre-stage comic + map story + unlocked spell card!
    Tavern,        // World map persistent Tavern (recruit + refresh + rare affixes!)
    Blacksmith,    // World map persistent Kingdom Rush 1 Star Upgrade Tree!
    Backpack,      // 造梦西游4 5-rarity Equipment Inventory & Hero Equip!
    StoryEvent,
    VictorySpoils  // Stars, Gold, Dropped Loot, Newly Rescued Hero!
};

struct AchievementToast {
    std::string id;
    std::string title;
    std::string desc;
    std::string badgeTag;
    float elapsed = 0.0f;
    float duration = 4.5f; // 0..0.42s slide IN, 0.42..3.95s hold, 3.95..4.5s slide OUT!
};

struct UserSettings {
    float gameSpeed = 1.0f;
    float masterVol = 0.85f;
    float bgmVol = 0.55f;
    float sfxVol = 0.85f;
    bool muted = false;
    bool autoPauseTactical = false;
    bool showHpBars = true;
    bool showCoords = false;
    bool fullscreen = false;
};

struct GameState {
    GameDatabase db;
    std::mt19937 rng{20261228};

    ScreenMode screen = ScreenMode::Title;
    OverlayKind overlay = OverlayKind::None;
    BattlePhase battlePhase = BattlePhase::Prep;
    UserSettings settings;

    int terrainChanges = 0, combos = 0, spellDamage = 0;
    int lastFireTurn = -1;
    bool crownUsed = false;
    Vec2i danger{-1,-1};
    int dangerBoss = -1;
    int endingChoice = 0;

    bool canUniteKingdom() const {
        return clearedNodes.count(1) && clearedNodes.count(2) && clearedNodes.count(4) && clearedNodes.count(5);
    }

    void chooseEnding(int choice) {
        if (choice < 0 || choice > 2 || (choice == 2 && !canUniteKingdom())) return;
        endingChoice = choice;
        cgSlideIdx = 0;
        cgElapsed = cgFlipProgress = 0;
        cgPrevSlideIdx = -1;
        screen = ScreenMode::EndingCG;
        overlay = OverlayKind::None;
    }

    // Campaign progression
    int gold = 10;
    int stars = 1;           // Kingdom Rush 1 Stars spent in Blacksmith!
    int totalStarsEarned = 1;
    int score = 0;
    int armyCap = 8;
    int nextUid = 1;
    int nextEquipInstId = 1;
    int globalAtkBonus = 0;
    int globalHpBonus = 0;
    int crystalsCollected = 0;
    int currentAct = 0;
    int currentNodeId = -1;
    int briefingNodeId = -1;
    std::set<int> clearedNodes;
    std::set<int> unlockedNodes;
    std::unordered_map<int, int> nodeStars; // nodeId -> 1..3 stars earned!

    // Day/Night & Weather (Req #9!)
    TimeOfDay timeOfDay = TimeOfDay::Day;
    float visualTimeOfDay = 1.0f; // Smoothly lerps 0..4 for world map lighting!
    std::set<int> rainNodes;      // Localized rain nodes on world map!
    bool rainMirageActive = false;

    // Encounter-Gated Bestiary (Req #3 & #7!)
    std::set<std::string> discoveredUnits;
    std::set<int> unlockedSpells; // SpellKind ints!
    int unreadBestiaryAlerts = 0;
    std::string bestiaryAlertBanner;
    float bestiaryAlertTimer = 0.0f;

    // Blacksmith Upgrade Tiers (5 branches, each 0..3)
    int upgradeTier[5] = {0, 0, 0, 0, 0};

    // Army, Backpack & Tavern
    std::vector<RosterUnit> roster;
    std::vector<OwnedEquip> inventory;
    std::vector<ConsumableItem> belt;
    std::vector<TavernCandidate> tavernPool;
    int tavernRefreshCost = 2;
    int backpackSelectedHeroUid = -1;
    int backpackPage = 0;
    static constexpr int itemsPerPage = 12;
    float briefingTime = 0;

    // Active 14x10 Battlefield
    TerrainType terrain[BOARD_H][BOARD_W]{};
    int burnTimer[BOARD_H][BOARD_W]{};
    bool fogVisible[BOARD_H][BOARD_W]{};
    bool fogExplored[BOARD_H][BOARD_W]{};
    bool battleHasFog = true;
    bool fogDispelled = false;
    bool battleIsNight = false;
    bool battleIsRain = false;
    VictoryRule victoryRule = VictoryRule::EliminateAll;
    int castleHp = 0, castleMaxHp = 0;
    int defendWaveCur = 1, defendWaveMax = 3;
    Vec2i crystalTile{-1, -1};
    bool crystalClaimed = false;

    // Player Manual Spells & Mana Bar (Req #7!)
    int mana = 60, maxMana = 100;
    int draggingSpellIdx = -1;   // -1 none, 0..4 actively dragging/aiming player spell!
    int activeConsumableSlot = -1;

    // Battle Flow
    int turn = 1;
    bool paused = false;
    bool sidestepUsed = false;
    int selectedUnitUid = -1;
    int hoveredUnitUid = -1;
    std::vector<BattleUnit> units;
    std::vector<Vec2i> snares;
    std::vector<AttackIntent> intents;
    std::queue<WalkStepAnim> walkQueue;
    WalkStepAnim activeWalk;
    bool hasActiveWalk = false;
    float phaseTimer = 0.0f;
    float strikeTimer = 0.0f;
    float hitstopTimer = 0.0f;
    float shakeTimer = 0.0f;
    float shakeAmp = 0.0f;
    int activeStrikeIdx = -1;
    std::vector<FloatingText> floatTexts;
    std::vector<BoardVFX> vfx;
    std::string toastText;
    float toastTimer = 0.0f;

    // Victory Spoils & Events
    int lastStarsWon = 3;
    int lastGoldWon = 0;
    std::vector<std::string> lastLootNames;
    std::string lastRescueTitle, lastRescueBody, lastRescueSprite;
    std::string lastVictorySummary;
    std::string activeEventId, eventResultText;
    bool eventResolved = false;

    // Bestiary Flipping Book UI state (5 Chapters!) (V3.0!)
    int bestiaryTab = 0; // 0=Allies, 1=Enemies&Bosses, 2=Spells, 3=Terrain&Weather, 4=Comics&Chronicle
    int bestiarySelectedIdx = 0;
    int bookPage = 0;         // Spread page inside current chapter (6 portrait frames per page!)
    float bookFlipAnim = 0.0f; // 1.0 -> 0.0 smooth page-turn animation across leather spine!
    int bookFlipDir = 1;       // +1 forward, -1 backward

    // Steam-Style Achievements & Hidden Scene Easter Eggs! (V3.0!)
    std::set<std::string> unlockedAchievements;
    std::queue<AchievementToast> achQueue;
    AchievementToast activeAchToast;
    bool hasActiveAchToast = false;
    bool pendingAchDing = false;
    int sheepClickCount = 0;
    float sheepBounceTimer = 0.0f;
    bool sheepPopped = false;
    bool bonfireLit = false;
    bool hollowBenchRested = false;
    bool oneRingFound = false;
    bool frostmourneClicked = false;

    // CG Player state
    int cgSlideIdx = 0;
    float cgElapsed = 0.0f;
    float cgFlipProgress = 0.0f;
    int cgPrevSlideIdx = -1;
    bool hasSaveFile = false;
    bool previewPrologue = false;
    bool readOnlyDemo = false;
    bool saveFailed = false;
    bool invalidSave = false;
    Lesson lesson = Lesson::Off;

    void finishPrologue() {
        screen = previewPrologue ? ScreenMode::Title : ScreenMode::WorldMap;
        previewPrologue = false;
    }

    void requestCampaign() {
        if (hasSaveFile || invalidSave) overlay = OverlayKind::ConfirmNew;
        else startNewCampaign();
    }

    bool resolveEvent(const StoryEventChoice& choice) {
        if (overlay != OverlayKind::StoryEvent || eventResolved || clearedNodes.count(currentNodeId)) return false;
        const auto& node = db.mapNodes.at(currentNodeId);
        if (node.kind != NodeKind::Event || gold + choice.goldDelta < 0) return false;
        if (!choice.recruitUnitId.empty() && !recruitHero(choice.recruitUnitId, choice.recruitOrigin)) return false;
        gold += choice.goldDelta;
        stars += choice.starDelta;
        totalStarsEarned += choice.starDelta;
        globalHpBonus += choice.hpBonusAll;
        globalAtkBonus += choice.atkBonusAll;
        if (!choice.grantEquipId.empty()) grantEquipment(choice.grantEquipId);
        eventResultText = choice.outcomeText;
        eventResolved = true;
        clearedNodes.insert(currentNodeId);
        unlockedNodes.insert(node.nextNodes.begin(), node.nextNodes.end());
        saveProgress();
        return true;
    }

    void skipLesson() {
        if (lesson == Lesson::Strike && !settings.autoPauseTactical) paused = false;
        lesson = Lesson::Off;
    }

    void initDatabase() {
        db = buildGameDatabase();
        discoveredUnits.insert("hero_king");
        discoveredUnits.insert("princess_elara");
        unlockedSpells.insert((int)SpellKind::FlameMeteor);
        if (!readOnlyDemo) loadAchievementsGlobal();
    }

    bool unlockAchievement(const std::string& achId) {
        const AchievementDef* def = db.findAchievement(achId);
        if (!def || unlockedAchievements.count(achId)) return false;
        unlockedAchievements.insert(achId);
        achQueue.push({def->id, def->title, def->desc, def->badgeTag, 0.0f, 4.5f});
        saveAchievementsGlobal();
        return true;
    }

    void updateAchievementToasts(float rawDt) {
        if (sheepBounceTimer > 0.0f) sheepBounceTimer = std::max(0.0f, sheepBounceTimer - rawDt);
        if (bookFlipAnim > 0.0f) bookFlipAnim = std::max(0.0f, bookFlipAnim - rawDt * 2.8f);
        if (!hasActiveAchToast && !achQueue.empty()) {
            activeAchToast = achQueue.front();
            achQueue.pop();
            hasActiveAchToast = true;
            pendingAchDing = true;
        }
        if (hasActiveAchToast) {
            activeAchToast.elapsed += rawDt;
            if (activeAchToast.elapsed >= activeAchToast.duration) {
                hasActiveAchToast = false;
            }
        }
    }

    void triggerBookFlip(int dir) {
        bookFlipDir = (dir >= 0) ? 1 : -1;
        bookFlipAnim = 1.0f;
    }

    void saveAchievementsGlobal() {
        if (readOnlyDemo) return;
        std::ofstream f("achievements_v3.tmp");
        if (!f) return;
        f << unlockedAchievements.size() << "\n";
        for (const auto& id : unlockedAchievements) f << id << "\n";
        f.close();
        std::error_code error;
        if (f) std::filesystem::rename("achievements_v3.tmp", "achievements_v3.dat", error);
        if (!f || error) saveFailed = true;
    }

    void loadAchievementsGlobal() {
        std::ifstream f("achievements_v3.dat");
        if (!f) return;
        size_t n = 0;
        if (!(f >> n) || n > db.achievements.size()) return;
        std::string line; std::getline(f, line);
        for (size_t i = 0; i < n; ++i) {
            std::getline(f, line);
            if (!line.empty() && db.findAchievement(line)) unlockedAchievements.insert(line);
        }
    }

    void showToast(const std::string& msg) {
        toastText = msg;
        toastTimer = 3.0f;
    }

    bool discoverUnit(const std::string& archId, bool silent = false) {
        if (discoveredUnits.count(archId)) return false;
        discoveredUnits.insert(archId);
        if (!silent) {
            const auto& arch = db.getUnit(archId);
            unreadBestiaryAlerts++;
            bestiaryAlertBanner = "新图鉴解锁：【" + arch.name + "】已收录！按 [B] 查看弱点与应对";
            bestiaryAlertTimer = 5.0f;
        }
        return true;
    }

    int calcManaRegen() const {
        int r = 25;
        if (upgradeTier[(int)UnitCategory::Arcane] >= 1) r += 6;
        if (upgradeTier[(int)UnitCategory::Arcane] >= 3) r += 10;
        for (const auto& eq : inventory) {
            if (eq.equippedHeroUid >= 0) r += db.getEquip(eq.defId).bonusManaRegen;
        }
        return r;
    }

    int calcMaxMana() const {
        return 100 + (upgradeTier[(int)UnitCategory::Arcane] >= 3 ? 30 : 0);
    }

    void addConsumable(ConsumableKind kind, int qty = 1) {
        for (auto& item : belt) if (item.kind == kind) { item.count += qty; return; }
        if (belt.size() < 4) belt.push_back({kind, qty});
        else belt.back().count += qty;
    }

    bool consumeBeltSlot(int slot) {
        if (slot < 0 || slot >= (int)belt.size()) return false;
        belt[slot].count--;
        if (belt[slot].count <= 0) belt.erase(belt.begin() + slot);
        activeConsumableSlot = -1;
        return true;
    }

    std::string grantEquipment(const std::string& eqDefId) {
        OwnedEquip oe;
        oe.instanceId = nextEquipInstId++;
        oe.defId = eqDefId;
        oe.equippedHeroUid = -1;
        inventory.push_back(oe);
        backpackPage = (int(inventory.size()) - 1) / itemsPerPage;
        const auto& def = db.getEquip(eqDefId);
        return "[" + rarityName(def.rarity) + "] " + def.name;
    }

    std::string rollRandomEquipment(Rarity minRarity) {
        std::vector<std::string> pool;
        int roll = std::uniform_int_distribution<int>(0, 99)(rng);
        Rarity target = minRarity;
        if (roll < 8) target = Rarity::Legendary;
        else if (roll < 24) target = std::max(minRarity, Rarity::Epic);
        else if (roll < 52) target = std::max(minRarity, Rarity::Rare);
        else if (roll < 82) target = std::max(minRarity, Rarity::Uncommon);
        for (const auto& eq : db.equipments) {
            if (eq.rarity == target) pool.push_back(eq.id);
        }
        if (pool.empty()) pool.push_back(db.equipments[0].id);
        std::string pick = pool[std::uniform_int_distribution<int>(0, (int)pool.size() - 1)(rng)];
        return grantEquipment(pick);
    }

    void equipItemToHero(int equipInstanceId, int heroUid) {
        OwnedEquip* targetEq = nullptr;
        for (auto& eq : inventory) if (eq.instanceId == equipInstanceId) { targetEq = &eq; break; }
        RosterUnit* hero = nullptr;
        for (auto& r : roster) if (r.uid == heroUid) { hero = &r; break; }
        if (!targetEq || !hero) return;

        // Unequip from previous hero if worn
        if (targetEq->equippedHeroUid >= 0) {
            for (auto& r : roster) {
                if (r.equipWeapon == equipInstanceId) r.equipWeapon = -1;
                if (r.equipArmor  == equipInstanceId) r.equipArmor  = -1;
                if (r.equipRelic  == equipInstanceId) r.equipRelic  = -1;
            }
        }

        const auto& def = db.getEquip(targetEq->defId);
        int* slotPtr = (def.slot == EquipSlot::Weapon) ? &hero->equipWeapon
                     : (def.slot == EquipSlot::Armor)  ? &hero->equipArmor
                     : &hero->equipRelic;
        if (*slotPtr >= 0) {
            for (auto& eq : inventory) if (eq.instanceId == *slotPtr) eq.equippedHeroUid = -1;
        }
        *slotPtr = equipInstanceId;
        targetEq->equippedHeroUid = heroUid;
    }

    void unequipItem(int equipInstanceId) {
        for (auto& eq : inventory) if (eq.instanceId == equipInstanceId) eq.equippedHeroUid = -1;
        for (auto& r : roster) {
            if (r.equipWeapon == equipInstanceId) r.equipWeapon = -1;
            if (r.equipArmor  == equipInstanceId) r.equipArmor  = -1;
            if (r.equipRelic  == equipInstanceId) r.equipRelic  = -1;
        }
    }

    void rollTavernPool() {
        tavernPool.clear();
        std::vector<std::string> heroes = {
            "hero_footman", "hero_sprite", "hero_rifleman", "hero_ranger",
            "hero_witch", "hero_griffin", "hero_paladin", "hero_archmage", "hero_golem"
        };
        std::shuffle(heroes.begin(), heroes.end(), rng);
        for (int i = 0; i < 4; ++i) {
            TavernCandidate c;
            c.archetypeId = heroes[i];
            const auto& arch = db.getUnit(c.archetypeId);
            // Roll Rare Affix chance! Higher acts increase rare roll rate!
            int r = std::uniform_int_distribution<int>(0, 99)(rng);
            int actBonus = currentAct * 7;
            if (r < 6 + actBonus / 2) c.affixIdx = 6;       // Legendary!
            else if (r < 20 + actBonus) c.affixIdx = (r % 2 == 0) ? 4 : 5; // Epic!
            else if (r < 48 + actBonus) c.affixIdx = (r % 2 == 0) ? 2 : 3; // Rare!
            else if (r < 75) c.affixIdx = 1;                // Uncommon
            else c.affixIdx = 0;                            // Common
            c.price = arch.cost + db.affixes[c.affixIdx].extraCost;
            tavernPool.push_back(c);
        }
    }

    void refreshWeather() {
        rainNodes.clear();
        rainMirageActive = false;
        // Pick 1-2 unlocked or frontier nodes to experience localized rainfall!
        std::vector<int> cands;
        for (int nid : unlockedNodes) {
            if (nid != 11 && db.mapNodes[nid].kind != NodeKind::FinalBoss) cands.push_back(nid);
        }
        if (!cands.empty() && std::uniform_int_distribution<int>(0, 99)(rng) < 70) {
            int pick = cands[std::uniform_int_distribution<int>(0, (int)cands.size() - 1)(rng)];
            rainNodes.insert(pick);
            // Local rainfall can summon the secret Rain Mirage bonus stage after Act I!
            if (clearedNodes.count(0) > 0) {
                rainMirageActive = true;
                unlockedNodes.insert(11);
            }
        }
    }

    void advanceTimeOfDay() {
        int next = ((int)timeOfDay + 1) % 4;
        timeOfDay = (TimeOfDay)next;
        refreshWeather();
    }

    void sleepSkipNight() {
        if (timeOfDay != TimeOfDay::Night && timeOfDay != TimeOfDay::Dusk) return;
        timeOfDay = TimeOfDay::Dawn;
        refreshWeather();
        showToast("营地安眠至黎明：已安全避开黑夜恶魔出没！");
    }

    bool recruitHero(const std::string& archId, const std::string& originStr, int affixIdx = 0) {
        if ((int)roster.size() >= armyCap) return false;
        const auto& arch = db.getUnit(archId);
        const auto& af = db.affixes[std::clamp(affixIdx, 0, (int)db.affixes.size() - 1)];
        RosterUnit ru;
        ru.uid = nextUid++;
        ru.archetypeId = archId;
        ru.affixIdx = affixIdx;
        ru.bonusHp = af.bonusHp;
        ru.bonusAtk = af.bonusAtk;
        ru.bonusSpeed = af.bonusSpeed;
        ru.bonusGuard = af.bonusGuard;
        ru.bonusPierce = af.bonusPierce;
        ru.lifesteal = af.lifesteal;
        ru.origin = originStr;
        // Find nice home spot on left deployment flank (cols 0..4, rows 1..8)
        ru.homeX = (arch.footprint >= 2) ? 2 : 0;
        ru.homeY = 1 + ((int)roster.size() * 2) % 7;
        roster.push_back(ru);
        discoverUnit(archId, false);
        if (backpackSelectedHeroUid < 0) backpackSelectedHeroUid = ru.uid;
        return true;
    }

    void startNewCampaign() {
        invalidSave = false;
        previewPrologue = false;
        sheepClickCount = 0;
        sheepPopped = bonfireLit = hollowBenchRested = oneRingFound = frostmourneClicked = false;
        draggingSpellIdx = activeConsumableSlot = -1;
        lesson = Lesson::Off;
        toastTimer = 0;
        rng.seed(20261228);
        gold = 10;
        stars = 2; // Start with 2 starter stars so player can try the Blacksmith right away!
        totalStarsEarned = 2;
        score = 0;
        nextUid = 1;
        nextEquipInstId = 1;
        globalAtkBonus = 0;
        globalHpBonus = 0;
        crystalsCollected = 0;
        currentAct = 0;
        currentNodeId = -1;
        briefingNodeId = -1;
        clearedNodes.clear();
        unlockedNodes.clear();
        nodeStars.clear();
        unlockedNodes.insert(0);
        for (int i = 0; i < 5; ++i) upgradeTier[i] = 0;

        timeOfDay = TimeOfDay::Day;
        visualTimeOfDay = 1.0f;
        rainNodes.clear();
        rainMirageActive = false;

        roster.clear();
        inventory.clear();
        belt.clear();
        discoveredUnits.clear();
        unlockedSpells.clear();
        unreadBestiaryAlerts = 0;
        bestiaryAlertBanner.clear();
        bestiaryAlertTimer = 0.0f;

        // SOLO KING START (Req #2!) with 2x2 footprint!
        RosterUnit king;
        king.uid = nextUid++;
        king.archetypeId = "hero_king";
        king.homeX = 1;
        king.homeY = 4;
        king.affixIdx = 0;
        king.origin = "初阵孤王 · 星晶遗脉";
        roster.push_back(king);
        backpackSelectedHeroUid = king.uid;

        // Encounter-gated Bestiary starts lean: only King & Princess known!
        discoveredUnits.insert("hero_king");
        discoveredUnits.insert("princess_elara");
        unlockedSpells.insert((int)SpellKind::FlameMeteor);

        // Starter consumables + 1 starter heirloom weapon in backpack so Backpack is immediately testable!
        addConsumable(ConsumableKind::HolyElixir, 2);
        addConsumable(ConsumableKind::DwarvenSnare, 1);
        addConsumable(ConsumableKind::TempestScroll, 1);
        grantEquipment("eq_rust_sword");

        rollTavernPool();
        overlay = OverlayKind::None;
        cgSlideIdx = 0; cgElapsed = 0; cgFlipProgress = 0; cgPrevSlideIdx = -1;
        screen = ScreenMode::Prologue;
        saveProgress();
    }

    // ==================== 14x10 LIVING TERRAIN PRESETS ====================
    void buildTerrainForPreset(const std::string& preset) {
        for (int y = 0; y < BOARD_H; ++y) {
            for (int x = 0; x < BOARD_W; ++x) {
                terrain[y][x] = TerrainType::Grass;
                burnTimer[y][x] = 0;
                fogVisible[y][x] = !battleHasFog;
                fogExplored[y][x] = !battleHasFog;
            }
        }
        crystalTile = {-1, -1};
        crystalClaimed = false;

        if (preset == "emerald_village") {
            for (int x = 0; x < BOARD_W; ++x) { terrain[4][x] = TerrainType::Village; terrain[5][x] = TerrainType::Village; }
            for (int y : {0, 1, 8, 9}) for (int x = 5; x <= 10; ++x) terrain[y][x] = TerrainType::Forest;
            terrain[2][6] = terrain[3][6] = terrain[6][7] = terrain[7][7] = TerrainType::Forest;
        } else if (preset == "forest_crystal") {
            // Thick forest barrier across mid-board! Fire spell burns path OR 1x1 Sprite flies through!
            for (int y = 0; y < BOARD_H; ++y) {
                terrain[y][5] = TerrainType::Forest;
                terrain[y][6] = TerrainType::Forest;
                if (y != 4 && y != 5) terrain[y][7] = TerrainType::Forest;
            }
            terrain[4][5] = TerrainType::Grass; // Narrow 1x1 gap (2x2 must burn forest!)
            terrain[1][9] = terrain[2][9] = terrain[7][10] = terrain[8][10] = TerrainType::Forest;
            crystalTile = {12, 4};
            terrain[4][12] = TerrainType::BuriedCrystal;
        } else if (preset == "village_defend") {
            // Allied Castle Gate on the left, River protecting top flank!
            for (int y = 3; y <= 6; ++y) terrain[y][0] = TerrainType::CastleGate;
            for (int x = 1; x < BOARD_W; ++x) { terrain[4][x] = TerrainType::Village; terrain[5][x] = TerrainType::Village; }
            for (int x = 4; x <= 10; ++x) { terrain[0][x] = TerrainType::River; terrain[1][x] = TerrainType::River; }
            terrain[8][6] = terrain[8][7] = terrain[9][6] = terrain[9][7] = TerrainType::Forest;
        } else if (preset == "goblin_boss") {
            for (int y = 0; y <= 3; ++y) { terrain[y][6] = TerrainType::River; terrain[y][7] = TerrainType::River; }
            for (int y = 6; y < BOARD_H; ++y) { terrain[y][6] = TerrainType::Forest; terrain[y][7] = TerrainType::Forest; }
            terrain[4][6] = terrain[5][6] = terrain[4][7] = terrain[5][7] = TerrainType::Village;
        } else if (preset == "lava_obsidian") {
            // Molten LAVA RIVER dividing the map! Player drags Tidal Surge (Water) onto Lava -> ObsidianRoad!
            for (int y = 0; y < BOARD_H; ++y) {
                terrain[y][6] = TerrainType::Lava;
                terrain[y][7] = TerrainType::Lava;
            }
            // Leave a tiny scorching edge at top so flying/water spell both shine, plus hint!
            terrain[0][6] = TerrainType::Storm;
            crystalTile = {12, 5};
            terrain[5][12] = TerrainType::BuriedCrystal;
        } else if (preset == "golem_boss") {
            for (int y = 0; y < BOARD_H; ++y) {
                if (y < 3 || y > 6) { terrain[y][6] = TerrainType::Lava; terrain[y][7] = TerrainType::Lava; }
                else { terrain[y][6] = TerrainType::Lava; terrain[y][7] = TerrainType::ObsidianRoad; }
            }
            terrain[4][6] = TerrainType::ObsidianRoad; // Narrow 1-wide natural lava bridge; water widens for 2x2!
            terrain[2][9] = terrain[7][9] = TerrainType::Storm;
        } else if (preset == "cinder_storm") {
            for (int y = 3; y <= 6; ++y) terrain[y][0] = TerrainType::CastleGate;
            for (int y = 1; y <= 3; ++y) { terrain[y][7] = TerrainType::Storm; terrain[y][8] = TerrainType::Storm; }
            for (int y = 6; y <= 8; ++y) { terrain[y][7] = TerrainType::Storm; terrain[y][8] = TerrainType::Storm; }
            for (int x = 1; x < BOARD_W; ++x) { terrain[4][x] = TerrainType::ObsidianRoad; terrain[5][x] = TerrainType::ObsidianRoad; }
            for (int x = 5; x <= 11; ++x) { terrain[0][x] = TerrainType::Lava; terrain[9][x] = TerrainType::Lava; }
        } else if (preset == "dragon_boss") {
            for (int y = 0; y < BOARD_H; ++y) {
                terrain[y][6] = TerrainType::Lava;
                if (y != 4 && y != 5) terrain[y][7] = TerrainType::Lava;
            }
            terrain[4][6] = TerrainType::ObsidianRoad;
            terrain[5][6] = TerrainType::ObsidianRoad;
            terrain[2][10] = terrain[7][10] = TerrainType::Storm;
        } else if (preset == "void_spire") {
            for (int y = 0; y < BOARD_H; ++y) for (int x = 0; x < BOARD_W; ++x) terrain[y][x] = TerrainType::ObsidianRoad;
            for (int y : {0, 1, 8, 9}) for (int x = 4; x <= 11; ++x) terrain[y][x] = TerrainType::Lava;
            terrain[3][6] = terrain[6][6] = terrain[3][9] = terrain[6][9] = TerrainType::Storm;
        } else if (preset == "rain_mirage") {
            for (int y = 0; y < BOARD_H; ++y) {
                terrain[y][6] = (y >= 3 && y <= 6) ? TerrainType::IceBridge : TerrainType::River;
            }
            for (int y = 2; y <= 7; ++y) terrain[y][9] = TerrainType::Storm;
        }
    }

    bool isTileWalkableFor(const BattleUnit& u, Vec2i p) const {
        if (!inBoard(p)) return false;
        TerrainType tt = terrain[p.y][p.x];
        if (tt == TerrainType::CastleGate) return false; // Castle walls cannot be stood inside!
        if (u.isFlying) return true;
        if (tt == TerrainType::River || tt == TerrainType::Lava) return false;
        if (tt == TerrainType::Forest && u.size >= 2) return false; // 1x1 can slip into forest; 2x2+ blocked until burned!
        return true;
    }

    bool canFootprintOccupy(const BattleUnit& u, int ax, int ay, int ignoreUid = -1) const {
        if (!inBoardRect(ax, ay, u.size)) return false;
        for (int dy = 0; dy < u.size; ++dy) {
            for (int dx = 0; dx < u.size; ++dx) {
                Vec2i c{ax + dx, ay + dy};
                if (!isTileWalkableFor(u, c)) return false;
                for (const auto& other : units) {
                    if (!other.alive() || other.uid == u.uid || other.uid == ignoreUid) continue;
                    if (other.occupies(c)) return false;
                }
            }
        }
        return true;
    }

    BattleUnit* findUnit(int uid) {
        for (auto& u : units) if (u.uid == uid && u.alive()) return &u;
        return nullptr;
    }
    const BattleUnit* findUnitConst(int uid) const {
        for (const auto& u : units) if (u.uid == uid && u.alive()) return &u;
        return nullptr;
    }
    BattleUnit* unitAt(Vec2i p) {
        for (auto& u : units) if (u.alive() && u.occupies(p)) return &u;
        return nullptr;
    }
    const BattleUnit* unitAtConst(Vec2i p) const {
        for (const auto& u : units) if (u.alive() && u.occupies(p)) return &u;
        return nullptr;
    }

    // Recompute Fog of War dynamically + trigger Encounter-Gated Bestiary Discovery!
    bool updateFogAndDiscoveries() {
        bool anyNew = false;
        bool activeFog = battleHasFog && !fogDispelled;
        for (int y = 0; y < BOARD_H; ++y)
            for (int x = 0; x < BOARD_W; ++x)
                fogVisible[y][x] = !activeFog;

        if (activeFog) {
            int nightPenalty = battleIsNight ? 1 : 0;
            int royalVision = (upgradeTier[(int)UnitCategory::Royal] >= 2) ? 1 : 0;
            for (const auto& u : units) {
                if (!u.alive() || u.enemy) continue;
                int rad = std::max(2, u.vision + royalVision - nightPenalty);
                for (int y = 0; y < BOARD_H; ++y) {
                    for (int x = 0; x < BOARD_W; ++x) {
                        if (boxPointChebyshev(u.x, u.y, u.size, {x, y}) <= rad) {
                            fogVisible[y][x] = true;
                            fogExplored[y][x] = true;
                        }
                    }
                }
            }
        } else {
            for (int y = 0; y < BOARD_H; ++y)
                for (int x = 0; x < BOARD_W; ++x)
                    fogExplored[y][x] = true;
        }

        // Check if any enemy unit is now visible -> unlock in Bestiary! (Req #3!)
        for (const auto& u : units) {
            if (!u.alive() || !u.enemy) continue;
            bool vis = false;
            for (int dy = 0; dy < u.size && !vis; ++dy)
                for (int dx = 0; dx < u.size && !vis; ++dx)
                    if (inBoard({u.x + dx, u.y + dy}) && fogVisible[u.y + dy][u.x + dx]) vis = true;
            if (vis) {
                if (discoverUnit(u.archetypeId, false)) anyNew = true;
            }
        }
        return anyNew;
    }

    bool isUnitVisible(const BattleUnit& u) const {
        if (!u.enemy || !battleHasFog) return true;
        for (int dy = 0; dy < u.size; ++dy)
            for (int dx = 0; dx < u.size; ++dx)
                if (inBoard({u.x + dx, u.y + dy}) && fogVisible[u.y + dy][u.x + dx]) return true;
        return false;
    }

    void spawnEnemyUnit(const std::string& archId, int prefX, int prefY, int& uidCounter, bool isSummonFlag = false) {
        const auto& arch = db.getUnit(archId);
        BattleUnit u;
        u.uid = uidCounter++;
        u.archetypeId = arch.id;
        u.enemy = true;
        u.isBoss = arch.isBoss;
        u.isSummon = isSummonFlag;
        u.isFlying = arch.isFlying;
        u.isRareSpecial = arch.isRareSpecial;
        u.size = arch.footprint;
        u.maxHp = arch.maxHp; u.hp = arch.maxHp;
        u.atk = arch.atk; u.speed = arch.speed; u.guard = arch.guard;
        u.vision = arch.vision;
        u.armorPierce = arch.armorPierce; u.healPower = arch.healPower; u.chillAmount = arch.chillAmount;
        u.parryReady = true;
        u.origin = arch.chapterTag;

        // Find closest valid non-overlapping anchor!
        Vec2i best{-1, -1};
        int bestD = 999;
        for (int y = 0; y <= BOARD_H - u.size; ++y) {
            for (int x = 0; x <= BOARD_W - u.size; ++x) {
                if (canFootprintOccupy(u, x, y)) {
                    int d = std::abs(x - prefX) + std::abs(y - prefY);
                    if (d < bestD) { bestD = d; best = {x, y}; }
                }
            }
        }
        if (best.x < 0) return;
        u.x = best.x; u.y = best.y;
        u.visX = (float)u.x; u.visY = (float)u.y;
        units.push_back(u);
    }

    void openStageBriefing(int nodeId) {
        if (nodeId < 0 || nodeId >= (int)db.mapNodes.size()) return;
        if (!unlockedNodes.count(nodeId)) return;
        const auto& node = db.mapNodes[nodeId];
        if (node.kind == NodeKind::Event) {
            currentNodeId = nodeId;
            eventResolved = clearedNodes.count(nodeId) != 0;
            eventResultText = eventResolved ? "碑文已被抄入远征日志。这处遗迹已经探索完毕。" : "";
            activeEventId = db.storyEvents[0].id;
            overlay = OverlayKind::StoryEvent;
            return;
        }
        briefingNodeId = nodeId;
        briefingTime = 0;
        overlay = OverlayKind::StageBriefing;
    }

    BattleUnit buildHero(const RosterUnit& ru, bool finalBattle = false) const {
        const auto& arch = db.getUnit(ru.archetypeId);
        const auto& af = db.affixes[std::clamp(ru.affixIdx, 0, (int)db.affixes.size() - 1)];
        BattleUnit u;
        u.uid = ru.uid;
        u.archetypeId = ru.archetypeId;
        u.enemy = false;
        u.isFlying = arch.isFlying;
        u.size = arch.footprint;
        u.maxHp = arch.maxHp + ru.bonusHp + globalHpBonus;
        u.atk = arch.atk + ru.bonusAtk + globalAtkBonus;
        u.speed = arch.speed + ru.bonusSpeed;
        u.guard = arch.guard + ru.bonusGuard;
        u.vision = arch.vision;
        u.armorPierce = arch.armorPierce + ru.bonusPierce;
        u.healPower = arch.healPower;
        u.chillAmount = arch.chillAmount;
        u.lifesteal = ru.lifesteal;
        u.rarity = af.rarity;
        u.affixName = af.name;
        u.origin = ru.origin;
        u.parryReady = true;

        // Apply Blacksmith Star Tree bonuses!
        int cat = (int)arch.category;
        if (cat == 0) { // Infantry
            if (upgradeTier[0] >= 1) { u.maxHp += 4; u.guard += 1; }
            if (upgradeTier[0] >= 3) { u.maxHp += 8; u.atk += 2; u.guard += 1; }
        } else if (cat == 1) { // Ranged
            if (upgradeTier[1] >= 1) { u.atk += 2; u.vision += 1; }
            if (upgradeTier[1] >= 2) { u.armorPierce += 2; }
            if (upgradeTier[1] >= 3) { u.speed += 2; u.atk += 3; }
        } else if (cat == 2) { // Arcane
            if (upgradeTier[2] >= 1) { u.atk += 2; }
        }
        if (arch.id == "hero_king" && upgradeTier[4] >= 3) { u.maxHp += 12; u.atk += 3; }
        if (finalBattle && crystalsCollected >= 3) { u.guard += 1; }

        // Apply 造梦西游4 Equipped Gear stats!
        for (int eqId : {ru.equipWeapon, ru.equipArmor, ru.equipRelic}) {
            if (eqId < 0) continue;
            for (const auto& oe : inventory) {
                if (oe.instanceId == eqId) {
                    const auto& ed = db.getEquip(oe.defId);
                    u.maxHp += ed.bonusHp;
                    u.atk += ed.bonusAtk;
                    u.speed += ed.bonusSpeed;
                    u.guard += ed.bonusGuard;
                    u.armorPierce += ed.bonusPierce;
                    u.lifesteal += ed.lifesteal;
                    break;
                }
            }
        }
        u.hp = u.maxHp;
        return u;
    }

    bool bridgeReady() const {
        for (int y=0; y+1<BOARD_H; ++y) {
            if (terrain[y][6] == TerrainType::ObsidianRoad && terrain[y][7] == TerrainType::ObsidianRoad &&
                terrain[y+1][6] == TerrainType::ObsidianRoad && terrain[y+1][7] == TerrainType::ObsidianRoad) return true;
        }
        return false;
    }

    bool useCrown() {
        if (crownUsed || crystalsCollected == 0 || screen != ScreenMode::Battle ||
            overlay != OverlayKind::None || battlePhase != BattlePhase::TacticalWindow) return false;
        crownUsed = true;
        dangerBoss = -1;
        draggingSpellIdx = activeConsumableSlot = -1;
        mana = std::min(maxMana, mana + 25);
        for (auto& u : units) {
            if (!u.alive()) continue;
            if (u.enemy) {
                if (crystalsCollected < 3 || !isUnitVisible(u)) continue;
                u.hp -= 10;
                u.flashTimer = .35f;
                floatTexts.push_back({u.centerX(),u.centerY(),"-10 裁决",1,.82f,.36f,0,1.4f});
            } else {
                u.hp = std::min(u.maxHp, u.hp + 8);
                if (crystalsCollected >= 2) u.guard += 2;
            }
            vfx.push_back({BoardVFX::HealRing,u.centerX(),u.centerY(),0,0,1,.83f,.32f,0,.9f,1.8f});
        }
        showToast("王冠共鸣！全军恢复生命，打断首领蓄力，法力 +25");
        checkBossAwakenings();
        cleanupDeathsAndCheckEnd();
        if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
        return true;
    }

    void setupBattleForNode(int nodeId) {
        terrainChanges = combos = spellDamage = 0;
        lastFireTurn = dangerBoss = -1;
        crownUsed = false;
        toastTimer = bestiaryAlertTimer = 0;
        currentNodeId = nodeId;
        const auto& node = db.mapNodes[nodeId];
        currentAct = node.act;
        screen = ScreenMode::Battle;
        overlay = OverlayKind::None;
        battlePhase = BattlePhase::Prep;
        turn = 1;
        paused = false;
        sidestepUsed = false;
        selectedUnitUid = roster.empty() ? -1 : roster[0].uid;
        hoveredUnitUid = -1;
        draggingSpellIdx = -1;
        activeConsumableSlot = -1;
        units.clear();
        snares.clear();
        intents.clear();
        while (!walkQueue.empty()) walkQueue.pop();
        hasActiveWalk = false;
        floatTexts.clear();
        vfx.clear();

        if (node.kind != NodeKind::ActBoss && node.unlockSpellIdx >= 0)
            unlockedSpells.insert(node.unlockSpellIdx);
        lesson = nodeId == 0 && !clearedNodes.count(0) && roster.size() == 1
            ? Lesson::Move : Lesson::Off;

        battleHasFog = node.hasFog;
        fogDispelled = false;
        battleIsNight = (timeOfDay == TimeOfDay::Night);
        battleIsRain = (rainNodes.count(nodeId) > 0 || node.kind == NodeKind::RainMirage);
        victoryRule = node.victoryRule;
        castleMaxHp = node.castleMaxHp + ((node.castleMaxHp > 0 && upgradeTier[(int)UnitCategory::Royal] >= 2) ? 15 : 0);
        castleHp = castleMaxHp;
        defendWaveCur = 1;
        defendWaveMax = std::max(1, node.defendWaves);

        maxMana = calcMaxMana();
        mana = (upgradeTier[(int)UnitCategory::Royal] >= 3) ? maxMana : 60;

        if (nodeId >= 4 && nodeId<=10) unlockedSpells.insert(1);
        buildTerrainForPreset(node.terrainPreset);
        if (nodeId == 0) {
            terrain[4][6] = terrain[5][6] = TerrainType::Forest;
            if (lesson == Lesson::Move) {
                roster.front().homeX = 1;
                roster.front().homeY = 4;
            }
        }

        // Spawn Player Army on Left Flank (cols 1..4) with Blacksmith Star Upgrades + Equipped Gear!
        for (const auto& ru : roster) {
            BattleUnit u = buildHero(ru, node.kind == NodeKind::FinalBoss);
            // Place cleanly on valid deployment spot (cols 1..4)
            Vec2i best{-1, -1};
            int bestD = 999;
            for (int y = 0; y <= BOARD_H - u.size; ++y) {
                for (int x = 1; x <= 5 - u.size; ++x) {
                    if (canFootprintOccupy(u, x, y)) {
                        int d = std::abs(x - ru.homeX) + std::abs(y - ru.homeY);
                        if (d < bestD) { bestD = d; best = {x, y}; }
                    }
                }
            }
            if (best.x < 0) {
                for (int x = 0; x <= BOARD_W - u.size && best.x < 0; ++x)
                    for (int y = 0; y <= BOARD_H - u.size; ++y)
                        if (canFootprintOccupy(u,x,y)) { best = {x,y}; break; }
                if (best.x < 0) continue;
            }
            u.x = best.x; u.y = best.y;
            u.visX = (float)u.x; u.visY = (float)u.y;
            units.push_back(u);
        }

        // Parse Enemy Wave
        int enemyUid = 10000;
        std::istringstream iss(node.enemyWave);
        std::string tok;
        while (iss >> tok) {
            size_t c1 = tok.find(':'), c2 = tok.rfind(':');
            if (c1 == std::string::npos || c1 == c2) continue;
            std::string id = tok.substr(0, c1);
            int ex = std::stoi(tok.substr(c1 + 1, c2 - c1 - 1));
            int ey = std::stoi(tok.substr(c2 + 1));
            spawnEnemyUnit(id, ex, ey, enemyUid);
        }

        // Nighttime spawns a menacing 2x2 Night Demon! (Req #9!)
        if (battleIsNight && node.id != 0) {
            spawnEnemyUnit("enemy_night_demon", 11, 2, enemyUid);
        }
        // Local Rainfall spawns a Rare 2x2 Rain Spirit carrying guaranteed Rare+ loot! (Req #9!)
        if (battleIsRain && node.kind != NodeKind::RainMirage) {
            spawnEnemyUnit("enemy_rain_spirit", 10, 7, enemyUid);
        }

        updateFogAndDiscoveries();
        if (battleIsNight && nodeId != 0) showToast("黑夜降临！2×2【暗夜炎魔】潜伏于迷雾，击杀必掉稀有装备！");
        else if (battleIsRain) showToast("局部暴雨！雷魔法威力增幅，稀有【暴雨潮灵】携宝现身！");
        else showToast(node.name + " · " + node.objectiveText);
    }

    // ==================== PLAYER MANUAL DRAG-AND-DROP SPELL CASTING + ELEMENTAL CHEMISTRY ====================
    bool castPlayerSpell(int spellIdx, Vec2i targetTile, std::string& outSfx) {
        if (!inBoard(targetTile)) return false;
        if (!unlockedSpells.count(spellIdx)) return false;
        if (battlePhase != BattlePhase::Prep && battlePhase != BattlePhase::TacticalWindow) return false;

        const auto& sp = db.spells[spellIdx];
        if (mana < sp.manaCost) {
            showToast("蓝量不足！（需要 " + std::to_string(sp.manaCost) + " 蓝量，每回合自动恢复）");
            return false;
        }
        if (spellIdx == 0 && currentNodeId != 0 && lastFireTurn == turn) {
            showToast("烈焰正在冷却，下一轮可再施放。");
            return false;
        }
        if (currentNodeId == 4 && battlePhase == BattlePhase::Prep && !bridgeReady() &&
            (spellIdx != 1 || targetTile.x < 6 || targetTile.x > 7 || targetTile.y < 2 || targetTile.y > 8)) {
            showToast("用 W 点击熔岩河中段，避开顶部与底部狭窄处。");
            return false;
        }
        if (lesson == Lesson::March) {
            showToast("道路已经打开。按空格行军，留些法力迎敌。");
            return false;
        }
        if (lesson == Lesson::Move || (lesson == Lesson::Ignite &&
            (spellIdx != 0 || std::abs(targetTile.x - 6) > 1 || targetTile.y < 4 || targetTile.y > 5))) {
            showToast("先按右侧的提示完成布阵，或按 G 跳过教学。");
            return false;
        }
        if (lesson == Lesson::Strike) {
            bool hit = false;
            for (const auto& u : units)
                if (u.enemy && u.alive() && isUnitVisible(u) && boxPointChebyshev(u.x,u.y,u.size,targetTile) <= 1) hit = true;
            if (!hit) {
                showToast("把火焰对准出现的劫匪，或按空格交锋。");
                return false;
            }
        }
        if (lesson == Lesson::Ignite) lesson = Lesson::March;
        else if (lesson == Lesson::Strike) skipLesson();
        int before = 0;
        for (const auto& u : units) if (u.enemy && u.alive()) before += u.hp;
        mana -= sp.manaCost;
        outSfx = sp.sfx;
        int spellDmgBonus = (upgradeTier[(int)UnitCategory::Arcane] >= 2) ? 3 : 0;

        if (sp.kind == SpellKind::FlameMeteor) {
            lastFireTurn = turn;
            int burnedTrees = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                Vec2i c{targetTile.x + dx, targetTile.y + dy};
                if (!inBoard(c)) continue;
                if (terrain[c.y][c.x] == TerrainType::Forest) {
                    terrain[c.y][c.x] = TerrainType::BurningForest;
                    burnTimer[c.y][c.x] = 1;
                    burnedTrees++;
                }
            }
            for (auto& e : units) {
                if (!e.alive() || !e.enemy) continue;
                if (boxPointChebyshev(e.x, e.y, e.size, targetTile) <= 1) {
                    int d = e.resistsFire() ? 1 : 7 + spellDmgBonus;
                    e.hp -= d; e.flashTimer = 0.28f;
                    floatTexts.push_back({e.centerX(), e.centerY(), "-" + std::to_string(d) + (e.resistsFire() ? " 抗火" : " 烈焰"), 1.0f, 0.48f, 0.18f, 0, 1.2f});
                }
            }
            vfx.push_back({BoardVFX::FlameBeam, (float)targetTile.x + 0.5f, (float)targetTile.y - 2.0f, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, 1.0f, 0.45f, 0.15f, 0, 0.77f, 1.8f});
            shakeTimer = 0.24f; shakeAmp = 8.0f;
            terrainChanges += burnedTrees;
            if (burnedTrees > 0) {
                showToast("烈焰点燃了 " + std::to_string(burnedTrees) + " 格密林！下回合即化作可行走焦土！");
                unlockAchievement("ach_forest_pyro");
            }
        } else if (sp.kind == SpellKind::TidalSurge) {
            int obsidianMade = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                Vec2i c{targetTile.x + dx, targetTile.y + dy};
                if (!inBoard(c)) continue;
                if (terrain[c.y][c.x] == TerrainType::Lava) {
                    terrain[c.y][c.x] = TerrainType::ObsidianRoad; // WATER + LAVA -> OBSIDIAN ROAD! (Req #5!)
                    obsidianMade++;
                } else if (terrain[c.y][c.x] == TerrainType::BurningForest) {
                    terrain[c.y][c.x] = TerrainType::Ash;
                    burnTimer[c.y][c.x] = 0;
                }
            }
            for (auto& e : units) {
                if (!e.alive() || !e.enemy) continue;
                if (boxPointChebyshev(e.x, e.y, e.size, targetTile) <= 1) {
                    int d = 5 + spellDmgBonus + (battleIsRain ? 2 : 0);
                    e.wetUntil = turn + 1;
                    e.hp -= d; e.chillDebuff += 1; e.flashTimer = 0.25f;
                    floatTexts.push_back({e.centerX(), e.centerY(), "-" + std::to_string(d) + " 浸湿", 0.38f, 0.78f, 1.0f, 0, 1.2f});
                }
            }
            vfx.push_back({BoardVFX::WaterWave, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, 0.30f, 0.75f, 1.0f, 0, 0.83f, 1.8f});
            terrainChanges += obsidianMade;
            if (obsidianMade > 0) {
                showToast("元素反应！水浇熔岩凝结出 " + std::to_string(obsidianMade) + " 格【黑曜石之路】！");
                unlockAchievement("ach_obsidian_builder");
            }
        } else if (sp.kind == SpellKind::FrostNova) {
            int iceMade = 0;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                Vec2i c{targetTile.x + dx, targetTile.y + dy};
                if (!inBoard(c)) continue;
                if (terrain[c.y][c.x] == TerrainType::River) {
                    terrain[c.y][c.x] = TerrainType::IceBridge; // FROST + RIVER -> ICE BRIDGE!
                    iceMade++;
                }
            }
            for (auto& e : units) {
                if (!e.alive() || !e.enemy) continue;
                if (boxPointChebyshev(e.x, e.y, e.size, targetTile) <= 1) {
                    const bool freeze = e.wetUntil >= turn;
                    if (freeze) {
                        ++combos;
                        e.wetUntil = 0;
                        e.frozenTurn = turn;
                        if (dangerBoss == e.uid) dangerBoss = -1;
                        showToast("水与冰共鸣！本轮冻结目标，打断蓄力。");
                    }
                    int d = 6 + spellDmgBonus + (freeze ? 4 : 0);
                    e.hp -= d; e.chillDebuff += 3; e.flashTimer = 0.26f;
                    floatTexts.push_back({e.centerX(), e.centerY(), "-" + std::to_string(d) + (freeze ? " 冰封" : " 霜冻"), 0.60f, 0.92f, 1.0f, 0, 1.2f});
                }
            }
            vfx.push_back({BoardVFX::FrostBurst, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, 0.58f, 0.94f, 1.0f, 0, 0.81f, 1.8f});
            terrainChanges += iceMade;
            if (iceMade > 0) showToast("寒霜冻结河流，凝出 " + std::to_string(iceMade) + " 格【寒冰浮桥】！");
        } else if (sp.kind == SpellKind::StormCall) {
            bool boosted = battleIsRain || (terrain[targetTile.y][targetTile.x] == TerrainType::Storm);
            int d = 9 + spellDmgBonus + (boosted ? 5 : 0);
            std::vector<Vec2i> conductors;
            for (auto& e : units) {
                if (!e.alive() || !e.enemy || boxPointChebyshev(e.x,e.y,e.size,targetTile)>1) continue;
                const bool wet = e.wetUntil >= turn;
                if (wet) {
                    conductors.push_back({e.x + e.size/2, e.y + e.size/2});
                    e.wetUntil = 0;
                    ++combos;
                }
                int hit = d + (wet ? 6 : 0);
                e.hp -= hit;
                e.flashTimer = .35f;
                floatTexts.push_back({e.centerX(),e.centerY(),"-"+std::to_string(hit)+(wet?" 导电":" 天雷"),.65f,.94f,1,0,1.35f});
            }
            for (auto& e : units) {
                if (!e.alive() || !e.enemy || boxPointChebyshev(e.x,e.y,e.size,targetTile)<=1) continue;
                for (Vec2i p : conductors) {
                    if (boxPointChebyshev(e.x,e.y,e.size,p)>4) continue;
                    e.hp -= 7;
                    e.flashTimer = .3f;
                    vfx.push_back({BoardVFX::LightningBolt,p.x+.5f,p.y+.5f,e.centerX(),e.centerY(),.5f,.9f,1,0,.82f,1});
                    floatTexts.push_back({e.centerX(),e.centerY(),"-7 连锁",.6f,.9f,1,0,1.4f});
                    break;
                }
            }
            vfx.push_back({BoardVFX::LightningBolt, (float)targetTile.x + 0.5f, (float)targetTile.y - 2.5f, (float)targetTile.x + 0.5f, (float)targetTile.y + 0.5f, 0.72f, 0.92f, 1.0f, 0, 0.63f, 1.4f});
            shakeTimer = 0.25f; shakeAmp = 9.0f;
            if (!conductors.empty()) showToast("水雷连锁！浸湿目标额外受伤 6 点，附近敌军受到 7 点雷伤。");
            else if (boosted) showToast("雨暴增幅 +5，本次雷击伤害 " + std::to_string(d));
        } else if (sp.kind == SpellKind::StarlightWard) {
            fogDispelled = true;
            for (int y = 0; y < BOARD_H; ++y)
                for (int x = 0; x < BOARD_W; ++x)
                    fogVisible[y][x] = fogExplored[y][x] = true;
            for (auto& a : units) {
                if (!a.alive() || a.enemy) continue;
                int h = std::min(7, a.maxHp - a.hp);
                a.hp += h; a.guard += 2; a.parryReady = true;
                floatTexts.push_back({a.centerX(), a.centerY(), "+" + std::to_string(h) + " 星辉 +2甲", 0.95f, 0.90f, 0.55f, 0, 1.2f});
                vfx.push_back({BoardVFX::HealRing, a.centerX(), a.centerY(), a.centerX(), a.centerY(), 0.96f, 0.88f, 0.52f, 0, 0.86f, 1.2f});
            }
            showToast("星光启示：全域驱散迷雾，全军获疗愈与星盾！");
        }

        draggingSpellIdx = -1;
        for (const auto& u : units) if (u.enemy && u.alive()) before -= u.hp;
        spellDamage += before;
        checkBossAwakenings();
        cleanupDeathsAndCheckEnd();
        updateFogAndDiscoveries();
        if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
        return true;
    }

    // ==================== MULTI-SIZE TARGETING, SUMMONING & BFS PATHING ====================
    bool computeAimFrom(const BattleUnit& u, int fx, int fy, AttackIntent& outIntent) const {
        const auto& arch = db.getUnit(u.archetypeId);
        std::vector<const BattleUnit*> foes;
        for (const auto& v : units) {
            if (!v.alive() || v.enemy == u.enemy) continue;
            if (!u.enemy && !isUnitVisible(v)) continue; // Allies cannot snipe enemies hidden in Fog!
            foes.push_back(&v);
        }
        if (foes.empty()) return false;

        double bestScore = -1e9;
        bool found = false;

        for (const BattleUnit* e : foes) {
            int d = boxChebyshev(fx, fy, u.size, e->x, e->y, e->size);
            int maxR = 1;
            switch (arch.pattern) {
                case AttackPattern::KingCleave8:
                case AttackPattern::FrontFan3:
                case AttackPattern::PaladinMace:
                case AttackPattern::QuakeSlam8:    maxR = 1; break;
                case AttackPattern::LineCrush3:
                case AttackPattern::LeapStrike3:   maxR = 3; break;
                case AttackPattern::DiagSnipe4:
                case AttackPattern::CrossNova4:
                case AttackPattern::VoidRiftCross:
                case AttackPattern::WitchHexSummon:maxR = 4; break;
                case AttackPattern::LinePierce5:
                case AttackPattern::FlameBreath5:  maxR = 5; break;
            }
            if (d > maxR) continue;

            std::vector<Vec2i> cells;
            Vec2i tgtCenter{e->x + e->size / 2, e->y + e->size / 2};
            if (arch.pattern == AttackPattern::KingCleave8 || arch.pattern == AttackPattern::QuakeSlam8) {
                for (int y = fy - 1; y <= fy + u.size; ++y)
                    for (int x = fx - 1; x <= fx + u.size; ++x)
                        if (inBoard({x, y}) && !(x >= fx && x < fx + u.size && y >= fy && y < fy + u.size))
                            cells.push_back({x, y});
            } else if (arch.pattern == AttackPattern::CrossNova4 || arch.pattern == AttackPattern::VoidRiftCross) {
                static const int dx5[5] = {0, 0, 1, 0, -1}, dy5[5] = {0, -1, 0, 1, 0};
                for (int k = 0; k < 5; ++k) {
                    Vec2i c{tgtCenter.x + dx5[k], tgtCenter.y + dy5[k]};
                    if (inBoard(c)) cells.push_back(c);
                }
            } else if (arch.pattern == AttackPattern::FlameBreath5 || arch.pattern == AttackPattern::LinePierce5 || arch.pattern == AttackPattern::LineCrush3) {
                int len = (arch.pattern == AttackPattern::LineCrush3) ? 3 : 5;
                float cx = fx + u.size * 0.5f, cy = fy + u.size * 0.5f;
                float dx = (tgtCenter.x + 0.5f) - cx, dy = (tgtCenter.y + 0.5f) - cy;
                int sx = (std::abs(dx) >= std::abs(dy)) ? (dx >= 0 ? 1 : -1) : 0;
                int sy = (std::abs(dy) >  std::abs(dx)) ? (dy >= 0 ? 1 : -1) : 0;
                int ox = (int)cx, oy = (int)cy;
                for (int s = 1; s <= len; ++s) {
                    Vec2i c{ox + sx * s, oy + sy * s};
                    if (inBoard(c)) cells.push_back(c);
                }
            } else {
                cells.push_back(tgtCenter);
            }

            // Guarantee primary target tile included
            bool hasTgt = false;
            for (auto c : cells) if (e->occupies(c)) { hasTgt = true; break; }
            if (!hasTgt) cells.push_back(tgtCenter);

            double w = 100.0 - d * 3.0 - e->hp * 0.05;
            if (!u.enemy && u.orderTargetUid == e->uid) w += 300.0; // Commander Focus Order!
            if (arch.pattern == AttackPattern::LeapStrike3 || arch.pattern == AttackPattern::DiagSnipe4) w -= e->hp * 6.0;
            if (e->archetypeId == "hero_king" || e->isBoss) w += 4.0;

            if (w > bestScore) {
                bestScore = w;
                found = true;
                outIntent.attackerUid = u.uid;
                outIntent.enemy = u.enemy;
                outIntent.primaryTarget = tgtCenter;
                outIntent.cells = cells;
                outIntent.atk = u.atk;
                outIntent.speed = u.effSpeed();
                outIntent.armorPierce = u.armorPierce;
                outIntent.healPower = u.healPower;
                outIntent.chillAmount = u.chillAmount;
                outIntent.pattern = arch.pattern;
            }
        }
        return found;
    }

    // Multi-tile BFS pathfinder checking FULL size x size terrain & unit collision!
    std::vector<Vec2i> computeAdvancePath(const BattleUnit& u) const {
        AttackIntent dummy;
        if (computeAimFrom(u, u.x, u.y, dummy) && !(u.hasOrder && u.orderTile.x >= 0)) return {};

        // Determine heuristic goal points: Commander Rally > Buried Crystal (if FindCrystal) > CastleGate (for enemy on Defend) > Nearest Foe!
        std::vector<Vec2i> goals;
        if (!u.enemy && u.hasOrder && inBoard(u.orderTile)) {
            goals.push_back(u.orderTile);
        } else if (!u.enemy && victoryRule == VictoryRule::FindCrystal && inBoard(crystalTile) && !crystalClaimed) {
            goals.push_back(crystalTile);
        } else if (u.enemy && victoryRule == VictoryRule::DefendCastle) {
            goals.push_back({0, 4});
            goals.push_back({0, 5});
        }
        for (const auto& v : units) {
            if (!v.alive() || v.enemy == u.enemy) continue;
            goals.push_back({v.x + v.size / 2, v.y + v.size / 2});
        }
        if (goals.empty()) return {};

        static const int dx8[8] = {0, 1, 1, 1, 0, -1, -1, -1};
        static const int dy8[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

        bool vis[BOARD_H][BOARD_W] = {};
        Vec2i parent[BOARD_H][BOARD_W];
        std::queue<Vec2i> q;
        q.push({u.x, u.y});
        vis[u.y][u.x] = true;
        parent[u.y][u.x] = {-1, -1};

        auto heur = [&](Vec2i a) {
            int best = 9999;
            for (const auto& g : goals) best = std::min(best, boxPointChebyshev(a.x, a.y, u.size, g) * 10 + std::abs(a.x - g.x) + std::abs(a.y - g.y));
            return best;
        };

        Vec2i goal{-1, -1}, bestFallback{u.x, u.y};
        int bestH = heur({u.x, u.y});

        while (!q.empty()) {
            Vec2i cur = q.front(); q.pop();
            if (!(cur.x == u.x && cur.y == u.y)) {
                if (!u.hasOrder && computeAimFrom(u, cur.x, cur.y, dummy)) { goal = cur; break; }
                int h = heur(cur);
                if (h < bestH) { bestH = h; bestFallback = cur; }
            }
            std::vector<Vec2i> nbrs;
            for (int k = 0; k < 8; ++k) {
                Vec2i nxt{cur.x + dx8[k], cur.y + dy8[k]};
                if (!inBoardRect(nxt.x, nxt.y, u.size) || vis[nxt.y][nxt.x]) continue;
                if (!canFootprintOccupy(u, nxt.x, nxt.y)) continue;
                nbrs.push_back(nxt);
            }
            std::sort(nbrs.begin(), nbrs.end(), [&](Vec2i a, Vec2i b) { return heur(a) < heur(b); });
            for (Vec2i nxt : nbrs) {
                vis[nxt.y][nxt.x] = true;
                parent[nxt.y][nxt.x] = cur;
                q.push(nxt);
            }
        }

        Vec2i target = (goal.x >= 0) ? goal : bestFallback;
        if (target.x == u.x && target.y == u.y) return {};

        std::vector<Vec2i> path;
        for (Vec2i c = target; c.x >= 0; c = parent[c.y][c.x]) path.push_back(c);
        std::reverse(path.begin(), path.end());
        int maxSteps = (u.effSpeed() >= 7 || u.isFlying) ? 2 : 1;
        if ((int)path.size() > maxSteps + 1) path.resize(maxSteps + 1);
        return path;
    }

    void beginMovePhase() {
        if (lesson == Lesson::Move || lesson == Lesson::Ignite) {
            showToast("先完成右侧教学，或按 G 自由作战。");
            return;
        }
        if (battlePhase == BattlePhase::Prep && currentNodeId == 4 && !bridgeReady()) {
            showToast("熔岩隔断了去路。用 W 浇在熔岩河中央，铺出双格桥面。");
            return;
        }
        if (lesson == Lesson::March) lesson = Lesson::Strike;
        draggingSpellIdx = activeConsumableSlot = -1;
        battlePhase = BattlePhase::MoveWaddle;
        while (!walkQueue.empty()) walkQueue.pop();
        hasActiveWalk = false;
        intents.clear();
        sidestepUsed = false;

        // Tick Burning Forests & Storm tiles!
        for (int y = 0; y < BOARD_H; ++y) {
            for (int x = 0; x < BOARD_W; ++x) {
                if (terrain[y][x] == TerrainType::BurningForest) {
                    if (BattleUnit* u = unitAt({x, y})) {
                        u->hp -= 4; u->flashTimer = 0.2f;
                        floatTexts.push_back({u->centerX(), u->centerY(), "-4 林火", 1.0f, 0.45f, 0.15f, 0, 1.0f});
                    }
                    if (--burnTimer[y][x] <= 0) {
                        terrain[y][x] = TerrainType::Ash; // Cleared walkable scorched path!
                    }
                } else if (terrain[y][x] == TerrainType::Storm && (turn % 2 == 0)) {
                    if (BattleUnit* u = unitAt({x, y})) {
                        u->hp -= 2;
                        floatTexts.push_back({u->centerX(), u->centerY(), "-2 风暴", 0.65f, 0.88f, 1.0f, 0, 0.9f});
                    }
                }
            }
        }

        cleanupDeathsAndCheckEnd();
        if (battlePhase != BattlePhase::MoveWaddle) return;
        // Witch Summoning Pass! (Every 2 turns — or turn 1 if Summoner Tier 3!)
        std::vector<int> summoners;
        for (const auto& u : units) {
            if (!u.alive()) continue;
            const auto& arch = db.getUnit(u.archetypeId);
            if (!arch.summonId.empty() && arch.pattern == AttackPattern::WitchHexSummon) {
                summoners.push_back(u.uid);
            }
        }
        for (int suid : summoners) {
            BattleUnit* w = findUnit(suid);
            if (!w) continue;
            bool firstTurnBonus = (!w->enemy && turn == 1 && upgradeTier[(int)UnitCategory::Summoner] >= 3);
            if (w->summonCooldown <= 0 || firstTurnBonus) {
                if (spawnMinionNear(*w, db.getUnit(w->archetypeId).summonId)) {
                    if (auto* caster = findUnit(suid)) caster->summonCooldown = 2;
                }
            } else {
                w->summonCooldown--;
            }
        }

        // Move order & BFS step-by-step path queueing
        std::vector<int> order;
        for (const auto& u : units) if (u.alive()) order.push_back(u.uid);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            const auto* ua = findUnitConst(a);
            const auto* ub = findUnitConst(b);
            if (ua->enemy != ub->enemy) return (turn % 2 == 1) ? (!ua->enemy) : (ua->enemy);
            return ua->effSpeed() > ub->effSpeed();
        });

        for (int uid : order) {
            BattleUnit* u = findUnit(uid);
            if (!u || !u->alive() || u->frozenTurn == turn) continue;
            auto path = computeAdvancePath(*u);
            if (path.size() >= 2) {
                Vec2i dest = path.back();
                u->visX = (float)u->x; u->visY = (float)u->y;
                u->x = dest.x; u->y = dest.y;
                if (u->hasOrder && boxPointChebyshev(u->x, u->y, u->size, u->orderTile) <= 1) {
                    u->hasOrder = false;
                }
                walkQueue.push({u->uid, path, 0, 0.0f, false, false});
            }
        }

        if (walkQueue.empty()) enterTacticalWindow();
    }

    bool spawnMinionNear(const BattleUnit& summoner, const std::string& minionId) {
        const auto& arch = db.getUnit(minionId);
        BattleUnit m;
        m.uid = 30000 + (int)units.size() + turn * 20;
        m.archetypeId = arch.id;
        m.enemy = summoner.enemy;
        m.isSummon = true;
        m.size = arch.footprint;
        m.maxHp = arch.maxHp + (!summoner.enemy && upgradeTier[3] >= 1 ? 5 : 0);
        m.hp = m.maxHp;
        m.atk = arch.atk + (!summoner.enemy && upgradeTier[3] >= 1 ? 2 : 0);
        m.speed = arch.speed; m.guard = arch.guard; m.vision = arch.vision;
        m.parryReady = true;
        m.origin = summoner.enemy ? "荒野巫婆召唤" : "秘影女巫召唤衍生物";

        for (int r = 1; r <= 2; ++r) {
            for (int dy = -r; dy <= r; ++dy) for (int dx = -r; dx <= r; ++dx) {
                int nx = summoner.x + dx, ny = summoner.y + dy;
                if (canFootprintOccupy(m, nx, ny)) {
                    m.x = nx; m.y = ny; m.visX = (float)nx; m.visY = (float)ny;
                    units.push_back(m);
                    if (!m.enemy) {
                        discoverUnit(arch.id, true);
                        unlockAchievement("ach_witch_legion");
                    }
                    vfx.push_back({BoardVFX::SummonCircle, m.centerX(), m.centerY(), m.centerX(), m.centerY(), 0.72f, 0.45f, 0.96f, 0, 0.55f, 0.9f});
                    floatTexts.push_back({m.centerX(), m.centerY(), "唤影降临!", 0.78f, 0.55f, 1.0f, 0, 1.1f});
                    return true;
                }
            }
        }
        return false;
    }

    void rebuildIntents() {
        intents.clear();
        for (auto& u : units) {
            if (!u.alive() || u.snared || u.frozenTurn == turn) continue;
            AttackIntent in;
            if (computeAimFrom(u, u.x, u.y, in)) intents.push_back(in);
        }
        int prio = (turn % 2 == 1) ? 1 : -1;
        std::sort(intents.begin(), intents.end(), [&](const AttackIntent& a, const AttackIntent& b) {
            if (a.speed != b.speed) return a.speed > b.speed;
            if (a.enemy != b.enemy) return prio * ((int)a.enemy - (int)b.enemy) < 0;
            return a.attackerUid < b.attackerUid;
        });
    }

    bool tacticalSlowdown() const {
        const bool aiming = draggingSpellIdx >= 0 || activeConsumableSlot >= 0;
        const bool inspecting = currentNodeId != 0 && hoveredUnitUid >= 0;
        return !paused && (aiming || inspecting);
    }

    void enterTacticalWindow() {
        updateFogAndDiscoveries();

        // Check FindCrystal objective!
        if (victoryRule == VictoryRule::FindCrystal && inBoard(crystalTile) && !crystalClaimed &&
            (currentNodeId != 4 || bridgeReady())) {
            for (const auto& u : units) {
                if (u.alive() && !u.enemy && boxPointChebyshev(u.x, u.y, u.size, crystalTile) <= 1) {
                    crystalClaimed = true;
                    floatTexts.push_back({(float)crystalTile.x + 0.5f, (float)crystalTile.y + 0.5f, "星晶夺回!", 0.55f, 0.96f, 1.0f, 0, 1.4f});
                    cleanupDeathsAndCheckEnd();
                    return;
                }
            }
        }

        // Check enemies reaching Castle Gate wall (x <= 1) on DefendCastle!
        if (victoryRule == VictoryRule::DefendCastle) {
            for (const auto& u : units) {
                if (u.alive() && u.enemy && u.x <= 1) {
                    int dmg = std::max(2, u.atk / 2 + 1);
                    castleHp = std::max(0, castleHp - dmg);
                    floatTexts.push_back({0.8f, 4.5f, "要塞 -" + std::to_string(dmg), 1.0f, 0.32f, 0.34f, 0, 1.2f});
                    shakeTimer = 0.2f; shakeAmp = 7.0f;
                }
            }
            if (castleHp <= 0) {
                battlePhase = BattlePhase::Defeat;
                showToast("要塞城门失守！");
                return;
            }
        }

        // Snares trigger
        for (auto& u : units) {
            if (!u.alive()) continue;
            u.snared = false;
            u.parryReady = true;
            if (u.enemy) {
                for (size_t i = 0; i < snares.size(); ++i) {
                    if (u.occupies(snares[i])) {
                        u.snared = true; u.parryReady = false;
                        snares.erase(snares.begin() + i);
                        floatTexts.push_back({u.centerX(), u.centerY(), "捕夹禁锢!", 0.95f, 0.72f, 0.28f, 0, 1.2f});
                        break;
                    }
                }
            }
        }

        rebuildIntents();
        battlePhase = BattlePhase::TacticalWindow;
        phaseTimer = 3.2f;
        dangerBoss = -1;
        for (const auto& boss : units) {
            if (!boss.isBoss || !boss.alive() || boss.frozenTurn == turn || !isUnitVisible(boss)) continue;
            if ((turn % 3 != 2)) continue;
            for (const auto& ally : units) {
                if (!ally.alive() || ally.enemy || ally.archetypeId != "hero_king") continue;
                dangerBoss = boss.uid;
                danger = {ally.x+1, ally.y+1};
                phaseTimer = 6.f;
                showToast("首领瞄准红格！选中孤王，向左或向上移动一格闪避。");
            }
        }
        if (lesson == Lesson::Strike) {
            bool visible = std::any_of(units.begin(), units.end(), [&](const BattleUnit& u) {
                return u.alive() && u.enemy && isUnitVisible(u);
            });
            if (mana < db.spells[0].manaCost || !visible) skipLesson();
        }
        if (settings.autoPauseTactical || lesson == Lesson::Strike) paused = true;
    }

    bool commandSidestepOrOrder(int uid, Vec2i dst) {
        BattleUnit* u = findUnit(uid);
        if (!u || u->enemy || !inBoard(dst)) return false;

        // Clicking an enemy sets Focus Target order!
        BattleUnit* clickedEnemy = unitAt(dst);
        if (clickedEnemy && clickedEnemy->enemy && isUnitVisible(*clickedEnemy)) {
            u->orderTargetUid = clickedEnemy->uid;
            u->hasOrder = false;
            showToast("指挥指令：【" + db.getUnit(u->archetypeId).name + "】集火【" + db.getUnit(clickedEnemy->archetypeId).name + "】！");
            if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
            return true;
        }

        // In TacticalWindow: 1-tile immediate waddle sidestep if adjacent & free!
        if (battlePhase == BattlePhase::TacticalWindow && !sidestepUsed && chebyshev({u->x, u->y}, dst) == 1 && canFootprintOccupy(*u, dst.x, dst.y)) {
            Vec2i src{u->x, u->y};
            u->x = dst.x; u->y = dst.y;
            sidestepUsed = true;
            activeWalk = {u->uid, {src, dst}, 0, 0.0f, false, false};
            hasActiveWalk = true;
            updateFogAndDiscoveries();
            rebuildIntents();
            showToast("战术侧移：单位稳步移位！");
            return true;
        }

        // Otherwise set Commander Rally Destination tile!
        u->hasOrder = true;
        u->orderTile = dst;
        u->orderTargetUid = -1;
        showToast("行军指令：【" + db.getUnit(u->archetypeId).name + "】向目标坐标推进！");
        return true;
    }

    bool repositionPrepUnit(int uid, Vec2i dst) {
        if (battlePhase != BattlePhase::Prep || !inBoard(dst) || dst.x > 5) return false;
        BattleUnit* u = findUnit(uid);
        if (!u || u->enemy) return false;
        if (lesson == Lesson::Ignite || lesson == Lesson::March) return false;
        int ax = std::clamp(dst.x, 1, 6 - u->size);
        int ay = std::clamp(dst.y, 0, BOARD_H - u->size);
        if (!canFootprintOccupy(*u, ax, ay)) return false;
        if (lesson == Lesson::Move) {
            if (dst.x < 3 || dst.x > 4 || dst.y < 4 || dst.y > 5) return false;
            ax = 3;
            ay = 4;
            lesson = Lesson::Ignite;
            showToast("前方有密林。按 Q，再点击金框中的树木。");
        }
        u->x = ax; u->y = ay; u->visX = (float)ax; u->visY = (float)ay;
        for (auto& r : roster) if (r.uid == u->uid) { r.homeX = ax; r.homeY = ay; }
        updateFogAndDiscoveries();
        return true;
    }

    bool useConsumable(int slot, Vec2i tile, std::string& outSfx) {
        if (slot < 0 || slot >= (int)belt.size()) return false;
        if (battlePhase != BattlePhase::Prep && battlePhase != BattlePhase::TacticalWindow) return false;
        const auto& def = db.getConsumable(belt[slot].kind);
        outSfx = def.sfx;

        switch (def.kind) {
            case ConsumableKind::HolyElixir: {
                BattleUnit* u = unitAt(tile);
                if (!u || u->enemy) return false;
                int h = std::min(12, u->maxHp - u->hp);
                u->hp += h; u->chillDebuff = 0; u->guardDebuff = 0;
                floatTexts.push_back({u->centerX(), u->centerY(), "+" + std::to_string(h) + " 圣愈", 0.45f, 0.96f, 0.65f, 0, 1.2f});
                vfx.push_back({BoardVFX::HealRing, u->centerX(), u->centerY(), u->centerX(), u->centerY(), 0.45f, 0.98f, 0.72f, 0, 0.55f, 1.0f});
                consumeBeltSlot(slot);
                return true;
            }
            case ConsumableKind::TempestScroll: {
                if (!inBoard(tile)) return false;
                for (auto& e : units) {
                    if (e.alive() && e.enemy && boxPointChebyshev(e.x, e.y, e.size, tile) <= 1) {
                        e.hp -= 7; e.flashTimer = 0.25f;
                        floatTexts.push_back({e.centerX(), e.centerY(), "-7 雷穿", 0.58f, 0.88f, 1.0f, 0, 1.15f});
                    }
                }
                vfx.push_back({BoardVFX::LightningBolt, (float)tile.x + 0.5f, (float)tile.y - 2.0f, (float)tile.x + 0.5f, (float)tile.y + 0.5f, 0.62f, 0.88f, 1.0f, 0, 0.45f, 1.0f});
                shakeTimer = 0.22f; shakeAmp = 8.0f;
                consumeBeltSlot(slot);
                cleanupDeathsAndCheckEnd();
                if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
                return true;
            }
            case ConsumableKind::DwarvenSnare: {
                if (!inBoard(tile) || unitAt(tile) != nullptr) return false;
                snares.push_back(tile);
                floatTexts.push_back({(float)tile.x + 0.5f, (float)tile.y + 0.5f, "捕夹已设", 0.95f, 0.78f, 0.40f, 0, 1.0f});
                consumeBeltSlot(slot);
                return true;
            }
            case ConsumableKind::WarhornBrew: {
                for (auto& u : units) if (u.alive() && !u.enemy) {
                    u.atk += 2; u.speed += 1;
                    floatTexts.push_back({u.centerX(), u.centerY(), "+2攻 +1速", 1.0f, 0.82f, 0.38f, 0, 1.15f});
                }
                consumeBeltSlot(slot);
                if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
                return true;
            }
            case ConsumableKind::FrostFlask: {
                if (!inBoard(tile)) return false;
                for (auto& e : units) if (e.alive() && e.enemy && boxPointChebyshev(e.x, e.y, e.size, tile) <= 1) {
                    e.chillDebuff += 3; e.guardDebuff += 1; e.flashTimer = 0.25f;
                    floatTexts.push_back({e.centerX(), e.centerY(), "霜冻 -3速", 0.55f, 0.92f, 1.0f, 0, 1.2f});
                }
                vfx.push_back({BoardVFX::FrostBurst, (float)tile.x + 0.5f, (float)tile.y + 0.5f, (float)tile.x + 0.5f, (float)tile.y + 0.5f, 0.52f, 0.90f, 1.0f, 0, 0.55f, 1.6f});
                consumeBeltSlot(slot);
                if (battlePhase == BattlePhase::TacticalWindow) rebuildIntents();
                return true;
            }
            case ConsumableKind::CrystalAegis: {
                for (auto& u : units) if (u.alive() && !u.enemy) {
                    u.guard += 3; u.parryReady = true;
                    floatTexts.push_back({u.centerX(), u.centerY(), "+3 晶盾", 0.72f, 0.92f, 1.0f, 0, 1.2f});
                }
                consumeBeltSlot(slot);
                return true;
            }
        }
        return false;
    }

    void beginStrikePhase() {
        lesson = Lesson::Off;
        draggingSpellIdx = activeConsumableSlot = -1;
        if (dangerBoss >= 0) {
            const auto* boss = findUnitConst(dangerBoss);
            if (boss && boss->alive() && boss->frozenTurn != turn) {
                for (auto& ally : units) {
                    if (ally.enemy || !ally.alive() || !ally.occupies(danger)) continue;
                    int impact = currentNodeId == 3 ? 4 : 6;
                    ally.hp -= impact;
                    ally.flashTimer = .35f;
                    floatTexts.push_back({ally.centerX(),ally.centerY(),"-"+std::to_string(impact)+" 震击",1,.39f,.22f,0,1.3f});
                }
                vfx.push_back({BoardVFX::FlameBeam,boss->centerX(),boss->centerY(),danger.x+.5f,danger.y+.5f,1,.2f,.1f,0,.65f,1.6f});
            }
            dangerBoss = -1;
            cleanupDeathsAndCheckEnd();
            if (battlePhase == BattlePhase::Defeat || battlePhase == BattlePhase::Victory) return;
        }
        battlePhase = BattlePhase::StrikeResolve;
        activeStrikeIdx = 0;
        strikeTimer = 0.14f;
        paused = false;
    }

    std::string resolveNextStrike() {
        while (activeStrikeIdx < (int)intents.size()) {
            const auto& intent = intents[activeStrikeIdx++];
            BattleUnit* atkU = findUnit(intent.attackerUid);
            if (!atkU || !atkU->alive()) continue;

            const auto& arch = db.getUnit(atkU->archetypeId);
            atkU->parryReady = false;

            float dx = (intent.primaryTarget.x + 0.5f) - atkU->centerX();
            float dy = (intent.primaryTarget.y + 0.5f) - atkU->centerY();
            float len = std::max(0.01f, std::hypot(dx, dy));
            atkU->attackLungeX = (dx / len) * 0.45f;
            atkU->attackLungeY = (dy / len) * 0.45f;

            // VFX
            if (intent.pattern == AttackPattern::FlameBreath5) {
                vfx.push_back({BoardVFX::FlameBeam, atkU->centerX(), atkU->centerY(), intent.primaryTarget.x + 0.5f, intent.primaryTarget.y + 0.5f, 1.0f, 0.42f, 0.14f, 0, 0.55f, 0.8f});
            } else if (intent.pattern == AttackPattern::LinePierce5 || intent.pattern == AttackPattern::DiagSnipe4 || intent.pattern == AttackPattern::WitchHexSummon) {
                vfx.push_back({BoardVFX::Projectile, atkU->centerX(), atkU->centerY(), intent.primaryTarget.x + 0.5f, intent.primaryTarget.y + 0.5f, 0.98f, 0.92f, 0.62f, 0, 0.28f, 0.28f});
            } else {
                vfx.push_back({BoardVFX::SlashArc, atkU->centerX(), atkU->centerY(), intent.primaryTarget.x + 0.5f, intent.primaryTarget.y + 0.5f,
                    atkU->enemy ? 0.95f : 0.78f, atkU->enemy ? 0.35f : 0.92f, atkU->enemy ? 0.38f : 1.0f, 0, 0.32f, 0.9f});
            }

            std::set<int> alreadyHit;
            bool anyParry = false;
            for (const Vec2i& c : intent.cells) {
                BattleUnit* tgt = unitAt(c);
                if (!tgt || tgt->enemy == atkU->enemy || alreadyHit.count(tgt->uid)) continue;
                alreadyHit.insert(tgt->uid);

                int forestGuard = (terrain[tgt->y][tgt->x] == TerrainType::Forest && tgt->size == 1) ? 1 : 0;
                int effG = std::max(0, tgt->effGuard() + forestGuard - intent.armorPierce);
                int blocked = tgt->parryReady ? std::min(intent.atk, effG) : 0;
                tgt->parryReady = false;
                int dmg = std::max(1, intent.atk - blocked);
                if (blocked >= intent.atk) dmg = 0;

                tgt->hp -= dmg;
                tgt->flashTimer = 0.22f;
                if (intent.chillAmount > 0) tgt->chillDebuff = std::min(5, tgt->chillDebuff + intent.chillAmount);

                // Lifesteal from Rare Affix / Epic Gear!
                if (atkU->lifesteal > 0 && dmg > 0) {
                    int ls = std::min(atkU->lifesteal, atkU->maxHp - atkU->hp);
                    if (ls > 0) {
                        atkU->hp += ls;
                        floatTexts.push_back({atkU->centerX(), atkU->centerY(), "+" + std::to_string(ls) + " 吸血", 0.92f, 0.35f, 0.55f, 0, 0.95f});
                    }
                }

                // Infantry Blacksmith Tier 2 Thorns Counter on Parry!
                if (blocked > 0) {
                    anyParry = true;
                    vfx.push_back({BoardVFX::ShieldSpark, tgt->centerX(), tgt->centerY(), tgt->centerX(), tgt->centerY(), 0.65f, 0.88f, 1.0f, 0, 0.36f, 0.7f});
                    if (!tgt->enemy && db.getUnit(tgt->archetypeId).category == UnitCategory::Infantry && upgradeTier[0] >= 2) {
                        atkU->hp -= 3;
                        floatTexts.push_back({atkU->centerX(), atkU->centerY(), "-3 反伤", 0.95f, 0.75f, 0.35f, 0, 0.95f});
                    }
                }
                // Summoner Tier 2 Soul Harvest on friendly summon death!
                if (!tgt->alive() && !tgt->enemy && tgt->isSummon && upgradeTier[3] >= 2) {
                    mana = std::min(maxMana, mana + 8);
                    for (auto& k : units) if (k.alive() && k.archetypeId == "hero_king") k.hp = std::min(k.maxHp, k.hp + 3);
                }

                std::string pop = "-" + std::to_string(dmg);
                if (blocked > 0) pop += " (挡" + std::to_string(blocked) + ")";
                floatTexts.push_back({tgt->centerX(), tgt->centerY(), pop,
                    tgt->enemy ? 1.0f : 0.98f, tgt->enemy ? 0.88f : 0.42f, tgt->enemy ? 0.48f : 0.44f, 0, 1.05f});
            }

            if (intent.healPower > 0) {
                BattleUnit* lowest = nullptr;
                for (auto& ally : units) {
                    if (ally.alive() && ally.enemy == atkU->enemy && ally.hp < ally.maxHp && boxChebyshev(ally.x, ally.y, ally.size, atkU->x, atkU->y, atkU->size) <= 2) {
                        if (!lowest || ally.hp < lowest->hp) lowest = &ally;
                    }
                }
                if (lowest) {
                    int h = std::min(intent.healPower, lowest->maxHp - lowest->hp);
                    lowest->hp += h;
                    floatTexts.push_back({lowest->centerX(), lowest->centerY(), "+" + std::to_string(h) + " 圣愈", 0.48f, 0.96f, 0.68f, 0, 1.1f});
                    vfx.push_back({BoardVFX::HealRing, lowest->centerX(), lowest->centerY(), lowest->centerX(), lowest->centerY(), 0.48f, 0.96f, 0.68f, 0, 0.45f, 0.8f});
                }
            }

            hitstopTimer = atkU->isBoss ? 0.08f : 0.04f;
            shakeTimer = atkU->isBoss ? 0.22f : 0.10f;
            shakeAmp = atkU->isBoss ? 9.0f : 3.5f;

            const bool parried = anyParry && !atkU->isBoss;
            checkBossAwakenings();
            cleanupDeathsAndCheckEnd();
            return parried ? "shield_parry" : arch.attackSfx;
        }

        // End of Round: Recover Player Mana! Spawn DefendCastle Wave if applicable!
        if (battlePhase == BattlePhase::StrikeResolve) {
            turn++;
            int regen = calcManaRegen();
            mana = std::min(maxMana, mana + regen);

            // Multi-wave reinforcements for DefendCastle!
            if (victoryRule == VictoryRule::DefendCastle) {
                if ((turn == 3 || turn == 5) && defendWaveCur < defendWaveMax) {
                    spawnNextDefendWave();
                } else if (defendWaveCur >= defendWaveMax && turn >= defendWaveMax + 3) {
                    // Survived all waves!
                    battlePhase = BattlePhase::Victory;
                    handleBattleVictory();
                    return "victory_fanfare";
                }
            }
            if (battlePhase == BattlePhase::StrikeResolve) {
                beginMovePhase();
            }
        }
        return "";
    }

    void checkBossAwakenings() {
        for (size_t i = 0; i < units.size(); ++i) {
            auto& u = units[i];
            if (!u.alive() || !u.isBoss || u.bossPhase2) continue;
            if (u.hp <= u.maxHp / 2) {
                u.bossPhase2 = true; u.parryReady = true;
                shakeTimer = 0.35f; shakeAmp = 11.0f;
                int uidGen = 28000 + (int)units.size();
                if (u.archetypeId == "boss_goblin_giant") {
                    showToast("【格鲁姆狂怒】吹响骨哨，召唤哥布林喽啰！");
                    spawnEnemyUnit("enemy_goblin", std::max(0, u.x - 1), u.y, uidGen, true);
                } else if (u.archetypeId == "boss_stone_golem") {
                    u.guard += 2;
                    showToast("【远古岩魔】符文石壳苏醒！护甲招架 +2！");
                } else if (u.archetypeId == "boss_fire_dragon") {
                    showToast("【烬翼火龙】心火爆发！灼烧全场我方 3 点生命！");
                    for (auto& a : units) if (a.alive() && !a.enemy) a.hp -= 3;
                } else if (u.archetypeId == "boss_void_overlord") {
                    u.atk += 2; u.guard += 1;
                    showToast("【虚空霸主 · 二阶段】面甲碎裂！攻击 +2，召唤暗影萨满！");
                    spawnEnemyUnit("enemy_shaman", std::max(0, u.x - 1), u.y, uidGen, true);
                }
            }
        }
    }

    void spawnNextDefendWave() {
        const auto& node = db.mapNodes[currentNodeId];
        defendWaveCur++;
        int uidGen = 24000 + defendWaveCur * 40 + turn * 10;
        const std::string& waveStr = (!node.wave2Enemies.empty()) ? node.wave2Enemies : node.enemyWave;
        std::istringstream iss(waveStr);
        std::string tok;
        while (iss >> tok) {
            size_t c1 = tok.find(':'), c2 = tok.rfind(':');
            if (c1 == std::string::npos || c1 == c2) continue;
            spawnEnemyUnit(tok.substr(0, c1), std::stoi(tok.substr(c1+1, c2-c1-1)), std::stoi(tok.substr(c2+1)), uidGen);
        }
        showToast("第 " + std::to_string(defendWaveCur) + "/" + std::to_string(defendWaveMax) + " 波敌军杀到！守住要塞！");
    }

    void cleanupDeathsAndCheckEnd() {
        bool kingDead = false, bossAlive = false, hasBoss = false;
        int enemyAlive = 0;
        for (const auto& u : units) {
            if (u.isBoss) { hasBoss = true; if (u.alive()) bossAlive = true; }
            if (u.enemy && u.alive()) enemyAlive++;
            if (!u.enemy && u.archetypeId == "hero_king" && !u.alive()) kingDead = true;
        }
        if (kingDead || (victoryRule == VictoryRule::DefendCastle && castleHp <= 0)) {
            battlePhase = BattlePhase::Defeat;
            return;
        }
        if (victoryRule == VictoryRule::DefendCastle && enemyAlive == 0 && defendWaveCur < defendWaveMax) {
            spawnNextDefendWave();
            return;
        }
        if (currentNodeId == 4 && !crystalClaimed) {
            if (!enemyAlive && !bridgeReady()) showToast("星晶还在对岸。用 W 浇向熔岩中部，造出两格宽的桥。");
            return;
        }
        bool win = crystalClaimed || (enemyAlive == 0) || (hasBoss && !bossAlive);
        if (win) {
            battlePhase = BattlePhase::Victory;
            handleBattleVictory();
        }
    }

    void handleBattleVictory() {
        const auto& node = db.mapNodes[currentNodeId];
        bool firstClear = (clearedNodes.count(currentNodeId) == 0);
        lesson = Lesson::Off;
        if (node.unlockSpellIdx >= 0) unlockedSpells.insert(node.unlockSpellIdx);
        clearedNodes.insert(currentNodeId);
        for (int nxt : node.nextNodes) unlockedNodes.insert(nxt);

        // Compute Kingdom Rush 1 Star Rating (1..3 Stars!)
        int kingHpPct = 100;
        for (const auto& u : units) if (u.archetypeId == "hero_king") kingHpPct = (u.hp * 100) / std::max(1, u.maxHp);
        int earnedStars = (kingHpPct >= 65 && (castleMaxHp == 0 || castleHp >= castleMaxHp * 2 / 3)) ? 3
                        : (kingHpPct >= 35 ? 2 : 1);
        bool lostAlly = std::any_of(units.begin(),units.end(),[](const BattleUnit& u) {
            return !u.enemy && !u.isSummon && !u.alive();
        });
        if (turn > (currentNodeId == 0 ? 3 : 10) || lostAlly ||
            (currentNodeId == 0 && !terrainChanges) || (currentNodeId == 4 && !bridgeReady()))
            earnedStars = std::min(earnedStars, 2);
        int prevStars = nodeStars.count(currentNodeId) ? nodeStars[currentNodeId] : 0;
        int deltaStars = std::max(0, earnedStars - prevStars);
        nodeStars[currentNodeId] = std::max(prevStars, earnedStars);
        stars += deltaStars;
        totalStarsEarned += deltaStars;
        lastStarsWon = earnedStars;

        // Gold Reward (+40% at Night, +4 from Royal Star Tree Lv1!)
        int baseGold = (node.kind == NodeKind::ActBoss) ? 14 : (node.kind == NodeKind::FinalBoss ? 25 : (node.kind == NodeKind::RainMirage ? 16 : 9));
        if (battleIsNight) baseGold = (int)std::round(baseGold * 1.4f);
        if (upgradeTier[(int)UnitCategory::Royal] >= 1) baseGold += 4;
        gold += baseGold;
        score += earnedStars * 200 + baseGold * 20;
        lastGoldWon = baseGold;

        // 造梦西游4 Equipment Loot Drops from slain enemies / elites / Night Demons / Rain Spirits / Bosses!
        lastLootNames.clear();
        bool killedRareSpecial = false;
        for (const auto& u : units) {
            if (u.enemy && !u.alive()) {
                if (u.isRareSpecial) killedRareSpecial = true;
                if (u.archetypeId == "enemy_night_demon") unlockAchievement("ach_night_slayer");
                if (u.archetypeId == "enemy_rain_spirit") unlockAchievement("ach_rain_hunter");
            }
        }
        if (earnedStars >= 3) unlockAchievement("ach_three_stars");

        if (killedRareSpecial || node.kind == NodeKind::ActBoss || node.kind == NodeKind::FinalBoss || node.kind == NodeKind::RainMirage) {
            lastLootNames.push_back(rollRandomEquipment(Rarity::Rare)); // Guaranteed Blue/Purple/Gold!
        } else {
            lastLootNames.push_back(rollRandomEquipment(upgradeTier[4] >= 1 ? Rarity::Uncommon : Rarity::Common));
        }
        if (battleIsNight) {
            lastLootNames.push_back(rollRandomEquipment(Rarity::Rare)); // Bonus Night Demon Treasure!
        }

        // Crystal Shard Reclaimed
        std::string extraMsg;
        if (firstClear && node.kind == NodeKind::ActBoss && crystalsCollected < 3) {
            extraMsg = "夺回星晶碎片：【" + db.shardNames[crystalsCollected] + "】！全军生命上限 +4！";
            if (currentNodeId == 3) extraMsg += "\n解锁潮汐造桥与王冠共鸣。战术阶段按 C 可救援全队。";
            if (currentNodeId == 9) extraMsg += "\n龙焰映出艾琳自己合上牢门的身影。她正用星光封印深渊。你学会了【星光启示】。";
            crystalsCollected++;
            globalHpBonus += 4;
            addConsumable(ConsumableKind::CrystalAegis, 1);
        }

        // Advance World TimeOfDay by 1 step after EVERY stage! (Req #9!)
        advanceTimeOfDay();
        rollTavernPool();

        // Final Boss -> Launch 5-Slide Ending CG!
        if (node.kind == NodeKind::FinalBoss) {
            unlockAchievement("ach_crown_dawn");
            saveProgress();
            cgSlideIdx = 0; cgElapsed = 0; cgFlipProgress = 0; cgPrevSlideIdx = -1;
            overlay = OverlayKind::CrownChoice;
            return;
        }

        lastRescueTitle.clear(); lastRescueBody.clear(); lastRescueSprite.clear();
        if (firstClear && !node.rescueUnitId.empty() && (int)roster.size() < armyCap) {
            recruitHero(node.rescueUnitId, node.rescueOrigin, 0);
            const auto& arch = db.getUnit(node.rescueUnitId);
            lastRescueTitle = "新战友入列 · " + arch.name + "（" + std::to_string(arch.footprint) + "×" + std::to_string(arch.footprint) + "）";
            lastRescueBody = node.rescueDialogue + "\n【来路】" + node.rescueOrigin;
            lastRescueSprite = arch.spritePath;
        }
        lastVictorySummary = "攻克【" + node.name + "】！获得 " + std::to_string(earnedStars) + "★ 评价"
                           + (deltaStars > 0 ? ("（新增 +" + std::to_string(deltaStars) + " 铁匠铺星星）") : "")
                           + "，战利金币 +" + std::to_string(baseGold) + "。";
        if (!extraMsg.empty()) lastVictorySummary += "\n" + extraMsg;
        lastVictorySummary += "\n天色流转：当前进入【" + timeOfDayName(timeOfDay) + "】";
        overlay = OverlayKind::VictorySpoils;
        saveProgress();
    }

    void saveProgress() {
        if (readOnlyDemo || invalidSave) return;
        std::ofstream f("savegame_v2.tmp");
        saveFailed = true;
        if (!f) return;
        f << gold << " " << stars << " " << totalStarsEarned << " " << score << " " << nextUid << " " << nextEquipInstId << " "
          << globalAtkBonus << " " << globalHpBonus << " " << crystalsCollected << " " << currentAct << " " << (int)timeOfDay << "\n";
        for (int i = 0; i < 5; ++i) f << upgradeTier[i] << " ";
        f << "\n";
        f << clearedNodes.size(); for (int x : clearedNodes) f << " " << x; f << "\n";
        f << unlockedNodes.size(); for (int x : unlockedNodes) f << " " << x; f << "\n";
        f << unlockedSpells.size(); for (int x : unlockedSpells) f << " " << x; f << "\n";
        f << discoveredUnits.size() << "\n"; for (const auto& s : discoveredUnits) f << s << "\n";
        f << roster.size() << "\n";
        for (const auto& r : roster) {
            f << r.uid << " " << r.archetypeId << " " << r.homeX << " " << r.homeY << " " << r.affixIdx << " "
              << r.bonusHp << " " << r.bonusAtk << " " << r.bonusGuard << " " << r.bonusSpeed << " " << r.bonusPierce << " " << r.lifesteal << " "
              << r.equipWeapon << " " << r.equipArmor << " " << r.equipRelic << "|" << r.origin << "\n";
        }
        f << inventory.size() << "\n";
        for (const auto& eq : inventory) f << eq.instanceId << " " << eq.defId << " " << eq.equippedHeroUid << "\n";
        f << belt.size() << "\n";
        for (const auto& b : belt) f << (int)b.kind << " " << b.count << "\n";
        f << nodeStars.size();
        for (const auto& kv : nodeStars) f << " " << kv.first << " " << kv.second;
        f << "\n";
        f << settings.gameSpeed << " " << settings.masterVol << " " << settings.bgmVol << " " << settings.sfxVol << " " << (int)settings.muted << " " << (int)settings.autoPauseTactical << " " << (int)settings.showHpBars << "\n";
        f << "CROWN31 " << rainMirageActive << " " << rainNodes.size();
        for (int id : rainNodes) f << " " << id;
        f << "\n" << tavernPool.size() << "\n";
        for (const auto& c : tavernPool)
            f << c.archetypeId << ' ' << c.affixIdx << ' ' << c.price << ' ' << c.hired << "\n";
        f << sheepClickCount << " " << sheepPopped << " " << bonfireLit << " " << hollowBenchRested
          << " " << oneRingFound << " " << frostmourneClicked << "\n" << rng << "\n";
        f.close();
        if (!f) return;
        std::error_code error;
        std::filesystem::rename("savegame_v2.tmp", "savegame_v2.dat", error);
        saveFailed = bool(error);
        hasSaveFile = !roster.empty();
    }

    bool loadProgress() {
        GameState snapshot;
        snapshot.db = db;
        snapshot.unlockedAchievements = unlockedAchievements;
        if (!snapshot.readCampaign()) {
            invalidSave = std::filesystem::exists("savegame_v2.dat");
            return false;
        }
        *this = std::move(snapshot);
        return hasSaveFile;
    }

    bool readCampaign() {
        std::ifstream f("savegame_v2.dat");
        if (!f) { hasSaveFile = false; return false; }
        int tod = 1;
        if (!(f >> gold >> stars >> totalStarsEarned >> score >> nextUid >> nextEquipInstId >> globalAtkBonus >> globalHpBonus >> crystalsCollected >> currentAct >> tod)) return false;
        if (tod < 0 || tod > 3 || currentAct < 0 || currentAct >= (int)db.actNames.size()
            || crystalsCollected < 0 || crystalsCollected > 3) return false;
        timeOfDay = (TimeOfDay)tod;
        visualTimeOfDay = (float)tod;
        for (int i = 0; i < 5; ++i) f >> upgradeTier[i];
        clearedNodes.clear(); unlockedNodes.clear(); unlockedSpells.clear(); discoveredUnits.clear(); roster.clear(); inventory.clear(); belt.clear();
        size_t n = 0;
        auto readSet = [&](std::set<int>& result, size_t limit) {
            if (!(f >> n) || n > limit) return false;
            for (size_t i = 0; i < n; ++i) {
                int id;
                if (!(f >> id) || id < 0 || (size_t)id >= limit) return false;
                result.insert(id);
            }
            return true;
        };
        if (!readSet(clearedNodes, db.mapNodes.size()) || !readSet(unlockedNodes, db.mapNodes.size())
            || !readSet(unlockedSpells, db.spells.size())) return false;
        if (!(f >> n) || n > db.units.size()) return false;
        std::string line; std::getline(f, line);
        for (size_t i = 0; i < n; ++i) { std::getline(f, line); if (!line.empty()) discoveredUnits.insert(line); }
        if (!(f >> n) || n > (size_t)armyCap) return false;
        std::getline(f, line);
        for (size_t i = 0; i < n; ++i) {
            std::getline(f, line);
            size_t bar = line.find('|');
            if (bar == std::string::npos) return false;
            std::istringstream iss(line.substr(0, bar));
            RosterUnit r;
            iss >> r.uid >> r.archetypeId >> r.homeX >> r.homeY >> r.affixIdx >> r.bonusHp >> r.bonusAtk >> r.bonusGuard >> r.bonusSpeed >> r.bonusPierce >> r.lifesteal >> r.equipWeapon >> r.equipArmor >> r.equipRelic;
            if (!iss || !db.unitIndex.count(r.archetypeId)) return false;
            r.origin = line.substr(bar + 1);
            roster.push_back(r);
        }
        if (!(f >> n)) return false;
        for (size_t i = 0; i < n; ++i) {
            OwnedEquip oe; f >> oe.instanceId >> oe.defId >> oe.equippedHeroUid;
            if (!f || !db.equipIndex.count(oe.defId)) return false;
            inventory.push_back(oe);
        }
        if (!(f >> n) || n > 4) return false;
        for (size_t i = 0; i < n; ++i) {
            int k, cnt;
            if (!(f >> k >> cnt) || k < 0 || k >= (int)db.consumables.size()) return false;
            belt.push_back({(ConsumableKind)k, cnt});
        }
        nodeStars.clear();
        if (!(f >> n) || n > db.mapNodes.size()) return false;
        for (size_t i = 0; i < n; ++i) {
            int nid, st;
            if (!(f >> nid >> st) || !clearedNodes.count(nid)) return false;
            nodeStars[nid] = st;
        }
        int m = 0, ap = 0, sh = 1;
        if (f >> settings.gameSpeed >> settings.masterVol >> settings.bgmVol >> settings.sfxVol >> m >> ap >> sh) {
            settings.muted = (m != 0); settings.autoPauseTactical = (ap != 0); settings.showHpBars = (sh != 0);
        }
        if (!roster.empty()) backpackSelectedHeroUid = roster[0].uid;
        if (!inventory.empty()) backpackPage = (int(inventory.size()) - 1) / itemsPerPage;
        std::string marker;
        if (f >> marker) {
            if (marker != "CROWN31" || !(f >> rainMirageActive) || !readSet(rainNodes, db.mapNodes.size())) return false;
            if (!(f >> n) || (n != 4 && !roster.empty()) || n > 4) return false;
            for (size_t i = 0; i < n; ++i) {
                TavernCandidate c;
                if (!(f >> c.archetypeId >> c.affixIdx >> c.price >> c.hired) ||
                    !db.unitIndex.count(c.archetypeId) || c.affixIdx < 0 || c.affixIdx >= (int)db.affixes.size()) return false;
                tavernPool.push_back(c);
            }
            if (!(f >> sheepClickCount >> sheepPopped >> bonfireLit >> hollowBenchRested
                  >> oneRingFound >> frostmourneClicked >> rng)) return false;
        } else if (!roster.empty()) {
            rollTavernPool(); // Earlier saves did not record weather or candidates.
        }
        hasSaveFile = !roster.empty() && roster.front().archetypeId == "hero_king" && unlockedNodes.count(0);
        return roster.empty() || hasSaveFile;
    }
};

} // namespace crown
