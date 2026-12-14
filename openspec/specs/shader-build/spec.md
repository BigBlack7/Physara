# shader-build Specification

## Purpose

定义从权威接口声明与 Shader 源输入生成 CPU/Shader 合同和 canonical 编译包的可观察行为. 使下游能在不依赖原生图形上下文的条件下识别接口、追溯完整编译输入, 并可靠拒绝不匹配、损坏或陈旧的构建结果.

## Requirements

### Requirement: Generate one authoritative CPU and Shader interface

系统 SHALL 从同一接口声明生成 C++ 数据表示及布局检查、canonical GLSL 数据/阶段 IO 声明、逻辑绑定描述、反射预期与 ABI 身份. 支持的数据类型、布局规则、矩阵方向和数组范围 SHALL 明确, 生成物 SHALL 仅写入 binary tree; 业务消费者 SHALL 无需手写第二份字段布局、stage IO 或资源 binding. 声明名称 SHALL 在发布前拒绝 C++ 保留名及固定 GLSL 词法器的关键字/保留词汇. 插值限定 SHALL 仅用于 VS 输出和 FS 输入, 其它端点的非默认值 SHALL 拒绝.

`generate` 成功时，`Interface.stamp` SHALL 只记录该接口的 `abiHash`。

#### Scenario: Generate a supported interface
- **WHEN** 接口包含受支持的固定宽度标量、向量、列主序矩阵及定长数组, 并指定其 buffer 布局
- **THEN** CPU 与 Shader 产物表达相同字段含义, 且尺寸、对齐、成员 offset、矩阵 stride 和数组 stride 有可执行的核对手段

#### Scenario: Distinguish layout rules
- **WHEN** 同一组字段分别采用 std140 与 std430, 且两者规则产生不同数组 stride 或块对齐
- **THEN** 两份生成结果各自遵守所选规则, 不以宿主类型的自然布局假定二者相同

#### Scenario: Reject an invalid interface
- **WHEN** 输入包含重复身份、未知类型、不支持的布局或维度、零长数组, 或导致尺寸/offset 计算溢出
- **THEN** 生成失败并指出声明位置与原因, 不发布可供消费者当作成功结果的新接口

### Requirement: Preserve logical resource binding identities

生成的资源接口 SHALL 保留逻辑集合、b/t/s/u 类别、slot、资源类型和阶段可见性. Canonical descriptor set/binding SHALL 与公开 RHI 的 Vulkan offset 合同一致, 不同类别的同号 slot SHALL 保持独立; 该结果 SHALL 不预先声明或占用 OpenGL 原生绑定单元.

#### Scenario: Use equal slots in different resource categories
- **WHEN** 同一逻辑集合声明 b0、t0 与 s0
- **THEN** 三者在生成的 RHI 描述中保持各自类别, 在 canonical IR 中具有无冲突且可追溯的 set/binding

#### Scenario: Reject conflicting or unrepresentable bindings
- **WHEN** 声明重复的集合/类别/slot, 超出受支持集合或 slot 范围, 或无法用公开 RHI 描述安全表示
- **THEN** 构建在生成成功结果之前拒绝输入, 不截断数值、不越过固定容量, 也不静默合并资源

### Requirement: Compile against a declared canonical profile
系统 SHALL 使用显式的源语言、入口、阶段、目标环境、IR 版本和编译选项生成并验证 canonical Vulkan SPIR-V. 基础 profile SHALL 限于后续 GL 4.6 lowering 可承接的已声明公共子集; 超出 profile 的阶段、资源或能力 SHALL 明确失败, 不因工具能够编译而自动成为项目支持能力. 源扩展白名单 SHALL 允许 `GL_GOOGLE_include_directive` 与 `GL_EXT_samplerless_texture_functions` 的 enable/require, 以便 texture-only fetch 无需声明虚构的逻辑 Sampler; 其它源扩展 SHALL 拒绝. 新增源写法 SHALL 保留 Vulkan 1.1/SPIR-V 1.3、既有资源类型、包格式和数据/绑定 ABI, 最终 IR SHALL 仍满足既有能力与接口约束.

