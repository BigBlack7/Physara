# Code Review

> 本页保留 B 签收时的问题单。 [A 最终验证](tasks.md#a-final-verify) · [规格同步与归档](tasks.md#archive-closeout)

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | B 第七轮复核通过。CR-001 至 CR-005 全部关闭，D16-T01 已签收。待 A 最终验证、同步规格及归档。 |
| 模式 / 关联范围 | D16-T01 `complete-editor-asset-lifecycle`。 [Change](proposal.md) · [任务与证据](tasks.md#a-local-verification) |
| Agent-A / Agent-B 会话 | A 为交接清单中的实现会话，B 为维护者本轮调度的独立审查会话。 |
| 待审版本 | `v2.0` 基准 `e7e40da26a7a210a1ba87245fb8a997b4e06e86b`。以 A 第七轮整改清单核对当前工作树、正式产物、链接库、Shader 包和回放输入。 [A 第七轮整改交接](../../../../build/d16-t01/a-fix-7/handoff.json) · [A 第六轮整改交接](../../../../build/d16-t01/a-fix-6/handoff.json) · [A 第五轮整改交接](../../../../build/d16-t01/a-fix-5/handoff.json) · [A 第四轮整改交接](../../../../build/d16-t01/a-fix-4/handoff.json) · [A 第三轮整改交接](../../../../build/d16-t01/a-fix-3/handoff.json) · [A 再整改交接](../../../../build/d16-t01/a-fix-2/handoff.json) · [A 首轮整改交接](../../../../build/d16-t01/a-fix-1/handoff.json) · [首轮审查输入](../../../../build/d16-t01/handoff.json) |
| A 建议的审查档位 | X（GPT-6.2 Astra，`xhigh`）。组级换绑资格依赖共享 CPU 请求、实际图接受和编辑历史三处身份，旧 GPU 区间还须跨槽保活。保存快照和候选确认分别核对实际依赖，需要结合原生回放验证错序。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 本会话未取得确切的模型、推理级别与档位配置。A 的 X 档为调度建议。 |
| 审查覆盖 / 排除项 | 按六项规格核对目录和登记寿命、Scene 组与历史、静态驻留及图尾范围、完整图接受与失败前缀、工作区缩略图和 v1 保存恢复。仅访问交接登记的构建证据及本轮定向夹具。 [六项规格增量](proposal.md) |
| 检查入口、结果与限制 | B 核对分支、HEAD、暂存/未暂存 diff、54 个工作区输入及交接记录的产品、链接库、Shader 包、回放和夹具哈希。在独立夹具重跑交接 CPU 与 Intel OpenGL 4.6 回放，两套通过。正式 Debug 与 Release 隐藏启动各退出 0。另以已核对的 Release 库复现两项边界问题。未做人工鼠标交互或其他设备验证。 [B CPU 回放](../../../../build/d16-t01/b-review/asset-replay.log) · [B 原生回放](../../../../build/d16-t01/b-review/native-replay.log) · [B 定向对照](../../../../build/d16-t01/b-review/boundary-replay.log) |
| A 整改检查 | 以整改后的 Release 库重编既有 CPU 和原生回放。补查实际 caster、同轮取消的驻留退出、大小写别名及 NTFS 大小写敏感目录的文档恢复。正式 Debug 和 Release 构建及隐藏启动通过，OpenSpec 1.13.2 严格校验通过。原生覆盖 Intel OpenGL 4.6，未做其他设备、完整材质矩阵或人工鼠标交互。 [本轮执行记录](tasks.md#a-first-correction) |
| B 整改复核 | 整改清单的分支、基准、两份 diff、60 个工作区文件和全部登记证据哈希匹配。用独立夹具重跑 CPU、生命周期、阴影与退休、NTFS 大小写敏感目录，全部通过。另用当前 Release 库构建定向探针，复现活场景中的仅大小写改名问题。 [B 交接核对](../../../../build/d16-t01/b-recheck-1/handoff-check.log) · [B 复核记录](tasks.md#b-first-correction-review) |
| A 再整改检查 | 正式 Debug 与 Release 构建及隐藏启动通过。以本轮 Release 库重跑资产 CPU、生命周期、仅大小写改名和 NTFS 大小写敏感目录回放。严格校验使用 OpenSpec 1.13.2。原生验证使用 Intel OpenGL 4.6。 [A 再整改记录](tasks.md#a-second-correction) |
| A 第三轮整改检查 | 正式 Debug 与 Release 构建及隐藏启动通过。用本轮 Release 库验证目录规则变化时的同组约束、一次采用及独立文件冷重开，并重跑资产 CPU、改名、生命周期和 NTFS 大小写敏感目录回放。原生验证使用 Intel OpenGL 4.6。 [A 第三轮整改记录](tasks.md#a-third-correction) |
| A 第四轮整改检查 | 正式 Debug 与 Release 构建及隐藏启动通过。当前 Release 回放反向切换并改名、同路径切换、改名、完整生命周期、独立 NTFS 文件与 CPU 资产检查。原生验证使用 Intel OpenGL 4.6。 [A 第四轮整改记录](tasks.md#a-fourth-correction) |
| B 第四轮整改复核与重新审查 | 核对 60 个工作区输入、Debug/Release 产品、23 个 Release 库、748 个 Shader 包及全部登记证据的 SHA-256。独立运行 CPU 和六项原生回放。另以本轮 Release 库编译工作区探针，验证浏览器实例化和非模型目录项的寿命。 [输入核对](../../../../build/d16-t01/b-recheck-4/handoff-check.log) · [第四轮记录](tasks.md#b-fourth-correction-review) |
| A 第五轮整改检查 | 正式 Debug 与 Release 构建及隐藏启动通过。以当前 Release 库运行工作区实例化、PNG 与 EXR 改名的定向对照，并重跑 CPU、生命周期、模型路径与阴影及退休回归。原生回放使用 Intel OpenGL 4.6。 [第五轮记录](tasks.md#a-fifth-correction) |
| B 第五轮整改复核 | 原实例化反例及三项正对照通过，PNG 和 EXR 的正常改名、卸载及大小写敏感目录双文件对照通过。另以相同 Release 库检查失败登记后的恢复，两种资产均产生重复登记。 [版本核对](../../../../build/d16-t01/b-recheck-5/handoff-check.log) · [第五轮记录](tasks.md#b-fifth-correction-review) |
| A 第六轮整改检查 | 以当前 Release 库重放 B 的原用例、目录与加载回归，并用实际文件验证显式重试和延迟读取两条恢复路径。 [第六轮记录](tasks.md#a-sixth-correction) |
| B 第六轮整改复核 | 核对 61 个工作区输入、两套正式产品、23 个 Release 库、748 个 Shader 包及登记证据。使用独立夹具重跑原生工作区和 CPU 时序对照，并以同批 Release 库验证首次加载恢复后的卸载。 [输入核对](../../../../build/d16-t01/b-recheck-6/handoff-check.log) · [第六轮记录](tasks.md#b-sixth-correction-review) |
| A 第七轮整改检查 | 使用当前 Release 库重跑 B 的首次加载反例、原回归及受控读取对照。正式 Debug、Release 构建及隐藏启动通过。 [第七轮记录](tasks.md#a-seventh-correction) |
| B 第七轮整改复核 | 61 个工作区输入、两套正式产品、23 个 Release 库、748 个 Shader 包及登记证据与交接匹配。独立工作区回放通过原反例，并验证实际读取后解码失败时的登记、错误和旧版本。 [交接核对](../../../../build/d16-t01/b-recheck-7/handoff-check.log) · [第七轮签收](tasks.md#b-seventh-correction-review) |

## 问题与整改

### CR-001 [P1] 候选缺少实际阴影绘制的几何布局与覆盖材质

- 位置：StaticDraw.cpp 的 PrepareModelAssets、PlanStaticGeometry、PrepareDraw 与 PrepareShadowCasters。 [候选与绘制](../../../../Engine/Renderer/Draw/StaticDraw.cpp)
- 依据：匹配候选须准备所需的几何、有效材质和实际纹理子资源，并在相应生产者获完整接受后交接后继绘制。 [候选驻留规格](specs/static-gpu-residency/spec.md#requirement-prepare-a-model-candidate-before-adopting-its-fixed-version) · [驻留设计](design.md#candidate-residency)
- 问题：以使用 UV0 基色纹理、投射阴影的 OPAQUE 模型为例。候选只登记主受光布局及 Main 材质行。普通帧为该投影体调用 PrepareDraw 时启用 coverageOnly，所需顶点属性来自 shadowAttributes，OPAQUE 为零，几何缓存键和候选的 UV0 布局不同。主行的首槽持有真实基色图时，该阴影角色还会查找独立 Coverage 材质行。两项均在 Adopt 后才可能首次物化。候选 READY 可先于这些资源的生成和接受，实际阴影准入失败时活动组已经换成新版。此项由 B 沿实际绘制调用链和缓存键确认。
- 整改与验证要求：把同一候选实际需要的静态消费角色纳入准备、图交接和接受校验。用有基色纹理且确实进入阴影 caster 列表的 OPAQUE 模型修改外部依赖，观察候选阶段的顶点/索引范围与覆盖材质，证明其完整接受后，采用后的首个正常阴影图可复用同一已定义存储。用容量不足或生产者未获接受的对照确认旧组保持活动。
- [x] A 已整改并自检
- A 修正与证据：候选按与正常绘制相同的角色准备静态布局、覆盖行、辅助表面行及所需纹理。用带 UV0 基色图的 OPAQUE 模型改写几何和纹理依赖。票据 24 裁剪 caster 几何写入后旧组保持活动，补齐后方可采用。首个正常阴影图在票据 33 提交，4 个 caster 使用候选已接受的同缓冲及区间，顶点 120 字节、索引 12 字节、覆盖材质行 752 字节，共 1 个原生批次。 [定向回放](../../../../build/d16-t01/a-fix-1/shadow-retirement.log) · [回放判据](../../../../build/d16-t01/a-fix-1/CorrectionCases.hpp)
- [x] B 已复核通过
- B 复核与证据：核对候选与正常 Draw 共享顶点布局选择、覆盖行判定和辅助表面纹理槽选择。独立原生回放中，票据 23 缺少 caster 生产者时旧版本继续绘制，候选保持 Preparing。重新接受并采用后，票据 32 的首个正常阴影图确认 4 个 caster、1 个原生批次，复用同一顶点 120 字节、索引 12 字节和覆盖材质行 752 字节的已接受区间。候选用途及 View 独占数据边界的注释已核对。 [B 原生定向回放](../../../../build/d16-t01/b-recheck-1/shadow-replay.log)

### CR-002 [P1] 同一轮重规划再取消会丢失已驻留候选的退出通知

- 位置：AssetBrowser::State::RetirePlan、AssetBrowser::TakeReleased、主循环消费顺序及 ForwardRenderer::ReleaseModelCandidate。 [资产会话](../../../../Editor/Session/AssetBrowser.cpp) · [主循环](../../../../Runtime/Main.cpp) · [Renderer 接收](../../../../Engine/Renderer/Paths/Forward.cpp)
- 依据：候选撤销或失配必须推动缓存退出。仍在途的访问由对应槽保活，离开后可归还范围。 [候选退休规格](specs/static-gpu-residency/spec.md#scenario-withdraw-a-candidate-without-relying-on-visible-draws)
- 问题：上一轮 Renderer 已持有候选 2。本轮 CPU 推进时同源组增加成员，Plan 将 2 的退出通知写入单槽 released，并生成候选 3。随后同轮 UI 取消 3，RetirePlan 用 3 覆盖通知。Runtime 在 UI 之后只读到 3，Renderer 对 3 无持有并返回，2 继续保有几何、材质和纹理。模型表回收也会排除该候选所固定的版本。定向回放在真实 AssetBrowser/Scene 边界实测 original=2、replanned=3、released=3、无第二条回执，使用注入的 READY 回执隔离 CPU 顺序。 [B 定向对照](../../../../build/d16-t01/b-review/boundary-replay.log)
- 整改与验证要求：让实际已交给 Renderer 的候选退出得到确定交付。回放同一轮先改组、再取消，证明原持有代立即失去新命中资格。若旧工作仍在途，再核对最后一个访问完成后范围和预算可复用。
- [x] A 已整改并自检
- A 修正与证据：Editor 领取候选时记录向 Renderer 的交付，Runtime 消费该代的退出回执后方可领取后继。同轮重规划为 3 并取消，交回 Renderer 已持有的请求 2，候选几何立即退出新命中资格。暂停槽轮转时保有 420 字节待退休几何，后续安全复用使其降为 0，已用几何由 708 字节降至 288 字节。新候选可再次准备并实际绘制。 [定向回放](../../../../build/d16-t01/a-fix-1/shadow-retirement.log)
- [x] B 已复核通过
- B 复核与证据：AcquireGpu 标记已交付资格，尚有退出回执时暂缓领取后继。独立回放同轮重规划到 3 并取消，Runtime 收到的是原请求 2 的唯一退出回执。已退出几何仍有 420 字节在途，槽实际轮转后待退休字节归零，已用几何由 708 降为 288，后继候选重新准备并绘制。会话交接及 Renderer 退休注释已核对。 [B 原生定向回放](../../../../build/d16-t01/b-recheck-1/shadow-replay.log)

### CR-003 [P2] Windows 上同一源文件因路径拼写分成两个采用组

- 位置：ResourcePath::Parse、AssetManager 登记查找、SameModelSource、ValidateModelGroups 及 AssetBrowser::Missing。 [路径读取](../../../../Engine/Core/ResourceIO.cpp) · [登记查找](../../../../Engine/Asset/AssetManager.cpp) · [模型分组](../../../../Engine/Asset/ModelAsset.hpp) · [Scene 分组预检](../../../../Engine/Scene/SceneTransactions.cpp) · [目录缺失判定](../../../../Editor/Session/AssetBrowser.cpp)
- 依据：普通导入与浏览器导入须按规范模型路径和实际源 scene 使用同一组。v1 文档中该组只能对应一个可保存的源指纹。 [源分组设计](design.md#source-mapping) · [持久化规格](specs/scene-document-persistence/spec.md#requirement-resolve-scene-and-asset-references-from-the-project-root)
- 问题：路径解析保留文件名拼写，读文件能打开 Windows 默认大小写不敏感目录中的同一个对象。登记、Scene 和目录仍按路径字符串区分。B 先用 Assets/Models/TRIANGLE.gltf 实例化，改动外部 buffer，再用 Assets/Models/triangle.gltf 实例化。两个路径经文件系统确认指向同一文件，两份固定版本的源指纹不同，SameModelSource 返回 false，普通实例化仍成功。随后按目录拼写刷新只触及其中一组，旧别名实例仍阻碍保存。完整目录也可能将同一文件的旧拼写误报为缺失。 [B 定向对照](../../../../build/d16-t01/b-review/boundary-replay.log)
- 整改与验证要求：在受控资产读取边界建立与实际文件一致的规范身份，并贯通目录、登记、Scene 分组和 v1 保存/打开。用同一文件的大小写别名重复该对照，验证单组冲突、一次采用及重开。已有 v1 拼写应可读取，大小写敏感目录内实际不同的文件须保持可区分。
- [x] A 已整改并自检
- A 修正与证据：显式冷加载从经验证的文件句柄取得实际拼写。大小写别名共用登记和实际源 scene 分组，混入新指纹的普通导入被拒绝，一次采用可重开。旧 v1 文件按原依赖路径恢复有效摘要，错误摘要被拒绝，重存输出规范拼写和对应摘要。另在启用 NTFS 大小写敏感的专用目录验证两个文件和登记独立，卸载后从同一保存文档分别冷开。 [生命周期回放](../../../../build/d16-t01/a-fix-1/lifecycle-replay.log) · [大小写敏感目录回放](../../../../build/d16-t01/a-fix-1/case-sensitive.log)
- [x] B 已复核通过
- B 复核与证据：固定磁盘拼写下的大小写别名共用登记，旧 v1 摘要和错摘要对照通过，实际大小写敏感目录的两个文件可独立保存并冷开。仍有同一来源拆组的可复现情况。场景固定 triangle.gltf 后，仅将磁盘文件改名为 TRIANGLE.gltf。两个拼写继续指向同一文件，原固定源的字节核对通过，完整目录刷新却将其标为缺失。再修改实际外部 buffer 并读取 TRIANGLE.gltf，SameModelSource 返回 false，ReplaceModelGroup 报无活动实例，普通实例化接受了新指纹，场景同时固定两代。AssetBrowser::Missing 与 Scene 分组按各自时点固定的路径拼写比较，冷加载的校正未覆盖已有活动组。 [B 生命周期回放](../../../../build/d16-t01/b-recheck-1/lifecycle-replay.log) · [B 大小写敏感目录回放](../../../../build/d16-t01/b-recheck-1/case-sensitive-replay.log) · [B 仅大小写改名对照](../../../../build/d16-t01/b-recheck-1/case-rename-replay.log)
- B 再整改与验证要求：在活动记录固定时，仅大小写改名且旧拼写仍可定位同一文件，目录刷新应保留来源关联，新内容继续受原组约束。用本轮探针验证旧版仍可见、混入不同指纹被拒绝、新版可经一次组级采用后保存并重开。保留现有旧 v1 摘要与大小写敏感目录独立文件对照。 [B 改名探针](../../../../build/d16-t01/b-recheck-1/CaseRenameProbe.cpp)
- A 再整改将实际目录的大小写查找规则用于登记、目录定位和 Scene 分组。沿 B 对照先改叶子文件的大小写，再改父目录的大小写，确认刷新保留旧画面及选择、原路径仍能读回固定字节、前后拼写共用登记。变更外部 buffer 后，普通导入和旧版保存均被拒绝。两个实例在一次确认后采用新版，票据 20 绘制新组，按实际拼写保存并卸载后，冷重开在票据 27 绘制匹配版本。旧 v1 摘要及错摘要对照、NTFS 大小写敏感文件独立保存和冷重开均通过。 [改名回放](../../../../build/d16-t01/a-fix-2/case-rename-replay.log) · [旧 v1 回放](../../../../build/d16-t01/a-fix-2/lifecycle-replay.log) · [NTFS 对照](../../../../build/d16-t01/a-fix-2/case-sensitive-replay.log)
- B 第二轮复核：独立夹具重现上轮仅改文件和父目录大小写的对照。旧画面和选择保持有效，新旧拼写沿同一登记，修改依赖后混合导入和旧版保存被拒绝。两个实例经一次采用由票据 20 绘制，保存并卸载后冷重开由票据 27 绘制。旧 v1 摘要、错误摘要及实际 NTFS 大小写敏感目录中的两个独立文件也通过。 [B 改名回放](../../../../build/d16-t01/b-recheck-2/case-rename-replay.log) · [B 生命周期回放](../../../../build/d16-t01/b-recheck-2/lifecycle-replay.log) · [B NTFS 对照](../../../../build/d16-t01/b-recheck-2/case-sensitive-replay.log)
- B 第二轮剩余问题：活动场景固定模型后，暂移模型和依赖以便修改同一 NTFS 目录的大小写敏感标志，再原样移回。原路径及依赖仍通过旧版本字节核验。更新实际外部 buffer 后刷新原登记，新旧记录有相同的 AssetId、精确路径和实际源 scene，仅目录规则和内容代不同。ResourceNameView::operator<=> 先比较规则，SameModelSource 与 ValidateModelGroups 因此将同一路径拆组。ReplaceModelGroup 报无活动实例，普通实例化接受新指纹，场景再次并存两代。 [名称比较](../../../../Engine/Core/ResourceIO.cpp) · [Scene 分组](../../../../Engine/Scene/SceneTransactions.cpp) · [B 目录规则变化回放](../../../../build/d16-t01/b-recheck-2/case-policy-replay.log)
- B 后续整改与验证要求：目录规则变更前后，同一登记及精确路径仍须受单个活动组约束。用本轮探针验证新指纹只能经组级处置生效，普通实例化保持旧组。保留已通过的改名、旧 v1 兼容和大小写敏感目录独立文件对照。 [B 目录规则变化探针](../../../../build/d16-t01/b-recheck-2/CasePolicyProbe.cpp)
- A 第三轮整改按精确路径和源 scene 维持组身份，对大小写不同的拼写双向核对目录证据。真实 NTFS 目录从不敏感切换为敏感后，原固定字节可核验，刷新共享原登记。新旧指纹混合的场景构造、普通实例化和旧版保存均被拒绝。票据 20 绘制一次确认采用后的原组，切换后新增的大小写同名文件独立登记，两个来源保存并卸载后于票据 27 冷重开并绘制。原有改名、旧 v1 摘要与错误摘要、大小写敏感文件独立冷重开回放通过。 [目录规则变化回放](../../../../build/d16-t01/a-fix-3/case-policy-replay.log) · [旧 v1 回放](../../../../build/d16-t01/a-fix-3/lifecycle-replay.log) · [NTFS 独立文件回放](../../../../build/d16-t01/a-fix-3/case-sensitive-replay.log)
- B 第三轮复核：同一路径从不敏感切换为敏感后，独立原生回放确认混合构造、普通导入及旧版保存被拒绝。原组在票据 20 一次采用，两项来源在票据 27 冷重开并绘制。文件及父目录仅改大小写、旧 v1 摘要与错误摘要、大小写敏感目录中两份独立文件的原有对照均通过。 [B 精确路径切换回放](../../../../build/d16-t01/b-recheck-3/case-policy-replay.log) · [B 改名回放](../../../../build/d16-t01/b-recheck-3/case-rename-replay.log) · [B 生命周期回放](../../../../build/d16-t01/b-recheck-3/lifecycle-replay.log) · [B NTFS 独立文件回放](../../../../build/d16-t01/b-recheck-3/case-sensitive-replay.log)
- B 第三轮剩余问题：在大小写敏感目录中固定 triangle.gltf，将同一目录改为大小写不敏感，再把同一个文件仅改名为 TRIANGLE.gltf。两个拼写仍打开同一文件，原固定字节核对通过，刷新后的完整目录也能由新条目匹配旧拼写。此时新拼写查找不到原登记。更新外部 buffer 后，冷请求建立另一登记，ReplaceModelGroup 报无活动实例，普通实例化接受新指纹并保留两代。ResourceNameView::Matches 要求新旧记录各自的目录规则同意别名，旧固定记录的敏感规则否决了当前已可验证的别名，和仅大小写改名且旧路径仍指向同一文件的恢复合同冲突。 [B 反向切换并改名回放](../../../../build/d16-t01/b-recheck-3/case-policy-rename-replay.log) · [仅大小写改名规格](specs/scene-document-persistence/spec.md#scenario-keep-a-live-model-group-through-a-case-only-rename)
- B 后续整改与验证要求：在采用与普通实例化前，使用当前可验证的来源证据处理规则变化后的大小写别名。回放从敏感切换为不敏感再改名，验证旧路径仍指向同一文件时可定位原登记和原组，普通导入拒绝混入新指纹，一次采用后可保存及冷重开。保留同一精确路径的规则切换、旧 v1 摘要和两个可独立打开的大小写拼写对照。 [B 反向切换并改名探针](../../../../build/d16-t01/b-recheck-3/CasePolicyRenameProbe.cpp)
- A 第四轮整改以当前受控路径和目录观测查找原登记，并按较新读取的目录规则关联两个固定版本。真实 NTFS 目录从敏感切到不敏感再改名后，新旧拼写仍打开同一文件。目录刷新前的加载请求复用原 CPU 版本，刷新目录也能定位原登记。修改外部 buffer 后的显式刷新得到新指纹，混合场景构造、普通实例化及旧版保存均被拒绝。两实例一次确认采用，在票据 18 绘制，撤销和重做通过，按实际拼写保存并卸载后于票据 25 冷重开并绘制。 [反向切换并改名回放](../../../../build/d16-t01/a-fix-4/case-policy-rename-replay.log) · [原同路径切换回放](../../../../build/d16-t01/a-fix-4/case-policy-replay.log)

- B 第四轮复核通过。敏感目录切换为不敏感再改名后，前后拼写共用原登记，真实依赖更新后，混合指纹的构造、导入及旧版保存均被拒绝。票据 18 绘制了一次确认采用后的两个原实例，撤销和重做通过，卸载后票据 25 绘制冷重开的规范引用。反向规则切换、父目录与叶子改名、旧 v1 摘要及独立双文件对照也通过。 [反向切换并改名](../../../../build/d16-t01/b-recheck-4/case-policy-rename-replay.log) · [精确路径切换](../../../../build/d16-t01/b-recheck-4/case-policy-replay.log) · [仅改拼写](../../../../build/d16-t01/b-recheck-4/case-rename-replay.log) · [独立文件](../../../../build/d16-t01/b-recheck-4/case-sensitive-replay.log)

### CR-004 [P1] 目录确认模型缺失后，待提交的浏览器实例化仍会写入场景

- 位置与依据。面板的 Instantiate 经 EditorSession 进入 SceneImport。完整目录确认所选源消失时，对应的待应用意图应随选择一起退休。 [工作区分发](../../../../Editor/Session/EditorSession.cpp) · [实例提交](../../../../Editor/Session/SceneImport.cpp) · [目录缺失场景](specs/editor-asset-browser/spec.md#scenario-retire-a-selected-source-removed-from-the-catalog)
- 实际结果。已有一个活动实例，再从面板实例化同一来源。字段编辑手势使第二笔请求停在 CpuReady。源移出目录后，完整刷新清除了选择并显示原实例来源缺失。结束手势后，SceneImport 仍提交第二笔事务，模型根数由 1 增至 2，文档版本由 1 变为 2，撤销才恢复原状。整个过程中共享 CPU 请求与固定记录均有效。AssetBrowser::Advance 处理选择与采用计划的失效，SceneImport 的提交资格单独存放。 [原生复现](../../../../build/d16-t01/b-recheck-4/browser-boundaries.log) · [用例](../../../../build/d16-t01/b-recheck-4/ReviewCases.hpp)
- 整改与验收。让完整目录对匹配浏览器实例化意图的缺失结论在提交前生效。以相同手势暂缓提交，分别验证完整目录缺失时根数、文档版本与历史保持原值，部分目录或仅移除无关来源时合法意图仍可完成。同时检查独立读者仍能使用同一 CPU 请求。
- A 在 SceneImport 提交前核对该浏览器意图的来源。完整目录确认缺失时取消待提交实例化。同一手势回放中根数保持 1、文档版本保持 1，撤销只撤销原实例，共享 CPU 请求仍交付同一固定版本。部分目录、移除无关来源和手动指定路径三项对照均完成一次合法提交。 [原生回放](../../../../build/d16-t01/a-fix-5/browser-boundaries.log)
- [x] A 已整改并自检
- [x] B 已复核通过
- B 第五轮复核。完整目录确认浏览器原目标缺失后，等待编辑手势的实例化转入 Cancelled。结束手势后，根数和文档版本均保持 1，撤销与重做只作用于原实例，共享 CPU 请求仍交付原固定记录。部分目录、移除后来选中的无关来源、显式路径导入三项对照均各自完成一次合法提交。 [独立原生回放](../../../../build/d16-t01/b-recheck-5/browser-boundaries.log)

### CR-005 [P2] 纹理或环境仅改文件名大小写后，面板丢失选择并重复登记

- 位置与依据。ScanCatalog 在图像和环境条目中留下空的目录规则，AssetBrowser::Missing 据此按精确拼写判断缺失。FindRegistered 和请求准入的别名查找只对模型生效。浏览选择按当前可解析的项目相对来源及类型标识，完整刷新可以退休已消失的来源。 [目录枚举](../../../../Engine/Core/ResourceIO.cpp) · [目录及登记](../../../../Engine/Asset/AssetManager.cpp) · [面板缺失判断](../../../../Editor/Session/AssetBrowser.cpp) · [浏览规格](specs/editor-asset-browser/spec.md#requirement-browse-project-assets-from-a-bounded-directory-snapshot)
- 实际结果。在普通 NTFS 目录分别加载并选中 Surface.png 和 Studio.exr，仅改为 SURFACE.png 和 STUDIO.exr。两次均验证前后拼写指向同一个文件，旧记录的实际字节复核通过。完整快照列出新拼写，旧选择却被清除，新行查不到原登记。再次加载新行时产生第二个 AssetId，旧登记仍然 CpuReady。 [PNG 与 EXR 回放](../../../../build/d16-t01/b-recheck-4/browser-boundaries.log) · [用例](../../../../build/d16-t01/b-recheck-4/ReviewCases.hpp)
- 整改与验收。让图像和环境的选择、行状态及加载/卸载引用同一可核实来源。重放两种资产的仅大小写改名，检查选择保持可定位、重新加载复用原登记、从当前行可以卸载，并用实际删除及大小写敏感目录中的两个独立文件作对照。
- A 让纹理与环境的目录项和请求准入沿用已核实的文件查找规则。真实 PNG 与 EXR 改名后，刷新前显式加载和刷新后新行加载均复用同一登记和请求，选择仍定位到当前行。新行可卸载原登记，持有的版本仍可读取。源移出目录后选择清除，NTFS 大小写敏感目录中的同名单独加载，一条卸载后另一条仍为 CpuReady。 [原生回放](../../../../build/d16-t01/a-fix-5/browser-boundaries.log)
- [x] A 已整改并自检
- [x] B 已复核通过
- B 第五轮已通过的对照。PNG 与 EXR 直接改名后，选择仍定位到新行，刷新前后共用同一请求，从新行可卸载原登记。真实移出文件会清除选择，已固定的版本仍可读。NTFS 大小写敏感目录内的两份文件可以分别加载、卸载。 [独立原生回放](../../../../build/d16-t01/b-recheck-5/browser-boundaries.log)
- B 第五轮剩余问题。先加载并选中 Surface.png，暂移文件，另一消费者按 SURFACE.png 请求并收到 Failed，再将同一文件移回原名。此时完整目录、原选择及 CpuReady 原登记均有效。接下来只改名为 SURFACE.png，前后拼写仍指向同一文件，原记录字节核验通过。选中新行时，FindRegistered 优先返回精确拼写的失败槽 1，遮住原槽 0。面板 Load 又将槽 1 发布为 CpuReady，两份登记同时就绪。随后从该行 Unload 只释放槽 1，同一行随即又查到仍然 CpuReady 的槽 0。Studio.exr 同一对照得到相同结果。 [登记查找与准入](../../../../Engine/Asset/AssetManager.cpp) · [面板动作](../../../../Editor/Session/AssetBrowser.cpp) · [原生结果](../../../../build/d16-t01/b-recheck-5/failed-alias.log)
- B 整改验收条件。同一份完整目录已证明别名有效时，当前行应显示原有的成功版本，Load 应复用其登记与请求，一次 Unload 后该行应显示未加载。按上述次序分别验证 PNG 和 EXR，保留大小写敏感目录中两个真实文件可独立卸载的对照。原固定读者继续有效。 [定向用例](../../../../build/d16-t01/b-recheck-5/FailedAliasCase.hpp) · [浏览规格](specs/editor-asset-browser/spec.md#scenario-preserve-a-registered-image-or-environment-through-a-case-only-rename)
- A 本轮在资产服务确认同源后释放未核实且未发布的多余登记。原样回放 B 的 PNG 和 EXR 用例，两种资产的当前行都显示原槽 0，Load 共用原请求，一次 Unload 后当前行即未加载。显式重试和延迟读取的对照中，在途别名退役，原固定读者可在卸载及重新加载后核对原字节。大小写敏感目录的双文件仍可分别卸载。 [B 用例回放](../../../../build/d16-t01/a-fix-6/failed-alias.log) · [在途对照](../../../../build/d16-t01/a-fix-6/alias-races.log) · [敏感目录对照](../../../../build/d16-t01/a-fix-6/browser-boundaries.log)

- B 第六轮通过的对照。先有成功登记、再出现失败别名时，PNG 和 EXR 在目录恢复后都显示原槽 0，Load 复用原请求，一次 Unload 后重新查询已无登记。显式重试先于目录刷新、延迟的 worker 读到恢复文件两项时序也通过。过期身份无法占用重载后的槽，旧读者仍可核对原字节。 [上轮用例原样回放](../../../../build/d16-t01/b-recheck-6/failed-alias.log) · [在途请求对照](../../../../build/d16-t01/b-recheck-6/alias-races.log)
- B 第六轮剩余问题。选中尚未加载的 Surface.png。在源暂不可读时，从面板加载原拼写，另一消费者请求 SURFACE.png，两者都收到 Failed。将文件移回原名，完整刷新已确认两种拼写可定位同一文件。从当前行 Load 至 CpuReady 后点一次 Unload，再次选中同一行。刚加载的槽 0 已释放，但行状态查询仍返回另一个 Failed 登记。PNG 命中槽 1，EXR 独立执行相同操作命中槽 2。两类资产的固定读者均能核对原字节。 [定向结果](../../../../build/d16-t01/b-recheck-6/cold-alias-unload.log) · [复现用例](../../../../build/d16-t01/b-recheck-6/ColdAliasUnload.hpp)
- 源码定位。目录发布和 Submit 调用 RetireUnverifiedAliases 时，两个失败登记都缺少来源证据，因此均被保留。随后 Submit 只给被选中的登记更新准入证据，Publish 对已有该证据的登记跳过别名清理。卸载移除成功登记后，FindRegistered 依据同一份目录将旧失败槽返回给面板。 [登记准入、发布与查询](../../../../Engine/Asset/AssetManager.cpp) · [行状态展示](../../../../Editor/Panels/AssetPanel.cpp)
- B 整改验收条件。首次为这组拼写取得可信来源时处理已证实同源的多余失败登记。用上述 PNG、EXR 顺序验证一次卸载后当前行显示 Unloaded，两种拼写均查不到有效登记，固定读者仍可读。保留真实大小写敏感目录双文件的独立加载与卸载。 [浏览器卸载合同](specs/editor-asset-browser/spec.md#requirement-control-model-refresh-and-observe-the-effective-binding) · [敏感目录对照](../../../../build/d16-t01/b-recheck-6/browser-boundaries.log)
- A 本轮在首次确认同源时选出保留的登记，并回收其余无文件证据、未发布的同源登记。原样重跑 B 的 PNG 和 EXR 用例，两种资产在两个拼写都曾失败后成功加载，一次卸载后重选当前行均显示未加载，固定字节核验通过。显式冷请求和后台读取先取得证据的对照中，两种拼写卸载后均查不到登记。同内容刷新保留原版本并释放期间新增的多余登记。 [原用例回放](../../../../build/d16-t01/a-fix-7/cold-alias-unload.log) · [受控读取对照](../../../../build/d16-t01/a-fix-7/alias-races.log)

- B 第七轮复核通过。PNG 和 EXR 的两种大小写拼写在首次加载前均曾失败。文件恢复并刷新目录后，当前行成功加载。一次卸载后重选该行均显示 Unloaded，旧读者仍可核对原字节。显式冷请求或后台读取首先取得路径证据时，两个拼写在卸载后均查不到登记。先有成功版本再出现失败别名、同内容刷新及 NTFS 大小写敏感目录中的独立文件也通过回归。 [首次恢复及卸载](../../../../build/d16-t01/b-recheck-7/cold-alias-unload.log) · [先有成功版本](../../../../build/d16-t01/b-recheck-7/failed-alias.log) · [受控读取](../../../../build/d16-t01/b-recheck-7/alias-races.log) · [敏感目录对照](../../../../build/d16-t01/b-recheck-7/browser-boundaries.log)
- B 另外复查了解码失败的发布路径。已有可用 EXR，刷新任务在读正文前暂停。临时移走文件，由另一拼写发起请求，再在原路径放入可读的 PNG。恢复读取后，刷新请求报告 Failed 并保留原 EXR 版本，临时登记退出。显式卸载一次即可清除两种拼写，恢复原文件后，固定读者仍通过字节核验。 [定向用例](../../../../build/d16-t01/b-recheck-7/DecodeFailure.cpp) · [实际结果](../../../../build/d16-t01/b-recheck-7/decode-failure.log)

优先级用于排序：P0 紧急阻断，P1 高风险，P2 一般缺陷/规范问题，P3 局部可读性问题。所有正式问题均须关闭或由 B 有依据地撤回；非阻塞建议单独注明。撤回保留理由，不勾选为已修复。

## B 的注释覆盖

按本轮涉及的完整第一方文件填写，包含保留既有说明的检查结果。可按模块合并；简单访问器等注明共用说明即可，无需逐符号计数。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Engine/Asset、Engine/Core 的 AssetManager、GltfImport、GltfResources、SourceVerification、ModelAsset、ResourceIO | 目录输入、固定 CPU 发布和映射摘要 | 冷加载元数据、正文快照、目录证据与旧读者寿命 | 逐组件规则、观测顺序、登记查询和旧 v1 摘要复算 | CR-005 通过。已核对首次取得来源证据时的登记选择，以及完成包处理错误后旧读者的寿命 |
| Engine/Scene 的 Scene、SceneState、SceneTransactions 与 Editor/Commands/EditHistory | 事务候选、同源组、覆盖与历史 | 源引用预检、关闭相机引用和失败状态 | 删除闭包、逐个固定版本核对同源指纹、派生数据及提交顺序 | 已核对较新观测与同一源 scene 的组约束 |
| Editor/Session、Editor/Panels | 工作区快照、源检查、文件恢复入口和采用意图 | 候选借用、交付退出、旧 v1 回执 | 当前目录匹配活动记录，退出先于再借用，文件复查后验证活动计划 | 已核对发起来源、目录快照及手势期间的提交条件，CR-004 通过 |
| Editor/ImGui 的 AssetThumbnails、UiRenderer、UiTextures，Editor/CMakeLists.txt | 显示像素、有限作业、UI 纹理注册和目标归属 | CPU 借用截止、缓存代和提交后的保活 | 可见范围、取消/完成核对、交接与退休顺序 | 本轮注释校对完成 |
| Engine/Renderer 的 StaticDraw、StaticGpu、Forward、RenderGraph 与 Runtime | 候选静态存储与正常 View 的交接 | 槽保活、消费角色和精确区间的完整接受 | 共享布局、用途专属材质、布图和退出顺序 | 本轮注释校对完成 |

确认维护者能据此说明职责、正确用法、主要流程及失败后的状态。代码正确性与注释可读性分别给出结论；仅补充注释不代表代码审查已通过。

## 本轮验收与留存

- B 签收版本与结论。基准为 `v2.0` 的 `e7e40da26a7a210a1ba87245fb8a997b4e06e86b`，A 第七轮交接 SHA-256 为 `47b6a609b5290003866a8b2f49545a2b2d5ad92e95d4e900fbddf4c6879668bf`。CR-001 至 CR-005 全部复核通过，任务 6.4 已勾选。签收清单记录 B 完成注释和文档后的实际工作区，以及对应的正式产物与回放输入。 [签收清单](../../../../build/d16-t01/b-recheck-7/signed-inputs.json)
- B 注释结论。核对 AssetManager 与面板、缩略图及目录查询的直接调用关系。补充了保留登记的选择顺序，以及同内容复用和解码失败时如何使用文件读取证据。与 A 交接相比，AssetManager.cpp 仅变更独立注释行，代码与注释均通过复核。 [注释核对](../../../../build/d16-t01/b-recheck-7/comment-audit.json)
- B 验证。独立夹具重跑资产 CPU 检查、九项原生回放和七项受控读取对照。另用同批 Release 库验证 EXR 解码失败的路径，严格 OpenSpec 校验使用 1.13.2。原生环境为 Intel RaptorLake-S OpenGL 4.6，工作区操作由回放驱动。正式 Debug/Release 构建和启动复用 A 已匹配的证据。未做人工鼠标操作、跨设备或完整材质矩阵验证。 [生命周期](../../../../build/d16-t01/b-recheck-7/lifecycle-replay.log) · [阴影与退休](../../../../build/d16-t01/b-recheck-7/shadow-replay.log) · [规格校验](../../../../build/d16-t01/b-recheck-7/openspec-validation.json)
- A 最终验证：尚未执行。填写最终版本的原生 verify 及证据引用。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在相关阶段或工作包记录完成状态并引用该 change。
- 归档/重置条件：闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
