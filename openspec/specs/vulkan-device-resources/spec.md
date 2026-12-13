# vulkan-device-resources Specification

## Purpose

规定 Physara 通过公共 RHI 在 Vulkan 设备上建立资源存储、视图和附件的行为，使调用方能判断可用范围、原生所有权及主机读写条件，并区分分配成功、内容有效和设备执行完成。

## Requirements

### Requirement: Expose only the resource operations of the selected device

Vulkan 资源设备 SHALL 使用同一次成功创建的逻辑设备、所属物理设备、实际启用集合、分发入口及有效诊断目标。直接调用和经公共 Validation 调用 SHALL 保持一致的资源语义，在 Debug 与 Release 均拒绝非法输入、异设备对象及未支持操作。格式查询 SHALL 只反映后端已实现且设备允许的用途，具体创建仍受完整组合约束。

#### Scenario: Refuse an incomplete or inconsistent environment
- **WHEN** 借入的原生环境与设备创建记录不匹配，缺少必需入口或诊断目标
- **THEN** 工厂不交付可用设备，不接管或销毁宿主对象，失败可定位

#### Scenario: Preserve capability and validation boundaries
- **WHEN** 使用直接设备和包装设备请求相同的合法资源、越界描述或尚未提供的命令操作
- **THEN** 合法资源均保留描述语义，非法操作在受影响的原生工作前被拒绝，未支持项没有虚假句柄、提交编号或能力输出，包装不掩盖底层失败

#### Scenario: Reject a foreign resource
- **WHEN** 输入来自另一逻辑设备或另一后端的有效资源，即使两台设备使用相同物理适配器
- **THEN** 映射、查询或附件组合拒绝该对象，不以原生数值或相同描述推定归属，不改变原资源

### Requirement: Bind owned storage to the actual memory requirements

自有 Buffer 和 Texture SHALL 依据各自原生内存需求选择兼容的类型、大小、对齐、绑定位置和分配方式。主机访问 SHALL 使用主机可见内存。可查询的存储需求 SHALL 反映实际对象的字节数和对齐，独立于逻辑容量和当前访问区间。失败 SHALL 不发布半成品，保留首错、操作和已知的原生结果。

#### Scenario: Inspect a bound allocation
- **WHEN** 成功创建有额外对齐或填充的资源
- **THEN** 资源描述仍是请求的逻辑范围，公开内存需求与原生查询一致，所用类型满足该对象允许的类型集合及访问方向，额外空间不可作为业务数据访问

#### Scenario: Roll back a partially acquired allocation
- **WHEN** 原生对象已创建，但没有匹配内存、分配或绑定失败
- **THEN** 返回空结果并能区分失败阶段，只释放本次实际取得的对象和分配各一次，先前资源的所有权不变

### Requirement: Preserve buffer roles and logical ranges

Buffer SHALL 按实际角色支持顶点、索引、间接参数、常量、结构化读取及显式允许的结构化写入，保留可兼容的组合。专用主机读写缓冲与 volatile 常量的使用条件 SHALL 分开。逻辑大小、结构步长、版本数、物理容量与单次可见范围 SHALL 分别受公共约束和相应设备限制，所有范围及对齐运算不得回绕或静默截断。

#### Scenario: Keep compatible roles on one allocation
- **WHEN** 同一合法结构化缓冲显式请求可写及间接参数用途
- **THEN** 存储同时具备两种原生用途，不隐含 typed view 或任意未请求的访问权限

#### Scenario: Separate a range from the whole buffer
- **WHEN** 大缓冲中的子区间满足角色、步长、偏移对齐及单次范围限制，但另一请求越界或偏移未对齐
- **THEN** 合法子区间可用于该角色，后者被拒绝，不能截短、借用物理填充或仅按总容量判定

#### Scenario: Reserve distinct volatile versions
- **WHEN** 请求具有非零版本数的 volatile 常量缓冲
- **THEN** 每版可容纳原逻辑长度，起点满足动态常量与主机维护对齐，版本间不会互相覆盖。零版本、容量溢出或混入普通 CPU 映射用途时不分配，创建成功不表示任何版本已写入或退休

### Requirement: Match images and views to their exact uses

Texture SHALL 保留格式与编码、维度、层或面、mip、样本和用途。单样本基线 SHALL 覆盖二维、二维数组和六面 cube。设备 SHALL 按同一图像的实际创建标志和用途组合检查能力。视图 SHALL 精确解释允许的格式、维度、分量映射、aspect 和子资源，显式非法范围不得被裁短。原生视图只在其所有者有效期间借用。

#### Scenario: Match actual renderer shapes
- **WHEN** 请求带多级 mip 的浮点环境 cube、逐层访问的 D32 阴影数组和二维颜色纹理
- **THEN** 各自在受支持的形状及用途下成功，选定 mip、面或层与其余子资源可区分，普通二维查询不能替代 cube 或数组组合检查

#### Scenario: Reject an incompatible interpretation
- **WHEN** 请求越过末层的显式范围、错误 aspect、缺少用途的视图，或将普通线性 RGBA8 存储解释成 sRGB
- **THEN** 不返回错误视图或修改已有视图。只有明确允许重解释、创建时已具备相应能力且目标用途兼容的格式对才可变更解释

#### Scenario: Respect the operation behind a format query
- **WHEN** 某格式可作颜色附件，但目标存储用途、样本数或组合不受支持
- **THEN** 独立可用的附件能力保留，组合请求被拒绝并报告原因，不切换格式、减少样本或静默去掉用途

### Requirement: Keep samplers independent and framebuffer attachments exact

