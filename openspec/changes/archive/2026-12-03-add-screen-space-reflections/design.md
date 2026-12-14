# Design

## Context

`ForwardFrame::Declare` 在同一图中选用 Forward、Forward+ 或 Deferred 的表面及着色策略。T01 已提供覆盖、基底法线、粗糙度及按需的逐片元反射资格。当前 `ReadScreenLighting` 只取 AO，`EvaluateIbl` 已能接收预乘反射。天空用 RGB 写掩码保留不透明覆盖 alpha；其后的折射与 BLEND 会覆盖工作色，折射另有后段 D32。 [图组装](../../../../Engine/Renderer/Paths/Forward.cpp) · [共享光照](../../../../Shaders/Lighting/OpaqueLighting.glsl) · [环境镜面](../../../../Shaders/Lighting/Environment.glsl) · [天空混合](../../../../Engine/Renderer/Materials/StaticGpu.cpp)

`CameraSnapshot` 保存 stable/采样投影及逆矩阵、相机位姿、jitter 和曝光。现有 `compatiblePredecessor` 是普通颜色的前驱票据，比较键还包含折射、色散和 BLEND。Runtime 已按主/离屏 View 查找并发布各自的输出；图池支持同一 Graphics 队列显式只读导入已接受版本。 [相机快照](../../../../Engine/Renderer/Prepare/CameraSnapshot.hpp) · [View](../../../../Engine/Renderer/View.hpp) · [提交](../../../../Runtime/Frame.cpp) · [图池合同](../../../specs/render-graph-resource-pool/spec.md)

## Goals / Non-Goals

