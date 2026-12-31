// Fixed troop order matches troop[] and the original anime portrait atlas (company_moe.png).
// The same order selects both the caption and WAV, independent of recruitment order.
enum class VoiceOrder { Move, Attack, Mine };
inline constexpr const char *voiceOrderNames[] = {"行军", "进攻", "矿区"};
struct MandarinVoice {
    const char *lines[3];
    unsigned color;
    const char *charName;
    const char *langTag;
};
inline constexpr MandarinVoice mandarinVoices[] = {
    {{"大家，跟紧我！", "白兵战，出击！", "趁现在做好准备！"}, 0xff7b89, "莉莉丝 · 剑姬", "日语萌音"},
    {{"你也想加入吗？", "好呀，交给我！", "太好啦，诶嘿嘿♪"}, 0x9dc4ff, "米拉 · 圣盾", "日语萌音"},
    {{"这就来帮忙啦♪", "一定要守护大家！", "梦里的约定哦♪"}, 0x8ef0cf, "苏菲 · 弓娘", "日语萌音"},
    {{"今后也多多关照！", "放马过来吧！", "交给我搞定啦！"}, 0xe5eaff, "艾琳 · 枪姬", "日语萌音"},
    {{"祈愿之光降临！", "现在才刚开始呢！", "太好啦，攻破咯！"}, 0xffe07d, "露娜 · 巫女", "日语萌音"},
    {{"尽管放马过来吧！", "据点拿下啦！", "随时依靠我哦♪"}, 0xffa366, "帕蒂 · 锤娘", "日语萌音"},
    {{"在磨蹭什么呢？", "花鸟风月！", "安心沉睡吧！"}, 0xd69cff, "影铃 · 猫忍", "日语萌音"},
    {{"星穹魔女在此！", "做好觉悟吧！", "哼哼～交给我！"}, 0xa8c2ff, "星璃 · 魔女", "日语萌音"},
    {{"喂，别东张西望！", "好了，出发吧！", "有事随时联系我。"}, 0xff97ab, "可可 · 斥候", "日语萌音"},
    {{"注意六点钟方向！", "锁定目标！", "十五分钟足够了！"}, 0x98c3fa, "薇薇安 · 弩姬", "日语萌音"},
    {{"哦？该我出马啦！", "蝶火燎原！", "顺风顺水！"}, 0xff9671, "绯红 · 斧娘", "日语萌音"},
    {{"你、你好呀！", "大家最棒啦！冲呀！", "节奏交给我吧！"}, 0xffb3c6, "米可 · 鼓娘", "日语萌音"},
    {{"要更快一点吗？", "冰结之舞，出击！", "绝不间断哦。"}, 0x8cd3ff, "雪奈 · 冰姬", "日语萌音"},
    {{"哎呀，真乖呢♪", "我很中意呢♪", "真让人期待呢！"}, 0xe29cff, "蕾雅 · 枪姬", "日语萌音"},
    {{"新的战斗开始了！", "圣洁的本怀呢！", "非常开心哦♪"}, 0xffe9ad, "圣歌 · 骑士", "日语萌音"},
    {{"吵死了吵死了！", "蹦蹦炸弹，发射！", "全部弹起来吧！"}, 0xff7b66, "焰儿 · 爆破", "日语萌音"},
    {{"干得不错。", "全部冻结吧！", "听我号令！"}, 0xc4a8ff, "夜汐 · 守钟", "日语萌音"},
    {{"呜，不得了啦！", "好厉害！", "好可爱♪"}, 0xffdb76, "团子 · 矿娘", "日语萌音"},
    {{"明白啦！", "交给人家吧！", "欢迎回来呀♪"}, 0xff7f56, "赤焰 · 龙姬", "日语萌音"},
    {{"随时呼唤我哦！", "炮火准备完毕！", "休养生息！"}, 0xffaac9, "蜜桃 · 炮娘", "日语萌音"},
    {{"还要变得更强！", "更加华丽吧！", "唔姆唔姆！"}, 0xfff1a3, "曦光 · 圣姬", "日语萌音"},
};
static_assert(std::size(mandarinVoices) == std::size(troop));
inline constexpr bool hasVoice(int kind) {
    return kind >= 0 && kind < int(std::size(mandarinVoices));
}
inline const char *dispatchLine(int kind, VoiceOrder order) {
    return mandarinVoices[kind].lines[static_cast<int>(order)];
}
inline string dispatchSound(int kind, VoiceOrder order) {
    constexpr const char *prefix[] = {"moe_move_", "moe_attack_", "moe_mine_"};
    return prefix[static_cast<int>(order)] + to_string(kind);
}
