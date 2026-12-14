# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-14 · **B3 已签收。** CR-001–008 全部关闭，代码正确性与注释可读性均通过。[B3 验收](#b3) · [A3 交接](tasks.md#a3)。待维护者调度 A 执行第 7 节。 |
| 模式 / 关联范围 | D18-T08 · [measure-and-deliver-vulkan-runtime](proposal.md) · [设计](design.md)及四份规格增量，范围为产品窗口选卡、提交与显存统计、双端同卡测量和安装交付。 |
| Agent-A / Agent-B 会话 | A1 开发 → [B1 首审](#b1-evidence) → [A2 整改](tasks.md#a2-correction) → [B2 复核](#b2-conflict) → A3 整改与自检 → [B3 复核与签收](#b3)。 |
| 待审版本 | v2.0@51ef0a38d66059805e973ea133b09db40aee13a9，无暂存。未暂存 23 份含本单，未跟踪 Platform/GraphicsAdapter.cpp、.hpp 及本 change 8 份文件。[A3 清单](../../../../build/artifacts/d18-t08/A3/A3.json) SHA-256 `a009488c91284301cfa325eba3e388a544ebb6e5dc399a0e8d00bf94d4d8f0c2`，[B3 签收清单](../../../../build/artifacts/d18-t08/B3/B3.json)含本轮注释，源码摘要排除本单与活动 tasks。保留 [B2 原件](../../../../build/artifacts/d18-t08/A3/B2-CodeReview.md)和 [A2 清单](../../../../build/artifacts/d18-t08/A2/A2.json)。 |
| A 建议的审查档位 | [X](../../../../Docs/Iteration/AgentModels.md#review-tier) · [GPT-6.3 Astra / max](../../../../Docs/Iteration/AgentModels.md#model-mapping)。需联查 DXGI / WGL 与 Vulkan 窗口准入、异步票据和同卡采样。错卡、错归等待或安装漂移均会使交付证据失效。 |
| B 实际审查配置 | B1 首审、B2 和 B3 复核均由维护者调度。三轮实际档位、模型与推理级别均待维护者确认。 |
| 审查覆盖 / 排除项 | 覆盖 Core 原生错误域、Platform、Vulkan 原生设备能力、窗口准入和建链、Editor 帧快照、Runtime 计时与报告、GLFW 私有选项、安装 CMake、指南、通知和直接消费者。原生硬件仅 RTX 4080 Laptop。多独显、仅核显、无 loader 与丢失为受控对照。未覆盖其他机器、长测或对外发布。 |
| 检查入口、结果与限制 | [A3 候选与复用范围](tasks.md#a3) · [B3 重放](../../../../build/artifacts/d18-t08/B3/Replay.log) · [搬移版实跑](../../../../build/artifacts/d18-t08/B3/Installed.py)。B3 复核 46 项宿主、14 项受控 Runtime 和 3 次搬移版启动，另查多条冲突共同改变顺序的情形。沿用 [B2 复算](#b2-recheck)，未重测性能或执行 A 的最终验证。 |

## 问题与整改

**B1 首审记录**　独显优先的正常路径通过。发现三种可能在资格未确认时发布就绪的情形，另有两项失败诊断及三项交付记录问题。源码行号按 B1 补注释后的位置，首审用例取自[B1 回执](#b1-evidence)。整改及复核结论分别见各条 A、B 字段。

### CR-001 [P1] Vulkan 创建信号量时主机内存不足，仍能切到核显并就绪

- **位置**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `OpenCandidate` 第 190–194 行、`SelectDevice` 第 334–360 行。相关入口还有 [CreateProfileDevice](../../../../RHI/Vulkan/Profile.cpp) 和 [BuildChain](../../../../Platform/VulkanSwapchain.cpp)。
- **依据**　[窗口选卡增量](specs/native-window-host/spec.md)及[设计 §1 第 3 项](design.md#selection)只允许在明确的普通准入拒绝后降档。初始化中途出错不能证明更高优先级的硬件不合格。
- **问题**　选择循环清理候选后只拦截设备或表面丢失。其余错误均进入下一次尝试。[B1 用例 1](#b1-evidence) 中第 0 号已通过能力检查并建好逻辑设备，创建时间线信号量时返回 `VK_ERROR_OUT_OF_HOST_MEMORY`。实际依次尝试 0、1，返回 `READY kind=2 preferred=0 selected=1 attempt=2`。结果与用例 4 明确缺少 `depthClamp` 一样，进程故障被当成了硬件回退依据。
- **整改与验证要求**　让候选检查明确区分普通能力拒绝和必须终止的运行错误。保留对已创建对象的逆序清理。用例 1 应仅尝试 0，报告 `vkCreateSemaphore(timeline)`、原编号、尝试序号及原生错误，产品退出 1 且无正常样本。用例 4 仍须允许 1 独立通过。复核丢失终止、清理后重启及全部普通拒绝时的首因。

- [x] A 已整改并自检
- A 修正与证据　在 Vulkan 判定能力处显式标出不支持，窗口初次准入只在该类拒绝且完成回滚后重试。[用例 1](../../../../build/artifacts/d18-t08/A2/selection/1/out)只试 0 号，报时间线创建和 Vulkan=-1，销毁设备并同进程重启成功。[正式 Runtime 对象受控执行](../../../../build/artifacts/d18-t08/A2/refuse/1-vulkan/out)退出 1，未建成宿主且无样本。[用例 4](../../../../build/artifacts/d18-t08/A2/selection/4/out)缺 depthClamp 仍可转 1 号。8、9、33、34 均终止，31 全拒绝保留首因，35 建链缺 FIFO 可继续。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** [重放](../../../../build/artifacts/d18-t08/B2/Replay.log) 1、34 在首次失败时只尝试 0 号，销毁后另建宿主成功。8、9、33 停止，4、35 分别在 depthClamp、FIFO 缺项时改试 1 号，31 保留首次拒因。[补充对照](../../../../build/artifacts/d18-t08/B2/Checked.log) 38、39 在同一图像查询点分别返回不支持格式组合和主机内存不足，前者清理后可换卡，后者保留 `Vulkan=-1` 并终止。已核对 RHI 标记、窗口阶段和回滚说明。

### CR-002 [P1] Vulkan 静默丢弃硬件分类冲突的独显，把核显报告为首选

- **位置**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `SelectDevice` 第 295–339 行、[GraphicsAdapter.cpp](../../../../Platform/GraphicsAdapter.cpp) `Selection`、[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) `Adapter`。
- **依据**　[设备优先级](design.md#selection)与[Vulkan 选择要求](specs/vulkan-window-presentation/spec.md)要求保留候选身份。只有没有独显或独显均有明确普通拒因时，才能退到核显。
- **问题**　同一有效 LUID 的物理设备类型与系统类别相反时，`continue` 把该设备从排序表中删除，后续无法区分身份冲突和独显缺席。[用例 2](#b1-evidence) 给 0 号独显的 LUID 100 配置了核显分类，1 号为分类一致的核显。仅出现 `TRY 1`，随即 `preferred=1 selected=1 attempt=1`。按此快照，报告会写 `no discrete candidate`，0 号从未得到普通能力拒因。
- **整改与验证要求**　保留冲突双方、原编号和身份来源。若冲突使优先级无法确认，停止创建，禁止将该候选按缺席处理。用例 2 不得发布低档就绪，单一冲突候选的用例 5 应定位到 0 号与两种类别。保留仅排名缺失时的稳定原序及真实普通拒绝后的合法回退。

- [x] A 已整改并自检
- A 修正与证据　同一有效 LUID 分类冲突时保留原编号、设备名、Vulkan 与 DXCore 类别及 DXGI 编号并停止。[用例 2](../../../../build/artifacts/d18-t08/A2/selection/2/out)与[用例 5](../../../../build/artifacts/d18-t08/A2/selection/5/out)均定位 0 号 LUID 100，无创建设备尝试。[用例 32](../../../../build/artifacts/d18-t08/A2/selection/32/out)仅缺排名时仍按原序。4 保留合法核显回退。
- A3 修正与证据　保留冲突项的名次、原编号和双方身份，每次只对未尝试区间核对优先级。[36](../../../../build/artifacts/d18-t08/A3/selection/36/out)、37、41、[42](../../../../build/artifacts/d18-t08/A3/selection/42/out) 均只试 0 号并成功。[42 的日志](../../../../build/artifacts/d18-t08/A3/selection/42/err)保留 Intel 冲突。原 2、5 仍零尝试。[40](../../../../build/artifacts/d18-t08/A3/selection/40/out) 的 0 号缺少 depthClamp，停在 1 号冲突处并保留先前拒因。43–49 覆盖缺排名、连续拒绝和合法次选。[受控 Runtime](../../../../build/artifacts/d18-t08/A3/launch.log) 中七组拒绝均退出 1，无宿主及样本，42 在 RTX 上成功呈现。
- [x] B 已复核通过
- B 复核与证据　**B3 通过。** [SelectDevice](../../../../Platform/VulkanDeviceHost.cpp) 保留双方身份，在每次尝试前只核对剩余候选。用例 2、5 在创建前终止。41、42 都只选中 RTX，42 的[诊断](../../../../build/artifacts/d18-t08/B3/selection/42/err)保留原 2、3 号冲突。普通拒绝、缺排名及连续回退见 [B3 实跑](#b3)。已核对并补充注释。
- B2 历史结论　**A2 未通过。** [原用例 2、5](../../../../build/artifacts/d18-t08/B2/Replay.log) 已正确挡住可能改变首选的冲突，未错误回退。A2 在枚举到任一类别冲突时立即退出，使明确排在合格独显之后的冲突也能阻止该独显启动。[补充用例 41、42](#b2-conflict) 仅改变次选 Intel 的系统分类，结果由选中 RTX 变成零次尝试即失败。此项由 A3 修正。

### CR-003 [P1] OpenGL 在更高优先级硬件尚未分类时接受了次选独显

- **位置**　[GraphicsAdapter.cpp](../../../../Platform/GraphicsAdapter.cpp) `HardwareKind` 第 26–37 行、`OrderHardware` 第 124–153 行及 [OpenGLDeviceHost.cpp](../../../../Platform/OpenGLDeviceHost.cpp) `VerifyRenderingAdapter` 第 228–251 行。
- **依据**　[OpenGL 实际设备要求](specs/native-window-host/spec.md)要求身份信息不能消除误选风险时拒绝进入编辑或采样。[设计 §2](design.md#opengl-adapter)要求核对真实上下文及优先级。
- **问题**　DXCore 的硬件或集成属性查询失败会留下 `Unknown`。排序把它移到所有已分类项之后，只有首项为核显时才检查队尾是否未知。[用例 11](#b1-evidence) 中排名 0 的条目类别未知，真实上下文匹配排名 1 的独显，宿主仍返回 `READY kind=1 preferred=1 selected=1`。用例 12 只把排名 0 的条目标成独显，立即拒绝相同上下文。丢失分类证据反而放宽了准入。
- **整改与验证要求**　区分已排除的非图形条目与类别尚未查明的候选。核对未知项能否改变首选，不能排除其优先时停止并指出未确认项。对照用例 10–12，同时保留本机明确排在实得独显之后的无关条目、无可靠同组排名和仅合格核显的适用路径。

- [x] A 已整改并自检
- A 修正与证据　系统清单排除已确认的非硬件，未查明的候选保留原编号、名次和操作失败上下文。核对其是否能改变首选或令同组恢复原序。[11](../../../../build/artifacts/d18-t08/A2/selection/11/out)定位未分类高排名项，[12](../../../../build/artifacts/d18-t08/A2/selection/12/out)拒绝明确错卡，10、17、20、22 分别通过本机、仅核显、已知靠后未知项及无排名对照。21、23 在无法排除优先级变化时拒绝。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** [重放 10–12、17、20–23](../../../../build/artifacts/d18-t08/B2/Replay.log) 确认未分类高排名项与明确错卡均拒绝，只有核显、明确靠后项和稳定原序仍可通过。[新增 24、25](../../../../build/artifacts/d18-t08/B2/Checked.log) 中两张已分类独显的原序与性能顺序相反，第三项未知且无名次时可能令全组换序，宿主拒绝。给第三项明确末位名次后选中原 1 号。已补充排序前提和借用期限。

### CR-004 [P2] OpenGL 的错卡和原生身份查询失败给出同一条诊断

- **位置**　[OpenGLDeviceHost.cpp](../../../../Platform/OpenGLDeviceHost.cpp) `MatchCurrentAdapter`、`RoutingError` 与 `VerifyRenderingAdapter` 第 160–251 行，另见 [GraphicsAdapter.cpp](../../../../Platform/GraphicsAdapter.cpp) `EnumerateHardware`。
- **依据**　[原生宿主首错合同](../../../specs/native-window-host/spec.md)要求保留可用的操作及原生错误码。[错误路由场景](specs/native-window-host/spec.md)要求区分目标、实得和未确认项。
- **问题**　身份查询把入口缺失、GL 错误、LUID 不匹配和无效节点压成 `false`，再仅拼接目标名称和 `GL_RENDERER`。`glGetError()` 的错误码被消费后丢失。系统清单失败和空表也共用一个原因。[用例 13、14](#b1-evidence) 分别更改预期 LUID 和在查询区间产生 `GL_INVALID_ENUM`，两次错误正文逐字相同，都提示调整系统偏好。[A1 错卡回执](../../../../build/artifacts/d18-t08/policy/10-default/err)也无法区分同名卡。
- **整改与验证要求**　传回有界的具体失败原因和可用原生码。对错卡保留目标与实际 LUID、设备描述及可确认的节点，对查询失败说明失败入口及未知项。保留当前 exe 路径和可执行的纠正步骤。用例 13、14 的首因须可区分，二者均不能发布 Ready。核对清单查询失败与成功空表的诊断。

- [x] A 已整改并自检
- A 修正与证据　保留 GL 查询位置和原生码，加入 Win32 / HRESULT 域。失败说明包含设备、可用的身份值、程序路径与纠正步骤。[13](../../../../build/artifacts/d18-t08/A2/selection/13/out)区分同名目标 7 和实得 87156、掩码 1，重新创建成功。[14](../../../../build/artifacts/d18-t08/A2/selection/14/out)报告 glGetUnsignedBytevEXT、GL=1280 和 LUID 未确认。15、16 区分清单查询失败与空表，18、19 区分缺入口和零节点。[运行时对照](../../../../build/artifacts/d18-t08/A2/boundary.log)确认错卡与查询失败均无正常提交。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** [13](../../../../build/artifacts/d18-t08/B2/selection/13/out) 报目标 LUID 7、实得 87156 和节点掩码 1，回滚后重开成功。[14](../../../../build/artifacts/d18-t08/B2/selection/14/out) 报 `glGetUnsignedBytevEXT`、`GL=1280` 及 `luid=unverified`。15、16 区分 HRESULT 与空表，18、19 区分缺入口与零掩码。错误均保留程序路径和修正提示。[运行时拒绝](../../../../build/artifacts/d18-t08/B2/refuse/)无样本。已核对错误域、读数有效性和诊断说明。

### CR-005 [P2] 只有 CPU 等不合格设备时，Vulkan 丢失首个候选及拒因

- **位置**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `SelectDevice` 第 291–326 行及 [A1 受控入口](../../../../build/artifacts/d18-t08/Controls.py) 的 trial 5。
- **依据**　[Vulkan 全拒绝场景](specs/vulkan-window-presentation/spec.md)和[产品启动合同](../../../specs/runtime-lifecycle/spec.md)要求能查到原编号、首个实际拒因及可用的设备事实。
- **问题**　首错记录在过滤结束后才建立。已读取的设备名、类型和原下标在 `continue` 时丢失。[用例 3](#b1-evidence) 输入单个 CPU 候选，确实没有创建逻辑设备，但只返回 `No verified discrete or integrated Vulkan hardware`，与分类冲突的用例 5 完全相同。A1 直接清空 `order`，没有经过 CPU 类型分支。
- **整改与验证要求**　保留过滤阶段可定位的拒因。仅有 CPU 时报告 0 号、实际类型及排除原因，不能计作已尝试创建逻辑设备。用真实过滤输入区分 CPU、分类冲突和零枚举，均应退出 1。另核对有合格硬件时不会用过滤信息覆盖该硬件的实际准入错误。

- [x] A 已整改并自检
- A 修正与证据　过滤阶段单独保留第一项拒因，只有全被过滤才返回该项。[3](../../../../build/artifacts/d18-t08/A2/selection/3/out)以实际 CPU 类型分支报告 0 号、deviceType=4、来源名称和排除理由，不计尝试。[6](../../../../build/artifacts/d18-t08/A2/selection/6/out)零枚举、5 分类冲突和 3 的进程结果均退出 1。[7](../../../../build/artifacts/d18-t08/A2/selection/7/out)先过滤 CPU 再由 1 号硬件报 depthClamp，保留实际首次尝试。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** [3](../../../../build/artifacts/d18-t08/B2/selection/3/out) 报原 0 号、CPU、`deviceType=4` 和设备名，无创建设备尝试。[6](../../../../build/artifacts/d18-t08/B2/selection/6/out) 报零枚举。[7](../../../../build/artifacts/d18-t08/B2/selection/7/out) 过滤 CPU 后保留硬件 `candidate=1 attempt=1` 及 `supported.depthClamp`。已核对过滤与实际尝试的诊断优先级。

### CR-006 [P2] 成本摘要漏列上传块分配，缓冲存储零新建的范围不清

- **位置**　[A1 实测结论](tasks.md#a-measure)第 99–110 行、[GraphicsOperationCounts](../../../../RHI/GraphicsStatistics.hpp) 第 21–24 行、[Packet::Upload](../../../../RHI/Vulkan/CommandBuffers.cpp) 第 166–194 行、[ResourceDevice::CreateBuffer](../../../../RHI/Vulkan/Buffer.cpp) 第 220–235 行。
- **依据**　[同卡成本要求](specs/project-baseline/spec.md)和[统计口径](design.md#statistics)要求如实分列原生创建、传输与池存储。
- **问题**　`bufferStorages` 只计普通缓冲。Vulkan 在 `Packet::Upload` 以 `CpuAccessMode::Write` 新建上传缓冲，实际调用 `vkCreateBuffer`，另计 `uploadChunksAllocated`。B 对[六组采样行](../../../../build/artifacts/d18-t08/measure/)求和，Forward、Forward+、Deferred 各 240 帧，Vulkan 分别新建 **240、720、720** 块，GL 新建 0 块且分别重借 **0、480、480** 块。A1 数据已分列这些字段，长期结论漏掉了这部分分配。
- **整改与验证要求**　把零新建的范围限定到普通纹理及普通缓冲，分列上传块新建与重借，并标明采样段总数或每帧口径。由原始行复算并与上传次数及字节区分，避免从次数推断时长成因。仅修正统计说明可直接使用已有相符数据。

- [x] A 已整改并自检
- A 修正与证据　按[原表](tasks.md#a-measure)更正零新建范围。[原始行复算](../../../../build/artifacts/d18-t08/A2/uploads.log)按每组 240 个采样帧累计。Vulkan 三路分别新建 240、720、720 块，GL 重借 0、480、480 块。分列上传次数与字节，不以次数推断耗时。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** 从 A1、A2 共 12 份报告的 2880 行分别求和，与[上传汇总](../../../../build/artifacts/d18-t08/A2/uploads.json)及修订后的[成本表](tasks.md#a-measure)一致。按 Forward、Forward+、Deferred 顺序，Vulkan 每组新建 240、720、720 块，GL 重借 0、480、480 块。普通缓冲与纹理存储均零新建。原生计数和报告注释口径一致。

### CR-007 [P2] 双后端离线指南让 Vulkan 用户查找仅 OpenGL 显示的交换区间

- **位置**　[Runtime.md](../../../../Runtime/Runtime.md#view) 第 75 行、[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 第 950–973 行和 [WindowSettings.cpp](../../../../Platform/WindowSettings.cpp) `ApplyWindowVSync`。
- **依据**　[双后端交付要求](specs/project-baseline/spec.md)要求离线用户能核对实际支持范围。[呈现设置](../../../specs/vulkan-window-presentation/spec.md)按确认模式说明 Vulkan 垂直同步。
- **问题**　随包表格统一要求在 `Window` 切换 `VSync` 后查看 `Effective interval`。已确认的 Vulkan 交换链显示 `Vulkan presentation: FIFO`，关闭同步请求会被拒绝，实际模式不变。用户按当前说明无法辨认拒绝与生效状态。
- **整改与验证要求**　在指南中分别说明 GL 的确认区间、Vulkan 的 FIFO 和关闭请求的拒因。对照实际菜单及[同步拒绝报告](../../../../build/artifacts/d18-t08/policy/deferred-none-vulkan/out)，在两配置重新安装后核对根目录 Readme 与源文档相符。

- [x] A 已整改并自检
- A 修正与证据　修订[随包窗口说明](../../../../Runtime/Runtime.md#view)并复核实际菜单。[GL](../../../../build/artifacts/d18-t08/A2/visible/default/off.png)关闭后读回间隔 0，恢复后为 1。[Vulkan](../../../../build/artifacts/d18-t08/A2/visible/vulkan/off.png)显示 FIFO 及拒绝关闭的原因，与[采样拒绝](../../../../build/artifacts/d18-t08/A2/policy/deferred-none-vulkan/out)一致。两配置重新安装，Readme 与源文件字节相同。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** 核对 [Window 菜单](../../../../Editor/Panels/Workspace.cpp)及 A2 截图，GL 显示间隔 [0](../../../../build/artifacts/d18-t08/A2/visible/default/off.png) 和 [1](../../../../build/artifacts/d18-t08/A2/visible/default/on.png)，[Vulkan](../../../../build/artifacts/d18-t08/A2/visible/vulkan/off.png) 同时显示 FIFO 与关闭拒因。B 在搬移版实跑[关闭同步](../../../../build/artifacts/d18-t08/B2/vulkan0/out)，退出 1、提交计数 0、分位为空。两配置安装及搬移后的 Readme 与修订指南字节相同。

### CR-008 [P2] Vulkan-Headers 来源通知遗漏实际包含的平台头署名

- **位置**　[RuntimeNotices.md](../../../../Runtime/RuntimeNotices.md) 第 40–42 行、[vulkan_core.h](../../../../ThirdParty/vulkan-headers/include/vulkan/vulkan_core.h) 第 5、24 行和 [vk_platform.h](../../../../ThirdParty/vulkan-headers/include/vulkan/vk_platform.h) 第 5–6 行。
- **依据**　[安装交付设计](design.md#delivery)及[离线来源要求](../../../specs/project-baseline/spec.md)要求随包来源、署名和实际固定输入相符。
- **问题**　来源表列出核心头、平台头与视频传递头，说明却只列 `Copyright 2015-2026 The Khronos Group Inc.`。核心头实际包含的 `vk_platform.h` 保留 `Copyright 2014-2026 The Khronos Group Inc.`。两个配置安装的通知都缺少这一项。已核对三份 Vulkan-Headers 许可文件均已安装，本项限于来源信息的一致性。
- **整改与验证要求**　按固定快照分别保留两种署名及适用文件，保留上游许可文件原文。与 CR-007 共用一次双配置安装核对，确认 `Licenses/RuntimeNotices.md` 和三份许可与输入一致。

- [x] A 已整改并自检
- A 修正与证据　[来源通知](../../../../Runtime/RuntimeNotices.md)按核心与视频传递头、平台头分列 2015–2026 和 2014–2026 署名，保留原许可。[Release](../../../../build/artifacts/d18-t08/A2/deploy-Release.log)和 [Debug](../../../../build/artifacts/d18-t08/A2/deploy-Debug.log)各 425 项，逐一核对 RuntimeNotices.md、LICENSE.md、Apache-2.0.txt 和 MIT.txt。
- [x] B 已复核通过
- B 复核与证据　**B2 通过。** 对照核心头、平台头及视频传递头，修订后的[来源通知](../../../../Runtime/RuntimeNotices.md)分别保留 2015–2026 和 2014–2026。逐份比较两配置安装和搬移副本的通知、LICENSE.md、Apache-2.0.txt、MIT.txt 与源文件，均相同，安装规则保持原有许可目录。

## B 的注释覆盖

B1 覆盖 11 份第一方 C++ 和 3 份 CMake 文件。B2 继续核对原有文件，补入 A2 新涉及的 5 份 C++ 文件，共覆盖 16 份 C++ 与 3 份 CMake。B3 对照 B2 完整文件复核本次变更的 3 份 C++，并核对两端调用处。简单访问器沿用同组说明。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [GraphicsAdapter.hpp](../../../../Platform/GraphicsAdapter.hpp) / [cpp](../../../../Platform/GraphicsAdapter.cpp) | 系统候选、排序及适配器记账 | 原编号、名次、LUID 与节点分别解释，空表和清单失败分开 | 同一工厂对表，排序缺项按组处理，结算时单节点分段查询 | B3 已说明冲突诊断归属、恢复原序及尝试序号为何依赖完整表 |
| [DeviceHost.hpp](../../../../Platform/DeviceHost.hpp) / [cpp](../../../../Platform/DeviceHost.cpp)、[OpenGLDeviceHost.cpp](../../../../Platform/OpenGLDeviceHost.cpp)、[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) | 宿主创建、设备选择与回滚 | 创建快照自持，GL 先验上下文，Vulkan 按原编号取得句柄 | 扩展入口、无扩展时的名称核对、队列与窗口各自的寿命 | B3 已核对逐次判定、保留首因及较低优先级冲突的警告 |
| [Core/Error.hpp](../../../../Engine/Core/Error.hpp)、[Vulkan.hpp](../../../../RHI/Vulkan.hpp)、[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp)、[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp)、[VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) | 原生错误、能力准入与交换链 | 区分原生码、能力缺项和操作失败 | 已核对表面查询、图像组合、首建与换代、未完成代清理 | 当前说明完整 |
| [Frame.cpp](../../../../Runtime/Frame.cpp)、[FrameStatistics.hpp](../../../../Editor/Session/FrameStatistics.hpp) | 本图 CPU 计时和接受快照 | 尝试按值隔离，提交允许零耗时，呈现另计 | 核对图执行、准备、提交和交换边界及[发布消费者](../../../../Runtime/FrameStatistics.cpp) | 当前说明完整 |
| [Benchmark.hpp](../../../../Runtime/Benchmark.hpp) / [cpp](../../../../Runtime/Benchmark.cpp)、[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) | 固定输入筛选、异步结算与报告 | 轮次、票据及主 View 共同配对，显存缺项独立保留 | 五项 CPU 合计、独立提交分布、上传块与普通缓冲区分、结算后取样 | 已核对普通存储和上传块 |
| [Platform](../../../../Platform/CMakeLists.txt)、[ThirdParty](../../../../ThirdParty/CMakeLists.txt)、[Runtime](../../../../Runtime/CMakeLists.txt) 的 CMakeLists.txt | 后端依赖、驱动偏好及安装 | DXGI 私有链接，DXCore 按需解析，GLFW 私有定义 | 保留按配置的包集合，区分头文件通知与系统运行时 | 已核对两配置安装及搬移副本 |

## 本轮验收与留存

<a id="b1-evidence"></a>
### 2026-12-14 · B1 首审证据

- **候选**　注释前执行 `python -X utf8 -B build/artifacts/d18-t08/Evidence.py`，核对上表基准及实际差异，26 份源输入、2646 项产物摘要、78 次运行、4 份安装相符。B1 仅对上述 14 份源码和构建文件改注释，另更新本单与 [6.2](tasks.md#b1-review)。按 A1 的 `source.sha256` 路径升序逐行拼接路径、空格、当前文件小写 SHA-256 和 LF，UTF-8 总摘要为 `35577c2f82df05ebfa3e4aba9b7299bdd1dcc342d7836c2b0e51a3183c5fa475`。排除本单与活动 tasks。
- **B 实跑**　修改注释前在 [B1 临时工程](../../../../build/artifacts/d18-t08/B1/CMakeLists.txt) 用 VS 2022 x64 Release 编译 [隐藏宿主入口](../../../../build/artifacts/d18-t08/B1/Probe.cpp)及[受控输入](../../../../build/artifacts/d18-t08/B1/Inputs.py)，11 份链接库与 A1 一致。调用 `ReviewSelection.exe <用例号>`。[结果](../../../../build/artifacts/d18-t08/B1/Cases.log) SHA-256 为 `7d51c13f5366b05f3c636c5f5b1601b903f7c859dd7a048ad9a6f19a619621b9`。0、10 使用未替换的 Vulkan、GL 输入，均选中 RTX 4080 Laptop 并正常关闭。其余用例复用真实上下文或合格 Vulkan 句柄，只改变硬件清单、候选属性或指定查询和创建结果。用例中的核显为模拟分类。退出值来自检查入口，未由该入口提交场景或测量性能。
- **用例边界**　1 为时间线信号量创建失败，4 为独显缺少 depthClamp。2、5 分别为分类冲突且有、无后继核显，3 只留下 CPU 类型。11、12 只改变更高排名候选的分类，13、14 分别为错 LUID 和 GL 查询错误。最初选择模拟句柄时取到了版本不足的转译设备，已改为取本机符合 1.3 的独显句柄后重跑。仅引用 Cases.log 这一轮。
- **计时与画质复算**　由 [A1 原始采样](../../../../build/artifacts/d18-t08/measure/)独立核对 6 × 240 行，均完成 120 帧预热。每组票据和轮次各自递增，239 次节奏等待，四项有效数均为 240。CPU 五项和、提交、GPU 和呈现的中位数及最近秩 p95 与[汇总](../../../../build/artifacts/d18-t08/cost.json)一致。LUID 87156、节点掩码 1、末票据及分组记账相符。GL 间隔 1，Vulkan 为 FIFO 且无 WGL 区间。两端[受控提交](../../../../build/artifacts/d18-t08/simulate/)的 0、2、0、2 ms 得中位数 1、p95 为 2，失败空分布保持空值。
- **生产输入**　复核 [9 组路径及 AA](../../../../build/artifacts/d18-t08/a1-matrix.json)的场景、Shader、帧票据、TAA 前驱与相位。按[既定区域](../../../../build/artifacts/d18-t08/A1Quality.py)读取对应原始图，21 组对照各 1061 点，HDR 和 TAA 最大差 0.00054931640625，D32 差 0，视口及窗口最多差 1 码。六组 [warm](../../../../build/artifacts/d18-t08/warm/) 末帧与对应读回样点相同。观察图比正式图多 4 个 Pass，GL 多 3 次绑定或 Vulkan 多 9 道屏障，未混入成本行。
- **交付核对**　分别解析 [Debug](../../../../build/artifacts/d18-t08/final-Debug.json) 和 [Release](../../../../build/artifacts/d18-t08/final-Release.json) 实际 exe。两项高性能导出值均为 1，导入表无 Vulkan loader。各 425 份文件，核对 381 包的运行头集合、内部摘要、ABI、参考资产及许可文件字节。复用 [A1 搬移与编辑记录](tasks.md#a-delivery)，核查提交的程序身份、进程结果、保存文件和重开像素，另查[缺包安装](../../../../build/artifacts/d18-t08/partial.log)与[资源失败](../../../../build/artifacts/d18-t08/failures.log)。未重新进行全量构建、完整计时或人工编辑，未在另一台机器、多独显或仅核显硬件上实测。
- **交接检查**　从仓库根目录运行 `build/artifacts/d18-t08/B1/obj/Release/ReviewSelection.exe 1` 可重放首个故障，其余用例替换末尾编号。复核整改时须用新输入重建，旧程序只重放 A1。注释后 `Evidence.py --artifacts` 核对 A1 留存通过，当前 change 严格校验、`git diff --check` 和本单及 tasks 的本地链接检查通过。
- **B 验收版本与结论**　A1 代码正确性未通过，CR-001–008 均未关闭。B1 注释可读性通过本轮检查，非注释内容、宏和续行、文件换行形式均与输入相符。整改后须同步复核受影响说明。A1 的二进制和运行证据对应注释前的输入。
- **下一步**　A 保留 B1 注释，按原编号修正并自检，登记新候选和受影响的重建、实跑或等价复用依据。B 复核前保持所有 B 勾选为空。维护者调度下一轮。

<a id="b2-recheck"></a>
### 2026-12-14 · B2 复核 A2

**代码正确性未通过，暂不签收。** CR-001、003–008 共 7 项通过。CR-002 继续由 A 整改，原有 A 自检勾选仅记录 A2。复核通过项若受下一次修改影响，B 将重新核对。

<a id="b2-conflict"></a>
#### CR-002 · 次选设备的分类冲突不应阻止已确认的首选

- **位置与依据**　[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) `SelectDevice` 第 332–343 行在排序及尝试前直接返回。按[所有产品窗口的优先级](specs/native-window-host/spec.md)与[Vulkan 逐候选准入](specs/vulkan-window-presentation/spec.md)，能确定的最高优先级独显应接受完整准入检查，优先级无法确认时才须阻止误选。
- **复现**　[B2 入口](../../../../build/artifacts/d18-t08/B2/Extend.py)沿用 A2 窗口对照。[41、42 原始结果](../../../../build/artifacts/d18-t08/B2/Checked.log)使用本机真实句柄、类型、原编号和名次。41 在 RTX 4080 Laptop 上成功，Vulkan 原 0 号、LUID 87156、系统排名 0。42 只将系统清单中排名 1 的 Intel 条目改为独显，Vulkan 原 2 号仍报核显，双方 LUID 均为 86121。该设备按核显分组或按独显组内排名均排在 RTX 之后，按原编号也在后。实际返回 `Conflicting adapter classes candidate=2`，未出现 `TRY 0`，退出 1。未修改驱动或系统设置。
- **整改与验证要求**　保留冲突身份与双方诊断，允许能证明排在冲突项之前的候选先走完整准入。若这些候选被普通拒绝，须对剩余顺序重新判断，禁止越过可能优先的冲突项降档。以修正后的源和库重建对照。41、42 和两项模拟清单 36、37 都应仅尝试并选中原 0 号。40 的原 0 号缺少 depthClamp，应保留其普通拒因并在冲突处停止。原 2、5 仍须拒绝，不能把冲突当成独显缺席。若无名次会改变组内原序，仍须考虑这一变化。

#### B2 检查范围与限制

- **版本与来源**　注释前在根目录运行 `python -X utf8 -B build/artifacts/d18-t08/A2/Evidence.py`，上表 A2 摘要、31 份差异输入、2649 项证据摘要、58 次执行、30 项宿主对照及 4 份安装相符。独立对照 B1 留存和当前差异。A2 的 11 份 C++ 变更已通读或与首审完整文件逐项对照，帧采样与 3 份 CMake 文件保持 B1 输入。
- **宿主实跑**　[独立重放](../../../../build/artifacts/d18-t08/B2/Replay.py)使用已核对的 A2 Release 检查程序。30 个进程与 A2 原回执相符，另 7 次受控 Runtime 启动均退出 1、宿主未就绪且无样本。[重放记录](../../../../build/artifacts/d18-t08/B2/Replay.log) SHA-256 `ddabbc6af6dc8e82527c213ce821a0e3d2d93c61d52b4494fec9054484c90afe`。B 另用 VS 2022 x64 Release 和 A2 库编译[补充检查](../../../../build/artifacts/d18-t08/B2/CMakeLists.txt)，9 次结果见 [Checked.log](../../../../build/artifacts/d18-t08/B2/Checked.log)，SHA-256 `76326523062df0122502fc6cb5da8f739e9130b6e3c187d1756a156fe49354ca`。临时源码首次生成有重复回车，已纠正并重新编译和重跑，仅采用最后一轮。
- **正式程序实跑**　[搬移版短采样](../../../../build/artifacts/d18-t08/B2/Installed.py)前后逐文件核对 A2 Release 清单。原参考场景预热 2 帧、采样 1 帧，[GL](../../../../build/artifacts/d18-t08/B2/opengl1/out) 票据 218、[Vulkan](../../../../build/artifacts/d18-t08/B2/vulkan1/out) 票据 240。均为 LUID 87156、节点掩码 1，提交与显存截止票据相符，正常关闭。短采样只验证功能。
- **复算与复用**　复算 [A2 六组](tasks.md#a2-cost) 1440 行的 CPU 工作、提交、GPU、呈现和等待，四项分布与报告一致。复核单独读回及 TAA 前驱，21 组各 1061 点，HDR 与 TAA 最大差 0.00054931640625，D32 差 0，视口及窗口至多差 1 码。两配置各 425 份安装文件，复核程序导出、381 个包的内部摘要、ABI、资产、通知和说明。沿用 A2 可见菜单及编辑回执，未重跑整套构建、长采样或可见编辑。多独显及故障为受控对照。
- **注释与交接**　当前注释可读性通过。B2 只在 9 份 C++ 文件补充注释，未改变非注释内容、指令、续行和换行形式。按 B1 相同算法对 A2 的 31 份路径取当前文件摘要，合并 SHA-256 为 `4a19d549376d52d1c0f4d9cc86121719d696772b592b33c69ec07aff5c3823b3`，排除本单与活动 tasks。实跑对应补注释前的 A2。请 A 保留注释，按 CR-002 提交新候选及回归依据，交维护者调度复核。6.4 保持未完成。

<a id="b3"></a>
### 2026-12-14 · B3 复核 A3 并签收

**代码正确性通过，注释可读性通过。** CR-002 关闭。复查 CR-001、003–005 的准入和失败回滚，确认 CR-006–008 对应的统计、指南和通知输入未变，维持 B2 的 7 项通过结论。共关闭 3 项 P1、5 项 P2，无待整改项。

- **候选与证据**　补注释前执行 `python -X utf8 -B build/artifacts/d18-t08/A3/Evidence.py`，31 份差异输入、1901 项摘要、46 个宿主用例、14 次运行和 4 份安装全部相符。对照 [B2 输入](../../../../build/artifacts/d18-t08/A3/b2-input.json)、两端受控源码与实际链接对象，确认改动限于选卡、诊断及相关文档。以下实跑使用 A3 程序。[B3 清单](../../../../build/artifacts/d18-t08/B3/B3.json) SHA-256 为 `31094be053f12d83ad55036c5351c36cbde0f8282f84cae8526dd034e7c8ccfe`，含 63 次启动回执、补充检查和注释前原件。
- **冲突与顺序**　[独立重放](../../../../build/artifacts/d18-t08/B3/Replay.py)的 46 项退出值及标准输出逐项匹配。36、37、[41](../../../../build/artifacts/d18-t08/B3/selection/41/out)、[42](../../../../build/artifacts/d18-t08/B3/selection/42/out) 都只试原 0 号，首次即成功。42 只改变次选 Intel 的系统分类，实际选中 RTX 4080 Laptop，LUID 87156。2、5、43 零尝试。40、45、48 在 0 号缺少 depthClamp 后停止，[47](../../../../build/artifacts/d18-t08/B3/selection/47/err) 连续拒绝两项后停止，均保留首次拒因。[46](../../../../build/artifacts/d18-t08/B3/selection/46/out) 允许明确优先于冲突项的 1 号作为第 2 次尝试成功。44、49 未因后续冲突误拒。
- **两条未分类记录共同影响原序**　用 [VS 2022 x64 Release 临时工程](../../../../build/artifacts/d18-t08/B3/CMakeLists.txt)链接 A3 的 Platform 库。[构造](../../../../build/artifacts/d18-t08/B3/Preference.cpp)中 1 号独显排名最高，0 号排名更低，2 号缺排名。0、2 号各自单独未分类时都不影响 1 号。两者若同为独显，缺排名会恢复整组原序，0 号可能先于 1 号。[结果](../../../../build/artifacts/d18-t08/B3/Preference.log)依次为放行、放行、阻止。
- **受控 Runtime**　[13 次拒绝](../../../../build/artifacts/d18-t08/B3/Replay.log)均退出 1，宿主未就绪，无样本且提交分布为空。早期失败由运行前后 exe 摘要绑定。[42](../../../../build/artifacts/d18-t08/B3/accept/42/out) 退出 0，首选与实得均为 0 号，采样和显存截止票据均为 14。检查脚本起初误以为成功时 Runtime 会把警告写到标准错误。核实 [Diagnostics](../../../../Engine/Core/Diagnostics.cpp) 后改由[宿主入口](../../../../build/artifacts/d18-t08/A3/Selection.cpp)读取诊断，重跑 42，正式计入本轮的成功回执为 `accept/42`。
- **搬移与复用**　两配置各 425 个安装文件，对照 A2 只有程序变化。两项高性能导出值均为 1，无 Vulkan loader 静态导入。[搬移 Release](../../../../build/artifacts/d18-t08/B3/Installed.py) 前后文件摘要一致。原参考场景预热 2 帧、采样 1 帧，[GL](../../../../build/artifacts/d18-t08/B3/opengl1/out) 票据 216、[Vulkan](../../../../build/artifacts/d18-t08/B3/vulkan1/out) 票据 249。两端均为同一 RTX、节点掩码 1，实际设备、场景、视图、窗口及已加载 Shader 身份与 A3 相符，提交、GPU、呈现、显存截止及关闭正常。[Vulkan 关闭同步](../../../../build/artifacts/d18-t08/B3/vulkan0/out)仍明确拒绝且无样本。沿用 B2 已复算的 A2 画质与成本、编辑等回执。未重跑全量构建、长采样或可见编辑。多独显和分类冲突使用受控输入。
- **签收版本**　按 [B1 的摘要算法](#b1-evidence)核对 A3 的 31 份路径，注释前为 `b4264f8add0f8c6719b035c1e9db67a6aff0dd91764f6bd18eebe07234e1dcc9`。B3 仅在 GraphicsAdapter.hpp、GraphicsAdapter.cpp、VulkanDeviceHost.cpp 更新 4 行注释。与[注释前原件](../../../../build/artifacts/d18-t08/B3/before/Platform/)逐行对照，非注释内容、行号、指令、续行与换行形式不变。**签收摘要**为 `113e451f9038927069d5f9a398ee1e66ccff2eec9c8b763da337c42be7c957ef`。A 可用 A3 的 `--artifacts` 核对原产物，再按 B3 清单核对签收输入。任务 6.4 完成，7.1–7.3 留给 A。

- A 最终验证结果由 A 记入 change 的 tasks，保留 B 签收时的问题单原件。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在对应 T 记录完成状态并引用该 change。
- 归档及重置须待闭环验收、最终 verify、结论留存且归档成功。未完成时保留本轮记录。
