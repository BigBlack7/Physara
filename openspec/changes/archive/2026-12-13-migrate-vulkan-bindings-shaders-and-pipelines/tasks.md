# Tasks

[D18-T04](../../../../Docs/Developments/D18-Vulkan.md#d18-t04) · [设计与边界](design.md) · [可观察合同](specs/vulkan-shader-pipelines/spec.md)

按[验证范围](../../../../.agents/skills/physara-verification/SKILL.md)执行。各项在实现时完成相应检查，允许一次真实准备覆盖多项。先核对 T01 的布局限额与 T03 的资源消费者能否复用。仅为现有检查不能辨别的错误补最小对照，所有临时工程、样例、捕获和脚本留在 `build/d18-t04/`。有匹配输入和足够证据即停止，仅在失败、输入变化或具体缺口时扩验。必要设备缺失则相应项保持待验收。只由责任会话在达标后勾选。

## 1. A · 设备分发、来源与依赖

- [x] 1.1 启动实施时更新[当前入口](../../../../Docs/Developments/Developments.md#current-stage)与 T 状态。按[来源清单](../../../../RHI/README.md#vulkan-profile)核对冻结提交、所用绑定、Shader、图形、计算、常量及私有头摘要。登记目标、命名、许可和差异，确保无来源漂移或参考源码参与构建。
- [x] 1.2 扩展现有设备分发与停机检查，随各工厂落地移除相应拒绝实现。用一次缺失必需入口对照验证装配失败且不接管宿主。保留 bindless、未支持阶段和命令拒绝，不生成虚假能力或票据。
- [x] 1.3 在 PhysaraRHIVulkan 私有接入验证与反射依赖，同步[构建说明](../../../../Docs/Build.md#developer-build)。按正式配置构建实际链接消费者，核对通用 PhysaraRHI 可独立使用，未引入 SDK、原版 NVRHI、GL lowering、业务模块或测试目标。

## 2. A · Shader 与输入 ABI

- [x] 2.1 实现自持字节码、原生模块和借用查询。用正式 EditorUi 包及其 ABI 经现有包入口创建两阶段，释放包后对照字节及模块。用不匹配的 ABI 确认失败不交付部分程序。
- [x] 2.2 验证直接输入的长度、指令、入口、执行模型及启用能力，反射实际资源、块形状、阶段 IO 和采样关系。以可解析但阶段错误的模块及损坏输入确认原生创建前拒绝并定位原因。包入口和直接入口对同一有效字节给出相符的阶段信息。
- [x] 2.3 完成 InputLayout 的位置展开、流一致性、格式及设备限制检查，按 bufferFeatures 独立报告 VertexBuffer。用 UI 归一化颜色、几何逐实例整数流和同流频率冲突核对直接及包装结果，保留无属性输入。记录支持的阶段、顶点格式解释与包边界。

## 3. A · 布局映射与设备限额

- [x] 3.1 创建普通描述符布局，核对类别偏移、slot、可见性和元素数。用同号 t/s/b、两元素布局和同类重复位置观察实际 binding、count 与拒绝结果。记录有限描述符数组与图像层的区别。
- [x] 3.2 组装 PipelineLayout，保留显式 set 3、0 的逆序映射与中间空位。修正 Validation 顺序布局冲突判定。对照两个顺序 t0、混用模式和重复显式位置，确认合法路径一致且冲突不进入原生创建。
- [x] 3.3 复用 CheckLayout，分开普通与动态 UBO 的跨集合限额并合计阶段占用。以普通额度刚满加一个动态项及降低阶段或动态额度核对结果。复核真实角色 19/18 个 sampler 边界，保留所需量、设备值、阶段及总量诊断。
- [x] 3.4 处理直接 RHI 的单一 push 范围并与描述符分开计数。用普通、volatile 和 push 并存的布局查验字节范围和阶段，重复或超出公共上限时拒绝。登记与产品包生成范围的差别。

## 4. A · 集合写入和版本保活

- [x] 4.1 实现完整位置核对、独立池和集合分配、稳定的批量写入。以逆序数组元素观察实际目的位置，缺项、错类型、重复或异设备实参不触发该次更新。核对布局、池与集合的原生借用身份。
- [x] 4.2 复用 ViewRange 与 CheckBuffer，开放经证实的 ConstantBufferRanges，补齐 Validation 对结构化显式范围的检查。对照合法非零偏移的两种哨兵与显式尾长，再检查越界、对齐与结构化写授权。确认实际写入的 offset 和 range 未被截短。
- [x] 4.3 记录 volatile 整版范围、步长和动态偏移对应关系。以乱序槽位和有填充的多版本缓冲核对原生顺序、最大可表示偏移及局部绑定拒绝。确认没有声明版本已写入或已完成。
- [x] 4.4 按采样、深度及存储用途建立精确视图，修正包装路径对合法单层解释和越界的判断。观察选定 mip 的 cube、D32 数组和单 mip 存储写入的视图与布局，对照缺面或非法层请求。确认没有状态转换或额外窗口图像权限。
- [x] 4.5 保持图像和采样器独立，用同图不同 sampler 及跨 set 配对观察原生描述符，纯 texel 读取无附加 sampler。更换采样器并释放原始资源句柄，核对新旧集合并存，trackLiveness 关闭也保有集合自身依赖。在来源说明记录版本和 T05 接续责任。

## 5. A · 图形与计算管线

- [x] 5.1 合并实际活动接口，核对布局、可见性、块成员与步长、push、跨阶段 IO 和片元活动存储与输出合计。对照可单独创建但组合冲突的阶段与合法不活动项，确认故障定位和限额边界，不能仅凭模块创建通过。
- [x] 5.2 实现准备结果间的只读兼容检查。将布局相同的有效集合和短缓冲、错误维度或浮点与无符号互换的集合分别与活动需求配对，确认只拒绝冲突位置。保留 T05 所需的访问、配对和状态信息，不发出命令。
- [x] 5.3 贯通两个图形工厂与动态渲染。用正式 ForwardDisplay 的稀疏集合和空顶点输入、EditorUi 的实际顶点及混合配置检查原生 PSO。对照错误顶点类型、异设备帧缓冲和非法样本条件，确认不发布无效对象。
- [x] 5.4 依[真实消费者](../../../../Engine/Renderer/Materials/StaticGpu.cpp)准备 StaticCoreGBuffer、StaticShadowDepth 及一个带 TaaMarker 的体积折射角色。观察颜色顺序、D32、独立混合、写掩码、绕序、仅斜率偏移和动态状态，拒绝错误输出类别或整数混合。将上游斜率差异与实际支持状态记入移植说明。
- [x] 5.5 用正式编译链生成最小 ComputeBaselineV1 包，经 LoadRhiComputeProgram 创建独立计算 PSO。核对同号 t/u、显式格式存储图像与固定工作组。对照各轴合法但总量超限、存储权限或所需能力未启用的拒绝，记录实际设备限制与开发输入身份。

## 6. A · 兼容复用、销毁与本地交接

- [x] 6.1 完成设备内有界原生管线复用，记录键、容量、失效与饱和行为。用不同尺寸或附件的等价目标及两个工厂观察一次原生创建，再以相同 ABI 的不同代码、固定状态或目标变化验证不误用。检查摘要相等时仍比较语义，满额不破坏存活项。
- [x] 6.2 核对自有对象和借用身份的释放顺序。提前释放设备、资源、Shader、输入和布局的调用方引用，观察最后持有解除时池、视图、模块、PSO 与布局各释放一次。检查失效缓存不保活设备，原生宿主仍拥有设备。
- [x] 6.3 沿用首错、回滚与 Fatal 协议。选取真实可达的部分构造失败和设备丢失受控对照，检查旧有效对象、普通失败后重试、失效后停止准备和清理顺序。不可将受控失败写成真实硬件丢失。
- [x] 6.4 汇总同一批 Debug、Release 直接及 Validation 证据。至少在真实合格 Vulkan 设备上核对模块、描述符写入、两类 PSO 及销毁，记录设备与驱动、实际启用项、验证层是否加载及诊断。用受影响的既有 GL 消费者核对共享校验变更，检查产品仍保持原启动前提。执行 `openspec validate migrate-vulkan-bindings-shaders-and-pipelines --strict` 和差异检查。
- [x] 6.5 按[独立审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md)登记候选 commit、暂存及未暂存差异、相关新增文件、构建与包输入、二进制和回执身份、复测入口及限制。按[当前映射](../../../../Docs/Developments/AgentModels.md#review-tier)给出 B 审查档位建议与具体风险，更新 T 与执行入口到待首审，交维护者调度。后续项保持未勾选。

## 7. 独立审查、整改与复核

- [x] 7.1 B 登记实际配置，独立核对候选、消费者、固定来源、ABI、限额、版本寿命及原生证据。按[注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐涉及的完整第一方文件，在问题单记录覆盖、稳定 CR 编号或无发现结论。2026-12-13 [B1 首审](review-signed.md#b1-evidence)未通过，CR-001 至 CR-005 待 A 整改，实际审查配置待维护者确认。
- [x] 7.2 A 保留 B 注释，按原编号整改、自检受影响合同，记录修正、证据与新候选。无需整改则注明依据。更新交接状态，只勾选 A 所属项，交维护者安排复核。2026-12-13 [A2 自检](#a2-evidence)覆盖 CR-001 至 CR-005，B2 已复核通过。新增 CR-006 已完成 [A3 整改与自检](#a3-evidence)，待 B 再次复核。
- [x] 7.3 B 登记复核配置，核对最终输入、逐项回归及注释，独立确认正确性和可读性。未通过沿原编号退回，签收时记录版本、结论、证据与限制。
  - 2026-12-13 [B2 复核](review-signed.md#b2-evidence)已确认 CR-001 至 CR-005 通过。新增 CR-006 涉及 Vulkan 顶点输入及片元输出的入口声明，待 A 整改后继续复核。实际审查配置待维护者确认，尚未签收。
  - 2026-12-13 [B3 复核签收](review-signed.md#b3-evidence)通过。CR-006 的 24 次非法请求均未进入原生管线创建，16 次合法对照均成功，CR-001 至 CR-005 回归通过。代码和注释均通过，实际审查配置待维护者确认。[签收清单](../../../../build/d18-t04/b3/B3.json) SHA-256 为 `d14f213e4c15adb89e1193412f5b66528840061bd5643ddf225d6d58dd69bc51`，用 `python -B build/d18-t04/b3/Verify.py` 核对 A3 加 B3 三份纯注释变化及回执。A 的最终验证、同步和归档另行执行。

## 8. A · 签收后最终验证与同步

- [x] 8.1 比对签收版本与实际源码、构建及包输入，留存问题单原件与可追溯副本。在本文件记录建议档位、实际调度情况、CR 整改与复核、注释覆盖及限制。签收后行为或构建输入有变则交回 B 复核。
- [x] 8.2 对签收版本执行最终 OpenSpec verify 与必要的真实原生验证。按场景记录命令、输入身份、原生结果、匹配复用及未覆盖项，核实描述符、两类管线、兼容性和清理证据。严格校验通过且无未解决的必需项才确认 T04 验收，不代签 T05 及后续工作。
- [x] 8.3 只同步 `vulkan-shader-pipelines`，核对 Purpose、全部需求和场景与验收增量一致，其余主规格不变。执行 `openspec validate --specs --strict` 并复查归档前任务和工件。移动后才可执行的事项遵循[归档清单](../../../../Docs/Iteration/Workflow.md#iteration-close)，实际结果另记归档收尾段。

<a id="a1-evidence"></a>
## A1 · 实施与本地检查

2026-12-13，D18-T04，分支 `v2.0`，基准 `aa15efb9cc9b473ee06e348d37fe8da1220bd81d`。A 已在本工作树实施和自检，待维护者调度独立 B 首审。以下仅为 A1 证据。

### 候选与复测

- [候选清单](../../../../build/d18-t04/handoff.json) SHA-256 为 `06a478318ec6cb12664536bc672c18bd2e6008b8f989274584ee2615b075967f`。用 `python -B build/d18-t04/Candidate.py` 核对基准、实际未提交输入、配套包和二进制、回执及链接映射。清单按字节登记 29 份源码与构建文件、6 份合同与说明、40 份检查输入、92 项产物、11 份回执。动态计划、任务勾选和问题单另按 Git 差异核对。首审修改注释前核对 A1，修改后独立记录差异。临时文件可随 build 删除。
- 在仓库根目录按 [Windows x64 入口](../../../../Docs/Build.md#developer-build)使用 VS 2022。开发消费者配置命令为 `cmake -S build/d18-t04 -B build/d18-t04/out -G "Visual Studio 17 2022" -A x64`。本地 [Run.ps1](../../../../build/d18-t04/Run.ps1) 构建 Native 和 Public，在各配置用 PhysaraShaderBuild 生成、编译 Storage，再经 GLFW 的加载入口运行。只在本地使用 glslangValidator 的 `--target-env vulkan1.1 -V` 生成 direct 目录内的独立输入，输出为同名文件追加 .spv。正式工程没有该工具依赖。
- 复用 T01 限额配方和 T03 设备枚举、分发观察与独立公共头消费者的做法。T04 的源码、模块、实际 Shader 包和可执行文件均重建后实跑，未引用旧运行结果代替新实现。根 CMake 是包指纹输入，两个配置各用自己生成的包。首轮沙箱内 MSBuild 并行节点未启动成功，终止该构建后改在沙箱外构建。临时 Native 为验证两个 Graphics 重载显式调用已弃用的帧缓冲重载，MSVC 在两处给出 C4996，未放宽正式目标警告。
- 已留存的候选只读重放可直接运行 `build/d18-t04/out/Debug/Public.exe`、`build/d18-t04/out/Debug/Native.exe build/d18-t04/out/product/Shaders/Debug`。Release 同步替换两个配置路径。运行位置为仓库根目录，保留 direct 输入，设置 VK_LOADER_DEBUG=layer 和 VK_LAYER_VALIDATE_SYNC=1。复测日志另存，原 A1 回执对应冻结时的文件。

### 实跑与边界

| 检查 | Debug | Release |
|---|---|---|
| 通用头独立消费、Vulkan 准备与退出 | [构建](../../../../build/d18-t04/a1-build-Debug.log) · [计算包](../../../../build/d18-t04/a1-package-Debug.log) · [原生](../../../../build/d18-t04/a1-native-Debug.log) 均通过 | [构建](../../../../build/d18-t04/a1-build-Release.log) · [计算包](../../../../build/d18-t04/a1-package-Release.log) · [原生](../../../../build/d18-t04/a1-native-Release.log) 均通过 |
| 正式 Physara、PhysaraRHIVulkan 与 GL 隐藏窗口 | [构建](../../../../build/d18-t04/product-final-Debug.log) · [退出 0](../../../../build/d18-t04/gl-final-Debug.log) | [构建](../../../../build/d18-t04/product-final-Release.log) · [退出 0](../../../../build/d18-t04/gl-final-Release.log) |

- Intel RaptorLake-S Mobile Graphics Controller 101.6129 和 NVIDIA GeForce RTX 4080 Laptop GPU 621.01 均使用族 0。枚举返回 6 项，同一 UUID 去重，三个 Microsoft Direct3D12 转译候选未达到 Vulkan 1.3。两台设备均通过直接设备和 Validation 包装路径。每个配置两台合计观察 42 次图形、8 次计算原生创建及 54 次描述符更新。Debug 日志确认实际插入 VK_LAYER_KHRONOS_validation，Release 运行未显式请求该层。回执无 VUID、验证层错误或警告及同步危险。日志中的预期拒绝来自专门的非法输入或受控失败。
- [来源核对](../../../../build/d18-t04/source.log)覆盖冻结快照 7 个文件及移植许可。实际链接映射核对 Vulkan、共用反射和 Validation。按配置运行 `cmake --build build --config Debug --parallel 8 --target Physara PhysaraRHIVulkan` 及 Release 对应命令，`build/bin/Debug/Physara.exe --hidden --poll-limit=3` 及 Release 均正常退出。仅证明原产品入口与 GL 隐藏窗口回归。
- [设计](design.md)已记录两个实现细节。现有默认光栅状态关闭深度裁剪，故本轮原生消费者显式申请 depthClamp，基础请求默认不变。GBuffer 存储顺序 G0–G3 曾被本地样例误作输出顺序，位置 1 正确报告数值类别失配。按实际 G0、G3、G2、G1 绑定后成功，保留错误顺序对照。

| 增量需求顺序 | 独立观察及反例 |
|---|---|
| 1、5 设备与模块 | 无效装配、缺少销毁入口、异设备输入、bindless、未支持阶段和命令均拒绝。EditorUi 文件包、直接字节与独立存储内容一致。错误 ABI、错阶段、损坏指令未发起模块创建 |
| 2、3、4 集合与范围 | t/s/b 同号及逆序数组按原生目的位置写入。显式 3、0 与顺序集合可区分，混合和重复位置拒绝。两采样器跨集合配对、独立 texel 读取、新旧版本与关闭自动保活均核对。观察非零缓冲起点、两种尾长、越界和步长、动态顺序与单版范围、独立 push、cube、深度数组、单 mip 单层与连续层存储 |
| 6 接口及限额 | 用错位块、阶段 IO、不可见槽、短结构缓冲、错误存储格式和无符号读取对照。19/18 sampler、普通和动态 UBO 合计与分类额度通过受控限额对照。工作组 2048 对实际 1024 上限被拒绝 |
| 7、8 两类管线 | 真实 EditorUi、ForwardDisplay、StaticCoreGBuffer、StaticShadowDepth、StaticForwardVolumeIblShadowsTaaMarker 和开发 Storage。观察动态视口及裁剪、混合常量、独立写掩码、绕序、仅斜率偏移、深度与整数输出。计算用同号 t/u 和两个显式存储图像，无图形目标 |
| 9、10 复用与寿命 | 两种目标入口和两种尺寸保持原生身份。不同字节与绕序未误命中。受控同摘要不同语义和弱索引饱和未破坏存活对象。模拟池分配失败及设备丢失，普通失败可重试，Fatal 后停止创建。提前释放调用方引用后在工作线程终释，模块、集合布局、池、专属视图、管线布局与管线计数均归零 |

设备丢失、入口缺失、压低限额、布局不支持、池分配失败及索引压力为受控对照。未实测真实设备丢失或耗尽。描述符写入只核对创建参数与驱动调用。T05 继续验证命令实际消费、在途更新、资源状态与完成退休。T06 接入产品，T07、T08 负责跨后端图像与成本交付。无 GPU 像素或性能结论。

`openspec validate migrate-vulkan-bindings-shaders-and-pipelines --strict`、全量严格校验（55 份主规格和 1 个 change）及 `git diff --check` 通过。A 建议 B 首审 X 档，当前映射为 GPT-6.3 Astra / max。实际配置与审查结论待独立 B 记录。

<a id="a2-evidence"></a>
## A2 · B1 退回后的整改与自检

2026-12-13。基准仍为 `v2.0` 的 `aa15efb9cc9b473ee06e348d37fe8da1220bd81d`，未暂存。B1 首审未通过，4 项 P1、1 项 P2。A 按 [CR-001 至 CR-005](review-signed.md#b1-evidence) 完成以下修正。B 的独立复核及签收仍待维护者调度，实际 B 配置待确认。

### 候选身份

实施前运行 `python -B build/d18-t04/b1/L0.py`，核对 A1 原件与产物、[B1 清单](../../../../build/d18-t04/b1/B1.json) 的 28 份注释输入和 19 项证据，摘要与问题单一致。保留 B 注释，按变化更新受影响说明。A2 在独立目录编译，保留 A1 与 B1 的原始探针、程序及日志。

[A2 清单](../../../../build/d18-t04/a2/handoff.json) SHA-256 为 `429c01a29453ac9bc8025a52e0387931c2245a7c904483bf06be61eaca4883da`。复核前在仓库根目录运行 `python -B build/d18-t04/a2/Candidate.py`，只读核对 30 份源码、构建与 RHI 来源记录，5 份相关合同和说明、60 份检查输入、70 项产物、18 份回执。相对 B1 的变化列在 changedFromB1，含 13 份 C++ 文件与 RHI/README.md。六个配套包在相应配置下与 A1 的字节摘要一致，实际链接重新核对。可变的计划状态、当前问题单和本文件另查工作树。

### 逐项结果

| CR | 修正和独立预期 | A2 观察 |
|---|---|---|
| 001 | 在 Vulkan Raster 转换公共正面方向，保留调用方镜像位与负高度视口。同步修正 A2 的枚举预期 | 原生遮挡查询在 `(0,32,32,-32)` 下按 Back/false、Back/true、None 依次得到正序 1/0/1，反序 0/1/1。两种绕序取得不同原生 PSO |
| 002 | 按实际图像用途选择只读布局，不改变创建权限 | 第 1 层的单层 D32 数组视图保留深度 aspect。usage=7 使用普通 Shader 只读布局，usage=39 使用深度附件只读布局。原生视图、写入参数及集合记录相符，准备阶段不转换图像 |
| 003 | SPIR-V 1.3 的全部 Workgroup 变量按 std430 计字节，独立于本地调用数，在查缓存及创建管线前核对 | 32 字节共享数组成功。131072 字节原反例和 49168 字节双数组反例均拒绝，后者含 vec3 的 16 字节步长。两卡限额为 32768 和 49152 字节，超限进入原生计算创建次数均为 0。保留 Storage 正例与 2048/1024 调用数反例 |
| 004 | 按入口声明核对 Vulkan 的 VS 输出和 FS 输入，描述符仍按静态使用筛选，GL 继续使用活动 IO | 未读取的片元输入缺失位置 3 时，预检与工厂都说明阶段与位置，原生尝试为 0。匹配的前级输出和未使用的描述符、无用户输入的全屏程序均通过。GL 活动 IO 与同图双 sampler 程序实际链接成功 |
| 005 | 先判布局位置、唯一 push 与有效槽，诊断分开声明冲突和真实限额。预检与工厂共用原生首错解释 | 直接和包装入口逐例检查第一条消息及原生计数。覆盖采样器阶段可见性、push 实际大小不符、重复 push、混合模式、重复 set、push 超限及重复 t0。重复 push 保留两个布局下标和槽，真实超限报告 132/128 |

### 实跑与复测

| A2 检查 | Debug | Release |
|---|---|---|
| 真实配置的公共头、Vulkan、共用反射、GL 及 Platform 消费者 | [构建](../../../../build/d18-t04/a2/candidate-build-Debug.log) · [公共头](../../../../build/d18-t04/a2/candidate-Public-Debug.log) · [宿主编译](../../../../build/d18-t04/a2/consumer-Debug.log) | [构建](../../../../build/d18-t04/a2/candidate-build-Release.log) · [公共头](../../../../build/d18-t04/a2/candidate-Public-Release.log) · [宿主编译](../../../../build/d18-t04/a2/consumer-Release.log) |
| [B1 反例及新增正反对照](../../../../build/d18-t04/a2/Probe.cpp) | [Probe 通过](../../../../build/d18-t04/a2/candidate-Probe-Debug.log) | [Probe 通过](../../../../build/d18-t04/a2/candidate-Probe-Release.log) |
| [原准备回归及七组诊断](../../../../build/d18-t04/a2/Native.cpp) | [Native 通过](../../../../build/d18-t04/a2/candidate-Native-Debug.log) | [Native 通过](../../../../build/d18-t04/a2/candidate-Native-Release.log) |
| [GL 活动接口与采样对](../../../../build/d18-t04/a2/Gl.cpp) | [GL 通过](../../../../build/d18-t04/a2/candidate-Gl-Debug.log) | [GL 通过](../../../../build/d18-t04/a2/candidate-Gl-Release.log) |

- 两配置共 8 次程序运行，退出码均为 0。Vulkan 使用 Intel 101.6129 和 NVIDIA 621.01，按 UUID 去重，每卡均走直接设备与 Validation。Debug 确认插入 Khronos 验证层。未见 VUID、验证层警告或错误、同步危险。Native 每配置累计 42 次图形、8 次计算创建及 54 次描述符更新，异线程终释后跟踪计数归零。临时检查中两处主动调用旧帧缓冲重载产生 C4996，正式目标无此警告。
- 独立工程配置为 `cmake -S build/d18-t04/a2 -B build/d18-t04/a2/out -G "Visual Studio 17 2022" -A x64`。各配置先构建 Packages，再由 [Checks.ps1](../../../../build/d18-t04/a2/Checks.ps1) 生成 Storage、构建并运行四个消费者。新增 direct 对照用 `glslangValidator --target-env vulkan1.1 -V` 编译 cw.vert、match.vert、small.comp、padding.comp，输出同路径追加 .spv，经 spirv-val 同目标检查。B1 原反例与 A1 direct 文件直接按哈希复用。宿主使用该构建树的 `product/Platform/PhysaraPlatform.vcxproj`，由 MSBuild 分别指定 x64 与配置构建。
- 只读复测先核对清单，再运行 `build/d18-t04/a2/out/Debug/Probe.exe test`、`build/d18-t04/a2/out/Debug/Native.exe build/d18-t04/a2/out/product/Shaders/Debug`、同目录的 Gl.exe 与 Public.exe。Release 同步替换路径中的配置。工作目录为仓库根目录，使用 VK_LOADER_DEBUG=layer 和 VK_LAYER_VALIDATE_SYNC=1，另存日志。重建时另选运行标识，避免覆盖 candidate 回执。
- 共享内存预算是允许变量重排时的保守上界，混合对齐在限额附近可能提前拒绝。超限、不可解释形状与实际驱动分配分别看待。GL 4.6 实机复测限 Intel 的隐藏 context 和实际程序链接，本轮未重跑完整编辑器。原生绘制仅用于验证固定光栅状态，T05 正式命令及在途退休、T06 整帧和后续交付仍未验收。未同步主规格或归档。

<a id="a3-evidence"></a>
## A3 · CR-006 入口声明与活动输出

2026-12-13，B2 已通过 CR-001 至 CR-005，新增 CR-006 [P1]。A 已整改并自检，待维护者安排 B 复核。仍建议 X 档，重点核对共享反射两端的声明范围、附件需求及原生创建前拒绝。实际配置待维护者确认。B 的注释结论、7.3 和最终验收继续保留给对应环节。

### 变更与候选

- 动手前运行 `python -B build/d18-t04/b2/Verify.py`，核对 [A2 清单](../../../../build/d18-t04/a2/handoff.json)、[B2 清单](../../../../build/d18-t04/b2/B2.json) 中七份纯注释变化及 29 项证据。保留 [B2 交接原件](../../../../build/d18-t04/a3/B2-ledger.md) 和两个旧构建目录。
- Vulkan 顶点属性按选定入口的用户输入声明逐项匹配。缺失位置与数值类别不符分别报告。片元声明的最高位置单独保存，预检和工厂共用阶段检查。只按活动输出匹配附件及计算活动输出预算。内建量、未用描述符与 GL 活动接口的处理保持不变。同步澄清[增量规格](specs/vulkan-shader-pipelines/spec.md)、[设计](design.md)与[移植说明](../../../../RHI/README.md#vulkan-pipelines)。
- [A3 清单](../../../../build/d18-t04/a3/handoff.json) SHA-256 为 `b2f72434918bf115386aea97ef9802c3af18d811a8f3c81f5d85e94f417ff10d`。从仓库根目录运行 `python -B build/d18-t04/a3/Candidate.py`，核对 30 份源码、构建与来源记录，5 份引用、62 项输入、48 项产物、15 份回执。changedFromB2 列出相对 B2 的 8 份变化，行为改动集中在 Reflection.hpp/.cpp、Vulkan/Graphics.cpp、Shader.cpp。其余为配套注释和说明。计划、问题单和本文件另查实时差异。

### 实测与复核入口

| A3 检查 | Debug | Release |
|---|---|---|
| [独立工程](../../../../build/d18-t04/a3/CMakeLists.txt)与公共头 | [构建](../../../../build/d18-t04/a3/trial-build-Debug.log) · [Public](../../../../build/d18-t04/a3/trial-Public-Debug.log) | [构建](../../../../build/d18-t04/a3/trial-build-Release.log) · [Public](../../../../build/d18-t04/a3/trial-Public-Release.log) |
| [B2 反例与合法对照](../../../../build/d18-t04/a3/Edges.cpp) | [Edges](../../../../build/d18-t04/a3/trial-Edges-Debug.log) | [Edges](../../../../build/d18-t04/a3/trial-Edges-Release.log) |
| 原五项、实际包及寿命 | [Probe](../../../../build/d18-t04/a3/trial-Probe-Debug.log) · [Native](../../../../build/d18-t04/a3/trial-Native-Debug.log) | [Probe](../../../../build/d18-t04/a3/trial-Probe-Release.log) · [Native](../../../../build/d18-t04/a3/trial-Native-Release.log) |
| [GL 活动 IO 与实际链接](../../../../build/d18-t04/a3/Gl.cpp) | [Gl](../../../../build/d18-t04/a3/trial-Gl-Debug.log) | [Gl](../../../../build/d18-t04/a3/trial-Gl-Release.log) |

- 两配置均在 Intel 101.6129 与 NVIDIA 621.01 上走直接设备和 Validation。Edges 使用 B2 原始 SPIR-V，按分发入口计数。每个配置、设备与入口组合均得到下表结果。24 次非法请求全部在分发前拒绝，16 次合法对照全部交驱动创建成功。两卡实际片元上限均为 8，4 仅为能力副本的受控输入。

| 入口与输入 | 必须观察到的结果 | 每次原生创建尝试 |
|---|---|---|
| VS 声明未读取的 vec2，位置 0，空布局 | 缺失顶点属性，定位位置 0 | 0 |
| 同一 VS，RG32_UINT | 顶点属性数值类别不符，定位位置 0 | 0 |
| 同一 VS，RG32_FLOAT | 实际传入一个 R32G32_SFLOAT 属性 | 1 |
| FS 只写位置 0，另声明位置 4，上限调为 4 | 预检与工厂均报告片元位置 4 和 maxFragmentOutputAttachments=4 | 0 |
| 同一 FS，真实上限 8 | 活动输出只有位置 0，单附件预检和创建均成功 | 1 |

- 10 次程序运行均退出 0。Debug 实际插入 Khronos 验证层，未见 VUID、验证警告、验证错误或同步危险。保留内建输入全屏程序、未用描述符、跨阶段缺位及共享存储等值上限对照。每配置 Native 记录 42 次图形、8 次计算创建和 54 次描述符更新，跟踪对象终释归零。临时 Native 两处调用旧重载仍有预期 C4996。GL 4.6 在 Intel 隐藏上下文中两种入口均观察到零个活动顶点输入、一个活动片元输出，并链接成功。
- 配置命令为 `cmake -S build/d18-t04/a3 -B build/d18-t04/a3/out -G "Visual Studio 17 2022" -A x64`。两配置先构建 SPIRV-Tools-static、spirv-cross-glsl、PhysaraShader、glfw、glad，再执行 [Checks.ps1](../../../../build/d18-t04/a3/Checks.ps1) 的 `-Run trial`，构建 Checks 并运行五个程序。仅复用经哈希核对的 A2 各配置六个包、生成头及既有检查输入。A3 独立编译 RHI、共享反射和两个后端，核对链接映射及回执。
- 只读复测时在仓库根目录设置 VK_LOADER_DEBUG=layer 和 VK_LAYER_VALIDATE_SYNC=1。运行 `build/d18-t04/a3/out/Debug/Edges.exe test`，同目录运行 `Probe.exe test`、`Native.exe build/d18-t04/a2/out/product/Shaders/Debug`、Gl.exe 和 Public.exe。Release 替换所有配置名。另存复测日志，保留原始回执。未重跑完整编辑器。设备丢失和限额压低仍属受控对照，正式命令与在途退休、整帧和交付仍留后续工作包。

<a id="signed-intake"></a>
## B3 签收与 A 接收

2026-12-13，B3 已签收 D18-T04 的实现和注释。交接建议为 [X 档](../../../../Docs/Developments/AgentModels.md#review-tier)，当时映射为 GPT-6.3 Astra / `max`。B1、B2、B3 的实际档位、模型和推理级别均待维护者确认。审查范围和限制按[签收记录](review-signed.md#b3-evidence)保留。

- B1 审查与补注覆盖 CMake、共享反射、GL、Validation 和 Vulkan。B2 复核通过 CR-001 至 CR-005，分别涉及目标空间绕序、深度视图布局、工作组存储、跨阶段接口及首错诊断。B3 通过 CR-006 的顶点输入与片元输出声明检查，复核相关注释和前五项回归。六项 A 整改、六项 B 复核均已勾选。
- A 在 `v2.0`、`aa15efb9cc9b473ee06e348d37fe8da1220bd81d` 上执行 `python -B build/d18-t04/b3/Verify.py`，确认 [B3 清单](../../../../build/d18-t04/b3/B3.json)及 11 项证据匹配。A3 的 30 份源码与构建记录、5 项引用、62 项输入、48 项产物及 15 份回执已核对。B3 对 Reflection.hpp/.cpp 和 Graphics.cpp 的补注没有改变代码、指令或宏续行。两个配置各有五份有效运行回执。B3 首次传参失败的运行未计入。
- [接收清单](../../../../build/d18-t04/final-verify/signed-intake.json)记录签收时的 22 个未暂存输入、17 个未跟踪输入、零暂存和同步前 55 份主规格摘要。[原件目录](../../../../build/d18-t04/final-verify/signed/)保留当时的工件、计划、问题单及 A3 与 B3 清单。问题单 SHA-256 为 `ca9f816ace9451e818272774007ad47e526c65f629833f17bd2e828d123439ba`，原任务单为 `6a0003011162c5af6a053ae0c2192db6316de969b5cdf87a1733513fc3a48170`。[阅读副本](review-signed.md)仅调整相对链接。签收脚本按移动前路径核对，归档后按原件与归档对账复查。

<a id="final-verify"></a>
## A 最终验证

2026-12-13，完成 D18-T04 的实现、独立审查和原生验收。按 spec-driven 的四项工件核对完整性、正确性与设计一致性。接收时 28/31，余下为 8.1 至 8.3。签收原件和本次验证已完成，8.3 单列核对主规格及归档输入。

| 增量需求及场景数 | 实现位置与判据 |
|---|---|
| 设备边界 · 2 | [Device.cpp](../../../../RHI/Vulkan/Device.cpp) 35–161、[Unsupported.cpp](../../../../RHI/Vulkan/Unsupported.cpp) 和 [Validation](../../../../RHI/Validation/ValidationDevice.cpp)。同适配器两台逻辑设备不得互用对象。核对装配缺项、空回调、异设备实参、bindless、扩展阶段及命令拒绝 |
| 逻辑集合 · 2 | [Bindings.hpp](../../../../RHI/Vulkan/Bindings.hpp) 35 起、[Capabilities.cpp](../../../../RHI/Vulkan/Capabilities.cpp) 336–文件末尾、[Pipeline.cpp](../../../../RHI/Vulkan/Pipeline.cpp) 136–189。显式 3、0 与顺序双 t0 正确映射，同号 t/s/b 分离，重复槽位、显式 set 冲突及混合模式均拒绝 |
| 不可变写入 · 3 | [Bindings.cpp](../../../../RHI/Vulkan/Bindings.cpp) 110–文件末尾和 ValidationDevice.cpp 2623–3121。对照同图双采样器、纯 texel、逆序数组、元素异常、cube mip、单层深度数组和单 mip 存储。新旧集合独立，D32 描述布局随实际附件用途区分 |
| 缓冲及 push · 3 | [Buffer.cpp](../../../../RHI/Vulkan/Buffer.cpp) 68 起、Capabilities.cpp 225–264 与 Bindings.cpp 166–294。对照非零起点和两种尾长、实际范围及步长、volatile 整版与偏移排序、普通和动态 UBO 并存及唯一 push 范围 |
| 包与模块 · 2 | [RhiProgram.cpp](../../../../Engine/Shader/RhiProgram.cpp) 65 起、[Shader.cpp](../../../../RHI/Vulkan/Shader.cpp) 40–139 与 [Reflection.cpp](../../../../RHI/Spirv/Reflection.cpp)。检查图形与计算 ABI、释放调用方存储后的模块身份，错误 ABI、阶段和指令在原生创建前拒绝 |
| 接口及限额 · 4 | Pipeline.cpp 70–312、Capabilities.cpp 336 起。对照 IO 错位、块布局、可见性、短区间、无符号纹理和错误存储格式。活动实参、阶段与布局独立计数，19/18 个 sampler 及普通和动态 UBO 使用受控上限 |
| 图形准备 · 4 | [Graphics.cpp](../../../../RHI/Vulkan/Graphics.cpp) 86–文件末尾、[Framebuffer.cpp](../../../../RHI/Vulkan/Framebuffer.cpp) 149–158、Shader.cpp 70–84。核对声明与静态使用、UI 归一化、逐实例整数流、空布局、混合与深度、G0/G3/G2/G1、仅斜率偏移、绕序及动态状态。位置 4 越界时预检和工厂均拒绝 |
| 独立计算 · 2 | [Compute.cpp](../../../../RHI/Vulkan/Compute.cpp) 41–文件末尾。实测 Storage、同号 t/u、显式存储格式及权限。2048 超过 1024 调用上限。共享字节另计，32768 字节合法，49168 与 131072 字节在两设备均未进入原生创建 |
| 管线复用 · 2 | Pipeline.cpp 314–文件末尾。核对两种目标入口、尺寸变化复用、模块或状态差异分离、受控同摘要异键与 256 项弱索引饱和。仍存活的对象不因候选失败而失效 |
| 所有权、诊断及边界 · 3 | [Preparation.hpp](../../../../RHI/Vulkan/Preparation.hpp) 46 起、Bindings.cpp 52–136、Pipeline.cpp 361 起。核对异线程最后释放、部分构造回收、普通失败重试、Fatal 停止与七组首错。按实际创建、写入和销毁计数，不推断 GPU 已消费 |

### 本轮实跑及复用

- 执行 `python -B build/d18-t04/CheckSource.py`，核对[七项上游摘要与许可](../../../../build/d18-t04/final-verify/sources.log)。复查[架构 1.3](../../../../Docs/Architecture.md#shader-build)、[7.2](../../../../Docs/Architecture.md#rhi-objects)和[7.8](../../../../Docs/Architecture.md#vulkan)。公共层保持独立 Texture/Sampler、逻辑槽和资源引用。两后端使用共享数值反射，GL 组合单元和 Vulkan 原生布局各归后端。准备阶段未引入命令录制或虚假完成语义。
- 完整产品此前仅有 A1 启动记录。先按 A1 清单保存 [9 项旧 Release 产物](../../../../build/d18-t04/final-verify/a1/)，再执行 `cmake --build build --config Release --parallel 8 --target Physara PhysaraRHIVulkan`。签收版[正式构建](../../../../build/d18-t04/final-verify/product-build.log)通过，`build/bin/Release/Physara.exe --hidden --poll-limit=3` [退出 0](../../../../build/d18-t04/final-verify/product-hidden.log)，仅覆盖原 GL 启动与退出。
- 从根目录执行 `cmake -S build/d18-t04/final-verify -B build/d18-t04/final-verify/out -G "Visual Studio 17 2022" -A x64`，再执行 `cmake --build build/d18-t04/final-verify/out --config Release --parallel 8 --target Native Edges`。用[原消费者和正式库](../../../../build/d18-t04/final-verify/CMakeLists.txt)重链，检查新对象、库、链接映射与实际程序。仅[临时消费者构建](../../../../build/d18-t04/final-verify/check-build.log)出现 C4996 旧重载和 C4389 无符号位置与常量比较警告，未修改已签收输入。
- `build/d18-t04/final-verify/out/Release/Native.exe build/d18-t04/a2/out/product/Shaders/Release` [A2 包实跑](../../../../build/d18-t04/final-verify/Native-Release.log)通过。整包核对发现根工程与 A2 的编译器输入摘要不同。按包结构分别验证整包摘要，六个包的元数据差异仅为 compilerFingerprint 和 contentHash。ABI、模块载荷及八份生成头逐字节相同。五个正式图形包来自 build/Shaders/Release，开发用 Storage 由正式 PhysaraShaderBuild 按 [A2 配方](../../../../build/d18-t04/a2/Checks.ps1)在临时目录[单独生成](../../../../build/d18-t04/final-verify/storage.log)。将参数换为 `build/d18-t04/final-verify/packages` 后[再次实跑](../../../../build/d18-t04/final-verify/Native-product.log)通过。
- 两次 Native 均在 Intel 101.6129、NVIDIA 621.01 上覆盖直接和 Validation 两入口。单次两卡合计 42 次图形、8 次计算原生创建、54 次描述符更新，工作线程终释后跟踪对象归零。按原消费者显式请求 depthClamp。`build/d18-t04/final-verify/out/Release/Edges.exe test` [确认](../../../../build/d18-t04/final-verify/Edges-Release.log) 12 次非法请求均未触发原生管线创建，8 次合法对照全部成功。运行时设置 VK_LOADER_DEBUG=layer、VK_LAYER_VALIDATE_SYNC=1。Release 未显式请求验证层。归档前运行 [Final.py](../../../../build/d18-t04/final-verify/Final.py) 核对 56 项文件及包对应关系，[原生回执索引](../../../../build/d18-t04/final-verify/native.json) SHA-256 为 `36a07ff51aed8ecd1aedd0741c39db8e7bbf28b385ad1976c3c445e797a46126`。
- 匹配复用 [B3 两配置实跑](review-signed.md#b3-evidence)及 [A3 对照](#a3-evidence)。Debug 的 Vulkan 回执确认加载 Khronos 验证层，未见 VUID、验证错误、警告或同步危险。复用 Intel GL 4.6 实际链接、公共头、Probe 的绕序遮挡、D32、共享存储及跨阶段反例。没有重跑完整 Debug 产品。上限副本、设备丢失、池失败、分发缺失和摘要碰撞属于受控对照。未验证真实设备耗尽或丢失。原生离屏绘制只验证剔面，T05 仍负责命令、在途更新与完成退休，T06 负责整帧。

<a id="spec-sync"></a>
## 主规格同步

仅新增 [vulkan-shader-pipelines](../../../specs/vulkan-shader-pipelines/spec.md)。[同步对账](../../../../build/d18-t04/final-verify/sync.json)确认 Purpose 和全部 10 条需求、27 个场景与签收增量一致，其余 55 份主规格的路径与 SHA-256 均未改变。主规格 SHA-256 为 `41893bb5193ceb2b11b22030759a62e11f11587de8c20a1cda8313bf73c3ae15`。[主规格严格校验](../../../../build/d18-t04/final-verify/specs-validate.json) 56/56 通过。归档时跳过重复同步。

<a id="archive-close"></a>
## 归档收尾

2026-12-13，D18-T04 已验收归档。工件 4/4、任务 31/31、需求 10/10、场景 27/27。完整性、正确性和设计一致性通过，未发现待解决的产品问题。临时检查的编译警告和验证范围见[最终验证](#final-verify)。

[归档前严格校验](../../../../build/d18-t04/final-verify/pre-archive-validate.json) 57/57 通过。主规格已在 8.3 单独同步。随后使用 OpenSpec 1.13.2 执行 `openspec archive migrate-vulkan-bindings-shaders-and-pipelines --skip-specs --yes --json`。[归档回执](../../../../build/d18-t04/final-verify/archive.json) 中的 specsUpdated 为 false，表示移动时未再次写入主规格。[移动对账](../../../../build/d18-t04/final-verify/archive-move.json)确认元数据、提案、设计、任务、增量和签收阅读副本共六份文件在移动时逐字节一致。随后按新位置调整相对链接，审查历史固定到[本次签收记录](review-signed.md#b3-evidence)。

[活动列表](../../../../build/d18-t04/final-verify/active.json)为空。[初始开发总表](../../../../Docs/Developments/Developments.md#current-stage)和 [D18 分卷](../../../../Docs/Developments/D18-Vulkan.md#d18-t04)已更新。[D18-T05](../../../../Docs/Developments/D18-Vulkan.md#d18-t05) 待维护者调度，D18 尚未整体验收。

归档后[严格校验](../../../../build/d18-t04/final-verify/post-archive-validate.json) 56/56 通过。复核签收源码、原始回执、主规格摘要、计划与链接后，已按[空模板](../../../../Docs/CodeReview.md.tpl)恢复[实时问题单](../../../../Docs/CodeReview.md)。两者 SHA-256 均为 `50827035bf49b2a7aa7e993062906d3073985200e0f790d84b26f2462288f6e9`。
