# runtime-lifecycle Specification

## Purpose

Define how the Physara product composes diagnostics, the verified native host and the editor session on the main thread. The lifecycle specifies startup, input processing, CPU UI frame readiness, idle behavior and orderly shutdown.

## Requirements

### Requirement: Provide one real product entry

The project SHALL build one product executable that composes the diagnostic owner, verified native host and editor session on the process main thread. Default startup SHALL create a verified visible native window. Hidden startup SHALL use the same host, editor and graphics assembly. Each renderer or graphics-device owner SHALL serve an implemented role. The editor SHALL initialize a compatible UI Shader package for the running build configuration, the required base font atlas and the resources needed to compose the editor. On a renderable run the initial font upload SHALL succeed and be accepted before the product reports the editor ready for presentation. With no rendered scene output, the product SHALL still clear the window target and present the dockable editor with a diagnostic viewport. The product SHALL distinguish CPU UI readiness, accepted graphics work and successful window presentation.

#### Scenario: Start the default product
- **WHEN** the product starts without options on a supported system and continues with a renderable window and an available target
- **THEN** the owner thread produces sealed CPU UI frames, composes them through RHI on initialized window-size color and presents the dockable editor with a labeled test viewport or a diagnostic placeholder when its test output is unavailable

#### Scenario: Start a hidden bounded run
- **WHEN** the product starts with hidden mode and a valid poll limit
- **THEN** it uses the same verified host and editor rendering path for eligible iterations and exits successfully after the specified number of successful polls

#### Scenario: Fail when the required UI program cannot be initialized
- **WHEN** the configuration-matched UI Shader package is unavailable or incompatible during normal startup
- **THEN** the product reports a bounded startup failure, releases acquired owners in dependency order and exits with status 1

#### Scenario: Fail when the required base font cannot be initialized
- **WHEN** creation of the required base atlas or preparation or recording of its initial upload fails during initialization or the first eligible rendering iteration
- **THEN** the product reports a bounded startup failure, retains any issued work through controlled shutdown and exits with status 1 without presenting an editor frame with the missing font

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

### Requirement: Separate event decisions from idle waiting

The product SHALL consume each successful input publication before choosing whether to continue. It SHALL handle the configured poll limit and an eligible exit decision before starting another UI frame or idle wait. Iconified or zero-pixel windows SHALL continue event, input cleanup and close processing while suspending normal UI frame construction. The idle wait for both renderable and suspended windows SHALL be a finite platform event wait. On recovery the editor SHALL consume current observations.

The product SHALL treat a native close request as an intent. A clean document can proceed to orderly exit. If the active document has unsaved changes, the editor SHALL retain the session and offer Save and Close, Discard and Cancel when its workspace can accept interaction. The pending intent SHALL allow eligible UI, file work and frame retirement to advance. Cancelling SHALL leave the active document, its current path, revisions and editing state available, and a later native close SHALL be eligible for a new decision.

Discard SHALL authorize close only for the confirmed active document and its current persisted-content revisions. Save and Close SHALL use the existing Save or Save As operation and authorize exit only after the matching operation successfully saves the still-current version of that document. Save failure, cancellation, replacement of the document or newer edits SHALL leave the editor running and expose the reason the pending close did not proceed. The poll limit and unrecoverable runtime failures SHALL retain their existing terminal behavior without initiating an interactive save.

#### Scenario: Consume a close request
- **WHEN** the product receives published native close intent for a clean document, or the editor authorizes a pending close for the current version
- **THEN** it chooses orderly exit at the decision boundary, starts no further rendering or idle wait and releases the window through explicit shutdown

#### Scenario: Cancel and request close again with unsaved edits
- **WHEN** a native window close reaches the editor with an unsaved document, the user cancels and later confirms Discard for the current document and revisions
- **THEN** the first request leaves the session and its edits, save baseline, path and history active and usable. The later request exits after orderly shutdown without writing the discarded edits

#### Scenario: Await the matching save before closing the window
- **WHEN** the user chooses Save and Close, and the save fails, is cancelled, or completes after the active document or its revisions change. The user later chooses Save and Close for the still-current document and that save succeeds
- **THEN** the first operation leaves the editor running with the actual file result and current document status. Only the second, matching success authorizes exit. The saved file can be opened in a later product session with its saved version

#### Scenario: Remain responsive while suspended
- **WHEN** the window is iconified or its framebuffer extent is zero and later recovers or receives close intent
- **THEN** event processing and interaction cleanup continue with finite waits, no replacement target is allocated or submitted, and a recovered UI frame uses current window facts. An unresolved close for unsaved changes remains available for a decision once the workspace can accept input

