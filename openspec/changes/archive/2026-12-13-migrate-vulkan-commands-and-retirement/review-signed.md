# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查本次 change 及直接消费者。仅按交接清单核对必要的构建输入、产物身份和验证回执。勿遍历整个 `build/` 或把生成物当作产品源码审查。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-13，**B5 复核通过并签收。CR-001 至 CR-016 全部关闭。** 交 A 核对签收版本并执行第 10 组，尚未归档 |
| 模式 / 关联范围 | [D18-T05](../../../../Docs/History/Initial.md#d18-t05) 常规审查 · [migrate-vulkan-commands-and-retirement](proposal.md) · [增量规格](specs/vulkan-command-execution/spec.md) · [设计](design.md) · [任务](tasks.md) |
| Agent-A / Agent-B 会话 | A 为本次 D18-T05 实施会话，候选 A1、A2、A3、A4、A5。B 为维护者调度的独立审查会话，B1 首审及 B2 至 B5 复核 |
| 待审版本 | [B5 签收版本](#b5-evidence)为 A5 加本轮注释。A5 保留 B4 补注。[A5 清单](../../../../build/d18-t05/a5/handoff.json) SHA-256 `76c098848568d053da801b10633d35f37bbb15bed7070f19156e3c8a2fb56039`。相对 B4 只修改 RHI/Vulkan/CommandGraphics.cpp 和 RHI/README.md，路径见 `deltaFromB4`。A4 保留 B3 补注。[A4 清单](../../../../build/d18-t05/a4/handoff.json) SHA-256 `7b42834f78d8f92365fdcdfda423b06844b865fd4144c7be3b35af0d99bbd392`。相对 B3 改动 RHI/Vulkan 下 CommandGraphics.cpp、CommandStates.cpp、Synchronization.cpp、Texture.hpp 和 RHI/README.md，详见 `deltaFromB3`。A3 保留 B2 补注。[A3 清单](../../../../build/d18-t05/a3/handoff.json) SHA-256 `84608b42e13e8a5686fc19ee87e298c0521cb503f5f20125d3d34468f7930be0`。相对 B2 改动 8 份第一方源码或头文件及 RHI/README.md，具体路径见 `deltaFromB2`。其中 A3 新增审查范围为 [Common/StateTracking.hpp](../../../../RHI/Common/StateTracking.hpp) 和 [ValidationBackend.hpp](../../../../RHI/Validation/ValidationBackend.hpp)。A2 保留 B1 补注。[A2 清单](../../../../build/d18-t05/a2/handoff.json) SHA-256 `33eeb4a4c8299467d00a1b00d87553f03b251be8a196f9b617382d6ae5df9cb9`。相对 B1 改动 11 份 C++ 和头文件及 RHI/README.md，路径见 `deltaFromB1`。分支 `v2.0` 基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，暂存区为空。未暂存改动有 RHI 及其来源表、Platform/VulkanDeviceHost.cpp、Docs/Build.md、开发总表、D18 分卷和本单。未跟踪有 RHI/Vulkan 下 13 份实现或头文件与本 change 的 5 份工件。[A1 清单](../../../../build/d18-t05/handoff.json) SHA-256 `6e0a097c61a521fb2659f4b80917ae7f2527d409b38b8657b2c5f84f04729f44`。[补测清单](../../../../build/d18-t05/limits/limits.json) SHA-256 `353fa2bd9be6eecb976cbc1479af7dc3acb41a384c0b65b5f75ce5a99bad7216`。任务勾选、计划状态与本单另按实际内容核对 |
| A 建议的审查档位 | [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)，交接时[映射](../../../../Docs/Iteration/AgentModels.md#model-mapping)为 GPT-6.3 Astra / `max`。需沿多份关闭列表推导首用同步与整批状态发布，联合核对动态图形及计算绑定、主机读回、版本退休和丢失后的宿主关闭。单一执行成功或单次资源计数不足以排除提前发布或释放 |
| B 实际审查配置 | B1 首审及 B2 至 B5 复核的实际档位、模型和推理级别均待维护者确认。 |
| 审查覆盖 / 排除项 | [Vulkan 录制与队列](../../../../RHI/README.md#vulkan-commands)、设备与资源、Validation 和通用录制接口、窗口关闭、CMake、来源和使用说明。沿 GraphExecutor、GraphResourcePool、Forward 与 GL 消费者检查兼容性并核对涉及的完整第一方文件注释。排除 T06 整帧、产品 Vulkan 选择与呈现信号接线、跨后端画质和性能结论 |
| 检查入口、结果与限制 | [B5 独立实跑及签收依据](#b5-evidence) · [A5 自检与限制](tasks.md#a5-evidence)。本次补注前从仓库根运行 `python -B build/d18-t05/a5/Candidate.py`。两配置、两卡、直接和 Validation 实跑 5 个 Vulkan 检查程序。此前记录见 [B4 复核与限制](#b4-evidence) · [A4 复测与限制](tasks.md#a4-evidence)。B4 补注前从仓库根运行 `python -B build/d18-t05/a4/Candidate.py`。两配置、两卡和两种入口实跑 4 个 Vulkan 检查程序。此前记录见 [B3 复核与限制](#b3-evidence) · [A3 整改、实测与限制](tasks.md#a3-evidence)。B3 补注前从仓库根运行 `python -B build/d18-t05/a3/Candidate.py`。此前记录见 [B2 复核、证据与限制](#b2-evidence) · [A2 复测与限制](tasks.md#a2-evidence)。B2 补注前从仓库根执行 `python -B build/d18-t05/a2/Candidate.py`。历史记录见 [B1 核对、反例与限制](#b1-evidence) · [A1 证据、命令及限制](tasks.md#a1-evidence)。A1 补注前在仓库根运行 `python -B build/d18-t05/limits/Check.py`，合并核对两份清单及真实链接。A 在 Debug、Release 实跑 Intel 与 NVIDIA 离屏两入口、NVIDIA 隐藏窗口、Intel GL 与产品隐藏启动，原用例通过。Debug 有 Khronos 层与同步验证，Release 未请求原生层。两卡均为 coherent，非 coherent、设备丢失及部分能力失败为受控对照 |

## 问题与整改

**B5 已签收，16 项全部通过。** [CR-008](#b5-cr-008) 的两种间接绘制均会拒绝没有共同实例的授权。原 15 项通过结论保持有效，无待整改项。见[本轮证据、签收版本与限制](#b5-evidence)。下方按轮次保留历次原反例及当时结论。

**B4 历史记录。** A4 对逐顶点流检查了共同编号，但间接绘制仍逐条检查实例流。当时退回 [CR-008（P1）](#b4-cr-008)，通过 [CR-012](#b4-cr-012) 和 [CR-016](#b4-cr-016)，保留此前 13 项的通过结论。[B4 证据与复验入口](#b4-evidence) · [A4 自检](tasks.md#a4-evidence)

**B3 历史记录。** 下表保留当轮退回的 3 项。当前状态见上方 B4 结论和各条最新证据。B3 源码行号对应当轮补注后的工作区，[A3 原件](../../../../build/d18-t05/b3/A3)和[复测记录](#b3-evidence)单独留存。

| 优先级 | 交回 A | B3 复核结果 |
|---|---|---|
| P1 | [CR-008](#b3-cr-008) | 两条逐顶点流的授权没有共同顶点，直接索引绘制仍到达分发 |
| P2 | [CR-012](#b3-cr-012) | 仅采样 D32 声明永久只读后，原可运行的采样 Pass 在 A3 被拒 |
| P2 | [CR-016](#b3-cr-016) | 非重叠自复制能在 Automatic 执行，显式与图模式的联合用途却被拒 |

**B2 历史记录。** 下表是 A2 当时退回的 4 项。当前状态见上表和各项最新复核记录。B2 源码行号对应当轮补注后的版本，原始输入保存在 [A2 副本](../../../../build/d18-t05/b2/A2)。[B2 两配置回执与限制](#b2-evidence) · [A2 自检记录](tasks.md#a2-evidence)

| 优先级 | 交回 A | B2 剩余问题 |
|---|---|---|
| P1 | [CR-005](#b2-cr-005) | 一个缓冲的状态转换提前结束了另一个缓冲的并列读请求 |
| P1 | [CR-008](#b2-cr-008) | 直接索引绘制忽略已知顶点基址，放行不可能覆盖任何顶点的授权 |
| P2 | [CR-012](#b2-cr-012) | 仅采样 D32 的图尾状态与实际查询值不符，下一张图无法导入 |
| P2 | [CR-014](#b2-cr-014) | 底层拒绝操作并保留原包时包装丢失原状态，重复包装也会滞留即时占用 |

**B1 首审未通过。** 首审共 15 项待整改，其中 P1 11 项、P2 4 项。建议先处理错误结果发布、依赖和非法原生命令，再按原编号提交有针对性的正反例。全部正式问题均须关闭或由 B 有依据地撤回。

B1 的位置栏行号以首审补注前的 [A1 副本](../../../../build/d18-t05/b1/A1) 为准，链接指向工作区文件，补注后可按符号定位。“增量规格”后为[本次 spec](specs/vulkan-command-execution/spec.md) 的行号，“设计”后为 [Decisions](design.md) 的节号。[首审证据与限制](#b1-evidence)区分实测、拦截和静态推导。

### CR-001 [P1] 倒序提交让失败图的像素通过另一份读回发布

- **位置**　[CommandTextures.cpp](../../../../RHI/Vulkan/CommandTextures.cpp) 131–152、197–202 的 `MapStagingTexture`、`StagingCopy`，以及 [CommandList.cpp](../../../../RHI/Vulkan/CommandList.cpp) 137–142 的 `Packet::Complete`。
- **依据**　增量规格 37–45、75–78、161–178，设计 7。图失败时其实际访问仍须退休，数据不得作为成功结果交付。
- **问题**　先录制 F，将 222 复制到同一 staging 切片并 `Finish(false)`。再录制 S，复制 111。按 `[S, F]` 同批提交。`fp.download` 指向最后录入的 S，F 在设备上最后覆盖字节，完成时只更新自己的独立标记。两卡两配置、两入口均得到 `ticket=completed=1`，Map 成功返回 **222**，pitch 从 899 变为 64。[实测](../../../../build/d18-t05/b1/Release.log#L4)
- **整改与验证要求**　使读回资格对应实际执行顺序下的最后写入和有效范围，或在提交前无副作用地拒绝冲突顺序。上述顺序不得交付 222，拒绝映射时保持 pitch。正序、旧批晚退休及新代弃用均须保持各自的交付条件。
- [x] A 已整改并自检
- **A 修正与证据**　每个 staging 切片独立跟踪最新请求、最后接受的写入和可读标记。`Packet::Accept` 按真实队列次序登记覆盖者，`Complete` 只交付两代一致且图允许发布的结果。倒序 `[S,F]` 映射返回空，pitch 保持 899。正序读回 111，pitch 为 64。Work 另覆盖旧批晚退休和新代弃用。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L4)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。`Readback` 按切片区分请求、接受和交付，完成时同时比较两个代号。[原反例](../../../../build/d18-t05/b2/Release-Original.log#L4)中倒序提交后 Map 为空，pitch 仍为 899。[正序](../../../../build/d18-t05/b2/Release-Extended.log#L5)读到 111，pitch 为 64。旧批晚退休及放弃新代复用 A2 Work。已补齐同票据多次覆盖及切片寿命说明。

### CR-002 [P1] 12 字节纹素的 staging 行距和上传偏移不能精确表示

- **位置**　[CommandTextures.cpp](../../../../RHI/Vulkan/CommandTextures.cpp) 98–114、185–195 和 [CommandBuffers.cpp](../../../../RHI/Vulkan/CommandBuffers.cpp) 94–97。
- **依据**　增量规格 123–135、146–149、165–173，设计 6。[VkBufferImageCopy 的行长单位](https://docs.vulkan.org/refpages/latest/refpages/source/VkBufferImageCopy.html) 和 [vkCmdCopyBufferToImage 的 07975](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyBufferToImage.html)。
- **问题**　Intel 接受 `RGB32_FLOAT` 的 2×2 传输纹理。写入 1 至 12 后，staging 的 pitch 为 64 字节，`64 / 12` 截成 5 个纹素，GPU 实际跨行 60 字节。按返回行距读取第二行首分量得到 **8**，预期 **7**。两配置裸设备和包装一致，NVIDIA 未支持该组合。另据源码，64 字节的行或层起点、16 字节递进的上传块偏移也可能不是 12 的倍数。[读回](../../../../build/d18-t05/b1/Release.log#L7)
- **整改与验证要求**　让行距、子资源起点、矩形起点和普通上传子分配满足实际格式的整纹素约束，按同一布局计算范围。用 12 字节格式核对双向两行、非零行或层及混合格式连续上传的原生偏移。缺少支持的设备如实跳过。
- [x] A 已整改并自检
- **A 修正与证据**　切片行距按 64 和纹素宽度的最小公倍数对齐。`Upload` 在容量判断前按当前格式对齐游标。Intel 实测 RGB32_FLOAT 行距 192、第二行首分量 7，两行双向传输、混合上传、层 1 与矩形偏移 588 通过。NVIDIA 不支持本例。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L14)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。复查上传块的剩余容量判断和切片行距的单位。Intel 上先上传其它格式再上传 RGB32_FLOAT，起点能被 12 整除，pitch 为 192，第二行首分量为 7，层 1 和矩形偏移分别为 384、588。[回执](../../../../build/d18-t05/b2/Release-Extended.log#L14)与[偏移断言](../../../../build/d18-t05/a2/Probe.cpp#L227)。NVIDIA 不支持该组合。已注明先对齐再判断换块的原因。

### CR-003 [P1] 直接纹理传输未在原生调用前拦下多采样和非法行距

- **位置**　[CommandTextures.cpp](../../../../RHI/Vulkan/CommandTextures.cpp) 39–47、80–93、173–208、217–275，参照 [公共写入约定](../../../../RHI/RHI.hpp#L5201)及 [Validation](../../../../RHI/Validation/ValidationCommandList.cpp) 574–627。
- **依据**　增量规格 9–11、123–135，设计 6。[上传](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyBufferToImage.html)和[读回](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyImageToBuffer.html)的 07973 要求单样本，[图像复制](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyImage.html)的 00136 要求样本数一致。
- **问题**　创建 4×4 RGBA8 的四样本图像。裸入口向它 WriteTexture、从它复制到单样本图像及 Read staging 各到达一次原生分发，零诊断。对单样本多行图像传 `rowPitch=0` 也被当作紧排上传。包装均在前面拒绝。检查已拦截这些调用，未交给驱动。另据源码，staging 创建未检查二维 `depth==1`。[对照](../../../../build/d18-t05/b1/Release.log#L5)
- **整改与验证要求**　统一核对两端样本、二维形状和源行距，覆盖本任务的复制、写入与清除边界。在物理访问登记或源读取前拒绝非法输入。两入口均应零次对应命令，保留合法单行零 pitch、带填充多行及非零矩形。
- [x] A 已整改并自检
- **A 修正与证据**　`Resolve` 和清除入口先查单样本二维形状，staging 拒绝 depth=2，`WriteTexture` 仅单行可省略 pitch。四样本写入、图像复制、读回、清除以及多行零 pitch 均零次对应分发。单行零 pitch、填充行和非零矩形正例通过。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L10)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。[多采样与行距对照](../../../../build/d18-t05/b2/Release-Extended.log#L6)中，四样本上传、复制、读回和清除均在原生分发前拒绝，多行零行距也没有发出上传。重新核对 `Resolve`、`WriteTexture`、staging 形状和 mip 生成的准入。深度 2 的 staging 创建失败，单行零行距正例通过。传输说明与调用条件一致。

### CR-004 [P1] 禁用同态 UAV 排序误删传输读到后写的依赖

- **位置**　[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 43–60、187–212 的 `Advance` 和 `Packet::AccessRange`，以及 [CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp) 102–110。
- **依据**　增量规格 85–97，[架构 7.5](../../../../Docs/Architecture/RHI.md#barriers) 和 [公共 UAV 开关](../../../../RHI/RHI.hpp#L5555)。开关只影响可独立的 UAV 操作。
- **问题**　`cell.last.mask` 累加历史读域。先调度写缓冲，再 CopyBuffer 读重叠的 16 字节，然后关闭自动 UAV 排序并再次调度。之前的 storage 位仍在，`independent` 跳过整个依赖。拦截调度并检查目标缓冲的同步记录，开关开时有 1 次传输读到 storage 写，关时为 **0**。复制尚需读取的数据可能被后写覆盖。[对照](../../../../build/d18-t05/b1/Release.log#L26)
- **整改与验证要求**　区分可省略的 UAV 间排序和仍待满足的其它访问。保留重叠复制读到后写的 WAR，核对关闭、恢复及不相交区间。用分发检查排除缺失后再实跑读回。
- [x] A 已整改并自检
- **A 修正与证据**　`AccessRange` 只在两侧均为 UAV 且前序未混入其它访问时豁免排序。开关打开和关闭时，重叠复制读到计算写均有一次依赖。解除拦截后先读回 307，恢复排序再读回 921。不相交复制未引入该依赖。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L34)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。`AccessRange` 只豁免纯 UAV 访问之间的排序，读域中含传输读时仍等待它结束。[重叠对照](../../../../build/d18-t05/b2/Release-Extended.log#L34)在两种开关状态下均保留一次依赖，不相交时为零。实跑依次读回 307、921，重新启用排序仍生效。已核对访问掩码及可见性说明。

<a id="b2-cr-005"></a>
### CR-005 [P1] 缓冲待决状态合并破坏永久只读和 Close 恢复

- **位置**　[CommandList.cpp](../../../../RHI/Vulkan/CommandList.cpp) 90–121、[CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp) 63–84、[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 236–245、380–396、439–455 和 [Common tracker](../../../../RHI/Common/StateTracking.cpp#L685)。
- **依据**　增量规格 47–64、80–83，设计 3–4。永久声明约束后续访问，池的关闭观察须反映实际末态。
- **问题**　显式模式先请求 `CopyDest`，紧接着声明永久 `CopySource` 再 Commit。Common 合并为 `0x3000`，显式检查仅查包含关系，允许随后 WriteBuffer，提交成功且零诊断。另在 `keepInitialState=Common` 上请求 `CopyDest` 后直接 Close，恢复也并入待决项，已接受观察为 `4097`，预期 `1`。两种输入均实测复现。[结果](../../../../build/d18-t05/b1/Release.log#L8)
- **整改与验证要求**　把顺序转换、永久边界、Close 恢复和同一阶段相容读合并区分开。拒绝冲突或确保永久声明后禁止写入，失败不发布永久状态。对照显式 Commit 与直接 Close，观察均只交付真实终态，保留合法多读合并。
- [x] A 已整改并自检
- **A 修正与证据**　`BufferState` 将永久边界和不相容转换分组，显式消费先核对本包永久约束。`Close` 在恢复初态前提交待决组。永久 CopySource 后写入被拒，票据为 0，资源未发布永久状态。直接关闭和先 Commit 均得到 Common，VertexBuffer 与 CopySource 可合并。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L16)
- **A3 修正与证据**　[BufferState](../../../../RHI/Vulkan/CommandStates.cpp) 只合并同一缓冲在本组请求的相容读，按组区分未发生转换的同态请求和已提交前态。Common 单独消费缓冲依赖，不再提前提交其它资源的布局或状态。相邻请求、交错 B 永久请求、交错 B 普通请求均得到 `0x2004` 并读回 113。同态首读、下一组隔离和写转读通过，原永久只读、Close 恢复也已回归。[交错读回](../../../../build/d18-t05/a3/a3-Release-Edges.log#L18) · [组边界](../../../../build/d18-t05/a3/a3-Release-Edges.log#L31)
- [x] B 已复核通过
- **B 复核与证据**　B2 **未通过。** [原用例](../../../../build/d18-t05/b2/Release-Extended.log#L16)已恢复 Common，永久只读后的写入无票据。其它缓冲的状态变化仍会使同组读请求丢失。
  - [BufferState](../../../../RHI/Vulkan/CommandStates.cpp#L84) 用整包 `dirty` 判断，遇到不相容转换或永久声明就调用 [Packet::Commit](../../../../RHI/Vulkan/Synchronization.cpp#L473)，清空所有资源的待决表。[Common 的合并](../../../../RHI/Common/StateTracking.cpp#L685)只查当前待决表。此行为影响增量规格 68、80–83 和设计 4 要求的显式消费。
  - [交错用例](../../../../build/d18-t05/b2/Edges.cpp#L53)先写缓冲 A 和 B，关闭自动推导。在同一次 `CommitBarriers` 前依次请求 A 的 `CopySource`、B 的 `CopySource`、A 的 `VertexBuffer`。[实测](../../../../build/d18-t05/b2/Release-Edges.log#L10) A 只剩 `0x4`，合法 `CopyBuffer` 被拒，票据为 0。中间改成 B 的永久声明得到同样结果。去掉 B 的请求则为 `0x2004`，复制提交成功。
  - **交回 A**　隔离同一资源内部的顺序转换，保留其它缓冲仍在同组的相容读请求。三组均应得到 `0x2004` 并可复制，继续验证永久只读和 Close 恢复。已标明本次 Commit 的实际作用范围。
- **B3 复核与证据**　**通过。** [BufferState](../../../../RHI/Vulkan/CommandStates.cpp#L83) 以每缓冲的组号区分本组请求和前态，[ClearBufferBarriers](../../../../RHI/Common/StateTracking.hpp#L168) 仅结束缓冲待决表的合并，保留待转换纹理。[重放 B2](../../../../build/d18-t05/b3/Release-Edges.log#L10)时三种顺序均得到 `0x2004` 并成功提交，[扩展用例](../../../../build/d18-t05/b3/Release-Strengthened.log#L18)另确认三组读回值均为 113。[同态首读与下一组隔离](../../../../build/d18-t05/b3/Release-Strengthened.log#L31)、[永久只读与初态恢复](../../../../build/d18-t05/b3/Release-Extended.log#L16)均通过。已补充分组、保留状态及清表说明。一次请求显式传入联合复制状态的独立缺口另列 [CR-016](#b3-cr-016)。

### CR-006 [P1] Validation 拒绝新常量后仍能用旧数据调度

- **位置**　[ValidationCommandList.cpp](../../../../RHI/Validation/ValidationCommandList.cpp) 742–776、923–975、1578–1607、3144–3160，及 [CommandBindings.cpp](../../../../RHI/Vulkan/CommandBindings.cpp) 120–127、201–215。
- **依据**　增量规格 142–154，设计 5、7。错误 push 范围及非零起点的 volatile 写入不能借用旧数据。
- **问题**　以有效的 16 字节 push 和两个 volatile 版本建立候选。分别再传 4 字节 push 或向 volatile 的偏移 4 写入 4 字节。包装报错返回，但旧 push 资格或版本仍有效，随后均发出 1 次 Dispatch，获得非零票据并读回旧值 **307**。裸设备在这两例均为 0 次、零票据。[包装](../../../../build/d18-t05/b1/Release.log#L54)与[裸设备](../../../../build/d18-t05/b1/Release.log#L20)
- **整改与验证要求**　在包装提前拒绝时同步撤销受影响的执行资格或相应数据有效性。不得让重新设候选绕过失败的版本写入。用有旧值的正反例核对 Draw 和 Dispatch，合法重写后按合同恢复，先前已记录的工作仍须保活。
- [x] A 已整改并自检
- **A 修正与证据**　包装拒绝 push 或 volatile 更新时使当前物理录制失效，既有引用随包保留至弃用。错误更新后即使重设候选也无旧数据执行，两个反例均零 Dispatch、零票据。图形反例零 Draw，关闭后重新录制并合法写入，读回 44。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L103)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。包装拒绝错误更新时调用 `RejectConstantWrite` 使本包失效，保活责任仍到弃包结束。[错误 push 和 volatile 偏移](../../../../build/d18-t05/b2/Release-Extended.log#L103)均未发出 Dispatch，票据为 0。重设管线也不能沿用旧值绘制，[重录后像素为 44](../../../../build/d18-t05/b2/Release-Extended.log#L152)。已补充包装提前拦截时仍须通知物理包的原因。

### CR-007 [P1] 绘制只检查顶点容量，未检查实际取址对齐

- **位置**　[CommandBindings.cpp](../../../../RHI/Vulkan/CommandBindings.cpp) 106–114 和 [CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp) 149–179 的 `Geometry`，静态检查见 [CheckDraw](../../../../RHI/Vulkan/Capabilities.cpp#L265)。
- **依据**　增量规格 104–111，设计 5。本 profile 未启用 `legacyVertexAttributes`，见 [vkCmdDraw 的 10389 和 10390](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDraw.html)。
- **问题**　活动 `RG32_FLOAT` 属性位于偏移 0，步长 8，把顶点缓冲绑定到字节 1。容量充足，但第一个分量就未按 4 字节对齐。双卡双入口均零诊断并到达 Draw 分发 1 次。探针拦截了绘制。[回执](../../../../build/d18-t05/b1/Release.log#L34)
- **整改与验证要求**　按实际格式、绑定基址、属性偏移、步长及可判定首项检查取址，区分打包格式和普通分量。验证错一字节、首项对齐但后继失配，以及合法非零起点。非法调用不得到达原生绘制。
- [x] A 已整改并自检
- **A 修正与证据**　`Geometry` 以实际首地址和步长核对分量或打包格式的对齐。RG32_FLOAT 基址偏移 1、步长 9 的多顶点输入均在分发前拒绝，偏移 16 的合法绘制实际执行。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L45)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。核对 `VertexAlignment` 的普通分量、打包格式和后续元素步长分支。[分发对照](../../../../build/d18-t05/b2/Release-Extended.log#L45)显示错位 1 字节、后续顶点步长 9 均被拒，偏移 16 的合法绘制已执行。已区分对齐与范围检查。直接索引取址的剩余问题见 CR-008。

<a id="b2-cr-008"></a>
### CR-008 [P1] 间接绘制把页起点误作首个必读几何元素

- **位置**　[CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp) 130–140、161–176，对照 [Forward.cpp 的 DrawScene](../../../../Engine/Renderer/Paths/Forward.cpp#L2936) 和 [GL 间接绘制](../../../../RHI/OpenGL/CommandListDraw.cpp#L182)。
- **依据**　增量规格 68–73、118–121，设计 5。参数缓冲的确定字节范围必须精查，记录内部的首索引和顶点基址由生产者保证。
- **问题**　Forward 按页基准绑定 IB/VB，图只声明选中几何。探针在参数偏移 4 放一条 20 字节记录，`firstIndex=2`、`baseVertex=2`、R32 索引为 0、1、2，顶点步长 8。授权 IB `[8,20)`、VB `[16,40)` 时被拒绝。单独扩大 IB 后仍拒绝 VB。原因是落入间接分支时请求了从字节 0 起的第一个索引或属性。整页授权的首次绘制能到达分发。[页内范围对照](../../../../build/d18-t05/b1/Release.log#L31)
- **整改与验证要求**　区分绑定起点、实际几何切片和同步范围，避免为未知 GPU 参数假设首项为零。沿 Forward 的页内偏移走图，合法记录应成功并读回预期像素，缺角色、错误参数字节范围仍拒绝。
- [x] A 已整改并自检
- **A 修正与证据**　`UseGeometry` 将绑定基址与 GPU 选择的几何分开，按角色同步授权内可达元素，间接参数仍精查完整字节。用 Forward 式页绑定、IB `[8,20)`、VB `[16,40)`、参数 `[4,24)` 实绘读回 17。缺顶点角色及参数范围缩短至 16 字节均未绘制。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L52)
- **A3 修正与证据**　[UseIndexedVertices](../../../../RHI/Vulkan/CommandGraphics.cpp) 在有符号宽类型中将基址与索引可表示范围相加，按容量、步长、属性宽度和图授权筛选完整元素。基址 2 配合 VB `[16,40)`、基址 -1 配合索引 3/4/5，实际绘制均读回 10。仅授权 `[0,16)`、图外基址 8，以及 R16 基址 -65535 和 -65536 的不可达对照均零绘制、零票据。间接参数保持原生产者责任，原页内正例仍读回 17。[直接绘制](../../../../build/d18-t05/a3/a3-Release-Edges.log#L4) · [间接绘制](../../../../build/d18-t05/a3/a3-Release-Probe.log#L52)
- **A4 修正与证据**　[NextRange 与 UseGeometry](../../../../RHI/Vulkan/CommandGraphics.cpp) 按各流的绑定偏移、属性偏移、步长和宽度，将授权换算为完整元素的编号区间。逐顶点属性只登记共同可达的段，保留多段授权的空洞，实例属性另查。两条流分别只可读 2–4 和 5–7 时零绘制、零票据，授权分段但无交集的反例也拒绝。合法双流、乱序授权、不同偏移及步长、实例流均实绘读回 10。正负基址和页内间接绘制仍分别读回 10 和 17。[双流](../../../../build/d18-t05/a4/a4-Release-Combinations.log#L4) · [基址](../../../../build/d18-t05/a4/a4-Release-Edges.log#L4) · [间接](../../../../build/d18-t05/a4/a4-Release-Probe.log#L52)
- **A5 修正与证据**　[Packet::Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp) 按输入频率分组。间接绘制对所有实例属性一起调用 UseGeometry，按每条流的偏移、步长和宽度换算编号再求交。B4 反例中，两种间接绘制对实例 2 和 5 的互斥授权均为零分发，图归还失败，零原生提交、零票据。不同基址使同一字节区间对应不同实例，或授权在实例 2 处有空洞时也拒绝。单段、乱序多段、异步长及顶点 3–5 配实例 2 的独立授权均实绘读回 12。保留直接绘制的确定范围检查、A4 顶点与实例混合正例和原页内间接正例。[DrawIndirect](../../../../build/d18-t05/a5/a5-Release-More.log#L9) · [DrawIndexedIndirect](../../../../build/d18-t05/a5/a5-Release-More.log#L22) · [A4 混合正例](../../../../build/d18-t05/a5/a5-Release-Combinations.log#L16) · [页内间接绘制](../../../../build/d18-t05/a5/a5-Release-Probe.log#L52)
- [x] B 已复核通过
- **B 复核与证据**　B2 **未通过。** [页内间接绘制](../../../../build/d18-t05/b2/Release-Extended.log#L52)单次和重授后均读回 17，缺角色和短参数仍拒绝。整改让直接索引绘制也走未知起点分支，丢掉了 CPU 已知的顶点基址。
  - [Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L228) 对逐顶点属性令 `known=false`，从 0 开始筛选切片。[实际分发](../../../../RHI/Vulkan/CommandGraphics.cpp#L272)仍传有符号 `startVertexLocation`。[vkCmdDrawIndexed](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdDrawIndexed.html) 在无符号索引上加 `vertexOffset`。设计 5 和增量规格 68–73、104–111 要求核对从参数就能判定的范围。
  - [直接绘制用例](../../../../build/d18-t05/b2/Edges.cpp#L16)用 R16_UINT 索引 0、1、2，IB 授权 `[0,6)`，VB 为 64 字节，RG32_FLOAT，绑定与属性偏移均为 0，步长 8。基址 2 的最小取址为 16，任何 R16 索引都无法落入 `[0,16)`。该授权与正确的 `[16,40)` 都让图成功归还，均到达一次分发。图外基址 8 的最小取址为 64，仍到达分发。[拦截记录](../../../../build/d18-t05/b2/Release-Edges.log#L5)中错误请求均无诊断，未将问题绘制送入驱动。
  - **交回 A**　对直接索引绘制保留已知的有符号基址及索引宽度约束。无完整可达元素时须在分发前拒绝，保留 `[16,40)` 和原页内间接正例，无需 CPU 读取索引。注释已区分连续区间与 GPU 选择的元素。

<a id="b3-cr-008"></a>

- **B3 复核与证据**　**未通过。** [B2 原例](../../../../build/d18-t05/b3/Release-Edges.log#L5) 中，基址 2 与前 16 字节授权、基址 8 与 64 字节容量的矛盾均已拦截。[A3 扩展例](../../../../build/d18-t05/b3/Release-Strengthened.log#L4) 基址 2 和 -1 均实绘读回 10，负基址越界也拒绝。[页内间接绘制](../../../../build/d18-t05/b3/Release-Extended.log#L52)仍读回 17。但多条逐顶点流之间没有共同可读的顶点时，绘制仍获准分发。
  - [Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L240) 对各属性单独调用 [UseIndexedVertices](../../../../RHI/Vulkan/CommandGraphics.cpp#L192)，[UseGeometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L146) 的匹配结果仅适用于当前属性。按 [Vulkan 顶点输入寻址规则](https://docs.vulkan.org/spec/latest/chapters/fxvertex.html)，同一顶点的各逐顶点属性共用同一个 `vertexIndex`。本例从输入布局和授权即可判断必然越界，适用增量规格 68–73、104–111 和[设计 5](design.md#L86)。
  - [两条流的用例](../../../../build/d18-t05/b3/Combinations.cpp#L21)使用[同时读取两个属性的 VS](../../../../build/d18-t05/b3/Twin.vert)。两个 VB 各 64 字节，偏移 0，步长 8，均为逐顶点 RG32_FLOAT。R16 索引 0、1、2，基址 2。流 0 授权 `[16,40)` 只覆盖顶点 2–4，流 1 授权 `[40,64)` 只覆盖 5–7。任何索引都无法同时满足两条流。[实测](../../../../build/d18-t05/b3/Release-Combinations.log#L4)仍到达一次 DrawIndexed，零诊断，图归还成功。该分发已拦截，`native=0` 时没有像素读回。两条流均授权 `[16,40)` 时实绘为 10，流 1 改为 `[0,16)` 则已拒绝。
  - **交回 A**　针对直接索引绘制，核对各逐顶点属性可达编号集合是否有公共元素。空交集须在分发前拒绝。各流偏移、步长独立，实例属性不参与该交集。保留正负基址、合法切片和固定数量间接正例，实际索引内容仍由生产者保证。注释已明确当前匹配的单属性范围。

<a id="b4-cr-008"></a>

- **B4 复核与证据**　**未通过。** B3 的逐顶点双流反例已纠正。[原用例](../../../../build/d18-t05/b4/Release-Original.log#L4)中两条流没有共同顶点时分发为 0，归还失败。重放 [A4 的分段、异步长和混合输入](../../../../build/d18-t05/b4/Release-Extended.log#L4)，合法绘制读回 10，[页内间接绘制](../../../../build/d18-t05/b4/Release-Probe.log#L52)仍为 17。剩余缺口在 **两条逐实例流** 的间接绘制。
  - [Packet::Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L325) 在间接分支为每个实例属性各调用一次 `UseGeometry`，每次只传入一个字段。只有[逐顶点属性](../../../../RHI/Vulkan/CommandGraphics.cpp#L341)一起检查交集。当前[实例输入布局](../../../../RHI/Vulkan/Shader.cpp#L152)按实例取值，两条流共用同一个实例编号。参见 [Vulkan 顶点输入寻址规则](https://docs.vulkan.org/spec/latest/chapters/fxvertex.html)、增量规格 68–73、104–121、设计 5 和任务 5.5、6.4。
  - [用例](../../../../build/d18-t05/b4/More.cpp#L19)中，[VS](../../../../build/d18-t05/b4/Instances.vert) 同时读取两条 RG32_FLOAT 实例流。绑定偏移和属性偏移均为 0，步长 8。流 0 仅授权 `[16,24)` 即实例 2，流 1 仅授权 `[40,48)` 即实例 5。交集为空，任何非空绘制都无法同时满足两条流。无需读取 GPU 参数即可判定。实际固定记录均绘制一个实例，首实例为 2，参数偏移分别为 4 和 24。
  - **结果**　[Release](../../../../build/d18-t05/b4/Release-More.log#L4) 与 [Debug](../../../../build/d18-t05/b4/Debug-More.log#L182) 中，直接 Draw 拒绝该组合。DrawIndirect 和 DrawIndexedIndirect 各到达一次分发，零诊断且图归还成功。错误分发由钩子拦截，未送入驱动。两条流都授权 2，或流 1 乱序授权 5、2，三种绘制均实际读回 12。
  - **交回 A**　对间接绘制，将逐实例属性作为独立一组，按各自的偏移、步长和宽度求共同可达的实例编号。实例组与顶点组分别核对。实例交集为空时两种间接绘制均应零分发、归还失败且不得提交。保留上述合法控制组和 A4 的顶点、实例混合正例。具体非空记录选择哪个合法实例仍由生产者保证。已补注当前求交范围、区间推进及实例分支的实际行为。

<a id="b5-cr-008"></a>

- **B5 复核与证据**　**通过。** [Packet::Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L291) 将未知取址的顶点和实例属性分别收集到数组两端，再[按组调用 UseGeometry](../../../../RHI/Vulkan/CommandGraphics.cpp#L340)。各组内要存在所有属性都可读取的编号，两组之间无需共用编号。直接绘制仍按首项和数量核对确定区间。已对照[布局创建](../../../../RHI/Vulkan/Shader.cpp#L139)的展开上限和单流约束，每条原始声明只入组一次，两端相遇时无越界或未初始化元素读取。已补注该容量依据及分组语义。
  - **原反例**　独立重建 [B4 原例](../../../../build/d18-t05/b4/More.cpp#L19)。实例流分别仅授权 2 和 5 时，两种间接绘制均零分发且图归还失败。[Debug](../../../../build/d18-t05/b5/Debug-Original.log#L188) 和 [Release](../../../../build/d18-t05/b5/Release-Original.log#L8) 一致。共同授权 2、乱序授权 5 和 2 均实绘读回 12。
  - **扩展对照**　[DrawIndirect](../../../../build/d18-t05/b5/Release-Extended.log#L9) 和 [DrawIndexedIndirect](../../../../build/d18-t05/b5/Release-Extended.log#L22) 在互斥授权、相同字节对应不同编号、分段授权缺少实例 2 时均为零分发、零原生提交、零票据。不同步长和偏移、顶点 3–5 配合实例 2 都读回 12。[直接索引正负基址](../../../../build/d18-t05/b5/Release-Edges.log#L4)、[逐顶点双流](../../../../build/d18-t05/b5/Release-Combinations.log#L4)及[页内间接绘制](../../../../build/d18-t05/b5/Release-Probe.log#L52)保持原结果。
  - **B 独立补测**　[满容量用例](../../../../build/d18-t05/b5/Capacity.cpp)和[顶点着色器](../../../../build/d18-t05/b5/Capacity.vert)同时使用 13 个逐顶点属性和 3 个逐实例属性，填满 16 个位置。三条实例流分别授权 `{1,2}`、`{2,3}`、`{3,1}`，两两相交但无共同编号。两种间接绘制均拒绝，提交数及票据为 0。只给第三流补上实例 2 后，顶点 3–5 与实例 2 组合均实绘读回 12。[Debug](../../../../build/d18-t05/b5/Debug-Capacity.log#L183) · [Release](../../../../build/d18-t05/b5/Release-Capacity.log#L4)

### CR-009 [P1] 图授权被替换后，活动渲染域沿用旧附件权限

- **位置**　[CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp) 287–305 的 `CommitGraphUses`、`RevokeGraphUses`，及 [CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp) 60–103 的 `Render`。
- **依据**　增量规格 68–73、104–106 和 [ImmediateGraphics.hpp](../../../../RHI/ImmediateGraphics.hpp) 的 `CommitGraphUses`。替换后仅能使用本阶段授权。
- **问题**　几何先在上一批准备。当前录制授权整页几何和附件并 Draw，保持 rendering 开启，随后 `CommitUses({}, bufs)` 只保留缓冲授权，再以同一状态 Draw。第二次仍到达分发且归还成功。附件的 `Use` 只在开始作用域时调用。当前 [GraphExecutor](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L717) 主动 Revoke，能避开该例，直接接管接口仍会触发。[拦截记录](../../../../build/d18-t05/b1/Release.log#L28)
- **整改与验证要求**　在授权替换时使旧域失效，或逐次检查仍挂载的附件。复测保持同一管线及无新屏障的两次绘制，撤掉颜色或深度授权后第二次不得发出，保持相同授权时允许续画。
- [x] A 已整改并自检
- **A 修正与证据**　`CommitGraphUses` 替换授权时结束当前动态渲染域，下一次 Draw 从新授权核对全部附件。撤去所有附件或单独撤去深度后第二次均零分发。相同授权可续画两次并读回 17。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L115)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。`CommitGraphUses` 即使没有待发屏障也会结束当前渲染域。移除[全部附件](../../../../build/d18-t05/b2/Release-Extended.log#L40)或[仅深度](../../../../build/d18-t05/b2/Release-Extended.log#L56)均阻止第二次绘制，归还失败。完整重授后两次绘制实际读回 17。已核对阶段授权、候选和引用的不同寿命。

### CR-010 [P1] 未启用的 RT 命令在 Vulkan 包装内先解引用空对象

- **位置**　[ValidationCommandList.cpp](../../../../RHI/Validation/ValidationCommandList.cpp) 2201–2218 的 `SetRayTracingState`、[公共默认值](../../../../RHI/RHI.hpp#L4784) 和 [Vulkan 拒绝入口](../../../../RHI/Vulkan/CommandListExtra.cpp)。
- **依据**　增量规格 9–11、23–26，[Common 与 Validation](../../../specs/rhi-common-validation/spec.md) 的必需输入检查。T05 只需安全拒绝排除项。
- **问题**　源码确认。T05 开始可以创建 Vulkan 列表。在打开的包装 Graphics 列表上调用 `SetRayTracingState(RT::State{})`，GL 专用拦截不生效，队列类别检查通过，随后对缺省为空的 `shaderTable` 调用 `GetPipeline()`。在裸后端报告 Unsupported 前就会解引用空指针。未主动触发进程崩溃。
- **整改与验证要求**　在读取专用载荷前拒绝本 profile 未启用的命令，核对默认空状态、未支持的构建载荷与合法图形状态的交替调用。两配置均应可诊断、无崩溃、无扩展工作，无需实现 RT。
- [x] A 已整改并自检
- **A 修正与证据**　Validation 的 `RejectExtension` 在解释专用载荷前拒绝未启用的命令。空 RT 状态及空几何、实例构建均报告 Unsupported，直接与包装均继续建立合法图形状态并真实绘制，无扩展工作。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L123)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。核对 `RejectExtension` 在读取扩展载荷前返回，GL 路径仍使用原 profile 判断。[包装实测](../../../../build/d18-t05/b2/Release-Extended.log#L123)空 RT 状态及空 BLAS、TLAS 构建均给出诊断，其后可正常绘制。扩展拒绝边界说明与实现一致。

### CR-011 [P1] 异线程放弃列表与图池读取 unused 存在数据竞争

- **位置**　[CommandList.cpp](../../../../RHI/Vulkan/CommandList.cpp) 34–49 的 `Packet::~Packet`、[GraphicsResourceUse](../../../../RHI/ImmediateGraphics.hpp) 66–80、[GraphResourcePool.cpp](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp#L113) 113–167。
- **依据**　增量规格 61–64、199–216，设计 2、9 和 [Vulkan 设备借用合同](../../../../RHI/Vulkan.hpp)。允许异线程解除最后引用，观察由 owner 读取。
- **问题**　源码确认。关闭但未提交的列表最后引用可交给其它线程释放。析构在该线程向观察对象写普通 `bool unused`，池仍可在 owner 上独立读取同一观察的 `Pending`、`AwaitingSubmission` 或 `AcceptedUse`。双方没有同步关系，引用计数只保障对象寿命。A 的异线程已提交资源释放没有覆盖此交叉。未做竞态检测实跑。
- **整改与验证要求**　让弃用事实由 owner 发布，或为该事实和相关读取建立明确的同步关系。核对异线程放弃未提交列表与 owner 查询池的交错，确认未归还前不可复用，归还后沿用上次已接受状态，失效隔离不能标为未使用。
- [x] A 已整改并自检
- **A 修正与证据**　`GraphicsResourceUse::unused` 改为原子标记，异线程弃包与 owner 读取建立同步，失效隔离仍不置位。用真实 `GraphPoolEntry` 在工作线程解除关闭列表的最后引用时交错查询。释放前保持待提交，释放后不再 Pending 并返回先前已接受的观察。未使用竞态检测器。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L57)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。逐处核对 `unused` 的写入和 GraphPoolEntry 的读取。最后引用在工作线程释放时通过原子标记发布弃用，未把该标记用作完成票据。[真实池条目](../../../../build/d18-t05/b2/Release-Extended.log#L57)与 owner 查询交错后回到此前的已接受观察，未残留 pending。补注了字段的线程归属。未运行竞态检测器。

<a id="b2-cr-012"></a>
### CR-012 [P2] 图中仅采样 D32 的合并状态被当成附件请求拒绝

- **位置**　[GraphRanges.hpp](../../../../Engine/Renderer/RenderGraph/GraphRanges.hpp#L21)、[GraphExecutor.cpp](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L601)、[CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp) 37–46 和 [Texture.cpp](../../../../RHI/Vulkan/Texture.cpp) 128–147。
- **依据**　增量规格 99–102、设计 4、任务 6.4。仅采样深度与兼有只读深度附件的采样都须成立。
- **问题**　对 `isShaderResource=true`、`isRenderTarget=false` 的 D32 按图的 `SampledState(Depth)` 请求 `DepthRead | ShaderResource`，只授权深度采样。`ValidImageState` 要求 DepthRead 必须具备附件角色，首错为 `RequestGraphTexture unsupported texture state`，归还失败。A 的 pairs 用的是具备附件角色的 D32。[定向检查](../../../../build/d18-t05/b1/Release.log#L12)
- **整改与验证要求**　保留图的用途与权限分离。仅采样图像采用与其描述符匹配的采样布局，不能因此授予深度附件权限。按实际图输入验证单独采样、只读附件兼采样和可写反馈拒绝。
- [x] A 已整改并自检
- **A 修正与证据**　图接管时仅采样 D32 的组合请求归一到采样用途，独立授权不变。按图执行器的状态和授权组合实绘，仅采样、只读附件兼采样均得到 191，可写反馈在绘制前拒绝。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L67)
- **A3 修正与证据**　[TextureState](../../../../RHI/Vulkan/CommandStates.cpp) 将图声明的组合状态完整交给 tracker，仅按实际角色核对采样能力。[Describe](../../../../RHI/Vulkan/Synchronization.cpp) 在无附件的 D32 上仅生成采样读取与匹配的布局。实际图执行器在同一列表连续运行两图，有无附件角色两组的图尾、查询及关闭后的接受观察均为 1120，均成功提交并完成。采样像素仍为 191，写反馈仍拒绝。[两图交接](../../../../build/d18-t05/a3/a3-Release-Edges.log#L21) · [实际采样](../../../../build/d18-t05/a3/a3-Release-Probe.log#L67)
- **A4 修正与证据**　[AccessState](../../../../RHI/Vulkan/Texture.hpp) 分开无附件 D32 的实际采样权限与图的深度标记。[TextureState](../../../../RHI/Vulkan/CommandStates.cpp) 先核对永久权限，再按显式状态登记交接。[提交前用途摘要](../../../../RHI/Vulkan/Synchronization.cpp)与原生访问使用相同的实际用途。普通、待发布、已接受三组均进入采样回调并提交，图尾与查询均为 96。待发布、已接受与同批前项声明时也验证了 final 为 1120。纯深度附件、真实附件冲突、复制写及颜色图误用仍拒绝。原两图交接与 191 像素对照通过。[永久与批次](../../../../build/d18-t05/a4/a4-Release-Combinations.log#L18) · [拒绝](../../../../build/d18-t05/a4/a4-Release-Combinations.log#L57) · [两图](../../../../build/d18-t05/a4/a4-Release-Edges.log#L25) · [采样](../../../../build/d18-t05/a4/a4-Release-Probe.log#L67)
- [x] B 已复核通过
- **B 复核与证据**　B2 **未通过。** [仅采样与只读附件兼采样](../../../../build/d18-t05/b2/Release-Extended.log#L67)均可读回 191，写反馈拒绝。实际执行两张图时，第一张图返回的状态不能用作第二张图的入口。
  - [TextureState](../../../../RHI/Vulkan/CommandStates.cpp#L44) 在进入 tracker 前抹去 `DepthRead`，连图尾也受影响。[GraphExecutor](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L740)按导入的 `final` 提交并[交付状态](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L766)，下一次[导入](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L185)精确核对前态。参见[图交接合同](../../../specs/render-graph-execution/spec.md#L90)和 [Runtime 的深度边界](../../../../Runtime/Frame.cpp#L152)。
  - [两图用例](../../../../build/d18-t05/b2/Edges.cpp#L67)在同一已打开列表上初始化无初态恢复的 D32，第一张图从 Common 导入、采样并以 `SampledState(Depth)` 导出。第二张图用同一状态导入同一对象，中间没有 Close。[实测](../../../../build/d18-t05/b2/Release-Edges.log#L17)仅采样时 `graphTailState=1120`，查询为 96，第二图直接返回 `StateMismatch`。仅将 `isRenderTarget` 改为 true，两图均为 1120 并成功。
  - **交回 A**　使公开状态、图尾和下次导入一致，保持[描述符匹配的采样布局](../../../../RHI/Vulkan/Synchronization.cpp#L145)和独立的附件授权。两组两图都应成功，继续拒绝写反馈。注释已说明当前归一化影响 tracker 的位置。

<a id="b3-cr-012"></a>

- **B3 复核与证据**　**未通过。** [原两图交接](../../../../build/d18-t05/b3/Release-Edges.log#L13)及[关闭后的接受观察](../../../../build/d18-t05/b3/Release-Strengthened.log#L21)均为 1120。仅采样、只读附件兼采样[均读回 191](../../../../build/d18-t05/b3/Release-Extended.log#L67)，写反馈拒绝。追加对照确认仅采样 D32 已设永久 `ShaderResource` 时，A3 在图中拒绝相同的采样读取。
  - [用例](../../../../build/d18-t05/b3/Combinations.cpp#L60)先上传无附件角色的 D32。图的 entry 和 final 均为 `ShaderResource`（96），只声明 Sampled，另用独立缓冲的读回根确保该 Pass 存活。[图计划](../../../../Engine/Renderer/RenderGraph/GraphPlanUses.cpp#L210)按深度采样请求 1120，实际[采样授权](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp#L605)仅为 96。图没有深度附件或写请求。
  - [A2 对照](../../../../build/d18-t05/b3/Release-Control.log#L7)在普通、待发布永久、已接受永久三组均执行回调并提交。[A3](../../../../build/d18-t05/b3/Release-Combinations.log#L8)普通组成功，永久两组在 `GraphExec.Uses` 失败，均为零票据。已接受组明确报告 `required=0x460 present=0x60`。直接将永久用途声明为 1120 又在[无附件角色时被拒](../../../../build/d18-t05/b3/Release-Combinations.log#L16)，有附件角色时成功。
  - [TextureState](../../../../RHI/Vulkan/CommandStates.cpp#L42) 只在检查创建角色时移除深度读位，完整状态到达 [Common 永久状态检查](../../../../RHI/Common/StateTracking.cpp#L489)。物理访问在 [Describe](../../../../RHI/Vulkan/Synchronization.cpp#L73) 才去掉附加位。还须核对[批次衔接](../../../../RHI/Vulkan/Synchronization.cpp#L271)使用的用途摘要。依据增量规格 49–59、99–102、[架构的深度采样约定](../../../../Docs/Architecture/RHI.md#depth-read)和[永久状态合同](../../../specs/rhi-common-validation/spec.md#L146)。
  - **交回 A**　使无附件 D32 的永久采样约束与图的采样标记相容，保持图尾按显式 final 交付。三组均应能进入回调并提交，继续验证 final 为 1120 的两图交接。不得放宽真实附件、写入或其它资源的永久冲突检查。注释已区分创建角色、跟踪状态和原生访问。

<a id="b4-cr-012"></a>

- **B4 复核与证据**　**通过。** [AccessState](../../../../RHI/Vulkan/Texture.hpp#L79) 仅在无附件 D32 的采样组合中移除附加深度读位。[永久声明和请求](../../../../RHI/Vulkan/CommandStates.cpp#L55)、[批前冲突检查](../../../../RHI/Vulkan/Synchronization.cpp#L268)与[实际依赖](../../../../RHI/Vulkan/Synchronization.cpp#L452)使用一致的访问位，图尾保留公开状态。[原用例](../../../../build/d18-t05/b4/Release-Original.log#L9)三组均进入回调并提交。[扩展对照](../../../../build/d18-t05/b4/Release-Extended.log#L16)覆盖 final 96、1120、同批前项及保持初态，真实附件与不兼容写入[仍被拒绝](../../../../build/d18-t05/b4/Release-Extended.log#L57)。B 另用[实际绘制](../../../../build/d18-t05/b4/More.cpp#L73)核对待发布和已接受的永久采样，均[读回 191](../../../../build/d18-t05/b4/Release-More.log#L14)，完成观察为 1120。已补充状态映射与永久约束的说明。

### CR-013 [P2] 计算阶段无法使用图已授权的结构化表绑定

- **位置**　[PassResources.cpp](../../../../Engine/Renderer/RenderGraph/PassResources.cpp#L248)、[CommandBindings.cpp](../../../../RHI/Vulkan/CommandBindings.cpp) 185–186、242–246 和 [Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 309–333。
- **依据**　增量规格 68–73、设计 4 和 [ReadIndexedRows](../../../../Engine/Renderer/RenderGraph/RenderGraph.hpp#L133)。索引行的内容读取与完整结构化 SRV 的绑定范围分开。
- **问题**　源码确认。导入已初始化的表，步长 16，`rows=[16,32)`、`binding=[0,256)`。CS 的只读结构化 SRV 走 `NonPixelShaderResource`，整表不能通过行范围判断，而 `indexedBinding` 分支只接受精确的 `ShaderResource`，导致合法绑定被拒。图形路径即使命中也把整个绑定记成真实读取。[反射分类](../../../../RHI/Spirv/Reflection.cpp#L427)和 [GL 按行记录](../../../../RHI/OpenGL/CommandListState.cpp#L386) 可作对照。未新增 CS 实跑。
- **整改与验证要求**　按真实结构化 SRV 角色匹配完整绑定，支持计算读取，保留各声明行的访问范围。正例验证完整绑定读取指定行，反例验证错误表范围、扩大复制与写入仍被拒绝。
- [x] A 已整改并自检
- **A 修正与证据**　`ReadStructured` 只在结构化 SRV 上匹配 indexedBinding，计算和图形按实际阶段核对各行。256 字节绑定的计算只为偏移 16 和 48 的两段各 16 字节建立读取依赖，结果为 911。错误表范围、扩展复制和写入均被拒。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L65)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。`ReadStructured` 分开处理普通范围和精确匹配的索引表，后者逐行检查偏移、步长和容量。实跑 256 字节表，偏移 16 和 48 的两段读取各 16 字节，[CS 结果为 911](../../../../build/d18-t05/b2/Release-Extended.log#L65)。错误表范围、额外复制和写入均拒绝。补充行地址与描述符基准的区别。

<a id="b2-cr-014"></a>
### CR-014 [P2] 底层 Open 失败后包装仍占用即时录制资格

- **位置**　[ValidationCommandList.cpp](../../../../RHI/Validation/ValidationCommandList.cpp) 279–362、[CommandList.cpp](../../../../RHI/Vulkan/CommandList.cpp) 182–243 和 [ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) 3561–3640。
- **依据**　增量规格 13–21，设计 2、任务 1.3–1.4。失败的打开操作不应占住后续列表或制造可提交的关闭包。
- **问题**　先打开同设备裸即时列表，再从包装打开 P。底层因重叠拒绝，但包装仍保留 claim 并写入 Open。释放裸列表后保持 P 存活，打开另一包装列表仍报重叠，无法取得命令缓冲。纯裸设备对照立即可用。类似地，包装在底层关闭失败时仍直接写 Closed。[包装](../../../../build/d18-t05/b1/Release.log#L52)与[裸设备](../../../../build/d18-t05/b1/Release.log#L15)
- **整改与验证要求**　让 Vulkan 包装依据物理录制结果确认生命周期，打开失败立即退还本次 claim。检查混合入口、容量不足后释放一个槽及关闭失败，纠正后应可正常打开，整批预检拒绝仍须保留合法首项。
- [x] A 已整改并自检
- **A 修正与证据**　包装在 `Open` 后确认有效物理包，失败立即交还本次 claim，`Close` 仅确认有效关闭包。混合入口、128 份容量用满时保持失败列表存活，解除冲突后另一列表可打开。计时未配对导致 Close 失败，不能提交且可重开。Limits 另验异设备尾项拒绝后合法首项重试。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L97)
- **A3 修正与证据**　[包装列表](../../../../RHI/Validation/ValidationCommandList.cpp) 确认底层已离开 Open 后才释放占用，重开被拒时保留有效 Closed。多层包装向上报告已确认的阶段，向下传递常量失效。非 owner 线程串行尝试 Close 或重开均报错，原 owner 分别提交成功且无剩余占用。双层包装、前缀失败后重试、无效 Close 后重开及错误常量后的弃包通过。原混合入口和录制额度已满的反例同样通过。[线程及嵌套](../../../../build/d18-t05/a3/a3-Release-Edges.log#L57) · [失败恢复](../../../../build/d18-t05/a3/a3-Release-Edges.log#L69) · [额度与重开](../../../../build/d18-t05/a3/a3-Release-Probe.log#L61)
- [x] B 已复核通过
- **B 复核与证据**　B2 **未通过。** [混合入口](../../../../build/d18-t05/b2/Release-Extended.log#L23)、[容量与无效关闭包](../../../../build/d18-t05/b2/Release-Extended.log#L61)已恢复。[A2 Limits](../../../../build/d18-t05/a2/a2-Release-Limits.log#L23) 也覆盖了异设备尾项拒绝后的重试。仍存在操作被拒后，包装遗失已有合法录制的情况，违反增量规格 11–21、设计 2。
  - [包装 Open](../../../../RHI/Validation/ValidationCommandList.cpp#L322) 只查是否有有效打开包，[Close](../../../../RHI/Validation/ValidationCommandList.cpp#L369) 先释放包装占用，再查是否有有效关闭包。另一种状态仍存活时也会写成 Initial。[Vulkan 入口](../../../../RHI/Vulkan/CommandList.cpp#L211)和[关闭入口](../../../../RHI/Vulkan/CommandList.cpp#L248)在错误线程上原样返回。
  - [串行对照](../../../../build/d18-t05/b2/Edges.cpp#L96)由 owner 打开即时列表，工作线程尝试 Close 并退出，owner 再关闭和提交。另用已关闭的非即时列表，让工作线程尝试 Open 后再由 owner 提交。[裸列表](../../../../build/d18-t05/b2/Release-Edges.log#L22)均拒绝错误线程且原工作可提交。[包装列表](../../../../build/d18-t05/b2/Release-Edges.log#L46)两次均为零票据，第一例底层即时资格仍被占用。无并发调用。
  - 同一结果查询也影响重复包装。[工厂](../../../../RHI/Validation/ValidationDevice.cpp#L743)允许在已包装设备外再建一层，内层 [CommandListWrapper](../../../../RHI/Validation/ValidationBackend.hpp#L261)沿用[默认回答](../../../../RHI/ImmediateGraphics.hpp#L115)。[正常 owner 操作](../../../../build/d18-t05/b2/Release-Edges.log#L52)已打开底层却无法关闭或提交。
  - **交回 A**　区分拒绝且原状态未变、确无可用包、有效状态转换。保留原有资格和可提交工作。重复包装应能传递物理状态，若明确不支持则须在占用前拒绝。保留未配对计时导致的无效 Close 可重开正例。已补充状态查询的语义及包装占用边界。
- **B3 复核与证据**　**通过。** [包装 Open](../../../../RHI/Validation/ValidationCommandList.cpp#L344) 保留被拒绝重开后的 Closed，[Close](../../../../RHI/Validation/ValidationCommandList.cpp#L385) 在物理包仍打开时保留本层占用。核对[嵌套状态查询](../../../../RHI/Validation/ValidationBackend.hpp#L273)和[整批预检后的恢复](../../../../RHI/Validation/ValidationDevice.cpp#L3644)。[原反例](../../../../build/d18-t05/b3/Release-Edges.log#L36) 中错误线程的两次尝试均获拒，owner 可提交原包，双层包装提交后占用归零。[嵌套重试、错误常量与失效关闭](../../../../build/d18-t05/b3/Release-Strengthened.log#L57)、[额度释放与重开](../../../../build/d18-t05/b3/Release-Extended.log#L136)均通过。已补充逐层资格、失效传递及重试条件。

### CR-015 [P2] 同一写入对同一读取域重复发出屏障

- **位置**　[Access.hpp](../../../../RHI/Vulkan/Access.hpp) 的 `Access`、[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp) 43–60、139–147、187–212。
- **依据**　设计 4、任务 3.2–3.4 和 [架构 7.5](../../../../Docs/Architecture/RHI.md#barriers)。跟踪已可见的消费域，同时保留对其它域的未满足依赖。
- **问题**　同包向普通缓冲 `[0,4)` 写一次，连续两次读该区间，分别复制到目标 `[0,4)` 和 `[16,20)`。无中间写且目标互不相交，首次和重复读取各发出一次 barrier。`Advance` 累加读域却保持 `writes=true`，`Emit` 无法识别已经满足的读取。A 的只读对照在下一包开始计数，未覆盖同包写后重复读。[计数](../../../../build/d18-t05/b1/Release.log#L13)
- **整改与验证要求**　记录已满足的读取域或等效事实。首次读保留依赖，同域重复读不新增屏障，切换读取域、布局或再写时仍按实际依赖处理。以调用次序和结果验证，不据此推断帧耗时。
- [x] A 已整改并自检
- **A 修正与证据**　`Access` 单独记录已满足的读取域，写入或布局转换重新确定可见范围，未发出的 UAV 依赖不记为已满足。同一写入两次复制读的新增屏障依次为 1 和 0，两处均读回 42。结构化表从 Shader 读转传输读仍有一次依赖。[A2 回执](../../../../build/d18-t05/a2/a2-Release-Probe.log#L21)
- [x] B 已复核通过
- **B 复核与证据**　B2 通过。复查 `reads` 在入口需求、尾部历史、写入、布局变化和 UAV 免排序分支的传递。[同域复读](../../../../build/d18-t05/b2/Release-Extended.log#L21)新增屏障为 1、0，[两个读回值](../../../../build/d18-t05/a2/Probe.cpp#L267)均为 42。切换至[传输读域](../../../../build/d18-t05/b2/Release-Extended.log#L65)仍有一次依赖。已补注可见性复用与失效条件。

<a id="b3-cr-016"></a>
### CR-016 [P2] 同一缓冲的不重叠复制在图和显式模式中被拒绝

- **位置**　[GraphRanges.hpp](../../../../Engine/Renderer/RenderGraph/GraphRanges.hpp#L34)、[GraphExecutionStates.cpp](../../../../Engine/Renderer/RenderGraph/GraphExecutionStates.cpp#L115)、[CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp#L74) 的 `BufferState`、[Buffer.cpp](../../../../RHI/Vulkan/Buffer.cpp#L100) 的 `ValidBufferState` 和 [CommandBuffers.cpp](../../../../RHI/Vulkan/CommandBuffers.cpp#L186) 的 `CopyBuffer`。
- **依据**　增量规格 68–73、123–136，设计 4、任务 4.1 和 6.3–6.4。[图执行合同](../../../specs/render-graph-execution/spec.md#L54)要求按整缓冲合并相容状态，按精确字节执行。图明确允许 `CopySource | CopyDest`。源与目标的实际区间仍须分开授权并拒绝重叠。
- **问题**　[用例](../../../../build/d18-t05/b3/Combinations.cpp#L99)将 16 字节缓冲的 `[0,4)` 复制到自身 `[8,12)`。[Automatic](../../../../build/d18-t05/b3/Release-Combinations.log#L20) 提交后读回 37、2、37、4。显式请求 `CopySource | CopyDest` 时被判为不支持。图用同一导入缓冲的旧版本作源、新版本作目标，并导出目标范围。编译通过，执行器[提交整缓冲联合状态](../../../../Engine/Renderer/RenderGraph/GraphExecutionStates.cpp#L149)时却被拒，未进入复制回调，票据为 0。该组合在 [A2 对照](../../../../build/d18-t05/b3/Release-Control.log#L17)也失败。拒绝发生在 CR-005 的请求分组之前，单独登记。
- **整改与验证要求**　区分显式交付的联合复制用途与顺序请求的隐式合并。使合法的非重叠自复制在三种模式均读回上述四个值，保留两侧哨兵。重叠、缺任一端权限、永久只读后写入仍须拒绝。回归 CR-005，避免改变写转读和 Close 恢复语义。
- [x] A 已整改并自检
- **A4 修正与证据**　[BufferState](../../../../RHI/Vulkan/CommandStates.cpp) 允许普通设备缓冲在一次显式请求中同时提供复制源与目标用途，初态、永久声明和连续请求的合并规则不变。沿用 [CopyBuffer](../../../../RHI/Vulkan/CommandBuffers.cpp) 的重叠检查与逐端授权。Automatic、Explicit、GraphManaged 均将 `[0,4)` 复制到 `[8,12)`，读回 37、2、37、4。缺源、缺目标、重叠、永久只读及顺序请求均在原生复制前拒绝。CR-005 交错请求、写转读及 Close 恢复回归通过。[三种模式](../../../../build/d18-t05/a4/a4-Release-Combinations.log#L33) · [拒绝](../../../../build/d18-t05/a4/a4-Release-Combinations.log#L44) · [CR-005](../../../../build/d18-t05/a4/a4-Release-Edges.log#L18)
- [x] B 已复核通过
- **B 复核与证据**　B3 首次登记。Debug 和 Release、两卡、两入口结果一致，见[本轮回执](#b3-evidence)。待 A 修正后独立复核。

<a id="b4-cr-016"></a>

- **B4 复核与证据**　**通过。** [BufferState](../../../../RHI/Vulkan/CommandStates.cpp#L81) 限定普通设备缓冲一次请求联合复制用途，前态、永久声明及分次请求继续按原规则处理。重放 [B3 原用例](../../../../build/d18-t05/b4/Release-Original.log#L17)，Automatic、Explicit 和实际图执行器均成功提交，三个模式读回 37、2、37、4，哨兵保持。缺源或目标授权、区间重叠、永久只读及顺序状态切换均[在原生复制前拒绝](../../../../build/d18-t05/b4/Release-Extended.log#L36)。[交错读与组边界](../../../../build/d18-t05/b4/Release-Edges.log#L18)和 [Close 恢复](../../../../build/d18-t05/b4/Release-Probe.log#L16)仍通过。已说明联合请求和逐端授权的职责。

## B 的注释覆盖

B1 通读并补注 30 份第一方 C++、头文件和 CMake 文件，保留上游许可及已有有效说明。B2 对照清单和实际差异，核对 19 份未变文件，通读 11 份整改源码与头文件并更新注释，另核对 RHI/README.md。B3 对照 A3 与 B2 摘要，复查 8 份改动源码和头文件，核对 24 份未变文件及更新的 RHI 说明。新增的两个头文件已纳入覆盖。B4 核对 28 份未变文件与 RHI 说明，通读并更新本次变动的 4 份源码和头文件注释。B5 核对 31 份未变文件、RHI 使用说明和完整的 CommandGraphics.cpp，补充了数组容量、输入频率分组和有效区间的说明。下表中未标目录的文件位于 [RHI/Vulkan](../../../../RHI/Vulkan)。相关缺陷以本单为准，注释不预先承诺整改结果。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [Vulkan.hpp](../../../../RHI/Vulkan.hpp)、Profile.cpp、Device.hpp/.cpp、Window.hpp、[VulkanDeviceHost.cpp](../../../../Platform/VulkanDeviceHost.cpp) | 装配线程、设备分发、时间线和宿主归属 | 区分原生借用、接受、丢失与可重试停机 | 查询链、可选计时入口、RHI 收拢及交换链独立退休 | 窗口呈现信号接入留 T06 |
| CommandList.hpp/.cpp、Queue.hpp/.cpp | 逻辑列表、物理包、衔接缓冲和在途队列 | 打开资格、弃用、失败包与无票据隔离 | 整批准备、一次提交、元数据发布、按前缀回收 | CR-005、014 复核通过 |
| Access.hpp、Synchronization.cpp、CommandStates.cpp、[ImmediateGraphics.hpp](../../../../RHI/ImmediateGraphics.hpp) | 抽象状态、实际范围及执行器接管 | 声明与请求、用途授权、观察对象、归还 | 拆分区间、首用布局、批内末态与图读回资格 | CR-012、016 复核通过 |
| Buffer.hpp/.cpp、Texture.hpp/.cpp、CommandBuffers.cpp、CommandTextures.cpp | 主机借用、上传、版本与纹理复制 | 字节、层、mip、行距和失败输出 | 版本归还、缓存维护、域外传输、逐级过滤 | 已核对永久采样与自复制 |
| CommandBindings.cpp、CommandGraphics.cpp、Framebuffer.cpp、Pipeline.hpp | 管线候选、集合、动态渲染和附件借用 | 动态常量、几何偏移、执行资格和读写反馈 | 稀疏集合映射、区域转换、索引单位和作用域 | CR-008 复核通过，顶点和实例分别求交 |
| Queries.cpp | 队列事件和双端时间戳 | 空快照、有限等待、配对与未解析代 | 先验本代完成，再查可用性并按有效位宽换算 | 保留能力缺失与受控回绕限制 |
| [ValidationCommandList.cpp](../../../../RHI/Validation/ValidationCommandList.cpp)、[ValidationDevice.cpp](../../../../RHI/Validation/ValidationDevice.cpp) | 包装阶段、公开输入与底层分工 | 图接管、候选失效、直接与包装归属 | 预检、解包及依据物理包恢复 Closed | CR-014 复核通过 |
| [Common/StateTracking.hpp](../../../../RHI/Common/StateTracking.hpp) | 录制状态、待决依赖和持久元数据 | 请求、恢复、清表、发布与放弃 | 缓冲表单独清空，保留纹理转换和永久声明 | CR-005、012、016 复核通过 |
| [ValidationBackend.hpp](../../../../RHI/Validation/ValidationBackend.hpp) | 公共输入检查、设备与列表包装 | 分层占用、Open、Closed、常量失效 | 逐层确认物理阶段，预检拒绝后保留可用包 | CR-014 复核通过 |
| CommandListExtra.cpp、Unsupported.cpp、CMakeLists.txt | 不支持项分工和正式目标 | 明确拒绝与原生分发边界 | 统一静态目标、私有依赖和无测试接入 | CR-010 已核对，无剩余缺口 |

## 本轮验收与留存

<a id="b5-evidence"></a>
### B5 · A5 独立复核与签收

- **结论**　2026-12-13，B 签收 D18-T05 本次 change 的代码正确性与注释可读性。CR-008 通过，保留其余 15 项通过结论。CR-001 至 CR-016 全部关闭，无待整改项。任务 9.3 已完成。A 的第 10 组最终验证、同步和归档仍待执行。
- **签收版本**　分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，无暂存改动，18 份未跟踪文件已核对。以 [A5 清单](../../../../build/d18-t05/a5/handoff.json)（SHA-256 `76c098848568d053da801b10633d35f37bbb15bed7070f19156e3c8a2fb56039`）为基准，源码以 [B5 补注后摘要](../../../../build/d18-t05/b5/annotations.json)（SHA-256 `25cdab9f080d1cd80a721c1ef7dfb7e714243075569854aaa7227fb58966ebb4`）覆盖同名 32 项。RHI/README.md 和 5 份参考文件沿用 A5。签收范围包含工作区未提交的实现。
- **差异与留存**　补注前两次运行 `python -B build/d18-t05/a5/Candidate.py`，均匹配 33 份实现和说明、5 份参考、38 份输入、72 份产物与链接图、19 份回执。[A5 副本](../../../../build/d18-t05/b5/A5)保留实跑时的源码与交接。B5 仅修改 CommandGraphics.cpp 的注释，补注后该文件 SHA-256 为 `d5f09512e9a0548b849d619668953eb79ca4ab1b7274451a18f4ba2297424b44`。逐字核对有效语句、指令、宏续行及换行格式，未改变行为。A5 清单中的旧源码摘要只适用于补注前。
- **实跑**　[独立工程](../../../../build/d18-t05/b5/CMakeLists.txt)使用 A5 的头文件和对应配置库。核对链接图中的 Vulkan 命令、队列、同步、Validation、Common 及相关图编译执行对象。A5 五个程序的重放结果与原回执一致，比较时排除加载器输出、诊断行和计时耗时，拒绝用例单独核对分发与提交。日志前缀表示用例来源。

| 目标 | Debug | Release | 观察 |
|---|---|---|---|
| Original · [B4 原反例](../../../../build/d18-t05/b4/More.cpp) | [回执](../../../../build/d18-t05/b5/Debug-Original.log) | [回执](../../../../build/d18-t05/b5/Release-Original.log) | 互斥实例授权拒绝，合法实例读回 12 |
| Extended · [A5 扩展例](../../../../build/d18-t05/a5/More.cpp) | [回执](../../../../build/d18-t05/b5/Debug-Extended.log) | [回执](../../../../build/d18-t05/b5/Release-Extended.log) | 分段、偏移、步长、混合频率、拒绝提交、永久采样 |
| Capacity · [B5 满容量对照](../../../../build/d18-t05/b5/Capacity.cpp) | [回执](../../../../build/d18-t05/b5/Debug-Capacity.log) | [回执](../../../../build/d18-t05/b5/Release-Capacity.log) | 16 个属性和三条实例流的共同编号 |
| Combinations · A4 | [回执](../../../../build/d18-t05/b5/Debug-Combinations.log) | [回执](../../../../build/d18-t05/b5/Release-Combinations.log) | 共同顶点、深度图交接、非重叠自复制 |
| Edges · A3 | [回执](../../../../build/d18-t05/b5/Debug-Edges.log) | [回执](../../../../build/d18-t05/b5/Release-Edges.log) | 基址、状态分组、跨图交接和包装生命周期 |
| Probe · A2 | [回执](../../../../build/d18-t05/b5/Debug-Probe.log) | [回执](../../../../build/d18-t05/b5/Release-Probe.log) | 间接绘制、传输、常量、依赖与授权替换 |
| Work · A1 | [回执](../../../../build/d18-t05/b5/Debug-Work.log) | [回执](../../../../build/d18-t05/b5/Release-Work.log) | 实际图执行、跨批同步、读回、查询和退休 |

- **复验入口**　仓库根用 `glslangValidator -V --target-env vulkan1.1 build/d18-t05/b5/Capacity.vert -o build/d18-t05/b5/Capacity.vert.spv` 准备补测输入。用 `cmake -S build/d18-t05/b5 -B build/d18-t05/b5/out -G "Visual Studio 17 2022" -A x64` 配置，按配置构建上表目标，运行 `build/d18-t05/b5/out/<配置>/<目标>.exe test`。复验使用独立输出并保留原件。[65 项输入、产物与回执摘要](../../../../build/d18-t05/b5/proof.json) SHA-256 `a7e0e43c155bdec14b79be29c368ecf32dbc26406779f325d65b7e940e326364`。
- **环境与限制**　Intel 101.6129 与 NVIDIA 621.01，族 0，两种配置均覆盖裸设备和 Validation。Debug 实际加载 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，Release 未请求原生层。14 次运行均退出 0，未见 VUID、同步危险或层错误和警告。问题绘制在驱动前拦截，合法正例实际提交并读回。参数记录内部数据仍由生产者保证。两卡均选 coherent 内存，非 coherent 与设备丢失仅有受控证据。RGB32_FLOAT 仅 Intel 支持本例。本轮未另跑独立 Limits、窗口、GL、编辑器或竞态检测器。T06 整帧、产品呈现和性能不在签收范围。
- **后续**　由 A 按[任务 10](tasks.md#L69)核对签收输入、保留本单原件、最终验证后再同步和归档。行为或构建输入变化须交 B 复核受影响部分。归档成功前保留本单。

<a id="b4-evidence"></a>
### B4 · A4 独立复核

- **结论**　2026-12-13，代码未通过，注释可读性通过。保留先前 13 项通过结论，新增通过 CR-012、016。16 项中通过 15 项，仅 [CR-008](#b4-cr-008) 交回 A。9.3 未签收，第 10 组保持待办。
- **版本**　补注前两次执行 `python -B build/d18-t05/a4/Candidate.py`，均匹配上表的 A4 清单。核对基准、空暂存区、18 份未跟踪文件、33 份源码和说明、5 份参考、35 份输入、68 份产物及链接图、17 份回执。保留 [A4 源码和交接副本](../../../../build/d18-t05/b4/A4)。以下 B4 源码行号对应本轮补注后的工作区。
- **独立实跑**　使用[独立工程](../../../../build/d18-t05/b4/CMakeLists.txt)及 A4 各配置的已核验库，核对链接图中的 Common、Validation、Vulkan 和相关图编译、执行对象。原探针输出前缀标识用例来源。四个重建的 A4 检查程序与对应回执的结果一致，比对时排除加载器输出、诊断行和计时耗时。负例另核对首错、分发计数和归还状态。

| 目标及输入 | Debug | Release | 核对内容 |
|---|---|---|---|
| Original · [B3 原始组合](../../../../build/d18-t05/b3/Combinations.cpp) | [回执](../../../../build/d18-t05/b4/Debug-Original.log) | [回执](../../../../build/d18-t05/b4/Release-Original.log) | 三项原反例均纠正 |
| Extended · [A4 扩展组合](../../../../build/d18-t05/a4/Combinations.cpp) | [回执](../../../../build/d18-t05/b4/Debug-Extended.log) | [回执](../../../../build/d18-t05/b4/Release-Extended.log) | 多段授权、永久状态、复制两端及拒绝对照 |
| Edges · [A3 组合](../../../../build/d18-t05/a3/Edges.cpp) | [回执](../../../../build/d18-t05/b4/Debug-Edges.log) | [回执](../../../../build/d18-t05/b4/Release-Edges.log) | 基址、请求分组、两图交接、包装状态 |
| Probe · [A2 扩展例](../../../../build/d18-t05/a2/Probe.cpp) | [回执](../../../../build/d18-t05/b4/Debug-Probe.log) | [回执](../../../../build/d18-t05/b4/Release-Probe.log) | 原传输、依赖、动态常量、授权和生命周期回归 |
| Work · [执行链](../../../../build/d18-t05/Work.cpp) | [回执](../../../../build/d18-t05/b4/Debug-Work.log) | [回执](../../../../build/d18-t05/b4/Release-Work.log) | 真实图执行、提交、读回、退休和受控失效 |
| More · [B4 追加对照](../../../../build/d18-t05/b4/More.cpp) | [回执](../../../../build/d18-t05/b4/Debug-More.log) | [回执](../../../../build/d18-t05/b4/Release-More.log) | 永久 D32 实绘通过，两种间接绘制仍放行互斥的实例授权 |

- **环境与限制**　两配置均覆盖 Intel 101.6129、NVIDIA 621.01、族 0 的直接和 Validation 入口。Debug 加载 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，Release 未请求原生层。12 份回执均退出 0，未见 VUID、同步危险或层错误和警告。退出 0 表示探针完成。More 的问题绘制在原生入口前拦截，`native=0` 的像素栏没有读回含义。未另跑独立 Limits、窗口、GL、编辑器或竞态检测器。两卡实际内存均为 coherent，非 coherent 和设备丢失仅有受控证据。未评估 T06 整帧、呈现接线或性能。
- **复验入口**　仓库根执行 `glslangValidator -V --target-env vulkan1.1 build/d18-t05/b4/Instances.vert -o build/d18-t05/b4/Instances.vert.spv` 和 `cmake -S build/d18-t05/b4 -B build/d18-t05/b4/out -G "Visual Studio 17 2022" -A x64`，按配置构建上表目标，再执行 `build/d18-t05/b4/out/<配置>/<目标>.exe test`。工程固定链接 A4，后续用独立目录和新库保留原件。[57 项输入、产物及回执摘要](../../../../build/d18-t05/b4/proof.json) SHA-256 `c16724aad72f56eb5e0abbdeb4caa4007dfe3bbed47c4d808cdcb5b620643e43`。
- **注释与交接**　[32 份补注后摘要](../../../../build/d18-t05/b4/annotations.json) SHA-256 `912c2f0a9f74ba35e460df74111628ef78af3b2234496bb506852fb8248ab5f5`。相对 A4 仅 4 份注释变化，确认有效语句、指令、续行和换行格式不变。A4 哈希对应补注前输入。请 A 保留补注，沿 CR-008 更新修正与自检，交维护者调度下一次复核。

<a id="b3-evidence"></a>
### B3 · A3 独立复核

- **结论**　2026-12-13，代码未通过，注释可读性通过。B2 的 11 项通过结论保留，本轮通过 CR-005、014。CR-008、012 继续整改，另登记 CR-016。共 16 项，通过 13 项，待整改 3 项。9.3 未签收，第 10 组保持待办。
- **候选**　补注前两次运行 `python -B build/d18-t05/a3/Candidate.py`，均匹配上表 A3 清单。确认基准、暂存区、18 个未跟踪文件、33 份源码及说明、5 份参考、41 份输入、88 份产物及链接图和 21 份回执。保存 [A3 补注前副本](../../../../build/d18-t05/b3/A3)。A3 相对 B2 改动 8 份 C++ 或头文件和 RHI/README.md。
- **独立实跑**　从[单独工程](../../../../build/d18-t05/b3/CMakeLists.txt)按配置链接 A3 的库。核对链接图中的 Common、Validation、Vulkan 命令、队列、同步和所用图编译执行对象。每个配置下，Extended 的 129 行及 Strengthened 的 81 行设备身份、结果和释放记录分别与 A3 回执一致。用例日志的 B1、A2、B2、A3 前缀标识用例来源，所链接的候选见下表。

| 目标和输入 | Debug | Release | 核对结果 |
|---|---|---|---|
| A3 · Original，取 [B1 反例](../../../../build/d18-t05/b1/Probe.cpp) | [回执](../../../../build/d18-t05/b3/Debug-Original.log) | [回执](../../../../build/d18-t05/b3/Release-Original.log) | 重放最初反例，核对观察值 |
| A3 · Extended，取 [A2 扩展例](../../../../build/d18-t05/a2/Probe.cpp) | [回执](../../../../build/d18-t05/b3/Debug-Extended.log) | [回执](../../../../build/d18-t05/b3/Release-Extended.log) | 旧项回归通过，含实际读回和分发断言 |
| A3 · Edges，取 [B2 原组合](../../../../build/d18-t05/b2/Edges.cpp) | [回执](../../../../build/d18-t05/b3/Debug-Edges.log) | [回执](../../../../build/d18-t05/b3/Release-Edges.log) | 4 个原组合均已纠正 |
| A3 · Strengthened，取 [A3 扩展例](../../../../build/d18-t05/a3/Edges.cpp) | [回执](../../../../build/d18-t05/b3/Debug-Strengthened.log) | [回执](../../../../build/d18-t05/b3/Release-Strengthened.log) | 正负基址、分组读回、图尾接受、嵌套包装均通过 |
| A3 · Combinations，取 [B3 追加用例](../../../../build/d18-t05/b3/Combinations.cpp) | [回执](../../../../build/d18-t05/b3/Debug-Combinations.log) | [回执](../../../../build/d18-t05/b3/Release-Combinations.log) | CR-008、012、016 的剩余问题均复现 |
| A2 · Control，同一追加用例，改用 [A2 头文件](../../../../build/d18-t05/b3/A2-Headers.json)和原库 | [回执](../../../../build/d18-t05/b3/Debug-Control.log) | [回执](../../../../build/d18-t05/b3/Release-Control.log) | 区分 A3 永久采样回归和已有的几何、复制缺口 |

- **观察方式**　六个目标均覆盖 Intel 101.6129、NVIDIA 621.01、族 0 的直接和 Validation 入口。Debug 实际加载 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，Release 未请求原生层。12 份日志均退出 0，无 VUID、同步危险或验证层错误和警告。退出码表示程序完成，拒绝条件另看观察值。问题绘制用钩子拦截，合法双流绘制读回 10。永久采样用例调用实际编译器和执行器，检查能否进入存活 Pass 的回调及提交，采样像素另由 Extended 验证。异线程调用均串行，未运行竞态检测器。
- **复验**　仓库根用 `glslangValidator -V --target-env vulkan1.1 build/d18-t05/b3/Twin.vert -o build/d18-t05/b3/Twin.vert.spv` 生成验证输入。用 `cmake -S build/d18-t05/b3 -B build/d18-t05/b3/out -G "Visual Studio 17 2022" -A x64` 配置，按配置构建上表目标，执行 `build/d18-t05/b3/out/<配置>/<目标>.exe test`。下一候选在新目录替换对应库和头文件，保留原回执。[57 项输入、产物和回执摘要](../../../../build/d18-t05/b3/proof.json) SHA-256 `e8c1f41927cc7f856d1a11218bbc0e5d18de08da32bbc4c17794266626f5614e`。
- **补注**　[32 份文件的补注后摘要](../../../../build/d18-t05/b3/annotations.json) SHA-256 `7ec67bdc49712d6805d0729b5088dbe75c6a27c03a37d0640ff9df1e7a6bf64d`。相对 A3 仅 8 份文件注释变化，已核对有效内容、编译指令、宏续行与换行格式。A3 哈希仅对应补注前输入，下一候选需保留本次注释。已通过 change 严格校验、文档链接和锚点、Git 差异及未跟踪文件的空白检查。
- **限制与交回**　Work、Limits、窗口和 GL 对照复用 [A3 匹配证据](tasks.md#a3-evidence)。未重跑编辑器。两卡实际内存均为 coherent，非 coherent 及设备丢失仅有受控检查。未评价 T06 整帧、产品呈现和性能。交 A 整改上述 3 项，维护者调度下一次 B 复核。

<a id="b2-evidence"></a>
### B2 · A2 独立复核

- **版本与结论**　2026-12-13，复核上表 A2，补注前两次运行 `python -B build/d18-t05/a2/Candidate.py` 均为 MATCH。比对基准、暂存与未跟踪集合、B1 后改动、31 份实现与说明、5 份参考、40 份输入、88 份产物与链接图、19 份回执。保留 [A2 源码和交接副本](../../../../build/d18-t05/b2/A2)供逐字节比对。**代码未通过，11 项已复核通过，4 项交回 A，未签收。** 本轮注释可读性通过。9.3 和第 10 组保持待办。
- **B 独立重放**　[独立工程](../../../../build/d18-t05/b2/CMakeLists.txt)用补注前的头文件及 A2 已核验的库构建三份消费者。查验两配置链接图，确认 Vulkan 命令、队列、同步、Validation 及两图用例的编译器和执行器来自对应目标。Original 使用 [B1 原探针](../../../../build/d18-t05/b1/Probe.cpp)，日志中的 B1 表示用例来源。Extended 重建 [A2 扩展探针](../../../../build/d18-t05/a2/Probe.cpp)，每配置的 129 行设备身份、结果和释放记录与 A2 一致。Edges 使用[本轮追加用例](../../../../build/d18-t05/b2/Edges.cpp)，复用同一套设备装配、Shader 与分发检查。

| B2 实跑 | Debug | Release | 判定方式 |
|---|---|---|---|
| Original | [回执](../../../../build/d18-t05/b2/Debug-Original.log) | [回执](../../../../build/d18-t05/b2/Release-Original.log) | 逐项检查原反例的观察值 |
| Extended | [回执](../../../../build/d18-t05/b2/Debug-Extended.log) | [回执](../../../../build/d18-t05/b2/Release-Extended.log) | 正反例断言、实际读回与分发计数 |
| Edges | [回执](../../../../build/d18-t05/b2/Debug-Edges.log) | [回执](../../../../build/d18-t05/b2/Release-Edges.log) | CR-005、008、012、014 仍复现。退出 0 表示用例运行结束 |

- **环境和观察**　两配置均覆盖 Intel 101.6129、NVIDIA 621.01、族 0 及直接、Validation 两个入口。Debug 加载 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，Release 未请求原生层。六份回执均未见 VUID、同步危险或验证层错误和警告。CR-005 对照状态和真实提交。CR-008 追加用例只观察索引分发，不推断 GPU 像素。CR-012 追加用例在同一录制内编译两张图并依次调用执行器，核对第二张图能否接收第一张图的输出。像素结果来自 Extended 的单图授权用例。CR-014 通过线程退出后再调用保证串行，检查资格和提交结果。
- **复验入口**　仓库根执行 `cmake -S build/d18-t05/b2 -B build/d18-t05/b2/out -G "Visual Studio 17 2022" -A x64`，按配置运行 `cmake --build build/d18-t05/b2/out --config <配置> --target Original Extended Edges --parallel 4`，依次执行 `build/d18-t05/b2/out/<配置>/<目标>.exe test`。此工程固定链接 A2。下一候选请在独立目录改用新库，保留现有回执，按各条预期核对结果。[B2 输入和回执摘要](../../../../build/d18-t05/b2/proof.json) SHA-256 `53f33c84a2fa601a6d4d7fd4885ee1e37463617ad9aff0497e6100d1e3c51d77`。
- **注释与留存**　[30 份文件补注后摘要](../../../../build/d18-t05/b2/annotations.json) SHA-256 `c7bbc129413d38d1694bd0e45b05ba55ab37c6f52d85b14bff0dc5defdff31ba`。相对 A2，11 份仅改注释，逐一核对非注释内容、指令、宏续行和行尾。另 19 份与 B1 补注一致。已通过单项 OpenSpec 严格校验、文档链接和锚点、Git 差异及 18 份未跟踪文件的空白检查。A 的 15 项勾选和自检记录均保留。A2 清单描述补注前输入，下一候选须纳入本次补注。
- **复用与限制**　A2 的 Work、Limits、窗口、GL 和产品隐藏启动按[已核对的记录](tasks.md#a2-evidence)复用。B 未重跑窗口、GL 或编辑器。两卡均选 coherent 内存，非 coherent 和设备丢失仅有受控证据。RGB32_FLOAT 仅 Intel 支持本例。未使用竞态检测器，未评估 T06 整帧、呈现信号或性能。
- **下一轮**　A 沿 CR-005、008、012、014 补充修正和自检证据。保留现有 A2 与 B2 记录和各自勾选，维护者调度 B 对新候选及受影响的已通过项复核。签收前不执行最终验证、同步和归档。

<a id="b1-evidence"></a>
### B1 · A1 独立首审

- **版本和结论**　2026-12-13，B1 对上述 A1 独立首审。**代码正确性未通过，CR-001 至 CR-015 均未关闭。** 本轮注释可读性已核对，修正涉及的合同和流程须在复核时再验。本轮没有签收最终候选。
- **A1 匹配复用**　补注前两次运行 `python -B build/d18-t05/limits/Check.py`，两份清单均 MATCH。主清单含 31 份源码及说明、5 份合同及构建说明、30 份输入、80 份产物和链接图、14 份回执，补测另核对 15 项。来源脚本核对 16 份冻结输入及许可。A 的既有窗口、GL、产品启动、资源上限、失效及缓存维护证据按[原记录](tasks.md#a1-evidence)复用。
- **B1 独立实跑**　在补注前用 [Probe.cpp](../../../../build/d18-t05/b1/Probe.cpp) 和 [独立工程](../../../../build/d18-t05/b1/CMakeLists.txt) 链接 A1 的库，复用 A1 的设备枚举、分发计数与 Shader 输入。已核对两配置链接图中的 Vulkan 命令、队列、同步与 Validation 对象。[Debug](../../../../build/d18-t05/b1/Debug.log) 和 [Release](../../../../build/d18-t05/b1/Release.log) 均覆盖 Intel 101.6129、NVIDIA 621.01、族 0 的裸设备与包装。Debug 加载 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，Release 不请求该层。两份回执退出 0 表示探针完成，按各条预期判定缺陷。未见 VUID 或同步层报错，不能据此排除被拦截的错误。
- **观察方式**　CR-001、002、006 有实际字节或像素读回，CR-002 只有 Intel 支持本例。CR-005 有真实提交与状态观察。CR-003、004、007–009、015 核对拒绝、命令或依赖分发，非法传输与绘制不送入驱动，未声称出现实际坏帧。CR-012、014 观察真实设备上的接口结果。CR-010、011、013 依据源码与直接消费者，未触发崩溃、并发竞态或另编结构化表 CS。
- **复验入口**　以 A1 为例，在仓库根执行 `cmake -S build/d18-t05/b1 -B build/d18-t05/b1/out -G "Visual Studio 17 2022" -A x64`，按配置构建 `Probe` 并执行 `build/d18-t05/b1/out/<配置>/Probe.exe test`。整改后使用独立输出目录和新回执，按实际修正更新观察条件。复核时也须检查预检拒绝后原合法列表能否重试。[B1 输入及回执摘要](../../../../build/d18-t05/b1/proof.json) SHA-256 `47c03a6e53671fe62a09547ebfdabcdaf789cc13bebec6cd444d3fe4ea41e41c`。
- **补注检查**　[补注后文件摘要](../../../../build/d18-t05/b1/annotations.json) SHA-256 `27709b98c08cdd471864214121206770e4a423fde1ff4cbc6ecd472664fc4700`。逐文件对照补注前副本，30 份仅注释变化，非注释语句、宏续行、编译指令和 CMake 有效内容一致。已通过 change 严格校验、文档链接、git 差异与未跟踪文件空白检查。补注改变了源码字节，A1 哈希仅对应原始候选，后续由 A 生成新清单。
- **未覆盖**　B 未重跑整个 A1 矩阵、窗口、编辑器或 GL 产品。两卡主机内存均为 coherent，非 coherent 及真实设备丢失无硬件实测。不评价 T06 整帧、呈现信号、跨后端画质和性能。
- **后续**　A 保留补注，逐条记录修正与自检，只勾选 A 项。维护者调度 B 对新候选复核。最终验证、签收留存、规格同步和归档由 A 在 B 签收后执行，归档成功前保留本单。
