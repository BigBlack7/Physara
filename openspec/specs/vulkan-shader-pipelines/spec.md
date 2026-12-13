# vulkan-shader-pipelines Specification

## Purpose

规定 Physara 如何在同一 Vulkan 设备上用现有 Shader 包、逻辑绑定和附件信息准备图形与计算管线。调用方能核对资源解释、真实设备限制、兼容复用和执行前所有权，并能区分准备成功与实际执行完成。

## Requirements

### Requirement: Prepare objects only on the owning Vulkan device

直接设备与公共 Validation 路径 SHALL 在 Debug 和 Release 交付同样的合法准备结果。公共输入错误在可判定的包装边界拒绝，直接调用亦 SHALL 在受影响的原生操作前拒绝。原生对象 SHALL 属于同一次有效的逻辑设备创建，借用查询仅在所有者有效时返回匹配类型。未支持操作 SHALL 保持可辨认的拒绝，不扩大设备启用集合。

#### Scenario: Reject foreign objects and incomplete device entries

- **WHEN** 传入另一个逻辑设备创建的布局、资源、Shader、输入布局或帧缓冲，或装配设备时缺少必要的创建或销毁入口
- **THEN** 对应操作失败并指明原因，不凭相同适配器、相同描述或句柄数值推定归属，不交付半可用对象

#### Scenario: Distinguish preparation from unsupported work

- **WHEN** 同一设备分别请求合格的普通布局、bindless 表、未支持阶段及尚未交付的命令操作
- **THEN** 普通布局具有真实原生身份，其余请求明确失败，不产生虚假能力、命令或完成票据

### Requirement: Preserve logical set positions and register identities

普通布局 SHALL 保留阶段可见性、逻辑 set、寄存器类别、slot 与固定元素数。显式模式按 registerSpace 落位，顺序模式按管线布局位置落位且 registerSpace 为零。每条管线 SHALL 只使用一种模式。基础 t/s/b/u 使用 0/128/256/384 偏移及各 128 个槽。有限描述符数组按元素计数，纹理数组的层数不增加描述符数。不得隐式引入描述符索引或未绑定元素访问。

#### Scenario: Resolve sparse and reordered layouts

- **WHEN** 显式布局按 set 3、0 的次序交付，set 3 中包含同号纹理、采样器和常量
- **THEN** 原生布局覆盖 0 至 3，空位不要求业务资源，集合与调用方索引可相互对应，三种寄存器占不同 binding

#### Scenario: Resolve sequential layouts and reject ambiguous mappings

- **WHEN** 两个顺序布局在不同位置各声明 t0，随后分别尝试混用模式、重复显式 set 或在同一 set 重复 t0
- **THEN** 前者按位置区分，冲突请求在发布前报告相应位置。越界槽位、溢出或不支持的偏移不得通过截断重映射

### Requirement: Write complete immutable descriptor sets

每个普通集合 SHALL 按同设备布局核对所有类型、槽和数组元素，恰好填满每个必需位置。每个新版本 SHALL 独立保存描述、实际视图、有效范围和所需访问布局。采样图像与 Sampler 始终独立，允许跨集合配对。描述符准备 SHALL NOT 自行执行资源转换、初始化内容或覆盖仍被持有的集合。

#### Scenario: Bind a texture with different samplers

- **WHEN** 同一图像由两个独立采样器以不同过滤或寻址模式配对，另有一个只按 texel 读取的无符号二维输入
- **THEN** 原生写入保留同一图像视图和两份独立采样状态，单独读取只占图像描述符。更换其中一个采样器产生独立版本，原集合和纹理仍保持原义

#### Scenario: Match array elements by identity

- **WHEN** 两元素的普通绑定按逆序给出，再以重复、缺项、越界、空资源或错类型替换其中一项
- **THEN** 合法请求写入同一 binding 的准确元素，非法请求不执行该次描述符更新，不以条目总数相等或输入顺序代替身份

#### Scenario: Preserve selected image subresources

- **WHEN** 采样选定 mip 的完整 cube 或非零起始层的 D32 数组，计算存储选择单 mip 的二维层或连续数组层
- **THEN** 描述符可核对实际用途、格式、维度、aspect、分量和范围。显式单层数组保持数组身份。缺面、跨界、缺失用途或非法存储解释均不发布

### Requirement: Separate buffer ranges dynamic versions and push data

缓冲描述符 SHALL 按逻辑容量、角色、记录粒度、实际设备偏移对齐与单次范围上限解释。可用设备 SHALL 据实报告普通常量子范围能力。动态常量 SHALL 指向完整单版逻辑区间并保留版本定位所需信息。直接 RHI 的有限 push 声明 SHALL 独立于描述符计数与动态常量，其范围和阶段须与活动接口兼容。

#### Scenario: Resolve exact logical buffer ranges

