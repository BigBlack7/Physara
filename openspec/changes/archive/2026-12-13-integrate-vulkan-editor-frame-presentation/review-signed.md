# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-13 · B1 首审提出 8 项，[A2 整改](#a2-correction)后 [B2 独立复核通过](#b2-recheck)。**CR-001 至 CR-008 全部关闭，代码及注释均已签收**。待 A 最终验证、同步与归档 |
| 模式 / 关联范围 | [D18-T06](../../../../Docs/History/Initial.md#d18-t06) · [integrate-vulkan-editor-frame-presentation](proposal.md) · [设计](design.md) · [任务与证据](tasks.md#a-checks) |
| Agent-A / Agent-B 会话 | A 为 D18-T06 实施及整改会话。B 为维护者独立调度的 D18-T06 首审与复核会话 |
| 待审版本 | [B2 签收版本](#b2-recheck)以 A2 加本轮注释为准。以下为首审输入。`v2.0` · `c702ad64cdc3cd2aad70f3c54322292c44d0e298`。无暂存。未暂存 40 个第一方源码和头文件、Docs/Build.md、RHI/README.md、开发总表与 D18 分卷，另有本问题单。未跟踪仅本 change 的 .openspec.yaml、proposal、design、tasks 及五份 spec。[A1 清单](../../../../build/d18-t06/A1.json) SHA-256 `15943fcf6240c5418a8c3deceeecb2c66f9ed6204256d1e5fda13c41e8b76037`，未含可变问题单及 tasks 的摘要 |
| A 建议的审查档位 | [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，[当前映射](../../../../Docs/Iteration/AgentModels.md#model-mapping) GPT-6.3 Astra，`max`。窗口授权关联物理包，原生已接受但诊断失败时保活与业务票据分离。跨代借用、渲染与呈现退休、回退图上传及旧 View 历史须结合故障回执复核 |
| B 实际审查配置 | B1 首审与 B2 复核均已由维护者调度。两次的实际档位、模型、推理级别分别待维护者确认。A 的 X 档建议保留 |
| 审查覆盖 / 排除项 | B1 已通读 40 个第一方文件，B2 核对全部 17 个整改文件及直接消费者，其中 2 个文件新纳入审查，合计 42 个，覆盖 Platform 两宿主、Vulkan 与 Validation、RenderGraph 边界与预算、Runtime 帧循环及采样、Editor 设置和统计及直接消费者。已核对[五份增量](proposal.md)、[受控恢复](tasks.md#a-recovery)、[跨帧引用](tasks.md#a-boundary)和已呈现代显式归还后的重建。保留 GL 默认入口。排除 T07 全路径、T08 部署和性能验收 |
| 检查入口、结果与限制 | B2 独立复跑及复用范围见[签收证据](#b2-recheck)。以下为首审时复用的 A1 [命令与结果](tasks.md#a-native)、[画面与故障对照](tasks.md#a-checks)。Debug、Release 均构建并完成可见及隐藏编辑器链。窗口实机为 NVIDIA 621.01 FIFO，Intel 无配套维护条件。Debug 完整原场景基准超时，普通编辑器消费者已呈现原场景。未消费输出警告涉及位置 1、2、3，详见 A2 记录，未见验证错误或同步冲突。设备及 surface 丢失采用受控注入，未覆盖真实丢失和 EXT 单一路径 |

### A1 输入和产物

- 从根目录执行 `git status --short -uall`、`git diff --check`、`python -B build/d18-t06/Candidate.py`。后者按[清单脚本](../../../../build/d18-t06/Candidate.py)核对交接前输入与回执。B 注释后保留 A1 原清单，分开记录新增差异。构建后修改的两个 Platform 头文件仅有 `///` 说明差异，脚本保留并核对编译时副本。
- `build/d18-t06/product/bin/<配置>/Physara.exe` 的 SHA-256 为 Release `949f068fbb24316db4fa269c7719c68eb8b4286256894c0f70bffa679c322992`、Debug `a365476b64f01e773e0ebdb2efd406888afc299ef945ce2c58ccf7ebb776e361`。同配置 EditorUi.pshader 为 Release `0d5bc35e46e8617c962cc3ce0e21aa7f88120917fed8a5d9b7083dcb646f471f`、Debug `e36c70ec21a308e32f091372b489195304cd8c73bd6b2d295fbb9d4998e62a26`。报告的包 contentHash 与文件 SHA-256 分别核对。
- 产品 [Release](../../../../build/d18-t06/a1-Release-scene.out) 使用原始 ForwardReference，票据 291。[Debug](../../../../build/d18-t06/a1-Debug-direct.out) 的 Direct 仅移除环境，票据 99。[Debug 原场景](../../../../build/d18-t06/normal3.err)复用产品 Frame，匹配窗口票据 4768。具体限制、分支条件和复用对应关系见任务表。开发测试只在 `build/d18-t06/`，不依赖其他工作包输出。

### B1 首审证据

- **输入核对**　首审开始和独立实跑结束时，均在补注释前用上方命令核对 A1。分支、HEAD、暂存区、44 个已跟踪改动、9 个新增文件的范围及 1008 个登记项均匹配。可变问题单和任务表另读。未遍历构建目录。以下行号按 B1 注释后版本定位。
- **独立实跑**　[临时工程](../../../../build/d18-t06/B1/CMakeLists.txt)的 [Review](../../../../build/d18-t06/B1/Review.cpp) 和 [Boundary](../../../../build/d18-t06/B1/Boundary.cpp) 在 NVIDIA GeForce RTX 4080 Laptop GPU 621.01 上使用隐藏 Vulkan 窗口、产品 Validation 和 A1 Release 库。Boundary 另链接同版 `Frame.obj` 等产品对象。两个进程均退出 0，表示探针完成并记录了下述反例。[Review 回执](../../../../build/d18-t06/B1/Release.log)覆盖 CR-001、002、003、007、008，[Boundary 回执](../../../../build/d18-t06/B1/Boundary.log)覆盖 CR-004 至 006。设备、表面丢失和重建过期均为受控返回。未故意触发崩溃或提交未初始化读取。
- **复现入口**　在仓库根执行 `cmake -S build/d18-t06/B1 -B build/d18-t06/B1/out -G "Visual Studio 17 2022" -A x64`，按 Release 构建 `Review`、`Boundary`，分别无参数运行 `build/d18-t06/B1/out/Release/` 下同名程序。工程引用 A1 产物，复验修正版时应换成对应版本的库和对象，再按各项期望核对输出。
- **复用 A1**　核对两配置各 26 个库和 381 个包、链接输入、场景、程序及已加载包。两配置短程回执中，隐藏及可见 Vulkan 分别有 5 和 9 对同票据提交与呈现，默认与显式 GL 分别有 3 和 2 对。[跨帧回执](../../../../build/d18-t06/p13.err)覆盖正常 10、安全 11、取消和放弃无票据、安全 12 保留历史 10、恢复 13，以及线性混合、字体和裁剪。[画面回执](../../../../build/d18-t06/edge2.err)覆盖场景方向和全裁剪后整窗清除。[连续轮次](../../../../build/d18-t06/a1-R-Release.log)覆盖呈现、取消、放弃及再呈现。这些属于 A 的运行，B 未重跑完整编辑器矩阵或作性能结论。
- **注释后核对**　[B1 增量清单](../../../../build/d18-t06/B1/B1.json) SHA-256 `988f111382c56811ced9480a4394342747aba274f5d17169487b715329eb0c32`，记录 40 份注释后源码与 7 项探针输入、程序和回执。以 A1 原清单为基准，逐文件核对注释以外的内容、宏、指令和续行，复核其余登记项摘要未变。A1 清单保持原样。B 未把旧程序称作注释后重新构建的结果。

<a id="a2-correction"></a>
### A2 整改交接

- 2026-12-13，沿用 A1 的分支与提交，保留 B1 注释。无暂存。相对 B1 修改 15 个第一方文件，另修改原已跟踪的截图和拾取实现，合计 42 个第一方文件涉及本次 change。另有四份说明和计划、本问题单。未跟踪仍仅原 change 的 9 个文件。前述 A1 与 B1 记录按原版本留存。
- [A2 清单](../../../../build/d18-t06/A2/A2.json) SHA-256 `f51565e81aa989eed439f2c38576a7fce846e81733701182535529d86b1e062c`，在仓库根执行 `python -B build/d18-t06/A2/Verify.py` 只读核对。包含原 B1 基准、46 个已跟踪输入、change 范围以及 1055 项登记材料。问题单和 tasks 为交接时可变记录。产品 Release SHA-256 `1a43aa236303ac9f305961acf51eba73fb8c2f6cb267e3efef9e26e6319578e0`，Debug `c2dccbabb7e2b1ad64c7d303b4bb2c5fef7639f2e76309a49913e3a840a95e91`。两配置各核对 381 个包、26 个库、正式对象与消费者 map。
- [A2 自检入口及限制](tasks.md#a2-recheck)记录构建、环境、受控注入与实机对照。A 建议复核保持 X 档，GPT-6.3 Astra，`max`。请重点结合交接票据复核读回、失效重试、首次读取、挂起回收和实际原生计数。B 实际配置及正式结论由维护者和 B 登记。

<a id="b2-recheck"></a>
### B2 复核及签收版本

- **基准**　2026-12-13，`v2.0`，`c702ad64cdc3cd2aad70f3c54322292c44d0e298`，无暂存。B 在复跑前和复跑后、补注前分别运行 `python -B build/d18-t06/A2/Verify.py`，两次均与 A2 原清单一致。相对 B1 的 15 个修改文件已逐项对照，另通读截图、拾取实现及各自的接口。五份规格增量及设计保持原样。
- **独立运行**　NVIDIA GeForce RTX 4080 Laptop GPU 621.01，隐藏 Vulkan 窗口。按[复跑脚本](../../../../build/d18-t06/B2/Replay.py)及[清单](../../../../build/d18-t06/B2/B2.json)的 `cases` 分别执行 18 个 Release 和 9 个 Debug 用例，退出码全部符合各自判据。实跑使用已核验的 A2 消费者。已对照临时主循环、分发观察和正式对象边界。读回及关闭错误由受控返回触发，原生复制、队列工作和呈现走实际设备。Debug 加载 Khronos 验证层并请求同步验证，未见 VUID、验证错误或同步冲突。两次 Debug 读回各有 10 条片元输出未消费警告，涉及位置 1、2、3。
- **独立补例**　[Counter.cpp](../../../../build/d18-t06/B2/Counter.cpp) 复用 A2 的已核对库，专测真实等待成功后首次计数器查询失败。`cmake -S build/d18-t06/B2 -B build/d18-t06/B2/out -G "Visual Studio 17 2022" -A x64`，`cmake --build build/d18-t06/B2/out --config Release --target Counter`，无参数运行 `build/d18-t06/B2/out/Release/Counter.exe`，退出 0。见 CR-002。
- **复用范围**　A2 两配置各 26 个库、381 个包、正式程序、对象、场景、链接映射及原始回执随清单核对。复用 A2 正式产品的可见与隐藏启动、默认和显式 GL、Vulkan Release 原场景及 Debug Direct、双配置 GL Direct、关闭同步请求被拒等[自检证据](tasks.md#a2-recheck)。B 未重跑完整产品矩阵。
- **签收输入**　[A2 清单](../../../../build/d18-t06/A2/A2.json)加 [B2 注释增量及回执清单](../../../../build/d18-t06/B2/B2.json)，后者 SHA-256 `7e5fc86072bd4cc95127c62f96acbcbf7517b05e51fdd41a8b83bcc3cf2c3c59`。B2 保留补注前的 8 份 A2 原文件，逐文件核对仅注释差异，宏、预处理指令、续行及可执行内容不变。复核后的源码使用 A2 构建的行为证据，补注后未重新编译。A 可在当前签收工作区运行 `python -B build/d18-t06/B2/Check.py`。该[核对脚本](../../../../build/d18-t06/B2/Check.py)校验 46 个已跟踪输入、9 个未跟踪文件的范围、A2 的 1055 项材料及 B2 的 91 项材料。问题单和任务表单独核对。原 A2 脚本仍针对补注前的文件摘要。

## 问题与整改

位置和原问题按 B1 版本保留。A 的整改记录和 B2 的独立复核结果分别列在每项下方。

### CR-001 [P1] 呈现终止后，截图和拾取仍可能解引用空设备

- 位置　[Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) 1033、1204–1209、2995–3006、3224–3226，[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) 636–647，[HostOperation.hpp](../../../../Platform/HostOperation.hpp) 102–107，[DeviceHost.cpp](../../../../Platform/DeviceHost.cpp) 425–431，[ScreenshotReadbacks.cpp](../../../../Runtime/ScreenshotReadbacks.cpp) 465–479 和 [PickReadbacks.cpp](../../../../Runtime/PickReadbacks.cpp) 49–58 的 `Submitted`。
- 依据　[退出合同](specs/runtime-lifecycle/spec.md)要求提交后的不可恢复呈现失败保留已接受工作、报告首错并退出 1。[整帧交接](specs/editor-frame-graph/spec.md)要求读回随原提交结算。
- 问题　同帧已发出截图或拾取复制且拿到票据，随后 `Present` 遇到 `VK_ERROR_SURFACE_LOST_KHR`。宿主关闭 Ready，RHI 可以没有 Fatal。`ExecuteFrame` 保留 `slot.lastSubmission` 并返回 Stopped。`RenderFrame` 在处理 Stopped 之前先交回读回槽，两处 `Submitted` 都只凭票据和无 Fatal 调用 `host.GetDevice()->SetEventQuery`，此时设备指针为空。Review 在真实清除、复制、提交和呈现后替换呈现返回值，实测 `ticket=1 color=1 result=-1000000000 ready=0 fatal=0 device-null=1`。空指针解引用由上述后续调用确认，探针止于取指针。
- 整改与验证要求　在宿主仍可用时把查询关联原提交，或在宿主不可用时安全终结对应请求，保留在途资源和首错。用实际 Runtime 分别带截图和拾取，在入队后注入表面丢失。应无空访问、无虚假交付、无重复提交，原 View 和计时身份保留，进程报告原错误并退出 1。对照可恢复的 `OUT_OF_DATE`，读回仍按原票据处理且窗口可恢复。
- [x] A 已整改并自检
- A 修正与证据　[截图](../../../../Runtime/ScreenshotReadbacks.cpp)和[拾取](../../../../Runtime/PickReadbacks.cpp)的 Submitted 在呈现后重新取得设备借用。借用失效即沿既有失败分支撤销交付、解除端点，实际提交包继续持有资源。[Release 截图](../../../../build/d18-t06/A2/check-Release-shot-lost.err)和[拾取](../../../../build/d18-t06/A2/check-Release-pick-lost.err)均在真实复制及呈现入队后受控返回表面丢失，View、计时、提交、呈现同为 13，各提交及呈现一次，失败 1、在途 0，保留 vkQueuePresentKHR 和 -1000000000，正常收拢并退出 1。[Debug 截图](../../../../build/d18-t06/A2/read-Debug-shot-lost.err)与[拾取](../../../../build/d18-t06/A2/read-Debug-pick-lost.err)分别为 77、78，结论相同。[截图过期](../../../../build/d18-t06/A2/check-Release-shot-date.err)与[拾取过期](../../../../build/d18-t06/A2/check-Release-pick-date.err)仍按 13 建立观察，恢复到 15 和 14，均退出 0。
- [x] B 已复核通过
- B 复核与证据　核对两处 `Submitted` 在设置查询前重取设备借用。无有效观察者时终结请求，旧端点随原包保活。Release [截图](../../../../build/d18-t06/B2/runs/Release-shot-lost.err)、[拾取](../../../../build/d18-t06/B2/runs/Release-pick-lost.err)分别复制 1280×720 和 1×1 后模拟表面丢失。两次图、View、计时和呈现均对应票据 13，提交及呈现各一次。对应请求失败 1、在途 0，保留 `vkQueuePresentKHR` 和 -1000000000，退出 1。[截图过期](../../../../build/d18-t06/B2/runs/Release-shot-date.err)、[拾取过期](../../../../build/d18-t06/B2/runs/Release-pick-date.err)保留 13，分别恢复到 15、14，退出 0。Debug [截图丢失](../../../../build/d18-t06/B2/runs/Debug-shot-lost.err)和[拾取过期](../../../../build/d18-t06/B2/runs/Debug-pick-date.err)的原票据均为 78，后者恢复到 79。端点交回和轮询说明已补齐。

### CR-002 [P1] 关闭时首次发现设备丢失，重试成功后可能以 0 退出

- 位置　[Queue.cpp](../../../../RHI/Vulkan/Queue.cpp) 107–173、416–420 的 `Wait`、`Drain` 和 `DrainResources`，[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) 583–591 的 `Shutdown`，[Runtime/Main.cpp](../../../../Runtime/Main.cpp) 898–925。
- 依据　[退出合同](specs/runtime-lifecycle/spec.md)中 `Stop with pending Vulkan ownership`、[已采纳窗口规格](../../../specs/vulkan-window-presentation/spec.md)和[设计](design.md)第 8 节区分待收拢、终止错误与最终清理结果。
- 问题　退出前已有未观察完成的有效提交。若关闭时首次 `vkWaitSemaphores` 返回 `VK_ERROR_DEVICE_LOST`，队列记录失效并返回 false。宿主更新 `state.lost`，只交回不带原生码或清理错误的 `RhiDrainPending`。主入口对这类 Vulkan 返回仅重试，下一次收拢成功后没有再读取首错。Review 的 `closeCase` 经延迟装配入口提交真实 RHI 工作，受控首次等待失败，实测 `accepted=1 pending=1 fatal=1 native=0 cleanup=0 lost=1`，下一次 `stopped=1 error=0 waits=1`。据主入口分支，先前正常的运行可返回 0，基准也可能漏报失败。探针没有直接测量产品进程退出码。
- 整改与验证要求　把首个终止错误的操作名和原生结果带过重试边界，保留所有者直到清理完成。对照产品正常退出和基准退出，首次等待丢失均应退出 1 并报告该首因，后续失效清理不再等待失败编号。仅暂时超时或外借待归还时，重试完成仍应正常退出。
- [x] A 已整改并自检
- A 修正与证据　[队列](../../../../RHI/Vulkan/Queue.cpp)的 Collect、Wait、Drain 沿当前调用传回非超时错误，[宿主关闭](../../../../Platform/VulkanDeviceHost.cpp)将操作名和 VkResult 作为终止错误上报，保留 owner 重试。[普通退出](../../../../build/d18-t06/A2/check-Release-lost.err)和[基准退出](../../../../build/d18-t06/A2/check-Release-lost-bench.out)分别在 5 和 12 号等待首次注入丢失，都只等待一次，记录 vkWaitSemaphores、-4，退出 1。基准保留首因，重试 1 次后 completed 为真且最终清理错误为空。[仅超时](../../../../build/d18-t06/A2/check-Release-timeout-bench.out)重试后退出 0。[外借对照](../../../../build/d18-t06/A2/check-Release-Window.out)也能收拢。
- [x] B 已复核通过
- B 复核与证据　核对 `Wait → Collect → DrainResources → Shutdown` 回传本次终止原因，主循环在保留所有者重试时记录首错。[普通关闭](../../../../build/d18-t06/B2/runs/Release-lost.err)与[基准关闭](../../../../build/d18-t06/B2/runs/Release-lost-bench.out)在 5、12 号票据首次等待丢失，均仅等一次，保留 `vkWaitSemaphores` 和 -4，退出 1。基准重试一次，最终清理成功，运行仍为 failed。[普通超时](../../../../build/d18-t06/B2/runs/Release-timeout.err)和[基准超时](../../../../build/d18-t06/B2/runs/Release-timeout-bench.out)均重试成功，退出 0。另以 [Counter](../../../../build/d18-t06/B2/Counter.out) 验证真实等待成功、计数为 1 后模拟首次查询丢失，报 `vkGetSemaphoreCounterValue` 和 -4，重试收拢且总等待一次。补充等待、完成观察及首错交回说明。

### CR-003 [P1] 同一录制先读后清，未初始化的窗口颜色仍通过提交预检

- 位置　[CommandTextures.cpp](../../../../RHI/Vulkan/CommandTextures.cpp) 176–250、307 的 `StagingCopy`、`CopyTexture` 和清除，[CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp) 65–95 的附件加载，[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 449 起的 `Packet::Use`，[Queue.cpp](../../../../RHI/Vulkan/Queue.cpp) 199–221 的 `WindowReady`。
- 依据　[设计](design.md)第 3、4 节和[图执行增量](specs/render-graph-execution/spec.md)要求每次取得的颜色在首次读取前完整初始化。已有 Present 布局不证明内容可读。
- 问题　获得合法授权后先把窗口复制到 staging，再整幅清除并 Close。清除将 `windowCleared` 置真，预检只核对该标记和末尾 Present 布局，缺少首次读取时的内容检查。Review 在首次 Common 入口实测 `clean=1 prepared=1 active=1 entryCommon=1`，随后取消，未把错误录制送入队列。正常编辑器图已有先清后读顺序，问题出在获授权录制仍可在初始化前读出未定义颜色。后续清除无法改变此前的复制。
- 整改与验证要求　在本次取得对应的录制中按访问先后保证整幅初始化。覆盖传输源和会读取原色的附件 LOAD。拒绝非法读取后仍能安全取消或重新合法处理取得。复验首次和同图再次取得的先读后清、先 LOAD 后清，以及整幅清除后复制并交回 Present，核对同步只消费一次。
- [x] A 已整改并自检
- A 修正与证据　[Packet::Use](../../../../RHI/Vulkan/Synchronization.cpp)仅对实际图像访问检查本次取得是否已完整清除，允许前置写入和内部转换。[传输源](../../../../build/d18-t06/A2/check-Release-copy.err)及[动态附件 LOAD](../../../../build/d18-t06/A2/check-Release-load.err)均覆盖同图再次取得的 Present 和新图 Common。前者在公开复制后尝试补清，无法准备。后者使用真实 UI 管线、帧缓冲，直接调用 Render，在进入原生渲染前捕获拒绝，随后清除并取消。两者均未提交坏包。[先清后复制](../../../../build/d18-t06/A2/check-Release-Window.out)得到原图像像素和唯一提交。
- [x] B 已复核通过
- B 复核与证据　沿 `Owned`、`Use`、`Clear` 和 `WindowReady` 核对授权只覆盖当前物理包。实际读取检查发生在复制或附件加载之前，内部布局变换与清除写入可先行。[首次反例](../../../../build/d18-t06/B2/runs/Release-Review.out)已变为 `clean=0 prepared=0 active=1`。两配置均在 Common、Present 两种入口拒绝[先复制后清除](../../../../build/d18-t06/B2/runs/Release-copy.err)和[附件 LOAD](../../../../build/d18-t06/B2/runs/Release-load.err)，均可取消。LOAD 用例直达实际 `Packet::Render`，未将非法录制提交给驱动。[合法清除和复制](../../../../build/d18-t06/B2/runs/Release-Window.out)得到 188/137/0/255，过期和重复提交仍拒绝。已区分首读检查和提交尾态检查。

### CR-004 [P2] 图编译接受不可采样窗口的 ShaderResource 入口

- 位置　[GraphPlanUses.cpp](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp) 51–103、143–155 的 `ValidateBoundary` 和 `InspectTexture`，[Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) 152–160、259–267 的 `EditorGraphProfile`，[GraphExecutor.cpp](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) 180–196 和 [CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp) 41–48。
- 依据　[图编译增量](specs/render-graph-compilation/spec.md)、[设计](design.md)第 4 节和任务 3.3 要求按当前宿主和窗口角色在执行前拒绝不支持的状态，保留实际导入前态。
- 问题　检查已限制出口、渲染用途和采样标志，对 `entry` 只查普通纹理共用的状态表。Boundary 使用真实窗口目标、产品 profile、整幅清除和 Present 出口，仅把 Common 改为 ShaderResource。实测 `actual=1 sampled=0` 时，`requested=1` 与 `requested=96` 都得到 `compiled=1`。即使首个 Pass 清除整图，非法前态仍可进入录制，须等执行期状态跟踪或后端检查才暴露。A1 已测错误出口和采样导出，入口是独立分支。
- 整改与验证要求　在编译时收紧借入窗口的合法入口集合，保留首次 Common 与已交回 Present，并在交接处核实实际取得前态。用原反例验证错误指向导入资源且不进入 Open。对照 GL 的 ShaderResource 出口、普通纹理及深度组合读仍合法。
- [x] A 已整改并自检
- A 修正与证据　[图编译](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp)限制窗口导入入口为 Common 或 Present，[状态交接](../../../../RHI/Vulkan/CommandStates.cpp)按本图像已接受的历史核对初始跟踪状态。[原编译反例](../../../../build/d18-t06/A2/check-Release-Boundary.out)中合法 Common 通过，ShaderResource 在 Open 前被拒，错误带导入资源位置。[真实前态对照](../../../../build/d18-t06/A2/check-Release-wrong-entry.err)对两种入口反向声明均拒绝并可取消。[GL 场景](../../../../build/d18-t06/A2/product-Release-glscene.out)及[Vulkan 场景](../../../../build/d18-t06/A2/product-Release-scene.out)继续通过原有普通颜色与深度路径。
- [x] B 已复核通过
- B 复核与证据　核对 `InspectTexture` 在通用状态表之外限制窗口入口，`TextureState` 在实际录制时按原图像历史校验。两配置[编译对照](../../../../build/d18-t06/B2/runs/Release-Boundary.out)均为实际入口 1、不可采样，声明 1 通过，96 在 Open 前拒绝。[实际前态互换](../../../../build/d18-t06/B2/runs/Release-wrong-entry.err)在 65536 和 1 两种入口均拒绝，可取消且未发复制。复用 A2 双后端场景回执核对普通颜色和深度路径。已补充编译与实际前态的职责边界。

### CR-005 [P2] 挂起轮次跳过窗口槽回收，已完成的取消仍占用图像

- 位置　[Runtime/Main.cpp](../../../../Runtime/Main.cpp) 437–438、645–664，[VulkanPresentation.cpp](../../../../Platform/VulkanPresentation.cpp) 89–142、196、682 的 `CollectSlot`、`CollectWindow`、`AcquireWindow` 和 `DrainWindow`。
- 依据　[窗口增量](specs/vulkan-window-presentation/spec.md)中 `Reclaim product and presentation references by their actual last use` 和[设计](design.md)第 8 节要求不可绘制期间继续非阻塞回收帧引用和呈现槽。
- 问题　主循环在不可绘制时直接合成 Suspended，跳过进入宿主的取得路径。`RunGarbageCollection` 推进 RHI 完成，无法调用 `CollectWindow`。例如取消后立即最小化，已满足归还条件的槽会留在 Releasing，直到恢复或关闭。Boundary 写入最小化和零像素事件，在探针中等齐取得及提交 fence 后实测 `after-rhi-releasing=1`。再进入宿主，仍返回 Suspended，未新增取得，槽已变为 `after-host-free=1`。直接调用宿主的用例不能覆盖主循环跳过入口的分支。
- 整改与验证要求　让不可绘制及重试轮次也以零等待推进窗口退休，不在挂起期取得图像。经 Runtime 复验取消后持续挂起，满足条件的原图像只归还一次。另保留一个未完成的呈现 fence，确认其引用继续存活，完成后在挂起期即可回收，恢复后能按最新尺寸重建。
- [x] A 已整改并自检
- A 修正与证据　[主循环](../../../../Runtime/Main.cpp)在不可绘制时也调用 AcquireFrame，由宿主先零等待收割再返回 Suspended。[Runtime 挂起回执](../../../../build/d18-t06/A2/check-Release-slots.err)在轮询后注入最小化及零范围。第 3 至 6 轮取得总数固定为 2，原取消图像只释放 1 次。另一槽呈现 fence 在第 3、4 轮仍被延后，放行后第 5 轮已回收。恢复到 904×628 后第 2 代呈现成功。
- [x] B 已复核通过
- B 复核与证据　核对主循环不再跳过 `AcquireFrame`。Vulkan 先零等待轮询所有槽，再判挂起。GL 仍在不可绘制时提前返回。[Release](../../../../build/d18-t06/B2/runs/Release-slots.err)、[Debug](../../../../build/d18-t06/B2/runs/Debug-slots.err)的第 3 至 6 轮取得数保持 2，取消只归还一次。延后呈现的槽在第 3、4 轮保留，放行后第 5 轮已退休。恢复后第 2 代、票据 2 正常呈现。补充了挂起时仍须进入宿主的原因。

### CR-006 [P2] 旧交换链销毁后仍报告已确认的 FIFO

- 位置　[VulkanSwapchain.cpp](../../../../Platform/VulkanSwapchain.cpp) 180–223、248–258、270–278 的 `DestroyChain` 和 `BuildChain`，[Benchmark.cpp](../../../../Runtime/Benchmark.cpp) 153–169 的 `BeginRound`，[BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 319–330 和 [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 955–971。
- 依据　[窗口增量](specs/vulkan-window-presentation/spec.md)中 `Expose the selected window's real rendering conditions` 要求区分请求、实际确认、暂不可用和不支持。
- 问题　旧代销毁时清零图像数量和范围，却保留 `windowSettings.fifo`。若新代因零范围或创建过期尚未建立，设置查询仍沿用旧代确认值。Boundary 在销毁后使新建返回 `VK_ERROR_OUT_OF_DATE_KHR`，收到 WindowPending，实测 `chain=0 count=0 fifo=1`。此时设置消费者无法区分上次与当前模式，`BeginRound` 仍可据此确认开启同步。采样另有提交与呈现检查，本例没有证明产生了错误的成功样本。
- 整改与验证要求　失去有效交换链时撤销当前模式确认，保留请求和独立失败原因。待新代确实建成再发布本代模式。复验 FIFO → 重建过期 → 再次成功，核对设置、基准观察及界面能区分暂不可用，不生成 GL 交换区间。保留关闭同步被拒和独立改标题的行为。
- [x] A 已整改并自检
- A 修正与证据　[销毁旧链](../../../../Platform/VulkanSwapchain.cpp)撤销本代 FIFO，保留请求、标题与拒因。[采样](../../../../Runtime/Benchmark.cpp)在本轮取得尝试后观察设置，无有效链时撤销当轮观测，保留冻结条件。[菜单](../../../../Editor/Panels/Workspace.cpp)显示设置不可用。[重建基准](../../../../build/d18-t06/A2/check-Release-rebuild-bench.err)第 5、6、7 轮依次为 FIFO、无链未确认、FIFO，[报告](../../../../build/d18-t06/A2/check-Release-rebuild-bench.out)完成且 WGL 间隔为空。[设置对照](../../../../build/d18-t06/A2/check-Release-Boundary.out)核验独立拒因和标题，[关闭同步](../../../../build/d18-t06/A2/product-Release-off.err)仍明确拒绝。
- [x] B 已复核通过
- B 复核与证据　核对销毁旧链即撤销当前确认，建链完成后才发布新模式。`BeginRound` 在取得尝试后读取事实，等待重建时丢弃本次观测，冻结值独立保留。[设置对照](../../../../build/d18-t06/B2/runs/Release-Boundary.out)在无链时为 `count=0 fifo=0`，重建后标题和拒因仍独立。[基准回放](../../../../build/d18-t06/B2/runs/Release-rebuild-bench.err)第 5、6、7 轮模式依次为 FIFO、未确认、FIFO，[最终报告](../../../../build/d18-t06/B2/runs/Release-rebuild-bench.out)完成且交换区间为空。菜单按源码核对，补明了设置借用和有效期。

### CR-007 [P2] 存储图像查询给不可创建的格式返回了层数和普通能力

- 位置　[DeviceHost.hpp](../../../../Platform/DeviceHost.hpp) 284–287 和 [DeviceHost.cpp](../../../../Platform/DeviceHost.cpp) 468–497 的 `QueryStorageImageFormatSupport`，[Device.hpp](../../../../RHI/Vulkan/Device.hpp) 41–46 的 `StorageFormat`，[Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 174 及 [Device.cpp](../../../../RHI/Vulkan/Device.cpp) 的 `QueryFormatSupport`。
- 依据　宿主接口约定目标无存储用途时返回 `None` 且 `maxLayers=0`。[窗口增量](specs/vulkan-window-presentation/spec.md)和[设计](design.md)第 2 节要求报告实际已启用的后端能力。
- 问题　底层设备支持相应用途时，`InspectImage` 通过即写入层数，再返回一般格式能力。Vulkan 后端创建存储纹理还限制 `StorageFormat`。Review 查询 2D `R16_FLOAT` 并在同设备申请 UAV 纹理，实测 `support=492 layers=1 store=0 create=0`。该接口没有声称可写，但用非零层数和其它用途位返回了后端不支持的存储目标。A1 的 D32 对照无法覆盖原生可用、后端排除的格式。
- 整改与验证要求　按实际后端格式集合和目标用途筛选，再公布层数及独立的 load、store、atomic 位。复验 `R16_FLOAT` 和 D32 均返回 None、0，合法 `R32_UINT` 按本机实际支持情况与创建结果一致，保留 2D 与数组上限区别。
- [x] A 已整改并自检
- A 修正与证据　[宿主查询](../../../../Platform/DeviceHost.cpp)先限定 2D 或 2DArray，物理用途满足后再检查同设备实际发布的 UAV 能力，最后按维度及原子用途返回层数和标志。[Release](../../../../build/d18-t06/A2/check-Release-Review.out)和[Debug](../../../../build/d18-t06/A2/check-Debug-Review.out)分别对照查询与创建。R16_FLOAT、D32 在两种维度均返回 None、0。R32_UINT 在两种维度实际创建成功，层数上限分别为 1、2048。
- [x] B 已复核通过
- B 复核与证据　沿 `InspectImage`、`QueryFormatSupport` 和 `StorageFormat` 核对维度、物理组合与后端实际创建能力。[Release](../../../../build/d18-t06/B2/runs/Release-Review.out)和[Debug](../../../../build/d18-t06/B2/runs/Debug-Review.out)均拒绝 R16_FLOAT 存储创建，2D 和数组上的 R16_FLOAT、D32 查询均为 None、0。R32_UINT 两种纹理均能创建，本机层数上限分别为 1 和 2048。宿主查询的失败返回和用途说明相符。

### CR-008 [P2] 已接受整图的原生计数漏掉首用屏障及顶点、索引绑定

- 位置　[Runtime/Frame.cpp](../../../../Runtime/Frame.cpp) 874、920–922、1017，[Queue.cpp](../../../../RHI/Vulkan/Queue.cpp) 275–280，[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 212、254–315，[CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp) 284、339 和 [CommandBindings.cpp](../../../../RHI/Vulkan/CommandBindings.cpp) 312–315。读者见 [BenchmarkReport.cpp](../../../../Runtime/BenchmarkReport.cpp) 438、471 和 [Panels.cpp](../../../../Editor/Diagnostics/Panels.cpp) 434。
- 依据　[帧统计规格](../../../specs/render-frame-statistics/spec.md)、[编辑器诊断](../../../specs/editor-diagnostics/spec.md)和 [GraphicsOperationCounts](../../../../RHI/GraphicsStatistics.hpp)按实际发出的原生操作计数。报告标为包括编辑器 UI 的已接受整图。
- 问题　图执行刚结束就固定 `native`，同一批的首用屏障在后续队列提交准备时才发出。Review 对合法的清除加复制录制分段读取，实测 `barriers record=3 prefix=1`，证明录制后还有该批屏障，具体场景的漏计量须单独测。另据源码，`vkCmdBindIndexBuffer`、`vkCmdBindVertexBuffers` 处没有增加绑定计数，现有增量只覆盖描述符集和管线。两处均会使整图统计偏低。
- 整改与验证要求　把同一有效提交的首用屏障纳入计数，按实际发出的绑定调用记账。以含 UI、顶点、索引及首用转换的一帧独立对照原生命令和对应票据的报告。保持 GL 原有范围，排除宿主呈现复制和无关提交。失败、取消、安全 UI 不能覆盖上一有效场景统计。
- [x] A 已整改并自检
- A 修正与证据　[整图计数](../../../../Runtime/Frame.cpp)在 Vulkan 提交接受后取终点，GL 仍在图尾截断。[几何绑定](../../../../RHI/Vulkan/CommandGraphics.cpp)逐次记录原生顶点及索引调用。[独立分发计数](../../../../build/d18-t06/A2/check-Release-counts-bench.err)与[基准报告](../../../../build/d18-t06/A2/check-Release-counts-bench.out)的票据 11 均为 83 个屏障和 40 次绑定，顶点 9、索引 8、描述符 13、管线 10。[回退及取消](../../../../build/d18-t06/A2/check-Release-Probe.err)中连续四轮保持场景统计票据 9、绑定 37、屏障 120，正常恢复才推进到 12。
- [x] B 已复核通过
- B 复核与证据　核对 Vulkan 以本批提交后的计数为终点，GL 保留图尾边界。两处几何绑定按实际原生调用递增。[逐次分发](../../../../build/d18-t06/B2/runs/Release-counts-bench.err)与[报告](../../../../build/d18-t06/B2/runs/Release-counts-bench.out)的票据 11 均为 83 道屏障、40 次绑定，后者由顶点 9、索引 8、描述符集 13、管线 10 组成。[回退对照](../../../../build/d18-t06/B2/runs/Release-Probe.err)连续四轮安全 UI、取消及放弃期间，场景统计保持票据 9、绑定 37、屏障 120，正常恢复后更新到 12。已核对统计边界说明及消费者。

所有正式问题均须关闭或由 B 有依据地撤回。撤回时保留理由，修复框留空。A 自检与 B 复核分别登记。

## B 的注释覆盖

B1 通读并补注 40 个文件。B2 新纳入两份读回实现，核对整改后的注释及原有说明，补充图入口、设置有效期、队列收拢、挂起退休及读回流程。文件路径与摘要见 [A2 清单](../../../../build/d18-t06/A2/A2.json)和 [B2 清单](../../../../build/d18-t06/B2/B2.json)。同一用途的简单访问器共用所属类型或相邻接口说明。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 复核及剩余缺口 |
|---|---|---|---|---|
| Editor · Diagnostics/Panels.cpp、Panels/Workspace.cpp、Session/FrameStatistics.hpp（3） | 窗口请求、诊断和帧快照 | 请求与确认、统计来源及可用性 | 区分交换区间、模式、实际呈现和整图计数 | CR-006、008 已复核，无遗留 |
| Engine/Renderer · FrameGraph.cpp/.hpp、RenderGraph/GraphPlanUses.cpp（3） | 图声明、上传预算、资源用途准入 | 导入状态、格式、导出与拒绝位置 | 按存活请求计费，核对窗口角色和图尾 | CR-004 已复核，无遗留 |
| Platform · DeviceHost.cpp/.hpp、Presentation.hpp、RhiDeviceHost.cpp、WindowSettings.cpp（5） | 产品宿主、能力和通用呈现接口 | 所有者线程、就绪条件、借用期限和失败返回 | 设备分派、取得及回执、设置确认 | CR-001、006、007 已复核，无遗留 |
| Platform · VulkanDeviceHost.cpp/.hpp、VulkanHostInternal.hpp、VulkanPresentation.cpp、VulkanSwapchain.cpp（5） | 原生设备、窗口代与各槽 | 取得身份、提交责任和失效关闭 | 区分渲染与呈现完成、取消归还、重建、重试 | CR-002、005、006 已复核，无遗留 |
| RHI/Validation · CommandListInterop.hpp、ValidationBackend.hpp、ValidationCommandList.cpp（3） | 校验包装及私有原生委托 | 设备一致性、录制阶段和失败拒绝 | 仅在匹配阶段借用底层列表，跟踪实际操作 | 原有说明适用，无遗留 |
| RHI/Vulkan · Buffer.cpp、CommandBindings.cpp、CommandBuffers.cpp、CommandGraphics.cpp、CommandList.hpp、CommandStates.cpp、CommandTextures.cpp（7） | 命令包、绑定、绘制、上传和复制 | 范围、状态、暂存及录制有效性 | 按具体访问建立依赖，解释上传占用、附件加载和图像清除 | CR-003、008 已复核，无遗留 |
| RHI/Vulkan · Device.hpp、Queue.cpp/.hpp、Synchronization.cpp、Texture.cpp/.hpp、Window.hpp（7） | 设备能力、借图、提交及退休 | 物理录制身份、有效票据、原生访问寿命 | 首用前缀、整批接受、外借撤销与失效收拢 | CR-002、003、007、008 已复核，无遗留 |
| Runtime · Frame.cpp/.hpp、Main.cpp、Benchmark.cpp/.hpp、BenchmarkReport.cpp、ScreenTiming.cpp（7） | 主循环、正常图和安全 UI、采样与报告 | 发布资格、读回归属、退出和基准条件 | 区分提交、呈现、历史、计时和完成观察 | CR-001、002、005、006、008 已复核，无遗留 |
| Runtime · PickReadbacks.cpp、ScreenshotReadbacks.cpp（2） | 窗口、View 截图与单像素拾取 | 设备借用、原票据、请求终态与端点复用 | 复制结果交回、放弃交付、轮询退休及 CPU 作业移交 | CR-001 已复核，无遗留 |

## 本轮验收与留存

- **代码正确性通过**　B2 对上述签收输入确认 CR-001 至 CR-008 均已修复，3 项 P1、5 项 P2 全部关闭，无撤回或新增待办。
- **注释可读性通过**　本轮共 42 个第一方文件。已核对职责、接口、状态变化、失败后所有权及关键执行顺序，补注内容与实际实现一致。
- **验证边界**　设备和表面丢失均为受控模拟。未覆盖真实丢失、Intel Vulkan 窗口、EXT 单一路径或跨显示器 DPI 切换。A1 Debug 完整原场景基准超时，A2 未重跑该项。Direct 与原场景分开记录。未作 T07 跨后端画质及 T08 性能、部署结论。
- **后续归属**　[任务 8.3](tasks.md#b2-review)已完成。由维护者安排 A 核对签收输入、保留问题单原件并完成 9.1 至 9.3。行为或构建输入变化时交回 B 复核相应部分。归档成功前保留本单。