#### Scenario: Reach the configured poll limit
- **WHEN** the requested number of successful publications has been consumed
- **THEN** the product proceeds to shutdown without another UI frame or wait, and callbacks processed during earlier waits do not count as additional polls

### Requirement: Exit in ownership order with meaningful results

Normal close and poll-limit completion SHALL return status 0 after successful shutdown. Diagnostic creation, host or editor creation, required base UI initialization, unrecoverable runtime processing and explicit shutdown failures SHALL return status 1 with a bounded observable diagnostic. A recoverable frame failure SHALL be reported and resolved through the frame graph fallback or cancellation contract while event processing and retirement continue. That handled failure alone SHALL NOT force a process failure result. A Fatal graphics diagnostic or loss of reliable submission or completion ownership SHALL stop new rendering and enter controlled shutdown.

After exit is decided, new requests and publications SHALL stop before cancelling and joining document, asset, Shader and screenshot jobs. A file commit that already owns publication SHALL finish with its actual result. Late results SHALL have no authority to publish a document, instance, Shader generation, selection or new capture work into the closing session. Queries from accepted work SHALL retain their own identity and terminal status. Unavailable results SHALL carry no measured duration or mapped pixels.

On the owner thread the editor SHALL release its input adapter and session state before host shutdown, which SHALL precede diagnostic-owner destruction. Cleanup or diagnostic-output failure SHALL NOT replace an earlier operation's failure or falsely imply that acquired state was ready. Fatal severity SHALL NOT be interpreted as proof of native device loss. The actual backend health and completion facts SHALL govern shutdown. For a usable context, issued work SHALL retain native references and storage until reliable fence completion or permitted final-exit gathering. Native deletions SHALL complete before destroying that context. With a confirmed unavailable context or device, shutdown SHALL stop GL work and waiting on its tickets, release CPU-side owners, and allow the host to destroy the native environment. Neither branch SHALL synthesize submission or completion evidence. Repeating shutdown after teardown SHALL be safe.

The runtime SHALL handle recoverable Vulkan surface size changes and swapchain obsolescence at the acquisition boundary. A usable suboptimal image SHALL retain its actual disposition. An out-of-date result SHALL NOT count as a successful presentation. A later presentation failure SHALL NOT revoke a valid graphics acceptance. Surface loss and device loss SHALL remain distinct terminal reasons and preserve their respective native cleanup obligations.

#### Scenario: Complete normal shutdown
- **WHEN** a normal run exits and the same product is subsequently launched again
- **THEN** each process releases the editor callbacks before the host and diagnostics, and the later process can initialize normally

#### Scenario: Fail after startup has begun
- **WHEN** editor setup or another startup or unrecoverable runtime operation fails, including failure while reporting or cleaning up the original error
- **THEN** the product preserves the original failure, releases every acquired owner in dependency order and returns status 1

#### Scenario: Continue after a handled frame failure
- **WHEN** a running editor handles a graph failure through a successful safe UI frame or safe cancellation, later renders a valid normal frame and then receives normal close intent
- **THEN** input and retirement remain responsive across the failed iteration, no failed output is published, and successful shutdown returns status 0

#### Scenario: Preserve startup failure for a required font
- **WHEN** the required base font cannot be prepared or its initial upload cannot be recorded and accepted
- **THEN** fallback does not hide the startup failure or report the editor ready, outstanding work is retained for controlled shutdown, and the product returns status 1

#### Scenario: Stop after a fatal preparation result
- **WHEN** frame preparation reports Fatal after a presentation acquisition has been obtained
- **THEN** the product does not open a graphics list or start another fallback, releases CPU borrows and resolves the acquisition through legal shutdown ownership, and returns status 1 without waiting on a fabricated completion value

#### Scenario: Close while workers or accepted results are still outstanding
- **WHEN** the product authorizes exit while asset, document, Shader or screenshot work is active or ready to return and a real GPU readback or timing query is outstanding
- **THEN** workers finish or are cancelled and joined before their targets are destroyed. The closing session receives no late publication. The existing file commit boundary determines whether any pending write reached disk. GPU holds retire under the applicable backend protocol and outstanding statistics keep their accepted identities and actual terminal states

