# Spec Delta

## ADDED Requirements

### Requirement: Start the selected editor on one verified graphics device

显式选择 Vulkan 时，产品 SHALL 在主线程以同一窗口、同一实际物理及逻辑设备和已验证的 Graphics 队列完成窗口、RHI、公共校验与编辑器装配。可见和隐藏入口 SHALL 共用输入、文件、场景、主 View、Shader 包、图执行、UI 与退出流程。初始空文档、基础字体接受条件及按成功轮询计数的停止语义保持不变。窗口原生就绪、有可用设备、编辑器就绪、图形工作获接受和呈现成功 SHALL 可以分别观察。

启动 SHALL 报告选择的后端、实际设备和可用的驱动、队列与能力信息。缺少加载入口、设备能力、窗口支持或必要产品资源时 SHALL 保留有界的首个拒因及可用的阶段、候选、要求值、实际值和原生结果，退出 1 并释放已取得的所有者。不得隐式换用另一后端或把仅支持离屏的设备报告为窗口可用。

#### Scenario: Start a complete Vulkan editor in visible and hidden modes

- **WHEN** 同一产品分别以可见 Vulkan 模式和带合法尺寸、隐藏及轮询上限的 Vulkan 模式启动，系统满足要求且有可绘制轮次
- **THEN** 两者均能从对应配置的 UI 包、字体及空文档建立可停靠编辑器，经同一图提交并呈现。可见编辑器能继续处理输入和打开场景，隐藏运行达到上限后正常退出。成功轮询数与实际呈现次数分开记录

#### Scenario: Refuse an unavailable selected path

- **WHEN** 显式选择 Vulkan，且加载、候选筛选、窗口创建、设备装配或必要 UI 资源有一项失败
- **THEN** 即使 OpenGL 可用，进程仍报告 Vulkan 路径上的具体失败并以 1 退出。部分初始化不留下进程占用，不记编辑器已呈现

## MODIFIED Requirements

### Requirement: Validate explicit startup options
The product SHALL support `--help`, `--hidden`, unsigned 32-bit logical `--width=N` and `--height=N`, and a positive unsigned 64-bit `--poll-limit=N`. The optional `--backend=opengl` or `--backend=vulkan` SHALL select the graphics backend for the entire run. The values are case sensitive. Omitting the option selects OpenGL. Only one backend option is allowed, including when the repeated value differs. Help SHALL identify both choices and the default. Unknown, duplicate, malformed or out-of-range options SHALL exit with status 2 before native initialization. Help SHALL exit with status 0 without requiring native initialization. Zero dimensions SHALL reach host configuration validation and fail startup with status 1.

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
