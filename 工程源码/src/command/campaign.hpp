#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
namespace march {
using std::string;
using std::to_string;
using std::array;
using std::vector;
struct Corps {
    const char *name, *role, *ability;
    int unlock,cost,hp,power,reach,speed;
    float interval, cooldown;
};
inline constexpr Corps troop[]={
    {"剑士","快攻","轻装先锋，开局可生产，适合抢旗突进",0,33,95,17,53,106,.85f,1.8f},
    {"盾卫","前排","重盾格挡，抗住箭雨",1,40,215,15,51,67,1.18f,3.2f},
    {"弓手","远射","开局可生产，远程持续齐射与火箭攻城",0,35,68,20,276,86,1.19f,2.8f},
    {"长枪兵","破甲","长枪刺穿盾甲，专克盾卫",1,45,138,28,102,89,1.22f,3.1f},
    {"祈灯师","治疗","灯火 · 治疗身边的友军",2,55,96,16,219,76,1.36f,4.8f},
    {"破城锤","攻城","撼地 · 攻城拆墙极快，亦擅长重建",3,75,372,51,66,59,1.66f,6},
    {"逐风刃","突袭","穿风 · 冲刺并斩伤沿途敌军",5,60,136,24,58,147,.72f,4.6f},
    {"星术士","爆发","落星 · 轰击目标周围敌军",7,85,118,60,242,73,1.7f,6},
    {"斥候","侦察","信鹰 · 越野侦察，视野广，能快速重建废墟",1,24,106,18,61,161,.86f,2.5f},
    {"劲弩手","破盾","穿甲 · 强弩无视格挡，击晕目标",2,52,92,40,293,74,1.73f,4},
    {"双斧兵","横扫","旋斩 · 横扫近敌，残血时更强",2,62,174,26,61,96,.93f,4.5f},
    {"鼓手","鼓舞","急奏 · 周围友军猛烈快攻 4 秒",3,56,124,13,73,87,1.16f,5},
    {"霜巫","冰控","冰径 · 冻结目标周围敌军 2 秒",4,73,89,23,253,80,1.52f,5},
    {"火枪手","狙击","瞄准 · 远距离重击单个目标",5,67,76,80,363,69,2.05f,5},
    {"圣盾骑","护卫","圣域 · 附近友军减伤一半 4 秒",6,95,452,39,64,81,1.21f,6},
    {"爆破兵","火炮","燃爆 · 范围爆破，攻城造成双倍伤害",7,94,122,70,307,59,2.3f,7},
    {"守钟人","首领","钟摆 · 震慑周围所有敌军",0,0,980,49,101,55,1.52f,0},
    {"矿兵","采矿·工匠","进驻金矿采掘推车回城；重建与扩建城堡速度 3 倍！",0,40,145,12,50,74,1.25f,2.5f},
    {"炽焰火龙","巨龙BOSS","烈焰吐息 · 极难击杀的史诗巨龙，击杀掉落大量黄金与水晶",0,0,1850,78,195,62,1.65f,0},
    {"攻城车","重型器械","城堡升至 IV 阶解锁 · 投射烈火巨石重创城墙",4,125,680,58,280,44,1.95f,8},
    {"圣殿骑","奇观兵种","占领并重建【太阳古殿奇观】方可招募 · 辉光横扫，攻防极强",0,115,640,46,68,84,1.12f,5}
};
inline constexpr int spellCrystalCost[] = {3, 2, 3, 3, 4, 5};
struct Art {const char *name,*desc;int unlock;float cd=0;};
inline constexpr Art passives[]={
    {"快镐","矿工开采用时缩短 35%",0},{"疾行","全军移速提升 22%",1},{"铁壁","减免 16% 伤害",3},
    {"操练","全军攻击加快 22%",4},{"丰收","每袋矿石多装 5 金",6},{"不屈","附身时伤害翻倍，受伤减半",8}
};
inline constexpr Art spells[]={
    {"陨火","范围轰击，造成 95 伤害",0,16},{"春雨","范围治疗，恢复 110 生命",0,14},{"霜环","冰封 3 秒，造成 38 伤害",2,14},
    {"号角","范围友军猛烈快攻 7 秒",4,17},{"天雷","重击 170，眩晕 1 秒",6,21},{"援兵","在目标处召来两名剑士",8,22}
};
struct Chapter {
    const char *title,*intro,*end,*scout;
    array<int,8> wave;
};
struct StageStory {
    const char *actName, *chronicle, *fogIntel;
};
// 原创九幕长卷：《绯冕远征记 · 青穗苹果酒与编号 W-09》
// 节奏：前期轻松喜剧日常 → 中期伏笔与认知契约异常 → 后期暴雨摊牌与烬冠火山温柔终章
inline constexpr StageStory stageStories[] = {
    {"第一幕 · 青穗酒馆的欠条与苹果酒",
     "烬渊黑塔收容总署昨晚炸了锅——总控级奇物【绯冕王戒】被叛逃高管连夜顺走，顺手还把青穗谷苹果酒的冷链物流截了个干干净净。霜铁稽查队连夜封村，搞得青帆镇酒馆连半杯果酒都倒不出来。\n黄昏的油灯下，一个戴着白色樱花软帽、淡蓝卷发微翘的少女从帘后探出半颗脑袋，红宝石般的眸子滴溜溜转着，一把拽住你的披风袖口：“小领主嘛～行行好！人家只是旷工跑来青穗村续杯，谁知道黑骑查岗队这么快就找上门了！借你王棋小队帮姐姐打跑这帮扫兴鬼，顺便把荒野里那几只【荒丘僵尸】藏着的私房钱抢来抵酒账嘛♪”",
     "【极简 4 城 · 全西岸无河桥 · 无奇观】敌军：黑骑查岗队（1路） · 随机野怪：【荒丘僵尸】守护宝箱 · 直接按住小队旗帜拉去挖矿、清野、拆空城，爽快上手！"},
    {"第二幕 · 寒鸦岭的红头罚单",
     "刚扛着两桶青穗苹果酒走出村口，寒鸦岭冷雾林里便蹦出一队举着烫金板夹的霜铁考勤督察：“站住！无证持剑、私带矿兵、在非露营区烤苹果，全部按《黑塔考勤法》扣发本月绩效并没收甜点！”\n绯纱“唰”地躲到你背后，气呼呼地鼓起两颊，小黑翼啪嗒啪嗒扇个不停：“呜哇，是稽查部那群连喝水都要打卡的木头人！领主大人快带兵跨过鹰峡木桥揍扁他们——对了，林子里的【渡鸦骷髅】翅膀里夹着亮晶晶的魔核水晶，打完记得分姐姐一颗当发饰哦♪”",
     "【简洁 5 城 · 初识单桥攻防 · 无奇观】敌军：霜铁督察部（1路） · 随机野怪：【渡鸦骷髅】 · 守城弓手只能攻击道路目标，绕开火力点再拆城！"},
    {"第三幕 · 银叶谷的萤火诗会与古殿",
     "银星河畔飘着金秋落叶与细碎萤火。你本想向精灵长老银弦打听王戒去向，却撞见精灵们正在举办《熬夜写十四行诗大赛》；河对岸焦铁狼骑与灰洞地精则为了“谁该先领加班烤肉”吵得掀翻了桥头。\n绯纱摇着红黑折扇狡黠地冲你眨眨眼：“哼哼，本小姐最擅长趁乱捡漏啦！等那两群笨蛋在桥头掐得头破血流，咱们先清掉林间的【幽林巨蛛】练出老兵，再一口气吞下河心那座稀有的【太阳古殿奇观】！”——只是临别时，长老银弦却深深望了绯纱的红丝带一眼，低声念出一句只有她听见的古语：“迷途的九号之影啊……愿你这一回，能找到真正想守住的人。”",
     "【中型 8 城 · ★稀有奇观关（太阳古殿 + 炽焰火龙）】敌军：狼骑 + 地精（2路互耗） · 随机野怪：【幽林巨蛛】 · 夺下太阳古殿可产圣殿骑并开放三、四级研究！"},
    {"第四幕 · 深炉温泉事故与七十三号杂音",
     "赤岩地宫的矮人原本想在地底挖一座“大陆第一恒温硫磺澡堂”，结果一镐子凿穿了深渊收容壁，不仅放出成群荒原兽兵与巨魔，连地底【独眼巨人】都扛着狼牙棒跑出来讨要百年加班费。\n火把在岩壁上跳动时，绯纱忽然在矿车旁僵住了半秒，空气里仿佛掠过一阵冰冷刺耳的电流杂音：“……警告，异常收容单元 W-09，认知滤网同步率降至 73%……”你察觉不对回头望她，少女却一秒换回明媚笑脸，晃着酒杯蹭过来：“没、没什么啦！就是地底黑漆漆的有点冷——笨蛋领主，打完这仗要请我喝双倍热红酒压惊哦♪”",
     "【矿坑 9 城 · 地底双线 · 无奇观】敌军：深炉兽兵 + 深渊巨魔（2路） · 随机野怪：【独眼巨人】爆高额金币 · 护好金矿推车，升级主城 IV 阶解锁四级研究！"},
    {"第五幕 · 焦铁 007 熔炉与揉皱的铁牌",
     "叛逃的白袍监工苍鸦在黑曜钟塔搞起了“铁甲蛮族 007 流水线”，黑蛮地外包部和暗影秘法团闻风赶来抢单，赤红焦烟峡谷彻底沦为四方大乱斗。\n夜半扎营，篝火噼啪作响。你起夜巡营时，看见绯纱独自背对着火光蹲在石头后，指尖竟一缕缕飘落出半透明的淡蓝星屑。她听见脚步声，慌忙把手藏进红黑蕾丝袖口，强撑着昂起下巴嘴硬：“才、才不是受伤！本小姐只是翅膀换季掉毛而已！明天赶紧升主城造攻城车，把苍鸦那破打卡钟砸个稀巴烂！”——等她靠着帐篷睡着后，你在灰烬边拾起一张被揉皱的冷铁工牌，上面刻着：【W-09 绯纱 · 逆向契约稳定度 41%】。",
     "【大关 13 城 · 四方群雄混战 · 无奇观】敌军：3 路强敌彼此混战 · 随机野怪：【暗影霜狼人】 · 主城升 IV 阶造攻城车，趁三敌火并逐个击破！"},
    {"第六幕 · 暴雨里的编号 W-09",
     "听雨谷倾盆大雨砸得霜角堡石墙白茫茫一片。雷鸣炸裂雨幕的刹那，一道毫无感情的冷酷通告响彻整片峡谷——「烬渊黑塔收容总署全频广播：逃逸单元 W-09（第九影灵 · 绯纱），主戒逆向回收倒计时已启动。即刻处决身旁人类领主，或接受彻底抹除。」\n雨水顺着白色樱花帽檐滴落。绯纱脸色煞白地攥紧你湿透的披风角，第一次收起所有嬉皮笑脸与撒娇，红眸里盈满惊慌与自责，声音发颤：“……对不起，骗了你一路。我根本不是什么逃班的酒馆小姐……我是黑塔逃出来的第九影灵。一开始……真的只是想利用你把烬渊搅乱、偷了王戒逃命的。你现在赶我走吧……趁我还没连累你……”",
     "【暴雨 10 城 · 守桥反攻 · 无奇观】敌军：铁甲蛮族 + 苍鸦攻城军 · 随机野怪：【暴雨石像鬼】 · 守住桥头防线，清野补充水晶，用春雨稳住前排！"},
    {"第七幕 · 雪落白城与温热的半瓶苹果酒",
     "漫天大雪覆住了雪冠白城七层高塔，烬渊主力远征军倾巢压境。你没有赶走绯纱——听雨谷那个雨夜，你只是把一件干爽的披风盖在了她淋湿的樱花软帽上；此刻出征前，你又把一瓶贴在怀里焐得温热的青穗苹果酒塞进她冰凉的手心。\n淡蓝短发的少女怔怔望着酒瓶，忽然吸了吸鼻子，又倔强地鼓起腮帮子瞪你：“大笨蛋……明明知道我是影灵，还对我这么好干嘛呀！害人家连背叛都下不了手了……”她仰头饮下一口暖酒，眼底重新亮起比雪原极光还耀眼的红光：“既然如此，今天就把墨渊的王牌军团全扫出雪原！咱们一起去把那份该死的【主戒契约】撕成漫天雪花！”",
     "【史诗 14 城全图 · ★稀有奇观关（太阳古殿 + 炽焰火龙）】敌军：烬渊远征军主力 1v1 宿命对决 · 随机野怪：【冻土骸骨领主】 · 夺古殿、炼黄金英雄、正面破白城之围！"},
    {"第八幕 · 黑门熔毁警报与红丝带上的金环",
     "铁棘黑门在刺耳的「终末熔毁」钟声里轰然洞开。失控暴走的绯冕王戒像一颗即将坍缩的黑太阳，正疯狂抽干霜辉大地的生机与记忆。霜铁督军在灰云中冷笑宣告：除非第九影灵以自身全部灵魂作容器进行逆向收容，否则黑门前整支联军都将在白光中灰飞烟灭。\n绯纱站在火山灰风里，悄悄把一直系在帽檐红丝带尾端的那枚小小金环解了下来，认真放进你掌心。她笑得像第一天在青穗酒馆偷喝苹果酒时一样灿烂：“喂，小领主，说好了哦——替我砸开这道黑门。至于门后的烂摊子……姐姐可是活了千年的大前辈，哪有让小朋友走在最前面的道理呀？”",
     "【攻坚 13 城 · 黑门双路决战 · 无奇观】敌军：烬冠禁卫 + 赤沙南军 · 随机野怪：【魔门三头犬】 · 夺取海量水晶法术轰炸，全力合围黑门！"},
    {"终幕 · 明日晨光与缠上王旗的红丝带",
     "黑曜石谷底熔岩奔涌，烬冠主塔之巅的暗瞳在尖啸中寸寸碎裂。你率领绯冕王庭发起了倾尽一切的最后总攻。\n站在滚烫的岩崖边缘，绯纱身后的黑翼已经化作半透明的星蓝微光与纷飞的粉色樱花瓣。她转过身，在漫天炽烈的风暴里对你比了个最后一次俏皮的剪刀手，滚烫的泪光顺着微笑的脸颊滑落：“编号 W-09 绯纱，今日全勤打卡完毕——小领主，别露出那种快哭的表情嘛，太难看啦。等攻破烬冠主塔，记得替我去青穗村把酒窖里最后一桶苹果酒喝光。拉过钩的……一定要，替我看到明天的太阳哦。”",
     "【终极 14 城全图 · ★稀有奇观大决战（太阳古殿 + 末日炎龙）】敌军：墨渊亲卫 + 霜铁督军 + 暗影影灵 · 随机野怪：【末日熔岩泰坦】 · 攻陷烬冠主塔，赢下献给绯纱的黎明！"}
};

// 流畅六话剧情漫画：《绯纱与小领主的远征手记》（进入设置 / 开始游戏 / 阅读漫画自动伴奏：Enchanted Valley）
struct ComicEpisode {
    const char *epTag, *title, *moodTag, *narration, *feishaQuote;
    int weatherFx; // 0=fireflies, 1=embers+stars, 2=sakura+leaves, 3=sparks+glitch, 4=rain+snow, 5=farewell_petals
};
inline constexpr ComicEpisode comicEpisodes[] = {
    {"第一话", "青穗酒馆的欠条与苹果酒", "轻喜初遇 · 青穗黄昏",
     "那是远征开始前最寻常的一个青穗黄昏。油灯把木吧台照得暖融融的，门帘后却悄悄探出一顶缀着樱花瓣的白色软帽——淡蓝卷发的少女正盯着两杯冒着金黄气泡的苹果酒咽口水。没过三分钟，这个自称“只是旷工散心”的小恶魔就理直气壮地抱住了你的衣袖，把一场拯救大陆的史诗征途，硬生生谈成了“打完仗请喝十桶果酒”的荒唐约定。",
     "绯纱：“呜哇，这杯青穗苹果酒闪闪发光的耶！领主大人嘛～借你的王棋小队用一用，姐姐顺便带你走近道寻王戒，成交不许反悔哦♪”",
     0},
    {"第二话", "星空篝火与偷苹果贼", "温馨日常 · 弦月营地",
     "行军第三夜，你在弦月与萤火虫环绕的林间架起篝火，顺手用木签烤了两个裹着蜂蜜的红苹果。刚转身添柴，背后就传来轻手轻脚的脚步声——某只嘴上说着“本小姐只喝陈年佳酿”的淡蓝发恶魔，正踮着脚尖伸出两只小爪子偷偷摸向烤苹果。被抓个现行时，她鼓起腮帮子把木签藏到身后脸红得像熟透的晚霞，直到你笑着递过去更大的一串，两人才在银河下笑作一团。",
     "绯纱：“才、才不是偷吃呢！我是怕苹果烤糊了帮领主大人试毒嘛……哼！看在第二串这么甜的份上，今晚本小姐就勉为其难陪你守夜咯♪”",
     1},
    {"第三话", "风车原野与小旗指挥官", "元气行军 · 翠岭渡口",
     "清晨的风车在金色薄雾里吱呀转动，你学着她的法子把每支小队都系上轻巧的战旗，随手一拉便能绕过箭雨、端掉野怪老巢。路过寒鸦岭时她对着霜铁考勤督察气得直鼓脸，到了银叶谷古桥头又晃着红酒杯得意洋洋地替你庆功。那段日子里，阳光很暖、樱花很轻，你几乎真的以为，这场远征会一直这样吵吵闹闹地走下去。",
     "绯纱：“哼哼，本小姐挑中的指挥官果然最有天赋！拉小旗清野怪、趁两敌吵架抢古殿，等会儿到了桥头可得再干一杯庆祝呀♪”",
     2},
    {"第四话", "地底矿车与黑塔杂音", "悬疑伏笔 · 深炉与焦铁",
     "深入深炉矿窟时，绯纱对着闪闪发亮的黄金矿车兴奋得像捡到宝的小猫；在焦铁赤红熔炉外，她还摇着折扇嘲笑白袍苍鸦的 007 打卡钟楼。可就在那一晚地图摊开的寂静里，一道谁也没听清的冰冷电流声掠过了她的耳畔。星光之下，她指尖悄然溢出一缕淡蓝魂屑，半透明的翼尖微微一颤——那是【编号 W-09】第一次，在欢声笑语里露出锋利的倒计时。",
     "绯纱：“……『同步率 73%』？嘿嘿，别大惊小怪啦小领主，地底空气闷得人家眼花罢了！走吧，姐姐还等着看你造出攻城车呢。”",
     3},
    {"第五话", "暴雨、披风与雪原和解", "真相摊牌 · 听雨谷至白城",
     "听雨谷的倾盆暴雨冲垮了所有伪装。黑塔全频通告响彻云霄的瞬间，她以为自己终于要变回那个被所有人畏惧驱逐的第九影灵。可站在泥泞与雷声里，你什么狠话都没说，只是解下还带着体温的蓝色披风，轻轻盖在了她湿透的樱花软帽上。后来大雪覆盖雪冠白城，她捧着你怀里焐热的苹果酒，在极光下笑得比从前任何一次都要干净耀眼。",
     "绯纱：“大笨蛋领主……明知道我是影灵还把披风盖我头上，害人家眼泪止都止不住嘛。这一次，我不逃了——我要和你一起撕碎那份契约！”",
     4},
    {"第六话", "编号 W-09 · 明日晨光与红丝带", "温柔绝唱 · 烬冠火山与青穗黎明",
     "烬冠火山崩塌的那一刻，暴走的绯冕王戒卷起吞天噬地的白色熔毁风暴。没有犹豫，也没有告别仪式，那道淡蓝短发的纤细身影逆着烈风张开了正在消散的黑翼，像从前无数次挡在你身前耍赖那样，把整场毁灭牢牢拥入怀中。破碎的金环化作漫天银萤，风暴平息后的清晨，青穗风车在温柔的朝阳下重新转动——风里飘来几片粉色樱花，和一条轻轻缠上你王旗的红丝带。",
     "绯纱：“编号 W-09 绯纱，全勤打卡完毕。别哭啦笨蛋领主……替我喝完青穗最后一桶苹果酒。拉过钩的，一定要看到明天的太阳哦。”",
     5}
};
inline constexpr int comicEpisodeCount = int(std::size(comicEpisodes));

// 专属点播音乐盒曲库（全部 11 首均合法选用自 Kevin MacLeod CC BY 4.0 免费可商用原声，关卡推进随机掉落解锁！）
struct MusicTrack {
    const char *id, *title, *artist, *sceneTag;
    bool starter;
};
inline constexpr MusicTrack musicTracks[] = {
    {"bgm_lost",     "Enchanted Valley",  "Kevin MacLeod", "开始游戏 · 设置 · 剧情漫画",   true},
    {"bgm_prep",     "Folk Round",        "Kevin MacLeod", "备战区 · 远征大地图 · 军营",   true},
    {"bgm_mallow",   "Windswept",         "Kevin MacLeod", "新手试炼 · 第1关青穗启程",     true},
    {"bgm_subtitle", "Touching Moments",  "Kevin MacLeod", "第2/4关 · 雾林与矿窟冒险",     true},
    {"bgm_hanabi",   "Celtic Impulse",    "Kevin MacLeod", "普通冒险大反击 · 破城高燃",    false},
    {"bgm_imagine",  "Crusade",           "Kevin MacLeod", "第3/5/7关 · 史诗幻想战局",     false},
    {"bgm_angel",    "Heartbreaking",     "Kevin MacLeod", "第6/8/9关 · 雨雪羁绊与终幕",   false},
    {"bgm_emerald",  "Heroic Age",        "Kevin MacLeod", "青穗原野变奏 · 进度随机掉落",  false},
    {"bgm_crags",    "Stoneworld Battle", "Kevin MacLeod", "熔炉矿脉变奏 · 进度随机掉落",  false},
    {"bgm_boss",     "Dark Wizards",      "Kevin MacLeod", "黑门督战变奏 · 进度随机掉落",  false},
    {"bgm_ending",   "Sovereign",         "Kevin MacLeod", "黎明凯旋余韵 · 进度随机掉落",  false}
};
inline constexpr int musicTrackCount = int(std::size(musicTracks));
inline constexpr unsigned starterMusicMask() {
    unsigned m = 0;
    for (int i = 0; i < musicTrackCount; ++i) if (musicTracks[i].starter) m |= (1u << i);
    return m;
}

#include "mandarin.inc"

inline const char* troopDisplayName(int k, bool moe) {
    if (!moe || k < 0 || k > 20) return (k >= 0 && k <= 20) ? troop[k].name : "士兵";
    static constexpr const char* moeNames[21] = {
        "双马尾剑姬", "重盾圣女", "缎带弓娘", "银发枪姬",
        "提灯巫女",   "怪力锤娘", "暗夜猫忍", "星穹魔女",
        "兔耳斥候娘", "兔尾弩姬", "狂气斧娘", "偶像鼓娘",
        "雪女冰姬",   "洋装枪姬", "白翼骑士姬","红帽炸弹萝莉",
        "暗月影灵女王","呆毛小矿娘","炽焰赤龙娘","花车炮娘","太阳花嫁圣姬"
    };
    return moeNames[k];
}
inline const char* wildDisplayName(int sp, bool moe) {
    static constexpr const char* moeWilds[10] = {
        "果冻史莱姆娘", "符纸僵尸娘", "渡鸦哥特骨娘", "蛛丝暗黑姬", "独眼怪力大姐头",
        "狼耳狂野娘",   "蝙蝠翼石像娘","冰霜骨冠女王", "三犬耳地狱娘","熔岩炎发龙姬"
    };
    if (moe && sp >= 0 && sp < 10) return moeWilds[sp];
    return nullptr;
}

inline constexpr const char* wraithTips[] = {
    "绯纱晃着酒杯笑眯眯：“第一关地图很小巧哦！先拉矿兵小旗挖金矿，顺手把荒野里的【荒丘僵尸】揍扁拿宝箱，无人守城拆墙超快的♪”",
    "绯纱鼓着腮帮子撒娇：“考勤部那群讨厌鬼把鹰峡桥炸了嘛～领主大人快修桥绕过去，记得别忘了林子里掉水晶的【渡鸦骷髅】哦！”",
    "绯纱得意地摇着小扇子：“哼哼，狼骑和地精正在吵架呢！咱们偷偷拉小旗打完【幽林巨蛛】升个老兵，再去把古殿揣进兜里～”",
    "绯纱揉了揉额角又瞬间笑开：“深炉矿窟的【独眼巨人】看着凶，其实掉的金币超级多！打完这仗记得请姐姐喝热苹果酒呀♪”",
    "绯纱把发抖的指尖背在身后微笑：“白袍苍鸦搞三路人海战术，越乱越好打！主城升到 IV 阶造出攻城车，一口气碾过去吧。”",
    "绯纱低垂眼睫轻声道：“雨好大……如果我以后不小心消失了，你也要记得守住桥头、用【暴雨石像鬼】爆的水晶放春雨奶住士兵哦。”",
    "绯纱紧紧攥着温热的酒瓶：“这是雪原上的正面王牌决战！去斩杀【冻土骸骨领主】练满黄金英雄，咱们一起撕碎黑塔的契约！”",
    "绯纱眼里闪着微弱却坚定的红光：“黑门就在前面了……把【魔门三头犬】的秘宝全拿上，别回头，一直向前推进吧，小领主。”",
    "绯纱含泪笑着朝你伸出手：“最后一战啦，笨蛋领主。攻破烬冠主塔，让王戒的噩梦彻底结束——剩下的熔毁余波，交给姐姐来挡住吧。”"
};

struct RegionCodex {
    int cityId, specialKind, unlockStage, unlockCastleLv;
    const char *terrain, *cityName, *specialName, *desc;
};
inline constexpr RegionCodex regionalCodex[] = {
    {4,  8, 0, 1, "翠岭山村", "风松山村", "山村游侠(斥候)", "占领并重建至 I 阶 后，山村可直接招募擅长探雾与双倍重建的游侠斥候"},
    {5,  4, 1, 2, "河畔水镇", "石桥水镇", "水驿祈灯师",     "占领并重建至 I 阶 后，河镇可招募随军疗伤的祈灯师，极大提升道路续航"},
    {6,  9, 2, 3, "高崖烽台", "鹰眼要塞", "鹰崖劲弩手",     "占领并重建至 I 阶 后，高崖可招募无视盾牌格挡、带眩晕的重装劲弩手"},
    {8,  5, 3, 4, "赤铜锻炉", "暮钟/白杨炉城", "铁炉破城锤",  "占领并重建至 I 阶 后，锻炉堡垒可就地打造专破高墙的重型破城锤"},
    {7, 20, 0, 1, "远古奇观", "太阳古殿", "圣殿骑", "重建后能招募圣殿骑，并开放三级与四级攻击研究"}
};

inline constexpr Chapter chapter[]={
    {"青穗风车村",
    "青穗谷的晨雾飘着苹果酒香，黑骑查岗队却突然闯进村子抢走了酒窖钥匙与王戒线索。淡蓝短发的绯纱抱着空酒杯朝你招手：“小领主，帮姐姐赶跑这帮扫兴鬼吧♪”",
    "黑骑查岗队丢下一摞《考勤迟到单》抱头鼠窜。绯纱捡起一瓶没开封的苹果酒高兴得转了个圈：“耶！首战大捷！下一站寒鸦岭，听说那边藏着王戒的信号源哦～”",
    "小关快节奏：派矿兵采金、拉小旗清僵尸宝箱，两队战兵直取敌营。",{0,0,2,0,0,1,0,2}},
    {"寒鸦岭雾林",
    "暮色雾林里贴满了霜铁考勤部的《无证点火罚款公告》，鹰峡木桥也被这帮强迫症督察拆了个精光。",
    "霜铁督察长气呼呼地撤退时，不小心掉了半张加密的《黑塔内部调令》。绯纱瞄了一眼收起笑容，很快又眨眼笑道：“没事没事，是银叶谷的诗会邀请函啦！”",
    "派兵修好鹰峡桥，记得顺路收割林间的渡鸦骷髅宝箱。",{2,8,2,0,1,9,2,0}},
    {"银叶谷渡口",
    "秋叶落满银星河面，精灵们正在优雅吟诗，河对岸焦铁狼骑与灰洞地精却为了一车烤肉打成一团。",
    "精灵长老银弦递来一张手绘的深炉密道地图，临别时深深看了绯纱一眼，轻声叹道：“迷途的九号之影，愿你这次能找到真正想守护之物。”绯纱第一次低头没敢回嘴。",
    "趁两敌火并夺取渡桥与古殿，打幽林巨蛛能给士兵狂涨经验。",{1,9,1,0,1,3,2,8}},
    {"深炉矿窟",
    "矮人原本想在赤岩地宫挖温泉，结果一不小心挖通了荒原兽兵老巢，整座宏伟石厅回荡着讨薪战鼓与巨魔嚎叫。",
    "冲出矿窟重见天日时，绯纱忽然踉跄了一下，发梢飘落几缕奇异的幽蓝微光。她立刻鼓起脸颊拍开你伸来的手：“才没晕呢！只是……只是地底空气太闷了啦，哼！”",
    "清剿地底独眼巨人拿海量金币，护好矿车稳步推进东线。",{3,10,0,2,3,1,9,3}},
    {"焦铁黑塔",
    "白袍监工苍鸦在黑曜钟塔推行铁甲蛮族 007 加班制度，结果连黑蛮地部族和秘法团都跑来抢地盘，焦烟峡谷彻底失控。",
    "苍鸦的打卡钟楼轰然倒塌。夜深时你在营火旁捡到一张被揉皱的铁牌，上面刻着一行小字：【W-09 绯纱 · 收容稳定度 41%】。你还没来得及问，她已经抱着酒壶靠在帐篷边睡着了，眉心紧锁。",
    "四方混战升级主城出攻城车，顺手猎杀暗影霜狼人快速成型。",{5,11,2,1,3,5,10,4}},
    {"听雨谷霜角堡",
    "倾盆暴雨浇透了霜角堡城墙，雷鸣之间，黑塔的冰冷广播刺破云霄，第一次当着你的面揭穿了绯纱作为第九影灵的真实代号。",
    "雨停后的黎明格外安静。绯纱红着眼眶站在泥泞里，准备等你把她赶走；你却把一件干爽的披风轻轻盖在她湿透的樱花软帽上。她愣了足足五秒，猛地扑进你怀里大哭起来：“笨蛋……哪有领主这么好骗的啊……”",
    "守住桥头防线，讨伐暴雨石像鬼补充水晶，稳健反攻。",{6,1,12,6,0,3,4,11}},
    {"雪冠白城",
    "白雪覆满北境七层王城，烬渊远征军倾巢压境。这是决定大陆命运的王者宿命对决，也是一场为了打破宿命契约的并肩之战。",
    "白城的礼钟敲响雪原，烬渊主力仓皇北逃。绯纱握着你送她的温热苹果酒，仰起脸露出比雪地还干净的笑容：“领主大人，不管前面是黑门还是烬冠火山……这一回，我都只站在你这边哦。”",
    "敌军满级母城压阵，击杀冻土骸骨领主练出精锐再配攻城车强推。",{6,13,4,3,1,9,6,5}},
    {"烬渊黑门",
    "铁棘黑门在刺耳的终末熔毁警报中洞开，烬冠禁卫与赤沙南军拼死死守，绯纱的翅膀边缘已经开始悄然消散成星尘。",
    "黑门倒塌的轰鸣里，绯纱默默把那枚一直挂在丝带上的小金环摘下来塞进你掌心——那是她仅存的记忆信物。“前面熔岩太烫了，姐姐先去前面替你把暴走的王戒摁住哦。等会儿……可不许发呆呀。”",
    "绕开龙巢断其补给，收割魔门三头犬水晶全力强攻。",{7,14,3,4,6,12,0,5}},
    {"烬冠火山",
    "熔岩大河奔涌在黑曜石谷底，墨渊亲卫、霜铁督军与暗影影灵倾尽全力死守烬冠主塔。这是终结一切宿命与噩梦的终局之战！",
    "烬冠主塔崩塌的刹那，失控的绯冕王戒掀起了足以吞噬全军的白色熔毁风暴。一道淡蓝短发的纤细身影逆着烈风张开逐渐透明的黑翼，将整股毁灭洪流死死拥入怀中。破碎的王戒化作漫天银色萤火，她在消散前的最后一秒回眸含泪微笑：“编号 W-09 绯纱，主戒收容完毕。以后没有加班、也没有王戒啦……笨蛋领主，替我多看看青穗的阳光，替我把酒窖里最后一桶苹果酒喝光哦。再见啦。”——火山熄灭后，风中只剩一条沾着樱花瓣的红丝带，轻轻缠上了你的王旗。",
    "终局三路强敌配炎龙，讨伐熔岩泰坦、满编圣殿骑与攻城车，赢下这场献给绯纱的黎明！",{5,7,14,6,4,3,15,13}}
};
inline constexpr int stages=std::size(chapter);
constexpr int classes=16,keeper=16,minerKind=17,dragonKind=18,siegeCartKind=19,wonderKind=20;
inline int formation(int k){
    if(k==0)return 3;
    return k==1||k==2||k==3||k==6||k==9||k==10?2:1;
}
inline int emblem(int k){
    if(k==minerKind)return 48;
    if(k==dragonKind)return 20;
    if(k==siegeCartKind)return 5;
    if(k==wonderKind)return 31;
    return k<8?k:k+32;
}
struct Perk {int icon; const char *name,*desc;};
inline constexpr Perk perks[]={
    {48,"矿道","每袋矿石多装 3 金"},
    {40,"鹰径","全军视野增加 140 步"},
    {1,"石垒","蓝塔多 400 生命，射程增加 110"},
    {36,"驿站","据点建设少花 25 金"},
    {0,"剑冢","近战兵种伤害增加 16%"},
    {2,"猎场","远程兵种射程增加 40 步"}
};
inline int forkBonus(int stage,int choice){
    constexpr int table[][2]={{0,1},{0,1},{2,3},{4,5},{0,3},{1,4},{5,2},{3,4},{0,5}};
    return choice?table[stage][choice-1]:-1;
}
struct Profile {
    int cleared=0, medals=0, volume=7, castleLv=1, difficulty=1;
    unsigned musicMask=starterMusicMask();
    bool moeDlc=false;
    int lastDroppedTrack=-1;
    bool hasMusic(int idx)const{return idx>=0 && idx<musicTrackCount && ((musicMask & (1u<<idx))!=0u);}
    int unlockedMusicCount()const{int n=0;for(int i=0;i<musicTrackCount;++i)n+=hasMusic(i);return n;}
    int unlockRandomMusic(int seedHint){
        vector<int> locked;
        for(int i=0;i<musicTrackCount;++i)if(!hasMusic(i))locked.push_back(i);
        if(locked.empty())return -1;
        unsigned h=unsigned(seedHint*2654435761u + cleared*977u + medals*131u + musicMask*37u + 17u);
        h^=(h>>16); h*=0x7feb352du; h^=(h>>15);
        int pick=locked[h%locked.size()];
        musicMask|=(1u<<pick);
        return pick;
    }
    static const char* diffName(int d) {
        static constexpr const char* n[4] = {"休闲", "标准", "困难", "炼狱"};
        return n[std::clamp(d, 0, 3)];
    }
    static const char* diffDesc(int d) {
        static constexpr const char* n[4] = {
            "NPC 行动从容、偏重驻守城池，适合轻松上手",
            "NPC 节奏与玩家相近，稳步扩张与均衡对抗",
            "NPC 反应积极、主动争夺金矿奇观与多线夹击",
            "NPC 高频调度、全力扩编与猛烈合围（高挑战）"
        };
        return n[std::clamp(d, 0, 3)];
    }
    array<int,stages> best{};
    array<int,classes> level{};
    array<int,stages> route{};
    bool reached(int s)const{return s>=0&&s<stages&&s<=cleared&&(!s||route[s]);}
    int bonus(int s)const{return forkBonus(s,route[s]);}
    vector<int> deck{0,2}, aura{0}, magic{0,1};
    int rank(int)const {return 0;} // Legacy ranks are kept in saves, not applied to new battles.


