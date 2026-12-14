# D17-T01 OpenGL 基线覆盖记录

本表对应 [覆盖索引 5.1–5.3](../../../../Docs/History/Initial.md#coverage) 的 111 项。109 项适用，按共同的代表判据归组。两项 Vulkan 归 D19。索引行号对应本轮索引版本，单元名称也可用于定位。

整改候选基于 `v2.0@061cb7bdb2cb` 和 B 首审注释，纳入 [合计输出准入修正](tasks.md#a-correction-1)。除特别说明，整改原生回放为 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core / GLSL 4.60、驱动 `32.0.101.6129`、普通双缓冲 sRGB context、Release。产品启动覆盖 Debug 和 Release。匹配复用指经身份核对的 A 初验、B 首审或既有验收记录，其原环境及局限见[初验记录](tasks.md#a-local-evidence)与各归档。

索引的合同和验证结果均保存在本表及所链接的版本化文档。原始回执可从 [A 首轮整改](tasks.md#a-correction-1) 和 [A 第二轮整改](tasks.md#a-correction-2) 追溯。
<a id="initial-architecture"></a>
## 5.1 架构单元

[覆盖索引 5.1](../../../../Docs/History/Initial.md#architecture-map)

| 源行 | 架构单元 | 索引验收重点 | 代表验证 |
|---:|---|---|---|
| 13 | [1.1 CMake、ThirdParty 与构建依赖](../../../../Docs/Architecture/Runtime.md#build) | 单向构建、锁定依赖、干净构建与部署 | [构建与装配](#coverage-build) |
| 14 | [1.2 Core：后续阶段共同使用的最小机制](../../../../Docs/Architecture/Runtime.md#core) | 身份/计时、有实际消费者的 arena/作业/IO 与变更通知 | [Core 合同](#coverage-core) |
| 15 | [1.3 Shader 构建：先生成合同，再形成编译包](../../../../Docs/Architecture/Runtime.md#shader-build) | 生成 ABI、canonical IR、反射/lowering、完整代发布 | [Shader 构建、管线和换代](#coverage-shader) |
| 16 | [1.4 Runtime 单入口与长期对象装配](../../../../Docs/Architecture/Runtime.md#runtime) | 单 Main.cpp、对象装配、编辑器产品入口 | [帧退休、恢复与关闭](#coverage-shutdown) |
| 17 | [1.5 Platform 创建窗口、context 与 RHI Device](../../../../Docs/Architecture/Runtime.md#platform-start) | 窗口/context/设备边界与部分初始化退出 | [窗口、输入和呈现](#coverage-window) |
| 18 | [2.1 窗口事件、输入快照与坐标单位](../../../../Docs/Architecture/Scene.md#input) | 事件/快照、逻辑像素与 DPI、捕获/失焦 | [窗口、输入和呈现](#coverage-window) |
| 19 | [2.2 EditorSession、面板与 UI 输入解释](../../../../Docs/Architecture/Scene.md#editor-input) | Session/面板、私有 GLFW 适配、编辑意图 | [编辑会话与可见输出](#coverage-editor) |
| 20 | [2.3 领域命令、撤销与应用边界](../../../../Docs/Architecture/Scene.md#edits) | 领域事务、拖拽合并、撤销/重做、保存 | [编辑会话与可见输出](#coverage-editor) |
| 21 | [2.4 视口输入、相机/Gizmo 与拾取请求](../../../../Docs/Architecture/Scene.md#viewport-input) | 导航/Gizmo、坐标、异步选择与过期身份 | [编辑会话与可见输出](#coverage-editor) |
| 22 | [3.1 AssetManager 与标准数据合同](../../../../Docs/Architecture/Scene.md#asset-types) | 标准资产、不可变发布、源身份/内容版本 | [静态 glTF、资产与材质](#coverage-assets) |
| 23 | [3.2 glTF 模型解码与校验](../../../../Docs/Architecture/Scene.md#asset-import) | glTF 语义、Asset 内部 CPU 校验、完整扩展报告 | [静态 glTF、资产与材质](#coverage-assets) |
| 24 | [3.3 纹理、环境与编辑器资源的语义](../../../../Docs/Architecture/Scene.md#asset-images) | 颜色/数据/环境/UI 图像语义与纹理 key | [静态 glTF、资产与材质](#coverage-assets) |
| 25 | [3.4 场景实例化、重导入与保存](../../../../Docs/Architecture/Scene.md#asset-persistence) | 实例化、重导入、JSON 场景保存/重开与模型引用恢复 | [Scene、变换与持久化](#coverage-scene) |
| 26 | [4.1 Scene、层级与增量变换](../../../../Docs/Architecture/Scene.md#scene) | entt、层级无环、增量 TRS、版本与命令 | [Scene、变换与持久化](#coverage-scene) |
| 27 | [4.2 静态内容版本与编辑失效](../../../../Docs/Architecture/Scene.md#static-content) | DocumentRevision、RenderContentRevision、CameraRevision 与编辑失效 | [三路径、View 和时域历史](#coverage-view) |
| 28 | [4.3 相机投影、物理镜头与曝光输入](../../../../Docs/Architecture/Scene.md#camera) | 标准投影、稳定/抖动、物理曝光/镜头 | [三路径、View 和时域历史](#coverage-view) |
| 29 | [4.4 材质、灯光与环境的物理创作参数](../../../../Docs/Architecture/Scene.md#physical-inputs) | glTF 参数、物理单位、显式环境/镜头设置 | [直接光、阴影与 IBL](#coverage-lighting) |
| 30 | [5.1 RenderEngine、Renderer、View 与帧槽](../../../../Docs/Architecture/Frame.md#frame-state) | RenderEngine/Renderer/View、完成驱动 FrameSlot | [帧退休、恢复与关闭](#coverage-shutdown) |
| 31 | [5.2 SceneFrame：从 ECS 到连续只读快照](../../../../Docs/Architecture/Frame.md#prepare) | 一次提取、只读连续快照、多 View 共享 | [三路径、View 和时域历史](#coverage-view) |
| 32 | [5.3 View 相机、裁剪与可见工作集](../../../../Docs/Architecture/Frame.md#view-preparation) | 相机/culling、可见集、View uniform | [三路径、View 和时域历史](#coverage-view) |
| 33 | [5.4 灯列表、阴影计划与环境准备](../../../../Docs/Architecture/Frame.md#light-preparation) | 完整灯集合、保守阴影计划、Froxel | [直接光、阴影与 IBL](#coverage-lighting) |
| 34 | [5.5 GPU 驻留、材质绑定与上传包](../../../../Docs/Architecture/Frame.md#gpu-residency) | 资源/实例材质/静态内容版本、上传包、重导入退休 | [静态 glTF、资产与材质](#coverage-assets) |
| 35 | [5.6 材质路由、DrawRecord、排序与 Batch](../../../../Docs/Architecture/Frame.md#draws) | 完整 key/实例/indirect、材质路由与透明顺序 | [排序、实例与 indexed indirect](#coverage-draw) |
| 36 | [5.7 Pipeline 准备、热重载与路径切换事务](../../../../Docs/Architecture/Frame.md#plan-readiness) | 有限变体、热重载代、原子路径/AA 切换 | [Shader 构建、管线和换代](#coverage-shader) |
| 37 | [6.1 三路径子图与完整 Pass 生产消费](../../../../Docs/Architecture/Frame.md#paths) | 两个策略组装入口与统一上下游输出 | [三路径、View 和时域历史](#coverage-view) |
| 38 | [6.2 图资源版本、Pass 数据与权限](../../../../Docs/Architecture/Frame.md#graph) | typed ID/版本、声明权限、拥有型 PassData | [RenderGraph 版本、权限与池](#coverage-graph) |
| 39 | [6.3 依赖、活性、拓扑与物理计划](../../../../Docs/Architecture/Frame.md#graph-compile) | hazards/活性/拓扑/物理计划、无非法图兜底 | [RenderGraph 版本、权限与池](#coverage-graph) |
| 40 | [6.4 资源池、跨帧输入与外部输出](../../../../Docs/Architecture/Frame.md#graph-resources) | 首次使用分配、兼容池、跨帧角色与预算 | [RenderGraph 版本、权限与池](#coverage-graph) |
| 41 | [7.1 NVRHI 公共层的移植与命名边界](../../../../Docs/Architecture/RHI.md#rhi) | 固定 NVRHI 源基线、完整公共谱系与差异映射 | [公共 RHI 与 Validation](#coverage-rhi) |
| 42 | [7.2 Device、资源、绑定、Pipeline 与 Validation](../../../../Docs/Architecture/RHI.md#rhi-objects) | 资源/绑定/Pipeline/Validation 与 native 行为 | [设备、格式与限额](#coverage-caps) |
| 43 | [7.3 OpenGL 资源与 Shader/Pipeline lowering](../../../../Docs/Architecture/RHI.md#opengl) | DSA、分离纹理采样器 lowering、GL builtin/坐标语义 | [设备、格式与限额](#coverage-caps) |
| 44 | [7.4 UploadBatch、volatile 常量与 push constants](../../../../Docs/Architecture/RHI.md#uploads) | 拥有源数据、持久映射/volatile/push、完成驱动复用 | [即时命令、上传与转移](#coverage-commands) |
| 45 | [7.5 图执行器、访问用途与单一同步发射者](../../../../Docs/Architecture/RHI.md#barriers) | GraphManaged/自动入口、单 tracker/emitter、多消费域 | [RenderGraph 版本、权限与池](#coverage-graph) · [即时命令、上传与转移](#coverage-commands) |
| 46 | [7.6 即时 CommandList、状态缓存与真实 Draw](../../../../Docs/Architecture/RHI.md#command-execution) | 即时列表不重放、状态缓存、draw/compute/copy | [即时命令、上传与转移](#coverage-commands) · [排序、实例与 indexed indirect](#coverage-draw) |
| 47 | [7.7 能力与不支持项的可见合同](../../../../Docs/Architecture/RHI.md#capabilities) | 真实 limits/格式/队列与可见不支持原因 | [设备、格式与限额](#coverage-caps) |
| 48 | [7.8 同一合同下的 Vulkan 接入位置](../../../../Docs/Architecture/RHI.md#vulkan) | 同合同后端、WSI 寿命、完整跨后端验证 | [D19 不适用](#vulkan-scope) |
| 49 | [8.1 GLSL 模块架构与薄 Pass 入口](../../../../Docs/Architecture/Shading.md#shader-runtime) | 职责分层、薄入口、受控变体/依赖 | [Shader 构建、管线和换代](#coverage-shader) |
| 50 | [8.2 静态几何与 Depth/Normal/GBuffer](../../../../Docs/Architecture/Shading.md#geometry) | 统一静态几何/覆盖、ID与成对历史深度、核心 GBuffer/SurfaceAux | [三路径、View 和时域历史](#coverage-view) |
| 51 | [8.3 生成阴影并形成可查询可见性](../../../../Docs/Architecture/Shading.md#shadows) | CSM/spot/point、Hard/PCF、预算与画外 caster | [直接光、阴影与 IBL](#coverage-lighting) |
| 52 | [8.4 AO、接触阴影与前帧辐亮度 SSR](../../../../Docs/Architecture/Shading.md#surface-effects) | 完整表面、SAO/contact/SSR、正确历史/曝光 | [屏幕、镜头和显示输出](#coverage-effects) |
| 53 | [8.5 MaterialInputs 到 PixelParams 的统一物理模型](../../../../Docs/Architecture/Shading.md#materials) | 核心+全部目标标准扩展、直接光/IBL/路由闭环与实例覆盖 | [静态 glTF、资产与材质](#coverage-assets) |
| 54 | [8.6 方向/局部灯、阴影与 IBL 的统一聚合](../../../../Docs/Architecture/Shading.md#lighting) | 同一聚合器、候选选择、阴影/环境/DFG | [直接光、阴影与 IBL](#coverage-lighting) |
| 55 | [8.7 Forward、Forward+ 与 Deferred 如何消费同一模型](../../../../Docs/Architecture/Shading.md#opaque-shading) | 三路径同模型/单位，HDR 等价 | [三路径、View 和时域历史](#coverage-view) |
| 56 | [8.8 天空背景、透明覆盖与物理透射](../../../../Docs/Architecture/Shading.md#transparency) | 透明排序、背景/历史、透射/吸收/色散/reactive | [透明与物理折射](#coverage-transparent) |
| 57 | [9.1 相机重投影、曝光与历史有效性](../../../../Docs/Architecture/Output.md#temporal-contract) | 相机重投影、静态内容版本、历史角色、曝光/有效性 | [三路径、View 和时域历史](#coverage-view) |
| 58 | [9.2 TAA 重投影、裁剪与累积](../../../../Docs/Architecture/Output.md#taa) | 重投影/拒绝/裁剪、reactive、三路径序列回归 | [三路径、View 和时域历史](#coverage-view) |
| 59 | [9.3 DoF、Bloom 与镜头效果](../../../../Docs/Architecture/Output.md#lens-effects) | 物理 DoF、HDR Bloom、可选 flare | [屏幕、镜头和显示输出](#coverage-effects) |
| 60 | [9.4 ToneMap、ColorGrading、FXAA 与 ViewOutput](../../../../Docs/Architecture/Output.md#display-output) | 固定 ToneMapper/原色适配、LUT/FXAA/输出 | [屏幕、镜头和显示输出](#coverage-effects) |
| 61 | [10.1 编辑叠加、视口输出与本帧纹理解析](../../../../Docs/Architecture/Output.md#editor-output) | 稳定 UI 纹理、本帧解析、typed preview/叠加 | [编辑会话与可见输出](#coverage-editor) · [Event/Timer、截图与拾取](#coverage-readback) |
| 62 | [10.2 ImGui RHI Renderer 与纹理协议](../../../../Docs/Architecture/Output.md#imgui-renderer) | RHI VB/IB/clip/offset、纹理协议、线性合成 | [编辑会话与可见输出](#coverage-editor) |
| 63 | [10.3 Platform 末端复制、提交与窗口呈现](../../../../Docs/Architecture/Output.md#present) | GL 末端复制在 fence 前、Vulkan acquire/present 独立寿命 | [窗口、输入和呈现](#coverage-window) |
| 64 | [11.1 RHI 在途引用与原生删除](../../../../Docs/Architecture/Lifetime.md#retirement) | 在途引用、完成票据、context 前删除 | [帧退休、恢复与关闭](#coverage-shutdown) |
| 65 | [11.2 FrameSlot 复用与 View 历史提交](../../../../Docs/Architecture/Lifetime.md#history-commit) | 只有成功场景提交推进，失败/UI-only/跳帧不混用 | [帧退休、恢复与关闭](#coverage-shutdown) |
| 66 | [11.3 Event/Timer、截图与异步拾取](../../../../Docs/Architecture/Lifetime.md#readbacks) | query/row pitch、截图出口、异步身份安全拾取 | [Event/Timer、截图与拾取](#coverage-readback) |
| 67 | [11.4 统计快照、缓存预算与诊断面板](../../../../Docs/Architecture/Lifetime.md#diagnostics) | 事实 owner、快照/节流/容量、图/资源/成本 | [统计与诊断面板](#coverage-stats) |
| 68 | [11.5 取消、失败与完整关闭](../../../../Docs/Architecture/Lifetime.md#shutdown) | 逐阶段失败释放、停止发布/join、提交/WSI 退出 | [帧退休、恢复与关闭](#coverage-shutdown) |
| 69 | [12.1 按功能安排验证](../../../../Docs/Architecture/Lifetime.md#tests) | 按实际功能验证 CPU 合同、原生语义和行为/序列 | [规格、验收与来源](#coverage-trace) |
| 70 | [12.2 Benchmark 与性能报告时机](../../../../Docs/Architecture/Lifetime.md#benchmark) | 随功能埋点、同口径比较、按需正式报告 | [统计与诊断面板](#coverage-stats) |
| 71 | [12.3 Docs、Reference 与 OpenSpec 的唯一归属](../../../../Docs/Architecture/Lifetime.md#project-docs) | 当前规范/架构、参考、计划与原生 specs/change | [规格、验收与来源](#coverage-trace) |
| 72 | [12.4 新增能力仍保持一条完整链](../../../../Docs/Architecture/Lifetime.md#feature-closure) | 每项贯穿输入、GPU、UI/统计、退休与验证 | [规格、验收与来源](#coverage-trace) |
<a id="initial-gltf"></a>
## 5.2 glTF 与渲染 profile

[覆盖索引 5.2](../../../../Docs/History/Initial.md#profile-map)

| 源行 | glTF 与渲染 profile | 索引验收重点 | 代表验证 |
|---:|---|---|---|
| 78 | 核心节点/mesh/材质/图像/sampler、perspective/orthographic | 标准解码、默认值、单位/坐标、纹理/法线、可见性 | [静态 glTF、资产与材质](#coverage-assets) |
| 79 | 静态几何与相机重投影 | 静态覆盖、内容编辑失效、相机/颜色/深度历史同次提交 | [三路径、View 和时域历史](#coverage-view) |
| 80 | KHR_lights_punctual | 物理强度、range、完整灯集合、三类阴影 | [直接光、阴影与 IBL](#coverage-lighting) |
| 81 | KHR_materials_unlit | 免灯光语义、SurfaceAux 遮挡；相机重投影与拾取随 D14/D16 消费时回归 | [静态 glTF、资产与材质](#coverage-assets) |
| 82 | KHR_texture_transform | 每槽 UV 集/变换与切线相关语义 | [静态 glTF、资产与材质](#coverage-assets) |
| 83 | KHR_materials_emissive_strength | HDR 自发光、预曝光与显示，不自动产生 Light | [静态 glTF、资产与材质](#coverage-assets) |
| 84 | KHR_materials_ior / specular | Fresnel、直接光/IBL、ForwardExtension | [静态 glTF、资产与材质](#coverage-assets) |
| 85 | KHR_materials_clearcoat | 独立上层/法线、基底衰减、环境响应 | [静态 glTF、资产与材质](#coverage-assets) |
| 86 | KHR_materials_sheen | Charlie/Neubelt、DFG/IBL 与叠层 | [静态 glTF、资产与材质](#coverage-assets) |
| 87 | KHR_materials_anisotropy | 方向、切线、直接光与 IBL | [静态 glTF、资产与材质](#coverage-assets) |
| 88 | KHR_materials_iridescence | 薄膜近似、单位、组合参考 | [静态 glTF、资产与材质](#coverage-assets) |
| 89 | 核心 alpha BLEND | 稳定排序、覆盖、静态深度重投影/reactive、选择策略 | [透明与物理折射](#coverage-transparent) |
| 90 | KHR_materials_transmission | 反射/透射、粗糙背景采样、越界退路 | [透明与物理折射](#coverage-transparent) |
| 91 | KHR_materials_volume | 标准厚度/吸收、Beer–Lambert 与尺度 | [透明与物理折射](#coverage-transparent) |
| 92 | KHR_materials_dispersion | 多波段折射、质量/成本边界 | [透明与物理折射](#coverage-transparent) |
| 93 | None/FXAA/TAA、SAO/contact/SSR、DoF/Bloom、高度雾、固定显示 profile | 三路径同配置、历史角色/曝光、序列/颜色回归 | [屏幕、镜头和显示输出](#coverage-effects) · [三路径、View 和时域历史](#coverage-view) |
<a id="initial-modules"></a>
## 5.3 工程位置

[覆盖索引 5.3](../../../../Docs/History/Initial.md#module-map)

| 源行 | 工程位置 | 索引验收重点 | 代表验证 |
|---:|---|---|---|
| 103 | 根及各模块 CMakeLists.txt | target 关系、必要生成步骤、声明配置与部署 | [构建与装配](#coverage-build) |
| 104 | RHI 公共头：RHI.hpp / Resource.hpp / Containers.hpp / ShaderTypes.hpp / Utils.hpp | 完整 NVRHI 公共谱系的命名移植 | [公共 RHI 与 Validation](#coverage-rhi) |
| 105 | RHI/Common、Validation、Validation.hpp | 引用、合同验证、统一状态跟踪 | [公共 RHI 与 Validation](#coverage-rhi) |
| 106 | RHI/OpenGL.hpp、RHI/OpenGL | GL 工厂、资源/Shader/绑定/命令/提交/退休 | [设备、格式与限额](#coverage-caps) |
| 107 | Platform/DeviceHost.hpp / DeviceHost.cpp / OpenGLDeviceHost.cpp | 窄宿主、初始化、PresentColor/呈现、取消/退出 | [窗口、输入和呈现](#coverage-window) |
| 108 | Platform/Input.hpp / InputState / GlfwInput.cpp / GlfwAccess.hpp | 输入状态/单位、窗口事件、Editor 私有适配借用 | [窗口、输入和呈现](#coverage-window) |
| 109 | Engine/Core | 身份/计时日志、按实际消费接入 arena/作业/IO/取消/变更通知 | [Core 合同](#coverage-core) |
| 110 | Engine/Asset | glTF/GLB 标准导入/发布、扩展、校验与重导入 | [静态 glTF、资产与材质](#coverage-assets) |
| 111 | Engine/Scene | 实例/层级/变换、可保存快照与候选场景校验、主相机引用、静态创作参数、内容版本 | [Scene、变换与持久化](#coverage-scene) |
| 112 | Engine/Shader、Interface | 权威 ABI、所需编译/生成步骤、包/反射、变体/热重载代 | [Shader 构建、管线和换代](#coverage-shader) |
| 113 | Engine/Renderer 根状态 | RenderEngine/Renderer/View 与帧内合同 | [三路径、View 和时域历史](#coverage-view) |
| 114 | Renderer/Prepare | 静态场景提取、相机/culling、灯工作集 | [三路径、View 和时域历史](#coverage-view) |
| 115 | Renderer/Draw | 路由、排序、完整 key、实例/indirect | [排序、实例与 indexed indirect](#coverage-draw) |
| 116 | Renderer/Materials | 材质/纹理 GPU 记录、绑定和版本驻留 | [静态 glTF、资产与材质](#coverage-assets) |
| 117 | Renderer/Lighting | 灯、环境、阴影计划/Froxel 与缓存 | [直接光、阴影与 IBL](#coverage-lighting) |
| 118 | Renderer/RenderGraph | 图合同/编译/执行、对象池、历史与外部输出 | [RenderGraph 版本、权限与池](#coverage-graph) |
| 119 | Renderer/Paths、Passes | 三路径固定组装入口和共享真实 Pass | [三路径、View 和时域历史](#coverage-view) |
| 120 | Renderer/PostProcess | 时域、镜头、显示和 ViewOutput | [屏幕、镜头和显示输出](#coverage-effects) |
| 121 | Editor/Session、Commands | 选择/事务/undo、工作区、未保存状态 | [编辑会话与可见输出](#coverage-editor) |
| 122 | Editor/Panels | 随功能接入控制、资源/属性、支持/失败状态 | [编辑会话与可见输出](#coverage-editor) |
| 123 | Editor/Viewport | 导航、Gizmo、叠加和异步拾取 | [编辑会话与可见输出](#coverage-editor) · [Event/Timer、截图与拾取](#coverage-readback) |
| 124 | Editor/ImGui | 私有输入适配、RHI renderer、纹理/帧绑定 | [编辑会话与可见输出](#coverage-editor) |
| 125 | Editor/Diagnostics | 只读统计、图/资源与 typed preview | [统计与诊断面板](#coverage-stats) |
| 126 | Runtime/Main.cpp | 唯一产品入口、帧编排、对象装配/逆序关闭 | [帧退休、恢复与关闭](#coverage-shutdown) |
| 127 | Assets/Models | 标准 glTF/GLB 模型及来源 | [静态 glTF、资产与材质](#coverage-assets) |
| 128 | Assets/Scenes | JSON 编辑器场景、模型引用和场景设置 | [Scene、变换与持久化](#coverage-scene) |
| 129 | Assets/Textures、Environments、Editor | 场景纹理/HDR 环境、图标字体与语义 | [静态 glTF、资产与材质](#coverage-assets) |
| 130 | Shaders/Common、Geometry | 公共数值/ABI 消费、共享静态几何 | [Shader 构建、管线和换代](#coverage-shader) |
| 131 | Shaders/Material、BRDF、Lighting | 统一物理模型、候选聚合与标准扩展 | [直接光、阴影与 IBL](#coverage-lighting) |
| 132 | Shaders/Shadow、ScreenSpace | 阴影与屏幕方法，有限质量 profile | [直接光、阴影与 IBL](#coverage-lighting) |
| 133 | Shaders/PostProcess、UI、Passes | 显示/镜头、线性 UI、薄 Pass 入口 | [屏幕、镜头和显示输出](#coverage-effects) |
| 134 | ThirdParty/CMakeLists.txt、README.md | 精简依赖构建、固定版本/来源/许可和必要修改记录；NVRHI 只供参考 | [构建与装配](#coverage-build) |
| 135 | AGENTS.md、Docs/Architecture.md、Reference、[初始计划](../../../../Docs/History/Initial.md#current-stage) | 通用准则、当前架构、参考分析与本计划 | [规格、验收与来源](#coverage-trace) |
| 136 | openspec/config.yaml、specs、changes | 锁定原生流程、已采纳行为和可追踪历史 | [规格、验收与来源](#coverage-trace) |
| 137 | 后续 RHI/Vulkan.hpp、RHI/Vulkan、Platform/VulkanDeviceHost.cpp | 只在后端接入时落地，沿既有接口和寿命模型 | [D19 不适用](#vulkan-scope) |

## 代表判据与结果

<a id="coverage-build"></a>
### 构建与装配

**当前实跑 + 匹配复用**。Debug、Release 的正式 OpenGL、图执行库和 Runtime 重新构建，两个产品均以 12 次有界 poll 退出 0。两配置各核对 381 个包、107 个生成输入及未受影响的链接库。干净部署归 D17-T05。

[实际消费者](../../../../Runtime/CMakeLists.txt) · [project-baseline](../../../specs/project-baseline/spec.md) · [rhi-public-contract](../../../specs/rhi-public-contract/spec.md) · [归档验收](../2026-10-22-establish-d00-baseline/tasks.md)

<a id="coverage-core"></a>
### Core 合同

**匹配复用**。Arena 对齐 8 B、容量及高水位 32 B；取消的运行作业停止发布，旧代不能取消复用槽。编辑回放核对作业结果的真实消费。

[实际消费者](../../../../Engine/Core/Jobs.hpp) · [frame-slot-lifecycle](../../../specs/frame-slot-lifecycle/spec.md) · [cpu-asset-publication](../../../specs/cpu-asset-publication/spec.md) · [static-scene](../../../specs/static-scene/spec.md) · [归档验收](../2026-11-23-verify-execution-chain-and-idle-cost/tasks.md)

<a id="coverage-window"></a>
### 窗口、输入和呈现

**当前设备查询 + 匹配复用**。整改环境仍报告三个输出，缩放为 100%、150%、100%。初验实际跨 96/144 DPI 双向移动，2560×1600 屏幕参与，逻辑尺寸、像素尺寸及 revision 更新，最小化停绘、恢复后用同一 Device 和 WGL context 交换新色。

[实际消费者](../../../../Platform/DeviceHost.cpp) · [native-window-host](../../../specs/native-window-host/spec.md) · [window-input](../../../specs/window-input/spec.md) · [opengl-window-presentation](../../../specs/opengl-window-presentation/spec.md) · [归档验收](../2026-11-02-establish-window-input-runtime/tasks.md)

<a id="coverage-rhi"></a>
### 公共 RHI 与 Validation

**匹配复用**。独立 CMake 消费者分译九个公共头，在 Debug/Release 只链接公共目标并运行，检查实际 ABI 与外部定义，复算 15 个固定 NVRHI 来源摘要。公共合同及其链接输入与初验相符。

[实际消费者](../../../../RHI/CMakeLists.txt) · [rhi-public-contract](../../../specs/rhi-public-contract/spec.md) · [rhi-common-validation](../../../specs/rhi-common-validation/spec.md) · [归档验收](../2026-10-25-establish-rhi-public-contract/tasks.md)

<a id="coverage-shader"></a>
### Shader 构建、管线和换代

**当前实跑 + 匹配复用**。核对匹配的包和生成 ABI。坏的 DisplayColorGrading 候选请求 3 保留活动代 1 及原像素，修复后请求 5 发布活动代 2，票据 4679 按相同场景修订出新色。活动计划与驱动链接后接口按阶段字节身份关联。

[实际消费者](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [shader-build](../../../specs/shader-build/spec.md) · [shader-generation-reload](../../../specs/shader-generation-reload/spec.md) · [opengl-shader-pipelines](../../../specs/opengl-shader-pipelines/spec.md) · [归档验收](../2026-11-23-complete-shader-variant-hot-reload/tasks.md)

<a id="coverage-caps"></a>
### 设备、格式与限额

**当前实跑 + 匹配复用**。四种二维附件的纯附件分配、默认 SRV 和实际采样最低掩码分别为 `0x28`、`0xa8` 和 `0x1a8`。RGBA32_FLOAT cube 对应 `0x8`、`0x88` 和 `0x188`，有三种独立 mip 与边长配方。实测均为 `0x1e8`、单样本。AO 写后采样图缺 ShaderSample 时拒绝。合计输出 15 个活动存储块加 1 个颜色输出可链接，17/16 的两个对照在链接前拒绝。产品扩展角色与 Compute 有逐程序绑定回执。

[实际消费者](../../../../RHI/OpenGL/Formats.cpp) · [opengl-device-resources](../../../specs/opengl-device-resources/spec.md) · [opengl-shader-pipelines](../../../specs/opengl-shader-pipelines/spec.md) · [归档验收](../2026-10-29-establish-opengl-resource-conformance/tasks.md)
[正式格式消费者与最低条件](tasks.md#format-minimum-r2) · [逐程序准入](tasks.md#program-checks)

<a id="coverage-commands"></a>
### 即时命令、上传与转移

**当前实跑 + 匹配复用**。Compute 实发两次，跨 set 同编号、volatile 和 push 的 8 个回读值相符。独立纹素区分 sRGB 编码、RGBA8 4× resolve 与非法 3× 分配，R32_UINT 写/读行距 48/28 B。消费域和 Draw 参数见对应验证组。

[实际消费者](../../../../RHI/OpenGL/CommandList.cpp) · [opengl-immediate-compute](../../../specs/opengl-immediate-compute/spec.md) · [opengl-immediate-draw](../../../specs/opengl-immediate-draw/spec.md) · [opengl-immediate-transfer](../../../specs/opengl-immediate-transfer/spec.md) · [opengl-completion-queries](../../../specs/opengl-completion-queries/spec.md) · [opengl-resource-uploads](../../../specs/opengl-resource-uploads/spec.md) · [归档验收](../2026-11-22-complete-opengl-transfer-queries/tasks.md)

<a id="coverage-graph"></a>
### RenderGraph 版本、权限与池

**当前实跑 + 匹配复用**。只写正例按 0、3、4、2 执行，读出 v1 的 17×12 和 51、68，导出 v3 的 103×12，完成及解除引用后复用两个槽。读写负例在 Pass 4 拒绝，Dispatch、失败图输出和接受票据均为 0。空 Event 就绪时已有一次原生复制，完成信号计数为 0。正常退出才为已发流建立 fence，观察成功后删除同一 sync。Compute 写出的同一图像及 SSBO 先供采样和 Shader 读取，再供复制，两次消费各有实际屏障和独立数据对照。

[实际消费者](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) · [render-graph-contract](../../../specs/render-graph-contract/spec.md) · [render-graph-compilation](../../../specs/render-graph-compilation/spec.md) · [render-graph-execution](../../../specs/render-graph-execution/spec.md) · [render-graph-resource-pool](../../../specs/render-graph-resource-pool/spec.md) · [归档验收](../2026-11-23-complete-render-graph-resource-pooling/tasks.md)
[正例、拒绝例与实际退出完成](tasks.md#graph-prefix-r2) · [多域回放](tasks.md#a-correction-1)

<a id="coverage-draw"></a>
### 排序、实例与 indexed indirect

**当前实跑**。正式 Forward 对同一纹理和几何生成两批各一条命令，repeat 批包含按近、远顺序排列的两个材质行，中间深度的 clamp 实例另成一批。三处视口像素呈现各自采样和材质值。两个重叠的半透明面按远到近保留各自的单实例命令，同一 MDI 提交，交换深度后原生材质行顺序及像素主色随之互换。独立 RHI 回放验证字节 20 的 MDI、两条命令及 3 个实例，错位偏移被拒。 [当前排序和合批证据](tasks.md#renderer-batches-r2)

D08-T03 的 545 表面结果作为历史参考，原始产物无法核对，排序与合批生产者也已演进。 [实际生产者](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [执行消费者](../../../../Engine/Renderer/Paths/Forward.cpp) · [opengl-immediate-draw](../../../specs/opengl-immediate-draw/spec.md) · [static-forward-rendering](../../../specs/static-forward-rendering/spec.md) · [static-gpu-residency](../../../specs/static-gpu-residency/spec.md) · [D08 历史验收](../2026-11-20-complete-draw-batching/tasks.md#final-verification)

<a id="coverage-assets"></a>
### 静态 glTF、资产与材质

**当前实跑 + 匹配复用**。当前 Release 12 个固定样件在三条路径上产生 36 个已接受的模型角色。核对源、节点、Primitive、颜色和包身份；未知 required 拒绝及 optional 回退复用带字段诊断的结果。各扩展定量 BRDF 判据沿各工作包既有归档。

[实际消费者](../../../../Engine/Asset/GltfImport.cpp) · [static-gltf-import](../../../specs/static-gltf-import/spec.md) · [cpu-asset-publication](../../../specs/cpu-asset-publication/spec.md) · [static-gpu-residency](../../../specs/static-gpu-residency/spec.md) · [static-surface-evaluation](../../../specs/static-surface-evaluation/spec.md) · [归档验收](../2026-11-29-verify-opaque-material-combinations/tasks.md)

<a id="coverage-transparent"></a>
### 透明与物理折射

**匹配复用**。三路径接受核心/Unlit BLEND、薄壁和 RGB 色散体积，排序透明的 75 个 HDR 分量落在独立 alpha 预测 2 个 FP16 ULP 内；代表点的折射深度切换使红分量从 0.0864 变为 0.2744。

[实际消费者](../../../../Engine/Renderer/Paths/Forward.cpp) · [static-gltf-import](../../../specs/static-gltf-import/spec.md) · [static-forward-rendering](../../../specs/static-forward-rendering/spec.md) · [view-preparation](../../../specs/view-preparation/spec.md) · [归档验收](../2026-12-01-integrate-static-transparency/tasks.md)

<a id="coverage-scene"></a>
### Scene、变换与持久化

**匹配复用**。真实编辑及 Undo 后按持久文本重开，核对实体身份、变更、模型引用和已接受画面。受控替换/重导入区分旧异步结果和当前文档。

[实际消费者](../../../../Editor/Session/SceneDocuments.cpp) · [static-scene](../../../specs/static-scene/spec.md) · [editor-domain-edits](../../../specs/editor-domain-edits/spec.md) · [scene-document-persistence](../../../specs/scene-document-persistence/spec.md) · [归档验收](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

<a id="coverage-view"></a>
### 三路径、View 和时域历史

**匹配复用**。冻结场景中三路径 × None/FXAA/TAA 均实际接受，B 独立复跑的 24 份输出与 A 一致。成对 HDR/D32 记录前驱，固定样点通过且同相位 D32 相同。Deferred 4× 被拒，额外扫描留有 3 个超阈红分量。

[实际消费者](../../../../Engine/Renderer/View.cpp) · [view-preparation](../../../specs/view-preparation/spec.md) · [display-post-processing](../../../specs/display-post-processing/spec.md) · [deferred-opaque-rendering](../../../specs/deferred-opaque-rendering/spec.md) · [core-gbuffer](../../../specs/core-gbuffer/spec.md) · [归档验收](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification)

<a id="coverage-lighting"></a>
### 直接光、阴影与 IBL

**当前实跑 + 匹配复用**。三类阴影使用实际 11 层，Hard 与 PCF 的合格深度层和独立遮挡色对照可回查；只关 IBL 改变受光几何并保留天空。局部光、层配额和保守裁剪的独立边界沿既有验收。

[实际消费者](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp) · [punctual-lighting](../../../specs/punctual-lighting/spec.md) · [environment-lighting](../../../specs/environment-lighting/spec.md) · [shadow-planning](../../../specs/shadow-planning/spec.md) · [shadow-rendering](../../../specs/shadow-rendering/spec.md) · [froxel-light-preparation](../../../specs/froxel-light-preparation/spec.md) · [归档验收](../2026-11-25-verify-shadow-regressions-and-resource-pressure/tasks.md)

<a id="coverage-effects"></a>
### 屏幕、镜头和显示输出

**当前实跑 + 匹配复用**。接受 SAO、contact、SSR、DoF 和 Bloom。两次暗化对照各有 22,179/3,399 个超过 3 码的像素；SSR 4,459 个有置信度样点，351,257 个全零。正交退路和零 Bloom 对照通过，镜头/Fog/HDR 精细阈值复用既有回读。

[实际消费者](../../../../Engine/Renderer/Paths/Forward.cpp) · [display-post-processing](../../../specs/display-post-processing/spec.md) · [screen-space-ambient-occlusion](../../../specs/screen-space-ambient-occlusion/spec.md) · [screen-space-contact-shadows](../../../specs/screen-space-contact-shadows/spec.md) · [screen-space-reflections](../../../specs/screen-space-reflections/spec.md) · [screen-space-surface-inputs](../../../specs/screen-space-surface-inputs/spec.md) · [归档验收](../2026-12-03-verify-screen-space-effects-across-paths/tasks.md)

<a id="coverage-editor"></a>
### 编辑会话与可见输出

**当前轮廓实跑 + 匹配复用**。当前选择票据 9 与清除票据 15 的物理底色相同，窗口有 562 个手柄外橙色变化样点。编辑、撤销、路径切换及 MASK 孔洞、BLEND 和折射沿用 D16 验收，异步交付另看读回组。

[实际消费者](../../../../Editor/Session/EditorSession.cpp) · [editor-domain-edits](../../../specs/editor-domain-edits/spec.md) · [editor-session-input](../../../specs/editor-session-input/spec.md) · [editor-ui-rendering](../../../specs/editor-ui-rendering/spec.md) · [editor-viewport-output](../../../specs/editor-viewport-output/spec.md) · [editor-screenshot-capture](../../../specs/editor-screenshot-capture/spec.md) · [归档验收](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

<a id="coverage-readback"></a>
### Event/Timer、截图与拾取

**当前原生传输 + 匹配复用**。当前原生 Event/Timer 在真实提交后完成。已有编辑工作流票据 826 选中 receiver，1264×723 客户区按 5056 B 行距形成截图。更换文档使等待中的拾取和截图失效，票据 841 未把旧结果发布到新文档。截图运行入口和拾取独立签收可从下方定位。

[实际消费者](../../../../Runtime/PickReadbacks.cpp) · [opengl-completion-queries](../../../specs/opengl-completion-queries/spec.md) · [opengl-immediate-transfer](../../../specs/opengl-immediate-transfer/spec.md) · [editor-screenshot-capture](../../../specs/editor-screenshot-capture/spec.md) · [归档验收](../2026-12-10-complete-screenshots-and-async-readbacks/tasks.md#a-final-verify)
[截图出口](../../../../Runtime/ScreenshotReadbacks.cpp) · [编辑器有效与过期结果](tasks.md#editor-shutdown) · [异步拾取签收](../2026-12-09-complete-async-gpu-picking/tasks.md#a-final-verify)

<a id="coverage-stats"></a>
### 统计与诊断面板

**匹配复用**。诊断面板显示同一正常帧的计数和容量，满计时环期间拾取仍交付，迟到查询和停绘窗口各自有对照。完整性能分布归 D17-T02/T03。

[实际消费者](../../../../Runtime/FrameStatistics.cpp) · [editor-diagnostics](../../../specs/editor-diagnostics/spec.md) · [render-frame-statistics](../../../specs/render-frame-statistics/spec.md) · [归档验收](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md)

<a id="coverage-shutdown"></a>
### 帧退休、恢复与关闭

**当前启动 + 匹配复用**。整改后的两个正式配置正常有界关闭。复用图失败保留旧输出和已发前缀、退出等待首错后收拢、实际 WGL 不可用停止 GL 的证据。受控故障与自然 GPU reset 分开登记。

[实际消费者](../../../../Runtime/Main.cpp) · [runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md) · [frame-slot-lifecycle](../../../specs/frame-slot-lifecycle/spec.md) · [editor-frame-graph](../../../specs/editor-frame-graph/spec.md) · [归档验收](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

<a id="coverage-trace"></a>
### 规格、验收与来源

**A 已核对，待 B 复核**。核对 111 项、测试来源、候选输入及证据归属，构建和原生回执均可查到长期合同。后续持续运行、性能、交付包和 Vulkan 随各工作包验收。

[实际消费者](../../../config.yaml) · [project-baseline](../../../specs/project-baseline/spec.md) · [归档验收](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md)

<a id="vulkan-scope"></a>
### Vulkan

不适用。设备、WSI 和跨后端回放归 [D19](../../../../Docs/History/Initial.md#legacy-dev-d19)。
