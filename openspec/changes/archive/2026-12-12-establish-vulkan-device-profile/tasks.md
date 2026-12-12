# Tasks

## 1. A · 来源与构建边界

- [x] 1.1 将[当前入口](../../../../Docs/Developments/Developments.md#current-stage)和 [D18-T01](../../../../Docs/Developments/D18-Vulkan.md#d18-t01)转为实施中，记录候选分支、提交和相关工作区输入。用 [NVRHI 源码索引](../../../../Docs/Reference/NVRHI/SourceIndex.md#na)逐项核对固定 Vulkan 头、实现和直接依赖，在 [RHI 来源记录](../../../../RHI/README.md)保存源到目标、摘要口径、命名、MIT 通知和去向。复算已用文件的摘要，确认排除项未被列为实现，参考目录无改动。
- [x] 1.2 对照[设计中的差异](design.md)登记静态分发、队列族、普通绑定、Common 与首次布局、非 coherent 映射、无待决 barrier 时的 copy、失效提交和 VCB 游标。逐项给出上游位置、采用或修正理由、负责的 T 和可观察验证点，确认未把后续修正登记为 T01 已完成。
- [x] 1.3 固定 Vulkan-Headers 的来源与最小传递头，核对实际 include 闭包、许可和通知，更新 [ThirdParty 清单](../../../../ThirdParty/README.md)与[构建说明](../../../../Docs/Build.md)。从干净配置验证头文件无需 SDK 或下载，排除上游工程、未用工具和开发夹具。
- [x] 1.4 接入独立后端目标与 Platform 私有消费边界，用独立通用 RHI 消费者和后端消费者核对 Debug/Release 编译、链接及包含路径。确认通用层不需要 Vulkan、GLFW 或参考 NVRHI，产品无强制 Vulkan 导入库依赖。后续只随受影响输入补建。

## 2. A · 原生查询、准入与创建请求

- [x] 2.1 接通按需加载和实例、设备分发表，保留必要入口与有界失败原因。用实际加载结果及缺 loader 或必需入口的受控对照，确认区分失败阶段、无失效指针复用且不影响 GL 创建。对探索时的显示扩展警告按实际使用入口核对影响。
- [x] 2.2 实现逐物理设备的版本、身份、扩展、功能、队列、内存及计时限制查询。用真实枚举核对设备与驱动，另以加载环境较新但设备版本不足的对照确认单独拒绝。区分原生、转译和重复枚举，禁止合并不同候选的能力。
- [x] 2.3 实现单 Graphics 队列选择与给定 surface 的条件核对。用实际 Win32 surface 验证族索引、族内下标、队列数和窗口扩展。用分离队列族及无 surface、查询失败的代表输入核对拒因，不能把设备侧成功标成窗口可用。
- [x] 2.4 从已支持项生成最小创建请求，将实际启用集合与成功创建的身份关联。核对 timeline、动态渲染、同步 2、批量间接绘制、非零首实例和透明 TAA 的独立混合。分别去掉一个支持位和一个请求位，验证定位不同缺口。确认额外队列、RT、Mesh、descriptor indexing、bindless 和稀疏能力未因可用而启用。
- [x] 2.5 核对创建失败及创建设备后缺入口的清理与结果边界。复用同一临时消费者的受控返回值，确认首因保留、无可用结果发布、取得的原生所有权正确释放，后续合法请求可独立成功。

## 3. A · Renderer 需求与设备限额

- [x] 3.1 依据[设计的消费表](design.md)落实格式映射及用途组合查询。登记实际角色、类型、flags、用途、extent、层、mip、样本和查询结果。用同格式附件可用但组合用途失败、二维与 cube 或数组边界、缺所需样本的对照，确认拒绝范围准确。窗口单独核对 sRGB 组合、颜色写入与传输，缺截图用途不误报直连完整支持。
- [x] 3.2 沿现有生成接口与角色实际布局核对逻辑 set、寄存器偏移、阶段可见性、描述符类别及总限额。用材质和折射组合复算 19 个片元采样器的需求，以限额 19 和 18 验证边界，另核对只使用 set 3 时仍占四个位置。对照既有 ABI 与反射，确认没有改写 GLSL 或借用 GL 展平计数。
- [x] 3.3 核对缓冲范围与偏移、顶点和实例输入、间接批次、四颜色附件与深度、基础计算和存储限制。用范围可容纳但偏移失配、UI 可用但 MRT 不足及一项超限调度验证不同拒因。记录动态常量、push、内存与时间戳的独立限制，保留可选项缺口。
- [x] 3.4 在 RHI 来源或构建说明中给出基础 profile 的适用范围和后续调用边界，将当前消费者、最低需求、设备实值与限制的对照留在本 change。逐项回查实际来源，确认未向 Engine、Editor 引入原生类型、设备选择特判或额外渲染路径。

## 4. A · 最小原生验证与交审

- [x] 4.1 在 `build/d18-t01/` 内用同一临时工程消费正式查询与请求，按实际候选建立临时 instance、surface、逻辑设备和单队列。核对实际传入的功能、扩展及必要入口，提交时间线信号 0 至 1，记录提交结果、有限等待、实得值和逆序清理。失败提交不等待失败编号。至少一台真实设备完成完整基础条件和本项验证，证据不全则保留待验收。
- [x] 4.2 在空 binary tree 按[开发构建](../../../../Docs/Build.md#developer-build)离线构建 Debug 和 Release，可沿用 1.3–1.4 的同输入结果。核对两配置的代表拒绝结果、Shader 指纹与配套包，并以现有 `Physara.exe --hidden --poll-limit=3` 检查 GL 初始化、可绘制时的正常呈现及退出。只在失败或输入改变时扩大检查，不运行双后端画质、性能或安装矩阵。
- [x] 4.3 在本任务文件保留命令、候选源码与未跟踪输入、依赖及构建产物身份、配置、设备和驱动、查询与完成回执、拒因及限制。区分实跑、匹配复用、受控对照、失败和未覆盖。每个独立风险有可区分结果即停止，测试脚本、样例和临时工程仅留在对应 build 目录。
- [x] 4.4 A 自检完成后更新执行入口和 [Docs/CodeReview.md](review-signed.md)，登记待审版本、直接消费者、验证入口和证据限制。按[审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)给出 X/Y/Z 建议、当时映射与具体风险，交维护者调度独立 B，保持 B 项未勾选。

## 5. 独立审查、整改与签收

- [x] 5.1 B 首审时记录维护者确认的实际档位、模型与推理级别。独立核对来源、依赖隔离、能力判定、实际启用和最小原生证据，补齐本轮涉及的完整第一方文件注释。在问题单记录覆盖、限制及稳定 CR 或无发现结论。
- [x] 5.2 A 按 CR 整改并保留 B 注释，针对变化复验，逐项登记结果和新候选。无行为修正时说明依据，交维护者安排复核。
- [x] 5.3 B 登记实际复核配置，核对最终候选、各 CR、注释与证据。分别确认正确性和可读性，仍有问题沿原编号退回，只有签收后才完成本项。

## 6. A · 最终验证与主规格同步

- [x] 6.1 核对 B 签收的提交、已暂存及未暂存差异、相关未跟踪输入与产物身份，保留签收原件和可追溯阅读副本。在本文件记录建议、实际调度、各轮结论和限制。影响签收的输入变化交回 B 复核。
- [x] 6.2 按签收输入执行最终 OpenSpec verify 与受影响的原生验证，核对实际创建、队列完成、拒绝行为及 GL 回归。对等效复用给出匹配依据。确认所有必需场景有证据且 `openspec validate establish-vulkan-device-profile --strict` 通过。
- [x] 6.3 仅同步 `vulkan-device-profile`，逐项核对 Purpose、需求及场景，确认既有主规格未被改写，运行 `openspec validate --specs --strict` 并记录结果。按[收尾顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)办理后续归档，移动后才发生的操作及其回执留在归档收尾段。

## A 实施记录

起点为 `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba`，无暂存变更。开始时两份开发入口已有提案登记，本 change 的五个文件尚未跟踪。未复用旧构建。

### A1 设备与消费条件实测

2026-12-12，Windows x64 10.0.26300，VS 2022 MSVC 19.44.35228，Windows SDK 10.0.26100.0，CMake 3.30.0-rc4。取 [固定源码及移植差异](../../../../RHI/README.md#vulkan-profile)和[依赖记录](../../../../ThirdParty/README.md)所述输入。系统 loader 1.4.357，实例请求 1.3，启用 GLFW 提供的 KHR_surface 和 KHR_win32_surface。Debug 显式加载 Khronos 验证层，Release 使用普通实例。两配置对各自创建的隐藏 GLFW 640×360 Win32 surface 取得以下结果。

| 观察项 | Intel RaptorLake-S Mobile | NVIDIA GeForce RTX 4080 Laptop |
|---|---|---|
| API、驱动、UUID | 1.3.295，101.6129，`868088a7040000000002000000000000` | 1.4.357，621.01，`02f37c6f05fc2b5d1226a7ac6b2ed260` |
| 队列族、族内可用数、flags、时间戳有效位 | 0，1，15，36 位 | 0，16，15，64 位 |
| surface 支持用途掩码，模式数 | 31，2 | 159，5 |
| set 位置、每阶段 sampler / sampled image / resources | 32，64 / 200 / 200 | 32，1048576 / 1048576 / 4294967295 |
| UBO / SSBO 范围上限，偏移对齐（字节） | 134217724 / 1073741820，64 / 64 | 65536 / 4294967295，64 / 16 |
| 动态 UBO、push 字节、颜色附件、间接条数、每组调用 | 16，256，8，4294967295，1024 | 15，256，8，4294967295，1024 |
| 2D 边长、atom 字节、时间戳周期（ns） | 16384，1，52.0833 | 32768，64，1 |
| 内存类型 flags（十进制），枚举到 KHR/EXT swapchain maintenance1 | 1/7/15，否 | 0/1/6/14/7，是 |

两台设备在所选族均报告 Graphics、Compute、传输与该 surface 的 present 支持。实际请求同族下标 0 的一条队列，仅启用 VK_KHR_swapchain 和 timelineSemaphore、dynamicRendering、synchronization2、multiDrawIndirect、drawIndirectFirstInstance。核对动态渲染、同步、间接与窗口入口。两台物理设备均报告 indexing 和扩展 storage 格式位，本次未请求。每个配置分别取得两个成功的原生设备，时间线初值 0，仅信号提交目标 1，提交和 5 秒上限内等待均返回 VK_SUCCESS，计数器均为 1。先释放信号量和设备，再释放 surface、实例、窗口与 GLFW。另有一个 Intel 重复 UUID 单独查询，未重复计入通过设备。三个 Microsoft Direct3D12 转译候选报告 1.2.359，均在物理版本检查拒绝。

- 每设备 27 项实际格式组合查询。窗口 R8G8B8A8_SRGB 与 SRGB_NONLINEAR 配对，颜色写、混合、清除与截图要求 usage 19。以 641×359 覆盖 GBuffer 四颜色与 D32、HDR 10 mip 过滤及混合、TAA、屏幕效果、拾取和读回用途。D32 数组 1024²×16 层，RGBA32_FLOAT cube 256²×6 面、5 mip，均含单样本。基础 storage 四种格式核对 64² 二维和两层数组，R32_UINT 另核对原子位。逐项格式、usage、附加特性、形状和返回的尺寸、层、mip、样本掩码在 [Debug 回执](../../../../build/d18-t01/probe-Debug.txt)和 [Release 回执](../../../../build/d18-t01/probe-Release.txt)。
- 用本配置生成布局核对材质与体积折射（17+2 个片元 sampler）、Froxel、Deferred 集合空洞、GBuffer、UI 的 set 3、普通计算与一个动态 UBO。set 位置下限 4，核心同时使用 4 个颜色附件。检查 8 项顶点和实例输入、两条间接命令、256 字节常量子区间、64 MiB 结构化范围代表值、8×8×1 local 与 81×45×1 调度。两配置包的活动片元存储与颜色合计峰值 8，设备上限 208 / 4294967295。活动常量块最大 720 字节，结构化声明容量最大 1048576 字节。64 MiB 为独立边界检查，不作为所有绑定的最低需求。
- 各配置有 26 个受控拒绝记录。包含缺加载入口、1.2 物理版本、缺窗口扩展、无 surface 与 surface 查询错误、分族、缺截图或 sRGB 组合、缺支持位与漏请求位、错设备、注入创建失败。一次真实创建后屏蔽 barrier 入口，观测回滚销毁一次，随后重新创建及提交成功。其余对照覆盖独立附件成功但组合失败、非 MS 维度与 MS 样本集合、cube 和数组上限、每阶段与全布局 sampler 19/18、动态槽、set 位置、MRT、偏移和调度。注入结果仅证明拒绝与清理逻辑。
- 原生检查未依赖直接显示器枚举。探索期 vulkaninfo 的 KHR_display 两个显示入口警告在本次 Win32 surface 路径未出现。没有支持声明延伸至直接显示器。两台设备的主机可见类型均带 coherent，非 coherent 的真实可见性留 T05。maintenance1 仅登记扩展枚举，交换链退休留 T02。未创建交换链、分配业务图像、执行绘制或验证双后端画面与成本。

### 构建、输入与复查入口

使用 PowerShell，在仓库根运行。所有验证工程、脚本与回执仅在 `build/d18-t01/`。本轮实际从空 `clean` 构建目录开始，构建期间继续完善 Vulkan 代码后，在该目录以最终输入增量构建两配置。首次沙箱内并行 MSBuild 停滞，已停止该次任务的两个构建，保留 `product` 和 `public` 目录的旧日志，不用作通过证据。改用获准的外部执行环境，清除当前进程的 VULKAN_SDK，未卸载系统驱动或 SDK。

```powershell
$env:VULKAN_SDK = $null
$d = 'build/d18-t01'
cmake -S . -B "$d/clean" -G "Visual Studio 17 2022" -A x64
cmake -S "$d/check" -B "$d/base" -G "Visual Studio 17 2022" -A x64 -DNATIVE=OFF
cmake -S "$d/check" -B "$d/cons" -G "Visual Studio 17 2022" -A x64 -DNATIVE=ON
foreach ($cfg in 'Debug','Release') {
    cmake --build "$d/clean" --config $cfg --parallel 10 -- /nr:false
    cmake --build "$d/base" --config $cfg --parallel 5 -- /nr:false
    & "$d/base/$cfg/Public.exe"
    cmake --build "$d/cons" --config $cfg --parallel 5 -- /nr:false
    & "$d/cons/$cfg/Public.exe"
    if ($cfg -eq 'Debug') { $env:PHYSARA_CHECK_LAYER = '1' } else { $env:PHYSARA_CHECK_LAYER = $null }
    & "$d/cons/$cfg/Check.exe"
    & "$d/clean/bin/$cfg/Physara.exe" --hidden --poll-limit=3
}
```

实际按依赖分别运行，最后一次用 `--target Check --parallel 6 -- /nr:false` 增量生成原生消费者。临时工程的 Public 初版缺 UTF-8 选项，补齐 /utf-8、/W4、/WX 和 /permissive- 后两配置重建并运行通过。独立 base 只消费通用 RHI，cons 直接链接正式 Vulkan 目标和 GLFW 并编译实际私有加载文件，使用 clean 生成的同配置布局。两配置的通用消费者、Renderer、Editor 和 Runtime 编译输入均无 Vulkan 头与宏泄漏。两配置 `dumpbin /dependents` 均无 Vulkan DLL，GL 隐藏三轮均退出 0、无标准输出。缺 loader 用受控空入口核对，未在卸载 Vulkan 运行时的机器复测。

补充检查实际窗口交换时，按[参考输入](../../../../Assets/README.md#forward-参考场景)将四份文件放在各自 exe 旁。两配置用 `--hidden --benchmark-scene=Assets/Scenes/<文件> --benchmark-warmup=1 --benchmark-samples=1 --benchmark-vsync=0`，仅核对成功交换和退出，不比较性能。Intel OpenGL 4.6 Core，驱动 32.0.101.6129。

- [Debug 原场景](../../../../build/d18-t01/scene-Debug.json)在 GGX/SH 烘焙阶段超过 60 秒，退出 1，采样 0，未取得该组合通过证据。保持时限与正式程序不变。[Debug 独立对照](../../../../build/d18-t01/glcheck-Debug.json)使用 build 内从原场景移除可选 environment 后的 `D18GlCheck.scene.json`，SHA-256 `2ad04b4f2bd3b8e77f6a15677d0bccdd44473679c32ea060b7ce14abae08f41b`。实际交换票据 73，10 次 Draw，正常关闭并退出 0。
- 首次准备因 Debug 超时中断，Release 缺场景，返回 1 并保留[失败报告](../../../../build/d18-t01/glcheck-Release.json)。补齐四份原始输入后 [Release 原场景](../../../../build/d18-t01/scene-Release.json) `ForwardReference.scene.json` 实际交换票据 226，11 次 Draw，正常关闭并退出 0。未改动仓库资产。

| SHA-256 | Debug | Release |
|---|---|---|
| Physara.exe | `4a2a8d36ae740604eba6d2567406ac36dff1247cd446c21880d68455a3876a05` | `cc7a86ceb8b496f73125cbc50d94c1a6cbaf7a86ad4f7709038c0215c5bc40cb` |
| clean 下 PhysaraRHIVulkan.lib | `51874ad5abb031c84fbdef5d16689375620a7137449efead575d658aa1ec21a0` | `1e92d85c2d9eb088eaf0661279c3fa8243525b995fac5366071fe613f636ca1e` |
| cons 下 Check.exe | `cba7f6181a7e0649226a492855dc3d953e4fe8c4196e5d4468385cc30096fdf3` | `dfab28894c2a26edabfd84af1f0430c7456399c83c4631865342be7a21fadf23` |
| compilerFingerprint | `ae0c6de07edffe34edfa82c3cf60f75c11a13b0f460d9ffa7a3402b913631562` | `67a0bbd4f222cbe04c691f2f415b80037104d51364e5c114a7520e095387de83` |
| 381 包集合 | `04f3c7752bd9d4c447de1ea50e6501b48ca3f27a75589c5a9a21a5ca565c7e33` | `0450cedefa946351fbf3da14ff6e5193c61b2b32a1290030e48e25fd23a0f112` |

- `python build/d18-t01/source.py` 复算固定输入，20 份 NVRHI 文件与当前 HEAD 的 LF 内容一致。v1.4.357 下载归档 SHA-256 `7dc0dbcf1d49dd3d7da3761c251c6097dfbaac475321a4a8a99269d3d5abecdc`，PAX commit 对应第三方清单。闭包 14 头与 3 许可逐份匹配。下载只用于本次依赖取得。
- `python build/d18-t01/packages.py` 核对 381 对包校验和、contentHash、产品包第二行阶段摘要、单配置工具指纹、两配置 ABI、SPIR-V 1.3 和活动反射到生成接口的对应关系。集合摘要按文件名升序逐行拼接名称、空格、文件小写 SHA-256 和 LF。StaticForward 的 ABI 为 `0b07cf798b5ba8b014f6bc7c9be284530cfee68c336067b073e67dac1a22d617`。首版临时检查误把产品的双行 stamp 当单值，已按 BuildDriver 与 GraphicsCodeHash 的真实协议修正并复查。
- 重建或修改前可用 `python build/d18-t01/verify.py` 对照 [A1 清单](../../../../build/d18-t01/handoff.json)，SHA-256 `cbe133b60a4d3fd0c0d625d539263d67b23babdf8ecfd517fb772007b371fe94`。含本次变更的非 Markdown 产品输入、临时消费者与关键产物、资产及回执。产品报告中的 exe、场景、已加载包与实际配置逐一匹配。清单不替代当前 Git diff 和未跟踪文档检查。后续独立重建保留各自身份，不以二进制逐字节相等作为重新构建的通过条件。

### A1 交接

2026-12-12，A 完成本地检查，已交[当前问题单](review-signed.md)。建议 B 首审 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)（GPT-6.3 Astra，`max`），重点独立核对实际启用、受控失败与设备回滚、跨集合与格式组合限额、源码到回执的一致性。实际调度、首审及签收待维护者和 B 登记，尚未执行最终 verify、主规格同步或归档。

### B1 首审

2026-12-12，B 核对 A1 输入、来源与产物，补齐第一方注释。[首审问题单](review-signed.md)所列 CR-001 至 CR-004 分别涉及透明 TAA 独立混合、无呈现族时的查询前提、图像过滤限制和角色验收条件。[Debug](../../../../build/d18-t01/b1/B1-Debug.log) 与 [Release](../../../../build/d18-t01/b1/B1-Release.log) 均观察到两块 GPU 物理支持独立混合但请求关闭，模拟所有族不支持窗口后仍有 3 次后续查询，D32 过滤 blit 与 4× MS 线性采样预检均误通过。首审未通过，待 A 整改。实际审查档位、模型及推理级别待维护者确认。

<a id="a2-recheck"></a>
### A2 整改与本地复验

2026-12-12，基于 `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba` 的未暂存候选。保留 B1 在 5 份 C++ 与 2 份 CMake 的注释，按新增功能与过滤约束更新接口说明。A1 创建集合与角色准入结论由下表替代，原始回执保留。当前[问题单](review-signed.md)待独立复核，建议沿用 X 档（GPT-6.3 Astra，`max`）。首审实际配置待维护者确认，B 复核尚未调度。

| 发现 | A 修正 | Debug 与 Release 复验 |
|---|---|---|
| CR-001 | [设备计划与创建](../../../../RHI/Vulkan/Profile.cpp)将透明 HDR 与 TAA 整数标记所需的 `independentBlend` 列入基础请求，按名称初始化各位。保留单队列及可选扩展格式边界 | 两设备实际创建参数均启用，支持、计划和创建结果均为 1。窗口与纯设备请求各清一次支持位、请求位，分别拒绝于 `supported.independentBlend`、`request.independentBlend`。每配置 13 个标记包均有位置 0 float4 和位置 1 uint32，VolumeIblShadowsTaaMarker 双附件布局通过 |
| CR-002 | 无支持族时停止窗口探查，失败只记入窗口快照 | 重链原探针，2 族全否时能力、格式、模式调用合计 0，`surface.noPresentFamily`，纯设备可用。另从支持入口注入 surface 丢失，保留原函数名与返回码 -1000000000。分族拒绝、同族通过 |
| CR-003 | [描述预检](../../../../RHI/Vulkan/Capabilities.cpp)先判断操作是否合法 | D32 过滤 blit 与 4× MS 线性采样均报 `image.description`。单样本 RGBA16_FLOAT 过滤 blit、D32 读取和 4× MS 逐样本读取条件通过。未执行这些图像操作 |
| CR-004 | 只改[验证消费者](../../../../build/d18-t01/a2/native.cpp)和[包检查](../../../../build/d18-t01/a2/packages.py)，先记提交，再分开核对图形、计算、可选项和压力观察 | 每配置每设备 29 项图像角色、10 项可选组合和 1 项额外容量均满足查询条件。受控移除两种过滤位与一种原子位，重查相同角色，基础计划和 29 项保持通过 |

#### CR-004 角色与限额

- 在 641×359 上以 [ScreenMipCount 和 AddDepthHierarchy](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) 核对 R32_FLOAT，接触阴影与 AO 取最高级 0–4，[层级预览](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)另取最高级 9。相应请求为 1–5、10 级，颜色附件与 sampled 用途，按 texel 读取。RG32_FLOAT 景深同用途、单级。另查 RGBA16_FLOAT 折射背景 10 级双向传输和线性 blit，与单级 HDR 合成分开。
- [阴影预算](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)取 32 MiB、16 层与实际边长的交集。D32 数组分别查 256²×16、512²×16、1024²×8。1024²×16 单列 64 MiB 压力观察。RGBA32_FLOAT cube 按天空 256² 单级、GGX 256² 五级、Charlie 64² 五级核对六面与过滤。
- 64² 的 R32_FLOAT、R32_UINT、RGBA8_UNORM、RGBA16_FLOAT 分别查二维及两层数组 storage，R32_UINT 再各查一次原子。Intel 受控快照移除 R32_FLOAT 与 RG32_FLOAT 线性过滤及 R32_UINT 存储原子位，仅额外两项线性请求与两项原子报 `image.optimalTilingFeatures`，普通存储仍可用。查询不证明实际 Shader 读写或原子执行。
- [包回执](../../../../build/d18-t01/a2/packages.log)复核两配置各 381 包、ABI、指纹和集合摘要，与 A1 匹配。按配置生成 `Measured.hpp` 给同配置消费者。片元活动存储资源与输出合计峰值均为 8，首个达到峰值的是 StaticForwardPlusAnisotropyIblShadows。Intel 上限 208，NVIDIA 4294967295。模拟上限 8 通过、7 报 `maxFragmentCombinedOutputResources`。常量 720 B 和结构化声明容量 1048576 B 分别核对，64 MiB 整段绑定只作补充。计算布局与调度另列。

#### A2 输入与复现

- [清单](../../../../build/d18-t01/a2/handoff.json) SHA-256 `d65ff68f0e766492d3491e2472dde5b1c00f25aaf0cd627061a821b20f1abc9d`。根目录运行 `python build/d18-t01/a2/verify.py` 核对 35 项改动输入、45 项检查材料及原清单的 78 项材料。两份持续填写的交接文件（本文件与问题单）单独核对。另实跑 `python build/d18-t01/source.py`，20 份 NVRHI、14 份固定头、3 份许可匹配。
- [独立工程](../../../../build/d18-t01/a2/CMakeLists.txt)以子目录引入正式工程，清空进程内 VULKAN_SDK，VS 2022 x64 重建 PhysaraRHI、PhysaraRHIVulkan、PhysaraPlatform 及依赖，原 [B1 探针](../../../../build/d18-t01/b1/Probe.cpp)重新链接。[重放 Debug](../../../../build/d18-t01/a2/B1-on-A2-Debug.log) · [Release](../../../../build/d18-t01/a2/B1-on-A2-Release.log) · [原生 Debug](../../../../build/d18-t01/a2/native-Debug.log) · [Release](../../../../build/d18-t01/a2/native-Release.log)。如需独立重建，在 `build/d18-t01/` 新建同级目录，复制 A2 的 CMakeLists.txt、native.cpp、packages.py、replay.ps1。先将脚本副本中固定的 `build/d18-t01/a2/` 全部替换为新目录的仓库相对路径（带末尾斜杠），再运行该目录的 `replay.ps1 -Configure`，保留 A2 原件。
- 两配置各用隐藏 Win32 surface，A2 Debug 开启 Khronos 验证层，Release 不要求层。Intel 101.6129 与 NVIDIA 621.01 各完成单队列时间线 0→1，重复 Intel UUID 不计入设备数。3 个 1.2 候选仍拒绝。每配置受控拒绝 36 次，缺 barrier 入口时销毁一次，正常设备均释放。日志无 VUID 或验证错误。
- 复用 A1 的公共头隔离、包和 GL 冒烟记录。根与 ThirdParty CMake、Shader 输入和 GL 产品路径未改，A2 未重建或重跑完整产品。Debug 原场景烘焙 60 秒超时仍保留，去环境对照票据 73，Release 原场景票据 226。未验证非 coherent 可见性、产品交换链、图形管线或像素结果。未执行最终 verify、主规格同步或归档。

A2 自检通过 `git diff --check`、未跟踪第一方文本的空白与冲突标记检查、7 份文档的 300 个本地链接及锚点检查。`openspec validate establish-vulkan-device-profile --strict` 通过，`openspec validate --all --strict` 为 53/53。5.2 已完成，5.3 和第 6 节保持未勾选。

### B2 独立复核与签收

2026-12-12，B2 签收 `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba` 的未暂存 A2。[A2 清单](../../../../build/d18-t01/a2/handoff.json)核对通过，正式输入未再改变。CR-001 至 CR-004 全部关闭，代码正确性与注释可读性均通过。[签收问题单](review-signed.md)原件 SHA-256 为 `769f23b329e38d1df15d08839a29c39cde259fad96cee4538d046b15baaa9d60`。B1 和 B2 的实际档位、模型、推理级别待维护者确认。

- 从工作区独立编译 Vulkan 查询、创建与 Platform 加载代码，复用 A2 的同配置 PhysaraRHI 和 glfw。执行 [原始反例及原生重放](../../../../build/d18-t01/b2/replay.ps1)和[补充角色检查](../../../../build/d18-t01/b2/roles.ps1)。两配置各复算 381 个包，13 个标记程序为双输出，片元峰值为 8。Intel 101.6129、NVIDIA 621.01 均启用独立混合，窗口设备时间线 0→1。所有队列族都不支持 surface 时，能力、格式和呈现模式的查询次数均为 0。两项非法过滤均被拒绝。
- [Debug](../../../../build/d18-t01/b2/Debug/native.log) 和 [Release](../../../../build/d18-t01/b2/Release/native.log) 的原生结果均与 A2 逐行一致。每配置 36 项受控拒绝，限制过滤和原子位后 29 项必需图像查询仍通过。A2 表中 `ao/contact` 的 R16_FLOAT 只对应 AO。B 另核对接触阴影实际使用的 R8_UNORM 颜色附件与采样组合、拾取图标 R32_UINT 实例属性和无窗口扩展的设备创建，见[补充 Debug](../../../../build/d18-t01/b2/Debug/Roles.log)及 [Release](../../../../build/d18-t01/b2/Release/Roles.log)。
- 本轮沿用 A1 的 OpenGL 交换回执及 Debug 原场景超时限制。未验收 Vulkan 图形管线、像素、非 coherent 可见性或呈现退休。最终验证、规格同步与归档由 A 接续第 6 节。

## A 最终验证

### 6.1 签收身份与留存

2026-12-12，A 核对 B2 签收的 `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba`，暂存区为空。以 `git diff HEAD`、`git status --short -uall` 核对工作区。A2 清单摘要与 B2 一致，最终重放前后各用 `python build/d18-t01/a2/verify.py` 核对 35 项输入、45 项配套材料及 A1 的 78 项材料。此后仅做签收留存、主规格同步、归档与状态更新，原 A2 清单按签收时路径和文档状态解释。

- [问题单原件](../../../../build/d18-t01/final-verify/signed/review-signed-original.md) SHA-256 为 `769f23b329e38d1df15d08839a29c39cde259fad96cee4538d046b15baaa9d60`，与 B2 登记值一致。[签收时任务原件](../../../../build/d18-t01/final-verify/signed/tasks-signed-original.md) SHA-256 为 `86e3395fe333cdd432587efb612b556a47960ab8b2fa209de5b8c431cb838ddc`。[阅读副本](review-signed.md)只调整相对链接，保留当时的状态、发现、勾选与复核原文。
- A 建议 X 档（GPT-6.3 Astra，`max`）。维护者调度的独立 B 会话完成 B1 首审与 B2 复核。实际档位、模型和推理级别均待确认。B1 提出两项 P1 和两项 P2 并补注，A2 逐项整改，B2 关闭 CR-001 至 CR-004，代码正确性与注释可读性均通过。

### 6.2 验证结论

**完整性**　签收时 20/23 项完成，余下三项为 A 收尾。对照 proposal、design、增量规格和任务记录，6 条新增需求、19 个场景均有实现与检查依据。本轮不改变产品代码。

| 增量规格与场景数 | 正确性核对 | 对应证据 |
|---|---|---|
| 来源与隔离 · 2 | [来源表](../../../../RHI/README.md#vulkan-profile)、[第三方记录](../../../../ThirdParty/README.md)、[后端目标](../../../../RHI/Vulkan/CMakeLists.txt)与 Platform 私有加载 | `source.py` 重核 20 份 NVRHI、14 头与 3 许可。复用 A1 空目录构建和通用消费者隔离，核对两配置产品均无 Vulkan 静态导入 |
| 物理设备与队列 · 4 | [加载](../../../../Platform/VulkanLoader.cpp)与 [Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) 14–356 按设备及 surface 选择 | 缺入口、低版本、分族、未查询与查询失败分别拒绝。全族不支持时后续查询 0 次，纯设备仍可用 |
| 启用与回滚 · 3 | Profile.cpp 293–文件末尾的计划、复核、创建及入口绑定 | 独立混合缺支持与漏请求各自定位，窗口只启用交换链扩展，纯设备不启用窗口扩展。创建失败无结果，缺 barrier 入口回滚一次 |
| 图像用途 · 4 | [Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 40–217 与 CheckWindow | 独立附件和组合用途、D32 与 MS 过滤、层数与样本、窗口格式和传输条件均有正反例。R16_FLOAT 仅计 AO，接触阴影以 B2 补测的 R8_UNORM 颜色附件加 sampled（usage 20）为准 |
| 渲染器限制 · 4 | Capabilities.cpp 219–文件末尾，生成布局与实际包反射 | 19/18 采样器、稀疏 set、偏移、四附件、片元峰值 8/7、工作组限制。另以 B2 的 R32_UINT 拾取实例属性对照。屏蔽可选位不改变基础结果 |
| 原生资格与限制 · 2 | [设备结果](../../../../RHI/Vulkan.hpp)和签收版临时消费者 | 两配置均观察到单队列信号完成。Intel 未报告 maintenance1，NVIDIA 有该扩展。两者均无主机可见且非 coherent 的内存类型，未验收非 coherent 可见性及呈现退休 |

**一致性**　实现符合设计 1–5。通用 RHI 不承担原生依赖，Platform 借用 GLFW，实际请求与物理查询分开，消费者决定用途与规模。现有三路径共用 Shader ABI，产品入口仍为 OpenGL。未发现阻塞项或需要重新交 B 的输入变化。

**最终实跑**　复算 A2 包检查副本，Debug 与 Release 各 381 个包，活动峰值和生成头与 A2、B2 一致。在根目录执行 [Final.ps1](../../../../build/d18-t01/final-verify/Final.ps1)，复用签收版 Check、Recheck 可执行文件，另将 B2 Roles.cpp 重新链接到 A2 同配置正式库。两配置三组输出均与 B2 逐行相同。Intel 101.6129 和 NVIDIA 621.01 各完成 0→1，每配置 36 项受控拒绝与 1 次回滚。Debug 原生消费者启用验证层，未见 VUID 或验证错误。两配置 GL 产品 `--hidden --poll-limit=3` 均退出 0。[Debug](../../../../build/d18-t01/final-verify/Debug/native.log) · [Release](../../../../build/d18-t01/final-verify/Release/native.log) · [运行摘要](../../../../build/d18-t01/final-verify/native-run.log) · [最终输入](../../../../build/d18-t01/final-verify/final-inputs.json)

**匹配复用**　未重建完整产品。A2 变更限于 Vulkan 准入与注释，GL 路径、根与 ThirdParty CMake、Shader 输入未变。核对产品、场景摘要、已加载 Shader 与退出记录，复用 Debug 去环境票据 73、Release 原场景票据 226。Debug 原场景烘焙超时仍保留。未在卸载 Vulkan 运行时的系统实测，未验证产品 Vulkan 交换链、绘制或像素输出。`openspec validate establish-vulkan-device-profile --strict` 通过。

### 6.3 主规格同步

按 OpenSpec 1.13.2 的 spec-driven 变更范围，仅新增 [vulkan-device-profile](../../../specs/vulkan-device-profile/spec.md)。Purpose 和全部 6 条需求、19 个场景与增量逐字一致。主规格 SHA-256 为 `134353d21ab0bd5f0d5e3bcfaa4a1b07ae1a5c0a84ad4b918920514802b14f43`。原有 52 份主规格的路径与字节摘要全部不变。[同步核对](../../../../build/d18-t01/final-verify/sync.json)及 [主规格严格校验](../../../../build/d18-t01/final-verify/specs-validate.json)通过，53/53。归档时跳过重复同步。

<a id="archive-close"></a>
## 归档收尾

2026-12-12，D18-T01 完成。归档前 23/23 项完成，六类验证均有对应依据，未发现待整改项。[严格校验](../../../../build/d18-t01/final-verify/pre-archive-validate.json)通过 54/54（53 份主规格与 1 个 change）。已单独核对主规格，使用 OpenSpec 1.13.2 执行 `openspec archive establish-vulkan-device-profile --skip-specs --yes --json`，保留 [归档回执](../../../../build/d18-t01/final-verify/archive.json)。

[移动对账](../../../../build/d18-t01/final-verify/archive-move.json)确认元数据、提案、设计、增量、任务和签收副本六份文件移动前后逐字节相同。随后调整相对链接，历史问题单指向[签收阅读副本](review-signed.md)。核对除链接外的签收原文、正式代码及 52 份既有主规格均未改变。归档后[活动列表](../../../../build/d18-t01/final-verify/active.json)为空，[全量严格校验](../../../../build/d18-t01/final-verify/post-archive-validate.json)通过 53/53。

完成签收留存、归档与链接核对后，实时问题单已按[空模板](../../../../Docs/CodeReview.md.tpl)逐字节恢复。[初始开发总表](../../../../Docs/Developments/Developments.md#current-stage)和 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t01)已确认本项验收，下一工作包 [D18-T02](../../../../Docs/Developments/D18-Vulkan.md#d18-t02) 待维护者调度。