`ComputeBaselineV1` SHALL 使用固定 `main` 入口的单个 Compute stage、固定工作组尺寸与受支持的存储资源。Compute 包沿用 Vulkan 1.1/SPIR-V 1.3、完整发布和身份检查。现有 `GraphicsBaselineV1` 程序继续按其 Vertex/Fragment profile 构建。

#### Scenario: Compile the baseline graphics program
- **WHEN** 合法的顶点/片元程序使用支持的常量、只读 buffer、独立纹理/采样器及阶段接口
- **THEN** 各阶段输出通过所声明目标环境验证的 SPIR-V, 并记录实际入口、阶段及 profile 身份

#### Scenario: Reject an unsupported capability
- **WHEN** 输入请求基础 profile 之外的 descriptor indexing、subpass input、push constant、与请求 profile 不匹配的阶段或未声明扩展
- **THEN** 编译包构建失败并说明不支持的请求, 不隐式启用、更换目标或改写源文本来伪装兼容

#### Scenario: Compile a texture-only fetch without a logical sampler
- **WHEN** 基线 Shader 显式请求已批准的 samplerless 源扩展, 并在不构造逻辑采样对的情况下执行合法 texture-only fetch
- **THEN** 正式包编译链产生通过验证的 canonical IR, 活动反射保留所需 Texture 而不为该 fetch 制造 Sampler, 原生后端仍按已声明 dummy 组合准备, ABI 不因源写法改变

#### Scenario: Compile and load one compute stage

- **WHEN** 通过包构建入口提交带权威生成接口的 Compute 程序，含普通 UBO、定长结构化存储块和显式格式的 image
- **THEN** 生成的单阶段包经过 canonical 验证并携带入口、profile、工作组信息与 ABI 身份。包读取方可按 Compute profile 完整取得 CS 字节码，按图形 profile 加载时明确拒绝

### Requirement: Resolve and trace complete source dependencies

系统 SHALL 以明确且稳定的规则解析源文件与生成接口的 include, 记录实际使用的传递输入及其内容身份, 并保留诊断所需源映射. 缺失、歧义、越出允许根目录的 include 或被禁止的循环 SHALL 明确失败; 本机绝对工作区路径 SHALL 不成为可重建内容身份的一部分. 构建输入路径中的 Windows reparse point SHALL 首次解析即拒绝. 声明扫描 SHALL 与编译器对 LF、CRLF、CR 和续行使用一致规则, 实际展开 SHALL 按原文件引用位置标记, 不能把同目标的未执行引用当作已展开; 用户源中的 #line 指令 SHALL 拒绝, 原文件位置切换由编译器 include 流程维护.

#### Scenario: Follow a transitive include
- **WHEN** 顶层 Shader 经公共 include 引用生成接口
- **THEN** 构建记录完整依赖链, 并能将该链中错误定位回对应源文件及行号

#### Scenario: Change an included file
- **WHEN** 按支持的构建入口修改实际使用的传递 include 内容并重新构建
- **THEN** 受影响程序被重新评估, 旧内容身份不再被当作新输入的成功编译结果

#### Scenario: Fail include resolution
- **WHEN** include 不存在、解析含糊、越过允许根目录或形成 profile 禁止的循环
- **THEN** 构建报告请求文件、引用位置及解析原因, 不忽略该 include 或退回另一份未声明来源

### Requirement: Verify final IR against the declared interface

系统 SHALL 从最终发布的 SPIR-V 反射资源与数据布局, 核对活动资源的类型、set/binding、可见性以及成员 offset、矩阵/数组 stride 和块范围, 并核对跨阶段的输入输出兼容性. 所有活动业务资源 SHALL 能追溯到权威接口; 生成预期与最终 IR 不匹配 SHALL 阻止发布成功编译包. 不活动的合法声明 SHALL 不被误判为必须占用原生资源.