#### Scenario: Stop without reusing work whose fence cannot be trusted
- **WHEN** native fence creation fails for issued work or querying an accepted fence fails, and the owning GL context is still usable
- **THEN** the first error is retained, new submissions and affected storage reuse stop, and issued work is gathered on that context at final exit. A failed fence does not create a successful ticket or make an existing ticket appear normally complete. Referenced native resources are released only after safe gathering and before context destruction

#### Scenario: Close accepted work after a later presentation failure
- **WHEN** the normal scene submission has been accepted and a subsequent native window exchange fails irrecoverably
- **THEN** the accepted View and timing work retains its submission identity through shutdown. Any unresolved accepted timing record settles once without a duration, the failed swap is observable and the product exits with status 1

#### Scenario: Release the host after confirmed native device unavailability
- **WHEN** the native backend reports context loss or the owning context cannot be made available for final cleanup
- **THEN** shutdown preserves the primary error, stops using the unavailable GL context without waiting for its failed tickets, releases acquired CPU and native host ownership in dependency order, and exits with status 1

#### Scenario: Continue after recoverable Vulkan obsolescence

- **WHEN** acquisition reports an out-of-date swapchain or the presentation of an accepted editor frame reports that result
- **THEN** the former starts no frame on that image. The latter retains its accepted work and history and reports the failed presentation separately. The runtime can resume on a current generation without replaying an old frame or treating obsolescence alone as a process failure

#### Scenario: Stop with pending Vulkan ownership

- **WHEN** closing the editor encounters a borrowed window attachment or an outstanding rendering or presentation obligation
- **THEN** new work stops, owners release outstanding borrows in dependency order and the host remains alive through any required shutdown retry. A terminal surface or device error keeps its original reason and exits with status 1 without waiting for an unsuccessful submission

### Requirement: Advance CPU asset completion at the continuing input boundary

Runtime SHALL 在主线程装配 CPU 资产服务，并在每个继续运行的有效输入轮次处理可用结果。完成处理 SHALL 位于终止判定之后、帧槽取得、编辑器准备及图执行之前，且无需等待 worker 或 GPU 完成。窗口不可渲染和帧槽忙时仍使用同一处理边界。单独的资产请求失败 SHALL 作为可恢复的资产状态报告，已就绪的编辑器继续按既有生命周期运行。正常关闭与受控退出 SHALL 在释放发布目标之前停止资产接单及发布，取消并收拢作业。

#### Scenario: Publish CPU results while the window cannot acquire a frame
- **WHEN** 资产完成结果已待取，Runtime 接到一个继续运行的输入轮次，窗口处于暂停状态或全部帧槽在途
- **THEN** 主线程可以当轮发布匹配的 CPU 记录。窗口、帧槽和呈现依然遵循既有取得与等待合同

#### Scenario: Exit instead of publishing a terminal batch
- **WHEN** 关闭请求、轮次上限或受控退出使 Runtime 停止运行，且一个作业仍在执行或有结果待取
- **THEN** 系统停止接单和发布并收拢 CPU 作业，终止路径没有新的资产发布。编辑器、宿主和原有完成协议继续按所有权顺序退出

#### Scenario: Continue the editor after an optional asset failure
- **WHEN** 一个可选图片请求完成且报告读取或解码失败，现有基础 UI 可用
- **THEN** 调用者可观察失败原因，继续的输入轮次和可呈现帧仍按产品原有路径推进

### Requirement: Advance scene document work at the continuing input boundary

正式 Runtime SHALL 以空 Scene、无路径文档和主 View 的默认导航请求启动。每个继续运行的输入轮次 SHALL 在处理可取的资产结果之后且在正常图准备之前推进文档文件操作和匹配的候选发布。完成处理 SHALL 独立于可绘制状态、GPU 槽及呈现进度。文件失败 SHALL 返回会话状态并让正常输入和 UI 继续。Runtime SHALL 在同一 CPU 边界观察待实例化导入的匹配资产结果，在文件候选发布之后使仍属于活动文档的完整实例有机会提交。当前批次的 UI 意图及相机捕获的宿主请求 SHALL 在图准备之前处理；捕获资格由真实宿主状态确认。终止时 SHALL 停止接收和发布文档工作与待实例化导入，取消可取消的作业并收拢实际文件结果，然后释放相应会话、资产和发布目标。

#### Scenario: Start the existing product with an empty document
- **WHEN** 正式产品以常规或隐藏方式启动且没有打开文件请求
- **THEN** 主线程装配同一 Scene、主 View 和 EditorSession，空文档可用，现有诊断视口及可绘制时的 UI 正常推进

