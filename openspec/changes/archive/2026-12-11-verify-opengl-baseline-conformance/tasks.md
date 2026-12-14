# Tasks

## 1. A 固定候选、环境和覆盖范围

- [x] 1.1 按 D16 签收记录核对当前候选的源码、工作树、构建配置、工具链、生成接口、实际 Shader 包、链接库、程序和回放输入。在首个实际原生运行中登记系统版本、GPU、驱动、GL/GLSL、context 与有关的窗口条件。以实际加载和链接的身份可回查为验收，发现旧产物时只重建受影响的构建输入。 [证据身份](design.md#evidence-identity)
- [x] 1.2 将覆盖索引 5.1–5.3 的适用架构、profile 和模块项对应到主规格、当前消费者及既有原生或 CPU 检查。按候选、配置和判据核对待复用证据，明确旧产物、缺失或未跑的行及其原因。为每个必需缺口定位一条最小回放及区分错误的预期，保留已证明合同的匹配记录。 [覆盖索引](../../../../Docs/History/Initial.md#coverage) · [版本化覆盖表](coverage.md) · [回放分组](design.md#coverage-replays)

## 2. A 核对模块依赖、公共接口和原生入口

- [x] 2.1 验证当前 Debug/Release 正式构建及有界启动。核对独立 C++20 RHI 消费者、公共头独立可用、可见布局和 NVRHI 固定映射，以及正式 target 的实际 include/link 依赖。沿真实消费者覆盖 Core generation、arena 和作业取消。以公共消费者不带原生依赖、生产构建输入闭合及匹配证据为验收。 [公共合同](../../../specs/rhi-public-contract/spec.md) · [构建入口](../../../../Docs/Build.md#developer-build)
- [x] 2.2 从现有 Host 和 Runtime 入口验证窗口/context、输入/平台适配和真实呈现，核对 DPI 单位、零尺寸停绘及恢复。读回真实颜色样点和交换回执以识别空窗或旧色。跨屏检查使用已登记的实际环境或匹配回放，无法取得所需环境时保留具体待验项。 [窗口输入证据](../2026-11-02-establish-window-input-runtime/tasks.md#cross-monitor-verification) · [窗口呈现](../../../specs/opengl-window-presentation/spec.md)
- [x] 2.3 核对候选构建使用的 Shader 角色目录、生成 ABI、活动绑定以及代表角色真实 link。沿既有 SourceReload 检查一次不兼容候选保留活动代、一次兼容候选在正常消费中生效。用旧代与新代的真实接受票据和输出区分仅磁盘包更新的结果。 [Shader 构建](../../../specs/shader-build/spec.md) · [Shader 代与准入](../../../specs/shader-generation-reload/spec.md)

## 3. A 完成 OpenGL 原生能力和图执行验收<a id="native-conformance"></a>

- [x] 3.1 从正式 Device 初始化路径记录实际能力，核对 RGBA16F、D32、整数及 sRGB 等基线格式、用途、目标与样本集合。按适用角色记录尺寸、附件及 Shader stage/combined UBO、SSBO、texture/sampler 与 image 的最低条件和实测值。用实际创建、绑定或消费结果交叉核对查询，选一个能证明对应约束的拒绝对照，保留明确的限制原因。 [设备资源规格](../../../specs/opengl-device-resources/spec.md) · [原生限额](design.md#native-capabilities)
- [x] 3.2 用现有 **Release 原生**回放核对即时 Draw、直接 Compute、Transfer/Staging、Event/Timer、volatile/push、同 slot 多 set 和分离 texture/sampler lowering。校对实际像素、数据、方向/样本及查询/完成状态。用各项合同中适用的对照确认非 Graphics 队列、deferred replay、bindless、RT/mesh/sparse 与不支持的访问，保存输出哨兵、诊断或原生状态证据。存储/resolve 与多样本绘制能力分别按实际结果记录。 [RHI 入口与范围](../../../../RHI/README.md#gl) · [真实 Draw](../2026-11-08-establish-opengl-native-draw-gate/tasks.md#final-verification) · [Compute 同步](../../../specs/opengl-immediate-compute/spec.md) · [完成查询](../../../specs/opengl-completion-queries/spec.md)
- [x] 3.3 核对 RenderGraph 图版本、读写权限、RAW/WAR/WAW、活性裁剪、首次使用及池准入、完成驱动复用。复用 CPU 编图检查，并以真实写入、多个消费域的读回和池/引用回执确认执行与退休。发现当前缺口时只补能区分权限、数据或寿命失败的代表用例。 [图编译](../../../specs/render-graph-compilation/spec.md) · [图执行](../../../specs/render-graph-execution/spec.md) · [图池](../../../specs/render-graph-resource-pool/spec.md)

## 4. A 核对资产和全部基线渲染 profile

- [x] 4.1 按目标 glTF 索引登记核心与各目标扩展、组合限制和静态场景边界。在代表性的 glTF/GLB 标样中核对固定源、Node/Primitive/材质角色与实际 GPU 接受，覆盖 OPAQUE/MASK、核心或 Unlit BLEND 和受支持折射组合。核对 unsupported required 拒绝及合法 optional 回退的定位和结果。逐扩展覆盖沿匹配原生证据登记，缺证时补最小见证。 [目标 glTF 索引](../../../../Docs/History/Initial.md#profile-map) · [导入规格](../../../specs/static-gltf-import/spec.md) · [产品端判据](design.md#product-qualification)
- [x] 4.2 对冻结场景确认 Forward、Forward+、Deferred 各自 None、FXAA 和 1:1 HDR TAA 的九项单样本组合。每项登记请求、实际生效配置、渲染/显示栅格与正常接受票据和颜色见证，TAA 核对建史、相容前驱及相位。单列当前配置下的 Deferred+MSAA 和适用性对照。九项的当前候选回执齐全并满足既有颜色及深度判据后结束该组。 [路径和 AA](../../../specs/view-preparation/spec.md#requirement-resolve-the-supported-configuration-for-each-opaque-strategy) · [D15 验收](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification)
- [x] 4.3 用同配置、同角色的现有标样核对灯/IBL、三类阴影和 Hard/PCF、SAO/contact/SSR、透明/雾、DoF/Bloom、固定 SDR 显示及有效退路。采用具有实际消费者的配对读回和各归档的独立阈值，能区分启用、无适用读者和受限退路。匹配证据足够时结束该项。 [既有回放和判据](design.md#coverage-replays) · [显示链](../../../specs/display-post-processing/spec.md)

## 5. A 验收编辑、异步结果和关闭寿命

- [x] 5.1 重放 D16 的代表性打开、编辑、撤销、重导入、另存重开和编辑器输出。用文档字段、正常接受的视口、实际选中实体、截图源身份和只读诊断核对实际消费。覆盖一项过期异步结果，并与同序列中的有效结果比对。可直接核对的其它 D16 证据按各自候选身份复用。 [编辑关闭归档](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify) · [截图合同](../../../specs/editor-screenshot-capture/spec.md)
- [x] 5.2 核对图失败后的安全 UI、已发前缀、在途关闭和 context 不可用的代表场景。将实际取得、接受票据、历史、停止接单、作业退出、真实完成或受控收拢及删除顺序对应到同一次回放。证明未完成工作受保护，失效 context 停止后续 GL，控制点与实际原生观察各自可查。已有匹配对照覆盖后结束。 [寿命回放](design.md#lifetime-proof) · [帧槽](../../../specs/frame-slot-lifecycle/spec.md) · [关闭协议](../../../specs/runtime-lifecycle/spec.md)

## 6. A 集成验收与交审

- [x] 6.1 在本 tasks 和覆盖表记录完整支持矩阵、原生回放命令、结果及限制，检查所有声明支持的行都能追到当前或等效证据，核对运行说明和能力描述的一致性。发现影响交付的合同偏差，在对应 owner 最小修正并复跑直接消费者，证据缺口或关键缺陷仍未解决时保留该项待验。以规格场景和覆盖索引均可核对为验收。 [验收规格](specs/project-baseline/spec.md) · [版本化覆盖表](coverage.md)
- [x] 6.2 在当前问题单登记待审源码及实际构建/夹具身份、覆盖矩阵、实跑和复用入口、边界与未测项。依据实际跨模块风险推荐 B 的 X/Y/Z 档，写清原生限额、版本闭包或提交退休等具体审查对象。完成可重放的 A 本地交接后等待维护者调度 B。 [当前问题单](review-signed.md) · [审查档位](../../../../Docs/Iteration/AgentModels.md#review-tier)

## 7. 独立审查、整改与签收

- [x] 7.1 B 独立检查支持结论及真实证据、受影响生产路径和失败/退出边界，重放能区分关键风险的见证。用稳定 CR 编号登记结果并完善本轮涉及的完整第一方文件注释，记录实际配置与代码、注释覆盖。以当前问题单能定位缺陷、判据和相关验收范围为完成条件。 [独立审查闭环](../../../../AGENTS.md#review-loop)
- [x] 7.2 A 按问题单修正正式项并重验触发用例和受影响消费者，记录变更身份、各项结果与限制。CR 为空时记录 B 首轮结论与本阶段适用情况。A 核对完自身项后交 B 复核。 [当前问题单](review-signed.md) · [A 第一轮整改](#a-correction-1) · [A 第二轮整改](#a-correction-2)
- [x] 7.3 B 对照最终源码、产物和回放输入逐项复核。确认所有正式 CR 关闭或有据撤回，复核注释覆盖和当前证据限制，签收对应版本。 [独立审查闭环](../../../../AGENTS.md#review-loop) · [B 签收记录](#b-recheck-2)

### B 首审记录 · 2026-12-11

首审未通过，待 A 整改。候选 `v2.0@061cb7bdb2cb` 的 CR-001 在 Release 实测合计输出资源上限为 16 时仍发布了 16 个活动 SSBO 加 1 个片元输出的图形管线。CR-002 至 CR-006 分别涉及 Shader 写入的多域同步见证、逐管线限额、产品格式覆盖、图权限拒绝回执及覆盖表留存。7 个第一方实现文件仅补充注释。A 建议 X 档，B 实际档位、模型和推理级别待维护者确认。 [本轮问题单](review-signed.md#review-findings) · [注释覆盖](review-signed.md#review-annotations)

B 在 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core `32.0.101.6129` 独立重放 9 项，九组合 24 份读回与 A 相同。另运行管线合计限额和图权限两个定向对照。未将 A 的其它回执外推到此系统版本。 [首审证据及限制](review-signed.md#b-first-evidence) · [B 输入记录](../../../../build/d17-t01/b-first-review/intake.json)

<a id="a-correction-1"></a>
### A 第一轮整改与自检 · 2026-12-11

从 `v2.0@061cb7bdb2cb` 和 B 的 7 份注释版实施文件接手。行为修正落在 `ShaderCaps.cpp` 和 `BindingPlan.cpp`。在隔离目录用 VS 2022 17.14、MSVC 19.44.35228、SDK 10.0.26100.0 构建 Debug 与 Release 的正式 OpenGL、RenderGraph 目标及 Runtime，各配置复用逐文件匹配的未受影响库、381 个 Shader 包和 107 个生成输入。首次顶层构建停在 CMake 检查，转用同一生成器的正式目标依序构建。Debug RenderGraph 初次报告 MSVC `C1001`，原参数重试成功。两配置正式程序均以 `--hidden --poll-limit=12 --screen-timing` 退出 0。 [整改输入与 15 份通过回执](../../../../build/d17-t01/a-correction/correction-intake.json) · [Debug 启动](../../../../build/d17-t01/a-correction/product-Debug-c9b1906a.json) · [Release 启动](../../../../build/d17-t01/a-correction/product-Release-72ec9c7b.json) · [Debug 编译初次回执](../../../../build/d17-t01/a-correction/leaf-PhysaraRenderGraph-Debug.log) · [重试](../../../../build/d17-t01/a-correction/leaf-PhysaraRenderGraph-Debug-retry.log)

Release 复验在 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core / GLSL 4.60、驱动 `32.0.101.6129` 上运行。再次观察到 100%、150%、100% 三个输出，实际 2560×1600 跨屏交换沿用初验回执。九组合、编辑关闭及其余匹配复用按覆盖表所载的原候选和环境引用。 [整改设备](../../../../build/d17-t01/a-correction/device-limits-bc59418f.log) · [混合 DPI 实际跨屏](../../../../build/d17-t01/mixed-dpi-d6df990eba.log) · [逐组范围](coverage.md)

| 审查项 | A 复验判据和结果 |
|---|---|
| CR-001 · 图形程序准入 | 合计上限由图形所需入口独立查询，按活动 SSBO 的逐阶段合计、活动 image 和片元颜色输出求和。复用 B 的相同布局和 15/16 块输入，15+1 成功链接且发布，16+1 返回 `required=17 available=16`，图形预检和工厂的链接调用数均为 0。跨阶段共享块对照占 15 个物理槽，活动贡献为 VS 1 + FS 15，加颜色输出后同样被拒。暂置 Dispatch 入口为空时仍查询到 16。实际 SourceReload 请求 3 保留活动代 1 和原像素，兼容请求 5 以票据 4679 发布活动代 2 并产生新色。 [原生限额回执](../../../../build/d17-t01/a-correction/output-limit-a98fdfe5.json) · [换代回执](../../../../build/d17-t01/a-correction/shader-reload-8c3bc5d4.json) · [OpenGL 4.6 §8.26](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=320) |
| CR-002 · 同一 Shader 写入多域 | 一次 Compute Dispatch 写出 4×3 R32_UINT 图像和 12 个结构化字。片元 Shader 同次读取原图像和 SSBO，随后传输复制同一图像和缓冲区。Draw 前记录 `0x2008`（纹理取样和 Shader Storage），源图像/Buffer 各自首次复制前记录 `0x100` / `0x200`。两次消费间无改写、设备等待或中途提交。提交后 Event 完成再 Map，采样、Shader 读、图像复制、Buffer 复制各 12 个值符合独立公式。 [屏障与读回](../../../../build/d17-t01/a-correction/shader-multiple-consumers-9f52a612.json) · [原生轨迹](../../../../build/d17-t01/a-correction/shader-multiple-consumers-9f52a612.log) |
| CR-003 · 逐管线准入证据 | 材质与效果分别有 34/42 次原生链接，按相同阶段 SHA-256 与观测值归并为 22/34 个配方，保留原峰值及各角色的 CPU 计划、链接后接口、逐阶段与合计计数、唯一槽数和索引上界、最大块字节及实测上限。36 条 MODEL_GPU 均能从包摘要匹配到已链接配方。Compute 的 volatile/push、同 slot 多 set 回放重验得到 8 个期望值，另记录 image 写入配方。 [逐配方矩阵](../../../../build/d17-t01/a-correction/binding-plans.json) · [材质](../../../../build/d17-t01/a-correction/material-binding-plan-7c56d139.json) · [场景效果](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.json) · [Compute](../../../../build/d17-t01/a-correction/compute-binding-plan-4c8160c0.json) · [含 image 的 Compute](../../../../build/d17-t01/a-correction/visibility-binding-plan-f923b5f4.json) |
| CR-004 · 正式图格式 | 底表复验记录基线格式和各目标支持。按具体所需组合核对下表，4 种单样本二维颜色格式均通过真实 FBO，独立 cube 分配核对起始与末级大小。正常回放接受 SAO、接触阴影、DoF 及 IBL，选择回放的票据 9 和 15 保持相同物理底色，窗口轮廓有 562 个手柄外橙色变化样点。 [能力与消费者矩阵](../../../../build/d17-t01/a-correction/product-format-coverage.json) · [原生查询](../../../../build/d17-t01/a-correction/native-product-formats-29663436.json) · [选择覆盖](../../../../build/d17-t01/a-correction/selection-mask-c64e3aa5.json) |
| CR-005 · 图权限相反对照 | 使用同一 Release 探针、同一图权限和布局，分别运行下列两个具名场景。拒绝例在编号 4 的 Pass 报告 `D17 graph storage`，无原生 Dispatch、无图输出、无接受票据。成功例保留旧版/新版读回、裁剪、预算和池复用判据。首轮负例的 Event 就绪只对应零提交快照，已发前缀的完成时点见第二轮复验。 [首轮场景回执](../../../../build/d17-t01/a-correction/coverage.json) · [关闭时序](#a-correction-2) |
| CR-006 · 持久覆盖 | 从索引核对 111 个唯一条目，109 项适用，2 项 Vulkan 归 D19。以版本化文档反查 Draw、读回和公共 RHI。RHI 的 MDI 对照从字节 20 读取两条命令，3 个实例及 3 个空白对照像素正确，拒绝错位偏移。正式渲染器另见第二轮排序合批回放。11.3 关联 D16 有效拾取、截图、过期结果及原生查询。公共 RHI 标为匹配复用，保留独立分译和链接证据。 [覆盖表](coverage.md) · [间接绘制回执](../../../../build/d17-t01/a-correction/indirect-instances-300ef28c.json) · [有效和过期编辑读回](../../../../build/d17-t01/current-editor-workflow-b80b09110a.log) |

两个权限场景从仓库根目录调用 `build/d17-t01/a-correction/product/bin/Release/GraphPermission.exe`，参数和结果分别登记如下。旧拒绝回执保留在初验段。

| 场景 | 参数 | 实测验收 |
|---|---|---|
| `graph-write-allowed` | `allowed build/d17-t01/GraphRead.spv`，输入 SHA-256 前缀 `425fda0a` | 计划顺序 `0,3,4,2`，首轮 1 次 Dispatch、2 个导出。两对象按完成和引用放行后复用。 [独立回执](../../../../build/d17-t01/a-correction/graph-write-allowed-33f42cfc.json) |
| `graph-readwrite-denied` | `denied build/d17-t01/b-first-review/GraphReadWrite.spv`，输入 SHA-256 前缀 `9af52217` | Shader 要求读写，图只授权写。预期拒绝断言通过，0 次 Dispatch、0 个导出、接受票据 0。 [独立回执](../../../../build/d17-t01/a-correction/graph-readwrite-denied-44782381.json) |

### 逐程序与格式的代表反查<a id="program-checks"></a>

材质 `coat-sheen.glb` 在 Forward 的票据 891 实际消费包 `143cbb3ccdcaf8d6f5e2b60e7be1fde853659b6daefd8b5d4537f2453aa052b7`，对应阶段摘要前缀 VS `6ec935b0`、FS `87f3d29b`。Compute 样例 `Storage.spv` 的 CS 摘要前缀为 `15e9a6f6`，实发 2 次 Dispatch。表中计数依次为 VS/FS/CS/合计，槽列为各类独立物理槽数，块列取该程序中最大字节数。 [实际材质回执](../../../../build/d17-t01/a-correction/material-binding-plan-7c56d139.log) · [实际 Compute 回执](../../../../build/d17-t01/a-correction/compute-binding-plan-4c8160c0.log) · [设备实限](../../../../build/d17-t01/a-correction/device-limits-bc59418f.log)

| 程序和观察点 | UBO 计数 / 槽 / 最大块 | SSBO 计数 / 槽 / 最大块 | 采样对合计 / 槽 | image + 片元输出 | 合计输出 / 实限 |
|---|---|---|---|---|---|
| Forward 清漆/sheen，预检计划 | 1/2/0/3 · 2 · 228 B | 3/2/0/5 · 4 · 1,048,576 B | 15 · 15 | 0 + 1 | 6 / 16 |
| Forward 清漆/sheen，链接后接口 | 1/2/0/3 · 2 · 240 B | 3/2/0/5 · 4 · 1,048,576 B | 15 · 15 | 0 + 1 | 6 / 16 |
| Storage，预检计划与链接后各自观测 | 0/0/2/2 · 2 · 16 B | 0/0/2/2 · 2 · 8 B | 0 · 0 | 0 + 0 | 2 / 16 |

设备 UBO 的阶段上限为 14/14/14、合计 70、槽 84、块 65,536 B。SSBO 为 16/16/16、合计 80、槽 16、块 1,073,741,824 B。采样对各阶段 32、合计和索引上界 192，image 在 CS 的上限为 8、合计 40、槽 8。计划取 canonical IR，链接后数据由驱动的 Program Interface 查询读取。

以下为首轮单样本格式回放。二维资源实测 641×359 FBO，Texture2D 与附件边长上限均为 16,384。cube 查询以独立目标返回边长上限 16,384，实配三种面及 mip 组合。两类目标实测能力掩码均为 `0x1e8`，样本掩码 `0x2` 对应样本数 1。分配、默认 Shader 视图与实际采样分别所需的条件见第二轮复验。 [格式查询与原始值](../../../../build/d17-t01/a-correction/native-product-formats-29663436.log) · [最低条件](#format-minimum-r2)

| 正式格式 / 目标 | 使用和尺寸合同 | 已接受消费者 |
|---|---|---|
| `R16_FLOAT` / Texture2D | 颜色写入后供着色器读取，尺寸由 SAO 工作格与滤波输出决定 | 普通 SAO，22,179 个暗化样点。 [屏幕输入](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [效果回执](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.log) |
| `R8_UNORM` / Texture2D | 接触用有效渲染区，选择用输出画布并清除。两者均颜色写入及着色器读取 | 普通接触阴影，3,399 个暗化样点。选择覆盖与清除有窗口对照。 [接触输入](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) · [选择生产](../../../../Engine/Renderer/Paths/Forward.cpp) · [选择回执](../../../../build/d17-t01/a-correction/selection-mask-c64e3aa5.log) |
| `RG32_FLOAT` / Texture2D | CoC、tile 范围及 gather 深度行，按有效渲染区、tile 或半分辨率写入并 ShaderLoad | Physical DoF 接受并改变实际显示。 [景深阶段](../../../../Engine/Renderer/PostProcess/DepthOfField.hpp) · [效果回执](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.log) |
| `RGBA32_FLOAT` / Texture2D | DoF 层参数按半分辨率写入并 ShaderLoad | 同次 Physical DoF 的层和后继合成。 [景深阶段](../../../../Engine/Renderer/PostProcess/DepthOfField.hpp) · [效果回执](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.log) |
| `RGBA32_FLOAT` / TextureCube | 6 面逐级上传和 ShaderSample。天空 256²×1 mip、GGX 256²×5 mip、Charlie 64²×5 mip | 单关 IBL 的普通受光输出与保留的天空对照，清漆/sheen 有实际扩展角色。 [环境上传](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp) · [效果回执](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.log) · [材质回执](../../../../build/d17-t01/a-correction/material-binding-plan-7c56d139.log) |

A 完成六项整改及自检，交独立复核。建议沿用 X 档，优先比较图形计划的共享/逐阶段计数和原生调用边界，再按回执追查程序及图权限。当前原生资格限所记录的单台 Intel OpenGL 系统。其它驱动、自然 GPU reset、Vulkan 及后续 D17 验收各有独立范围。 [A 交接](review-signed.md#review-acceptance)

### B 第一轮复核 · 2026-12-11

在 `061cb7b` 上核对 A 第一轮整改的源码、构建输入和 15 份回执。在同一 Intel OpenGL 4.6 环境独立执行 13 次原生回放和一组 CPU 编图对照。CR-001 至 CR-003 通过，图形限额的原反例已在链接前拒绝，四路写后读取及逐程序绑定证据成立。九组合 24 份读回与首审一致，扩展扫描仍有相同的 3 个超阈分量。重读两份整改源码，在 `BindingPlan.cpp` 补充活动颜色输出与阶段计数说明，注释可读性通过。

**暂不签收，7.3 待办。** CR-004 的最低能力未覆盖实际采样与默认视图创建。CR-005 须区分零票据 Event 就绪与关闭时收拢已发前缀。CR-006 的间接命令回放未经过当前排序和合批，旧版本结果缺少匹配依据。三项沿用原编号交 A 继续整改。 [问题单与复核范围](review-signed.md#b-recheck-1) · [复核清单](../../../../build/d17-t01/b-recheck-1/intake.json)

<a id="a-correction-2"></a>
### A 第二轮整改与自检 · 2026-12-11

核对 `v2.0@061cb7bdb2cb` 上 B 复核后的七份生产源码、首轮整改清单、B 的夹具与回执。第二轮交付为验收探针和记录，原生探针链接逐文件匹配的首轮 Release 库与 Runtime 对象。排序合批场景使用同一候选的 381 个 Shader 包，Renderer、Shader 源与 D16 候选构建输入对应，实际运行覆盖 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。4 份原生回执退出 0，并复跑 B 的 CPU 编图探针。两个正式配置的启动和其余已通过项引用各自匹配的回执。 [第二轮输入与回执](../../../../build/d17-t01/a-correction-2/correction-intake.json) · [B 复核后输入](../../../../build/d17-t01/a-correction-2/b-intake.json)

<a id="format-minimum-r2"></a>
#### CR-004 · 资源分配、默认视图与采样

以下掩码为累计所需条件。默认 SRV 分配由 `CreateTexture` 检查 `ShaderLoad`，非整数图读和采样绑定另检查 `ShaderSample`。使用 B 的原 CPU 探针复跑同一写后采样图，R16_FLOAT `0xa8` 在 AO filter 被拒，`0x1a8` 与实测 `0x1e8` 均通过。 [纹理工厂](../../../../RHI/OpenGL/Texture.cpp) · [编图能力](../../../../Engine/Renderer/RenderGraph/GraphCompiler.hpp) · [采样绑定](../../../../RHI/OpenGL/Bindings.cpp) · [CPU 对照](../../../../build/d17-t01/a-correction-2/format-minimum-cpu.log)

| 实际用途 | 分配 | 带默认 SRV 创建 | 产品全路径 | 原生复验 |
|---|---|---|---|---|
| R16_FLOAT、R8_UNORM、RG32_FLOAT、RGBA32_FLOAT Texture2D 单样本颜色附件 | `0x28` Texture、RenderTarget | `0xa8` 加 ShaderLoad | `0x1a8` 加 ShaderSample | 实测 `0x1e8`，四种 641×359 附件均完成分配及真实 FBO 配置，纹理和附件边长上限 16,384。SAO、接触、选择及 DoF 沿用首轮已接受回放。 |
| RGBA32_FLOAT TextureCube 单样本环境资源 | `0x8` Texture | `0x88` 加 ShaderLoad | `0x188` 加 ShaderSample，另需逐面、逐 mip 的 CopyDestination 上传 | 实测 `0x1e8`，边长上限 16,384。实际创建六面 256²×1 mip、256²×5 mip、64²×5 mip，天空、GGX、Charlie 的采样沿用已接受环境及扩展材质回放。 |

矩阵按格式、目标及具体使用场景核对位掩码和样本，二维、cube 的已接受读者分别登记。 [最低条件探针](../../../../build/d17-t01/a-correction-2/format-minimum-13c567db.log) · [当前格式矩阵](../../../../build/d17-t01/a-correction-2/product-format-coverage.json)

<a id="graph-prefix-r2"></a>
#### CR-005 · 图权限与退出完成

同一 Release 探针及图权限分别使用原只写和读写反例 SPIR-V。正例保持 `0,3,4,2`、2 个导出、旧版/新版读回和 2 个对象复用。负例仍在 Pass 4 报 `D17 graph storage`，原生 Dispatch、图输出和接受票据均为 0。此时已有一次 `glGetTextureSubImage`，票据 0 的 Event 就绪，fence、等待与完成信号计数均为 0。释放探针的图对象后源纹理仍由设备持有。正常关闭对原生流创建 1 个 fence，实际一次成功等待后删除同一 sync，`glFinish` 调用为 0。 [只写正例](../../../../build/d17-t01/a-correction-2/graph-write-allowed-d59fc1f3.json) · [读写拒绝例](../../../../build/d17-t01/a-correction-2/graph-readwrite-prefix-dba06a07.json) · [退出原生时序](../../../../build/d17-t01/a-correction-2/graph-readwrite-prefix-dba06a07.log)

<a id="renderer-batches-r2"></a>
#### CR-006 · 当前渲染器排序与合批

用一张白/蓝采样图和同一来源的静态四边形，在正式 Forward 入口录制。按远 repeat、clamp、近 repeat 的顺序实例化，clamp 深度位于两个 repeat 之间。正常接受票据 4 的实际图形调用共享纹理、程序、索引区间和参数 Buffer。repeat 批的一条间接记录依次访问近、远两个不同材质数值行，clamp 在字节 20 单独发出一条记录。以已完成帧的原生参数、绑定实例行及对象变换确认顺序，视口三个像素依次显示远处红、clamp 蓝、近处绿。 [排序和批次生产](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [图执行与间接消费](../../../../Engine/Renderer/Paths/Forward.cpp) · [正式渲染原生轨迹](../../../../build/d17-t01/a-correction-2/renderer-batching-a857fb0a.log)

同一场景另用两层半透明 Unlit 表面，在前层先插入的条件下实际提交一笔 MDI，保留从远到近的两条单实例命令。交换两层深度后，票据 23、26 的实际材质行执行顺序互换，重叠像素由 RGB `161,0,114` 变为 `105,0,164`。当前覆盖表用该回放支持排序与合批，RHI 字节偏移对照单独保留。D08 的 545 表面结果列为历史参考，原始回执缺失且 `SortDraws`、`SameBatch` 与 `BuildBatches` 已演进。 [覆盖表](coverage.md#coverage-draw) · [场景回执](../../../../build/d17-t01/a-correction-2/renderer-batching-a857fb0a.json) · [历史参考](../2026-11-20-complete-draw-batching/tasks.md#final-verification)

从仓库根目录可按四份回执的 `command` 重放。开发探针由 [Compile.cmd](../../../../build/d17-t01/a-correction-2/Compile.cmd) 以对应源码文件名编译，排序场景的生成与 Shader 包核对见 [PrepareDraw.py](../../../../build/d17-t01/a-correction-2/PrepareDraw.py)。格式、权限和 Draw 各用当前回执，另外两组反查验证了读回与公共 RHI 的匹配复用。111 行及覆盖表链接通过检查，CR-004 至 CR-006 完成 A 自检，待 B 再复核。建议沿用 X 档。 [逐项交接](review-signed.md#a-correction-2) · [逐场景矩阵](../../../../build/d17-t01/a-correction-2/coverage.json)

<a id="b-recheck-2"></a>
### B 第二轮复核与签收 · 2026-12-11

**B 签收，CR-001 至 CR-006 全部关闭。** 版本为 `v2.0@061cb7bdb2cbc80d80210fc62353ed237ec5075c` 加 [B 签收清单](../../../../build/d17-t01/b-recheck-2/intake.json) 中的 7 份工作树源码。清单 SHA-256 为 `13dbca3e4379cb86a6cf1f0ff2573e33959b5cb699f51689062a13817d574304`。与第一轮 B 复核后的源码逐文件一致。核对 Debug 和 Release 产物、链接输入及两轮回执，CR-001 至 CR-003 的图形资源上限、多域同步与逐程序绑定结论继续有效。7 份实现文件的职责、接口、失败状态和流程说明已复核，代码正确性及注释可读性均通过。 [问题单](review-signed.md#b-recheck-2) · [注释覆盖](review-signed.md#review-annotations)

在 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core `32.0.101.6129` 独立运行 4 次 Release 原生检查和一组 CPU 编图对照。使用独立的用户目录及 Draw 输入副本。 [命令、程序与日志摘要](../../../../build/d17-t01/b-recheck-2/runs.json)

| 问题 | B 第二轮复核结果 |
|---|---|
| CR-004 | [四种二维附件和三种 cube 配方](../../../../build/d17-t01/b-recheck-2/format-minimum.log)与矩阵一致，实际采样分别要求 `0x1a8` 和 `0x188`，实测 `0x1e8`。[AO 编图](../../../../build/d17-t01/b-recheck-2/format-minimum-cpu.log)仅缺 ShaderSample 时在消费端被拒。 |
| CR-005 | [正例](../../../../build/d17-t01/b-recheck-2/graph-write-allowed.log)保留两个导出及两个复用对象。[拒绝例](../../../../build/d17-t01/b-recheck-2/graph-readwrite-prefix.log)无 Dispatch、输出及接受票据，空 Event 就绪时已有一次复制且无完成信号。正常关闭才为前缀创建 fence，成功等待后删除同一 sync。 |
| CR-006 | [当前 Forward 回放](../../../../build/d17-t01/b-recheck-2/renderer-batching.log)中，票据 4 的两个 repeat 实例按近、远合批，clamp 单列。票据 22、25 的透明材质行按深度交换顺序，重叠点由 (161,0,114) 变为 (105,0,164)。原生对象编号及票据可因运行而异，三份输出与 A 逐字节一致。[覆盖表](coverage.md)的 109 项适用合同及两项 D19 排除项与索引一致。 |

正式启动、热重载、完整效果与编辑器流程、故障矩阵和混合 DPI 按原始环境及既有回执复用。本轮复核九组合 24 份读回摘要，保留此前扩展扫描的 3 个超阈分量。未外推至其它 GPU、驱动或自然 GPU reset。实际审查档位、模型与推理级别仍由维护者确认。第 8 节由 A 执行。

## 8. A 最终验证、同步与归档

- [x] 8.1 B 签收后，A 核对签收源码、构建和实际启动/回放输入，执行最终 OpenSpec verify 及必要的受影响原生复验。核对三个验收需求、适用场景与 D17-T01 的完成条件，登记实际环境、匹配复用及未覆盖范围。 [验收规格](specs/project-baseline/spec.md) · [D17-T01 完成条件](../../../../Docs/History/Initial.md#d17-t01) · [A 最终验证](#a-final-verify)
- [x] 8.2 按签收版同步 `project-baseline` 增量并严格校验。将 B 建议与实际配置、签收问题单和最终结果留存于 change，归档并核对记录和链接后重置活动问题单。登记 D17-T01 的完成状态和后续工作包入口，以归档任务和主规格一致为完成条件。 [开发计划](../../../../Docs/History/Initial.md#current-stage) · [D17-T02 前置](../../../../Docs/History/Initial.md#d17-t02) · [归档结论](#archive-closeout)

<a id="a-final-verify"></a>
### A 最终验证 · 2026-12-11

B 已关闭 CR-001 至 CR-006，签收代码正确性及注释可读性。接手时核对 `v2.0@061cb7bdb2cbc80d80210fc62353ed237ec5075c` 上 7 份生产源码及 9 份交接文档，暂存区为空。两个签收配置的产物、每配置 381 个 Shader 包、24 个库、107 个生成输入及参考资产均与签收清单一致。另核对 B 两轮和 A 两轮复验、34 份初验回执及九组合的 24 份读回摘要。A 建议 B 采用 X（GPT-6.2 Astra，`xhigh`），B 实际档位、模型和推理级别由维护者确认。 [B 签收版本](#b-recheck-2) · [签收输入核验](../../../../build/d17-t01/final-verify/signed-intake.json) · [签收问题单原件](../../../../build/d17-t01/final-verify/review-signed-original.md)

用 VS 2022 x64、MSVC 19.44.35228、SDK 10.0.26100.0 在独立目录从签收源码重建 Debug 和 Release 的 OpenGL 与 Runtime 正式目标，匹配复用其余库和生成输入。两配置正式程序以 `--hidden --poll-limit=12 --screen-timing` 退出 0。Release 使用最终库复跑限额、多消费域、格式、图权限正反例和 Forward 合批，合计 8 份原生回执均退出 0。环境为 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。 [最终构建与回执](../../../../build/d17-t01/final-verify/native-final.json)

| OpenSpec 核对维度 | 结果 |
|---|---|
| 完整性 | 3 项新增需求及 9 个场景均有判据和回执。覆盖表核对 111 行，109 项适用、2 项 Vulkan 归 D19。签收与最终验证完成，归档核对见 8.2。 |
| 正确性 | 本次实际验证见下表。九组合、完整 glTF 材质、编辑流程及混合 DPI 采用匹配复用，按原候选、配置和环境追溯。 |
| 一致性 | `ShaderCaps` 采集设备上限，`BuildBindingPlan` 供换代预检与工厂共用。RenderGraph 由既有资源权限约束命令，OpenGL 设备按实际 fence 观察结果退休工作。探针与夹具留在构建目录。 |

| 需求场景 | 最终判据和对应证据 |
|---|---|
| 候选配置的支持结论 | 版本化逐行覆盖、签收源码、两配置实际生成输入及最终原生回执相互对应。 [覆盖表](coverage.md) · [输入清单](../../../../build/d17-t01/final-verify/signed-intake.json) |
| 历史证据的适用性 | 核对九组合 24 份读回摘要，公共 RHI 分译和混合 DPI 各按既有环境复用。D08 的 545 表面数据作为历史参考，当前排序合批由实际 Renderer 回放证明。 [证据分类](coverage.md) · [当前合批](../../../../build/d17-t01/final-verify/renderer-batching.log) |
| 失败和未测试配置 | 图权限负例保留明确拒绝，按场景记录输入和接受结果。范围限已登记的单台 Intel OpenGL 系统。其它 GPU、驱动、自然 GPU reset、长时压力、性能、交付包及 Vulkan 各有独立范围。 [失败和完成记录](../../../../build/d17-t01/final-verify/graph-readwrite-prefix.log) · [范围与覆盖](coverage.md) |
| 格式与实际用途 | 二维附件及 cube 最低掩码、默认视图、单样本实配和能力查询匹配。R32_UINT 传输按 48/28 B 写读行距复验。AO 缺采样位的编图拒绝采用已核对的 CPU 回放。 [原生格式](../../../../build/d17-t01/final-verify/format-minimum.log) · [编图对照](../../../../build/d17-t01/a-correction-2/format-minimum-cpu.log) |
| 直接 Compute 与多样本存储 | 同一次 Shader 写入的四组读回各 12 值匹配，三处原生屏障为 `0x2008`、`0x100`、`0x200`。RGBA8 4× resolve 匹配 15 像素，3× 分配拒绝。全部场景 profile 仍按记录的单样本能力验收。 [多域同步](../../../../build/d17-t01/final-verify/shader-multiple-consumers.log) · [Resolve 与限制](../../../../build/d17-t01/final-verify/format-minimum.log) |
| 管线阶段及合计上限 | 原生 15+1 成功，两个需 17 项的程序在限额 16 时均无链接、无发布。实际材质、Compute 及热重载的逐程序 IR 与链接记录按匹配输入复用。 [最终限额对照](../../../../build/d17-t01/final-verify/output-limit.log) · [逐配方矩阵](../../../../build/d17-t01/a-correction/binding-plans.json) |
| 九种路径和抗锯齿组合 | 签收版的冻结回放覆盖 Forward、Forward+、Deferred 的 None、FXAA 和 TAA，三个 TAA 有建史和相容后继，固定控制点和同相位深度通过。扩展扫描的 3 个 Deferred 红通道超阈分量留存。 [签收版九组合复算](../../../../build/d17-t01/b-recheck-1/matrix/profile-quality.json) |
| glTF 正常角色和拒绝/退路 | 复用 36 条三路径角色、固定源、required 拒绝及 optional 退路。最终 Forward 对同纹理 repeat 与 clamp 各自正确合批或拆批。透明对照交换深度后顺序正确，三份场景读回与 B 逐字节相符。 [材质样件](../../../../build/d17-t01/a-correction/material-binding-plan-7c56d139.log) · [最终合批](../../../../build/d17-t01/final-verify/renderer-batching.log) |
| 编辑、回读及关闭 | 有效拾取、截图、过期结果及保存重开采用匹配的编辑回执，混合 DPI 另沿用 2560×1600 屏幕参与的跨屏交换记录。两配置正常启停已复跑，图拒绝无非法 Dispatch 或发布，退出等待同一原生 fence 后删除。 [编辑工作流](../../../../build/d17-t01/current-editor-workflow-b80b09110a.log) · [混合 DPI](../../../../build/d17-t01/mixed-dpi-d6df990eba.log) · [退出复验](../../../../build/d17-t01/final-verify/graph-readwrite-prefix.log) |

<a id="spec-sync"></a>
### 主规格同步

`project-baseline` 已合入签收增量的 3 项需求和 9 个场景，保留原 Purpose 与 4 项既有需求。OpenSpec 1.13.2 在归档前严格校验 53/53 通过。 [主规格](../../../specs/project-baseline/spec.md) · [逐需求同步核对](../../../../build/d17-t01/final-verify/spec-sync-verify.json) · [归档前严格校验](../../../../build/d17-t01/final-verify/synced-validate.json)

<a id="a-local-evidence"></a>
## A 本地验证记录

### 候选与设备

D17-T01 以 `v2.0@061cb7bdb2cbc80d80210fc62353ed237ec5075c` 为候选。相对 D16 签收基准 `9771a9d474bc` 的 16 份产品文件均匹配签收摘要，两个配置的正式程序、各 381 个 Shader 包、24 个库、8 个 Runtime 对象和 4 项参考资产均匹配。另固定每配置 107 项当前生成输入，包含 Shader ABI 和 Runtime 路径头。正式程序及资源以签收字节复制到独立回放目录，用户数据随单次进程隔离。配置为 VS 2022 x64、MSVC 19.44.35228.0、SDK 10.0.26100.0。 [候选与摘要](../../../../build/d17-t01/candidate.json) · [输入核对入口](../../../../build/d17-t01/Candidate.py) · [D16 签收记录](../2026-12-11-verify-editor-workflow-and-shutdown/tasks.md#a-final-verify)

首次回放使用 Windows x64 `10.0.26200.10248`，当时两台显示器均为 100%。新增屏幕后的当前回放使用 `10.0.26300.10248`，三个输出分别为 100%、150%、100%。两轮正式 DeviceHost 均报告 Intel RaptorLake-S Mobile、OpenGL 4.6 Core、GLSL 4.60、驱动 `32.0.101.6129`、双缓冲 sRGB。当前 Debug 和 Release 正式程序均以 `--hidden --poll-limit=12 --screen-timing` 退出 0。首轮的票据及限定条件见各段记录。 [当前设备](../../../../build/d17-t01/current-device-caps-f01eab474e.log) · [当前 Debug](../../../../build/d17-t01/current-product-Debug-375f1720bc.json) · [当前 Release](../../../../build/d17-t01/current-product-Release-52bc65787d.json) · [首次回执清单](../../../../build/d17-t01/evidence-intake-26200.json)

### 覆盖映射<a id="coverage-map"></a>

按覆盖索引登记 60 个架构单元、16 个 glTF/profile 条目和 35 个工程条目。109 项关联当前消费者、现行规格、归档及最小区分判据。两个 Vulkan 条目按 D19 范围标为不适用。初始映射包含 D01、D02、D08、D11–D15 若干登记原始产物缺失的定位，整改后的逐项结果和复用范围见版本化覆盖表。 [覆盖表](coverage.md) · [历史初验映射](../../../../build/d17-t01/coverage.json)

### 公共接口和本机窗口<a id="interface-and-window"></a>

正式构建沿用已核对的 D16 产物，本轮实跑 Debug 与 Release 启动。独立 CMake 消费者只加入正式 `RHI` 目标，核对 include/export 依赖，九个公开头分译并在两配置链接运行，确认 API 标识、布局与外部定义。复算 15 个固定 NVRHI 来源摘要并核对落地路径。首次顶层构建停在 `Checking Build System`，使用相同生成器、SDK 和配置依次构建独立目标，两个配置均退出 0。Core 实测对齐至 8 B、容量和高水位同为 32 B，运行作业收到取消，复用槽的旧身份不能取消当前作业。 [Debug RHI](../../../../build/d17-t01/public-leaf-Debug-fb3faee93e.log) · [Release RHI](../../../../build/d17-t01/public-leaf-Release-1cc5bef45a.log) · [Core](../../../../build/d17-t01/core-80bdd617e8.log) · [原始构建](../../../../build/d17-t01/build-PublicRhi-Debug.log)

首次可见窗口实跑从 480×320 改为 552×368，最小化得到 0×0 framebuffer 和 `Suspended`，恢复后窗口目标换代。三次交换分别对应实际读回的红、蓝和绿色样点。受控 Win32 消息由正式回调按序发布 F8 按下、Unicode、F8 释放、逻辑光标 `(41,73)` 和滚轮 `(0,1)`，下一批的边沿及滚轮累计归零。 [首次窗口与输入回执](../../../../build/d17-t01/native-window-input-046560e11e.log)

新增显示器后，在 Windows x64 `10.0.26300.10248` 的同一 Intel OpenGL 4.6 驱动环境中，三个 Win32 输出均可枚举。Release 探针在主屏 2560×1440、96 DPI 与新增屏 2560×1600、144 DPI 之间双向切换四次，实际收到四次缩放事件，分别核对逻辑尺寸、Win32 客户区像素、framebuffer 与稳定指标代。受控鼠标消息在两种 DPI 上保留按下与释放处的原始客户区坐标。新增屏最小化产生 0×0 和 `Suspended`，恢复至 144 DPI 后再次呈现。六笔交换票据各自匹配新后缓冲颜色，Device 与 WGL context 身份全程一致。 [混合 DPI 回执](../../../../build/d17-t01/mixed-dpi-d6df990eba.log) · [回放入口](../../../../build/d17-t01/MixedDpiProbe.cpp) · [D01 历史混合 DPI](../2026-11-02-establish-window-input-runtime/tasks.md#cross-monitor-verification)

### Shader 与九种路径配置

用匹配的角色目录、Shader 包和生成 ABI 启动同一 Forward 参考场景。在隔离源码副本中损坏 `DisplayColorGrading.frag`，实际 SourceReload 拒绝请求 3，活动代 1 的票据 887 继续给出逐字节相同的输出。用合法色值变更后，请求 5 发布代 2，票据 4767 在同一场景修订生成不同像素。两份图像和源定位诊断均保留。 [热重载回执](../../../../build/d17-t01/shader-reload-05056ad3f3.json) · [原始日志](../../../../build/d17-t01/shader-reload-05056ad3f3.log) · [活动代 1](../../../../build/d17-t01/shader-prior.ppm) · [活动代 2](../../../../build/d17-t01/shader-next.ppm)

Forward、Forward+、Deferred 各自取得 None、FXAA、TAA 的正常接受票据。九项实际输出均为单样本，渲染有效区为 642×482，显示有效区为 857×643。用与热重载回放同摘要的程序再次执行矩阵，TAA 的三组建史票据为 797、807、820，相容解析分别为 800、810、823，HDR 与深度画布同为 738×482。同相位各路径的 D32 逐字节一致，固定表面 HDR 与 SDR 控制满足既有阈值。两轮额外整帧扫描各在高变化区域得到同样 3 个超出连续区域阈值的红色分量，坐标和原值保留在附表。Deferred 的 4× 请求实际返回 `Deferred MSAA is unsupported`。 [九组回执与 MSAA 拒绝](../../../../build/d17-t01/profile-frozen-48cd4ba5a3.json) · [固定样点与扩展扫描](../../../../build/d17-t01/profile-renewed/profile-quality.json) · [首次矩阵](../../../../build/d17-t01/profile-matrix-5a94123616.log)

### 图执行和资源池<a id="graph-execution"></a>

CPU 对照拒绝未初始化的读取、被存活写覆盖的旧版导出、用途不匹配的查询及同 Pass feedback。原生图按 `0,3,4,2` 执行，两种不同消费域都先于晚声明的覆写，未被读取的 v2 被裁剪。传输读取 v1 的 12 个整数为 17，Compute imageLoad 同一 v1 得到 51 和 68，图尾 v3 的 12 个整数为 103。56 B 计划占两个槽，55 B 的 CPU 预算被拒。准入阶段零分配，真实完成前有在途占用，完成后持有的纹理仍阻塞同预算请求。释放它后复用两个原对象，下一次在途使用再次阻塞复用。现行权限对照按两个场景的程序和输入身份核对，多域同步由独立 Shader 写入回放证明。 [初验图回执](../../../../build/d17-t01/native-graph-80ee793bb8.log) · [历史拒绝输入与诊断](../../../../build/d17-t01/native-graph-97725ad64c.json) · [整改回放](#a-correction-1)

### Release 原生命令与传输

即时 Draw 发出一次原生绘制，35 个 sRGB 纹素各通道落在独立编码的 1 码内，独立的同 Shader 4× Raster 请求得到原生管线样本限制。RGBA8 4× 存储、清除与 resolve 的 15 个读回纹素完全一致，3× 分配被拒。R32_UINT 传输用 48 B 写行距和 28 B 读行距，覆写 CPU 源后 21 个非对称值仍匹配，Event 与 Timer 在实际提交后就绪。 [Draw 与多样本](../../../../build/d17-t01/native-raster-a5b17027d8.log) · [传输、查询与能力对照](../../../../build/d17-t01/native-ops-f69ef7634d.log)

同一个即时 Graphics 列表的两笔 Compute 用相同的 set 与 slot 映射、两次 volatile 写和两次 push 值，读回 `22,17,56,5,513,500,1513,13`，零工作组未发 Dispatch，Execute 未重放。另一个程序用同一 RGBA8 与跨 set 的 nearest/linear 两个采样器得到独立结果 `0/50` 和 `200/150`。RT、mesh、sparse 等功能查询在 raw 和 Validation 上一致保留输出哨兵。两入口均拒绝独立 Compute/Copy 队列、可重放列表及 bindless。 [Compute](../../../../build/d17-t01/native-compute-caps-0bc970adf8.log) · [分离采样](../../../../build/d17-t01/native-sampler-ef7c7cb4cf.log) · [功能拒绝](../../../../build/d17-t01/native-ops-f69ef7634d.log)

### 设备资源与实际绑定下限<a id="resource-limits"></a>

正式 DeviceHost 采得 2D、renderbuffer 和 cube 上限均为 16384 texel，array 为 2048 层，颜色附件与 draw buffers 各为 8。Deferred 核心图实际用单样本 SRGBA8、RGBA16F、R11G11B10F、R16_UINT 四个颜色附件和 D32。TAA 用 RGBA16F、R8_UINT 与 D32，当前最大渲染画布为 738×482，显示画布为 984×643。D32 数组与 2D 的实际用途分别登记。拒绝 D32 3D 分配时无原生存储增量，D32 2D 不开放公开 staging 读。60 个格式/目标组合各自保留查询 flags、样本、清除、复制、resolve 和 staging。 [设备限额](../../../../build/d17-t01/device-caps-a21acbfb76.log) · [格式和绑定矩阵](../../../../build/d17-t01/native-capabilities.json) · [格式拒绝](../../../../build/d17-t01/native-ops-f69ef7634d.log)

下表的已用值是登记回放中各链接程序的最大需求，逐阶段与每程序合计分别取值。设备数值来自同型号、同驱动的实际原生查询。 [产品角色 link](../../../../build/d17-t01/material-profile-09b7302f8d.log) · [计算角色 link](../../../../build/d17-t01/native-compute-caps-0bc970adf8.log) · [图 image link](../../../../build/d17-t01/native-graph-80ee793bb8.log)

| 资源 | 已用 VS / FS / CS / 合计 | 设备 VS / FS / CS / 合计 | 已用绑定槽上界 / 设备上限 |
| --- | --- | --- | --- |
| UBO | 1 / 4 / 2 / 4 | 14 / 14 / 14 / 70 | 4 / 84 |
| SSBO | 3 / 5 / 2 / 8 | 16 / 16 / 16 / 80 | 7 / 16 |
| Texture/sampler pair | 0 / 15 / 2 / 15 | 32 / 32 / 32 / 192 | 15 / 192 |
| Image | 0 / 0 / 1 / 1 | 8 / 8 / 8 / 40 | 1 / 8 |

当前代表块最大 UBO 720 B、SSBO 1,048,576 B，设备分别允许 65,536 B、1,073,741,824 B，原生偏移对齐分别为 16 B 和 4 B。图的 storage 读方向得到实际消费，未准备的额外读方向被拒。矩阵内的角色下限随布局与活动配方解释。 [逐程序回放](../../../../build/d17-t01/native-capabilities.json) · [权限拒绝](../../../../build/d17-t01/native-graph-97725ad64c.log)

### 静态 glTF 与材质

以已登记许可的 ForwardReference 几何和生成的 RGBA 纹理建立固定 glTF/GLB 样件。12 个模型在三路普通 Physical Lighting 帧得到 36 条固定源、节点 0、Primitive 0、程序和正常接受票据记录，并留存颜色图。Core OPAQUE 和带发射强度、纹理变换的 MASK 得到基底角色。IOR/specular、清漆/sheen、具有效切线空间的各向异性、清漆/薄膜分别进入对应家族，核心与 Unlit BLEND 进入排序透明，薄壁及正厚度体积进入对应折射角色，后者实际使用 RGB 色散。导入的 80 cd 点灯随模型节点进入同一 Scene。 [原生角色和输入版本](../../../../build/d17-t01/material-profile-09b7302f8d.log) · [标样输入摘要](../../../../build/d17-t01/material-inputs.json) · [生成入口](../../../../build/d17-t01/MaterialFixtures.py)

未知 required 在 `/extensionsRequired/0` 拒绝，required 各向异性与活动清漆的冲突定位到材质字段。未知 optional 和旧 specular-glossiness 各自报告核心回退，optional 各向异性冲突保留可接受的清漆角色。范围按静态 glTF 和有限材质组合规格登记。 [拒绝与回退](../../../../build/d17-t01/material-profile-09b7302f8d.log) · [导入合同](../../../specs/static-gltf-import/spec.md)

### 灯光、阴影与屏幕效果

参照 D09 的光源与接收面，以许可内的 ForwardReference 几何生成见证。Hard 和 PCF 均实际使用 D32 256×256 的 11 层，包含 4 级方向、1 层聚光及 6 面点光。每组都观察到非清除值，两档深度逐字节相同。方向遮挡的红通道由 175 降至 117，聚光遮挡的绿通道由 143 降至 82，两组无遮挡码均相同。单独关闭环境照明时参考面从 `(49,52,51)` 变为 `(35,35,36)`，天空仍为 `(34,27,35)`。 [阴影参考坐标](../../../../Docs/Performance/PathComparisons.md#shadow-quality) · [原生回执](../../../../build/d17-t01/native-effects-hdr-d3668ba9cd.log) · [数值复算](../../../../build/d17-t01/effect-quality.json)

同透视相机下，单开 SAO 或接触分别有 22,179 和 3,399 个像素的 RGB 数字和下降超过 3 码。SSR 在票据 864 为同源透明前 HDR/D32 建史，票据 865 使用它追踪。实际半浮点层级的 4,459 个样点有辐亮度及正置信度，351,257 个无命中样点 RGB 和置信度均为零。正交相机分别给出 SSR 和 Physical DoF 的有效退路。常密度零散射雾按 `exp(-0.18 × 7.9)` 核对 225 个 HDR 分量，均在 2 个 FP16 ULP 内，同相位 D32 全部 355,716 个样点相同。五层 Bloom 的零强度对照与全关显示逐字节相同。 [正常颜色回执](../../../../build/d17-t01/native-effects-hdr-d3668ba9cd.log) · [固定样点与输出摘要](../../../../build/d17-t01/effect-quality.json)

在当前 Runtime 的受控观察副本中为正常接受帧添加 HDR 只读出口。Unlit BLEND 的 75 个 HDR 分量按源 alpha 和下方旧色预测，最大误差 0.000217，在 2 个 FP16 ULP 内。正厚度体积切换到折射合成深度来源，代表点的红分量由 0.0864 变为 0.2744。景深的 7,020 个近层、焦平面和远层样点满足 0.05 渲染像素的独立薄透镜容差。隔离受光发射源后，+1 EV 与基准的 89,773 个有效光晕分量在曝光归一后满足 2 个 FP16 ULP，增量合计比为 1.000514。正式 Release 的 sRGB Draw 及 ViewOutput 用实际读回核对。 [透明回执](../../../../build/d17-t01/native-transparency-417b3cd66c.log) · [景深与光晕回执](../../../../build/d17-t01/native-optics-lit-ac6b2aa4a1.log) · [数值复算](../../../../build/d17-t01/effect-quality.json) · [观察副本入口](../../../../build/d17-t01/PrepareOptics.py)

### 编辑器与关闭<a id="editor-shutdown"></a>

原环境设备上以当前签收输入重放 D16 的 14 项编辑、重导入、关闭和受控故障，均通过。编辑回放核对渲染和保存恢复，Deferred 保存重开接受票据 848，关闭文档前已提交的拾取和截图均按旧身份失效。独立诊断回放同时观察只读面板、有效提交、迟到计时、窗口暂停和实际 Draw/Dispatch 计数。 [编辑回放](../../../../build/d17-t01/editor-workflow-68a4145a62.log) · [重导入](../../../../build/d17-t01/editor-reimport-690cc20575.log) · [诊断](../../../../build/d17-t01/diagnostics-5e00289186.log) · [重放入口](../../../../build/d17-t01/D16Replay.py)

在当前 `Frame.cpp` 的开发副本定点拒绝编图，第一次安全 UI 交换使用旧场景，双重拒绝取消且不提交，已发前缀保有票据 26，正常输出在 28 恢复。原生 drain 正常路径完成票据 1 后删除一次，首次等待失败的可用 context 在收拢后删除一次并保存首错，未把失败票据标为完成。撤销隔离 WGL context 的回放停止后续 GL。等待及清理错误为受控条件，本轮环境自然 GPU reset 未测。 [图执行回执](../../../../build/d17-t01/graph-recovery-d8ca9d7ce6.log) · [退休回执](../../../../build/d17-t01/drain-81ee83eb73.log) · [实际 WGL 不可用](../../../../build/d17-t01/exit-unavailable-4d14e1e6c6.log)

### 当前环境回放与交审依据

在 26300 上按签收输入复跑 32 个入口，均退出 0。设备拓扑和混合 DPI 回放另计两份，共 34 份回执逐项核对了可执行文件及原始日志摘要。九组合的 24 份 HDR、D32 和显示图与首次回放逐字节相同。现有的 3 个高变化区域 HDR 扩展扫描超阈分量随坐标留存，正式固定样点判据通过。原生设备能力表与屏幕、镜头和透明数值均按当前回执复算。独立 C++20 公共头和链接边界沿用匹配的两配置构建证据。 [34 份回执与命令](../../../../build/d17-t01/evidence-intake.json) · [当前九组合复算](../../../../build/d17-t01/os-26300/matrix/profile-quality.json) · [当前能力矩阵](../../../../build/d17-t01/os-26300/native-capabilities.json) · [当前效果复算](../../../../build/d17-t01/os-26300/effect-quality.json)

从仓库根目录调用 `python build/d17-t01/Run.py <回放名> <程序> [参数]` 可按回执单独重放，独立 Release 探针用 `build\d17-t01\Compile.cmd <探针名>` 编译。`python build/d17-t01/ReplayCurrent.py --output build/d17-t01/b-review native` 可在 B 的独立目录重放原生命令组，其他组为 `render`、`editor` 或 `hot`。覆盖矩阵对 109 个适用条目登记合同、消费者、代表判据及证据，两个 Vulkan 条目归 D19。历史缺失原始输入按路径保留。自然 GPU reset、其它 GPU 或驱动以及后续 D17 的性能、持续运行和交付包各归各自证据范围。 [覆盖矩阵](../../../../build/d17-t01/coverage.json) · [分组回放工具](../../../../build/d17-t01/ReplayCurrent.py) · [运行说明](../../../../Docs/Build.md#run-options) · [能力说明](../../../../RHI/README.md#gl)

A 建议 B 按 X 档使用 GPT-6.2 Astra `xhigh`，重点复核实际原生能力、图版本与读回、提交前缀和 GPU 退休，以及跨 DPI 时 Device、WGL context 与交换结果的连续性。B 的独立会话和实际配置由维护者调度。 [本轮问题单](review-signed.md#review-handoff) · [档位与模型](../../../../Docs/Iteration/AgentModels.md#model-mapping)

<a id="archive-closeout"></a>
## 归档收尾

2026-12-11，OpenSpec 1.13.2 移动归档时核对 19/20 项，最后一项对应归档、链接检查及活动问题单复原。6 份工件在移动前后逐字节相同。B 签收问题单原件 SHA-256 为 `5642224872e2d6fb287482438859b52510267b3c025152f8a277f997118eae13`，随归档保留链接已调整的阅读副本。 [归档回执](../../../../build/d17-t01/final-verify/openspec-archive.json) · [移动核对](../../../../build/d17-t01/final-verify/archive-move-check.json) · [签收问题单](review-signed.md) · [问题单原件](../../../../build/d17-t01/final-verify/review-signed-original.md)

归档与开发计划链接核对通过后，活动问题单按模板逐字节复原。归档任务完成 20/20，OpenSpec 活动列表为空，归档后严格校验 52/52 通过。D17-T01 已验收归档，D17-T02 性能采样流程的前置已满足。 [归档链接核对](../../../../build/d17-t01/final-verify/archive-links-before-reset.json) · [问题单复原](../../../../build/d17-t01/final-verify/ledger-reset.json) · [归档后校验](../../../../build/d17-t01/final-verify/post-archive-validate.json) · [D17-T02 入口](../../../../Docs/History/Initial.md#d17-t02)
