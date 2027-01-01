# 更新记录

本文件记录增量仓库每次提交上传的内容。最新更新放在最前面；每次上传前必须把本条记录与对应文件一起提交。验证状态应区分“本次验证”“历史记录”与“未验证”。

## 2027-01-01-09 小地图指引当天可采的蘑菇和贝壳

基线 `376297b`，前置批次 2027-01-01-08。合入完整 demo3_UE58 工程同名路径后编译，沿用现有地图、采集资源和 DialogueMemoryTable 插件。无需替换关卡、导入图片、改配置或迁移存档。提交时待推送。

- 修改 `Source/demo3_UE58/ForestElementRegions.h` 和 `ForestElementRegions.cpp`，按当天的实际资源列表过滤已采、失活、不可见及无有效日值的点位。仅向地图提供元素种类和位置，不检查当前是否已经走近或入水。
- 修改同目录 `ForestMinimap.cpp`，新增 `ForestMinimapGuide.h`。橙色与薄荷青蘑菇、蓝色贝壳分别指向火、风、水。每类优先标出图内最近一处，其余点用同色圆点。图内没有时在圆周指向最近一处，整类采空时撤去标记。仅提供直线方位，不做路径规划。大地图和采集规则不变。
- 新增 `Tools/Tests/ForestMinimapGuideTests.cpp`，更新本记录。Mac Air 完整工程 UE 5.8.3 增量编译通过，独立 C++ 测试通过 5,760 组方位与边界检查，以及同向避让、目标切换和空集合检查。未在游戏中目测、未验证 Windows 运行效果。

## 2027-01-01-08 第三天结算时并行撰写人物后日谈

基于已核对的 `1c0c465`，前置批次 2027-01-01-07。应用到含 DialogueMemoryTable 的完整 demo3_UE58 工程，按原路径合入后重新编译 UE 5.8。无需迁移已有收藏、替换地图或增加配置。提交时待推送，状态以远端提交号为准。

- 修改 `Source/demo3_UE58/` 的 `ForestAlchemy.h`、`ForestAlchemy.cpp`、`ForestEpilogue.cpp`。最后一份日结文本就绪后并行启动三个人物篇。独立计时，按索引保存，全部通过后生成森林篇。
- 修改同目录的 `ForestAlchemyUI.cpp`、`ForestEpilogueBook.h`、`ForestEpilogueBook.cpp`。先读已完成篇章，保留阅读位置，四篇齐全后显示保存入口。
- 修改同目录的 `ForestJourneyValidation.cpp` 及 `Tools/Tests/` 的 `run_journey_checks.py`、`run_english_story_live.py`，更新[后日谈验收说明](Docs/EpilogueQA-20270101.md)和本文件。
- Mac UE 编译、隔离收藏读写、离线回归、DeepSeek 中英文离屏实测通过。未测试 Windows 实机翻页、完整联网游玩和真实玩家阅读时长。未带入轻量版文件、测试凭据或生成文本。

## 2027-01-01-07 后日谈先校正篇幅，分开处理正文和复核错误

基于已上传核对的 `f07ab5a`，前置批次 2027-01-01-06。适用 demo3_UE58 完整工程及其现有 DialogueMemoryTable 插件。按原路径合入并编译，无资源、关卡、配置和存档迁移。提交时待上传。

- 修改 `Source/demo3_UE58/` 下的 `ForestAlchemy.h`、`ForestEpilogue.cpp`、`ForestEpilogueEdit.h`。保留中英文篇幅、人物篇 15% 差距限制和双重复核。森林构思与复核读取完整历史，正文聚焦选中的合成结果，区分女巫配药与居民用药，修正开场时间检查。
- 修改同目录的 `ForestJourneyValidation.cpp` 和 `Tools/Tests/` 下的 `ForestEpilogueEditTests.cpp`、`run_english_story_live.py`，新增[测试说明](Docs/EpilogueQA-20270101.md)，更新本文件。原生联网验收需显式启用，默认继续离线。
- Mac UE 5.8 编译及 DeepSeek 中英文离屏测试通过，每种语言四篇均完成并从本局内存读回。离线旅程、切换重试、日结提示词及段落边界检查通过。没有复测 Windows 游戏界面、整局联网交互和复杂历史。生成仍可能失败，保留重试。

## 2027-01-01-06 对话取景避开墙面，修正任务栏与晨间提示的英文间距

基于已上传并核对的 `7a527cc`，前置批次 2027-01-01-05。第五批在 Windows UE 5.9 完整地图复跑通过，三天 9 份交付、20 次实采、零补料。首日有一处对话被墙挡住。见[本轮验收说明](Docs/ForestQA-20270101.md)。

- 修改 `Source/demo3_UE58/` 下的 `ForestIsometricPlayer.cpp`、`ForestIsometricPlayer.h` 和 `ForestLiveJourney.cpp`，开场优先沿用当前方位，视线碰到阻挡才寻找更清楚的角度。测试记录取景前后无遮挡人数。修改同目录的 `ForestAlchemy.cpp` 和 `ForestHarvestMagic.cpp`，复用已有的文本整理规则。修改 `Tools/Tests/ForestDisplayTextTests.cpp`、上述验收说明和本文件。
- 按原路径合入源码、重新编译。沿用现有地图和碰撞，不需迁移资源或存档。Mac UE 5.8 编译、10 组离屏检查和 47 项文本用例通过。Windows 新取景待复拍，植被无碰撞部分仍可能挡住人物。提交时待上传。

## 2027-01-01-05 依据完整地图回放调整视线、提示、采集物及结算表

基于已上传并核对的 `1caaf8a`，依赖 2027-01-01-04。Windows UE 5.9 三日英文实测通过，九次交付，20 次实采，补料为零。[验收记录](Docs/ForestQA-20270101.md)列有分日数据及验收范围。

- 修改 `Source/demo3_UE58/` 下的 `ForestAlchemy.cpp`、`ForestAlchemyUI.cpp`、`ForestIsometricPlayer.cpp`、`ForestElementRegions.cpp`、`ForestDawnJournal.cpp`、`ForestWorkbenchUI.cpp`。接单与晨间消息移出人物中心，进入采集时撤下，交谈时朝向对方。减淡贝壳高光，区分火区和水区的失活物，增加结算列间距，修订副锅句读。修改本文件与上述验收记录，源码按原路径合入并重新编译。无规则、地图、存档或资源迁移。
- 本批 Mac UE 5.8 编译和 10 组离屏检查通过。最新视觉调整待 Windows 复拍。未重烘焙地图或调用联网后日谈。提交时待上传。

## 2027-01-01-04 仅在实机联调进程内指定语言

基于已推送核对的 `d737f52`，前置批次 2027-01-01-03 已合入 Windows 并编译通过。联调在启动时因无法确认语言设置而停止，未进入首日。

- 修改 `Source/demo3_UE58/ForestLanguage.cpp`、`Source/demo3_UE58/ForestLanguage.h`、`Source/demo3_UE58/ForestLiveJourney.cpp`，复用语言预览，测试结束自动还原。正常玩家切换语言的流程保持不变。按原路径合并并重编，依赖前置测试入口，无资源迁移、配置修改和删除。更新本文件与[联调说明](Docs/ForestQA-20270101.md)。
- Mac UE 5.8 编译链接通过，待 Windows 复跑。提交时待上传。

## 2027-01-01-03 首日小屋落点、交谈取景与实机翻页

基于已推送并核对的 `070f43e`，先合入 2027-01-01-02。见[验收记录](Docs/ForestQA-20270101.md)。首轮 Windows UE 5.9 完整地图联调发现首日落在小屋下层，部分谈话双方被底部台词遮挡。

- 修改 `Source/demo3_UE58/ForestAlchemy.cpp`，小屋支撑面、室内瓶组与俯视组件就绪后再落地。修改同目录 `ForestIsometricPlayer.cpp` 和 `ForestIsometricPlayer.h`，仅俯视交谈时平滑调整机位。
- 修改同目录 `ForestLiveJourney.cpp`、`ForestDawnJournal.h` 与本文件及上述验收记录。修复 Windows 下取整类型不匹配，隔离语言设置，逐页验证手札，取消自动补料，分别记录真实动作和直接采集。依赖原有小屋、可行走地面与居民，无地图或资源变动。按路径合并后重编，无删除或迁移。
- Mac UE 5.8 编译及十组离屏检查通过，304 张离屏图，另过 99 次交付和 30 次拒绝重试。上一批经取整修正后的 Windows 实测通过 9 单，实采 19 件加补料 1 件。此批尚待复测 Windows 机位和整局，不含联网后日谈。提交时待上传。

## 2027-01-01-02 小屋出生视野、日运按键与 Windows 三日联调入口

基于已推送并核对的 `cc5d460`，先合入 2027-01-01-01。云端 UE 5.9 在上一批完整地图中能进入英文小屋，但柜台遮挡人物，未靠近时仍有 E 提示。

- 修改 `Source/demo3_UE58/` 下的 `ForestAlchemy.cpp`、`ForestHarvestMagic.cpp`、`ForestWorkbenchStyle.h`、`ForestTutorial.cpp`。有合适的过道出生点才选用，保留碰撞检查和原点回退。E 只在药瓶可交互时提示。沿用原字体与字号，更新字体构造方式。
- 新增 `ForestLiveJourney.cpp`、`ForestLiveZones.h`，修改同目录的 `ForestJourneyValidation.h`、`ForestFrontEnd.cpp`、`ForestAlchemy.h`、`ForestDayCycle.h`、`ForestElementRegions.h`、`ForestNPCDialogueSubsystem.h`、`ForestNPCInteraction.h`、`ForestWorldZones.h`、`ForestZoneEnvironment.h`、`ForestZoneVisuals.h` 和 `Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/DialogueAIServiceSubsystem.cpp`。联调仅在显式指定的 Windows 开发测试会话启用。
- 新增 `Tools/Tests/run_confirm_brew_checks.py`、`Tools/Tests/inspect_live_zones.py`。更新本文件和[验收记录](Docs/ForestQA-20270101.md)。按路径合入后重新编译，依赖原地图及工作台药瓶，无资产或配置替换，无删除、迁移。
- 本批 UE 5.8 编译、10 组离屏检查、离线 99 次交付与 30 次拒绝重试均通过。Windows 三日实景、在线生成与打包待测。待上传。

## 2027-01-01-01 双语界面、居民动作、林地变化与三日结算

基于 UE 5.8 完整 Air 工程及增量仓 `main` 的 `e3c42c4`。前置批次 2026-12-30-01，另需保留其后该提交中的居民记忆和回复重试修正。详见[变更清单与验收边界](Docs/ForestQA-20270101.md)。

- 调整中英文对话、背包与合成台等界面的换行和窄屏布局，修正三位居民的对话动作和排队。按结算结果计算普通采集点的可用数量，保留受保护点位和采集记录，调整地表与蘑菇、贝壳的状态表现。防止旧回执倒退日期，修复生成后日谈时切换语言可能一直等待的问题。
- `Source/demo3_UE58/` 新增 `ForestDialogueLayoutChecks.cpp`、`ForestDisplayText.h`、`ForestGesture.h`、`ForestJourneyValidation.cpp`、`ForestJourneyValidation.h`、`ForestRecordedSites.inl`。
- 同目录修改 `ForestAlchemy.cpp`、`ForestAlchemy.h`、`ForestAlchemyUI.cpp`、`ForestConversationUI.cpp`、`ForestDawnJournal.cpp`、`ForestElementCodex.cpp`、`ForestElementCodex.h`、`ForestElementRegions.cpp`、`ForestEndingArchive.cpp`、`ForestEnvironmentValidation.cpp`、`ForestEpilogue.cpp`、`ForestEpilogueBook.cpp`、`ForestFieldLayout.h`、`ForestFieldStyle.h`、`ForestFrontEnd.cpp`、`ForestGroundPattern.h`、`ForestHarvestMagic.cpp`、`ForestHarvestMagic.h`、`ForestInventoryUI.cpp`、`ForestLanguage.h`、`ForestLanguageLayoutCapture.cpp`、`ForestMajorDrawWidget.cpp`、`ForestMinimap.cpp`、`ForestNPCDialogueSubsystem.cpp`、`ForestNPCDialogueSubsystem.h`、`ForestNPCInteraction.cpp`、`ForestNPCInteraction.h`、`ForestNPCPerformance.cpp`、`ForestNPCPerformance.h`、`ForestNPCPerformanceAuthoring.cpp`、`ForestTutorial.cpp`、`ForestWhisperWidget.cpp`、`ForestWhisperWidget.h`、`ForestWorkbenchUI.cpp`、`ForestWorldZones.cpp`、`ForestZonePolicy.h`。
- 修改 `Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/DailyMushroomSubsystem.cpp`，新增 `Content/Forest/Materials/M_ForestSpent.uasset`。
- `Tools/Editor/` 新增 `check_dialogue_layout.py`、`check_journey.py`、`create_forest_spent.py`。 `Tools/Tests/` 新增 `ForestDisplayTextTests.cpp`、`ForestGestureTests.cpp`、`run_journey_checks.py`，修改 `ForestFieldLayoutTests.cpp`、`ForestGroundPatternTests.cpp`、`ForestZonePolicyTests.cpp`。新增 `Docs/ForestQA-20270101.md`，修改 `CHANGELOG.md`。
- 按原路径合并源码、插件和材质后重编译。沿用完整工程的主地图、人物骨架和对话动画、植被与采集物、UI 美术及字体。无配置、关卡、存档格式变更，无删除、改名或迁移。
- 本次 Mac 编辑器离屏验证通过，生成 304 张图（界面 140、动作 90、地块 74）。隔离世界内三日及结局收藏检查 314 项通过。另有 27 组离线测试、96 个历史点位回放、768 条旅程和 120 组后日谈切换检查通过。未加载完整大地图，该批上传前未验证 Windows 实机游玩、打包或在线生成。已上传并核对 cc5d460。

## 2026-12-30-01 从森林日常追问人物过去、首日迎接与长对话阅读

基于 68702ca，前置批次 2026-12-29-11 已推至 main。详见[三位居民的经历与验收说明](Docs/ForestResidents-20261230.md)。

- 修改 Config/ForestPersonaFacts.json，三位居民共 65 条事实。第一层各有九条，允许从初到森林的日常追问过去。修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private 下的 AlchemyPersonaProfiles.inl、AlchemyPersonaPolicy.cpp、AlchemyGameplaySubsystem.cpp、AlchemyDialogueKnowledge.cpp、AlchemyDialogueReplyGate.cpp 和 Public 下的 AlchemyDialogueKnowledge.h、AlchemyDialogueTurn.h、AlchemyDialogueTurnPolicy.h。恢复老师和同事的日常记忆，分开闲谈与任务，保留真实披露和接取校验。
- 修改 Source/demo3_UE58 下的 ForestNPCDialogueSubsystem.cpp、ForestConversationUI.cpp、ForestFieldLayout.h、ForestNPCInteraction.h/.cpp、ForestRoadAIController.h/.cpp、ForestTutorial.h/.cpp，新增 ForestTutorialApproach.h。首日提前去门外等候，长回复显示继续阅读入口，保留阅读位置。
- Tools/Tests 新增 run_personal_turn_tests.py、ForestTutorialApproachTests.cpp，修改 ForestFieldLayoutTests.cpp、dialogue_fact_host.py、dialogue_policy_bridge.py、run_npc_remote_dialogue_checks.py、run_persona_policy_tests.py。新增 Docs/ForestResidents-20261230.md，修改 CHANGELOG.md。源码和 JSON 按原路径合并后重新编译，未更改关卡、资源、委托数值或存档格式，无删除及迁移操作。
- Mac arm64 Development 编译链接通过。离线通过六组人物追问、九份委托、精简记忆、取消请求、迎接、开局引导、480 组对话布局及 144 种交付状态。DeepSeek 最后一轮中文 35 轮、英文 21 轮，通过本批测试且无兜底。验证的是接口和规则，未在云电脑或 Windows 运行游戏。提交时待上传。

## 2026-12-29-11 封瓶后的交付进度页

基于 4297572，前置批次 2026-12-29-10 已推至 main。详见[合并与验收说明](Docs/Workbench-20261229.md)。

- 修改 Source/demo3_UE58 下的 ForestAlchemy.cpp、ForestAlchemyUI.cpp 和 ForestWorkbenchUI.cpp，新增 ForestDeliveryProgress.h、ForestDeliveryVial.h。封瓶后显示收件人、已交与剩余药瓶，封存结束后可点选下一位已接委托人。未接委托只提示找谁，已断线者不计入。最后一份沿用每日结算，配方、评价和换日规则不变。
- 新增 Tools/Tests/ForestDeliveryProgressTests.cpp，更新 Docs/Workbench-20261229.md 和 CHANGELOG.md。按原路径合入本批五份源码并重新编译，依赖上批已有的合成台底图、角色立绘和字体，无新增美术、配置或删除操作。
- Mac arm64 Development 编译链接通过，确认产物包含进度控件。离线通过三天 144 种交付状态、首夜教学、九份委托、材料与合成等回归检查。未打开 UE 编辑器或游戏，未在 Windows 实机验收。提交时待上传。

## 2026-12-29-10 合成台两页统一样式、首夜教学与中途封瓶

基于 d265177，前置批次 2026-12-29-09 已推至 main。详见[合并与验收说明](Docs/Workbench-20261229.md)。

- 修改 Source/demo3_UE58 下的 ForestAlchemy.cpp、ForestAlchemy.h、ForestAlchemyUI.cpp、ForestWorkbenchUI.cpp、ForestBrewCoach.h、ForestLanguageLayoutCapture.cpp，新增 ForestBrewDecor.h。首夜按 E 首次开台弹出教学，后续按操作高亮。换用三名角色在对话中使用的立绘，统一名单与进度、背包、日运、槽位、说明、语言确认、封瓶动作和中途交付的界面。长名称单行省略并可悬停，点数独立显示，正文压缩空行。保留已听线索、原配方与评分、最终结算和结局规则。
- 修改 Tools/Tests/ForestBrewCoachTests.cpp、Tools/Tests/run_brew_ingredient_tests.py，后者改为检查采集物显示移到 ForestInventoryUI 后的实际调用。新增 Docs/Workbench-20261229.md，更新 CHANGELOG.md。合入完整 Air 的上述源码并重新编译。依赖基线已有的 DawnJournal 头像、Workbench、ElementTiers、MajorArcana 及字体，无新增二进制资产或配置，无需删除文件。
- Mac arm64 Development 编译和链接通过。首夜状态 32 项断言、双语教学、投料时序、时钟、九份委托线索、材料快照、47 组合成运算和 22 张日运说明离线检查通过。核对了 29 张运行时图片与 Git 基线一致，检查了 15 个标签宽度与 4/5/6 槽几何尺寸。新增双语 Slate 开场检查已编译但未运行，未打开编辑器或游戏，Windows 合并、实机观感及打包待验。提交时待上传。


## 2026-12-29-09 采集物原地消失、英文换行与 NPC 请求

基于 622cbe2，前置批次 2026-12-29-08。上一批已推至 main。

- 修改 Source/demo3_UE58/ 下的 ForestPlayerActions.cpp、ForestIsometricPlayer.cpp、ForestIsometricPlayer.h、ForestHarvestMagic.cpp、ForestHarvestMagic.h、ForestInventoryUI.cpp 和 ForestWhisperWidget.cpp。角色保持待机或游泳，目标先高亮，成功后只在目标处播放粒子，物体原地缩小消失。修正英文逐词换行，附近同时有人和采集物时分别提示 E 与 Q。
- 删除上一轮新增的 Source/demo3_UE58/ForestGatherAnim.cpp、ForestGatherAnim.h、ForestGatherMotion.h 及 Tools/Tests/ForestGatherMotionTests.cpp，原有动画资产不动。手动合入时同步清理这四个文件。
- 修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/ 下的 Private/DialogueAIServiceSubsystem.cpp、Private/AlchemyDialogueReplyGate.cpp、Public/AlchemyDialogueTurn.h，新增 Public/DialogueGatewayPolicy.h。修改 Source/demo3_UE58/ForestFrontEnd.cpp、ForestNPCDialogueSubsystem.cpp，新增 ForestGatewayFeedback.h。官方接口默认使用 deepseek-flash，保留自定义服务。NPC 单次请求、无数据等待和整轮时限分别受 50、50、75 秒上限约束。失败分类和阶段记录不含原始请求或响应，保留审核和取消。
- 修改 Tools/Tests/run_npc_remote_dialogue_checks.py，新增 Tools/Tests/run_gateway_compatibility_checks.py 和 [Docs/GatheringAndDialogue-20261229.md](Docs/GatheringAndDialogue-20261229.md)，更新 CHANGELOG.md。按路径合入完整 Air，重新编译游戏与插件，不改关卡、资源、存档或输入配置。
- Air Mac arm64 Development 编译通过。采集路径静态检查、中英文对话离线测试、延迟请求模拟、600 种 HTTP 失败组合及取消回归通过。未启动 UE、未做 Windows 实机或线上 DeepSeek 验收。提交时待上传。

## 2026-12-29-08 攀爬松手受阻时的脱离路线

基于 68a1651，前置批次 2026-12-29-07。上一批已推至 main。

- 修改 Source/demo3_UE58/ 下的 ForestClimbContact.h、ForestPlayerActions.cpp、ForestClimbCollisionTests.cpp，以及 Tools/Tests/ForestClimbContactTests.cpp、[Docs/ClimbContact-20261229.md](Docs/ClimbContact-20261229.md) 和 CHANGELOG.md。
- 原方向松手受阻时可沿侧方或斜下方脱离。检查身体和胶囊路径，全部封闭时暂停动作并定时重试。仅合入源码并重新编译，无关卡、资产、输入、存档或删除变更。
- Air Mac arm64 Development 编译通过。离线检查左右绕柱、下方脱离和封闭情况的尝试上限通过。UE 的隔离碰撞用例只编译未运行，未进行实机验证。提交时待上传。

## 2026-12-29-07 攀爬贴墙、失去支撑和登顶

基于 354454b，前置批次 2026-12-29-06。上一批已推至 main。

- 修改 Source/demo3_UE58/ForestIsometricPlayer.h、ForestPlayerActions.cpp 和 ForestClimbCollisionTests.cpp，新增同目录 ForestClimbContact.h。攀爬要求正前方与同一岩面另一点共同支撑，缩短持续抓附距离，修正斜岩离墙间隙，失去支撑或等待松手时停止攀爬移动，外部切换运动模式后退出仍由攀爬控制的循环动作。登顶前检查崖沿与落脚面。
- 新增 Tools/Tests/ForestClimbContactTests.cpp 和 [Docs/ClimbContact-20261229.md](Docs/ClimbContact-20261229.md)，更新 CHANGELOG.md。按相对路径合入完整 Air 并重新编译。保留角色、攀爬动画、地图和碰撞资产，无配置变更、删除或迁移。
- 本次 Air Mac arm64 Development 编译通过，3897 组坡度与半径组合、支撑与登顶边界、采摘时序回归通过。UE 物理测试扩充后编译通过，未运行 UE、Windows 或关卡实测。提交时待上传。

## 2026-12-29-06 采摘动作、采集交互、书页和地图

基于 363a159，前置批次 2026-12-29-05。上一批已推至 main。

- 修改 Source/demo3_UE58/ 下的 ForestIsometricPlayer.h、ForestIsometricPlayer.cpp 和 ForestPlayerActions.cpp，新增 ForestGatherAnim.h、ForestGatherAnim.cpp 和 ForestGatherMotion.h。水中保持划水并轻微下潜，探测岸边时跳过采集物。陆地混合蹲下、伸手、恢复三段动作，保留角色自己的腕指姿势和臂长。
- 修改同目录 ForestInventoryUI.cpp、ForestWhisperWidget.cpp、ForestHarvestMagic.cpp、ForestElementCodex.cpp、ForestMinimap.cpp。采集结果与采集物交谈使用底部布局，右下角补 V 提示，修整书页边缘与手札翻页，大地图采用小地图同款圆盘，盘外地点沿方向贴边。没有改键或更改采集规则。
- 新增 Tools/Tests/ForestGatherMotionTests.cpp 和 [Docs/FieldGathering-20261229.md](Docs/FieldGathering-20261229.md)，更新 CHANGELOG.md。按相对路径合入完整 Air 并重新编译，保留原有采集、游泳和地图资源，没有二进制、配置、删除或迁移。
- 本次 Air Mac arm64 Development 编译通过。10001 个动作时点、30 种时长和帧率组合、采集物对话及命名离线检查、首页和对话布局回归通过。未打开 UE 实机验证，Windows 手型、游姿和界面渲染仍需核对。提交时待上传。

## 2026-12-29-05 区分教程选项、引导回应与自由输入

基于 fe739f1，前置批次 2026-12-29-04。上一批已推至 main。

- 修改 Source/demo3_UE58/ForestConversationUI.cpp、ForestFieldLayout.h、ForestNPCDialogueSubsystem.cpp、ForestNPCDialogueSubsystem.h、ForestNPCInteraction.cpp、ForestNPCInteraction.h、Tools/Tests/ForestFieldLayoutTests.cpp 和 CHANGELOG.md。
- Fawnia 教程的三个话题用数字键帽与描边按钮，固定在对话正文下方。区分点击回应与导航，保留已有 1–3、Enter、空格操作。自由交谈使用单独的输入框、文字提示和发送按钮。没有修改任务条件、话题流程或 AI 文案。
- 按相对路径合入完整 Air 工程并重新编译，沿用已有角色立绘、字体，无资源、配置、存档变更，无删除或迁移。
- 本次 Air Mac arm64 Development 编译通过。120 个尺寸、480 个对话布局边界检查与六种阅读顺序、自由交谈、接取条件离线测试通过。中英文排版图仅为预览，未在 UE 或 Windows 实机验收。提交时待上传。

## 2026-12-29-04 封面菜单与三个子页面

基于 5c0bdca，前置批次 2026-12-29-03，上一批已核实上传。上一批使用通用侧栏，首页菜单及各页内容布局仍沿用旧结构。本次直接修改主菜单运行入口。

- 修改 Source/demo3_UE58/ForestFrontEnd.cpp、ForestFrontEnd.h 和 CHANGELOG.md，新增 Source/demo3_UE58/ForestTitleLayout.h、Tools/Tests/ForestTitleLayoutTests.cpp。
- 菜单、语言选择、AI 设置与声明和结局收藏在原画左侧独立排版。保留语言确认，连接和声明切页不清空输入，离开时取消界面发起的连接测试。收藏显示通关后日谈开头、日期及阅读入口，保留原四章阅读器和存档条件。
- 使用现有封面、字体、ForestFieldLayout.h 及后日谈资源。按相对路径合入完整工程并重编译，不改地图、游戏内 F10、配置或存档格式，无删除、迁移。
- 本次 Air Mac arm64 Development 编译通过；840 组尺寸与页面布局边界、16 组结局保存条件离线验证通过。中英文排版图为本地预览，未在 UE 或 Windows 实机验收，未调用远程模型。提交时待上传。

## 2026-12-29-03 抽牌操作、背包、手札和图鉴等界面更新

基于 a44df08，前置批次 2026-12-29-02。上一批已核对 origin/main 与本地提交一致。

- 在 Source/demo3_UE58/ 新增 ForestInventoryUI.cpp、ForestMenuStyle.h。修改同目录 ForestAlchemyUI.cpp、ForestElementCodex.cpp、ForestElementCodex.h、ForestFrontEnd.cpp、ForestHarvestMagic.cpp、ForestHarvestMagic.h、ForestLanguageMenu.cpp、ForestMajorDrawWidget.cpp、ForestMinimap.cpp，以及 Tools/Tests/run_harvest_emergence_checks.py 和 CHANGELOG.md。
- 抽牌的两个操作按钮在普通、悬停、按下和禁用状态下均取消默认白底。采集结果和背包使用分级元素图标，按元素与点数排列，物品生成完成后刷新详情，可从背包跳转到对应图鉴。
- 手札按人物和日期展示已接委托及已知线索，图鉴支持分页和 22 张日运的解锁状态。地图保留原图及动态定位。同步更新语言、AI 设置、结局收藏等辅助界面。沿用现有美术资源与每日结算和后日谈正文。
- 合入包含前置批次的 UE 5.8 完整工程，保留上述相对路径，尤其要包含两个新增文件，再重新编译。无额外插件、资源、配置变更、文件删除或数据迁移。
- 本次 Air 工程在 Mac arm64 Development 编译通过。离线验证覆盖采集生成、物品身份、分级图标、图鉴、委托线索、22 张日运动效与界面尺寸。未启动 UE 验收实际画面，未在 Windows 实机测试。提交时待上传。

## 2026-12-29-02 Fawnia 首日教学与人物交互

基于 22fe80b，前置批次 2026-12-29-01。上一批已核对远端 main 与本地提交一致。

- 修改 Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp、ForestConversationUI.cpp、ForestNPCInteraction.cpp/.h 和 CHANGELOG.md。首日双语教学去掉 14 对硬换行，追问选项使用整行，空白行不占高度。保留原教学内容、顺序和自由交谈入口。
- 寻人、选择带路物品和展示物品改用半透明侧栏，旅途叙事移到中央。玩家仍需主动选物并确认，展示不消耗。沿用当前人物立绘和元素图标。
- 在匹配的 UE 5.8 完整工程按相对路径合并、重编译，无新增地图、资源、配置、删除或迁移。依赖上一批的地图状态接口。与本次配套 UI 一并在 Air Mac arm64 Development 编译通过。实测离线六种阅读次序、120 组尺寸和 28 条双语追问字体宽度，静态核对消耗和展示分支。未在 UE 或 Windows 实机验收。提交时待上传。

## 2026-12-29-01 首日抽牌与出门提示去重

基于 8d24d6e，前置批次 2026-12-26-03。

- 首日教程和右下快捷键共用同一阶段。首次靠近后不因药瓶短暂失焦回退，收起最后一张牌和图鉴后才显示出门提示。切换菜单不重播同一条说明。复用引导框，文字相同时不重新设置，取消反复淡入。进出小屋需连续两次检测确认。
- 修改 Source/demo3_UE58/ 下的 ForestOpeningPolicy.h、ForestTutorial.h/.cpp、ForestAlchemy.h/.cpp、ForestHarvestMagic.h/.cpp、ForestIsometricPlayer.h/.cpp，以及 Tools/Tests/ForestOpeningPolicyTests.cpp、CHANGELOG.md。
- 将上述源码合入匹配的 UE 5.8 完整工程，重编译项目模块。沿用小屋关卡、药瓶和日运配置，无新资产、配置合并、删除或迁移。未包含关卡、编译产物和轻量启动文件。
- Air Mac arm64 Development 编译通过。离线验证覆盖 2,560 组开场组合、5,100 帧连续输入、500 轮门槛误判，并通过探索布局、日运动效、时钟和传信人教学测试。未打开编辑器，未在 Windows 实机验收。提交时待上传，最终状态以远端为准。

## 2026-12-26-03 探索提示与人物交谈

基于 3b323a0，前置批次 2026-12-26-02。[接入与验收说明](Docs/FieldDialogue-20261226.md)。

- 左上角改为无纸底的双语时段与任务提示，标题受接取和已知线索约束，右下角显示操作键。NPC 交谈与 Fawnia 教学共用带立绘的底部半透明区域，Tab 左侧回看。修正中英文教学中询问点数被拒也会消耗一次回复的提示。
- Source/demo3_UE58/ 新增 ForestConversationUI.cpp、ForestFieldLayout.h、ForestFieldStyle.h。修改 ForestHarvestMagic.h/.cpp、ForestDawnJournal.h/.cpp、ForestMinimap.cpp、ForestNPCInteraction.h/.cpp、ForestNPCDialogueSubsystem.h/.cpp、ForestNPCPortraits.h/.cpp。
- 新增 Tools/Tests/ForestFieldLayoutTests.cpp、Docs/FieldDialogue-20261226.md，修改 Tools/Tests/run_commission_note_tests.py、CHANGELOG.md。
- 合并到匹配的 UE 5.8 完整工程后重编译。沿用既有字体、DawnJournal 三张人物立绘与 NonUFS 配置，不含关卡、轻量启动器、编译产物或新贴图。不需删除文件或迁移存档。
- 本次 Air Mac arm64 Development 编译成功。核对了编译模块、立绘和依赖清单，120 组布局尺寸以及教学、时钟、委托线索、采集问答、对话取消等离线检查通过。未启动 UE 编辑器，未实机或打包验收。待上传，最终状态以远端提交为准。

## 2026-12-26-02 首夜合成引导与后日谈书页

基于 a083b98，衔接 2026-12-26-01 与 2026-12-20-12、13。本次同时发布此前保留在本地的林地植物与采集点联动（8de0896）及过量并入衰弱（ce4c0b4），详见下方原批次与[林地说明](Docs/ForestPlants-20261220.md)。

- 首夜根据选择委托、查阅图鉴、放入小物、使用日运与封瓶等操作推进双语引导，支持跳过和重看。结局和已存快照共用四篇书页，支持窄屏重排和长文翻页。
- Source/demo3_UE58/ 新增 ForestBrewCoach.h、ForestEpilogueBook.h、ForestEpilogueBook.cpp。修改 ForestAlchemy.cpp、ForestAlchemy.h、ForestAlchemyUI.cpp、ForestFrontEnd.cpp、ForestWorkbenchUI.cpp、demo3_UE58.Build.cs。
- 新增 Content/UI/Textures/Epilogue/ 下的 Volume0.png、Volume1.png、Volume2.png、Volume3.png 和 Tools/Tests/ForestBrewCoachTests.cpp。更新 CHANGELOG.md。
- 在匹配的 UE 5.8 完整工程中按相对路径合并源码、区块配置、四个植被材质和四张书页图，保留 NonUFS 打包规则并重编译。既有地图、人物及其他 Dreamscape 依赖沿用完整工程。不需删除文件或迁移存档。不含 Mac 轻量入口。
- 本轮核对 Air 工程对应源码与资源，四张 PNG 完整性、八项 C++ 离线测试及世界结果检查通过。沿用上一轮同版 Air 的 Mac Development 编译成功记录。本轮未启动编辑器，未在完整地图或打包版实测。

## 2026-12-26-01 对话线索、破晓结算与后日谈

基于 ea47e99，前置批次 2026-12-20-11。修复角色与任务对应、采集物追问、药效与断线通知、双语后日谈长度及复核。每日故事可自然分段并容纳情境相关人物，森林篇不预设地点和收尾，采集物允许偶尔使用拟声。保留原有物品生成设计。详见[回归与应用说明](Docs/ForestAI-20261226.md)。

- 修改 Config/ForestWorldRules.json 与 Config/ForestUIText.en.json。仅合并委托 2、4、5、8、9 的终止描述和对应翻译，保留原有数值。
- 修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/ 下的 Private/AlchemyDialogueKnowledge.cpp、Private/AlchemyGameplaySubsystem.cpp、Public/DialogueOutputLanguage.h。
- Source/demo3_UE58/ 新增 ForestDawnProse.h、ForestEpilogueEdit.h。修改 ForestAlchemy.cpp、ForestAlchemy.h、ForestDawnJournal.cpp、ForestEnglishAIExport.cpp、ForestEpilogue.cpp、ForestNarrativePrompt.cpp、ForestTerminationNotice.cpp、ForestTerminationNotice.h、ForestWhisperPolicy.h、ForestWhisperWidget.cpp。
- Tools/Tests/ 新增 ForestDawnProseTests.cpp、ForestEpilogueEditTests.cpp、run_dawn_prompt_checks.py、run_whisper_live.py、whisper_prompt_bridge.py。修改 run_english_consequence_live.py、run_english_story_live.py、run_harvest_emergence_checks.py、run_npc_remote_dialogue_checks.py、run_player_notice_checks.py、run_semantic_review_tests.py、run_whisper_checks.py。新增 Docs/ForestAI-20261226.md，更新 CHANGELOG.md。
- 依赖同版 UE 5.8 完整工程及 DialogueMemoryTable。按相对路径合并并重编译。无需迁移存档或删除文件，不含关卡、贴图、密钥和测试输出。
- 本次 Air 完整工程 Mac arm64 Development 编译成功。独立增量工作树内 20 个 C++ 测试程序和 14 个离线脚本通过。未在编辑器、打包版或线上模型中复测最终版本。上传状态以远端提交为准。

## 2026-12-20-13 药效过量并入林地衰弱

基于 8de0896，前置批次 2026-12-20-12。过量与不足沿用各自的结算归因，林地都按同级衰弱表现。扰动、失活优先级、分数和采集额度不变。旧过盛记录按同级衰弱读取，繁茂美术仅保留手动预览。

- 修改 Source/demo3_UE58/ForestWorldOutcome.cpp、ForestWorldZones.cpp、ForestElementRegions.cpp、ForestEnvironmentValidation.cpp，Config/ForestZones.json、Tools/Tests/run_world_outcome_checks.py 和 [Docs/ForestPlants-20261220.md](Docs/ForestPlants-20261220.md)。合并源码与配置，沿用上一批植物主材质与原 Dreamscape 地图，重编译后重启。无需改存档。
- Mac arm64 UE 5.8.3 编译成功，离线分档回归、UE 原生 49 项、Metal 离屏 86 项通过。蘑菇和贝壳三级旧过盛与衰弱场景渲染逐像素一致。未运行完整地图或打包版。待上传。

## 2026-12-20-12 林地植物、蘑菇和贝壳的区块联动

基于 ea47e99，前置批次 2026-12-20-11 与 11 月 30 日环境材质。保留原各区数量规则，按同一空间分布选择受影响的采集点和植物。四类异常各有三档，失活不再误用衰弱。详见[接入说明](Docs/ForestPlants-20261220.md)和[测试记录及本批文件校验值](Docs/Tests/ForestPlants-20261220.json)。