Compute 的最终反射 SHALL 核对实际工作组尺寸、活动结构化块的访问方向与布局，以及 storage image 的维度、显式格式和访问方向。生成的 CPU 布局、canonical GLSL 声明与逻辑资源身份 SHALL 出自同一接口。反射结果 SHALL 拒绝会扩大声明权限的存储访问。

#### Scenario: Accept a matching program
- **WHEN** 最终 IR 的活动资源与接口匹配, 且片元输入具有兼容的顶点输出
- **THEN** 编译包包含通过核对的最终反射, 并区分声明集合与各阶段实际活动资源

#### Scenario: Detect a stale or changed layout
- **WHEN** 编译结果的成员 offset、数组/矩阵 stride、资源类型或 binding 与本次接口预期不同
- **THEN** 构建失败并指出预期值、实际值及相关声明, 不仅凭生成头能够编译就报告 ABI 通过

#### Scenario: Reject incompatible stage interfaces
- **WHEN** 片元输入缺少对应顶点输出, 或其 location、类型、分量占用或必要插值限定不兼容
- **THEN** 程序构建失败并指出冲突的阶段接口, 不把两个单独可编译的阶段当作合法程序

#### Scenario: Reflect an optimized-away declaration
- **WHEN** 合法接口中的资源未被该程序实际使用而未出现在活动反射中
- **THEN** 反射如实标记活动范围, 且不因此制造资源或错误宣称该声明经过实际使用验证

#### Scenario: Reject mismatching compute storage reflection

- **WHEN** 已声明的 image 格式、数组维度、读写方向或 SSBO 记录布局与最终活动 IR 不符
- **THEN** 编译指出冲突的逻辑绑定和预期 ABI，拒绝发布该次产物

### Requirement: Identify every compilation input

编译包身份 SHALL 覆盖顶层及传递源内容、接口输入、合法变体及其值、入口/阶段、全部有效编译选项、目标 profile、生成规则与编译/验证/反射工具指纹. ABI 身份 SHALL 基于接口语义, 不依赖 C++ padding、地址、时间戳或不稳定的容器迭代顺序.

#### Scenario: Reuse unchanged inputs
- **WHEN** 相同逻辑路径、内容、接口与工具选项在不同绝对工作目录中构建
- **THEN** 编译内容身份与 ABI 身份一致, 且结果不依赖旧 binary tree

#### Scenario: Invalidate a previous identity
- **WHEN** 任一实际 include 内容、接口布局、合法变体值、入口/阶段、有效选项、目标 profile 或工具指纹发生变化
- **THEN** 编译内容身份变化, 旧编译包不能作为此次输入命中的结果

#### Scenario: Preserve semantic ABI identity
- **WHEN** 接口仅发生不改变字段、顺序、布局或绑定含义的格式变化
- **THEN** ABI 身份保持一致, 同时输入内容变化仍可被编译依赖身份追踪

### Requirement: Publish and consume complete compilation packages

编译包 SHALL 包含版本、各阶段 SPIR-V、已核对反射、依赖、源映射、内容和 ABI 身份、工具与 profile 指纹。读取方 SHALL 核对完整性、长度、范围和所需 ABI，返回寿命明确的 CPU 字节码。声明、请求和包元数据的 JSON 解析 SHALL 覆盖全部字节并拒绝原始 NUL。

`build` 成功时，`.stamp` 首行 SHALL 为本包的 `contentHash`。通用程序 SHALL 只有这一行。显式指定产品图形角色时 SHALL 另有一行 `GraphicsCodeHash`，按顶点、片元顺序拼接两个 SPIR-V 模块的 SHA-256 小写十六进制摘要。

驱动 SHALL 在完整包之前写入 depfile 和标记，写失败时保留旧包，辅助文件的可见时间不晚于上一成功包。包缺失、失败或中断时 SHALL 不把部分结果或旧包当作本次成功。最终发布或清理失败后，即使标记被占用无法删除，解除失败条件后的受支持 CMake 构建 SHALL 重跑，使包与标记对应当前输入。包字节相同且核对成功时 MAY 仅刷新求值时间，不替换字节或改变内容身份。

