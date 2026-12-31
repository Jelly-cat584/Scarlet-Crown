# 绯冕 · Scarlet Crown

![Scarlet Crown Cover](docs/cover.jpg)

> 一款基于 **C++20 / Win32 / OpenGL** 原生自研的 2D 即时战术战略游戏：在「第九影灵」淡蓝发少女 **绯纱** 陪伴下，拉动战旗率军清野夺宝、破城屠龙，历经九幕前甜后刀的原创奇幻远征，内置六话《绯纱手记》剧情漫画、CC BY 4.0 点播音乐盒与一键切换的「全员娘化」DLC（21 位原创二次元萌系角色头像 + 95 段 VOICEVOX 开源日语萌音）。

---

## 核心特色

- **战旗直拖即时指挥**：告别繁琐框选，按住每支小队的小战旗直拖至城池、金矿、野怪或空地即可下令；支持一键「附身亲征」与手把手 3 城新手试炼。
- **循序渐进的九幕原创远征**：从紧凑明快的 4–5 城小关过渡到 14 城多方混战大关，融合有限金矿、矿车补给线、可拆修河桥、城墙守军射程博弈、稀有奇观「太阳古殿」与炽焰火龙 BOSS。
- **荒野随机野怪与老兵晋升**：每关拥有专属荒野魔物镇守金币与水晶宝箱，清野即可夺宝并令小队积累战功晋升老兵 / 精锐 / 黄金士兵。
- **九幕长卷剧情与六话《绯纱手记》漫画**：前期轻松欢脱日常、后期暴雨摊牌与烬冠火山温柔终章，搭配绯纱多姿态动态交互立绘。
- **CC BY 4.0 点播音乐盒**：收录 Kevin MacLeod 免费可商用原声，支持战局大反击动态切歌与推进通关随机掉落新唱片。
- **DLC「全员娘化整合包」**：一键开启 21 位统一画风的原创二次元少女头像与 95 段开源日语萌音（VOICEVOX），支持在典籍、军营与战局内随时试听。

---

## 实机画面预览

| 远征大地图 | 六话《绯纱手记》剧情漫画 |
| :---: | :---: |
| ![World Map](docs/world_map.png) | ![Story Comic](docs/comic_preview.png) |

| 21 位原创二次元兵种典籍与萌音试听 | CC BY 4.0 点播音乐盒 |
| :---: | :---: |
| ![Archive Moe](docs/archive_moe.png) | ![Music Box](docs/music_box.png) |

---

## 快速体验与源码编译

### 1. 直接试玩（Windows 64 位，免安装）
前往本仓库右侧 **[Releases](https://github.com/Jelly-cat584/Scarlet-Crown/releases)** 下载打包好的 `绯冕_参赛作品包.zip`，解压后双击 `绯冕/绯冕.exe` 即可直接游玩（或克隆本仓库直接运行 `绯冕/绯冕.exe`）。

### 2. 从源码一键编译与运行测试
环境要求：Windows 10/11 + MinGW-w64 (`g++` 支持 C++20，`windres`，如 MSYS2 UCRT64 `C:\msys64\ucrt64\bin`)。

```powershell
# 编译 绯冕.exe 并执行全量 9 关战斗、语音路由与机制自动化测试
.\工程源码\build.ps1 -Test
```

---

## 仓库目录结构

```text
Scarlet-Crown/
├── 绯冕/                   # Windows 可执行程序与完整合法运行时资源
│   ├── 绯冕.exe
│   ├── 绯冕.ico
│   ├── assets/             # 美术图集、CC BY 4.0 配乐、VOICEVOX 日语萌音
│   ├── licenses/           # RVO2 (Apache-2.0) 与 VOICEVOX 署名许可
│   └── 试玩说明.txt
├── 工程源码/                # C++20 / Win32 / OpenGL 完整源代码
│   ├── src/                # 渲染、UI、剧情、即时战术模拟、音频引擎
│   ├── third_party/        # RVO2、miniaudio、stb_image
│   ├── tools/              # 自动化战斗、语音离线混音单元测试
│   └── build.ps1           # 一键编译测试脚本
├── docs/                   # 封面与实机预览截图
└── 素材与版权清单.txt        # 完整素材来源与合规许可清单
```

---

## 开源协议与素材合规署名

详细清单请查阅 [素材与版权清单.txt](素材与版权清单.txt)：
- **RVO2 Library**：Apache License 2.0（[RVO2-Apache-2.0.txt](绯冕/licenses/RVO2-Apache-2.0.txt)）
- **miniaudio / stb_image**：MIT / Public Domain
- **背景音乐**：全部 15 首均合法选用自 **Kevin MacLeod (incompetech.com)**，遵循 [CC BY 4.0](http://creativecommons.org/licenses/by/4.0/)（[MUSIC_CREDITS.txt](绯冕/assets/audio/MUSIC_CREDITS.txt)）
- **角色语音**：全部 95 段原创台词语音均采用开源语音合成引擎 **[VOICEVOX](https://voicevox.hiroshiba.jp/)** 合法生成并规范署名（[VOICEVOX-CREDITS.txt](绯冕/licenses/VOICEVOX-CREDITS.txt)）