#### Scenario: Advance document work without an available frame slot
- **WHEN** 有可取的打开或保存结果，运行继续而窗口暂不可绘制或全部帧槽在途
- **THEN** 编辑器会话仍在 CPU 边界处理匹配结果，图资源的取得和发布继续走原合同

#### Scenario: Retire document work before owner teardown
- **WHEN** 正常关闭、轮次上限或运行失败触发退出，且打开或保存仍在执行或已完成待取
- **THEN** 不再接受新的文档发布，取消与提交按实际文件边界收拢，后台工作结束后才释放相应 owner

#### Scenario: Process a model import while presentation is unavailable
- **WHEN** 资产结果已匹配到可提交的活动文档导入，Runtime 正继续输入，而窗口不可绘制或 GPU 槽均不可用
- **THEN** 导入仍能在 CPU 边界提交一次事务，恢复后第一个可准备帧使用该轮最终已接受的 Scene 状态，并沿图上传、采样和提交回执更新视口

#### Scenario: Retire an import across a terminal iteration
- **WHEN** Runtime 已判定终止，导入请求仍在处理或已有 CPU 结果待取
- **THEN** 终止轮次停止导入的实例发布，按现有资产和文档寿命收拢工作，活动 Scene 和历史没有收到该结果

### Requirement: Prepare current scene views before graph declaration

正常可准备帧 SHALL 在资产与文档发布、CPU UI 封存及领域事务应用后，用安全取得的槽准备当前 SceneFrame 和 View 工作集。真实场景帧 SHALL 在声明绘制前准备其静态 GPU 驻留、有效 Draw 和拥有型上传；构图与执行 SHALL 仅消费帧内准备结果、声明的图资源及其已拥有依赖。无可准备布局、窗口暂停或无安全槽时 SHALL 跳过本轮场景提取，继续按现有边界推进 CPU 文件、编辑和退休工作。局部 View 或场景资源无法准备时 SHALL 沿用可用的编辑器图和占位，保留相应诊断。测试图与 Forward 预览 SHALL 按各自实际消费的有效回执确认设置，Forward 的场景渲染记录只来自接受的真实场景输出。

#### Scenario: Prepare the scene after this iteration's publication and edits

- **WHEN** 已完成文档或资产结果在继续轮次发布，同一轮 UI 领域事务更新当前 View 或修改场景，且有匹配的布局和安全槽
- **THEN** SceneFrame、相机和 Forward 准备来自该轮最终接受的同一 Scene/View 状态，构图与执行无需访问活动 ECS

#### Scenario: Skip preparation until a layout and slot are available

- **WHEN** 视口隐藏、窗口不可绘制或无安全槽，本轮仍有可取 CPU 工作，随后取得新布局及槽
- **THEN** 前一轮只按已有生命周期推进允许的 CPU 和 UI 工作，后续帧从届时的最新接受状态准备，未占用在途槽

#### Scenario: Keep the diagnostic UI usable after camera preparation fails

- **WHEN** 可见 View 的相机或有效图像矩形准备失败且基础 UI 可用
- **THEN** 该 View 呈现原因，窗口仍可合成其余 UI，无效准备值无法推进任何场景输出或被确认的渲染历史

#### Scenario: Recover from an unavailable scene pipeline with an independent editor path

- **WHEN** 基础 UI 已可用，当前场景的程序包、Pipeline 或驻留资源未能准备，之后一次准备获得匹配的可绘资源
- **THEN** 可恢复期间编辑器继续报告对应原因，未准备好的候选没有有效场景输出；恢复后本帧匹配版本才经图执行和接受回执进入视口

### Requirement: Choose the initial editor window state from the invocation

产品 SHALL 在每次普通可见编辑器启动时请求主窗口首次显示即最大化，适用于默认或显式 OpenGL 和显式 Vulkan。仅当运行可见、未进入固定输入采样且没有显式指定任一维时启用。启动参数的合法性判定、设备选择、空文档、预览缺省及停止条件 SHALL 保持原有语义。

只要提供 `--width` 或 `--height` 中的任一项，产品 SHALL 按窗口化逻辑尺寸启动，缺省宽为 1280、高为 720。隐藏运行 SHALL 保持隐藏，按相同尺寸规则使用真实窗口。布局恢复、打开或关闭场景、面板操作及重置 SHALL NOT 重新触发启动时的最大化。

#### Scenario: Start again after exiting a restored editor