Sampler SHALL 独立保留过滤、寻址、偏移、边界色和比较语义，只接受设备已启用且可准确表达的组合。Framebuffer SHALL 保留同一设备的实际附件和视图，按选定单层、单 mip 的尺寸、格式、样本、分量、读写角色及附件数量核对整组，向管线提供与纹理身份无关的兼容信息。

#### Scenario: Preserve sampler meaning
- **WHEN** 针对同一候选纹理创建不同过滤和寻址的采样器或比较采样器
- **THEN** 采样状态互不覆盖且不修改纹理，比较采用 LESS，非有限参数、未启用的各向异性或不能表示的边界模式明确失败

#### Scenario: Describe mixed targets and read-only depth
- **WHEN** 同时使用核心 GBuffer 的四个颜色附件与 D32，或单独选用阴影数组的一层作为深度附件
- **THEN** 可核对实际视图、颜色顺序、选定层级尺寸和样本，保留深度只读声明。换用等价附件不会改变格式与样本兼容结果

#### Scenario: Reject an invalid attachment set
- **WHEN** 单项合法但组合后的尺寸、样本、颜色与深度角色、可写子资源重叠或数量违反约束
- **THEN** 不发布部分帧缓冲，不遗留新取得的附件引用或无主视图

### Requirement: Order host access and maintain non-coherent mappings

专用 Read 或 Write Buffer SHALL 在方向匹配、无冲突映射且先前冲突访问已结束时借出逻辑起点，至配对解除映射为止。CPU 写后交给设备前 SHALL 完成必要的刷新。涉及设备写入的读取 SHALL 在建立面向主机的访问依赖并确认相应完成后、交付 CPU 指针前执行必要的失效。coherent 内存只省去显式缓存维护，仍须满足相同的访问顺序和寿命条件。

#### Scenario: Map a known host allocation
- **WHEN** 在真实主机可见存储上按指定方向写入或读取独立预置的已知字节
- **THEN** 首尾字节及逻辑内容符合预期。反向访问、重复映射、普通设备缓冲映射或不配对的解除操作被拒绝，不破坏已有合法映射

#### Scenario: Cover only the required atoms
- **WHEN** 非 coherent 访问区间跨越原子边界或止于分配末端的不完整原子
- **THEN** 维护范围以整份分配为坐标，起点向下、终点向上覆盖所需原子，末端可止于分配边界，全部位于当前映射内且不与独立在用数据冲突。越界、空或回绕区间不发起维护

#### Scenario: Keep ordering on both memory types
- **WHEN** 写映射结束或已满足读取前提的读映射开始
- **THEN** 非 coherent 分支分别在解除映射前 flush、读指针交付前 invalidate，coherent 分支不发这两类调用。存在未完成的冲突访问时两类内存均不交付指针

#### Scenario: Fail a cache operation
- **WHEN** 映射、读前失效或写后刷新出现原生错误
- **THEN** 读失败不交付指针，写失败可由诊断观察且该次数据不可作为成功写入消费，已取得的映射可安全收回，不伪造完成

### Requirement: Separate state declarations from initialized content

资源 SHALL 保留合法初始状态、恢复意图及清除元数据。新存储、已有保留内容和宿主借入的图像 SHALL 能区分。创建、取视图、准备附件与主机映射 SHALL NOT 自行发布设备布局转换、整图内容有效、永久状态或 GPU 完成。

#### Scenario: Prepare an initially empty resource
- **WHEN** 新图像指定初始状态、保持该状态及清除值，随后创建视图和附件
- **THEN** 描述可查，尚无已执行的清除或转换。要求保持未知状态、不可用于该资源的状态或未知状态位均被拒绝

#### Scenario: Retain the meaning of Common
- **WHEN** 新建存储和已有有效内容的纹理都以 Common 作为抽象边界
- **THEN** 仍可辨别各自的初次使用和保留条件，后者不会仅因 Common 被解释为允许丢弃已有内容。未接受的录制不得推进该事实

### Requirement: Retain dependencies without taking over host objects

资源和组合对象 SHALL 按公共引用模型保活设备及其依赖。宿主 SHALL 保持原生环境活到所有借用结束。交换链包装 SHALL 只接受所属宿主给出的同设备、同代图像及其实际描述，保持宿主对取得、呈现、重建与关闭的控制。释放包装不得单独销毁借入图像或其内存。

#### Scenario: Release caller handles in dependency order
- **WHEN** 调用方释放设备和纹理句柄而 Framebuffer 仍引用该纹理
- **THEN** 附件和设备仍有效。最后一个依赖释放后，视图先于父图像销毁，自有资源先于其内存释放，各一次，原生设备仍由宿主管理

#### Scenario: Retire a borrowed window image
- **WHEN** 真实交换链图像已有视图或附件引用，随后取消、重建或关闭
- **THEN** 包装不赋予采样、提交或重复取得的权限。相关引用和呈现责任解除前不得销毁该代，之后先释放视图，再由宿主销毁交换链。旧代或不匹配图像不能用来建立新包装

### Requirement: Report resource evidence at the observed boundary

资源能力 SHALL 可追溯至固定来源、实际构建输入、设备及驱动、内存属性和原生结果。验收 SHALL 区分真实资源与主机访问、受控缓存维护对照、硬件未覆盖项和后续命令链验证。通用 RHI 及现有 OpenGL 产品 SHALL 保留原有构建与启动前提。

#### Scenario: Report a coherent-only device
- **WHEN** 合格候选没有可用于本次资源的非 coherent 主机内存
- **THEN** 记录实际类型及限制，真实分配和主机读写仍有独立证据。对照仅证明范围与调用顺序，不计为该类硬件、GPU 复制读回、像素绘制或产品呈现通过
