## ADDED Requirements

### Requirement: Select one confirmed project at startup

产品 SHALL 优先使用显式指定的项目，否则使用当前开发构建或安装副本的默认项目。项目根是含有可访问 `Assets` 目录的本机目录。直接选择该 `Assets` 与选择其父目录 SHALL 得到同一项目。只读项目可以进入，缺少某一类素材不影响其余类别。不得要求写入探测文件、为项目创建目录或打开某个场景才承认项目。

选择 SHALL 核实实际目录，拒绝不可访问、无法确认范围或 `Assets` 被重定向到项目外的目标。最近记录、当前工作目录、逐级查找和其他项目中的同名文件均不得成为隐式选择。显式根或默认根失效时 SHALL 给出目标和原因。普通可见交互启动允许重新选择，未选定前不得启动项目读写。取消重选且仍无可用项目时退出 1。隐藏、固定采样和有轮询上限的自动启动在根失效时 SHALL 无交互地失败并退出 1。

#### Scenario: Override the default with the project or its Assets directory

- **WHEN** 默认项目、上次使用的项目和当前工作目录都有同名素材，分别以另一项目的绝对目录和其 `Assets` 目录启动
- **THEN** 两次均只打开指定项目，进入空文档。省略参数再次启动回到本副本的默认项目，最近记录不能改变启动结果

#### Scenario: Recover an unavailable explicit choice without a silent fallback

- **WHEN** 显式目录语法正确但已消失、选中的是普通文件、目录没有可用的 `Assets` 或该目录指向项目外
- **THEN** 可见交互启动指出失败并允许重选或退出，选定有效目录后才进入该项目。隐藏或采样不等待用户，不改写目录或最近记录，已开始的采样给出失败报告

#### Scenario: Enter a project with only a subset of asset directories

- **WHEN** 项目有可读 `Assets` 和模型目录，缺少场景或纹理目录，另一个项目有这些内容
- **THEN** 已有模型可以按原规则使用。缺少的内容按实际操作报告，不从别处补齐，不在项目里自动建目录

### Requirement: Keep project consumers bound to the confirmed root

目录、独立图像、环境、模型与外部依赖、源刷新与采用核对、场景读写和采样 SHALL 使用同一已确认的项目。读取与写入均 SHALL 按实际文件或目标目录核实项目与分类边界。根失效或路径重定向不得把旧项目的请求转到另一物理项目。无法确认目标时拒绝该操作并给出原因，已有固定版本仍遵守原寿命。

成功切换后 SHALL 撤销旧项目的目录、选择、缩略图、导入、属性编辑、模型采用及拾取的发布资格。旧工作仍按原请求和真实完成状态结算，不得以旧画面或同名文件确认新项目的结果。程序、用户设置和截图的归属不随项目改变。

#### Scenario: Switch between projects with matching relative names

- **WHEN** 甲与乙有同名场景、模型、外部 buffer、纹理和 EXR，实际内容不同。甲的扫描、加载或预览还在进行时切换到乙，随后刷新乙的模型
- **THEN** 浏览、打开、导入、刷新核对及实际画面只认乙的内容。甲的迟到结果不能替换乙的资源、修改文档或改变选择。已提交的旧资源在完成前继续受保护

#### Scenario: Reject redirected inputs after selection

- **WHEN** 确认项目后，模型依赖或纹理被重定向到允许目录外，或原根路径改指另一项目
- **THEN** 请求不能读取替代项目的正文或确认旧来源仍有效。诊断可定位失败对象，未采用的结果不替换固定内容

## MODIFIED Requirements

### Requirement: Validate explicit startup options
The product SHALL support `--help`, `--hidden`, unsigned 32-bit logical `--width=N` and `--height=N`, and a positive unsigned 64-bit `--poll-limit=N`. The optional `--backend=opengl` or `--backend=vulkan` SHALL select the graphics backend for the entire run. The values are case sensitive. Omitting the option selects OpenGL. Only one backend option is allowed, including when the repeated value differs. Help SHALL identify both choices and the default. Unknown, duplicate, malformed or out-of-range options SHALL exit with status 2 before native initialization. Help SHALL exit with status 0 without requiring native initialization. Zero dimensions SHALL reach host configuration validation and fail startup with status 1.

The product SHALL accept one optional `--project=<directory>` on normal, hidden and benchmark launches. The value SHALL be a nonempty absolute local drive path naming a project directory or its `Assets` directory. The help text SHALL document the option, the default for each distribution and its independence from `--shader-source-root`. Syntax validation SHALL precede help. Checking that a directory exists and is usable belongs to project selection after help.

#### Scenario: Request help without a graphics environment
- **WHEN** the caller supplies valid options including help
- **THEN** usage is printed and status 0 is returned without creating the diagnostic owner or initializing the native library

#### Scenario: Reject invalid argument syntax
- **WHEN** an option is unknown, repeated, malformed, numerically out of range, or uses a zero poll limit
- **THEN** the product prints a bounded argument diagnostic and exits with status 2 before native initialization

#### Scenario: Reject invalid host dimensions
- **WHEN** a correctly parsed startup dimension is zero or exceeds the native dimension range
- **THEN** the normal host factory rejects configuration, the product reports its actual failure and exits with status 1 without a partially ready host

#### Scenario: Keep the default startup independent of Vulkan

- **WHEN** the user starts Physara without arguments or explicitly selects OpenGL on a supported OpenGL host without a usable Vulkan loader
- **THEN** the same OpenGL editor can start without probing Vulkan, and normal startup remains visible

#### Scenario: Validate the backend before touching a window

