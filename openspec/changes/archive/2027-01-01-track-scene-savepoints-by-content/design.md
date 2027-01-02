# Design

## Context

[I02-D02-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t02) 的[目标与边界](proposal.md)涉及三处独立判断。以下是提案基准 `v2.0@5e5ef4a` 的源码观察。

| 入口 | 现状与影响 |
|---|---|
| [SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp) 的 `State::Current`、`Status`、`Begin` 和 `Advance` | 用 Scene 身份、Scene 文档版本、主 View 文档版本组成 `SceneDocumentVersion`。当前版本与 `saved` 的差异既决定星号和无放弃授权的替换，也拦截过期的保存后继续。后者必须保留。 |
| [EditHistory](../../../../Editor/Commands/EditHistory.cpp) 与 [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp)、[View 请求](../../../../Engine/Renderer/View.cpp) | 64 条历史混排场景、View 和面板显隐。撤销删除会恢复稳定 ID 及主 View 相机引用。撤销、重做、预览后恢复原值都可能推进版本。直接请求与异步编辑也能改变内容。 |
| [EditorSession](../../../../Editor/Session/EditorSession.cpp) 和 [Runtime](../../../../Runtime/Main.cpp) | `RequestWindowClose` 先于当轮 `AdvanceSceneDocument`，未修改时可直接返回退出。文件回执、切项目、导入和属性采用依次推进，之后才布局。星号、详情和下一次决定可能在同一文档版本上看到不同保存结果。 |

