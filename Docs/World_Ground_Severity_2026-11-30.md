# 地表损坏分档：遮罩、表面法线与粗糙度

## 本次接入

原有 `_s1/s2/s3` 预设只改变颜色透明度，形状基本相同。本次增加 `GroundDamageSeverity`（0—3），由 `ForestZones.json` 的十二个分档预设指定。等级改变同一个世界坐标场的覆盖阈值：轻度为零散斑块，中度扩大，严重保留并进一步扩大原斑块。区域成员判断和两像素边界保护仍是最终裁剪，不跨入小屋或入口保护区。

不改评分、状态转移、资源保底或人物设定；改动只消费已经确定的区块外观状态。默认等级0保留原地表全区覆盖方式；normal状态仍销毁外观Actor。

每个受影响区块增加一张256×256非sRGB表面法线纹理，连同原颜色和ARMO纹理在状态应用时一次生成。高度函数只用于生成表面法线，没有移动真实地形、碰撞或导航。水产区陆地采用较低粗糙度、平滑浅凹的表现参数，其它区采用较粗糙的受损表面参数；透明水面本身仍不保证接收贴花。分档透明度统一，主要差别来自覆盖范围与表面参数，不再只依赖透明度。

仍复用 `/Game/Witch_House/Materials/Masters/M_DecalMain`，设置Color、ARMO、Normal参数。缺少Normal参数会记录警告，保留颜色层。材质字串检查包含Normal、SAMPLERTYPE_Normal、MDR_ColorNormalRoughness，但这不是渲染验证；接收面的Decal Response、贴花主材质实际通道连线、法线方向与水边显示仍须实机核对。不包含新uasset/umap，不修改原场景植被。

## 参考与取舍

- [MatinEsmaeili00/SnowDeformation 着色器](https://github.com/MatinEsmaeili00/SnowDeformation/blob/main/Shaders/Private/SnowDeformation.usf)：读取实际SnowNormalsCS，参考世界位置固定遮罩与世界单位中心差分计算法线的通用方法；本工程只在状态改变时生成，不引入其每帧GPU模拟、雪脚印、恢复或几何变形。
- [作者技术说明](https://matin.cc/work/snow-deformation)：说明UE5.8、世界锚定高度场及高度到法线管线。
- [roymasad/Unreal-Snow-Deformation](https://github.com/roymasad/Unreal-Snow-Deformation)：旧UE4蓝图方案，参考动态更新深度/法线的思路，不直接安装其旧工程。
- [Epic贴花文档](https://dev.epicgames.com/documentation/en-us/unreal-engine/decal-materials-in-unreal-engine)：核对颜色、粗糙度和法线投射能力，以及接收材质/平台限制。

没有复制第三方源码或资产，没有安装新插件。覆盖场、配置与区块边界逻辑为本项目实现；参考项目不能替代本地图效果验收。

## 验证与应用

便携原生检查覆盖世界坐标、区块边界/保护洞、逐点单调扩张、法线单位长度与非平坦变化。固定测试区域三级加权覆盖分别约2341、7710、12893像素；这些是遮罩统计，**不是游戏画面或全地图实测比例**。世界规则回归通过20条转移、9份任务和12个预设。UE编译结果见本批CHANGELOG。

合并四份Source文件和Config/ForestZones.json相应预设字段，重新编译并重启游戏；无需更换地图。既有存档保存的是外观预设键，因此重新应用时读取新的表现参数，不重算评分、资源比例或历史叙事。

尚未打开UE/PIE。没有宣称树草枯萎、泥水几何变化或同镜头三档实景截图已完成。接下来验收应在同一地图、同一俯视镜头切换normal/s1/s2/s3，再恢复normal，检查地表融合、斜坡法线、角色受贴花影响和保护区边界。
