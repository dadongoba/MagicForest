# NPC 头像接入 · 2026-12-01

三张头像取自完整 Air 工程现有 NPC Blueprint 的真实模型和原材质，以隔离场景离屏渲染生成；不是另画的人物。图片为 512×576 PNG。

| 游戏角色 | 实际 Blueprint | 图片 |
| --- | --- | --- |
| 小说家／森林女巫 | BP_NPC_WanderTest | Content/UI/Textures/NPCPortraits/Novelist.png |
| 铁匠／Natta | BP_NPC_Natta_Wander | Content/UI/Textures/NPCPortraits/Blacksmith.png |
| 传信人／Fawnia | BP_NPC_Fawnia_Wander | Content/UI/Textures/NPCPortraits/Operator.png |

## 接入范围

寻找同伴的三张选择卡、选物确认／向同伴展示物品、引路叙事的小头像共用 ForestNPCPortraits；确认和引路随目标切换，支持内部 persona ID 和现有角色别名。未知角色不借用其他角色图片。画刷持有至进程退出，缺图写入警告。

保留现有纸张、100×112／52×60 显示尺寸和自适应结构。修正确认页未计入纸张装饰留白的栏宽计算，宽屏目标头像与物品栏并排，窄屏继续换行和滚动。PNG 已加入 NonUFS 打包清单；没有修改地图、模型或材质资产。

## 应用与验证

按相对路径合并 Source、Content 和 Tools 文件，重新编译工程；现有三个 NPC Blueprint 及其模型是重新拍摄的依赖，游戏显示只需要提交的三张 PNG。没有配置迁移或资产删除。

完整 Air 工程 UE5.8 Mac Development Editor 编译链接通过。三个真实模型头像逐张核对；实际 Slate 选择页以 1100×760、620×760 离屏渲染，三个人的确认页逐张核对。别名映射、三个独立画刷和文件哈希检查通过。验证记录为 Tests/NPC_Portraits_2026-12-01.json。

实际 Slate 截图在 NPC_Portraits_2026-12-01/ 下；NPC_Finder_Preview.html 同步使用这些头像，但它仍然只是网页预览。没有打开 UE 编辑器窗口，没有进行全地图游玩或 Windows 打包加载验证。

## 可复现工具

编译后，用 UnrealEditor-Cmd 指定完整工程，带 -run=pythonscript、-unattended、-RenderOffscreen、-AllowCommandletRendering、-nosound 参数，执行以下脚本：

- Tools/Editor/capture_npc_portraits.py：重新拍摄，报告输出 Saved/NPCPortraitCapture.json。
- Tools/Editor/preview_npc_portraits.py：渲染实际 Slate 界面，报告输出 Saved/NPCPortraitUI.json，截图输出 Saved/NPCPortraitUI/。

两个工具均只供编辑器构建使用。离屏预览显式初始化 Slate 和原生 Widget，不创建编辑器窗口；采集用隔离世界，不启动游戏逻辑或保存关卡。
