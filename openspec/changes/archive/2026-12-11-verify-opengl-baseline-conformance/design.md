# Design

## Context

当前入口为 `v2.0@061cb7bdb2cb`。D16 阶段出口已有签收版编辑、保存重开、读回和关闭证据。已归档的最新原生结果使用 Windows x64、MSVC 19.44、SDK 10.0.26100.0、Intel RaptorLake-S Mobile 和 OpenGL 4.6 驱动 `32.0.101.6129`。提案选择这套环境作为首个回放目标，实施时以实际系统版本、驱动和 context 观察为准。其它环境逐组登记实跑结果。 [当前阶段](../../../../Docs/History/Initial.md#current-stage) · [D16 签收版](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

现有 Platform 装配 raw OpenGL Device 与 Validation。RHI 观察设备限制及分用途格式能力。Runtime 沿同一图执行、接受场景结果和交换窗口。资产发布、View 接受回执、窗口交换与 GPU 退休的状态各有 owner。D17-T01 从这些生产者和实际消费者取得证据。 [设备支持](../../../../RHI/OpenGL/Device.cpp) · [格式与用途](../../../../RHI/OpenGL/Formats.cpp) · [产品帧入口](../../../../Runtime/Frame.cpp)

## Goals / Non-Goals

**Goals**

- 让每项交付结论能回查到当前合同、当前候选与环境、独立判据以及与之相符的验证记录。
- 使审核者能检查原生能力、请求转为有效配置及 GPU 退休各自的事实。已确认的缺陷在责任层修正并验收到直接消费者。

**Non-Goals**

- 性能采样与阈值、长时压力、可迁移运行包和高级 profile 按 [工作包范围](proposal.md#impact) 接续。正式编辑器、资源根与模块依赖沿当前架构组织。

## Decisions

<a id="evidence-identity"></a>
### 1. 沿覆盖索引关联候选与证据

以覆盖索引 5.1–5.3 为入口，把共同判据的条目合并到一行，并引用现行主规格或稳定的架构小节。每行登记合同、模块/实际消费者、候选及环境、验证入口、预期、状态和结果定位。对支持结论区分已验证支持、已验证的明确限制或拒绝，以及仍待验证。对证据记录当前实跑、匹配复用、失败、未运行和不适用及理由。结论和覆盖表进入本 change 的 tasks 验收记录，原始日志、回放输入和读回产物留在 `build/d17-t01/`。 [覆盖索引](../../../../Docs/History/Initial.md#coverage) · [验证规范](../../../../.agents/skills/physara-verification/SKILL.md)

候选身份登记基准 commit、实际暂存和未暂存差异、相关新增文件，以及所用配置、工具链、生成 ABI、Shader 包、实际链接库和可执行程序。每个回放补充场景及传递资源、脚本或夹具、执行参数、系统版本、GPU 和驱动、实际 context 及与该项有关的窗口条件。用文件摘要或构建依赖核对实际读取和链接的输入。历史结论通过输入、环境和判据匹配才进入候选验收。固定源码、版本演进或环境变化时，复跑受影响的真实消费者。 [输入核验实例](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

逐包全量重跑会重复验证同一合同，在历史原始输入缺失时也无法还原当时环境。本机已能定位 D16-T07 的签收清单和回放入口，D02-T05、D08-T04、D11-T05 和 D15-T07 的部分原始产物已不在登记路径。可复用的输入先核对，缺证且仍适用的行为依据归档中的独立判据在工作包目录重建最小见证。因环境缺失未能运行的必需用例保持待验。 [D02 原生资源](../2026-10-29-establish-opengl-resource-conformance/tasks.md) · [D08 Compute](../2026-11-21-enable-opengl-compute-synchronization/tasks.md#final-verification) · [D11 阶段出口](../2026-11-27-establish-three-path-equivalence-and-previews/tasks.md#final-verification) · [D15 阶段出口](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification)

<a id="native-capabilities"></a>
### 2. 用原生操作限定能力行

在正式 `DeviceHost` 和同一设备建立中采集 OpenGL Core、真实 GPU/驱动和限额。公开格式查询的二维纹理 flags 与静态顶点映射有不同消费者。具体目标、格式、用途和样本集以分配、实际图形/存储/传输用途与原生条件的对应关系确认。绑定最小条件由已接受角色的活动 UBO、SSBO、texture/sampler pair、image 及实际 stage/combined 界限推导。矩阵同时记录已用条件和实测上限，纹理/附件的最小条件附所属 profile、用途、布局或尺寸。软件预算保留自己的单位与超限策略。 [公开格式查询](../../../../RHI/OpenGL/Device.cpp) · [Shader 限额](../../../../RHI/OpenGL/ShaderCaps.cpp) · [能力合同](../../../../Docs/Architecture/RHI.md#capabilities)

选用已存在的普通 2D 与 array/depth、RGBA16F 与整数颜色、storage load/store 和 staging/resolve 证据覆盖不同操作。每类实际变化检查一个合法消费和一个能暴露错报的限制或拒绝。对公共扩展查询核对 `ConstantBufferRanges`、专用 Compute/Copy 队列、可重放列表、bindless、RT/mesh/sparse 等代表边界，确认适用的输出哨兵及原生命令或资源状态。直接 Compute 使用 Graphics 即时列表，低层多样本存储与 resolve 的有效性按传输合同记录，产品能力以实际单样本输出为准。单用 GL 版本、扩展串或静态格式枚举会漏掉用途和实现限制。 [RHI 支持说明](../../../../RHI/README.md#gl) · [传输规格](../../../specs/opengl-immediate-transfer/spec.md)

<a id="coverage-replays"></a>
### 3. 以现有回放组成原生验收

下表定位首批回放来源和区分错误所需的观察。实际覆盖记录应追溯覆盖索引的全部适用条目，单次检查可为多个合同提供证据。

| 范围 | 验收见证与起点 |
| --- | --- |
| 构建、Core、RHI 公共合同和依赖 | 当前 Debug/Release 的普通目标和正式启动，RHI 头及独立 CPU 消费者、ABI/布局和映射核对，Core generation、arena 与异步取消沿实际消费者核查。保留独立 RHI 目标的 native 依赖边界和 NVRHI 参考来源。 [构建说明](../../../../Docs/Build.md) · [RHI 公共合同](../../../specs/rhi-public-contract/spec.md) · [D02 资源与通用回归](../2026-10-29-establish-opengl-resource-conformance/tasks.md#build-regression) |
| Platform、Shader、RHI 与图 | 将 D01 原生跨屏/DPI、D03 坐标和 sRGB、D08 Compute/传输与图池编组。核对角色反射与真实 link、Draw/Dispatch 实际采样、同版资源的多消费域读回、staging/查询、图版本与权限和实际完成后的复用。覆盖真正的呈现或失败回执。 [D01 跨屏](../2026-11-02-establish-window-input-runtime/tasks.md#cross-monitor-verification) · [D03 原生绘制](../2026-11-08-establish-opengl-native-draw-gate/tasks.md#final-verification) · [D08 传输](../2026-11-22-complete-opengl-transfer-queries/tasks.md#final-verification) · [D08 执行链](../2026-11-23-verify-execution-chain-and-idle-cost/tasks.md#a-final-results) |
| Asset、Scene 与 Renderer | 固定源和模型依赖、请求与版本、实际角色及颜色分别从 Asset、Scene、View 及图接受记录取得。采用已归档的 D12 不透明组合、D13 透明与透射体积、D14 屏幕效果及 D15 时间序列判据。用同一受支持场景完成三路径各三档 AA 的当前匹配确认，详细画质判据按相应规格复用。 [D12 组合](../2026-11-29-verify-opaque-material-combinations/tasks.md#final-verification) · [D13 透明](../2026-12-01-integrate-static-transparency/tasks.md#final-verification) · [D14 屏幕效果](../2026-12-03-verify-screen-space-effects-across-paths/tasks.md#final-verification) · [D15 时域及显示](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification) |
| Editor、Runtime 与关闭 | 以 D16 原生编辑工作流证明选中实体、可见预览、真实保存内容和重开，同时证明异步读回的结果与取消身份。用既有在途关闭、图失败及有效/失效 context 回放覆盖实际关停边界。 [D16 最终验证](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify) |

<a id="product-qualification"></a>
### 4. 由接受票据确认产品输出和退路

用现有 D15 场景和判据作为九组合的首选，冻结相机、曝光、可见灯、扩展材质、效果、渲染及显示矩形和 Shader 代。参考资产的许可和内容摘要已登记。正交 Forward 参考场景可作基础光照见证，有效的 SSR 和物理景深使用相应透视输入。每个组合核对实际正常颜色、有效路径与 AA，TAA 至少取建史及随后相容解析，比较时对齐相位。需要同栅格的透明后颜色与深度时取 `preTemporalHdr` 及 `composite.depth`。反射取透明前配对，显示验收使用 `ViewOutput` 或实际窗口颜色。仅查看设置枚举或启动退出码会漏掉降级与保留旧图。 [参考资产](../../../../Assets/README.md#forward-参考场景) · [视图规格](../../../specs/view-preparation/spec.md) · [读回出口](../../../../Docs/Build.md#run-options)

导入覆盖沿 D12、D13 有限组合及当前静态 glTF 规格登记。原生重放覆盖实际消费过的核心/Unlit、代表性活动扩展、BLEND 和折射角色，复用已匹配的逐扩展验收。为所选场景的 unsupported required 与可走核心退路的 optional 取对照，查 CPU 源报告及 GPU 接受角色，必要时用保存重开的接收值排除只在运行内临时生效的结果。屏幕效果、阴影、镜头和输出的适用投影及档位由各自规格约束。 [静态 glTF](../../../specs/static-gltf-import/spec.md) · [显示规格](../../../specs/display-post-processing/spec.md)

<a id="lifetime-proof"></a>
### 5. 从提交与关闭各自的回执观察寿命

沿 D16 使用已接受帧、执行前安全 UI、已发原生前缀的失败和在途退出的代表序列。观察同一工作是否取得接受票据、颜色和历史是否实际发布、何时真实完成及何时删除。有效 context 上的完成故障应收拢未证明完成的工作并保留主因，确认不可用的 context 应走已有失效退出。测试受控故障时记下控制点，实际 context 结果独立登记。普通帧槽和缓存复用以 RHI 完成状态与外部持有为依据。截图或拾取是否可用只证明对应请求，不作为整笔工作的完成依据。 [票据和历史](../../../../Docs/Architecture/Lifetime.md#history-commit) · [退出协议](../../../../Docs/Architecture/Lifetime.md#shutdown)

## Risks / Trade-offs

- **候选切换后仍读到旧包或参考资产**。核对实际加载、链接和读取的输入，对受影响组重新发布证据。
- **高能力设备掩盖拒绝缺陷**。复用可控缺能力、跨上下文或紧邻上限的判据，保留真实设备观察与受控条件。
- **通过状态来自旧色、UI-only 或仅 CPU 发布**。按实际生产角色、正常接受票据及相应颜色、文件或退休结果核对。
- **平台设备或历史夹具不足**。在 tasks 记录限制和未测行。已支持范围必须具备真实且可查的验收证据，关键失败维持阻塞状态。