#### Scenario: Distinguish build inputs from the emitted graphics program
- **WHEN** 同一份合法图形程序分别通过通用入口和指定匹配产品角色的入口构建成功
- **THEN** 两份完成标记的首行各自匹配本包的编译内容身份。仅产品角色的标记含第二行，其值可从同包的顶点和片元字节独立重算。选择覆盖表使用登记角色的第二行与实际图形程序配对。

#### Scenario: Read a complete matching package
- **WHEN** CPU 消费者读取完整、受支持版本且 ABI 匹配的包
- **THEN** 它取得与元数据一致的各阶段字节码和反射, 不需要图形 context 或 Engine 专用类型进入公开 RHI

#### Scenario: Reject damaged or incompatible output
- **WHEN** 包被截断、长度溢出、内容摘要错误、版本未知或 ABI 与消费者要求不同
- **THEN** 读取明确失败, 不返回部分可用数据或假成功的默认 Shader

#### Scenario: Fail while replacing a previous package
- **WHEN** 上一次成功包存在, 但新一轮编译、验证或写入失败
- **THEN** 本轮构建失败, 上一次完整包仍保持完整且可识别其旧身份, 修复输入后可以重新构建成功

### Requirement: Build offline with correct incremental dependencies

受支持的 CMake 构建 SHALL 从仓库保留的固定依赖及已声明本机工具构建 Shader 核心/驱动, configure SHALL 不下载或安装依赖. 模块 SHALL 提供接受显式接口、程序请求和源根的生成规则; 调用方声明消费者后, 规则 SHALL 从这些输入生成接口与 Shader 包, 声明真实输入、输出及传递依赖, 并在 Debug/Release、并行构建和从空 binary tree 构建时保持正确顺序. 不变输入 SHALL 不引起无关 Shader 或消费者的持续重建. 正式默认构建 SHALL 不依赖开发测试材料, 删除 build 后 SHALL 能重新配置/构建, 不自动恢复测试目录.

#### Scenario: Build without previous outputs
- **WHEN** 维护者在依赖来源完整、所需工具已安装且网络不可用的支持环境中配置新的 binary tree 并构建已声明的 Shader 消费者
- **THEN** 核心/驱动、接口、生成头消费者和 Shader 包按依赖顺序成功产生, 源码目录不新增生成物, 不依赖旧可执行文件或缓存; 尚无业务消费者时普通工程仍可只构建正式库和驱动

#### Scenario: Perform a no-change build
- **WHEN** 成功构建后未改变任何有效输入而再次构建
- **THEN** 不重新执行 Shader 编译, 不重写不变生成内容或触发无关消费者重编译

#### Scenario: Isolate dependent work
- **WHEN** 某公共 include、接口或编译配置变化并重新构建
- **THEN** 受影响的包及必要消费者更新, 无依赖关系的程序保持有效, Debug/Release 生成物不互相覆盖

#### Scenario: Remove a required generated output
- **WHEN** 一个声明的生成输出被删除后重新构建
- **THEN** 构建恢复缺失输出或明确失败, 不因残留成功标记而跳过必要生成

### Requirement: Report actionable build failures

接口生成、编译、验证、反射、包读取与输出发布失败 SHALL 与成功可区分. 诊断 SHALL 在适用时包含程序/阶段/入口、源路径/行号或 schema 字段路径、依赖链及失败原因; 不支持输入、超预算与不可写输出 SHALL 在 Debug 和 Release 均产生受控失败; 可传播的 CPU 分配异常与第三方异常 SHALL 在公共边界转为有界失败结果. STL 或第三方 noexcept 内触发 terminate 的致命 OOM 不承诺库调用后同进程恢复, 构建驱动 SHALL 输出有界诊断并以非零状态退出, 不降低 Debug 迭代器检查或发布半成品.

