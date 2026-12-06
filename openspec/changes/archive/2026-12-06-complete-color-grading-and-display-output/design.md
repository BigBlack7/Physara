# Design

## Context

D07-T05 用一份设备级中性 atlas 交付 ACES SDR、可选 FXAA 和两套栅格的空间缩放。当前 `DisplayDevice::PrepareLut`、Forward 的上传预留和 `ForwardGraph` 的图版本都以一份表为前提。D15-T03 至 T05 已将雾后 HDR、TAA、DoF、Bloom 接入 Forward、Forward+、Deferred 共用的尾段，`DisplayFrame::Declare` 从实际 HDR 末级产生显示色。现有 View 文档已经可以保存路径和 AA 请求，TAA 也已经从同一渲染栅格出图。D15-T06 的实现入口是把调色设置与这些生产者、实际消费及接受记录连起来，并正式验收整个矩阵。 [现有 LUT](../../../../Engine/Renderer/PostProcess/ColorLut.cpp) · [上传与公共图尾段](../../../../Engine/Renderer/Paths/Forward.cpp) · [D07 最终验证](../2026-11-19-add-forward-display-profile/tasks.md#final-verification)

## Goals / Non-Goals

- View 持有调色请求和已接受配置，Renderer/PostProcess 持有 LUT 变换和设备资源，RenderGraph 用实际读写表达关系，Runtime 从对应正常提交发布结果。Editor 借用这些状态显示和保存请求。
- 内部阶段版本为真实颜色消费者和读回提供确定的角色。D15-T07 负责更广的多帧、镜头、颜色与压力门槛，D16-T05 负责截图产品入口。SDR sRGB 是本次物理输出目标，其他目标的能力由各自完整的颜色和呈现合同定义。 [D15-T07](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t07) · [D16-T05](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05)

## Decisions

<a id="grade-request"></a>
### 1. 沿用 View 请求事务保存调色参数

在 `ViewDocumentRequests` 增加完整的调色值组并沿 `PreparedView` 的文档版本按值冻结。值域与默认值由 View 合同统一，编辑器从已合法值构造整组变更，经 `EditorSession::EditMainView` 提交。独立离屏 View 使用相同的类型及验证。重复值保持幂等，语义等价的正负零规范成同一个值。调色变更占用 View 文档版本，场景内容、相机及上游生产身份仍按各自的实际生产输入比较。 [View 增量规格](specs/view-preparation/spec.md) · [请求与校验入口](../../../../Engine/Renderer/View.cpp) · [既有编辑事务](../../../../Editor/Session/EditorSession.cpp)

继续使用场景 v1 的稀疏可选字段，`mainView.requested.colorGrading` 出现时要求完整四项。验证输入边界的数字类型、有限性和值域，在收窄为 GPU 或缓存使用的类型前拒绝越界。文件边界沿用 DOM 字段检查和已有数值位置跟踪，为 DOM 建树前的上溢补充调色对象及成员路径。保存捕获已合法请求，重开与整份文档一起提交。列表之外的参数只有在有对应调色行为时才扩展 v1。 [持久化增量规格](specs/scene-document-persistence/spec.md) · [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [v1 写入](../../../../Editor/Session/SceneDocumentWrite.cpp)

<a id="lut-transform"></a>
### 2. 保留 D07 的颜色适配与纹理合同

以固定快照 Filament 的标量路径为依据。将当前预曝光的 linear Rec.709/D65 转到 linear Rec.2020，在 Rec.2020 值上应用以 D65 为目标的 CAT16/von Kries 白平衡，色温和色偏采用快照的归一化日光轨迹模型。白平衡矩阵按一组请求求一次。白平衡后的负分量在进入对比度前归零，在 LogC 域用 `p + contrast × (x − p)` 调整对比度，`p = 0.4135884`。回到线性域后用 Rec.2020 亮度和 `Y + saturation × (RGB − Y)` 调整饱和度，负分量在进入 ACESToneMapper 前归零。对比度范围 [0.5, 1.5] 是本次采用的创作区间。固定 ACESToneMapper 继续使用单位倍率，转换回目标 linear Rec.709/D65 后应用已移植的 Oklab 色域映射，再限制到 [0, 1]。 [固定快照和本地适配](../../../../ThirdParty/README.md) · [白平衡参考](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/details/ColorGrading.cpp#L462) · [求值顺序](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/details/ColorGrading.cpp#L1018) · [上游颜色常数](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/ColorSpaceUtils.h#L188)

原色转换、调色、ToneMapper 和 gamut mapping 通过同一个 LUT 求值入口交付。中性操作跳过自己的校正，保留 D07 中性参考。饱和度为零时仍按约定的顺序生成颜色，最后把该色的 display-linear Rec.709 亮度写入三个通道，消除固定 ACES 输出在高亮处的残余色度。沿用每轴 64 节点、512×512 RGBA16F atlas（每份 2 MiB）、归一化黑点的 LogC shaper 及各轴 [0, 58.856633] 的输入范围。R/G 片内双线性和 B 邻片线性插值处理常规色样。 [当前 Shader](../../../../Shaders/PostProcess/DisplayColorGrading.frag) · [D07 容差](../2026-11-19-add-forward-display-profile/tasks.md#verification)

非中性颜色在限幅、色域边缘或单元内部响应陡变时，半精度节点的插值可能出现明显误差。烘焙用 atlas 的 A 分量标记发生创作限幅或超色域的节点。对尚有未标记角点的单元，在 LogC 网格内比较单元中心和六个面中心的真实变换与半精度插值。任一探测位置发现非线性风险或逐通道误差超过 0.005 时，标记该单元八个角点。该余量用于表的局部插值判定，V1 仍按独立直接参考的 0.02 线性误差和原生存储的两码容差验收。 [V1](tasks.md#verification-scope)

只要带权重的标记节点参与取样，同一调色 Shader 就在原 HDR 输入上直接求值。零饱和度的查表和复算均将最终 Rec.709 亮度写入三个通道。D07 中性表继续按原三线性路径输出。标记只用于查表，显示附件 alpha 仍由 FXAA 输入或终端不透明合同决定。 [调色 Shader](../../../../Shaders/PostProcess/DisplayColorGrading.frag)

CPU 按需烘焙并冻结输入矩阵，沿用原 atlas、图资源和上传笔数。CPU 以请求的双精度计算创作调整，CAT16 用同一矩阵及其逆，进入固定 ACES 时转换到 float。直接求值使用该 LUT 的矩阵、对比度与饱和度。生成的 `DisplayPost.DisplayRects` 在原主值之外传递两个标量及矩阵的舍入残差，并由 Shader 包反射核对块布局。

直接求值先计算 FP32 颜色，再对色域边界附近、可能改变分支的结果重新求值。重算用成对 FP32 保留矩阵乘加、LogC 对比度和饱和度的舍入余量，在进入 ACES 前舍入为单个 FP32。ACES 沿用标量路径的矩阵乘加顺序，对曲线及色度换算中的除法补回商的舍入余量，并以保留余量的对数和指数求暗环绕幂。最终仍在原来的含端点区间 `[-0.03f, 1.03f]` 做色域判定。检测邻域只决定是否重算。Shader 使用 `GraphicsBaselineV1` 的 FP32 能力。上界相等值、相邻档位和下界两侧分别用原生读回验收，阶段成本随 D15-T07 比较。 [图形与 Shader 合同](../../../../.agents/skills/physara-graphics/SKILL.md) · [生成接口](../../../../Engine/Shader/Interface/DisplayPost.json) · [舍入余量求值](../../../../Shaders/PostProcess/DisplayGradePrecision.glsl)

<a id="lut-residency"></a>
### 3. 设备级复用只按表的内容身份合并

让 `DisplayDevice` 按固定 profile 和完整规范化参数选择不可变 LUT 代。以一份惰性中性表和与当前可绘两路 View 对应的最多两份近期非中性表保留复用，近期表按实际使用更新。准备中的帧各自持有其表和待上传字节，逐次编辑淘汰的只是缓存引用。已记录的纹理引用由图及真实提交寿命保活。窗口、布局、AA、路径、相机曝光和场景变更可复用匹配的表。直接照明、材质预览、实际阴影诊断、测试图及无显示需求的工作沿自身合同选择，只有实际需要物理显示的候选请求表。每 View 单独复制中性表会重复用量，维护一张可变设备 atlas 则会令两路不同值和在途读者争用同一内容。 [跨帧资源合同](../../../../Docs/Architecture.md#graph-resources)

所有当前候选引用的表按其实际资源身份去重。将该规则同时用于准备阶段的上传预留、拒绝一路后的重算、图存储估算和 `ForwardFrame` 声明。每张图为每份存活的待写表计一笔上传，显示矩形常量按路计算。待写表从未定义内容导入，调色取实际写版本。已初始化表按其资源边界状态直接导入。两种情况都为每 View 传递对应 `TextureId`。动态与中性表都纳入现行上传项数、字节和原生区段容量，执行前以编译后存活上传表为准。 [显示资源入口](../../../../Engine/Renderer/PostProcess/Display.cpp) · [构图预算入口](../../../../Runtime/Frame.cpp)

可靠完成图记录与场景提交后，`ForwardFrame::Confirm` 按每份表核对写入在执行计划中存活，才能将其登记为可直接导入的已定义内容。共享表可由任一实际读者维持写入，执行拒绝时保持共享归属。只有一路读取的表写入由该 View 接收具体失败原因，重建按新图的读者重新判定。删除全部读者、独立图重试、取消或仅提交失败前缀时，下一次仍有需求的图保持可重新上传。表可复用的状态属于设备，某一 View 选择生效的状态属于实际接受的结果。资源或上传准入失败按现有事务报告，仍可满足自身需求的另一 View 继续走已有计划，安全图保持可读旧输出。

<a id="display-chain"></a>
### 4. 阶段版本随实际图尾段交付

沿 `Forward.cpp` 现有公共入口衔接各渲染策略。构图将 `ReflectionHdr` 留在透明前，将 `TaaHdr` 与本次采样 D32 留在镜头前，最后将 DoF 或 Bloom 等真正采用的 HDR 版本交给 `DisplayFrame`。由现有 `DisplayFrame::SelectStages` 挑选阶段及目标格式。以小型图内结果返回调色后的版本、有效 FXAA 版本以及最终 ViewOutput。后继和明确的图消费者读取相应版本，已有 `displayHdr` 继续描述实际 HDR 来源。尾段没有下一阶段时可直接写终端，图内版本不跨图保存，长寿命只沿实际 retained output 或经明确声明且有需求的历史导出。 [公共路径合同](../../../../Docs/Architecture.md#paths) · [现有输出类型](../../../../Engine/Renderer/Paths/Forward.hpp)

| 角色 | 栅格和颜色 |
| --- | --- |
| 实际显示前 HDR | 当前渲染栅格，在 TAA 生效时为稳定色或其镜头派生色。预曝光 linear Rec.709/D65，保留可表示的超白 |
| 调色后与有效 FXAA | 渲染画布与有效矩形。后继取样 display-linear，线性中间附件为 RGBA16F。仅 FXAA 的输入 alpha 传感知亮度 |
| ViewOutput | 显示画布与有效矩形，`SRGBA8_UNORM` 存储、自动解码采样、不透明 alpha。等布局按阶段实际尾节点直写 |
| 编辑器及窗口 | 编辑叠加和 UI 依据自身颜色/覆盖率作线性合成，沿用真实呈现边界的 sRGB 编码和方向 |

FXAA 用已调色图的线性 RGB 与感知亮度，采样约束在渲染矩形。后续双线性缩放按显示有效矩形的像素中心映射渲染矩形，保留当前留边合同，矩形相同且画布一致时沿原像素。显式比较可在同一图读取各角色并核对最终接受票据。HDR、ViewOutput 和含 UI 的呈现出口由各自生产者标识，为后续截图工作包提供输入。 [显示与编码规范](../../../../Docs/Architecture.md#display-output) · [读回工作包](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t05)

<a id="display-acceptance"></a>
### 5. 用实际接受的图确认路径、AA 与调色

冻结合格的路径、场景与相机输入、两套布局、AA 决策、调色值、实际 LUT 代、Shader 代及颜色版本。用当前正常协商的结果组装 `RenderedScene` 的显示信息，经 `Runtime/Frame.cpp` 的正常接受路径与选定图的活跃生产链配对。保留主 View 的有效 UI 采样条件与离屏 View 自己的正常导出条件。采用 LUT 时由实际调色 Pass 和终端色的传递关系确认对应表，FXAA 或 TAA 以确实执行的阶段和输出证明，诊断及测试图报告自己的真实配置。沿用现有 `documentRevision` 阻止同尺寸陈旧候选确认。只有仍可完整交付的原有效策略能够用当前输入接受新帧，候选路径仍分别报告 Pending 或 Failed。 [Runtime 交付](../../../../Runtime/Frame.cpp) · [管线与兼容合同](../../../../Docs/Architecture.md#plan-readiness)

View Settings 布局只预留文字区域。每次 UI 准备用主视口图像命令选中的颜色生成该区的文字。正常候选以颜色代标示待确认并显示该候选的实际调色、路径、AA、profile 和两套尺寸，接受票据由完整提交后的 View 回执提供。安全 UI 重建重新排版该区文字，保留所采样颜色的旧接受票据及当前失败或等待原因。占位或无主视口采样时标为未确认。直接照明和各诊断预览沿各自的 LinearClamp 或测试图合同。TAA 只在合格的普通候选解析并确认它的样本和配对历史，保持其 1:1 HDR 布局。纯调色或显示 shader 换代只作用于显示尾段，TAA 与 SSR 继续依各自的上游身份判定历史。改变实际路径或上游生产输入时按既有角色规则重新判定。 [历史合同](../../../../Docs/Architecture.md#temporal-contract) · [视口增量规格](specs/editor-viewport-output/spec.md)

## Risks / Trade-offs

| 风险 | 约束及检查 |
| --- | --- |
| 白平衡矩阵方向错误、色域角点失真、暗部重复曝光或编码 | 用固定上游标量参考及 D07 中性参考对照暗部、灰阶和非对称高亮。分别比较直接计算、查表和原生输出，保留现有两个 sRGB 边界的职责 |
| 两路不同表误合并、旧表在途中被改写、首次写入被裁剪却标记已定义 | 封存资源代及每图写版本。用两路同值和异值、一次实际未接受的写入及成功重试检查产物绑定、活跃写入和资源寿命 |
| 真实路径、AA、LUT、像素来源与面板标签错配 | 使用正式调度核对九个组合的生产者，以同尺寸请求交错及一次不支持候选检查原配置和诊断的可见性 |
| LUT 生成及上传增加首次准备成本 | 按已确认且有实际需求的设置惰性生成，缓存容量受设备持有的表数、帧槽及实际消费者约束。按现有额度确认每份 2 MiB 写入及错误原因，阶段性 CPU/GPU 比较由 D15-T07 验收 |

## Migration Plan

场景 v1 的旧文档省略调色对象后使用中性 D07 响应。无损回到原视觉设置的入口为恢复中性并重新保存。包含新增调色对象的文件由支持该字段的版本读取。配置与回读格式由当前 Read/Write 的版本合同管理。已接受旧图沿现有路径呈现，新的有效配置从匹配场景产物建立。具体持久化及原生验收见 [实施与验证任务](tasks.md)。
