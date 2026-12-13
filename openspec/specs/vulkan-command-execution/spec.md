# vulkan-command-execution Specification

## Purpose

规定 Physara 在同一 Vulkan 设备的 Graphics 队列上怎样录制、同步并执行图形、计算和传输工作，使调用方能够凭真实接受与完成结果管理资源状态、动态数据版本、查询、读回和安全释放。

## Requirements

### Requirement: Record on the owning graphics queue

设备 SHALL 在实际启用的单条 Graphics 队列上提供串行录制。默认列表 SHALL 支持图形、计算与传输，录制命令本身不向队列提交。默认即时列表独占打开资格，串行非即时列表可以放弃未提交的旧录制再打开。借出的原生队列仅对应本设备的 Graphics 队列。直接设备和 Validation 包装在 Debug、Release 均 SHALL 拒绝错误归属、生命周期、队列和未支持能力，公共数据能判定的错误在委托前拒绝，实际设备条件由后端核对。

#### Scenario: Reuse a logical list while earlier work is in flight

- **WHEN** 一份合法列表打开、录制、关闭并被接受，随后在先前工作完成前再次打开
- **THEN** 新录制身份独立，不继承上一份可执行状态、图授权或动态常量。旧命令存储和引用不被重置，未取得安全存储时明确报告背压

#### Scenario: Reject an illegal recording transition

- **WHEN** 在打开前录制、重复关闭、重开已关闭未提交的默认即时列表，或试图重叠打开即时列表
- **THEN** 被拒绝操作不发出相应原生命令，不篡改已有录制、已关闭工作或其他列表的占用

#### Scenario: Reject unsupported command environments

- **WHEN** 请求独立 Compute 或 Copy 队列、未启用的计数缓冲间接绘制、外部寿命跟踪器或缺少必需分发入口的设备
- **THEN** 明确说明对应缺项，既不伪装成可执行功能，也不以另一队列、静默空操作或假票据替代

### Requirement: Accept a complete batch exactly once

提交 SHALL 整批预检并保留调用方顺序。同一队列每次成功接受产生一个严格递增、非零且不可回绕复用的提交身份。只有真实接受 SHALL 发布本批状态、版本归属和资源观察票据。关闭、预留编号、原生提交返回及完成观察各有独立含义。

#### Scenario: Correct a rejected batch without losing its first list

- **WHEN** 合法关闭的首项之后出现重复、空、未关闭、异设备、错误队列或错误包装的列表
- **THEN** 整批在预检被拒绝，原生提交次数为零，所有合法列表保持原状态。修正后能按顺序提交一次。空批返回零且无副作用

#### Scenario: Distinguish acceptance from completion

- **WHEN** 同批两份列表依次写入和读取同一范围，批次被接受但完成值尚未到达
- **THEN** 后项按前项结果执行，两者获得同一真实票据。重复提交不重放，已接受状态可供后续录制使用，未完成存储仍不可回收

#### Scenario: Discard work with no accepted submission

- **WHEN** 尚未提交的录制被放弃、跟踪失败、关闭失败或底层明确拒绝整个提交
- **THEN** 该次录制不发布永久状态、有效内容、新读回、计时结果或完成目标。仅确认未被设备使用的占用可撤销，既有在途批次保持原责任

### Requirement: Preserve state and content across recordings

初始状态声明 SHALL 与实际存储布局及内容有效性分开。登记已知前态不得产生转换或伪造内容。使用前 SHALL 满足所需状态，关闭时落实要求的恢复，接受后才对后续列表发布永久状态及已跟踪单元的最终事实。不同 mip、层和未触及的单元保持各自状态。

#### Scenario: Preserve Common contents across a partial update

- **WHEN** 新纹理首次写入非对称图案，按保持初态协议回到 Common，下一批仅修改一个区域或层
- **THEN** 读回只在选定位置变化。保留内容的 Common 不被当作可丢弃的首次布局，未提交的覆盖不改变原内容