- **WHEN** the backend value is empty, unknown, incorrectly cased or specified twice, including alongside help
- **THEN** the product names the offending option and exits with status 2 before creating either host. Valid help with a supported option name and value needs no working GPU and exits with status 0

#### Scenario: Separate invalid syntax from an unavailable project

- **WHEN** 启动参数包含空值、重复的 `--project`、相对目录、盘符相对路径或不支持的网络路径，即使同时请求帮助
- **THEN** 初始化宿主前指出参数错误并退出 2。仅目录不存在但语法正确时，帮助仍显示用法并退出 0，无需访问该目录或设备

### Requirement: Start fixed-input sampling in the product Runtime

`Physara` SHALL 使用现有 Runtime 启动固定输入采样。调用者 SHALL 同时提供 `--benchmark-scene=<项目相对场景路径>`、`--benchmark-warmup=N`、`--benchmark-samples=N` 和 `--benchmark-vsync=0|1`。场景 SHALL 经同一场景文档打开流程恢复，取自本次唯一确认的项目根 `Assets/Scenes` 内的 `*.scene.json`。两个帧数均为 1–10,000 的十进制整数。采样 SHALL 使用窗口化尺寸规则，支持 `--width`、`--height`、`--hidden` 和可选的 `--project`，即使可见且未指定尺寸也不自动最大化。缺项、重复、选项值格式或数值越界，以及与 `--poll-limit`、`--screen-timing` 或 `--shader-source-root` 混用，SHALL 按启动参数错误处理，退出 2。

采样 SHALL 装配与产品相同的 Scene、主 View、Editor、Renderer、RenderGraph 和 DeviceHost，使用正常物理受光、与同等窗口条件下全新交互会话相同的默认分区及正常窗口合成。采样会话 SHALL 使用独立的内存布局，不读取或写入个人停靠设置及最近记录，不弹出项目选择器，不接受项目切换，隔离会改变输入的交互请求，同时继续响应窗口事件及退出。场景及资产 SHALL 以只读输入使用。普通启动 SHALL 继续按用户工作区打开编辑器。

#### Scenario: Start a fixed native editor workload

- **WHEN** 从任意当前目录传入一组有效选项，资源根内存在可恢复的固定场景
- **THEN** 正式 Runtime 通过编辑器打开该场景，按已确认的交换区间或呈现模式和本次实际窗口与 View 尺寸合成并呈现，采样使用固定的内存工作区布局，普通启动仍恢复用户布局

#### Scenario: Reject an invalid sampling invocation

- **WHEN** 采样选项缺项、重复、场景路径语法非法、数值越界或与另一种停止/采集条件冲突
- **THEN** 程序在处理帮助或创建原生宿主前退出 2 并给出参数诊断，合法帮助请求继续退出 0，合法路径的文件缺失或损坏交由场景打开流程报告

#### Scenario: Measure the real default workspace independently of personal docking

- **WHEN** 用户保存了改变视口大小的自定义布局，随后用同一固定场景分别进行可见和隐藏采样
- **THEN** 两次都走默认分区和正常 UI 合成，个人布局不参与且文件保持原样。各自按实际窗口、显示画布、渲染栅格和有效矩形报告叠加及工作量，只有匹配的新受光输出与同票据成功呈现才能计样

#### Scenario: Measure a selected project and retain the installed command

- **WHEN** 安装项目和另一个项目有同名但内容不同的有效场景，分别执行原四项采样命令和带 `--project` 的命令
- **THEN** 前一次取本安装副本，后一次只取指定项目，二者均按原采样条件计数。指定项目缺场景或依赖时运行失败，不能使用安装副本补齐

### Requirement: Resolve the installed workspace from the running product

已安装的产品 SHALL 从实际可执行文件所在位置确定本配置的 Shader 包位置及本副本的默认项目。未显式指定项目时，该项目仍以 exe 所在目录为根，使用其下的 `Assets`。整体搬移后，普通可见模式和隐藏模式 SHALL 使用同一资源定位规则及同一带编辑器的渲染入口。默认启动 SHALL 展示空文档并允许随后打开场景。工作目录、作者机器路径、旧构建及缓存 SHALL NOT 成为隐式资源来源或写入退路。工作区布局和截图 SHALL 保持各自的用户目录语义。产品 SHALL 仅在显式请求开发源码时尝试启用源码热重载。选择其它项目不得改变程序包、图标、字体、开发源或开发临时目录的位置。

#### Scenario: Launch a relocated directory from an unrelated working directory

- **WHEN** 用户将完整安装目录移到含空格及中文的路径，从另一个含同名资源的目录无参数启动，再用同一程序执行隐藏有界运行
- **THEN** 普通启动显示可交互的停靠编辑器及空场景状态，隐藏运行在可绘制时也通过正式 UI 和宿主。两次都使用搬移后的同配置资源并能正常退出，工作目录中的同名文件未被采用或改写

#### Scenario: Run without the development checkout

- **WHEN** 用户在没有 Shader 源码和旧缓存的环境中打开可用场景，随后在另一会话显式指定不可用的开发源码根
- **THEN** 普通会话通过随包资源取得有效输出，无开发源缺失告警。显式请求的会话给出可辨的热重载失败原因，仍可使用有效的随包程序

#### Scenario: Keep program inputs independent of a read-only project

- **WHEN** 选择可读但不可写的项目，其中有与本程序同名的 Shader 和图标，并显式启用另一目录中的合法开发源
- **THEN** 本配置的程序包、字体和图标继续生效，开发源与临时文件仍按各自原位置处理。若程序位置不允许建立临时目录，只报告热重载失败，仍可使用完整随包程序
