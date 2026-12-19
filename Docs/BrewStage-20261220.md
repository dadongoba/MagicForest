# 第一晚在合成台调药

批次 2026-12-20-05，依赖 83e17df（2026-12-20-04）。应用到已有地图、人物与插件的完整 Air 工程。按 CHANGELOG 同批清单覆盖源码并添加头文件、测试和五张 PNG，重编 demo3_UE58Editor。无需修改关卡、配置或存档。打包时沿用 demo3_UE58.Build.cs 中 Content/UI/Textures/Workbench/*.png 的 NonUFS 规则。增量不含原关卡、编译产物和预览网页。

## 游戏内复验

1. 在第一晚选择已接取的委托，检查右边的委托条是否只记录已经说出的线索。用 J 查图鉴后返回，确认配方保留。切换委托时清空当前试配，核对背包没有扣料。
2. 分别用 3 槽和 6 槽的委托，投入元素小物和日运，确认每次只有成功入槽才出现投料动画，热气散去后锅面无常驻烟雾。观察锅上方的火、风、水坐标和当前点，检查不会出现委托目标。
3. 选中前面任一步，查看变化，尝试重放、撤料和重排。核对重放前后的背包和配方相同。测试没有风时使用星、分锅与合锅、封印、总量超过 24 时的反馈。第一晚可隐藏提示，教学没有单独的提交步骤。
4. 在中文和英文下分别检查窄屏、宽屏的长委托、操作区与日运牌。核对魔法书右上角关闭、页脚翻页和返回操作。确认小地图与展开地图沿用实际地形，时间随出门、黄昏、入夜及换天变化。

## 本次验证范围

- Air 完整工程通过 UE 5.8 Mac arm64 Development 编译和链接。未打开编辑器或游戏，以上画面与交互仍需实机复验。
- Tools/Tests 下的 ForestFirstBrewTests、ForestBrewMotionTests、ForestDayClockTests、ForestFortuneMotionTests、ForestBrewNotesTests、ForestTierTravelTests 原生离线测试通过，覆盖 18 种双语教学状态、3～6 槽、24 帧热气时序、日运表现、时钟和分档等。
- run_commission_note_tests.py、run_alchemy_guide_tests.py、run_brew_ingredient_tests.py 通过，覆盖九份委托的线索映射、47 个合成运算用例、22 张日运示例和材料快照。未调用在线模型，未打包。
