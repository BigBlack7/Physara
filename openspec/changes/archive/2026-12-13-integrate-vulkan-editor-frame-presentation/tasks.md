# Tasks

## 1. A · 固定范围与产品宿主

- [x] 1.1 按 [D18-T06](../../../../Docs/Developments/D18-Vulkan.md#d18-t06)、[提案](proposal.md)和[设计](design.md)在实施启动时更新[总表](../../../../Docs/Developments/Developments.md#current-stage)与分卷的状态和 change 引用。核对 T02、T03、T05 已归档、T07/T08 未提前勾选。记录当前提交、未提交及未跟踪输入和可复用证据。本次开发检查只放在 `build/d18-t06/`，按未覆盖的独立风险补例。
- [x] 1.2 在 [DeviceHost](../../../../Platform/DeviceHost.hpp) 的现有产品路径接入内部后端选择。保留一份进程占用、地址稳定的窗口状态和回调。用可见性设置和窗口身份核对所选原生路径，第二个宿主不能同时接管，清理后可重新创建。核对 GL 无 Vulkan 运行时仍能启动。
- [x] 1.3 将 [Vulkan 设备装配](../../../../Platform/VulkanDeviceHost.cpp)与首次借图解耦。按产品真实需要核对同一候选、队列、维护条件、depthClamp 和实际启用的分发。首次取得前应能从同一已校验设备创建所需编辑器资源。用窗口能力不足或装配失败检查首因和回滚，不能拼接另一候选的能力。
- [x] 1.4 复用 [GLFW 输入适配](../../../../Editor/ImGui/GlfwPlatform.cpp)与宿主请求边界，隔离 GL context 和交换区间操作。在 Vulkan 窗口检查输入、标题、光标及关闭意图，确认不可兑现的 VSync 更改保留 FIFO 与原因。核对宿主创建、释放及依赖说明，通用消费者不需 Vulkan 头或导入库。

## 2. A · 能力与上传准入

- [x] 2.1 让 [产品设备查询](../../../../Platform/RhiDeviceHost.cpp)、图能力与 Shader 准备身份取自同一已启用设备。以实际 UI 和主场景请求核对尺寸、格式、层、附件数、缓冲对齐、绑定和计算用途，另以一个缺项对照验证拒绝或既有降级理由。核对两个后端不会共享错误的设备标识或伪造 GL 参数。
- [x] 2.2 贯通 [存活上传账单](../../../../Engine/Renderer/FrameGraph.cpp)与 [Vulkan 分配规则](../../../../RHI/Vulkan/CommandBuffers.cpp)。用纹理与缓冲混合写覆盖直接更新、暂存对齐和跨块。比较预检与实际占用，用一次在途占满及释放对照硬超限。验证未开放录制时的 Pending、裁剪后重算和首个可用版本，不另建预算体系。
- [x] 2.3 核对同一 [GraphResourcePool](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 服务正常和安全图。保留上一有效 View 并施加新图容量压力，确认旧内容不被改写、窗口图像不入池、占用释放后可重试。同步说明设备能力及预算由谁提供，保持 GL 原有准入。

## 3. A · 窗口图像与图的进出状态

- [x] 3.1 按[窗口增量](specs/vulkan-window-presentation/spec.md)把当前取得交付为通用目标。核对窗口、代、槽、取得号、实际图像与像素快照，检查图像下标与槽号不等或同图换槽。借图失败后同一次取得仍可合法收拢。旧 token 不可访问新代。
- [x] 3.2 通过私有交接把一次窗口访问限定在匹配的 Validation 设备与物理录制。令同图像在取消后再次取得，验证旧列表、错误设备、无授权直接使用及普通提交绕行均被拦截，正确工作仍可继续。公开 RHI 和纯离屏路径不取得窗口权限。
- [x] 3.3 连通 [编译出口](specs/render-graph-compilation/spec.md)与运行期能力表。对照 GL 的 ShaderResource 与 Vulkan 的 Present，合法窗口均可编译，错配、附加冲突位和借入图像采样在执行前被拒。保留现有深度组合读及缓冲边界，不全局放开 Present。
- [x] 3.4 在 [图尾交接](specs/render-graph-execution/spec.md)、状态跟踪和首用依赖中区分未初始化、已保留布局及保持初态。核对首次取得、再次取得、整幅清除、无普通 draw 和含 UI 的复制出口。检查实际最后访问、图尾及 Close 都对应原图像，取消不推进布局，图内外无重复转换。完整像素证据与 5.2 共用。

## 4. A · 同一次 Graphics 提交与呈现

- [x] 4.1 在 [Vulkan 提交](../../../../RHI/Vulkan/Queue.cpp)与[窗口宿主](../../../../Platform/VulkanPresentation.cpp)间接入一次性等待、信号及提交 fence。用真实窗口图核对单次原生提交，等待覆盖首用前缀和传输，完成信号覆盖图尾。保留已验证列表的整批预检及接受后发布，不能补发清色代替实际绘制。
- [x] 4.2 在实际图前加入取消或独立离屏提交，使两套票据数值错开。核对取得信号只被正确批次消费，RHI 票据、宿主序号、图像与呈现回执可关联，重复提交或失败预检无第二次消费，无关列表不继承残余信号。按[固定来源](../../../../Docs/Reference/NVRHI/ExecutionAndLifetime.md#n9)更新 [RHI 来源与差异](../../../../RHI/README.md)。
- [x] 4.3 让 Runtime 先确认本次诊断、持久 Fatal 及原生责任，再接纳结果。受控对照明确拒绝、非零候选伴随 Fatal 及成功提交后观察登记失败。检查零次失败编号等待、零错误发布，已接受或不确定工作仍有保活方。旧 GL 合法前缀仍须按原回执退休。
- [x] 4.4 记录本次呈现的真实尝试、图像、票据、结果及等待时间。验证成功、SUBOPTIMAL 和提交后 OUT_OF_DATE，后者不记成功且不撤销已接受历史。确认已入队和明确未入队的等待义务分别保留，不重放原工作，呈现等待不计入图 GPU 计时。

## 5. A · 同一编辑器与失败恢复

- [x] 5.1 按[整帧增量](specs/editor-frame-graph/spec.md)接入现有正常图。确认空文档显示停靠编辑器和视口占位，基础字体上传获接受才就绪。沿现有打开流程载入 [ForwardReference](../../../../Assets/Scenes/ForwardReference.scene.json)，检查真实场景绘制、View 输出、UI 读取、原窗口目标及接受票据属于同一图。单独的清屏或 CPU UI 回执不足以通过。
- [x] 5.2 在真实目标采用非对称场景及已知底色、半透明颜色、字体边缘和裁剪哨兵。结合实际 DPI、非零顶点及索引偏移、reset 回调核对 viewport、正面、上下方向与裁剪。UI 关闭剔面，用场景几何判定 winding。通过本帧合成后的复制按实际 pitch 取样，独立计算线性混合及单次 sRGB 编码。取不透明黑底、白色实心纹理及白色顶点，顶点 alpha 为 128/255。远离边缘的覆盖像素预期 RGB 各为 188±1，alpha 为 255，裁剪外保持底色。核对读回后继续呈现原图像。
- [x] 5.3 验证同一稳定纹理 ID 在窗口和 View 分别调整尺寸、上一批仍在途时，解析到自己图的正确版本。检查绑定、动态常量、字体更新及旧视图引用，只有本次实际执行且有效接受的上传获确认，旧代在最后用户完成前保持原值。
- [x] 5.4 在 Open 前让主图编译或准入失败，复用 2.3 的旧 View。核对同次取得至多一次安全 UI 尝试，显示旧代或带原因占位，安全图独立确认其上传，无新场景历史或主图读回。安全图也失败或基础上传暂忙时仅归还取得，下一轮能恢复。首次必需字体失败仍须退出 1。
- [x] 5.5 在已经录入窗口工作后使图尾失败。Vulkan 确认未提交时释放录制与即时占用，图池观察归还，取得仅取消一次，无窗口图提交或同轮 fallback，下一轮能录制。对照 GL 已发前缀及不可恢复 Fatal，核对首错、业务零发布和后继工作资格。

## 6. A · 帧槽、重建与退出

- [x] 6.1 让已完成帧的引用解除独立于下一次取得。暂时阻止实际完成，验证三槽用满后无第四槽、无在途 reset，输入和有限等待继续。单独观察槽全忙、窗口 Retry 和呈现等待，释放一槽后仅复用有证明的存储。
- [x] 6.2 验证最小化或零像素、恢复、取得前 OUT_OF_DATE、取得后尺寸失效及 WSI 中的尺寸回调。确认挂起时不新增图像工作，文件和输入仍推进。只改变 View 不换链。窗口变化按当前快照归还或结算原取得，恢复后按最新尺寸取得新代。
- [x] 6.3 结合 6.1 的未完成批次延后一个呈现槽的退休，另保留旧代附件借用。核对渲染完成、提交 fence、呈现 fence 和外借分别保护对应对象。解除最后责任前旧链不销毁，之后无需再次取得旧图像即可重建并显示新帧。无逐帧全设备等待。
- [x] 6.4 分别在活动取得、已接受待呈现和仍有外借时退出，核对异步作业、UI 回调、设备引用及原生环境的顺序，关闭重试不丢呈现回执、不重复销毁。沿现有受控入口区分 surface 丢失和设备丢失，验证不误退其他槽、不伪造完成或等待失败值。保持已确认失效时的专用清理。

## 7. A · 启动选择与产品集成自检

- [x] 7.1 按[启动合同](specs/runtime-lifecycle/spec.md)接通 `--backend=opengl|vulkan` 与帮助。验证默认可见、两种显式选择、合法帮助无设备退出 0，非法值及重复选项在初始化前退出 2，零尺寸和未满足的 Vulkan 条件退出 1 且无 GL 回退。检查隐藏、轮询上限和既有选项兼容性，采样无法确认请求时不生成伪造的 GL 结果。更新 [Docs/Build.md](../../../../Docs/Build.md#run-options) 中的命令、要求和限制并逐条核实变更部分。
- [x] 7.2 从仓库根按[构建说明](../../../../Docs/Build.md#developer-build)配置独立输出，构建 Debug、Release 的 Physara 及受影响消费者。核实同配置 UI 与场景包、可执行文件及实际链接，无 SDK、临时工程或测试样例成为产品依赖。执行 `Physara.exe --backend=vulkan --hidden --poll-limit=6`，按成功轮询、实际提交与呈现、正常退出分别判定，不能仅凭退出码。可见编辑器和场景验收共用第 5 组实跑。
- [x] 7.3 对应配置跑默认及显式 OpenGL 的短启动，核对原窗口复制、交换及退出。对有资格的 Vulkan 窗口设备在两配置检查完整编辑器链，复用第 3–6 组匹配的代表回执。记录设备、驱动、队列、实际模式、层和同步验证状态、图像、提交与完成，区分真实窗口、受控及未覆盖项。仅离屏可用不能顶替窗口。没有合格窗口证据则保留待验收项。
- [x] 7.4 核对五份增量、文档链接、`git diff --check` 和 `openspec validate integrate-vulkan-editor-frame-presentation --strict`。逐项记录实际运行、匹配复用及限制。风险已有独立判据且证据对应当前输入即停止，只有失败、输入变化或具体缺口才扩大复测。T07 全路径比较和 T08 部署及性能采样不列为本次通过项。
- [x] 7.5 A 完成实现及本地检查后，在[签收问题单](review-signed.md)登记范围、分支及提交、未跟踪输入、程序与包身份、命令和可核查证据。按[分级依据](../../../../Docs/Developments/AgentModels.md#review-tier)与[当前映射](../../../../Docs/Developments/AgentModels.md#model-mapping)给出 B 审查档位、建议模型及具体风险。确认交接可追溯，保留独立审查项未勾选，交维护者调度。

## 8. 独立审查与整改

- [x] 8.1 B 独立核对交接版本、直接消费者和必要回执，重点检查跨取得授权、提交结果、UI 输出与窗口退休。按[审查规范](../../../../AGENTS.md#review-loop)补齐涉及的完整第一方文件注释，在同一问题单登记稳定 CR、实际审查配置、注释覆盖、证据和结论。未确认配置按实际标注。
- [x] 8.2 A 保留 B 注释，逐项修正并针对原反例验证受影响路径，记录修正版本和实际结果，只勾选 A 的整改项。无整改项时写明依据。交维护者安排复核。
- [x] 8.3 B 复核最终版本及注释，沿原 CR 确认反例关闭和必要回归，分别签收代码正确性与注释可读性，留下签收版本、真实配置、限制和证据。未通过沿原编号返回整改。双方各自勾选所属项。

## 9. A · 验收与同步

- [x] 9.1 B 签收后核对实际工作区、构建、程序、包及原生输入与签收版本一致，保存签收原件和仅重定位链接的可追溯阅读副本。本文件记录建议档位、实际调度、CR 结论、注释覆盖及限制。签收后影响行为或构建输入的变化重新交 B 复核。
- [x] 9.2 按场景对签收版本执行最终 OpenSpec verify 及必要原生验证，确认唯一入口、完整编辑器、真实输出、错误恢复、独立退休与 GL 回归均有匹配证据。明确本轮实跑、等效复用、受控与未覆盖项，必需验收无缺口才确认 T06。
- [x] 9.3 仅同步本次五份增量，核对新增与修改条目、全部保留场景及其余规格不变。执行 `openspec validate --specs --strict`，复查 change 工件、任务与严格校验。移动后才能执行的检查按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留在归档收尾段。

<a id="a-start"></a>
## A · 实施基准

2026-12-13，`v2.0` 的 `c702ad64cdc3cd2aad70f3c54322292c44d0e298`。启动前无暂存或已跟踪文件改动，未跟踪仅本 change 的元数据和八份 Markdown。T02、T03、T05 已归档。T02 的 NVIDIA 窗口、T05 的双设备离屏与 GL 回执只作对照，不能证明当前产品路径。独立工程与回执放在 `build/d18-t06/`。

<a id="a-integration"></a>
## A · 首次接通与对照

- 独立目录 `build/d18-t06/product`，VS 2022 x64。Release [产品回执](../../../../build/d18-t06/run2-Release-scene.out)来自真实 NVIDIA FIFO 窗口。默认 GL 与显式 GL 短运行均退出 0。指定不存在的驱动清单后，[Vulkan 启动](../../../../build/d18-t06/no-driver-vulkan.log)退出 1，默认 GL 与合法帮助仍为 0。大小写错误和重复选项为 2，零尺寸为 1，关闭同步的 Vulkan 采样明确拒绝。已修正早期上传准入分支的编译错误。
- 隐藏运行通过。首次场景调用缺少独立 exe 旁的资源，按[资产登记](../../../../Assets/README.md#forward-参考场景)核对并复制四份文件后，使用 `--backend=vulkan --hidden --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=1 --benchmark-samples=1 --benchmark-vsync=1`。首份采样票据 368，有 11 次绘制，GPU 区间可用，退出完成。仅验证场景链。FIFO 按模式确认，实际交换区间为空。
- [窗口消费者](../../../../build/d18-t06/Window.cpp)的[首轮通过回执](../../../../build/d18-t06/w2-Release.log)检查首次取得前的设备与设置、进程独占、错位票据、重复提交、窗口读回、在途重建、外借与退出。初版测试数据未声明缓冲和纹理初态，按真实使用补齐 Common 后重跑。直接小更新、纹理及大块合计占用 70068 字节，未完成与硬超限可区分。槽 2、图像 0、RHI 3、宿主 4，行距 1728，清色读回 188/137/0/255。呈现后失配、次优、取得前失配与呈现 fence 延后为受控条件。此处清色独立于 UI 像素验收。

<a id="a-recovery"></a>
## A · 取得、取消与恢复

- [装配与受控故障](../../../../build/d18-t06/ft1-Release.log)复用正式库，在独立窗口借图前替换本地分发解析。缺失视图入口、错误包装、未经授权清除、错令牌均被拒。普通提交失败与提交报告丢失都没有失败编号等待。实际提交后附加 Error 或 Fatal，内部接受 1、保活 1、对外票据 0，退出只收拢原工作。未造成真实设备失效。
- [三槽与重建](../../../../build/d18-t06/w3-Release.log)在真实窗口延后呈现 fence 观察，三槽均忙时仍推进输入，只放行槽 1。受控最小化和零像素无新取得，已取得后尺寸改变只取消一次。真实呈现入队后分别对照 surface 与设备丢失，无重复呈现。原生输入使用 NVIDIA 621.01，Intel 101.6129 在本机窗口筛选缺少配套维护条件，未宣称双卡呈现。
- 组合测试曾在真实 1280×720 窗口呈现后遇到取消停滞。[最小反例](../../../../build/d18-t06/rp3-Release.log)连续呈现 12 次后取消再弃包，取得 fence 已完成，等待该信号的提交却超时。[独立标记](../../../../build/d18-t06/p11.err)在同队列先完成，空命令缓冲对照也无法解决。两个超过预期时长的本地测试进程已按路径和进程身份终止，后续用例设置退出观察上限。没有据此判定驱动根因。
- [正式修正回归](../../../../build/d18-t06/rp5-Release.log)在曾入队呈现的同一代发生显式归还后停止从该代再取得，按原有呈现 fence 和外借条件安全换代。相同用例完成后续四次呈现。未增加正常帧等待。取消后可能增加一次换代成本，不作性能承诺。
- [整帧受控回执](../../../../build/d18-t06/p12.err)从对应 Runtime 源生成本地消费者，只在临时副本注入失败和读回。上一场景票据 12，主图出口错配后安全 UI 取得 13，两图均失败和图尾回调拒绝各为 0，池容量不足后安全 UI 取得 14，场景历史均保持 12。正常恢复后场景与呈现同为 15。图内执行合成后复制，行距 5120。2 倍像素缩放下索引偏移 6/12、顶点基址 4/8，半透明白色读回 188/188/188/255，裁剪边界外为黑，左下标识为红，字体有 23 个部分覆盖像素。

<a id="a-boundary"></a>
## A · 能力、出口和跨帧引用

- [Release 窗口](../../../../build/d18-t06/a1-W-Release.log)和 [Debug 窗口](../../../../build/d18-t06/a1-W-Debug.log)均在第一次取得前确认设备就绪。cube 边长及 D32 数组边长上限各为 32768，深度数组最大层数 2048。R32_UINT 二维存储可用，D32 作存储和颜色作深度均拒绝。设备查询由 [DeviceHost](../../../../Platform/DeviceHost.cpp) 分派。设备绑定及图形、计算用途沿既有 T01、T04 校验，当前场景没有独立 Compute dispatch，不宣称全路径覆盖。补例曾直接将位枚举作布尔表达式，显式转换后编译运行通过。
- 带同设备另一份闭合列表的无效颜色准备也必须指向相同窗口录制。修正后该列表不能取消本次取得，正确列表仍能归还。两配置均验证槽 2 对应图像 0，渲染票据 3 与窗口序号 4。另见 [Fault](../../../../build/d18-t06/a1-F-Release.log) 和 [取消后再呈现](../../../../build/d18-t06/a1-R-Release.log)。这些受控原生结果不等于真实硬件丢失。
- [当前整帧回执](../../../../build/d18-t06/p13.err)和临时 [Main](../../../../build/d18-t06/Probe.cpp)、[Frame](../../../../build/d18-t06/TrialFrame.cpp)。出口 ShaderResource 和 Present 叠加 ShaderResource 分别被拒，借入图另作 ShaderRead 在声明时拒绝。正常场景票据 10 后依次为安全 UI 11、取消 0、图尾弃包 0、安全 UI 12，历史保持 10，恢复为 13。同一图读回仍满足 188±1、裁剪、方向标记及字体边缘判据。比例 2 来自受控 ImGui draw data，设备内容比例为 1。场景沿既有 T04 光栅约定，未建立跨后端逐像素等价结论。
- 视口 token 保持 0@1，图代 19、21、23、24 的实际采样分别与对应版本相同，错代查找均为空。渲染票据 14 尚在途，已完成 13，此时保留输出代 9。比例改为 0.75 后渲染范围从 1264×643 变为 948×482，窗口代仍为 2。实际调整 GLFW 窗口至 1008×648 后窗口代为 3，输出代为 11。旧代仍可读，布局及场景票据不变。上传确认沿原有执行、发布回执，未注入 OS 字体或 DPI 切换。

<a id="a-native"></a>
## A · 产品与本地消费者

本节路径均相对仓库根。独立工程使用 `cmake -S . -B build/d18-t06/product -G "Visual Studio 17 2022" -A x64`，再用 `cmake --build build/d18-t06/product --config Release --target Physara --parallel 6`，Debug 同法。两份[Release](../../../../build/d18-t06/a1-Release.log)与 [Debug](../../../../build/d18-t06/a1-Debug.log) 构建均成功。工具链与产品工程未加入临时工程或测试目标。下列参数用于 `build/d18-t06/product/bin/<配置>/Physara.exe`。退出码在 `build/d18-t06/` 下对应文件名的 `.rc`。

| 输入 | 实际结果 |
|---|---|
| 两配置 `--backend=vulkan --hidden --poll-limit=6` 和可见 `--backend=vulkan --poll-limit=10` | 产品均为 0。为读取内存诊断，[Short](../../../../build/d18-t06/Short.cpp) 只给同版 Main 增加观察输出，复用正式 Frame 等对象。[Release 隐藏](../../../../build/d18-t06/receipt-Release-vk.err)与 [Debug 隐藏](../../../../build/d18-t06/receipt-Debug-vk.err)均为 6 次轮询、5 次提交、5 次同票据呈现，最后一次轮询直接结束。两配置可见为 10 次轮询和 9 对回执，关闭完成。 |
| 两配置 `--poll-limit=4`、`--hidden --poll-limit=4`、`--backend=opengl --hidden --poll-limit=3` | 默认可见、默认隐藏和显式 GL 均为 0。隐藏回执各 3 对和 2 对，复用原末端复制与交换。另用 [GL 场景](../../../../build/d18-t06/args-Release-GLscene.out)核对 Intel 32.0.101.6129，确认交换区间 1，10 次 draw。 |
| Release，首轮场景参数不变 | [完整场景](../../../../build/d18-t06/a1-Release-scene.out)为 NVIDIA GeForce RTX 4080 Laptop GPU，621.01，family 0，1280×720，FIFO，WGL 区间为空。18 个存活 Pass，11 次 draw，票据 291，GPU ready，关闭完成。 |
| Debug，原场景与移除 environment 的临时 Direct 场景 | 原场景[基准](../../../../build/d18-t06/real-Debug-scene.out)在 GGX/SH 环境烘焙阶段 60 秒无合格进展，退出 1。未更改基准超时或资产。[Direct](../../../../build/d18-t06/a1-Debug-direct.out)只删 environment，15 个存活 Pass，10 次 draw，票据 99，GPU ready，关闭完成。另用临时 [Normal](../../../../build/d18-t06/Normal.cpp) 在普通编辑器循环发起原始场景 Open，沿用正式 Frame 及其他对象。[当前回执](../../../../build/d18-t06/normal3.err)确认原始环境已接受并同票据 4768 呈现，累计 draw 33376。该结果只证明完整场景链。 |
| Release 参数拒绝 | `VK_DRIVER_FILES` 指向不存在的清单时 Vulkan 启动为 1，默认 GL 和合法帮助均为 0。重复和大小写错误为 2，宽度 0 为 1，Vulkan 基准请求关闭同步为 1，见 [拒因](../../../../build/d18-t06/args-Release-vsync.err)。 |

Debug Vulkan 产品、Window、Fault 及 Normal 以 `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation`、`VK_LAYER_VALIDATE_SYNC=1`、`VK_LOADER_DEBUG=error,warn,layer` 运行。加载记录确认验证层，已请求同步验证，未另行注入同步违例校准开关。当前日志未见 Validation Error、VUID 或同步冲突。Direct 有 9 条、Normal 有 3 条 `Undefined-Value-ShaderOutputNotConsumed-DynamicRendering` 警告。位置 1 的 [outFlags 声明](../../../../Engine/Shader/Interface/StaticForward.json)与 [TAA 条件写入](../../../../Shaders/Passes/Forward/Color.glsl)按[既有管线规格](../../../specs/vulkan-shader-pipelines/spec.md)区分。保留警告，未添加空附件。Release 使用产品 RHI Validation，未强制加载外部层。未覆盖 EXT 单一路径、真实设备或 surface 丢失、多显示器 DPI 切换、全图像路径比较、安装及性能验收。
<a id="a-checks"></a>
## A · 画面补例和交接核对

- [场景和零绘制](../../../../build/d18-t06/edge2.err)使用临时 [Edges](../../../../build/d18-t06/Edges.cpp) 与 [EdgeFrame](../../../../build/d18-t06/EdgeFrame.cpp)。沿同一 Direct 场景验证单面标记。首版以三倍通道差查找，和[原材质](../../../../Assets/Models/ForwardReference/Reference.gltf)及显示编码不符。改按投影象限与通道顺序核对，右下 +X 斜边 6186 像素、左下米尺 604 像素，左右反向区域无错位。原图呈现票据 11。下一帧把所有 UI 裁剪区置空，窗口只有版本 1 的清除，左上、内部和右下均为 36/43/53/255，票据 12。该结果不依赖 UI 三角形的剔面状态。
- 相同消费者用 `--backend=vulkan --hidden --poll-limit=17` 在首次图尾注入失败，[首次字体回执](../../../../build/d18-t06/edge2-Release-font.err)保留图尾首因及字体未接受，未发布票据，退出 1。该触发条件只存在于临时副本。已有正常帧的同类失败按 [p13](../../../../build/d18-t06/p13.err)仅取消，后续恢复。
- [独立消费者工程](../../../../build/d18-t06/CMakeLists.txt)用 `cmake -S build/d18-t06 -B build/d18-t06/out -G "Visual Studio 17 2022" -A x64`，`cmake --build build/d18-t06/out --config Release --target Window` 按需替换配置和目标。Window、Fault 两配置及 Release Repeat 位于 `out/<配置>/`，无参数。Short、Normal、Probe、Edges 输出到独立产品同目录，复用资源和对应库。Short 用上表启动参数。后三者均用 `--backend=vulkan --hidden`，Debug Normal 轮询上限 5600，Release Probe、Edges 为 350。图故障、取样和内部访问只存在于本地消费者。Repeat 有临时消费者未使用局部量和函数的编译告警。未将这些目标注册到产品或默认工程。
- [A1 清单](../../../../build/d18-t06/A1.json) SHA-256 `15943fcf6240c5418a8c3deceeecb2c66f9ed6204256d1e5fda13c41e8b76037`。在根目录用 `python -B build/d18-t06/Candidate.py` 只读复核。[核对脚本](../../../../build/d18-t06/Candidate.py) SHA-256 `8217dfc4005ac164d8a0e0ada1bd84fe11f2617c96b9929fedeb74aaa45077a4`。覆盖 44 个已跟踪改动、9 个未跟踪 change 文件的范围和 1008 个登记输入、产物与回执。问题单和本任务表作为可变交接记录不参与清单自引用。两份产品 link.command、各 26 个静态库、各 381 个 RuntimeResources 明列的包及完整性摘要、报告实际加载包的 contentHash、场景四份文件与 Direct 差异均已核对。消费者 map 检查 Queue、Validation、VulkanPresentation 和相应图与 UI 对象。
- 复用边界为相同程序、正式对象及资源。构建后仅修订 [DeviceHost.hpp](../../../../Platform/DeviceHost.hpp) 和 [Presentation.hpp](../../../../Platform/Presentation.hpp) 的 `///` 合同说明。清单保留编译时两份头文件，逐行比较注释前内容与行数一致。早期反例及原始 Debug 基准超时按发生时版本保留，未替代当前通过结果。


<a id="a-handoff"></a>
## A · A1 交接

2026-12-13，五份增量共 11 条需求、50 个场景，列入修改的既有需求未遗漏原场景。13 份 Markdown 共 466 个本地链接及锚点可解析。`git diff --check`、`openspec validate integrate-vulkan-editor-frame-presentation --strict` 和 `openspec validate --all --strict` 均通过，共 57 份已采纳规格和 1 项 change。清单写入后再次只读核对一致。已在实时问题单登记 A1，建议 B 按 X 档，GPT-6.3 Astra，`max`，重点复核授权、失败保活、原窗口图像与历史、呈现退休和换代。实际调度由维护者确定。尚未进入 B 首审、整改复核或最终验收。

<a id="a2-recheck"></a>
## A · B1 后的 A2 整改与自检

2026-12-13，`v2.0`，`c702ad64cdc3cd2aad70f3c54322292c44d0e298`。首审 3 项 P1、5 项 P2 均按原编号处理，A 自检结果及逐项回执见[签收问题单](review-signed.md#a2)。B1 首审前的 A1 交接和 B1 注释后输入均保留原样，整改以 B1 源码为基准。核对 [B1 清单](../../../../build/d18-t06/B1/B1.json)的 40 份源码和 7 项探针材料后修改其中 15 份，另修改 PickReadbacks.cpp 与 ScreenshotReadbacks.cpp。保留 B 注释，按新提交、观察和关闭边界同步相关说明。复核建议仍为 X 档，GPT-6.3 Astra，`max`。实际调度待维护者确认，B 未签收。

### 复验版本

- [A2 清单](../../../../build/d18-t06/A2/A2.json) SHA-256 `f51565e81aa989eed439f2c38576a7fce846e81733701182535529d86b1e062c`。[只读核对脚本](../../../../build/d18-t06/A2/Verify.py) SHA-256 `dafea2ffe41c3bfe598ac0725babd2183a0f80314fdfa3249ae18d09393b5873`。在仓库根执行 `python -B build/d18-t06/A2/Verify.py`。对照未暂存及新增输入、B1 摘要、正式 link.command、对象、实际链接库、运行包、内容摘要、消费者映射和下列回执。问题单与本任务表单独核对，不把可变记录摘要写回自身。先查清单，再在独立目录复跑，避免覆盖交接现场。
- 独立构建目录 `build/d18-t06/A2`，以下命令在根目录以 PowerShell 变量 `$d='build/d18-t06/A2'` 表示。执行 `cmake -S . -B "$d/product" -G "Visual Studio 17 2022" -A x64`，再执行 `cmake --build "$d/product" --config Release --target Physara --parallel 6`，Debug 同法。最初预构建所用的目标名不存在，核对 CMake 后改用 PhysaraShaderBuild。正式两配置均构建成功。[Release](../../../../build/d18-t06/A2/final-Release.log) · [Debug](../../../../build/d18-t06/A2/final-Debug.log)
- 按初次接通的资产说明为每个配置准备同一四项原始资产。Direct 仅在独立输出中移除 environment，不改产品或原资产。两配置各核对 381 个包和 26 个静态库。以 `$d/product/bin/<配置>/Physara.exe` 分别运行 `--backend=vulkan --hidden --poll-limit=6`、`--hidden --poll-limit=4`、`--backend=opengl --hidden --poll-limit=3`，均正常退出，Short 中隐藏 Vulkan 各 5 对同票据提交和呈现。Release 另跑可见 Vulkan 10 次轮询及关闭同步的拒绝对照。
- 场景使用首次接通的隐藏、预热 1、采样 1、同步 1 参数。[Release 原始场景](../../../../build/d18-t06/A2/product-Release-scene.out)票据 235、11 次绘制，[Debug Direct](../../../../build/d18-t06/A2/product-Debug-scene.out)票据 78、10 次绘制，均为 NVIDIA RTX 4080 Laptop GPU 621.01，family 0，FIFO，GPU ready，关闭完成。两配置另跑 OpenGL Direct，Intel 32.0.101.6129，实际交换区间 1。复用 A1 原始 Debug 环境耗时与普通循环对照作为历史限制，A2 没有重跑该超时基准或声称已解除时限。
- [独立工程](../../../../build/d18-t06/A2/CMakeLists.txt)执行 `cmake -S $d -B "$d/out" -G "Visual Studio 17 2022" -A x64`，按配置构建 RuntimeCases、Review、Boundary、Window、Fault、Short，Release 加 Repeat、Probe。Review 与 Boundary 以 B1 探针为基础增加期望断言。前述四个窗口类消费者及 Repeat 位于 `$d/out/<配置>/`，无参数运行。Short 和两个运行时消费者与独立产品同目录，所有测试仅在本地开发目录注册。为隔离截图和工作区，消费者进程设置 `$env:LOCALAPPDATA=(Resolve-Path $d).Path`。

### 受控反例与判据

[RuntimeCases](../../../../build/d18-t06/A2/RuntimeCases.cpp)在当前 Main 的临时副本中安排事件、输入和观察，链接实际 Frame 与两条读回路径等正式对象。[装配副本](../../../../build/d18-t06/A2/HostProbe.cpp)仅增加[临时分发观察](../../../../build/d18-t06/A2/Observe.hpp)的引入与安装。错误返回由本地消费者控制，未改变产品分发或加入产品测试开关。以下短程参数为 `--backend=vulkan --hidden --poll-limit=80`，通过进程环境 `T06_CASE` 选择用例，特殊上限和基准另列。

| CR | 用例及结果 |
|---|---|
| 001 | shot-lost、pick-lost 在真实窗口与单像素拾取复制入队后注入表面丢失，退出 1。shot-date、pick-date 注入呈现过期，观察原票据后恢复，退出 0。两配置均核对同票据的 View、计时器、窗口回执和请求状态。拾取使用交互会话注入焦点与按键。最初固定布局无拾取资格，改测真实交互路径。Debug 初次 80 轮不足以准备场景，仅将探针上限改为 450，最终回执为 `read-Debug-*.err`。 |
| 002 | lost、timeout 普通路径限 5 轮。关闭前额外提交一笔已接受、未经观察的工作。首次等待设备丢失退出 1，单次超时重试后退出 0。Release 另以 Direct 基准核对报告首因、重试及最终清理。 |
| 003、004 | copy、load、wrong-entry 分别检查首读、真实附件 LOAD 入口以及 Common 与 Present 互换。加载反例直达物理包 Render，确认创建渲染作用域前拒绝，不把坏包提交给驱动。Boundary 的采样入口在编译时被拒。 |
| 005、006 | slots 延后呈现 fence，轮询后注入最小化及零范围，避免 GLFW 末尾补查恢复真实窗口尺寸。持续挂起期间只释放一次，完成条件到达后能回收另一槽。真实改窗后再次呈现。Release rebuild 使用 Direct 基准，换代时强制一次过期，确认无链时撤销 FIFO，重试建成后才重新确认。 |
| 007 | [Review](../../../../build/d18-t06/A2/Review.cpp)对照本机允许但后端排除的 R16_FLOAT、D32 以及实际可创建的 R32_UINT 2D 和数组用途。 |
| 008 | Release counts 使用 Direct 基准，逐次观察原生绑定和屏障分发，按票据核对报告。另用 [Probe](../../../../build/d18-t06/A2/Probe.cpp) 与 [TrialFrame](../../../../build/d18-t06/A2/TrialFrame.cpp) 复跑既有 350 轮上限的整帧反例，检查安全 UI、取消、图尾失败均不替换上次有效的原生统计。像素、跨代引用和正常恢复一并通过。 |

Debug Vulkan 使用与 A1 相同的 Khronos 层和同步验证请求。未发现 VUID、Validation Error 或同步冲突。补正 A1 仅列位置 1 的不完整说明，实际同类未消费片元输出警告涵盖位置 1 的 outFlags、2 的 outEmission、3 的 outNormalMaterial。A2 Debug Direct 有 9 条，四次 Debug 读回对照各 10 条，未屏蔽或更改 Shader 接口。Release 未强制启用外部层。未覆盖真实设备或表面失效、Intel 窗口呈现、EXT 单一路径及跨显示器 DPI，未作性能或 T07、T08 结论。
A2 交回前第二次只读核对清单一致。13 份 Markdown 的 589 个本地路径及锚点核对通过，`git diff --check`、本 change 严格校验和全量严格校验均通过，后者为 57 份规格与 1 项 change。任务进度 31/35，原问题单 8 个 A 整改框已勾选，8 个 B 复核框均保留。后续 8.3 与 9.1 至 9.3 等待 B 的独立复核结果。

<a id="b2-review"></a>
## B · B2 独立复核与签收

2026-12-13，D18-T06 任务 8.3 完成。B 对 A2 实现及 B2 补注后的版本分别签收代码正确性与注释可读性。CR-001 至 CR-008 全部关闭，3 项 P1、5 项 P2 均有独立复核结果，无撤回、无遗留。两轮实际档位、模型、推理级别仍待维护者确认。签收详情见[签收问题单](review-signed.md#b2)。

- **输入**　`v2.0`，`c702ad64cdc3cd2aad70f3c54322292c44d0e298`，无暂存。先后两次核对 [A2 清单](../../../../build/d18-t06/A2/A2.json)一致。B2 复核 17 个整改文件及直接消费者，合计覆盖 42 个第一方文件。8 个文件仅补充注释，逐文件核对非注释内容、宏、指令及续行。[B2 增量清单](../../../../build/d18-t06/B2/B2.json) SHA-256 `7e5fc86072bd4cc95127c62f96acbcbf7517b05e51fdd41a8b83bcc3cf2c3c59`。当前输入用 `python -B build/d18-t06/B2/Check.py` 只读核对，保留 A2 与 B2 两份基准。正式程序与资源复用上方核对过的 A2 构建。
- **独立实跑**　RTX 4080 Laptop GPU 621.01，使用已核验的 A2 消费者。以 `python -B build/d18-t06/B2/Replay.py <新批次名> <配置> <用例列表>` 复跑，配置与用例列表见清单 `cases`。本轮批次 `runs` 的 18 个 Release 和 9 个 Debug 用例达到各自预期，包括错误退出。另以 [Counter](../../../../build/d18-t06/B2/Counter.cpp) 链接 A2 Release 库，验证等待成功后首次计数器查询报告设备丢失，关闭保留原生首因且不再等待该票据。
- **复核结果**　CR-001、002 的读回终止、可恢复过期、失效及超时重试按原提交和实际错误结算。CR-003、004 在读取及导入各自边界拒绝未清除读取和不合规入口。CR-005、006 挂起时继续回收，旧链销毁后撤销当前 FIFO 确认，重建后重新观察。CR-007 的存储格式和层数与后端创建限制相符。CR-008 的整图样本与原生分发同为 83 道屏障和 40 次绑定，回退和取消保留原统计。
- **限制**　设备及表面丢失为受控返回。Debug 已加载验证层并请求同步验证，实跑的两项读回各有 10 条片元输出未消费警告，未见验证错误或同步冲突。沿用 A2 的硬件、路径和原始 Debug 场景超时限制。后续由 A 按 9.1 至 9.3 留存签收原件、最终验证、同步与归档。

<a id="signed-inputs"></a>
## 9.1 · 签收输入与问题单留存

2026-12-13，A 在增加阅读副本前执行 `python -B build/d18-t06/B2/Check.py`。[签收输入核对](../../../../build/d18-t06/final-verify/check.log)通过。分支、提交、暂存区、46 个已跟踪输入及 change 9 个原始文件范围与交接一致。逐项核对 A2 的 1055 项登记材料、B2 的 91 项材料及 8 份补注前后文件，非注释内容、预处理指令和宏续行不变。两份清单中的程序、生产对象、实际链接、场景、包及原生回执与签收时相同。新增留存文档及后续任务登记单独核对，不对已变更的归档目录重放签收前的工作区形状断言。

- [签收输入快照](../../../../build/d18-t06/final-verify/signed-inputs.json) SHA-256 `15f2479155e071a26653f5a4bf3d23de1522853e4e5ac0fa4d919cdc0422b627`。本轮未改实现、编译输入或产品资源。
- [签收原件](../../../../build/d18-t06/final-verify/CodeReview-signed.md)按原始字节保存，SHA-256 `22e6874f85e47093ca15ea3079782e66a164fb18ab3a398dccce261dd5bc90eb`。随 change 保存的[签收阅读副本](review-signed.md#b2)仅重定位链接，保留原文、审查记录、双方勾选及签收结论。原件和运行回执在本机 build 目录。
- B1 提出 3 项 P1、5 项 P2，A2 整改，B2 逐项复核关闭 CR-001 至 CR-008，签收代码正确性及 42 份第一方文件的注释可读性，无撤回和遗留。建议 X 档，GPT-6.3 Astra，`max`。两轮均由维护者独立调度，未获确认的实际配置保留为待确认。各项结论及受控范围见[复核记录](#b2-review)。

<a id="final-verify"></a>
## 9.2 · 签收版最终验证

2026-12-13，按 `spec-driven` 的提案、设计、任务和五份增量逐项核验。场景号按各增量中出现的先后独立编号。[需求与场景清单](../../../../build/d18-t06/final-verify/sync-plan.json)保留各条目的完整标题与顺序。

| 维度 | 核对结果 |
|---|---|
| 完整性 | 四类工件齐备。实施、自检和 A/B 闭环均有对应回执。五份增量的 11 项需求和 50 个场景均有实现依据。最终核对时剩余的 9.2 及 9.3 分别在本步核验和主规格同步后勾选。 |
| 正确性 | 原生实跑、匹配复用及源码核对区分如下。8 项 CR 已由 B 关闭，新增及修改的窗口、图、运行合同无未处理的阻断项。 |
| 一致性 | [设计](design.md)第 1 至 2 节由同一宿主和设备装配兑现，第 3 至 6 节对应单次授权、单图、准入和提交，第 7 至 9 节对应回退、分离退休及已呈现代归还后重建。沿用既有分层，窗口凭据未交给 Engine，未新增产品循环、默认构建测试依赖或逐帧设备空闲等待。 |

<a id="final-native"></a>
### 原生输入与限制

- **本轮实跑**　已核对的 A2 Release 产品 SHA-256 `1a43aa236303ac9f305961acf51eba73fb8c2f6cb267e3efef9e26e6319578e0`。在独立输出位置设置进程级 LOCALAPPDATA。以不存在的 VK_DRIVER_FILES 对照帮助 0、大小写与重复选项各 2、零宽 1、显式 Vulkan 1、默认 GL 0。[启动参数和回执摘要](../../../../build/d18-t06/final-verify/native.json) · [显式拒绝](../../../../build/d18-t06/final-verify/no-driver.err)。
- **真实呈现**　移除上述驱动覆盖，运行 `--backend=vulkan --hidden --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=1 --benchmark-samples=1 --benchmark-vsync=1`。[报告](../../../../build/d18-t06/final-verify/scene.out)确认 NVIDIA GeForce RTX 4080 Laptop GPU、驱动原始值 2604679168、1280×720、FIFO、无 WGL 区间。核对实际场景、EditorUi、EditorOverlay、StaticForwardIbl、ForwardSky 及 DisplayColorGrading 的运行输入。票据 236、18 个存活 Pass、11 次绘制、42 次绑定、158 道屏障，GPU ready，正常关闭，退出 0。仅作为功能回执。
- **等效复用**　复核[A2 自检](#a2-recheck)及[B2 复跑](#b2-review)的命令、当前签收输入和结果，含两配置产品、两后端及 B 独立 27 个用例和 Counter。补注不改变可执行内容，未重编译。早期空绘制、首次字体失败及方向标记仅作历史对照，结合现行源码、A2 与 B2 的实际回退和像素读回核查。保留既有合同的场景按代码路径核对，未把 50 个场景计为 50 次独立硬件实跑。
- **受控及未覆盖**　设备和表面失效、过期、延迟完成及容量压力来自受控入口。Debug 请求 Khronos 同步验证，保留位置 1、2、3 未消费输出警告，未见 VUID、Validation Error 或同步冲突。本次没有重新运行原始 Debug 环境基准，A1 的 60 秒超时仍按失败保留。未覆盖真实设备丢失、EXT 单一路径、Intel Vulkan 窗口或跨显示器切换。跨后端全路径一致性、部署及性能结论留后续工作包。

### 需求和场景核对

| 增量与场景 | 代码位置及判据 |
|---|---|
| [runtime-lifecycle](specs/runtime-lifecycle/spec.md) 1–2 | [装配](../../../../Platform/VulkanDeviceHost.cpp) 394–466 和 [Runtime](../../../../Runtime/Main.cpp) 697–789 在第一次取得前交付同一实际设备和校验层，复核可见、隐藏、无设备及缺入口。 |
| 同上 3–7 | Main.cpp 107 起解析选项，帮助和语法错误先于原生创建。无驱动对照检查默认 GL 独立，保留宽高错误的宿主诊断。 |
| 同上 8–18 | Main.cpp 341–695、902 起，[关闭](../../../../Platform/VulkanDeviceHost.cpp) 557–650，[读回与失效](review-signed.md#b2)核对正常和失败退出、字体、Fatal、工作者与借用释放、已接受工作的保活及恢复。B2 额外验证等待成功后计数器查询失败。 |
| [vulkan-window-presentation](specs/vulkan-window-presentation/spec.md) 1–2 | [设备查询](../../../../Platform/DeviceHost.cpp) 434–534、[换代](../../../../Platform/VulkanSwapchain.cpp) 180–280。[Boundary](../../../../build/d18-t06/B2/runs/Release-Boundary.out)与 [Review](../../../../build/d18-t06/B2/runs/Release-Review.out)核实设置、实际格式、数组及创建上限。 |
| 同上 3–5 | [窗口交接](../../../../Platform/VulkanPresentation.cpp) 490–650 与 [Queue](../../../../RHI/Vulkan/Queue.cpp) 181–350，核对授权包、错位票据、首用等待及交回、重复拒绝。按[提交故障](../../../../build/d18-t06/A2/check-Release-Fault.out)区分未接受和原生已接受伴随诊断。 |
| 同上 6–7 | VulkanPresentation.cpp 51–240 及 [主循环](../../../../Runtime/Main.cpp) 422–465、644–670。按窗口像素快照选择代，WSI 调用后再查窗口事实。[挂起](../../../../build/d18-t06/B2/runs/Release-slots.err)与[独立槽](../../../../build/d18-t06/B2/runs/Release-Window.out)验证安全退休与换代。 |
| [render-graph-compilation](specs/render-graph-compilation/spec.md) 1–2 | [GraphCompiler](../../../../Engine/Renderer/RenderGraph/GraphCompiler.cpp) 420–440 保留存活覆盖冲突检查。[GraphPlanUses](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp) 106–161、496–546 和 CommandStates.cpp 55 核对窗口角色、入口、原图像历史及完整出口。两种合法出口通过，交叉、附加位、非采样图像读取被拒。 |
| [render-graph-execution](specs/render-graph-execution/spec.md) 1–5 | [GraphExecutor](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) 166–202、721–778、946–974 和 [GraphExecutionStates](../../../../Engine/Renderer/RenderGraph/GraphExecutionStates.cpp) 34–100 处理参与计划的导入、无 Pass 交接、冲突和状态恢复。[池](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 470 起按已接受回执核对读权和保留输出。 |
| 同上 6–8 | GraphPlanUses.cpp 的分层采样和 ShaderRead 交接，GraphExecutor 的实际范围与逐单元跟踪。窗口路径按[复制](../../../../build/d18-t06/B2/runs/Release-copy.err)、[附件加载](../../../../build/d18-t06/B2/runs/Release-load.err)及实际读回核对，首读前必须清除，原图像最后交回 Present。 |
| [editor-frame-graph](specs/editor-frame-graph/spec.md) 1–4 | [帧声明及执行](../../../../Runtime/Frame.cpp) 476 起、835–1048。[UI](../../../../Editor/ImGui/UiRenderer.cpp) 1130、1198、1338 起沿清除、采样、确认顺序工作。诊断色、空绘制、场景与裁剪结果见[画面补例](#a-checks)及[B2 整帧](../../../../build/d18-t06/B2/runs/Release-Probe.err)。 |
| 同上 5–10 | Frame.cpp 970–1250 和 2999 起按原图回执发布 UI、主色、历史和读回。安全图与取消连续四轮保留旧统计，正常恢复更新。受控呈现丢失时截图与拾取保留原票据和计时，不交付无有效观察的结果。 |
| 同上 11–15 | [图池准入](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp) 310 起、Frame.cpp 1745–1920 与 Main.cpp 帧槽回收。核对旧代跨缩放、稳定纹理身份、资源池压力、双图失败取消及槽号与窗口图像轮转独立。 |

结论为 T06 的实现及验收范围与本次提案一致，无待整改的实现或设计偏差。进入五份主规格同步。

<a id="spec-sync"></a>
## 9.3 · 同步与归档前核对

2026-12-13，依仓库锁定的 OpenSpec 1.13.2 与本地 `spec-driven` 路径完成五份主规格合并。净新增 4 项需求，修改 7 项。增量中的 50 个场景包含原需求的 31 个场景和 19 个新增场景。无删除或重命名。

| 主规格 | 需求数 | 场景数 | 合并范围 |
|---|---|---|---|
| [editor-frame-graph](../../../specs/editor-frame-graph/spec.md) | 19 → 19 | 53 → 57 | 修改 3 项，补充正常图、发布、回退和跨帧边界 |
| [render-graph-compilation](../../../specs/render-graph-compilation/spec.md) | 6 → 6 | 16 → 17 | 修改 1 项，核对宿主选定的完整出口 |
| [render-graph-execution](../../../specs/render-graph-execution/spec.md) | 7 → 7 | 22 → 23 | 修改 1 项，交还原图像及实际状态 |
| [runtime-lifecycle](../../../specs/runtime-lifecycle/spec.md) | 12 → 13 | 44 → 50 | 新增 1 项，修改 2 项，固定启动、设备就绪及退出合同 |
| [vulkan-window-presentation](../../../specs/vulkan-window-presentation/spec.md) | 7 → 10 | 20 → 27 | 新增 3 项，明确实际能力、取得授权和独立退休 |

[同步前](../../../../build/d18-t06/final-verify/before-specs.json)与[同步后](../../../../build/d18-t06/final-verify/after-specs.json)比对 57 份主规格，仅上表五份发生变化。逐条核对新增、修改、既有场景与其余需求，结果匹配。主规格[严格校验](../../../../build/d18-t06/final-verify/sync-specs.json)通过 57/57。四类工件均完成，当前 change [严格校验](../../../../build/d18-t06/final-verify/change-verify.json)通过。后续归档跳过重复同步。
<a id="archive-close"></a>
## 归档收尾

2026-12-13，D18-T06 已验收归档。B2 签收代码与注释，CR-001 至 CR-008 全部关闭。A 已完成[签收输入核对](#signed-inputs)、[最终验证](#final-verify)及[规格同步](#spec-sync)。当前产品可选择 Vulkan 运行整帧编辑器，默认仍为 OpenGL。下一任务为 [D18-T07](../../../../Docs/Developments/D18-Vulkan.md#d18-t07)，待维护者调度。D18 未整体验收。

- **归档前**　[四类工件](../../../../build/d18-t06/final-verify/archive-status.json)均完成，[任务](../../../../build/d18-t06/final-verify/archive-apply.json)为 35/35，未完成 0。[严格校验](../../../../build/d18-t06/final-verify/before-validate.json)通过 58/58。五份主规格已匹配全部 11 项增量需求和 50 个场景，无待应用条目。
- **移动**　执行 `openspec archive integrate-vulkan-editor-frame-presentation --skip-specs --yes --json`。[CLI 记录](../../../../build/d18-t06/final-verify/archive.json)确认未重复改写规格。[移动前](../../../../build/d18-t06/final-verify/before-move.json)与[移动后](../../../../build/d18-t06/final-verify/after-move.json)10 份工件逐文件摘要一致，含元数据、提案、设计、任务、5 份增量及签收阅读副本。
- **归档后**　已调整工件相对链接并追加本段。[B2 签收阅读副本](review-signed.md#b2) SHA-256 `5e902b6622aa720a81b456aa3880dbebf3b8e7f6fcd87bf941119acac0569137`，可由签收原件仅重定位链接得到。[活动列表](../../../../build/d18-t06/final-verify/after-list.json)为空，[全量严格校验](../../../../build/d18-t06/final-verify/after-validate.json)通过 57/57。主规格与同步后清单一致。

- **留存与计划**　归档后复核 42 份签收源码及头文件、构建说明、RHI 来源表、A2 和 B2 的 1146 项登记材料及补跑原生回执，摘要相符。核对[总表](../../../../Docs/Developments/Developments.md#current-stage)及[D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t06)，仅确认 T06 三个验收项，T07、T08 与 D18 出口仍待完成。检查归档、模板、计划、主规格及说明文档的 699 处本地链接和锚点，无缺失。未跟踪文本与 `git diff --check` 通过。
- **问题单恢复**　签收留存、规格同步、归档和移动后核对均通过后，按 [空模板](../../../../Docs/CodeReview.md.tpl) 恢复实时问题单。逐字节核对一致，SHA-256 `50827035bf49b2a7aa7e993062906d3073985200e0f790d84b26f2462288f6e9`。本次审查历史由签收阅读副本保留。
