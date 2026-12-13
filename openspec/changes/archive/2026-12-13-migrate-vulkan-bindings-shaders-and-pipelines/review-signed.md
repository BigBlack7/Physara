# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | **B3 复核签收通过**。2026-12-13，CR-001 至 CR-006 全部关闭，待 A 最终验证、同步与归档 |
| 模式 / 关联范围 | [D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline](../../../../Docs/Developments/D18-Vulkan.md#d18-t04) · [migrate-vulkan-bindings-shaders-and-pipelines](proposal.md) · 普通 change 整改复核与注释 |
| Agent-A / Agent-B 会话 | A 为 D18-T04 实施会话，B 为维护者调度的独立首审与复核会话。B 已完成本轮复核，交维护者调度 A 收尾 |
| 待审版本 | `v2.0` 基准 `aa15efb9cc9b473ee06e348d37fe8da1220bd81d`，无暂存。核对 [A3 清单](../../../../build/d18-t04/a3/handoff.json)，SHA-256 `b2f72434918bf115386aea97ef9802c3af18d811a8f3c81f5d85e94f417ff10d`。含未暂存和未跟踪的实际源码及构建输入，changedFromB2 标明相对 B2 补注版的变化。计划、问题单及任务另查实时差异 |
| A 建议的审查档位 | [X 档，GPT-6.3 Astra / max](../../../../Docs/Developments/AgentModels.md#model-mapping)。本轮重点是 Vulkan 入口声明和 GL 活动接口在共享反射中的分界，复查静态顶点属性、片元位置上限、实际附件需求、原生创建次数及相关注释 |
| B 实际审查配置 | B1 首审、B2 和 B3 复核的实际档位、模型及推理级别均待维护者确认。 |
| 审查覆盖 / 排除项 | [增量规格](specs/vulkan-shader-pipelines/spec.md)、[设计](design.md)、[来源](../../../../RHI/README.md#vulkan-pipelines)。覆盖全部第一方改动、直接消费者和必要验证。关注按需 depthClamp、仅斜率偏移、普通与动态 UBO、按 G0/G3/G2/G1 绑定。T05 命令与在途退休、T06 整帧、T07/T08 对照与交付留后续 |
| 检查入口、结果与限制 | 已在补注前核对 A3 清单。签收输入及独立重放见 [B3 证据](#b3-evidence)，补注后使用 `python -B build/d18-t04/b3/Verify.py`。见 [A3 自检与重放](tasks.md#a3-evidence)、[Debug](../../../../build/d18-t04/a3/trial-Edges-Debug.log) 与 [Release](../../../../build/d18-t04/a3/trial-Edges-Release.log) 的原生创建计数。两卡真实上限为 8，4 为受控对照。GL 实测限 Intel 隐藏上下文。保留 [B2 复核与反例](#b2-evidence)、[A2 自检](tasks.md#a2-evidence) 及 [B1 记录](#b1-evidence) |

## 问题与整改

CR-001 至 CR-005 的原问题及行号保留 [B1 现场](#b1-evidence)，B2 已逐项复核。CR-006 原行号对应 B2 补注后版本，[B3](#b3-evidence) 已复核通过。

### CR-001 [P1] 负高度视口下普通模型的正面被剔除

- **位置**　[Graphics.cpp](../../../../RHI/Vulkan/Graphics.cpp) `Raster` 第 136 行。[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 第 1675–1677 行是直接消费者。[A1 Native.cpp](../../../../build/d18-t04/Native.cpp) 第 235 行只检查枚举值。
- **依据**　[目标空间约定](../../../../Docs/Architecture.md#conventions)、设计 §5 和增量规格的绕序场景。Vulkan 按[视口变换](https://docs.vulkan.org/refpages/latest/refpages/source/VkViewport.html)后的[帧缓冲面积符号](https://docs.vulkan.org/spec/latest/chapters/primsrast.html#primsrast-polygons)判定正面。
- **问题**　未镜像的 glTF 正面在 NDC 中为逆时针，渲染器按左上目标空间传 `frontCounterClockwise=false`。`Raster` 直接选 `VK_FRONT_FACE_CLOCKWISE`。B 用 A1 管线绘制裁剪空间顶点 `(-0.8,-0.8)`、`(0.8,-0.8)`、`(0,0.8)`，固定 `w=1`、视口 `(0,32,32,-32)`、关闭深度测试。两卡的遮挡查询均得到 `Back/false=0`、`Back/true=1`、`None=1`，数字表示是否存在通过样本。正常单面几何丢失，双面材质的正反面判断也会颠倒。
- **整改与验证要求**　在 Vulkan 光栅状态映射处落实公共目标空间绕序，保留负高度视口和上层镜像处理。同步纠正 A1 的枚举预期。用原三角形和反序三角形验证 `Back/false` 仅保留前者、`Back/true` 仅保留后者，关闭剔除时两者均可见。确认两个绕序的缓存键仍分开。
- [x] A 已整改并自检
- **A 修正与证据**　已在 [Raster](../../../../RHI/Vulkan/Graphics.cpp) 反向映射公共绕序，负高度视口和上层镜像位不变。[A2 Probe](../../../../build/d18-t04/a2/Probe.cpp) 在两卡两配置的直接与包装入口实测原序 1/0/1、反序 0/1/1，顺序为 Back/false、Back/true、None。[A2 Native](../../../../build/d18-t04/a2/Native.cpp) 核对两种枚举与独立管线身份。
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。核对 `Raster` 仅在 Vulkan 映射处换向，绕序仍进入复用键。两卡、两配置的直接及包装路径实测正序 1/0/1、反序 0/1/1，两个剔面管线身份不同。已核对负高度视口及镜像位说明。[重放记录](#b2-evidence)

### CR-002 [P1] 仅供采样的 D32 被指定为无法转换到的附件布局

- **位置**　[Bindings.cpp](../../../../RHI/Vulkan/Bindings.cpp) `ResolveImage` 第 137–160 行，[Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) `DescribeImage` 第 182–196 行。
- **依据**　增量规格要求集合保留实际用途和访问布局。[资源与视图合同](../../../specs/vulkan-device-resources/spec.md)与 [VUID-VkImageMemoryBarrier2-oldLayout-01210](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageMemoryBarrier2.html#VUID-VkImageMemoryBarrier2-oldLayout-01210) 要求该深度只读布局具备深度附件用途。
- **问题**　只按格式选择 `DEPTH_STENCIL_READ_ONLY_OPTIMAL`。B 实测 `D32`、`isShaderResource=true`、`isRenderTarget=false` 的图像 `usage=7`，没有 `DEPTH_STENCIL_ATTACHMENT_BIT`。该集合创建成功，保存的布局却与 `usage=39` 的深度附件相同。写描述符时不会转换图像，后续即使照此记录发出 barrier 也无法合法进入所需布局。A1 只测了带附件用途的深度数组。
- **整改与验证要求**　依据实际图像用途选择合法的采样布局。单纯采样可用 `SHADER_READ_ONLY_OPTIMAL`，兼作只读深度附件时保留联合使用所需的布局。不要给原图补未请求的权限。核对两个输入的视图、原生写入和集合记录一致，保持非零数组层选择，不在准备阶段发 barrier。
- [x] A 已整改并自检
- **A 修正与证据**　[ResolveImage](../../../../RHI/Vulkan/Bindings.cpp) 按原图实际深度附件用途选择布局。Probe 核对 D32 数组第 1 层视图与原生写入、集合记录。usage=7 使用 SHADER_READ_ONLY_OPTIMAL，usage=39 使用 DEPTH_STENCIL_READ_ONLY_OPTIMAL。未增加创建权限或发出转换。
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。`ResolveImage` 按原图用途选择布局。两卡两配置均验证 usage=7 与 39 的第 1 层 D32 数组视图，深度分量、层范围、原生写入与 `BoundItem` 相符。保留准备阶段不执行转换的说明。[重放记录](#b2-evidence)

### CR-003 [P1] 计算管线遗漏工作组共享内存上限

- **位置**　[Reflection.cpp](../../../../RHI/Spirv/Reflection.cpp) 的 `CheckProfile` 和构造函数，[Compute.cpp](../../../../RHI/Vulkan/Compute.cpp) 第 43–62 行，[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) `CheckDispatch`。
- **依据**　增量规格要求按实际设备限制准备计算管线。工作组共享存储有独立的字节上限，见 [VUID-RuntimeSpirv-Workgroup-06530](https://docs.vulkan.org/refpages/latest/refpages/source/RuntimeSpirv.html#VUID-RuntimeSpirv-Workgroup-06530)。
- **问题**　仅检查各轴和总调用数。[memory.comp](../../../../build/d18-t04/b1/memory.comp) 的 `local_size_x=8`，实际使用 `shared uint data[32768]`，需 131072 字节。模块通过 Vulkan 1.1 指令验证。Intel 限额 32768、NVIDIA 限额 49152，两条设备入口均返回 Shader，并尝试调用 `vkCreateComputePipelines`。B 在分发入口截停了该请求。
- **整改与验证要求**　在原生计算管线创建前按设备核对 `Workgroup` 变量总字节数及所需填充，避免尺寸运算溢出。不能准确计算的形状须明确拒绝。验证合格的小数组仍可准备、超限样例不调用原生 PSO 创建，诊断含阶段、需求及上限。保留现有工作组乘积反例和正式 Storage 包正例。
- [x] A 已整改并自检
- **A 修正与证据**　[共用反射](../../../../RHI/Spirv/Reflection.cpp) 在 Vulkan 计算路径累计模块共享变量的 std430 保守字节上界，[计算工厂](../../../../RHI/Vulkan/Compute.cpp) 在准备前查实际限额。32 字节正例成功，131072 字节和含 vec3 步长的 49168 字节反例在两卡均未进入原生创建。诊断含 stage=32、需求及 32768 或 49152 的实测限额。正式 Storage 与超工作组乘积对照仍通过。
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。核对整个模块计量、对齐与乘加溢出拒绝，预算在复用和原生创建前检查。32 字节正例成功，131072、49168 字节均在原生 PSO 前拒绝。另用 512 条含 vec3、uint、mat3 的记录验证 32768 字节可通过 Intel 的等值上限。已补充步长与保守上界说明。[独立探针](#b2-evidence)

### CR-004 [P1] 片元入口声明的未读取输入绕过跨阶段匹配

- **位置**　[Reflection.cpp](../../../../RHI/Spirv/Reflection.cpp) 第 290–292、338–339 行，[Pipeline.cpp](../../../../RHI/Vulkan/Pipeline.cpp) `Plan` 和 `CheckGraphicsShaderBindings`。
- **依据**　增量规格要求拒绝不兼容阶段组合。[Vulkan 阶段接口匹配规则](https://docs.vulkan.org/spec/latest/chapters/interfaces.html#interfaces-iointerfaces-matching)按 `OpEntryPoint` 所列用户 IO 确定接口，片元用户输入必须有匹配的前级输出。描述符的静态使用规则另行适用。
- **问题**　共用反射用 `get_active_interface_variables()` 的结果过滤阶段 IO。将只写 `gl_Position` 的 [ccw.vert](../../../../build/d18-t04/b1/ccw.vert) 与 [unused.frag](../../../../build/d18-t04/b1/unused.frag) 组合，片元入口仍列出 `location=3` 的 `vec2 missing`，函数体没有读取它。反汇编确认该变量在 `OpEntryPoint` 内。两阶段单独合法，组合时预检却返回通过，图形工厂也走到了被 B 截停的原生创建入口。
- **整改与验证要求**　区分 Vulkan 的入口 IO 与按使用情况筛选的资源。让预检和工厂共同核对所选入口的跨阶段接口并报告阶段及位置。该组合应在原生创建前失败，匹配的输入、无用户输入的全屏程序和合法未用资源仍通过。若调整共用反射，同步回归 GL 的活动接口和采样对。
- [x] A 已整改并自检
- **A 修正与证据**　[反射](../../../../RHI/Spirv/Reflection.cpp) 区分 Vulkan 的入口跨阶段 IO 和活动资源。[预检与工厂](../../../../RHI/Vulkan/Pipeline.cpp) 均报告 vertex/fragment IO mismatch location=3，原生创建尝试为 0。匹配声明、未活动描述符、全屏包及 Intel GL 实际链接和两组采样配对均通过。
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。复核本项的 VS 输出与 FS 输入匹配，未读取的片元输入缺少前级输出时，预检和工厂均定位到 location=3，原生调用为零。匹配声明、未用描述符和全屏程序通过，Intel GL 活动接口和双采样对均链接成功。顶点输入与片元输出的独立约束另列 CR-006。[重放记录](#b2-evidence)

### CR-005 [P2] 布局冲突诊断丢失位置并将重复 push 报成容量问题

- **位置**　[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) `CountSet`、`CheckLayout` 第 400、487、497 行，[Pipeline.cpp](../../../../RHI/Vulkan/Pipeline.cpp) `CheckResources`，[Preparation.hpp](../../../../RHI/Vulkan/Preparation.hpp) `RejectBinding`、`Prepare`。
- **依据**　增量规格要求畸形映射报告冲突位置，接口冲突给出阶段和位置，失败保留首个可定位原因。设计 §7 要求保留已知的操作、输入和限制信息。
- **问题**　[B1 的 Release 重放](../../../../build/d18-t04/b1/native-Release.log) 第 238–256 行显示，两个布局各声明 16 字节 push 却只报 `layout.push stage=32 required=16 available=128`。混合模式与重复显式 set 都只报 `layout.setOrVisibility`，重复 t0 只报 `layout.duplicateBinding`，片元采样器可见性错误只有 set 与 binding。调用方无法区分声明重复、位置冲突和真实超限。
- **整改与验证要求**　在发现冲突时保留实际原因和可用坐标。重复 push 要指出两个声明位置，模式或 set 冲突要指出布局下标或 set，重复 binding 和阶段不匹配要能定位至相应槽和阶段。用 A1 已有非法输入检查首条诊断内容及无原生创建，单独保留真实超限的需求值与设备值。
- [x] A 已整改并自检
- **A 修正与证据**　[布局检查](../../../../RHI/Vulkan/Capabilities.cpp) 和 [Validation](../../../../RHI/Validation/ValidationDevice.cpp) 在首错保留重复声明、模式和位置，预检与原生工厂共用格式化。Native 对七种非法请求核对首条消息和原生计数。重复 push 标出布局 0 的槽 2 与布局 1 的槽 3，真实超限列 132/128，片元可见性冲突列 set=0、binding=128、stage=16。
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。核对 `CheckLayout`、Validation 的首错顺序及公共诊断字段。七组拒绝各产生一条消息，均无新增 PSO 创建。两处 push 的布局下标和槽号齐全，真实超限显示 132/128，片元可见性显示 stage=16、set=0、binding=128。已补充声明坐标与数值依据的说明。[重放记录](#b2-evidence)

### CR-006 [P1] Vulkan 顶点输入和片元输出仍会漏检入口声明

- **位置**　[Reflection.cpp](../../../../RHI/Spirv/Reflection.cpp) 第 449–450 行，[Graphics.cpp](../../../../RHI/Vulkan/Graphics.cpp) 的 `VertexInput`、`Targets` 和 [Pipeline.cpp](../../../../RHI/Vulkan/Pipeline.cpp) 的 `CheckGraphicsShaderBindings`。CR-004 已修正 VS 输出到 FS 输入的匹配。本项涉及顶点属性和片元输出位置上限。
- **依据**　[增量规格](specs/vulkan-shader-pipelines/spec.md)要求在原生操作前核对顶点输入、片元输出及设备限制。当前 [设备请求](../../../../RHI/Vulkan/Profile.cpp) 未启用放宽顶点属性要求的功能，图形管线使用静态顶点输入。Vulkan 要求入口声明的用户输入有[对应位置](https://docs.vulkan.org/refpages/latest/refpages/source/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-Input-07904)和[相符的数值类型](https://docs.vulkan.org/refpages/latest/refpages/source/VkGraphicsPipelineCreateInfo.html#VUID-VkGraphicsPipelineCreateInfo-Input-08733)。[Vulkan 着色器接口表 1](https://docs.vulkan.org/spec/latest/chapters/interfaces.html)给出片元入口声明的输出位置上限。
- **问题**　A2 对 VS 输入和 FS 输出仍使用 `active` 集合。反射器会滤掉未读取的输入和没有写入的输出，后续检查因此看不到这些位置。[B2 探针](../../../../build/d18-t04/b2/Probe.cpp) 在两卡、两配置及两种设备入口都复现了下列情况。
  - [unused.vert](../../../../build/d18-t04/b2/unused.vert.spvasm) 在 `OpEntryPoint` 列出 location 0 的 `vec2`，函数体不读取它。反射返回零个输入。空布局和 `RG32_UINT` 错型布局各尝试一次 `vkCreateGraphicsPipelines`，均在分发入口被 B 截停。匹配的 `RG32_FLOAT` 由真实驱动创建成功。
  - [unused.frag](../../../../build/d18-t04/b2/unused.frag.spvasm) 写位置 0，另声明未写入的位置 4。两卡的 `maxFragmentOutputAttachments` 实测均为 8。只将能力副本中的上限调为 4 后，输出位置 4 已越界，反射仍只返回一个输出，预检通过，工厂也尝试原生创建。这是受控限额对照。
- **整改与验证要求**　Vulkan 按所选入口的声明核对顶点属性位置、数值类别和片元输出位置上限。区分声明占用与实际写入，保留合法未用描述符、内建输入全屏程序和 GL 活动接口行为。缺失或错型的顶点属性须在原生创建前拒绝并定位到位置 0。输出位置 4 在上限为 4 时须被拒绝，诊断能定位阶段、位置和上限。保留合法匹配与限内未用声明对照。使用新库重新链接探针，检查非法输入的 `attempts=0`，仅看退出码无法判定修复。
- [x] A 已整改并自检
- **A 修正与证据**　2026-12-13，A3 保留 B2 补注，更新所涉及的接口说明。[共享反射](../../../../RHI/Spirv/Reflection.cpp)按 Vulkan 入口声明提取顶点属性，单独保存片元最高声明位置。预检和工厂共用 [Stage](../../../../RHI/Vulkan/Shader.cpp) 的位置检查。[VertexInput](../../../../RHI/Vulkan/Graphics.cpp) 区分属性缺失和数值错型。活动片元输出仍只要求实际使用的附件。
  - [A3 探针](../../../../build/d18-t04/a3/Edges.cpp) 重新链接新库，复用 B2 原始字节。在两配置、两卡、直接与 Validation 入口上，空布局和 RG32_UINT 均报告顶点位置 0。上限副本调为 4 后，预检和工厂同报片元位置 4 及上限。三种反例共 24 次均为 `attempts=0`，未触发拦截。RG32_FLOAT 和真实上限 8 的单附件对照共 16 次均原生创建成功。
  - [A3 回执及复测命令](tasks.md#a3-evidence)覆盖前五项回归、内建输入、未用描述符、GL 活动 IO 和实际程序链接。未重跑完整编辑器，待 B 独立复核。
- [x] B 已复核通过
- **B 复核与证据**　B3 通过。Vulkan 保留入口声明的顶点输入，`VertexInput` 在查缓存前分别拒绝位置 0 缺失和数值错型，`RG32_FLOAT` 匹配成功。片元最高声明位置在筛选活动输出前保存。预检与工厂共用 `Stage`，上限为 4 时均报告片元位置 4 越界，实机上限 8 时只需位置 0 的一个附件。已核对 GL 仍使用活动接口，并补充声明位置和附件需求的说明。[双卡重放与边界](#b3-evidence)

## B 的注释覆盖

已通读本轮变更的完整第一方 C++、CMake 文件，并同步检查接口声明和消费者。已保留上游许可、原注释及边界清楚的既有说明。简单访问器、原生借用和拒绝入口按组说明。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| 根 CMake，OpenGL、Spirv、Vulkan 三个模块 CMake | 保留根目标顺序，补共享反射和后端私有依赖 | 通用 RHI 独立，工具头不向上层传递 | 区分 GL 转译、Vulkan 指令验证和共用解析 | 无。根文件参与包指纹，B 未改动 |
| Spirv/Reflection.hpp、.cpp，Vulkan/Shader.hpp、.cpp | 模块字节、反射、展开后的流与属性 | 借用期限、异常出口、启用项与物理支持 | 块/记录签名、图像与描述符数组、采样对、原始位置 | 无。B3 已补核入口声明、最高输出编号与活动子集，保留 B2 的共享存储说明 |
| OpenGL/Shader.hpp、.cpp，Pipeline.cpp，CommandListGraphics.cpp | 原生标量转换、GLSL 编译链接与状态接受 | 保留诊断、context、引用和失败恢复说明 | 顶点、片元和实际 SRV 数值类别在 GL 消费处转换 | 无。B3 再次验证 GL 活动接口和采样对实际链接 |
| Validation/ValidationDevice.cpp、ValidationBackend.hpp | 公共预检、逻辑位置、实际设备委托 | 同步修正头中 Vulkan 视图与顺序布局说明 | 先判原始范围，保留单层数组语义，完整元素匹配后委托 | B2 已核对先查布局模式与 push 唯一性、再按阶段汇总的顺序 |
| Vulkan.hpp，Vulkan 下 Profile、Device.hpp/.cpp、Capabilities、Unsupported、Preparation | 设备准入、分发、分类额度与拒绝路径 | 可选 depthClamp、串行准备、普通失败与 Fatal | 阶段及全局额度、push 与动态 UBO、局部候选回收 | B2 已补核逻辑位置、首次声明、错误上下文及共享内存检查边界 |
| Vulkan/Bindings.hpp、.cpp，Sampler.cpp，Framebuffer.cpp | 独立池、集合、视图和实际附件 | 描述借用、原生归属、失败清理、集合自身保活 | 排序后写入、动态偏移次序、只传递目标兼容信息 | B2 已核对两种 D32 用途及布局说明 |
| Vulkan/Pipeline.hpp、.cpp，Graphics.cpp，Compute.cpp | 接口规划、集合匹配、两类 PSO 与弱索引 | 命中与新建、每次请求的依赖、异线程最终释放 | 稀疏映射、跨 set 采样、动态声明、附件次序、全键复核和饱和行为 | 无。B3 已补核静态属性位置、片元上限和实际附件需求，原五项回归通过 |

## 本轮验收与留存

<a id="b3-evidence"></a>
### B3 · 2026-12-13 复核签收

**代码正确性和注释可读性均通过。** CR-001 至 CR-006 已全部关闭，无新增问题。签收范围为 D18-T04 的绑定、Shader、管线准备和执行前所有权。由 A 留存本单原件并继续最终验证、同步及归档。

- **签收版本**　`v2.0` 基准 `aa15efb9cc9b473ee06e348d37fe8da1220bd81d`，无暂存。以 A3 工作树加 B3 三份纯注释改动为准。[B3 清单](../../../../build/d18-t04/b3/B3.json) SHA-256 `d14f213e4c15adb89e1193412f5b66528840061bd5643ddf225d6d58dd69bc51`。在仓库根运行 `python -B build/d18-t04/b3/Verify.py` 可核对签收源码、A3 引用、原始输入和回执及 B3 重放结果。问题单、任务和计划为独立留存的流程记录。
- **输入与差异**　补注前运行 `python -B build/d18-t04/a3/Candidate.py`，30 份源码、构建和来源记录、5 份引用、62 项输入、48 项产物及 15 份回执匹配。核对 A3 相对 B2 的八份变化、增量规格与设计。A3 在新构建树编译共享反射与两后端，重用 A2 已核对的包和生成头。B3 使用 A3 对应配置的可执行文件，逐项检查链接映射、B2 原始 SPIR-V 和原生调用计数。
- **CR-006**　对照 [B2 原探针](../../../../build/d18-t04/b2/Probe.cpp) 与 [A3 Edges](../../../../build/d18-t04/a3/Edges.cpp)。Intel 101.6129 与 NVIDIA 621.01 的 Debug、Release 均覆盖直接设备与 Validation。每组验证三次拒绝和两次合法创建，合计 24 次拒绝均为 `attempts=0`，16 次合法对照均为 `attempts=1` 且创建成功，全程没有触发故障拦截。两卡真实片元输出上限均为 8，4 仅为能力副本的受控对照。
- **回归**　两配置均复现正反绕序遮挡查询 1/0/1 与 0/1/1、D32 两种用途的布局及第 1 层视图。共享存储 32 和 32768 字节通过，49168 和 131072 字节均在创建前被拒。跨阶段缺失位置 3、未用描述符、全屏程序和七组首错诊断符合预期。每配置 Native 记录 42 次图形和 8 次计算创建、54 次描述符更新，异线程释放后跟踪计数归零。Intel GL 4.6 隐藏上下文的两种入口均保留零个活动顶点输入、一个活动片元输出，双采样对程序链接成功。
- **执行与限制**　按 [A3 复测入口](tasks.md#a3-evidence) 在仓库根目录运行。首次批量调用误将单个参数拆开，三个 Vulkan 程序在两配置均止于参数数量检查。改用单个字符串传参后重跑，以下十份有效回执均退出 0。Debug 确认加载 Khronos 验证层，未见 VUID、验证错误、警告或同步危险。B3 仅在反射头、实现及图形输入和附件检查中补注，非注释行、宏续行和指令一致。未重跑完整编辑器，设备丢失等仍为受控对照。原生小样例只验证剔面，未验收 T05 命令与在途退休、T06 整帧及后续交付。

| B3 实跑回执 | Debug | Release |
|---|---|---|
| 入口声明与原生尝试次数 | [Edges](../../../../build/d18-t04/b3/rerun-Edges-Debug.log) | [Edges](../../../../build/d18-t04/b3/rerun-Edges-Release.log) |
| 既有问题、实际包与释放 | [Probe](../../../../build/d18-t04/b3/rerun-Probe-Debug.log) · [Native](../../../../build/d18-t04/b3/rerun-Native-Debug.log) | [Probe](../../../../build/d18-t04/b3/rerun-Probe-Release.log) · [Native](../../../../build/d18-t04/b3/rerun-Native-Release.log) |
| GL 链接与公共头 | [Gl](../../../../build/d18-t04/b3/replay-Gl-Debug.log) · [Public](../../../../build/d18-t04/b3/replay-Public-Debug.log) | [Gl](../../../../build/d18-t04/b3/replay-Gl-Release.log) · [Public](../../../../build/d18-t04/b3/replay-Public-Release.log) |

<a id="b2-evidence"></a>
### B2 · 2026-12-13 整改复核

**代码未签收。** CR-001 至 CR-005 已逐项通过。CR-006 为本轮新增的 P1，待 A 整改和 B 再次复核。已复核 A2 的注释，现有说明可读，CR-006 修改后须同步核对。保留 A 和 B 各自的勾选，不进入最终 verify、规格同步或归档。

- **版本**　补注前实跑 A2 清单核对，分支、基准、暂存状态、工作树改动和未跟踪文件均匹配。核对 30 份源码与构建记录、5 份引用、60 份输入、70 项产物及 18 份回执。相对 B1 有 13 份 C++ 文件和 RHI 说明更新，另核对了设计调整及直接消费者。原五项的独立复测均使用 A2 版本。
- **重放**　按 [A2 命令](tasks.md#a2-evidence)独立运行两配置的四个程序，8 次退出码均为 0。Intel 101.6129 和 NVIDIA 621.01 各走直接与 Validation 路径。Debug 实际加载 Khronos 验证层，未见 VUID、验证层警告或错误及同步危险。每配置 Native 记录 42 次图形、8 次计算创建和 54 次更新，工作线程释放后跟踪计数归零。
- **独立检查**　[B2 工程](../../../../build/d18-t04/b2/CMakeLists.txt)链接相同配置的 A2 静态库。以 `glslangValidator --target-env vulkan1.1 -V` 编译 [unused.vert](../../../../build/d18-t04/b2/unused.vert)、[unused.frag](../../../../build/d18-t04/b2/unused.frag) 和 [record.comp](../../../../build/d18-t04/b2/record.comp)，经同目标 spirv-val 验证并反汇编。按 VS 2022 x64 配置，根目录执行 `build/d18-t04/b2/out/Debug/Probe.exe test`，Release 替换配置名。非法管线的受控分发返回 `-13`，避免将无效请求交给驱动。PASS 只表示探针运行完成。
- **注释与身份**　B2 在七份 C++ 文件中补充了共享存储计算及诊断流程。[核对脚本](../../../../build/d18-t04/b2/Verify.py) 已比对 A2 原件与清单、非注释行、宏续行、实际链接和回执。未改产品行为或构建规则。[B2 清单](../../../../build/d18-t04/b2/B2.json) SHA-256 为 `e5ae76dcbc5f6027cfc1532bb292125ff4a525b4597dcabe3d0e95a1c49e919c`。下一候选须包含补注并保留原回执。
- **限制**　GL 实测仅限 Intel 隐藏上下文链接。设备丢失、分配失败及压低限额均为受控对照。离屏原生绘制只验证剔面，未验收 T05 的正式命令和在途退休、T06 整帧或后续部署。

| B2 原始记录 | Debug | Release |
|---|---|---|
| 公共头与独立 GL 链接 | [Public](../../../../build/d18-t04/b2/replay-Public-Debug.log) · [Gl](../../../../build/d18-t04/b2/replay-Gl-Debug.log) | [Public](../../../../build/d18-t04/b2/replay-Public-Release.log) · [Gl](../../../../build/d18-t04/b2/replay-Gl-Release.log) |
| 原问题回归 | [Probe](../../../../build/d18-t04/b2/replay-Probe-Debug.log) · [Native](../../../../build/d18-t04/b2/replay-Native-Debug.log) | [Probe](../../../../build/d18-t04/b2/replay-Probe-Release.log) · [Native](../../../../build/d18-t04/b2/replay-Native-Release.log) |
| 共享存储等值上限、入口两端声明 | [B2 独立探针](../../../../build/d18-t04/b2/edges-Debug.log) | [B2 独立探针](../../../../build/d18-t04/b2/edges-Release.log) |

<a id="b1-evidence"></a>
### B1 · 2026-12-13 首审记录

**B1 结论**　A1 代码未通过，五项均待整改。现有实现的职责、用法、关键流程和失败状态已补注，可读性首审通过。整改后的代码和说明仍需 B 逐项复核。

- **输入与来源**　补注前运行 `python -B build/d18-t04/Candidate.py`，与 A1 清单完全匹配，含 29 份源码和构建文件、6 份引用、40 份检查输入、92 项产物、11 份回执。另运行 `CheckSource.py` 核对固定 NVRHI 快照的 7 份源文件和许可。对照[上游分析](../../../../Docs/Reference/NVRHI/ResourcesAndPipelines.md#n4)、[包适配](../../../../Engine/Shader/RhiProgram.cpp)、[几何与阴影](../../../../Engine/Renderer/Materials/StaticGpu.cpp)、[附件顺序](../../../../Engine/Renderer/Paths/ForwardShaderKeys.hpp)、[显示](../../../../Engine/Renderer/PostProcess/Display.cpp)和 [UI](../../../../Editor/ImGui/UiRenderer.cpp)。
- **独立重放**　按 A1 说明分别运行 Public 和 Native，两配置均退出 0。[Debug](../../../../build/d18-t04/b1/native-Debug.log) 与 [Release](../../../../build/d18-t04/b1/native-Release.log) 各在 Intel 101.6129 和 NVIDIA 621.01 上通过直接与 Validation 路径。每配置共 42 次图形、8 次计算创建、54 次描述符更新，工作线程终释后跟踪计数归零。核对了 19/18 采样器、普通和动态 UBO、稀疏及顺序位置、仅斜率偏移、G0/G3/G2/G1、独立混合、弱索引和失败回滚。限额压低、入口缺失、分配失败和设备丢失属于受控对照。
- **独立反例**　[B1 工程](../../../../build/d18-t04/b1/CMakeLists.txt)仅链接对应配置的 A1 库。[Probe.cpp](../../../../build/d18-t04/b1/Probe.cpp) 在两卡的直接和包装入口均复现 CR-001 至 004。见 [Debug](../../../../build/d18-t04/b1/probe-Debug.log) 与 [Release](../../../../build/d18-t04/b1/probe-Release.log)。CR-001 使用原生动态渲染和遮挡查询。CR-002 检查真实图像用途及集合记录，未执行非法转换。CR-003、004 在分发入口计数并返回受控错误 `-13`，未向驱动提交不合规 PSO。日志末尾的 PASS 只表示探针正常结束。Debug 实际加载 Khronos 验证层，日志未见 VUID、验证警告或同步危险。
- **复测方法**　从仓库根目录用 `glslangValidator --target-env vulkan1.1 -V` 编译 B1 的 ccw.vert、plain.frag、unused.frag、memory.comp，输出为同路径追加 `.spv`，用 `spirv-val --target-env vulkan1.1` 检查。已在 `build/d18-t04/b1` 配置 VS 2022 x64，按配置构建 Probe 并运行 `build/d18-t04/b1/out/Debug/Probe.exe test`，Release 替换配置名。整改后须重新链接对应新库并核对结果字段，使用新日志保留 B1 原件。
- **注释核对**　[差异核对](../../../../build/d18-t04/b1/L0.py) 将 A1 原件与交接哈希比对，额外核对 ValidationBackend.hpp 的 HEAD 原件。28 份文件仅有注释变化，非注释逐行一致，未改宏续行、指令、根构建或 Shader 指纹输入。原产物和回执仍匹配。[B1 注释与实测清单](../../../../build/d18-t04/b1/B1.json) SHA-256 `7f6e9e30209476810bcfbc0776556e1825347d9ae294fb57aa743e3cd56686e0`。A1 清单对应补注前输入，下一轮须重新登记。
- **边界**　复用 A1 的 OpenGL 隐藏启动回执，B 未重跑产品窗口。没有真实设备丢失或耗尽证据。原生小样例仅验证固定光栅状态，T05 命令、在途退休、T06 整帧和后续跨后端图像、性能及部署仍待各自验收。
- **交接**　由 A 保留 B 注释，按原编号修正、自检并登记新候选，交维护者调度复核。B 验收后由 A 另行留存签收原件、在 tasks 记录实际配置与最终验证，再按流程同步及归档。归档成功前保留本单。
