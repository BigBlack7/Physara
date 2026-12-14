# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | D18-T01 · **B2 复核通过，签收 A2**。CR-001 至 CR-004 全部关闭。待维护者调度 A 最终验证、同步与归档。 |
| 模式 / 关联范围 | 工作包首审后的整改复核。[D18-T01](../../../../Docs/History/Initial.md#d18-t01) · [establish-vulkan-device-profile](proposal.md) · [规格](specs/vulkan-device-profile/spec.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A 为本次实施及整改会话，当前候选 A2。B 为维护者独立调度的同一审查会话，2026-12-12 完成 B1 首审及 B2 复核。 |
| 待审版本 | `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba`，无暂存。A2 已核对 `git diff HEAD` 与 `git status --short -uall`，范围与 B1 相同，身份见 [A2 清单](../../../../build/d18-t01/a2/handoff.json)。已跟踪改动为根、Platform、ThirdParty 的 CMake，RHI 与 ThirdParty 的 README，Docs/Build、开发总表、D18 分卷和本单。新增 `RHI/Vulkan.hpp`、`RHI/Vulkan/`、`Platform/VulkanLoader.*`、`ThirdParty/vulkan-headers/` 及当前 change 五份文件。 |
| A 建议的审查档位 | [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，当前映射 GPT-6.3 Astra，`max`。设备能力、实际创建链与分发入口跨原生边界，失败回滚还需对照真实临时设备和受控输入。布局可见阶段、Shader 反射、格式组合与生成指纹需联合核对。 |
| B 实际审查配置 | B1 首审与 B2 复核均由维护者调度。两轮的实际档位、模型与推理级别均待维护者确认。 |
| 审查覆盖 / 排除项 | 依照[架构 7.1](../../../../Docs/Architecture/RHI.md#rhi)、[7.7](../../../../Docs/Architecture/RHI.md#capabilities)、[7.8](../../../../Docs/Architecture/RHI.md#vulkan)及设计 1–5，核对来源与许可、构建隔离、GLFW 借用、创建与回滚、真实渲染需求、格式及限额。未验收 T02 产品 WSI、T03–T05 资源与命令、T06–T08 产品选择、画质与交付。 |
| 检查入口、结果与限制 | [A 实施记录与命令](tasks.md) · [A1 清单](../../../../build/d18-t01/handoff.json) · [B1 定向检查](../../../../build/d18-t01/b1/Probe.cpp) · [Debug](../../../../build/d18-t01/b1/B1-Debug.log) · [Release](../../../../build/d18-t01/b1/B1-Release.log)。[B1 原记录](#b1-evidence) · [A2 整改回执](#a2-evidence) · [B2 签收及复现入口](#b2-evidence)。 |

## 问题与整改

原始位置和问题保留 B1 补注后的行号。B2 复核记录对应 A2 候选。

### CR-001 [P1] 创建设备时遗漏透明混合与 TAA 双附件需要的 independentBlend

- **位置**　[Vulkan.hpp](../../../../RHI/Vulkan.hpp) 98–116 的 `Requirements` 与 `DeviceRequest`，[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) 288–377、422–459 的 `PlanDevice`、`CheckRequest`、`CreateProfileDevice`。
- **依据**　增量规格要求实际启用集合覆盖现有消费者，设计 3 要求按 Shader 和渲染状态确定附加位。[透明合成合同](../../../specs/static-forward-rendering/spec.md) 405、432–435 要求同时保留混合与逐像素标记。[VUID 00605](https://docs.vulkan.org/refpages/latest/refpages/source/VkPipelineColorBlendStateCreateInfo.html) 要求关闭独立混合时各附件的混合状态完全相同。
- **问题**　[BlendShader](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 1515–1525 在 TAA 下给排序 BLEND 选择标记程序。[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 1685–1691、1722–1726 对 HDR 附件开启预乘混合并仅写 RGB，第二个 R8_UINT 附件保留关闭混合的默认值。[固定上游](../../../../ThirdParty/nvrhi/src/vulkan/vulkan-graphics.cpp) 377–386 逐附件转换这些状态。B1 在两配置的 Intel、NVIDIA 实机均读到 `supported.independentBlend=1`，拦截并转发的真实创建请求均为 `0`。单独清掉支持位后计划仍通过。当前设备无法合法建立这条既有管线，单独查混合格式位或完成时间线提交都发现不了该缺口。
- **整改与验证要求**　完整渲染请求须检查、请求并留存 `independentBlend`，缺支持与漏请求分别拒绝。若保留受限请求，应明确该组合不可用。同步能力说明，在 Debug、Release 核对一份真实创建链和启用记录，分别移除物理位、请求位验证拒因。维持原有单队列及可选特性边界，无需提前实现 T04 管线。
- [x] A 已整改并自检
- A 修正与证据　窗口与纯设备共用完整渲染需求。`PlanDevice` 检查支持，`CheckRequest` 复核请求，`CreateProfileDevice` 写入核心功能并在成功后交付启用记录。两配置、两 GPU 的实际创建链均为 `1`，`supported/planned/enabled=1/1/1`。两类请求分别清位，得到 `supported.independentBlend` 与 `request.independentBlend`。每配置 13 个透明标记程序均为 float4 与 uint32 双输出，另查双附件布局。见 [A2 原生回执](#a2-evidence)。
- [x] B 已复核通过
- B 复核与证据　B2 通过。核对 `PlanDevice` 323–351、`CheckRequest` 391–394 和创建链 457–461。两配置在 Intel 与 NVIDIA 的实际创建调用均收到 `independentBlend=1`，支持、计划与启用记录一致。未启用窗口扩展时也成功创建了逻辑设备。两类需求分别清掉支持位和请求位，均在对应阶段拒绝。每配置复算 13 个双输出标记程序，核对透明混合与整数附件写入约束。字段说明准确。

### CR-002 [P1] 全部队列族都不支持 surface 时仍调用受限的窗口查询

- **位置**　[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) 98–145 的 `InspectSurface`，尤其是遍历 `window.presentation` 后直接调用 `capabilities` 的分支。
- **依据**　增量规格要求在本设备和具体 surface 上判定窗口能力。对非空 surface，[能力查询 06211](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceSurfaceCapabilitiesKHR.html)、[格式查询 06525](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceSurfaceFormatsKHR.html)和[呈现模式查询 06525](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceSurfacePresentModesKHR.html)均要求该设备已支持该 surface。
- **问题**　支持查询可以成功返回 `VK_FALSE`。代码只检查返回码，当所有族都不支持时仍进入三项查询，后续 `PlanDevice` 拒绝已太迟。B1 让两个族均返回成功且不支持，三个后续入口用计数桩接收，得到 `allFalse=2 laterCalls=3`，窗口最终误报缺 sRGB 组合。A1 分族对照在查询完成后修改快照，未经过这个分支。
- **整改与验证要求**　在首个需要支持前提的调用前识别没有任何可呈现族，记录明确窗口拒因并保留设备侧结果。两配置验证后续调用数为 0，设备侧计划仍可用。另保留有呈现族但图形与呈现分族、合法同族和原生查询失败三种既有结果。
- [x] A 已整改并自检
- A 修正与证据　`InspectSurface` 在支持查询完成后检查是否存在呈现族。重链 B1 两配置均为 `allFalse=2 laterCalls=0 window=surface.noPresentFamily deviceOnly=pass`。另经入口注入 `VK_ERROR_SURFACE_LOST_KHR`，保留 `vkGetPhysicalDeviceSurfaceSupportKHR` 原因与纯设备计划。分族仍报 `queue.graphicsComputePresent`，同族合法对照与实机均通过。见 [A2 重放](#a2-evidence)。
- [x] B 已复核通过
- B 复核与证据　B2 通过。`InspectSurface` 124–139 在支持查询后、能力查询前判断是否有呈现族。原探针实测 `allFalse=2 laterCalls=0 window=surface.noPresentFamily deviceOnly=pass`。支持查询失败保留 `VK_ERROR_SURFACE_LOST_KHR`，分族请求仍拒绝，同族选择成功。窗口局部失败及同族判定的注释与实现一致。

### CR-003 [P2] 图像预检把格式过滤位用于不允许过滤的操作

- **位置**　[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 70–116、179–215 的 `ValidUse`、`RequiredFeatures` 与 `InspectImage`。
- **依据**　增量规格要求按操作、维度和样本集合判定。深度源 blit 仅允许最近邻，见 [VUID 00232](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBlitImage.html)。[固定 SPIR-V 校验器](../../../../ThirdParty/spirv-tools/source/val/validate_image.cpp) 1610–1616 拒绝对多样本图像执行普通采样指令。
- **问题**　D32 带双向传输和 sampled 用途时允许 `filteredBlit=true`。4× `Texture2DMS` 的 RGBA16_FLOAT 带 sampled 用途时允许 `linear=true`。两配置、两块实机的 64×64 请求均返回成功。格式有线性过滤位、存储支持这些样本数，仍不能据此执行上述操作。B 只做了能力查询。
- **整改与验证要求**　在描述检查中分别拒绝深度线性 blit 和多样本线性采样。两配置保留合法对照，包括单样本 RGBA16_FLOAT 过滤 blit、普通 D32 读和受支持的 MS 逐样本读取。不要一并禁用这些格式或维度。
- [x] A 已整改并自检
- A 修正与证据　`ValidUse` 在格式查询前拒绝深度线性 blit 和多样本线性采样。两配置、两 GPU 均返回 `image.description`。单样本 RGBA16_FLOAT 过滤 blit、D32 深度读取及 4× MS 指定样本读取条件均通过。只查能力，未录制命令。见 [A2 重放](#a2-evidence)。
- [x] B 已复核通过
- B 复核与证据　B2 通过。`ValidUse` 82、91 在访问驱动前拒绝两项非法请求。两配置、两块 GPU 均返回 `image.description`，RGBA16_FLOAT 单样本线性 blit、普通 D32 读和 4× MS 逐样本读取条件仍通过。另核对 `Transfer::Multisample` 同时覆盖 MS 数组，字段说明已区分过滤和逐样本读取。

### CR-004 [P2] 准入验证混用了角色最低需求和附加检查，漏掉实际深度层级请求

- **位置**　[设计 4–5](design.md) 指定的开发验证消费者 [native.cpp](../../../../build/d18-t01/check/native.cpp) 22–25、147、174–202、291，[包核对](../../../../build/d18-t01/packages.py) 32、41 和 [A1 设备与消费记录](tasks.md)。
- **依据**　增量规格要求按实际用途、mip 和活动资源记录每个角色的适用范围。设计要求只在消费者需要时要求过滤，单独报告计算与可选能力。该角色表由开发验证消费者提供，正式 RHI 只接收具体请求。
- **问题**　A1 在任一附加请求失败时立即退出，尚未给出该候选的基础提交结果。现有两台设备通过了这些额外条件，但该判定既可能排除够用的设备，也可能遗漏真实需求。

| 实际消费 | A1 与消费条件的差异 |
|---|---|
| [深度层级](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) 174–208 使用 R32_FLOAT 的 `highestMip + 1` 级，[缩减](../../../../Shaders/Passes/ScreenSpace/DepthReduce.frag)按 texel 读取 | 同格式附件只请求 1 mip 并要求线性过滤。10 mip 的 RGBA16_FLOAT 背景不能替代该请求。 |
| [景深](../../../../Engine/Renderer/Paths/Forward.cpp) 1713–1724 及[分层读取](../../../../Shaders/PostProcess/DepthOfFieldLayers.frag)对 RG32_FLOAT 使用 ShaderLoad | 验证循环强制线性过滤。可选的 2D 和数组 storage、R32_UINT 原子对照也都经过同一个遇错退出入口。 |
| [阴影预算](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp) 30–34 和[选档](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp) 54–67、453 同时限制字节数、边长和层数 | 1024² × 16 层 D32 占 64 MiB，超过每 View 32 MiB。该尺寸可作额外容量观察，1024² 时实际最多 8 层。 |
| 本次两配置 381 对包的片元存储与输出合计峰值为 8，见[设备限额定义](https://docs.vulkan.org/refpages/latest/refpages/source/VkPhysicalDeviceLimits.html) | 分别断言包峰值 ≤ 10 和设备上限 ≥ 10，能证明两台已测设备有余量，却无法识别上限恰为 8 的合格组合。 |

- **整改与验证要求**　将必需角色与额外压力、可选操作分开记录。按真实层级和过滤用途重查 R32_FLOAT，核对预算内阴影组合，以同配置活动峰值对照设备上限。至少用一个缺额外过滤位或可选用途的对照，证明保留基础结果、仅标出受限角色。复用仍匹配的原生结果，在 change 记录实际请求、拒因和范围即可，无需向 RHI 添加业务角色表。
- [x] A 已整改并自检
- A 修正与证据　修订[开发消费者](../../../../build/d18-t01/a2/native.cpp)与[包核对](../../../../build/d18-t01/a2/packages.py)。先记录真实提交，分列角色、可选项与预算外观察。R32_FLOAT 查 1–5 和 10 级，RG32_FLOAT 按 texel 读取。D32 1024² 按 8 层核对。两配置以实测峰值 8 对照设备，模拟上限 8 通过、7 拒绝。屏蔽过滤与原子位后必需图像 29/29 仍通过，只有两项额外过滤及两项原子受限。见 [A2 明细](tasks.md#a2-recheck)。
- [x] B 已复核通过
- B 复核与证据　B2 通过。复算两配置同批包，片元峰值 8，模拟上限 8 通过、7 拒绝。核对 R32_FLOAT 的 1–5、10 级及 RG32_FLOAT 逐 texel 读取，D32 数组按 256²×16、512²×16、1024²×8 核对。屏蔽过滤与原子位后 29 项必需查询均通过，只有两项附加过滤和两项原子请求受限。64 MiB 压力观察独立。接触阴影的 R8_UNORM 组合由 B 另行实测，见[签收记录](#b2-evidence)。

优先级用于排序：P0 紧急阻断，P1 高风险，P2 一般缺陷/规范问题，P3 局部可读性问题。所有正式问题均须关闭或由 B 有依据地撤回；非阻塞建议单独注明。撤回保留理由，不勾选为已修复。

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Vulkan.hpp](../../../../RHI/Vulkan.hpp) | 全局入口、单设备快照、请求与创建结果 | 补齐借用期限、窗口局部失败、诊断数值、请求身份及设备单次释放责任 | 区分物理支持、创建启用和按角色查询，补充尺寸、样本与绑定单位 | B2 已核对独立混合与过滤字段，无缺口 |
| [Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) | 解析分发、窗口探查、计划与创建 | 补齐枚举不完整、窗口首因、创建后缺入口的回滚说明 | 拆开查询链、按族关联、最小创建链、实例级销毁入口 | B2 已核对无呈现族的提前返回和创建链，无缺口 |
| [Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) | 格式映射、图像和接口限额 | 保留上游 MIT 原文，说明区间、偏移、样本交集和失败读数 | 区分图像与顶点能力、描述符数组与槽号、集合与阶段计数、工作组上限 | B2 已核对非法过滤在描述阶段拒绝，无缺口 |
| [VulkanLoader.hpp](../../../../Platform/VulkanLoader.hpp) 与 [实现](../../../../Platform/VulkanLoader.cpp) | GLFW 主线程借入原生入口 | 补齐名称数组有效期、失败返回及终止责任 | 先验加载环境，再取窗口扩展 | 当前无缺口 |
| [根](../../../../CMakeLists.txt)、[ThirdParty](../../../../ThirdParty/CMakeLists.txt)、[Platform](../../../../Platform/CMakeLists.txt)、[Vulkan](../../../../RHI/Vulkan/CMakeLists.txt) 的 CMake | 完整通读目标与依赖方向 | 根与 ThirdParty 已说明隔离及固定头，保留原注释 | 补充后端公开编译依赖及 Platform 私有 GLFW 宏的原因 | 当前无缺口 |

<a id="a2-evidence"></a>
## A2 整改交接

- 2026-12-12，保留 B1 的注释及原始发现。行为改动限于 [Vulkan.hpp](../../../../RHI/Vulkan.hpp)、[Profile.cpp](../../../../RHI/Vulkan/Profile.cpp) 和 [Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp)。同步 RHI 说明与当前 change。CR-004 的角色核对保留在开发目录。建议沿用 X 档，实际首审与复核配置由维护者确认。
- [A2 清单](../../../../build/d18-t01/a2/handoff.json) SHA-256 `d65ff68f0e766492d3491e2472dde5b1c00f25aaf0cd627061a821b20f1abc9d`。在根目录运行 `python build/d18-t01/a2/verify.py` 核对。原 A1 与 B1 材料保留。复验命令、输入范围、角色表和复用限制见[任务记录](tasks.md#a2-recheck)。
- [B1 探针重链 Debug](../../../../build/d18-t01/a2/B1-on-A2-Debug.log) · [Release](../../../../build/d18-t01/a2/B1-on-A2-Release.log) · [A2 原生 Debug](../../../../build/d18-t01/a2/native-Debug.log) · [Release](../../../../build/d18-t01/a2/native-Release.log) · [包与活动峰值](../../../../build/d18-t01/a2/packages.log)。A2 每配置两台设备实测时间线 0→1、一次创建后回滚、36 项受控拒绝。B1 的结论及注释覆盖表保留为首审记录。四项关闭与注释验收均待 B 独立复核。

<a id="b1-evidence"></a>
## B1 首审记录

- **B 验收版本与结论**　A1 首审未通过。2 项 P1、2 项 P2，关闭 0/4。当前实现的职责、调用约束、主要流程及失败状态已补注。整改后的代码与注释均待 B 复核。
- **B 实跑**　改注前在根目录依次用 Python 执行 `build/d18-t01/` 的 `verify.py`、`source.py`、`packages.py`。清单 SHA-256 为 `cbe133b60a4d3fd0c0d625d539263d67b23babdf8ecfd517fb772007b371fe94`，25 项变更输入与 78 项产物及检查材料匹配。20 份 NVRHI 摘要、14 头与 3 份许可、两配置各 381 包及 ABI、指纹均与 A1 记录一致。另核对 Release 标记程序的两个输出及 762 个阶段模块的 Shader 能力声明。
- **B 定向验证**　注释前用 MSVC 19.44 分别链接 A1 `clean/lib/<配置>` 的 PhysaraPlatform、PhysaraRHIVulkan、PhysaraRHI 和 glfw，编译并运行 B1 探针。两配置均使用隐藏 Win32 窗口，Intel 101.6129、NVIDIA 621.01 均实际创建设备并释放。相同 Intel 候选重复枚举不重复计数。CR-001 的缺支持位及 CR-002 的拒绝路径为受控对照，后者没有向驱动发送无效查询。CR-003 只查资源条件，未执行非法命令。
- **复现入口**　在仓库根运行 `build/d18-t01/b1/B1-Debug.exe` 或 `B1-Release.exe` 观察 A1 回执。退出 0 仅表示检查运行完成。复核整改时须换用新候选的库重新链接 [Probe.cpp](../../../../build/d18-t01/b1/Probe.cpp)，不要覆盖 B1。编译使用 C++20、`/MDd` 或 `/MD`、`VK_NO_PROTOTYPES`、`GLFW_INCLUDE_NONE`，包含 Platform、RHI 和两份第三方 include 根，另链接 user32、gdi32、shell32。核对各行请求值与调用数。
- **匹配复用**　[A1 Debug](../../../../build/d18-t01/probe-Debug.txt) 与 [Release](../../../../build/d18-t01/probe-Release.txt) 每配置 26 个受控拒绝，两原生设备各完成一次时间线 0→1，缺 barrier 入口时回滚一次。复用构建隔离、GL 隐藏三轮及成功交换证据，Debug 去环境场景票据 73，Release 原场景票据 226。Debug 原场景烘焙超时，Release 首次缺输入后补齐。B 未重跑完整构建、GL 或时间线。非 coherent 可见性和呈现退休仍未覆盖。
- **注释检查与下轮输入**　逐文件对照 A1，5 份 C++ 和 2 份 CMake 只改注释，非注释内容、宏续行和指令无变化。参与 Shader 指纹的根与 ThirdParty CMake 字节未变。原清单仅对应改注前的 A1，78 项配套材料保持原样。请 A 保留原件并为整改候选登记新输入。

<a id="b2-evidence"></a>
## 本轮验收与留存

- **签收版本**　2026-12-12，B2 签收 `v2.0@c483ecae51cf0035aa12658155b522dbfbe25aba` 上的未暂存 A2。核对 [A2 清单](../../../../build/d18-t01/a2/handoff.json) 的 SHA-256 与交接值 `d65ff68f0e766492d3491e2472dde5b1c00f25aaf0cd627061a821b20f1abc9d` 一致。35 项输入、45 项检查材料及保留的 78 项 A1 材料均匹配。问题单和 change 任务记录另行核对。
- **代码正确性**　CR-001 至 CR-004 已复核通过，关闭 4/4。本轮未发现新的阻塞问题。签收范围为 T01 的设备准入、创建和最小提交条件。
- **注释可读性**　通过。逐文件对照 B1 快照，行为改动限于 Vulkan.hpp、Profile.cpp、Capabilities.cpp。复读新增说明及其上下文，保留 B1 的职责、寿命与失败说明和 A2 的补注。两个加载文件与四份 CMake 保持 B1 版本。B2 未修改正式代码和构建输入。
- **独立重放**　在仓库根依次运行 [replay.ps1](../../../../build/d18-t01/b2/replay.ps1) 和 [roles.ps1](../../../../build/d18-t01/b2/roles.ps1)。用 MSVC 19.44 从工作区直接编译 Profile、Capabilities 和 VulkanLoader，链接 A2 同配置的 PhysaraRHI 与 glfw。原 B1 反例和 A2 消费者均重新编译，使用核实过的生成布局和[重算的包数据](../../../../build/d18-t01/b2/packages.log)。两配置的探针、原生消费者输出按行与 A2 一致。
- **原生结果**　Intel 101.6129、NVIDIA 621.01 各在 Debug、Release 完成单队列时间线 0→1，重复 Intel UUID 只计一次。每配置 36 项受控拒绝，缺 barrier 入口回滚一次。Debug 原生消费者启用 Khronos 验证层，日志未见 VUID 或验证错误。[反例 Debug](../../../../build/d18-t01/b2/Debug/Probe.log) · [Release](../../../../build/d18-t01/b2/Release/Probe.log) · [原生 Debug](../../../../build/d18-t01/b2/Debug/native.log) · [Release](../../../../build/d18-t01/b2/Release/native.log)
- **角色对照**　A2 的 `ao/contact` 行实测 R16_FLOAT，对应 [AO](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) 293。[接触阴影](../../../../Engine/Renderer/Paths/ScreenInputs.cpp) 476 使用 R8_UNORM。B2 [补充检查](../../../../build/d18-t01/b2/Roles.cpp)单独查询其 641×359 单级颜色附件与采样组合，另查[拾取图标](../../../../Engine/Renderer/Materials/StaticGpu.cpp)的 R32_UINT 实例属性。两设备均通过，纯设备创建也确认无交换链扩展且独立混合已开启。[Debug](../../../../build/d18-t01/b2/Debug/Roles.log) · [Release](../../../../build/d18-t01/b2/Release/Roles.log)
- **复用与限制**　沿用已匹配的来源、依赖隔离和 A1 的 GL 回执，B2 未重建完整产品、未重跑 GL。Debug 原场景烘焙超时仍保留。图像与顶点只验证能力条件，未验收 Vulkan 绘制、像素、非 coherent 可见性或交换链退休。A 的最终 verify、主规格同步和归档尚未执行。
- A 最终验证结果由 A 记入 change 的 tasks，保留 B 签收时的问题单原件。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在对应 T 记录完成状态并引用该 change。
- 闭环验收、最终 verify、结论留存且归档成功后恢复空模板。未完成时保留本轮记录。