#### Scenario: Reject stale assumptions and incompatible permanent states

- **WHEN** 某列表声明的进入状态与实际前序结果不符，或在已接受的永久只读状态上请求不兼容写入
- **THEN** 前态可合法衔接时先满足依赖，否则在使用或提交前拒绝。冲突的永久状态不覆盖原值，未知前态不被猜作可读

#### Scenario: Observe a pooled resource through its actual use

- **WHEN** 同次录制多次观察池资源并只改变部分子资源，随后分别走接受、完成和未提交释放路径
- **THEN** 观察能区分同一录制、关闭状态、接受票据、真实完成和确实未使用。未追踪单元保留上次已接受事实，仍有外部引用或未完成访问的存储不被复用

### Requirement: Share one synchronization authority across usage modes

Automatic SHALL 从实际操作推导用途，显式模式 SHALL 核对已提交状态，GraphManaged SHALL 仅消费执行器交付的本阶段用途。三者共用同一状态跟踪与原生依赖发射路径。访问授权 SHALL 区分对象、范围、用途和读写方向，状态合并、绑定命中及共享同一底层存储均不得扩大权限。

#### Scenario: Apply and revoke graph permissions

- **WHEN** 执行器先授权清除，再授权绘制和计算，Pass 尝试修改跟踪模式、复用前一阶段权限或访问另一个 mip、层、分量或字节区间
- **THEN** 合法访问按各自阶段生效，越权命令在原生发出前被拒绝。整缓冲状态不授权额外字节，结构化绑定扩展不授权任意复制或写入

#### Scenario: Restore the owner after a graph failure

- **WHEN** 图执行成功、回调失败、图尾失败或接管归还失败
- **THEN** 仅执行和归还均成功才允许发布本次图输出及读回候选。撤销图权限和两类可执行状态，可用列表恢复 Automatic 并保留已有依赖与引用，失效列表只做合法清理，保留首错

#### Scenario: Require explicit states without automatic repair

- **WHEN** 关闭自动推导后，直接命令缺少已提交的复制、附件、采样或间接参数用途
- **THEN** 相应访问不执行。重新按协议准备后可在有效录制中使用，声明前态不能替代所需转换

### Requirement: Synchronize real producers and consumers

后端 SHALL 按物理范围、访问方向、阶段和图像布局满足 RAW、WAR、WAW 与必要的同态依赖，包括连续命令、不同列表及跨提交使用。只读访问需要的布局变化仍须落实。显式关闭自动 UAV 排序只适用于调用方已保证独立的操作，不能消除其它必要依赖。

#### Scenario: Consume one write in more than one domain

- **WHEN** 计算写入的图像或缓冲随后分别供采样、顶点或间接参数读取以及传输读取，其中一次读取位于下一批
- **THEN** 各消费者都取得写后的预期值。满足第一个读域不使其它读域的依赖丢失，同一依赖不由图和后端各发一次

#### Scenario: Order repeated writes and prior reads

- **WHEN** 缓存命中的两次调度重叠读写同一存储区间，另有不相交区间和同布局只读对照
- **THEN** 后写等待相关前读和前写，结果覆盖顺序正确。状态枚举未变也能建立依赖，不因对象相同就对所有区间发全局屏障

#### Scenario: Separate compatible depth access from feedback

- **WHEN** 同一 D32 范围以只读深度附件和采样共同使用，另有仅采样深度图以及同时写附件并采样相同范围的请求
- **THEN** 前两者的真实布局与对应描述符用途一致，深度测试和采样保留预期值。重叠写反馈在发出工作前拒绝，不以屏障冒充合法化

### Requirement: Execute compatible graphics and compute state

