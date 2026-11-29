# Spec Delta

## MODIFIED Requirements

### Requirement: Report source support and distinguish requested resources from accepted rendering

编辑器 SHALL 显示当前选中实例固定模型版本的导入支持报告，覆盖被忽略的 optional 扩展及动画初始状态等实际降级。失败的导入和资源编辑 SHALL 提供可定位的资源或字段原因。纹理或环境源候选等待时 SHALL 显示 Pending；只有仍匹配当前文档、原目标及请求代的成功候选 SHALL 提交创作值。拒绝、取消、过期或被替代的候选 SHALL 保留此前接受的字段与历史。

CPU 资产可用、Scene 或 View 已接受请求、正常帧最后接受的实际输出 SHALL 在界面可辨认。环境新请求尚未完成 GPU 准备时 SHALL 沿既有环境和视口合同保留可用旧结果并显示原因。打开场景时的文档冻结 SHALL 涵盖候选编辑和历史重放；成功切换文档后，旧候选和草稿 SHALL 失去发布资格。

对选中实例和 Primitive，Inspector SHALL 一起显示该固定源的扩展组合、局部降级、当前实例请求及其在当前 View 的颜色准备状态。受支持、已省略、无效果或仍需准备的输入 SHALL 有可辨认的原因或状态。实际已交付颜色 SHALL 由该目标在本 View 最后一次匹配的正常提交确认，附实际不透明路径、组合角色、Shader 代及票据。同一 Draw 中数个参与层 SHALL 指向同一实际角色。目标在新正常帧未参与该色角色时，当前状态 SHALL 明确反映该结果，保留的先前记录只表示其原票据。Unlit SHALL 按其实际基色角色和作用范围展示。受支持的 BLEND SHALL 在匹配的正常色回执中标明排序混合，无法交付的 BLEND 扩展组合 SHALL 给出对应目标与原因。

Inspector SHALL 在当前受光请求等待或拒绝时显示所请求路径和状态原因，有独立详情时附上详情。诊断请求及常规受光准备的状态 SHALL 可同时查看。当前显示为已接受的测试图时，SHALL 保留测试图的身份。当前显示为已接受的诊断帧时，SHALL 保留实际预览名和票据，并指出该目标的正常颜色仍无可用回执或引用已接受的照明帧。选中目标的正常颜色跳过原因 SHALL 来自同一接受计划中匹配的实体代、固定模型版本和源槽。若请求失败而有效路径继续接受匹配的正常帧，SHALL 同时显示请求状态与该目标的参绘或跳过结果，按实际路径和票据标识接受计划。整帧摘要按 View 显示。

视口普通受光准备原因 SHALL 来自本轮实际报告。仅准备阴影诊断时，路径初始化值或此前的失败只保留在各自的计划状态，面板的普通受光原因须以本轮报告为准。阴影诊断不可用且 Runtime 实际准备普通受光时，当前普通受光结果 SHALL 仍可查看。

现有 Renderer 诊断 SHALL 让用户对应当前能力目录和设备准备结果，显示 Active 代、候选 Pending 或 Failed 及可得原因。仅有导入许可、表面或诊断提交、可读历史帧，或其他 View、Scene 与实例的接受记录时，当前请求的颜色 SHALL 仍待匹配结果。面板读取只读事实并遵循既有编辑边界。

#### Scenario: Show support for the pinned model after opening a scene
- **WHEN** 用户打开已有场景并选择一个模型实例，该版本保留核心回退并带有导入降级说明
- **THEN** Inspector 显示该选中版本的实际说明，已有预览仍按当前渲染 profile 报告自身的限制

#### Scenario: Leave accepted state intact after a failed or stale load
- **WHEN** 用户申请一个项目资源替换，解码失败，或另一次替换在切换文档、目标退役或被新请求替代后才完成
- **THEN** 可用时先显示对应 Pending 或失败原因，迟到结果不更新活动文档、未保存状态或历史，先前已接受的资源保持有效

#### Scenario: Distinguish a pending environment request from the last drawn environment
- **WHEN** CPU 已发布的新环境成为 Scene 请求，主 View 仍在准备该环境的实际图资源
- **THEN** 面板分别显示新请求、准备状态及最后已经正常绘制的环境，只有匹配的正常帧才能确认新环境为当前输出