#### Scenario: Diagnose an included syntax error
- **WHEN** 实际 include 中有语法错误
- **THEN** 构建以失败状态结束, 诊断定位到原始文件和行号并标识所属程序/阶段, 不只报告生成临时文件

#### Scenario: Diagnose resource or output failure
- **WHEN** 输入超过声明预算、可传播的 CPU 分配失败或目标输出无法写入
- **THEN** 操作明确失败并保留可解释的诊断, 不终止为无上下文的成功进程或发布半初始化结果

#### Scenario: Fail the build process on fatal allocation failure
- **WHEN** STL 或第三方 noexcept 内的分配失败直接进入 terminate, 无法传回库边界
- **THEN** 构建驱动写出无需动态分配的失败诊断并非零退出, 旧完整包保持有效, 不声称该调用可同进程恢复, Debug 迭代器检查仍开启

### Requirement: Deliver a real compile-time conformance consumer

开发验收 SHALL 使用实际消费生成常量、独立纹理/采样器和跨阶段接口的最小顶点/片元程序, 及消费生成 C++ 数据/绑定与编译包的 CPU 检查入口. 这些测试代码、脚本、JSON/GLSL 输入和 CMake 工程 SHALL 仅在 build 下按工作包归类, 不纳入正式源码、目标或默认样例包. 检查 SHALL 以最小充分用例证明正常、布局边界、ABI 不匹配及构建失效场景, 命令/结果/限制 SHALL 留在 change tasks; 测试材料可随 build 删除. 该证据 SHALL 不代替后续 native Pipeline、Draw、GPU 布局读回或整阶段验收.

#### Scenario: Exercise generated interfaces end to end
- **WHEN** 已提供 build 中的本地验证输入, 从空 binary tree 构建并运行配套 CPU 检查
- **THEN** 实际编译的程序消费生成接口, CPU 端布局检查通过, 最终 IR 反射包含测试实际使用的常量与独立纹理/采样器, 且包可被校验读取

#### Scenario: Report the completed work package
- **WHEN** 本能力按项目审查闭环完成并提交验收证据
- **THEN** 完成声明限于 D03-T01 和实际执行的检查, 不把 CPU 编译成功、公开声明存在或旧原生检查当作后续 GL 绘制能力已经通过

### Requirement: Preserve sampled texture dimensionality in graphics packages

权威图形接口 SHALL 表达独立浮点 `texture2D`、`textureCube` 和 `texture2DArray` 的区别。生成声明、ABI、最终 IR 的活动资源反射及包消费 SHALL 保留实质维度并相互核对。cube 基线 SHALL 使用非数组、非多样本、非深度浮点采样图像及独立 Sampler，沿用逻辑 Texture SRV 身份和 Vulkan set/binding 约定。二维数组 SHALL 作为单个普通浮点非多样本 Texture SRV 表达层维度，支持纹理独立 fetch，沿用当前图形 profile 的资源及反射合同。

#### Scenario: Compile and load a canonical cube sampling consumer

- **WHEN** 图形程序以匹配的接口声明采样独立浮点 cube，调用者按生成 ABI 加载包
- **THEN** canonical IR 和包的活动反射保留 cube 维度与原逻辑身份，包可交给受支持的原生消费者准备

#### Scenario: Reject a dimension mismatch at the package boundary

- **WHEN** 接口声明 cube，最终 IR 在同一逻辑位置提供二维图像，或使用基线范围外的 cube 数组
- **THEN** 核对报告维度或 profile 原因，拒绝发布该包

#### Scenario: Preserve the graphics array image shape through package loading

- **WHEN** 片元程序使用一个已声明的普通浮点二维数组按整数层读取 texel，或以非数组图像替代同一声明
- **THEN** 匹配程序经过 canonical 验证和加载后仍保有单 Texture SRV 的二维数组维度及原逻辑身份。维度失配无法成为有效编译包。

#### Scenario: Reject sampled array visibility in a Compute interface

