# Design

## Context

三种不透明策略汇入同一个 `ForwardOutput`。正常图在透明合成后可选高度雾，再将 `displayHdr` 依次替换为有效 TAA 和景深输出，最后交给 `Display::Declare`。`preTemporalHdr` 与代表性 D32 相配。Runtime 从另两个确定的生产点配对发布 `TaaHdr`、`ReflectionHdr` 及各自的 D32。 [变更动机](proposal.md#why) · [共享图](../../../../Engine/Renderer/Paths/Forward.cpp) · [显示链](../../../../Engine/Renderer/PostProcess/Display.cpp) · [帧接受](../../../../Runtime/Frame.cpp)

现有 `ViewDocumentRequests`、`PreparedView` 和接受记录分别持有作者请求、帧前快照与成功输出。景深已沿用可选 Shader 需求、单 View 附件预算及按提交确认的路径。Scene 的 `RenderContentRevision` 用于上游历史兼容，主 View 的文档代用于拒绝旧显示候选。 [View 合同](../../../../Engine/Renderer/View.hpp) · [帧前准备](../../../../Engine/Renderer/Prepare/ViewPreparation.hpp) · [最终计划准入](../../../../Docs/Architecture/Frame.md#plan-readiness)

## Goals / Non-Goals

- 用一个无深度依赖的镜头子图处理透视和正交的单样本正常颜色，保持显示 HDR 与时域、拾取及代表性 D32 的生产身份明确。
- 使阈值在曝光变化时指向同一场景亮度，以可核对的相对增益和有限层数表达质量及成本。
- 设置随主 View 文档事务保存，其他 View 各自准备和确认。以现有图统计和定向读回验证新增合同。
- 显示 profile 扩展及兼容矩阵由 D15-T06 交付，序列与颜色的阶段出口由 D15-T07 验收，flare 由 D18-T05 处理。 [工作包边界](proposal.md#impact)

## Decisions

### 在现有 HDR 尾段增加只读镜头输入

```text
不透明与天空 → 透明前 ReflectionHdr 导出
       └→ 折射 / BLEND → 有效高度雾 → preTemporalHdr（与代表性 D32 配对）
                              └→ 有效 TAA → TaaHdr（稳定颜色与采样历史配对）
                           当前可用 HDR → 有效 DoF → 有效 Bloom → displayHdr
                                         → ColorGrading / ToneMap → FXAA / 缩放 → ViewOutput
```

在 `Forward` 的共享镜头尾段建立 Bloom 专属合成版本，替换 `displayHdr` 一次。Bloom 取有效 DoF、稳定 TAA 或当前采样 HDR 中本轮已选的显示输入。HDR 比较读者在同一正常图内消费实际版本及其图身份，按既有读回入口及用途显式声明。Bloom 的内部层随图管理。场景颜色、配对深度、几何覆盖、TAA 和 SSR 只沿原出口交付。复用 `displayHdr` 使启用和旁路都可查找同一显示角色。若从 ToneMap 后的颜色提取，高亮会先被 SDR 压缩，失去亮度区分。若从 TAA 前读取，抖动会进入镜头滤波，效果也会改变历史生产点。 [显示 HDR 规格](specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source) · [时域合同](../../../../Docs/Architecture/Output.md#temporal-contract)

### 固定场景线性阈值与合成增益

View 保留作者输入。以本次生产相机的倍率 `E = preExposure` 在 CPU 上计算 `T = T_abs × E`，用 FP64 乘积避开两个合法输入在 FP32 中先溢出。用于比较的阈值在 RGBA16F 有效亮度上界封顶后传给 Shader，低到 FP32 正规数范围以下的阈值可作为工作精度上的零。当阈值达到半精度最大有限值时，所有有限可表示的工作色均无超额亮度。默认值、范围及持久化定义见规格。以固定预曝光阈值作为另一方案会使曝光调节改变哪些场景亮度被选中。 [View 请求规格](specs/view-preparation/spec.md) · [亮度规格](specs/display-post-processing/spec.md#requirement-extract-hdr-bloom-in-an-absolute-scene-linear-luminance-domain)

第一次降采样按各源像素提取。对有限工作 RGB 的非负部分计算 Rec.709 亮度，`Y > T` 才除以 `Y`，按亮度超额比例保留源色相对通道。阈值附近自然过渡。最大通道提取会使低亮饱和色提前入选。用已有工作域上界约束比较及合成，隔离本次读取到的非有限源 RGB，避免其在邻域传播。合成在 FP32 加 `s × B` 后才限于半精度有限范围。原 alpha 和矩形外像素由当前镜头输入逐像素提供。禁止可表示的超白在滤波时落入 SDR 限幅。 [工作色上界](../../../../Shaders/Lighting/WorkingLight.glsl) · [色彩约定](../../../../Docs/Architecture/Runtime.md#conventions)

灯和材质沿现有 Scene、材质解析、光照和预曝光合同生产。`KHR_materials_emissive_strength` 经过已有着色器形成本次 HDR 亮源。Bloom 只读这个图像出口，效果强度只由终端合成消费。可用自带 `ForwardReference.scene.json` 的自发光标样作为集成输入。检查接收面时隔离 SSR 和折射等本来可能传递亮色的通道。 [参考场景](../../../../Assets/Scenes/ForwardReference.scene.json) · [含扩展的资产](../../../../Assets/Models/ForwardReference/Reference.gltf)

### 用有限层级和归一化权重重建光晕<a id="bloom-reconstruction"></a>

用有效渲染矩形的局部坐标生成第一级半分辨率图。第 `i` 级的格子在源图覆盖各轴最多 `2^i` 个像素的区间并截到实际边界。用对应面积归一化 2×2 有效覆盖，粗一级按细一级的实际覆盖面积加权。这样奇数尾格只代表它包含的源像素。逐级双线性重建按这些区间的实际中心定位，夹到首末中心。单样点轴固定取该样点。以 `B_last = P_last` 开始，随后 `B_i = 0.5 × P_i + 0.5 × up(B_{i+1})`。合成以同一映射把最细一级重建到有效全分辨率。Low 和 High 分别限制最大层数为 3 和 5，任一档到 `1 × 1` 即收敛到最后一级。直接逐层累加会使平坦亮区的亮度随层数增加。单尺度卷积无法以相同的有限抽头覆盖同样的宽尺度。 [多尺度规格](specs/display-post-processing/spec.md#requirement-reconstruct-and-compose-bounded-bloom-at-the-render-rectangle) · [项目固定参考](../../../../Docs/Reference/Filament/CompositionAndDisplay.md)

沿现有全屏绘制和生成 ABI 接入四种产品入口，分别负责提取兼首层降采样、后续降采样、上采样与合成。各级为图声明的单样本 RGBA16F 目标，按明确纹理加载与渲染目标用途访问。首层按全画布中的有效矩形读取，后续各层紧凑存放。使用现有 Shader 包、活动绑定校验、Pipeline 准备和换代边界。独立层级减少同一附件的读写重叠，便于逐级查证，也有更多的图对象开销。多 mip 同纹理是可比较的后续方案，需要重新证明子资源反馈和边界取样。 [既有产品定义](../../../../Engine/Shader/ProductVariants.cpp) · [资源合同](../../../../Docs/Architecture/Frame.md#graph-resources)

### 以本轮实际图的剩余容量准入<a id="bloom-budget"></a>

完整请求以 View 文档代冻结。对有颜色消费者且已知合格的请求登记可选 Shader 需求，由实际产品的准备状态决定待就绪或可用。布局、格式和正在采用的上游效果确定后，对 Bloom 的增量作最后一项附件准入。只要原正常链已能交付，Bloom 专属的预算或准备不足就旁路本分支并给出原因。已有上游效果和历史准入按其自身合同进行。图实际编译、录制或提交失败仍由当前正常输出保留规则处理。 [View 准入规格](specs/view-preparation/spec.md) · [图编译合同](../../../../Docs/Architecture/Frame.md#graph-compile)

折射绘制同时消费透明前背景并写独立的后段 D32。无折射 Draw 的显式背景只占有效矩形的完整 mip 链。基础级复制是整条背景链的生产前驱，任一存活读取都会保留它。编译器确定 Pass 活性并校验导出后、规划物理槽前，Runtime 按各路背景与 Bloom 出口的活性结算附件余量。超限时只撤去对应 View 的 Bloom，重建保留独立背景读者和原 D32 的图，再按同一整图容量及上传合同准入。只有可录制的基线才可带旁路回执出图，重建后的真实容量拒绝沿现有路径处理。 [折射背景规格](../../../specs/view-preparation/spec.md#requirement-scope-the-refraction-background-to-the-live-view-graph) · [图编译合同](../../../../Docs/Architecture/Frame.md#graph-compile)

Bloom 常量随所属 View 标记在上传账单中。设备拒绝全量存活写入时，先查省去指定 View 的 Bloom 能否保留当前正常链和其他消费者。双路优先保留主视口的 Bloom，只有真实重组后的存活写入通过预检才录制。若省去 Bloom 仍无可提交的组合，沿现有容量失败处理。容量原因只属于本次尝试，下一帧或消费者组合变化后可重新取得额度。

对实际层数 `n`，Bloom 子图有 `2n` 个单颜色附件 Pass。令 `A_i` 为紧凑层像素数，`A_canvas` 为渲染画布像素数，逻辑附件增量为 `8 × (A_canvas + sum(A_1..A_n) + sum(A_1..A_(n−1)))` 字节。布局使用同一份受检尺寸和层数计算图存储、上传控制和目标数。定价对应本轮准备的上游组合。以既有 Graph 生成读写依赖及临时资源池的在途保护；预算公式给出逻辑附件量，实际池分配和复用另从可运行图核对。Off、零强度、诊断和无消费者的本路增量为零。

Runtime 沿已有正常输出确认检查绑定所属 View、Scene、文档代、相机、布局、实际显示色和 Graph 票据。生效状态以存活的终端合成生产者及其被消费的版本标记，档位和层数随同一接受结果确认。Bloom 设置及专用产品代在下游接受检查中使用，时域生产身份只含各自导出点之前的实际程序与设置。将镜头请求混入角色兼容 key 会让每次调节强度都重启历史。 [View 接受规范](specs/view-preparation/spec.md)

### 在现有 View 请求边界编辑和恢复

生产代码沿已有相机和视图设置的两种状态展示，使用当前合法请求和匹配 `CurrentScenePreview` 的结果，旧结果另标票据。数值控件沿现有完整数字确认路径，整组参数随本 Scene 和本 View 的请求事务提交，确认旧 Graph 候选时检查文档代。v1 读写沿 AO 的可省略结构示例，由 SceneDocument reader 对出现的对象做严格字段检查，由 View 校验器守住类型化编辑和编程入口。快照写入作者值并保留关闭时的预设。单独保存枚举会丢失阈值和强度，写入推导参数会把一次帧的设备和曝光状态带入后续会话。 [主视口规格](specs/editor-viewport-output/spec.md) · [场景文档规格](specs/scene-document-persistence/spec.md)

## Risks / Trade-offs

- **曝光倍率与工作色溢出。** 以已知的灰阶、彩色标样及接近附件上界的输入核对半精度误差、超白和一次曝光语义。原生测试记录传入的当前曝光和实际两笔 HDR 值。
- **奇数尺寸的相位、光晕足迹和成本。** 用带非零偏移的末行末列亮点检查正向贡献和留边，合并一轴为一像素的样本。以相同渲染矩形比较两档的恒色增益与空间范围，依据真实图的活节点和附件清单计量成本。 [测量合同](../../../../Docs/Architecture/Lifetime.md#benchmark)
- **多 View 预算与误确认。** 用同笔分路、受限后恢复以及保留有效 TAA 和 SSR 的序列证明实际图身份。图失败保留的旧票据和已接受的普通中性帧应产生可区分的结果。

## Migration Plan

现有 v1 文档省略 `bloom` 时由新版本按默认 Off 读取。产品随新的可选 Shader 包一起交付，场景可切回 Off，恢复整组默认值并保存即可重新得到省略 `bloom` 的 v1 文件。老版本对带新对象的文件按既有未知字段合同报错，需由支持该字段的版本保存兼容文件。 [文档版本合同](../../../specs/scene-document-persistence/spec.md#requirement-validate-the-document-format-before-restoration)
