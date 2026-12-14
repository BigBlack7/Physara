# Design

## Context

[提案](proposal.md#why) 对应当前静态 Draw 准备中的 BLEND 跳过路径。`PlanDraws` 已从冻结的 SceneFrame 和 PreparedView 解析有效材质、双精度视深、实例与间接参数。普通颜色片元将工作色的 alpha 写为几何覆盖标记。三种不透明策略在 `DeclareView` 汇合，`AddSky` 依赖该标记识别背景，包括 D32 同为 0 的背景和有限远平面几何。 [Draw 准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [组图入口](../../../../Engine/Renderer/Paths/Forward.cpp) · [天空 Pipeline](../../../../Engine/Renderer/Materials/StaticGpu.cpp)

## Goals / Non-Goals

**Goals**　让共享透明阶段从已准备的 Draw 与同次不透明结果接入正式视口图。Draw、Shader、RenderGraph 和 View 的职责分别沿用现有所有者，方案落在单样本 RGBA16F 与 Reverse-Z D32 的产品合同内。

**Non-Goals**　折射背景的复制与 mip 见 T02。光学透射、厚度与色散见 T03 至 T05。统一 `CompositeOutput` 的阶段验收见 T06。透明拾取、时域反应遮罩及相关附件随各自消费者接入。 [透明合同](../../../../Docs/Architecture/Shading.md#transparency) · [工作包边界](../../../../Docs/History/Initial.md#dev-d13)

## Decisions

### 1. 从有效材质分出透明 Draw

在 Draw 准备时按有效 alpha 模式分出不透明与 BLEND 工作集，复用当前帧的几何页、对象记录、纹理和实例覆盖。源材质读取与缓存命中使用同一分类规则。只有核心 metallic-roughness 和标准 Unlit 进入本包的 BLEND 色角色。能力判断取自有效材质家族，符合 D12 规则的零效果和源回退由已有的材质求值决定。需要扩展着色的组合沿同一 View 的逐实例原因机制报告。

核心 GBuffer、SurfaceAux、早期深度、阴影 caster 与独立表面诊断消费其各自的不透明工作集。分类须早于只供对应 Pass 的独占资源准备。若等到执行回调再筛掉透明项，帧前预算、绑定及附件活性仍会按错误的消费者计算。全透明场景仍走正常颜色图，使用该策略已初始化的背景和 D32。

### 2. 先确定透明顺序，再复用现有批次提交<a id="blend-order"></a>

`DrawRecord::viewDepth` 取局部包围盒中心在稳定相机空间的 `-z`。计算时先将对象平移减去眼点，再加入经对象线性部分变换的双精度局部中心并投影到视轴。同深以实体下标、实体代和源槽升序，键从冻结快照取得。相机位姿变化可以重排当前 View 的实例和命令，几何及材质的有效驻留仍按各自版本复用。 [Draw 排序合同](../../../../Docs/Architecture/Frame.md#draws)

相邻 Draw 共享完整兼容的 Pipeline、绑定、几何页与实例块时沿用批次录制，并保留每个排序项的间接命令。相邻同几何压成一条多实例命令会将顺序依赖扩展到实例内部，本包用实际间接记录及合成结果约束顺序。参数尺寸变化和撤回继续由安全帧槽、上传归属及已发工作保活规则处理。

### 3. 复用颜色程序，增加透明光栅阶段<a id="blend-raster"></a>

把生成材质接口中的 `masked` 字段扩为同宽的显式 alpha 模式，固定 CPU 与 GLSL 编码。CPU 的覆盖配方、Shader 的 `ApplyCoverage` 及 GBuffer、SurfaceAux、深度和影图消费者均明确区分 MASK。颜色入口先取得共享梯度，按现有材质和灯光求得 RGB，再仅对 BLEND 用覆盖率预乘，片元输出 alpha 为覆盖率。源基色 alpha 仍从线性因子、顶点和基色纹理的 A 通道取得。

为现有核心颜色角色预备独立的透明 Pipeline 状态，使用 `GreaterOrEqual`、关闭深度写入、RGB 写掩码，以及 `One / InvSrcAlpha` 的混合因子。已有 `ReadOnlyDepth` 用于不透明等深重画，保留其用途。显式覆盖模式让现有核心及诊断颜色入口共享输出逻辑。每个灯光、环境及阴影程序再复制一个透明片元变体会扩大包和换代检查范围。生成接口与受影响角色沿同一次构建和 Shader 代交付，原生键的准备、缓存复用及失效都须涵盖新增光栅阶段。 [共享颜色入口](../../../../Shaders/Passes/Forward/Color.glsl) · [几何 Pipeline 键](../../../../Engine/Renderer/Paths/ForwardShaderKeys.hpp) · [glTF 覆盖与双面规则](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#alpha-coverage)

### 4. 在天空之后声明一个共享颜色节点<a id="blend-pass"></a>

保留现有天空之前的覆盖标记和天空之后的工作色版本。BLEND 节点以附件 `Load` 消费目的色，在同一 RGBA16F 目标上生成新的图版本，授权同一 View 的 D32 为只读深度附件。目的色由固定混合取得。最终图版本交给现有显示链和预显示读回。保留可定位的不透明阶段边界，供现有不透明统计与表面消费者使用。独立颜色副本适用于后续折射采样，T01 的附件混合已有合法的目的读取方式。 [路径组装](../../../../Docs/Architecture/Frame.md#paths) · [图版本及权限](../../../../Docs/Architecture/Frame.md#graph)

受光 BLEND 从该 View 已冻结的完整可见灯表取候选，并复用 Directional/Point/Spot 求值、阴影读取以及 Direct/Physical 的环境准备。按存活 Draw 决定灯表、阴影及环境需求。普通前向配方所需的共享零表仍按自己的绑定入口准备。仅由不透明颜色的实际 Froxel 消费者驱动 Froxel 写入。用各不透明策略的 Froxel 供透明着色也可保持同一 BRDF，但会给共享后段引入路径相关的绑定与一致性条件。

### 5. 通过现有事务交付编辑和实际颜色事实

Inspector 在兼容实例上开放 BLEND，继续用 `MaterialEdit` 写当前实例覆盖。场景 v1 已能读写 BLEND，字段省略、显式值、恢复继承及重放沿用现有合同。模式选择影响当前有效材质，正常帧的参绘事实才确认实际交付。颜色角色及跳过原因沿当前 View 和目标的实体代、固定模型版本、源槽对账，保留相应 Shader 代与提交票据。单独由 UI 的模式选择推定渲染成功，会使冷准备、回退和诊断显示失真。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp) · [场景读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [场景写出](../../../../Editor/Session/SceneDocumentWrite.cpp)

透明计划与有效不透明计划在正常提交前共同就绪。两条候选可复用同一 View 的兼容透明准备。共享上传以真实消费者存活，撤回只归还失去消费者的占用。按现有回退条件处理 Pending、Failed 和普通图错误。只有本 View 成功接受匹配结果后，才更新合成身份；静态覆盖编辑走内容版本失效，纯相机位姿更新按既有兼容规则。 [计划准备](../../../../Docs/Architecture/Frame.md#plan-readiness) · [历史确认](../../../../Docs/Architecture/Lifetime.md#history-commit)

收集 Draw 时遇到冷分配压力，可回收当前安全槽尚未绑定的绘制缓存。新增几何页先按当前顶点或索引区间申请最低字节。只有扣除对端预留、本 View 剩余工作集额度以及对象和材质未填满表页可能占用的字节后还有余量，才按基准粒度补充可复用的页空间。可选增长无需触发回收。收集结束后先编码两组批次，按实际实例块和命令跨度释放各自不再匹配的存储，再为任一组分配替换缓冲。同形缓存按实际内容继续复用。

已有有效策略按主路、离屏路的规划次序申请尚未物化的驻留额度。新预留与对端已获准预留须同时满足设备的字节和条目上限，共用覆盖白图按一份物理存储结算。纹理、页及绘制缓冲的新增分配都保护已获准的对端预留，先收尾的路也遵循此约束。额度不足的计划可以继续尝试所选路径，按收尾时的实际资源结果确认或报告容量原因。

离屏首次规划或先收尾因驻留容量被拒时，Runtime 比较主路收尾前后扣除实际占用及有效预留的余量。主路撤回或成功切到较轻的路径使余量增加时，离屏以冻结输入重新规划及收尾一次，沿用当帧原生 Shader 预算。已成功收尾的离屏颜色直接进入图选择。

## Risks / Trade-offs

| 风险 | 处置 |
|---|---|
| 相交网格、自重叠及多层双面无法由单个 Primitive 中心描述。 | 面板说明按 Primitive 排序的限制。用相机跨越排序位置的标样核对规则与可重复性。 |
| alphaCutoff 或目的覆盖 alpha 被误用。 | 分别核对 MASK、BLEND、远平面以及天空像素的 HDR、目的 A 和 D32。 |
| 透明-only View 缺灯表，或裁剪后仍占共享上传额度。 | 用接受的透明受光帧及取消消费对照实际图读取，沿用现有帧槽、共享上传和对端准入检查。 |
| 色角色热变更或透明 Pipeline 失败时出现错误的接受状态。 | 冷包和开发重载沿同一角色准入，核对实际 Pass、设备准备原因与票据，按同一资源寿命规则保活可读输出。 |

## Migration Plan

按同一配置生成并随产品启动验证匹配的 Shader 包。旧场景沿 v1 读写，已有的核心 BLEND 源或覆盖在首次匹配的正常帧参与透明合成。部署回退由上一版可执行文件与同代包一起完成，场景数据可以沿原有入口读取。
