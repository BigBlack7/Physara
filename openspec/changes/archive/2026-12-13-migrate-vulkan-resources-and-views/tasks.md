# Tasks

## 1. A · 借用设备与公共入口

- [x] 1.1 按 [D18-T03](../../../../Docs/Developments/D18-Vulkan.md#d18-t03) 与[设计](design.md)在现有 PhysaraRHIVulkan 目标接入设备包装。核实[来源表](../../../../RHI/README.md#vulkan-profile)的固定提交、实际源文件摘要、命名和 MIT 通知。用仅链接 PhysaraRHI 的消费者及独立 Vulkan 消费者检查头、依赖方向与动态加载，更新[构建说明](../../../../Docs/Build.md)。
- [x] 1.2 从同次创建的原生环境装配资源设备和 Validation，解析必需入口。用真实离屏设备验证 Vulkan 身份、回调与借用寿命，错配候选、缺入口或缺诊断目标不能发布包装或误销毁设备。
- [x] 1.3 保留完整 Device 接口，按实际范围提供格式、特性和原生对象查询。以未支持的虚拟资源、命令和一项带输出的查询确认直接与包装路径无假成功、输出污染或原生副作用。核对已启用位和可消费能力分开记录。

## 2. A · 原生分配、缓冲与范围

- [x] 2.1 实现自有资源的需求查询、内存选型、专用分配条件、绑定及回滚。随首个 Buffer 比对驱动的 size、alignment、类型掩码和实选 flags。用不匹配类型或额度耗尽核对拒绝，用一次受控绑定失败核对首错、对象与分配只释放一次且额度归还。
- [x] 2.2 实现普通 Buffer 的角色、逻辑容量及状态，覆盖静态顶点与索引、常量、结构化及间接参数。用一份兼有结构化写和间接用途的实际分配核对 usage，按直接与包装入口拒绝非法 stride、未知状态位和跨逻辑设备的内存查询，不让填充扩大容量。
- [x] 2.3 接入角色范围解析和 CheckBuffer。以大缓冲的合法小区间、剩余长度哨兵及邻近越界或错位请求验证显式范围不被截短，区分元素、公共常量子区间与设备对齐。检查不需要提前创建 BindingSet。
- [x] 2.4 为 volatile 常量分开保存逻辑描述和对齐版本存储。核对非对齐逻辑大小下末版位置、动态偏移、原子隔离与实际分配。零版本、不可表示的乘积和普通映射必须失败。将逻辑与物理大小差异记入来源表，版本使用留 T05。

## 3. A · 主机映射与缓存维护

- [x] 3.1 在真实设备创建专用 Write 和 Read Buffer。按[设计第 5 节](design.md)用独立原生映射在互斥时段复核写入、预置读取，比较已知字节包含首尾，记录真实类型、flags、atom、映射范围和操作结果。反向、重复、跨设备映射与不配对解除均不得破坏合法访问。
- [x] 3.2 接入按分配坐标计算的维护区间。用独立预期验证跨原子、非整原子尾部和越界拒绝，例如 atom 为 64、分配 150 字节时，[63,65) 覆盖 [0,128)，[129,150) 覆盖 [128,150)。拒绝空区间、回绕或映射不能覆盖的结果，不向驱动传非法参数。
- [x] 3.3 建立主机占用、读取前提和写入交接，按实际属性选择 flush 或 invalidate。观察非 coherent 写后刷新早于解除、读前失效晚于访问许可且早于指针交付，coherent 仍拒绝冲突访问。用受控失败证明不泄露映射、不交付失败数据且 void 入口可诊断。
- [x] 3.4 按本次资源实际允许的内存类型核对硬件覆盖。能命中非 coherent 时实跑，缺失时记录设备与类型掩码，用受控调用轨迹核对范围和顺序。明确真实主机字节、受控结果与 T05 待验的 GPU 可见性，未取得真实主机读写证据时不完成本组。

## 4. A · 图像、视图与附件

- [x] 4.1 按完整创建参数复用或补齐 InspectImage，分配二维、数组及 cube 图像并比对内存需求。以材质编码、环境 mip、D32 阴影数组及同格式存储用途为代表，核对格式 flags 与实际组合，拒绝缺少用途或不匹配的样本。仅在存在真实公共缺口时修正 Common/Validation 并回验受影响的 GL 消费者。
- [x] 4.2 保持描述和状态扩展引用稳定。用带 clearValue 的新纹理与已有保留边界的对照确认 Common 不授予丢弃许可，创建及取视图不发布内容、永久状态或转换。验证 keepInitialState 与 Unknown 组合被拒绝，复用已有跟踪器的提交及放弃证据。
- [x] 4.3 实现受限原生视图，比较末层、不同 mip、cube 面、分量及用途。拒绝多出一层、错误 aspect 和未允许的格式重解释。核对可用的 typeless 格式对使用相同查询和创建标志，缺能力时保留拒因。观察重复借用及容量边界，确保已交付视图仍有效。
- [x] 4.4 实现独立 Sampler。核对两组过滤和寻址、比较 LESS 及可表示的边界色，观察创建参数和释放。拒绝非有限偏移、未启用各向异性及不支持的缩减，不修改纹理。
- [x] 4.5 创建动态渲染使用的 Framebuffer。按[实际颜色顺序](../../../../Engine/Renderer/Paths/Forward.hpp)验证四附件加 D32、单层只读深度及同规格替换。检查尺寸或角色冲突、可写重复及异设备对象在原生组装前拒绝。用部分视图创建失败验证回滚，补齐后端支持表和来源差异。

## 5. A · 引用、窗口借用与本地交接

- [x] 5.1 先释放调用方 Device 与 Texture 引用，检查 Framebuffer、实际视图和设备仍可用，最后一个依赖释放后按视图、资源、内存、设备的顺序收尾。核对跨线程最后释放与关闭的同步前提，不产生循环引用或虚构 GPU 完成。
- [x] 5.2 由 Platform 私有路径按同设备、同代、实际 imageIndex 包装借入图像。用真实取得核对尺寸、编码、单层、附件和传输用途以及不可采样，创建对应视图。拒绝未确认的导入、过期代或不匹配身份，确认无自有分配和图像销毁调用。
- [x] 5.3 接入本代借用的退出顺序。沿 T02 的真实取消、重建、清色呈现和关闭序列保留再释放一个附件，观察未退完时可重试，视图先于链释放。覆盖变更涉及的部分创建失败或失效收拢，确保没有提前销毁、重复归还或第二次提交。
- [x] 5.4 在 Windows x64 Debug、Release 构建受影响目标，核对直接及 Validation 的合法消费、非法拒绝及原生寿命，按共用输入变化复查 OpenGL 原有入口。运行 `openspec validate migrate-vulkan-resources-and-views --strict` 和差异、链接检查。将命令、版本、相关未跟踪输入、配置、库和程序身份、设备与驱动、实际结果和限制写回本文件。
- [x] 5.5 按[验证规范](../../../../.agents/skills/physara-verification/SKILL.md)将本次开发消费者、脚本和回执限制在 `build/d18-t03/`。核实可复用的 T01/T02 输入与证据，区分实跑、复用、受控及未覆盖。各项风险有可区分的证据后停止，仅在输入变化、失败或具体缺口时补验，不扩大到整帧、画质或性能。
- [x] 5.6 更新[当前入口](../../../../Docs/Developments/Developments.md#current-stage)与 D18 分卷。在[问题单](review-signed.md)登记唯一候选、受影响消费者、证据和缺口。按[调度表](../../../../Docs/Developments/AgentModels.md#review-tier)给出 B 的 X/Y/Z 建议、模型映射和具体风险，交维护者调度，保留以下独立事项。

<a id="review-loop"></a>
## 6. 独立审查、整改与复核

- [x] 6.1 B 登记实际配置，独立核对版本、来源、直接与包装路径、分配和视图语义、缓存维护、借用退休及真实证据。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)补齐本轮涉及的完整第一方文件注释，在问题单记录覆盖及稳定 CR 编号或无发现结论。
- [x] 6.2 A 按原编号整改并保留 B 注释，按受影响风险自检，记录修正、结果与新候选。无需修正时注明依据。只确认 A 所属项并交维护者安排复核。
- [x] 6.3 B 登记复核配置，逐项核对最终候选、回归与注释。分别确认正确性和可读性，未通过沿原编号退回，仅在独立签收后完成本项。

## 7. A · 签收后的最终验证和同步

- [x] 7.1 核对 B 签收版本与实际工作区、构建输入和证据，保留签收原件与可追溯副本。将建议档位、实际调度情况、CR 与注释结论和限制留在本文件。签收后如有行为或构建输入变化，交回 B 复核受影响范围。
- [x] 7.2 对签收输入执行最终 OpenSpec verify 与必要的原生验证，逐项核对[增量场景](specs/vulkan-device-resources/spec.md)及匹配复用依据，确认真实分配、读写、窗口借用与清理满足验收，严格校验通过。明确 T04/T05/T06 的后续边界。
- [x] 7.3 仅同步 `vulkan-device-resources`。核对 Purpose、需求和场景与已验增量一致，其余主规格保持原样，运行 `openspec validate --specs --strict`。后续遵循[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)，移动后结果另记在归档收尾段。

<a id="a1-checks"></a>
## A1 实施与本地自检

2026-12-13，Agent A 在 `v2.0` 的 `399964dc80b62d07c4f1e194d36bcaf49f4640e2` 上实施 D18-T03。候选包括工作树中修改与新增的文件。复测命令从仓库根目录执行。开发工程、用例和原始回执只在 [build/d18-t03](../../../../build/d18-t03/) 中，不随正式工程交付。

### 构建与复测

- Windows x64、Visual Studio 2022、MSVC 14.44.35207、CMake 3.30。用 `cmake -S build/d18-t03 -B build/d18-t03/out -G "Visual Studio 17 2022" -A x64` 配置[临时消费者](../../../../build/d18-t03/CMakeLists.txt)。对 Debug、Release 分别运行 `cmake --build build/d18-t03/out --config <配置> --target Public Resources Window --parallel 3`，再分别运行 `build/d18-t03/out/<配置>/<消费者>.exe`。两个配置三项均返回 0，最终编译日志无警告。[Debug 构建](../../../../build/d18-t03/a1-Debug-build.log) · [Release 构建](../../../../build/d18-t03/a1-Release-build.log)
- `Public` 独立编译 RHI 与 Validation 头，只链接 PhysaraRHI，检查 Vulkan/GLFW 宏隔离与头版本。`Resources` 链接 Vulkan 与 GLFW，直接从实例枚举设备。`Window` 另接 Platform。Debug 的两个原生进程设置 `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation`、`VK_LAYER_VALIDATE_SYNC=1`、`VK_LOADER_DEBUG=layer`，日志可核实设备层实际插入，未见 VUID、验证警告、错误或同步冲突。Release 不请求额外验证层。
- `python build/d18-t03/CheckSource.py` 比对[来源表](../../../../RHI/README.md#vulkan-profile)中采用的七个 Vulkan 输入及移植文件许可，结果见[摘要](../../../../build/d18-t03/a1-source.log)。Profile、Dispatch 和 Window 私有借用声明为项目自有实现。通用头、Common、Validation 与 Shader ABI 均无修改。T01 的设备准入和 T02 的窗口协议作为前置，借用了已有的公共头隔离与窗口调用方式，在当前输入重新编译运行。没有将历史二进制记作本轮实跑。
- 过程记录。最初直接从外层工程指定内部库名发生 MSB1009，改由临时目标依赖正式模块。临时公共消费者补齐 /utf-8，图像 aspect 和附件 usage 修正 MSVC 枚举收窄。首次离屏程序在低版本候选停下，现按候选记录拒因并继续。验证层提示原开关过时，最终使用上述 validate_sync 设置。来源检查按实际移植与项目自有文件区分后通过。

### 设备、缓冲和主机访问

[离屏消费者](../../../../build/d18-t03/Resources.cpp) · [Debug](../../../../build/d18-t03/a1-Debug-Resources.log) · [Release](../../../../build/d18-t03/a1-Release-Resources.log)

两配置各枚举 6 条，3 条合格记录对应两个不同 UUID。Intel 同一 UUID 重复出现，未计为第三台硬件。三个 Microsoft Direct3D12 转译记录低于 Vulkan 1.3，分别拒绝。每个合格候选创建两个同物理设备的独立逻辑设备，族 0，检查直接与 Validation 入口、记录错配、缺回调或分发、未支持查询保护输出和外来对象拒绝。

| 设备和驱动 | 允许类型掩码 | 写/读的类型索引与 flags | 逻辑字节 / 需求字节 / 对齐 / atom | 受控维护范围 |
|---|---|---|---|---|
| Intel RaptorLake-S Mobile 101.6129 | 7 | 1 与 7，2 与 15 | 133 / 192 / 64 / 1 | [0,133) |
| NVIDIA GeForce RTX 4080 Laptop 621.01 | 31 | 2 与 6，3 与 14 | 133 / 144 / 16 / 64 | [0,144) |

- 检查顶点与索引、结构化写与间接参数组合、逻辑子区间和边界拒绝。三版 259 字节常量各占 320 字节，原生缓冲 960 字节，逻辑描述保持不变。用受控空类型集合与绑定失败核对首错、回滚及设备额度。比较真实内存需求、类型掩码和原生分配。创建视图和绑定检查的原生参数捕获仅存在于临时消费者。
- 写向经公共映射写入独立图样后解除，另由原生入口重新映射核对 133 个字节。读向先独立原生写入，再经公共入口比较全段。实际两设备均为 coherent，日志 MPU 表示映射、交付指针、解除。重复、错误方向、冲突占用、错误解除和异设备均拒绝。
- 没有匹配本次缓冲的非 coherent 主机可见类型。受控分支只在开发消费者中改变本次的属性观察值并拦截维护调用，不把模拟参数发给驱动。MPFU 与 MIPU 分别表示写后解除前 flush 和读前 invalidate。失败记录 MFU、MIU，写后禁止继续消费，读失败不交付指针。另以 64 字节原子和 150 字节分配核对跨界、末尾、空区间与回绕拒绝。未模拟 GPU 完成。

### 纹理、附件与借用

- 对照真实图像需求、同格式与 mutable 视图、cube 末面与末 mip、数组 storage、D32 逐层只读附件、独立采样与 LESS、核心四颜色加深度组合。比较同规格替换与错误尺寸、角色、重复写和越界拒绝。公开借用 256 个不同视图后保留旧项并拒绝新增。受控第二项视图创建失败不泄漏第一项。先释放设备和纹理外部引用，最后一个 Framebuffer 在工作线程释放。未导出传统渲染通道或帧缓冲。
- 新纹理的初态、清除值和 Common 保留语义按实际包装检查。沿用 [D02-T02 的 TrackerChecks 第 3.1、3.2 项](../2026-10-26-establish-rhi-common-validation/tasks.md)作为未改通用算法的合同依据，核对当前跟踪器的 Submitted 发布与 Reset 放弃路径，没有重跑历史 CPU 工程。Vulkan 的真实 barrier、保留像素、在途版本、GPU copy/readback 均留 T05。
- [窗口消费者](../../../../build/d18-t03/Window.cpp) · [Debug](../../../../build/d18-t03/a1-Debug-Window.log) · [Release](../../../../build/d18-t03/a1-Release-Window.log)。NVIDIA 隐藏窗口取得后按实际图像借用，取消后旧凭据被拒。仍持有附件时重建重试，工作线程释放后重建到第 2 代，原生清色呈现票据 2，VkResult 为 0。保留附件及设备时关闭可重试。三次视图删除、两代交换链删除，借入图像单独删除为零。
- 资源装配失败由关闭接管取得。另在创建视图前受控返回 DEVICE_LOST，观察 Fatal、禁止提交、已提交和已完成值均不前进并成功关闭。未制造真实硬件丢失。场景绘制、Shader 绑定、产品 Vulkan 选项、整帧、性能与安装不在本轮验收范围。

### 产品回归与审查交接

- 对 Debug、Release 分别执行 `cmake --build build --config <配置> --target Physara --parallel 8`，再从仓库根目录运行 `build/bin/<配置>/Physara.exe --hidden --poll-limit=3`。两次原有 OpenGL 隐藏入口均返回 0，重定向输出为空。[Debug 构建](../../../../build/d18-t03/product-Debug.log) · [Release 构建](../../../../build/d18-t03/product-Release.log) · [退出码摘录](../../../../build/d18-t03/product-exits.txt)。此次只核对原有产品启动与有限轮询。
- `openspec validate migrate-vulkan-resources-and-views --strict` 通过，全量严格校验为 54 份主规格和一个活动 Change。核对修改范围、相对链接和空白。临时工程未加入正式目标。
- A1 的[交审清单](../../../../build/d18-t03/handoff.json) SHA-256 为 `22bd8fcc49850de91ea16f54bd4e90c954ff7b28bf6194b9cbb88a513763fd62`。在 B 修改前用 `python build/d18-t03/Candidate.py` 比对实际源文件、配置、开发消费者、程序、库及日志。基准见本节首段，未暂存与新增输入均按工作树字节计，排除持续回填的本文件及实时问题单。核对 24 个 RHI/Platform 路径、7 个说明和规划文件、8 项本地输入、18 个二进制及 15 份回执。B 变更注释后按实际差异关联，保留原清单。
- A 建议 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，当前映射 GPT-6.3 Astra / `max`。重点复核分配坐标与主机访问顺序、跨线程最后释放、交换链借用与呈现退休、设备丢失的双向停止。B 实际配置与首审结论待维护者调度及 B 登记。尚未独立验收、最终 verify、同步或归档。

<a id="b1-review"></a>
## B1 独立首审与注释

2026-12-13，D18-T03 的 A1 候选已完成 6.1，未签收。首审实际档位、模型和推理级别待维护者确认。B 核对 A1 清单和直接消费者，补齐 23 份第一方文件注释。详见[当前问题单与 B1 复现证据](review-signed.md#b1-evidence)。

CR-001–003 涉及窗口提交失败后的资源入口、纹理包装分配失败和交换链清理。CR-004–006 涉及 volatile 常量范围、非采样视图分量和查询故障诊断。六项均待 A 按 6.2 整改及自检，B 复核与最终验收尚未进行。

<a id="a2-checks"></a>
## A2 整改与自检

2026-12-13，Agent A 完成 6.2。原编号、逐项处理和回执见[当前问题单](review-signed.md#a2-evidence)。B1 首审结论和注释已留存，A 的勾选只表示本地自检。继续建议 X 档，GPT-6.3 Astra / `max`，重点核对停止与失效的区分、Debug 内存不足退出和 Validation 预检。实际首审及复核配置由维护者确认后由 B 记录。

### 候选与复测

- 在 `v2.0` 基准 `399964dc80b62d07c4f1e194d36bcaf49f4640e2` 上核对 B1 清单后另存整改前输入。A1、B1 二进制与回执未改写。当前 [A2 清单](../../../../build/d18-t03/a2/handoff.json) SHA-256 为 `4d55e827fe63f7d1f809b722054c0e0f608a6ad77ebf67152ba5d18751d0f1b9`。修改前在仓库根目录运行 `python build/d18-t03/a2/Verify.py`。清单包含 26 个 RHI/Platform 路径、7 个说明和规划输入、26 个二进制与 39 份构建、来源和运行回执。问题单和本文件单独核对。
- Windows x64、VS 2022、MSVC 19.44。在 [A2 临时工程](../../../../build/d18-t03/a2/CMakeLists.txt)直接接入仓库正式目标。配置使用 `cmake -S build/d18-t03/a2 -B build/d18-t03/a2/out -G "Visual Studio 17 2022" -A x64`。对 Debug、Release 各执行 `cmake --build build/d18-t03/a2/out --config <配置> --target FirstPass Coverage HostChecks --parallel 6`，再在独立 PowerShell 进程执行 `& ./build/d18-t03/a2/RunChecks.ps1 -Configuration <配置>`。命令对应原回执，复核重建请使用新的输出和日志位置。
- 临时 Coverage 首次编译发现 FormatSupport 不能隐式转 bool，已按枚举显式比较。最终 [Debug](../../../../build/d18-t03/a2/rebuild-Debug.log) 和 [Release](../../../../build/d18-t03/a2/rebuild-Release.log) 构建均通过。Debug 25 次、Release 10 次运行均返回 0。Debug 非分配注入的 Vulkan 程序实测加载 Khronos 验证层并开启同步检查，未见 VUID、验证警告、错误或同步冲突。分配注入在 MSVC Debug 的迭代器检查级别 2 下单独执行。来源摘要及 MIT 通知由 `python build/d18-t03/CheckSource.py` 核对。

### 合同和结果

| 范围 | A2 结果 |
|---|---|
| CR-001 | 终止故障关闭借出设备的新工作，普通拒绝保留合法取得。NVIDIA 隐藏窗口实取后拦截提交。内存不足和丢失均无接受值、禁止新建且可释放已有映射和附件，只有丢失对照锁存 lost 与 Fatal。保留引用首次关闭可重试，释放后停止 |
| CR-002、003 | 数量构造视图表与窗口表，直接构造借入名称。失败可传播，普通创建在第 3 次分配失败时未调用 vkCreateImage，引用和额度不变。借入名称与首次扩表各自失败后都只由关闭取消一次。原地清空链，空链和双重复位零分配，重建保留代号及时间线。原窗口序列观察 3 次视图销毁、2 次整链销毁、零次单独销毁交换链图像 |
| CR-004、005 | 两配置 [B1 原程序重链](../../../../build/d18-t03/a2/Release-Review.log)及 [A2 补充检查](../../../../build/d18-t03/a2/Debug-Coverage.log)核对直接与包装设备。512 字节整版、从零开始的两个哨兵、259 字节整版和普通常量合法半段均通过，volatile 两个半段被拒。仅采样继承默认分量。深度附件与存储缺省恒等，原生用途和缓存复用匹配，非法覆盖未下发 |
| CR-006 | 保留公共描述校验，Vulkan 创建前用真实组合判定用途和能力，避免把原生故障改报为缺少二维能力。直接与包装路径受控 -1 均保留操作名和 VkResult，未调用 vkCreateImage。两个用途同时失败仅报首错。受控 -11 探查无虚假诊断，申请该组合明确失败，独立附件仍可创建 |
| 回归与限制 | 实跑通用 Public、Intel 101.6129 与 NVIDIA 621.01 的 Resources 以及 NVIDIA Window。按 UUID 去重，两设备 133 字节主机读写均 coherent。另在两配置实跑 OpenGL 隐藏宿主创建纹理、三次轮询和关闭。未将 A1 完整编辑器回执作为 A2 实跑。非 coherent 维护、设备丢失与注入错误只记为受控结果。真实 GPU 可见性、像素绘制与整帧接入仍按原计划执行 |

交维护者安排 B 按 6.3 复核。未执行签收后的最终验证、主规格同步或归档。

<a id="b2-review"></a>
## B2 独立复核与注释

2026-12-13，D18-T03 的 A2 候选已复核，**通过 5/6 项，尚未签收**。首审及本轮实际档位、模型和推理级别待维护者确认。B 核对 A2 清单、实际差异和对应库，在独立目录重放 19 次，另编译运行 Debug、Release 附件对照。补充 7 份文件的共用校验、停机与借用注释。见[问题单与 B2 证据](review-signed.md#b2-evidence)。

CR-001–005 通过。CR-006 的原始纹理创建反例通过，但已创建的纯颜色附件经 Validation 组装 Framebuffer 时，仍会因无关采样查询故障在成功时报告错误，或在颜色查询故障后追加格式不支持。交 A 沿原编号整改，6.3 保持未勾选。尚未执行最终验证、同步或归档。

<a id="a3-checks"></a>
## A3 追加整改与自检

2026-12-13，A 沿 6.2 和原 CR-006 修正 [Vulkan 附件预检](../../../../RHI/Validation/ValidationDevice.cpp)。B2 对 CR-001–005 的独立结论不变，6.3 由 B 核对最终候选后确认。沿用 [X 档建议](../../../../Docs/Developments/AgentModels.md#review-tier)，首审与复核实际配置仍以维护者确认为准。

- **行为**　保留公共描述、范围、视图格式、附件角色和组合校验。Vulkan 颜色与深度附件按已有图像的真实用途和子资源核验，格式重解释时核对所选目标能力。避免在组装时对无关采样或存储用途重复探查。其它后端和非附件视图仍按原路径检查。
- **输入**　基准 `399964dc80b62d07c4f1e194d36bcaf49f4640e2`。[A3 清单](../../../../build/d18-t03/a3/handoff.json) SHA-256 为 `131dccd00a576719c6726bbdd7f844ebdc629f3e649341bc21dfc07d86876cd0`。使用 `python build/d18-t03/a3/Verify.py` 比对 A2、B2 原件和 A3 源码、构建产物与运行日志。问题单与本文件作为实时回填记录单独核对。
- **构建**　Windows x64、Visual Studio 2022。根目录执行 `cmake -S build/d18-t03/a3 -B build/d18-t03/a3/out -G "Visual Studio 17 2022" -A x64`，分别执行 `cmake --build build/d18-t03/a3/out --config <配置> --target Regression --parallel 6`。B2 原始 Attachments 临时程序采用其原有参数，正式模块与新检查继续使用 /W4 /WX。首次额外应用 /W4 /WX 到该程序触发 C4459，过程日志已留存。最终 [Debug](../../../../build/d18-t03/a3/candidate-Debug.log) 及 [Release](../../../../build/d18-t03/a3/candidate-Release.log) 均通过。
- **运行**　在两次独立 PowerShell 进程分别用 Debug 和 Release 执行 `& ./build/d18-t03/a3/Run.ps1 -Configuration <配置>`。每配置运行 Attachments、ViewUse、Review、Coverage、Resources、Host 共 6 项，合计 12 次均通过。Debug Vulkan 使用 Khronos 验证层及同步检查。原始命令对应已留存回执，复核时另用输出位置。
- **证据**　[B2 的颜色附件反例](../../../../build/d18-t03/a3/Debug-Attachments.log)三组中，直接及包装路径均只创建一个视图，额外查询与错误均为零。[Intel 和 NVIDIA 的深度与组合检查](../../../../build/d18-t03/a3/Release-ViewUse.log)确认未放宽非法描述、缺少用途及重解释限制。受控视图创建失败只报一次真实首错，释放后可重试。原 CR-006 受控 -1 和 -11 的直接及包装路径复测通过。完整说明见[问题单](review-signed.md#a3-evidence)。
- **限制**　真实设备只验证当前资源及附件路径，故障与非 coherent 维护是受控对照。共享路径实跑 OpenGL 隐藏宿主的颜色与深度组合、非法 aspect、重试和关闭。沿用 B2 对未改窗口退休与停机路径的核验，未重跑完整编辑器、整帧或 GPU copy/readback。待维护者调度下一轮 B 复核，未执行签收后收尾。

<a id="b3-review"></a>
## B3 独立复核与签收

2026-12-13，B 核对 A3 清单及相对 B2 的实际修改，独立签收 D18-T03。CR-001–005 沿用 B2 通过结论，CR-006 在 B3 关闭，合计 6/6 项通过。代码正确性与注释可读性均通过。B1、B2、B3 实际档位、模型及推理级别待维护者确认。

- B3 运行 A3 的 Attachments、ViewUse、Review、Coverage，两配置共 8 次。原颜色附件反例的直接与包装路径均零额外查询、零错误且只建一个视图。Intel 与 NVIDIA 的深度和混合附件、非法输入拒绝、重解释能力及原生失败后重试符合合同。原始 -1 故障与 -11 正常探查仍可区分。
- [B3 复核记录](review-signed.md#b3-evidence)与[签收清单](../../../../build/d18-t03/b3/signed-intake.json)对应 A3 和 B3 补充的 [ValidationBackend.hpp](../../../../RHI/Validation/ValidationBackend.hpp) 声明注释。原生程序对应 A3，头文件只改 Doxygen。复用 A3 的 Resources、OpenGL 隐藏宿主及 B2 的窗口寿命证据。未实测非 coherent 硬件或真实设备丢失，GPU 可见性与整帧接入留后续工作包。
- A 在写入收尾记录前运行 `python build/d18-t03/b3/Verify.py` 核对签收版本并保留问题单原件。7.1–7.3 尚未执行。

<a id="signed-inputs"></a>
## 7.1 签收输入与留存

2026-12-13，A 以 B3 签收的 `v2.0` 基准 `399964dc80b62d07c4f1e194d36bcaf49f4640e2` 及实际工作树收尾，无暂存。修改记录前运行 `python build/d18-t03/b3/Verify.py`。核对 [B3 签收清单](../../../../build/d18-t03/b3/signed-intake.json) `da723cdccbd230965d9a694e1fbea4e02cfd9c402c7d289a741a80156a09db30`、全部 27 个源码及来源说明路径、7 个文档与规划输入、两份实时记录、未跟踪文件及 A3/B3 构建与复测身份。B3 唯一额外源码变更为 ValidationBackend.hpp 的三个声明说明，非注释行、宏续行和指令一致。

- [签收原件](../../../../build/d18-t03/final-verify/signed/)逐字节留存。问题单 SHA-256 为 `5430d6280ecf255e8e0ab9b649697387da2f4e3388d850f81b3b55f321711be3`，签收时任务单为 `fb813244809dc482a7de677c244d8ed1731fdcc651b0d78179451e136aa19af9`。[审查阅读副本](review-signed.md#b3-evidence)只按存放位置调整了相对链接。
- A 建议 X 档，交接时映射为 GPT-6.3 Astra / `max`，主要风险为原生存储、跨线程释放与窗口退休。B1、B2、B3 实际档位、模型和推理级别均待维护者确认，未按建议推定。B1 补注 23 份文件，B2 复核并补注 7 份，B3 补充 Validation 共用声明。代码正确性与注释可读性均独立通过。
- B2 关闭 CR-001–005，覆盖终止故障、内存不足回滚、零分配复位、整版常量及分量映射。B3 关闭 CR-006，覆盖纹理创建、已建附件及原生查询首错。6/6 全部关闭，无未处理发现。签收后未改变产品代码、构建规则或运行输入。

<a id="final-verify"></a>
## 7.2 最终验证报告

| 维度 | 核对结论 |
|---|---|
| 完整性 | 进入本项时 26/28，只有本项的验证记录与 7.3 同步尚待完成。全部实施、自检、独立审查与整改任务已完成。增量含 9 项新增需求、23 个场景 |
| 正确性 | 9/9 项需求及 23/23 个场景有实现与对应证据。原生实测、受控对照和未涉及的后续合同分列如下 |
| 一致性 | [设计](design.md)的六项决定与签收输入一致。设备、存储、状态及宿主职责与[架构 7.2](../../../../Docs/Architecture.md#rhi-objects)、[7.8](../../../../Docs/Architecture.md#vulkan)一致。公共接口和 Shader ABI 保持原样，新增实现遵循既有模块、命名与注释规范 |

| 需求与场景数 | 实现位置及证据 |
|---|---|
| 设备边界 · 3 | [Device.cpp](../../../../RHI/Vulkan/Device.cpp) 35–94、118–文件末尾及 [Unsupported.cpp](../../../../RHI/Vulkan/Unsupported.cpp)。Resources 检查创建记录错配、入口或回调缺失、直接和包装调用、未支持操作及异设备拒绝 |
| 存储需求 · 2 | [Memory.cpp](../../../../RHI/Vulkan/Memory.cpp) 31–155。对照驱动大小、类型掩码、对齐和绑定，受控空类型与绑定失败只回收已取得的对象和额度 |
| 缓冲用途和范围 · 3 | [Buffer.cpp](../../../../RHI/Vulkan/Buffer.cpp) 68–250、[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 224–261。结构化写与间接用途共存，合法子区间和错误偏移可区分。259 字节三版步长 320、总长 960。复用 B3 对齐半段拒绝与整版通过结果 |
| 图像和视图 · 3 | [Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 164–文件末尾、Capabilities.cpp 179–222。检查 cube 末面和 mip、数组层、格式、样本、用途、错误分量及缓存容量。ViewUse 检查 mutable 目标缺少附件能力时拒绝及能力恢复后的重试 |
| 采样器和附件 · 3 | [Sampler.cpp](../../../../RHI/Vulkan/Sampler.cpp) 74–文件末尾、[Framebuffer.cpp](../../../../RHI/Vulkan/Framebuffer.cpp) 43–文件末尾、[ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 343–381、1475–1661。独立采样和 LESS、四颜色加深度、只读层、等价替换及尺寸、角色、重叠与失败回滚均可核查 |
| 主机访问 · 4 | Buffer.cpp 252–文件末尾和 Memory.cpp 157–文件末尾。实测两个方向及冲突拒绝。独立检查原子跨界、尾部、溢出，以及受控 flush、invalidate 顺序及失败后的指针与存储状态 |
| 初态和内容 · 2 | Texture.cpp 35–42、117–150 与 [StateTracking](../../../../RHI/Common/StateTracking.cpp) 的初态与接受提交协议。核对未定义布局、清除元数据和保留 Common，创建及取视图不发布已初始化内容。沿用未改通用跟踪器的接受和放弃证据 |
| 引用和宿主 · 2 | Framebuffer.cpp 104–145、[VulkanPresentation](../../../../Platform/VulkanPresentation.cpp) 209–344、[VulkanSwapchain](../../../../Platform/VulkanSwapchain.cpp) 167–222、[VulkanDeviceHost](../../../../Platform/VulkanDeviceHost.cpp) 483–文件末尾。最后引用异线程释放、取消、重建、保留附件和设备时关闭重试、旧凭据拒绝与失效收拢均有对应结果 |
| 验证范围 · 1 | [来源和能力表](../../../../RHI/README.md#vulkan-resources)与[源摘要](../../../../build/d18-t03/final-verify/sources.log)核实 7 个固定输入和许可。两台设备未出现匹配的非 coherent 主机内存，未将受控结果计入该类硬件实测 |

**本轮实跑。** 从根目录执行 [Final.ps1](../../../../build/d18-t03/final-verify/Final.ps1)，使用 [独立消费者工程](../../../../build/d18-t03/final-verify/CMakeLists.txt) 在 Debug、Release 按签收的头文件重编正式 PhysaraRHI，含 ValidationDevice 和 ValidationCommandList。重链时复用已核对的 A3 同配置后端、Platform 及依赖库。10 份链接映射均确认新通用库的两个 Validation 对象。[回执索引](../../../../build/d18-t03/final-verify/native.json) SHA-256 为 `099f9c5a28174c59cca6189f3f4da21655cb3d0579c9eca389d883d8ec334acf`。两配置 10 次运行均返回 0。Debug 的 Vulkan 程序确认加载 Khronos 层并启用同步验证，未见 VUID、验证错误、警告或同步冲突。

- Resources [Debug](../../../../build/d18-t03/final-verify/Debug-Resources.log) 和 [Release](../../../../build/d18-t03/final-verify/Release-Resources.log)。按 UUID 去重为 Intel 101.6129 与 NVIDIA 621.01 两台设备。各方向独立比较 133 字节。真实主机访问均为 coherent，Intel 需求 192 字节、atom 1，NVIDIA 需求 144 字节、atom 64。受控非 coherent 维护范围分别为 [0,133) 和 [0,144)。
- Attachments [Debug](../../../../build/d18-t03/final-verify/Debug-Attachments.log) 和 [Release](../../../../build/d18-t03/final-verify/Release-Attachments.log)。每配置三组各两入口均为零额外查询、零错误且创建一个视图。错误 aspect 拒绝后合法重试通过。ViewUse [Debug](../../../../build/d18-t03/final-verify/Debug-ViewUse.log) 和 [Release](../../../../build/d18-t03/final-verify/Release-ViewUse.log) 在两设备复核深度、混合附件、受控视图失败单次诊断和恢复。
- Window [Debug](../../../../build/d18-t03/final-verify/Debug-Window.log) 和 [Release](../../../../build/d18-t03/final-verify/Release-Window.log)。NVIDIA 隐藏窗口重建到第 2 代，清色呈现票据 2，正常返回。视图释放 3 次、整链 2 次、借入图像单独销毁 0 次。装配中断和受控失效均可关闭。OpenGL Host [Debug](../../../../build/d18-t03/final-verify/Debug-Host.log) 和 [Release](../../../../build/d18-t03/final-verify/Release-Host.log) 检查混合附件、非法请求、重试及退出。

**复用及限制。** B3 的 Review 与 Coverage 保留原生 -1 和正常探查 -11 的区别。B2 的定点分配失败及窗口停机对照覆盖未再修改的逻辑。A1 的完整产品隐藏启动只作历史记录。本轮未重跑完整编辑器，未实测设备丢失或非 coherent 硬件。T04 接续绑定与管线准备，T05 验收 GPU 复制读回可见性、版本退休及实际命令，T06 接入统一产品入口和整帧。当前 Change [严格校验](../../../../build/d18-t03/final-verify/change-validate.json)通过。无未解决的实施缺口、偏离或建议项。完成本项后仅 7.3 待办，须同步并重查任务完整性后归档。

## 7.3 主规格同步

按 OpenSpec 1.13.2 的 spec-driven 增量建立 [vulkan-device-resources](../../../specs/vulkan-device-resources/spec.md)。只新增该能力，Purpose、9 条需求及 23 个场景与已验证的增量逐字一致，SHA-256 为 `45befe58607e8382c90fd8aab25ca00692072573864a8fe230e849801fd2533a`。原有 54 份主规格路径和字节摘要全部不变。见[同步对账](../../../../build/d18-t03/final-verify/sync.json)和[主规格严格校验](../../../../build/d18-t03/final-verify/specs-validate.json)，55/55 通过。归档时跳过重复同步。

<a id="archive-close"></a>
## 归档收尾

2026-12-13，D18-T03 完成。工件 4/4、任务 28/28，最终复核确认 9/9 项需求与 23/23 个场景有对应依据，无待解决的阻塞项、警告或建议。归档前[全量严格校验](../../../../build/d18-t03/final-verify/pre-archive-validate.json) 56/56 通过。主规格已在 7.3 同步并逐字核对，使用 OpenSpec 1.13.2 执行 `openspec archive migrate-vulkan-resources-and-views --skip-specs --yes --json`，跳过重复写入。见[归档回执](../../../../build/d18-t03/final-verify/archive.json)。

[移动对账](../../../../build/d18-t03/final-verify/archive-move.json)确认元数据、提案、设计、增量、任务及[签收阅读副本](review-signed.md#b3-evidence)共六份文件移动前后内容一致。随后按归档目录调整相对链接，历史问题单引用固定到本次签收副本。归档后[活动列表](../../../../build/d18-t03/final-verify/active.json)为空。已更新[初始开发总表](../../../../Docs/Developments/Developments.md#current-stage)与 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t03)。下一工作包 [D18-T04](../../../../Docs/Developments/D18-Vulkan.md#d18-t04) 待维护者调度，D18 尚未整体验收。

归档后[全量严格校验](../../../../build/d18-t03/final-verify/post-archive-validate.json) 55/55 通过。核对归档工件、原始签收记录、源码摘要、执行入口和本地链接后，已按[空模板](../../../../Docs/CodeReview.md.tpl)恢复实时问题单。两份文件的 SHA-256 均为 `50827035bf49b2a7aa7e993062906d3073985200e0f790d84b26f2462288f6e9`。
