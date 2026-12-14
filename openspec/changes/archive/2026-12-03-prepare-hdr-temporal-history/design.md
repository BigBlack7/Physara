# Design

## Context

`CameraSnapshot` 已保存生产相机、有限裁剪投影、当前采样投影及物理曝光。`PreparedViewOutput::OpaquePlan` 和 `PlanReflectionForView` 各自比较相机, 最终 SSR 还要在组图时按实际路径、质量和参与生产的 Shader 核对。Runtime 已能按精确图出口获取透明前 RGBA16F 与 D32, 并交 `View::Publish` 随颜色发布。目前 `ObserveScene` 在切换准备归属时也会清空反射历史, 因而要将活动 Scene 的资格与最近一次成功生产记录分开。 [相机快照](../../../../Engine/Renderer/Prepare/CameraSnapshot.hpp) · [SSR 准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [View 发布](../../../../Engine/Renderer/View.cpp) · [Runtime](../../../../Runtime/Frame.cpp)

## Goals / Non-Goals

**Goals**　用现有 SSR 和普通场景颜色验证共用的历史前驱选择、合成输入身份与原子发布。现有 `compatiblePredecessor` 继续用于普通合成生产记录。

**Non-Goals**　高度雾的实际消费由 T02 接入, `TaaHdr`、采样序列、逐像素 reactive 和积累由 T03 接入。镜头及显示阶段沿后续工作包推进。 [阶段计划](../../../../Docs/History/Initial.md#dev-d15)

## Decisions

### 1. 复用相机和生产身份的共用比较项

从现有 View、Scene、相机和冻结布局中取得共用比较值。投影身份使用实际光栅投影的类型、横纵尺度、近面及远面语义, 包括无限远。相机选择与 cut 单独纳入。请求代用于过滤陈旧候选, 静态内容代用于历史失效。位姿、曝光与抖动随接受结果记录, 供重投影和曝光换算使用。普通合成和 SSR 共用这部分判断, 各自保留生产范围的比较。`compatiblePredecessor` 涉及整份普通合成, 单独作为 SSR 前驱会把透明程序和折射配方变化传给透明前历史。 [架构版本职责](../../../../Docs/Architecture/Scene.md#static-content) · [现有普通计划](../../../../Engine/Renderer/View.hpp)

保留反射已有的两阶段准入。准备时验证同一 View 与 Scene、相机和资源能否组成旧输入, 组图时用实际路径及 AO、接触、阴影和 SSR 相关配方结算。沿用对实际启用的程序及其 ABI 的跟踪和阴影的有效生产比较。路径、降级和热重载重试重算本次使用的角色及质量。使用阶段性的预估值会把尚未获准的效果写入接受记录。建史与追踪的区别属于回执, 前驱票据和物理槽属于资源身份, 这些值均由各自合同处理。 [角色生产摘要](../../../../Engine/Renderer/Paths/Forward.cpp) · [阴影采样比较](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [D14 反射设计](../2026-12-03-add-screen-space-reflections/design.md)

普通合成与 SSR 共用本次受光实际使用的阴影查询和前驱判断。请求改变时沿前后接收位姿核对实际灯组、过滤、投影和投射物, 单级联未使用的过渡比例允许接续。只在相应角色的其它生产输入也兼容时使用该前驱。普通合成在发布点还核对折射、BLEND 的实际程序及适用的色散档位。 [共用绘制准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [普通回执](../../../../Engine/Renderer/View.cpp)

随普通回执保留当次是否存在可读影图的绘制。设置与位姿同时改变时, 在每个有接收者的端点用两套设置核对生产, 包括当时没有准入影图的端点。无受光绘制的端点跳过试算。试算沿用冻结相机、可见灯及体积出口, 无需创建 GPU 资源。 [接收者和前驱判断](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)

### 2. 从实际采样投影取得对应的无抖动投影

保留有限稳定裁剪投影的用途。共享时域输入从实际采样投影去除像素抖动引入的 XY 偏移, 并用配套逆变换解释同一 raw D32 编码。转换沿用 `SampleOffsets` 的左上坐标、有效矩形及像素尺度, 可从现有快照和布局按需派生。直接把有限裁剪矩阵用于无限远 D32 会把相同的 raw 深度解释成不同视深。近面 0.1 m、有限裁剪远面 20 m 时, 无限远光栅在 10 m 产生 raw 0.01。沿视线移动后目标在前次位姿的视深为 8 m, 其参考 raw 为 0.0125。这个见证输入能区分两种编码。 [矩阵生产](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [投影与颜色约定](../../../../Docs/Architecture/Runtime.md#conventions) · [时域投影合同](specs/view-preparation/spec.md)

SSR 读取 `ReflectionHdr` 实际采样栅格, 复用 `PlanReflections` 已有的相对相机变换及 `ScreenAbi::ReflectionControls`。曝光比沿用双精度计算与尾数、指数分解, 保持放大和缩小的有效范围。T03 的稳定颜色与 jittered D32 将分别使用各自的 UV 解释。 [SSR 控制值](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [反射着色](../../../../Shaders/ScreenSpace/ReflectionTrace.glsl)

### 3. 由共享合成阶段标明深度来源与透明不确定性

沿用 `ForwardOutput::composite`、普通颜色来源和有效矩形。可由实际折射与 BLEND 生产阶段标明合成深度来源及是否存在透明不确定性。透明前和折射后的几何深度均与自身栅格的覆盖配对, 将有限远面有效零深度、背景和留边分开解释。BLEND 保留目的覆盖, 其几何遮挡来自代表性 D32, 重投影可靠性在没有配对逐像素标记时表达为未知。最终 alpha 和颜色各自表达几何覆盖与已合成辐亮度, 透明分层信息须由真实生产阶段提供。沿用当前合成图的生产阶段表达这些信息, 专用 reactive 资源随后续真实读者准入。 [合成输出](../../../../Engine/Renderer/Paths/Forward.hpp) · [共享透明阶段](../../../../Engine/Renderer/Paths/Forward.cpp) · [合成输入规格](specs/static-forward-rendering/spec.md)

### 4. 在原有发布点替换完整的 per-View 记录<a id="history-publication"></a>

Runtime 从本轮实际选中 View 的声明结果按图版本、用途和子资源取得保留出口, 核对附件范围与格式。View 接收完整候选, 校验它与当前请求、实际颜色生产、历史角色和非零正常提交票据的对应关系, 再一次换入成对资源、元数据与对应回执。相同票据下两路可以同尺寸, 也可能同时存在同尺寸的不透明深度与合成深度, 因而出口按实际版本定位。接受后的身份由 View 保存, 临时图 ID 仅用于本轮定位。 [发布入口](../../../../Runtime/Frame.cpp) · [保留出口](../../../../Engine/Renderer/RenderGraph/GraphResources.hpp)

| 本轮结果 | 历史状态 |
|---|---|
| 普通颜色接受, 本角色有完整合格出口 | 采用本次颜色、raw D32、矩形、生产相机、曝光与票据。候选若缺少可读前驱, 本次 SSR 使用环境反射并建史。 |
| 普通颜色接受, 该角色关闭或退回无历史计划 | 接受本次配方及原因, 解除该角色的旧取样资格。后续启用由新的成功配对启动。 |
| 无该 View 的正常接受 | 保留它最近一次成功记录。切换 Scene 只使旧记录在新 Scene 无取样资格。诊断保有自己的回执, 失败前缀用其真实票据退休。 |
| 有效提交之后交换失败 | 保留已接受的历史, 由宿主处理呈现错误。 |

View 将最近一次普通回执保留到下一次普通接受。按原 Scene 可查询反射状态、生产票据和追踪读取的票据。当前有效路径及取样仍要求匹配当前 Scene。材质诊断可更新自身显示记录, 旧普通回执继续对应原配对。 [View 查询与发布](../../../../Engine/Renderer/View.cpp)

复用图池的只读持有和单队列导入。下一图能按顺序消费接受的版本, 退休仍以最后实际访问完成和持有解除为准。录制前的共享容量拒绝继续沿 Runtime 的有界重试结算。未获可靠提交的前缀沿现有设备关闭合同收拢。 [资源池合同](../../../specs/render-graph-resource-pool/spec.md) · [提交与退休](../../../../Docs/Architecture/Lifetime.md#history-commit) · [Filament 历史参考](../../../../Docs/Reference/Filament/FrameEndAndDraw.md#f14)

## Risks / Trade-offs

| 风险 | 约束与检查 |
|---|---|
| 将有限裁剪矩阵、画布全尺寸或额外 Y 翻转用于 raw 深度 | 用相机移动的离轴标样, 独立验证无限远编码和有效矩形中的采样坐标。以有限透视及正交作直接消费者对照。 |
| 同一票据或同尺寸下混用角色或 View 的附件 | 用可区分的双 View、透明色与两个 D32 生产点读回, 逐票对照实际出口。 |
| 将帧号、热候选、全局 Shader 代或旧场景回退当成历史变化 | 在一条序列内对照上游和显示侧变化、连续位姿、cut 及暂时未接受的候选。分别核对当前原因与此前回执。 |
| 录制前的重试或带票据的错误前缀导致状态提前推进 | 组合主路和离屏路的两个保留方向, 对照同次取得、实际提交、旧资源可读和容量恢复。前缀与有效交换失败分别核对。 |

## Migration Plan

按正式 Physara 入口完成相机和合成输入、SSR 准入及 View 发布的顺序集成。现有单样本请求和场景 v1 可直接使用。构建和回退均使用与源码同配置的可执行文件及正式 Shader 包。A 本地检查后交独立 B 审查, 签收后沿现有验证、同步与归档入口收尾。 [构建入口](../../../../Docs/Build.md) · [任务与验收](tasks.md)