每次执行 SHALL 核对当前设备、管线、帧缓冲、布局、活动资源、动态状态及精确访问。设置候选失败不得使后续绘制或调度误用旧状态。切换执行类型、清除状态和重新录制后 SHALL 重新满足对应前提。引用保活与原生绑定缓存是否命中相互独立。

#### Scenario: Draw an asymmetric target with dynamic state

- **WHEN** 通过相容管线在不同尺寸目标执行直接与索引绘制，使用非零绑定偏移、首顶点、首索引、首实例、局部视口和裁剪区
- **THEN** 选取正确的顶点、索引和实例，保留左上原点、零至一深度、剔面方向、逐附件写掩码、混合及约定的颜色编码。裁剪外哨兵不变，缺少必需动态状态或目标不相容时不绘制

#### Scenario: Consume a new binding version and switch execution domains

- **WHEN** 一次绘制使用跨集合的同图双采样器，随后更换一个采样器并切到读写结构化缓冲与存储图像的计算，再切回图形
- **THEN** 各次执行消费自己的集合、范围及访问权限，旧版本不被覆盖。未建立对应状态、短区间、错误维度、越权写入或超限调度不发出工作

#### Scenario: Issue fixed indirect commands from the selected range

- **WHEN** 合法参数缓冲在非零字节偏移提供单条或多条固定数量绘制、索引绘制或一次间接调度
- **THEN** 执行使用本次参数与各记录的首项和实例信息。索引间接记录按 20 字节步长解释。合法零绘制数不发出工作，错位、跨度溢出、无参数用途、缺少索引或超过实际条数限额均在消费前拒绝。设备生成的记录内容由生产者保证合法

### Requirement: Keep transfers independent of rendering scopes

清除、复制、上传和下采样 SHALL 以各自实际用途执行，先检查角色、格式、样本、范围、重叠、对齐及原生可表示性。每个原生传输入口 SHALL 独立离开不允许该操作的动态渲染作用域，后续绘制按需要恢复附件内容与状态。只接受已支持的单样本组合。

#### Scenario: Copy after a draw with no pending transition

- **WHEN** 两个独立复制端点已满足用途，随后在另一目标绘制，在没有待发屏障时复制并继续绘制
- **THEN** 原生复制发生在渲染作用域之外，读回同时证明复制字节正确、先前附件内容保留且后续绘制生效

#### Scenario: Clear by type and copy exact regions

- **WHEN** 分别清除浮点或归一化颜色、无符号颜色、D32 和整段四字节对齐的合法 UAV 缓冲，再复制非零偏移的缓冲区间与选定 mip、层或面的纹理矩形
- **THEN** 清除不继承绘制裁剪或写掩码，复制保留字节、行序与未选区域。拒绝错类型、越界、非法自重叠和不受支持的 resolve，目标哨兵不变

#### Scenario: Generate only authorized color levels

- **WHEN** 在支持过滤与传输的单样本 RGBA16_FLOAT 二维颜色目标上，以已定义的基础级生成选定后续 mip，随后采样
- **THEN** 各级能取得预期过滤值，未选级不变。单级请求不写入。图模式缺少基础级读取或任一目标级写入权限时，在第一次过滤前拒绝

### Requirement: Own uploaded data and version dynamic constants

成功的命令列表写入 SHALL 在调用返回前消费所需 CPU 源字节。普通更新保留逻辑范围及行序，录制占用、已提交占用和已完成版本 SHALL 分开管理。每次 Draw 或 Dispatch 都须按本次录制的最新有效写入解析 volatile 常量与 push 数据。上传占用有界，容量不足不得覆盖仍在使用的存储。

#### Scenario: Retire small and large updates by their actual users

- **WHEN** 录制普通缓冲的小更新、跨上传区段的大更新和带源行填充的纹理写入，调用返回后立即改写或释放 CPU 源
- **THEN** GPU 消费原始有效字节，不读取行尾填充为像素。新录制不能覆盖先前未完成的区段，物理容量或对齐填充不能扩大逻辑写入