#### Scenario: Inspect source and delivered layers for the selected primitive

- **WHEN** 用户先后选中不同源材质或同源的两个实例，其中一个当前显示清漆加薄膜且含 IOR/specular，另一个有 optional 省略或显式零覆盖
- **THEN** 面板分别展示选中源的报告、当前有效输入与实际接受的颜色角色。组合参与层引用同一正常票据和 Shader 代，无效果或省略原因仍可辨认

#### Scenario: Display a failed candidate beside an accepted combination

- **WHEN** 最近已有组合颜色接受票据，新代缺包或候选失败，用户切到表面诊断，或者另一 View 接受了新画面
- **THEN** 面板显示适用的准备或诊断状态及失败原因，已接受色角色仍归属于本 View 原目标和票据。仅在本 View 的目标随正常帧确认后更新其已交付状态

#### Scenario: Distinguish a sampling wait and per-instance skips in one View

- **WHEN** 同源三实例分别正常参绘、因有效 BLEND 与不透明扩展着色家族联用被跳过和位于视锥外，随后 View 报告没有附加详情的等待视口采样
- **THEN** 正常帧的选中实例分别显示已接受色、BLEND 组合跳过原因及未参绘。等待期间显示 View 的等待原因和仍可读颜色的原票据，恢复正常接受后显示新票据

#### Scenario: Show a requested path failure with retained or fallback output

- **WHEN** Forward+ 颜色角色拒绝，View 保留已接受的测试图。使用 Forward 接受首个正常颜色后，再次请求失败的 Forward+，原 Forward 路径继续接受同源实例的正常帧
- **THEN** Inspector 在测试图期间标明测试图及路径拒绝，直到首个正常帧才确认材质颜色。回退接受后，同时显示 Forward+ 拒绝以及新 Forward 票据下的实际颜色或未参绘状态。BLEND 组合跳过原因归属于本票据中被拒绝的实例，视锥外实例只显示未参绘

#### Scenario: Report a disabled shadow diagnostic alongside a rejected normal color plan

- **WHEN** View 首次接受 Base Color 帧，随后请求 Directional CSM 和 Forward+ 直接照明。阴影处于关闭状态，常规 Forward+ 路径准备发生角色拒绝
- **THEN** Inspector 标明已接受的 Base Color 及其票据，说明目标尚无正常颜色。阴影诊断不可用与实际的受光路径拒绝、原因和角色详情同时呈现。匹配的正常颜色随后由接受票据确认

#### Scenario: Report a successful CSM preview using the actual preparation for the View

- **WHEN** View 仅用实际 Directional CSM 计划连续接受诊断帧，或在上次普通受光准备拒绝后交付实际 CSM 诊断
- **THEN** 面板显示该诊断的票据及目标的正常颜色历史。只有本轮普通受光实际报告等待或拒绝时，才显示路径准备原因。退出 CSM 后可用同一布局接受正常颜色

## ADDED Requirements

### Requirement: Edit and inspect core alpha blend coverage

对兼容的静态实例 Primitive，Inspector SHALL 提供 BLEND 模式及现有线性 RGBA、双面和继承编辑。模式选择及恢复 SHALL 通过当前文档的实例材质事务，沿用撤销、重做、稀疏覆盖和场景 v1 读写。cutoff 在 MASK 时编辑。源材质或已有覆盖为受限 BLEND 组合时，Inspector SHALL 展示其当前请求及原因，并保留切换到可用模式或恢复继承的入口。

Inspector SHALL 说明按 Primitive 排序的合成限制，区分当前模式请求和当前 View 中与选中目标匹配的正常帧回执。受支持的 BLEND 与不透明表面诊断的参绘事实各按实际用途显示，覆盖参数保持 glTF alpha 语义。

#### Scenario: Edit, replay and reopen one core blend instance

- **WHEN** 用户对同源两实例中的一个选择 BLEND，修改覆盖 alpha，随后撤销、重做、保存并重新打开
- **THEN** 只有被编辑实例的模式及覆盖发生相应变化，省略字段继承固定源值。重开恢复这些覆盖，所选实例在匹配的正常帧中获得自己的排序混合角色与票据，另一个实例继续按其有效模式交付
