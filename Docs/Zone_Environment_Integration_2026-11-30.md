# 区块植被与水体：实际材质接入与无界面验证

## 已接入

合成结算仍由既有规则决定下一天的区块状态。本批让该状态继续控制树叶枯萎、低植被变稀、水体浑浊和表面扰动；不改变评分、资源保底、任务或人物。六个真实 Dreamscape 主材质已经修改并随本批提供，不只是预留参数。

ForestWorldZones按当前区块/预设生成1024²非sRGB世界坐标RGBA纹理：R枯萎、G低植被减少、B水体浑浊、A水面法线扰动。沿用产区半径、区块归属、递增斑块和入口/小屋保护边界，水体通道只写水区。状态不变不重建纹理；2秒检查一次新加载的组件。正常/默认四通道为0，不生成环境Actor、不扫描场景材质。

ForestZoneEnvironment为支持ForestZoneMask的组件创建MID。同一HISM或水面跨越几个区块时，着色器按每个像素的世界位置读遮罩，不给整个组件统一改色。树与有碰撞的植物不做整实例隐去；只有无碰撞低植被启用稳定的实例随机筛选。实例数量、变换、碰撞和导航保持原样。树叶通过保留纹理的枯色与叶缘遮罩收缩表现受损。

恢复正常时撤销本系统材质槽；其它系统已替换的槽不覆盖。EndPlay和Destroyed都执行幂等还原，包含未BeginPlay的临时世界。已绑定槽用索引表查询，不在每个槽上重复遍历全部记录；无关材质缓存为不支持，避免每两秒重复枚举其全部参数。

Config/ForestZones.json新增四个[0,1]表现字段：FoliageWilt、FoliageDensityLoss、WaterTurbidity、WaterAgitation。十二个分档预设读取它们；默认旧预设为0。植被疏密是变稀与恢复原密度，没有新增植物、倒树或物理生长。水体改变真实水面材质的颜色、粗糙度、透明度和法线，不改水位、泳区或物理流速。

## 六个材质与安装

路径前缀均为 `Content/DreamscapeSeries/SharedResources/Materials/`：

- Foliage/M_Tree_GlobalWind_Master.uasset
- Foliage/M_Plants_Master.uasset
- Foliage/M_Grass_Master.uasset
- Foliage/M_FoliageBillboard_Master.uasset
- Water/M_RiverMaster.uasset
- Water/M_Water_Base.uasset

默认ForestZoneEnabled=0保持原外观，不能依赖黑纹理的Alpha恰好为0。实例运行时设置遮罩和ForestZoneBounds；没有对应参数则警告并跳过，不假报成功。材质属性根使用Get/SetMaterialAttributes只接需要改变的属性，其余属性直接透传；直接属性根只包装已接线属性。原风动、相机遮挡淡化和其余原始材质逻辑保留。

合并本批源码、配置字段和六个材质，重新编译并正常重启。不要覆盖另有改动的主材质，应核对图接线后合并。三个此前已在增量仓库的主材质与本机修改前备份逐字节一致，本批不是用未知旧文件覆盖他人更新。其余三份为本批新增收录，仍依赖完整Dreamscape工程原有纹理/函数，不是独立材质资源包。没有新地图、模型或第三方插件。

已应用二进制材质的用户不必再运行安装器。需要从原始材质复现时，Tools/Editor/install_zone_environment_materials.py与run_zone_environment_materials.py提供白名单接线、备份与失败回滚；原生CreateAttributeBridge提供UE5.8选择性属性接线。安装器只证明图保存成功，后续必须运行渲染验证。重复执行通过v2标记避免追加节点。

## 本次自己的测试方法

完整报告：[Zone_Environment_Validation_2026-11-30.json](Tests/Zone_Environment_Validation_2026-11-30.json)。报告冻结实际源码、配置、工具和六个材质的SHA-256，不把过程中的失败算成最终通过。

