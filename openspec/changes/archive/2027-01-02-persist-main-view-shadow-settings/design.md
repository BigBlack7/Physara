# Design

## Context

[提案](proposal.md)对应 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)。当前 [View](../../../../Engine/Renderer/View.hpp) 将 `contactShadows` 放在 `ViewDocumentRequests`，另在 `m_ShadowSettings` 持有普通阴影。[编辑会话](../../../../Editor/Session/EditorSession.cpp)对前者调用 `EditMainView`，后者直接调用 `RequestShadows`。因此后者既未进入文件快照，也未进入历史和内容基线。[View 准备](../../../specs/view-preparation/spec.md)和[编辑器诊断](../../../specs/editor-diagnostics/spec.md)两条旧要求明确写有会话限制，本次按已确认计划修订。其余投影、接触、版本和文件安全合同继续适用。

## Goals / Non-Goals

- 每个 View 对普通阴影持有一份类型化请求。主 View 的编辑、撤销、存盘和取景后的实际着色消费同一值。能在受限设备上保留未能实现的创作意图。
- 只扩展现有 v1 与阴影设置区。保留现有可写控件，不添加高级编辑器、自动调档写回、单灯设置、额外 View 存档或格式转换器。保持窗口、布局、选择、诊断、GPU 状态各自的寿命。无画质算法调整和性能结论。

## Decisions

<a id="format"></a>
### 1. 一个可省略的完整 v1 对象

[字段和缺省](specs/scene-document-persistence/spec.md)直接对应 [ShadowSettings](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)。沿用 v1 可选对象与小写枚举，`contactShadows` 仍是同级字段，Off 仍省略。单独存开启状态会丢掉过滤和预算。按成员分别补缺省会把截断对象解释成新的合法请求。八项按语义全等缺省才省略，关闭仍能保存调过的参数，显式合法全缺省对象读入后可省略重存。固定 v1 缺省值，设备上限变化不能改写旧文件语义。

[读取](../../../../Editor/Session/SceneDocumentRead.cpp)沿用字段白名单、重复键拒绝和结构预算。布尔、枚举、整数字段严格按 JSON 类型读取，预算用字节，在支持范围内可由 `Index()` 无损转到 64 位。米数和比例保留双精度，将新对象纳入已有数值路径追踪，拒绝溢出和非零下溢为零，允许合法零比例。[写出](../../../../Editor/Session/SceneDocumentWrite.cpp)只编码已接收快照，计入原节点与字节上限。枚举文本归文件边界，领域范围由 View 复用同一校验，失败能带回字段。合法距离在特定相机下没有接收区间时，交给当轮规划说明原因。

<a id="publish"></a>
### 2. 统一请求值，分开文档与阴影版本

把 `ShadowSettings` 纳入 `ViewDocumentRequests`，撤去并行可写副本。保留 [View 的类型化读写入口](../../../../Engine/Renderer/View.cpp)，直接请求和文档更新共用预检与发布逻辑。离屏 View 独立持有同型值，文件只捕获主路。将[正常及不可用准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)、深度接收、[固定采样](../../../../Runtime/Benchmark.cpp)和[报告](../../../../Runtime/BenchmarkReport.cpp)对齐同一来源。固定采样保留阴影代检查及原报告字段和单位，避免输出两份可能不一致的请求。

| 被接受的变化 | 版本与发布结果 |
|---|---|
| 普通阴影任一值改变，含关闭期间改参数 | 文档代和阴影请求代各推进。旧准备失效，关闭释放 View 的深度复用引用，在途资源按票据退休。保留带原身份的已接受颜色 |
| 只改接触档位 | 按原文档代发布，普通阴影与诊断不变 |
| 只改级联或局部灯诊断 | 只推进阴影请求代。预览和诊断均不进入保存点或历史 |
| 同值、错误身份、非法值或所需版本耗尽 | 同值无操作，其余拒绝并报告原因。均不写半份请求或移动历史 |

[安装文档](../../../../Editor/Session/SceneDocuments.cpp)现在先预检文档，再由 `RequestPhysicalLighting` 退出诊断，最后发布。退出诊断本身可能用掉最后一个阴影版本。将安装所需的诊断清空与普通阴影变更合入同一次 View 预检，记录原代和本次最终状态，两者合并只需一个新阴影代。预备好保存点和全部可能失败的工作，再在同一 owner 线程无失败地发布。即使文档值相同也要处理诊断退出。成功 Open 请求 Physical Lighting，切项目沿用启动预览，New / Close 沿用原预览规则并建立默认文档请求。失败或取消不切预览、不替换场景。单独打开后再补调一次 `RequestShadows` 会留下部分安装窗口。