    int deckCap()const {return std::clamp(2+std::max(cleared,castleLv-1),2,5);}
    static int troopCastleReq(int i){
        static constexpr int req[classes]={1,2,1,2,3,3,4,5, 2,3,3,4,4,5,5,5};
        return (i>=0&&i<classes)?req[i]:1;
    }
    bool troopUnlocked(int i)const{
        if(i==minerKind)return true;
        if(i<0||i>=classes)return false;
        if(troop[i].unlock==0)return true;
        return cleared>=troop[i].unlock||castleLv>=troopCastleReq(i);
    }
    int startMotherLevel()const {
        return 10;
    }
    bool regionUnlocked(int idx)const {
        if (idx < 0 || idx >= int(std::size(regionalCodex))) return false;
        return cleared >= regionalCodex[idx].unlockStage || castleLv >= regionalCodex[idx].unlockCastleLv;
    }

    bool has(int i)const {return std::find(aura.begin(),aura.end(),i)!=aura.end();}

    int reward(int stage,int stars){
        int &old=best[stage];
        int earned=(old?1:3)+std::max(0,stars-old);
        old=std::max(stars,old); medals+=earned;
        cleared=std::max(cleared,stage+1);
        lastDroppedTrack=unlockRandomMusic(stage*53 + stars*19 + medals*7 + cleared*31);
        return earned;
    }
    void write(std::ostream &f)const{
        f<<"MARCH10 "<<cleared<<" "<<medals<<" "<<volume<<" "<<castleLv<<" "<<difficulty<<" "<<musicMask<<" "<<int(moeDlc)<<"\n";
        for(auto a:best) f<<a<<" ";
        for(auto a:level) f<<a<<" ";
        for(auto a:route) f<<a<<" ";
        for(auto p:{&deck,&aura,&magic}){
            f<<"\n"<<p->size();
            for(int a:*p)f<<" "<<a;
        }
    }
    bool read(std::istream &f){
        Profile p;string tag;
        if(!(f>>tag>>p.cleared>>p.medals>>p.volume)||(tag!="MARCH5"&&tag!="MARCH6"&&tag!="MARCH7"&&tag!="MARCH8"&&tag!="MARCH9"&&tag!="MARCH10")||p.cleared<0||p.cleared>stages||
            p.medals<0||p.medals>10000000||p.volume<0||p.volume>10)return false;
        if(tag=="MARCH10"){int m=0;if(!(f>>p.castleLv>>p.difficulty>>p.musicMask>>m)||p.castleLv<1||p.castleLv>5||p.difficulty<0||p.difficulty>3)return false; p.musicMask|=starterMusicMask(); p.moeDlc=(m!=0);}
        else if(tag=="MARCH9"){if(!(f>>p.castleLv>>p.difficulty>>p.musicMask)||p.castleLv<1||p.castleLv>5||p.difficulty<0||p.difficulty>3)return false; p.musicMask|=starterMusicMask(); p.moeDlc=false;}
        else if(tag=="MARCH8"){if(!(f>>p.castleLv>>p.difficulty)||p.castleLv<1||p.castleLv>5||p.difficulty<0||p.difficulty>3)return false; p.musicMask=starterMusicMask(); p.moeDlc=false;}
        else if(tag=="MARCH7"){if(!(f>>p.castleLv)||p.castleLv<1||p.castleLv>5)return false; p.difficulty=1; p.musicMask=starterMusicMask(); p.moeDlc=false;}
        else {p.castleLv=std::clamp(1+p.cleared/2,1,5); p.difficulty=1; p.musicMask=starterMusicMask(); p.moeDlc=false;}
        for(auto &a:p.best)if(!(f>>a)||a<0||a>3)return false;
        bool legacy=tag=="MARCH5";
        for(int i=0;i<(legacy?8:classes);i++){
            auto &a=p.level[i];if(!(f>>a)||a<0||a>5)return false;
        }
        if(legacy){for(int i=1;i<p.cleared;i++)p.route[i]=1;}
        else for(int i=0;i<stages;i++){
            auto &r=p.route[i];
            if(!(f>>r)||r<0||r>2||(i<p.cleared&&i&&!r)||(i>p.cleared&&r))return false;
        }
        auto get=[&](auto &v,auto &db,int cap,int kinds,bool isDeck){
            int n,k;if(!(f>>n)||n<1||n>cap)return false;
            v.clear();while(n--){
                if(!(f>>k)||k<0||k>=kinds||std::find(v.begin(),v.end(),k)!=v.end())return false;
                if(isDeck){
                    // Smoothly migrate older saves that had Shield/Scout equipped at Stage 0
                    if(p.troopUnlocked(k)) v.push_back(k);
                }else{
                    if(db[k].unlock>p.cleared)return false;
                    v.push_back(k);
                }
            }
            if(isDeck && v.empty()) v={0,2};
            return true;
        };
        if(!get(p.deck,troop,5,legacy?8:classes,true)||!get(p.aura,passives,2,6,false)||!get(p.magic,spells,2,6,false))return false;
        *this=p;return true;
    }
};
}