1. **22项引擎内检查通过**：建立隔离Game World，直接调用生产区块遮罩和绑定代码；检查正常无Actor、相邻/保护区通道为零、水体通道只写水区、三档单调扩张、相同状态复用纹理、实例/碰撞不变、新加载组件绑定、不叠材质及销毁还原。控制表只在内存构造，不调用SetZoneState写用户存档。
2. **51项真实Metal SM6检查通过**：六个真实主材质的shader map存在且没有编译错误/回退。用实际草、树叶和河面MI在离屏场景渲染。对同一网格的一半施加三档变化，另一半保留；比较受损半边的像素差递增、保护半边在量化/后处理容差内、清零后回到基准。
3. **正常外观对照通过**：在内存复制材质并撤掉本批接线，保留原实例的解析参数，生成原始图基准；显式同步等待参考shader并拒绝棋盘格回退，再和接入后关闭效果的画面对比。最初参考shader未就绪导致3项失败，修复等待后最终51项全部通过，没有放宽容差。
4. **草密度实测通过**：64个实例使用稳定随机种子，三档密度遮罩使实际渲染的草逐渐变少；另一半不受连带损坏。实例数与碰撞不变，撤掉遮罩后像素恢复。
5. **地图依赖检查通过**：只读扫描当前DemoMap的2353个依赖包，找出的六个Foliage/Water主材质全部包含本批参数；该范围内未发现漏接主材质。不靠加载别的资源演示证明本地图关联。
6. 四个已有用户存档在最终测试前后校验值一致。原有世界规则20条转移/9份任务/12个预设，以及地表边界/扩张回归通过。最终Mac Development Editor编译链接通过。

可在完整工程复跑（不要在增量仓库直接运行）：

```bash
python3 Tools/Editor/run_zone_environment_checks.py \
  --project "/完整工程路径/demo3_UE58.uproject" \
  --ue-cmd "/Users/Shared/Epic Games/UE_5.8/Engine/Binaries/Mac/UnrealEditor-Cmd"
```

工具依次运行NullRHI逻辑检查和真实RHI离屏渲染，要求新生成JSON报告通过，不只看进程退出码；失败保留日志，超时关闭它启动的进程。渲染限制为一个着色器工作进程。开发测试和材质接线逻辑不进入玩家操作流程；打包版不执行编辑器检查。

下面是**真实材质在隔离测试网格上的GPU截图**，不是完整地图画面或新美术效果图：

| 对象 | 基准 | 严重档（仅左半边受控） |
|---|---|---|
| 草实例疏密 | ![草基准](Tests/Zone_Environment_Render/grass_density_original.png) | ![草严重档](Tests/Zone_Environment_Render/grass_density_grade3.png) |
| 树叶材质 | ![树叶基准](Tests/Zone_Environment_Render/leaves_disabled.png) | ![树叶严重档](Tests/Zone_Environment_Render/leaves_grade3.png) |
| 河面材质 | ![河面基准](Tests/Zone_Environment_Render/water_disabled.png) | ![河面严重档](Tests/Zone_Environment_Render/water_grade3.png) |

## GitHub参考与实际取舍

- [SeamlessFoliageInteraction源码](https://github.com/irajsb/SeamlessFoliageInteraction/blob/e7e2866e9f37dd97953f16a150b9cc60d702c2c2/Source/InteractiveFoliageManager/Private/FoliageManagerSubsystem.cpp)：读取实例替换与恢复实现；本项目不删除再重建实例，避免索引、碰撞与还原问题。
- [MobWater源码](https://github.com/Vaei/MobWater/blob/38c8876a7e1f1af0d78fe9b326a472933613112d/Source/MobWater/Private/MobWaterSubsystem.cpp)：读取PublishMeshExclusions/动态材质空间参数发布，参考通过空间场改变局部水面，不安装整套模拟插件。
- 核对本机UE5.8的MaterialEditingLibrary、材质属性Get/Set节点与编译器实现；没有复制第三方源码或资产进入本仓库。

## 验证边界

本次没有打开编辑器窗口，未进行完整地图三日游玩、同一主摄像机实景效果验收或Windows/打包运行。隔离渲染证明真实材质通道工作及边界/还原行为，不能替代整幅地图的光照、LOD、流式加载和美术观感验收。原有资源模型与美术风格仍由完整工程提供。