<a id="edit"></a>
### 3. 用现有文档编辑和保存点处理普通阴影

[面板意图](../../../../Editor/Panels/Workspace.hpp)目前只有 View 和整份普通阴影值。让每次确认携带原 Scene、View 与改动字段，控件身份也绑定文档，按[已有输入规则](../../../specs/editor-session-input/spec.md)丢弃退役的交互。会话在帧边界向最新主 View 请求合入确认字段，走 `EditMainView` 和 [EditHistory::ApplyView](../../../../Editor/Commands/EditHistory.cpp)。这样同批的相机、接触、预算或撤销结果不会被旧面板快照覆盖。冻结、活动手势、旧目标或同值确认都不能误增历史或清掉可重做记录。

[SceneSavepoint](../../../../Editor/Session/SceneSavepoint.cpp)已按值比较主 View，[文件事务](../../../../Editor/Session/SceneDocuments.cpp)已基于同一快照编码并准备保存点，操作授权另看文档版本。沿用两条规则，避免额外脏标记和回执时重新采样。即使修改后撤销到相同内容，过期覆盖、关闭与切项目授权仍然失效。失败、取消及源冲突沿用现有[文件保护](../../../../Docs/Architecture/Scene.md#asset-persistence)。

<a id="observe"></a>
### 4. 用当前受光结果解释请求

[Render 页](../../../../Editor/Panels/Workspace.cpp)把现有四个普通阴影控件与接触档位标为随场景保存，距离、级数、分割权重和过渡用带单位或含义的只读请求摘要补齐。单列查看用的诊断选择，保留依赖说明、窄栏换行和 [Object 跳转](../../../../Runtime/Runtime.md#shadow-settings)。同步随包指南的实际入口、旧文件缺省与旧读取器限制。复用[逐灯检查](../../../../Editor/Panels/ShadowInspection.cpp)，不再建一套估算。

- [规划](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp)结合请求、当轮设备与项目上限选择统一边长和完整组。[投影](../../../../Engine/Renderer/Lighting/ShadowVolumes.cpp)使用请求的米制距离、级数和过渡。正交相机线性分割，另用透视输入判别分割权重。设备不支持、无接收覆盖或预算不足按现有原因退回，拒绝点光六面仍保留可用直接光。
- [接触准入](../../../../Engine/Renderer/Draw/StaticDraw.cpp)依赖实际主方向阴影组、普通不透明受光和可用屏幕输入。[颜色生产](../../../../Engine/Renderer/Paths/Forward.cpp)与[帧提交](../../../../Runtime/Frame.cpp)确认本帧是否追踪。可恢复的拒绝保留 High 请求并使用中性接触因子，已有影图仍按其独立资格消费。仅主方向光接受补充，按[既有着色合同](../../../../Docs/Architecture/Shading.md#shadows)核对。
- [诊断来源](../../../../Docs/Architecture/Lifetime.md#diagnostics)按场景、View、画幅、相机、请求代和带代灯身份匹配。计划按含空位的逻辑跨度核算，实际查询看最近普通受光票据和紧排物理层。没有匹配回执时标明未确认或上一次来源。准备、单灯诊断、其它 View 和旧色不能替新图作证。

## Risks / Trade-offs

- 严格 v1 旧程序不识别新对象 → 省略全缺省值，明确旧版回读边界。无损保留新请求优先于旧程序忽略未知字段。
- 更换请求后候选或拾取迟到 → 验证两种版本、当前匹配与发布资格，保留旧回执的真实身份。检查诊断不弄脏文件和历史，文档编辑不冒充相机跳转。
- [参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)的 12 个网格均关闭投影 → 原样副本核对层数和容量。另在可写副本设置可区分的投射物、受光面与近距接触，固定相机和照明，用有无遮挡、接触 Off / High 及对应票据区分两种效果。具体判据见[自检任务](tasks.md#evidence)。

## Migration Plan

读写、主 View 事务、界面和指南在同一候选交付。无需批量迁移，首次打开旧文件不落盘。回退程序前保留新作品，旧程序使用原 v1 副本。若需另存旧版可读副本，在新版中恢复普通阴影全部缺省并确认其余字段和资源也受旧版支持。该副本不保留自定义普通阴影，禁止静默删字段覆盖原件。
