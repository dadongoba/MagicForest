# Air 采集与野外界面验收

本次增量针对 UE 5.8 完整 Air 工程。按相对路径合入 Source 后重新生成工程文件并编译 demo3_UE58Editor，尤其要包含新增的 ForestGatherAnim.h、ForestGatherAnim.cpp 和 ForestGatherMotion.h。由 UnrealHeaderTool 生成反射文件。沿用原有 ChengYi 角色、Content/Characters/Actions 下的 AS_GatherCrouchedStart、AS_GatherCrouchedLoop、AS_GatherCrouchedEnd 和 Content/Characters/Swimming 下的 AS_Swimming，无需替换动画资源。

## 采集

- 水中保持当前划水动作，采集时只让身体轻微下潜。浅水探测忽略采集物，避免贝壳被当成河床。
- 陆地按下蹲、伸手、起身的顺序混合动作。手腕与手指沿用采摘前的局部姿势，手臂随动作转动，保留原骨长和缩放。
- E 的获得物品提示及 Q 的采集物交谈分别使用自己的显示组件。原有的元素、点数、背包容量、交谈次数和 AI 命名规则保留。

## Windows 实机复核

1. 在可操作的野外按 V 切到可看清身体的视角。对岸边及深水的贝壳各采集一次，确认高亮后仍在划水，结束后深度、速度和朝向能恢复。靠岸切换游泳状态时应取消动作，不重复入包。
2. 站在蘑菇正前方和斜侧方，分别用 E 和鼠标采摘，观察下蹲与恢复的衔接及双手轮廓。用 Q 交谈后再采摘，核对每个采集物只产生一件物品，命名完成后提示与背包一致。
3. 切换中英文，检查交谈输入框、长描述、右下角视角提示。核对 J 魔法书切边、K 手札翻页、M 大地图和手札打开的采集地图。圆盘以外的地点用边缘方向标记表示。键位以此版 Air 的 C++ 绑定为准，另行修改的蓝图输入需单独检查。

## 已验证范围

Mac arm64 Development 编译通过。Tools/Tests/ForestGatherMotionTests.cpp 覆盖动作时序、混合和回位。离线测试不能验证角色网格蒙皮或实际渲染，以上实机项目仍待验收。
