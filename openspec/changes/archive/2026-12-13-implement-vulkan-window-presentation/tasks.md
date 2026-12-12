# Tasks

## 1. A · 窗口所有权与创建边界

- [x] 1.1 依据 [D18-T02](../../../../Docs/Developments/D18-Vulkan.md#d18-t02)、[宿主合同](../../../specs/native-window-host/spec.md)和[设计 1](design.md)拆出共用窗口阶段，接入 Platform 私有 VulkanDeviceHost 入口。编译正式 Platform 与原生消费者，确认公共头和 Engine 未引入 Vulkan 类型、GLFW 或新的窗口虚函数，现有 GL 工厂仍要求验证设备就绪。
- [x] 1.2 让两条路径沿用同一进程占用、窗口身份、线程和重入保护。在原生调用处观察第二宿主、跨线程、回调重入和停止后的请求均先被拒绝，合法宿主及回调不受影响。验证释放后新身份可占用，旧宿主重复关闭无副作用。
- [x] 1.3 接通 GLFW_NO_API 的可见与隐藏窗口和[输入发布](../../../specs/window-input/spec.md)。以实际轮询、有限等待、最小化恢复和关闭意图核对逻辑尺寸、像素、缩放及事件顺序，确认没有 GL 激活、WGL 设置或隐式窗口销毁。创建中断保留带阶段和原生来源的首错并恢复原回调。

## 2. A · 设备、表面与交换链

- [x] 2.1 沿 [T01 创建链](../../../../RHI/Vulkan/Profile.cpp)增加按需的 KHR 或 EXT maintenance1 支持查询、请求复核及成功记录。核对实例依赖、设备扩展、特性位和获取到的释放入口。用缺特性或漏请求、缺入口验证拒因和创建后回滚。纯设备与原有基础窗口请求不得自动开启新扩展。
- [x] 2.2 在宿主持有实例、实际 surface、选定设备及其单队列，明确借用的队列与分发寿命。逐候选记录设备和驱动、所选族、拒因及实际创建清单。用不具备呈现退休条件的候选验证仅限制窗口路径，合格候选独立通过。按结果更新 [RHI 能力说明](../../../../RHI/README.md#vulkan-profile)与[构建说明](../../../../Docs/Build.md)。
- [x] 2.3 按[设计 3](design.md)核对每代实际范围、数量、变换、复合透明度、FIFO、sRGB 配对及附件混合和双向传输。核对固定范围或可选范围的边界、数量上限为零的含义及实际图像数与请求不同时的记录。缺用途或不兼容组合不得创建或发布伪目标。
- [x] 2.4 建立完整代、按图像记录和有界槽的原生对象。验证首建中断和图像枚举或配套对象失败都不发布部分结果，按依赖反序清理，保留首错并可重新建宿主。

## 3. A · 单次取得、提交和取消

- [x] 3.1 接入有界槽和有限 acquire，区分 Suspended、Retry、成功、失配与致命结果。观察零像素、最小化、忙槽、NOT_READY、TIMEOUT、OUT_OF_DATE 都没有新凭据或未发生的等待。SUBOPTIMAL 必须保留有效图像及同步责任。
- [x] 3.2 以窗口代、槽、交换链代和取得号关联实际 imageIndex，区分 CPU 活动取得与在途记录。用返回下标与槽不一致的序列，以及过期、错槽、重复结束、越阶段和编号耗尽对照，核对拒绝不改变合法取得且不重复发出原生工作。
- [x] 3.3 用宿主命令存储完成一次全图清色、布局交回、单次提交与呈现。实测 acquire 等待覆盖首次访问、最后写入后发出 render-finished，呈现等待同一信号并关联独立 fence。记录提交接受值、实得完成值、实际尝试与 VkResult，核对没有凭呈现返回发布 GPU 完成。
- [x] 3.4 在提交前取消或交接失败时接管图像。执行仅消费取得信号的等待提交，观察完成后显式归还。分别取消首张未初始化图像和复用图像，立即撤销调用方临时存储，连续取消次数超过实际图像数后仍能正常呈现。检查无重复等待、未定义读取、误报有效帧或伪造业务票据。
- [x] 3.5 覆盖取消提交未被接受、释放失败和正常提交已接受后再取消。核对 acquire fence、保留的设备工作和原生图像责任分别由谁收拢，未接受值不进入等待，已交接工作不被重复提交或提前回收。

## 4. A · 呈现退休、重建与退出

- [x] 4.1 按[设计 5](design.md)区分成功、SUBOPTIMAL、呈现 OUT_OF_DATE、SURFACE_LOST 及明确未入队的内存错误。检查提交值始终保留，已入队路径仍追踪呈现 fence，未入队路径不等未绑定 fence，按真实归属处置未消费信号与图像。
- [x] 4.2 在正常回收、重建及关闭共用按代退休判断。控制呈现完成观察晚于渲染完成，证明这段时间内没有提前重用信号量、销毁链或无限增加旧代。允许事件处理，证据齐全后才释放，正常帧及重建不依赖全设备等待。
- [x] 4.3 合并连续窗口变化和失配，在帧边界结束旧取得并按最新可用范围重建。实测非零变化、暂停、恢复及重建后再次呈现，覆盖重复同尺寸失配，拒绝旧凭据。确认独立 View 调整不触发建链，新建失败不恢复已销毁链。
- [x] 4.4 按[关闭合同](../../../../Docs/Architecture.md#shutdown)分别验证有活动取得、有待退休呈现时的关闭。首轮 Pending 保留原生环境并停止新工作，后续收拢成功只释放一次。核对设备子对象、交换链、设备、surface、实例、窗口和 GLFW 的实际清理顺序。
- [x] 4.5 用受控结果区分提交失败、完成观察异常和确认的 DEVICE_LOST。核对首因、停止锁存、最后有效值和销毁序列。设备仍可用时不得跳过既有工作，失效时不得等待失败编号、继续发帧或自动恢复。

## 5. A · 集成验收与交接

- [x] 5.1 在 Windows x64 Debug、Release 各用至少一台合格真实设备贯通“取得 → 呈现 → 取消 → 再取得 → 窗口重建 → 再呈现 → 退出”。按配置核对 [7 条需求](specs/vulkan-window-presentation/spec.md)的正反例。可用时启用 Khronos 验证层，核对同步及对象寿命诊断，层不可用时记录缺口。没有真实正例则保留待验收。
- [x] 5.2 按[开发构建与运行入口](../../../../Docs/Build.md#developer-build)核对两配置正式消费边界与 GL 回归。运行现有 `Physara.exe --hidden --poll-limit=3`，核对 GL 就绪、事件、可绘制时的交换证据及正常退出。若三轮未证明实际交换，补一笔现有成功交换检查。记录无 Vulkan 产品开关与无新增静态 loader 依赖。
- [x] 5.3 将命令、基准提交、暂存与未暂存差异、相关未跟踪输入、配置及二进制身份、设备/驱动、实际序列、拒因和限制留在本文件。开发消费者、受控分发和原始回执仅放 `build/d18-t02/`，不得在正式代码留注入开关。受控调用不向驱动转发非法操作，不把模拟结果当成原生通过。已有证据能区分相同风险时复用并注明匹配依据，不扩展至画质、性能或安装矩阵。
- [x] 5.4 核对[开发入口](../../../../Docs/Developments/Developments.md#current-stage)及 D18 分卷的状态和链接。在[当前问题单](review-signed.md)登记唯一交审版本、必要证据、直接消费者和未覆盖项。按[调度表](../../../../Docs/Developments/AgentModels.md#review-tier)给出 X/Y/Z 建议、当时映射与具体风险，交维护者调度 B。

<a id="review-loop"></a>
## 6. 独立审查、整改与复核

- [x] 6.1 B 登记首审实际配置，独立核对候选、共享窗口前提、创建链、图像身份、取消及两类完成依据。复核真实与受控回执，补全涉及的第一方文件注释，按稳定 CR 编号记录问题或无发现结论。
- [x] 6.2 A 沿原问题单逐项整改并保留 B 注释，按改动重验，登记修正、实测、复用与新候选。无行为修改时说明依据，仅勾选 A 项并交维护者安排复核。
- [x] 6.3 B 登记复核配置，核对最终输入、每项 CR 和注释覆盖。分别确认代码正确性与注释可读性，未通过沿原编号退回，签收后才完成本项。

## 7. A · 签收后的最终验证与同步

- [x] 7.1 核对签收提交、实际工作区与证据身份，保存签收原件和可追溯阅读副本，记录档位建议、实际调度、CR 结论与限制。若签收后改变影响行为或构建的输入，交 B 复核受影响部分。
- [x] 7.2 按签收输入执行最终 OpenSpec verify 和受影响的原生验证，核对设备、交换链代、提交完成、呈现退休、失败收拢及 GL 回归，说明复用范围。确认所有场景均有对应依据且 `openspec validate implement-vulkan-window-presentation --strict` 通过。
- [x] 7.3 仅同步 `vulkan-window-presentation`，核对 Purpose、需求与场景，确认其他主规格未被改写，运行 `openspec validate --specs --strict` 并留存结果。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)办理后续收尾，移动后的结果另记在归档收尾段。

<a id="a1-checks"></a>
## A1 实施与本地自检

2026-12-12，D18-T02。基准 `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`，无暂存。起始工作区为两份计划入口和本 change 的五份文件。产品变更限于 Core 原生错误来源、Platform 私有构建与宿主、RHI Vulkan 设备请求和分发。共用代码与新增文件按 `git diff HEAD` 和 `git status --short -uall` 一起交审。未修改 Engine 渲染路径、GL 产品选择、Shader 或参考快照。

### 实现与责任

- 1.1–1.3　[宿主操作](../../../../Platform/HostOperation.hpp)沿用现有线程、重入、输入故障和回调保护。[GLFW](../../../../Platform/GlfwWindow.cpp)共用同一进程占用、窗口身份和释放顺序。GL 的创建、WGL 和 RHI 就绪条件保留。新入口只在 Platform 内显式使用，未在公共 RHI、Renderer、Editor 和 Runtime 的编译输入引入原生 Vulkan 头或分发宏。
- 2.1–2.4　[Profile](../../../../RHI/Vulkan/Profile.cpp)按实际实例与设备依赖选择维护路径，纯设备和基础窗口不自动启用。实测三种创建请求的设备扩展数依次为 0、1、2，最后一项才请求维护位。[原生宿主](../../../../Platform/VulkanDeviceHost.cpp)串行装配并逐候选记录拒因。[交换链](../../../../Platform/VulkanSwapchain.cpp)按实际 surface 限制和图像数建代。设备、队列、交换链图像各自明确所有与借用。
- 3.1–4.5　[窗口协议](../../../../Platform/VulkanPresentation.cpp)区分已取得、已提交、等待显式归还、等待呈现退休和不确定状态。取得凭据只用于本次交接。取消通过空工作提交等待取得信号，再按真实完成显式释放。正常路径完整清色并交回 Present。时间线记录已接受工作，整批提交 fence 保护同批信号，呈现 fence 保护已入队的呈现引用。关闭和重建共用回收判断，不作全设备等待。

### 复查入口与范围

在仓库根运行。先核对 [A1 清单](../../../../build/d18-t02/handoff.json)，再按需要在独立同级目录复验，保留原件。脚本使用本机 VS 2022 x64 工具环境，路径按本机安装位置调整。开发目录内的脚本、临时消费者、场景和回执不进入默认目标。下列为本次路径，独立重建时同步替换脚本内的工作包路径。

```powershell
python build/d18-t02/Verify.py
$env:VULKAN_SDK = $null
$d = 'build/d18-t02'
cmake -S . -B "$d/product" -G "Visual Studio 17 2022" -A x64
foreach ($cfg in 'Debug','Release') {
    cmake --build "$d/product" --config $cfg --target Physara --parallel 6 -- /nr:false
    & "$d/Run.ps1" -cfg $cfg -test Native -Visible
    & "$d/Run.ps1" -cfg $cfg -test Boundary
    & "$d/Run.ps1" -cfg $cfg -test Controls
    & "$d/Run.ps1" -cfg $cfg -test Rollback
    dumpbin.exe /DEPENDENTS "$d/product/bin/$cfg/Physara.exe"
}
& "$d/GL.ps1"
```

从空 product 目录配置，开发期间预构建，按最后输入增量构建 [Debug](../../../../build/d18-t02/final-Debug.log) 和 [Release](../../../../build/d18-t02/final-Release.log)。临时消费者经 [Run.ps1](../../../../build/d18-t02/Run.ps1) 以 C++20、MSVC 19.44、/W4 /WX、同配置 CRT 直接链接正式静态库。测试对私有状态的观察和分发替换只在消费者内。初次临时脚本多退一级目录导致 C1083，唯一错误日志已移回本包，脚本已修正。预检的 Windows 头宏冲突和验证层弃用设置警告也已在临时消费者中修正。早期结果不作验收依据。

### 5.1–5.3 实跑、受控对照与限制

| 本地消费者 | Debug | Release | 核对结果 |
|---|---|---|---|
| [Native.cpp](../../../../build/d18-t02/Native.cpp) | [回执](../../../../build/d18-t02/Debug/Native.log) | [回执](../../../../build/d18-t02/Release/Native.log) | Win32 隐藏与可见窗口均在 NVIDIA GeForce RTX 4080 Laptop、驱动 621.01、族 0 上启用 KHR 路径。初始 420×280、FIFO、请求及实际图像各 3。两窗口各取消 6 次，槽号与图像下标独立。可见窗口呈现票据 2、8，resize 后第 2 代为 10，最小化恢复后第 3 代为 11。最后分别带未提交取得及已提交未呈现取得关闭 |
| [Boundary.cpp](../../../../build/d18-t02/Boundary.cpp) | [回执](../../../../build/d18-t02/Debug/Boundary.log) | [回执](../../../../build/d18-t02/Release/Boundary.log) | GLFW 关闭意图未销毁窗口。受控零像素暂停，恢复后重新呈现。截获请求下限 2 并在驱动允许范围内提高到 3，宿主枚举并按真实的 3 张图像运行 |
| [Controls.cpp](../../../../build/d18-t02/Controls.cpp) | [回执](../../../../build/d18-t02/Debug/Controls.log) | [回执](../../../../build/d18-t02/Release/Controls.log) | 缺维护位、遗漏请求、缺分发入口、缺用途或配对、枚举不完整及配套对象失败均被拒绝。设备创建后缺入口回滚一次。检查编号耗尽、取得暂不可用、失配、分离的完成证据、失败提交、释放或观察失败和失效停止 |
| [Rollback.cpp](../../../../build/d18-t02/Rollback.cpp) | [回执](../../../../build/d18-t02/Debug/Rollback.log) | [回执](../../../../build/d18-t02/Release/Rollback.log) | 在独立进程指定不存在的驱动清单，失败停在 GLFW 必需扩展查询，保留窗口代和操作，恢复原回调。随后 GL context 和验证设备可用，拒绝另一个 Vulkan 占用。与 Vulkan 活动时拒绝 GL 宿主、跨线程及重入检查合并覆盖 |

- 分发对照只在开发消费者中进行。NOT_READY、TIMEOUT、未入队的内存错误和无在途工作的 DEVICE_LOST 不转发对应失败操作。SUBOPTIMAL 及已入队的呈现错误由成功原生调用后替换返回值，保留真实等待和清理。人为延迟呈现 fence 观察时，时间线已达到仍不能重建或停止。未入队呈现的时间线为 1，延迟提交 fence 后仍禁止释放。未诱发真实设备丢失、驱动内存耗尽或 surface 丢失。
- [设备枚举](../../../../build/d18-t02/capabilities.log)与当前创建回执分别保存。Intel 101.6129 无匹配设备维护扩展，Microsoft 转译候选不满足版本，继续选择 NVIDIA。没有将 Intel 的 T01 设备侧结果记成窗口通过。未强制切换到仅 EXT 路径。Debug 的 Native、Boundary、Controls 使用 Khronos 验证层并请求同步检查，最终日志未见 VUID、验证错误或同步冲突。Release 不要求验证层。未覆盖卸载系统 loader、通用 Vulkan 命令、整帧、UI 合成、像素正确性或成本。
- [GL 回归](../../../../build/d18-t02/GL.ps1)实跑同配置产品，隐藏三轮均退出 0。为独立证明实际交换，复用仓库 ForwardReference 模型，在构建目录复制场景并去掉可选 environment，预热 1、采样 1、VSync 0。Intel OpenGL 4.6 上 [Debug](../../../../build/d18-t02/Debug/gl-receipt.json) 票据 122、[Release](../../../../build/d18-t02/Release/gl-receipt.json) 票据 13，各 10 次 Draw，实际交换并完成关闭。[Debug 依赖](../../../../build/d18-t02/Debug/deps.log)和 [Release 依赖](../../../../build/d18-t02/Release/deps.log)无 Vulkan 静态导入。本轮没有沿用 T01 的二进制或结果作为通过证据。
- 清单 SHA-256 `4c93d6f005b5946f3304d5e5a1e02064e2eacd438f67dff3d225f8f4226461a8`，以 [Verify.py](../../../../build/d18-t02/Verify.py) 复核 21 项工作区输入、90 项检查材料、两配置各 381 包集合及实际加载的 4 个程序。按需核对库、可执行文件、场景、配套资产和回执。问题单与本文件为持续记录，另行对照。开发目录清理后保留上述复测方法、场景差异、原生结果和支持边界。

### 5.4 首审交接

2026-12-12，A1 已交[实时问题单](review-signed.md)。建议 B 采用 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，当时映射 GPT-6.3 Astra，`max`。重点核对跨 API 窗口独占、实际扩展及特性启用、取消和呈现失败后仍持有的同步责任、重建与关闭时的两类完成依据。实际配置及独立审查由维护者与 B 登记。尚未签收，未执行最终验证、主规格同步或归档。

A1 最终交审前检查通过 `git diff --check`、新增文件空白与冲突标记检查、9 份文档的 339 个本地链接及锚点检查、当前 change 严格校验及全量严格校验（54/54）。第 1–5 节 21 项已完成，第 6–7 节按独立审查流程保留。

<a id="b1-review"></a>
## B1 独立首审与注释

2026-12-12，D18-T02。B 已在 `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039` 的 A1 工作区完成 6.1。[当前问题单](review-signed.md)退回 A 执行 6.2，五项均未关闭。A 建议 X 档，B 首审实际档位、模型和推理级别待维护者确认。未签收，未执行最终验证、同步或归档。

- **P1**　[CR-001](review-signed.md#cr-001) 另一槽取得报告设备丢失时，旧槽呈现尚未确认退休就进入命令池销毁。[CR-002](review-signed.md#cr-002) 取消归还持续报告表面丢失时，重复关闭始终停在第一槽。
- **P2**　[CR-003](review-signed.md#cr-003) 建链期间同步改变尺寸，旧链登记了新请求并提交过期图像。[CR-004](review-signed.md#cr-004) 关闭接管的呈现回执丢失。[CR-005](review-signed.md#cr-005) 转换候选错误时缺少已知驱动、所需和实得能力信息。
- **验证和注释**　[证据与范围](review-signed.md#b1-evidence)记录 A1 清单匹配、Debug 隐藏窗口原生及受控重放、两配置独立退出和重建对照。NVIDIA KHR 路径上，420×280 建链期间改至 510×310 后真实呈现返回过期，下一代恢复。设备和表面丢失使用受控分发，未诱发真实失效。GL 交换及可见窗口复用匹配的 A1 证据。B 通读并补注释覆盖 13 份 C++ 和 CMake 文件，未改产品逻辑或构建规则。代码正确性未通过，最终注释随整改复核。

<a id="a2-recheck"></a>
## A2 整改及自检

2026-12-12，D18-T02 · 6.2。基准 `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`，无暂存。整改前逐项核实 B1 清单及 21 项工作区输入、18 项审查材料和 A1 的 90 项材料。保留 B1 注释与原始问题，修订限于[窗口宿主](../../../../Platform/VulkanDeviceHost.cpp)、[回执接口](../../../../Platform/VulkanDeviceHost.hpp)、[槽与寿命记录](../../../../Platform/VulkanHostInternal.hpp)、[呈现](../../../../Platform/VulkanPresentation.cpp)、[交换链](../../../../Platform/VulkanSwapchain.cpp)、[设备接口](../../../../RHI/Vulkan.hpp)和[设备查询](../../../../RHI/Vulkan/Profile.cpp)，同步设计与能力说明。

| 问题 | 修正与独立预期 | Debug、Release 自检结果 |
|---|---|---|
| CR-001 | 失效时按每个槽的实际在途责任核对销毁条件。提交调用本身失效时只在退出收拢可能在途的队列，不等待失败编号。呈现 fence 独立核对 | 重链 B1，槽 1 取得失效时已在销毁前检查槽 0。另在关闭的时间线等待中注入失效，延迟 fence 时保留宿主，再由真实 fence 满足后模拟该次清理返回失效。最后收拢序号 1、首次销毁命令池序号 2，已接受 1、正常完成仍为 0。提交失效与无在途失效也分别通过 |
| CR-002 | 显式归还报告 surface 永久丢失时保留首错，标记只能随整代销毁，不再归还或复用，继续观察其他槽 | 归还原生码 −1000000000。连续三次关闭只调用归还一次，另一槽观察三次。补充对照只解除呈现观察阻塞，保持归还失败分发不变，随后关闭、重复关闭及新宿主占用均通过 |
| CR-003 | 同一值快照参与建链与登记，WSI 返回后按最新窗口事实决定重试、暂停或取消 | 建链同步由 420×280 变至 510×310，第 2 代未取得，票据 1 出自新尺寸第 3 代。另验建链时零像素暂停、取得时零像素仅取消一次、恢复后正常呈现。固定范围与请求不同且请求稳定时未反复重建 |
| CR-004 | 关闭自动呈现保存单份 `ShutdownPresentation()` 回执，停止后仍可由所属线程按值读取 | 真实成功与已入队后受控改报 OUT_OF_DATE（−1000001004）各实际调用一次。延迟呈现 fence、重试关闭及重复关闭后，窗口、代、图像、票据、结果及 CPU 秒数一致。此项读回执，B1 的诊断条数不作为判据 |
| CR-005 | 版本拒绝保留基本属性，选族完成后才写族号，宿主复制 RHI 能力差值 | 表面用途要求 19，分别移除传输源和目的，实得 158、157。NVIDIA 已选中后仍能取得 Intel 的驱动与族 0；Microsoft 转译候选保留驱动及 API 要求 4206592、实得 4202855，未添加未知族号 |

### 复现与交接

- [A2 清单](../../../../build/d18-t02/a2/handoff.json) SHA-256 `ea1e193a89b1fd9763e8379f81e79dc1f5178b0f65d51f0706f95000de72494b`。先在根目录运行 `python build/d18-t02/a2/Verify.py` 核对 21 项输入与 55 项配套材料，任务文件及实时问题单另行核对。重放前保留本轮原件，独立重建可将 [CMakeLists.txt](../../../../build/d18-t02/a2/CMakeLists.txt)、[Corrections.cpp](../../../../build/d18-t02/a2/Corrections.cpp) 和 [Run.ps1](../../../../build/d18-t02/a2/Run.ps1) 复制到同级新目录，以该目录作为下列 `$d`。项目引入正式目标，复用 A1、B1 的临时消费者源码。
- 两配置均以 NVIDIA GeForce RTX 4080 Laptop、621.01、族 0、KHR 路径实跑隐藏和可见窗口。首次编译暴露变换枚举窄化，按原生 flags 类型转换后重新构建。重链 B 原探针、补充检查和既有 Native、Controls、Boundary 共 6 个消费者，每配置全部通过。Debug 启用 Khronos 验证与同步检查，最终回执无 VUID、验证错误或同步冲突。详见[问题单及分项回执](review-signed.md#a2-evidence)。
- 实际窗口回调和清色呈现与受控故障分开记录。未诱发真实设备或表面丢失，未强制仅 EXT 路径。没有改 GL 产品路径、指纹输入、公共宿主行为或 Shader，未重建完整产品。复用 A1 已匹配的 GL 隐藏三轮、交换票据 122 和 13、原生加载失败回滚与两配置各 381 包。B1 注释改动与本次行为修改分别按原清单核对。

```powershell
$env:VULKAN_SDK = $null
$d = 'build/d18-t02/a2'
cmake -S $d -B "$d/out" -G "Visual Studio 17 2022" -A x64
foreach ($cfg in 'Debug','Release') {
    cmake --build "$d/out" --config $cfg --parallel 6 -- /nr:false
}
& "$d/Run.ps1"
```

A 建议沿用 X 档（GPT-6.3 Astra，`max`）。首审实际配置待确认，交维护者安排独立 B 复核 6.3。正确性和注释验收仍待 B 登记，未执行最终 verify、主规格同步或归档。

A2 交接检查通过 `git diff --check`、新增文件空白检查、9 份文档的 428 个本地链接及锚点、当前 change 与全量严格校验（54/54）。OpenSpec 为 23/27，五处 A 整改项已勾选，五处 B 复核项、6.3 及第 7 节保持未勾选。

<a id="b2-review"></a>
## B2 独立复核与签收

2026-12-13，D18-T02。维护者调度独立 B 会话复核 A2。A 建议 X 档，B1、B2 实际档位、模型和推理级别均待维护者确认。[签收版本和逐项证据](review-signed.md#b2-evidence)对应 `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`，无暂存，含新文件和 B2 注释。[B2 清单](../../../../build/d18-t02/b2/b2-review.json) SHA-256 `9c45893b443896695d4ceed69bfd228bdfd83e6d3799913aeeeaed9a934cbe79`。

- **代码正确性通过，5/5 关闭。** CR-001、002 确认失效时按槽保留销毁依据，持续表面丢失时归还只尝试一次，其余槽仍能收拢。CR-003 同步改变尺寸后，首笔正常票据来自 510×310 新代，零像素取得只取消一次。CR-004 接管呈现一次，停止后仍可读取原回执。CR-005 缺传输源、目的分别保留 19/158 和 19/157，驱动与已选族归属正确。
- **独立检查。** 补注释前核对 A2 交接，在 NVIDIA 621.01 族 0 的 KHR 路径用 Debug、Release 重放 Review、Resize、Corrections。新增 [LostPresent](../../../../build/d18-t02/b2/LostPresent.cpp) 在关闭接管第二笔真实呈现后模拟失效，延迟该槽的呈现观察，先前槽只收拢一次。放行前未销毁，放行后仅销毁一次，票据 2 保留原失效结果，业务完成值为 0。两配置均通过。复用 A2 可见窗口和 A1 GL 回执。未实测仅 EXT 或真实设备、表面失效。
- **注释可读性通过。** 在 B1 完整覆盖基础上复核 A2 的 7 份源码改动，补齐 5 份 Platform 文件的接口、失效清理与回调时序注释。`python build/d18-t02/b2/Verify.py` 核对 21 项最终输入、19 项本地材料及 A2 注释前原件，确认 B2 未修改行为和构建输入中的命令。

B 已签收并完成 6.3。第 7 节由 A 按签收输入完成，当前保留实时问题单。

<a id="a-final-verify"></a>
## A 最终验证

### 7.1 签收输入

2026-12-13，A 核对 `v2.0@9f564748ee0238544a5f20f75a438fe418bd9039`、空暂存区、`git diff HEAD` 和 `git status --short -uall`。以 B2 签收的已跟踪和新增文件为准。最终原生重放前后各运行 `python build/d18-t02/b2/Verify.py`，均与 B2 的 21 项工作区输入和 19 项材料匹配。回溯 A1、B1、A2 的 90、18、55 项材料与两配置 Shader 集合。B2 与 A2 仅 5 份 Platform 文件注释不同，核对宏、续行、正文和构建命令后确认未改变行为。此后的改动限于收尾记录、主规格、归档链接和开发计划。

- [问题单原件](../../../../build/d18-t02/final-verify/signed/review-signed-original.md) SHA-256 `eff4d02f6858fde826d851c8a25b900036c8fe0c3a6a18e8b61e4e5c8d8c848a`。[签收时任务原件](../../../../build/d18-t02/final-verify/signed/tasks-signed-original.md) SHA-256 `a5575b0861982aa526e7f5839d1374e18fd5e4e198ee84f4bd5d2f3b8cb85170`。[签收阅读副本](review-signed.md)只调整相对链接，保留 B1、A2、B2 的正文、勾选和各轮结论。
- A 建议 X 档（GPT-6.3 Astra，`max`）。维护者调度独立 B 会话完成两轮工作。B1 提出 2 项 P1、3 项 P2 并补注，A2 逐项修正，B2 已关闭 CR-001 至 CR-005，分别签收代码正确性和注释可读性。按[调度表](../../../../Docs/Developments/AgentModels.md#review-tier)保留未确认字段，两轮实际档位、模型与推理级别均待维护者确认。

### 7.2 OpenSpec verify 与原生结果

**完整性。** 签收时 24/27 项完成，余下 3 项属于 A 收尾。核对提案、设计、增量和任务，7 条新增需求共 20 个场景均有对应实现和判据。

| 需求及场景数 | 实现与正确性核对 | 实跑及复用依据 |
|---|---|---|
| 原生窗口所有权 · 3 | [GlfwWindow](../../../../Platform/GlfwWindow.cpp) 69–246、[HostOperation](../../../../Platform/HostOperation.hpp) 和 [VulkanDeviceHost](../../../../Platform/VulkanDeviceHost.cpp) 290–448 | 无 GL context 的隐藏窗口、双宿主、错线程、重入、关闭及替换身份重放。复用 A2 可见窗口与 A1 部分初始化回滚 |
| 呈现准入 · 2 | [Profile](../../../../RHI/Vulkan/Profile.cpp) 184–创建链末尾、VulkanDeviceHost 129–289、[VulkanSwapchain](../../../../Platform/VulkanSwapchain.cpp) 25–166 | NVIDIA 使用 KHR 维护路径和族 0。保留 Intel 维护扩展缺口及转译设备版本拒因。复用 A2 扩展创建、缺入口、FIFO 与请求 2/实得 3 的对照 |
| 有界取得 · 4 | [VulkanPresentation](../../../../Platform/VulkanPresentation.cpp) 179–286。按槽、窗口、代及取得号接管实际图像 | 错槽、跨代、重复交接、同步零像素与恢复。复用 A2 暂不可用、失配与 SUBOPTIMAL 的取得责任及忙槽对照 |
| 提交与呈现 · 3 | VulkanPresentation 288–478。完整清色后提交一次，票据、图像下标、呈现结果及安全退休分开 | 真实取得、呈现及关闭接管的成功和过期回执均可核对。A2 Controls 区分已入队错误与未入队错误 |
| 取消 · 2 | SubmitWindow、CollectSlot 对应取得信号消费、完成和显式归还 | 每配置 3 张图像、6 次取消后仍能正常呈现。持续丢失表面时归还只尝试一次，另一槽检查 3 次，收拢后可重新创建宿主 |
| 重建与按代退休 · 3 | VulkanSwapchain 167–文件末尾和 VulkanPresentation 32–271 | 第 2 代保留 420×280 原请求，回调改变尺寸后第 3 代 510×310 才取得正常票据 1。固定范围稳定，复用 A2 枚举和配套对象失败回滚 |
| 停止和关闭 · 3 | DrainLostWindow、DrainWindow 和 VulkanDeviceHost 455–文件末尾 | 超时保留所有权，逐槽销毁依据先于释放。双槽失效时只尝试呈现一次，放行前销毁 0 次，放行后 1 次，保留票据 2 的失效结果，业务完成值保持 0 |

**一致性。** 设计 1–6 的依赖和所有权与当前实现一致。原生对象、窗口回调和取得凭据留在 Platform。RHI 提供候选和启用事实。正常呈现和重建无全设备等待，失效退出不拿失败编号推进业务。无须重新交审的产品代码或构建输入变化，未发现未解决的阻塞项或警告。当前 change 严格校验通过。

**A 最终实跑。** 仓库根执行 [Final.ps1](../../../../build/d18-t02/final-verify/Final.ps1)。MSVC 19.44 分别用 Debug 和 Release 重编 B2 签收的 VulkanDeviceHost、VulkanSwapchain、VulkanPresentation 和 4 个消费者，显式链接新对象与已核对的同配置 A2 库。8 份链接映射确认这三个实现均来自本次对象。NVIDIA GeForce RTX 4080 Laptop 621.01 上隐藏窗口运行，Debug 启用 Khronos 验证层并请求同步检查。日志未见 VUID、验证错误或同步冲突。[输入及证据清单](../../../../build/d18-t02/final-verify/final-inputs.json) · [运行摘要](../../../../build/d18-t02/final-verify/native-run.log)

| 消费者 | Debug | Release |
|---|---|---|
| Native | [窗口与取消](../../../../build/d18-t02/final-verify/Debug/Native.log) | [窗口与取消](../../../../build/d18-t02/final-verify/Release/Native.log) |
| Resize | [建链期回调](../../../../build/d18-t02/final-verify/Debug/Resize.log) | [建链期回调](../../../../build/d18-t02/final-verify/Release/Resize.log) |
| Corrections | [五项整改](../../../../build/d18-t02/final-verify/Debug/Corrections.log) | [五项整改](../../../../build/d18-t02/final-verify/Release/Corrections.log) |
| LostPresent | [关闭期间失效](../../../../build/d18-t02/final-verify/Debug/LostPresent.log) | [关闭期间失效](../../../../build/d18-t02/final-verify/Release/LostPresent.log) |

**匹配复用与限制。** GL 相关代码自 A1 以来仅有注释变化，产品入口、根和 ThirdParty 构建指纹输入未变。A 复跑两配置原 GL 产品 `--hidden --poll-limit=3`，均退出 0。核对 exe、场景及模型、两配置各 381 包集合和实际加载的 4 个程序后复用 Intel GL 成功交换票据 122、13，均正常关闭。未重建完整产品。失效和持续丢失表面为受控分发，未诱发硬件故障；未强制仅 EXT 的窗口路径。T03 后续资源和映射、T05 正式提交链、T06 产品选择及整帧接入仍须各自验收。

### 7.3 主规格同步

按 OpenSpec 1.13.2 的 spec-driven 范围，只新增 [vulkan-window-presentation](../../../specs/vulkan-window-presentation/spec.md)。逐字核对 Purpose、7 条需求和 20 个场景与增量一致，SHA-256 为 `5612e43adfb57e1dec886b5a8df57832cbc1c676a16fc7b1df0a68f6ae184b54`。原有 53 份主规格路径及字节摘要未变。[同步核对](../../../../build/d18-t02/final-verify/sync.json) · [主规格严格校验](../../../../build/d18-t02/final-verify/specs-validate.json) 54/54 通过。归档时跳过重复写入。

<a id="archive-close"></a>
## 归档收尾

2026-12-13，D18-T02 完成。归档前工件 4/4、任务 27/27，[严格校验](../../../../build/d18-t02/final-verify/pre-archive-validate.json) 55/55 通过（54 份主规格、1 个活动 change）。主规格已在 7.3 单独同步，使用 OpenSpec 1.13.2 执行 `openspec archive implement-vulkan-window-presentation --skip-specs --yes --json`，见[归档回执](../../../../build/d18-t02/final-verify/archive.json)。

[移动对账](../../../../build/d18-t02/final-verify/archive-move.json)确认元数据、提案、设计、增量、任务及[签收阅读副本](review-signed.md#b2-evidence)六份文件移动前后逐字节一致。随后调整相对链接，历史审查引用指向本次签收副本。归档后[活动列表](../../../../build/d18-t02/final-verify/active.json)为空，[全量严格校验](../../../../build/d18-t02/final-verify/post-archive-validate.json) 54/54 通过。

归档工件、签收原文及 244 个本地链接核对通过后，实时问题单已按[空模板](../../../../Docs/CodeReview.md.tpl)逐字节恢复。[初始开发总表](../../../../Docs/Developments/Developments.md#current-stage)与 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t02)已登记验收。[D18-T03 · 迁移 Vulkan 资源与视图](../../../../Docs/Developments/D18-Vulkan.md#d18-t03) 待维护者调度。
