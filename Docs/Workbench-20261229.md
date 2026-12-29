# 首夜与合成台

适用于 UE 5.8 完整 Air，增量基线 d265177。合入本批 Source/demo3_UE58 的七份文件，包含新增的 ForestBrewDecor.h，再重新生成工程文件并编译 Editor 或游戏目标。保留已有的地图、蓝图和 DialogueMemoryTable 插件。无需删资源、重设输入或更换存档。

## 运行时依赖

- Content/UI/Textures/DawnJournal 下的 Natta.png、Fawnia.png 和 Morganna.png 与人物对话共用。工作台不再读取 NPCPortraits 内的旧带框头像。
- Content/UI/Textures/Workbench 下的 BrewDusk.png、BrewPot.png、BrewMist.png，Content/UI/Textures/ElementTiers.png、MajorArcana 下的 22 张牌，以及 Content/UI/Fonts/SourceHanSerifCN-Regular.otf 仍按 demo3_UE58.Build.cs 的既有规则分发。已在基线内，无需重复下载旧版预览图。
- 本批改的是实际运行的 Slate 界面。仅复制图片、只拉插件或仍使用旧的 Windows 可执行文件都不会更新界面。手动合并时检查 ForestWorkbenchUI.cpp 中有 BrewGuideIntro、BrewGuideChoose、BrewGuideStep，并确认没有 ForestNPCPortraits::BrushFor。

## 实机复核路线

1. 第一天离开小屋后接到至少一份委托。等小地图出现月亮，走到锅前按 E。没点人名就应出现「调第一瓶药」或「Your first potion」和三个火元素图标。确认前关掉重开仍可看到，确认后不重复强弹。跳过后可以从顶部回看。
2. 选一份已接委托，核对透明头像、标题和已听到的线索。尚未问出的细节不应随标题提前披露。按 J 查元素图鉴，合书后高亮背包。入锅后核对当前点、日运、换序和封瓶提示。第一日四槽，第二日五槽，第三日六槽。日运和小物共用槽位。没有日运或没有空槽时不要求玩家使用牌。
3. 中英文分别检查长物品名、悬停说明、入锅后的长名称和多个分段的提示。确认元素点数只显示一次，右侧说明单独滚动。语言选项在同一画面上层显示，未确认不切换，取消和 Esc 返回原配方。切语言、重播教学、查图鉴不扣材料。
4. 第一次点封瓶时核对收件人，返回可以继续修改。确认交付后再扣料。还有其他有效委托时留在工作台进度页，封存完毕才开放继续操作。若没有已接的待办则返回场景。最后一份交付后沿用每日结算与结局，前面的单独交付不揭示数值。

## 验证边界

本批已通过 Mac arm64 Development 编译及离线状态、材料与公式检查。编辑器中的 CaptureLayoutChecks 现在会在六槽模拟数据之前检查首次打开和确认教学的真实控件路径。此项已编译，未启动 UE 运行。未在 Windows 或实际游戏画面上验收。

## 2026-12-29-11 中途交付进度

本批接在 4297572 之后，补充上面第 4 步。把 Source/demo3_UE58 下的 ForestAlchemy.cpp、ForestAlchemyUI.cpp、ForestWorkbenchUI.cpp 和新增的 ForestDeliveryProgress.h、ForestDeliveryVial.h 按原路径合入，重新编译。药瓶由 Slate 绘制，不需要额外贴图。

- 当晚还缺药时，封瓶后留在合成台。左侧标记刚封瓶的人，右侧显示收件人、紫色封瓶、空瓶和剩余数量。停止委托的人不计入当晚总数。
- 封存期间不可重复交付。封存结束后，点左侧亮起的委托人就能开始下一瓶，无需重新按 E。按 Esc 可离开。尚未接的委托只提示去找谁，不显示需求，也不能直接调药。
- 测试三份委托时，依次核对一瓶、两瓶已封的状态。最后一瓶交付后直接进入原有的每日结算。再测试一位未接、一位停止委托的情况，确认只剩未接委托时能离开合成台。
- 本批在 Mac 上编译通过，离线覆盖三天共 144 种交付状态。Windows 实机仍需按以上路径检查。