- **WHEN** 用户将普通可见编辑器还原为小窗口后正常退出，再无尺寸参数启动任一支持的后端
- **THEN** 主窗口首次显示即最大化。用户还原和缩放后，切换场景、专注视口和重置布局均保留当前原生窗口状态

#### Scenario: Respect an explicitly supplied default dimension

- **WHEN** 分别只指定 `--width=1280`、只指定 `--height=720`、指定两维非默认尺寸启动
- **THEN** 三次均按窗口化请求启动，前两次请求 1280×720，第三次使用给定的两维，不以数值是否等于缺省值判定应否最大化

#### Scenario: Keep hidden startup and invalid dimensions independent

- **WHEN** 隐藏运行未指定尺寸，随后另一次启动传入可解析的 `--width=0`
- **THEN** 前者使用 1280×720 逻辑请求且不显示或最大化窗口，后者仍在宿主校验失败并退出 1。语法错误或重复尺寸参数仍在原生初始化前退出 2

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

### Requirement: Count only current matching scene presentations

采样 SHALL 依次等待所请求的场景、相机及所需资源就绪，预热指定数量的合格帧，再取得指定数量的测量帧。合格帧 SHALL 具备本轮新接受的主 View 正常物理颜色和同票据实际成功的窗口交换，并匹配冻结的场景、相机、窗口与 View 栅格、VSync、有效画质和场景工作集。开启时域效果时，历史初始化与稳定阶段 SHALL 可区分，测量 SHALL 使用与冻结配置相符的阶段。安全 UI、历史场景颜色、未交换的接受结果、槽忙和其他等待 SHALL 单独计入相应状态，保持预热及采样计数的语义。

发现输入、有效质量或受光工作集偏离冻结条件时，报告 SHALL 标明实际差异并结算为无效运行。正常编辑器的视口叠加 SHALL 由同一次合成实际交付，只有冷准备仍可推进的状态可等待。既有合同允许且保持完整灯表的 Froxel fallback SHALL 记录其实际模式和工作量，作为独立采样条件。因跳过应参绘扩展项、体积退回薄壁、灯表拒绝或未满足请求画质而缩减的工作 SHALL 形成明确的无效结果。环境光照按实际受光表面确定适用性，天空按其独立请求核对。

#### Scenario: Warm only after the requested scene starts presenting

- **WHEN** 场景异步恢复期间先出现安全 UI、旧颜色和槽忙轮次，之后取得要求的正常主 View 颜色并实际交换
- **THEN** 预热从相符的新主 View 呈现推进，只在预热达到所请求的数量后采样，测量记录精确覆盖其后的合格票据

#### Scenario: Keep dropped work out of a fixed-quality measurement

- **WHEN** 已冻结的扩展材质工作、有效路径、AA、效果、实际灯集、Froxel 退路、像素栅格或交换设置在运行中发生变化，或者准备结果明确无法提供所请求画质
- **THEN** 程序在采样结果中给出输入或交付偏差及对应事实，运行返回失败。固定的全灯表 Froxel 退路按自己的模式和真实工作量报告

### Requirement: Settle a bounded sampling run through product shutdown

达到请求数量后，产品 SHALL 停止新采样工作，在仍可用的宿主线程上按有界等待轮询已登记的测量 GPU 区间，然后沿正常作业取消、设备收拢和宿主退出顺序释放所有者。冷启动准备及采样期间 SHALL 具有有界的无进展时限。用户关闭、文档失败、准备或运行超时、原生错误及报告输出失败 SHALL 有可辨认的结束结果。只有取得完整合格的 CPU 样本、完成有界 GPU 结算、成功退出宿主并交付报告才 SHALL 返回 0。个别查询缺样或 GPU 计时不可用 SHALL 具有自己的状态和有效样本量。

#### Scenario: Stop recording and collect late GPU intervals

- **WHEN** 最后一笔测量提交完成窗口交换时仍有 GPU 区间未就绪
- **THEN** 产品停止新增采样提交，在有效宿主上轮询现有区间，按原票据接收就绪结果，时限到达时结算剩余缺样，然后走正常退出

#### Scenario: End a sampling run that cannot complete

- **WHEN** 文档或本机宿主明确失败、窗口关闭或本轮长时间没有合格进展
- **THEN** 产品保留实际首因、已取得的样本数量和未完成阶段，沿正常生命周期收拢并退出 1。报告独立记录宿主是否创建与关闭完成、排空重试和最终清理错误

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

### Requirement: Report installed resource failures at their actual consumption boundary

