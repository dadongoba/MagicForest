# 采集表现与 NPC 请求

适用于 UE 5.8 完整 Air 工程，基于 622cbe2。按项目相对路径合入 Source 与 Plugins/DialogueMemoryTable/Source，重新生成工程文件并编译游戏及插件。没有新增地图、贴图、动画包、按键或存档格式。

## 采集

本次替代 354454b 中的角色采摘动作。删去 Source/demo3_UE58/ 下本次不再使用的 ForestGatherAnim.h、ForestGatherAnim.cpp、ForestGatherMotion.h，以及 Tools/Tests/ForestGatherMotionTests.cpp。手动合入时只清理这四个源文件，保留原有的游泳、攀爬和采集动画资源。

- 角色沿用普通待机或游泳。采集只让目标短暂高亮，成功后在目标处产生对应的火星、风叶或水花，物体在原地缩小消失。表现用的临时网格没有碰撞，也不参与采集扫描。中断、容量检查、原目标复查、入包与命名沿用原路径。
- E 直接采集，Q 与附近蘑菇或水中的漂浮贝壳交谈。附近有人时，E 优先与人交谈，Q 单列当前可交谈的采集物。背包已满仍可交谈。物品结果提示和交谈文字分别按可用宽度换行。
- 手动复核建议覆盖窄窗口及英文长名称、Q 后采集、连续点击、满背包、人物和资源同时在场、游泳中采贝壳和岸边取消。核对采集前后手型、位置、镜头与背包份数。

## AI 服务

- 官方 DeepSeek 默认使用 deepseek-flash，兼容官方根地址和 /v1。原先的 deepseek-chat 和 deepseek-reasoner 输入在官方接口迁到 Flash。已知官方 Flash 和 V4 Pro 请求关闭思考，给结构化正文保留输出额度。第三方接口仍使用其配置的模型和请求字段。
- 首页连接检查只验证一次简短的 JSON 请求。正常人物对话还需要分析、生成、审核，整个回合最多 75 秒，单步最多 50 秒，无响应时限也受当前回合剩余时间约束。保留请求次数、取消、过期处理、配方保护与回复审核。没有放开未审文本。
- 新版把账户、接口、超时、空响应等情况分开显示。失败日志可按 `Forest NPC request failed` 搜索，只记录阶段、错误类别、请求次数和耗时。无需提供密钥或对话正文。配置仍限本次运行。
- 参考 [DeepSeek 模型说明](https://api-docs.deepseek.com/quick_start/pricing/)、[思考模式](https://api-docs.deepseek.com/guides/thinking_mode/)、[旧模型名公告](https://api-docs.deepseek.com/news/news260424/)。
- 可用 Tools/Tests/run_gateway_compatibility_checks.py 离线检查官方和自定义配置、延迟响应、HTTP 错误与双语反馈。模拟耗时不代表线上响应速度。Windows 和实际服务仍需验证。