- **WHEN** 在非零合法起点分别指定零长度、全一长度及显式剩余长度，随后请求越界、未对齐、截断结构记录或未经授权的写入
- **THEN** 前三者具有相同有效字节区间。普通常量子范围同时满足公共 256 字节和设备约束。错误请求不借用物理填充或被裁短接受

#### Scenario: Prepare volatile offsets in native order

- **WHEN** 多个 volatile 常量以不同于 set 和 binding 排序的顺序交付，且实际版本步长大于逻辑长度
- **THEN** 每项仅暴露单版逻辑长度，动态偏移按原生 set、binding、元素顺序对应资源。局部绑定及无法表示的版本偏移被拒绝，准备未选定、写入或退休任何版本

#### Scenario: Prepare one compatible push range

- **WHEN** 直接提交的合法模块使用一个与普通及动态常量并存的 push 块，或另有重复声明、大小或阶段不匹配
- **THEN** 合法管线保留一份符合公共与设备上限的字节范围和可见阶段，不占描述符。冲突管线失败，产品编译包仍沿用原有 profile

### Requirement: Consume verified canonical stages without changing the package ABI

包消费者 SHALL 依现有完整性、程序、profile 及预期 ABI 取得完整阶段。Vulkan Shader SHALL 从有效 canonical SPIR-V 创建真实模块，自持字节码、入口和阶段。直接字节码输入亦 SHALL 验证结构、目标环境、执行模型、受支持接口及实际启用能力。不得把 GL 组合采样、源码替换、坐标修补或业务类型带入公共接口。

#### Scenario: Prepare graphics and compute from independent packages

- **WHEN** 按各自 ABI 读取 GraphicsBaselineV1 顶点及片元包、ComputeBaselineV1 单阶段包并创建 Shader，随后释放调用方包存储
- **THEN** 仍可取得内容一致的字节码和对应原生模块并准备各自管线。损坏包、错误程序或不匹配 ABI 不产生可用阶段集合

#### Scenario: Reject invalid direct modules

- **WHEN** 字节范围、指令、入口或执行模型不合法，或声明超出当前 profile 或实际启用范围的能力
- **THEN** 在创建无效原生模块前拒绝，诊断区分操作、已知源身份、阶段、入口和原因。物理支持但未启用的能力仍不可用

### Requirement: Match active interfaces and account for device limits

管线 SHALL 按各阶段实际使用的 set、binding、资源种类、元素范围、可见性、块布局及访问方向核对兼容性。跨阶段用户 IO、静态顶点属性和片元输出位置上限 SHALL 按所选入口的声明检查。整份布局的可见占用、全布局限额及实际活动资源约束 SHALL 分别检查。只有集合和管线同时可见才能判定的块范围、图像形状、数值类别、格式与访问权限 SHALL 保留可配对的信息，冲突不得取得兼容结论。

#### Scenario: Reject incompatible stages and bindings

- **WHEN** 可以单独创建的阶段组合后出现缺失槽位、错误可见性、同一块成员偏移或步长冲突、插值或位置类型冲突
- **THEN** 指出相应阶段和接口位置，不发布管线。合法的未使用描述符声明不要求绑定实参，实际布局内的占用仍计入设备限额

#### Scenario: Check a prepared set against the active interface

- **WHEN** 两个集合均满足布局类型，但其中一个为活动位置提供过短的块、错误维度、浮点与无符号互换的视图或不符的存储格式
- **THEN** 准备结果足以区分兼容集合和具体冲突位置。单独创建集合成功不证明与任意管线相容，不必发出 Draw 或 Dispatch 即可核对

#### Scenario: Enforce independent resource limits

- **WHEN** 当前材质和体积折射布局合计需 19 个片元可见采样器，其余条件满足，分别对照 19 和 18 的阶段上限
- **THEN** 前者通过该项，后者给出阶段、类别、需求与上限。活动采样对数量不抵消声明占用，片元活动存储资源与输出另按其合计上限检查

#### Scenario: Count ordinary and dynamic uniforms at the correct scope

- **WHEN** 普通常量刚好用完普通布局额度，另有一个动态常量，动态额度及各阶段合计仍足够
- **THEN** 该组合可通过。动态额度耗尽或阶段合计超限则按对应限制拒绝，同一描述符跨阶段可见不重复耗用全布局额度

### Requirement: Prepare graphics pipelines for compatible render targets

图形准备 SHALL 通过两种公共目标入口建立真实的单样本动态渲染管线。核对实际顶点输入、阶段组合、拓扑、光栅、深度、各附件混合和写掩码、片元输出及目标格式与样本。管线 SHALL 保留适用的动态状态声明，具体视口、裁剪区等命令值不参与固化。真实附件的所有权仍归帧缓冲。

#### Scenario: Match vertex streams to declared inputs

- **WHEN** 属性按声明顺序展开，包含归一化 UI 颜色或独立的逐实例整数流，另一个顶点程序只使用内建输入
- **THEN** 合法输入保留位置、格式解释、流、偏移、步长及频率，内建输入可用空布局。同流步长或频率冲突、属性缺失、数值类别不匹配、越过输入限额均被拒绝。入口声明但未读取的用户输入同样要求位置和数值类别匹配