- 新增 Source/demo3_UE58/ForestPlantMaterial.h、ForestPlantMaterial.cpp 及上述两份文档。修改同目录 ForestElementRegions.h/.cpp、ForestEnvironmentValidation.cpp、ForestGroundPattern.h、ForestIsometricPlayer.cpp、ForestWorldOutcome.cpp、ForestWorldZones.h/.cpp、ForestZoneEnvironment.h/.cpp、ForestZonePolicy.h、ForestZoneVisuals.h/.cpp。
- 修改 Config/ForestZones.json 与 Content/DreamscapeSeries/SharedResources/Materials/Foliage/ 下 M_FoliageBillboard_Master、M_Grass_Master、M_Plants_Master、M_Tree_GlobalWind_Master 四个 .uasset。修改 Tools/Editor/check_zone_material_coverage.py、install_zone_environment_materials.py 及 Tools/Tests/ForestGroundPatternTests.cpp、ForestZonePolicyTests.cpp。
- 按相对路径合并到完整 Dreamscape 工程，保留原地图、水材质和花草资产，重编译后重启。无存档迁移。本次 Mac Development 编译、离线规则回归、UE 原生 42 项及 Metal 离屏 88 项通过。未在完整地图、打包版或 Windows 验收。待上传。

## 2026-12-20-11 采集物按具体用途与比较结果生成回答

基于 fd682b8，前置批次 2026-12-20-10。[对话流程](Docs/ForestWhisper-20261220.md)。用途识别、程序判定与生成分开。显示生成的短句，撤下普通问答的预设台词和备用句。保留数值和算术拒答。普通问题通常请求两次，最多重写一次，每个采集物每天仍只回复两次。

- 修改 Source/demo3_UE58/ForestWhisperPolicy.h、ForestWhisperWidget.h 和 ForestWhisperWidget.cpp，修改 Tools/Tests/ForestWhisperTests.cpp、run_whisper_checks.py 和 Docs/ForestWhisper-20261220.md。按原路径合并，沿用基线地图与 AI 设置，UE 5.8.3 重编译，不迁移存档。
- 本次 Mac arm64 Development 编译、离线 200 组判定与标签、49 种两轮组合和双语配置检查通过。DeepSeek 编辑器外回放 25 组中英文双轮，其中三组未通过过滤。调整自然用语过滤与重写提示后复测含这三组在内的九组，均返回可显示回答。不同回答仍可能表达同一条线索。未启动编辑器或打包。待上传。

## 2026-12-20-10 减少蘑菇与贝壳的拟声词

基于 d3282c9，前置批次 2026-12-20-09。[交谈语气与复验](Docs/ForestWhisper-20261220.md)。去除固定声音前缀，收敛双语生成与备用句中的拟声词。每天两次回复的规则不变。

- 修改 Source/demo3_UE58/ForestWhisperPolicy.h、ForestWhisperWidget.cpp、Config/ForestElementCodex.json、Config/ForestElementCodex.en.json、Tools/Tests/run_whisper_checks.py 和 Docs/ForestWhisper-20261220.md。双语图鉴仅改 whisper。按原路径合并并用 UE 5.8.3 重编译，沿用原有地图及模型配置，无资产或存档迁移。
- 本次 Mac arm64 Development 编译成功，离线规则及双语图鉴检查通过。使用 DeepSeek 和提取的游戏判定逻辑回放 18 组中文、6 组英文两轮样本。未启动编辑器或测试打包版本。待上传。

## 2026-12-20-09 每个采集物每天只回复两次

基于 351e0af，前置批次 2026-12-20-08。[交谈与复验](Docs/ForestWhisper-20261220.md)。每次回复均占一次，包括寒暄、拒答和提醒补充参照。未收到回复的系统失败不占次数。更新双语采集提示及 Fawnia 的教学与提示词。

- 修改 Source/demo3_UE58/ForestWhisperPolicy.h、ForestWhisperWidget.cpp、ForestNPCDialogueSubsystem.cpp，修改 Tools/Tests/ForestWhisperTests.cpp、run_whisper_checks.py 和 Docs/ForestWhisper-20261220.md。
- 沿用原始地图、图鉴与模型设置，按原路径合并，UE 5.8.3 重编译，无新增资源或存档迁移。
- 本次 Mac arm64 Development 编译成功，已核查二进制中的教学文字。离线通过 49 种两轮组合、200 组用途与比较判定以及 Fawnia 教学测试。关闭再打开的计数依据代码核查，未启动编辑器进行地图实测。已上传至 main（c370608）。

## 2026-12-20-08 采集前按当天实际强度回答

基于 630335c，前置批次 2026-12-20-07。[采集交谈说明](Docs/ForestWhisper-20261220.md)。蘑菇和贝壳每次请求都读取自己的强度及图鉴特征。询问力气时显示通过检查的生成短句，失败时采用同档备用句。闲聊不扣次数。

- 修改 Source/demo3_UE58/ForestWhisperWidget.cpp、ForestWhisperPolicy.h、ForestElementCodex.cpp 和 ForestElementCodex.h。修改 Config/ForestElementCodex.json 与 Config/ForestElementCodex.en.json，新增 sensation、anchor、change。修改 Tools/Tests/run_whisper_checks.py 和 Docs/ForestWhisper-20261220.md。
- 双语配置与源码按原相对路径一起合并，依赖原地图和 AI 设置。UE 5.8.3 重编译，无新增美术资源或存档迁移。
- 本次 Mac arm64 Development 编译及提示词二进制检查通过。离线覆盖 60 条双语配置、200 组比较与用途判定。DeepSeek 按请求结构测试 162 个样本，意图与用途参数全部符合预期。109 条强度回答用提取的 C++ 过滤函数模拟回放，105 条保留原话，4 条使用备用句。未运行编辑器、实机交互或打包。已上传至 main（351e0af）。

## 2026-12-20-07 万物有灵、采集背包容量与紫色药液

基于 5c337b0，前置批次 2026-12-20-06。[使用与复验](Docs/ForestWhisper-20261220.md)。新增 Q 与蘑菇和漂浮贝壳交谈，保留 E 和点击采集。两次有效线索，禁止报数、猜值和算术，按同元素小物比较。Fawnia 双语教学跟进。背包暂定三天各 12、15、18 格。药液和涟漪改为紫色。

- Source/demo3_UE58/ 新增 ForestWhisperPolicy.h、ForestWhisperWidget.h 和 .cpp。修改 ForestElementCodex.h 和 .cpp、ForestElementRegions.h 和 .cpp、ForestHarvestMagic.h 和 .cpp、ForestIsometricPlayer.h 和 .cpp、ForestMessengerLesson.h、ForestNPCDialogueSubsystem.cpp、ForestNPCInteraction.cpp、ForestPlayerActions.cpp、ForestBrewGraph.cpp。
- 修改 Config/DefaultForestResources.ini、Config/ForestElementCodex.json、Config/ForestElementCodex.en.json 和 Content/UI/Textures/Workbench/BrewPot.png。原有图鉴描述和元素数值保留。
- 新增 Docs/ForestWhisper-20261220.md、Tools/Tests/ForestWhisperTests.cpp、Tools/Tests/run_whisper_checks.py。修改 Tools/Tests/ForestMessengerLessonTests.cpp。
- 按工程相对路径合并双语图鉴的 whisper 字段、背包配置和源码，更新工作台贴图。完整地图及原有美术资源依赖基线。UE 5.8.3 重新编译，不迁移存档。模型沿用主菜单设置。
- 本次 Mac arm64 Development 编译成功。离线验证 200 组强度比较和用途判定、两次上限、容量边界、60 条线索、六种话题顺序。DeepSeek 最终 85 个合成问题的意图和用途参数符合预期。未运行 UE 编辑器或实测地图交互，未测试打包版本。已上传至 main（630335c）。

## 2026-12-20-06 采集后揭晓点数，按天统一调药槽位

基于 90294ce，前置批次 2026-12-20-05。靠近时只提示物种与采集操作，采集成功后在小物卡和背包显示点数。三位委托人每天各用相同数量的槽，首日四格、次日五格、末日六格。小物、日运和修饰牌各占一格，可留空。取消额外费用，保留药性上限与原有的卡牌效果。未改资源分布、点数生成、评分或委托目标。

- 修改 Source/demo3_UE58/ 下的 ForestElementRegions.cpp、ForestHarvestMagic.cpp、ForestAlchemy.cpp、ForestWorkbenchUI.cpp、ForestElementCodex.cpp、ForestAlchemyGuide.cpp。
- 修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/ 下的 Private/AlchemyGameplaySubsystem.cpp、Public/AlchemyGameplayTypes.h。保留蓝图费用字段兼容旧引用。
- 修改 Config/ForestMajorGuide.json、Config/ForestMajorGuide.en.json、Config/ForestUIText.en.json 和 Tools/Tests/ 下的 run_alchemy_guide_tests.py、run_commission_configuration_failure_tests.py、run_harvest_emergence_checks.py。
- 应用时按相对路径合并源文件和双语配置，用 UE 5.8.3 重新编译完整工程。无需迁移存档或改动关卡，本次不含地图和美术资产。
- 本次 Mac arm64 Development 编译通过。离线通过采集提示和结果检查、九份委托槽位与配置故障测试、47 项药性运算、22 张日运示例、材料快照、182 条双语委托线索及首夜引导测试。未启动编辑器，未实测关卡内的提示显示和手感，未调用在线模型。已上传至 main（5c337b0）。

## 2026-12-20-05 合成台、第一晚教学与书页及地图导航

基于 83e17df，前置批次 2026-12-20-04。[接入与复验说明](Docs/BrewStage-20261220.md)。合成台将药性轨迹和投料反馈叠在锅上，按实际操作提示。魔法书更新翻页和关闭入口，小地图显示昼夜进度。

- Source/demo3_UE58/ 修改 ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp、ForestWorkbenchUI.cpp、ForestBrewGraph.h/.cpp、ForestUITheme.h/.cpp、ForestElementCodex.cpp、ForestMinimap.cpp，新增 ForestBrewMotion.h、ForestFirstBrew.h。
- Content/UI/Textures/Workbench/ 新增 BrewPot.png、BrewMist.png、BrewDusk.png、BookSeal.png、Spellbook.png。Tools/Tests/ 新增 ForestBrewMotionTests.cpp、ForestFirstBrewTests.cpp。依赖原工程合成轨迹、委托条、昼夜时钟和地图贴图。按路径增补及覆盖后重编 UE 5.8，沿用现有资源打包规则，无地图或存档迁移。
- 本次 Mac arm64 Development 编译及链接通过。离线验证双语教学、动效时序、时钟、日运、委托条、元素图标、合成运算及材料快照。未启动 UE 实玩，未做真机视觉、完整打包或在线 AI 验收。提交时待核对远端。

## 2026-12-20-04 小物分档图、寻人阅读时间与结算材料

基于 b19b087，前置批次 2026-12-20-03。[功能范围与复验步骤](Docs/ItemTravelBrew-20261220.md)。分档图沿用已预览的原图。未提交新版合成台或第一晚教学，未改评分与退费规则。

- 新增 Content/UI/Textures/ElementTiers.png。Source/demo3_UE58/ 新增 ForestItemTiers.h、ForestTravelTiming.h，修改 ForestUITheme.h/.cpp、ForestElementCodex.cpp、ForestHarvestMagic.h/.cpp、ForestNPCInteraction.h/.cpp、ForestIsometricPlayer.cpp、ForestWorkbenchUI.cpp、ForestAlchemy.cpp、ForestNarrativePrompt.h/.cpp 及 demo3_UE58.Build.cs。依赖原物品记录、日运轨迹、NPC 寻路与共享模型接口。按路径覆盖及添加，重编 UE 5.8，打包需包含新图集，无地图迁移。
- Tools/Tests/ 新增 ForestTierTravelTests.cpp、run_brew_ingredient_tests.py。Mac arm64 Development 编译通过，离线检查 30 个图标区域、短程与迟到回调、材料快照、47 项运算、22 张日运、九份委托及世界规则。未做 UE 游玩、界面真机验收、线上 AI 或完整打包。提交时待核对远端。

## 2026-12-20-03 手札和合成台按实际对话补记委托

基于 723eab6，前置批次 2026-12-20-02。[接入核对与样例](Docs/CommissionClues-20261220.md)。按已披露的事实编号整理局内双语委托条，接取后才显示，按人物和天数隔离。J 从调配页翻阅元素图鉴，关书返回原配方。不改配方、目标、评分、地图或 UI 审核稿。

- Source/demo3_UE58/ 新增 ForestCommissionNotes.h，修改 ForestNPCDialogueSubsystem.cpp/.h、ForestAlchemy.cpp/.h、ForestAlchemyUI.cpp、ForestWorkbenchUI.cpp。依赖当前九份委托、元素图鉴、会话存储及对话复核。
- Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/ 修改 AlchemyDialogueKnowledge.cpp、AlchemyDialogueReplyGate.cpp，区分用途、程度和猜测，核对实际讲过的事实，通用重试不登记。
- Tools/Tests/ 新增 run_commission_note_tests.py，更新 run_dialogue_cancellation_tests.py。按相对路径覆盖、添加后重编 UE 5.8，开新局验证，无资源迁移。
- Mac arm64 Development 编译通过。离线过 182 条双语映射、272 条知识事实、取消及语言切换、29 项记忆、委托配置与后果请求异常、合成图鉴、世界状态、采集检查及 13 组原生规则测试。未启动编辑器或游戏，未做在线 AI、三日实玩或视觉验收。提交时待核对远端。

## 2026-12-20-02 次日林地的区块边界与委托承接

基于 685e3a9，前置批次 2026-12-20-01。保留九份委托目标、槽数、评分阈值和资源比例。合成台与书页界面仍在审核，本次不含界面调整。

- 修改 Source/demo3_UE58/ 下 ForestWorldZones.cpp、ForestWorldZones.h、ForestZonePolicy.h、ForestZoneVisuals.cpp。自动分区受实际产区半径约束，保留手工多边形优先级。检查十二套异常预设，地表材质设置失败后限频重试。遮罩跳过区外像素，水面通道仅写入水区。
- 修改同目录 ForestOutcomePolicy.h、ForestAlchemy.cpp、ForestWorldOutcome.cpp。地表强度与资源概率分开计算，严重时 B 区为轻度。前两天成功的委托不再带入失败承接文案。
- 修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyDialogueKnowledge.cpp。审核版委托清除原型的强制用齐参考手牌限制，避免第六、第八份委托按材料种数误判违约。
- 修改 Tools/Tests/ForestZonePolicyTests.cpp 和 Tools/Tests/run_world_outcome_checks.py。按原路径合并并重新编译 UE 5.8，沿用 Air 完整地图、地表及植被和水面材质、Config/ForestZones.json 全套预设及现有规则配置，无新增资产或存档迁移。
- 本次 Mac arm64 Development 单线程编译通过。离线覆盖三处锚点分区与遮罩、20 项状态转移、地表覆盖、保底、日历、配置异常、后果请求入口和 47 项合成运算。另用提取的条件表达式检查 45 组承接、6 组材料计数分支。未启动 UE 实测场景和材质观感，未调用线上模型。提交时待核对远端。

## 2026-12-20-01 三产区采集分量扩展到 1–10

基于 84a4da0，前置批次 2026-12-18-02。火、风产区的蘑菇和水产区的贝壳均可获得 10 点。保留产区元素、每日种子算法和既有委托、配方槽位及合成上限。相同种子按新范围重算时可能得到不同点数。界面审核稿不随本批发布。

- 修改 Config/ForestDailyResourceValues.json、Config/DefaultForestResources.ini、Config/ForestUIText.en.json。合并三行 MaximumPip、范围注释和物品命名中英文键值，保留其他本地配置。
- 修改 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/ 下 Public/DailyResourceValuePolicy.h、Public/DailyMushroomSubsystem.h、Private/DailyMushroomSubsystem.cpp 以及 Source/demo3_UE58/ 下 ForestElementRegions.cpp、ForestHarvestMagic.cpp、ForestAlchemyGuide.cpp。更新按日取值、旧采集路径、资源判定、入包、物品提示词和图鉴示例读取。
- 修改 Tools/Tests/harvest_native_bridge.py、Tools/Tests/run_harvest_emergence_checks.py、Tools/Tests/run_alchemy_guide_tests.py。沿原路径合并到含原地图、资源和 DialogueMemoryTable 的 Air 完整工程，重新编译 demo3_UE58Editor。无新增资产或插件。
- 本次 Mac arm64 Development 编译通过。离线覆盖 288 组资源、三元素强制 10 点、15 种异常配置、8 项物品元数据检查、30 组命名输入、47 组合成运算及 22 张日运说明。未运行 UE、在线模型或实机交互。提交时待核对远端。

## 2026-12-18-02 Fawnia 三话题开场