让一次可观察的相机移动能串起当前表面、历史命中点、镜面像素及两笔生产票据。沿用单样本、三路径和同一套光照公式。独立图片角色定义在本次消费者边界：D14-T04 建立 ReflectionHdr，D15-T01/T03 承接通用时域准入与 TaaHdr，D18-T04 承接保守层级穿越。 [提案](proposal.md) · [历史角色](../../../../Docs/Architecture/Output.md#temporal-contract)

## Decisions

### 1. 在透明后段覆盖前冻结工作色与深度

当选中的 View 有获准的反射需求，在 `AddSky` 之后、`AddRefractionAndSortedTransparency` 之前冻结同一画布的 RGBA16F 与不透明 D32。历史 RGB 是线性 Rec.709/D65 预曝光辐亮度，A 是本次不透明几何覆盖。若后继要覆盖工作色，将此版复制到独立、按本轮画布尺寸准入的单级历史色，包含已定义留边；无后继覆盖时可直接只读导出此版。D13 的折射深度另行复制，故通常可直接保留原不透明 D32 的 depth aspect。两次导出均记录图资源身份、实际范围和 ShaderRead 用途。被后续存活写覆盖的旧版本不能直接成为终态导出，已在 `OverwrittenExport` 中有明确诊断。 [图编译](../../../../Engine/Renderer/RenderGraph/GraphCompiler.cpp) · [图资源合同](../../../../Docs/Architecture/Frame.md#graph-resources)

本帧折射背景虽也在天空之后取色，却是按需裁出的同图 mip 链，没有自己的前帧深度和票据。将它留给原有折射消费者。下游 `CompositeOutput` 的颜色和深度则继续表达透明后的语义。D32=0 的有限远几何与同值空背景由历史颜色 A 辨认，精确读取两者时使用同一历史像素；SSRTrace 的 A 另存命中置信度。

### 2. View 的配对记录与一次接受

在现有 View 持有一个可选的反射历史记录，含两份有界保留导出、颜色与深度范围、View/Scene、内容版本、渲染与显示布局、实际相机、曝光、生产兼容信息及 ticket。准备值只借用已接受的只读快照；新候选和图内 TextureId 随本次尝试生灭。Runtime 在同一正常提交中先核对所属 View 的颜色候选、两项预期导出及各自的版本、范围、格式、布局、票据，再整体交给 View。两路使用同一个 ticket 时仍各按自己的出口核对。已记录的合法失败前缀只负责保活。提交接受后的 present out-of-date 沿宿主协议处理。队列读取可先于 CPU 观察到完成，存储回池服从最后一次实际访问的完成及外部引用释放。 [既有导出查询](../../../../Engine/Renderer/FrameGraph.hpp) · [保留资源](../../../../Engine/Renderer/RenderGraph/GraphResources.hpp) · [历史提交合同](../../../../Docs/Architecture/Lifetime.md#history-commit)

| 该 View 本轮的普通结果 | 本帧受光 | 本轮成功接受后的反射记录 |
|---|---|---|
| SSR 合格，首次启用或前驱不兼容 | 原 IBL，零屏幕贡献 | 用新配对开始，回执标明仅建立历史 |
| SSR 合格，前驱可读且兼容 | 导入该对，执行追踪与过滤 | 记录实际读取的前驱 ticket，再发布本次新对 |
| 以 Off、无消费者、不支持或录制前降级方式接受普通色 | 使用该计划已有的照明 | 结束旧配对的追踪资格，保留本轮原因 |
| 暂停、仅诊断、安全 UI、失败或本路未接受 | 沿原显示/失败协议 | 最近正常记录、相机和票据继续对应原提交 |

兼容键取本 View、Scene 与 RenderContentRevision、实际渲染/输出栅格及矩形、投影身份与参数、相机身份/cut、路径、格式/样本、有效输入代及导出点以前的受光配方。例如有效 AO/接触/阴影/SSR 质量、被使用的 Shader 内容及 ABI、环境输入均会影响结果。沿用现有生产摘要，一次提取其中影响反射角色的部分。仅透明或显示 Shader 换代不清空这对历史；静态内容编辑按 Scene 内容版本一律失效。连续位姿、采样 jitter、曝光倍率、正常可见集轮换和物理池换槽本身不构成 cut。冻结本轮实际获准的生产配置后才判定可读前驱，重试时按新计划重算。首次建立与后继追踪属于同一获准 profile；是否已有前驱、是否执行过追踪、前驱 ticket 和物理纹理 ID 都不进入兼容键，否则第一次接受会导致永久重新开始。 [现有候选与回执](../../../../Engine/Renderer/View.cpp) · [静态内容版本](../../../../Docs/Architecture/Scene.md#static-content)

### 3. 有界需求及两个质量档

按每个 View 冻结 Off/Low/High，沿用当前 Physical Lighting 中实际可组成环境镜面和 DFG 的普通不透明颜色分支。Direct、仅天空、独立透明、表面诊断和正交都能沿自己的合同出图。CPU 只剔除确定无合格基底的工作，含各向异性强度纹理等逐像素条件时由真实表面资格裁决。可追踪时将资格及精确基础深度合并进现有屏幕需求；AO 和预览决定还需要的更高级数。仅建立历史时，优先复用本次普通颜色和 D32，省去无读者的追踪、过滤、额外表面和上传。 [屏幕需求](../../../../Engine/Renderer/Paths/ScreenInputs.hpp) · [共同表面](../../../specs/screen-space-surface-inputs/spec.md)

| 请求 | 工作栅格 | 主轴 stride | 每像素步数上限 |
|---|---|---|---|
| Off | 无反射工作 | — | 0 |
| Low | 有效渲染矩形 | 2 px | 64 |
| High | 同上 | 1 px | 128 |

两档共用 3.0 m 最大射程、沿反射方向 0.01 m 的起点偏移和 0.10 m 的视深厚度。米制参数参照固定 Filament 的 `ScreenSpaceReflectionsOptions`；两个步数上限、High 的步长及历史深度容差是 Physara 本次选择。质量经常量传递。相同分辨率方便合格镜面逐像素取值，并使两个档位的差别集中在采样密度。 [上游参数](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/include/filament/Options.h)

容量估算包含所需前置表面、照明读取、历史色/深度、过滤中间层与在途持有。沿现有帧所有者的准备额度与录制前重试处理可选失败，先从受限路撤 SSR，再按实际剩余消费者重算公共输入。共享图规划容量失败沿已有有界 View 组合重试；正常色只在自己获接受后确认实际档位及原因。原生录制已经失败时继续走图错误/票据协议。 [图池与双 View 先例](../2026-12-02-add-screen-space-ambient-occlusion/tasks.md#final-verification)

### 4. 从当前射线到历史取色

当前实际采样投影沿 T01 的像素中心、有效矩形及 [0,1] Reverse-Z 合同重建位置，用相机旋转把世界空间基底法线变到 view space。反射方向取 `reflect(normalize(viewPosition), viewNormal)`。裁剪近面、有效矩形和剩余射程后沿屏幕主轴推进，在齐次插值 Q/k 中形成每段视深区间，以精确基础像素的正向米制视深判定与厚度带的交叠。排除起始像素、自交、背景、矩形外和不可表示的交点。已命中像素的实际表面位置用于历史深度核验，避免拿粗步进的远端位置作静态世界标记。 [位置重建](../../../../Shaders/ScreenSpace/Reconstruction.glsl) · [固定 DDA](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_light_reflections.fs)

在 CPU 以双精度组合当前 view 到历史 view 的相对变换，避免在 Shader 将大世界绝对坐标窄化后再相减。用历史实际采样投影得到 UV、clip w 和期望视深，检查视锥与矩形，在该历史像素读取覆盖、raw D32 和 RGB。以历史逆投影重建其视深，绝对差不超过 0.10 m 才采纳；倾斜边缘缺乏充分证据时保守退回环境。点取颜色与深度保证同一覆盖，过滤交给下一步。以边缘距离、剩余射程和朝向给出有界连续置信度，出界、完全背向或无命中置零。距离末段及图边内侧须有部分权重样点。位置重投影沿项目坐标约定，代码移植保留实际采用片段的版权和许可声明。 [项目采纳的采样约定](../../../../Docs/Architecture/Shading.md#surface-effects) · [上游来源索引](../../../../Docs/Reference/Filament/SourceIndex.md#f61)

历史预曝光颜色先换算到当前曝光域。合法极端倍率使用指数拆分或等价的安全乘除，避免仅因中间比值溢出就改变可表示结果；按既有工作色范围处理最终值。trace 以 `(incident × confidence, confidence)` 写入局部矩形的 RGBA16F，失效输入采用全零或等价的中性照明路径。

### 5. Gaussian 层级与三路径消费

采用固定 Filament 的逐级可分离 Gaussian 与配套 LOD。首核宽 21 个 texel，`sigma0 = (21 + 1) / 6` texel。每级从前一级降采样，按有效局部图像尺寸逐轴折半向下取整、最小 1，用相同的归一化核处理四通道，包含奇数边缘。横纵两次滤波的临时目标和源/目的子资源分别声明。设完整链含 n 级，按固定版本取 `max(min(4,n), n−4)` 个可用级，一级图只读基础级。用 `lodOffset = -log2(sqrt(2) × sigma0 × s)`、`d = -receiverViewZ`，将 `0.8614 × (log2(p² / d) + lodOffset)` 截到实际可采样级，再按相邻级插值。 [Gaussian 校准](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/PostProcessManager.cpp) · [上游 LOD](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_light_indirect.fs)

这里明确 Physara 的投影换算。上游在 `prepareMipmapSSR` 使用传入角度的正切除以高度。Physara 的透视相机可接受大于 90° 的垂直全角，直接取该全角的正切将失去正的 footprint。因此以实际反射栅格在 1 m 视深处相邻纵向像素中心的间距定义 `s = 2 / (H × abs(Pyy))`。H 是有效反射高度，Pyy 是采样投影的纵向尺度。该值与实际反投影一致，Gaussian 的 texel 宽度与方差常量沿用同一套校准。用普通与宽视场的独立几何标样核对该项目适配。 [上游相机角度](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/details/Camera.h) · [项目相机合同](../../../../Docs/Architecture/Scene.md#camera)

以基底资格和 trace 基础级的有效命中作布尔门，防止邻近有效样点的 Gaussian 尾部穿过新显露的边缘。合法接收点把过滤后的 RGBA 一起乘 `1 − smoothstep(0.60, sqrt(0.5), p)`，随粗糙度连续回到环境。使用共享 `EvaluateIbl` 中每个基底自己的 DFG、镜面 AO、能量补偿及层衰减，预乘 RGB 仅乘材质响应，环境独享环境强度。活动各向异性、独立清漆/Sheen 和透明自身按各自既有分支。直接光照亮的表面及不透明发光体可供合法命中取色。历史保存背景天空的 RGB，几何覆盖为零的天空像素没有射线交点。 [基底混合合同](specs/environment-lighting/spec.md)

补齐全屏追踪、过滤以及实际受光组合的生成接口和产品角色。透视质量、曝光、核与 LOD 参数作为数据，限制到同时可用的 IBL、AO、接触及阴影组合，维持材质家族和 Deferred 辅助分支的既有配方。以实际 shader 活动绑定、mip 范围、设备分阶段和合计限额准入。只准备当前计划需要的原生资源，热候选按既有完整代协议检查。 [Shader 缺项合同](specs/shader-generation-reload/spec.md)

## Risks / Trade-offs

| 风险 | 对应检查 |
|---|---|
| 两路共用 ticket，或者后段覆盖颜色，历史看似有值却来自错误的 View 或阶段 | 使用颜色和相机可辨的主/离屏标样，同时读透明前对、合成 HDR/D32 和历史票据。 |
| 反射方向、历史深度或抖动用错，静止正中镜面仍可能正确 | 以偏移透视和相机横移观察非对称发光目标及显露边缘，核对预测命中像素与前景拒绝。 |
| 重复乘置信度或曝光，清漆被一起替换 | 用部分权重、独立上层高光、两次已预热的环境强度与 +1 EV 对照明确区分各项。 |
| 真正参与的角色换代、在途 resize 或中性重试破坏前驱 | 区分上游与下游单一改动，按本路匹配读回检验只读旧对、成功新对及容量恢复。 |

## Migration Plan

沿用 v1 的主 View 可选请求字段，缺省 Off；保存时省略 Off，非法字段沿候选整份回滚。设置进入现有 EditorSession 事务，运行时历史及离屏请求随会话管理。已启用的场景可通过 Off 回到原环境照明。需要由旧版二进制读取时，先用本版保存 Off 以移除新字段。 [场景文档增量](specs/scene-document-persistence/spec.md)
