# Design

## Context

[提案](proposal.md) 对应 [D14-T02](../../../../Docs/History/Initial.md#d14-t02)。当前 `DeclareView` 已把表面准备和普通颜色分开。Forward 与 Forward+ 按普通读者需要生成紧凑表面及主 D32，Deferred 在 SurfaceAux 后交付最终 D32/G1/G3。`AddDepthHierarchy` 按有效矩形生成共享前缀。现有 Deferred 和前向着色均传入 `NoScreenLighting`，共享光照已经用 `min(materialAo, screen.ao)` 调用 IBL。选择实际路径、图资源准入和提交接受沿各 View 的现有入口发生。 [路径](../../../../Engine/Renderer/Paths/Forward.cpp) · [屏幕输入](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [光照](../../../../Shaders/Lighting/OpaqueLighting.glsl) · [提交](../../../../Runtime/Frame.cpp)

## Goals / Non-Goals

**Goals**

- 用同一份覆盖、当前采样相机和着色法线求可重现的 SAO。光照与诊断从同一有效矩形读取最终结果。
- 状态由 View 和正常提交拥有，纹理与绑定由图和真实完成票据管理。关闭或退到中性时裁剪独占分支，独立 View 可继续按自己的请求工作。

**Non-Goals**

- 单标量 SAO 基线的后续能力包括 bent normal、GTAO、时域累积、MSAA 可见性以及带保守界的 Hi-Z tracing。接触阴影、SSR 和跨效果性能报告沿 D14 后续工作包推进。 [工作包边界](../../../../Docs/History/Initial.md#dev-d14)

## Decisions

### 1. 由实际准备的 View 和不透明颜色读者决定 AO<a id="ao-demand"></a>

将合法请求加入 `ViewDocumentRequests`，通过 `PreparedView` 与请求 revision 一起冻结。Editor 发送携带 Scene/View 身份的设置意图，沿 `EditorSession` 已有文档编辑入口提交完整请求。数值域由 View 的类型化校验统一持有，文档解析先检查字段、类型和原数值可接受性，再交付同一合法请求。失效身份或非法组合会拒绝整次更新。有效结果仍取自实际提交。 [请求数据](../../../../Engine/Renderer/View.hpp) · [视图准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [编辑事务](../../../../Editor/Session/EditorSession.cpp) · [View 规格](specs/view-preparation/spec.md)

决定 AO 有效性时使用实际选中的策略、当前 Physical Lighting 的照明环境及本轮能进入颜色计划的 OPAQUE/MASK 受光批次。天空用途、Direct 或诊断、仅表面、无消费及零强度都可能持有请求，仍按其实际读者组图。材质扩展批次按实际颜色配方参与判断。仅有 Unlit 或后段透明的画面无 AO 颜色需求。AO 的普通需求加入 `ScreenSurfaceNeeds`，使用自己的最高 mip，SSR 资格由独立读者设置。按 View 加入这一需求会使 Forward 与 Forward+ 在颜色前生成完整紧凑表面，再按现有只读 Equal 约定着色。Deferred 复用最终 GBuffer。单独的深度或预览读者沿 D14-T01 合并前缀。独立 Structure 重画会引入第二套覆盖判定和额外表面生产。 [路径选择](../../../../Docs/Architecture/Frame.md#paths) · [完整表面](../../../specs/screen-space-surface-inputs/spec.md)

### 2. 在当前栅格投影世界半径，用基础像素确定贡献

AO 沿固定 Filament 参考的 spiral SAO 结构实施。沿用项目的正向视深和 D14-T01 的 `ScreenSampleClip`、`TryScreenViewPosition`、`HierarchyPixel`。以有效矩形局部整数像素取样，其中心和当前采样逆投影共同确定位置。将世界单位着色法线旋转到同一 view space。设有效像素尺寸为 `(W,H)`、光栅投影对角尺度为 `(Px,Py)`，米制半径为 `R`。局部正交 footprint 使用 `0.5 × (W,H) × abs(Px,Py) × R`，透视再除以中心正向视深 `-P.z`。正交零近平面允许实际有限中心位置。位移从局部像素中心出发，所有采样在整数化前有有效范围，不用屏幕钳边生成重复遮挡。留边、显示分辨率、曝光和帧序号都不进入这项计算。 [屏幕重建](../../../../Shaders/ScreenSpace/Reconstruction.glsl) · [Filament Structure 与 AO](../../../../Docs/Reference/Filament/FrameGraphAndPasses.md) · [Scalable Ambient Obscurance](https://research.nvidia.com/publication/2012-06_scalable-ambient-obscurance)

| 档位 | AO 计算范围 | Spiral 样本 | AO 请求的最高 mip 上限 |
|---|---|---:|---:|
| Low | 半分辨率 | 7 | 2 |
| Medium | 半分辨率 | 11 | 3 |
| High | 全分辨率 | 16 | 4 |

实际级数受有效矩形、profile 可达取样跨度和当前层级合法范围约束。用像素坐标生成固定螺旋起角，径向按 `(i+0.5)/N` 展开，三圈，每像素最多执行该档的 `N` 个候选。以全分辨率局部像素的步长选粗层，例如 `floor(log2(max(1, stridePixels))) - 2` 截入该 View 的合法前缀。粗层空白足以跳过候选。它按固定顺序保存区域内的一个样本，无法为近远或厚度提供保守结论。对非空候选回到 mip 0 的实际像素确认覆盖与 raw depth 后重建。选择该做法是为了在背景跳过无效读，同时防止把粗层的代表深度安到不同的采样射线上。 [层级取样](../../../../Shaders/ScreenSpace/DepthHierarchy.glsl) · [层级 reduction](../../../../Shaders/Passes/ScreenSpace/DepthReduce.frag)

采用有界的距离与视空间法线核。以 `P` 为接收点、`Q` 为重建后的候选位置，令 `v = (Q-P)/R`、`s = dot(v,v)` 和 `b = bias/R`。仅 `0 < s < 1` 的样本有贡献，值为 `(1-s)^2 × max(0, dot(Nv,v)-b) / sqrt(s)`。其中 `Nv` 为接收点 view-space 单位着色法线。以计划中的固定样本数为分母计算均值，得到 `clamp(1 - intensity × meanObscurance, 0, 1)`。被拒的样本按零遮蔽贡献参与均值，避免只剩少数合法样本时把屏幕边缘亮度差放大。核与采样表属于 Physara 当前实现选择，数值验收以实际合同为准。 [AO 规格](specs/screen-space-ambient-occlusion/spec.md)

### 3. 在有效矩形内生成单标量结果，边缘由配对表面引导

用两个本图 R16F 颜色附件分别存原始与最终可见性。两种表面 ABI 共用算法，经类型化资源读纹理或整数 flags。原始范围以有效矩形的局部原点开始，全分辨率与源矩形同尺寸，半分辨率以向上折半覆盖尾边。每个半分辨率格在最多 2×2 的有效原像素内选有覆盖且可重建的最近 Reverse-Z 样点，等深按固定像素遍历顺序。全分辨率直接选本像素。过滤复用同一选择规则取得原始样本的参考位置和法线，原始视线位置来自该像素本身。直接对原始 AO 做无引导线性插值会在薄前景与远背景之间传播遮蔽。 [格式映射](../../../../RHI/OpenGL/Formats.cpp) · [源矩形与覆盖合同](../../../specs/screen-space-surface-inputs/spec.md)

融合一次固定 3×3 引导过滤与上采样。输出每个有效渲染像素取中心实际深度和法线，以局部像素距离形成空间权重。无覆盖、不可重建和超出深度或法线阈值的候选权重为零。初始深度窗口取 `clamp(0.1 × R, 0.001 m, 0.05 m)`，法线余弦门槛取 0.85，窗口内权重随米制深度差增大、法线相似度减小而衰减。没有合法总权重时写 1。背景也写 1。每一级实际写满自己声明的范围，范围外不取样。最终纹理为有效矩形局部范围，消费者从当前普通片元像素减去矩形原点，用精确 texel 读取。此布局使外部留边从图声明和取样范围排除。

声明 AO 采样从最终表面及层级中读取，过滤读取原始 AO 和其对应表面，下一颜色阶段读取最终版本。只有被 Shader 读取的深度 mip 和纹理进入原生视图。配套常量由本 View 的图上传支撑。生成读写附件、常量上传、格式支持及池需求计入实际计划。复用已有全屏图、Pipeline 准备和提交完成接口。 [屏幕 Pass](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [图资源合同](../../../../Docs/Architecture/Frame.md#graph)

### 4. 在共享间接光入口消费，并为有效生产选用成套角色

沿实际 Forward 和 Forward+ 核心/扩展、Deferred 核心屏幕色与等深扩展入口把最终可见性接到 `ScreenLighting.ao`。在具备 IBL 且读取 AO 的不透明颜色配方启用该绑定，其它入口继续用单位屏幕可见性。按当前批次选择完整的 Shader 角色和资源布局，检查活动资源反射、纹理类型和附件格式。屏幕输入只合并一次，既有 `DiffuseVisibility` 与 `EnvironmentSpecularAo` 继续按各波瓣处理共享可见性。无需把结果再乘到合成 HDR、天空、发射或直接阴影。透明本身维持单位屏幕输入，其背景自然来自已完成光照的透明前颜色。无需为关闭路径绑定白图。 [前向颜色](../../../../Shaders/Passes/Forward/Color.glsl) · [Deferred 颜色](../../../../Shaders/Passes/Deferred/Lighting.glsl) · [环境求值](../../../../Shaders/Lighting/Environment.glsl) · [光照规格](specs/environment-lighting/spec.md)

沿现有生成接口和产品定义增加 AO 的附件与读取角色，用生成布局共享常量和绑定，数值配置由数据传递。按角色和实际输入选择前向紧凑或 GBuffer 绑定。普通无 AO 配方仍可独立准备。合法的 Shader 切换以兼容的整套需要角色就绪为基础，热重载失败沿现有有效代与诊断合同。活动代会在共享依赖重编期间持有整套 CPU 包，默认缓存为两套当前产品预留 64 MiB，同时保留条目上限及超限诊断。准备时绑定与提交记录共用实际颜色及 AO 角色选择。AO 生效时，已接受的生产描述包含实际档位、参数及所用的 AO 求值、过滤、层级和既有表面/颜色角色的内容与接口身份。关闭、零强度、无读者及中性方案不引用闲置的 AO 程序身份。只有成功接受影响辐亮度的实际变化才按既有规则断开该 View 的兼容前驱，诊断专属读者不进入该记录。 [Shader 代](../../../specs/shader-generation-reload/spec.md) · [历史角色合同](../../../../Docs/Architecture/Output.md#temporal-contract)

### 5. 按候选组准入，沿原有接受边界发布结果<a id="ao-acceptance"></a>

在录制前判断 R16F 所需格式、用途、有效尺寸、附件和图空间。由已编译计划计入两个 AO 附件及因 AO 被唤醒的紧凑表面、层级和上传。若当前代的 AO 专属角色、能力或容量无法交付，所选策略的普通无 AO 方案可带原因进入同一正常接受路径。沿现有图重试顺序首先让专属 UI 预览退让。对可定位的 AO 分支失败仅撤去受影响 View 的 AO。合计容量耗尽且无法归因到一路时沿已有主/离屏选择逻辑拆图，单路仍不足时可尝试该路的中性方案。每个实际选择组合对每个被撤掉的分支只试一次。改变选择组合后重新以冻结的合法请求和存活读者计划计算，保留当前尝试的具体原因。选择变化前准备好的可共用颜色数据继续复用。 [现有图重试](../../../../Runtime/Frame.cpp) · [View 规格](specs/view-preparation/spec.md)

图存储预留、声明、编译计划和图池预留表的合计 CPU 存储拒绝沿上述顺序重试。编译和图池报告各自的分配阶段及原始原因。前向普通 AO 存活时，法线、粗糙度和层级预览复用配对的普通表面。重试撤去 AO 后，独立预览按此时的普通表面和附件额度重新准备。确需等深重画时重新核对覆盖配方，并可在录制前使用本帧剩余的活动代原生准备额度。Screen AO 通道随 AO 输入退让而显示该次占位原因。 [组图](../../../../Engine/Renderer/Paths/Forward.cpp) · [预览准备](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)

退路在正常录制开始前完成。图错误、执行或提交未被接受时沿现有拒绝或安全 UI 处理，旧有效票据不变。接受时才以实际正常 HDR 回执更新该 View 的实际 AO 配方、资源用量及原因。纹理、绑定及程序引用使用现有图和 GPU 完成保活。AO 纹理仅供本图读者，View 持久状态记录值和接受身份。路径切换、缩放与在途退休沿现有生命周期入口。 [图池](../../../specs/render-graph-resource-pool/spec.md) · [接受与历史](../../../../Docs/Architecture/Lifetime.md#history-commit)

### 6. 在已有面板和 v1 事务中兑现请求

Renderer 面板沿现有主 View 请求输入显示 AO 值与同一 Scene 的最近普通受光状态。诊断画面可继续沿用该状态及原提交票据。Surface Preview 增加 Screen AO 选项，仅在配对普通主图已有 AO 且该面板活跃时产生 SRGBA8 诊断输出。它将当前最终可见性的 0 至 1 映射成黑至白。图像标签随 UI 同图录制，给出实际结果尺寸和普通颜色的 View 帧号。历史回执在提交接受后关联该帧号与 Graphics 提交票据。保留独立的 Deferred 材质 AO 选择。诊断未就绪可显示占位，仅由诊断产生的资源仍按已有预览准入记账。 [面板](../../../../Editor/Panels/Workspace.cpp) · [表面预览](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [视口规格](specs/editor-viewport-output/spec.md)

场景文档在 `mainView.requested` 下编码可省略的 `ambientOcclusion` 对象。项目缺省采用关闭、Medium、0.30 m、0.01 m、强度 1。旧 v1 文件省略该对象时采用同一缺省，默认关闭也保留现有打开画质。已关闭但包含非默认参数的意图仍写出。只在全部参数为默认时可省略对象。原生状态、失败原因或最近回执由当前准备和提交重新取得。 [文档规格](specs/scene-document-persistence/spec.md)

## Risks / Trade-offs

- 当前深度表只能看到透明前的最近表面 → 将 SAO 保持为有限的屏幕局部近似。用真正的 Unlit MASK、扩展遮挡和透明对照检查覆盖，离屏缺失按零遮蔽贡献处理。
- 半分辨率会漏掉小于采样 footprint 的接收细节 → 低分辨率保留真实前景样本，用深度与法线引导选样，缺少相容邻域时采用单位可见性。High 提供全分辨率控制。
- 同一帧里 UI、图准入和热重载都可能改变读者 → 预览沿配对回执使用，按试图组合重新计量实际消耗。用一组双 View 故障与恢复检查和一次同代预览对照验证隔离。
- 多路径定向读取可能用错矩形、程序角色或 AO 绑定 → 以实际 AO 图输出及其三路预曝光 HDR 标签共同验收。成本先登记实际档位、Pass、尺寸和预算，D14-T05 再统一测量。

## Migration Plan

- 新程序与该配置的正式 Shader 产品成套生成和部署。打开现有 v1 场景可直接沿原请求解析并得到关闭缺省。
- 当轮关闭 AO 即可使用原单位输入。包含新 AO 对象的文档由支持该字段的版本打开。跨版本互用时，保存默认 AO 请求可按 v1 规则省略该字段。
- B 确认实际签收输入后完成最终验证、同步与归档。 [独立审查闭环](../../../../AGENTS.md#review-loop)
