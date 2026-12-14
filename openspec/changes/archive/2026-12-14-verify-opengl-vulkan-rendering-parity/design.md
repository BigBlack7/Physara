# Design

## Context

[提案](proposal.md)对应 D18-T07。[已有基线](../../../specs/project-baseline/spec.md)分别规定 OpenGL 交付和同质量成本比较，[显示序列](../../../specs/display-post-processing/spec.md)规定同一渲染器三路径的颜色阶段。两者尚未把跨 API 的帧、窗口、设备下限与验收结论关联起来。[项目基线增量](specs/project-baseline/spec.md)补这层关系，[窗口增量](specs/vulkan-window-presentation/spec.md)落实维护者确认的多设备选择。

当前起点为 `v2.0@afbb096`。[T05](../2026-12-13-migrate-vulkan-commands-and-retirement/tasks.md#final-native) 有离屏原生读回，[T06](../2026-12-13-integrate-vulkan-editor-frame-presentation/tasks.md#final-native) 有 NVIDIA 窗口、整帧和退出记录。[T02](../2026-12-13-implement-vulkan-window-presentation/tasks.md) 中 Intel 101.6129 缺配套维护扩展。上述事实只用来选择复测入口。实施时重新核实候选、适配器及实际能力。

## Goals / Non-Goals

- **目标**　让每个通过结论能回答用户选择了什么、实际产生了什么、哪笔工作完成以及误差来自哪里。把共同可见行为与各自的能力边界分开判定。
- **约束**　保留 [7.8](../../../../Docs/Architecture/RHI.md#vulkan) 的单 Graphics 队列、同一公共 RHI 和 canonical SPIR-V。遵守[坐标和颜色](../../../../Docs/Architecture/Runtime.md#conventions)及[统一着色](../../../../Docs/Architecture/Shading.md#opaque-shading)。无独立渲染循环、后端专用材质公式、全局翻转、设备名单或静默降档。
- **范围外**　不重做全套 M4 压力或资产导入测试，不提高硬件下限，不引入多样本产品模式、新扩展、性能目标或安装改动。

## Decisions

<a id="devices"></a>
### 1. 先判定每项工作的设备条件

按[能力合同](../../../../Docs/Architecture/RHI.md#capabilities)建立一份按实际消费角色索引的表。每行记录所需值、实得值、启用值、实际操作、结果与拒因。单一 API 版本或扩展字符串不能说明窗口、组合用途及 Shader 都可用。

| 角色 | 最低条件与实测方法 |
|---|---|
| 产品入口 | Windows x64，真实桌面。OpenGL 4.6 Core 记录 renderer、驱动、上下文、交换条件与末端复制。Vulkan 核对 [1.3 基线](../../../specs/vulkan-device-profile/spec.md)、单族 Graphics/Compute/传输及同 surface 呈现、timeline、dynamic rendering、同步 2、multiDrawIndirect、drawIndirectFirstInstance、independentBlend 和产品 depthClamp 的支持与启用。 |
| Vulkan 窗口 | 按[宿主](../../../../Platform/VulkanDeviceHost.cpp)与[交换链](../../../../Platform/VulkanSwapchain.cpp)核实 Win32 surface、get_surface_capabilities2、交换链与成对 KHR 或 EXT maintenance1、呈现 fence 和未用图像释放入口。实测 FIFO、R8G8B8A8_SRGB / SRGB_NONLINEAR、颜色附件及双向传输组合。不把离屏资格或假定的 WGL 间隔写成呈现支持。 |
| 实际图资源 | [路径准入](../../../../Engine/Renderer/Paths/Forward.cpp)逐角色取单样本组合。核对 [GBuffer 四附件](../../../../Engine/Renderer/Paths/Forward.hpp)与 D32、只读深度取样、阴影数组、IBL cube、HDR 混合和 mip 过滤、R32_UINT 拾取、截图复制及对应范围。记录实际尺寸、层级和用途，不按单个格式位推断全部操作。 |
| Shader 与绘制 | GL 核对活动纹理采样对、各阶段及合计绑定与输出，Vulkan 分开核对布局可见性、set 位置、活动接口、片元合计、范围对齐和实际绘制规模。用[T01 已验边界](../2026-12-12-establish-vulkan-device-profile/tasks.md#delivery-verification)的 4 个 set 位置、19/18 采样器、片元 8/7 作反查线索，以本候选实际包和角色重算，GL 按[原生限制](../2026-12-11-verify-opengl-baseline-conformance/coverage.md#coverage-caps)独立判定。 |

2026-12-14 维护者确认 Vulkan 以 RTX 4080 Laptop 的实际编辑器工作、能力门槛及缺项拒绝验收，取消另找贴近理论下限设备的要求。分别登记设备实际值和产品最低需求，受控减一只证明拒绝。不能按这台机器的峰值抬高门槛，或把未实际验证的型号写成已支持。

多卡选择由 Platform 在尝试创建设备前按 Vulkan 的物理设备类型稳定分组。先试独显，再按原顺序试其余候选，允许合格核显。保留原枚举下标供诊断，类型只决定尝试次序。每次仍由同一候选独立满足原 profile、队列、surface、维护扩展和建链条件。普通拒绝清理后继续，设备或表面丢失按既有终止规则处理。全部不合格时保留首个实际拒因并终止显式 Vulkan 启动。只按枚举顺序可能先选核显，按品牌或显存大小排序缺乏可靠的通用性能依据。

优先在同一物理 GPU 上配对。若系统分别选择 Intel GL 和 NVIDIA Vulkan，保留该实测组合及差异，分别对独立预期判定。缺少同卡对照时不把差异归因为 API。实际 profile 不同的帧只用于检查可见退路，另选原请求能正常生效的组合完成等价比较。

<a id="pairing"></a>
### 2. 用生产输入和接受顺序配对

按[构建说明](../../../../Docs/Build.md#developer-build)固定同一配置的程序、所链接目标和运行资源。记录提交与脏文件、未跟踪有效输入、编译设置、包清单和内容摘要、实际加载角色、场景及传递依赖、许可和重建参数。产品使用同一程序的 `--backend=opengl` 与 `--backend=vulkan`。隐藏模式仍需真实窗口。固定条件采样只用于确认正式路径，按[参数约束](../../../../Docs/Build.md#runtime-benchmark)与开发热重载分开运行。

以[主循环](../../../../Runtime/Main.cpp)、[帧编排](../../../../Runtime/Frame.cpp)和原 Renderer 为生产者。参考 T06 的 Probe / TrialFrame 和 [D15 观察方法](../2026-12-06-verify-temporal-lens-and-display-pipeline/design.md#frozen-inputs)。只有正式出口看不到中间值时，才在 `build/d18-t07/` 用同一源码及对应正式库增加临时观察。记录与正式输入的差异。额外导出会延长寿命，核对无探针时的活性、有效设置和输出，不能用额外持有证明原图有相同压力。原生读回按声明的用途和范围复制，Event 确认完成后再映射，按实际行距取数。

| 比较对象 | 必须能对账的内容 |
|---|---|
| 两次运行之间 | 固定资产和事件序列、实例与材质覆盖、相机和投影、灯和环境、预曝光、实际 AA、效果和镜头、渲染和显示画布及有效矩形、窗口像素和 UI 样点。按逻辑 View、目标配置、该配置的正常接受序号和抖动相位配对。 |
| 每次运行内 | 从请求追到生效值、可见工作、Shader 代、View 及历史前驱、图资源版本、提交、读回完成和窗口回执。两端的对象名和票据各自有效，无需数值相同。等待、拒绝、旧图和 UI 退路另记。 |
| 颜色阶段 | 透明前 `ReflectionHdr` 和其深度、透明合成 HDR 与代表性 D32、时域前工作色、适用的稳定 `TaaHdr`、DoF/Bloom 后的实际显示输入、ViewOutput 和窗口。存在高度雾时单列雾前后。按各自生产栅格判定，禁止拉伸图片凑齐尺寸。 |

<a id="cases"></a>
### 3. 共用九组主帧，按缺失的响应补定向对照

每端用三路径分别运行 None、FXAA、1:1 HDR TAA。先做同路径跨后端比较，再用同批数据按相同 AA 检查各端的三路径。选有实际光照、高频细节、超白、非对称标记及奇数有效矩形的正常场景，TAA 观察建史和有效前驱。其余检查复用已有帧，仅在生产路径或独立预期不同时换输入，避免把所有效果与九组相乘。

| 工作 | 配方与区分错误的观察 |
|---|---|
| 静态几何 | 沿[静态批次](../../../../Engine/Renderer/Draw/StaticDraw.cpp)和[实例读取](../../../../Shaders/Geometry/StaticVertexFetch.glsl)使用不同页内起点与实例色。直接索引区分绑定字节偏移、元素起点、baseVertex 与 firstInstance。索引间接用零索引绑定偏移、非零参数偏移和多条不同记录，保留 [GL 的限制](../../../specs/opengl-immediate-draw/spec.md)。以已知三角形位置和标记核对 [GL lowering](../../../../RHI/OpenGL/Lowering.cpp) 与 [Vulkan 绘制](../../../../RHI/Vulkan/CommandGraphics.cpp)各应用一次基值。 |
| 方向与深度 | 同一张图覆盖四角的不同色块、scissor、正反面、负缩放、双面、MASK 孔和遮挡梯度。左上原点，GL upper-left / zero-to-one，Vulkan 负高度 viewport。主深度清 0，阴影常规深度清 1。覆盖分类另辨有限远面和背景，不能只看深度是否为零。 |
| glTF/GLB | 从[授权输入](../../../../Assets/README.md#forward-参考场景)和 [D17 样件配方](../2026-12-11-verify-opengl-baseline-conformance/coverage.md#coverage-assets)重建可辨角色。按[导入合同](../../../specs/static-gltf-import/spec.md)覆盖 `KHR_lights_punctual`、`KHR_texture_transform` 及 `KHR_materials_` 下的 unlit、emissive_strength、ior、specular、clearcoat、sheen、anisotropy、iridescence、transmission、volume、dispersion。沿 Primitive、纹理通道和参数追到实际颜色。用活动值与中性值或已知方向参考区分响应。核对 Deferred 核心、等深辅助与透明角色各自只贡献一次。旧 specular-glossiness 仅作回退对照。 |
| 光照、阴影与透明 | 复用[多灯与透明配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)。以 Forward 全灯核对正常 Froxel 和溢出退路，保留无范围灯。用有遮挡与无遮挡的 Hard/PCF 接收点核对方向级联、spot 与 point，检查环境与天空。薄壁对正厚度体积，比较吸收、RGB 色散、折射前背景与代表深度。两层异色 BLEND 用从远到近的独立 over 计算并保留反序对照。 |
| SSR、AA 与镜头 | 用[透视命中标样](../2026-12-03-verify-screen-space-effects-across-paths/design.md#quality)和[显示序列](../2026-12-06-verify-temporal-lens-and-display-pipeline/design.md#sequence)。建史后移动相机、制造显露与透明不可靠区、改变一档曝光，再编辑静态内容。核对 SSR 命中色和环境退路、TAA 稳定细节与拒绝、FXAA 细边与未变平坦区。相同上游切换焦点、Bloom 与调色，观察近远亮点、灰阶和 UI 覆盖，兼容历史应延续。 |

<a id="quality"></a>
### 4. 在读回前冻结判据

下列数值沿用[三路径参考](../../../../Docs/Performance/PathComparisons.md#quality)、[OpenGL 复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md)与[时域及显示判据](../2026-12-06-verify-temporal-lens-and-display-pipeline/design.md#quality)中对应标样的精度。跨 API 的同路径比较取 GL 为数值参照 R，各端内部跨路径取本端 Forward 为 R。两端各自还须符合独立预期。共享错误不会因差值为零通过。

| 量 | 判定 |
|---|---|
| 身份、标记和深度 | 整数标记、内部覆盖、朝向、选中对象和离散路由按预期精确判断。已知平面内点的 raw D32 对解析投影和两端间绝对差均 ≤ `2e-6`。同一版本的无变换拷贝逐值相同。 |
| 连续区 HDR | 预曝光线性 RGBA16F 的 RGB 每通道绝对差 ≤ `2^-12 + 0.01 × abs(R)`。仅复现 D11 阴影和环境组的 Deferred 对 Forward 比较时，才使用该组的 `2^-11 + 0.025 × abs(R)`。D17 原双层混合标样对独立 over 参考的界为 `0.000608`，含两次半精度存储。 |
| 轮廓和离散采样 | 在运行前由投影边界、采样核、PCF 足迹和 SSR 命中转换给出区域与预期类别。按遮挡关系、邻域可达颜色、衰减及命中方向查验。稳定 SSR 命中需非零置信度及可辨标记，未命中回到匹配环境。边缘单列，不能整区忽略或事后剔除超差点。 |
| 时域和镜头 | 已知恒定色、可靠回退与曝光倍率标样对各自参考 ≤ 2 FP16 ULP。固定细节用两个 16 相位周期，第二周期亮度标准差 RMS 与相同输入仅当前重建之比 ≤ 0.8，空间 MSE 对独立超采样参考不增。未限幅 CoC 对薄透镜参考误差 ≤ 0.05 渲染像素。Bloom 以场景线性阈值两侧及 +1 EV 归一增量核对，连续色用上述 HDR 界。 |
| 显示和文件 | 以实际读出的 HDR 独立求 SDR 参考。固定色样 display-linear 每通道误差 ≤ 0.02，稳定的 8 位 sRGB 色样对参考与两端之间各 ≤ 2 码。已知 UI 顶点色先解码，按线性覆盖合成后编码一次。PNG 解码 RGB 应与本端源附件的存储码完全一致，EXR 按源半精度值和生产曝光核对一次去预曝光及 FP32 舍入。 |

对新增标样，先在任务中登记输入、像素或推导区域、独立参考、量化传播和通过界，再采集。报告每阶段的样本数、最大差及坐标、超限数和可定位的失败样点。非有限、错配或无有效样本直接失败。修正判据或夹具时保留原结论与理由，重跑受影响组，不能用放宽容差处理产品缺陷。

<a id="ownership"></a>
### 5. 用同一编辑器验证完成与复用

- [拾取](../../../../Runtime/PickReadbacks.cpp)沿实际显示矩形映射到有抖动的渲染像素。用已知实例、留边和一次迟到结果核对实体身份及新选择优先。按[截图规格](../../../specs/editor-screenshot-capture/spec.md)解码三种文件。FrameOutput 读 UI 后的合成目标，另查 GL 最终复制及交换或 Vulkan 原图交回 Present 与呈现结果。
- [热重载](../../../../Engine/Shader/Reload.cpp)只在开发副本指定 `--shader-source-root`。让一个正在使用的角色先失败再发布兼容的可辨修订。核对诊断、旧图继续可用、构图前整代切换、输出及最后使用，编译成功本身不能证明换代。
- [图池](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp)在同描述和有限预算下观察真实在途占用，再保留一次已完成的外借，解除两类责任后验证复用及新内容。区分暂时背压和硬限拒绝。在存在已接受工作时关闭，追踪读回、旧代、帧槽及设备释放。[GL](../../../../Platform/OpenGLDeviceHost.cpp) 在上下文有效时回收，[Vulkan](../../../../Platform/VulkanPresentation.cpp) 单独确认渲染完成、外借解除与呈现引擎归还。禁止逐帧全设备等待制造空闲。

## Risks / Trade-offs

- **硬件与组合缺口** → 每个设备保留自己的事实。窗口不可用、受控降限或只测离屏时，仍推进其余验证，缺证的必需项保持未完成。
- **历史记录与当前输入漂移** → T06 原 Debug 环境采样曾超时，Direct 简化输入只证明其自身。优先用 Release 做同口径画质配对，Debug 聚焦原生诊断与受影响路径。登记实际验证层、同步检查和警告，区分既有未消费输出与新错误。
- **观察改变结果** → 只增加能隔离首次分歧的读回，核对正式运行的同一消费者。保留短小复测配方和结论，临时目录可清理。

## Migration Plan

保持现有启动方式、资源格式及默认 OpenGL。先保存首个失败的匹配输入，区分观测、上层生产、原生映射与宿主问题。仅在所属模块修复证实的缺陷，并从首次分歧复测到最终消费者。若改动导致新回归，撤回该局部改动、保留原失败证据及未验收状态。改变既定工作包行为须先交维护者决定。通过独立复核和最终验证后只同步本次新增要求。