[现行保存回执](../../../specs/scene-document-persistence/spec.md#requirement-acknowledge-only-the-saved-document-and-operation)和[层级改名](../../../specs/editor-session-input/spec.md#requirement-keep-hierarchy-interactions-bound-to-their-original-targets)把后续编辑的提示延长到下一次保存。按计划，差异消失也应清除提示。两份增量同步修订此处，保留[版本推进](../../../specs/static-scene/spec.md#requirement-advance-distinct-revisions-on-accepted-state-changes)、[历史重放](../../../specs/editor-domain-edits/spec.md#requirement-replay-completed-edits-with-undo-and-redo)和[主循环顺序](../../../../Docs/Architecture/Runtime.md#frame-flow)。

## Goals / Non-Goals

- 由单文档协调器判断当前持久化内容是否与基线一致。继续原操作前仍须核对原项目、文档、版本、操作号和目标。UI 只展示结果、提交意图。
- 维持 [v1 字段](../../../specs/scene-document-persistence/spec.md#requirement-store-one-versioned-scene-document-and-stable-references)和[事务边界](../../../../Docs/Architecture/Scene.md#asset-persistence)。不改历史容量、撤销粒度、手势提交规则、源重载判据、GPU 状态或退出协议。不引入磁盘监视、自动保存、差异列表或新的通用版本系统。

## Decisions

<a id="content"></a>
### 1. 保存一份脱离运行期资源的内容基线

以[写出端](../../../../Editor/Session/SceneDocumentWrite.cpp)实际写入的类型化值为准。在 Editor 文档层从自持快照建立可比较的记录，并用同一字段规则直接核对当前只读记录。只留值和稳定引用，不把网格、像素、固定资产强引用或 Scene 借用带到长期保存点。

| 内容 | 比较依据 |
|---|---|
| 实体与层级 | 按稳定 ID 对齐并核对集合，比较父级、名称、本地 TRS、实体显隐、组件有无及 v1 值。区分实体显隐与视口面板显隐，锥角仅用于聚光灯。排除世界矩阵、运行期句柄、ID 分配进度。 |
| 实例与覆盖 | 模型按项目相对路径、所选 scene、`sourceVersion`，节点按实例 ID 和源节点。按 Primitive 与纹理槽核对[稀疏记录](../../../../Engine/Scene/SceneMaterial.hpp)，保留继承、显式同值、零、false 和无限的语义。外置图像取写入路径、用途及实际覆盖的采样和 UV 参数。 |
| 世界与主 View | 环境取路径、旋转、强度和两种用途，区分缺席和已配置的雾。比较完整 [ViewDocumentRequests](../../../../Engine/Renderer/View.hpp)，包括绑定相机时保留的导航位姿和暂未生效的请求。排除预览、普通阴影运行期设置、诊断、选择、布局和其他 View。 |

用现有合法字段的值相等关系，遵循 v1 可省略字段的缺省解释和通用路径分隔符。不得按 UI 小数位或画面接近程度消去细微编辑。[实体记录](../../../../Engine/Scene/Scene.hpp)等默认相等比较包含资产指针，不能直接用来定义文档等价。`openedSourceHash` 仍供[采样入口](../../../../Runtime/Benchmark.cpp)确认打开的文件字节，不覆盖保存点。历史游标无法区分同深度分支，单独使用命令 ID 又无法识别直接改回原值。

<a id="publish"></a>
### 2. 在可失败步骤结束后一起发布

| 边界 | 所有者和结果 |
|---|---|
| 挂接与 `State::Install` | 挂接以初值为准。Open 用[已解析并校验的候选](../../../../Editor/Session/SceneDocumentAssets.cpp)，New、Close Scene 和切根用新文档及缺省主 View。预备基线及 View 更新后再切换预览和发布。任一步失败不替换旧文档或清空历史。 |
| `Begin` 受理 Save / Save As | 在动作到达的编辑边界捕获一次。由同一份 `SaveDocument` 的实体、环境、雾和 View 请求准备待确认的内容，随唯一活动操作持有。可失败的存储准备在入队前完成。原 worker 只处理自持输入，按原策略核验来源、写出和提交。 |
| `Advance` 取回成功 | 匹配会话、文档和操作后，将待确认内容、捕获版本及路径一起转为当前保存记录，失效旧比较结果，再处理跟进。提交之后不为建立基线重新取快照或分配。最近记录、目录刷新和后续动作各自报告结果。 |
| 冲突、失败、取消、停机或过期 | 待确认内容无发布权。旧路径与基线保留，当前修改仍相对旧值判断。沿用[提交与取消裁决](../../../specs/scene-document-persistence/spec.md#requirement-save-an-immutable-revision-with-safe-file-replacement)与[停止规则](../../../../Docs/Architecture/Lifetime.md#shutdown)。提交已胜出按实际文件收拢，不能给停止的会话补发成功。 |

若在完成时从活动 Scene 重建保存点，会把未写入文件的新编辑误标为已保存。长期保留整个写入快照又会延长大模型和图像寿命。上述选择多留一份基线和至多一份在途内容，空间按对应的持久化记录增长，替换、取消收尾或退出即释放失效记录。

<a id="comparison"></a>
### 3. 复用已有版本跳过重复比较

`SceneDocuments` 提供一个内容判定，供 `Status().modified` 和 `Begin` 的无放弃替换准入共用。对同一文档和同一基线，按 Scene 文档版本复用最近一次 Scene 比较结果，主 View 请求独立核对。与捕获版本相等的部分可直接判相同。安装或确认保存必须使缓存失效，即使当前版本未动。基线相同期间，重复查询和仅 View 变化无需再扫实体。

Scene 版本改变时用 [VisitEntities](../../../../Engine/Scene/Scene.cpp) 在 owner 线程同步核对已接受记录和数量，按稳定 ID 匹配，发现差异可停止后续字段比较。一次精确相等判定最坏要访问全部记录。既不在状态查询里复制整棵场景、读取文件或做 JSON 编码，也不依赖仅供渲染的增量，它可能跳过改名。若不能完成可靠的比较，保留未保存保护并报告原因，不能缓存假相等。各 owner 保持[原重放语义](../../../../Docs/Architecture/Scene.md#edits)。

<a id="authority"></a>
### 4. 只把内容匹配用于新的未保存判断

[顶栏](../../../../Editor/Panels/Workspace.cpp)、[详情](../../../../Editor/Panels/WorkspaceFeedback.cpp)、[文件弹窗](../../../../Editor/Panels/DocumentPanel.cpp)、项目选择和退出读取同一状态。新请求按当前内容决定是否提示。带放弃、覆盖或先保存决定的请求仍逐项匹配原版本、目标及相应操作资格，包括布局后发生同批编辑的情况。不能在旧授权失配时降级成一次新请求。`Advance` 保留捕获版本检查，切项目在 `CommitProject` 再验确认版本和目标根。保留 [T01 输入与取消边界](../2026-12-31-unify-scene-save-workflow/tasks.md#final-verify)。

假设上次成功保存甲，本次捕获乙，且甲、乙、丙的内容不同。

| 取回成功前的活动内容 | 成功前星号 | 成功后星号 | 本次先保存决定 |
|---|---|---|---|
| 乙，未再编辑 | 有 | 无 | 其余资格有效才可继续一次 |
| 丙 | 有 | 有 | 拒绝并说明原因 |
| 丙再撤销回乙 | 有 | 无 | 版本已变，须重新发起 |
| 撤销回甲 | 无 | 有 | 版本已变，须重新发起 |

最后一行也影响**普通保存期间新到的原生关闭**。在受理时记录该快照是否不同于原基线，文件槽串行，结算前基线不会被另一笔保存改写。若当前恰好匹配原基线而尚有可能发布不同内容的保存，`RequestWindowClose` 须保留窗口。复用关闭弹窗，说明等待保存结果，允许取消关闭，暂不提供可直接退出的 Close。结算后按实际内容给出适用选项，须对当前选项重新激活。普通保存期间原本就有未保存修改时，保留主动放弃和取消的入口。无冲突的干净文档沿用直接退出。

关闭等待不阻塞[文件推进](../../../specs/runtime-lifecycle/spec.md#requirement-advance-scene-document-work-at-the-continuing-input-boundary)。重复关闭不叠加意图。当前文档、版本或可选动作变化时更新相应按钮的输入资格，保留仍有效的 Cancel。取消提示只结束该次关闭，不自动取消独立写入。已选择 Save and Close 后的文件取消仍按操作号结算。避免把 `modified` 强行置真来代替等待，也避免把普通成功回执当作退出许可。

## Risks / Trade-offs

- **字段偏离 v1** → 用实际文件和重开后的稳定身份、稀疏覆盖及请求做独立对照。后续新增持久化字段时需一并核对保存点。本次不预加字段。
- **频繁预览反复遍历** → 比较时只借用当前值。用重复状态读取、只改 View、连续 Scene 编辑与取消检查遍历及编码次数，记录最坏范围，不作提速承诺。
- **保存成功未触发编辑事件** → 在同一组当前版本上先读状态、再消费回执、再读状态。分别核对磁盘、星号和跟进次数。检查手势中断后恢复的值，避免把瞬时预览或旧按下当作新的退出决定。

## Migration Plan

改动只在会话内生效。现有文件、旧程序回读范围、用户设置和项目目录均不迁移。实施时一并更新[提交点说明](../../../../Docs/Architecture/Scene.md#asset-persistence)与[用户操作](../../../../Runtime/Runtime.md#edit)。回滚时整体撤回本次协调器与消费者变更，恢复按版本提示的行为，无须回写任何场景文件。