#### Scenario: Resolve current constant versions on every use

- **WHEN** 同一集合按不同于原生顺序提供多个动态常量，先写入并绘制或调度，再改写其中一项且不重新设置状态
- **THEN** 两次消费分别得到各自数据，动态偏移对应正确的集合、binding、元素和实际版本步长。槽 0 有效，未写版本、有效前缀过短、volatile 非零写入起点及错误 push 范围不能借用旧数据

#### Scenario: Bound version pressure and return only eligible slots

- **WHEN** 同一缓冲的有限版本被录制中和已提交未完成的工作占满，随后一个录制被确认弃用或一批真正完成
- **THEN** 耗尽时明确背压或在既定预算内取得独立空间，不做无限等待。只归还对应占用，重新打开的列表须重新写入，不能按 CPU 帧序回收

### Requirement: Hand off host memory and exact staging footprints

专用主机缓冲、上传区段和 staging 纹理 SHALL 遵守方向、借用与实际设备占用。CPU 写后设备消费前完成必要刷新。设备写后 SHALL 建立面向主机读取的依赖，确认对应完成，再按实际内存条件失效缓存并交付指针。非 coherent 维护覆盖所需缓存原子且不超过映射与分配边界。coherent 仅免去显式缓存维护。

#### Scenario: Read a padded texture without publishing stale bytes

- **WHEN** 一份分层或多 mip 的 staging 存储承接奇数宽度矩形的 GPU 复制，在关闭前、提交后未完成时及完成后分别请求映射目标 mip 的单层完整切片
- **THEN** 未就绪时不交付旧指针或改写输出 pitch。合法映射返回选定子资源起点和实际字节行距，按行读取的新值与请求相符。部分切片映射应被拒绝，矩形复制以外的区域不因此获得有效性

#### Scenario: Order both directions of host access

- **WHEN** 分别以专用缓冲和 staging 纹理上传再读回，对照 coherent、非 coherent、跨原子区间和分配尾部
- **THEN** 实际可用路径得到相同内容。非 coherent 的写后刷新和读前失效按合法边界执行，不能影响相邻在途占用。两种路径均禁止冲突借用或在映射期间提交冲突工作

#### Scenario: Reject failed publication and maintenance

- **WHEN** 图执行或归还失败、复制被放弃、写后刷新失败或读前失效失败
- **THEN** 不发布本次有效读回或可消费的失败写入，不把前次数据冒充新结果。受影响存储按实际有效范围停用或恢复，未退休引用及已存在的合法借用仍受保护

### Requirement: Observe accepted events and available GPU timers

Event SHALL 快照设置时本设备队列最后真实接受的值。Timer SHALL 对同一录制内合法配对的设备时间戳报告秒数。轮询非阻塞，显式等待有界，未就绪、超时、失败和有效零值可区分。查询和原生存储均有容量边界，观察或重置不改变提交事实。

#### Scenario: Capture only preceding submissions

- **WHEN** 在提交 A 之后、B 被接受之前设置事件，随后提交 B 并轮询或等待
- **THEN** 只观察 A 及其前序，无须等 B。新建或重置的零快照无等待义务，不证明未提交工作已完成。重复设置未重置的非零快照被拒绝且原快照仍可用

#### Scenario: Time one accepted interval without stale reuse

- **WHEN** 同一录制中不同查询的合法区间重叠，随后尝试跨录制配对、覆盖未解析区间、过早重置或复用旧查询位置
- **THEN** 仅已接受且本代两端均可用的区间提供结果，按队列有效位宽和设备周期换算。无配对、未接受和旧代结果不得返回有效耗时。读取结果不等于整批完成

#### Scenario: Preserve work when timing is unavailable

- **WHEN** 队列无可用时间戳、计时预算已满或完成观察暂超时
- **THEN** 报告对应能力或容量限制，允许可选计时降级，既有查询和事件不被覆盖。超时可继续观察，不推断设备丢失，也不靠全设备空闲取得数据

