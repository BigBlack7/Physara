# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接<a id="review-handoff"></a>

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-11 **B 第二轮复核通过，签收 D17-T01 当前候选**。CR-001 至 CR-006 全部关闭，代码正确性与注释可读性均通过。任务 7.3 已完成，待 A 最终验证。 |
| 模式 / 关联范围 | D17-T01 `verify-opengl-baseline-conformance`，按 spec-driven 审计既有 OpenGL 基线。 [Change 任务](tasks.md) · [验收规格](specs/project-baseline/spec.md) |
| Agent-A / Agent-B 会话 | A 为 D17-T01 开发会话，B 为维护者调度的独立首审及复核会话。 |
| B 首审版本 | `v2.0@061cb7bdb2cbc80d80210fc62353ed237ec5075c`。接手时暂存区为空，未暂存为本单及两份开发计划，另有 change 下 5 个未跟踪文件。A 首次交审无生产代码差异。B 在原生回放后仅补充 7 个实现文件的注释，更新本单及任务 7.1。 [候选输入](../../../../build/d17-t01/candidate.json) · [A 交审清单](../../../../build/d17-t01/evidence-intake.json) · [B 原生输入与注释摘要](../../../../build/d17-t01/b-first-review/intake.json) |
| B 第一轮复核版本 | 同一基准上的 B 注释版加 A 第一轮整改，行为变更为 `BindingPlan.cpp`、`ShaderCaps.cpp`。接手时无暂存差异，未跟踪 change 新增 `coverage.md`。A 清单 SHA-256 为 `a207585795ba42d7db241199e33cc1e0520665e8fd776d1b5fb9086c3b20d257`。 [整改前输入](../../../../build/d17-t01/a-correction/b-source-intake.json) · [整改候选与回执](../../../../build/d17-t01/a-correction/correction-intake.json) · [B 复核清单](../../../../build/d17-t01/b-recheck-1/intake.json) |
| A 第二轮交接版本 | 同一基准及 B 复核后的源码摘要，验收探针链接已匹配的 Release 库及 Runtime 对象，第二轮变更为验收证据和记录。 [B 交接输入](../../../../build/d17-t01/a-correction-2/b-intake.json) · [第二轮回执](../../../../build/d17-t01/a-correction-2/correction-intake.json) |
| B 第二轮签收版本 | `v2.0@061cb7bdb2cbc80d80210fc62353ed237ec5075c` 加 [B 签收清单](../../../../build/d17-t01/b-recheck-2/intake.json)的 7 份工作树源码。A 第二轮清单 SHA-256 为 `9b36984847ba8f4982443aa0fb34981f1d48b5f334a3bf53b6318a1fd544db9b`。暂存区为空，另核对本单、两份开发计划与 change 下全部 6 个未跟踪文件。 |
| A 建议的审查档位 | X，GPT-6.2 Astra `xhigh`。审查需要联合核对 native binding 与用途限额、图中逻辑版本和实际读回、已发前缀与 GPU 退休，以及真实 DPI 变化前后的同一 Device、context 和提交回执。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指定 B 角色。实际档位、模型与推理级别待维护者确认，按[调度约定](../../../../Docs/Iteration/AgentModels.md#review-tier)保留待确认字段。 |
| 审查覆盖 / 排除项 | 对齐覆盖索引全部 111 行，核对合同、消费者和证据指向。重点追查实际绑定、格式、图权限与可见性、正常场景输出、呈现及退出。109 行适用，2 行 Vulkan 归 D19。按组记录实际复跑和匹配复用。 [覆盖索引](../../../../Docs/History/Initial.md#coverage) · [版本化覆盖表](coverage.md) |
| 检查入口、结果与限制 | 两轮复核均为 Windows x64 `10.0.26300.10251`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。第二轮独立运行 4 次原生检查和一组 CPU 编图对照。 [签收结论与限制](#b-recheck-2) · [第一轮复核](#b-recheck-1) · [首审证据](#b-first-evidence) |

## 问题与整改<a id="review-findings"></a>

CR-001 是首审复现的生产实现缺陷。CR-002 至 CR-006 涉及验收依据。以下首审源码行号按 B 补注释后的工作树记录，符号名可用于定位。

### CR-001 [P1] 图形管线接受超过设备合计输出资源上限的程序

- 位置：[BindingPlan.cpp](../../../../RHI/OpenGL/BindingPlan.cpp) 的 `BuildBindingPlan` 第 205–225 行、[ShaderCaps.cpp](../../../../RHI/OpenGL/ShaderCaps.cpp) 第 44–55 行、[Pipeline.cpp](../../../../RHI/OpenGL/Pipeline.cpp) 第 334–346、407 行。换代消费者为 [ForwardPrograms::CheckLightingBindings](../../../../Engine/Renderer/Materials/StaticGpu.cpp)。
- 依据：[OpenGL 4.6 Core §8.26，第 298 页](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=320)、[活动资源与组合限制](../../../specs/opengl-shader-pipelines/spec.md#requirement-allocate-a-deterministic-compact-plan-from-active-cross-stage-resources)、[D17 管线准入](specs/project-baseline/spec.md#scenario-report-the-limits-that-bound-a-required-pipeline)。
- 问题：`combinedOutputs` 只在 Compute 入口齐备时查询，规划只将 image 数与 CS 的 SSBO 数相加。图形计划漏掉活动存储块及片元输出。实机上限为 16，FS 的 SSBO 上限和绑定槽也各为 16。保持同一布局和单颜色输出，15 个活动只读块合法，16 个活动块加 1 个输出已需 17，预检仍返回成功，工厂也发布了管线。链接后查询确认为 16 个活动块和 1 个输出。驱动在这台设备上没有代为拒绝。[Release 探针](../../../../build/d17-t01/b-first-review/Limit.cpp) · [原生结果](../../../../build/d17-t01/b-output-limit-2045cba732.log)
- 整改与验证要求：让图形预检和工厂共用适用于图形的合计限制，按活动接口计数，区分同类逐阶段贡献、共享块和片元输出，保留 Compute 判据。用相同布局回放 [15 块](../../../../build/d17-t01/b-first-review/Limit15.frag) 与 [16 块](../../../../build/d17-t01/b-first-review/Limit16.frag)。前者可用，后者应在原生链接前拒绝并报告类别、所需 17 和实限 16。复验产品换代预检及正常角色。原探针仅打印观察值，退出 0 不能充当通过判据。
- [x] A 已整改并自检
- **A 修正与证据**　图形预检和工厂共用活动 SSBO 各阶段贡献、image 和片元颜色输出的合计限额，图形设备查询独立于 Dispatch。15+1 成功链接，16+1 及 15 槽跨阶段共享后实际需 17 的对照均在链接前报 `required=17 available=16`。Compute、三条正常材质路径和 SourceReload 换代已复验。 [限额对照](../../../../build/d17-t01/a-correction/output-limit-a98fdfe5.log) · [正式换代](../../../../build/d17-t01/a-correction/shader-reload-8c3bc5d4.json)
- [x] B 已复核通过
- **B 第一次复核通过**　用本轮 Release 链接输入重编首审的 [Limit.cpp](../../../../build/d17-t01/b-first-review/Limit.cpp)。[同一反例](../../../../build/d17-t01/b-r1-origin-limit-3b211aea4b.log) 的 15+1 链接一次，16+1 返回 `required=17 available=16`、零链接、无管线。另验[跨阶段共享和无 Dispatch 的查询](../../../../build/d17-t01/b-r1-output-limit-bc600f15aa.log)。核对图形工厂、换代预检均使用相同规划，Compute 正常。补明活动颜色输出的计数依据及阶段贡献与槽数的区别。参见 [OpenGL 4.6 §7.8](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=174) 和 [§8.26](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf#page=320)。

### CR-002 [P1] 当前多消费域回放没有验证同一份 Shader 写入的可见性

- 位置：[任务 3.2、3.3 及图执行记录](tasks.md#graph-execution)、[覆盖索引 7.5](../../../../Docs/History/Initial.md#coverage-7-5)。对照 [ShaderAccess.cpp](../../../../RHI/OpenGL/ShaderAccess.cpp) 的 `PrepareNativeAccesses`、`RecordClearedSubresource` 和 [CommandListCompute.cpp](../../../../RHI/OpenGL/CommandListCompute.cpp) 的 `ComputeUses`。
- 依据：[同一次 Shader 写入的多个消费域](../../../specs/opengl-immediate-compute/spec.md#scenario-consume-one-shader-write-in-multiple-domains)、[图执行合同](../../../specs/render-graph-execution/spec.md)、[本轮原生回放设计](design.md#coverage-replays)。
- 问题：[GraphContracts.cpp](../../../../build/d17-t01/GraphContracts.cpp) 以 `CopyDestination + Clear` 写入 17，完整清除把 `shaderWrite` 置零。传输和只读 [imageLoad](../../../../build/d17-t01/GraphRead.comp) 都能读到旧版，只能证明这一版的顺序及内容。Compute 写出的 SSBO 随后仅被复制。[另一个计算回放](../../../../build/d17-t01/ComputeProbe.cpp) 也只把每次写入的结果交给复制。即使首次消费错误地清掉所有域的待同步状态，这几组数值仍能通过。矩阵已登记 D08 原始回放不可用。
- 整改与验证要求：在现有见证中用真实 Shader 写出已知图像，让同一版本先经采样再经传输读取，核对两路独立结果及各自首次重叠访问前的屏障位。两次消费之间不重新写入、不靠全设备等待建立顺序。给出同版 Buffer 的适用多域证据或明确保留未验范围。原图的版本、裁剪和池复用结论继续保留。
- [x] A 已整改并自检
- **A 修正与证据**　一次 Compute 写出 R32_UINT 与 SSBO，片元先读同一份数据，再复制源图像和源缓冲区。三处实发屏障分别为 `0x2008`、`0x100`、`0x200`，消费间无改写或等待，四路各 12 个值与独立预期相符。图版本和池复用由单独正例复验。 [屏障和数据](../../../../build/d17-t01/a-correction/shader-multiple-consumers-9f52a612.log) · [原生图](../../../../build/d17-t01/a-correction/graph-write-allowed-33f42cfc.log)
- [x] B 已复核通过
- **B 第一次复核通过**　核对[实际命令与断言](../../../../build/d17-t01/a-correction/VisibilityProbe.cpp)，同一列表内一次 Dispatch 后由 Draw 读取原图和原 SSBO，再分别复制，两次消费之间没有改写、提交或等待。[独立回放](../../../../build/d17-t01/b-r1-multidomain-258a5cfd11.log) 分别观察 `0x2008`、`0x100`、`0x200`。四路各 12 个值与预期一致，确认了 Shader 写入对不同消费域的可见性。

### CR-003 [P2] 绑定高水位无法回查单个产品角色的最低条件

- 位置：[设备资源与实际绑定下限](tasks.md#resource-limits)、[能力表](../../../../build/d17-t01/os-26300/native-capabilities.json) 的 `linkedFootprintByWitness`、[记录入口](../../../../build/d17-t01/BindingFootprint.hpp) 第 72–92 行。
- 依据：[逐管线的要求与准入结果](specs/project-baseline/spec.md#scenario-report-the-limits-that-bound-a-required-pipeline)、[设备与绑定条件](design.md#native-capabilities)。
- 问题：材质回放把 34 个链接程序压成每类一行，效果回放对 42 个程序做相同处理。阶段、合计、槽和字节各自取最大值。比如材质 UBO 为 VS 1、FS 4、合计 4，这三项不能还原成一条程序记录。`MODEL_GPU` 的程序摘要也没有对应的独立绑定行。预检用活动 IR，驱动链接后还可能移除资源，仅查链接后峰值无法解释具体角色的准入。
- 整改与验证要求：保留峰值摘要，按角色或可回查的相同配方分组，关联程序身份、实际计划各阶段及合计需求、绑定槽、相关块大小、实测限制和准入结果。区分预检与链接后观察。任选一个扩展颜色角色和一条 Compute 管线从回执反查，并用 CR-001 的超限对照证明原因可定位。
- [x] A 已整改并自检
- **A 修正与证据**　材质 34 次链接归为 22 个配方，效果 42 次归为 34 个配方，分别保留程序峰值、原生预检计划与实际链接接口。36 条 `MODEL_GPU` 由包 SHA-256 对到程序阶段及已接受记录。Forward 清漆/sheen 计划合计 6/16，Compute Storage 为 2/16，并可查两者各阶段贡献、实际槽位需求、块字节和原生实限。 [逐配方矩阵](../../../../build/d17-t01/a-correction/binding-plans.json) · [逐程序反查](tasks.md#program-checks)
- [x] B 已复核通过
- **B 第一次复核通过**　从 Release 包的 `contentHash` 与两个模块的实际字节独立计算身份，36 条材质回执均能回查 15 个实际包及对应预检、链接记录。核对 5 组共 447 条计划观察与原始日志。[材质复跑](../../../../build/d17-t01/b-r1-material-534c6f732f.log) 的 Forward 清漆/sheen 票据 886 对应 `StaticForwardSheenClearcoatIbl.pshader`，SSBO 阶段贡献 3+2、槽 4，含片元颜色后为 6/16，UBO 最大块为计划 228 B、链接后 240 B。[Compute 复跑](../../../../build/d17-t01/b-r1-compute-1d12a79c22.log) 的 CS 摘要匹配 `Storage.spv`，合计 2/16，8 个结果值正确。

### CR-004 [P2] 格式矩阵遗漏正式场景图使用的附件和环境目标

- 位置：[EditorGraphProfile](../../../../Runtime/Frame.cpp) 第 138–147、190–207 行、[屏幕输入](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) 第 293、476 行、[景深准入](../../../../Engine/Renderer/Paths/Forward.cpp) 第 1692–1693 行、[环境纹理](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp) 第 137 行。
- 依据：[按实际格式、目标、用途和样本区分能力](specs/project-baseline/spec.md#requirement-declare-opengl-support-at-the-scope-of-actual-operations)、[任务 3.1](tasks.md#native-conformance)。
- 问题：[格式清单](../../../../build/d17-t01/NativeOps.cpp) 只列 10 种格式，[汇总入口](../../../../build/d17-t01/SummarizeCaps.py) 以 10 × 6 为完整性条件。SAO 的二维 `R16_FLOAT`、接触阴影和选择轮廓的二维 `R8_UNORM`、景深的二维 `RG32_FLOAT` 和 `RGBA32_FLOAT`、IBL 的 `RGBA32_FLOAT` cube 都没有能力行。已有画面可证明消费发生，无法据此查到各目标的最低用途和设备查询值。
- 整改与验证要求：从正式消费者反查上述实际组合，登记所需读写用途、样本、适用尺寸或层数、设备值和对应已接受回放。二维与 cube 分开，复用已有匹配的效果和环境结果。完整性按所需组合检查，避免靠固定行数判定。
- [x] A 已整改并自检
- **A 修正与证据**　逐项核对 R16_FLOAT、R8_UNORM、RG32_FLOAT、RGBA32_FLOAT 的二维用途、单样本 FBO 和查询值，以及 RGBA32_FLOAT cube 的采样和每种层/mip 配方。正常 SAO、接触、DoF、IBL 及选择覆盖均取得接受结果。选择轮廓与无选择对照有 562 个手柄外橙色变化样点。 [格式矩阵](../../../../build/d17-t01/a-correction/product-format-coverage.json) · [效果回放](../../../../build/d17-t01/a-correction/native-effects-binding-plan-c9725fd7.log) · [选择回放](../../../../build/d17-t01/a-correction/selection-mask-c64e3aa5.log)
- [x] B 已复核通过
- **B 第一次复核未通过**　[实机复跑](../../../../build/d17-t01/b-r1-formats-2524c9f216.log) 已补齐四种二维格式和三种 cube 配方，[选择回放](../../../../build/d17-t01/b-r1-selection-ff23e7c061.log) 也重现 562 个变化样点。剩余问题在[最低条件](tasks.md#program-checks)。[FormatWitness.cpp](../../../../build/d17-t01/a-correction/FormatWitness.cpp) 的二维 `required=0xa8` 只覆盖 Texture、RenderTarget 和 ShaderLoad。[GraphTextureSupport::SupportsShaderRead](../../../../Engine/Renderer/RenderGraph/GraphCompiler.hpp) 第 52–60 行和 [Bindings.cpp](../../../../RHI/OpenGL/Bindings.cpp) 第 243–245 行对这些非整数视图还要求 ShaderSample。用[同一 R16_FLOAT 写后采样图](../../../../build/d17-t01/b-recheck-1/FormatMinimum.cpp) 仅切换能力位，`0xa8` 在 AO filter 被拒，`0x1a8` 与实测 `0x1e8` 均通过。[编图对照](../../../../build/d17-t01/b-recheck-1/format-minimum.log)
- **A 下一轮**　区分分配与最终采样所需条件。二维写后采样记录应包含 ShaderSample，cube 也要说明 [CreateTexture](../../../../RHI/OpenGL/Texture.cpp) 第 177 行对默认 SRV 要求 ShaderLoad。可直接复用实测位和上面的 CPU 对照，核对矩阵、判据及说明。当前 GL 对这四种二维格式一并报告两位，本机画面未见失败。
- **A 第二轮整改与自检**　二维附件的分配、默认 SRV 与产品采样最低掩码为 `0x28 / 0xa8 / 0x1a8`，cube 对应 `0x8 / 0x88 / 0x188`。当前设备实际均为 `0x1e8`，四种二维附件和三种 cube 配方已重验。复跑 B 的 AO 编图对照，缺 ShaderSample 时在 AO filter 拒绝，补齐后通过。 [原生查询](../../../../build/d17-t01/a-correction-2/format-minimum-13c567db.log) · [CPU 对照](../../../../build/d17-t01/a-correction-2/format-minimum-cpu.log) · [当前格式矩阵](../../../../build/d17-t01/a-correction-2/product-format-coverage.json)

- **B 第二次复核通过**　沿纹理创建、编图和采样绑定逐级核对最低条件。[原生复跑](../../../../build/d17-t01/b-recheck-2/format-minimum.log)的四种 2D 附件和三种 cube 配方均与矩阵一致，采样所需掩码分别为 `0x1a8` 和 `0x188`，均在实测 `0x1e8` 内。[CPU 对照](../../../../build/d17-t01/b-recheck-2/format-minimum-cpu.log)重现 `0xa8` 在 AO filter 被拒，另两组通过。已核对独立的逐面上传要求和效果、选择、材质回执。

### CR-005 [P2] 图权限拒绝样例被同名成功回执覆盖

- 位置：[图执行记录](tasks.md#graph-execution)、[映射入口](../../../../build/d17-t01/Coverage.py) 第 91、202–207 行及矩阵中源行 38、39、40、45、118。
- 依据：[历史证据与当前候选对账](specs/project-baseline/spec.md#scenario-reconcile-earlier-evidence-with-the-current-candidate)、[GraphManaged 权限](../../../specs/render-graph-execution/spec.md)。
- 问题：正负两次运行共用 `native-graph` 标签，刷新时都被替换为 `current-native-graph-df1f8336ca.json`。原[拒绝回执](../../../../build/d17-t01/native-graph-97725ad64c.json) 的程序摘要以 `5d3b0d76` 开头，现有程序为 `ebb7ce99`。按原命令使用现有输入会成功，无法重现所引用的失败。
- 整改与验证要求：独立保留两种输入、命令和预期结果，按场景身份更新映射。B 已用相同的 `ebb7ce99` 程序重放[只写正例](../../../../build/d17-t01/current-native-graph-689d1228cd.log)，再仅移除目标 SSBO 及成员的 `NonReadable`，使反射要求读写。图仍只授权写入，[负例](../../../../build/d17-t01/b-graph-denied-0bd73000e8.json) 在 `Dispatch` 报 `D17 graph storage` 权限错误并退出 1。可复用[受控输入](../../../../build/d17-t01/b-first-review/GraphReadWrite.spv)和[诊断](../../../../build/d17-t01/b-graph-denied-0bd73000e8.log)，复验无非法 Dispatch、无失败图输出。旧日志保留其原始条件。
- [x] A 已整改并自检
- **A 修正与证据**　同一 Release 程序区分 `graph-write-allowed` 和 `graph-readwrite-denied`，各自记录不同 SPIR-V SHA-256、参数和结果。负例在 Pass 4 报告目标 SSBO 权限错误，0 次原生 Dispatch、0 个图输出、0 个接受票据。正例保留 2 个导出、指定读回及池复用。 [只写正例](../../../../build/d17-t01/a-correction/graph-write-allowed-33f42cfc.json) · [读写拒绝例](../../../../build/d17-t01/a-correction/graph-readwrite-denied-44782381.json)
- [x] B 已复核通过
- **B 第一次复核未通过**　正负场景已独立归档。同一程序的[正例](../../../../build/d17-t01/b-r1-graph-allowed-5ac6731257.log)和[负例](../../../../build/d17-t01/b-r1-graph-denied-136d93c510.log)分别得到预期输出与权限拒绝。剩余问题是[负例第 205–212 行](../../../../build/d17-t01/a-correction/GraphPermission.cpp)将零票据的 Event 当成该前缀完成证明，[整改记录](tasks.md#a-correction-1)也写成已完成。[Queries.cpp](../../../../RHI/OpenGL/Queries.cpp) 第 111–153 行只捕获已接受提交，零快照的 Wait 直接返回、Poll 为真。[零快照合同](../../../specs/opengl-completion-queries/spec.md#scenario-observe-an-empty-submission-history)
- **B 实测及 A 下一轮**　在[观察副本](../../../../build/d17-t01/b-recheck-1/GraphTrace.cpp)对原生调用计数。打印 `completed=1` 时已有一次复制，fence、等待和完成信号均为 0。关闭后才观察到 1 个 fence、1 次成功等待和 1 次删除。[原生时序](../../../../build/d17-t01/b-r1-graph-trace-d038f71f01.log) 证实退出收拢有效。请将零快照和真实收拢分开记录，修正负例断言、汇总及 tasks。可用 B 的时序复核，保留零 Dispatch、零输出、零票据判据，勿为此给正常路径加等待。
- **A 第二轮整改与自检**　同一可执行程序重放两个输入。负例保留零 Dispatch、零图输出和零接受票据。记录空 Event 就绪时已有一次复制，fence、成功等待及删除计数均为 0。释放图对象后原图像仍存活，正常关闭才对已发流建立 fence，等待得到该 sync 的信号后删除，`glFinish` 为 0。 [只写正例](../../../../build/d17-t01/a-correction-2/graph-write-allowed-d59fc1f3.json) · [读写拒绝与原生退出时序](../../../../build/d17-t01/a-correction-2/graph-readwrite-prefix-dba06a07.log)

- **B 第二次复核通过**　[正例](../../../../build/d17-t01/b-recheck-2/graph-write-allowed.log)读回旧版 17×12、51/68 和新版 103×12，最终复用两个对象。[拒绝例](../../../../build/d17-t01/b-recheck-2/graph-readwrite-prefix.log)在 Pass 4 拒绝，Dispatch、导出及接受票据均为零。空 Event 就绪和释放图对象时均已有一次复制、零个 fence。核对 [GraphPrefix.cpp](../../../../build/d17-t01/a-correction-2/GraphPrefix.cpp) 对 sync 身份与调用顺序的检查，确认关闭时才创建一次 fence，成功等待后删除同一 sync，未调用 `glFinish`。两份日志分别与 A 的结果逐字节一致。

### CR-006 [P2] 版本化验收记录缺少可独立查阅的覆盖表，部分条目指向了其它合同

- 位置：[任务 1.2、6.1 和覆盖映射](tasks.md#coverage-map)、[覆盖索引](../../../../Docs/History/Initial.md#coverage) 第 35、66、104、115 行及[本机矩阵](../../../../build/d17-t01/coverage.json)。
- 依据：[设计第 1 节](design.md#evidence-identity)要求结论和覆盖表进入 tasks，原始材料留在 build。[候选可追溯要求](specs/project-baseline/spec.md#requirement-publish-traceable-opengl-baseline-conformance)要求区分实跑、复用和未验范围。
- 问题：tasks 只保留行数、分组叙述和本机链接，清理 build 后无法从版本化记录找回逐组映射。现表中 5.6 和 Renderer/Draw 的实例及 indirect 被分给九组合，缺少实例或间接参数消费判据。11.3 指向命令组，未关联实际含拾取、截图与过期结果的编辑回放。公共 RHI 行写为当前实跑，tasks 末段则说明复用两配置构建证据。
- 整改与验证要求：在 tasks 留下按共同判据合并的表或随 change 保存的等价清单，能从每个适用索引追到合同、消费者、候选环境、判据、状态和结果。对上述错配优先补正确引用，缺证的条目标为待验，勿把原始图像和临时工程纳入源码。核对全部 111 行后，在不依赖本机 build 的条件下反查一次 Draw、异步读回和公共 RHI。
- [x] A 已整改并自检
- **A 修正与证据**　随 change 保留 111 项逐行索引和分组判据，独立检查只读取版本化文档。Draw 补一次原生 MDI 的两条命令、三个实例像素及错位拒绝，异步读回登记实际截图、拾取和过期结果，公共 RHI 分类为匹配复用。 [版本化覆盖表](coverage.md) · [间接绘制](../../../../build/d17-t01/a-correction/indirect-instances-300ef28c.log)
- [x] B 已复核通过
- **B 第一次复核未通过**　[覆盖表](coverage.md) 的 111 个源行、标题、合同及分组锚点均已对齐。11.3 的有效/过期结果和公共 RHI 的复用分类已修正。[MDI 实跑](../../../../build/d17-t01/b-r1-draw-b98e22e556.log) 证实字节 20 起两条命令及 3 个实例，但[探针](../../../../build/d17-t01/a-correction/DrawBatch.cpp) 第 40–69 行直接填写命令，没有经过渲染器排序和合批。
- **A 下一轮**　[Draw 组](coverage.md#coverage-draw) 仍把 [D08-T03 的 545 表面结果](../2026-11-20-complete-draw-batching/tasks.md#final-verification)作为当前排序与完整批次键的复用证据。原登记的 `build/d08-t03/final/{signed-source.json,verification-evidence.json,ForwardRows-Release.log,verified-runs.json}` 均不可用。从归档提交 `a611873` 到当前候选，[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的 `SortDraws`、`SameBatch` 和 `BuildBatches` 已改变，现有表面路由、覆盖和透明分批条件均未由手写参数验证。按[证据复用合同](specs/project-baseline/spec.md#scenario-reconcile-earlier-evidence-with-the-current-candidate)把旧数据列为历史参考。请关联一条匹配当前生产者的已有回放，或用能分辨应合批与应拆批的最小场景核对实际顺序、批次和输出，无需重建完整 545 表面场景。
- **A 第二轮整改与自检**　正式 Forward 的两个 repeat 实例按近、远顺序合成一条间接命令，深度居中的 clamp 实例在同纹理、几何及程序下单独成批，三处输出像素分别核对材质与采样。两层半透明面按远到近各占一条命令，由一次实际 MDI 发送，交换深度后材质行顺序和重叠像素主色反转。覆盖表将 D08 的 545 表面结果列为历史参考，并关联当前生产者回放。 [渲染器轨迹](../../../../build/d17-t01/a-correction-2/renderer-batching-a857fb0a.log) · [版本化判断与范围](coverage.md#coverage-draw)

- **B 第二次复核通过**　核对 [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的排序、完整批次键和间接参数生产，追到 [Forward.cpp](../../../../Engine/Renderer/Paths/Forward.cpp) 实际提交。[独立回放](../../../../build/d17-t01/b-recheck-2/renderer-batching.log)的票据 4 将近、远两个 repeat 实例合入一条命令，clamp 在字节 20 另成一批。票据 22、25 各用一笔 MDI 保留两条透明命令，交换深度后材质行从 2→4 变为 4→2。独立读取重叠点 (472,422)，RGB 从 (161,0,114) 变为 (105,0,164)。三张图均与 A 逐字节一致。核对 [111 项覆盖表](coverage.md)，D08 旧结果仅作历史参考。

## B 的注释覆盖<a id="review-annotations"></a>

B 首审通读并补注释的 7 个实现文件列在前三行，后续各行记录相关消费者。第一轮复核重读 A 改动的 `ShaderCaps.cpp` 和 `BindingPlan.cpp` 全文，并沿预检和实际建管线两条调用路径核对说明。第二轮 7 份源码与第一轮复核后的摘要一致。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Formats.cpp](../../../../RHI/OpenGL/Formats.cpp)、[ShaderCaps.cpp](../../../../RHI/OpenGL/ShaderCaps.cpp) | 设备限额与逐目标格式表 | 空能力行、查询失败、样本位及设备持有的 sampler | 区分启动必需的二维用途、后续目标准入与传输操作 | 已核对无 Dispatch 时仍查询图形所需合计限额 |
| [BindingPlan.cpp](../../../../RHI/OpenGL/BindingPlan.cpp)、[Pipeline.cpp](../../../../RHI/OpenGL/Pipeline.cpp) | 活动 IR 规划与原生程序发布 | 预检适用范围、未发布对象的回收 | 采样对合并、跨阶段共享与阶段计数、图形及计算链接 | 已补明活动颜色输出、共享块的阶段贡献与槽数 |
| [PassPreparation.cpp](../../../../Engine/Renderer/RenderGraph/PassPreparation.cpp)、[CommandListCompute.cpp](../../../../RHI/OpenGL/CommandListCompute.cpp)、[ShaderAccess.cpp](../../../../RHI/OpenGL/ShaderAccess.cpp) | 从图版本、范围到实际 GPU 访问 | 首错保留、UAV 授权方向、空工作和已发前缀 | 区分命令准备、屏障可见性和写入历史，说明整层清除为何替换旧写 | 已核对空快照与关闭时实际完成的边界 |
| [View](../../../../Engine/Renderer/View.cpp)、[Forward](../../../../Engine/Renderer/Paths/Forward.cpp)、[Frame](../../../../Runtime/Frame.cpp) | 材质角色及视口生产和发布 | 核对正常接受、保留旧色、历史及读回身份 | 核对图配置、角色选择和按票据发布的说明 | 已核对格式用途、采样条件与实际视口读回 |
| [StaticDraw](../../../../Engine/Renderer/Draw/StaticDraw.cpp)、[Forward](../../../../Engine/Renderer/Paths/Forward.cpp) | 有序 Draw 生产与实际批次消费 | 同几何实例合并、采样绑定分批、透明命令保序 | 按绑定与深度排序，沿批次定位参数字节范围和实例行 | 原说明符合回放，保留 |
| [Presentation](../../../../Platform/Presentation.cpp)、[WindowPresentation](../../../../RHI/OpenGL/WindowPresentation.cpp)、[Submission](../../../../RHI/OpenGL/Submission.cpp) | 末端复制、提交、交换与退出 | 核对失效取得、完成观察和不可用 context 的边界 | 区分提交接受、实际完成和退出时收拢 | 保留原说明，未发现需要修改的注释 |

**注释可读性通过**　第一轮复核只在 `BindingPlan.cpp` 完善两处实现说明。回放前的文件与 A 清单匹配，更新后的摘要另记在 B 清单的 `afterAnnotation`。`ShaderCaps.cpp` 保留 A 的说明，其余 5 个文件与首审注释版相同。B 未改动生产行为。

<a id="b-first-evidence"></a>
## B 首审证据

- **候选核对**　接手时核对 A 清单所列 8 个文档输入、相对 D16 的 16 个产品文件、CMake 缓存和编译器记录。Debug、Release 各核对正式及隔离程序、381 个 Shader 包及其副本、24 个库、8 个 Runtime 对象、107 个生成输入及 4 项参考资产。A 的 34 份回执、日志和程序以及 50 份夹具配方摘要匹配。另核对 22 个材质输入、34 份效果图与 24 份九组合读回摘要。摘要吻合仅确认对应文件，证据覆盖缺口见上文。
- **原生回放**　使用 [ReplayCurrent.py](../../../../build/d17-t01/ReplayCurrent.py) 的 `--output build/d17-t01/b-first-review`，分组记录见[设备与命令](../../../../build/d17-t01/b-first-review/native.json)、[材质与九组合](../../../../build/d17-t01/b-first-review/render.json)、[图恢复和关闭](../../../../build/d17-t01/b-first-review/editor.json)。9 项退出 0，回放程序与组内复制的夹具摘要匹配 A。B 的系统补丁版本单列，未将 34 项全部计入 B 环境。
- **图与命令**　[图执行](../../../../build/d17-t01/current-native-graph-689d1228cd.log) 顺序为 `0,3,4,2`，旧版复制 12 个 17，imageLoad 计算得 51、68，新版复制 12 个 103，2 个池对象均能复用。[Compute](../../../../build/d17-t01/current-native-compute-caps-c10914a330.log) 发出 2 次调度，8 个值匹配。[传输](../../../../build/d17-t01/current-native-ops-e5ba244001.log) 的 R32_UINT 行距为 48/28 B，RGBA8 4× resolve 匹配 15 个像素，3× 被拒。两项额外对照及其预期见 CR-001、005。
- **场景结果**　[材质](../../../../build/d17-t01/current-material-profile-44daa6145f.log) 的 12 个固定源共 36 条三路径角色回执，去除提交号后与 A 一致。[九组合复算](../../../../build/d17-t01/b-first-review/matrix/profile-quality.json) 覆盖 12 个接受帧，TAA 的建史与后继分别为 783→786、793→796、806→809。24 份图像与 A 逐字节相同，固定 HDR、显示控制点及同相位 D32 通过。额外扫描仍有 3 个 Deferred 红通道超阈分量，位于两相位的 (535,171) 和第二相位的 (535,172)，不作整帧零越界结论。
- **失败与退出**　[图恢复](../../../../build/d17-t01/current-graph-recovery-4d36d529c2.log) 观察到安全 UI、双重拒绝、失败前缀票据 25 和恢复票据 28。[收拢](../../../../build/d17-t01/current-drain-ab61e9becf.log) 中首次等待失败后保留未完成状态，未提前删纹理。[WGL 不可用](../../../../build/d17-t01/current-exit-unavailable-74f867b200.log) 后 `unavailableGL=0`。
- **复用和未跑范围**　混合 DPI 依据 A 的[跨屏记录](../../../../build/d17-t01/mixed-dpi-d6df990eba.log)及[探针](../../../../build/d17-t01/MixedDpiProbe.cpp)核对 4 次切换和 6 次交换。正式启动、公共头构建、热重载、效果数值、编辑保存重开和重导入等沿 A 原环境查证，B 未重跑这些项目。未覆盖自然 GPU reset、其它 GPU/驱动及后续 D17 性能、长时压力和运行包。

## 本轮验收与留存<a id="review-acceptance"></a>

- **A 第一轮整改交接**　6/6 项完成 A 自检。Windows x64 `10.0.26300.10251` 上的 Intel OpenGL 4.6 Core，两个正式配置成功启停，15 份定向回执完成身份核对。建议 B 沿用 X 档，重点核对图形合计限额、各访问域首次同步、图权限的正负输入以及匹配复用的依据。 [整改记录](tasks.md#a-correction-1) · [源码、构建和回执清单](../../../../build/d17-t01/a-correction/correction-intake.json)

### B 首审结论留存

- B 验收版本与结论：**代码正确性未通过，D17-T01 暂不签收**。CR-001 证实原生图形管线超限仍可发布，CR-002 至 CR-006 的证据和记录需补齐。首审时 0/6 关闭。
- B 确认：首审和注释检查已完成。[B 清单](../../../../build/d17-t01/b-first-review/intake.json)记录原生回放输入和本轮注释摘要。A 整改时纳入 B 的注释，更新实际源码、构建及受影响回放身份，逐条填写 A 栏后由维护者安排 B 复核。

<a id="b-recheck-1"></a>
### B 第一轮复核 · 2026-12-11

- **代码正确性与签收**　通过本轮图形限额修正，未复现新的生产代码缺陷。CR-001 至 CR-003 关闭，CR-004 至 CR-006 的最低能力、完成时点及排序合批证据仍不足。**已关闭 3/6，D17-T01 暂不签收。**
- **候选与环境**　核对 [A 整改清单](../../../../build/d17-t01/a-correction/correction-intake.json) 的 7 份生产源码、8 份交接文档、Debug 和 Release 两配置共 762 个 Shader 包、214 个生成输入、48 个库及 15 份回执对应的程序和日志。核对 Release 链接输入、复用对象与测试夹具。[实测设备](../../../../build/d17-t01/b-r1-device-2d1ae16292.log)与本轮交接环境一致。[B 清单](../../../../build/d17-t01/b-recheck-1/intake.json)区分回放时输入和补注释后的源码摘要。
- **独立复验**　13 次原生运行含用整改版 Release 库重编的首审超限反例和新增的图退出观察副本。另用一组 CPU 编图对照隔离最低格式条件。各项原始结果及剩余判据见对应 CR。[九组合回放](../../../../build/d17-t01/b-r1-profile-1ee21e0dab.log) 的三组 TAA 票据为 833→836、843→846、856→859。[复算结果](../../../../build/d17-t01/b-recheck-1/matrix/profile-quality.json)的固定控制点及同相位深度通过，24 份读回与首审逐字节一致。扩展扫描仍有相同的 3 个 Deferred 红通道超阈分量。
- **复用与限制**　正式启动、热重载和完整屏幕效果沿 A 回执核实，混合 DPI、完整编辑器流程及故障矩阵沿用此前核对范围，本轮未独立重跑。结论限所列 Intel OpenGL 环境，未覆盖自然 GPU reset 和其它设备。

<a id="a-correction-2"></a>
### A 第二轮整改交接 · 2026-12-11

- CR-004、CR-005、CR-006 完成 A 自检。当前 Release 的四份定向原生回执退出 0，B 的 CPU 编图探针复跑结果一致。维持 X 档建议，重点复核按用途分开的格式最低掩码、同一原生 fence 的完成和删除顺序、实际 Renderer 生产的实例数据与批次。 [整改任务和判据](tasks.md#a-correction-2) · [输入与回执清单](../../../../build/d17-t01/a-correction-2/correction-intake.json)

<a id="b-recheck-2"></a>
### B 第二轮复核与签收 · 2026-12-11

- **代码正确性通过，注释可读性通过。** CR-001 至 CR-003 的源码、程序和回执仍匹配，保留第一轮通过结论。CR-004 至 CR-006 经第二轮独立复验通过。正式问题关闭 6/6，无撤回、无新增阻塞项。B 签收上述工作树候选，完成任务 7.3。
- **输入与证据**　核对两配置正式程序、库、生成输入和 Shader 包，另核对第二轮实链输入、381 个回放包、4 个场景文件、两个权限输入以及原生程序和日志。用独立用户目录重放，并将 Draw 输入复制到单独目录。[命令与结果](../../../../build/d17-t01/b-recheck-2/runs.json) · [签收清单及像素复算](../../../../build/d17-t01/b-recheck-2/intake.json) · [OpenSpec 签收记录](tasks.md#b-recheck-2)
- **复用与限制**　第二轮未重跑正式启动、九组合、热重载、屏幕效果、混合 DPI 或完整编辑器与故障矩阵。沿用各自已核对的输入、环境和判据，复核九组合 24 份读回摘要，保留前述扩展扫描 3 个超阈分量。未覆盖其它 GPU 或驱动、自然 GPU reset、长时压力、性能与交付包。第二轮未改动生产源码及注释。

### 后续验收

- A 最终验证尚未执行。由维护者调度 A 按第 8 节核对签收输入、执行最终 verify、同步及归档。若生产代码或构建输入变化，受影响范围重新交 B 复核。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在相关阶段或工作包记录完成状态并引用该 change。
- 归档/重置条件：闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