产品 SHALL 在资源首次需要时按其职责报告失败，有限长度的诊断 SHALL 标明受影响的资源或角色及实际原因。基础 UI 初始化失败 SHALL 保留首因并有序退出。交互会话中，场景包、资产或文档写入失败 SHALL 保留可用编辑器及仍有效的状态，不得将失败请求报告为已呈现或已保存。缺项 SHALL NOT 通过另一配置、工作目录或源码树中的同名文件静默补齐。

#### Scenario: Lose the required editor package

- **WHEN** 本配置的基础 UI Shader 包缺失或不兼容，其他位置存在同名有效包
- **THEN** 启动诊断可定位基础 UI 包及失败原因，程序释放已取得的资源并退出 1，没有报告编辑器呈现成功

#### Scenario: Lose a shader first requested by a scene

- **WHEN** 基础 UI 可用，用户首次请求某受光路径时缺少所需的场景包，随后选择资源齐全的受支持路径
- **THEN** 编辑器保留响应并显示缺失角色和原因，缺包请求没有新的正常受光输出。后续合法请求可取得匹配的实际呈现

#### Scenario: Save to a location without write access

- **WHEN** 用户编辑已打开的文档后向不可写的场景目标执行另存，随后改用本副本中可写的新目标
- **THEN** 首次失败显示写入原因，保留原路径、原文件和未保存状态，没有向其他目录写入替代场景。仅后一次匹配当前版本的成功写入更新文档路径和保存状态

### Requirement: Start the selected editor on one verified graphics device

显式选择 Vulkan 时，产品 SHALL 在主线程以同一窗口、同一实际物理及逻辑设备和已验证的 Graphics 队列完成窗口、RHI、公共校验与编辑器装配。可见和隐藏入口 SHALL 共用输入、文件、场景、主 View、Shader 包、图执行、UI 与退出流程。初始空文档、基础字体接受条件及按成功轮询计数的停止语义保持不变。窗口原生就绪、有可用设备、编辑器就绪、图形工作获接受和呈现成功 SHALL 可以分别观察。

启动 SHALL 报告选择的后端、实际设备和可用的驱动、队列与能力信息。缺少加载入口、设备能力、窗口支持或必要产品资源时 SHALL 保留有界的首个拒因及可用的阶段、候选、要求值、实际值和原生结果，退出 1 并释放已取得的所有者。不得隐式换用另一后端或把仅支持离屏的设备报告为窗口可用。

#### Scenario: Start a complete Vulkan editor in visible and hidden modes

- **WHEN** 同一产品分别以可见 Vulkan 模式和带合法尺寸、隐藏及轮询上限的 Vulkan 模式启动，系统满足要求且有可绘制轮次
- **THEN** 两者均能从对应配置的 UI 包、字体及空文档建立可停靠编辑器，经同一图提交并呈现。可见编辑器能继续处理输入和打开场景，隐藏运行达到上限后正常退出。成功轮询数与实际呈现次数分开记录

#### Scenario: Refuse an unavailable selected path

- **WHEN** 显式选择 Vulkan，且加载、候选筛选、窗口创建、设备装配或必要 UI 资源有一项失败
- **THEN** 即使 OpenGL 可用，进程仍报告 Vulkan 路径上的具体失败并以 1 退出。部分初始化不留下进程占用，不记编辑器已呈现

### Requirement: Use the running product's icons independently of project assets

产品 SHALL 从当前程序副本取得工具图标，在正常运行的可见主窗口上用 `physara` 作为原生窗口图标。图标加载 SHALL 保持现有窗口身份、首显最大化或显式尺寸、隐藏运行和固定采样规则。项目资源、当前目录、开发源码及另一配置 SHALL NOT 作为隐式替代来源。

#### Scenario: Identify the same native window across workspace changes

- **WHEN** 在两后端分别按默认和显式尺寸启动，查看系统标题栏，改变标题、开关文档、还原窗口并跨屏，再单独隐藏运行
- **THEN** 可见窗口显示项目标志，原生边框、标题和窗口控制保留。文档和工作区变化不替换该标志，隐藏运行不为设置图标显示窗口

#### Scenario: Recover from an unavailable program icon

- **WHEN** 在已部署副本中单独移走或损坏窗口标志或某张控件图标，而用户项目和工作目录存在同名文件
- **THEN** 诊断可辨认受影响的角色和原因且不逐帧重复。窗口可沿用系统标识，受影响控件保留文字或类型提示，其他有效图标仍可用。产品不取同名替代品，不把图标写入文档，不放宽基础 UI 初始化失败的退出规则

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
