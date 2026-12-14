# Tasks

## 1. A · 固定 D18-T08 输入与设备验收边界

- [x] 1.1 从 [D18-T08](../../../../Docs/History/Initial.md#d18-t08)、[T07 签收](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#archive-close)和[交付设计](design.md#delivery)登记实施起点。核对分支、提交、暂存及工作树差异、未跟踪输入、工具与配置。将开发夹具和原始回执限制在 `build/artifacts/d18-t08/`，确认正式目标没有测试输入。
- [x] 1.2 预登记[选卡判据](design.md#selection)与[同卡成本组](design.md#cost)。核实实际系统、驱动和硬件清单，标明 T07 的 Intel GL 与 RTX Vulkan 属于异卡历史。列出六组测量输入、正常呈现及质量判据，区分实机必测、受控分支、可复用证据和不足时的停止条件。

## 2. A · 统一高性能硬件选择与拒绝

- [x] 2.1 在 Platform 实现[产品窗口优先级](specs/native-window-host/spec.md)和自持设备事实，保留原编号、硬件类别、可用身份、排序依据及首因。用受控候选验证核显在前、同组优先级倒置、相同优先级、缺少排序信息和软件候选。核对排序稳定、同名不同设备不混用、未知身份不冒充核显。
- [x] 2.2 按 [OpenGL 设计](design.md#opengl-adapter)复用静态 GLFW 已有高性能导出。在真实运行目标上检查 Debug 和 Release 两个导出名及值，核对最终链接和第三方私有编译定义，无重复定义或新 Vulkan 启动依赖。
- [x] 2.3 在 GL 宿主就绪前核验实际上下文。实机确认默认与显式 GL 均落到 RTX 4080 Laptop，保留可验证的设备映射。用可区分的错误路由和无可靠对应关系对照，确认不会发布错误设备，诊断给出实际 exe 和纠正方法，回滚后可重试。
- [x] 2.4 修改 [Vulkan 候选尝试](specs/vulkan-window-presentation/spec.md)，每次只启用同一候选完整通过的设备、队列与窗口能力。验证优先独显先试、高档拒绝后次档成功、原编号与首因、候选清理。核对实际 RTX 窗口及受控设备或表面丢失立即停止。
- [x] 2.5 跨端核对仅合格核显、独显全部明确拒绝、全部硬件不合格及仅软件四类结果。检验允许回退时的原因和实得设备，无设备时退出 1 且无正常提交。验证 `--help` 和错误参数在原生探查前按 0/2 退出。保留[启动合同](../../../specs/runtime-lifecycle/spec.md)，不要求额外硬件。
- [x] 2.6 更新[运行参数说明](../../../../Docs/Build.md#run-options)及[随包指南](../../../../Runtime/Runtime.md)，按实际诊断核对优先级、合格核显边界、系统路由冲突及搬移后重新选择高性能的方法。将本轮同组顺序变更与 T07 历史记录区分，检查命令和链接。

## 3. A · 补齐同票据的提交与显存观察

- [x] 3.1 在[帧提交调用](../../../../Runtime/Frame.cpp)独立取主机时间，沿既有场景快照交付。以同一接受帧核对起止点及票据，排除准备、图执行、窗口交换和等待。验证安全 UI、取消或未呈现提交不产生新合格样本，原资源退休不变。
- [x] 3.2 按[统计合同](specs/render-frame-statistics/spec.md)在[报告](../../../../Runtime/BenchmarkReport.cpp)加入逐行提交时间、范围和独立汇总。用已有采样与最小受控行复算偶数中位数、最近秩 p95、零值及空集合。核对原 CPU 五项和、迟到 GPU、缺样、槽忙及交换归属不变。
- [x] 3.3 在终止新采样后、设备释放前取得实际适配器的进程显存观察。核对使用量、预算、分组、单位、节点、来源与观测时点。以单项不可用或错设备对照验证空值及原因，逻辑池、估计驻留和原生计数仍可独立核对。
- [x] 3.4 补充报告的实得 GPU、选择原因及呈现条件。用一次短采样验证 GL 间隔 1、Vulkan FIFO 及空交换间隔，核对无法兑现的同步请求不会产生合格对照。更新[采样说明](../../../../Docs/Build.md#runtime-benchmark)，检查旧报告缺新增字段时仍能解释已有值。

## 4. A · 生成两份完整的双后端安装

- [x] 4.1 按[依赖来源](../../../../ThirdParty/README.md#vulkan-头文件快照)核对实际使用的 Vulkan 头、传递输入、NVRHI 移植、生成及嵌入内容。补齐[安装清单](../../../../Runtime/CMakeLists.txt)与[运行通知](../../../../Runtime/RuntimeNotices.md)，逐项核对 Vulkan-Headers 三份许可和既有通知可离线定位，检查系统组件与随包输入分界。
- [x] 4.2 按[交付构建说明](../../../../Docs/Build.md#runtime-install)从空目录离线配置静态运行库并构建 Debug、Release。对各自新前缀核对唯一 exe、运行头、EditorUi、Renderer 正式角色、配置、包摘要及 ABI、[四项授权输入](../../../../Assets/README.md#forward-参考场景)、用户说明与许可。实际集合应来自本次消费者，禁止按历史数量或 product 标记漏检。
- [x] 4.3 在独立副本留出一个按需角色缺项，另一配置保留同名包。验证安装失败能定位缺项，恢复后在新前缀完整安装。按输入等价性复用既有配置拒绝对照，核对开发工具、SDK、系统 loader、验证层、缓存和未授权输入均未混入。
- [x] 4.4 更新[双端安装说明](../../../../Docs/Build.md#runtime-install)与随包 Readme，核对安装命令、相对路径、配置用途、系统依赖和可写位置。用完整搬移副本从无关目录核对环境独立性，确认实际导入和运行时加载来源。

## 5. A · 在安装副本验证用户流程与成本

- [x] 5.1 按[产品基线增量](specs/project-baseline/spec.md)在两配置分别检查默认、显式 GL 和 Vulkan 的启动、真实窗口呈现与正常退出，覆盖可见和隐藏入口。记录程序、GPU、驱动、有效窗口及各自回执。可复用同一候选的后续采样证明隐藏路径，不能用轮询次数代替呈现。
- [x] 5.2 受控核对无 Vulkan loader 时默认和显式 GL 可用、显式 Vulkan 退出 1 且保留首因。按实际受影响边界核实基础 UI 缺失、场景角色缺失和另存失败的诊断、状态保留与恢复。优先复用匹配的[既有交付证据](../2026-12-12-deliver-rebuildable-opengl-runtime/tasks.md#m4-exit)，不改全局驱动环境。
- [x] 5.3 在可写 Release 副本以两个后端分别执行打开、物理受光、改灯、另存、退出、重启和重开。核对前后有效画面、保存值、资产引用、实际文件位置及四份原件摘要，保留本次真实编辑回执。
- [x] 5.4 核对三路径与三种 AA 的九组实际支持。按[T07 画质门槛](../2026-12-14-verify-opengl-vulkan-rendering-parity/design.md#quality)复核匹配见证，GL 换卡或实际输入变化时重取受影响结果。至少核对主 View、正常票据、历史相位、工作量、HDR、D32、视口和含 UI 窗口。失配或降档组单列，排除额外读回对计时的影响。
- [x] 5.5 在同一张 RTX 4080 Laptop 上运行[六组固定输入](design.md#cost)。每组 120 个合格预热、240 个合格样本，逐端核对实际栅格、Shader 内容、灯集、扩展占比、Froxel 退路与原生同步条件。错卡、错工作量或缺少合格输出时记录首因，恢复后只重跑受影响组。
- [x] 5.6 从原始报告复算 CPU、提交、GPU、呈现各自有效数及 median/p95，按宿主轮次对账等待，核对实际绘制、分配、上传、绑定和显存来源。说明能归因的差异及限制，不以异卡、缺样或历史关闭同步的 GL 报告代替同卡测量。保存可复测的输入、命令、结果摘要及原报告身份。
- [x] 5.7 更新两端实际支持矩阵并复核[离线说明](../../../../Runtime/Runtime.md)。逐项标明能力下限、实机、受控、复用、失败与未验证范围。若说明或通知随包变化，重新安装并核对最终副本，验证程序、Shader 和资产未变后复用有效结果。

## 6. A/B · 交接、独立审查与整改

- [x] 6.1 A 汇总变更、消费者、输入清单、实测和限制。运行 `openspec validate measure-and-deliver-vulkan-runtime --strict`、`git diff --check`，核对新增文件、文档及链接。在[实时问题单](review-signed.md)登记候选，依据[审查档位](../../../../Docs/Iteration/AgentModels.md#review-tier)和[当前映射](../../../../Docs/Iteration/AgentModels.md#model-mapping)建议档位及设备误选、计时错归和安装漂移风险，交维护者调度 B。
- [x] 6.2 B 按[独立审查流程](../../../../Docs/Iteration/Workflow.md#handoff)核对候选、合同及直接消费者，补齐本轮涉及的完整第一方文件注释。记录版本、实际配置或待确认状态、稳定 CR 编号、证据与范围，仅确认 B 首审项。
- [x] 6.3 A 按 CR 整改并自检，保留 B 注释，逐项记录修正、重建或复用依据与结果。没有修正时注明依据，仅确认 A 字段，交维护者调度复核。
- [x] 6.4 B 独立核对最终输入、每项整改和注释，明确正确性、可读性及签收结论。未通过沿原编号退回，B 签收前不进入最终验证。

## 7. A · 签收后最终验证与同步

- [x] 7.1 核对签收版本、构建、程序、资源、运行和读回身份一致。保存问题单原件和仅重定位链接的可追溯副本，在本文件记录建议及实际档位、CR、注释、证据和限制。代码或构建输入若发生变化，交回 B 复核。
- [x] 7.2 执行最终 OpenSpec verify，逐项核对四份增量及设计。使用签收的搬移候选在两端原生确认优先独显、正常场景呈现、提交统计和关闭，按等价性复用其余回执。未满足同卡成本、设备拒绝或完整交付时保持待验收。
- [x] 7.3 验证通过后仅同步本 change 的四份增量，复核 Vulkan 修改项的既有场景和原 OpenGL 条款。运行 `openspec validate --all --strict`，确认任务、签收留存、链接和主规格匹配。后续移动、归档核查、问题单恢复及 D18 出口按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)执行，移动后记录实际结果，全部出口满足后方按[封存步骤](../../../../Docs/History/Initial.md#initial-close)切换入口。

## A · 实施记录

<a id="a-inputs"></a>
### D18-T08 · 候选与取样约定

2026-12-14，从 [T07 签收](../2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#final-verify)后的 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9` 开始。无暂存及已跟踪文件差异，未跟踪的 8 份文件均为本 change。[起点清单](../../../../build/artifacts/d18-t08/start.json) 的 SHA-256 为 `e80b3cc7b7b106d3a7ec9db98e5f9b1579cfeca53c3ef88b606e312fcb5942d1`。OpenSpec 1.13.2，CMake 3.30.0-rc4，VS 2022 x64 MSVC 14.44.35207，Windows SDK 10.0.26100.0。正式安装使用独立空构建树和静态运行库，开发检查与原始记录仅放在 `build/artifacts/d18-t08/`。

- Windows 11 家庭版中文 x64 10.0.26300。[系统清单](../../../../build/artifacts/d18-t08/devices.txt)有 Intel UHD 32.0.101.6129、RTX 4080 Laptop 32.0.16.2101 和虚拟显示设备。以实际渲染适配器和节点为准。默认 GL、指定 GL 及 Vulkan 均需确认 RTX，错误分配核显必须拒绝，T07 的 Intel GL 只作历史资料。排序、仅核显、全部拒绝与丢失按受控边界验证。
- 固定[六组成本条件](design.md#cost)。同一 Release 搬移候选与系统启动周期，GL 间隔 1、Vulkan FIFO，隐藏真实窗口 656×440，三路径各 None，合格预热 120、采样 240。先以[原判据](../2026-12-14-verify-opengl-vulkan-rendering-parity/design.md#quality)核对九组支持、同票据 UI 与角色。先配对再比较，实得区域、质量、设备或 GPU 证据缺失时只登记实际范围。

### 设备优先级

[排序检查](../../../../build/artifacts/d18-t08/Check.cpp)用两张同名、不同 LUID 的候选验证性能倒序、同级稳定顺序、组内排名缺项、独显高于核显和未知项，保留原编号与实际尝试序号。[本机回执](../../../../build/artifacts/d18-t08/policies.log)中系统原序 0、1 对应 Intel 和 NVIDIA，高性能序为 1、0。额外同名设备无法核实类别，不作核显退路。独立 WGL 启动读取 [NVIDIA 上下文](../../../../build/artifacts/d18-t08/wgl.txt) LUID 87156、节点掩码 1，与本周期系统清单匹配。

- [PE 复算](../../../../build/artifacts/d18-t08/pe.txt)核对两个最终程序的两项高性能导出均为 1。导入表为 OPENGL32、dxgi、bcrypt、GDI32、KERNEL32、USER32、SHELL32、IMM32。[默认 GL](../../../../build/artifacts/d18-t08/product-Release/deferred-none-default/out)、[显式 GL](../../../../build/artifacts/d18-t08/product-Release/deferred-none-opengl/out)、[Vulkan](../../../../build/artifacts/d18-t08/product-Release/deferred-none-vulkan/out) 均实际选择 RTX 4080 Laptop，LUID 87156、节点掩码 1。设备原编号由该进程的实际枚举给出，跨运行不要求相同。
- [受控输入](../../../../build/artifacts/d18-t08/Controls.py)和[回执检查](../../../../build/artifacts/d18-t08/TestGate.py)沿用本轮库和真实窗口。复用合格 NVIDIA 句柄模拟多候选，仅验证控制流。2 号先尝试，受控普通拒绝后 1 号成功，两次拒绝后 0 号成功。全拒绝保留 2 号首因，无可用候选和两类丢失停止。GL 分别注入 LUID 不匹配、空表、仅核显、未知分类和查询失败。错卡未发布 Ready，诊断保留程序路径。模拟无加载入口时 GL 两种启动成功，显式 Vulkan 退出 1。帮助、非法与重复后端分别返回 0、2、2。见 [policy.log](../../../../build/artifacts/d18-t08/policy.log)。未改系统驱动及用户偏好，未宣称硬件故障或其他机型实测。

### 双配置安装

- 使用 [Build 中的交付配置](../../../../Docs/Build.md#runtime-install)和独立的 `build/artifacts/d18-t08/product`，MSVC 静态运行库，分别构建 [Debug](../../../../build/artifacts/d18-t08/product-Debug.log) 和 [Release](../../../../build/artifacts/d18-t08/product-Release.log)。起初在空目录按目标生成依赖库，再构建 Physara。核对 [Debug 清单](../../../../build/artifacts/d18-t08/manifest-Debug.json)、[Release 清单](../../../../build/artifacts/d18-t08/manifest-Release.json)。每份 425 文件，1 exe、381 包、4 项参考输入、1 份使用指南、1 份来源索引和 37 份许可及通知文件。EditorUi 在运行头中单独登记。逐项验证包的内部摘要、ABI、印记及当前输出身份。
- 保留 [Vulkan 头文件快照](../../../../ThirdParty/README.md#vulkan-头文件快照)的 LICENSE.md 与两份许可正文，复查移植 MIT、GLFW、生成及嵌入内容。[安装检查](../../../../build/artifacts/d18-t08/Install.py)排除开发工具、驱动与未授权内容。缺项对照使用重定位生成安装脚本和已核对程序的独立副本。临时硬链接受限，改用文件复制，未改原构建树。保留 Debug 同名文件，Release 缺 BloomPrefilter 时 [安装中止](../../../../build/artifacts/d18-t08/partial.log)。仅补回该包，用新前缀[恢复](../../../../build/artifacts/d18-t08/fixture.log)后与 Release 清单逐项相同。

### 提交、等待与显存

- [Runtime 提交调用](../../../../Runtime/Frame.cpp)直接取主机单调时差，接受的场景快照发布自己的值。取消在发布前返回，安全 UI 没有新的正常场景，交换失配在 [ObserveFrame](../../../../Runtime/Benchmark.cpp)拒绝。本轮用 [Receipt.cpp](../../../../build/artifacts/d18-t08/Receipt.cpp)在观察入口分别置空场景、改变票据、撤销交换标记，未改已执行的原生命令。两端票据 9–11 未入样，12 预热。受控 13–16 的提交值依次 0、2、0、2 ms，中位数 1、p95 为 2。仅作计数验证，不进入成本组。实际采样仍由同一轮次和交换票据决定，GPU 查询沿用原异步结算。
- Vulkan 关闭同步的[失败报告](../../../../build/artifacts/d18-t08/policy/deferred-none-vulkan/out)说明仅支持 FIFO，提交分布计数 0、分位为空。真实配对的 GL 交换间隔 1，Vulkan 呈现模式 FIFO 且交换间隔为空。两端 [CPU 工作五项及各分布独立复算](../../../../build/artifacts/d18-t08/Stats.py)相符，未把提交加回旧合计。
- DXGI 在有界 GPU 结算后、关闭前对 LUID 87156 的节点 0（掩码 1）分组查询进程 usage 与 budget。无可靠节点时 [Check](../../../../build/artifacts/d18-t08/Check.cpp) 验证两组不可用，不用零或逻辑池值替代。报告的物理显存仍标为不可用，读数只是一次系统记账。[采样文档](../../../../Docs/Build.md#runtime-benchmark)保留版本 1 旧字段含义。

<a id="a-measure"></a>
### RTX 4080 Laptop 实测

- 在 `build/artifacts/d18-t08` 运行 `python -B A1Pair.py matrix`、`python -B A1Quality.py`。复用 T07 的观察方法与授权输入配方，按本次静态 CRT、正式对象和库重新链接临时观察程序并重跑两端。九份派生文档和资产索引 [inputs.json](../../../../build/artifacts/d18-t08/inputs.json) SHA-256 `9ea5477e2048efac31e12ab33487d568be415518e24f7c7a208966f6ded9ba97`。[九组有效工作与相位](../../../../build/artifacts/d18-t08/a1-matrix.json)及[21 组质量比较](../../../../build/artifacts/d18-t08/a1-quality.json)匹配。每组 1061 点，HDR 和 TAA 最大差 0.0005493164，D32 一致，视口及窗口至多差 1 码，超限 0。独立显示线性误差最大 0.002428，GL 背缓冲复制全幅最大差 0。
- 单预热的首次观察仍有冷上传，不能直接与稳态比较。保留原结果并在两端各路径额外观察 8 个连续样本，用最后一笔正常票据核对。1061 点的 HDR、D32、视口及窗口与原观察相同。四个额外读回使图多 4 个 Pass，GL 另有 3 次绑定，Vulkan 另有 9 道屏障。其余原生计数逐项匹配，观察、同步和复制不进入正式成本。
- 在同一系统启动周期，Windows 电源计划 Razer Cortex Power Plan，屏幕包括 2560×1440 与 1920×1080，未锁频或隔离系统负载。实得两端均为 RTX 4080 Laptop、驱动 621.01，LUID 87156、节点掩码 1。复制已核对的搬移 Release 到独立可写目录，在其 Assets/Scenes 只追加派生文档。按[预登记命令](design.md#cost)执行 [Measure.py](../../../../build/artifacts/d18-t08/Measure.py)，每组独立进程。实得画布 640×363，矩形 (78,0,484,363)，三灯、12 个可见 Primitive，扩展占比 0，使用 Froxel 的两路无溢出。GL 间隔 1，Vulkan FIFO。
- 下表为毫秒的 median / 最近秩 p95。每行 120 个合格预热，240 个合格采样，四类有效数均为 240，GPU 全部 Ready。各组在采样段另有 239 次节奏等待、0 次槽忙等待。最后列为节奏等待总毫秒，与交换区间分开。

| 路径 | 后端 | CPU 工作 | 主机提交 | 整图 GPU | 呈现调用 | 节奏等待 |
|---|---|---|---|---|---|---|
| Forward | GL | 2.50545 / 3.59390 | 0.05550 / 0.13250 | 0.44749 / 0.45261 | 0.02845 / 0.08680 | 13264.09 |
| Forward | Vulkan | 1.57735 / 2.12610 | 0.11550 / 0.24670 | 0.50202 / 7.18166 | 0.08200 / 0.58890 | 11964.09 |
| Forward+ | GL | 3.53980 / 4.67270 | 0.04070 / 0.18720 | 2.70080 / 8.18278 | 0.02900 / 0.04170 | 13167.42 |
| Forward+ | Vulkan | 3.06475 / 3.81460 | 0.10690 / 0.20770 | 1.92573 / 12.50022 | 0.08065 / 0.59810 | 11947.13 |
| Deferred | GL | 4.23220 / 5.46960 | 0.04665 / 0.20210 | 2.95270 / 8.30362 | 0.02900 / 0.13050 | 13191.65 |
| Deferred | Vulkan | 3.02010 / 3.81800 | 0.11570 / 0.27690 | 2.10011 / 9.16547 | 0.08060 / 0.48960 | 11936.65 |

| 路径与后端 | 每帧 Draw / 绑定 / 屏障 | 每帧上传次数 / B | 图池峰值 B | 末次进程 local / nonLocal B |
|---|---|---|---|---|
| Forward GL | 10 / 51 / 0 | 6 / 17650 | 10485204 | 59232256 / 24940544 |
| Forward Vulkan | 10 / 40 / 79 | 6 / 17650 | 6767604 | 67637248 / 60751872 |
| Forward+ GL | 10 / 55 / 0 | 10 / 2181146 | 10485204 | 63754240 / 28086272 |
| Forward+ Vulkan | 10 / 40 / 83 | 10 / 2181146 | 6767604 | 67637248 / 60751872 |
| Deferred GL | 13 / 89 / 0 | 10 / 2181146 | 16990164 | 70963200 / 32280576 |
| Deferred Vulkan | 13 / 56 / 107 | 10 / 2181146 | 10020084 | 71569408 / 60751872 |

**A2 按 CR-006 复算 A1 原始数据。** 六组每帧 Dispatch、普通纹理存储新建和普通缓冲存储新建均为 0。下表为每组 240 个采样帧的**累计量**。上传操作、字节数与上传块新建、重借是不同计数。Vulkan [Packet::Upload](../../../../RHI/Vulkan/CommandBuffers.cpp) 使用专用 Write 缓冲，实际调用 vkCreateBuffer，单列在 uploadChunksAllocated。[普通缓冲计数](../../../../RHI/Vulkan/Buffer.cpp)不含这些块。[GL 上传池](../../../../RHI/OpenGL/Upload.cpp)重借计入 uploadChunksReused。

| 路径 | 各端上传次数 / B | GL 上传块新建 / 重借 | Vulkan 上传块新建 / 重借 |
|---|---|---|---|
| Forward | 1440 / 4236000 | 0 / 0 | 240 / 0 |
| Forward+ | 2400 / 523475040 | 0 / 480 | 720 / 0 |
| Deferred | 2400 / 523475040 | 0 / 480 | 720 / 0 |

仅凭分配次数不能确定耗时成因。各次预算 local 11772362752 B、nonLocal 16216535040 B。GL 即时执行落在图执行内，提交另设完成观察。Vulkan 在队列提交还处理同步，绑定与屏障按各自原生操作计数。相同 Draw 与上传下，三组 Vulkan CPU 工作中位数较低，提交和呈现中位数较高。GPU 的中位数关系随路径改变，Vulkan 三路 p95 均高于 GL。现有证据不能单独归因于驱动、G0 查表或特定屏障，也不能从含节奏等待的运行推断峰值帧率。每组仅一次测量，未作优化收益承诺。

[复算汇总](../../../../build/artifacts/d18-t08/cost.json) SHA-256 `3704ab7d12638d417d0449d1739e45981aaca466927b8a5e534f4263be2f697a`，记录各组起止票据、原始报告摘要、分阶段等待、工作量、资源和预算。原始数据在 [measure](../../../../build/artifacts/d18-t08/measure/) 中按路径及后端分组。

<a id="a-delivery"></a>
### 搬移、编辑与支持范围

- [启动与模块记录](../../../../build/artifacts/d18-t08/Ui.py)来自安装副本，路径含中文和空格。每次在独立工作目录启动，使用新的本地数据和临时路径，PATH 仅含 Windows 系统目录。两配置均逐项运行无参数、显式 GL 和 Vulkan。可见窗口 1280×720，均正常关闭，见 [Release 默认](../../../../build/artifacts/d18-t08/ui4/default/)、[Release 显式](../../../../build/artifacts/d18-t08/editing/) 与 [Debug 三入口](../../../../build/artifacts/d18-t08/visible-debug/)。只用对准测试进程窗口的有效观察，早期焦点与截图调试不计入。
- 两端均为 RTX 4080 Laptop，驱动 621.01。可见窗口模块记录中，GL 未加载 Vulkan，Vulkan 使用系统 System32 的 vulkan-1.dll。另见本机 Nahimic 模块及 Vulkan 下的 OBS 图形钩子。未发现工作树、构建树或 SDK 库依赖。没有停用系统组件或到另一台裸机验证。
- 隐藏窗口均为 656×440，默认 / GL / Vulkan 顺序下，[Release 原参考场景](../../../../build/artifacts/d18-t08/installed/)的正常呈现样本票据分别为 216 / 220 / 238。[Debug 短启动](../../../../build/artifacts/d18-t08/installed-debug/)之外，再以已核对的副本只添加 deferred-none，[Debug 场景样本](../../../../build/artifacts/d18-t08/debug-frames/)分别为 72 / 73 / 83。均为原生 LUID 87156、节点掩码 1，退出 0。逐次命令及环境见各目录 invocation.json。
- [编辑回放](../../../../build/artifacts/d18-t08/Edit.py)对两个可写 Release 副本分别打开 ForwardReference，切至物理受光，修改方向光 96 → 48 lx，另存至各自 bin/Release/Assets/Scenes 下的 Light-opengl.scene.json 与 Light-vulkan.scene.json。两文件 SHA-256 同为 `b1b836d993deb1f469e23f8586e22b0166d9b2926aefa9a50ed876945418debf`。退出后另起进程重开，[GL](../../../../build/artifacts/d18-t08/reopen/opengl/value.png)和 [Vulkan](../../../../build/artifacts/d18-t08/reopen/vulkan/value.png) 的 Intensity 均为 48。原灯名保持不变。模型路径、scene 0、sourceVersion 和环境引用及设置不变，四项原件摘要相符。
- 以各自 editing 下 lit.png、changed.png 和 reopen 下 restored.png 对照。两端客户区 (343,510) 的 RGB 均由 (49,52,51) 变为 (36,38,37)，(760,510) 由 (53,56,56) 变为 (40,43,43)，重开均保持修改值。(639,565) 始终为 (247,191,136)。编辑截图仅核对用户可见行为，画质依据仍为独立读回。
- [故障回执](../../../../build/artifacts/d18-t08/failures.log)在两份副本中分别只留出 EditorUi 或 StaticForwardIbl 缺项。两后端前者无法启动，后者在首需路径上报告缺包，采样退出 1、无合格样本且完成关闭。完整安装可重新成功。GL 另存目标为同名目录时[保留原路径与未保存状态](../../../../build/artifacts/d18-t08/editing/opengl/denied.png)，改用可写名称后成功。无 Vulkan 入口仅在受控进程验证，见 [Vulkan 首因](../../../../build/artifacts/d18-t08/policy/9-vulkan/err)及 GL 对照 15、16。
- 对照 D17-T05 的 `471e480`，配置检查、安装相对路径拒绝逻辑、View 的路径失败处理、交互改选和文档写入合同未改。沿用 [D17 安装拒绝与交互改选恢复](../2026-12-12-deliver-rebuildable-opengl-runtime/tasks.md#m4-exit)限定证据。未重做动态 CRT、未生成配置、自定义不兼容布局或交互式缺包改选。实测、受控和未覆盖范围见[支持矩阵](../../../../Docs/Build.md#backend-support)。
- 最后补充[离线 Readme](../../../../Runtime/Runtime.md#start)的实际选卡检查命令，参数已对照两端 Release 运行回执。[重新安装](../../../../build/artifacts/d18-t08/FinalInstall.py)到空前缀 `build/artifacts/d18-t08/final/<配置>`。逐文件复核 [Release](../../../../build/artifacts/d18-t08/final-Release.json) 和 [Debug](../../../../build/artifacts/d18-t08/final-Debug.json)，均仅 Readme.md 有变。程序、包、许可、参考资产与搬移候选完全一致，沿用对应执行证据。

<a id="a1-handoff"></a>
### 2026-12-14 · A1 交接

- [当前问题单](review-signed.md)已登记首交。建议 B 采用 [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，交接时映射 [GPT-6.3 Astra / max](../../../../Docs/Iteration/AgentModels.md#model-mapping)。实际调度由维护者决定，B 的审查、注释和签收均待完成。
- 基准及工作环境见[起点](#a-inputs)。无暂存，工作树 18 份已跟踪改动含本单，未跟踪 10 份含本 change。[A1 清单](../../../../build/artifacts/d18-t08/A1.json) SHA-256 `60be6a4754ef130bcc3b0f7fcb36e82a76a82b8b0ff26ba26e752cb37010362d`。source 列出除活动 tasks 与问题单外的 26 份差异输入。files / installs / runs 登记 2646 份证据摘要、4 份安装和 78 次执行。各配置均核对链接命令、10 个 Runtime 对象、26 个静态库、私有运行头、正式程序、全部运行包和实际副本。仅工作包内的临时工程链接观察与故障入口，正式程序不含这些入口。
- 首审改动文件前，在根目录运行 `python -X utf8 -B build/artifacts/d18-t08/Evidence.py`。此命令只读核对基准、源码、构建产物及回执。注释后可加 `--artifacts` 仅核对 A1 留存，不能据此证明已改源码。核对变动另用 `git diff HEAD` 和 `git ls-files --others --exclude-standard`，保留本轮问题单及原始结果。
- 原生窗口从 [GraphicsAdapter](../../../../Platform/GraphicsAdapter.cpp) 对照 [GL 实得身份](../../../../Platform/OpenGLDeviceHost.cpp)、[Vulkan 逐候选回滚](../../../../Platform/VulkanDeviceHost.cpp)和 [DeviceHost](../../../../Platform/DeviceHost.cpp)。关注系统覆盖请求、缺少可靠排名、核显资格及失效终止。用 [TestGate](../../../../build/artifacts/d18-t08/TestGate.py) 对照 policy 各进程的预期与原始 err。
- 沿 [Frame](../../../../Runtime/Frame.cpp) → [统计发布](../../../../Runtime/FrameStatistics.cpp) → [采样结算](../../../../Runtime/Benchmark.cpp) → [报告](../../../../Runtime/BenchmarkReport.cpp)核对票据与等待。见[同卡成本](#a-measure)和 [Stats](../../../../build/artifacts/d18-t08/Stats.py)。检查读回工作未进入正式成本，提交没有重复累计，显存记账与逻辑资源分列。
- [安装规则](../../../../Runtime/CMakeLists.txt)、[第三方接入](../../../../ThirdParty/CMakeLists.txt)与[离线通知](../../../../Runtime/RuntimeNotices.md)按[交付记录](#a-delivery)核对。Release 程序 SHA-256 `428904534aa599c5d70aad2059642ab03a0123902891e48844cabff460af956d`，Debug 为 `f10e83f09a946a89997455b28f0938237f46c78482d350731a1dae3c1546f947`。实测范围仅限[已登记条件](../../../../Docs/Build.md#backend-support)。

A1 本地自检已完成。只读清单复核通过，`openspec validate measure-and-deliver-vulkan-runtime --strict` 通过，`openspec validate --all --strict` 为 58/58，`git diff --check` 无错误。另查 10 份未跟踪文件的编码及空白，核对本 change 与 6 份关联文档的 440 处本地链接及锚点，无缺项。Git 提示部分工作树文件后续转换换行符，未作批量改写。交由维护者调度 B 执行 6.2，尚未执行签收后的最终验证、同步、归档或 D18 出口。

<a id="b1-review"></a>
## 2026-12-14 · B1 独立首审与注释

已核对 [A1 交接](#a1-handoff)及其 26 份差异输入。B1 通读并补充 11 份 C++ 和 3 份 CMake 文件的注释，未修改行为。实跑隐藏窗口准入对照，复算六组 1440 个样本和 21 组画质对照，核对两配置安装。实际审查档位、模型和推理级别待维护者确认。[问题单及证据](review-signed.md#b1-evidence)登记 CR-001–008，含 3 项 P1 和 5 项 P2。选卡准入、诊断和交付记录仍需整改，未签收。下一步由维护者调度 A 执行 6.3。

<a id="a2-correction"></a>
## 2026-12-14 · A2 整改与自检

### 输入与实现

首审退回 CR-001–008，3 项 P1、5 项 P2。接手时按 [B1 问题单](../../../../build/artifacts/d18-t08/A2/B1-CodeReview.md)复算 26 份源码合并摘要 `35577c2f82df05ebfa3e4aba9b7299bdd1dcc342d7836c2b0e51a3183c5fa475`，并运行 A1 的 `Evidence.py --artifacts` 确认原 2646 项摘要、78 次执行及 4 份安装。保留 B1 的注释，在受影响位置同步说明。A2 的构建、受控输入及回执独立保存在 `build/artifacts/d18-t08/A2/`，下列脚本从该目录以 `python -X utf8 -B` 运行。

- CR-001 在 [Vulkan 原生 Failure](../../../../RHI/Vulkan.hpp) 标出已证实的能力不足，由 [Profile](../../../../RHI/Vulkan/Profile.cpp)、[图像组合检查](../../../../RHI/Vulkan/Capabilities.cpp)和[窗口协商](../../../../Platform/VulkanSwapchain.cpp)在条件判定处给出。未标记的失败默认终止。只有初次准入把能力拒绝映射为 UnsupportedContext。[候选循环](../../../../Platform/VulkanDeviceHost.cpp)先撤销已创建的链、时间线和设备，再决定是否继续。不改公共 RHI、在途退休、建链暂停或换代协议。
- CR-002、005 保留原始枚举及 LUID。Vulkan 与 DXCore 的硬件类别冲突时报告双方并停止。仅过滤到 CPU 等非目标类型时保留首项原编号、设备名和类型。实际尝试过硬件后沿用硬件拒因。过滤阶段不增加尝试次数。
- CR-003、004 [系统清单](../../../../Platform/GraphicsAdapter.cpp)区分已排除项、未分类项、空表及查询失败。未分类项若可能是更优独显，或会令组内排名退回原序并改变首选，则拒绝。[WGL 身份查询](../../../../Platform/OpenGLDeviceHost.cpp)保留操作、目标和实得身份，读数失败不报告伪造的 LUID。[错误域](../../../../Engine/Core/Error.hpp)和[宿主诊断](../../../../Platform/DeviceHost.cpp)区分 Win32、HRESULT、GLFW、GL 和 Vulkan。
- CR-006 对 [A1 成本表](#a-measure)按原始行重算上传块分配及重借，保留原票据、统计分布和报告。CR-007、008 修正[离线指南](../../../../Runtime/Runtime.md#view)和[头文件署名](../../../../Runtime/RuntimeNotices.md)，源码快照和上游许可正文未改。

### 选卡与拒绝证据

[B1 衍生输入](../../../../build/artifacts/d18-t08/A2/Cases.py)按当前源文件生成临时宿主副本，`cmake --build obs --config Release --target ReviewSelection` 重新链接 A2 库。执行 [Selection.py](../../../../build/artifacts/d18-t08/A2/Selection.py)，[30 项结果](../../../../build/artifacts/d18-t08/A2/selection.log)符合预期。0、10 以本机原生设备启动。其它用例只替换相关清单、能力或调用结果。合格物理句柄、窗口、回滚及重启走实际宿主。用例编号只在 A2 的 selection 目录内解释，0–5 和 10–14 对应 B1 原输入。

| 用例 | 区分的结果 |
|---|---|
| 1、8、9、33、34 | 时间线内存不足、设备丢失、表面丢失、能力查询内存不足、交换链内存不足均在 0 号停止。1、34 销毁已建设备后在同一进程重新创建并正常关闭，第二个 TRY 属于新宿主。 |
| 4、30、31、32、35 | 缺 depthClamp 或不支持 FIFO 可回退，性能倒序时先用 1，缺排名时先用 0。全拒绝保留第 0 号首因。 |
| 2、5、3、6、7 | 分类冲突有无后继均未尝试创建。仅 CPU 与空枚举分别诊断。CPU 后还有硬件时保留硬件的能力首因。 |
| 11、12、17、20–23 | 未确认高排名与已确认更高排名都阻止错卡。明确靠后、稳定原序和仅核显有成功对照。未分类可能改变原序及 DXCore 属性失败均可定位。 |
| 13–16、18、19 | 目标 LUID 7 与实得 87156、掩码 1 不符。GL 查询失败保留 1280，清单失败保留 HRESULT，空表、缺入口、零节点分开报告。13 清理后同进程重启成功。 |

另以 [Boundary.py](../../../../build/artifacts/d18-t08/A2/Boundary.py)驱动临时 Gate，链接十份正式 Runtime 对象，注入仅在 Platform 副本。[七组启动拒绝](../../../../build/artifacts/d18-t08/A2/boundary.log)均退出 1，未发布宿主或合格样本。正式 Vulkan 关闭同步的[拒绝报告](../../../../build/artifacts/d18-t08/A2/policy/deferred-none-vulkan/out)保持零样本。

### A2 构建、搬移与编辑

- [空树配置](../../../../build/artifacts/d18-t08/A2/config.log)沿用 [A1 工具与静态 CRT](#a-inputs)，将构建目录改为 `build/artifacts/d18-t08/A2/product`。首次沙箱并行构建卡在 MSBuild 工作节点，停止该次专属节点后，以相同生成目录和编译设置在外部重试。分别执行 `cmake --build product --config <配置> --target Physara --parallel 10 -- /nr:false`，构建 [Release](../../../../build/artifacts/d18-t08/A2/product-Release.log) 和 [Debug](../../../../build/artifacts/d18-t08/A2/product-Debug.log)。[PE 复查](../../../../build/artifacts/d18-t08/A2/pe.txt)两项高性能导出均为 1，无 Vulkan 加载器导入。临时 Reference 的 [MSVC C4819](../../../../build/artifacts/d18-t08/A2/observers.log) 来自上游 FilamentDisplay.hpp 的本机代码页提示，未改上游输入，参考输出与 A1 相符。
- 用 [Deploy.py](../../../../build/artifacts/d18-t08/A2/Deploy.py) 安装到各自空前缀 `A2/final/<配置>`。首次要求旧包摘要全同的比对失败。[编译器指纹](../../../../Engine/Shader/CMakeLists.txt)包含 B1 补注释的 ThirdParty/CMakeLists.txt 全文件摘要。改为核对每个包的来源与自身完整性，并逐包与 A1 对比载荷、ABI 及其余元数据。两份安装各 425 文件，两配置全部 381 个包分别仅 compilerFingerprint 与 contentHash 字段及随之更新的封包摘要改变。只复用实际等价的输入，不混用 A1 与 A2 的包。四项资产及所有许可原文均未变，含 Vulkan-Headers 的 LICENSE.md、Apache-2.0.txt、MIT.txt。其余变化只有程序、Readme.md 和 Licenses/RuntimeNotices.md，后两份与各自源码逐字节一致。
- [Release 清单](../../../../build/artifacts/d18-t08/A2/manifest-Release.json)对应程序 SHA-256 `191b793a83877eb88de39e56f98ef4523f7eb42f9a63fc1530ae22e123199c28`，[Debug 清单](../../../../build/artifacts/d18-t08/A2/manifest-Debug.json)对应 `0b23d2551fdb74538803d135a05970977137e6e8cbbb6d9f68c8e591ecc7d2af`。各自完整复制到 `A2/搬移 验证/<配置>`，按 [A1 相同隔离条件](#a-delivery)从独立工作目录运行。默认、显式 GL、Vulkan 均核实 RTX 4080 Laptop。隐藏窗口[Release 原参考场景](../../../../build/artifacts/d18-t08/A2/installed/)正常票据依次为 281、246、271，[Debug 派生场景](../../../../build/artifacts/d18-t08/A2/debug-frames/)为 81、91、82，均正常退出。
- [Debug 可见入口](../../../../build/artifacts/d18-t08/A2/visible-debug/)与 Release 可见入口均重新实跑。实际菜单中 GL 关闭同步后显示 [Effective interval 0](../../../../build/artifacts/d18-t08/A2/visible/default/off.png)，重新开启后为 [1](../../../../build/artifacts/d18-t08/A2/visible/default/on.png)。Vulkan 关闭请求被拒绝时[菜单同时保留 FIFO 及拒因](../../../../build/artifacts/d18-t08/A2/visible/vulkan/off.png)。可见进程仍观察到本机 Nahimic 模块及 Vulkan 下的 OBS 钩子。
- 在 Release 两个可写副本分别[打开并改灯](../../../../build/artifacts/d18-t08/A2/editing/)、另存和[重启重开](../../../../build/artifacts/d18-t08/A2/reopen/)。两端保存的 48 lx、文档摘要、模型及环境引用、四份原件和三处画面见证与 [A1 记录](#a-delivery)逐项相符。GL 拒写后的重试也成功。
- 沿用 A1 的受控无 loader、语法拒绝、缺包、错误提交票据等专项检查。对应的加载、参数、资源定位和统计判定逻辑未改，A2 复查其直接消费者、包集合及真实成功路径。多独显、仅核显与原生故障仍为受控流程，未扩大到其它硬件或外部发布。

<a id="a2-cost"></a>
### A2 同卡复测

从 A2 路径重建临时观察程序和实测输入。在工作包 A2 目录运行 `python -B Native.py Release`，依次复核正式入口、单独观察、九组路径与 AA 配对及稳态对照。[21 组质量数据](../../../../build/artifacts/d18-t08/A2/a1-quality.json)与 A1 逐项相同，均为 1061 点、零超限。沿用首交脚本的 a1 子目录名，本次读回和装载的包均来自 A2。观察产生的额外图工作只在对照中出现。

待构建和其它测试进程结束后执行 `python -B Measure.py measure`、`python -B Stats.py`、`python -B Uploads.py`。同一 RTX 4080 Laptop、621.01、LUID 87156、节点掩码 1，未锁频或隔离系统负载，沿用[固定成本条件](design.md#cost)。GL 间隔 1、Vulkan FIFO，画布 640×363、有效区域 (78,0,484,363)，三灯、12 个可见 Primitive。每行预热 120，采样 240，四类有效数均为 240。各 239 次节奏等待，0 次槽忙等待。下表为毫秒的 median / 最近秩 p95，节奏列为累计毫秒，末列为结束时进程 local / nonLocal 字节。

| 路径 | 后端 | CPU 工作 | 主机提交 | 整图 GPU | 呈现调用 | 节奏 | 进程记账 |
|---|---|---|---|---|---|---|---|
| Forward | GL | 2.77305 / 3.84490 | 0.06065 / 0.16820 | 0.44800 / 0.45261 | 0.02830 / 0.03500 | 13119.35 | 59232256 / 24940544 |
| Forward | Vulkan | 1.57045 / 1.95590 | 0.11020 / 0.22010 | 0.50202 / 4.04563 | 0.08065 / 0.17480 | 11974.67 | 67637248 / 60751872 |
| Forward+ | GL | 3.99900 / 5.08420 | 0.04110 / 0.21520 | 2.70848 / 9.92563 | 0.02910 / 0.06580 | 13169.77 | 63754240 / 28086272 |
| Forward+ | Vulkan | 2.91170 / 3.69420 | 0.10340 / 0.23100 | 1.92658 / 11.02736 | 0.07910 / 0.55060 | 11948.72 | 67637248 / 60751872 |
| Deferred | GL | 4.82920 / 6.07690 | 0.04190 / 0.18020 | 3.00851 / 10.36288 | 0.02900 / 0.04740 | 12982.48 | 70963200 / 32280576 |
| Deferred | Vulkan | 3.13535 / 3.87370 | 0.12260 / 0.27080 | 2.10530 / 11.82182 | 0.08100 / 0.58150 | 11945.39 | 71569408 / 60751872 |

[原始执行](../../../../build/artifacts/d18-t08/A2/measure/)和[复算摘要](../../../../build/artifacts/d18-t08/A2/cost.json)对应本次程序。摘要 SHA-256 `ec498d36850db0ad170a4eac2d0e389408290e211782cabe29b4da1b63b94155`。两端 Forward 与 Forward+ 票据均为 130–369，Deferred 为 133–372。原生操作、[上传块新建及重借合计](../../../../build/artifacts/d18-t08/A2/uploads.json)、图池高水位、Froxel 和适配器预算与修订后的 A1 原始结论一致。Vulkan 三路 CPU 工作中位数较低，主机提交、呈现中位数和整图 GPU p95 较高。GPU 中位数随路径改变。新一轮未隔离驱动、分配与调度影响，不据此推断优化收益或普遍优劣。

<a id="a2-handoff"></a>
### A2 交复核

基准仍为 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9`，无暂存。23 份已跟踪差异及 10 份未跟踪输入含活动问题单与 tasks。除这两份交接文档外，[A2 清单](../../../../build/artifacts/d18-t08/A2/A2.json)登记 31 份差异输入、2649 项证据摘要、58 次进程记录、另 30 项宿主用例和 4 份安装。清单 SHA-256 `9411e51c10b2bfdc05cdf751bf1924f9c18ee03af2faa12dcabb840cdd7c4144`。B 修改前从根目录执行 `python -X utf8 -B build/artifacts/d18-t08/A2/Evidence.py`。加 `--artifacts` 仅校验原始证据。首审后新增检查范围为 Engine/Core/Error.hpp、Platform/VulkanSwapchain.cpp、RHI/Vulkan.hpp、RHI/Vulkan/Profile.cpp、RHI/Vulkan/Capabilities.cpp 及对应的首错、资格和关闭消费者。维持 X 档建议，实际配置待 B 登记。

A2 只读复查通过。已在当前问题单逐项登记 CR-001–008 的修正、重建与验证结果。B1 注释覆盖和首审结论保留，8 项 B 复核勾选均为空。本 change 严格校验及全量严格校验 58/58 通过，`git diff --check` 无错误，10 份未跟踪文件格式正常。本 change 和 6 份关联文档的 597 处本地链接与锚点可定位。交维护者调度 6.4。未做最终 verify、规格同步、归档或 D18 出口。

<a id="b2"></a>
## 2026-12-14 · B2 独立复核 A2

按 [A2 交接](#a2-handoff)核对 31 份差异输入及登记证据，重放 30 项宿主用例与 7 项运行时拒绝，另做 9 项对照和搬移 Release 双端短采样。CR-001、003–008 通过。**CR-002 仍未通过**。原高优先级冲突已拒绝，但仅在低优先级 Intel 条目注入类别冲突也会阻止已核实的 RTX 首选进入准入检查。见[用例 41、42 及整改要求](review-signed.md#b2-conflict)和[B2 复核记录](review-signed.md#b2-recheck)。

B2 核对新增的 5 份第一方文件及已有消费者，在 9 份 C++ 文件补充注释，未修改行为。实际档位、模型及推理级别待维护者确认。未签收，6.4 保持未完成，交维护者调度 A 继续修正 CR-002。

<a id="a3"></a>
## 2026-12-14 · A3 整改 CR-002

### 冲突项只在可能改变首选时阻止继续

B2 的用例 42 说明，A2 在枚举中遇到任何冲突就返回，错误地阻止了更优且可核实的独显。[B2 原问题单](../../../../build/artifacts/d18-t08/A3/B2-CodeReview.md)及九份补注释文件已留存。接手时按 B2 算法复算 31 份路径合并摘要为 `4a19d549376d52d1c0f4d9cc86121719d696772b592b33c69ec07aff5c3823b3`。另用 A2 的 `Evidence.py --artifacts` 核对原始回执，结果相符。

- [Vulkan 选择](../../../../Platform/VulkanDeviceHost.cpp)在原表保留冲突项的编号、LUID 和名次，按原编号保存双方的身份诊断。冲突项本身不获准创建，也不占尝试序号。
- [优先级检查](../../../../Platform/GraphicsAdapter.cpp)借用[尚未尝试的有序区间](../../../../Platform/GraphicsAdapter.hpp)。GL 仍核对完整清单。Vulkan 在每次准入前检查当前首选，排除已明确拒绝的前缀。若把冲突项按独显或核显看待都不会改变首选，可以验证这张独显。成功后按警告保留较低优先级冲突。若冲突可能改变顺序，包括缺名次可能引起的整组换序，就停止并保留冲突及此前首个普通拒因。操作失败和丢失的终止路径不变。同步更新[选卡说明](../../../../Docs/Build.md#gpu-selection)。
- [46 项隐藏宿主检查](../../../../build/artifacts/d18-t08/A3/regression.log)均符合预期。按当前源码[重新生成](../../../../build/artifacts/d18-t08/A3/Generate.py) A2、B2 的注入点，使用 A3 Release 库重建 ReviewSelection 与 Gate。复测 30 项 A2 用例及 9 项 B2 对照，新增 7 项用于区分缺排名和拒绝后的分支。

| 用例 | 实际结果 |
|---|---|
| 36、37、[41](../../../../build/artifacts/d18-t08/A3/selection/41/out)、[42](../../../../build/artifacts/d18-t08/A3/selection/42/out) | 都只尝试 0 号并成功。41、42 使用本机物理枚举、名次和窗口。42 只改变次选 Intel 的系统类别，[警告](../../../../build/artifacts/d18-t08/A3/selection/42/err)保留冲突双方，RTX 仍为原 0 号、第一次尝试。 |
| 2、5、[40](../../../../build/artifacts/d18-t08/A3/selection/40/out) | 2、5 无法排除冲突项优先，零尝试。40 只尝试 0 号。它缺少 depthClamp，随后在 1 号冲突处停止，同时保留两条原因。 |
| [43](../../../../build/artifacts/d18-t08/A3/selection/43/out)、44、48、49 | 43 的末项缺名次，会影响两张独显的顺序，拒绝启动。44 给出末位名次后选择 1 号。48 和 49 中 0 号在两种顺序下都排第一。49 正常启动，[48](../../../../build/artifacts/d18-t08/A3/selection/48/out) 的 0 号被拒后不能再证明剩余首选，未继续尝试。 |
| 45、[46](../../../../build/artifacts/d18-t08/A3/selection/46/out)、47 | 0 号被拒后，45 在高于下一项的冲突处停止，46 允许已知更优的 1 号独显通过。47 连续两次普通拒绝后停止，[诊断](../../../../build/artifacts/d18-t08/A3/selection/47/err)保留两次尝试及冲突身份。 |

### 新候选与复核入口

1. 在 `build/artifacts/d18-t08/A3/` 按[原静态 CRT 条件](../../../../Docs/Build.md#runtime-install)单独配置 VS 2022 x64。按 [Seed.py](../../../../build/artifacts/d18-t08/A3/Seed.py) 核对并复用每配置 23 份输入未变的库、381 个包、对应印记及 15 份 ABI 记录，私有运行头由本次配置生成并核对摘要。用 `cmake --build product --config <配置> --target PhysaraCore PhysaraRHIVulkan PhysaraPlatform Physara --parallel 8 -- /nr:false /p:BuildProjectReferences=false` 分两批重建这些目标。未修改工程构建规则。空树全量构建仍见 A2。
2. [Release](../../../../build/artifacts/d18-t08/A3/manifest-Release.json) 和 [Debug](../../../../build/artifacts/d18-t08/A3/manifest-Debug.json) 分别安装至 `A3/final/<配置>` 后完整复制到 `A3/搬移 验证/<配置>`。每配置 425 个文件，相对 A2 只有 exe 改变。[程序导出与导入检查](../../../../build/artifacts/d18-t08/A3/pe.txt)确认高性能请求均为 1，未引入 Vulkan 启动依赖。
3. [运行回执](../../../../build/artifacts/d18-t08/A3/launch.log)含 8 次受控和 6 次正式短采样。Gate 链接本次正式 Runtime 对象，2、5、40、43、45、47、48 均退出 1，未创建成功且无样本。失败早于 [IdentifyBuild](../../../../Runtime/Main.cpp)，报告内程序摘要为空，以运行前后独立文件摘要绑定。42 取得 RTX 正常呈现票据 15。正式程序按默认、显式 GL 和 Vulkan 顺序，搬移 Release 原参考场景票据为 221、215、244，开发树 Debug 的 deferred-none 为 73、73、98。均实得 RTX 4080 Laptop、LUID 87156、节点掩码 1，提交、GPU、末票据和关闭正常。设备、场景、视图、窗口与已加载 Shader 身份逐项匹配对应 A2 记录。
4. A3 只改启动前选卡与诊断。资源、图执行、编辑、采样和包输入不变。沿用 [A2 画质与完整成本](#a2-cost)、编辑另存与重开、安装拒绝证据。未重跑全量计时或可见编辑流程，没有新增其它硬件支持承诺。多独显与分类冲突均为受控输入。

基准仍为 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9`，无暂存。除活动 tasks 与问题单外，[A3 清单](../../../../build/artifacts/d18-t08/A3/A3.json)含 31 份差异输入、1901 项摘要、46 个宿主用例、14 次运行和 4 个安装目录。SHA-256 为 `a009488c91284301cfa325eba3e388a544ebb6e5dc399a0e8d00bf94d4d8f0c2`。从根目录运行 `python -X utf8 -B build/artifacts/d18-t08/A3/Evidence.py` 只读核对，注释后可用 `--artifacts` 单独核对 A3 留存。

A3 本地检查完成。只读清单复查、本 change 严格校验、全量严格校验 58/58 及 `git diff --check` 均通过。10 份未跟踪文件格式正常，668 处本地链接与锚点可定位。问题单保留 B2 对 CR-001、003–008 的通过结论，仅在 CR-002 补充 A3 自检依据。维持 X 档建议，实际配置待 B 登记。交维护者调度 B 继续 6.4，未执行签收后验证、同步和归档。

<a id="b3"></a>
## 2026-12-14 · B3 独立复核 A3 并签收

**代码正确性与注释可读性均通过，6.4 完成。** [CR-002 复核与签收依据](review-signed.md#b3)确认用例 41、42 均只试原 0 号 RTX，次选冲突保留诊断。2、5、43 仍在创建前终止。40、45、47、48 普通拒绝后在冲突处停止并保留首因，46 允许已核实的次选。CR-001、003–008 保持通过，共关闭 8 项。A 建议 X 档，B 三轮实际档位、模型与推理级别待维护者确认。

B 核对 [A3 输入和产物](#a3)，独立重放 [46 个宿主用例和 14 次受控 Runtime](../../../../build/artifacts/d18-t08/B3/Replay.log)，补查[两条未分类记录共同改变顺序](../../../../build/artifacts/d18-t08/B3/Preference.cpp)。[搬移 Release](../../../../build/artifacts/d18-t08/B3/Installed.py) 的 GL、Vulkan 均在 LUID 87156、节点掩码 1 上采样并正常关闭，末票据分别为 216、249。Vulkan 关闭同步被拒绝且无样本。仅作功能确认，沿用 [B2](#b2) 已复核的 A2 画质及成本，未重跑完整性能测量、可见编辑或跨机器测试。

基准仍为 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9`。本轮实跑对应 A3 补注释前的程序。B3 只在 Platform 的 GraphicsAdapter.hpp、GraphicsAdapter.cpp 和 VulkanDeviceHost.cpp 更新 4 行注释，逐行比对确认非注释内容、行号和编译指令不变。[B3 清单](../../../../build/artifacts/d18-t08/B3/B3.json) SHA-256 为 `31094be053f12d83ad55036c5351c36cbde0f8282f84cae8526dd034e7c8ccfe`。其中 `source` 为签收的 31 份输入，按路径升序逐行拼接路径、空格、小写文件 SHA-256 和 LF，UTF-8 合并摘要为 `113e451f9038927069d5f9a398ee1e66ccff2eec9c8b763da337c42be7c957ef`，排除本单与活动 tasks。交维护者调度 A 执行 7.1–7.3，尚未进行最终 verify、同步或归档。

<a id="signed-inputs"></a>
## 2026-12-14 · A 核对 B3 签收

- 以 [B3 签收](review-signed.md#b3)为依据。A 建议 X 档（GPT-6.3 Astra / max），维护者手动调度，三轮实际档位、模型与推理级别均未确认，未以建议代填。B1 提出 3 项 P1、5 项 P2。B2 通过 CR-001、003–008。A3 修正低优先级冲突误阻止首选的问题，B3 通过 CR-002。八项均已关闭，代码正确性和注释可读性分别通过。覆盖 16 份第一方 C++ 及 3 份 CMake，含 B3 复查的 3 份文件和两端调用处。
- 签收时为 `v2.0@51ef0a38d66059805e973ea133b09db40aee13a9`，无暂存。23 份未暂存和 10 份未跟踪输入，除活动任务和问题单外 31 份逐一匹配。[核对脚本](../../../../build/artifacts/d18-t08/final-verify/CheckSigned.py)与[核对结果](../../../../build/artifacts/d18-t08/final-verify/signed.log)确认合并摘要 `113e451f9038927069d5f9a398ee1e66ccff2eec9c8b763da337c42be7c957ef`、200 项 B3 文件及 63 次执行。相对 A3 只有 GraphicsAdapter.cpp 第 230 行、GraphicsAdapter.hpp 第 35、54 行及 VulkanDeviceHost.cpp 第 270 行的注释文本改变，没有指令、续行、非注释代码和行号变化。复用 A3 程序及库。
- 以 `Evidence.py --artifacts` 分别复核 [A3](../../../../build/artifacts/d18-t08/final-verify/A3.log) 的 1901 项摘要和 [A2](../../../../build/artifacts/d18-t08/final-verify/A2.log) 的 2649 项摘要。链接输入、程序、包与配置、读回、场景、运行回执和各安装目录相符。A2 对应完整画质和成本记录，A3 对应选卡修正及交付版本。未在本环节重新测量成本。
- [实时问题单原件](../../../../build/artifacts/d18-t08/final-verify/CodeReview.signed.md) SHA-256 `e23abcc8a3c8479967522912a733cea310472cf89a7aff1d9661aedc129c138f`，保留[签收时任务](../../../../build/artifacts/d18-t08/final-verify/tasks-at-signoff.md)。本 change 内 [review-signed.md](review-signed.md) 仅重定位本地链接，正文及勾选保持签收状态。

<a id="final-verify"></a>
## 2026-12-14 · 最终验证

### 搬移候选实跑

从独立工作目录用 [RunFinal.py](../../../../build/artifacts/d18-t08/final-verify/RunFinal.py) 启动签收的 A3 搬移 Release。程序 SHA-256 `33cb51038fd9970e107358580ea5d4cef21be7386770b278c12a919aa29377cb`，运行前后均核对完整 425 项。两个独立进程分别指定 OpenGL 和 Vulkan，隐藏真实窗口 656×440，原始 ForwardReference 含环境，预热 2、样本 1、同步开启。实得画布 640×363、有效矩形 (78,0,484,363)，主视图 12 个可见 Primitive，编辑器覆盖已呈现。设备、窗口、场景、视图和已加载 Shader 与 B3 对应回执逐项相同。两端均首次选中 RTX 4080 Laptop，LUID 87156，节点掩码 1，无回退。

| 运行回执 | 已确认同步 | 票据 | 主机提交 ms | 整图 GPU ms | 呈现调用 ms | 关闭 |
|---|---|---|---|---|---|---|
| [OpenGL](../../../../build/artifacts/d18-t08/final-verify/opengl1/out) | 间隔 1 | 215 | 0.0932 | 0.533504 | 0.0496 | 完成，退出 0 |
| [Vulkan](../../../../build/artifacts/d18-t08/final-verify/vulkan1/out) | FIFO，间隔为空 | 240 | 0.1145 | 8.736320 | 0.0823 | 完成，退出 0 |

[实跑汇总](../../../../build/artifacts/d18-t08/final-verify/native.log)中每组均有一行匹配的已接受呈现、GPU Ready、提交及呈现分布，进程显存截止票据一致。本轮只作功能验证。性能、质量及编辑证据采用 [A2](#a2-cost) 和 [B2 复算](review-signed.md#b2-recheck)，A3 只修正进入设备前的冲突判断，包、资产与计时路径未变，签收差异见[输入核对](#signed-inputs)。未重跑完整六组成本、可见编辑或长时压力。仅承诺[支持矩阵](../../../../Docs/Build.md#backend-support)内的实测条件。

### OpenSpec 核对表

| 维度 | 结果 |
|---|---|
| 完整性 | 四份增量共 8 项要求，7 项新增、1 项修改，无删除或改名。1.1 至 7.2 的 29 项已完成，移动前还需完成 7.3 的规格同步与核对。 |
| 正确性 | 8/8 项要求、21/21 个场景均有处理及对应验证。下表列明原生实跑、受控与复用证据。 |
| 一致性 | 设计的 6 项决定匹配。选卡与窗口寿命归 Platform，图和编辑流程共用，统计沿接受帧交付。沿用原有安装目标、包清单和离线许可。开发对照只位于工作包目录。 |

| 增量与场景 | 实现位置及证据 |
|---|---|
| [窗口选择](specs/native-window-host/spec.md) 2 项、5 场景 | [GraphicsAdapter.cpp](../../../../Platform/GraphicsAdapter.cpp) 70–247 行、[OpenGLDeviceHost.cpp](../../../../Platform/OpenGLDeviceHost.cpp) 215–394 行、[GLFW 编译选项](../../../../ThirdParty/CMakeLists.txt) 第 59 行。实际执行设备与显示设备分开核对。默认、显式、可见、隐藏均有回执。仅核显、未知分类、偏好被覆盖和无合格硬件见 [A3](#a3) 与 [B3](review-signed.md#b3)。 |
| [Vulkan 窗口](specs/vulkan-window-presentation/spec.md) 1 项、5 场景 | [VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 122–194、272–416 行及 [Profile.cpp](../../../../RHI/Vulkan/Profile.cpp)。[受控回放](../../../../build/artifacts/d18-t08/B3/Replay.log)核对原编号、同组性能降序、普通拒绝后再尝试、清理与完整启用、全拒绝首因、设备与表面丢失停止及冲突不能改变已知首选。 |
| [帧统计](specs/render-frame-statistics/spec.md) 2 项、4 场景 | [Frame.cpp](../../../../Runtime/Frame.cpp) 1019–1022、1214、3279 行，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 373–400、619–677 行，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 277–323、466–520 行。安全图、错票据与无交换隔离，迟到 GPU 归原行。受控零值、空集合、偶数中位数、最近秩 p95 和无节点对照见 [A 的提交与显存记录](#a-inputs)、[B2 复核](review-signed.md#b2-recheck)，实际同步与截止票据见本次两端报告。 |
| [项目基线](specs/project-baseline/spec.md) 3 项、7 场景 | [运行装配](../../../../Runtime/CMakeLists.txt) 19–44、110–138 行、[按需加载](../../../../Platform/VulkanLoader.cpp)、[离线指南](../../../../Runtime/Runtime.md)。[六组成本](#a2-cost)只比较符合画质与工作量条件的同卡结果，异卡历史和关闭同步失败均排除。搬移、缺包拒绝、无加载入口、物理受光修改、另存重开及硬件支持限制见 [A1 故障对照](#a-delivery)、[A2 用户流程](#a2-correction)与 [A3 清单](#a3)。 |

产品和证据核对无待整改问题。归档前唯一未结项是本工作流的 7.3，须先完成同步和严格校验，移动后另写实际归档及出口结果。

<a id="spec-sync"></a>
## 2026-12-14 · 主规格同步

通过签收与最终验证后，以本地 OpenSpec 1.13.2、spec-driven 的 [status 路径](../../../../build/artifacts/d18-t08/final-verify/sync-status.json)为范围，取得一次有效的 specs 规则快照。仅合并下列四份主规格，原 Purpose、未涉及条款、原有场景名称及顺序均保留。按[同步前后摘要](../../../../build/artifacts/d18-t08/final-verify/sync.json)逐项复查，重复合并不再产生变化。

| 主规格 | 要求数 | 场景数 | 本次内容 |
|---|---|---|---|
| [native-window-host](../../../specs/native-window-host/spec.md) | 9 → 11 | 35 → 40 | 产品窗口统一硬件优先级、当前 GL 上下文核验 |
| [project-baseline](../../../specs/project-baseline/spec.md) | 23 → 26 | 51 → 58 | 同卡成本资格、双端搬移安装、实际支持与编辑流程 |
| [render-frame-statistics](../../../specs/render-frame-statistics/spec.md) | 22 → 24 | 38 → 42 | 按票据单列提交、设备和进程显存归属 |
| [vulkan-window-presentation](../../../specs/vulkan-window-presentation/spec.md) | 11 → 11 | 30 → 32 | 修订独显优先和同组排序，保留三项既有场景，新增原编号与终止性丢失场景 |

[主规格严格校验](../../../../build/artifacts/d18-t08/final-verify/specs-validated.json) 57/57 和 [全量严格校验](../../../../build/artifacts/d18-t08/final-verify/before-validate.json) 58/58 通过。签收副本与原件逐链接比对无正文变化。移动前完成第 7.3 项，前述唯一待办已消除。最终验证覆盖 30/30 项任务、8/8 项要求、21/21 个场景和 6/6 项设计决定。无未核项、阻塞、警告或建议，允许归档。

<a id="archive-close"></a>
## 2026-12-14 · 归档收尾

- OpenSpec [工件状态](../../../../build/artifacts/d18-t08/final-verify/ready-status.json)全部完成，[活动清单](../../../../build/artifacts/d18-t08/final-verify/before-list.json)为 30/30，四份增量均与主规格相符。执行 `openspec archive measure-and-deliver-vulkan-runtime --skip-specs --yes --json`，[归档回执](../../../../build/artifacts/d18-t08/final-verify/archive.json)确认移动且未重复写入主规格。
- 对照[移动前](../../../../build/artifacts/d18-t08/final-verify/before-move.json)与[移动后](../../../../build/artifacts/d18-t08/final-verify/after-move.json)清单，元数据、提案、设计、任务、四份规格增量及签收阅读副本共 9 项摘要全同。随后仅重定位相对链接并追加收尾记录。[阅读副本](review-signed.md#b3) SHA-256 `7576cc2c54ccbdb6ea57e416424a1272856f92821182f88c93eecd2a61a4cc97`，可由问题单原件只更换相对链接得到。
- [移动后活动列表](../../../../build/artifacts/d18-t08/final-verify/after-list.json)为空，[全量严格校验](../../../../build/artifacts/d18-t08/final-verify/after-validate.json)通过 57/57。主规格与同步记录一致，归档与四份主规格中的 485 处本地链接及锚点有效。

### D18 出口及初始开发封存

- 签收留存、规格和移动核对完成后，按[模板](../../../../Docs/CodeReview.md.tpl)恢复实时问题单。[字节比对](../../../../build/artifacts/d18-t08/final-verify/reset.json)一致。签收阶段的计划与已移动文件按留存输入核对，产品代码、CMake、运行说明与许可直接核对工作树，[签收复查](../../../../build/artifacts/d18-t08/final-verify/post-signed.log)通过。
- [D18 及 MV 出口](../../../../Docs/History/Initial.md#d18-exit)通过。8 个工作包各有归档、签收和主规格，245 项 change 任务均已完成。[初始总表](../../../../Docs/History/Initial.md#current-stage)及 D18 分卷已在原目录封存。[工作包核对](../../../../build/artifacts/d18-t08/final-verify/initial-work.json)覆盖 D00–D18 共 19 个阶段、108 个 T 和 332 项计划清单。D00 以同一阶段 change 追溯，历史 D18/D19 主题不重复计入。
- 当前入口已切换到[迭代封面](../../../../Docs/Iteration.md#current-stage)，同步更新 AGENTS、README、构建说明、架构导航、旧编号对照导航和 OpenSpec 配置。没有指定下一 D，不预设档位。未立项、启动迭代、创建标签、调整版本或对外发布。
- 封存后[活动列表](../../../../build/artifacts/d18-t08/final-verify/final-list.json)为空，[全量严格验证](../../../../build/artifacts/d18-t08/final-verify/final-validate.json)通过 57/57。复查本 change 归档、主规格、初始开发分卷、历史编号、迭代入口及相关文档，全部本地链接与锚点有效。Git 差异和新增文件格式检查通过。
