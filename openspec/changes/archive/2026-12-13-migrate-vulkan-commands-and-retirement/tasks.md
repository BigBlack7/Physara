# Tasks

## 1. A · 设备装配与录制边界

- [x] 1.1 启动 D18-T05 实施时更新[总表](../../../../Docs/Developments/Developments.md#current-stage)及[分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t05)。核对 T03、T04 已采纳合同和[冻结映射](../../../../RHI/README.md#vulkan-profile)中本次实际采用的源文件、LF 摘要与许可，按[设计](design.md)登记差异及排除项。开发检查只放在 `build/d18-t05/`，先记录能复用的输入和缺失的观察点。
- [x] 1.2 在现有 ResourceDevice 接入同次创建的 Graphics 队列、分发和时间线。按正式 CMake 目标构建并链接独立消费者，验证正确的原生队列借用。错误队列身份、缺少必需入口时设备不发布且宿主仍持有原生句柄。确认未链接参考库或新增 SDK 依赖。
- [x] 1.3 实现逻辑列表与独立物理录制，区分默认即时互斥与串行普通录制。用直接和 Validation 路径对照未打开使用、重入、重复关闭、默认未提交重开、普通列表放弃以及非法队列或外部 tracker。确认占用不泄漏、不隐式提交。同步记录支持的列表参数。
- [x] 1.4 建立有界命令存储和最短提交路径。用有实际原生命令缓冲的两次提交观察不同 recording、递增票据与真实时间线完成。让第一次仍在途时重开同一逻辑列表，确认不重置前一缓冲。无安全容量时返回可辨结果。

## 2. A · 整批接受与完成责任

- [x] 2.1 落实整批无副作用预检和包装解包顺序。令末项未关闭、重复或异设备，核对零次原生提交且原首项可在纠正后提交。验证空批无工作、合法多列表一次提交共用票据、再次执行不得重放。
- [x] 2.2 在提交前备齐在途记录、版本与引用交接存储，核对计数和时间线差值边界。分别令预留失败与原生提交明确失败，观察返回零、首错、无状态发布且不等待失败值。保留早先成功批次，记录可重试与必须重新录制的区别。
- [x] 2.3 实现非阻塞完成观察、有限等待、WaitForIdle 快照与 RunGarbageCollection。用可控未完成窗口和真实队列完成对照两批先后回收，证明超时不会扩大完成前缀，同队列只接受合法前序依赖。登记容量、耗尽和归还规则，检查正常路径无全设备等待。
- [x] 2.4 贯通队列故障到既有 Fatal 和停止协议。受控令提交报告设备丢失，再让测试调用方收到非零候选和 Fatal，核对先查故障、零次历史采纳、零次失败编号等待、不再提交。将接受后计数查询失败与普通 Pending 分开观察，保留在途责任。

## 3. A · 资源状态与跨列表同步

- [x] 3.1 接入 Common 跟踪器、初态恢复和永久状态发布。记录已知前态时检查没有原生转换。用冲突的永久写、未消费依赖、放弃和成功接受对照，证明错误可见，只有被接受的有效录制改变资源元数据。
- [x] 3.2 建立图像布局、阶段、访问掩码及精确范围到同步 2 的唯一发射路径。检查整图与分层 mip、缓冲字节区间、同态 UAV、显式关闭和恢复 UAV 自动排序。核对不重叠和同布局只读对照没有多余全局依赖，写后不同读域的需求分别保留。
- [x] 3.3 按前序实际结果衔接列表入口，区分首次图像与保留 Common。在同批两份关闭列表及跨提交各核对一条相依链的第一道转换和末态。冲突入口在提交前拒绝，不能把前一项的状态或永久声明部分写回。
- [x] 3.4 实现 Automatic 与 Explicit 的请求、提交和消费检查。以直接传输或已有用途探针对照未提交显式请求、合法显式准备和自动推导。核对同一依赖只发一次，ClearState 不遗忘尚待满足的访问。在 RHI 说明中登记使用顺序。

## 4. A · 上传、传输及主机交接

- [x] 4.1 实现普通缓冲更新、复制、UInt 清除及有界上传区段。对照内联上限与超过上限的更新、非零偏移、非法重叠、调用返回即改写 CPU 源及块耗尽。按独立字节模式核对目标和两侧哨兵。确认弃用与退休各自只归还所属区段。
- [x] 4.2 接续 T03 的主机互斥、实际 flags 和 MaintenanceRange，补齐设备写到主机读的依赖与完成门槛。用专用 Write → GPU 复制 → Read 验证内容。对照映射中提交、在途映射、原子跨界和分配尾部。核对写后 flush、读前 invalidate 与失败时的指针和占用，区分硬件和受控路径。
- [x] 4.3 实现 staging 纹理的双向复制、真实 footprint、方向和代际。以奇数宽、带填充行、非零矩形与不同 mip/layer 交叉读写。验证按返回 pitch 逐行还原，未完成、错误方向、部分切片映射、重复 Map 或失效失败不能返回旧数据或改写失败输出。检查 Unmap 后才可再次消费。
- [x] 4.4 实现选定纹理层与 mip 的 CPU 写入和普通复制。用跨帧保留 Common 的非对称图案局部更新，逐项核对未改区域、相邻层、行序和编码。对照非法范围、重叠、错格式、错误 pitch 及未支持样本组合，在原生调用前拒绝。
- [x] 4.5 实现浮点或归一化、UInt、D32 的类型化清除及精确子资源范围。对照整数与颜色错配、未支持的 stencil、非选层哨兵和深度值。把复制、清除、更新的独立退出渲染作用域要求写入实现说明。
- [x] 4.6 按实际格式能力实现选定 RGBA16_FLOAT 颜色 mip 链。用已知基础级和未选级哨兵核对线性过滤值、单级空操作和内部写转读。令能力缺失时在首个写入前拒绝。记录单样本和已支持格式边界。
- [x] 4.7 在 T03 版本存储上实现 volatile 认领、有效长度、动态偏移和提交退休。用槽 0、两份未退休数据、满槽、放弃一份及完成另一份验证不会覆写或串还。核对裸设备与包装按逻辑容量及现有 65536 字节上限一致判定并准确报告，刷新失败不发布有效写入。记录搜索游标的串行前提与并行化前置条件。

## 5. A · 图形与计算的真实执行

- [x] 5.1 从 T04 的帧缓冲借用已创建的附件视图，接入动态渲染、兼容目标和绘制动态状态。用相同管线切换不同尺寸目标，确认局部视口、裁剪、动态混合常量和未选区域正确。拒绝目标不兼容、必需动态值缺失和只读深度写入，不能沿用旧候选。
- [x] 5.2 落实集合检查、稀疏 set 分段、动态偏移原生排序和 push 数据。用同图跨集合双采样器、显式 3/0、乱序多动态项与不重新设置状态的重复写，读取两次不同结果。验证过短前缀、新录制未写、错误 push 范围、替换集合和绑定命中仍分别核对。
- [x] 5.3 实现 Draw 与 DrawIndexed。用既有 GL 非对称图案的独立采样点检查首顶点、首索引、索引字节偏移、非零首实例、负高度视口、正反绕序、Reverse-Z 与常规深度。用内点和清除区判定 sRGB 中间值及整数目标，记录容差，不依赖目测。
- [x] 5.4 实现直接 Dispatch，核对工作组数及真实存储绑定。用计算写 → 第二次同态读写 → 采样和传输读回验证结果。对照先读后写、重复写、不相交区间和跨批次消费者。错误 storage 权限、错误范围或超过原生组数时不得调度。
- [x] 5.5 实现固定数量 DrawIndirect、DrawIndexedIndirect 和 DispatchIndirect。按 [Forward 消费者](../../../../Engine/Renderer/Paths/Forward.cpp)核对非零参数偏移、多条紧排索引记录、首实例与更新后参数。确认错位、容量、计数及用途异常不发出工作，零绘制数不增加调用，计数缓冲入口明确拒绝。
- [x] 5.6 组合绘制、传输与调度进行作用域验收。先准备与目标无关的复制端点，Draw 后在没有待发 barrier 时 CopyBuffer，再回到同一附件绘制。用分发顺序和读回同时确认域外复制、旧值保留和续画成功。核对图像与 staging 入口也走独立退出步骤，避免为相同入口重复搭建矩阵。

## 6. A · 查询与 GraphManaged

- [x] 6.1 用队列完成事实实现 Event 快照。对照新建、重置、捕获提交 A 后再提交 B、重复设置以及超时和错误。确认快照只等 A，零快照不会发布尚未提交的读回。核对异设备、错误队列及预算拒绝，记录 Poll/Wait 合同。
- [x] 6.2 实现同录制成对 GPU 时间戳及有限池，使用实际队列有效位宽、周期和可用结果。对照交错计时、重复配对、未解析重置、上一代已可用的槽、弃用以及容量不足。以原生结果核对秒数换算，受控覆盖回绕与无计时能力。确认 Poll 不阻塞，合法零时长和未就绪可区分。
- [x] 6.3 在裸列表和 Validation 上通过 [GraphRecording](../../../../RHI/ImmediateGraphics.hpp)接管、提交与归还用途。用[实际图执行器](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)运行最小清除、上传、计算、间接绘制或复制链。确认图和 Automatic 共享一次同步，Pass 不能篡改模式或跨阶段借权。
- [x] 6.4 将纹理 aspect、层、mip、缓冲区间、indexedBinding 和 storage 方向落实到实际操作。对照只读 D32 附件加采样、仅采样 D32 与重叠写反馈。检查缺少下一级 mip、窄授权下的间接或复制越界、图形与计算状态命中时的越权拒绝，验证失败操作没有修改哨兵。
- [x] 6.5 实现资源观察、图计时和读回归还。让一次图尾或归还失败，核对保留首错、无成功输出或新读回、恢复可用列表的 Automatic 和清除候选。按[池消费者](../../../../Engine/Renderer/RenderGraph/GraphResourcePool.cpp)检查关闭状态、接受票据、真实完成、确实未用、未触及单元与外部持有，失效设备不再发恢复命令。

## 7. A · 原生寿命与关闭

- [x] 7.1 将实际使用的全部依赖由录制转交在途批次。录制后释放可托管调用方句柄，提交后替换集合、上传版本与帧缓冲。对照第二批仍未完成时的独占与共享资源，核对原数据、各原生对象仅销毁一次和异线程最后释放。关闭自动保活的集合由调用方显式持有至完成。
- [x] 7.2 在 [Platform 关闭路径](../../../../Platform/VulkanDeviceHost.cpp)接入同设备 RHI 收拢。对照未提交列表、在途批次、外部持有和关闭重试。确认停止后仍可合法回收、没有设备引用环，窗口取得与呈现退休仍独立，最终设备销毁晚于全部 RHI 子对象。
- [x] 7.3 在真实已接受工作旁加入受控提交失败、完成观察失败及设备丢失对照。确认成功批次仍受保护、故障从资源与宿主双向停止新工作、可能在途项不按普通弃用释放。记录首次错误、失败编号等待次数与失效退出的安全依据，不能向真实驱动提交无效工作。

## 8. A · 集成自检与交接

- [x] 8.1 汇总 [增量规格](specs/vulkan-command-execution/spec.md) 的[最小验证](../../../../.agents/skills/physara-verification/SKILL.md)。在合格 Vulkan 设备上核对 Debug、Release 与直接、Validation 路径，记录 UUID、驱动、族、启用项、验证层与同步验证实际状态、输入和独立预期、数据读回、接受及完成值、原生释放和首错。优先复用同输入回执，仅补有缺口的组合。
- [x] 8.2 分类记录 coherent 与非 coherent 实测、受控维护、可选计时、真实未完成窗口及受控故障。按实际影响回归原 GL 录制、图接管、查询与产品启动，确认通用头独立和无开发目录依赖。核对 [RHI 来源与能力表](../../../../RHI/README.md#vulkan-profile)和[构建使用说明](../../../../Docs/Build.md#developer-build)，核对命令与链接。
- [x] 8.3 运行 `openspec validate migrate-vulkan-commands-and-retirement --strict`、全量严格校验与差异检查。按[审查流程](../../../../.agents/skills/physara-review/SKILL.md)在[签收问题单](review-signed.md)交接分支、基准、暂存与未暂存及未跟踪输入、包和库、实际链接、回执及复测限制。按[模型分级](../../../../Docs/Developments/AgentModels.md#review-tier)给出 B 审查建议与具体风险，更新执行入口并保留 B 项待审。

## 9. 独立审查、整改与复核

- [x] 9.1 B 登记实际配置，独立核对合同、来源、实际差异、直接消费者和必要证据，按[注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)核对并补齐涉及的完整第一方文件。在问题单记录版本、注释覆盖、稳定 CR 编号或无发现结论。
- [x] 9.2 A 保留 B 补注，按原 CR 逐项整改，复验受影响的执行结果、拒绝边界与清理，记录修正和候选身份。无整改项时注明依据。只勾选 A 所属项，交维护者安排复核。
- [x] 9.3 B 复核最终候选、各项原反例和注释，分别给出正确性与可读性结论。未通过沿原编号继续往返，通过后记录签收版本、证据、实际配置和限制。

## 10. A · 最终验证与同步

- [x] 10.1 核对签收版本与实际源码、构建、包及检查输入，保存签收原件及可追溯阅读副本。在本文件记录建议档位、实际调度、CR 结论、注释覆盖与限制。签收后修改行为或构建输入须交回 B 复核。
- [x] 10.2 对签收版本按场景执行最终 OpenSpec verify 和必要的原生验证。区分本轮实跑、匹配复用、受控及未覆盖项，确认真实执行、可见性和退休都有相符证据，无未解决的必需项才验收 T05。整帧、窗口信号接入和产品交付仍归后续任务。
- [x] 10.3 仅同步 `vulkan-command-execution`，核对 Purpose、需求和场景，确认其余主规格不变。执行 `openspec validate --specs --strict`，复查工件与任务。移动后才可执行的检查按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留在归档收尾段。

<a id="a1-execution"></a>
## A1 · 实施记录

2026-12-13，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`。已对照 T03 的映射、保留布局与宿主借用、T04 的静态接口与集合保活。运行 `python -B build/d18-t05/Sources.py`，核对[来源表](../../../../RHI/README.md#vulkan-profile)中 16 份固定输入及许可，[摘要](../../../../build/d18-t05/sources.log)匹配。可复用已有枚举、工具链、Shader 配方与原始数据。原单独准备回执不能证明本次实际执行、可见性或退休。

### 1.2–2.1 首次接通

Release 下以 `cmake --build build --config Release --parallel 8 --target PhysaraRHIVulkan` 构建正式库，在 [Work](../../../../build/d18-t05/Work.cpp) 中按设备 UUID 去重。Intel 101.6129 与 NVIDIA 621.01 的[首轮回执](../../../../build/d18-t05/queue.log)覆盖裸设备及 Validation。缺失 vkEndCommandBuffer 与伪造队列被拒绝，列表互斥、已关闭重开、普通弃用、错误批次纠正与重复执行均按预期处理。不同物理缓冲保留在途工作，受控提交失败不消耗值，两次批提交和重试最终观察 accepted=completed=3。该回执只针对首次接通，后续行为按最终输入再核对。

### 真实传输、绘制及查询接通

[Debug 开发回执](../../../../build/d18-t05/graph1.log)在两台设备的直接与 Validation 路径均核对计数和值，实际加载 Khronos 层。大块写入、非零偏移及主机交接逐字节比较 70004 字节，跨帧图案保留、填充行和单层 mip 读回通过。局部绘制读回 13/14/16/18，sRGB 中间值目标 137±1，域外复制 935。结构记录计算含两份动态常量和 push，两次结果为 307 和 714。事件只等前一批，复位和捕获后再设置按约定处理。最小图回到 Automatic 后读回 113 与 116。继续补各项反例与收拢证据。

### 7.2 宿主收拢

[Window Debug](../../../../build/d18-t05/win1.log) 在 NVIDIA 上确认 RHI 提交 1 独立收拢，未提交的打开列表和外部资源仍使关闭返回可重试结果，释放后正常结束。交换链重建与取消仍由宿主负责。故障注入下装配失败和设备失效仍能关闭。首版脚本按行首 failed 筛选，误报了 “failed resource assembly ... recovered” 成功用例。已核对退出码、断言及验证层输出，后续按带行号的实际失败格式匹配。

### 2.2–2.3 与 3.1 提交边界

[受控批次](../../../../build/d18-t05/pressure1.log)在入口命令缓冲准备失败后保留原列表重试，提交分发返回普通失败时未推进接受值。真实完成后将观察上限先限制为 16 再解除至 17，第一批独占资源先归还，共用资源和第二版本仍受保护。测试还核对事件快照、超时、满槽、弃用观察和永久只读冲突。正式队列限制为 128 份打开、已关闭或在途物理录制，显式等待单次最多一秒，正常回收只读取时间线。

### 同步入口与作用域

[Debug 正反对照](../../../../build/d18-t05/negative1.log)在两卡、两条入口验证 Explicit 缺用途拒绝和准备后的合法复制、跨帧保留 Common 的矩形更新、错误 pitch 和范围拒绝。绘制中直接观察动态渲染已开始，以已准备的独立主机缓冲为源，确认无新增 barrier、先结束 rendering 再原生复制，续画与读回正确。实际 RenderGraph 录制和恢复通过，额外验证 Pass 改模式、缓冲越权以及缺少 mip 权限。

### 绑定与深度

[双采样器和深度对照](../../../../build/d18-t05/pair2.log)使用显式 3、0 两集合，交换同图两个采样器后分别取得 (250,16) 和 (16,250)。只读 D32 兼采样读回 191，重叠写反馈拒绝。首轮 [pair1](../../../../build/d18-t05/pair1.log) 曾发现只读深度 STORE 与后继转换的写后写危险，改为只读时使用 STORE_OP_NONE，原对照在两卡、两种入口复测无该危险。UInt、D32、sRGB 和缓冲清除与跨版本写入均有实际读回。

### 受控故障与主机序列

[Debug 受控对照](../../../../build/d18-t05/controls1.log)保留前一个真实已接受批次，再分别令提交或计数器查询报告设备丢失。锁存 Fatal，不增加完成前缀，失效队列收拢未等待失败编号。另在能力副本移除 coherent 标志，真实往返 133 字节，确认 flush 在提交前，未完成时未 invalidate，成功观察后先 invalidate 再读取。维护失败分别拒绝指针和后续写入消费，跨原子与末尾裁界对照为 0+128 与 128+22。两端时间戳复位复用、可用性、36 位跨回绕 3 ticks 和无时间戳队列受控检查通过。非 coherent 和真实丢失均不能由注入证明。

### 边界回归

[Debug 边界](../../../../build/d18-t05/edges1.log)实测两份关闭列表同批清除再复制 R32_UINT，读回 691。批内冲突的永久声明未部分发布。验证 65536 字节内联、70004 字节上传、预算外块拒绝、弃用归还，验证两槽补写与动态偏移、volatile 逻辑边界，以及 staging 部分映射、方向、重复借用、晚退休旧代与弃用新代。新一份复制使用独立就绪观察，旧批次完成不能把弃用代变为可读。

### 目标、授权和图尾

[Release 定向回归](../../../../build/d18-t05/target1.log)确认同一 PSO 在宽 18 和 32 的目标、不同裁剪与正反绕序下得到 64/0，原 sRGB 和整数目标分别覆盖常规与反向深度。定长间接记录核对偏移、计数、容量和零条请求。过滤的基础级与中间级读回 0.5，链外级保持 0，受控移除 BLIT_DST 时不发出过滤。图 Pass 计时、资源关闭观察、未用与完成分开，失败归还未发布读回。

### 生产者、后继访问与保活

[Debug 组合回归](../../../../build/d18-t05/chain1.log)中计算两次写入，再跨批消费间接记录与存储图像，接着复制读回并再次调度。像素为 64，间接参数为 3、1。覆盖 WAW、RAW、WAR、只读和不相交范围，图内只读授权无法执行写，超限组数被拒绝。显式开关 UAV 排序后仍按实际依赖发出。验证提交前释放托管对象、调用方持有关闭自动保活的集合至完成、两批前缀收割和最后引用异线程解除。

<a id="a1-evidence"></a>
## A1 · 集成自检与候选身份

2026-12-13。分支 `v2.0`，基准见[实施记录](#a1-execution)。以下为 A 本地运行结果，前面各次开发记录保留排错过程。正式目标使用 VS 2022 x64。除固定的五份 GL 输入，其余执行和读回均用 T05 消费者实跑。

| 检查 | Debug | Release | 判定 |
|---|---|---|---|
| Physara 与 PhysaraRHIVulkan | [构建](../../../../build/d18-t05/candidate-Debug-product.log) | [构建](../../../../build/d18-t05/candidate-Release-product.log) | 两配置均链接产品，静态库生成成功 |
| [独立消费者](../../../../build/d18-t05/CMakeLists.txt) | [编译与链接](../../../../build/d18-t05/candidate-Debug-build.log) | [编译与链接](../../../../build/d18-t05/candidate-Release-build.log) | [通用头](../../../../build/d18-t05/Public.cpp)只给 RHI 包含目录，未引入 Vulkan、GL 或 GLFW。正式目标不引用开发目录 |
| [离屏执行](../../../../build/d18-t05/Work.cpp) | [实跑](../../../../build/d18-t05/candidate-Debug-Work.log) | [实跑](../../../../build/d18-t05/candidate-Release-Work.log) | 每配置两卡各跑直接和 Validation，命令、同步、读回、计时及图授权通过 |
| [容量与归属](../../../../build/d18-t05/limits/Limits.cpp) | [实跑](../../../../build/d18-t05/limits/proof-Debug.log) | [实跑](../../../../build/d18-t05/limits/proof-Release.log) | 两卡两入口各自耗尽 128 份录制、4096 个事件、256 对时间戳，释放后再次取得。异设备尾项使整批零提交，原首项可重试。外部 tracker、未来值与错误队列均拒绝 |
| [窗口宿主](../../../../build/d18-t05/Window.cpp) | [实跑](../../../../build/d18-t05/candidate-Debug-Window.log) | [实跑](../../../../build/d18-t05/candidate-Release-Window.log) | NVIDIA 上窗口与 RHI 独立收拢。三份视图、两代交换链，无单独删除借用图像 |
| [OpenGL](../../../../build/d18-t05/Gl.cpp) | [实跑](../../../../build/d18-t05/candidate-Debug-Gl.log) | [实跑](../../../../build/d18-t05/candidate-Release-Gl.log) | Intel GL 4.6 两入口均验证录制、图接管与归还、提交、事件和管线链接 |
| Physara 隐藏启动 | [实跑](../../../../build/d18-t05/candidate-Debug-Physara.log) | [实跑](../../../../build/d18-t05/candidate-Release-Physara.log) | `--hidden --poll-limit=3` 均退出 0，仅证明现有 GL 产品启动与退出 |

### 设备和观察

- Intel RaptorLake-S Mobile Graphics Controller，UUID `868088a7040000000002000000000000`，驱动 101.6129，时间戳 36 位。NVIDIA GeForce RTX 4080 Laptop GPU，UUID `02f37c6f05fc2b5d1226a7ac6b2ed260`，驱动 621.01，时间戳 64 位。六个枚举结果按 profile 与 UUID 筛出上述两台。Work 均用族 0 的队列 0，启用 timelineSemaphore、synchronization2、dynamicRendering、multiDrawIndirect、drawIndirectFirstInstance、independentBlend、depthClamp，未启用 extendedStorageFormats。
- Debug 的 Vulkan 检查由加载器日志确认加载 Khronos 验证层，设置 `VK_LAYER_VALIDATE_SYNC=1`，早期只读深度反例实际触发过同步诊断。本次未见 VUID、同步危险或层错误和警告。Release 不请求原生层，仍分别验证 RHI 直接与包装入口。用例预期的 RHI 拒绝诊断保留在原日志。
- 用独立原生时间线阻止队列前进，真实零超时等待返回超时。已接受 2、完成 0 时回收后三份录制均在途，解除等待后完成至 2。另以计数返回上限检查 16 与 17 分批退休。每卡在 Work 退出前核对十类被跟踪对象的创建与唯一释放，含 136 个命令池、86 个缓冲、33 个图像、26 个视图，均无残留。管线执行与集合保活另看跨批读回和验证层。
- 独立预期取自 CPU 写入字节、局部颜色与未选区、已知 Shader 运算和间接记录。各组都得到 70004 字节逐项匹配、64 字节行距、sRGB 137±1、两次计算 307 与 714、图后复制 113 与 116、跨批像素 64 和参数 3、1。实际图走 GraphCompiler 与 GraphExecutor，失败归还另由 GraphRecording 显式结束失败验证，未覆盖产品整帧。
- 两卡主机内存 flags 分别为 15 与 14，均为 coherent。非 coherent 维护、无时间戳能力、回绕、提交准备失败、普通提交失败、设备丢失、计数器失败及非零候选叠加 Fatal 采用受控对照。首错分别保留在对应调用，如前缀录制 `vkBeginCommandBuffer(prefix) -1`、`vkQueueSubmit -1/-4` 与 `vkGetSemaphoreCounterValue -4`。丢失后无失败编号等待，隔离清理不发布正常完成。没有实测非 coherent 硬件或真实设备丢失，不作跨后端画质或性能结论。

### 复核入口

1. [主清单](../../../../build/d18-t05/handoff.json) SHA-256 为 `6e0a097c61a521fb2659f4b80917ae7f2527d409b38b8657b2c5f84f04729f44`。覆盖 31 份实现和来源说明、5 份合同与构建说明、30 份输入、80 份对象/库/包/可执行文件及链接图、14 份回执。GL 五份 SPIR-V 与 T04 的 A3 输入摘要相同。脚本核对源文件、对应对象及库的先后关系，并从链接图确认实际使用的模块。执行状态、任务勾选和问题单由各自责任人更新，不纳入冻结摘要。
2. [容量补测清单](../../../../build/d18-t05/limits/limits.json) SHA-256 为 `353fa2bd9be6eecb976cbc1479af7dc3acb41a384c0b65b5f75ce5a99bad7216`，包含主清单摘要。仓库根目录运行 `python -B build/d18-t05/limits/Check.py` 会一并运行[候选核对](../../../../build/d18-t05/Candidate.py)。两项均已匹配。先核对再补注，后续变更按实际差异识别新候选。
3. 本次执行 [Checks.ps1](../../../../build/d18-t05/Checks.ps1) 的 `-Run candidate` 和 [Run.ps1](../../../../build/d18-t05/limits/Run.ps1) 的 `-Tag proof`。如需独立重建，先保留原产物和回执，使用新标签及独立输出目录，避免覆盖原清单。正式构建命令为 `cmake --build build --config <配置> --parallel 8 --target Physara PhysaraRHIVulkan`。临时消费者使用本机对应配置的静态库与固化 Shader。删除 build 后可重建正式工程，临时证据不随产品分发。

### A1 交接

`openspec validate migrate-vulkan-commands-and-retirement --strict` 与 `openspec validate --all --strict --json` 均通过，后者含一个 change 和 56 份已采纳规格。已检查 `git diff --check`、18 个未跟踪文件的空白和冲突标记、相关文档本地链接及两份清单。没有暂存或提交。

[签收问题单](review-signed.md)已登记 A1，建议 B 采用 X 档，交接时对应 GPT-6.3 Astra / `max`。重点是跨列表状态与提交失败的原子性、动态绑定和读回的代际、在途资源及设备失效收拢。实际配置及验收结论由 B 记录。第 9、10 组尚待独立审查及后续流程。

<a id="b1-review"></a>
## B1 · 独立首审与注释

2026-12-13，已按 [A1 清单与实测记录](#a1-evidence)核对候选并完成 9.1。实际首审档位、模型与推理级别待维护者确认。详见[签收问题单](review-signed.md)和 [B1 证据](review-signed.md#b1-evidence)。本次核对并补注 30 份第一方源码、头文件和构建文件，已检查补注前后非注释内容。两卡两配置、直接和包装入口独立检查了提交顺序、读回、缓冲恢复、绑定与图授权等边界。RGB32_FLOAT 仅在 Intel 复现行距错误。受控拦截和源码推导见各项说明。

代码未通过。CR-001 至 CR-015 均待整改，其中 P1 11 项、P2 4 项。注释已完成首轮可读性检查，整改后须复核相关合同与流程。9.2 交 A，9.3 及第 10 组保持待办。

<a id="a2-evidence"></a>
## A2 · 首审整改与自检

2026-12-13。B1 首审提出 CR-001 至 CR-015，A 已逐项修正并自检。原始位置、修正依据与各项代表回执见[签收问题单](review-signed.md)。交回 B 独立复核，建议维持 X 档，重点核对倒序读回、跨域同步、授权替换和包装失败时的状态。实际配置与验收由 B 记录。

### 输入与复测

- 分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，暂存为空。整改前比对 [B1 问题单副本](../../../../build/d18-t05/a2/B1.md)、30 份补注摘要、12 项 B1 证据及 A1 的输入、库、包、程序和回执，均与交接一致。保留补注并同步受影响的说明。相对 B1 修改 11 份第一方 C++ 或头文件和 [RHI 使用说明](../../../../RHI/README.md#vulkan-commands)，正式构建关系和架构文档未改。
- [A2 清单](../../../../build/d18-t05/a2/handoff.json) SHA-256 为 `33eeb4a4c8299467d00a1b00d87553f03b251be8a196f9b617382d6ae5df9cb9`。含 31 份实现与说明、5 份合同及构建说明、40 份输入、88 份产物与链接图、19 份回执。复核前运行 `python -B build/d18-t05/a2/Candidate.py`。脚本核对 Git 基准与未跟踪集合、B1 至 A2 的实际变更文件及字节、源文件和对象及库先后关系、实际链接模块、日志断言与验证层记录。计划状态、任务和问题单不锁入候选。
- 原 A1、B1 输入不覆盖。仓库根目录执行 `cmake -S . -B build/d18-t05/a2/product -G "Visual Studio 17 2022" -A x64`。按 Debug、Release 分别执行 `cmake --build build/d18-t05/a2/product --config <配置> --parallel 6 --target Physara PhysaraRHIVulkan`。开发消费者[独立配置](../../../../build/d18-t05/a2/CMakeLists.txt)，首次用 [Run.ps1](../../../../build/d18-t05/a2/Run.ps1) 的 `-Configure`。最终运行参数为 `-Tag a2 -Config <配置> -Target Checks`。独立重建用新的输出目录保留原清单与产物。
- [Probe](../../../../build/d18-t05/a2/Probe.cpp) 复用 B1 分发检查和固定输入，为原反例补断言及实跑正例。新增 [Rows.comp](../../../../build/d18-t05/a2/Rows.comp) 和 [Color.frag](../../../../build/d18-t05/a2/Color.frag) 分别观察非连续行读取和旧图形常量失效。初次用 Vulkan 1.3 目标生成的 SPIR-V 版本过高，设备按合同拒绝。检查输入改用 `glslangValidator -V --target-env vulkan1.1 <源文件> -o <源文件>.spv` 生成项目要求的 SPIR-V 1.3。没有修改正式 Shader 或放宽校验。

| 检查 | Debug | Release |
|---|---|---|
| 正式产品与 Vulkan 库 | [构建](../../../../build/d18-t05/a2/a2-Debug.log) | [构建](../../../../build/d18-t05/a2/a2-Release.log) |
| 通用头与独立消费者 | [编译链接](../../../../build/d18-t05/a2/a2-Debug-link.log) | [编译链接](../../../../build/d18-t05/a2/a2-Release-link.log) |
| B1 反例与新增正反例 | [Probe](../../../../build/d18-t05/a2/a2-Debug-Probe.log) | [Probe](../../../../build/d18-t05/a2/a2-Release-Probe.log) |
| 执行、读回、图接管、退休与失效 | [Work](../../../../build/d18-t05/a2/a2-Debug-Work.log) | [Work](../../../../build/d18-t05/a2/a2-Release-Work.log) |
| 容量、归属与整批重试 | [Limits](../../../../build/d18-t05/a2/a2-Debug-Limits.log) | [Limits](../../../../build/d18-t05/a2/a2-Release-Limits.log) |
| NVIDIA 隐藏窗口与收拢 | [Window](../../../../build/d18-t05/a2/a2-Debug-Window.log) | [Window](../../../../build/d18-t05/a2/a2-Release-Window.log) |
| Intel GL 录制、图接管和事件 | [Gl](../../../../build/d18-t05/a2/a2-Debug-Gl.log) | [Gl](../../../../build/d18-t05/a2/a2-Release-Gl.log) |
| GL 产品隐藏启动和退出 | [Physara](../../../../build/d18-t05/a2/a2-Debug-Physara.log) | [Physara](../../../../build/d18-t05/a2/a2-Release-Physara.log) |

### 结果和边界

两配置全部六个程序均由 A2 构建实跑并退出 0。离屏沿用 [A1 的两台设备](#a1-evidence)，按 UUID 确认 Intel 101.6129、NVIDIA 621.01，均为族 0，直接与 Validation 两条入口。Debug 载入 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，本轮无 VUID、同步危险或验证层错误和警告。Release 不请求原生层。

- **CR-001 至 CR-003**　同批反向提交拒绝交付且 pitch 保持 899，正序读回 111。旧批退休与新代弃用见 Work。Intel 的 12 字节纹素实测行距 192、第二行首分量 7、层内矩形起点 588。NVIDIA 缺少该组合。四样本传输、清除及多行零 pitch 在分发前被拒。
- **CR-004、CR-005、CR-015**　关闭 UAV 排序仍保留重叠传输读依赖，重开后同态排序恢复。实跑先后读回 307 和 921。永久只读冲突零票据，初态恢复为 Common。一次写入后同域两次读的屏障增量为 1、0，两个结果均为 42，换域仍发出依赖。
- **CR-006 至 CR-010、CR-014**　过短 push、非零 volatile 起点无法沿用旧值，重录得到 44。顶点基址错 1 字节或步长 9 拒绝。页内间接绘制按 `[8,20)` 和 `[16,40)` 授权，单次及重授后续画均读回 17。撤去全部附件或单独撤去深度权限不发第二次绘制。RT 空状态、空 BLAS/TLAS 构建均安全拒绝。混用入口、容量耗尽、Close 失败后可重新取得资格。
- **CR-011 至 CR-013**　异线程弃用与 GraphPoolEntry 查询交错后恢复先前接受状态。弃用标记采用原子发布，未运行专用竞态检测器。按 GraphExecutor 的请求和授权组合，D32 仅采样与只读附件兼采样均读回 191，写反馈拒绝。CS 用 256 字节表读取偏移 16 和 48 的两行，屏障区间各 16 字节，结果 911，错误绑定、扩展复制和写入均拒绝。
- 传输与绘制反例由分发计数或受控拦截检查，不让非法命令进入驱动。页内几何和 D32 使用同形图授权，真实图执行器另由 Work 覆盖。两卡实际主机内存仍为 coherent，非 coherent 维护及丢失仅有受控路径。产品隐藏启动沿用 OpenGL，未验收 T06 整帧、窗口信号接入、画质或性能。

<a id="b2-evidence"></a>
## B2 · A2 独立复核与注释

2026-12-13，复核 [A2 候选](#a2-evidence)。补注前两次核对清单均匹配。B1 首审与 B2 复核的实际档位、模型及推理级别均待维护者确认。[本轮问题单和回执](review-signed.md#b2-evidence)记录各项结论、输入摘要与限制。

- **代码未通过**　15 项中 11 项复核通过。P1 仍有 CR-005 交错请求丢失缓冲读状态、CR-008 直接索引绘制未排除不可达切片。P2 仍有 CR-012 仅采样 D32 的图尾与再导入状态不一致、CR-014 包装在操作被拒后遗失物理录制状态。交回 A 沿原编号整改。9.3 未签收，第 10 组待办。
- **实际核验**　用 A2 库独立重建 B1 原反例、A2 扩展用例及 [B2 追加用例](../../../../build/d18-t05/b2/Edges.cpp)。Debug 和 Release 均在 Intel、NVIDIA 的直接与包装入口重放。原反例已纠正，新增组合见 [Debug](../../../../build/d18-t05/b2/Debug-Edges.log) 和 [Release](../../../../build/d18-t05/b2/Release-Edges.log)。直接索引绘制用例在驱动前拦截分发，图交接由实际执行器验证。窗口、GL、产品隐藏启动、Work 及 Limits 复用 A2。
- **注释可读性通过**　核对 B1 覆盖的 30 份第一方文件，在 A2 改动的 11 份源码及头文件补充或更新切片代际、对齐、读域、图状态与权限、包装生命周期等说明。对照 [A2 副本](../../../../build/d18-t05/b2/A2)确认有效代码、编译指令和宏续行未变。下一轮保留[补注结果](../../../../build/d18-t05/b2/annotations.json)，随修正复核受影响的说明。

<a id="a3-evidence"></a>
## A3 · B2 退回项整改与自检

2026-12-13。继续 9.2，按[签收问题单](review-signed.md)中的 B2 复核意见处理 CR-005、008、012、014。原有 11 项 B 通过记录及 4 项待复核勾选保持不变。建议仍按 X 档复核，关注交错状态请求、直接索引的有符号取址、跨图交接和被拒操作后的资格。9.3 和第 10 组待独立复核及签收。

### 整改结果

- **CR-005**　同组缓冲请求分资源合并。Common 可单独消费缓冲抽象依赖，图像待决布局保留到本组提交。A 的 CopySource、VertexBuffer 相邻或被 B 的普通、永久请求隔开，均得到 `0x2004`，提交后均读回 113。同态首读与下组不继承旧用途另有断言。复测永久只读拒写、关闭恢复及相容多读。
- **CR-008**　直接索引绘制按有符号基址、无符号索引上界与缓冲容量求可达元素，再和授权切片求交。R16 基址 2 与 -1 的合法例实际读回像素 10。基址 2 只授权前 16 字节、图外基址 8 及基址 -65535、-65536 的不可达例均零次绘制、零票据。原间接页内绘制保留像素 17。CPU 没有读取 GPU 索引，实际记录内容仍由生产方负责。
- **CR-012**　保留图声明的 D32 组合状态，按实际图像角色选择物理读取和布局。实际 GraphCompiler 与 GraphExecutor 在同一打开列表上连续执行两张图，有无附件角色均核对图尾、状态查询和关闭提交观察为 1120。Probe 另验仅采样及只读附件兼采样读回 191，拒绝写反馈。
- **CR-014**　包装在实际关闭后释放即时占用，重开被拒应保留仍有效的关闭包。多层包装传递底层阶段和常量失效。工作线程串行尝试 Close 或 Open 被拒后，原 owner 可继续关闭、提交，双层包装也能正常提交。覆盖前缀预检失败后重试、常量错误及未配对计时关闭后重新录制。未启用并行录制。

### 输入、回执和限制

分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，无暂存。修改前比对 [B2 问题单副本](../../../../build/d18-t05/a3/B2.md)、B2 的 30 份补注和 31 项证据以及 A2 的输入、产物和回执。保留所有补注并更新受影响的说明。相对 B2 共 8 份 C++ 或头文件以及 [RHI 说明](../../../../RHI/README.md#vulkan-commands)变化，新增审查范围包括 [Common 跟踪器头](../../../../RHI/Common/StateTracking.hpp)与[包装声明](../../../../RHI/Validation/ValidationBackend.hpp)。

[A3 清单](../../../../build/d18-t05/a3/handoff.json) SHA-256 为 `84608b42e13e8a5686fc19ee87e298c0521cb503f5f20125d3d34468f7930be0`。从仓库根执行 `python -B build/d18-t05/a3/Candidate.py` 已匹配。包括 33 份实现和说明、5 份合同及构建说明、41 份输入、88 份二进制及链接图、21 份回执。清单核对源文件、对象、静态库和实际链接、运行输入及各组结果。任务勾选、开发状态和问题单另核对，未包含在摘要内。

- `cmake -S . -B build/d18-t05/a3/product -G "Visual Studio 17 2022" -A x64`。分别运行 `cmake --build build/d18-t05/a3/product --config <配置> --parallel 6 --target PhysaraRHIVulkan PhysaraRenderGraph PhysaraPlatform`，独立输出保留 A2 和 B2。
- [开发工程](../../../../build/d18-t05/a3/CMakeLists.txt)使用同配置新库。[Run.ps1](../../../../build/d18-t05/a3/Run.ps1) 以 `-Tag a3 -Config Debug -Target Checks -Configure` 及 `-Tag a3 -Config Release -Target Checks` 运行。[Edges](../../../../build/d18-t05/a3/Edges.cpp) 在 B2 用例上加入结果断言、合法绘制实际读回、负基址、同态首读和多层包装的失效恢复。其余消费者复用现有源文件与固定 Shader 输入并重新链接执行。复测时另用输出目录，避免覆盖原产物。

| 检查 | Debug | Release |
|---|---|---|
| 正式 RHI、Vulkan、RenderGraph 与 Platform | [构建](../../../../build/d18-t05/a3/lib-Debug.log) | [构建](../../../../build/d18-t05/a3/lib-Release.log) |
| 独立消费者和通用头 | [编译链接](../../../../build/d18-t05/a3/a3-Debug-link.log) | [编译链接](../../../../build/d18-t05/a3/a3-Release-link.log) |
| B2 组合反例及边界 | [Edges](../../../../build/d18-t05/a3/a3-Debug-Edges.log) | [Edges](../../../../build/d18-t05/a3/a3-Release-Edges.log) |
| A2 扩展反例与正例 | [Probe](../../../../build/d18-t05/a3/a3-Debug-Probe.log) | [Probe](../../../../build/d18-t05/a3/a3-Release-Probe.log) |
| 执行、图接管、读回、退休及受控失效 | [Work](../../../../build/d18-t05/a3/a3-Debug-Work.log) | [Work](../../../../build/d18-t05/a3/a3-Release-Work.log) |
| 容量及整批重试 | [Limits](../../../../build/d18-t05/a3/a3-Debug-Limits.log) | [Limits](../../../../build/d18-t05/a3/a3-Release-Limits.log) |
| NVIDIA 隐藏窗口与关闭 | [Window](../../../../build/d18-t05/a3/a3-Debug-Window.log) | [Window](../../../../build/d18-t05/a3/a3-Release-Window.log) |
| Intel GL 录制、图接管和事件 | [Gl](../../../../build/d18-t05/a3/a3-Debug-Gl.log) | [Gl](../../../../build/d18-t05/a3/a3-Release-Gl.log) |

两配置各六个程序均退出 0。离屏按 [A1 设备 UUID](#a1-evidence) 核对 Intel 101.6129 与 NVIDIA 621.01，队列族 0，直接与 Validation 两入口。Debug 实际加载 Khronos 层，设置 `VK_LAYER_VALIDATE_SYNC=1`，未见 VUID、同步危险或层错误和警告。Release 未请求原生层。非法绘制以分发钩子拦截计数，合法绘制转交驱动。异线程反例在每次调用结束后再切回 owner，未运行竞态检测器。主机存储均为 coherent，非 coherent 与设备丢失采用受控对照。此次未重跑 Physara 编辑器启动，A2 隐藏启动仅作历史参考。未评估 T06 整帧、产品 Vulkan 呈现或性能。

<a id="b3-evidence"></a>
## B3 · A3 独立复核与注释

2026-12-13，补注前两次匹配 [A3 清单](#a3-evidence)。实际首审和各次复核的档位、模型、推理级别均待维护者确认。[问题单与本轮回执](review-signed.md#b3-evidence)保留版本、复测条件与限制。

- **代码未通过**　保留此前 11 项通过结论。CR-005 的组内读合并和 CR-014 的包装生命周期通过。仍需修正 [CR-008 双流索引授权](review-signed.md#b3-cr-008)、[CR-012 仅采样 D32 永久只读回归](review-signed.md#b3-cr-012)。另登记 [CR-016 非重叠自复制](review-signed.md#b3-cr-016)。共 16 项，通过 13 项，交 A 整改 3 项。9.3 与第 10 组保持待办。
- **实际核验**　独立链接 A3 库，在 Debug、Release 及 Intel、NVIDIA 的两种入口重放 B1、A2、B2、A3 用例。上轮 4 个原组合已纠正。[追加用例](../../../../build/d18-t05/b3/Combinations.cpp)在 A3 与 A2 上对照运行。问题绘制在驱动前拦截，图状态核对实际编译和执行，合法自复制读回四个值。窗口、GL、Work 和 Limits 复用 A3，未重跑编辑器。
- **注释可读性通过**　覆盖 32 份第一方源码、头文件及 CMake 文件。新增核对 Common 跟踪器头和 Validation 包装声明。在 8 份改动文件中更新待决表、用途合并、逐属性取址、深度采样角色及多层包装的失败状态。已逐文件比对[补注后的摘要](../../../../build/d18-t05/b3/annotations.json)与 [A3 副本](../../../../build/d18-t05/b3/A3)，补注未改变有效代码、编译指令或宏续行。

<a id="a4-evidence"></a>
## A4 · B3 退回项整改与自检

2026-12-13。继续 9.2，按[签收问题单](review-signed.md)修正 CR-008、012 和新增的 CR-016。保留 B 已通过的 13 项与 3 项待复核记录。建议沿用 X 档，复核多流授权、永久权限与图尾表示的边界，以及自复制双端授权。9.3 和第 10 组待 B 独立复核及签收。

### 修正与观察

- **CR-008**　从每个完整属性可读的字节范围计算元素编号区间，按共同顶点编号求交。分段授权不跨越空洞，实例属性另按实例参数检查。两条流各自合法但只能读取 2–4 与 5–7 时，绘制分发为 0，图归还失败，无提交票据。相同范围、乱序多段、不同绑定偏移和步长、独立实例流均实绘读回 10。Edges 另查正负基址与 R16 可达上限，Probe 的原页内间接绘制仍读回 17。索引实际内容继续由生产者保证。
- **CR-012**　无附件 D32 按采样用途核对永久约束、批前冲突和原生依赖。通过权限检查后，保留图交接所要求的公开状态。实际编译及执行的采样 Pass 在普通、永久待发布和已接受三组均进入回调并成功提交，入口和 final 为 96。补测待发布、已接受及同批前项声明时 final 为 1120，均核对查询与输出。带初态恢复的补充用例首次把 Common 初态和 96 的 final 混用，图编译器按合同拒绝。改为初态与 final 同为 96 后通过，未改编译规则。纯 DepthRead、具备真实附件角色的永久只读冲突、写入和其它格式越权仍拒绝。采样回调核对对象解析，实际像素由 Probe 的两组 191 读回另证。
- **CR-016**　一次请求联合复制用途时允许普通设备缓冲的非重叠自复制，不扩大初态、永久声明或连续请求的合并范围。将 16 字节缓冲的首个值 37 复制到第三个值，三个模式的结果都是 37、2、37、4。缺少源或目标权限、范围重叠、永久只读和顺序请求对照均未发出原生复制。CR-005 的同组交错读取仍为 `0x2004`，实际读回 113，写转读和关闭恢复均通过。

### 候选与验证

分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，无暂存。已核对 [B3 问题单副本](../../../../build/d18-t05/a4/B3.md)、32 份补注摘要、57 项 B3 证据和 A3 输入、产物、回执。相对 B3 的实际变化仅为 [CommandGraphics.cpp](../../../../RHI/Vulkan/CommandGraphics.cpp)、[CommandStates.cpp](../../../../RHI/Vulkan/CommandStates.cpp)、[Synchronization.cpp](../../../../RHI/Vulkan/Synchronization.cpp)、[Texture.hpp](../../../../RHI/Vulkan/Texture.hpp) 及 [RHI 使用说明](../../../../RHI/README.md#vulkan-commands)。保留上游许可和 B 的补注，同步修订受影响的解释。

[A4 清单](../../../../build/d18-t05/a4/handoff.json) SHA-256 为 `7b42834f78d8f92365fdcdfda423b06844b865fd4144c7be3b35af0d99bbd392`。仓库根运行 `python -B build/d18-t05/a4/Candidate.py` 已匹配。包含 33 份实现及说明、5 份参考、35 份输入、68 份二进制及链接图、17 份回执。核对实际源码与未跟踪路径、对象和库、链接模块、测试输入、设备身份及各组观察。计划状态、任务及问题单另行核对。

- 在 `build/d18-t05/a4/product` 独立配置根工程，使用 VS 2022 x64。按 Debug、Release 分别执行 `cmake --build build/d18-t05/a4/product --config <配置> --parallel 4 --target SPIRV-Tools-static spirv-cross-core glfw PhysaraRenderGraph` 和 `cmake --build build/d18-t05/a4/product --config <配置> --parallel 6 --target PhysaraRHIVulkan`。
- [临时工程](../../../../build/d18-t05/a4/CMakeLists.txt) 以同配置新库重新链接四个消费者。[Combinations](../../../../build/d18-t05/a4/Combinations.cpp) 沿用 B3 的 Twin.vert.spv 并增加正反例和断言。Edges、Probe、Work 分别复用 A3、A2、A1 的用例源码及固定输入。首次配置使用 [Run.ps1](../../../../build/d18-t05/a4/Run.ps1) 的 `-Configure`，最终实跑参数为 `-Tag a4 -Config <配置> -Target Checks`。独立重建使用新目录，避免覆盖原始回执。

| 检查 | Debug | Release |
|---|---|---|
| 正式 Vulkan 静态库 | [构建](../../../../build/d18-t05/a4/lib-Debug.log) | [构建](../../../../build/d18-t05/a4/lib-Release.log) |
| 临时消费者链接 | [链接](../../../../build/d18-t05/a4/a4-Debug-link.log) | [链接](../../../../build/d18-t05/a4/a4-Release-link.log) |
| B3 组合反例与补充对照 | [Combinations](../../../../build/d18-t05/a4/a4-Debug-Combinations.log) | [Combinations](../../../../build/d18-t05/a4/a4-Release-Combinations.log) |
| 多次整改的基址、交接与包装状态 | [Edges](../../../../build/d18-t05/a4/a4-Debug-Edges.log) | [Edges](../../../../build/d18-t05/a4/a4-Release-Edges.log) |
| 图授权、常量、传输与间接绘制 | [Probe](../../../../build/d18-t05/a4/a4-Debug-Probe.log) | [Probe](../../../../build/d18-t05/a4/a4-Release-Probe.log) |
| 执行、图接管、读回和退休 | [Work](../../../../build/d18-t05/a4/a4-Debug-Work.log) | [Work](../../../../build/d18-t05/a4/a4-Release-Work.log) |

以上程序两配置均退出 0。按 [A1 的设备 UUID](#a1-evidence) 确认 Intel 101.6129、NVIDIA 621.01，均为族 0，直接与 Validation 两入口。Debug 实际载入 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，未见 VUID、同步危险或层错误和警告。Release 未请求原生层。非法绘制由钩子拦截计数，合法绘制提交驱动。本轮没有修改公共层、窗口、产品或 GL，未另跑窗口、GL、独立 Limits 或编辑器。两卡均为 coherent，非 coherent 及设备丢失仍只有受控证据。未评估 T06 整帧、呈现接线或性能。

<a id="b4-evidence"></a>
## B4 · A4 独立复核与注释

2026-12-13，补注前两次匹配 [A4 候选](#a4-evidence)。首审及各次复核的实际档位、模型和推理级别待维护者确认。详见[问题单和 B4 回执](review-signed.md#b4-evidence)。

- **代码未通过**　B3 的三个原反例已纠正。CR-012、016 通过，累计 16 项通过 15 项。仅 [CR-008](review-signed.md#b4-cr-008) 交回 A。两条实例流分别只授权实例 2 和 5 时，DrawIndirect 和 DrawIndexedIndirect 均到达分发，图归还成功。9.3 和第 10 组保持待办。
- **实际核验**　独立链接 A4 库，在两配置、两卡、直接和包装入口重放 B3 原组合及 A4 的四个检查程序。另用 [B4 追加用例](../../../../build/d18-t05/b4/More.cpp)拦截上述错误分发，合法单段和乱序多段均实绘读回 12。永久只读 D32 在待发布和已接受两组均读回 191，完成观察为 1120。自复制在三种模式均保留哨兵。未另跑窗口、GL、独立 Limits 或编辑器。
- **注释可读性通过**　对照 32 份文件的覆盖记录，补充 4 份源码或头文件的区间求交、实例取址、深度标记、永久约束和联合复制说明。对比 [A4 副本](../../../../build/d18-t05/b4/A4)与[补注结果](../../../../build/d18-t05/b4/annotations.json)，有效代码、编译指令及宏续行不变。

<a id="a5-evidence"></a>
## A5 · B4 退回项整改与自检

2026-12-13。继续 9.2，处理 [CR-008](review-signed.md#b4-cr-008) 的间接实例流反例。保留 B4 已通过的 15 项及本项的待复核标记。建议 B 沿用 X 档，复核两种间接绘制的实例授权、混合输入及失败后不可提交的条件。实际配置和签收由 B 记录，9.3 与第 10 组保持待办。

### 修改与判定

[Packet::Geometry](../../../../RHI/Vulkan/CommandGraphics.cpp) 沿用输入布局已有的属性数量上限，在同一个固定数组的两端分别收集未知取址的逐顶点和逐实例属性。两组独立调用 UseGeometry。各实例流用自己的绑定基址、属性偏移、步长和宽度换算可读编号，只有共同可达的区间才登记访问。直接绘制仍核对首实例和数量指定的完整范围。具体间接参数和索引内容由生产者保证，未增加 CPU 回读。

- B4 两条流分别只授权实例 2、5 的反例中，Draw、DrawIndirect 和 DrawIndexedIndirect 均为零绘制分发，图归还失败。关闭后尝试提交，票据为 0，原生提交计数不变。非法分发用钩子保护，不送入驱动。
- 对两种间接绘制，第二条流改用不同绑定偏移，使相同字节范围对应不同实例时也拒绝。分段授权只包含实例 1、3 时不会把中间的 2 误判为可读。两条流都授权 2，或第二条乱序授权 5、2 时，实际绘制均读回 12。
- 第二流采用绑定偏移 4、属性偏移 4、步长 12 时，实例 2 起于字节 32，与第一流的字节 16 不同，读回 12。逐顶点流授权顶点 3–5、逐实例流只授权实例 2 时，两种间接绘制均读回 12。A4 的混合输入和原页内间接绘制分别仍为 10 和 17。

### 交接输入与回执

分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，暂存为空。已核对 [B4 问题单副本](../../../../build/d18-t05/a5/B4.md)、32 份补注摘要、57 项 B4 证据及 A4 清单中的输入、产物和回执。相对 B4 仅变更 CommandGraphics.cpp 和 [RHI 使用说明](../../../../RHI/README.md#vulkan-commands)，保留本轮补注并同步修订实例分组说明。

[A5 清单](../../../../build/d18-t05/a5/handoff.json) SHA-256 为 `76c098848568d053da801b10633d35f37bbb15bed7070f19156e3c8a2fb56039`。补注前从仓库根运行 `python -B build/d18-t05/a5/Candidate.py`，本轮已匹配。包含 33 份实现及说明、5 份合同及构建说明、38 份输入、72 份产物与链接图、19 份回执。核对 Git 基准、未跟踪集合、变更范围、源文件与对象和库、链接模块、两台设备及每组结果。任务、计划状态和问题单另行核对。

- 正式工程用 VS 2022 x64 单独配置至 `build/d18-t05/a5/product`。按 Debug 和 Release 分别构建 `SPIRV-Tools-static spirv-cross-core glfw PhysaraRenderGraph` 及 `PhysaraRHIVulkan` 目标。临时[消费者工程](../../../../build/d18-t05/a5/CMakeLists.txt)按配置链接本轮的新库。
- [More](../../../../build/d18-t05/a5/More.cpp) 继承 B4 输入，补充分发、归还、拒绝提交断言及不同布局的对照。复用 B4 的 Instances.vert.spv、B3 的 Twin.vert.spv 及已有 Shader 输入。其余四个消费者沿用原用例源码，重新链接并实跑。执行 [Run.ps1](../../../../build/d18-t05/a5/Run.ps1) 的参数为 `-Tag a5 -Config Debug -Target Checks -Configure` 和 `-Tag a5 -Config Release -Target Checks`。重建时使用独立输出目录以保留回执。

| 检查 | Debug | Release |
|---|---|---|
| Vulkan 静态库 | [构建](../../../../build/d18-t05/a5/lib-Debug.log) | [构建](../../../../build/d18-t05/a5/lib-Release.log) |
| 独立消费者 | [链接](../../../../build/d18-t05/a5/a5-Debug-link.log) | [链接](../../../../build/d18-t05/a5/a5-Release-link.log) |
| B4 实例授权反例及补充对照 | [More](../../../../build/d18-t05/a5/a5-Debug-More.log) | [More](../../../../build/d18-t05/a5/a5-Release-More.log) |
| A4 逐顶点授权、混合输入、永久采样和自复制 | [Combinations](../../../../build/d18-t05/a5/a5-Debug-Combinations.log) | [Combinations](../../../../build/d18-t05/a5/a5-Release-Combinations.log) |
| 直接索引基址、跨图交接和包装状态 | [Edges](../../../../build/d18-t05/a5/a5-Debug-Edges.log) | [Edges](../../../../build/d18-t05/a5/a5-Release-Edges.log) |
| 页内间接绘制、绑定、图授权和传输 | [Probe](../../../../build/d18-t05/a5/a5-Debug-Probe.log) | [Probe](../../../../build/d18-t05/a5/a5-Release-Probe.log) |
| 执行、读回和退休 | [Work](../../../../build/d18-t05/a5/a5-Debug-Work.log) | [Work](../../../../build/d18-t05/a5/a5-Release-Work.log) |

两配置各五个程序均退出 0。离屏按 [A1 设备 UUID](#a1-evidence) 核对 Intel 101.6129 与 NVIDIA 621.01，族 0，直接与 Validation 两入口。Debug 载入 Khronos 层并设置 `VK_LAYER_VALIDATE_SYNC=1`，未见 VUID、同步危险或层错误和警告。Release 未请求原生层。本轮未重跑窗口、GL、独立 Limits、编辑器或竞态检测。两卡主机存储均为 coherent，非 coherent 和设备丢失仍仅有受控证据。未评估 T06 整帧、产品呈现或性能。

<a id="b5-evidence"></a>
## B5 · 独立复核通过与签收

2026-12-13，任务 9.3 完成。B 确认 D18-T05 本次 change 的**代码正确性通过，注释可读性通过**。CR-008 本轮关闭，CR-001 至 CR-016 全部复核通过。A 建议 X 档，B1 首审和 B2 至 B5 复核的实际档位、模型与推理级别待维护者确认。第 10 组由 A 在签收后执行。

- **签收输入**　分支 `v2.0`，基准 `3a9e57912f533b92638455b31b25193a6e20e5a5`，暂存区为空，含 18 份未跟踪文件。[A5 清单](#a5-evidence)在补注前两次匹配。以该清单为基准，按 [B5 注释摘要](../../../../build/d18-t05/b5/annotations.json) 覆盖同名 32 项，SHA-256 `25cdab9f080d1cd80a721c1ef7dfb7e714243075569854aaa7227fb58966ebb4`。仅 CommandGraphics.cpp 注释变化，已核对有效代码、编译指令和宏续行。保留其余 31 份第一方文件的注释及 A5 的 RHI 使用说明。
- **复核依据**　[CR-008 结论](review-signed.md#b5-cr-008)及[完整回执](review-signed.md#b5-evidence)。B 在独立目录重建 B4 原反例和 A5 五个检查程序，另验 16 个属性占满数组时的分组。13 个逐顶点属性覆盖顶点 3–5，三条逐实例流分别授权 `{1,2}`、`{2,3}`、`{3,1}`。两两相交但无共同实例时，两种间接绘制均零分发、零提交、零票据。仅给第三流补上实例 2 后均读回 12。直接基址、页内间接、永久采样、非重叠复制和执行退休回归通过。
- **证据及限制**　[65 项输入、产物及回执摘要](../../../../build/d18-t05/b5/proof.json) SHA-256 `a7e0e43c155bdec14b79be29c368ecf32dbc26406779f325d65b7e940e326364`。两卡、两配置、直接与包装入口均实跑。Debug 启用 Khronos 层与同步验证，Release 未请求原生层。错误绘制在驱动前拦截，合法正例实际读回。非 coherent 与设备丢失为受控证据。B5 未另跑窗口、GL、独立 Limits、编辑器或竞态检测器，未验收 T06 和性能。

<a id="signed-inputs"></a>
## 10.1 · 签收输入与独立审查

2026-12-13，A 按 [B5 签收结论](review-signed.md#b5-evidence)核对 `v2.0` 工作区，基准为 `3a9e57912f533b92638455b31b25193a6e20e5a5`，无暂存项。保留签收时的 18 个未跟踪文件清单，其中 13 个属于 Vulkan 实现。B 签收后未修改产品源码、构建配置或着色器输入。

- [签收原件](../../../../build/d18-t05/final-verify/CodeReview-signed.md)逐字节留存，SHA-256 为 `36065dfd132b91b3dc8de5e0b3e4a8ed96e5cc4faa4b84a4c780698fe4366191`。[阅读副本](review-signed.md)只调整相对链接，轮次、勾选和当时的状态原样保留。原件与原生回执位于本机 build 目录，阅读副本随 change 留存。
- [核对清单](../../../../build/d18-t05/final-verify/signed-inputs.json)的 SHA-256 为 `5679979828edc5c1ea8f65498f8c246fc9c670f62c39c2fa3da3f0c65f20f82c`。按 A5 清单和 B5 注释摘要核对 32 份第一方实现、头文件及构建文件和 RHI/README.md，另核对 5 份参考、38 份检查输入、72 份产物与链接图、19 份回执、B5 的 65 项证据和 9 项补跑输入。仅 CommandGraphics.cpp 相对 A5 有注释变化，有效语句、宏续行及指令不变。重新核对来源表与 14 份 B5 回执的设备、层、链接对象及正反例。
- A 建议 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，交接时对应 GPT-6.3 Astra / `max`。B1 首审与 B2 至 B5 复核的实际档位、模型和推理级别待维护者确认。B1 提出 11 项 P1 和 4 项 P2，B2 通过 11 项。B3 通过 CR-005、014，新增 P2 的 CR-016。B4 通过 CR-012、016，B5 通过 CR-008。16 项均有 A 整改与 B 复核记录，B 已分别签收正确性和注释可读性。完整文件覆盖与职责、合同、流程说明见[签收问题单](review-signed.md)。

<a id="final-verify"></a>
## 10.2 · 签收版最终验证

2026-12-13，A 验收 D18-T05 的单队列串行录制、提交、同步、执行、可见性和完成退休。对照 [T05 的计划与架构依据](../../../../Docs/Developments/D18-Vulkan.md#d18-t05)、[提案](proposal.md)与[设计](design.md)，按 `spec-driven` 核对以下三项。

| 维度 | 核对结果 |
|---|---|
| 完整性 | 四类工件齐全。第 1 至 9 组及 10.1 已完成。增量仅新增 13 项需求、37 个场景，无修改、删除或改名。核对时剩本项与 10.3，完成同步后再检查最终计数。 |
| 正确性 | 13 项需求均有实现与直接消费者，37 个场景均有对应证据。下表区分实机与受控结果，未将退出码或单一层检查作为通过依据。 |
| 一致性 | 设计 1–3 保留冻结来源、逻辑列表和物理录制边界，成功提交后才发布批次。4–6 由同一跟踪和依赖路径服务三种模式，传输主动退出渲染。7–9 区分主机借用、版本、查询与真实完成。符合既有 RHI 包装和宿主所有权约定。 |

<a id="final-native"></a>
### 本次实跑与匹配复用

- **本次实跑**　从仓库根在独立目录 `build/d18-t05/final-verify/product` 配置 Visual Studio 17 2022 x64，构建 Release 的 Physara 与 PhysaraRHIVulkan。另以 [CMake 工程](../../../../build/d18-t05/final-verify/CMakeLists.txt)配置 out 并构建 Checks，公共头按 `/W4 /WX` 编译。执行 [Run.ps1](../../../../build/d18-t05/final-verify/Run.ps1) 的 `-Tag verify -Config Release -Target Checks`。七次运行均退出 0，未见 VUID、同步危险或层错误和警告。Release 未请求原生验证层。
- **数值与身份**　[核对程序](../../../../build/d18-t05/final-verify/Final.py)核查签收摘要、用例输入、对象与库先后关系、链接图、可执行文件及生成包 EditorUi.pshader。[本次清单](../../../../build/d18-t05/final-verify/native.json)含 6 项输入、46 项产物和 12 份日志，SHA-256 为 `04bc2ddf2a654007980c3a559dd40e5ff9a3b72e70037458e0c4031cae0438ae`。实跑 [Work](../../../../build/d18-t05/final-verify/verify-Release-Work.log)、[More](../../../../build/d18-t05/final-verify/verify-Release-More.log)、[Capacity](../../../../build/d18-t05/final-verify/verify-Release-Capacity.log)，排除诊断文本、加载器输出与计时波动后，三者逐行匹配 B5 对应用例。Work 每卡跟踪的十类对象全部释放。[Limits](../../../../build/d18-t05/final-verify/verify-Release-Limits.log)验证 128 份录制、4096 个事件和 256 个计时查询的容量与归还。
- **环境与消费者**　离屏核对 [A1 记录的 UUID](#a1-evidence)，Intel 101.6129 与 NVIDIA 621.01 均为族 0，覆盖直接设备和 Validation。[窗口](../../../../build/d18-t05/final-verify/verify-Release-Window.log)在 NVIDIA 检查取消、重建、RHI 收拢及受控失效。[GL](../../../../build/d18-t05/final-verify/verify-Release-Gl.log)在 Intel 核对作用域、事件和采样器配对。[默认产品](../../../../build/d18-t05/final-verify/verify-Release-Physara.log)以 `--hidden --poll-limit=3` 启动退出。
- **匹配复用**　按[签收输入](#signed-inputs)复用 B5 的 Original、Extended、Capacity、Combinations、Edges、Probe、Work 两配置实跑，覆盖原始反例及修正。Debug 实际载入 Khronos 验证层并设置 `VK_LAYER_VALIDATE_SYNC=1`。本次未重建 Debug。签收前后唯一的源码差异是注释，未改变这些程序消费的行为。
- **边界**　两卡均使用 coherent 主机内存，flags 为 15、14。非 coherent 维护通过能力副本控制，在实际分配上往返 133 字节。设备丢失、计数失败、错误返回、缺失能力及计时回绕由受控对照验证。未实测原生非 coherent 内存或真实设备丢失，RGB32_FLOAT 正例仅 Intel 可用。未运行竞态检测器，未验收并行录制、性能、产品整帧或呈现。测试调用方先查 Fatal 的协议仍须由 T06 接入产品提交点。

### 按规格顺序核对场景

场景编号按[增量规格](specs/vulkan-command-execution/spec.md)从上到下计数。下表列出实现入口和决定通过与否的观察。除注明包装与宿主的条目，源文件均在 RHI/Vulkan。用例名对应 [B5 的两配置回执](review-signed.md#b5-evidence)与本次签收版补跑。

| 需求与场景 | 实现入口 | 检查与结果 |
|---|---|---|
| 1–3 录制归属 | [CommandList.cpp:176](../../../../RHI/Vulkan/CommandList.cpp#L176)、[ValidationCommandList.cpp:295](../../../../RHI/Validation/ValidationCommandList.cpp#L295)、CommandListExtra.cpp:49 | Work、Edges 和 Limits 核对在途重开、即时占用、包装重试及非法队列。未支持的计数绘制无分发。 |
| 4–6 整批接受 | [Queue.cpp:175](../../../../RHI/Vulkan/Queue.cpp#L175)、[ValidationDevice.cpp:3581](../../../../RHI/Validation/ValidationDevice.cpp#L3581) | Work、Limits 和 Probe 检查非法后项、准备失败和弃用。合法首项可重试，已接受 2、完成 0 时三份录制仍保活，放行后完成至 2。 |
| 7–9 内容与前态 | [Synchronization.cpp:243](../../../../RHI/Vulkan/Synchronization.cpp#L243)、CommandStates.cpp:246 | Work 保留 7×5 图案并只更新 3×2 区域。Edges、Combinations 与 Probe 核对永久状态冲突、未触及单元和池观察的弃用、接受与完成。 |
| 10–12 授权与归还 | [CommandStates.cpp:274](../../../../RHI/Vulkan/CommandStates.cpp#L274)、[ImmediateGraphics.hpp:173](../../../../RHI/ImmediateGraphics.hpp#L173)、Synchronization.cpp:345 | Work 和 Probe 检查图尾失败不发布读回、阶段撤权、结构化表与显式模式缺项。图结束后复制读回 113、116，非重叠自复制三种模式得到 37、2、37、4。 |
| 13–15 生产者与消费者 | [Synchronization.cpp:206](../../../../RHI/Vulkan/Synchronization.cpp#L206)、CommandBindings.cpp:164 | Work、Probe 和 Combinations 验证同态写、跨批多读域、读后写和不相交对照。相同读域首次一条、重复零条屏障，深度采样读回 191，重叠写反馈被拒。 |
| 16–18 图形与计算 | [CommandGraphics.cpp:260](../../../../RHI/Vulkan/CommandGraphics.cpp#L260)、[CommandBindings.cpp:232](../../../../RHI/Vulkan/CommandBindings.cpp#L232) | Work 覆盖动态视口、目标切换、混合、剔面、双采样器与间接调度。Probe、More、Capacity 核对非零偏移及逐顶点和逐实例授权。16 个属性下无共同实例时两种间接绘制均零分发、零提交，补齐实例 2 后读回 12。 |
| 19–21 传输作用域 | [CommandBuffers.cpp:187](../../../../RHI/Vulkan/CommandBuffers.cpp#L187)、[CommandTextures.cpp:237](../../../../RHI/Vulkan/CommandTextures.cpp#L237) | Work 在零待发屏障时结束绘制再复制，读回 935，续画得到 13、14、16、18。按类型清除、矩形复制、过滤值 0.5 和缺少 mip 权限的负例通过。 |
| 22–24 上传与常量版本 | [CommandBuffers.cpp:71](../../../../RHI/Vulkan/CommandBuffers.cpp#L71)、CommandBindings.cpp:126 | Work 覆盖 70004 字节更新、源覆盖、填充行、有限槽位的耗尽和归还。重复使用集合读回 307、714，Probe 的错误 push 和 volatile 写入均无调度。 |
| 25–27 主机可见性 | [Buffer.cpp:251](../../../../RHI/Vulkan/Buffer.cpp#L251)、[CommandTextures.cpp:186](../../../../RHI/Vulkan/CommandTextures.cpp#L186) | Work、Probe 检查行距 64、未就绪时保留输出哨兵 899、映射互斥及读回发布。受控维护顺序为先刷新、完成后失效，尾段 [128,150) 与失败路径符合预期。 |
| 28–30 查询 | [Queries.cpp:84](../../../../RHI/Vulkan/Queries.cpp#L84)、Queries.cpp:218 | Work 和 Limits 核对事件只捕获先前批次、成对计时、未解析复用、容量与超时。时间戳按 36 或 64 位解释，受控回绕差为 3，缺少能力时拒绝计时。 |
| 31–33 在途与退出 | [CommandList.cpp:134](../../../../RHI/Vulkan/CommandList.cpp#L134)、Queue.cpp:75、[VulkanDeviceHost.cpp:484](../../../../Platform/VulkanDeviceHost.cpp#L484) | Work 和 Window 覆盖提前释放、显式保活、16 与 17 分批回收，跟踪对象最终归零。未提交录制仍持有时宿主允许重试，交换链图像无独立删除。 |
| 34–36 失败与丢失 | [Queue.cpp:106](../../../../RHI/Vulkan/Queue.cpp#L106)、Device.cpp:171、[Work.cpp:614](../../../../build/d18-t05/Work.cpp#L614) | Work 以真实已接受批次对照受控准备、提交与计数失败。测试消费者否决伴随 Fatal 的非零候选，失败编号无等待，不虚增完成。失效清理的队列空闲只用于销毁。 |
| 37 可追溯验收 | [来源映射](../../../../RHI/README.md)、[签收输入](#signed-inputs)、[原生证据](#final-native) | 核对实际链接、设备、层和包，按数值和分发次数验收小图与离屏链。另查公共头编译、窗口、GL 及默认产品启动。 |

本轮未发现未解决的行为缺陷或设计偏差。第 10 组的任务计数与严格校验结论随同步记录更新。

<a id="spec-sync"></a>
## 10.3 · 同步与归档前核对

2026-12-13，按本地 OpenSpec 1.13.2 的 `spec-driven` 工件路径和 specs 指令核对唯一增量。创建 [vulkan-command-execution 主规格](../../../specs/vulkan-command-execution/spec.md)，SHA-256 为 `c4f54b391d0415387c376c1570016b7a6c2c19e1e7e425d5160f03e5c20c10b8`。标题及需求分区按主规格格式调整，Purpose、13 项需求与 37 个场景逐字一致。与[同步前清单](../../../../build/d18-t05/final-verify/before-specs.json)比对，原有 56 份规格均未改变。[主规格严格校验](../../../../build/d18-t05/final-verify/sync-specs.json)通过 57/57。归档时跳过重复写入规格。

<a id="archive-close"></a>
## 归档收尾

2026-12-13，D18-T05 已验收归档。A 完成签收输入核对、[场景验证](#final-verify)和[规格同步](#spec-sync)。B5 已独立签收全部 16 项 CR 及注释。T06 接通整帧图、UI 与窗口呈现，待维护者调度，D18 尚未交付。

- **归档前复查**　[工件状态](../../../../build/d18-t05/final-verify/archive-status.json)四项均为 done，[执行清单](../../../../build/d18-t05/final-verify/archive-apply.json)为 42/42，未完成 0。[严格校验](../../../../build/d18-t05/final-verify/before-validate.json)通过 58/58。最终核对完整性、正确性和设计一致性，无未解决的严重问题、警告或建议，无跳过的适用检查。硬件与测试边界见[原生证据](#final-native)。
- **移动与保留**　确认唯一增量已同步后，用 `openspec archive migrate-vulkan-commands-and-retirement --skip-specs --yes --json` [归档](../../../../build/d18-t05/final-verify/archive.json)。[移动前](../../../../build/d18-t05/final-verify/before-move.json)与[移动后](../../../../build/d18-t05/final-verify/after-move.json)六个文件摘要完全一致，含 .openspec.yaml、提案、设计、任务、增量及签收阅读副本。移动后调整相对链接并追加本段。[B5 阅读副本](review-signed.md#b5-evidence) SHA-256 为 `ae8f72979d5531512fec92c256d3e85f709863abbb69de8b462a8c077a5abdd2`，从[签收原件](#signed-inputs)仅重定位链接可重现。
- **归档后复查**　[活动列表](../../../../build/d18-t05/final-verify/after-list.json)为空，[全量严格校验](../../../../build/d18-t05/final-verify/after-validate.json)通过 57/57。[主规格](../../../specs/vulkan-command-execution/spec.md)及原有 56 份规格与同步结果一致。复核 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t05)和[总表](../../../../Docs/Developments/Developments.md#current-stage)，仅推进 T05 的三个验收项及后续入口。
- **留存检查**　恢复实时问题单前，已复核 33 份签收文件、原生清单、六份归档工件及签收阅读副本。对归档、主规格、计划、构建说明及 RHI 来源表检查 1016 处本地链接和定位，无缺失。任务、需求及场景计数一致，`git diff --check` 与未跟踪文本检查通过。
- **问题单恢复**　上述检查全部通过后用 [空模板](../../../../Docs/CodeReview.md.tpl) 恢复实时问题单，逐字节比对一致，SHA-256 为 `50827035bf49b2a7aa7e993062906d3073985200e0f790d84b26f2462288f6e9`。归档中的历史结论仍指向签收副本。