- **WHEN** 权威接口为 `texture2d-array` 声明 Compute 可见性
- **THEN** 接口生成阶段 SHALL 报告资源名与 Compute 阶段并拒绝发布接口。合法 Compute storage 数组继续按 `image2d-array` 的格式及访问合同生成和打包。

### Requirement: Resolve product Shader variants from an explicit catalog

产品 Shader 程序 SHALL 从有版本的有限目录解析 `VariantKey`。目录 SHALL 明确程序用途、阶段与入口、canonical profile、结构性字段、字段取值和实际允许的完整组合。相同语义请求 SHALL 得到相同键，未知程序或字段、重复字段和非法组合 SHALL 在进入编译队列前报告具体原因。存在歧义的程序或组合声明 SHALL 拒绝发布。材质数值、灯光强度与数量、曝光和普通运行时预览参数 SHALL 继续通过已有数据接口传递。

运行时构建 SHALL 使用与离线生成相同的变体值、生成接口、canonical 编译、验证和最终反射合同。现有合法的默认包及独立编译入口 SHALL 可由其原消费者使用。

#### Scenario: Resolve only complete approved combinations

- **WHEN** 同一受支持的 Forward 程序以不同字段顺序请求相同变体，另一个请求选择分别合法却未获准组合的字段值
- **THEN** 等价请求得到同一键。组合非法的请求指出冲突，在 CPU 编译及原生准备前拒绝

#### Scenario: Change numeric scene inputs independently of variants

- **WHEN** 渲染角色和结构字段相同，用户仅改变粗糙度、灯光强度或曝光
- **THEN** 上传和绘制仍消费新数值，变体键与所引用的编译包保持稳定

### Requirement: Reuse CPU Shader packages only for verified build inputs

运行时 CPU 包复用 SHALL 以规范化程序与变体、完整传递源及生成接口身份、schema、入口、编译选项、profile 和工具指纹为依据，并在命中前核实实际输入。相同的完整键 SHALL 复用已验证包，变化的编译输入 SHALL 使相关结果失效。相同 ABI 的不同角色 SHALL 可凭程序和阶段身份区分。包缓存 SHALL 按条目数和逻辑字节约束占用，按明确的淘汰或压力规则处理容量不足。失败、取消与过期构建 SHALL 保持此前完整成功结果及其身份。

#### Scenario: Invalidate a package through a shared transitive include

- **WHEN** 两个已缓存程序中仅一个依赖某个传递 include，而该文件发生内容变化
- **THEN** 依赖它的程序取得新编译身份和可追溯依赖，另一程序仍可按核实的同一完整键命中。在无内容变化的再次请求中可复用前次成功包

#### Scenario: Bound package reuse under pressure

- **WHEN** 兼容包复用已达到条目或逻辑字节上限，新的合法请求超出可用额度
- **THEN** 只有可淘汰的条目可释放额度。无法容纳时报告受影响请求和压力原因，已有可消费包的内容与身份仍可验证

### Requirement: Preserve unsigned 2D texel fetch in graphics fragment packages

图形片元接口 SHALL 能声明独立的单样本、非数组、无符号整数二维采样纹理。生成声明、ABI 身份、最终 IR 活动资源反射及正式包消费 SHALL 区分同 set/slot 的浮点和无符号纹理。按 texel 读取 SHALL 使用既有 Texture SRV 绑定，无符号图像只允许无逻辑 Sampler 的 fetch。构建与读取包时 SHALL 拒绝把该图像与逻辑 Sampler 配对的最终 IR。既有浮点纹理声明及既有包的合法解释 SHALL 保持兼容。

#### Scenario: Load the declared numeric kind and reject a conflicting consumer

- **WHEN** 一个图形片元程序从无符号二维纹理读取标志，并分别使用匹配接口和同 slot 的浮点接口作为加载预期
- **THEN** 匹配包保留无符号数值类别、二维形状及绑定，冲突预期得到明确的接口不匹配；既有浮点包仍按其原接口加载。
