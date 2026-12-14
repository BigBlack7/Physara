# Design

## Context

`EditorSession` 已通过 `SetAcceptedViewport` 和 `ViewportRegion::ImageUv` 验证实际接受的主视口图像与本轮输入。它也拥有 `Select` 和层级树入口。`View::PreparePreview` 即使在同一取景下也会给每张新颜色分配一代，因此显示产物的代与等待拾取期间的映射有效期有不同寿命。 [提案](proposal.md) · [输入合同](../../../../Docs/Architecture/Scene.md#viewport-input)

`ForwardFrame` 已按实际不透明路径、静态实例和透明后段准备 `DrawRecord`、材质及 `DrawBatch`。选中轮廓已经用相同的静态顶点程序和覆盖重画。`ViewportOverlay` 用稳定投影生成图标，随后按同 View 的透明后 `CompositeOutput.depth` 测试锚点。`RenderGraph` 支持带精确 `CopySource` 的 `MarkReadback`，OpenGL 已提供整数纹理、staging 拷贝及 EventQuery，第一条产品级拾取链可以沿这三处接入。 [几何合同](../../../../Docs/Architecture/Shading.md#geometry) · [编辑叠加](../../../../Docs/Architecture/Output.md#editor-output) · [图读回](../../../specs/render-graph-execution/spec.md) · [OpenGL 传输](../../../specs/opengl-immediate-transfer/spec.md)

## Goals / Non-Goals

**Goals** 将已呈现的点击意图、实际录制与提交、后续可应用的实体身份连成一条可核对的链。相同取景的点击跨正常帧继续，改变选择资格的事件在会话边界统一生效。

**Non-Goals** 本设计限于主视口单选及其读回。跨 View 截图出口、图像编码和通用读回事务归 D16-T05。编辑器统计面板扩展归 D16-T06。 [工作包边界](../../../../Docs/History/Initial.md#d16-t05)

## Decisions

<a id="pick-intent"></a>
### 从接受图像取得输入，并单独维护映射有效期

- 在 `EditorSession` 的有序输入循环接入非 Alt 主键，位置取 `MouseButtonEvent` 的逻辑坐标。先处理已有输入归属和真命中的 Gizmo，再沿 `ViewportRegion`、接受的 display layout 取稳定 `uv`。点击在导航的持续按住判定前分流，以便同批内 Press/Release 仍可选择。Gizmo 消费至释放边沿，结算当前历史事务，再从该边沿后按顺序核对新事件的归属和图像资格。层级树、清空、文档及窗口事件仍沿现有入口处理。
- 会话用单调 `requestId` 仲裁选择，捕获原显示产物 generation、SceneId/渲染内容、ViewId/拾取映射代、render/display 布局及 extent、窗口 metricsRevision、Scene 相机和 View 相机版本，以及同一接受产物的 CameraSnapshot。正常受光画面为 Direct Lighting 或 Physical Lighting。View 取景或布局、诊断切换、冻结/替换、隐藏、关闭与输入失效使映射代退出。读回保持源 generation 和实际生产票据的关联，结果的新鲜度按映射代与当前依据判断。过渡期间恢复到相同尺寸或场景路径也需要新选择意图。
- 合格图使用与来源匹配的稳定相机和有效矩形。用本图实际 renderRect 和抖动像素将 `uv` 映射到 `floor(renderRect.min + uv * renderRect.size + jitterPixels)`，对已通过图像命中的边缘值限制在有效矩形内。整数坐标沿 RHI 左上原点合同。请求保存稳定位置和来源相机，录制票据固定本轮实际采样像素与 CameraSnapshot。这样可在 TAA 正常推进时保持同一视口输入含义。直接沿用逐帧颜色 generation 作为等待条件时，后一正常帧就会使有延迟的合法结果失效。 [输入增量](specs/editor-session-input/spec.md) · [选择增量](specs/editor-domain-edits/spec.md)

<a id="pick-raster"></a>
### 重放代表深度的覆盖以产生独立整数 ID

- 在匹配的普通主 View 中，从冻结的场景和本图实际可绘集合取得每个 Draw 的实体身份。用 `DrawRecord::source` 关联 `SceneFrame` 的图元和带代实体，将同一实体的图元映射到同一 `pickIndex`。表随请求封存，图元指针、临时绑定、ECS 槽位和持久化 ID 无需跨到结果消费端。先验证非零 `uint32_t` 容量和实际工作集额度，再构表及编码。实例行继续使用绘制已有的对象和材质索引，为 pick index 提供单独输入。
- 按实际写入代表深度的绘制阶段顺序，复用 `Static.vert` 的变换、实例、顶点布局、绕序、双面状态及 `StaticCoverage.glsl` 对应材质配方。ID 和专用 Reverse-Z 深度从明确清除值开始，在同一 render viewport 内只光栅化请求像素的 scissor。重放实际使用的基础深度、Deferred 核心及 SurfaceAux、进入透明后深度的折射覆盖，沿其 clear、比较与同深度顺序。等深的着色后续步骤只需保留前面的可见身份。普通 BLEND 为点击穿透，折射入口为最近可选表面。采用只读深度等值重画的方案需要另行消歧同深度的实体和数值为零的远面/背景，因此设计用独立深度重放确定归属。
- ID 使用图内 `R32_UINT` 整数颜色附件与类型化零清除，代表像素按实际 raster 采样规则选择。图能力表以实际二维颜色附件和复制能力准入，Compute 存储位在同一格式行按设备能力独立登记。正式构建和源码热重载从 `StaticForward` 的同一 schema 选择几何拾取 IO，复用顶点变换和材质覆盖函数，交付整数实例属性及片元出口。生成器依次校验完整基础声明和展开后的接口，两者通过才发布派生产物。透射重放读取实际配方是否要求过滤零覆盖 BLEND。Shader 按实际 Draw 变体冻结。复用选中轮廓已有的实际生产者识别和 Coverage 兼容检查，核实用到的深度/覆盖角色及拾取角色字节。不能证明可重放同一几何或覆盖时报告拾取拒绝。拾取的颜色及深度写入限定在专用图附件。 [覆盖增量](specs/editor-viewport-output/spec.md) · [透明合成合同](../../../specs/static-forward-rendering/spec.md)

<a id="pick-icons"></a>
### 在 CPU 确定图标候选，并用配对深度完成仲裁

`ViewportOverlay` 已有图标锚点、显示像素边界和生成顺序。在正常 UI 实际采样该合成色后，于接受记录保存该帧的锚点和实体句柄。CPU 在同一有效显示矩形内按图标绘制四边形的范围命中，包含笔画包围区内的空白。随后由专用 ID 分支使用匹配生产的 `CompositeOutput.depth`、锚点和实际 jitter 复用叠加的 Reverse-Z 可见性函数。冷准备与整代热准入共用 `PickIcons` 的活动资源合同，即使本帧无图标请求也要核对候选的片元场景深度。可见候选按叠加顺序覆盖请求 texel 的几何 ID，最后可见的候选优先。网格、剔除图标和无叠加接受记录的帧无需提供候选。仅按 CPU 投影直接选中会命中被前景遮住的锚点，复用图内深度测试可让该位置按正常几何解析，并共用一次像素复制。 [图标增量](specs/editor-viewport-output/spec.md)

<a id="pick-readback"></a>
### 用真正接受复制的票据管理读回与退休

- Runtime 在正常图中声明 ID 的确切 `CopySource` 读取并用 `MarkReadback` 保活复制 Pass。Copy 将请求 texel 写入对应的 `1×1 R32_UINT` staging 子资源，位置与 extent 按现有 RHI `TextureSlice` 校验。拾取的图附件、上传与 Pass 只在请求存活时进入实用预算。完整 render extent 的 ID 与专用深度各占 4 字节/像素，按实际分配描述和图预算准入，在 `Open` 前处理仅拾取导致的准备或超限拒绝。现有正常候选仍可交付合格的主 View、UI、叠加与离屏输出。 [图编排增量](specs/editor-frame-graph/spec.md) · [资源池合同](../../../../Docs/Architecture/Frame.md#graph-resources)
- 使用独立于帧槽重置的小型轮转记录，容量以现有在途帧槽数为上界。每项持有本次捕获表、staging、EventQuery 和录制/提交身份。首次有需求才创建，忙时只保留一份最新合法未提交意图。单项循环顺序为记录复制、成功结束图录制并 Close、收到含该复制的接受票据、在下一次提交前 SetEventQuery、后续轮 Poll、ready 后 Map/Unmap。Map 用返回的 pitch 读取本次四字节值。图实际失败、候选未接受或 Event 设置失败的工作仍由其真实提交或既有退出路径收拢。 [读回合同](../../../../Docs/Architecture/Lifetime.md#readbacks) · [查询合同](../../../specs/opengl-completion-queries/spec.md)
- Runtime 可在下一轮帧准备前轮询，完成数据只在 EditorSession 已处理本轮文档和选择输入后消费。可先丢弃已失效负载，同时保持其在途资源直到真实退休。合法 `0`、可用实体、越界、过期和失败各沿规格返回，Fail 使用既有拥有诊断。选择通过会话入口更新，Inspector、层级树、Gizmo 和轮廓沿已建立的选择读者刷新。异步取消只撤销结果资格，后端原生资源及活动映射沿既有退出顺序收拢。异步轮询借用已验证的 `RHI::EventQuery`，共享完成权威及退休路径。 [选择增量](specs/editor-domain-edits/spec.md) · [退休合同](../../../../Docs/Architecture/Lifetime.md#retirement)

## Risks / Trade-offs

- 图像产物滚动而相机和选择仍有效 → 以匹配相机、布局、内容和最新意图的映射代验证寿命，以实票据验证该次产物。
- ID 重画的 MASK、实例、共面或透射覆盖与实际场景不同 → 冻结实际 Draw/Shader 角色，复用覆盖与阶段顺序，验证不对称像素、遮挡和透射入口。
- 逻辑、显示和渲染像素换算有偏移或翻转 → 用含裁剪、留边、缩放、jitter 和不对称标记的真实视口验证完整映射，图标沿相同锚点合同。
- 拾取预算或失败回退时抢占合格物理图，或下一次提交使旧 staging 提前成为 Ready → 独立准入，录制前归因，票据与完成代绑定，只有安全复用才 Reset。验证一次压力恢复及一次已发前缀失败。

## Migration Plan

Scene JSON 和工作区设置可以直接沿用现有格式。产品 Shader 按正式生成链随构建交付。由当前普通视口按点击启用，到 A 完成最小原生验收后交独立 B 审查和复核，签收再最终验证及同步归档。
