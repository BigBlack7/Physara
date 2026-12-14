# Design

## Context

当前工作树基准 `a2895a7` 已交付 D13-T01。三条颜色路径的共同入口 `DeclareView` 在所选不透明策略后执行 `AddSky`，再执行 `AddSortedAlphaBlend` 和显示。Deferred 的核心颜色及匹配最终 D32 的等深辅助颜色在进入共享天空前已接续。天空依目的覆盖 alpha 填充有效矩形内的背景，因此能保留有效深度为 0 的远平面几何。`ForwardOutput::workingColor` 在透明后段继续推进，显示和显示前读回使用最终版本。 [D13-T01 验收](../2026-11-29-add-sorted-alpha-blend/tasks.md#final-verification) · [三路径组图](../../../../Engine/Renderer/Paths/Forward.cpp) · [结果合同](../../../../Engine/Renderer/Paths/Forward.hpp)

图已有按 mip、layer 和 aspect 求内容来源、插入存储依赖及裁剪无根分支的能力。OpenGL 已有同格式矩形复制和逐级线性颜色 blit。当前 `GenerateMipmaps` 支持 Automatic、Explicit，并拒绝 GraphManaged，所以下游图采样需要把 mip 操作接入现有图录制授权。固定 Filament 参考提供按屏幕折射需求准备背景的阶段边界。 [图版本](../../../../Docs/Architecture/Frame.md#graph) · [原生传输入口](../../../../RHI/OpenGL/CommandListTransfer.cpp) · [Filament 颜色合成](../../../../Docs/Reference/Filament/CompositionAndDisplay.md#f12)

## Goals / Non-Goals

**Goals**

- 以现有共享后段为唯一背景来源，允许图内消费者稳定读取当帧天空后的背景，同时保留透明写入当前工作色的能力。
- 复用既有工作色、曝光、图录制权限和设备图池。有采样需求时能证明其真实版本、范围和提交寿命。

**Non-Goals**

- D13-T03 负责接入折射材质、屏幕外退路和粗糙度到 LOD 的光学映射。体积、色散、CompositeOutput 和实际时域消费者仍按开发计划交付。 [阶段边界](proposal.md#what-changes)

## Decisions

### 1. 在共享天空后建立只读的图内输出<a id="background-output"></a>

沿用 `ViewResourceNeeds` 表达每路显式背景需求，把它带过有效与待选不透明路径。由 Renderer/Paths 在天空后、排序透明前声明生产者，返回一个可选的图局部输出。输出给消费者提供只读颜色版本、源渲染矩形和 mip 数，曝光与 View 身份复用同一 `ForwardWorkingSource`。普通 Runtime 请求继续使用缺省需求。D13-T02 在正常 Physical Lighting 上交付此接口，实际采样验收从开发夹具调用同一组图入口。错误 profile 的显式请求沿现有准备诊断拒绝。

`lastOpaquePass` 仍指向透明前场景颜色生产者，`lastWorkingPass` 由实际最后一次场景颜色写入确定。背景复制和生成属于本 View 的分支，复用现有图 Pass 归属。早期表面、阴影环境消费者、透明排序和显示继续使用其本来所需的版本。将背景附到任一路径私有附件会要求其它路径了解相同内部角色，常驻预览选项会使验证时具备的需求留在正常运行中。 [三路径合同](../../../../Docs/Architecture/Frame.md#paths) · [View 准备增量](specs/view-preparation/spec.md)

### 2. 复制有效矩形，固定线性 HDR 采样域

基础 Pass 在源 mip 0 以 `CopySource` 读取天空后的工作色版本，按源 `ViewImageRect` 的左上原点及半开矩形一对一写到背景 `CopyDestination` 的 mip 0，写覆盖为 Full。单层、单样本 RGBA16F 贴图的宽高取 `render.rect.extent`，独立于显示尺寸和渲染画布留边。沿项目逻辑行序使用 `TextureSlice`，归一化查询在对应像素中心满足 `uv = (pixel + 0.5 - rect.origin) / rect.extent`。图像内取样遵循 clamp-to-edge 与所选 view 的层级；屏幕外行为由 D13-T03 的消费策略确定。

链长取 `bit_width(max(width, height))`。尺寸是逐级按轴取整并限制到 1。背景只负责 RGB 辐亮度取样。mip 0 精确保持实际工作色，包括 alpha，后续层的 alpha 不承担几何覆盖语义，场景 D32 继续配对原表面版本。背景沿用本帧线性预曝光数据，天空、环境和表面各自完成自己的曝光处理。全画布复制会把留边带进较粗 mip，显示色输入会提前截断高亮，通过另一逻辑版本重用着色附件存储则无法同时保有透明前的像素。 [背景增量](specs/static-forward-rendering/spec.md) · [曝光输入](../../../../Docs/Architecture/Shading.md#lighting) · [透明边界](../../../../Docs/Architecture/Shading.md#transparency)

### 3. 以两项精确传输用途产生可采样的版本

将复制与生成各声明为一个普通 Pass。多级背景的生成 Pass 以 `CopySource` 读取已定义的 mip 0，完整写入同一背景的 `CopyDestination` mip 1 至末级，并返回继承 mip 0 的新版本。复制的旧工作色读取与后续工作色写入由图的 WAR 约束排序，背景链的 RAW 依赖来自实际读取。后继通过 `PassBuilder` 声明并经 `PassPreparation` 绑定对应采样范围，选择动态 LOD 时包含所需的相邻级。读者只用 mip 0 时生成 Pass 可被裁剪，物理贴图按其完整描述准入。1×1 仅声明复制。

执行经 PassResources 获得授权，交给既有 RHI `GenerateMipmaps`。GraphManaged 首批接通实际可过滤和作为颜色附件的单样本 RGBA16F 2D。基础级和完整目的范围先通过原列表 `UseTexture` 的状态与用途检查，再发出原生 blit。中间级先写后读，属于同一生成命令内部顺序，整段生成作为一个图生产者。后端继续记录实际访问并维护原生附件与状态缓存。缺失权限或能力时沿 GraphExecutor 的首因错误退出。逐级 Shader 方案需要新的管线准备、Shader 包和绑定，当前过滤近似已由原生传输提供。 [图执行增量](specs/render-graph-execution/spec.md) · [OpenGL 传输增量](specs/opengl-immediate-transfer/spec.md)

### 4. 以存活图槽准入，以真实完成释放<a id="background-lifetime"></a>

编译仅为存活分支计量并分配槽，复用现有完整描述字节计算。单份链占用 `8 × Σ(width_l × height_l)` 逻辑字节，实际贡献遵循物理槽是否兼容与能否复用。背景在同图最后一次读结束后可以按计划复用兼容槽，跨录制由图池验证上次使用的接受、完成和外部持有。固定的 View 附件准备检查与现有全图和图池预算继续生效。新分支的字节由存活计划计入，沿已有关口报告拒绝。

表面预览与场景和 UI 一起编译，再按实际存活槽准入。有可见预览的候选触发图存储或池容量限制时，在开放命令列表前销毁该候选，沿用冻结的场景准备，以容量占位重建一次。此时归还旧图合并的 CPU 上传载荷，重新声明本图需要的上传和绑定。两路 View 的接受记录由实际提交的图确认。图回调的 CPU 预留使用与组图相同的 View 选择，安全槽复位清空上一轮需求。 [当前 View 的预览和失败合同](../../../specs/editor-viewport-output/spec.md#requirement-bind-surface-previews-only-to-a-live-matching-frame)

销毁含预览的候选前，把容量错误的阶段和现有资源定位复制为本帧拥有的正文。后继候选也失败时，先记录原拒绝，再按出现顺序加入后继错误。帧状态保留首错和一份有界的附加摘要，诊断环逐条记录。重建成功接受普通场景时，容量原因通过预览占位和图压力反馈。 [拥有型帧诊断合同](../../../specs/editor-frame-graph/spec.md#requirement-classify-frame-failures-with-owned-diagnostics)

View 保存现有正常结果的接受记录。背景只以当次图代交给同图读者。隐藏、布局变化或曝光变化使下一次有效图以当前冻结输入重建；仍在途的原存储按 FrameSlot 和图池合同退休。预留一张 View 常驻背景会使隐藏路继续占位，并要求另加跨帧状态与失败回滚。ReflectionHdr 未来可使用同一个生产位置的辐亮度，D14-T04 按自己的成对历史及实际生产矩阵交付。 [图池](../../../../Docs/Architecture/Frame.md#graph-resources) · [退休](../../../../Docs/Architecture/Lifetime.md#retirement) · [历史提交](../../../../Docs/Architecture/Lifetime.md#history-commit)

## Risks / Trade-offs

| 风险 | 处理与判据 |
|---|---|
| 取到旧 View、透明后色或颠倒的裁剪行 | 固定透明前生产位置，用带非零偏移的非对称取样图和 BLEND 对照辨别，记录实际 HDR、D32、图版本及票据。 |
| 奇数尺寸、1×1 和动态 LOD 访问未生成的层级 | 取连续完整链，单级跳过生成。用实际 Shader 取样校核基础、粗级及最末级。逐级线性 blit 是基线过滤近似，细小高频特征会随层级减弱。 |
| 重复曝光或混入 display-linear 值 | 用固定超白的环境或发射分量做 +1 EV 对照，在原生可表示范围比较。无天空的底色沿用上游实际输入。 |
| 图传输错误后误提交，或 resize 首帧挪用仍在途的原槽 | 原生权限对照在首个 blit 前判定缺项，实际失败保留已发前缀。组合回放以真实完成记录与图池容量确认新旧尺寸、两路输出及恢复。 |

## Migration Plan

以现有即时传输入口接通图授权，再接线共享生产者和显式消费合同，最后用开发夹具取样并完成独立审查。此 Change 以图内选择交付，现有场景 v1 和编辑设置直接沿现有入口使用。D13-T03 的 Refractive 路由取得当前 View 的背景后声明其采样和颜色附件写入，随后接续 D13-T01 的有序 Blend。
