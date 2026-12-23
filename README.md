# 限时餐厅

**程序设计范式期末项目** · `KitchenGame` · C++ / Cocos2d-x · Windows · 单人游戏与本地双人合作

[构建工程](#build) · [启动游戏](#launch) · [操作说明](#controls) · [关卡与菜谱](#recipes) · [计分规则](#scoring) · [系统设计](#architecture) · [常见问题](#faq)

## 1. 项目简介

《限时餐厅》是一款限时烹饪游戏。玩家要在关卡倒计时结束前，根据订单取材、加工、装盘并交付菜品。每张订单还有独立时限。先做哪道菜、什么时候离开灶台、何时回收餐盘，都会影响最终得分。

| 第一关 · 日式厨房 | 第二关 · 美式厨房 | 第三关 · 中式厨房 |
| :---: | :---: | :---: |
| ![日式厨房，四周环形操作台](Resources/maps/japanese-kitchen-no-plates.png) | ![美式厨房，带有内伸操作台](Resources/maps/american-kitchen-no-plates.png) | ![中式厨房，中央设有两组操作台](Resources/maps/chinese-kitchen-no-plates.png) |
| 三文鱼、三文鱼寿司 | 汉堡、可乐、炸鸡 | 凉茶、炒牛肉、滑蛋饭 |

**图 1**　三关使用的场景底图。游戏运行时会另外绘制厨师、餐盘、食材、工位选框和加工进度。

## 2. 主要功能

- **模式与选关**　单人和双人模式共用三关。玩家在三维地球上选择国家，进入相应厨房。
- **移动与协作**　角色受地板边界和柜台阻挡。双人模式还会检测角色之间的碰撞，并按脚底位置调整前后遮挡。两位玩家各自选择工位、携带物品，共享厨房、订单和得分。
- **加工与装盘**　砧板和水槽需要有人在场，锅具与饮料机启动后可以自行工作。食材贴图随加工状态变化，装盘时会检查食材种类、状态与数量。
- **餐具循环**　玩家逐只取盘，同类空盘可以叠放。交付餐点后需要回收脏盘并手动清洗。
- **订单与结算**　系统从本关菜谱中随机出单，根据菜品、剩余时间和连击次数计分。玩家可以暂停、重开或返回菜单。

## 3. 开发环境与依赖版本

下表记录 Windows 工程采用的配置，便于复现。版本依据包括 [工程元数据](.cocos-project.json)、[构建脚本](CMakeLists.txt)、[引擎依赖配置](cocos2d/external/config.json) 和本地生成的 CMake、Visual Studio 工程文件。

| 项目 | 本工程使用的配置 |
| --- | --- |
| 操作系统 | Windows 11，系统内部版本 26200 |
| 开发语言 | C++，本机 MSVC 默认语言标准为 C++14 |
| 集成开发环境 | Visual Studio Community 2026（18） |
| 编译器与工具集 | MSVC 19.29.30159，平台工具集 v142 |
| Windows SDK | 10.0.26100.0 |
| 游戏引擎 | Cocos2d-x 3.17.2 [1] |
| 引擎第三方预编译依赖 | cocos2d-x-3rd-party-libs-bin，标签 `v3-deps-158` [2] |
| 构建工具 | CMake 4.3.1，生成器 `Visual Studio 18 2026` |
| 目标平台与配置 | Win32（x86），Debug 或 Release |
| 编码与字体 | UTF-8，MSVC 使用 `/utf-8`，中文界面使用微软雅黑（Microsoft YaHei） |

Visual Studio 2026 负责打开和管理项目，v142 指定实际编译所用的 C++ 工具集。根目录的 `CMakeLists.txt` 声明最低 CMake 版本为 3.6，但下文使用的 VS 2026 生成器从 CMake 4.2 起才提供 [3]。复现时建议使用表中的工具组合。

## 4. 目录结构

```text
KitchenGame/
├── Classes/
│   ├── common/                 公共数据类型、地图与工位之间的转换、配方定义
│   ├── cooking/                工位行为、加工计时、进度显示与菜谱识别
│   ├── order/                  关卡配置、订单、回合时钟、计分和结算
│   ├── player/                 厨师外观、朝向、持物与手持显示位置
│   ├── scene/                  厨房场景、键盘输入、盘堆及食材绘制
│   ├── ui/                     主菜单、地球选关和暂停界面
│   ├── world/                  地图解析、移动、碰撞和工位选择
│   └── AppDelegate.cpp         初始化引擎并进入主菜单
├── Resources/
│   ├── characters/             各关厨师的四向贴图
│   ├── ingredients/            食材、饮料和容器贴图
│   ├── maps/                   厨房底图与对应的 JSON 布局
│   ├── fonts/                  字体资源
│   └── ui/                     菜单封面、地球模型和纹理
├── cocos2d/                    Cocos2d-x 引擎及第三方依赖
├── docs/                       项目早期接口与地图说明
├── proj.win32/                 Windows 平台入口和资源
├── build/                      本地生成的解决方案及程序，首次构建后出现
├── CMakeLists.txt              编译目标、源码清单与资源复制规则
├── LICENSE.cocos-template.txt  Cocos2d-x 工程模板许可
└── README.md                   本文档
```

<a id="build"></a>

## 5. 构建工程

### 5.1 获取项目并检查依赖

1. 在 Visual Studio 开始窗口选择 **克隆存储库**，填入 [项目仓库](https://github.com/Uchiha-EDNA/timed-kitchen) 的地址并选择本地目录 [4]。已有完整工程时直接打开本地目录。
2. 找到同时包含 `CMakeLists.txt`、`Classes/`、`Resources/` 和 `cocos2d/` 的目录。本文称其为**工程根目录**，后续命令都在此处执行。
3. 检查 `cocos2d/cocos/CMakeLists.txt` 和 `cocos2d/external/config.json`。再以 `cocos2d/external/Box2D/prebuilt/win32/debug/libbox2d.lib` 为例，确认 Win32 预编译库已随工程取得。
4. 若缺少预编译库，从 [引擎依赖仓库的 v3-deps-158 版本](https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tree/v3-deps-158) 下载对应压缩包 [2]。解压后按原有子目录结构将缺失的库补入 `cocos2d/external/`，确保 `Box2D/` 等目录直接位于 `external/` 下。保留工程已有的 `config.json` 和构建脚本。

> [忽略规则](.gitignore) 包含 `*.lib` 和 `*.dll`。如果团队成员本机可以编译，而新克隆的工程提示缺少库文件，请先核对第 3 步。

### 5.2 安装工具

打开 **Visual Studio Installer → 修改**，勾选 **使用 C++ 的桌面开发** [5]。在安装详细信息或“单个组件”中确认已安装下列组件。

- MSVC v142 的 C++ x64/x86 生成工具
- Windows SDK，参考版本 10.0.26100.0
- 用于 Windows 的 C++ CMake 工具

### 5.3 用 CMake 生成解决方案

在工程根目录打开 PowerShell，执行以下命令。

```powershell
cmake --version
cmake -S . -B build -G "Visual Studio 18 2026" -A Win32 -T v142 "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
```

若 PowerShell 无法识别 `cmake`，可直接调用 VS 2026 Community 自带的程序。安装位置不同时，请调整第一行路径。

```powershell
$cmake = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -S . -B build -G "Visual Studio 18 2026" -A Win32 -T v142 "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
```

| 参数 | 用途 |
| --- | --- |
| `-S . -B build` | 读取当前目录的源码，将生成文件放到 `build/` |
| `-G "Visual Studio 18 2026"` | 生成 VS 2026 解决方案 |
| `-A Win32 -T v142` | 使用 v142 编译 32 位 Windows 目标，匹配引擎库 |
| `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` | 为旧版依赖的 CMake 配置指定兼容策略下限 [6] |

### 5.4 在 Visual Studio 中编译

1. CMake 生成成功后，打开 `build/KitchenGame.slnx`。
2. 在工具栏选择 **Debug** 和 **Win32**。在解决方案资源管理器中，右键 **KitchenGame → 设为启动项目**。
3. 选择 **生成 → 生成解决方案**，或按 `Ctrl + Shift + B`。首次生成还会编译引擎及其依赖。
4. 从“输出”窗口确认生成成功，检查 `build/bin/KitchenGame/Debug/` 中的 `KitchenGame.exe`、运行库 DLL 和 `Resources/`。

<a id="launch"></a>

## 6. 启动游戏

- **通过 Visual Studio 启动**　按 `F5` 调试，或按 `Ctrl + F5` 启动但不调试。
- **从输出目录启动**　打开 `build/bin/KitchenGame/Debug/KitchenGame.exe`。若生成的是 Release 版本，改用 `build/bin/KitchenGame/Release/`。移动程序时请保留同目录下的 DLL 和完整的 `Resources/`。

[启动代码](Classes/AppDelegate.cpp) 在桌面端优先创建全屏窗口，创建失败时尝试使用 960 × 640 窗口。设计分辨率为 1440 × 960，画面按 3∶2 等比例显示。

启动后选择 **单人游戏** 或 **双人合作**。拖动地球可旋转视角，点击下方国家名称可将地球转向对应国家。**点击地球上的国家图标**即可进入该关。

<a id="controls"></a>

## 7. 操作说明

### 7.1 键盘与鼠标

| 操作 | 单人模式 | 双人 · 玩家一 | 双人 · 玩家二 |
| --- | --- | --- | --- |
| 移动和转向 | `W A S D` 或方向键 | `W A S D` | `↑ ← ↓ →` |
| 拾取、放置、装盘、交付 | `E` | `E` | `J` |
| 开始切配、烹饪、接饮料或洗盘 | `F` | `F` | `K` |

双人模式使用同一台电脑和同一副键盘。以下操作对整局游戏生效。

| 操作 | 功能 |
| --- | --- |
| `Esc` 或点击“暂停” | 打开暂停面板，暂停关卡、订单及加工计时。再按 `Esc` 或选择“继续游戏”恢复 |
| `R` | 让所有角色回到各自的出生点，保留本局进度 |
| `F1` | 切换碰撞边界、工位等调试辅助线 |
| 暂停或结算面板 | 选择“重新开始”重置本关，或选择“返回菜单”重新选关 |

### 7.2 完成第一份订单

以日式厨房中的**三文鱼寿司**订单为例，以下使用单人键位。

1. **先煮米饭。** 靠近米饭取料口并面向它，等工位高亮后按 `E` 取米。面向煮锅按 `E` 放入生米，再按 `F` 启动。
2. **利用煮饭时间切鱼。** 取三文鱼，放上砧板，按 `F` 开始切配。保持选中砧板，进度完成后按 `E` 取回切好的鱼。
3. **准备单只餐盘。** 将鱼放在空台面，取一只干净盘，面向桌上的鱼按 `E`。装好鱼的盘子会留在台面上。
4. **组合并交付。** 及时从锅中取出熟米饭，面向装有鱼的餐盘按 `E` 加入米饭。再按 `E` 取走成品，到出餐口按 `E` 提交。确认当前仍有匹配的订单。
5. **回收餐具。** 空手在出餐口按 `E` 取一只脏盘，放入水槽后按 `F` 清洗。洗好后按 `E` 取出，可直接使用或放回干净盘堆。

若本单只要求“三文鱼”，直接切配、装盘和交付即可，省去煮饭步骤。双人合作时可由一人负责煮饭和取盘，另一人切鱼和出餐。

### 7.3 工位与餐具规则

| 工位 | 操作要点 |
| --- | --- |
| 砧板、水槽 | 启动后需要至少一位玩家持续选中该工位。无人选中时进度暂停，重新选中后继续 |
| 煮锅、煎锅、炸锅、炒锅 | 启动后可以离开。完成后应及时取出食物，避免烧焦 |
| 饮料机 | 放入空杯，按加工键启动，接满后用取放键取走。饮料可直接交付 |
| 普通台面、取盘台 | 一局共 6 只盘子，初始两摞各 3 只，每次取 1 只。可叠放同类空盘，干净盘和脏盘分开放置 |
| 装盘 | 桌上有单只干净盘时可以加入食材，也可以将手里的干净盘放到桌上食材处。两种顺序都要符合菜谱，不能直接向整摞盘子添加食材 |
| 出餐口 | 成功交付盘装菜品后，脏盘自动留在出餐口并逐只累积。玩家可以取回脏盘，不能主动把脏盘放回出餐口。饮料不产生脏盘 |
| 垃圾桶 | 丢弃烧焦或多余的食材、杯子，或清空盘内食物。餐盘会保留，脏盘仍要清洗 |

每个盘堆独立计数。洗净的盘子留在水槽中，由玩家取出。工位行为见 [Station.cpp](Classes/cooking/Station.cpp)，装盘校验见 [RecipeBook.cpp](Classes/cooking/RecipeBook.cpp)。

<a id="recipes"></a>

## 8. 关卡与菜谱

### 8.1 关卡参数

| 关卡 | 关卡时长 | 目标分数 | 同时在场的订单上限 | 补单间隔 | 每单时限 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 第一关 · 日本 | 120 秒 | 40 | 2 | 10 秒 | 45 秒 |
| 第二关 · 美国 | 150 秒 | 60 | 3 | 8 秒 | 40 秒 |
| 第三关 · 中国 | 180 秒 | 80 | 3 | 6 秒 | 35 秒 |

开局即生成首单。若当前没有待完成的订单，系统立即补一单。还有订单时，系统按补单间隔检查是否已达上限。关卡和订单使用两套倒计时，关卡结束时按总分判定是否达标。

### 8.2 制作方法

| 关卡 | 菜品 | 食材与制作步骤 | 基础分 |
| --- | --- | --- | ---: |
| 日式 | 三文鱼 | 取三文鱼 → 砧板切配 → 装盘 | 10 |
| 日式 | 三文鱼寿司 | 砧板切配三文鱼，煮锅煮熟米饭，两者装入同一餐盘 | 14 |
| 美式 | 汉堡 | 煎锅煎熟牛肉饼，与无需加工的面包胚一起装盘 | 14 |
| 美式 | 可乐 | 取空杯 → 饮料机接满可乐 → 交付 | 8 |
| 美式 | 炸鸡 | 取生鸡肉 → 炸锅炸熟 → 装盘 | 12 |
| 中式 | 凉茶 | 取空瓷杯 → 饮料机接满凉茶 → 交付 | 8 |
| 中式 | 炒牛肉 | 取生牛肉 → 砧板切配 → 炒锅炒熟 → 装盘 | 14 |
| 中式 | 滑蛋饭 | 炒锅炒熟鸡蛋，煮锅煮熟米饭，两者装入同一餐盘 | 16 |

美式牛肉饼直接送入煎锅，中式牛肉需要先切再炒。关卡订单池及分值见 [LevelConfig.cpp](Classes/order/LevelConfig.cpp)，配方和容器要求见 [RecipeDefinitions.h](Classes/common/RecipeDefinitions.h)。

### 8.3 默认加工时间

| 操作 | 时间 |
| --- | ---: |
| 切配三文鱼或牛肉、接满可乐或凉茶 | 3 秒 |
| 清洗一只脏盘 | 4 秒 |
| 煮饭 | 6 秒 |
| 煎牛肉饼、炒牛肉或炒鸡蛋 | 8 秒 |
| 炸鸡 | 10 秒 |

按 [CookingSettings](Classes/cooking/Station.h) 的默认配置，锅中食物做熟后再放置 10 秒会烧焦，最后 5 秒为警示期。饮料不烧焦。以上时间均按游戏内时间计算。

<a id="scoring"></a>

## 9. 计分与结算

出餐时，系统先检查菜品是否完整，再匹配有效订单。多张订单要求同一菜品时，优先结算剩余时间最短的一张。剩余时间相同时，优先结算先生成的订单。没有匹配订单时，玩家保留手中的菜品。

每次成功交付的得分按下式计算。

$$
S = B + \operatorname{round}\left(5 \frac{t}{T}\right) + 2(n-1)
$$

- $B$ 为菜品基础分，见第 8 节。
- $t$ 为本单交付时的剩余秒数，$T$ 为该订单的初始时限。时间奖励按四舍五入取整数，最高 5 分。
- $n$ 为包含本次交付的连续成功次数。第一单没有连击奖励，此后每多连交一单，当前单的连击奖励增加 2 分。任一订单超时都会清零连击。

**算例**　在日式厨房连续第 3 次交付三文鱼寿司，订单剩余 18 秒，初始时限 45 秒。基础分为 14，时间奖励为 2，连击奖励为 4，本次共获得 **20 分**。

关卡倒计时结束时，若总分大于或等于目标分数，则本关达标。结算面板显示总分、目标分数、完成单数和超时单数。计分实现见 [OrderManager.cpp](Classes/order/OrderManager.cpp)，结算时机见 [RoundController.cpp](Classes/order/RoundController.cpp)。

<a id="architecture"></a>

## 10. 系统架构与模块设计

### 10.1 主要模块及数据流

**图 2** 展示场景创建、工位交互和订单结算之间的关系。箭头表示创建、调用或数据传递，虚线表示状态查询与回调。

```mermaid
flowchart TD
    App["AppDelegate 启动游戏"] --> Menu["MenuScene 主菜单"]
    Menu --> Globe["GlobeSelector 地球选关"]
    Globe -.->|选中关卡| Menu
    Level["LevelConfig 关卡配置"] --> Menu
    Menu --> Scene["KitchenScene 厨房场景"]
    Menu --> Host["BackendHost 交互连接"]
    Menu --> Round["RoundController 回合与时钟"]
    Scene --> Player["Player 玩家"]
    Scene --> Layout["KitchenLayout 移动与工位选择"]
    Scene -->|请求与持物| Host
    Host -->|站位与操作| Kitchen["KitchenSystem 工位管理"]
    Round -->|游戏时间| Kitchen
    Kitchen --> Station["Station 工位行为"]
    Station --> Recipe["RecipeBook 配方校验"]
    Recipe --> Def["RecipeDefinitions 菜谱"]
    Station -.->|提交菜品| Round
    Round --> Orders["OrderManager 订单与分数"]
    Kitchen -.->|工位快照| Scene
    Scene --> View["PlateStackView 与 CookingProgressView"]
    Round -.->|回合状态| UI["OrdersHUD 与 ResultLayer"]
```

### 10.2 从按键到出餐

1. **关卡初始化。** [MenuScene](Classes/ui/MenuScene.cpp) 将关卡配置和游戏模式交给 [KitchenScene](Classes/scene/KitchenScene.cpp)。[KitchenLayout](Classes/world/KitchenLayout.cpp) 读取地图 JSON 中的出生点、地板、障碍与工位。[KitchenBridge](Classes/common/KitchenBridge.h) 将地图工位转换为加工系统使用的定义。
2. **移动与选中。** 场景分别处理两组按键，调用 `KitchenLayout::move()` 和 `findStation()` 计算位置与目标。[Player](Classes/player/Player.cpp) 更新朝向。双人模式根据两位厨师脚底的纵坐标确定谁显示在前方。
3. **执行交互。** [KitchenContracts.h](Classes/common/KitchenContracts.h) 定义持物、交互请求和工位快照等公共数据。[BackendHost](Classes/order/BackendHost.cpp) 同步两人的目标工位，并把操作传给 [KitchenSystem](Classes/cooking/KitchenSystem.cpp)。不同工位各自实现取放、加工和状态更新。
4. **更新画面。** [PlateStackView](Classes/scene/PlateStackView.h) 与 [IngredientSprites](Classes/scene/IngredientSprites.h) 根据物品状态绘制手持物、台面物品及盘内食材。[CookingProgressView](Classes/cooking/CookingProgressView.cpp) 读取工位快照显示加工进度。
5. **更新订单。** 出餐口通过菜谱检查后调用回合控制器提交菜品。订单系统返回交付结果，成功后工位才清空手持物并处理餐具。[OrdersHUD](Classes/order/OrdersHUD.cpp) 显示订单与得分，[ResultLayer](Classes/order/ResultLayer.cpp) 显示最终结果。

回合控制器统一提供游戏时间。[PauseLayer](Classes/ui/PauseLayer.cpp) 通过回合控制器暂停或恢复游戏，使关卡倒计时、订单时限、人工加工与烧焦计时保持同步。

## 11. 团队分工

| 成员 | 主要开发分支 | 主要工作 |
| --- | --- | --- |
| A | `map-player` | 地图与角色加载、移动及碰撞、工位选择、场景交互与物品绘制 |
| B | `cooking` | 工位行为、食材状态、加工计时、菜谱识别与加工进度 |
| C | `order` | 主菜单与选关、订单生成、回合管理、计分、暂停及结算 |

成员按主要开发职责列示。公共接口、跨模块联调和最终集成由团队协作完成。

<a id="faq"></a>

## 12. 常见问题

| 现象 | 处理方法 |
| --- | --- |
| 找不到 `cmake` 或 VS 2026 生成器 | 检查 `cmake --version`。使用第 5.3 节的 VS 自带路径，并确认版本支持该生成器 |
| CMake 提示旧版策略不兼容 | 检查配置命令是否包含 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` |
| 提示工具集 v142 不存在 | 在 Visual Studio Installer 中补装 v142 x64/x86 工具集，再重新配置工程 |
| CMake 报生成器、架构或源目录不一致 | 使用新的构建目录，例如将 `-B build` 改为 `-B build-win32`。此后从新目录打开解决方案 |
| 链接器提示找不到库或目标体系结构冲突 | 核对 `-A Win32`、VS 工具栏的 Win32 和 `external/` 下的 Win32 库。检查 Debug 与 Release 依赖是否齐全 |
| 中文乱码或缺字 | 检查源码文件的实际编码、`/utf-8` 编译选项及系统中文字体。修正后重新生成项目 |
| 地球未显示或提示关卡资源加载失败 | 检查输出目录中的 `Resources/ui/globe.obj`、`Resources/ui/world-map.png`、地图 PNG、对应的布局 JSON 及角色目录是否齐全 |
| 新增图片后画面未更新 | 重新执行第 5.3 节的配置命令，再生成 `KitchenGame`。检查程序旁的 `Resources/` 是否包含新资源 |
| 双击程序提示缺少 DLL | 从完整的构建输出目录启动。检查预编译依赖及构建时的 DLL 复制步骤，避免单独移动可执行文件 |

## 13. 第三方依赖、素材与参考资料

### 13.1 来源与使用说明

- **程序与设计**　团队负责关卡布局、角色交互、工位加工、配方、订单与界面等游戏逻辑。构建脚本沿用并调整了 Cocos2d-x 工程模板。
- **引擎与第三方库**　引擎及其依赖的版本见第 3 节。许可文本分别见 [工程模板许可](LICENSE.cocos-template.txt)、[Cocos2d-x 许可](cocos2d/licenses/LICENSE_cocos2d-x.txt) 和 [第三方许可目录](cocos2d/licenses/)。这些文件分别适用于对应组件。
- **美术资源**　部分厨房场景、角色和食材图像使用 OpenAI 图像生成工具辅助制作。团队完成素材筛选、透明边缘裁剪、工位位置标定、角色锚点设置及状态贴图接入。图 1 引用本仓库 [Resources/maps](Resources/maps/) 下的关卡底图。

### 13.2 参考资料

[1] Cocos2d-x 项目组. [Cocos2d-x 3.17.2](https://github.com/cocos2d/cocos2d-x/releases/tag/cocos2d-x-3.17.2)[CP/OL]. GitHub [2026-12-23].

[2] Cocos2d-x 项目组. [Cocos2d-x Third Party Libraries Binary, v3-deps-158](https://github.com/cocos2d/cocos2d-x-3rd-party-libs-bin/tree/v3-deps-158)[CP/OL]. GitHub [2026-12-23].

[3] Kitware. [Visual Studio 18 2026](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html)[EB/OL]. CMake Documentation [2026-12-23].

[4] Microsoft. [在 Visual Studio 中从存储库打开项目](https://learn.microsoft.com/zh-cn/visualstudio/get-started/tutorial-open-project-from-repo?view=vs-2022)[EB/OL]. Microsoft Learn [2026-12-23].

[5] Microsoft. [在 Visual Studio 中安装 C 和 C++ 支持](https://learn.microsoft.com/zh-cn/cpp/build/vscpp-step-0-installation?view=msvc-170)[EB/OL]. Microsoft Learn [2026-12-23].

[6] Kitware. [CMAKE_POLICY_VERSION_MINIMUM](https://cmake.org/cmake/help/latest/variable/CMAKE_POLICY_VERSION_MINIMUM.html)[EB/OL]. CMake Documentation [2026-12-23].