基于 83e4a90，前置批次 2026-12-18-01。首日出门后可分主题逐轮交谈，全部读完再开启自由对话。接取后的引导保持原样。详见[应用和复核说明](Docs/ForestUI-20261217.md#第一天的交谈话题)。

- 修改 Source/demo3_UE58/ForestMessengerLesson.h、ForestNPCDialogueSubsystem.cpp/.h、ForestNPCInteraction.cpp/.h，同步修改 Tools/Tests/ForestMessengerLessonTests.cpp 和 Docs/ForestUI-20261217.md。按相对路径合并，重新编译 UE 5.8。沿用现有角色与 AI 服务，无资源、地图、存档结构变更。
- 本次 Mac 编译通过。离线检查六种阅读顺序和重复阅读、开场流程、接取证据，模拟环境另覆盖中英文共 12 条阅读路径与委托原话保留。未启动编辑器或游戏，未实测画面和在线模型。提交时待核对远端。

## 2026-12-18-01 日运图鉴与 Fawnia 第一天带路

基于 f558ab5，前置批次 2026-12-17-03。首抽提示夜间再查用法，时效只在日运图鉴页首显示。Fawnia 的开场分三轮，玩家自由答应并登记成功后再讲采集、拜访和回家调药。详见[应用和复核说明](Docs/ForestUI-20261217.md#第一天的图鉴和传信人)。

- 修改 Source/demo3_UE58/ 下 ForestAlchemyGuide、ForestElementCodex、ForestNPCDialogueSubsystem、ForestNPCInteraction 的 .cpp 和 .h，以及 ForestAlchemy.cpp、ForestDayCycle.h、ForestHarvestMagic.cpp、ForestMajorDrawWidget.cpp。新增同目录 ForestMessengerLesson.h 和 Tools/Tests/ForestMessengerLessonTests.cpp。
- 修改 Config/ForestMajorGuide.json、Config/ForestMajorGuide.en.json 和 Docs/ForestUI-20261217.md。按原路径合并后重新编译 UE 5.8，沿用原地图、字体、牌面、对话服务与运行期记忆，无蓝图、资源删除或存档迁移。
- 本次通过 Mac 编译、22 张牌中英文原字段对照、开场和接取条件、昼夜、手札、动效与世界后果离线测试。另用模拟世界状态核对 96 组中英文台词分支。未运行编辑器、实机或在线模型。提交时待核对远端。

## 2026-12-17-03 开场引导与日运牌短句

基于 0e1e964，前置批次 2026-12-17-02。醒来时只提示小屋和发光药瓶，靠近后介绍占卜。首抽解释时效，后续提示剩余次数或集齐。22 张牌使用各自的双语短句。完整功效仍可在图鉴和背包查阅。第一天接到委托后、首次封瓶前，手札补充如何推测魔法强度。

- Source/demo3_UE58/ 新增 ForestFortuneText.h，修改 ForestTutorial.cpp、ForestAlchemy.cpp、ForestMajorDrawWidget.cpp/.h、ForestHarvestMagic.cpp 和 ForestElementCodex.cpp。
- 按相对路径合并后重编 UE 5.8。沿用现有日运图、教程逻辑、双语图鉴和抽取配置，无需迁移存档或替换资产。
- 本次通过 Mac 编译、双语短句和 22 组编号核对、2560 组开场状态和 3982 次动效采样。未打开编辑器，未做实机阅读或新玩家测试。提交时待核对远端。

## 2026-12-17-02 晨间占卜、22 种牌面动效与结算手札

基于 2063bee，合并下列 12 月 13 日及 17 日第一批界面工作。轻量启动工具仍留在本地。按[应用说明](Docs/ForestUI-20261217.md)合并并编译，沿用日运图、字体及关卡。无删除或迁移。

- 新增 Source/demo3_UE58/Forest{MorningStyle,FortuneMotion,BrewNotes,DawnPages,DawnJournal}.h、ForestDawnJournal.cpp，Content/UI/Textures/DawnJournal/ 的 book、Day1–3、Natta、Morganna、Fawnia 共七张 PNG，Tools/Tests/Forest{FortuneMotion,BrewNotes,DawnPages}Tests.cpp。
- 除前两批列出的界面文件外，修改同目录 Forest{Alchemy,DayClock,DayCycle,MajorDrawWidget,OpeningPolicy,Tutorial}.h、Forest{NPCDialogueSubsystem,NarrativePrompt}.h/.cpp、Forest{HistoryTranslation,Language}.cpp、Config/ForestUIText.en.json 与 Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp。更新上述应用说明。
- Mac UE 5.8 单任务编译通过。核对 22 组编号、图像和双语配置，3982 次动效采样、144 条双语结果、手札分页、昼夜、教程、接取、世界后果与网关失败分支测试通过。未做实机画面、Windows 或在线模型验收。提交时待远端核验。

## 2026-12-17-01：分区布局与寻人提示去重

基线 2063bee，前置 2026-12-13-01。修改 Source/demo3_UE58/ 下 Forest{Alchemy,AlchemyUI,ElementCodex,ElementRegions,FrontEnd,HarvestMagic,LanguageLayoutCapture,LanguageMenu,MajorDrawWidget,Minimap,NPCInteraction,Tutorial,UITheme,WorkbenchUI}.cpp、Forest{HarvestMagic,NPCInteraction,UITheme}.h、demo3_UE58.Build.cs；新增 Tools/Editor/check_npc_panel_state.py 和 [应用说明](Docs/ForestUI-20261217.md)。按路径合并后重编，依赖原工程资源。Mac 编译、中英文无显卡显隐测试通过；未验收图形渲染和实机。待上传。

## 2026-12-13-01：Air 轻量入口、右下快捷键、对话按钮与结算英文化

基线 2063bee，前置 2026-12-12-04。修改 Source/demo3_UE58/ForestNPCInteraction.cpp、ForestNPCInteraction.h、ForestHarvestMagic.cpp、ForestWorldOutcome.cpp。本地另有 Tools/Air/launch.sh、Play-Air-Lite.command、Open-Air-Lite.command 和说明，未随本批上传。按路径合并，依赖完整 Air、UE 5.8.3 和 Xcode。无地图或资产变更。本机 Air 单任务编译通过，四个启动入口模拟核对通过；未启动 UE 实测画面、性能及整合后的昼夜系统。待上传。

## 2026-12-12-04：小屋教程门、昼夜系统与日运图鉴布局

- **基线与依赖**：基于 `b6992a8` 和 2026-12-12-03，适用于 UE 5.8 完整工程及现有 Dreamscape DemoMap 和 Witch_House 关卡。
- **用途**：第一天抽满日运后开启小屋门。每日第一次出门启动昼夜计时，结算推进日期时恢复白天。新增小地图昼夜进度和开发版预览命令。放大图鉴，缩小英文导航按钮。修复两处 Windows 编译命名冲突。
- **新增**：`Source/demo3_UE58/ForestDayClock.h`、`ForestDayCycle.h/.cpp`、`Tools/Tests/ForestDayClockTests.cpp` 和[应用说明](Docs/Day_Cycle_and_Fortune_Codex_2026-12-12.md)。
- **修改**：`Source/demo3_UE58/ForestAlchemy.cpp`、`ForestAlchemyUI.cpp`、`ForestEndingArchive.cpp`、`ForestElementCodex.cpp`、`ForestMinimap.cpp`、`ForestOpeningPolicy.h`、`ForestTutorial.h/.cpp`、`Tools/Tests/ForestOpeningPolicyTests.cpp` 和本记录。
- **应用**：按工程相对路径应用文件并重新构建 Win64 Development Editor，无需替换地图。预览命令及各阶段时间见应用说明。
- **本次验证**：UE 5.8 Win64 编译通过。教程门和计时策略测试、UE 灯光自动化测试通过。PIE 日志记录了门关闭、恢复原角度和出门启动计时。五条昼夜预览命令已在无界面运行中执行。已确认新版图鉴所在的游戏预览成功启动。
- **未验证**：完整 30 分钟的游戏画面及新版英文图鉴布局未逐项目视验收。

## 2026-12-12-03：封面主菜单、通关结局收藏、会话内 AI 配置与退出清除

- **基线 / 前置**：fdb2357，2026-12-12-02。按用户明确要求，本局进度和精简记忆仅在未退出游戏时可用，不再跨启动续玩；正式结束的四篇结局才可永久存档。
- **界面**：接入用户森林封面；原图保留，另备无文字底图，Slate 绘制中英标题和真实按钮。新增开始/返回游戏、结局收藏、确认式语言选择、AI 设置与声明、退出。局内 F9 入口与原 F10 共存；菜单暂停世界和输入，教程等界面等待开始游戏。英文抽牌沿用上一批已接入版本。
- **数据**：新增 GameInstance 级 RAM 槽储存，替换日进度、采集、背包、大牌、人物精简记忆和区块状态的运行时磁盘读写。退出清空，新旅程换标识并重载地图；不加载、不删除旧版过程存档。唯一永久游戏结果槽为结局收藏，要求整局结束、无待确认结算且四篇后日谈齐全；只存完成信息和最终文字，按本局标识去重，原始语言冻结，可补另一语言。读取失败保留旧文件，写入失败可重试，切新旅程先确保快照保存。
- **AI / 隐私**：全游戏继续共用原服务，可配置接口、模型、遮罩密钥并手动发一次 JSON 连接测试。地址规范化，模型不再被 NPC 初始化覆盖；切换地址须重新输入密钥，避免跨服务误送。本次密钥不落盘；退出/重开后旧请求和回调不可向新局提交。声明说明运行内存、永久结局、语言偏好及服务商独立留存政策，不替第三方承诺删除。
- **文件 / 应用**：29 项功能/工具/图片清单见 [files.json](Docs/Tests/FrontEnd_2026-12-12/files.json)，按相对路径合入完整 Air 并重编译。新增 Title PNG 的 NonUFS 分发规则与编辑器 HTTP 测试依赖。没有改地图、九份委托、人物设定或评分。用户另需的完整源码资源包在桌面生成，保留现用 Content/Config/Source/Plugins，剔除缓存、日志、二进制和局内存档；不是独立可执行应用，不纳入增量 Git。
- **本次验证**：UE 5.8 Mac 编译链接成功，最后增量 23.85 秒。28 项引擎内检查通过（含 16 种归档门槛）；生产策略 ASan/UBSan 通过；本机模拟 HTTP 验证自定义模型、JSON 传输和旧请求取消，不调用真实 AI。20 张生产 Slate 离屏图覆盖两语、1280×800/720×900、五种页面，固定返回/翻页按钮可见，正文留在纸张范围。五组原有知识、数值防泄露、分层和精简记忆回归通过。报告与说明见 [FrontEnd_2026-12-12.md](Docs/FrontEnd_2026-12-12.md)。
- **未验证**：没有打开可见编辑器，未做主地图三日鼠标游玩、真正跨进程结局读写、磁盘异常实测或独立应用打包；离屏数据为合成样本，不是玩家结局。完整工程压缩包仅做文件完整性校验，不将其称为运行验收。
- **上传**：推送后核对远端 SHA，本记录不预先声明成功。

## 2026-12-12-02：接入审核后的沉浸式中英教程与三次抽牌时序

- **基线 / 前置**：079dc63，2026-12-12-01。按用户定稿替换醒来文案；把抽牌与图鉴介绍合成一次教学，不沿用上一批机械说明。
- **文案 / 界面**：首抽界面显示真实牌图、牌名与确认的大阿卡纳引导；固定底部按钮或 J 直接打开该牌的图鉴，不再弹第二个介绍窗口，不在首抽重复展示整份功效说明。图鉴保留日运时效页边批注。中文醒来、剩余抽取与出门段落逐字核对用户修改稿，全部配套英文；剩余数量富文本强调，英文区分单复数。
- **时序**：实际首次查看并关闭图鉴、且未抽满时，只显示「工作台上还有其他药瓶……不妨再去碰一碰运气」一段。数量读取真实日抽取记录和配置；第二次抽牌不重复提醒。达到当前三张上限并收起牌面后，才显示「接下来该出门了……而且你还不知道自己身处何方」段落。图鉴/抽牌界面打开时不叠弹窗。门未锁、不强迫阅读，NPC 仍沿用室外接应。
- **保存 / 应用**：增加 more/leave_full 进度键，保留老标记与所有任务/物品/熟悉度；旧版提前出现的 leave 标记不抑制新流程。精确八项清单见 [files.json](Docs/Tests/Opening_Approved_2026-12-12/files.json)，合入完整 Air 工程并重编译。没有新图片资产、地图、配方/日运额度或 AI 接口变更。
- **本次验证**：UE5.8 Mac 编译成功，最后 11.21 秒；生产策略 ASan/UBSan 覆盖顺序、返回图鉴、第二次不重复、第三次才出门、界面优先级、恢复/配置与 2560 种状态组合通过。六份中英提示、英文单数、语言偏好隔离、内存存档往返通过；16 张实际 Slate 离屏图覆盖两语两尺寸和首抽/开场/余量/出门，按钮在视口内，首抽没有重复功效文本。未调用 AI。
- **限制 / 证据**：没有打开编辑器窗口，未做真实玩家三次抽取与图鉴点击、读档、地图门口/Fawnia 到达及打包验收。预览是实际 Slate 离屏控件，不是地图截图。详见 [Summary.json](Docs/Tests/Opening_Approved_2026-12-12/Summary.json)。
- **上传**：推送后核对远端 SHA，本记录不预先声明成功。

## 2026-12-12-01：只接入房内的开场日运教程

- **基线 / 前置**：7bf359a，2026-12-11-02。撤回此前未获确认的采集、背包、合成等广泛教程改动；本批只做「房内抽日运 → 查日运图鉴 → 提示出门」。NPC 对话、人设、委托和原有教程已展示标记保留。
- **界面 / 流程**：新增 ForestTutorial 与 ForestOpeningPolicy，抽出 ForestNarrativePanel 共用寻人纸张叙事的正文结构和字体。进入第一天小屋且完成语言选择后提示靠近药瓶按 E；真实抽牌并收起牌面后说明 B 背包、J 魔法书中的日运牌图鉴，按钮可直接打开并选中刚抽到的牌；真实图鉴打开在已解锁牌上超过开书动画时间，关闭后再提示出门。关闭提示不冒充完成动作，不锁门、不强制抽满、不新增传送。
- **接线 / 保存**：ForestAlchemy 增加可选开场进度集合和室内状态查询，保持原日运数量/失效规则；保存失败回滚新增标记。ForestNPCInteraction 让现有 Fawnia 主动接应等到室外，回室内时取消未完成的接近；不增加 NPC 教学弹窗、不重写门外 AI 任务教学文案。中英文俱全，弹窗与语言、抽牌、对话、寻人等界面互斥，按钮和正文滚动区分开。
- **文件 / 应用**：精确 10 项源码/工具清单见 [files.json](Docs/Tests/Opening_Tutorial_2026-12-12/files.json)。合入完整 Air 工程重编译；沿用现有纸张、日运图片和魔法书资源，无需改地图或删存档，不含新二进制资源、配置表或密钥。
- **本次验证**：UE5.8 Mac 编译链接通过，最终 20.92 秒；生产开场策略以 ASan/UBSan 检查完整顺序、关闭不算完成、读档恢复、1024 种状态组合及室外接应条件通过。六份中英文文案加载、实际内存 SaveGame 往返通过；12 张教程 Slate 离屏布局及 16 张原 NPC/寻人回归布局通过，抽查最终中文画面。没有打开编辑器窗口或修改用户实际存档。
- **限制**：未实机走过当前地图门口、验证 Fawnia 实际到达，未做真实输入/读档及打包。室内判定复用小屋出生状态、原资源地板范围与脚下射线，未来更换地图须核对；未知地表不能当成已出门。截图是空背景上的实际 Slate 控件，不是地图内截图。详细证据见 [Summary.json](Docs/Tests/Opening_Tutorial_2026-12-12/Summary.json)。
- **上传**：推送后核对远端 SHA；本记录不提前声明上传成功。

## 2026-12-11-02：NPC 对话语义与展示物品的动作反馈

- **基线 / 前置**：db55661、2026-12-11-01。新增 ForestNPCPerformance 组件及编辑器制作/验证工具，修改 NPC 交互、会话提交、道路控制器和插件回复结构/复核 Gate；精确清单见 [files.json](Docs/Tests/NPC_Performance_2026-12-11/files.json)。
- **资源**：核对三位实际人物骨骼和待机资源；现有资源未确认到可直接用的对话动作，基于各自待机姿势制作 18 个独立动画（每人招呼、解释、思考、查看、友好、坚定各一）。只改变头部与上肢，固定根、骨盆和脚；幅度按三人分别设置。新增 Content/Characters/Dialogue 下对应 uasset，不修改原资产或地图。
- **接入**：开始交谈招呼，展示请求成功后查看物品；复用现有 AI 复核返回可选动作枚举，未增加 HTTP 调用。只有正式通过且提交的当前人物回复才触发，拒绝、兜底、迟到、已关闭会话不触发；猜数意图另作本地抑制。单动作播放、短队列、冷却和重复抑制；结束交谈、离开/解除控制或销毁时清理并恢复原动画。没有把动作当成任务、事实、奖励或长期记忆。
- **应用**：合入清单源码、插件和 18 个动画后重编译；角色原骨骼、蓝图及待机资源依赖完整 Air 工程。动画由组件构造引用纳入烹饪依赖，无需修改存档或再次运行新资源制作工具。
- **验证**：UE5.8 Mac 编译链接通过；36 项引擎内实际角色/动画播放与恢复检查通过，包含非零动作、固定脚/根、队列、关闭及非法动作。45 帧实际角色离屏 Metal 画面生成并抽查；原有五组知识/分层/记忆回归通过。两轮中英 DeepSeek 样例保留原报告，最终严格预期 7/8，一条笼统回答被原有语义审核拒绝、未获动作权限；不能宣称所有自由对话分类永远正确。
- **边界**：本批是头部与上肢动作，不含面部 morph/口型、持物 IK、铁砧工作或写作专用动作。未打开可见 UE、未做地图实机或打包验收。截图为隔离场景中的真实角色，不是游戏主地图。详见 [验证汇总](Docs/Tests/NPC_Performance_2026-12-11/Summary.json)。
- **上传**：推送后核对远端 SHA，本记录不预先声明成功。

## 2026-12-11-01：中英双语接入收口、开场语言选择与英文 AI 验证

- **基线 / 前置**：7e45b4f，沿用此前双语物品、22 张日运与 30 档元素图鉴。替换本地未发布的 2026-12-10-03 草稿记录，以本批实际状态为准。
- **范围**：新增开场语言选择和 F10 入口，确认后保存、取消保留当前语言；教程等待开场选择。中文继续可用。新增 1026 条英文 UI 目录与动态格式显示，接入背包、工作台、手札、图鉴、NPC、寻人、结算、后日谈、旧 HUD 与地图文字。固定按钮保留，长文在正文区滚动。
- **AI / 存储**：NPC 英文生成和语义复核、寻人英文叙事、世界结算和断线通知、独立英文后日谈接入现有接口；沿用分层事实、数值保密和记忆读取。新旧物品补译保留身份；旧结算文本按需翻译、缓存和重试，不覆盖中文。英文人物篇 400—500 词，三篇长度比限制 1.15；中文仍 600—800 汉字。三位人物均为女性，允许不与既定事实冲突的新关系。
- **文件 / 应用**：Source、插件、Config、Tools 的精确 42 项清单见 [files.json](Docs/Tests/Localization_2026-12-11/files.json)。按原路径合入完整 Air 工程并重新编译；英文 UI JSON 已通过 Build.cs 纳入 NonUFS 分发。不含地图、二进制资源、缓存或密钥，不要求删除旧存档。
- **本次验证**：完整工程 UE5.8 Mac 编译成功；最后地图补漏编译链接成功（20.29 秒）。42 项原生检查、12 张工作台与 16 张 NPC 中英文实际 Slate 离屏布局检查通过；增量同步后知识/分层/记忆等五组回归通过。未打开可见编辑器。
- **线上实测**：NPC 初测 87 回合，强度误译针对性重测 8 回合通过，三位女性身份复测 3 回合通过；这三份报告合计 338 次 API 调用、24,372 输出 token。三种寻人物品英文故事检查通过。九委托 × 三种结果及九个终止通知已发送 DeepSeek：严格词数/语义组合检查 19/27 组通过；保留全部失败原文，不能写成全绿。一次原始输出混入中文会被生产语言守卫拒绝并退回英文备用。
- **限制**：英文功能入口已接通，不等于所有 AI 故事质量或打包实机验收通过；后日谈报告包含不同修订阶段的成功和失败，最新完整四篇语义回归尚未全绿。未做真实三日流程、旧存档重载/补译重试及异步切换端到端验收、开场弹窗点击验收或打包。失败旧物品补译可保留原名。详见 [验证汇总](Docs/Tests/Localization_2026-12-11/Summary.json) 与同目录原始报告。
- **上传**：提交推送后核对远端 SHA；本记录不预先声明上传成功。

## 2026-12-10-02：后日谈英文生成与篇幅策略

- 基线e96487e。修改ForestAlchemy.h、ForestEpilogue.cpp；新增Docs/Tests/Epilogue_English_Policy_2026-12-10.json。
- 接入：英文正文440—480词（三人物篇最大长度比1.091），中文仍600—800汉字；正文生成及修订采用同一语言约束，英文校验拒绝中文正文。英文提高字符容量至6500，避免被原1800字符上限拦截。规划与复核保持原有因果/披露/身份约束。
- 保存：EnglishEpilogues单独保存，既有中文Epilogues不覆盖；源资料和构思共享。异步返回时如用户已换语种，终止该次回复，不写错语种缓存。加入双语生成中/失败提示。
- 验证：UE5.8 Mac完整编译链接通过；提取生产词数/汉字计数器以clang++执行6项离线检查通过。未做线上英文文学质量与因果复核、存档重载/语言切换端到端测试，也未完成整个结局界面翻译；不宣称英文版全部完成。
- 应用：合入源码重新编译，不删除旧存档。待推送核对SHA。

## 2026-12-10-01：采集操作提示英文

- 基线9073905，修改Source/demo3_UE58/ForestHarvestMagic.cpp：采集记录标题、背包计数、移动/采集/交互/攀爬快捷键、攀爬状态与采集中状态使用双语显示；中文逻辑匹配字符串保留，不改背包键或存档。
- 验证：完整Air工程UE5.8 Mac编译链接通过14.72秒。未打开UE编辑器，未做HUD实机布局验收。本批未完成NPC、结算、后日谈英文AI；后日谈仍有600—800汉字校验，需要单独适配。
- 应用：合入源文件并重编译；待推送并核对远端。

## 2026-12-07-06：三元素30档英文图鉴

- **基线 / 前置**：221c50e，本日05已推送并核对远端SHA。
- **新增**：Config/ForestElementCodex.en.json、Docs/Tests/Element_English_2026-12-07.json。修改ForestElementCodex.h/.cpp、ForestLanguage.cpp、ForestWorkbenchUI.cpp及demo3_UE58.Build.cs。
- **接入**：火、风、水各10档，完整性质和每档4条用途，按原中文内容翻译；图鉴页/目录/档位标签按当前语言显示，并在切换语言后重载，不沿用旧语种缓存。英文配置以NonUFS分发；更新语言设置里的覆盖范围提示。
- **保持**：原中文图鉴内容未修改（完整工程与仓库原有CRLF/LF差异保留）、元素键与强度逐项一致；NPC知识模块仍读取原中文底稿，不由界面语言改写委托规则或泄露标准数值。
- **验证**：Mac UE5.8编译链接成功；25项原生检查全部通过，包括30页英文加载、火6与厚料/新炉壁对应、同一图鉴切回中文恢复，测试没有更改用户偏好；30条结构、120条用途、英文无混入中文和中文原文一致检查通过。
- **未验证 / 应用**：未做真实图鉴点击/翻页/滚动、打包或NPC英文线上测试。合入新增配置和源码并重编译，无需清理存档。上传待推送并核对SHA。

## 2026-12-07-05：22张日运牌完整英文说明

- **基线 / 前置**：12582bc，本日04已推送并核对远端SHA。
- **修改**：新增Config/ForestMajorGuide.en.json；修改ForestAlchemyGuide.h/.cpp、ForestHarvestMagic.cpp、ForestAlchemy.cpp、ForestElementCodex.cpp、ForestMajorDrawWidget.cpp、ForestLanguage.cpp及demo3_UE58.Build.cs。
- **行为**：按确认的语言读取完整使用说明、恶魔反向效果、放置提醒与生产计算示例；抽牌、背包和合成台采用对应英文名称与说明；图鉴保留22张解锁展示。中文配置、ID、牌图、运算与示例输入不变。英文JSON随游戏以NonUFS分发。部分通用提示和其他系统仍在继续本地化。
- **验证**：Mac UE5.8编译链接成功；22项真实UE检查通过，含全部22英文说明加载及示例计算、中文名称恢复、用户语言配置不被测试改写；便携生产运算44例与22份中文示例回归通过；两语示例序列逐项相同。报告Docs/Tests/Fortune_English_2026-12-07.json。
- **限制 / 应用**：未开编辑器、未做抽牌点击或打包验收、未做线上AI测试。合入源码和英文配置并重编译；无须清存档。上传待推送并核对SHA。

## 2026-12-07-04：旧物品英文补译入口

- **基线**：2e8677f。修改ForestHarvestMagic.h/.cpp；新增Docs/Tests/Legacy_Item_English_2026-12-07.json。
- **接入**：英文背包选中缺英文的旧物品时请求翻译并缓存，不重生成物品；冻结中文名称与描述，回复必须逐字保留这两字段，旧文本不受新生成长度规则强迫改写。保存翻译意图以便未完成请求重载，成功显示仍按稳定ID与属性。每个会话每个物品只自动尝试一次，避免界面刷新反复付费请求；失败保留原文，下次启动可重试。
- **验证**：UE5.8 Mac编译44.67秒通过、19项原生语言/物品策略检查与便携离线回归通过；翻译流程已接线，但未做线上翻译、真实旧存档重启/保存失败及点击实测，不把原有策略测试冒充这些验收。
- **应用**：合入源码重编译，不删除存档。上传待推送，后核对远端SHA；其他英文功能继续开发。

## 2026-12-07-03：新采集物双语生成、保存与显示

- **基线**：ad93fc2。修改ForestHarvestMagic.h/.cpp、ForestItemNarrativePolicy.h、ForestLanguage.cpp、ForestWorkbenchUI.cpp及两份物品测试脚本。
- **行为**：同一物品保存中文与英文；新请求/修复使用四字段契约，附英文结构校验；备用物品也有英文。显示通过副本/稳定key选择语言，保留中文与属性，保存失败还原英文元数据、消耗后的迟到响应不改名。
- **验证**：UE5.8 Mac编译14.68秒成功；19项真实UE检查、便携宿主每日身份/坏配置/保存回滚检查通过。没有线上生成案例，不把离线结构验证当作DS语义复测。
- **记录**：[详情](Docs/Localization/Bilingual_Items_2026-12-07.md)、Docs/Tests/Bilingual_Items_2026-12-07.json。未完成旧物品补译、其他AI英文或真实背包交互验收；空英文字段保留原文。未打包、未打开可见UE。
- **应用**：源文件合入重编译，旧存档不删除。上传待推送，随后核对远端SHA。

## 2026-12-07-02：背包英文接入第一步

- **基线**：5baae39。修改ForestHarvestMagic.cpp的背包标题、关闭提示、元素栏目、日运栏目及引导、缺图提示和物品详情属性/采集日期的双语格式；保留中文。
- **验证**：完整工程UE5.8 Mac编译通过12.14秒；ReadBag/FindItem/Adjust及物品生成、命名请求代码区间与基线逐字一致，未改变物品身份、数值和数量。记录：Docs/Tests/Inventory_Language_2026-12-07.json。
- **未完成**：这一小批仅界面标签与详情格式，旧/新物品名称描述、日运全说明及AI生成尚未英文接入，不声称流程完成。未验真实窗口点击/排版，未打开可见UE、未调用AI。
- **应用**：合并源码并编译，无存档/配置迁移。上传待推送，随后核对远端SHA。

## 2026-12-07-01：还原工作台视觉并固定操作按钮

- **基线**：a7d946c；按用户确认的规则版预览修正真实Slate，同时保持中文和英文选项。
- **修改**：ForestWorkbenchUI.cpp、ForestAlchemy.h、ForestAlchemyUI.cpp、ForestBrewGraph.cpp、ForestLanguage.h/.cpp、demo3_UE58.Build.cs；新增ForestWorkbenchStyle.h、ForestLanguageLayoutCapture.cpp、Tools/Editor/check_language_layout.py、Content/UI/Fonts/字体与原许可证。
- **表现**：轻底色物品格、紧凑工具钮、日运居中、衬线字体及像素/点数字号换算、图片九宫格尺寸；恢复当前点坐标底框。语言确认收进右上角可展开入口，保留确认/取消，不改数值或剧情。
- **按钮锚定**：槽高336、名称独立滚动、工具钮固定槽底；正文滚动与60高底部交付栏分离，长文案不再推动按钮。
- **验证**：最终UE5.8 Mac编译链接通过9.24秒；11项语言检查通过。真实Slate离屏12组（2语言×3尺寸×普通/超长名）通过，几何检查六组工具钮同高及普通/超长状态纵坐标差小于1像素；用户语种未改。未打开可见UE、未调用AI。图片是临时排版样例，非实际游玩或采集截图；没有改存档。初版编译/显示问题已修正，不作为成功结果。
- **记录**：[说明](Docs/Localization/Workbench_Visual_2026-12-07.md)、Docs/Tests/Workbench_Visual_2026-12-07.json及同名截图目录。未做手动点击/滚动、打包实测，AI与其他界面英文仍待接入；本地地图截图工具未同步。
- **应用**：按路径合并代码和字体，重新编译；字体NonUFS依赖随本批合并。上传待推送，随后核对远端SHA。

## 2026-12-06-02：语言确认按钮与合成台中英基础文字

- **基线 / 前置**：e421875、2026-12-06-01。保留中文，开始真实接入；不是全英文版完成。
- **新增**：Source/demo3_UE58/ForestLanguage.h/.cpp、Tools/Editor/check_language_foundation.py；[应用与验证说明](Docs/Localization/Language_Foundation_2026-12-06.md)、[检查记录](Docs/Tests/Language_Foundation_2026-12-06.json)。
- **修改**：ForestAlchemy.h、ForestWorkbenchUI.cpp、ForestBrewGraph.cpp。
- **行为**：合成台提供中英待选项、独立确认与取消；确认保存才切换，取消保持原语言；偏好独立于游戏存档，缺省/坏配置回退中文。51组双语基础文案与变量占位匹配，保留原布局、图片及运算。界面说明英文仅部分覆盖。
- **本次验证**：UE5.8 Mac最终编译链接通过11.77秒；真实NullRHI检查11项通过，涵盖选择/取消/确认/恢复中文、持久化重新读取、非法配置与写失败；检查未改用户偏好。源码与记录散列、占位一致性和凭据模式检查通过。最初编译问题已修复，不计为最终成功。
- **未验证**：真实Slate窗口点击/截图/缩放、打包与全游戏语言切换。物品、委托、日运说明、其他界面、AI及后日谈仍待接入；未启动可见UE或调用AI，不改剧情/数值/存档。截图开发工具未收录。
- **应用**：按原路径合并源文件并编译，不替换Config或地图。上传待推送，随后核对远端SHA。

## 2026-12-06-01：英文版准备清单与语言策略草稿

- **基线 / 范围**：ab8ef33；仅准备资料，不接入语言菜单，不修改运行代码、审核剧情或数值。
- **新增**：Tools/Localization/prepare_english.py；Docs/Localization/ 下 English_Preparation.md、English_Source_Inventory.json、English_Glossary_Draft.json、AI_Language_Policy_Draft.json、Preparation_Verification.json。
- **内容**：1474条C++/JSON候选、33文件来源；术语及生成/复核/修复/兜底语言策略，存档翻译缓存与在途请求隔离设计。按用户要求追加人物篇幅接近约束；英文400—500词与三篇最长/最短≤1.15为待样稿调定草案，未成为正式参数。
- **验证**：重复提取字节一致、候选键唯一、来源SHA256未变、JSON解析通过。无线上调用或密钥读取，无UE启动、编译、打包或语言运行时验收。蓝图、图中文字及非TEXT字面量未完整扫描，不能宣称翻译覆盖率。
- **应用**：按原路径合入供审阅，不修改Config或Build.cs；本地截图工具改动未纳入本批。详见[准备说明](Docs/Localization/English_Preparation.md)。
- **上传状态**：待推送，成功以远端SHA复核为准。

## 2026-12-04-02：背包与炼药工作台分区、实时反应及三维轨迹

- **基线 / 前置**：0170606、本日01。按用户确认的图片与网页方案接入Slate，不把网页预览作为实机证据。
- **新增**：`ForestWorkbenchUI.cpp`、`ForestBrewGraph.h/.cpp`；`Content/UI/Textures/Workbench/`下WorkbenchFrame、IngredientTray、Cauldron三张PNG；[接入说明](Docs/Workbench_Integration_2026-12-04.md)和[验证记录](Docs/Tests/Workbench_Integration_2026-12-04.json)。
- **修改**：`ForestAlchemy.h`、`ForestAlchemyUI.cpp`、`ForestUITheme.h/.cpp`、`demo3_UE58.Build.cs`；插件`AlchemyGameplayTypes.h`、`AlchemyGameplaySubsystem.h/.cpp`；`Tools/Tests/run_alchemy_guide_tests.py`。
- **行为**：背包按火风水及点数排序，已放置实例从待选区隐藏、取回归位；大牌保留真实比例并放大，独立背包/木桌/托盘九宫格、药锅固定比例；槽数按真实委托3—6、宽度不足滚动。只显示汇总仪轨开销，不显示小物额度0。确认封瓶前不持久扣料，保持原保存回滚路径。
- **反应与图形**：既有运算循环新增只读trace，覆盖主锅/副锅、并回及封蜡失效；反应文本和图形使用真实结果，不输入目标或评分。固定等轴测、延长的箭头轴、淡紫辅助折线、当前点与坐标优先、约0.85秒过渡；图内无第几步汉字。结算/后日谈仍使用原纸张，数据与评分规则不变。
- **本次验证**：最终完整Air工程UE5.8 Mac编译链接通过6.56秒。44组原生运算及22张图鉴例子、44组trace一致性与副锅/封蜡边界检查通过，ASan/UBSan；移除采样语句后运算主体与基线逐字一致，四份审核配置解析未改，完整/增量文件一致且凭据检查通过。保留编译期间写文件产生一次暂态失败的记录，最终固定源码重新编译成功。
- **未验证 / 应用**：未打开UE编辑器、未截图或做Slate真实点击/缩放、打包和三日流程验收。主模块/插件头源及PNG一并合并重编译；无需修改关卡或存档。截图仅有旧网页提案，不代表本次实机结果。
- **上传状态**：待推送；随后核对远端SHA。

## 2026-12-04-01：合成台调配槽补齐元素小物图标

- **基线 / 前置**：405f9a9、2026-12-02-01。按用户要求补齐合成台图片显示。
- **修改**：`Source/demo3_UE58/ForestAlchemyUI.cpp`。已占用的元素小物槽按火／风／水显示既有40×40元素图标，沿用选料列表相同映射；大阿卡纳槽继续显示真实牌图，空槽保持空态。
- **依赖 / 应用**：复用既有ElementEmblems.png、ForestUITheme和大牌资源，不新增资产；合并源码并重新编译，无存档或配置迁移。
- **本次验证**：完整Air工程UE5.8 Mac Development Editor编译链接成功，9.84秒；核对源码映射、图片存在及完整工程与增量文件一致。未打开UE编辑器，未进行本轮实机视觉截图或打包验收。
- **上传状态**：待推送；随后核对远端提交。

## 2026-12-02-01：元事件结局故事与自适应正文分页

- **基线 / 授权**：046b3b0、2026-12-01-11。用户审核三人600—800字DS生成稿后授权提交，并要求长正文翻页、不挤字。提交的是生成流程与提示词，不把测试故事硬编码为固定结局。
- **生成流程**：修改ForestEpilogue.cpp、ForestAlchemy.h；真实合成记录形成编号元事件，先构思新事件、校验引用、语义复核，再写小说式故事与最终因果复核；正文因果不成立可回退构思，重试次数有限。断线后缺少的委托不补造；去留开放，评分不改；三人公开身份与已披露过去分别输入，允许新人物及重逢。人物篇600—800汉字，正文实际计数。构思存档支持重试，旧源快照只读整理，不覆写已有正文。
- **阅读UI**：修改ForestAlchemyUI.cpp，新增ForestReadingPages.h。正文24号字、1.45倍行高，按Slate字形宽度及可用高度分页，优先段落/句末断开；窗口尺寸变化重新分页。故事内前后页与四章切换分开，显示正文页码。保留滚动作为极小窗口保护，不以缩小字塞长文。
- **测试工具 / 证据**：新增Tools/Tests/test_reading_pages.cpp与run_meta_epilogue_live.py（凭据仅来自环境）。Docs/Tests/Three_Novel_Endings_Revised_2026-12-02.json是用户审核的DS原文，623/675/720汉字；Meta_Event_Epilogue_Failure_Retest_2026-12-02.json保留元事件链实测。风格试写与生产运行不混称端到端测试。
- **本次验证**：最终Mac UE5.8编译链接通过37.35秒；分页原生ASan/UBSan测试通过：长文拼回完全一致、窄屏页数增加、短文/空文/无标点长段/换行均正常。构思引用Python宿主验证拒绝不存在ID、空引用及非法作用。DS成功/失败对照与三人试写完成，模型复核仍会漏判，原文仍有局部因果/药剂称呼问题，用户已确认先提交，不声称自由生成始终正确。
- **依赖 / 应用**：同路径合并Source与工具后重编译，无地图或资源变更。构思新增可选存档字段向后兼容。未打开UE编辑器，未做本轮实际UI截图、UE异步流程或读档端到端验收。
- **上传状态**：待推送，完成后核对远端SHA。

## 2026-12-01-11：参考LS4终局资料结构与篇章分工

- 基线4af1763，本日10。参考用户提供LS4归档的EndGameAgent与endgame_user/system组织方式，不引入评分。修改ForestEpilogue.cpp：请求前将新旧冻结快照整理成ending_context、executed_history、final_snapshot；以各人物/区块最后有效记录确定快照，未知不补正常，历史与后来明确分开；人物篇写个体后来，森林篇写共同生活；完整三日与全员停止托付分别定调。
- 保留旧存档正文与源快照，未完成请求临时整理，不重写历史。第三夜后果仍独立，结局不反向改数值。Fawnia停止托付方向明确为不再请女巫调药，不等于停止职业或拒接客户。
- 验证：最终Mac UE5.8编译7.61秒通过。真实DS两组完整隔离测试：三日混合人物三篇通过模型复核，森林篇修订后仍因人物串联被拒；提前结束四篇通过模型复核。人工发现委托方向混淆，补充提示后定向测试正确保留送信工作与不再请女巫调药。模型通过不等于文学质量全部通过；最终定向补充未重复完整两组。无UE实机、未开编辑器、无密钥落盘。
- 工具与证据：Tools/Tests/run_epilogue_live.py同步资料结构；Docs/Tests/Epilogue_Structured_Live、Epilogue_Fawnia_Direction_2026-12-01.json保留实际输出。应用同路径源码合并重编译，待推送核对。

## 2026-12-01-10：后日谈创作空间、统一篇幅与Fawnia性别纠正

- 基线f9b6b7c，本日09。按用户确认，允许森林居民、魔法环境细节与结局后续发展，撤销泛称采集者硬拦截；仍守住物品归属、先前事实、结果因果与断线。人物/森林生成和复核同步调整，no_added_people兼容字段不再禁止普通居民。
- 三个人物篇统一250—400汉字（整篇合计），当前人物为主，不给其他人物独立小传填充篇幅；森林篇350—500。Fawnia按用户纠正统一为女性：ForestEpilogue.cpp与AlchemyPersonaProfiles.inl，不改变内部ID。此前将女性判错的测试评价撤回。
- 修改Tools/Tests/run_epilogue_live.py匹配新复核与创作边界；Epilogue_OpenWorld_Live、Epilogue_Literary_Final记录真实DS输出。最终三组隔离测试女性代词正确，人物篇较集中；文学质量仍有用台词刻意承载前事、结尾反复解释归属等问题，不声称全部通过。完整回归不是UE实机，已有存档不覆盖。
- 最终Mac编译通过8.40秒，未打开UE。应用同路径源码合并重编译。待推送并核对SHA。

## 2026-12-01-09：后日谈迭代约束及失败证据

- 基线698fad8，本日08。修改Source/demo3_UE58/ForestEpilogue.cpp：移除统一冷峻与流亡基调；明确归属、断线范围、不可新增人物和事件；森林篇正常可维持日常，不强制变化开头或女巫路线；修订与复核区别森林与人物篇，环境配置也作为事实来源。追加常见内部术语和泛称采集者拦截。
- 验证：Mac UE5.8最终编译通过7.72秒。四轮真实DeepSeek稀疏环境测试及两组完整人物/森林隔离测试；报告Epilogue_Repair_Round1至4、Epilogue_Repair_Full保留失败。最终本地拦截和森林专用追加复核尚未完整线上回归。未开编辑器、未改存档，不覆盖已保存结局。
- 未完成验收：仍发现泛称人物、具体感官性质的无据扩写、人物篇按日重述；模型放行不代表人工验收通过。现有失败继续拒绝或待重试，不能宣称后日谈已全部修好。无密钥进入证据。
- 应用：同路径合并并重新编译。待推送后核对远端。

## 2026-12-01-08：物品闲聊与交付去向提示词

- 基线：8742f3a，本日07。修改共享 AlchemyGameplaySubsystem.cpp 对话提示词；允许展示物品引出喜好、玩笑和已有经历，不强制讨论委托；加入具体自然的魔法风格与事实边界。
- 交付说明：女巫回自己的小屋合成台调配封瓶，不现场交原料或成品；委托人明天知道结果。明确说话人称、防止倒置身份，不把一份委托或药效等同换天，不预告新委托。
- 本次验证：Mac UE5.8源码编译；真实DeepSeek五轮草稿加新增生产规则的隔离测试，交付回复正确、未报数；Docs/Tests/Item_Delivery_DS_2026-12-01.json 保留最终输入说明与输出。不是完整UE运行时测试。仍存在任务知识被收窄成稳火、推测物品用途等问题，不声称全体验通过。未打开UE编辑器。
- 应用：同路径合并并重编译；无资产或存档迁移。上传状态待核对远端。

## 2026-12-01-07：森林整体后日谈独立提示词与环境资料

- **基线 / 前置**：`47c0599`、本日06。用户指出整体应写魔幻森林变成什么样，视角与语气必须区别于人物篇。
- **修改**：`Source/demo3_UE58/ForestEpilogue.cpp`新增独立ForestSystem（全景、森林环境与魔法日常），保留PersonaSystem；生成和修订按篇选择system。整体生成不再输入三个人物篇，人物篇仅在复核时用于矛盾核对。新增世界等级释义、区域可采比例、表现类型、真实采集对象与现有视觉参数资料；不将蘑菇产区写成可采火焰或风旋的新地貌。
- **工具 / 证据**：`Tools/Tests/run_epilogue_live.py`适配拆分；`Docs/Tests/Forest_Epilogue_SparseInput_2026-12-01.json`保留稀疏资料暴露的地貌幻觉，`Forest_Epilogue_Live_2026-12-01.json`保留补充资料后的两个真实输出与复核。
- **验证与限制**：最终Mac UE5.8编译链接通过（7.48秒）。真实DeepSeek输出已转向森林环境而非三个人物小传；仍有潮汐/地理/泛称采集者等无据细节，自动复核也过严拒绝普通小屋灯烟，未声称整体文学质量全部验收通过。非游戏存档端到端测试，未打开编辑器。新资料用于首次冻结的快照，不覆写已保存的旧篇章。
- **应用 / 上传**：合并源码重编译。待推送，完成后核对远端SHA。

## 2026-12-01-06：DeepSeek后日谈实测及重复文本拦截

- **基线 / 前置**：`141d5e6`、本日05。用户授权使用此前凭据进行真实DeepSeek验证；凭据只在进程内使用，不写报告或提交。
- **实测范围**：从生产源码读取生成与复核提示词，真实deepseek-chat接口；两组人工构造故事（三天混合结果、第一天全员断线），各生成三人物及整体篇。Python宿主调度，不是UE存档或回调执行。
- **发现 / 修改**：首轮模型放行了拼接重复与新增猎户交易。`Source/demo3_UE58/ForestEpilogue.cpp`加强不新增泛称人物、时间连续性、整体单一场景线索，复核由单approved改为五项布尔字段；整体与人物篇连续重复36字符时本地拒绝，并保留一次自动修订；收紧正文长度上限。完整Air工程Mac UE5.8编译链接通过（7.73秒）。
- **复测未完全通过**：一组整体篇在修订后仍被重复检查拦截；人工发现物件归属转移、泛称新人物、断线后请求边界等未被模型复核可靠识别。不能把模型全true当作质量验收通过。没有声称已解决所有问题。
- **证据 / 工具**：`Docs/Tests/Epilogue_Live_Initial_2026-12-01.json`、`Epilogue_Live_2026-12-01.json`保留输入、真实输出、调用耗时及复核/人工结果；`Tools/Tests/run_epilogue_live.py`复跑工具只从环境变量读凭据。合并Source后重新编译。没有开UE编辑器或修改玩家存档。
- **上传状态**：待推送；完成后核对远端SHA。

## 2026-12-01-05：读取每日故事并生成旅程后日谈

- **基线 / 前置**：`c9c7b0b`、本日04，按审核提示词方向接入故事编织。
- **新增**：`Source/demo3_UE58/ForestEpilogue.cpp`：冻结实际每日故事与权威结果（含第三天），独立结局边界，三个人物篇后生成整体篇，每篇复核与一次修订，保存与重试。
- **修改**：`ForestAlchemy.h/.cpp`新增后日谈存档字段及异步上下文/生命周期；`ForestAlchemyUI.cpp`整体在前、人物在后显示叙事正文，记录保留辅助入口；`ForestNPCDialogueSubsystem.h/.cpp`只读导出实际已披露人物事实，检查知识版本与指纹。
- **应用**：六份源码同路径合并重编译。沿用共享AI网关，不改九份委托/评分/每日后果/地图。不删存档；旧结束存档从空后日谈字段开始生成，已通过篇章保存后不重写。详见[接入说明](Docs/Epilogue_Integration_2026-12-01.md)。
- **本次验证**：完整Air工程UE5.8 Mac Development Editor编译链接通过；生产世界规则与对话知识回归通过。未开编辑器窗口，未进行真实DeepSeek、跨进程中断恢复或本轮UI截图验证。
- **上传状态**：待推送；完成后核对远端SHA。

## 2026-12-01-04：补充结局页面真实Slate预览

- **基线 / 前置**：`69d4b98`、本日03。用户要求查看界面截图。
- **修改 / 新增**：`ForestAlchemy.h`、`ForestAlchemyUI.cpp`增加仅编辑器可设置的隔离预览数据入口；`ForestNPCPortraitCapture.h/.cpp`及`Tools/Editor/preview_ending.py`离屏渲染真实结局Widget；`Docs/Ending_Preview_2026-12-01/`保存四页PNG。
- **验证**：Mac UE5.8源码编译链接通过；四页1280×800实际Slate离屏渲染成功并逐页检查。图片数据为明确构造的示例，非玩家存档；未读取或修改存档，未开编辑器窗口。没有新增AI文学尾声或森林画面。截图只证明当前页面显示，不代替完整游玩验收。
- **应用**：同路径合并源码、工具后编译，无资产或存档迁移。上传状态待推送，随后核对远端。

## 2026-12-01-03：独立结局汇总与四页尾声界面

- **基线 / 前置**：`4303225`、本日02。第三天逐单后果与旅程结局独立计算，不重评或覆盖每日收据。
- **新增**：`Source/demo3_UE58/ForestEndingPolicy.h`、`ForestEnding.h/.cpp`，汇总全部已发生日期，分类三位人物历程，断线优先且不被平均抵消，缺记录不冒充成功；`Tools/Tests/ForestEndingPolicyTests.cpp`及[接入说明](Docs/Ending_UI_2026-12-01.md)。
- **修改**：`ForestAlchemy.h`、`ForestAlchemyUI.cpp`，接入三个人物页及“森林与你”第四页，真实头像、逐日结果、全旅程森林变化回顾、前后翻页、可返回的历史详情及末页退出；沿用现有结束保存与恢复入口。
- **应用 / 验证**：同路径合并源码并重编译，无资产、配置或存档迁移。UE5.8 Mac Development Editor最终编译链接通过（7.20秒）；原生ASan/UBSan结局分类检查通过。未打开UE编辑器窗口，未做结局UI截图、实际三日游玩或打包验收。
- **范围**：本版显示既有权威事实与分类，不含新AI文学尾声、人物告别台词、森林终态截图；这些内容不能记成已开发。不得用当前地图替代独立结局计算。
- **上传状态**：待推送；推送后核对远端SHA并交付。

## 2026-12-01-02：小说家统一改名 Morganna，明确玩家才是女巫

- **基线 / 前置**：`46b28bb`，前批本日01。按用户要求替换游戏内旧名，移除该NPC的女巫身份。
- **修改显示 / 头像**：`Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp`、`ForestNPCInteraction.cpp`、`ForestAlchemyUI.cpp`、`ForestMinimap.cpp`统一对话、找人／展示／引路、合成台、小地图为Morganna；`ForestNPCPortraits.cpp`增加新名字映射并保留旧别名兼容；`ForestNPCPortraitCapture.cpp`用新名验证确认页。
- **修改提示词**：`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyPersonaProfiles.inl`修改小说家的姓名与日常身份；`AlchemyGameplaySubsystem.cpp`在共享对话连续性及世界推演身份中明确Morganna是小说家兼代笔人，玩家才是女巫，旧记忆不得恢复旧身份。保留九份委托、数值、三层人设和记忆接口。
- **兼容 / 应用**：内部forest_witch、novelist编号和Blueprint／模型资源路径保留，不重置存档、委托、熟悉度或记忆。同路径合并并编译，无新地图或资产。历史记录及旧截图保留当时名称，不作为当前版本预览；`Docs/NPC_Finder_Preview.html`、`Daily_Arcana_Brewing_Preview.html`更新名字。
- **本次验证**：完整Air工程UE5.8 Mac Development Editor编译链接通过（18.26秒）；现有人设策略与对话知识回归通过，九份数值及272条事实检查通过。运行源文件旧名残留仅为旧别名兼容及明确禁止旧身份的规则；Config JSON解码检查无旧名。未开UE编辑器窗口、未做本轮线上自由对话实测。
- **上传状态**：待推送，推送后核对远端SHA并在交付报告结果。

## 2026-12-01-01：补齐三位 NPC 的真实角色头像

- **基线 / 前置**：`751aaeb`，前批2026-11-30-02。按用户要求补齐头像；制作与核对均未打开编辑器窗口。
- **新增源码 / 工具**：`Source/demo3_UE58/ForestNPCPortraits.h/.cpp`（别名、图片与持久画刷）、`ForestNPCPortraitCapture.h/.cpp`（编辑器离屏拍摄和实际Slate预览）；`Tools/Editor/capture_npc_portraits.py`、`preview_npc_portraits.py`。
- **新增图片**：`Content/UI/Textures/NPCPortraits/Novelist.png`、`Blacksmith.png`、`Operator.png`，均为现有NPC Blueprint真实模型渲染，512×576；没有改地图、模型或材质资产。
- **修改**：`ForestNPCInteraction.h/.cpp`将选人、选物确认／展示和引路的头像占位接入真实图片并跟随目标切换；修正确认页纸张留白引起的栏宽挤压；`demo3_UE58.Build.cs`加入图片NonUFS清单和仅编辑器的SlateRHIRenderer依赖；`Docs/NPC_Finder_Preview.html`同步图片及目标切换。
- **记录 / 预览**：新增[应用与验证说明](Docs/NPC_Portraits_2026-12-01.md)、`Docs/Tests/NPC_Portraits_2026-12-01.json`及`Docs/NPC_Portraits_2026-12-01/`五张实际Slate截图。
- **应用 / 依赖**：同路径合并源码、PNG并重新编译；重新拍摄需要完整工程现有三个NPC Blueprint及模型，游戏显示使用提交的PNG，无配置迁移、地图替换或删除。
- **本次验证**：完整Air工程UE5.8 Mac Development Editor编译链接通过；三张头像、1100／620宽度的实际Slate选择页、三个角色的确认页完成视觉核对；别名与独立画刷、同步哈希检查通过。未进行全地图游玩及Windows打包加载验证。
- **上传状态**：待推送；推送后核对远端SHA，实际结果在交付消息中报告。

## 2026-11-30-02：区块状态接入树草枯萎、植被疏密和局部水面材质

- **基线 / 前置**：`72389f1`、本日01。用户要求补齐植被/水面，参考GitHub实际源码，并允许无界面资产处理与自有测试；没有打开编辑器窗口。
- **新增源码 / 工具**：`Source/demo3_UE58/ForestZoneEnvironment.h/.cpp`（动态材质绑定与还原）、`ForestEnvironmentValidation.h/.cpp`（隔离开发检查及选择性材质属性接线）；`Tools/Editor/`下install_zone_environment_materials.py、run_zone_environment_materials.py、check_zone_environment.py、check_zone_material_coverage.py、render_zone_environment_checks.py、run_zone_environment_checks.py。
- **修改源码 / 配置**：`ForestWorldZones.h/.cpp`生成世界坐标RGBA控制场；`ForestZoneVisuals.h/.cpp`、`Config/ForestZones.json`添加并校验四个表现字段；`demo3_UE58.Build.cs`补RenderCore/RHI及仅编辑器的MaterialEditor依赖。不改评分、资源保底、委托、人设或存档结构。
- **实际材质**：修改Dreamscape共享资源Foliage下M_Tree_GlobalWind_Master、M_Plants_Master、M_FoliageBillboard_Master；新增收录M_Grass_Master及Water下M_RiverMaster、M_Water_Base，共六个.uasset。只改变局部树叶/草/水面表现，保持原纹理、风动与相机淡化链；状态默认关闭。依赖完整Dreamscape原有函数/纹理，不含新地图模型。
- **还原 / 性能**：保护小屋和入口；不删除植被实例、不改碰撞/导航，只有无碰撞低植被启用整实例可见性筛选。恢复原材质且不覆盖其它系统的替换；Destroyed与EndPlay都支持幂等清理。重复状态不重建纹理，绑定查询避免对全部已绑定槽反复遍历。
- **应用与本次验证**：同路径合并源码、四个配置字段及六个主材质，重编译和重启；另有材质改动时核对接线后合并。Mac UE5.8编译链接通过；22项引擎内检查与51项真实Metal SM6离屏渲染检查全部通过；2353个地图依赖包审计确认六个主材质关联；四个用户存档校验值未变。保留一次无效棋盘格参考造成的失败及修复说明，不把初次失败记为通过。
- **文档 / 证据**：[接入与复跑说明](Docs/Zone_Environment_Integration_2026-11-30.md)、`Docs/Tests/Zone_Environment_Validation_2026-11-30.json`、`Docs/Tests/Zone_Environment_Render/`六张隔离GPU截图。没有把测试网格截图当作主地图画面；未做整图三日游玩、实际LOD/光照观感、Windows或打包验收。
- **上传状态**：本批整理后提交推送，随后核对远端SHA。

## 2026-11-30-01：地表损坏按范围扩张并增加表面凹凸与粗糙度

- **基线 / 前置**：`20e145f`、2026-11-24-02；延续用户要求的普通/严重损坏可区分，先核对GitHub源码和Epic贴花资料再实施。main与上游一致，无未知内容改动；完整工程差异仅换行格式。
- **修改**：`Source/demo3_UE58/ForestGroundPattern.h`、`ForestWorldZones.cpp`、`ForestZoneVisuals.h/.cpp`；`Config/ForestZones.json`给十二个分档预设配置GroundDamageSeverity；`Tools/Tests/ForestGroundPatternTests.cpp`增加分档覆盖、边界和法线检查。新增[说明与参考](Docs/World_Ground_Severity_2026-11-30.md)。
- **行为**：同一世界坐标斑块随等级扩张，三级统一透明度；颜色/ARMO以同一遮罩裁剪，并生成一张表面法线纹理。只改外观，不改变评分、资源保底、任务/人物或原地图资产，不进行真实地形位移。normal恢复沿用现有销毁路径。
- **应用 / 依赖**：同路径合并源码和配置字段并重编译；沿用Witch_House贴花主材质，无新插件/uasset/umap。保留本地其它配置；历史存档外观键重新投影时使用新参数，不追溯重评。
- **本次验证**：完整Air工程UE5.8 Mac Development Editor编译链接通过（81.15秒）；原生地表检查与世界规则回归通过，差异检查通过。参考来源/迁移边界详见说明。本次没有打开UE编辑器，未验收真实地图渲染、接收材质法线通道、植被变化或Windows/打包效果，不能以编译和遮罩统计宣称视觉验收完成。
- **上传状态**：待推送；本批提交推送后核对远端SHA。

## 2026-11-24-02：按本次失败生成面向玩家的终止通知

- **基线 / 前置**：`b25fe35`、前批01。用户要求终止通知也按本次失败生成，简要解释如何搞砸。
- **新增**：`Source/demo3_UE58/ForestTerminationNotice.h/.cpp`，生成与事实复核专用提示词；`Docs/Tests/Termination_Notice_Live_2026-11-24.json`为共享DeepSeek接口实测记录，不含密钥。
- **修改**：`ForestAlchemy.h/.cpp`增加收据PlayerNotice及回退标记；仅断线收据在原推演后生成独立第二人称短通知，再复核原因、面向玩家、事实一致和不再委托四项。`ForestWorldOutcome.h/.cpp`、`ForestAlchemyUI.cpp`优先显示该收据的生成通知，保留固定标题和确定的区块数值；`Tools/Tests/run_player_notice_checks.py`增加生成通知显示覆盖检查。
- **失败与恢复**：沿用原45秒结算总超时，生成/复核失败回退带具体任务事实的本地通知；不再次扣料、不改变评分或断线状态。通知保存后重开不重生成；推演已保存但通知中断时，重新打开待结算可继续生成。历史已归档收据不自动重新生成。
- **应用 / 验证**：同路径合并并重新编译，无新地图/美术资产/配置依赖。格式化原生便携检查与原世界策略检查通过。两组DeepSeek通知生成并经同模型复核通过，分别解释无热量且多风、药剂不可用；这是提示词与冻结数据的宿主测试，不是UE窗口或真实SaveGame执行，且同模型复核不构成全部自由输出保证。本轮未打开UE编辑器。
- **上传状态**：待推送；最终UE5.8 Mac Development Editor编译链接通过（153.07秒），推送前核对差异，推送后核对远端SHA。

## 2026-11-24-01：委托终止改为面向玩家的明确后果提示

- **基线 / 前置**：`8ce6d1b`、前批2026-11-23-02。用户指出“委托终止”区域应告诉玩家搞砸导致此人不再委托，不能写成描述NPC的小说段落。
- **修改**：`Source/demo3_UE58/ForestWorldOutcome.cpp`、`ForestAlchemyUI.cpp`。结果提示标题改“对方不再委托你”；按角色名明确告知失败、无后续委托、仍能寻找/交谈/展示，另段显示区块后果。固定提示不调用AI；AI推演正文保持独立。
- **新增验证**：`Tools/Tests/run_player_notice_checks.py`执行实际Summary函数（便携字符串适配），检查三人物、非断线、最终夜、旧收据与资源比例。该检查和世界结果策略回归均通过；完整Air工程UE5.8 Mac Development Editor源码编译链接成功。网页布局核对通过，不是UE/PIE实测；未重新声称已验证所有NPC自由对话。
- **应用**：同路径合并源码并重编译，无新资产或地图依赖。前轮误用历史地块失活截图的本地预览已撤下，不能把旧单区截图当作当前三档外观验收。
- **上传状态**：待推送；推送后核对远端SHA。

## 2026-11-23-02：恢复结算推演的原文学笔调

- **基线 / 前置**：`6d5c918`、前批01。用户指出结算示例与生成约束变成说明书语气。本批恢复原提示词的冷峻奇幻流亡叙述者、近代工矿与神秘流亡文学笔调，明确以材料变化、人物处置和现场细节推进两段情节。
- **修改**：`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp`、`Source/demo3_UE58/ForestAlchemy.cpp`。世界后果资料只约束已经确定的成败与断线事实，不能直接照抄成工作报告；保持任务现场范围、过去只暗示、不可用药剂不虚构使用事故、评分与世界规则不由AI改写。
- **应用**：同路径合并并编译；只影响新封瓶生成，历史收据文字不重写。前轮网页两段为人工示例，不是DeepSeek实测输出，不用于证明本批文风。
- **验证**：完整Air工程UE5.8 Mac Development Editor源码编译链接通过；差异检查通过。未开UE/PIE，未进行本轮DeepSeek生成复测，不能把提示词约束当作输出保证。
- **上传状态**：待推送；推送后核对远端。前批`6d5c918`已核对远端。

## 2026-11-23-01：合成结果驱动次日区块、最坏断线与跨日任务记忆

- **基线 / 前置**：`39f2a7d`，前批2026-11-20-02；按已确认五档、状态转移、角色断线和全部结果进入次日人设实施。
- **新增**：`Config/ForestWorldRules.json`、`Source/demo3_UE58/ForestOutcomePolicy.h`、`ForestWorldOutcome.h/.cpp`、`Tools/Tests/run_world_outcome_checks.py`、[接入说明](Docs/World_Outcome_Integration_2026-11-23.md)。
- **修改**：`Config/ForestZones.json`；游戏源码 `ForestAlchemy.h/.cpp`、`ForestAlchemyUI.cpp`、`ForestNPCDialogueSubsystem.h/.cpp`、`ForestRoadAIController.h/.cpp`、`ForestNPCInteraction.cpp`、`ForestHarvestMagic.cpp`、`demo3_UE58.Build.cs`；DialogueMemoryTable插件内 `Public/DailyMushroomSubsystem.h`、`AlchemyCampaignPolicy.h`、`Private/DailyMushroomSubsystem.cpp`、`AlchemyGameplaySubsystem.cpp`、`AlchemyDialogueKnowledge.cpp`。
- **行为**：收据保存确定的任务结果和区块变化；角色对应A/B区按表更新，保护入口保底；最差档次日不再发任务、仍可交谈指责；所有历史结果进入生成/复核，保留原记忆接口。任务数量、结算页数、全断线提前结局和恢复路径同步调整。旧收据不追溯处罚。
- **应用**：按原路径合并源码、配置并重编译；新增规则JSON有NonUFS打包声明。保留原地图/二进制资产、九份审核委托和图鉴，完整参数与迁移边界见接入说明。
- **验证**：完整Air工程UE5.8 Mac Development Editor编译链接成功；生产评分/日历便携回归与20条转移/九份分支/十二个预设检查通过；原NPC知识回归通过。未打开UE/PIE，未做引擎存档、地图跨日、UI或DeepSeek线上复测。
- **上传状态**：待上传；提交推送后核对远端SHA。

## 2026-11-20-02：日运图鉴右页接入并排布局

- **基线 / 前置**：`2f202c0`，前批 2026-11-20-01。
- **修改文件**：`Source/demo3_UE58/ForestElementCodex.cpp`；选中牌的完整牌面与牌名、持有信息、说明书原版用法并排；示例、恶魔反向效果和放置提醒位于下方，右页整体可滚动。窄屏缩小牌面并保留完整文案。
- **新增参考**：`Docs/Major_Codex_Layout_Proposal.html`，对应本批已审阅网页布局。它是浏览器示意，不是 UE 截图。
- **应用 / 依赖**：按原路径合并源码并重新编译，沿用现有牌图、纸张与说明书配置；不含新增地图或二进制资产。
- **验证**：完整 Air 工程 UE5.8 Mac Development Editor 编译链接成功；差异格式检查通过。未打开 UE/PIE，实际游戏内排布与小窗口显示未实测。
- **上传状态**：本批待上传；前批 `2f202c0` 已核对远端。本批推送后核对远端 SHA。

## 2026-11-20-01：日运背包功效文字居中

- **基线与前置**：基于 `faaaec6`，前批 2026-11-11-03。
- **修改**：`Source/demo3_UE58/ForestHarvestMagic.cpp`；背包选中日运的功效栏垂直居中，标题与说明居中，长文保留滚动。
- **应用与验证**：合并至完整 Air 工程并编译；UE5.8 Mac Development Editor 编译链接通过。未在 UE/PIE 实测排版。沿用已有纸张、牌图和说明书配置，无新增资源。
- **上传状态**：待推送，推送后核对远端。

## 2026-11-11-03：日运牌图鉴与独立委托手札

- **目标 / 基线 / 前置**：基于 `f5aa4b8`、前批 02。魔法书作为说明书展示全部 22 张日运牌；未遇见的牌压暗且隐藏牌名、规则，遇见后永久解锁。已接委托移出魔法书，作为 K 键独立手札。背包选牌说明使用原说明书四段完整文案。
- **修改文件**：`Source/demo3_UE58/ForestAlchemy.h/.cpp`、`ForestElementCodex.h/.cpp`、`ForestHarvestMagic.cpp`、`Config/ForestMajorGuide.json`。新增存档字段 `DiscoveredMajorIds`；抽牌时落表，旧存档从现持牌与历史合成记录恢复可识别的牌。日运牌当日失效规则不变。
- **应用 / 依赖**：按原相对路径合并至匹配完整 Air 工程，重新编译。沿用现有 22 张牌图、说明书 JSON、纸张样式和存档槽；不含地图或新增二进制资源。
- **验证**：完整工程 UE5.8 Mac Development Editor 源码编译链接成功；JSON 解析和 `git diff --check` 通过。未打开 UE/PIE，实际 Slate 排版、K 键与旧存档迁移仍需游戏内检查。旧存档中曾抽到但未使用、隔天失效的牌没有历史记录，无法追溯解锁。
- **上传状态**：首批功能提交 `de9a115` 已推送并核对远端；本次刷新修正随补充提交上传。

## 2026-11-11-02：背包内容对齐纸张底图；整理大牌说明书审核稿

- **目标 / 基线 / 前置**：基于 `dfb6263`、前批 01。背包纸张底图会固定预留右侧花饰空间，旧界面按普通左右留白排版，造成内容偏移和底部控件贴边。本批增大纸张画布，使用对称安全边距，并缩小内部二次留白，让三张牌和底部操作都落在纸张中央安全区。
- **修改源码**：`Source/demo3_UE58/ForestHarvestMagic.cpp`；不改牌图、抽取、运算、存档或说明书原文。
- **修改预览 / 新增文档**：[交互布局预览](Docs/Daily_Inventory_Card_Throne_Preview_2026-11-11.html)与[对齐后截图](Docs/Daily_Inventory_Card_Throne_Preview_Aligned_2026-11-11.jpg)；[22 张大牌说明书现行文案审核稿](Docs/Major_Arcana_Guide_Copy_Review_2026-11-11.md)逐字整理当前 JSON 的总引导、怎么使用、恶魔反向和放置提醒。示例结果由游戏运行时运算，审核稿列配置中的投放顺序。
- **应用 / 验证**：在匹配完整 Air 工程按原路径合并源码并重新编译。UE5.8 Mac Development Editor 源码编译链接成功；浏览器布局预览核对底图安全区与完整牌面。预览非 UE 实机截图，尚未在 PIE 中检查实际 Slate 像素位置；审核稿只供查看，未接入新文案。
- **上传状态**：待上传；推送后核对远端 SHA。

## 2026-11-11-01：日运背包改为三张牌陈列与居中牌面

- **目标 / 基线 / 前置**：基于 `ae9a066`、前批 2026-11-10-06。三张日运牌在左侧放大陈列，原右侧“今晚合成时”说明移到左侧底部；选中牌在右侧中央，左边只显示短功效、额度与槽位，右边显示牌名和一条对应牌义的氛围短句。沿用点牌面放大与 Esc/B 返回。
- **修改源码**：`Source/demo3_UE58/ForestHarvestMagic.cpp`、`Source/demo3_UE58/ForestHarvestMagic.h`。22 张大牌各有一条固定短句，短功效沿用现有大牌定义的 `ShortExpression`；不改变日运抽取、牌义运算、魔法书详细用法和存档。
- **新增预览**：[交互布局](Docs/Daily_Inventory_Card_Throne_Preview_2026-11-11.html)、[布局截图](Docs/Daily_Inventory_Card_Throne_Preview_2026-11-11.jpg)。预览使用工程现有 PNG 和示例三张牌，属于布局预览，不是 UE 实机截图。
- **应用 / 依赖**：在匹配完整 Air 工程按原路径合并两个源码文件并重新编译；沿用已有牌图与纸张资源，无地图、配置或存档迁移。
- **本次验证**：完整工程 UE5.8 Mac Development Editor 源码编译链接成功；浏览器预览核对三张完整牌面、左下说明、居中选中牌与两侧文字。未在 UE/PIE 中运行验收；实际小窗口缩放、卡牌点选和 Slate 视觉效果仍需实机检查。
- **上传状态**：待上传；推送后核对远端 SHA。

## 2026-11-10-06：放大背包日运牌并提供整张牌面查看

- **目标 / 基线 / 前置**：基于 `e23825b`、前批 05。日运栏原先列表牌图仅 40×144、选中牌仅 100×360，难以看清真实牌图。本批把三张列表牌改为以牌图为主的纵向布局（75×270），详情中选中牌改为完整展示（136×490），说明文字在旁边独立滚动；点牌面可进入遮罩式放大视图，Esc/B 先退出放大视图再关闭背包。背包外框扩大后继续由 `SScaleBox` 随窗口向下缩放。
- **修改源码**：`Source/demo3_UE58/ForestHarvestMagic.cpp`、`Source/demo3_UE58/ForestHarvestMagic.h`。不改日运抽取、牌图映射、背包存档、合成运算和其他界面。
- **新增预览**：[背包交互预览](Docs/Daily_Inventory_Card_Preview_2026-11-10.html)、[常规状态截图](Docs/Daily_Inventory_Card_Preview_2026-11-10.jpg)、[放大状态截图](Docs/Daily_Inventory_Card_Zoom_Preview_2026-11-10.jpg)。预览直接引用本仓库已有牌图和纸张 PNG，使用示例牌与示例数量；属于布局预览，不是 UE 实机截图。
- **应用 / 依赖**：在匹配的完整 Air 工程按原相对路径合并两个源码文件并重新编译。沿用前批 22 张大牌 PNG、纸张主题与日运数据；无需地图、配置、插件或存档迁移。
- **本次验证**：完整工程 UE5.8 Mac Development Editor 源码编译链接成功；浏览器预览核对三张牌、选中牌完整显示及点按放大/返回。未在 UE/PIE 中实测，实际 Slate 排布、小窗口缩放与按钮操作仍需游戏内验收。
- **上传状态**：待上传；本批功能文件与记录同次提交，推送后核对远端 SHA。

## 2026-11-10-05：三份委托同日封瓶，破晓逐页结算；统一背包日运称呼

- **目标 / 基线 / 前置**：基于 `c47c067`、前批 04。当天三份委托在同一合成台分别封瓶；前两份只显示封存进度，第三份完成后才展示可翻页的三份结算。看完第三页后才换天或进入第三日结局。每页只呈现对应委托的数值、揭示和推演。
- **修改源码**：`Source/demo3_UE58/ForestAlchemy.cpp`（保留三份齐备的换天门槛、封存状态提示、恢复中断的推演请求，并禁止关闭结算界面跳过翻页）；`Source/demo3_UE58/ForestAlchemy.h`、`ForestAlchemyUI.cpp`（新增三页状态与导航）；`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp`（将每份推演限制在本委托，允许延续到破晓但不能单份触发换天）；`Source/demo3_UE58/ForestHarvestMagic.cpp`（背包大牌栏目与详情统一称为“今日日运／日运牌”，仍使用当天牌 ID 对应的真实牌图）。
- **应用 / 依赖**：将上述五个源码文件按相同相对路径合并到匹配的完整 Air 工程并重新编译。沿用既有 22 张 `Content/UI/Textures/MajorArcana/*.png`、牌图映射、日运存档、九份已审委托与 DeepSeek 配置；本批不重传地图、图片或密钥，旧收据的推演文字不回写。
- **本次验证**：完整工程 UE5.8 Mac Development Editor 源码编译链接成功；静态核对三份委托门槛、分页顺序、图片 ID 映射及 22 张 PNG 文件存在。未打开 UE/PIE；实际背包显示、三页点击流程、打包后的图片加载和线上推演文本尚未运行验收。
- **上传状态**：本批与功能文件同次提交；推送后核对远端 SHA。

## 2026-11-10-04：核对结算推演提示词上传

- **基线 / 文件 / 类型**：基于功能提交 `a84042a2734579025743cfb6934e4581c244d744`、前批 03；仅修改 `CHANGELOG.md` 补记远端核对，不改游戏源码或提示词。
- **本次验证**：`git ls-remote origin refs/heads/main` 返回功能提交完整 SHA，与本地功能提交一致；编译与 DeepSeek 抽样结果沿用前批，不将上传核对当作 UE 运行验收。
- **应用 / 限制 / 上传**：沿用批次 03 的两个源码文件和说明文档。本条记录提交推送后再次核对最终远端 SHA。

## 2026-11-10-03：结算世界推演按当前身份和委托现场收束

- **目标 / 基线 / 前置**：基于 `b0ad1d9`、前批 02；按用户要求明确三人的现在与过去身份，现在身份和当前委托主导叙事，过去只能含蓄暗示。修复线上样本中把铁匠拆成两人、凭空引入哨卡与重回合成台的问题。
- **修改源码**：`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp` 增加人物身份、已审核结算揭示与任务现场边界，删除通用哨卡/村落连锁反应及与第三夜冲突的次日破晓/Markdown要求；`Source/demo3_UE58/ForestAlchemy.cpp` 不再另行注入完整人物秘密，收紧实际元素含义和交付后流程。
- **新增文档**：[结算推演身份与情境约束](Docs/World_Consequence_Identity_Scope_2026-11-10.md)；本记录新增批次。
- **应用 / 依赖**：在匹配完整 Air 工程按相同相对路径合并两个源码文件并重新编译。沿用已审核 `ForestCommissionKnowledge.json`、原评分与 DeepSeek 运行接口；无地图、二进制资产、配置、存档迁移或新密钥依赖。已经保存的旧收据提示词与文本不回写。
- **本次验证**：完整工程 UE5.8 Mac Development Editor 离线编译链接通过；四组与当前提示词同结构的 DeepSeek 复测经人工核对，均在当前人物与委托现场内。详细范围见文档。未启动 UE/PIE，实际界面和全部评级/九委托未实测；模型自由生成仍无语义越界复核。
- **上传状态**：功能提交 `a84042a2734579025743cfb6934e4581c244d744` 已推送 `origin/main`，远端 SHA 核对一致；由批次 04 补记。

## 2026-11-10-02：核对结算页文案修订上传

- **基线 / 文件 / 类型**：基于功能提交 `0c0cc8002df5e077db266f519e36a300e2e81236`、前批 01；仅修改 `CHANGELOG.md` 补记远端核对，不改游戏源码或文案。
- **本次验证**：`git ls-remote origin refs/heads/main` 返回功能提交完整 SHA，与当时本地 HEAD 一致；编译结果沿用前批，不将上传核对当成 UE 运行验收。
- **应用 / 限制 / 上传**：沿用批次 01 的源码与文档，未打开 UE/PIE。本条文档提交推送后再次核对最终远端 SHA。

## 2026-11-10-01：按审核稿精简合成结算固定文字

- **目标 / 基线 / 前置**：基于 `8e363e3`、前批 2026-11-09-06；按用户审核的逐项对照，让结算左栏只说明系统判定、需要值、实际值与差额，把具体结果留给右侧 AI 推演。九份委托目标与揭示、评分、合成前保密和三日流程不变。
- **修改源码**：`Source/demo3_UE58/ForestAlchemyUI.cpp`（修改）；将标题改为“本次合成”“需要的效果 / 做出的效果”“这份委托为什么需要这些效果”，删除按判定类型硬写的解释句及各元素套话；元素行显示“需要 N｜做出 N｜少/多 N 点”或“正好”。
- **修改文档**：`Docs/Brew_Result_Readable_2026-11-09.md`（补充本批修订说明）；本记录（新增批次）。
- **应用 / 依赖**：在匹配的完整 Air 工程按相同相对路径合并此源码并重新编译。沿用现有委托配置、评分和推演接口；无新地图、资产、配置、存档或密钥依赖。
- **本次验证**：完整工程 UE5.8 Mac Development Editor 模块离线编译链接成功；结算文字、完整工程与增量文件一致性、Git 差异及凭据检查通过。未打开 UE/PIE；实际画面、极窄窗口换行及推演效果未实测。
- **上传状态**：功能提交 `0c0cc8002df5e077db266f519e36a300e2e81236` 已推送 `origin/main`，远端 SHA 核对一致；由批次 02 补记。

## 2026-11-09-06：核对结算页更新上传

- **基线 / 文件 / 类型**：基于功能提交 `a41cb15973b0c6908c4b04b447d4384863543973`、前批 05；仅修改 `CHANGELOG.md` 补记远端核对，不改游戏源码、文案、配置或资源。
- **本次验证**：`git ls-remote origin refs/heads/main` 返回该功能提交完整 SHA，与本地 HEAD 一致；核对前工作区干净。编译结果沿用前批，不将上传核对当成 UE 运行验收。
- **应用 / 限制 / 上传**：沿用批次 05 的两个源码文件及[说明](Docs/Brew_Result_Readable_2026-11-09.md)。本条文档提交推送后再次核对最终远端 SHA。

## 2026-11-09-05：结算页按元素解释标准、成品与偏离

- **目标 / 基线 / 前置**：基于 `ca8c9ef`、前批 04；让玩家封瓶后先看懂委托需要的效果、实际做出的效果及三种元素各差多少。九份已审委托及其结算揭示、评分公式、合成前保密、推演请求和换天规则不变。
- **修改源码**：`Source/demo3_UE58/ForestAlchemy.h` 为结算页增加当前收据的详情展开状态；`Source/demo3_UE58/ForestAlchemyUI.cpp` 将结果改为判定说明、火/风/水逐项对照及已审底稿解释，原始指标移入默认收起的“判定详情”，宽屏说明列加宽。
- **新增文档**：[结算页可读性说明](Docs/Brew_Result_Readable_2026-11-09.md)；本记录同步更新。
- **应用 / 依赖**：在匹配的完整 Air 工程按相同相对路径合并两个源码文件并重新编译。沿用现有 `ForestCommissionKnowledge.json`、纸张主题、合成收据和推演接口；无地图、资产、配置、存档迁移或新密钥依赖。旧收据与当前目标不符时不显示新底稿。
- **本次验证**：完整工程 Mac UE5.8 Editor 模块编译链接通过；结算文案与数值分支静态核对，Git 差异检查通过。未打开 UE/PIE，实际画面、滚动、窗口缩放、跨进程旧存档与 Windows/打包尚未验收。
- **上传状态**：功能提交 `a41cb15973b0c6908c4b04b447d4384863543973` 已推送 `origin/main`，远端 SHA 核对一致；由批次 06 补记。

## 2026-11-09-04：核对日运引导文案上传

- **基线 / 文件 / 类型**：基于功能提交 `640cb89457ac153b8c27d75373dcd562fb0714c4`、前批 03；只修改 `CHANGELOG.md` 补记远端核对，不修改游戏源码、配置、图像或依赖。
- **本次验证**：功能提交推送后，`git ls-remote origin refs/heads/main` 返回 `640cb89457ac153b8c27d75373dcd562fb0714c4`，与本地一致；工作区在本次文档修改前干净。编译与44项运算、22书页检查沿用批次 03，不冒充实际 UE 运行。
- **应用 / 限制 / 上传**：沿用批次 03 的应用步骤与未运行 UE/PIE 的限制。本条文档提交推送后再核对最终远端 SHA。

## 2026-11-09-03：解释日运与炼药关系，重写首次抽牌引导

- **目标 / 基线 / 前置**：基于 `667c9d95c49b07120565d04370b5ac2c9b79b12a`、前批 02；让第一次玩的玩家先知道「日运」来自小屋药瓶、是当天可用的调药手法，再看单牌作用、抽取限制和夜间用法。不改既有牌图、22张运算、三日流程、委托、背包存档或地图。
- **修改配置 / 源码**：`Config/ForestMajorGuide.json` 的 introduction/notes；`Source/demo3_UE58/ForestAlchemy.cpp`、`ForestMajorDrawWidget.cpp`、`ForestAlchemyUI.cpp`、`ForestElementCodex.cpp`、`ForestHarvestMagic.cpp`。晨起、靠近、抽牌弹窗、背包空栏、魔法书和合成指引按实际流程说明；每天首张抽牌弹窗把日运定义放在牌图之前。抽中牌的效果解释复用魔法书 `howToUse`，读取失败回退既有定义说明。
- **文档 / 应用**：修改[大牌接入说明](Docs/Major_Arcana_Draw_Integration_2026-11-09.md)与本记录。按相同相对路径合并这六个配置/源码文件并重新编译；增量仓库保留 `ForestHarvestMagic.cpp` 既有 HUD 布局差异，仅同步本批文案。无新资源、地图、插件依赖、存档迁移或密钥。
- **本次验证**：完整 Air 工程 UE 5.8 Mac arm64 编辑器模块源码编译链接通过；生产大牌图鉴的 44 个运算示例与 22 份书页校验通过；JSON 可解析、完整工程与增量文本同步、Git 差异和凭据检查通过。未打开 UE/PIE；实际画面中的文字换行、可读性和输入操作尚未实测。
- **上传状态**：功能提交 `640cb89457ac153b8c27d75373dcd562fb0714c4` 已推送 `origin/main`，远端 SHA 核对一致；由批次 04 补记。

## 2026-11-09-02：核对今日大牌牌图功能上传

- **基线 / 文件 / 类型**：基于功能提交 `c6c70898c1b8aa3e6d6dd83d3e5a87214493487f`、前批 01；仅修改 `CHANGELOG.md`，补记功能提交的远端核对结果。没有新增或修改游戏源码、配置、图片及依赖。
- **本次验证**：`git push origin main` 成功，随后 `git ls-remote origin refs/heads/main` 返回 `c6c70898c1b8aa3e6d6dd83d3e5a87214493487f`，与功能提交一致；核对前工作区干净。源码编译与图片一致性沿用批次 01 记录，不重新声称引擎运行验证。
- **应用 / 限制 / 上传**：应用步骤和未运行 UE/PIE、未做真实画面与打包测试等边界沿用批次 01。本条文档提交后再次核对远端 SHA；最终文档提交号在交付时报告。

## 2026-11-09-01：抽牌和已存日运显示大牌图，限制每日三张

- **目标 / 基线 / 前置**：基于 `864d82f41e3e87557bedc79912586f06a8d86557`、前批 2026-11-08-04；把前批 22 张牌图接入当日抽取、存档后的背包与魔法书，以及合成台。本批不改大牌种类/计算、九份委托、NPC、地图或评分。
- **新增资源 / 源码**：`Content/UI/Textures/MajorArcana/Major_*.png` 共 22 张；`Source/demo3_UE58/ForestMajorArt.h/.cpp`、`ForestMajorDrawWidget.h/.cpp`。图片来自前批 `ArtSource/ThothMajorArcana/Cards/`，CardId 对照既有清单。
- **修改配置 / 源码**：`Config/DefaultForestAlchemy.ini`；`Source/demo3_UE58/ForestAlchemy.h/.cpp`、`ForestAlchemyUI.cpp`、`ForestElementCodex.cpp`、`ForestHarvestMagic.cpp`、`demo3_UE58.Build.cs`。每日最多抽 3 张、只认已绑定的工作台瓶、当日不重复、使用不补次数、换天失效；抽牌保存成功后弹牌图，B/J/合成台显示已持有牌图。构建规则分发运行时 PNG。
- **文档**：新增[接入说明](Docs/Major_Arcana_Draw_Integration_2026-11-09.md)；修改 `ArtSource/ThothMajorArcana/README.md`、根 `README.md` 与本记录。前批“只备切图、尚未接游戏”的状态为当时记录，当前接入方式以本批为准。
- **应用 / 依赖**：在匹配的完整 Air 工程按相同相对路径合并上述 Content/、Source/ 与配置，重新编译重启。牌图是文件图片，不是 `.uasset`；需要与 Build.cs 的 NonUFS 分发设置一起保留。增量仓库既有 `ForestHarvestMagic.cpp` HUD 布局差异已保留，只合入本批牌图部分；未带地图、第三方素材、存档、缓存、编译产物或凭据。
- **本次验证**：完整 Air 工程 UE 5.8 Mac arm64 编辑器模块源码编译链接通过；22/22 PNG 与源切图的字节、哈希、尺寸和 CardId 映射核对通过；Git 差异检查与秘密文本扫描通过。未打开 UE/PIE；真实画面、抽牌交互、存档重启、窗口自适应、Windows 和打包分发尚未实测。
- **上传状态**：功能提交 `c6c70898c1b8aa3e6d6dd83d3e5a87214493487f` 已推送 `origin/main`，远端 SHA 核对一致；由批次 02 补记。

## 2026-11-08-04：核对大牌 PNG 资源上传

- **基线 / 文件 / 类型**：基于资源提交a04d2c3e7728460adc820e7190dfa4e7e12f474b、前批03；只修改CHANGELOG.md补记远端状态，无牌图、映射、引擎资源或应用方式变化。
- **本次验证**：`git ls-remote origin refs/heads/main`返回a04d2c3e7728460adc820e7190dfa4e7e12f474b，与本地资源提交一致；工作区干净。切图与ID检查沿用前批证据，不重新计数。
- **限制 / 上传**：UE导入和游戏内显示仍未验证。本条文档提交推送后再核对最终远端SHA。

## 2026-11-08-03：切分 22 张透特风格大牌图，准备 UE 导入

- **目的 / 基线 / 前置**：基于main 1801abf8ac43dbacaf0ddd498c4710bfb1fd0b06、前批02；将用户最新下载的1536×1024双排拼版切成22张独立大牌图，按现有`MakeMajorCards()`的0、I至XXI排序，供后续绑定游戏大牌。
- **新增资源**：`ArtSource/ThothMajorArcana/Source/森林科技塔罗牌阵列.png`原图；`ArtSource/ThothMajorArcana/Cards/Major_*.png`共22张RGB PNG，每张142×512；`ArtSource/ThothMajorArcana/Preview/contact_sheet.png`核对图；`ArtSource/ThothMajorArcana/major_arcana_manifest.json`编号、名称、来源裁切坐标与SHA-256；`ArtSource/ThothMajorArcana/split_cards.py`可复现切图脚本、`ArtSource/ThothMajorArcana/README.md`导入说明。修改根`README.md`解释ArtSource。
- **应用 / 依赖**：在完整Air工程按相同相对路径保留资源；后续将`Cards/`下22张导入UE的`/Game/Forest/MajorArcana/`，建议用于UI纹理组并关闭mipmap，再依清单`game_id`接入大牌显示映射。只含PNG导入源，不含`.uasset`、UI绑定或关卡变化；复现脚本依赖Pillow。
- **本次验证**：逐张人工核对接触图，牌框、编号和牌名完整；脚本检查22个唯一游戏ID与当前源码顺序一致、所有切图142×512、图像区像素与原图逐字节一致、清单哈希一致。未打开UE或验证导入/游戏画面；源图单张有效宽度约136像素，放大全屏可能模糊。
- **上传状态**：资源提交a04d2c3e7728460adc820e7190dfa4e7e12f474b已推送origin/main并核对远端SHA一致；由批次04补记。

## 2026-11-08-02：核对轻量记忆接入上传结果

- **基线 / 文件 / 类型**：基于功能提交95e71ffe4f84079bceb4d4dd0bc9fff2ef7fe89a、前批01，仅修改CHANGELOG.md补记上传核对；无源码、配置、资源或应用步骤变化。
- **本次验证**：功能提交推送成功；git ls-remote origin refs/heads/main返回95e71ffe4f84079bceb4d4dd0bc9fff2ef7fe89a，与本地一致，功能提交后工作区干净。文档差异检查通过。编译、29项解析/合并、保存事务、18轮记忆、12项语义与3项末句约定沿用前批证据，不重复计数。
- **限制 / 上传**：未开UE/PIE，真实SaveGame迁移、窗口与跨进程重启等边界不变；小样本开销对比不当作普遍节省保证。本条随文档提交推送，最终文档SHA在交付时核对。

## 2026-11-08-01：有限小表记忆接入对话分析与回复复核

- **目的 / 基线 / 前置**：基于main 5bc2016b35745d76814ac3776f7d8c6c5929defe、前批2026-11-07-06，执行用户批准的轻量方案。人设、九委托、图鉴、数值、评分、三日流程、地图/采集/UI不改。
- **新增插件源码**：Plugins/DialogueMemoryTable/Source/DialogueMemoryTable下Public/DialogueCompactMemoryPolicy.h、DialogueCompactMemory.h与Private/DialogueCompactMemory.cpp。修改同插件Public/DialogueMemoryTypes.h、DialogueMemoryTableSubsystem.h、AlchemyDialogueTurn.h、AlchemyDialogueReplyGate.h、DialogueAIServiceSubsystem.h及Private/DialogueMemoryTableSubsystem.cpp、AlchemyDialogueReplyGate.cpp、DialogueAIServiceSubsystem.cpp。
- **游戏源码**：修改Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp；原文属性Transient，仅留内存窗口；复用分析选取/玩家候选与复核最后一句事项/摘要，取消独立结束总结，保留受限委托提出证据和外部白名单接口。
- **新增测试**：Tools/Tests/compact_memory_bridge.py、run_compact_memory_tests.py、compact_memory_transaction_tests.py、run_compact_memory_live.py、run_compact_memory_cost_checks.py。修改同目录dialogue_policy_bridge.py、run_dialogue_cancellation_tests.py、run_semantic_action_tests.py以跟随新返回字段并测附加记忆规则。
- **文档 / 证据**：新增[实施记录](Docs/NPC_Compact_Memory_2026-11-08.md)、批准方案Docs/NPC_Compact_Memory_Plan_2026-11-08.md；新增Docs/Tests/Compact_Memory_{Native,Live,Cost,Actions,SourceSync}_2026-11-08.json；修改README.md与本记录。
- **验证**：最终UE5.8 Mac arm64编译链接通过47.10秒；新29项生产解析/合并/选择回归及保存事务适配回归、旧知识272事实与人物/取消回归通过。三NPC最终18轮线上测试及12项分层/接取测试通过；3项最后一句约定复核通过。3段单轮开销对比请求12→9，输入27090→23715、输出1155→845 tokens；非普遍节省保证，详细宿主/源码边界见实施记录。
- **迁移 / 限制 / 应用**：同路径合并并重编译；Schema2保留权威进度/披露，旧无来源自由摘要不升级为事实，旧任意总结补丁退役。每人1摘要/12事实/4活跃+4结束事项；可选错误不阻断台词。未开UE/PIE，未验真实SaveGame/窗口/重启、Windows与打包；适配器不冒充引擎实测。没有存档、地图、素材、缓存、编译产物或密钥上传。
- **上传状态**：功能提交95e71ffe4f84079bceb4d4dd0bc9fff2ef7fe89a已推送origin/main并核对远端SHA一致；由批次02补记。

## 2026-11-07-06：核对采集数值与物品涌现修复的上传

- **基线 / 文件 / 类型**：基于功能提交5459d1a2e8cbbf3f5f7844eb01727c3e11d0fce4、前批05，仅修改CHANGELOG.md补记上传核对；无源码、配置、资源或应用步骤变化。
- **本次验证**：推送成功；git ls-remote origin refs/heads/main返回5459d1a2e8cbbf3f5f7844eb01727c3e11d0fce4，与本地功能提交一致。文档差异检查通过；编译、离线回归和27组线上结果沿用前批证据，不重复计数。
- **限制 / 上传**：未运行UE/PIE等边界保持不变；线上26组AI文本合格、1组保留本地文案，不将上传成功当成AI全量通过。本条随文档提交推送，最终文档SHA在交付时核对。

## 2026-11-07-05：新地图采集接入每日1–9表并核对物品涌现

- **目的 / 基线 / 前置**：基于main `21509c75f0d39615e3cb58725521552a9f4f35a9`、前批04，修复区域采集仍统一3点；保持元素归属、既有背包、产区生成/收集标识、委托、评分和三日流程。不启用尚未定案的世界后果或稀缺率。
- **新增 / 修改配置与插件**：新增Config/ForestDailyResourceValues.json、插件Public/DailyResourceValuePolicy.h；修改Config/DefaultForestResources.ini及Plugins/DialogueMemoryTable/Source/DialogueMemoryTable下DialogueMemoryTable.Build.cs、Public/DailyMushroomSubsystem.h、Private/DailyMushroomSubsystem.cpp。三来源规则表生成可复现的当日节点行，新JSON随NonUFS分发。
- **游戏源码 / 测试**：修改Source/demo3_UE58/ForestElementRegions.h/.cpp、ForestHarvestMagic.h/.cpp；新增同目录ForestItemNarrativePolicy.h。新数值接入生成/提示/确认入包；名称描述JSON校验、有界修正与保存失败回退，保留身份/数量/属性；背包详情避免选择零数量条目。新增Tools/Tests/harvest_native_bridge.py、run_harvest_emergence_checks.py。
- **文档 / 证据**：新增[接入说明](Docs/Regional_Daily_Values_2026-11-07.md)、Docs/Tests/Regional_Harvest_Live_2026-11-07.json、Regional_Harvest_SourceSync_2026-11-07.json；修改本记录。
- **本次验证**：最终Mac UE5.8 arm64编译链接通过25.90秒，未开UE；生产规则/提示词/元数据策略便携回归288样本、15配置故障、8保存与所有权组合通过。最终冻结源码DeepSeek27组，26组AI文本合格，1组修正后仍超长会保留本地文案；不将报告passed=false掩饰为全量AI成功。源码散列、配置、同步与凭据检查通过。未验真实UI/SaveGame/特效、Windows与打包；CRC/RNG/JSON等为便携适配，不冒充引擎实测。
- **同步 / 应用**：同路径合并本批配置、插件和源码并重新编译重启；MaterialPipValue退役，新规则表不可漏。完整Air与增量的既存HUD布局差异保留，只同步同一功能方法/声明，已分别记录散列与方法核对。无地图/素材、存档、缓存、构建产物或密钥上传。
- **上传状态**：功能提交5459d1a2e8cbbf3f5f7844eb01727c3e11d0fce4已推送origin/main，远端SHA核对一致；由批次06补记。

## 2026-11-07-04：核对 NPC 修复上传结果

- **基线 / 文件 / 类型**：基于功能提交d9c6f32031e90849060d48226a2c31dda68d2228、前批03，只修改CHANGELOG.md补记已核对上传；无源码、配置、资源、依赖或应用步骤变化。
- **本次验证**：git push成功；git ls-remote origin refs/heads/main返回d9c6f32031e90849060d48226a2c31dda68d2228，与本地功能提交一致。功能提交后工作区干净，文档差异检查通过。编译与最终92轮/66条验证沿用前批证据，不重复计数。
- **限制 / 上传**：前批未运行UE/PIE等边界保持不变；本条随文档提交推送，最终文档SHA在交付时核对。

## 2026-11-07-03：修复 NPC 取消重入、内部措辞与配置失败回退

- **目的 / 基线 / 前置**：基于main `2c5c65c4f59d56f4fe405a299ef62df4a4445d50`、前批02；修复退出回调空指针、NPC照读程序措辞、配置失败复活旧委托，补独立推演入口空任务拒绝。九份原始批准目标/叙事、人设、图鉴、评分、每日推进、记忆读取接口和地图不改。
- **修改配置 / 插件源码**：Config/ForestCommissionKnowledge.json只调整派生事实约束分类、拆分两条混合句；同插件Plugins/DialogueMemoryTable/Source/DialogueMemoryTable下Private/AlchemyDialogueKnowledge.cpp、AlchemyGameplaySubsystem.cpp、DialogueAIServiceSubsystem.cpp及Public/AlchemyDialogueKnowledge.h、DialogueAIServiceSubsystem.h。取消Scope按值持有、先置取消；状态与台词许可分离；配置失败空委托，独立NPC/推演入口不发送无效任务。
- **修改游戏源码 / 测试**：Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp退出先解除当前回合绑定，生成接收内部结构化收据。修改Tools/Tests/dialogue_policy_bridge.py、dialogue_fact_host.py、run_dialogue_knowledge_tests.py、run_npc_remote_dialogue_checks.py、run_semantic_review_tests.py；新增同目录run_dialogue_cancellation_tests.py、run_commission_configuration_failure_tests.py、run_consequence_gateway_failure_tests.py。补前半否认原料交付、后半又要求成品的矛盾反例。
- **文档 / 证据**：新增[复核修复说明](Docs/NPC_Agent_Hotfix_2026-11-07.md)、Docs/Tests/NPC_Agent_Hotfix_Native_2026-11-07.json、NPC_Agent_Hotfix_Live_2026-11-07.json、NPC_Agent_Hotfix_Semantic_2026-11-07.json、NPC_Agent_Hotfix_SourceSync_2026-11-07.json；修改Docs/NPC_Agent_Implementation_2026-11-07.md更正旧PASS范围，以及本记录。
- **本次验证**：Mac UE5.8 arm64最终编译链接6.94秒；生产Cancel/Finish原生ASan+UBSan同步回调重入、多Gate、重复/迟到回归通过；Make/Get故障注入、非法编号及九目标恢复通过；推演空请求回归先复现再修复通过；原生知识/状态/记忆检查通过，272条事实及九份原始批准字段核对。最终冻结源码DeepSeek 92轮通过、7兜底、300次运行时请求；66条语义复核全过，包含旧5条程序坏句。九委托盲读8/9精确。报告源码散列与最终工程对应，不混用旧版本。
- **应用 / 限制**：同路径合并配置与头源、重新编译重启。配置指纹沿用既有披露编号迁移，保留熟悉度/任务/收据，不直接改存档。没有地图/资产、缓存、构建产物或凭据上传。未开UE/PIE，未实测UI、真实HTTP调度与SaveGame、Windows/打包；便携适配和有限同模型评审不替代引擎或自由对话无限保证。
- **上传状态**：功能提交d9c6f32031e90849060d48226a2c31dda68d2228已推送origin/main，git ls-remote核对远端SHA一致；由批次04补记。

## 2026-11-07-02：补记 NPC agent 优化的上传核对

- **基线 / 文件 / 类型**：基于功能提交dd0be8eb7160addb91dd6bbcbeca6ab9392cce52、前置批次01，仅修改CHANGELOG.md，记录已验证上传；无源码、配置、资源或新依赖变化。
- **本次验证**：功能提交已推送origin/main，git ls-remote返回dd0be8eb7160addb91dd6bbcbeca6ab9392cce52，与本地完全一致；功能工作区在本次文档修改前干净。文档检查通过，无需重新编译或重复线上测试。
- **应用 / 限制 / 上传**：沿用批次01的应用步骤及未打开UE/PIE等限制。本条随文档提交推送，最终文档SHA在交付时报告，不把上传核对当成新增游戏验证。

## 2026-11-07-01：按事实控制 NPC 知识、语义披露与回合提交

- **目标 / 基线 / 前置**：执行用户批准的完整 agent 优化方案，基于 fca03ee577c501fac3dda22e816f7b748ff54eaf、前置批次2026-11-06-05；该基线已在 origin/main 核对。本批不改九份批准委托的目标与叙事，不改人设故事、图鉴文本、合成评分、每日推进或地图。
- **修改配置 / 插件构建**：Config/ForestCommissionKnowledge.json新增逐条事实来源与图鉴引用；新增Config/ForestPersonaFacts.json；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/DialogueMemoryTable.Build.cs分发新人物事实文件。
- **修改插件源码**：同插件目录下Private/AlchemyDialogueKnowledge.cpp、AlchemyDialogueReplyGate.cpp、AlchemyGameplaySubsystem.cpp、DialogueAIServiceSubsystem.cpp；Public/AlchemyDialogueKnowledge.h、AlchemyDialogueReplyGate.h、DialogueAIServiceSubsystem.h。**新增**Public/AlchemyDialogueTurn.h、AlchemyDialogueTurnPolicy.h。
- **修改游戏源码**：Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp，接入语义分析、已提交动作收据、逐条实际披露账本、知识指纹、过期校验和取消。
- **修改 / 新增测试**：修改Tools/Tests/dialogue_policy_bridge.py、run_dialogue_knowledge_tests.py、run_npc_remote_dialogue_checks.py；新增dialogue_fact_host.py、run_semantic_review_tests.py、run_semantic_action_tests.py、fixtures/approved_commission_manifest.json。均在Tools/Tests/下。
- **新增文档 / 证据**：[Docs/NPC_Agent_Implementation_2026-11-07.md](Docs/NPC_Agent_Implementation_2026-11-07.md)；新增Docs/Tests/NPC_Agent_V3_Live_2026-11-07.json、NPC_Agent_V3_Actions_2026-11-07.json、NPC_Agent_V3_Semantic_2026-11-07.json、NPC_Agent_V3_SourceSync_2026-11-07.json。修改CHANGELOG.md。
- **实际行为**：语义分析选择具体事实并提出人物层级和接取；本地检查事实权限、每轮新增上限、原话证据、状态及保存结果。生成与复核各有结构化协议，隔离历史台词及生成格式指令。只登记最终回复实际说出的事实；兜底不把选择过的整个主题记为已讲。图鉴效果必须与同元素的当前委托用途对象配对或该对象已讲，缺配对/超预算/非法编号向分析器反馈具体错误并重试；不让抽象效果丢失任务对象。狭窄本地配方检查结合语义复核，正常数量和拒绝猜数允许；复核要检查性质强弱是否被改写。定向修复一次，有限格式重试共享45秒/最多6次请求预算；退出或变更日期、NPC、回合与知识后旧结果不能提交。
- **记忆 / 迁移**：保留Set/Get/ClearRoundMemoryContext及既有紧凑账本读取；保留普通数量、布尔类型，排除目标、配方、评分与层级字段，旧记忆不能扩大权限。修订3重建旧粗主题披露账本，保留熟悉度、接取、收据与有效历史；知识指纹变化重建事实编号。没有直接修改用户存档，也没有新增记忆衰减、关系效果或触发规则。
- **应用 / 依赖**：完整Air工程制作，按上述同路径同步增量；必须一起合并配置、头源和Build.cs，重编译并正常重启。新增JSON随NonUFS分发。沿用同一网关与模型配置；没有API凭据、完整工程、缓存、编译产物或地图资产。更新前可按原流程备份存档。
- **本次验证**：最终Mac UE5.8 arm64编译链接通过7.40秒；完整Air与同步增量的原生检查通过。最终源码冻结后线上92轮通过，2次安全兜底；12条语义动作和40条语义复核通过（知识/规则散列一致）。九委托盲读9/9精确、全部在一档内且零元素准确；不同规则但同接口模型评审，非独立人工结论。报告有实际台词、分析尝试、实际披露与散列，不把旧版试跑拼为最终验收。未改图鉴JSON仅格式不同，解析内容一致，另附同步证明。
- **限制**：未打开UE/PIE；真实SaveGame、UI、反射装载、异步取消、Windows与打包未实测。测试桥直接读取生产策略与接取校验头，调用实际原生提示与策略；UE容器/正则兼容、JSON读取/HTTP调度/保存结果仍由适配器替代。同接口模型的不同评审规则与盲读估计不能替代人工或任意自由对话证明。
- **上传状态**：功能提交dd0be8eb7160addb91dd6bbcbeca6ab9392cce52已推送origin/main，并通过git ls-remote读取远端SHA核对一致；由批次02补记。引擎运行的未验证边界保持不变。

## 2026-11-06-05：线上检查NPC知识、修复主题漏判与回复边界

- **目的 / 基线 / 前置**：基于451d277、批次04；用户提供凭据，继续实际远端多轮检查并修复发现的问题。凭据仅用于临时进程，不写入工程、报告或Git；前批451d277已推送核对一致。
- **修改源码**：Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable下Private/AlchemyDialogueKnowledge.cpp、AlchemyDialogueReplyGate.cpp、AlchemyGameplaySubsystem.cpp、DialogueAIServiceSubsystem.cpp及Public/AlchemyDialogueReplyGate.h、DialogueAIServiceSubsystem.h。
- **修改测试 / 文档**：Tools/Tests/dialogue_policy_bridge.py、run_npc_remote_dialogue_checks.py、run_dialogue_knowledge_tests.py；Docs/NPC_Knowledge_Integration_2026-11-06.md；CHANGELOG.md。**新增**：[Docs/NPC_Agent_Live_Validation_2026-11-06.md](Docs/NPC_Agent_Live_Validation_2026-11-06.md)、Docs/Tests/NPC_Agent_Live_2026-11-06.json。
- **修正**：主题JSON改为先输出topics、短证据及600输出额度；本地验证缺字段/非法主题/超过两项时重试一次，仍失败则停止回答而不猜补或登记。复核器另读完整无数字任务事实用于查错，不授予台词新披露许可。普通条件短语及叠词不再误当数字；保持目标数字与猜数确认拦截。明确人设底稿不是实际发言记录，询问这份材料默认承接当前任务；连续重写失败优先返回已审用途，再过玩家猜数检查，避免空泛兜底。
- **测试工具纠错**：最初中文格式化漏人设的宿主结果作废。改为确定性格式化并断言三人物及各层完整提示均存在，记录主题计划、格式重试和中间检查结果；支持定向复测、错误类别及分组报告。自动关键词检查不冒充完整人工语义判断。
- **本次验证**：Mac UE5.8 arm64最终编译链接通过19.91秒，未启动UE。生产数字/猜数、普通表达、图鉴兼容、知识边界与主题失败处理检查通过。DeepSeek实际全量80轮自动检查通过（6次保守兜底），人工复核据此继续修正；随后火线索7轮/0兜底、连续性5轮/0、主题及措辞19轮/2、最终用途兜底与连续性12轮/0的定向组均通过。各组属于修正过程中的不同版本，不宣称最终源码一次完整跑过全部场景。逐组原始报告已脱敏收录；实际回复未发现目标数字泄露，三层和外部记忆读取均有线上样本。
- **应用 / 依赖**：同路径合并上述头源及测试文档并重编译、正常重启。沿用同一服务和九份批准配置；不修改人设事实、任务目标、评分、图鉴或存档格式，没有地图资产或长期密钥配置。主题格式重试及语义复核会增加等待与调用量。
- **未验证 / 限制**：测试宿主代替了UE存档、反射、状态登记与HTTP调度；未开UE/PIE，未验真实异步取消、存档、UI、Windows或打包。普通表达仍可能保守回退到用途而缺少当轮细节；有限场景与同模型复核不保证所有自由对话始终正确。详见检查记录，不把本批标为无限制agent验收完成。
- **上传状态**：待本批提交推送及远端核对，交付时报告实际结果。

## 2026-11-06-04：核对委托知识接入批次上传状态

- **基线 / 修改**：基于fe22252、前批03，仅修改CHANGELOG.md，补记其已上传状态；无功能、配置或资产变化，无需重编译。
- **验证**：功能提交fe22252ff071dcc3fec710087f004eee4941f6b3已推送至origin/main，并读取远端SHA核对与本地一致，工作区干净。本条随后随文档提交推送，最终提交号在交付时报告。
- **未验证项**：沿用前批明确边界，未运行线上模型或UE/PIE，不能把上传成功写成对话效果已通过。

## 2026-11-06-03：启用九份委托知识、回复语义复核及前回合记忆接口

- **目的 / 基线 / 前置**：基于51aba50、批次02。用户重新选定《九份委托：agent内部叙事底稿》，明确授权接入、检查、推Git；取代前批“回原版”草案。前批51aba50已核对远端一致。
- **配置 / 文档修改**：Config/ForestCommissionKnowledge.json从空注册表启用九份批准内容；Docs/Commission_Agent_Knowledge_Review_2026-11-06.md更新批准状态；Commission_Original_Revision_2026-11-06.md、NPC_Agent_Framework_2026-11-06.md、NPC_Commission_Revision_2026-11-06.md补历史状态说明；CHANGELOG.md。**新增说明**：[Docs/NPC_Knowledge_Integration_2026-11-06.md](Docs/NPC_Knowledge_Integration_2026-11-06.md)。
- **源码修改**：Plugins/DialogueMemoryTable/Source/DialogueMemoryTable下Public/AlchemyDialogueKnowledge.h、AlchemyDialogueReplyGate.h、DialogueAIServiceSubsystem.h及对应Private三份.cpp，Private/AlchemyGameplaySubsystem.cpp；Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp。
- **测试修改 / 新增**：修改Tools/Tests/run_dialogue_knowledge_tests.py、run_alchemy_guide_tests.py；新增dialogue_policy_bridge.py、run_npc_remote_dialogue_checks.py。不收录临时报告、凭据或编译产物。
- **实际行为**：MakeCommissions原子校验九份批准定义并覆盖返回任务的目标、用途与参考用料；第三天均三元素，取消原负值/风20/火11。完整数字与内部底稿不传台词请求；已开放效果从玩家图鉴同源读取。两个NPC回复入口增加同接口语义复核，拒绝任务冲突、越层披露、猜数确认等，再重写一次；仍不合格用角色兜底，复核传输/格式失败不显示未经审查台词。同模型复核增加调用量与延迟，不构成所有语义安全的证明。
- **记忆 / 进度**：新增蓝图Set/Get/ClearRoundMemoryContext读取外部前回合JSON；保留原紧凑账本，过滤数字后附为资料，不能覆盖当前任务/人物层级。暂不新增记忆触发、期限、自动存档规则。知识修订2归档旧短期对话、清除旧委托提出证据与披露主题；保留熟悉度、已接任务、收据及长期账本，保存失败回滚。旧收据不重算，目标不符时不附新揭示。
- **应用 / 依赖**：同路径合并上述头源与知识JSON并重编译、正常重启；沿用前批图鉴JSON及NonUFS分发、同一网关/模型/密钥。无地图、美术、快捷键、完整工程或API配置上传；图鉴内容、人设、评分运算、采集随机与每日三份推进不改。建议更新前备份存档；开发没有改用户SaveGames。
- **本次验证**：完整Air工程Mac UE5.8 arm64源码编译链接通过，最终7.03秒；生产数字/猜数/主题限制、九份批准定义及30页图鉴线索兼容检查通过；44组生产合成运算及22大牌示例、原人设/三层触发/不回退、12组接取证据与三日推进回归通过。便携生产提示/策略桥与远端脚本的离线请求构建检查通过，live_turn_count=0。测试宿主替代了部分JSON读取和会话持久化，不冒充引擎运行。
- **未验证**：用户当前无法提供密钥（DeepSeek网页报错），线上多轮对话测试未运行。未打开UE/PIE，未验实际自然程度、真实存档迁移/异常取消、UI、Windows与打包。框架接入与离线通过不能作为线上始终合理或绝不越层的保证。
- **上传状态**：功能提交fe22252已推送origin/main，完整SHA与远端一致；由批次04补记。线上模型与引擎运行的未验证状态不变。

## 2026-11-06-02：委托待审稿回到原版愿望，撤回额外剧情

- **目的 / 基线 / 前置**：基于005b21e、前批01，按用户“从最初版出发来调优”修订文档。前批功能提交005b21e已推送并核对远端一致。
- **新增**：Docs/Commission_Original_Revision_2026-11-06.md。**修改**：Docs/Commission_Agent_Knowledge_Review_2026-11-06.md、NPC_Agent_Framework_2026-11-06.md、NPC_Commission_Revision_2026-11-06.md；CHANGELOG.md。
- **内容**：当前待审入口逐条对照原Wish，保留炉边热风、山梁大风、药粉聚拢、赶路、纸墨干燥与文字留存等原愿望；撤回渡舟、修屋、热食、旧铁锻接、制纸和木封面烙字等扩写。不恢复此前撤去的具体老师/同事或手伤。负值、末日三元素与原愿望冲突、高火保存文字、风20等未解决项明确留待审核，不用新增情节冒充已解决。
- **应用 / 依赖 / 验证**：仅文档，无运行配置、源码、资产或存档变化，无需重新编译；正式知识注册表仍为空。核对九份原始Wish及当前人设边界，文档链接、差异和同步一致性检查。旧扩写稿保留撤回标记作为历史，不再作为接入方案；本批不产生新的UE/PIE/在线模型验收结论。
- **上传状态**：待本批提交推送和远端核对，交付时报告结果。

## 2026-11-06-01：NPC数值边界与按追问披露框架（新委托未启用）

- **目的 / 基线 / 前置**：基于3d60fa9、2026-11-03-04，在用户当前Air完整工程继续NPC agent优化。用户明确选择“框架继续，委托文案先不接”，并要求底稿改成清晰的内部叙事和可逐层使用的条目。原九份任务数据与用途均保持不变；前批3d60fa9远端已核对。
- **新增**：插件Private/AlchemyDialogueKnowledge.cpp、AlchemyDialogueReplyGate.cpp与Public/AlchemyDialogueKnowledge.h、AlchemyDialogueReplyGate.h；Config/ForestCommissionKnowledge.json；Tools/Tests/run_dialogue_knowledge_tests.py；Docs/NPC_Agent_Framework_2026-11-06.md、NPC_Commission_Revision_2026-11-06.md、Commission_Agent_Knowledge_Review_2026-11-06.md。
- **修改**：Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/DialogueMemoryTable.Build.cs、Private/AlchemyGameplaySubsystem.cpp、Private/DialogueAIServiceSubsystem.cpp、Public/DialogueAIServiceSubsystem.h；Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp、ForestAlchemyUI.cpp；CHANGELOG.md。
- **行为**：说话提示不再注入目标药性数值或委托编号；筛选数字旧记忆/旧台词。主场景和插件NPC入口均在显示前做数字及常见猜数确认校验，重写一次后仍失败使用角色兜底，传输失败仍报错。主场景语义判定可选择最多两个需求主题，已开放主题按人物/日期/任务保存；审核知识读取与图鉴同源描述。结算揭示入口只读对应已批准底稿且核对收据目标。详见[框架说明](Docs/NPC_Agent_Framework_2026-11-06.md)。
- **审核边界**：正式知识JSON为空，未把任何新九份底稿、正向目标或第三天三元素方案装入游戏；它们只在[重写后的内部叙事稿](Docs/Commission_Agent_Knowledge_Review_2026-11-06.md)待审。旧负值、风20/火11及用途冲突仍待文案批准后一起修改，不能宣称完整推断体验已完成。主题开放不是按轮数自动解锁，也不提升人物秘密层级。
- **应用 / 依赖**：同时合并新头源、插件Build.cs、主模块修改和空JSON，重编译并正常重启；知识及现有图鉴JSON加入插件NonUFS分发。沿用同一API、模型与密钥，无地图、美术、按键或用户配置更换，不修改SaveGames。新增存档字段保留人物熟悉度和任务进度；建议应用前备份存档。主场景负责主题状态，插件单独入口仅包装回复，不伪称其有主场景的规划持久化。
- **本次验证**：Air Mac UE5.8 arm64源码编译链接通过（先后6.64秒、6.29秒、5.78秒，最终构建6.22秒）；生产数字/主题策略便携C++测试、全部30条图鉴description兼容检查、原人物策略回归及12组接取证据检查通过。MakeCommissions与基线逐字相同，图鉴文本相同（两工程原有换行编码不同）；白名单同步、差异及凭据检查。没有将完整工程或缓存编译产物收入增量仓库。
- **未验证 / 限制**：未打开或重启UE，未PIE、在线模型、真实存档迁移、Windows或打包运行。数字词形和常见确认语句的校验不等于对所有隐喻编码的语义证明，可能导致正常数量表达重写；语义计划准确率仍需线上验收。配置空表下详细新知识与结算新正文均不会出现。
- **上传状态**：待本批提交推送及远端SHA核对；交付时报告实际结果。

## 2026-11-03-04：三位NPC人设接入真实对话运行时

- **目的 / 基线 / 前置**：基于57661e6、批次03，按用户明确“那你做”将人设卡落实到游戏实际请求，不再只交付文档。前批57661e6已上传核对远端。
- **新增**：Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyPersonaProfiles.inl、AlchemyPersonaPolicy.cpp及Public/AlchemyPersonaPolicy.h；Tools/Tests/run_persona_policy_tests.py；Docs/NPC_Persona_Runtime_2026-11-03.md。**修改**：同插件Private/AlchemyGameplaySubsystem.cpp、Resources/DialogueMemorySummarizerPrompt.md；Source/demo3_UE58/ForestNPCDialogueSubsystem.h/.cpp；Docs/NPC_Persona_Cards_2026-11-03.md；CHANGELOG.md。
- **行为**：三工厂直接包含新运行时人设源，场景别名继承并通过实际请求构建提示。小说家初见浪漫、轻浮多情，铁匠急躁且不愿泛评，接线员话多活泼健忘；三层语气、背景、例句和自然解锁线索统一，撤去老师/具体同事，深层不永久改成寡言。回复显示前清理表演注释并用各自兜底，离线模拟口吻同步。详见[接入记录](Docs/NPC_Persona_Runtime_2026-11-03.md)。
- **旧记忆**：角色修订号首次生效时归档原短期历史、不再当范例，保留长期原账本、熟悉度/旗标/任务进度；保存失败回滚。重建上下文过滤退役绑定，共享世界记忆也过滤。总结调用加入当前人设和本层范围，输入及新补丁过滤已撤回背景，摘要资源同步修订。过滤是对已知旧词的保守匹配，不宣称覆盖所有语义变体。
- **范围 / 应用**：沿用现有接口、人物模型及地图；无新服务、美术、JSON或API配置。所有新头/源/inl必须一并合并并重编译、正常重启工程。新增存档字段不重置用户进度，开发未改用户SaveGames。铁匠第三日仅去掉可见手伤叙事、改为炉边余热/气流；九份目标/槽位/额度/指定用料均与基线一致，正值三元素任务、数值图鉴统一及数字泄露防护仍非本批完成项。全局技能文件未修改，新用户人设已落实到工程源码。
- **本次验证**：用户当前Air完整工程Mac UE5.8 arm64编译链接通过18.91秒、6.06秒，最终9.16秒。便携测试编译执行生产工厂、GetPersonaProfile、层级触发函数、旧背景过滤及回复清理，覆盖性格/三层/别名/兜底/普通数量/新旧线索/层级不倒退，通过。九份数值及限制逐项相同；白名单同步、差异及凭据扫描通过。
- **未验证**：未打开/重启UE、PIE或调用在线模型；实际说话自然度、真实存档迁移、JSON补丁合并、异步异常、Windows与打包未验。便携测试不替代上述实机验收；已打开编辑器的旧原生模块需正常重启才能加载本次编译。
- **上传状态**：待提交推送及远端SHA核对。

## 2026-11-03-03：三位NPC性格与背景人设卡修订稿

- **目的 / 基线 / 前置**：基于ee6b3ba、批次02，按用户新指定的小说家浪漫轻浮、铁匠脾气不好且不爱评价人事、接线员活泼话多且健忘，完善三份人物设定。结合已确认的历史原型与“有人/人们”背景调整；ee6b3ba此前已上传并核对远端。
- **新增**：Docs/NPC_Persona_Cards_2026-11-03.md。**修改**：CHANGELOG.md。包含初见印象、真实日常性格、说话方式、例句、原有经历、三层披露、对玩家的作用及共同交互校准。
- **内容边界**：小说家保留三本书、性向、被禁与无样书出逃，不增加亲自签署删改稿经历；铁匠撤去老师绑定，保留主动相信并参与清理的责任；接线员撤去具体同事绑定，保留监听、提交标记及当晚睡得好的核心。健忘是性格，不回退已确认进度，不替代事实校验；深层揭露后仍保留三者各自个性。
- **应用 / 依赖**：仅供审核的人设文档，不参与运行；无需重编译，无资产、地图、配置、存档或新依赖。通过后仍需另行同步基础语气、熟悉度层、例句、兜底、记忆规则及旧技能冲突；本批没有修改正式提示词、数值、线索机制或运行时角色。
- **本次验证**：人工核对用户明确要求、既有角色路由及年龄/身份、历史核心与撤回方案边界，完整工程与增量文档逐字一致；差异和新增凭据扫描通过。纯文档修改未运行编译或测试。
- **未验证**：尚未获得本稿审核结论，未安装到NPC或进行在线对话/PIE验收，不把设定稿作为已接入证明。
- **上传状态**：待提交推送及远端SHA核对。

## 2026-11-03-02：按对话语义识别接取，撤除误加按钮

- **目的 / 基线 / 前置**：基于1361dae、批次01，纠正“接到了才有任务”被误解为手动按钮。用户明确要求系统识别；此前1361dae已上传并核对远端。
- **修改**：Source/demo3_UE58/ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp、ForestNPCInteraction.h/.cpp、ForestNPCDialogueSubsystem.h/.cpp；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp；Docs/Commission_Knowledge_Review_2026-11-03.md；CHANGELOG.md。**新增**：Source/demo3_UE58/ForestCommissionAcceptance.h、Tools/Tests/ForestCommissionAcceptanceTests.cpp、Docs/Conversation_Acceptance_2026-11-03.md。
- **行为**：删除接取按钮和专用点击回调；尚未接取时，使用现有AI接口先识别真实对话中当前NPC已提出委托、最新玩家消息明确承担，再验证角色/顺序/编号/原文证据/会话/日期并保存，成功后即时提示、写入手札。展示物品独立路径跳过识别；已接委托不重复请求。保存本日真实提出原文，支持多轮追问后的承担；换天不复用昨天承诺，旧短期记录缺少日期时保守清空，既有长期记忆和任务进度保留。详见[说明](Docs/Conversation_Acceptance_2026-11-03.md)。
- **依赖 / 应用**：沿用现有DeepSeek/OpenAI兼容接口，无新模型服务、配置、快捷键、地图或美术。尚未接取时普通对话增加一次语义请求；识别或保存失败不登记；离线模拟不做语义接取。合并源码重编译，存档新增历史日期及委托提出证据，建议先备份SaveGames。
- **用户审核方向**：保留原用途，重新审核对应数值；此前审核稿的用途替换建议不再作为实施方案，本批不修改目标数值、原用途、图鉴或数字披露机制。
- **本次验证**：Air完整工程Mac UE5.8 arm64源码编译链接通过；12组原生证据验证及三日任务推进回归通过。源文件白名单一致性、差异和凭据扫描检查通过。
- **未验证**：未重启/打开UE、运行PIE、调用在线模型或验证自然语言识别准确率；原生测试不等于线上语义评测。Windows和打包未验；既有NPC知识统一和数字泄露问题不在本批宣称解决。
- **上传状态**：待提交推送及远端SHA核对。

## 2026-11-03-01：接取委托、魔法书任务手札与三份结算后换天

- **目的 / 基线 / 前置**：基于c258acd、批次2026-11-02-04，在用户当前Air完整工程修改任务流程。完整工程路径见本批说明，不合并其无关HUD/采集差异。
- **修改**：Source/demo3_UE58/ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp、ForestNPCInteraction.h/.cpp、ForestNPCDialogueSubsystem.cpp、ForestElementCodex.h/.cpp；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public/DailyMushroomSubsystem.h、AlchemyCampaignPolicy.h及Private/DailyMushroomSubsystem.cpp、AlchemyGameplaySubsystem.cpp；Tools/Tests/AlchemyCampaignPolicyTests.cpp；CHANGELOG.md。**新增**：Docs/Accepted_Commission_Flow_2026-11-03.md、Docs/Commission_Knowledge_Review_2026-11-03.md。
- **行为**：明确点击接取并保存后才登记任务；J魔法书新增委托手札，只列已接任务，合成台仅选择当天已接未结算委托。对话和手札说明回小屋合成台调配封瓶，展示物品只交流不交付。每份仍各自评分及推演，三位今日委托均结算后才换天；第三天三份后结局，回顾显示全部收据。原生许可同时限制旧换天入口；保留存档失败回滚、待换天恢复与幂等。低分也结算，不要求满分；原评分/目标未改。对话按钮自动换行。详见[流程说明](Docs/Accepted_Commission_Flow_2026-11-03.md)。
- **审核边界**：九份内部需求底稿只在[审核稿](Docs/Commission_Knowledge_Review_2026-11-03.md)，未接入运行。明确标出负值/风20/火11超出现有图鉴，以及高火保存纸稿的冲突。NPC知识统一、按语义逐步披露、数字泄露防护仍待审核和实现，不能将本批标为Agent完成。保留当前NPC目标字段，未做在线对话验收。
- **应用 / 依赖**：同步上述主模块与插件源码并重编译；无新资产/地图/JSON/美术/快捷键/外部服务。新增接取数组字段，旧收据可识别为已接已结算；不回退旧日历或结局，不更改用户现有存档。应用前备份SaveGames。保留Air原有PageNavigation局部重命名。文档不参与运行。
- **本次验证**：Air完整工程Mac UE5.8 arm64源码编译链接通过34.87秒；收据/入口收紧后7.96秒；窄屏按钮自动换行最终构建8.80秒。便携C++覆盖每日8种三人完成组合、无效日期、三日九次提交、既有幂等和旧日期规范化，全部通过。白名单同步逐字核对、差异及新增文本凭据扫描通过。
- **未验证**：没有重新打开/重启UE或PIE、在线模型、运行时保存失败注入、实际UI布局、Windows和打包。当前已运行编辑器不会自动装入新模块，实机仍需正常重启后验收。既有背包/收据跨槽突发退出原子性未在本批解决。
- **上传状态**：待提交推送及远端SHA核对；前批c258acd已核对远端一致。

## 2026-11-02-04：右下整组快捷键改为短列

- **目的 / 基线 / 前置**：基于709e968、批次03，按用户澄清只收窄②整组快捷键，③当前操作提示不动。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.cpp；Docs/Field_HUD_Layout_2026-11-02.md；CHANGELOG.md。
- **内容 / 应用**：右下快捷键最大宽度460→300个Slate单位，主动分5行并保留自动换行、原功能文字/字号/透明底。①任务区与③操作提示完全保留上一批代码。合并源码重编译即可，无新资产、配置、地图、依赖或存档迁移。详见[补记](Docs/Field_HUD_Layout_2026-11-02.md)。
- **本次验证**：完整工程Mac UE5.8离线编译链接通过10.07秒；逐项确认仅两处宽度常量和快捷键分行变化；①/③及NPC/Alchemy提供者不变；差异、增量一致性及文本凭据扫描通过。
- **未验证**：未打开UE/PIE，实际重叠、窗口遮挡、Windows和打包未验；此前示意图未更新，不作为本批窄列实机证明。
- **上传状态**：待提交推送与远端核对；前批709e968已核对远端一致。

## 2026-11-02-03：任务引导与整组快捷键分区

- **目的 / 基线 / 前置**：基于cbfd89c、批次02，按用户最终编号：①任务/采集引导左上，②整组快捷键右下且完全透明底，③当前操作提示原位原底图。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.h/.cpp；CHANGELOG.md。**新增**：Docs/Field_HUD_Layout_2026-11-02.md。
- **行为**：原混合HUD拆为Task/Action/Context；左上现有纸张记录显示原区域引导与背包计数，右下只绘制快捷键文字及轻微阴影，自动换行并按可用Slate宽度约束。快捷键原文不变，未添加任务状态或委托文案。底部居中采集/抓附提示保留原纸张、115底边距、内边距及字号；NPC和Alchemy提示提供者代码完全保持原样。详见[布局说明](Docs/Field_HUD_Layout_2026-11-02.md)。
- **应用 / 依赖**：合并两个源码文件并重编译，沿用现有纸张和字体，无资源/地图/配置/存档迁移。最初误解产生的NPC/Alchemy改动已撤回，未纳入本批。确认示意图只留本地，不参与运行/上传。
- **本次验证**：完整工程Mac UE5.8离线编译链接通过30.63秒；核对右下无底板、锚点分离、快捷键原文不变、NPC/Alchemy头源与基线逐字相同、HUD以外采集源码不变；增量一致性、差异及凭据扫描通过。
- **未验证**：未打开UE/PIE，未验真实地图上的遮挡、窗口布局和交互；本地确认示意图不是UE实机，不能替代运行验收；Windows/打包未验。
- **上传状态**：待提交推送与远端核对；前批cbfd89c已核对远端一致。

## 2026-11-02-02：合成四步指引与今日大牌手札

- **目的 / 基线 / 前置**：基于5148158、批次01，在实际夜间合成流程加入可重看指引，书本增加当天大牌说明页。
- **新增**：Config/ForestMajorGuide.json；Source/demo3_UE58/ForestAlchemyGuide.h/.cpp；Tools/Tests/run_alchemy_guide_tests.py；Docs/Alchemy_Onboarding_2026-11-02.md。
- **修改**：Source/demo3_UE58/ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp、ForestElementCodex.h/.cpp、ForestHarvestMagic.cpp、demo3_UE58.Build.cs；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public/AlchemyGameplaySubsystem.h及Private/AlchemyGameplaySubsystem.cpp；Docs/Element_Codex_2026-11-01.md；CHANGELOG.md。
- **行为**：四步说明随选择委托/首次投素材/封瓶确认推进，可翻看或收起。实时试配仅显示玩家配方，不读委托目标；合成前直接标准值行移除，结算仍揭示。书本新增元素效果/今日大牌分栏，按当天实际持有种类/张数显示用法、现算示例、恶魔行为、提醒。覆盖22张牌；合成台直达书页并恢复原配方和UI焦点，背包大牌栏目直达。详见[流程与边界](Docs/Alchemy_Onboarding_2026-11-02.md)。
- **运算边界**：原运算主体逐字提取为共享ComputeAlchemySequence，新增无委托的只读预览接口，正式交付仍用同一运算再原评分。原评分、委托、人物、三元素30页文案、抽牌、扣料和存档不改。副锅嵌套、封蜡后无效物品扣料等既有局限保留并在说明中标明。
- **应用 / 依赖**：同时合并主模块、插件头/源、JSON并重编译；新增JSON NonUFS分发。沿用原书动画、纸张及图标；没有地图、二进制资产、完整工程、缓存或密钥上传。没有存档迁移。
- **本次验证**：完整工程Mac UE5.8离线编译链接通过，首次42.08秒、最终19.53秒。生产运算提取测试35组药性案例、22例额度与配置覆盖通过；与基线逐字核对原运算/评分/委托/人物不变，三元素JSON不变、试配不读取目标检查通过。增量一致性、差异和文本凭据扫描通过。
- **未验证**：未打开UE/PIE；游戏内教程操作、抽牌目录刷新、书页返回焦点、字体/自适应、动画、Windows和打包未验。未改或重验旧HTML元素预览，不将旧截图作为新增界面的验收。
- **上传状态**：待提交推送与远端核对；前批5148158已确认远端一致。

## 2026-11-02-01：安装风元素图鉴正式文案

- **目的 / 基线 / 前置**：基于7020f4a、批次2026-11-01-04，按用户确认稿替换风1—10占位文字，与已有火水图鉴配齐。
- **修改**：Config/ForestElementCodex.json（仅风十条）；Docs/Element_Codex_2026-11-01.md；CHANGELOG.md。**新增**：Docs/Element_Codex_Wind_Copy_2026-11-02.md，完整已装入文案。
- **内容**：微风/轻风/和风/清劲/劲风/强风/疾风/烈风/狂风/暴风，每页独立性质说明及四条用途，共40条；三卷合计30页、120条用途。保留火水、介绍、版式与字号，不改NPC提示词、委托数值、物品涌现或物理机制。
- **应用 / 依赖**：关闭游戏后合并同路径JSON，沿用批次2026-11-01-02读取器、Slate滚动正文和NonUFS分发；不增加字段、资产或存档迁移。文档不参与运行。详见[说明](Docs/Element_Codex_2026-11-01.md)和[风文案](Docs/Element_Codex_Wind_Copy_2026-11-02.md)。
- **本次验证**：30条完整/唯一/非空、十档文案对应、40条风用途、总计120条用途；火水与介绍/字段结构不变、运行时代码/Build.cs/HTML版式不变；核对运行时读取与分发声明、正文滚动容器。差异检查和文本凭据扫描通过。
- **未验证**：本次仅数据/文档更新，未重新编译、打开UE、运行PIE或浏览器预览；未验游戏内显示、Windows和打包。此前构建/预览结果属于历史验证。
- **上传状态**：待提交推送与远端核对；前批7020f4a已核对远端一致。

## 2026-11-01-04：装入水图鉴正文并扩充火水用途

- **目的 / 基线 / 前置**：基于8b2904d、批次03，按用户确认安装水1—10正文；火、水两卷补齐用途说明，不另改版式。
- **修改**：Config/ForestElementCodex.json；Docs/Element_Codex_2026-11-01.md；CHANGELOG.md。**新增**：Docs/Element_Codex_Fire_Water_Copy_2026-11-01.md，完整已装入文字，便于审阅。
- **内容**：水十档性质使用审核通过稿；火水共20页，每页四条“用途名——说明句”，共80条用途。保留火的性质正文、风全部内容、介绍和数据结构；不改NPC提示词、委托、数值、物品涌现或实际物理机制。
- **应用 / 依赖**：关闭游戏后合并同路径JSON，沿用批次02已有读取器和NonUFS分发，不增加字段、资产或存档迁移。文档仅供阅读。详见[图鉴说明](Docs/Element_Codex_2026-11-01.md)与[火水文案](Docs/Element_Codex_Fire_Water_Copy_2026-11-01.md)。
- **本次验证**：30条完整/唯一/非空，80条用途与导出文案一致；火性质正文、风、介绍、源代码和HTML版式不变检查通过。Mac UE5.8离线构建检查通过（目标已最新，0项编译动作，2.52秒）。刷新HTML确认火6、水1/6显示新文案；水6长用途滚动读完且页脚可见。差异与文本凭据扫描通过。
- **未验证**：未打开UE/PIE；游戏内长文滚动、翻页、Windows与打包未验。HTML截图为版式预览，不是实机。本次未重验窄屏，既有窄屏验证属于历史记录。
- **上传状态**：待提交推送与远端核对；前批8b2904d已核对远端一致。




## 2026-11-01-03：装入审核通过的火1—10图鉴正文与用途

- **目的 / 基线 / 前置**：基于4f57368、批次02，将用户确认的十档独立性质说明和此前用途表装入实际图鉴数据，保留已认可的书本版式。
- **修改**：Config/ForestElementCodex.json（仅火10条）；Docs/Element_Codex_Preview.html（用途段保留换行）；Docs/Element_Codex_2026-11-01.md；CHANGELOG.md。没有源码、二进制资产、地图、图片或存档变更。
- **内容**：标题沿用微温/温养/烘燥/软化/煨熟/烘透/焦化/锻烧/熔融/焚解；每页正文可独立阅读，常见用途每档4条、共40条，逐行显示。数字始终指同种火递增的效果档位，物品只作为投料贡献或用途对象，不新增类型或专属能力。
- **应用 / 依赖**：关闭游戏后合并同路径JSON；沿用02已有读取器与NonUFS分发，无需新增资源/字段/槽位。HTML为独立版式参考，刷新读取新文字。风水20条、介绍、数值运算、NPC提示词及物品命名保持不变。详见[图鉴说明补记](Docs/Element_Codex_2026-11-01.md)。
- **本次验证**：JSON30条结构、火10篇正文与40条用途、标题次序、独立阅读检查、风水/引言字段及运行时源码不变检查通过；Mac UE5.8离线构建检查通过（目标已是最新，0项编译动作，2.24秒）。差异与新增文本凭据检查通过。
- **未验证**：未打开UE/PIE，未做游戏内新长文滚动与实际翻页验收；本次未更新此前保存的预览截图，不将旧截图冒充新文字验收。
- **上传状态**：待提交推送与远端核对；前批4f57368已核对远端一致。

## 2026-11-01-02：魔法书元素效果图鉴

- **目的 / 基线 / 前置**：基于045e44b、批次01。J或背包按钮打开书页式图鉴。按用户修订：左侧火风水各1–10档效果目录，右侧性质和用途；具体物品只提供材料点数，任意火3与火3无其他变换可合成火效果6。保留用户认可版式。
- **新增**：Source/demo3_UE58/ForestElementCodex.h/.cpp；Config/ForestElementCodex.json；Docs/Element_Codex_2026-11-01.md；Docs/Element_Codex_Preview.html（版式参考，不参与运行）。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.cpp、ForestIsometricPlayer.cpp、ForestNPCInteraction.cpp、ForestAlchemy.cpp、demo3_UE58.Build.cs；CHANGELOG.md。
- **行为**：J/Esc合书，左右键/按钮翻页，三元素各1–10共30条效果表。封皮/叠页/书脊/左右页/页码，窄屏单页滚动且不缩字；临时书影用原开合动画，不移动原书或改药瓶联动。菜单互斥并恢复玩法输入。不向单件材料详情追加成品效果，不根据材料点数跳页。
- **依赖 / 应用**：合并源码、JSON并重编译。新增JSON NonUFS分发；原MimicBook网格、Open/Fold动画硬引用与旧纸张/图标需完整工程。无新美术/地图/资产包/缓存/凭据/存档改动。详见[说明](Docs/Element_Codex_2026-11-01.md)。
- **文案与数值边界**：首版可编辑通用效果表，不是物品图录；不改材料原点数范围，不将效果10档当作10点采集物，不设合成上限10。未改NPC提示词、委托数据、熟悉度、评分或AI物品描述；任务文案仍待审核，NPC引用图鉴线索尚未接入。没有新增条目中所说的物理能力。
- **本次验证**：完整工程Mac UE5.8离线编译通过；30条JSON完整/唯一/非空/无任务字段、模型动画纹理文件检查通过；浏览器分类/目录/10档跨元素翻页及620×760单页无横向溢出、页脚可见检查通过。
- **未验证**：未开UE/PIE，未验游戏按键/点击/动画/原蓝图输入冲突，未验Windows或打包。HTML截图为版式预览，不是UE实机截图。
- **上传状态**：待提交推送核对；前批045e44b已核对远端一致。

## 2026-11-01-01：三日旅程结束流程与九份委托待审核稿

- **目的 / 基线 / 前置**：基于913d2c1、批次2026-10-31-08。第三夜交付后结束三日旅程，阻止第四天任务循环；新委托文案先审核，不接运行时。
- **新增**：Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public/AlchemyCampaignPolicy.h；Tools/Tests/AlchemyCampaignPolicyTests.cpp；Docs/Three_Day_Campaign_2026-11-01.md；Docs/Commission_Narrative_Review_2026-11-01.md（仅审核资料）。
- **修改**：同插件Public/DailyMushroomSubsystem.h、Private/DailyMushroomSubsystem.cpp；Source/demo3_UE58/ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp、ForestNPCDialogueSubsystem.cpp；CHANGELOG.md。
- **行为**：世界日期上限3，第三次交付写完成状态并进入实际三日交付回顾，重载仍回顾；按收据日期幂等推进，保存失败回滚并保留待处理标记。旧第4天以上存档归一为第3天已完成，保留历史收据，过期待推进不再阻塞。NPC不再循环第一日，合成台不再无限兜底第三日；终夜请求/本地失败文本停止叙述第四天。
- **审核边界**：九份任务底本、初次开场、追问线索、数值揭示只在Markdown中；“一缕”计量及铁匠第三日退炉热均待用户审核。未改现有委托数据、提示词线索机制、合成前ElementRequest显示或评分；“全投”原计数问题已在稿中标明，不计已修。
- **应用 / 依赖**：合并上述源码与新头文件并重编译。沿用原纸张与完整工程资源，不含新资产、地图、配置、缓存、二进制或密钥。新增完成标志兼容旧存档；旧超期日期迁移后不再恢复无限天，应用前备份存档。详见[流程说明](Docs/Three_Day_Campaign_2026-11-01.md)。
- **本次验证 / 未验证**：纯C++日历/幂等/迁移/任务路由回归通过；完整项目Mac UE5.8离线编译通过（首次43.51秒，旧超期收据恢复补丁最终编译6.33秒）。未打开UE，未运行PIE、保存故障注入、LLM、Windows或打包验收。
- **上传状态**：待提交推送并核对远端SHA；上一批913d2c1已核对远端一致。

## 2026-10-31-08：下载完整地图后的区块外观运行验收

- **目的 / 基线 / 前置**：基于6c6ef63、批次07，在用户提供的完整资源包地图上验证地表覆盖和资源控制；仅记录验收，不修改功能代码或地图。
- **新增**：Docs/World_Zone_Map_Verification_2026-10-31.md。**修改**：Docs/World_Zone_Ground_2026-10-31.md、CHANGELOG.md。
- **实际结果**：完整工程Mac编译通过；正常PIE生成96个资源（火36/风36/水24），识别10区。火区A临时失活/扰动时地面变灰/粉紫，11个资源不可采，其余85个保持可采；重置后覆盖Actor归零，96个资源可采。取得同机位正常/失活/扰动/恢复原始截图。
- **边界**：树冠未变色；贴花也会染到接收贴花的符文石等物件。下载包DemoMap与Git地图不完全相同，本次不覆盖Git地图；具体SHA、方法及未验证项见[验收记录](Docs/World_Zone_Map_Verification_2026-10-31.md)。不宣称全区/全部预设/跨日/Windows/打包验收。
- **应用 / 依赖**：文档更新，无代码、配置、存档迁移或资产覆盖要求。测试状态和回调已撤销，验证配置已恢复，UE已退出。提醒任务已删除。截图与完整资源只留本地，不上传第三方素材。
- **状态更正**：批次07功能6c6ef63已确认上传并核对远程SHA；本条文档待上传，以提交后远程核对为准。

## 2026-10-31-07：补齐整区地表颜色与斑纹覆盖

- **更正 / 基线 / 前置**：基于19726af、批次06。上一批只实现雾斑与资源外观，没有直接改变地表。本批补上按权威区块遮罩绘制的地表颜色和斑纹。
- **新增**：Source/demo3_UE58/ForestGroundPattern.h；Tools/Tests/ForestGroundPatternTests.cpp；Docs/World_Zone_Ground_2026-10-31.md。
- **修改**：Source/demo3_UE58/ForestWorldZones.cpp、ForestZoneVisuals.h/.cpp；Config/ForestZones.json；README.md、本记录。
- **行为**：完整产区范围生成临时颜色/遮罩纹理，挖掉保护区并按归属边界内缩；资源采空或缺少雾采样点仍保留地表表现。正常/重置/换天移除；不改地形和原材质槽。四状态增加GroundColor/GroundOpacity，过盛按产区元素着色。
- **依赖 / 应用**：合并源码与JSON外观字段，保留已有Controls/多边形配置并编译。使用目标工程原有Witch_House的M_DecalMain与引擎平法线；未提供第三方原资产，不改umap/uasset。只对接收贴花的表面有效，未实现整套植被材质替换。详见[地表覆盖说明](Docs/World_Zone_Ground_2026-10-31.md)。
- **本次验证**：Mac UE5.8离线编译链接通过11.22秒；原生遮罩测试和既有分区回归、JSON检查通过。未开UE/PIE，未验证实际地图接收贴花情况、Windows、打包与视觉效果。
- **保留**：默认Controls为空；结算条件仍占位，不新增数值惩罚或NPC动作。本完整工程的其它未提交修改未纳入。
- **上传状态**：待上传，以提交后远程SHA核对为准。批次06功能19726af已确认上传，远程SHA一致。

## 2026-10-31-06：区块状态接入俯视可见雾斑与资源外观

- **目的 / 基线 / 前置**：基于 c01249b、批次05，将区块数据接到真实运行时外观；正常状态不改地图，异常可按区域切换、按天恢复。默认不启用任何结算惩罚。
- **新增**：Source/demo3_UE58/ForestZoneVisuals.h/.cpp；Docs/World_Zone_Visuals_2026-10-31.md。
- **修改**：ForestWorldZones.h/.cpp、ForestElementRegions.h/.cpp（同Source目录）；Config/ForestZones.json；README.md及本记录。
- **行为**：四种可配置外观预设（衰弱、过盛、扰动、失活），自然地面/水面上的局部彩色雾斑，每区最多6处；过盛按产区元素着色，过盛/扰动有漂浮光点。失活资源可保留在原地变灰缩小而不可采；恢复原材质、覆盖层和大小，不复活已采资源；兼容采集高光。保护区及保底节点保留正常外观。
- **依赖 / 应用**：沿用批次05接口和存档；更新源码并编译，合并JSON VisualPresets，保留自有Controls。使用原生LocalFogVolume和引擎球体/材质，无umap/uasset改动、新插件或第三方新资产。目标工程需启用LocalFogVolume渲染。详见[应用与边界](Docs/World_Zone_Visuals_2026-10-31.md)。
- **本次验证**：macOS UE5.8 Development Editor离线编译链接通过（最终10.86秒）；分区与资源策略回归、JSON配置检查通过。未开UE/PIE，未验证实际俯视画面、Windows及打包。
- **未启用 / 限制**：雾斑是区域视觉覆盖，不是地表或整片植被换材质。结算触发阈值、资源数值/元素替换、NPC状态/移动尚未接入，保留后续设计。Controls仍为空。
- **上传状态**：待上传；以提交后远程SHA核对为准。

## 2026-10-31-05：默认无视觉变化的十区归属与独立控制

- **目的 / 基线**：基于 `e75fa9a`，实现小屋保护区、火/风/水各入口保底区及两个可控区，共10个逻辑区块。默认Controls为空，不启用惩罚或改变现有地图表现。
- **新增**：Source/demo3_UE58/ForestWorldZones.h/.cpp、ForestZonePolicy.h；Config/ForestZones.json；Tools/Tests/ForestZonePolicyTests.cpp；Docs/World_Zones_Runtime_2026-10-31.md。
- **修改**：Source/demo3_UE58/ForestElementRegions.h/.cpp、ForestPlayerActions.cpp、demo3_UE58.Build.cs；README.md与本记录。资源生成后登记区块，接入可采比例/上限/开关、恢复、按天存档和未来日期状态；提供绑定物件控制、区块查询与状态事件。采集中资源被停用时取消动作。
- **默认与保护**：不改生成随机调用、位置、数量目标、编号或原采集存档；中性状态不再次设置资源显隐/碰撞。小屋与入口拒绝破坏性控制，每个实际生成的产区至少保护首个采集点。普通场景物件默认不绑定；地形、NPC、实例化植被等不受物件开关影响。NPC/地图预设键已有接口，具体行为/天气仍需绑定。
- **边界 / 数据**：首版使用最近符文石及朝向小屋扇区的隐形边界，可在JSON中以世界XY多边形覆盖；不是已逐一核实坡坎的手工地形分区。没有改umap/uasset或新增可见界线。上一批Docs下的JSON仍是历史草案，本批实际读取Config/ForestZones.json。
- **依赖 / 应用**：按原路径更新源码与JSON并重新编译；Build.cs增加配置文件NonUFS打包项。控制另存ForestWorldZones_v1，旧产区采集存档不迁移。无模型/关卡/编译产物上传；完整工程仍需原有资源依赖。
- **本次验证**：macOS UE5.8编译链接通过（资源/动作/类型集成14.74秒，最终保护区元数据调整5.82秒）；独立C++回归检查通过，覆盖扇区边界、中性候选、稳定减量、上限、保底、隐藏/碰撞/漂浮及已采点恢复保护。JSON、差异与凭据检查通过。未打开UE、未运行PIE，未做地图视觉对照、运行时存档往返、Windows或打包验收。
- **范围 / 上传**：本批只接分区归属与显式控制，未加入评分匹配或自动惩罚。详见[区块控制与接法](Docs/World_Zones_Runtime_2026-10-31.md)。本地检查完成，待推送核对；最终状态以远端SHA为准。

## 2026-10-31-04：修复旧产区库存迁移的自身重名判断

- **目的 / 基线 / 前置**：基于 `1bdbe56`，修正批次02旧库存迁移路径。迁移中的对象已存在于账本，旧重名判断把自身也算成冲突，可能导致循环改名卡住；本批必须与02/03一起应用。
- **修改 / 新增**：修改 Source/demo3_UE58/ForestHarvestMagic.cpp；新增 Source/demo3_UE58/ForestItemIdentity.h、Tools/Tests/ForestItemIdentityTests.cpp。冲突只比较不同物品ID，保留稳定库存键、数量和其他对象的真实冲突判断。
- **依赖 / 应用**：新增头文件与采集源码同时放入完整工程并重新编译；测试源为独立C++程序，不加入UE模块，不包含测试二进制。
- **验证**：独立原生回归检查通过，覆盖就地改名不自冲突、相同ID副本、其他ID占用同键、无冲突键与数量不变；不启动UE或网络。macOS UE5.8模块编译链接通过（9.08秒）。未运行完整UE存档读取/写回或PIE，不以纯策略测试代替完整存档验收。
- **检查 / 上传**：差异与新增文本凭据检查通过；待推送并核对远端SHA，最终上传状态以会话交付为准。

## 2026-10-31-03：NPC展示背包物品、采集前高光及区块调查草案

- **目的 / 基线**：基于 `85e9e5b`，增加与当前NPC交谈时展示背包小物的入口；资源先高光再采集。保留批次02的共享AI涌现修复。
- **源码 / 修改**：Source/demo3_UE58/ForestNPCInteraction.cpp/.h、ForestElementRegions.cpp/.h、ForestIsometricPlayer.cpp/.h、ForestPlayerActions.cpp、ForestHarvestMagic.cpp。展示选择→数据快照→原NPC对话接口，不消耗物品；提供OnItemPresented事件。鼠标/E采集先短暂高光，使用同一目标进行距离/视线/游泳校验，取消及结束恢复材质；操作提示更新。
- **文档 / 新增**：Docs/Item_Presentation_and_Highlight_2026-10-31.md；Docs/World_Zones_and_NPC_Actions_2026-10-31.md；Docs/World_Zone_Control_Draft_2026-10-31.json。后两者是调查与待确认设计，JSON不由游戏读取，不计作次日状态控制已实装。
- **依赖 / 应用**：需既有产区、NPC、元素图标、采集动画与共享AI；新增引擎EmissiveMeshMaterial硬引用，无自制材质或后处理依赖。按原路径更新源码并重新编译；没有改地图、平衡配置或动画资产，不上传编译产物。
- **验证**：macOS UE5.8编译链接通过（动作/展示49.81秒，展示事件29.36秒，最终HUD改动10.30秒）。核对展示路径不扣料、会话入口及收集前后校验；差异、JSON与凭据扫描通过。未打开UE、未运行PIE、未真实请求AI，实际点击/高光观感、NPC展示、Windows打包仍未验收。
- **未实施 / 待确认**：区块真实边界、从评分匹配规则与读取状态控制器、NPC新手势/表情动画绑定及地图环境状态。具体阈值和惩罚未设置。当前贝壳已有采集代码，但Corals2模型未收录本增量库且本机未找到，不能确认实际生成数量。详见[调查与草案](Docs/World_Zones_and_NPC_Actions_2026-10-31.md)。
- **上传状态**：本地检查完成，待推送核对远端SHA；最终结果以会话交付为准。

## 2026-10-31-02：恢复产区采集涌现，补全物品显示链路

- **目的 / 基线**：基于 `e7b9ae9`，修复新产区绕过AI命名/描述；火、风蘑菇与水贝壳调用既有共享AI，元素与数值仍由游戏决定。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.cpp/.h、ForestAlchemy.cpp/.h、ForestAlchemyUI.cpp、ForestNPCInteraction.cpp/.h；Docs/Paper_Restoration_Preview.html。新采集独立ID、库存键稳定、存量固定名称迁移、迟到回复保护、物品显示刷新、采集弹窗和炼药材料图标。
- **新增**：Docs/Regional_Harvest_Emergence_2026-10-31.md；Docs/Harvest_Emergence_Fire_2026-10-31.jpg、Docs/Harvest_Emergence_Water_2026-10-31.jpg（离线示例）。
- **依赖 / 应用**：需已有产区、动作、共享AI及原图片；按原路径应用源码并重新编译。未改地图、配置或素材，不上传二进制模块。
- **验证**：macOS UE5.8编译链接通过（25.04秒），离线预览及源码链路检查通过。未打开UE/PIE，未真实调用AI，Windows与游戏内存档/交互未验收。详见[说明](Docs/Regional_Harvest_Emergence_2026-10-31.md)。
- **上传状态**：本地检查完成；待推送核对，最终状态以远端SHA为准。

## 2026-10-31-01：恢复旧纸张美术与分区自适应

- **目的 / 基线 / 前置**：按用户确认恢复原 WoodlandPaper.png 的纸纹、卷角与花叶，基于 main `6735621`；替换2026-10-28-03/04的程序渐变底板，保留公共容器接入。
- **修改**：Source/demo3_UE58/ForestUITheme.cpp/.h；按纸页轮廓裁掉外围棕底，分区伸缩纸底与边条，角落和花叶保持比例，小框及短纸条省略花叶，预留内容安全区，按尺寸缓存网格。原图片未改。
- **新增**：Docs/Paper_Restoration_2026-10-31.md、Docs/Paper_Restoration_Preview.html、Docs/Paper_Restoration_Wide.jpg、Docs/Paper_Restoration_Compact.jpg；后两者为离线预览截图，非UE运行截图。
- **依赖 / 应用**：保留原 Content/UI/Textures/WoodlandPaper.png 和既有 NonUFS 打包项；应用两份源码并重新编译。不改地图、玩法、配置或按钮样式，未提交编译产物。
- **本次验证**：macOS UE5.8 Development Editor 编译与链接成功；离线检查五组面板尺寸，原图哈希保持一致，提交前差异和凭据检查通过。未打开UE、未运行PIE；Windows、打包与游戏内DPI/长文字未验收。详见[说明](Docs/Paper_Restoration_2026-10-31.md)。
- **上传状态**：本地制作及检查完成，待推送后核对远端SHA；最终结果以会话交付中的远端核对为准。

## 2026-10-29-02：补记攀爬累计更新上传结果

- **目的 / 基线 / 前置**：补记批次2026-10-29-01，基于功能提交 `9b21491`；同时上传了此前待推送的说明提交 `303c381`，批次2026-10-28-14现已发布。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md，无额外功能、素材或应用步骤；依赖和重建脚本见批次01及累计应用说明。
- **上传核对**：Git HTTPS推送两次失败（连接重置/超时）；经可用的GitHub Git数据API上传，逐项验证blob、tree、原始author/committer日期及commit SHA一致，未改写本地提交历史。以非强制快进更新远程main，API读回完整SHA `9b214919bbefb1da5882d1fb8995ca013f9a4821` 与本地一致。
- **验证 / 保留**：沿用批次01的编译、隔离物理测试及未做用户关卡PIE验收的边界；DefaultInput.ini保持原位、未提交。本文档提交的发布结果以最终远程SHA核对为准。

## 2026-10-29-01：累计攀爬优化、单次采集与 ESC 收获提醒

- **目的 / 基线 / 前置**：上传本次会话全部最终更新；基于 main `303c381`，功能前置 `eb210bc` / 2026-10-28-12。保留原有待推送说明提交 `303c381` 和未跟踪 Config/DefaultInput.ini，后者不提交。
- **源码 / 类型**：修改 Source/demo3_UE58/ForestElementRegions.cpp、ForestHarvestMagic.cpp/.h、ForestIsometricPlayer.cpp/.h、ForestPlayerActions.cpp；新增 ForestClimbCollisionTests.cpp。
- **脚本 / 文档**：修改 Tools/PreparePlayerActions.py，新增 Tools/OptimizeClimbingSurfaces.py、Tools/PrepareWindClimbingSurface.py；新增当天五份诊断/实现说明及 Docs/Climbing_Upload_2026-10-29.md；修改 README.md 与本记录。
- **最终行为**：F 输入缓冲、多点贴面探测；攀爬仅忽略当前组件移动碰撞，保留其它障碍和身体核心防穿透，跨面/退出安全恢复。适用于全部攀爬对象，取代 Cliff_02 专用绕行。上爬换连续动作；采集完整动作仅一次、默认1秒；收获提醒 ESC 关闭，移除 X / Alt 鼠标逻辑。风符文石加入攀爬识别。
- **依赖 / 应用 / 不含**：仍不公开第三方素材、骨架或派生动作/网格；不替换仓库地图。完整工程需先生成 AS_ClimbUpLoop，再按脚本重建11份地形碰撞及风区网格副本/地图引用，合并源码重新编译重开。无配置合并、存档或删除要求；详细步骤见[累计更新应用说明](Docs/Climbing_Upload_2026-10-29.md)。旧诊断说明保留开发时状态，以累计说明和最终组件忽略机制为准。
- **验证 / 未验证**：完整工程 UE5.8.3 Windows 源码编译、标准DLL链接及MCP启动加载通过；隔离物理自动化测试 Forest.Climbing.ComponentCollision 成功1、失败0、警告0。碰撞及动作资产保存后重载通过；脚本语法检查通过，新风区重建脚本未额外执行apply。未进行用户关卡PIE操作、打包或手脚IK验收，实际手感/视觉/界面组合由用户测试。
- **上传状态**：已上传，功能提交 `9b214919bbefb1da5882d1fb8995ca013f9a4821`，远程main SHA已核对，见批次02。不包含本机缓存、日志、编译产物、测试机器信息或 DefaultInput.ini。

## 2026-10-28-14：完成采集与攀爬模块链接并重开项目

- **目的 / 基线 / 前置**：用户确认已关闭编辑器后，完成批次12/13剩余链接；基于 main `0cae73e`，功能提交 `eb210bc`。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md；应用方式和资产依赖沿用批次12，无额外源码或素材修改。
- **本次验证**：UE5.8.3 Win64 Development Editor DLL / LIB 链接和元数据写入成功，构建耗时3.52秒；重新打开完整工程，连接验证目标项目、编辑器进程及52个工具集。启动日志未出现本批动作资产找不到或加载失败。
- **状态更正**：批次12/13记载的“待链接/重开”现已完成；保存、采集、攀爬、X点击等游戏内效果仍未测试，遵照用户要求不启动 PIE。
- **保留 / 上传**：原有未跟踪 Config/DefaultInput.ini 保留，不提交；本文档待上传，结果以提交后远程 SHA 核对为准。

## 2026-10-28-13：补记采集动作与攀爬源码上传结果

- **目的 / 基线 / 前置**：补记批次12，基于功能提交 `eb210bc`。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md；无额外功能和依赖，应用说明沿用批次12。
- **验证**：功能提交已推送，远程 main 完整 SHA `eb210bc8c3bc9cab511f5a0387d38b9523938c66` 与本地一致；动画资产读回及源码编译结果见前批。
- **仍待执行**：编辑器仍打开，已请求用户保存关闭后完成 DLL 链接和重开；不把源码编译视作模块已更新。游戏内验证由用户进行。
- **上传状态**：批次12已上传；本文档提交的上传结果以最终远程 SHA 核对为准。未跟踪 DefaultInput.ini 保留且未提交。

## 2026-10-28-12：采集动作、可关闭收获提示与岩石/地形攀爬

- **目的 / 基线 / 前置**：按用户要求导入本地两套动画包，接入采集动作，增加 X 关闭收获提示与自然地形攀爬；基于 main `2504993`，前置批次08/10，保持原模板视角控制。
- **增量文件**：修改 Source/demo3_UE58/ForestIsometricPlayer.h/.cpp、ForestHarvestMagic.h/.cpp、ForestElementRegions.h/.cpp；新增 Source/demo3_UE58/ForestPlayerActions.cpp、Tools/PreparePlayerActions.py、Docs/Gathering_Climbing_2026-10-28.md；修改本记录。
- **行为**：E 播放约1.33秒起手/拾取/收手，结束后校验原目标再入包；动作互斥与中断不发放。收获面板 X 可点击关闭；第一/第三人称按住 Alt 临时显示鼠标。F 抓附岩石/陡峭地形或松手，WASD 上下左右攀爬；到达可站立且胶囊路径畅通的边缘时登顶，退出恢复重力。检测与移动沿用角色碰撞通道和扫掠，不修改地图碰撞。
- **本地资产 / 依赖 / 应用**：完整工程新增 Content/LaddersAndLedges/、Content/ResourceGatheringAnimationPack/ 两包（共220文件）；生成 Content/Characters/Actions/ 下12份动作副本，本地 ChengYi 骨架增加兼容引用。第三方包、派生动作和 ChengYi 骨架均不纳入公开增量；使用者须自备素材按原路径导入，执行准备脚本后重新编译/重开。详见[说明](Docs/Gathering_Climbing_2026-10-28.md)。无关 Config/DefaultInput.ini 保留、不提交。
- **本次验证**：编辑器加载172个动画序列，均有有效骨架和时长；12份动作资产保存、设置读回；源骨骼均存在于主角，抽查主要骨骼参考旋转一致。UE5.8.3 Win64 UHT/源码编译成功（首轮48.44秒、最终增量7.77秒）。DLL 链接待用户保存关闭编辑器后执行。
- **未验证**：遵照用户自行测试，未启动 PIE/自动操作游戏；动作姿态、水中采集、UI 点击、各岩石/地形碰撞、登顶、三视角组合及打包待用户验收。
- **上传状态**：已上传，功能提交 `eb210bc`，远程 SHA 已核对，见批次13；制作前两次 fetch 遇到连接重置，最终使用 HTTP/1.1 重试成功。

## 2026-10-28-11：补记元素产区上传结果

- **目的 / 基线 / 前置**：补记批次10，基于功能提交 `e3fb876`。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md；无新增功能或依赖，应用说明见批次10。
- **验证**：推送成功，远程 main 完整 SHA `e3fb8762c47c6ddb6ac4c5533084395bd06ccd21` 与本地一致；编译/链接和编辑器重开见前批。
- **未验证 / 保留**：遵照用户自己测试的要求，本批不启动 PIE、不操作游戏。未跟踪 DefaultInput.ini 保留且未提交。本文档提交的上传结果以最终远程 SHA 核对为准。

## 2026-10-28-10：符文石元素产区、区域蘑菇与游泳采集贝壳

- **目的 / 基线 / 前置**：按用户要求取消当前地图原蘑菇随机属性素材获取，改为 Fire / Water / Wind 符文石周围的区域采集。基于 main `144c720`，沿用批次01的地图/游泳系统与08的模板视角；不改相机或移动逻辑。
- **新增文件**：Source/demo3_UE58/ForestElementRegions.h/.cpp、Config/DefaultForestResources.ini、Docs/Element_Production_Regions_2026-10-28.md。
- **修改文件**：Source/demo3_UE58/ForestHarvestMagic.h/.cpp、ForestIsometricPlayer.cpp；本记录。IsometricPlayer 仅修改采集入口及 include，无视角变更；无 uasset/umap 或存档删除。
- **行为**：火/风符文石半径各40米，各最多36个陆地蘑菇；水符文石半径60米，最多24个 Corals2 漂浮贝壳，限真实水面且水深≥1.8米/避岸。固定获得火纹蘑菇/风息蘑菇/水灵贝壳，元素由产区决定、默认强度3，不再走旧随机转换或 AI 随机命名。水贝壳要求游泳靠近按 E 采集；原散布蘑菇运行时隐藏，已采节点当日存档去重、次日再生，新素材可堆叠并沿用炼药/NPC接口。
- **依赖 / 应用**：三份符文石 Actor、既有游泳水面标签、Biomes 蘑菇01/02与 Corals2 Shells_Shell1/2/3_SM 及其材质贴图；不重复上传第三方素材。应用源码和独立配置后重新编译并重开项目；产区在运行游戏时生成，编辑器地图不改写。锚点名、坐标、配置、存档与生成条件详见[产区说明](Docs/Element_Production_Regions_2026-10-28.md)。
- **验证 / 未验证**：完成符文石与输入地图的只读调查，文件/源码范围核对；UE5.8.3 Win64 UHT 和最终源码编译成功（27.08秒），DLL 链接/元数据成功（3.55秒），项目已重新打开并确认目标连接。首轮 TObjectPtr 遍历错误已修正，保留原采集效果浮点截断警告。按用户要求没有启动新 PIE、采集/游泳/换日或自动游戏测试，实际生成数量、视觉、可达性与存档/炼药组合待用户验收。
- **上传状态**：已上传 main，功能提交 `e3fb876`，远程 SHA 已核对；首次 fetch 网络超时、完成后重试成功，原有未跟踪 Config/DefaultInput.ini 保持原位且未提交。补记见批次11。

## 2026-10-28-09：补记 UE 模板控制上传结果

- **目的 / 基线 / 前置**：补记批次08，基于功能提交 `aee4c95`。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md；没有功能、依赖或应用步骤变化。
- **验证**：推送成功，远程 main 完整 SHA `aee4c95cde5b37fadfd3a9ccf69a0343b2a5151b` 与本地一致；编译、链接、输入依赖加载和 PIE 初始化见前批。
- **未验证 / 保留**：按用户要求停止自动游戏操作，实际控制由用户自己测试。本文档提交的推送结果以最终远程 SHA 核对为准。

## 2026-10-28-08：第一、第三人称恢复 UE 模板控制方式

- **目的 / 基线 / 前置**：用户反馈前批相机与移动配合异常，要求使用 UE 自带模板、不自设计；基于 main `25013cb`，前置批次06/07，保留 C 找人、V 切换与上帝视角。
- **文件 / 类型**：修改 Source/demo3_UE58/ForestIsometricPlayer.h/.cpp、Docs/Three_View_Controls_2026-10-28.md；新增 Docs/Native_Template_Controls_2026-10-28.md；修改本记录。无资产、地图、配置或存档格式变更。
- **行为**：第一/第三人称接入 UE5.8 自带 TP_FirstPerson / TP_ThirdPerson 模板的 Enhanced Input、Controller 和 CharacterMovement 流程；删除这两种视角的逐帧手写转头/强制角色旋转。第一人称复用原 FirstPersonCamera、角色随控制器朝向；第三人称使用居中弹簧臂跟随，镜头自由环绕、角色朝移动方向自动转身，取消自定义肩偏移/滚轮缩放。
- **依赖 / 应用**：复用现有 Witch_House/Demo/FirstPerson/Input 下 IMC_Default、IA_Move/IA_Look/IA_Jump，不重复添加已有映射；输入资产类型已读回。同步两份源码后重新编译、重新打开项目；历史说明入口已注明本批替代，详见[模板接入说明](Docs/Native_Template_Controls_2026-10-28.md)。
- **验证 / 未验证**：UE5.8.3 Win64 Development Editor UHT/源码编译通过；最终源码编译 8.37 秒，DLL 链接/元数据写入成功（3.85 秒）。重开并启动 PIE，日志确认四项模板输入依赖加载。Slate 发送 V 未导致模式切换，不能作为切换验证；用户明确“测试我自己来”后停止自动操作，实际按键、三视角手感、相机/菜单/游泳组合由用户验收，保持游戏运行。
- **上传状态**：已上传 main，功能提交 `aee4c95`，远程 SHA 已核对；未跟踪 Config/DefaultInput.ini 保持原位且未提交。补记见批次09。

## 2026-10-28-07：补记三视角及此前本地批次上传结果

- **目的 / 基线 / 前置**：补记批次 2026-10-28-03/04/05/06 上传结果，基于功能提交 `3ab1bf9`。
- **文件 / 类型 / 应用**：仅修改 CHANGELOG.md，无新增功能、依赖或应用步骤；源码和操作说明见批次06。
- **验证**：推送成功，远程 main 完整 SHA `3ab1bf94a72d6d81960ce87840fd32b6a0a14286` 与本地一致，同时包含此前待上传的 `8eec735`、`1203aea`、`410a29b`。三视角编译/链接、PIE 初始化和属性读回见前批。
- **未验证 / 保留**：实际按键和三视角手感等人工验收边界沿用前批；原有未跟踪 Config/DefaultInput.ini 保持原位、未提交。本文档提交的推送状态以最终远程 SHA 核对为准。

## 2026-10-28-06：C 找人、V 三视角与独立移动控制

- **目的 / 基线 / 前置**：基于 main `410a29b`、相机批次 2026-10-28-01/05；C 找人，V 循环上帝/第一/第三人称。保留已有三笔本地提交与未跟踪 DefaultInput.ini。
- **文件 / 类型**：修改 Source/demo3_UE58/ForestIsometricPlayer.h/.cpp、ForestNPCInteraction.cpp；新增 Docs/Three_View_Controls_2026-10-28.md；修改本记录。无资产、配置或存档格式变更。
- **行为**：上帝视角屏幕方向移动、身体朝速度转向，右键观察和五秒空闲回正；第一/第三人称鼠标直接转头，W/S 沿水平视线前后移动，A/D 横移。第一人称眼高隐藏本人身体，第三人称右肩跟随/碰撞避障/独立滚轮距离。斜向限速；菜单/地图及失焦停止手动移动/转头，关闭菜单恢复对应鼠标模式；忽略捕获切换首帧位移。
- **冲突处理 / 应用**：三视角组件运行期间禁用导入 Pawn 的模板输入，统一处理移动、转头和跳跃，原背包数据/独立 B/E/M 组件保留；NPC 导航不再重复写入三视角玩家的朝向。应用三份源码后重新编译并重新打开项目；依赖和验收点见[操作说明](Docs/Three_View_Controls_2026-10-28.md)。
- **验证 / 未验证**：UE5.8.3 Win64 Development Editor 最终 UHT/源码编译（-NoLink）成功（33.19 秒），仅保留既有采集源码浮点截断警告；用户保存关闭编辑器后 DLL 链接、元数据写入成功（Result: Succeeded，3.50 秒）。重新启动 DemoMap 并成功进入 PIE，运行组件读回 Overhead / 5 秒 / 第三人称 400，确认新模块已加载。源码差异检查通过；C/V 实际按键、三视角移动手感、避障、找人/菜单/游泳组合仍待人工验收。
- **上传状态**：已上传 main，功能提交 `3ab1bf9`，远程完整 SHA 已核对；补记见批次07。

## 2026-10-28-05：右键观察防误释放与五秒无操作回正

- **目的 / 基线 / 前置**：修正右键旋转可能提前结束、松开即回正的问题；基于 main `1203aea`，相机前置批次 2026-10-28-01。保留已有两笔本地提交及未跟踪 DefaultInput.ini。
- **文件 / 类型**：修改 Source/demo3_UE58/ForestIsometricPlayer.h/.cpp；新增 Docs/Camera_Idle_Return_2026-10-28.md；修改本记录。无资产或配置变更。
- **行为**：使用 Slate 实际右键状态判断释放，取消控制器释放事件及逐帧光标强写；松开保留角度，连续五秒无操作后平滑回到初始方向。鼠标/键盘操作、持续按键重置计时，菜单/全图期间暂停；保留滚轮距离。CameraReturnIdleSeconds 默认 5 秒。
- **依赖 / 应用**：同步两份源码并编译，重新加载 DLL；沿用原组件和地图，无删除或迁移。详见[说明](Docs/Camera_Idle_Return_2026-10-28.md)。
- **验证 / 未验证**：本次 UE5.8.3 Win64 UHT、最终源码编译通过；首次链接被运行中编辑器占用 DLL 阻挡。用户保存关闭后重新构建成功（Result: Succeeded，2.47 秒），下次打开项目加载新 DLL。未启动 PIE，旋转手感、计时及菜单切换待游戏内验收；源码差异与增量同步已检查。
- **上传状态**：待上传；制作前 fetch 因 GitHub 连接重置失败。





## 2026-10-28-04：修复纸页首帧绘制断言崩溃

- **目的 / 基线 / 前置**：修复批次2026-10-28-03（本地提交 `8eec735`）引入的启动游戏即崩溃；以本批覆盖该版本。
- **文件 / 类型**：修改 Source/demo3_UE58/ForestUITheme.cpp、Docs/Adaptive_Paper_2026-10-28.md、本记录；无资产或配置变化。
- **原因 / 修正**：两份最新本地崩溃报告均指向SForestPaperBorder::OnPaint闭合边框时TArray自身元素引用追加的CheckAddress断言。改为先把首点复制到独立局部变量，再追加到数组，保留按尺寸绘制背景。
- **依赖 / 应用**：同步cpp并重新编译，关闭旧编辑器进程后加载新DLL；保留前批h文件。不要使用前批未修正版运行。
- **验证 / 未验证**：崩溃调用栈与UE本机TArray检查源码吻合；修正后Win64 Development Editor编译链接成功（4.97秒）。按用户此前要求未启动新的PIE，运行恢复仍待用户验证。
- **上传状态**：待上传；前批GitHub网络失败，当前先修复本地项目。

## 2026-10-28-03：按纸页实际尺寸重绘公共背景

- **目的 / 基线 / 前置**：修正所有纸页背景与文字范围不一致；遵照用户要求按UI尺寸重新设计同风格背景，基于main `4dc6b89`，前置2026-10-28-01/02。
- **文件 / 类型**：修改 Source/demo3_UE58/ForestUITheme.h/.cpp；新增 Docs/Adaptive_Paper_2026-10-28.md；修改本记录。无资产删除或配置变化。
- **行为**：背景以当前Slate局部宽高实时绘制暖纸渐变、细纸边与植物装饰，不再直接使用原PNG；共享文字安全区左右至少16/上下14，边框、装饰和子内容约束在同一容器。既有更大边距与窗口响应布局保留。
- **依赖 / 应用**：合并两份源码并重新编译；已有SForestPaperBorder界面自动生效。旧PNG保留，元素图标依赖不变。各界面尺寸及未验证边界见[适配说明](Docs/Adaptive_Paper_2026-10-28.md)。
- **验证 / 未验证**：Windows UE5.8.3 Development Editor编译链接成功（13.84秒）；未启动新PIE，实际DPI、长文与不同窗口下的显示由用户验收。
- **上传状态**：待上传；推送并核对远程SHA后补记。

## 2026-10-28-02：补记 Dreamscape 增量上传结果

- **目的 / 基线 / 前置**：补记批次 2026-10-28-01，基于功能提交 `e1a1e27`。
- **文件 / 类型**：仅修改 CHANGELOG.md；无额外应用步骤、功能文件或依赖变化。
- **验证**：功能与两份地图的 Git LFS 对象已推送；远程 main 完整 SHA `e1a1e271e45e89ebef649b029ed2780b0e5ebb45` 与本地一致。合并源码编译成功，编辑器已重新打开并确认目标项目 MCP 连接。
- **未验证 / 保留**：沿用前批未做新 PIE 和打包的边界；原有未跟踪 Config/DefaultInput.ini 保持原位、未提交。本条推送结果以最终远程 SHA 核对为准。

## 2026-10-28-01：Dreamscape 主地图、ChengYi 俯视角色与交互修正

- **目的 / 基线 / 前置**：汇总本地尚未发布的场景与操作更新；完整 demo3_UE58 1.5、UE 5.8.3，基于 main `ac8142b`，前置截至 2026-10-27-15。已先快进同步远程界面更新，并三方合并本地采集修改，保留远程居中字条及炼药/NPC界面修订。
- **新增源码**：Source/demo3_UE58/ForestIsometricPlayer.h/.cpp、ForestMinimap.h/.cpp。
- **修改源码 / 配置**：Source/demo3_UE58/ForestAlchemy.cpp、ForestHarvestMagic.h/.cpp、ForestNPCSetupLibrary.cpp；Config/DefaultEngine.ini 仅三个默认地图/模式路径。
- **新增资产**：Content/ForestMigration 下角色/模式蓝图、Dreamscape_Gameplay.umap、小地图纹理；Content/DreamscapeSeries 下修改后的 DemoMap.umap、两个预览 Pawn 蓝图、三份植被主材质（相对本增量仓库为新增）；Content/Forest/Camera/MPC_ForestCameraOcclusion.uasset；Content/Characters/Swimming/AS_Swimming.uasset。完整路径及 SHA256 见 [文件清单](Docs/Dreamscape_Upload_2026-10-28_files.json)。地图采用既有 Git LFS 规则。
- **文档**：新增 Docs/Dreamscape_Upload_2026-10-28.md、对应清单、Dreamscape_Migration_2026-10-27.md、Minimap_and_Mushroom_Orientation_2026-10-27.md、Camera_Roof_Input_FX_2026-10-28.md；修改 README.md 与本记录。
- **行为**：DemoMap 默认启动、ChengYi 固定俯视移动、右键拖动观察并松开回正、滚轮缩放；M全图及NPC/小屋定位；玩法/NPC迁移；蘑菇朝上且不挡玩家/NPC，删除39个独立菌盖Actor后保留872个采集对象；屋顶专用遮挡；移除前段漩涡/尘粒，保留后段光效；修正预览Pawn的EnableInput Controller参数。
- **依赖 / 应用**：先备份并准备匹配第三方素材；LFS下载地图，按原路径应用清单，合并配置后重新编译。保留原Demo_Day与源蘑菇网格；不上传完整Dreamscape/ChengYi/Witch_House素材包、存档、缓存或二进制程序。已有未跟踪DefaultInput.ini保持原位且不纳入本次提交。详见 [应用与边界](Docs/Dreamscape_Upload_2026-10-28.md)。
- **本次验证**：三方合并无冲突；Windows UE5.8.3 Development Editor UHT、源码编译及链接成功（Result: Succeeded，29.20秒）。上传前逐文件同步/哈希、差异及凭据检查；保留原有浮点截断编译警告。
- **历史 / 未验证**：迁移、小地图早期PIE及蓝图编译读回见各说明；按用户要求本批不启动新PIE。最终相机、家具遮挡、采集粒子、碰撞、游泳与界面合并组合的运行测试及打包仍由用户验收。
- **上传状态**：已上传 main，功能提交 `e1a1e27`，远程完整 SHA 已核对；补记见批次 2026-10-28-02。

## 2026-10-27-15：补记28号字条上传结果

- **目的 / 基线 / 前置**：补记批次14，基于功能提交 `5f98c8c`。
- **文件 / 类型 / 应用**：仅修改CHANGELOG.md，无依赖或应用步骤变化。
- **验证**：推送成功，远程main完整SHA `5f98c8ca2ff8d573eba314f2a2c05e8993f643ea` 与本地一致；编译、同步与离线样例验证见前批。
- **未验证**：沿用前批原生DPI与实机阅读边界，未启动UE。

## 2026-10-27-14：两张居中字条正文提高到28号

- **目的 / 基线 / 前置**：回应用户正文仍小；基于main `54ddf94`，前置批次12/13。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.cpp、ForestNPCInteraction.cpp；Docs/Item_Emergence_Preview.html/.jpg、NPC_Travel_Centered_Preview.html/.jpg、HarvestMagic_2026-10-13.md、NPC_Finder_UI_2026-10-14.md；本记录。
- **行为**：物品涌现/交付后的引路故事正文22→28，常规行进框高400→480；保留居中、大字不整体缩小、窄窗高度限制。其他界面和游戏逻辑不变。
- **依赖 / 应用**：合并两份cpp并编译，沿用主题/PNG及前序声明，无地图/配置/存档变化。
- **验证**：本次Mac UE5.8源码编译与链接成功；源码同步、差异检查；物品预览三尺寸样本在视口内，引路预览1280×720/800×600样例28px且完整可见；更新截图。
- **未验证**：未开UE/PIE；实际DPI、移动阅读、长故事和极矮窗口仍待验收。HTML字号像素不等同于Slate物理像素。
- **上传状态**：已上传main，功能提交 `5f98c8c`，远程完整SHA已核对。

## 2026-10-27-13：补记字条居中修订上传结果

- **目的 / 基线 / 前置**：补记批次12，基于功能提交 `82ce2e0`。
- **文件 / 类型 / 应用**：仅修改CHANGELOG.md，无依赖与应用步骤变化。
- **验证**：推送成功，远程main完整SHA `82ce2e0e43b407f0fdf75eda7cbabc9a0aa029d3` 与本地一致；源码编译/同步及离线居中检查见前批。
- **未验证**：沿用前批原生DPI、遮挡和运行验收边界，未启动UE。

## 2026-10-27-12：物品涌现与交付后的NPC引路故事居中

- **目的 / 基线 / 前置**：按用户明确位置与入口，将两张字条居中；main `03bfd46`，前置批次09/10。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.cpp、ForestNPCInteraction.cpp；Docs/Item_Emergence_Preview.html、Item_Emergence_Preview.jpg、HarvestMagic_2026-10-13.md、NPC_Finder_UI_2026-10-14.md；本记录。
- **新增**：Docs/NPC_Travel_Centered_Preview.html、NPC_Travel_Centered_Preview.jpg，独立展示交付物品后的引路文本。
- **行为**：物品涌现Overlay垂直居中、对称24边距；NPC Travelling故事页也居中，保留既有大字、尺寸和鼠标穿透。普通对话/附近提示原位置保留，不改交付、AI、寻路或退款。
- **依赖 / 应用**：合并两份cpp并编译，沿用纸页PNG及前批Widget声明，无地图/配置/存档变更。旧顶部/底部展示为历史，以本批独立预览为准。
- **验证**：Mac UE5.8源码编译与链接成功；源码同步、差异检查；两张离线字条三尺寸中心差值均0且在视口内，保存对应截图。
- **未验证**：未开UE/PIE，原生DPI、实际遮挡与行进切换待实机验收；截图为离线样例。
- **上传状态**：已上传main，功能提交 `82ce2e0`，远程完整SHA已核对。

## 2026-10-27-11：补记物品涌现与NPC引路界面上传结果

- **目的 / 基线 / 前置**：补记批次09/10；基于 `5243a1d`，包含 `2a74fd2`。
- **文件 / 类型 / 应用**：仅修改CHANGELOG.md，无额外应用步骤和依赖变化。
- **验证**：首次上传因LFS锁检查域名解析超时失败；本次无LFS资产变更，仅对推送命令临时禁用该远程锁检查后成功，未修改仓库配置。远程main完整SHA `5243a1d1d67a247026333ec7d55e09e105eda901` 与本地一致，并包含两批功能。源码编译/同步/离线预览验证见前批。
- **未验证**：未打开UE/PIE，沿用两批原生DPI、焦点、实际背包/移动/退款验收边界。

## 2026-10-27-10：修复消耗物品寻找NPC的界面尺寸与字号

- **目的 / 基线 / 前置**：继续修复用户指出的选人/交付/行进UI问题；基于本地批次09提交 `2a74fd2`，依赖前序NPC寻找与共享纸页主题。
- **修改**：Source/demo3_UE58/ForestNPCInteraction.h/.cpp；Docs/NPC_Finder_Preview.html、NPC_Finder_Preview.jpg、NPC_Finder_Preview_800.jpg、NPC_Finder_UI_2026-10-14.md、HarvestMagic_2026-10-13.md；本记录。后者补记用户已确认批次09入口。
- **新增**：Docs/NPC_Finder_Payment_Preview.jpg、NPC_Finder_Travel_Preview.jpg。
- **行为**：取消整体缩小，按Slate可用尺寸布局；选人/物品卡换行，交付页窄窗上下排列，按钮独立保留，文字至少18、描述/故事22；行进纸页扩大且保持鼠标穿透。共享对话宿主跟随可用尺寸，但原对话字号/逻辑保留。
- **依赖 / 应用**：合并两份源码编译，沿用纸页/元素PNG；无资产、配置、存档变更。详细行为与边界见NPC_Finder_UI追加说明。
- **验证**：Mac UE5.8 UHT、源码/链接成功；两份源码同步、差异检查；Actor扣物品/寻路/退款逻辑与基线逐字一致；离线四尺寸无横向越界、交付按钮在面板内，演示手动选物与生成目标故事切换通过。
- **未验证**：未开UE/PIE；原生DPI/焦点/长内容及实际扣料、移动、退款待实机验收，HTML不是游戏运行测试。
- **上传状态**：已上传main，本批功能提交 `5243a1d`，同时包含批次09 `2a74fd2`；远程完整SHA已核对。

## 2026-10-27-09：修复物品涌现提示的固定小框

- **目的 / 基线 / 前置**：针对“涌现时框特别小”追查发现物品提示被锁620×160；基于main `9cd8fa4`，前置采摘炼化与纸页主题。此前两批修的是不同界面。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.h/.cpp；Docs/HarvestMagic_2026-10-13.md；本记录。
- **新增**：Docs/Item_Emergence_Preview.html、Item_Emergence_Preview.jpg。
- **行为**：仅调整“魔法书捎来一件小物 / 获得：名称·属性”提示。移除固定视口尺寸和一次性物理像素定位；全视口Slate锚定，宽度上限960随窗口更新，高随文案展开。标题18/正文22，保留AI、入包、8秒时长与鼠标穿透。
- **依赖 / 应用**：合并两份源码编译，沿用纸页主题/PNG；无资产、配置、存档改动，不修改合成台/推演页或旧锅蓝图。
- **验证**：本次Mac UE5.8 UHT、源码编译和链接成功；源码同步与差异检查；离线样例三尺寸框随文案增高、文本在视口内且无横向越界。
- **未验证**：未开UE/PIE；用户已确认物品名称/属性/描述入口，原生DPI/连续回复/最长文案和极矮窗口待运行验收。截图非引擎；极端窗口可通过背包查看完整描述，本提示未加交互滚动。
- **上传状态**：已上传main，功能提交 `2a74fd2`，随批次10一并推送且远程HEAD祖先关系已核对。

## 2026-10-27-08：补记常规字号放大上传结果

- **目的 / 基线 / 前置**：补记2026-10-27-07，基于功能提交 `c2a3a61`。
- **文件 / 类型 / 应用**：仅修改CHANGELOG.md，无依赖或应用步骤变更。
- **验证**：推送成功，远程main完整SHA `c2a3a61d598699c2922e7a58bdabdb4d7c09e885` 已核对；编译与三尺寸离线检查见前批。
- **未验证**：沿用前批原生字体/DPI与运行验收边界，未启动UE。

## 2026-10-27-07：放大合成台与结算页常规字号

- **目的 / 基线 / 前置**：用户明确正常窗口下字也小；基于main `9eb3e29`，前置2026-10-27-05/06。
- **修改**：Source/demo3_UE58/ForestAlchemyUI.cpp；Docs/Brew_Result_Preview.html、Brew_Result_Preview.jpg、Brew_Result_Adaptive_800.jpg、Daily_Arcana_Brewing_Preview.html、Brew_Result_2026-10-27.md；本记录。
- **行为**：直接放大正常字号，Slate普通正文14→18、推演18→22、按钮13→18，小字至少18；按钮上下内边距增加。保留换行/滚动与固定操作区，不改共享主题及其他界面。
- **依赖 / 应用**：合并一份源码并编译；沿用主题字体与前批布局，无配置/资产/存档迁移。
- **验证**：本次Mac UE5.8源码编译与链接成功；源码同步/差异检查；离线结算三尺寸均保留故事22px/按钮18px、继续按钮在窗口内且无横向越界；更新截图。
- **未验证**：未开UE/PIE；原生DPI与实际阅读仍需验收。字号不是物理像素，HTML截图不替代Slate实机。
- **上传状态**：已上传main，功能提交 `c2a3a61`，完整远程SHA已核对。

## 2026-10-27-06：补记自适应修复上传结果

- **目的 / 基线 / 前置**：补记2026-10-27-05；基于功能提交 `7a6e01a`。
- **文件 / 类型 / 应用**：仅修改CHANGELOG.md，无额外依赖或应用步骤。
- **验证**：首次推送连接中断，重试成功；远程main完整SHA `7a6e01a7a6f48c645f80be81191657991d21355e` 已核对。源码编译和离线预览验证见前批。
- **未验证**：沿用前批原生UI、DPI与运行验收边界，未启动UE。

## 2026-10-27-05：修复合成台与结算页窗口自适应

- **目的 / 基线 / 前置**：修复固定画布整体缩放和预览只按宽度缩放；基于main `e8c05e8`，前置2026-10-27-03/04。
- **修改**：Source/demo3_UE58/ForestAlchemy.h、ForestAlchemyUI.cpp；Docs/Brew_Result_Preview.html、Brew_Result_Preview.jpg、Daily_Arcana_Brewing_Preview.html、Brew_Result_2026-10-27.md；本记录。
- **新增**：Docs/Brew_Result_Adaptive_800.jpg（离线窄窗截图）。
- **行为**：按实际Slate逻辑宽高调整页面，保留正文大小；低于900宽度纵向重排，选择/工具/操作按钮可换行；内容滚动、底部按钮独立保留。布局变化不重置选料/确认/AI请求。不修改其他界面。
- **依赖 / 应用**：合并两份源码并编译，沿用纸页主题及PNG，无资产/配置/存档变更。详见原接入说明追加的自适应修正节。
- **验证**：本次Mac UE5.8 UHT、源码编译和链接成功；两份源码同步、差异检查；离线结算预览四尺寸均无横向越界、继续按钮均在视口内，保存800/1280宽截图。
- **未验证**：未打开UE/PIE；原生DPI、多屏、实际输入/滚动/缩放仍需运行验收；截图为HTML，非Slate实机。布局阈值切换会重置滚动位置。
- **上传状态**：已上传main，功能提交 `7a6e01a`，远程完整SHA已核对。

## 2026-10-27-04：补记封瓶结算与推演上传结果

- **目的 / 基线 / 前置**：补记2026-10-27-03；基于功能提交 `1b3756e`。
- **文件 / 类型**：仅修改CHANGELOG.md，无额外应用步骤或依赖变更。
- **验证**：功能推送成功，远程main完整SHA `1b3756e47cbd9390d57e9337a3814d4a8e8e8fd4` 与本地一致；最终源码编译成功、差异检查通过。
- **未验证**：沿用前批未做UE/PIE、真实AI和故障恢复运行验收的边界；截图为离线预览。

## 2026-10-27-03：封瓶后显示偏离结果并接入世界推演

- **目的 / 基线 / 前置**：按用户要求将偏离面板从调配操作移到封瓶后，与推演同时显示；基于main `70e93b3`，前置2026-10-27-01/02。
- **修改**：Source/demo3_UE58/ForestAlchemy.h/.cpp、ForestAlchemyUI.cpp；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/AlchemyGameplaySubsystem.cpp；Docs/Daily_Arcana_Brewing_Preview.html；本记录。
- **新增**：Docs/Brew_Result_2026-10-27.md、Brew_Result_Preview.html、Brew_Result_Preview.jpg。
- **行为**：封瓶确认扣料并保存成品；结果页并排显示药性/偏离/评级与推演。共享AI接口读取冻结委托、成品、背景和记忆，失败/超时显示本地记录；阅读后点击继续才换天。存档保存未读结果并防止迟到回调覆盖、重复扣料/推进。违约计算保留原判定、补齐指标。
- **依赖 / 应用**：合并4份源码并编译，沿用主题PNG、插件、关卡；无二进制资产/配置覆盖或删除。详见[接入与验证边界](Docs/Brew_Result_2026-10-27.md)。旧预览截图为历史版本。
- **验证**：本次Mac UE5.8源码/UHT/链接成功；文件同步、差异检查；离线等待/完成/失败三态及整页截图；评级分支与恢复路径源码审查。
- **未验证**：未开UE/PIE，未做真实AI联调、存读档/并发故障运行测试或打包。生成风格/字数仅为提示约束；未新增实际地图后果、奖励或完整元素库存存档。截图非Slate实机。
- **上传状态**：已上传main，功能提交 `1b3756e`，远程完整SHA已核对。

## 2026-10-27-02：补记大牌与夜间合成台上传结果

- **目的 / 基线 / 前置**：补记2026-10-27-01；基于功能提交 `6ea058e`。
- **文件 / 类型**：仅修改 CHANGELOG.md。
- **验证**：功能推送成功，远程 main 完整SHA与本地功能提交一致，差异检查通过。
- **应用 / 未验证**：无额外文件；沿用前批全部应用步骤、依赖与未做UE运行验收的限制。

## 2026-10-27-01：今日大牌背包、药瓶抽牌与夜间合成台

- **基线 / 前置**：main `9b90c83`，前置纸页主题、采摘小物、委托与世界日；完整demo3_UE58 1.5。
- **新增**：Source/demo3_UE58/ForestAlchemy.h、ForestAlchemy.cpp、ForestAlchemyUI.cpp；Config/DefaultForestAlchemy.ini；Docs/Daily_Arcana_Brewing_2026-10-27.md、Daily_Arcana_Brewing_Preview.html、Daily_Arcana_Brewing_Preview.jpg。
- **修改**：Source/demo3_UE58/ForestHarvestMagic.h/.cpp、PotionMimicWorldSubsystem.h/.cpp；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Private/DailyMushroomSubsystem.cpp；本记录。
- **行为**：背包新增今日大牌页；拿起现有药瓶本地随机抽22张大牌，每瓶每天一次、允许重复牌型，持久化逐瓶领取记录。开始游戏/换天查找室内出生点。E开夜间合成台，按原型栏目放入大小牌、调序、移除、额度/槽位/库存限制和本地试算，不显示3D轴。
- **封瓶**：二次确认后扣槽内材料/大牌、保存成品数值并换天；新日恢复药瓶、清空旧牌、回小屋。增加换天保存失败的回滚。成品为数值记录，未新增实体药剂、玛瑙奖励或NPC交付记忆。
- **依赖 / 应用**：合并9份源码/配置并编译，保留既有关卡、PlayerStart、小屋药瓶模型与共享主题PNG。无地图/蓝图/缓存覆盖。详见[接入说明](Docs/Daily_Arcana_Brewing_2026-10-27.md)。
- **验证**：本次UE 5.8 Mac Development Editor的UHT、编译、链接成功；源码同步、差异及凭据扫描；离线栏目预览截图。
- **未验证 / 边界**：未开UE/PIE，出生/拿瓶/读档/扣料/换天仍需运行验收。夜间为面板阶段，不改天空；沿用既有评分未重新平衡，旧元素背包未增加完整数量存档。截图非引擎实机。
- **上传状态**：已上传 main，功能提交 `6ea058e`，远程完整SHA已核对。

## 2026-10-14-09：补记NPC寻找自适应界面上传结果

- **目的 / 基线 / 前置**：补记批次 2026-10-14-08，基于功能提交 `6a110a6`。
- **文件 / 类型**：仅修改 CHANGELOG.md，补齐上传状态。
- **验证**：推送成功，远程 main 完整 SHA 与本地功能提交一致；工作区差异检查通过。
- **应用 / 未验证**：无额外文件；沿用前批依赖、应用方式与运行限制，未启动UE。

## 2026-10-14-08：NPC寻找纸页界面与窗口自适应

- **目的 / 基线 / 前置**：用户确认三阶段预览并要求自适应尺寸；基于 main `4d8b4ab`，前置 2026-10-14-06/07。
- **修改**：Source/demo3_UE58/ForestNPCInteraction.h/.cpp；Content/UI/ForestUI.uss（设计清单）；本记录。
- **新增**：Docs/NPC_Finder_Preview.html、NPC_Finder_Preview.jpg、NPC_Finder_Preview_800.jpg、NPC_Finder_UI_2026-10-14.md。
- **行为**：人物三选一带头像空框；支付从文字下拉改为物品格与右侧详情，手动选择后启用交付；移动故事独立成纸页。头像后续由游戏截图补充。既有AI、费用、路线和退款逻辑保留。
- **尺寸**：SScaleBox按实际可用宽高等比缩小、限制最大尺寸、留24 Slate单位边距；物品和详情可滚动。找人与交付居中，移动/对话靠下。本批不修改其他界面的尺寸策略。
- **依赖 / 应用**：合并两份源码并编译；沿用前批共享主题与两张PNG，不改地图/存档。详细说明见 [NPC寻找界面](Docs/NPC_Finder_UI_2026-10-14.md)。
- **验证**：本次 Mac UE 5.8 Development Editor 编译、UHT与链接成功；离线预览已检查切换人物清空选择、选择物品进入叙事及四种窗口尺寸，无横向越界/按钮越界；源码与完整工程逐文件同步核对。
- **未验证**：未启动UE/PIE；截图为HTML离线预览，非Slate实机。游戏内DPI/点击命中/长内容/费用与退款仍待运行验收。
- **上传状态**：已上传 main，功能提交 `6a110a6`，远程完整 SHA 已核对。

## 2026-10-14-07：补记纸页主题上传结果

- **目的 / 基线 / 前置**：补记批次 2026-10-14-06；基于功能提交 `9ab81f5`。
- **文件 / 类型**：仅修改 CHANGELOG.md，补齐上传状态。
- **验证**：功能提交推送成功，远程 main SHA 与本地功能提交一致。
- **应用 / 未验证**：无额外文件，沿用前批依赖、应用步骤与全部运行/美术限制；未启动UE。

## 2026-10-14-06：纸页主题、紧凑背包与手绘元素标记

- **目的 / 基线 / 前置**：按用户参考图修订原深色 Slate UI，并纠正被否定的未发布平面卡片方案。基于 main `9980c58`，前置 2026-10-14-04/05。
- **新增**：Source/demo3_UE58/ForestUITheme.h/.cpp；Content/UI/Textures/WoodlandPaper.png、ElementEmblems.png（运行素材）；Docs/UI_Reference_Warm.png（仅原图参考）、UI_Warm_Preview.jpg（HTML截图）、Warm_UI_2026-10-14.md（依赖、限制、生成提示词）。
- **修改**：Source/demo3_UE58/ForestNPCInteraction.cpp、ForestHarvestMagic.cpp/.h、demo3_UE58.Build.cs；Content/UI/ForestUI.uss；Docs/UI_Redesign_Preview.html、Slate_UI_2026-10-14.md；本记录。
- **行为**：统一暖棕文字/纸底/橄榄绿操作，实际Slate容器接纸页贴图；背包改为四列紧凑格子、右侧说明，三种元素用水彩通用图标。手动选择、描述、支付与原有玩法保留；炼药仍保留原蓝图布局。
- **依赖 / 应用**：按相对路径合并六份源码及两张PNG，重新编译；Build.cs将PNG作为NonUFS松散文件分发。USS仅设计清单。无地图、存档、缓存或编译产物，未覆盖本地地图。详见 [修订说明](Docs/Warm_UI_2026-10-14.md)。
- **验证**：本次 Mac UE 5.8 Development Editor 编译与链接成功；HTML离线视觉预览并保存截图；差异检查、JSON解析、源码同步校验通过。
- **未验证 / 完成度**：未启动UE/游戏，未做PIE、低分辨率、PNG运行加载与打包验收；截图不是Slate实机截图。暂无专属道具插画/头像/皮革分类页签，未达到参考图完整美术完成度。
- **上传状态**：已上传 main，功能提交 `9ab81f5`，远程完整 SHA 已核对。

## 2026-10-14-05：补记界面更新与新设计上传结果

- **目的 / 基线 / 前置**：补记批次 2026-10-14-04 的上传结果，基于功能提交 `b2d3b8b`。
- **文件 / 类型**：仅修改 CHANGELOG.md，补齐功能与设计文件的上传状态。
- **验证**：157 MB 地图 LFS 上传成功；远程 main 与本地功能提交完整 SHA 一致。本次差异检查与凭据模式扫描通过。
- **应用 / 未验证**：无需额外应用文件，沿用 2026-10-14-04 的依赖与运行验收限制。

## 2026-10-14-04：森林手札 Slate UI、DeepSeek 在线与追踪朝向

- **基线 / 前置**：main `21168d6`，完整 demo3_UE58 1.5，前置 2026-10-14-01/02。
- **修改**：ForestNPCInteraction.h/.cpp、ForestHarvestMagic.h/.cpp（均在 Source/demo3_UE58）；Content/Biomes/PNB_Enchanted_Forest/Map/Demo_Day.umap；本记录。
- **新增**：Docs/Slate_UI_2026-10-14.md；设计参考 Content/UI/ForestUI.uss 与 Docs/UI_Redesign_Preview.html（HTML 可在浏览器中直接打开）。USS 为 JSON 样式设计参考，目前源码未接入其加载，不代表运行界面与小样完全一致。
- **行为**：NPC 寻找、交谈、背包、采摘提示和采集 HUD 改用原生 Slate；炼药面板仅统一主题，仍保留蓝图布局。自动追踪按玩家实际 XY 移动方向平滑更新身体与视角。关卡管理器关闭离线模式。
- **Key**：仅本机环境变量配置，KEY.env 与凭据未收录。
- **历史验证（来自本地开发说明）**：Windows UE 5.8 Editor 编译与链接成功；项目启动和 Slate 常驻提示条已检查；DeepSeek 最小在线请求成功。
- **本次上传检查**：四份源码与地图和完整工程 SHA256 一致；USS JSON 解析通过；检查增量差异与凭据。本次未启动编辑器或重复运行验收。
- **未验证**：所有面板输入与点击、扣费/退款、追踪朝向、完整 NPC 在线对话和记忆总结仍需运行验收；炼药布局不是完整 Slate 重构。
- **应用 / 回退**：覆盖四份源码并编译，地图可仅合并管理器 Offline Test Mode=false；本机源码地图已有备份。详见新增说明。
- **上传状态**：已上传 main，功能与新设计提交 `b2d3b8b`，地图 LFS 已上传，远程 SHA 已核对。

## 2026-10-14-03：补记快捷键与 NPC 接入修复上传结果

- **目的 / 基线 / 前置**：补记 2026-10-14-01/02 上传；基于功能提交 `7b78843`。
- **文件 / 类型**：仅修改 `CHANGELOG.md`，补齐上一批已上传状态。
- **核对 / 应用**：`8bb0467` 与 `7b78843` 均已上传 main，远程 SHA 核对一致；无额外玩法文件，沿用前序批次应用步骤。
- **验证 / 未验证**：仅源码编译和链接通过，未运行验收；UE 保持关闭，不因发布记录而启动。

## 2026-10-14-02：补齐 B 入口与实际 NPC 控制器绑定

- **目的 / 基线 / 前置**：回应 B 仍不可用和 NPC 功能未绑定的反馈；基于已上传 `8bb0467`，前置 2026-10-14-01。
- **修改**：`Source/demo3_UE58/ForestNPCInteraction.h`、`.cpp`、`Source/demo3_UE58/ForestHarvestMagic.cpp`、`Docs/NPC_Finder_Fix_2026-10-14.md`；本记录同时补记上一批上传。
- **行为**：B 仅避让实际打开的 NPC 对话/找人面板，不因鼠标可见无声拒绝；主游戏世界每秒自动将三类现有 NPC 绑定到功能所用的 ForestRoadAIController，已有绑定跳过，排除玩家与子世界，保证 V 管理器存在。接管旧蓝图控制器占有但不删除资产或旧控制器。
- **依赖 / 应用**：合并三份源码并重编译；仍需既有导航/道路数据，不生成导航。原生控制器停用旧漫游计时器以避免两套移动争抢。说明见 [修复记录](Docs/NPC_Finder_Fix_2026-10-14.md)。
- **验证 / 未验证**：UE 5.8 Mac Development 编译、生成代码与链接通过；按用户要求 UE 保持关闭，未做运行与 UI 验收，不把编译当作场景接入验收。
- **上传状态**：已上传 main，功能提交 `7b78843`，远程 SHA 已核对。

## 2026-10-14-01：修复 V 入口、启动崩溃与手动选择代价物品

- **目的 / 基线 / 前置**：修复 V 无响应的初始化依赖并要求玩家明确选择交付物品；基于 main `90cec96`，前置采摘与寻路故事批次。
- **修改**：`Source/demo3_UE58/ForestNPCInteraction.h`、`.cpp`、`Source/demo3_UE58/ForestHarvestMagic.h`、`.cpp`、`Docs/NPC_Finder_2026-10-12.md`。
- **新增**：`Docs/NPC_Finder_Fix_2026-10-14.md`。
- **入口 / 兼容**：主游戏世界自动保证交互管理器存在，不依赖 NPC 原生控制器先生成；支持原蓝图 NPC 作为寻找目标及普通 AI 控制器交谈，排除未映射角色；E 不吞采摘输入。
- **物品选择**：确认页新增可用物品下拉列表，无默认项；未选择禁止确认，只扣明确选定的一件；库存变动要求重选，不自动替换。叙事继续使用实际消耗键和属性快照。
- **崩溃修复**：历史 PIE 日志定位直接创建抽象 UUserWidget 失败后访问空 WidgetTree；改为具体采摘提示控件子类，并检查创建结果。
- **应用 / 依赖**：合并四份源码后重编译，无二进制资产、地图或配置覆盖。详见 [修复说明](Docs/NPC_Finder_Fix_2026-10-14.md)。
- **验证 / 未验证**：UE 5.8 Mac Development 编译与链接通过；曾启动项目准备测试，收到用户禁止打开 UE 后关闭本次进程，未运行本批 PIE。V 界面、选择焦点、扣费/退款、导航、普通 NPC 停步恢复及真实 AI 仍待运行验收。
- **上传状态**：已上传 main，功能提交 `8bb0467`，远程 SHA 已核对。

## 2026-10-13-05：补记寻路故事更新上传结果

- **目的 / 基线 / 前置**：记录批次 2026-10-13-04 的发布；基于功能提交 `cb0d06a`。
- **文件 / 类型**：仅修改 `CHANGELOG.md`，补记已上传状态。
- **验证**：功能提交已推送至 main，本地与远端 SHA 一致；无需额外应用，验证与未验证项沿用 2026-10-13-04。

## 2026-10-13-04：寻路故事由交出物品主导

- **目的 / 基线 / 前置**：把临时路引占位替换为已交出物品带玩家找到已选 NPC 的故事；基于 main `6427a6e`，前置批次 2026-10-13-01 与 2026-10-13-02。
- **修改**：`Source/demo3_UE58/ForestTravelNarrativeSubsystem.h`、`.cpp`、`Source/demo3_UE58/ForestNPCInteraction.cpp`、`Docs/NPC_Finder_Emergent_Narrative_2026-10-13.md`。
- **提示词**：带路主体只允许原物品、其部件、连续变化后的形态；加入纽扣滚动的正例和新造衣袖的反例。传入名称、道具描述、目标 NPC 和固定属性；第二人称短故事，不再生成新路引名称。
- **接入 / 兜底**：沿用扣费后共享 AI 请求与行进 HUD；只解析 narrative，显示名固定为消耗物品名；检查长度及物品/NPC 名，失败保留原物品直接引路的本地故事。迟到请求隔离和移动不阻塞逻辑保持。
- **应用 / 依赖**：合并三份源码并重编译，无蓝图、关卡或新特效资产。详见 [当前接入说明](Docs/NPC_Finder_Emergent_Narrative_2026-10-13.md)。
- **验证 / 未验证**：UE 5.8 Mac Development 编译与链接通过；未开 UE，未做 PIE 或真实 AI 质量验收。主体来源属于提示词约束，格式校验不等于完整语义校验。
- **上传状态**：已上传 main，功能提交 `cb0d06a`，远程 SHA 已核对。

## 2026-10-13-03：补记采摘魔法化形上传结果

- **目的 / 基线 / 前置**：确认批次 2026-10-13-02 的上传；基于 `4f757c6`，功能提交 `d5b8091`。
- **文件 / 类型**：仅修改 `CHANGELOG.md`，补记上传结果，不涉及玩法或资产。
- **核对**：功能与上传记录已推送至 main，远程 SHA 核对一致；工作区干净。
- **应用 / 验证 / 未验证**：无需应用额外功能文件，沿用 2026-10-13-02 的依赖、编译成功与未做 PIE/真实 AI 验收限制。

## 2026-10-13-02：采摘魔法化形、具象 AI 道具与可点击背包

- **目的 / 基线**：采摘后由魔法书炼出火/风/水，并化形成具象小物；基于 main `750a059` 与批次 2026-10-13-01。
- **新增**：`Source/demo3_UE58/ForestHarvestMagic.h`、`Source/demo3_UE58/ForestHarvestMagic.cpp`、`Docs/HarvestMagic_2026-10-13.md`。
- **修改**：`Source/demo3_UE58/ForestNPCInteraction.cpp`、`Source/demo3_UE58/demo3_UE58.Build.cs`。
- **接入**：WorldSubsystem 自动监听既有成功采摘后的 Backpack 增量，将新增蘑菇替换为“具象名称 · 火5/风3/水6”等条目；B 打开背包，点击条目查看道具描述；沿用原背包投料、扣费与退款。
- **AI / 数据**：复用共享 AI 接口，提示词为“具体物件 + 魔法异常”，返回名称与道具描述；元素/点数/三轴值/采摘日从每日表冻结。无 Key 或失败用本地具象道具；迟到响应不重建已移出物品。同属性同名记录防冲突。元数据账本保存描述与属性，不新增完整库存数量存档。
- **动效**：使用现有 MimicBook 模型和展开动作、封面发光、Portal、尘粒和元素粒子；短暂原料模型悬浮缩小消失；临时魔法书影像不移动房间原书。未新增褪色材质或专用特效资产。
- **依赖 / 应用**：合并四份源码后重编译；新增 Niagara 模块依赖；需要完整 1.5 工程已有 MimicBook、森林 FX 与 StarterContent 粒子。无需覆盖蓝图或地图。详见 [接入说明](Docs/HarvestMagic_2026-10-13.md)。
- **验证 / 未验证**：UE 5.8 Mac Development 源码编译与链接成功；未开 UE 编辑器，未做 PIE 视觉、背包点击、投料/退款、真实 AI 与网络回归。历史库存不批量转换，原有合成评分占位与每日可采限制不在本批实现。
- **上传状态**：已上传 main，功能提交 `d5b8091`，远程 SHA 已核对。

## 2026-10-13-01：寻找 NPC 的 AI 涌现路引叙事框架

- **目的 / 基线**：在玩家交付一个背包物品并自动寻找 NPC 时，按被消耗物品的元素和数值生成“临时路引名称 + 短叙事”；基于 main `bd567a4` 与批次 2026-10-12-03。
- **新增**：`Source/demo3_UE58/ForestTravelNarrativeSubsystem.h`、`Source/demo3_UE58/ForestTravelNarrativeSubsystem.cpp`、`Docs/NPC_Finder_Emergent_Narrative_2026-10-13.md`。
- **修改**：`Source/demo3_UE58/ForestNPCInteraction.h`、`Source/demo3_UE58/ForestNPCInteraction.cpp`、`Docs/NPC_Finder_2026-10-12.md`。
- **共享接口**：新子系统只负责输入快照、提示词、结构化 JSON 解析与本地兜底；网络调用复用 `UDialogueAIServiceSubsystem::RequestChatCompletion`，沿用 NPC 对话和世界后果功能的地址、模型与 Key，不复制 HTTP 实现。
- **输入 / 输出**：输入包含实际消耗物品、火/风/水元素、1–9 点数、三轴数值、目标 NPC、数值来源和占位标记；AI 严格输出 `item_name` 与 `narrative`。结果只是寻路期间的叙事，不新增背包物品或场景 Actor。
- **当前占位接线**：现有背包没有保存采摘时的元素快照。每日蘑菇暂按当前日表读取元素、点数和三轴值，并标为 `current_day_mushroom_table_placeholder`；无法解析的物品使用“未定形路引”，不猜测元素。后续只需向同一输入结构传真实快照。
- **运行规则**：扣费成功后立即显示确定性本地叙事并异步请求 AI；成功且 JSON 合格时替换显示。无 Key、网络失败、无效 JSON 时保留本地兜底。请求用递增 ID 隔离，取消或结束后迟到回复不会污染下一次寻找；叙事生成不阻塞移动、退款或到达后的对话。
- **验证 / 未验证**：UE 5.8 `demo3_UE58Editor Mac Development` 构建成功，`ForestTravelNarrativeSubsystem.cpp`、`ForestNPCInteraction.cpp` 与生成代码编译并链接通过。按约定未启动 UE 编辑器，未做 PIE UI、真实 DeepSeek、迟到响应和元素快照回归。
- **上传状态**：已上传 `main`，功能提交 `540e263`，远程分支已核对。

## 2026-10-12-03：一键寻找 NPC（交付物品代价）

- **目的 / 基线**：让玩家在正式游戏中用背包里的一件物品作为代价，指定一位森林 NPC 并让玩家角色自动寻路过去；基于 main `986dc9c` 与批次 2026-10-12-02。
- **修改**：`Source/demo3_UE58/ForestNPCInteraction.h`、`Source/demo3_UE58/ForestNPCInteraction.cpp`。
- **新增**：`Docs/NPC_Finder_2026-10-12.md`。
- **行为**：按 V 打开“要寻找谁？”面板，三选一（小说家/森林女巫、铁匠 Natta、传信人 Fawnia）；选中后进入第二页确认，显示需要交付 1 个物品以及本次将被扣除的具体物品名，背包为空时确认按钮禁用。点“确认交付并寻找”后才校验并扣费，点“返回”回到第一步且不扣费。校验通过后扣除物品，玩家沿导航自动走向目标，进入交互距离后停止移动并直接打开该 NPC 的对话。
- **校验顺序**：目标不存在 → 提示“这位 NPC 当前不在场景中，没有扣除物品。”；既不能直接交互又没有完整可达路径 → 提示“目前没有可到达这位 NPC 的完整路线，没有扣除物品。”两种情况都不扣费。完整路径判定使用 `FindPathToActorSynchronously(World, 玩家位置, 目标, InteractionRange*0.7, 玩家 Pawn)`，要求路径有效、非 Partial、路径点大于 1。
- **取消 / 退回**：行进中按 WASD 或 Esc 主动取消，已交付物品不退回；目标离开场景或路线中断时自动退回物品。行进期间每 1 秒重发一次 `SimpleMoveToActor`。
- **代价实现**：反射读取玩家 Pawn 的 `Backpack`（键 `FStrProperty`、值 `FIntProperty`），优先取仍在背包内的 `LastPicked`，否则按名称排序取第一个可用物品；数量大于 1 减 1，等于 1 移除该项；随后重建 `BackpackList` 并调用 `RefreshHUD`。不新增第二套库存。
- **输入 / 界面**：V 键绑定在本 Actor 输入组件上并设置 `bConsumeInput`，与既有 E 交谈并列；面板打开时切换为 UI 输入模式并恢复鼠标光标，结束或取消后还原。Esc 在面板内为返回/取消，在交谈窗口内仍为结束交谈。
- **验证 / 未验证**：UE 5.8 `demo3_UE58Editor Mac Development` 构建成功，末次编译 `ForestNPCInteraction.cpp` 并链接 `libUnrealEditor-demo3_UE58.dylib`（`Result: Succeeded`）；玩家蓝图 `BP_FirstPersonCharacter` 中确认存在 `Backpack`、`BackpackList`、`LastPicked`、`RefreshHUD`。按仓库约定未启动 UE 编辑器，未做 PIE 的界面显示、扣费、寻路中断与退回回归。
- **未包含**：三选一面板固定列出三位现有森林 NPC，未做动态 NPC 列表；代价物品只显示名称、无图标；未接入评分惩罚或元素禁用机制。详见 [一键寻找 NPC 说明](NPC_Finder_2026-10-12.md)。
- **上传状态**：已上传 `main`，功能提交 `a8e08e3`，远程分支已核对。

## 2026-10-12-02：工作台药瓶失活状态

- **目的 / 基线**：在不消耗、不替换为空瓶且不摔碎的情况下，让工作台药瓶具有明显的不可用状态；基于 main `7d98c51` 与批次 2026-10-12-01。
- **修改**：`Source/demo3_UE58/PotionMimicWorldSubsystem.h`、`Source/demo3_UE58/PotionMimicWorldSubsystem.cpp`、`Docs/PotionMimicFlight_2026-10-12.md`。
- **行为**：单瓶失活后退出 MimicBook 飞舞、缓动落回桌面并向一侧倾斜；液体三层流速、发光强度和对比度降低，颜色变为暗灰浑浊。恢复时还原原始材质、姿态、碰撞和飞舞资格。失活不替换空瓶模型，为后续“耗尽”保留独立状态。
- **接口**：支持按绑定序号、Actor 或全部七瓶切换失活；提供单瓶查询和失活数量查询，便于后续评分惩罚按元素或角色控制。
- **验证 / 未验证**：UE 5.8 `demo3_UE58Editor Mac Development` 构建成功；按用户要求未启动 UE 编辑器，未做 PIE 材质显示、倾斜落点与恢复回归。
- **上传状态**：已上传 `main`，功能提交 `0d3687d`，远程分支已核对。

## 2026-10-12-01：工作台七瓶与 MimicBook 飞舞联动

- **目的 / 基线**：让女巫房间炼药工作台上的七个药瓶升空飞舞，并与 MimicBook 的位置、移动速度和折叠状态联动；基于 main `e31f5d5`。
- **新增**：`Source/demo3_UE58/PotionMimicWorldSubsystem.h`、`Source/demo3_UE58/PotionMimicWorldSubsystem.cpp`、`Docs/PotionMimicFlight_2026-10-12.md`。
- **行为**：运行时按锅附近药瓶数量识别工作台七瓶，不控制架子、柜子和橱窗中的其他 107 瓶；无书时自动展示升空环绕，有书时围绕书飞行，书移动会加速，`isFolded` 折叠时回位、展开时再起飞；飞行碰撞临时关闭，回位恢复。
- **MimicBook 迁移**：本地演示蓝图没有独立运动曲线资产，本批迁移 Flying Movement、速度切换和直接位移的原则，以缓动、正弦浮动和错相环绕实现静态瓶子飞舞。
- **依赖 / 应用**：合并两份源码后重新构建 `demo3_UE58Editor`；子系统自动创建，无需覆盖女巫房间关卡。需要书控制时在房间放置 MimicBook Actor，或通过蓝图调用 `SetMimicBookActor`。
- **验证**：UE 5.8 `demo3_UE58Editor Mac Development` 构建成功；关卡 Actor 元数据复核工作台簇为七瓶。按用户要求未启动 UE 编辑器，未做 PIE 视觉、碰撞和折叠状态回归。
- **未包含**：药瓶资源没有碎片模型、破碎特效、药液贴花或玻璃音效，本批未实现摔碎表现；后续接口建议见说明文档。
- **上传状态**：已上传 `main`，功能提交 `0e1778a`，远程分支已核对。

## 2026-10-09-02：干锅确认换天、蘑菇小牌表与元素叙事

- **目的 / 基线**：把每日蘑菇绑定为火/风/水三种小牌元素，点数由本地随机数生成 1–9；干锅合成结果确认后进入下一天；NPC 委托叙事改用元素药性。基于 main `231c5ed`。
- **修改**：`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public/DailyMushroomSubsystem.h`、`Private/DailyMushroomSubsystem.cpp`、`Public/AlchemyGameplayTypes.h`、`Private/AlchemyGameplaySubsystem.cpp`；`Plugins/DialogueMemoryTable/README.md`；`Docs/DailyMushroomSystem_2026-10-09.md`。
- **行为**：每日蘑菇表行包含 `CardId`、`Element`、`PipValue`、`Value`、`Weight`、`Tags`，便于后续增加条件字段；蘑菇类型固定元素，天数只改变可用状态、1–9 点数和权重；`ConfirmDryPotSynthesis` 是换天入口；NPC Prompt 和委托 `ElementRequest` 使用火、风、水描述，不把牌当作世界实体。
- **验证 / 未完成**：静态检查待执行；未在 UE 5.8 编译，未把 `BP_FirstPersonCharacter` 的干锅确认和采摘节点接到新接口，未做 PIE 换天回归。
- **上传状态**：待上传。

## 2026-10-09-01：上传状态更正

- **更正**：每日蘑菇接口已由提交 [231c5ed](https://github.com/daddongoba/MagicForest/commit/231c5ed3c9b2436185fd1dda703a28d377416401) 上传到 `main`，远程 SHA 已核对。

## 2026-10-09-01：全局天状态与每日蘑菇数值接口

- **目的 / 基线**：为 demo3_UE58 1.5 增加可保存的全局“天”，让蘑菇可采摘集合和绑定的火/风/水数值按天稳定变化；基于 main `f6463a4`。
- **新增**：`Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/Public/DailyMushroomSubsystem.h`、`Private/DailyMushroomSubsystem.cpp`；`Docs/DailyMushroomSystem_2026-10-09.md`。
- **修改**：`Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp`、`Plugins/DialogueMemoryTable/Tools/validate_package.py`。
- **行为**：`WorldDayState` 保存当前天；`AdvanceDay` / `SetCurrentDay` 管理日期；19 种现有基础蘑菇每天得到稳定的可采摘状态和 `FAlchemyVector` 数值；NPC 记忆写入使用同一世界日。
- **原型核对**：桌面原型包含 22 张大牌、4 张宫廷牌、9 个委托和三轴数值，但没有每日蘑菇表；原型小牌目前由委托必需牌加随机 1–8 小牌生成。
- **验证 / 未完成**：插件静态包检查和差异检查待执行；未在 UE 5.8 编译，未修改二进制采摘蓝图，未完成蓝图接线、换天刷新和 PIE 验证。完整接线步骤见 [每日蘑菇系统说明](DailyMushroomSystem_2026-10-09.md)。
- **上传状态**：已上传 main，功能提交 [231c5ed](https://github.com/daddongoba/MagicForest/commit/231c5ed3c9b2436185fd1dda703a28d377416401)，远程分支已核对；本次叙事与换天修改另记于 2026-10-09-02。

## 2026-10-07-05：绑定完整 AI 人设与自动熟悉度升级

- **目的 / 前置**：修正森林 NPC 只有通用性格、未调用升级接口的问题；基于 2026-10-07-03，demo3_UE58 1.5。
- **映射**：forest_witch → novelist，natta → blacksmith，fawnia → operator。复制插件完整人设，保留场景名字与独立记忆 ID；继承基础语气、日常状态、背景、三层提示和触发关键词。
- **行为**：有效玩家消息发送前调用 AdvancePersonaFromPlayerText，三级优先，可直接升级，只升不降并立即保存；联网回复读取升级后层级。无 Key 的在线发送及无效输入不会触发升级。AI 请求失败不会回退已保存的升级，与原型先升级后请求一致。
- **文件**：Source/demo3_UE58/ForestNPCDialogueSubsystem.cpp、Docs/NPC_Dialogue_Integration_2026-10-07.md、CHANGELOG.md。
- **验证 / 限制**：原型关键词与对应内置人设静态比对、插件包检查、差异检查通过；未执行 UE 编译、PIE、真实 API 或打包。沿用现有离线模式与存档槽。
- **应用 / 回退**：合并源码并编译完整工程；要体验真实人设回复需配置 Key 并关闭离线模式。回退源码不会自动降低已保存熟悉度，需使用应用前存档备份。
- **上传状态**：已上传 main；功能提交 [bf5e5c4](https://github.com/daddongoba/MagicForest/commit/bf5e5c4)，远程分支已核对。

## 2026-10-07-04：补记 NPC 对话更新上传结果

- **文件范围 / 目的**：只更新 CHANGELOG.md，记录功能批次 2026-10-07-03 的发布结果。
- **基线 / 前置批次**：2026-10-07-03，功能提交 [c4402a3](https://github.com/daddongoba/MagicForest/commit/c4402a37f28553c7ee199a7fb8bf8adfb52711ef)。
- **核对**：Git 推送成功；Git LFS 1/1、157 MB 上传完成；远程 main 与本地功能提交 SHA 均为 c4402a37f28553c7ee199a7fb8bf8adfb52711ef。
- **整理检查**：16 个增量文件，源码和关卡与完整工程一致，地图 LFS SHA256 核对，暂存差异检查和凭据/生成文件扫描通过。
- **应用 / 验证 / 回退**：无新增玩法文件，沿用 2026-10-07-03 的接入步骤和验证限制。本记录随文档维护提交发布，交付时再次核对远程；回退仅影响文档。

## 2026-10-07-03：森林 NPC 对话、独立记忆与故障恢复

- **目标 / 基线**：DialogueMemoryTable 安装到完整工程并接入三个森林 NPC；demo3_UE58 1.5，UE 5.8.3 Windows，main 67d6097；前置 NPC 批次 2026-10-07-01、插件批次 2026-10-06-05。
- **上传状态**：已上传 main，功能提交 [c4402a3](https://github.com/daddongoba/MagicForest/commit/c4402a37f28553c7ee199a7fb8bf8adfb52711ef)，关卡 Git LFS 上传成功，远程 SHA 已核对；见 2026-10-07-04。
- **新增**：Source/demo3_UE58/ForestNPCDialogueSubsystem.{h,cpp}；Docs/NPC_Dialogue_Integration_2026-10-07.md。
- **修改**：Source/demo3_UE58/ForestNPCInteraction.{h,cpp}、demo3_UE58.Build.cs；Plugins/DialogueMemoryTable/Source/DialogueMemoryTable/DialogueMemoryTable.Build.cs、Public/AlchemyGameplaySubsystem.h、Private/AlchemyGameplaySubsystem.cpp、Private/DialogueAIServiceSubsystem.cpp、Private/DialogueMemoryTableSubsystem.cpp；插件 Resources/DialogueMemoryPatch.schema.json、README.md；根 README.md、本记录。
- **关卡**：Content/Biomes/PNB_Enchanted_Forest/Map/Demo_Day.umap（Git LFS），现有管理器开启离线模拟。本机 uproject 已启用插件，仓库 uproject 原已启用。
- **功能**：E 交谈、Enter/发送、Esc/结束；暂停和恢复漫游，文字输入隔离；自定义人设、独立历史和长期记忆；JSON 校验、会话幂等、失败总结保存与重试；超时/取消恢复。环境变量配置 DeepSeek 兼容网关，无 Key 不发送。
- **应用 / 依赖**：合并源码/插件并构建 Editor 模块；地图依赖原完整资源，有个人关卡编辑时可只开启现有 NPC_EncounterInteraction 的 Offline Test Mode。在线设置 FOREST_DIALOGUE_API_KEY 后重启 UE 并取消离线模式。详见 [接入与实测表](Docs/NPC_Dialogue_Integration_2026-10-07.md)。
- **本次验证**：Editor 编译、三 NPC PIE 离线交谈/记忆/恢复漫游、本机模拟 HTTP 回复/总结、超时与非法响应、取消延迟回复、总结跨 PIE 重试、独立记忆重新加载、无 Key 拒绝、身份/编号/字段校验、熟悉度不回退、Slate 输入/Enter/Esc/按钮/E、插件静态包检查均通过；独立测试槽。
- **未验证 / 限制**：无真实服务 Key，未验证真实 DeepSeek；未打包、其他平台/多人/长期负载未测。森林人设为基础性格，无升级关键词或剧情秘密。原委托/卡牌接口保留，不表示已接入场景。
- **范围 / 回退**：不含测试存档、临时 HTTP 服务、缓存、构建产物或令牌。源码/插件/地图配套回退，本机已保留源码配置备份。

## 2026-10-07-02：补记 NPC 更新上传结果

- **目的 / 文件范围**：仅更新 `CHANGELOG.md`，记录功能批次 `2026-10-07-01` 的 GitHub 发布结果；本条随上传核对文档提交发布。
- **基线 / 前置批次**：`2026-10-07-01`，功能提交 [c7ce5e8](https://github.com/daddongoba/MagicForest/commit/c7ce5e8b275a20ce18e89f520277f17da6c8bc5a)。
- **核对结果**：Git 推送成功，Git LFS 报告 1/1 对象、157 MB 上传完成；远程 main SHA 与本地功能提交均为 `c7ce5e8b275a20ce18e89f520277f17da6c8bc5a`。
- **整理检查**：24 个增量文件的资产与源文件已比对；地图 LFS SHA256 与文件一致；凭据/生成文件扫描无发现，`git diff --cached --check` 通过。
- **应用 / 未验证项**：无新增游戏文件，功能与验证限制沿用前置批次。未从另一台机器重新下载 LFS 或运行打包验证。
- **回退**：只影响上传记录，不改变工程功能。

## 2026-10-07-01：NPC 道路漫游、相遇交互与步行修正

- **目的**：让三个 NPC 持续在道路上活动，玩家能够遇见或寻找并交谈；不可达路线自动换路。取代七目的地固定巡逻。
- **基线 / 前置更新**：demo3_UE58 1.5 完整工程，UE 5.8.3 Windows；增量基线 main `5e81998`，沿用 `2026-10-06-01` NPC 和 `2026-10-06-05` 既有更新。
- **上传状态**：已上传到 [daddongoba/MagicForest](https://github.com/daddongoba/MagicForest) 的 `main`；功能提交 [c7ce5e8](https://github.com/daddongoba/MagicForest/commit/c7ce5e8b275a20ce18e89f520277f17da6c8bc5a)，Git LFS 关卡上传成功，远程 SHA 已核对。
- **新增文件**：`Source/demo3_UE58/ForestRoadAIController.{h,cpp}`、`ForestCrouchNavigation.{h,cpp}`、`ForestNPCInteraction.{h,cpp}`、`ForestRoadTestCamera.{h,cpp}`、`ForestNPCSetupLibrary.{h,cpp}`；`Content/NPC/Navigation/SM_Log_NPCCollision.uasset`、`SM_Portal_NPCCollision.uasset`；`.gitattributes`；`Docs/NPC更新应用说明_2026-10-07.md`、`Docs/NPC_FreeRoaming_Interaction.md`、`Docs/NPC_Camera_Test.md`。
- **关卡新增入库**：`Content/Biomes/PNB_Enchanted_Forest/Map/Demo_Day.umap` 是完整工程已有但本次修改的关卡，约 157 MB，使用 Git LFS。包含用户编辑的道路、三 NPC、交互管理器、跟随相机和小物件碰撞修改。
- **修改文件**：`Content/NPC/AI/BP_NPC_WanderTest.uasset`、`BP_NPC_Natta_Wander.uasset`、`BP_NPC_Fawnia_Wander.uasset`；`Source/demo3_UE58/demo3_UE58.Build.cs`；`Config/DefaultEngine.ini`；`README.md`；本更新记录。
- **完整工程侧删除操作**：从 Demo_Day 关卡删除 NPC01–NPC07 七个箱子，已体现在关卡文件中；未删除独立资产。旧 Arrival 辅助点保留但不再控制移动。
- **最终行为**：速度 93.75 cm/s，模型朝向 Yaw=-90，Natta/Fawnia 模型高度 -88 cm；恢复原走路动画并停用实验性下蹲骨骼叠加；小物件对 NPC 放行，大障碍保留碰撞与导航；E 基础交谈，E/Esc 结束；F6/F7/F8/F9 提供 NPC 观察工具。
- **依赖与应用**：需要匹配完整工程原有模型、动画、场景与玩家资产；先获取 Git LFS 关卡，合并源码和导航/碰撞配置、编译模块，再应用资产和关卡。ECC_GameTraceChannel1 分配给 ForestNPC，已有通道需审查。完整步骤与文件表见 [本批应用说明](Docs/NPC更新应用说明_2026-10-07.md)。既有插件和 uproject 保留。
- **验证来源**：本开发会话原生模块构建成功，漫游阶段 PIE 确认三 NPC 连续完成路段、基础交互暂停和恢复移动输入。最后的碰撞、朝向、慢步行、删除箱子等在编辑器读取确认并保存；本次上传整理不额外运行游戏测试。
- **未验证项 / 限制**：最后修正未做完整 PIE 回归或打包；真实下蹲动画、足部 IK、剧情对话尚未接入，E 与原采摘交互的冲突未检查。
- **发布范围**：只包含上述增量，未包含缓存、Saved、构建产物、调试截图、完整资源包或本机令牌。上传配置保留 SecurityToken 为空。
- **回退**：完整工程恢复应用前备份，地图、NPC 蓝图、源码与配置须配套回退。

## 2026-10-06-05：坩埚投料合成（蓝图）与 DialogueMemoryTable 插件入库

- **功能更新范围**：2026-10-06 晚间，玩家走近坩埚后的投料—合成链路；以及一组非本次制作的第三方插件源码入库。
- **适用基线 / 引擎版本**：`demo3_UE58` 1.5 版完整工程，UE 5.8（历史记录为 5.8.3，macOS / Apple 芯片）。
- **前置更新**：本仓库批次 `2026-10-06-01`（首批 NPC 游走与采摘功能）；流程约定批次 `2026-10-06-04`。
- **上传状态**：已上传至 [daddongoba/MagicForest](https://github.com/daddongoba/MagicForest)，分支 `main`；批次提交 [020c429](https://github.com/daddongoba/MagicForest/commit/020c429bb70351af0689847494b7931bedabcd39)，远程分支已核对。
- **上传核对（2026-10-07）**：接受仓库协作邀请后，通过 SSH 完成推送；`git ls-remote origin refs/heads/main` 已返回 `020c429bb70351af0689847494b7931bedabcd39`。
  **离线交付与防误推（2026-10-07 00:15 补充）**：
  ① 已导出 `MagicForest_2026-10-06-05.bundle`（167 KB，含本批唯一提交，依赖父提交 `a31dbd5`），
  可在任何具备推送权限的环境中用 `git pull <bundle路径> main` 导入后补推，无需依赖本机凭据；
  ② 桌面的 `推送到GitHub.command` 会轮询 SSH 认证状态，**公钥登记后自动完成推送**，无需再执行任何命令；
  ③ 完整工程侧的 `origin` 已把 `pushurl` 设为禁用占位值 —— 两套 Git 历史无合并基，
  此举用于防止误用完整工程历史覆盖本仓库（保留 `fetch` 以便按 `AGENTS.md` 检查更新）。
  ④ **仓库归属已核实（2026-10-07 00:55）**：本仓库归 `dadongoba <285905484@qq.com>` 所有，
  经确认**属于协作方，本机操作者并非该账号持有人，且没有 GitHub 账号**。⇒ 本批的推送权在仓库所有者一侧。
  **因此本批以 Git bundle 形式交付**：`MagicForest_2026-10-06-05.bundle` 可由仓库所有者用
  `git pull <bundle 路径> main` + `git push origin main` 两条命令并入（已实测：从远端干净克隆后导入成功，
  `main` 前进到本批提交，仓库共 36 个文件）。
  ⑤ 复查结论：本机仍无任何 GitHub 凭据 —— 无 `gh` CLI、无 `credential.helper`、无 `.netrc`／
  `.git-credentials`、钥匙串无 `github.com` 条目、Xcode 源码控制账号列表为空（`IDESourceControlHostAccounts_10` 为 `()`）、
  未安装 GitHub Desktop。⇒ **剩余唯一缺环是账号侧授权，本机无法自行取得。**
- **目的与行为变化**：让玩家在保留原有 E 键采摘的基础上，能走近柜台坩埚打开面板，把手上的东西投入锅中、取回、并合成；合成判定单独抽成一层函数，便于将来换成外部 AI 或接插件内的炼药子系统。

### 文件范围

| 类型 | 工程相对路径 | 说明 |
|---|---|---|
| 新增 | `Content/Gameplay/Harvest/WBP_CauldronPanel.uasset` | 坩埚合成面板；含 `Txt_Bag`、`Txt_Hint` 与函数 `Refresh(InText)` |
| 修改 | `Content/Witch_House/Demo/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` | 新增 `CauldronContents`、`CauldronList`、`CauldronOpen`、`CauldronPanel`、`CraftResult`、`LastPicked`、`LastPutIn`；新增函数 `ToggleCauldronPanel`、`UpdateCauldronUI`、`PutInCauldron(InKey)`、`TakeOutCauldron(InKey)`、`PutHeldInCauldron`、`TakeLastFromCauldron`、`ResolveCraft()`、`DoCraft()`；`TraceAndHarvest` 改为按命中对象分派（`Mushroom`→采摘，`Cauldron`→开关面板） |
| 新增 | `Plugins/DialogueMemoryTable/`（16 个文件） | ⚠️ **非本次制作**：他人于 2026-10-06 21:38–21:41 装入完整工程，`.uplugin` 标注 `CreatedBy: Codex`。含 `DialogueMemoryTableSubsystem`（AI 对话记忆，存 `USaveGame` 槽 `DialogueMemoryLedger`）与 `AlchemyGameplaySubsystem`（火/风/水元素、卡牌类型、`FAlchemyVector`、委托 Commissions、Personas）两个子系统。已做凭据扫描，未发现硬编码密钥或令牌 |
| 修改 | `demo3_UE58.uproject` | 启用 `DialogueMemoryTable` 插件（该改动同样不是本次制作） |
| 新增 | `Docs/DialogueMemoryTable-接入说明.md` | 插件自带的接入说明；其中也自述未启动编辑器验证 |
| 修改 | `Docs/更新汇总_2026-10-05至10-06.md` | 补记“阶段 16”一节，与完整工程记录对齐 |

### 依赖与应用

- **按键**：`E` 交互分派（采摘 / 开面板）· `F` 投料 · `R` 取回 · `G` 合成。完整工程需在角色蓝图中保留这些键盘事件绑定。
- **未包含的依赖**：锅体模型位于 `Witch_House` 关卡（未纳入本仓库）；合成 UI 依赖本面板资产，缺 `WBP_CauldronPanel` 时角色蓝图将出现空引用。
- **应用步骤**：关闭编辑器并备份后，按相对路径复制上表两个蓝图；再复制 `Plugins/DialogueMemoryTable/` 并合并 `demo3_UE58.uproject` 的插件启用项，**然后重新生成项目文件并编译 C++**。
- **插件与本次合成的关系**：本批次只是把现成文件入库与同步，未修改插件源码；是否采用 `AlchemyGameplaySubsystem` 替代本次的占位 `ResolveCraft()` 尚未决定。

### 验证与已知问题

- **本次验证**：对新增与修改文件做凭据扫描，未发现密钥、令牌或个人路径泄漏；`git diff --check` 无空白错误；文件清单与上述表格逐项核对。
- **历史记录**：本批蓝图的 `compile_blueprint` 返回无错误、`save_assets` 返回成功，来自完整工程晚间操作记录。
- **未验证项**：**未运行 UE，未做 PIE 实测**——面板排版、按键触发、投料扣减与产物入包均未经过运行验证。**插件未在 Unreal Build Tool 中编译过**，下次打开编辑器会触发编译，存在失败可能，建议优先确认。
- **已知问题**：① 合成产物目前是占位字符串 `"未知的混合物"`，`ResolveCraft()` 待接入正式规则或 AI；② MCP 侧无数组索引取值节点（`Utilities|Array|Get` 不存在），因此面板暂时无法按编号点选第 N 个物品，当前用 `LastPicked` / `LastPutIn` 记录最近操作的物品绕开；③ 完整工程记录中的女巫小屋 3.5 米高差与室内外导航未连通问题本批未处理。
- **回退方式**：删除 `Plugins/DialogueMemoryTable/`、还原 `demo3_UE58.uproject` 可去掉插件；蓝图可用 Git 恢复上一版本，但先前批次已包含的 `BP_FirstPersonCharacter.uasset` 也会一并回到旧版。

## 2026-10-06-04：明确 AI 开发与 Git 更新流程

- **目的**：让参与项目的 AI 先同步并检查 Git 进度，再制作功能，最后整理增量、维护记录并提交推送。
- **文件范围**：更新 `AGENTS.md`，补充必需工作顺序、安全同步方式、验证和交付要求；更新 `README.md`，增加可直接提供给 AI 的任务提示。
- **上传状态**：已上传至公开仓库 [daddongoba/MagicForest](https://github.com/daddongoba/MagicForest)，分支 `main`；实现提交 [94e6a9c](https://github.com/daddongoba/MagicForest/commit/94e6a9c51e18b42d36af0ed0495722471a3e1663)，远程分支已核对。
- **验证结果**：检查仓库当前约定与 README 后编写；`git diff --check` 通过；本次只改流程文档，不涉及 UE 资产或功能验证。
- **未验证项**：尚未在其他 AI 编码工具中实测其对 `AGENTS.md` 的读取情况。工具若不自动读取该文件，须在任务提示中附上 README 提供的指令并确保文件处于其上下文中。
- **回退方式**：可通过 Git 恢复这两份文档的上一版本。

## 2026-10-06-03：仓库改名并公开

- **目的**：将 GitHub 仓库名改为 `MagicForest` 并设为公开，让其他人可以查看迭代文件与记录。
- **文件范围**：本次修改 `README.md` 与 `CHANGELOG.md` 的仓库名称、链接和可见性说明；UE 功能资产没有变化。
- **上传状态**：GitHub 仓库设置已变更为公开，名称已核实为 `daddongoba/MagicForest`；文档提交待上传。
- **验证与应用**：仓库 API 返回 `private=false` 且名称匹配。使用新仓库地址克隆；应用功能文件仍需匹配的 UE 5.8 完整工程。
- **回退方式**：可将仓库可见性恢复为私有并恢复旧名；公开期间仓库内容可能已被访问或克隆。

## 2026-10-06-02：补记首批上传结果

- **适用基线 / 前置更新**：本仓库批次 `2026-10-06-01`；引擎与功能资产未变。
- **目的与文件范围**：仅修改 `CHANGELOG.md`，补记首批文件上传成功及验证结果。
- **依赖与应用**：无新增依赖，无需向完整 UE 工程覆盖任何文件。
- **验证结果**：首批 17 个文件通过 GitHub API 上传，每个文件的 Git blob SHA 与本地提交一致，远程 `main` 已核对为首批提交 `a834c21c10ae4cf98b7708d4eca73961361d09b2`。本条随后续文档提交同步至同一远程仓库。
- **未验证项 / 已知问题**：未运行 UE；功能限制沿用首批记录。
- **回退方式**：只影响文档，可通过 Git 恢复上一版 `CHANGELOG.md`。

## 2026-10-06-01：首批增量文件整理

- **功能更新范围**：2026-10-05 至 2026-10-06。
- **适用基线**：`demo3_UE58` 1.5 完整工程，UE 5.8（历史记录为 5.8.3）。这是首批增量文件，无本仓库前置批次。
- **上传状态**：已上传至 [daddongoba/MagicForest](https://github.com/daddongoba/MagicForest)，分支 `main`；首批提交 [a834c21](https://github.com/daddongoba/MagicForest/commit/a834c21c10ae4cf98b7708d4eca73961361d09b2)，上传结果已核对。仓库目前公开。
- **目的**：保存 NPC 游走蓝图、玩家采摘蘑菇与背包 HUD 的迭代文件，并明确增量仓库的用途及后续记录要求。

### 文件范围

以下功能文件分类依据 [原始清单](_清单.md)，路径已经与当前目录核对；未对蓝图内部逻辑重新验证。

| 类型 | 工程相对路径 | 说明 |
|---|---|---|
| 新增 | `Content/Gameplay/Harvest/WBP_MushroomHUD.uasset` | 采摘计数、背包与交互提示 HUD |
| 新增 | `Content/NPC/AI/BP_NPC_Natta_Wander.uasset` | Natta 游走蓝图 |
| 新增 | `Content/NPC/AI/BP_NPC_Fawnia_Wander.uasset` | Fawnia 游走蓝图 |
| 修改 | `Content/Witch_House/Demo/FirstPerson/Blueprints/BP_FirstPersonCharacter.uasset` | 玩家射线采摘、蘑菇隐藏及关闭碰撞、按种类入背包、HUD 刷新；E 键绑定采摘 |
| 修改 | `Content/NPC/AI/BP_NPC_WanderTest.uasset` | 原记录判定为编辑器重新保存、无语义变化 |
| 修改 | `Config/DefaultEngine.ini` | 启动关卡设为 `Demo_Day`，默认 GameMode 设为第一人称 GameMode |
| 参考，未修改 | `Source/demo3_UE58.Target.cs` | 工程构建目标 |
| 参考，未修改 | `Source/demo3_UE58Editor.Target.cs` | 编辑器构建目标 |
| 参考，未修改 | `Source/demo3_UE58/demo3_UE58.Build.cs` | 模块构建规则 |
| 参考，未修改 | `Source/demo3_UE58/demo3_UE58.h` | 模块头文件 |
| 参考，未修改 | `Source/demo3_UE58/demo3_UE58.cpp` | 模块实现 |

本批仓库维护文件：新增 `README.md`、`CHANGELOG.md`、`AGENTS.md` 与 `.gitignore`；附带既有 `_清单.md` 和 `Docs/更新汇总_2026-10-05至10-06.md`。上传准备时清空 `Config/DefaultEngine.ini` 中本机 Android File Server 的 `SecurityToken`，目标工程需在本地配置自己的令牌。本批没有声明需从完整工程删除或重命名的文件。

### 依赖与应用

- 完整工程需提供原素材、第一人称 GameMode、NPC 相关依赖及 `Demo_Day` 等关卡；本仓库未提供完整工程下载地址。
- `Content/Biomes/PNB_Enchanted_Forest/Map/Demo_Day.umap` 未纳入本批。NPC 摆放、路点及导航状态需由完整工程提供或自行配置。
- 关闭编辑器并备份后，按原路径复制本批蓝图；审查并合并 `DefaultEngine.ini` 中启动关卡与默认 GameMode 的设置。未修改的 `Source/` 文件无需作为功能更新覆盖。
- 详细应用流程见 [仓库说明](README.md#如何应用更新)，背景见 [历史更新汇总](Docs/更新汇总_2026-10-05至10-06.md)。

### 验证与已知问题

- **本次检查**：核对当前文件清单与文档路径；本次仅整理仓库文档，没有改动功能资产，也没有运行 UE、编译或打包。
- **历史记录**：macOS 编译通过，三个 NPC 游走和采摘至 HUD 刷新的逻辑链路已做 PIE 验证。这些结果来自完整工程历史汇总。
- **仍需验证**：人工在 PIE 中按 E 采摘；应用到目标完整工程后的资产引用、蓝图编译、运行及打包。
- **已知问题**：历史记录指出女巫小屋室内外导航未连通、门口约 3.5 米高差；本批未修复。NPC 游走路点距离小屋较远，复制蓝图不会自动改变路点或摆放。

---

## 后续更新模板（复制到文件顶部并填写）

```markdown
## YYYY-MM-DD-NN：更新标题

- 功能更新范围：
- 适用基线 / 引擎版本：
- 前置更新：无 / 批次编号
- 上传状态：待上传 / 已上传（已确认的提交或标签，如有）
- 目的与行为变化：

### 文件范围

| 类型（新增/修改/删除/重命名/参考） | 工程相对路径 | 说明 |
|---|---|---|
| | | |

### 依赖与应用

- 未包含的依赖：
- 复制、配置合并、删除、迁移或关卡操作步骤：
- 详细说明链接（如有）：

### 验证与已知问题

- 本次验证方式与结果：
- 历史验证依据（如引用）：
- 未验证项：
- 已知问题与回退方式：
```