### Requirement: Retire references only on proven completion

录制 SHALL 在引用原生对象前取得必要的 CPU 所有权，接受后保持命令存储、资源、视图、描述符版本、上传区段和查询至其最后一次相关访问真正完成。正常回收 SHALL 只推进可信完成前缀，不依赖设备空闲、呈现结果、CPU 帧数或计时就绪。工作结束后不得留下无法收拢的设备引用环。

#### Scenario: Release callers before submission and replace in flight

- **WHEN** 录制后释放调用方对管线、帧缓冲、集合、资源及查询的持有，再提交并用新集合或新上传版本发起另一批
- **THEN** 自动保活的旧批仍使用原对象与数据。关闭集合自动保活的对照由调用方另行持有该集合至真实完成。CPU 最后释放不使原生依赖早于最后使用销毁

#### Scenario: Collect only the completed prefix

- **WHEN** 两批共享部分资源，第一批已完成而第二批尚未完成，多次执行回收并在另一线程释放最后的调用方引用
- **THEN** 第一批独占项可安全归还，共用与第二批占用仍有效。全部完成并解除持有后各自有对象按依赖只释放一次，宿主仍拥有原生设备和队列

#### Scenario: Stop and drain with outstanding owners

- **WHEN** 关闭时仍有在途工作、打开的录制或外部资源借用
- **THEN** 停止新工作，区分未提交放弃与已接受退休。未满足安全释放条件时可保留宿主并重试，最终释放发生在原生设备销毁前，渲染完成值不能替代呈现退休

### Requirement: Fail submission and device loss without false progress

失败 SHALL 在原有诊断路径保留首个可定位原因和已知原生结果。调用方在采纳 Execute 返回值之前 SHALL 检查本次错误和持久 Fatal。确认设备丢失时 SHALL 锁存停止并向宿主传播，禁止新工作、失败编号等待、无依据的历史推进和正常复用。失效清理仍须保护可能正在使用的存储。

#### Scenario: Quarantine an unsuccessful submit

- **WHEN** 已预留非零编号但提交明确失败，或在实际提交前准备在途记录失败
- **THEN** 不返回成功票据，不推进事件快照、资源状态、版本或帧历史。未提交的安全部分可回滚，原有批次不受影响，禁止自动重放或等待本次失败编号

#### Scenario: Observe fatal status before accepting a returned number

- **WHEN** 提交时出现设备丢失，或受控调用在返回非零候选的同时已报告 Fatal
- **THEN** 设备和宿主均停止新工作，调用方在交付历史、查询和回收依据前否决候选。无失败编号等待、伪完成或隐式重新创建设备

#### Scenario: Lose completion evidence after an accepted batch

- **WHEN** 已接受提交的完成查询或等待发生原生错误，另有普通未完成与确认设备丢失的对照
- **THEN** 普通未完成保留原票据。观察失败不虚增完成前缀，停止不安全复用并保留清理责任。确认丢失进入失效退出，不把已接受工作当作从未提交

### Requirement: Qualify the execution boundary with traceable evidence

交付 SHALL 可追溯至固定来源、实际输入、配置、设备与驱动、启用能力和原生执行结果。证据 SHALL 区分真机观察、等效复用、受控反例及未覆盖项。验证范围止于这条 RHI 执行链，保留既有 OpenGL 行为和构建前提。

#### Scenario: Verify data and retirement on a real backend

- **WHEN** 在合格设备的 Debug 与 Release 直接及包装路径执行有独立预期的离屏命令与小图
- **THEN** 能核对实际提交和完成值、读回数据、验证层状态、失败时未发出的操作及退休观察。仅有返回码、无报错或已创建管线不足以判定通过。受控缓存维护和失效不能冒充对应硬件实测，结果不授予产品整帧、呈现或跨后端画质验收