#### Scenario: Distinguish declared fragment locations from required color targets

- **WHEN** 片元入口只写位置 0，另声明未写入的位置 4，管线提供一个匹配的颜色附件
- **THEN** maxFragmentOutputAttachments 为 4 时，预检和工厂均在原生管线创建前拒绝，指出片元阶段、位置 4 和上限。上限允许位置 4 时，无须为该未写入声明增加附件

#### Scenario: Preserve mixed color and depth outputs

- **WHEN** 分别准备四颜色附件加 D32 的核心 GBuffer、混合 HDR 与不混合整数标记的透明合成、仅深度的阴影管线
- **THEN** 原生目标顺序、输出数值类别、逐附件状态和深度用途对应各自消费者。整数混合、缺失必需输出目标、不可用样本或格式不被静默替换

#### Scenario: Keep slope bias and dynamic state declarations

- **WHEN** 阴影只设斜率偏移且常量项为零，另一个候选改变绕序或使用动态裁剪与视口
- **THEN** 阴影原生偏移确实开启并保留斜率，绕序按公共目标空间解释。动态状态需求可查，尚无命令值或已执行绘制结论

### Requirement: Prepare compute independently of framebuffers

计算管线 SHALL 仅使用一个有效 Compute 阶段和兼容布局，创建真实原生管线。固定本地工作组各轴及总调用数、活动结构化缓冲的读写类别、存储图像的显式格式与维度、访问方向及所需能力 SHALL 按本设备核对，不要求图形输入或帧缓冲。

#### Scenario: Prepare a storage workload

- **WHEN** 合法计算包使用只读结构化输入、可写结构化输出和显式格式的存储图像
- **THEN** 独立计算管线创建成功，读取与写入位置即使同号仍可区分，存储用途可与实际资源逐项核对，不为计算创建图形目标

#### Scenario: Refuse a compute request outside the enabled limits

- **WHEN** 各轴单独合法但本地工作组乘积超限，或存储访问需要未获准的能力或布局权限
- **THEN** 在发布前报告受限维度、总量、能力或位置，不缩小工作组、不改写权限，不影响已有图形或计算管线

### Requirement: Reuse native pipelines only for equivalent preparation inputs

原生复用 SHALL 限于同一逻辑设备和驱动环境，以阶段内容和入口、实际接口、布局与映射、顶点输入、固定状态、动态状态声明及完整目标兼容信息判定。哈希命中仍须满足语义相等。复用 SHALL 有界，不得因复用丢失本次公开描述和依赖身份，不得以失败候选替换有效对象。

#### Scenario: Reuse across equivalent targets

- **WHEN** 通过目标信息与真实帧缓冲分别请求等价管线，颜色顺序与格式、深度格式、样本数和质量相同，仅纹理对象、尺寸或命令值不同
- **THEN** 仍存活的匹配原生管线可复用，无需第二次原生创建。释放帧缓冲不使管线失效

#### Scenario: Miss incompatible keys without displacing live objects

- **WHEN** 阶段内容、布局映射、输入、固定状态、动态声明或目标兼容项改变，或出现不等键的相同摘要
- **THEN** 不返回旧键的结果。新请求按自身条件准备或失败，容量压力和调用方释放不会使其他仍被引用的管线失效

### Requirement: Preserve ownership diagnostics and the acceptance boundary

集合 SHALL 持有布局、描述符存储、所用资源及视图，管线 SHALL 保活设备、模块、输入与布局依赖。自动录制保活策略不改变集合自身所有权。失败 SHALL 保留首个可定位原因和已知原生结果，收回未发布对象。验收 SHALL 能追溯固定来源、实际输入、设备与驱动、原生创建、写入和释放，区分实测、受控对照和未覆盖项。

#### Scenario: Release caller references before prepared objects

- **WHEN** 调用方提前释放设备包装、Shader、布局、资源及原始句柄，仍持有管线或关闭自动录制保活的集合
- **THEN** 已准备对象的依赖保持有效。最后持有解除后，自有原生对象按依赖顺序各释放一次，宿主仍拥有原生设备

#### Scenario: Recover from an ordinary preparation failure and latch device loss

- **WHEN** 原生分配或创建中途失败，或另一次创建报告设备丢失
- **THEN** 均不返回部分对象。普通失败保留旧对象且可重新准备，设备丢失通过 Fatal 锁存并停止新工作，清理不掩盖首错

#### Scenario: Report native preparation without claiming execution

- **WHEN** 使用当前输入在真实设备观察到描述符更新以及图形和计算管线创建与释放
- **THEN** 仅在证据匹配时记录相应准备通过。受控限额或失效对照单列，命令执行、在途更新与退休、像素结果和产品呈现仍独立验收
