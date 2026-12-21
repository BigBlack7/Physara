# native-window-host Specification

## Purpose

Define the native window host that later input, runtime and rendering work can share. This capability establishes observable creation, environment reporting, identity, timing, diagnostic and release behavior before the project claims a working RHI device or rendered frame.

## Requirements

### Requirement: Create a verified native OpenGL context
Successful visible or hidden host creation SHALL require a real current OpenGL 4.6+ Core context, required entry points, a double-buffered default framebuffer and its resource device with validation ready. Invalid configuration, missing native or RHI requirements and creation failures SHALL return distinguishable failures without a partially ready host.

#### Scenario: Create a supported visible or hidden host
- **WHEN** a caller creates a host on a supported system with a valid initial logical size and either visibility setting
- **THEN** success identifies a verified current context and the selected visibility without changing the required graphics profile

#### Scenario: Reject insufficient graphics facilities
- **WHEN** native creation fails, the actual context is below the required version or profile, or a required entry point or default framebuffer property is unavailable
- **THEN** creation fails with the relevant operation and reason and returns no usable host

#### Scenario: Reject invalid startup data
- **WHEN** the initial logical dimensions are zero or cannot be represented by the native size parameters, or the title contains an embedded null
- **THEN** creation rejects the configuration before changing process native state

#### Scenario: Borrow the resource device after readiness
- **WHEN** creation succeeds and the caller borrows the device on the owner thread
- **THEN** it receives the live validated device without gaining ownership of the host, context or device reference

#### Scenario: Fail during native resource device creation
- **WHEN** context creation succeeds but a required resource entry, device query or device allocation fails
- **THEN** the host reports the RHI creation failure, preserves available native error context and unwinds the device, context, window and process state

#### Scenario: Fail during validation composition
- **WHEN** native device creation succeeds but composing the required validation layer fails
- **THEN** no Ready host is returned and the unpublished device and native host are released in reverse dependency order

### Requirement: Report owned observations of the native environment
A successful host SHALL expose an owned value snapshot of its identity, actual graphics version and profile, vendor and renderer strings, declared startup limits, default framebuffer color encoding and creation duration in seconds. Requested swap interval SHALL be identified as a request rather than proof of effective presentation behavior. An encoding observation SHALL NOT be inferred solely from a creation preference. These observations SHALL NOT imply unimplemented resource, drawing or presentation support.

#### Scenario: Inspect an actual environment
- **WHEN** creation succeeds and the caller inspects the environment snapshot
- **THEN** the reported graphics properties and limits originate from native queries and the snapshot identifies the values and their units

#### Scenario: Observe a linear default framebuffer
- **WHEN** native queries report linear color encoding despite a preference for an sRGB-capable framebuffer
- **THEN** the snapshot reports linear encoding and does not claim sRGB presentation has been validated

#### Scenario: Retain a copied snapshot
- **WHEN** the caller retains a copy of the environment snapshot and then closes the host
- **THEN** its strings and values remain readable without referencing destroyed native storage

### Requirement: Enforce exclusive ownership and the owner thread
Creation SHALL have the process main thread as a documented precondition. Native host operations SHALL remain on the recorded creation thread. The implementation SHALL allow at most one active or initializing host per process and SHALL reject a second claim before changing the first host's native state. An explicit native operation on an existing host from another thread SHALL fail before performing native work.

#### Scenario: Reject a second live host
- **WHEN** a second creation is attempted while another host is initializing or ready
- **THEN** the attempt reports exclusive ownership failure and leaves the first host, its current context and its callbacks intact

#### Scenario: Reject explicit shutdown on another thread
- **WHEN** a worker calls explicit shutdown on a host owned by the main thread
- **THEN** shutdown reports a thread violation without destroying the window or releasing the owner's process claim

### Requirement: Preserve contextual failures across rollback
Creation and explicit shutdown failures SHALL carry a stable domain reason, operation stage, owned bounded description, source context and native error code when one exists. A creation attempt identity SHALL be included once allocated. Rollback and diagnostic failures SHALL NOT overwrite the original creation failure. Exceptions SHALL NOT escape through native callbacks.

#### Scenario: Preserve an error description
- **WHEN** a native error is reported using a temporary description and the native operation returns
- **THEN** the returned failure retains the description within its declared bound without borrowing the callback's storage

#### Scenario: Fail after acquiring native state
- **WHEN** an operation fails after library initialization, window creation or context activation
- **THEN** the acquired state is unwound, no successful host is returned, and the original stage and reason remain available

#### Scenario: Encounter another error during rollback
- **WHEN** rollback reports an additional failure
- **THEN** the primary creation failure remains distinguishable and the additional cleanup failure is observable without unbounded error accumulation

### Requirement: Release native ownership completely and repeatably
On the owner thread, shutdown and rollback SHALL release acquired state in reverse dependency order, disconnect borrowed callbacks before storage dies and restore the prior process error callback. Successful shutdown SHALL be idempotent and allow a new host; a stopped owner SHALL NOT release a newer host. Genuine external RHI owners, including caller-owned lists and resources, SHALL cause ResourceInUse before teardown and permit retry after release. Internal upload retention alone SHALL instead be gathered under the owning context before release. An incomplete drain SHALL report a distinct retryable result and retain the native environment while new work remains disabled.

#### Scenario: Repeat successful create and shutdown
- **WHEN** a caller repeatedly creates a real host, explicitly shuts it down and destroys the stopped owner
- **THEN** each iteration releases its window, context and process ownership and the next iteration can initialize successfully

#### Scenario: Retry after failed creation
- **WHEN** a controlled creation failure has been rolled back successfully and the caller then makes a valid request
- **THEN** the valid request can create a real host without stale initialization or callback state

#### Scenario: Restore callback ownership
- **WHEN** a callback existed before the host acquired native ownership and the host subsequently shuts down or rolls back
- **THEN** that callback is restored and later native errors cannot access the destroyed host's error storage

#### Scenario: Shut down a stopped owner after replacement
- **WHEN** a stopped owner remains alive, a new host is created, and shutdown is called again on the old owner
- **THEN** the operation is an idempotent success and leaves the new host intact

#### Scenario: Reject shutdown while a resource is live
- **WHEN** explicit shutdown is requested while an externally owned buffer, texture, sampler or framebuffer remains alive
- **THEN** it reports ResourceInUse before destroying the device, callbacks, input or native environment and a later retry can succeed after those resources are released

#### Scenario: Reject shutdown while the device is externally retained
- **WHEN** explicit shutdown is requested while a caller owns an extra device or validation-layer reference
- **THEN** it reports ResourceInUse without invalidating that reference or its callback target and permits retry after the reference is released

#### Scenario: Drain final releases before closing the context
- **WHEN** resource users have stopped, final releases have been queued and no external RHI owner remains
- **THEN** shutdown drains native deletions with the owning context current, releases validation before its raw device and releases the callback target after device destruction

#### Scenario: Close with only internal upload references
- **WHEN** callers have released all resources, lists and extra devices while submitted or abandoned uploads retain internal references
- **THEN** shutdown gathers the real issued work without misclassifying internal holds as an external ResourceInUse failure

#### Scenario: Keep the native owner after a drain timeout
- **WHEN** a shutdown drain deadline expires while a valid fence is still pending
- **THEN** the host reports the distinct incomplete-drain reason, stops offering new device/input work, retains the device, callback, context, window and process claim, and permits a later shutdown retry

#### Scenario: Gather an unfenced prefix during final exit
- **WHEN** issued uploads have no reliable fence or completion query and the host must close
- **THEN** it uses the documented usable-context exit gathering or unavailable-context destruction path, preserves the original failure and never publishes a false completion

### Requirement: Keep identities distinct across types and lifetimes
The foundation SHALL provide identities that cannot be implicitly mixed between domains. Host identities SHALL distinguish successive lifetimes even if a logical slot is reused. Generation exhaustion SHALL be reported rather than wrapping into an older identity. Native pointers SHALL NOT serve as the public host identity.

#### Scenario: Reject another identity domain
- **WHEN** a consumer attempts to pass an identity from a different domain where a host identity is required
- **THEN** the mismatch is rejected at compile time without an explicit conversion

#### Scenario: Reuse a logical host slot
- **WHEN** a host is released and a later host uses the same logical slot
- **THEN** the later host has a different generation and the earlier identity does not identify the active host

#### Scenario: Exhaust the generation range
- **WHEN** allocating another lifetime would wrap the generation range
- **THEN** identity allocation fails without creating native state or reissuing an earlier identity

### Requirement: Measure elapsed time in monotonic seconds
Startup durations and diagnostic elapsed timestamps SHALL use a monotonic CPU clock and expose seconds explicitly. Their availability SHALL NOT depend on successful native library initialization. CPU timing SHALL NOT be represented as GPU completion or presentation timing.

#### Scenario: Time successful and failed initialization
- **WHEN** an initialization attempt succeeds or fails before native initialization is complete
- **THEN** its measured elapsed duration is finite, nonnegative and expressed in seconds

### Requirement: Bound diagnostic retention and expose loss
Diagnostic retention SHALL have declared record and per-message byte limits, preserve ownership of retained text and remain within those limits under repeated or oversized input. Eviction, truncation and write failures SHALL be observable through bounded status or counters. Diagnostic failures SHALL NOT replace a native operation's primary error or escape through a native callback.

#### Scenario: Exceed the retained record limit
- **WHEN** more records are written than the declared retention capacity
- **THEN** retained records stay within that capacity, the documented oldest-record eviction policy is followed and the eviction count is observable

#### Scenario: Submit an oversized message
- **WHEN** a message exceeds the declared byte limit
- **THEN** retained text stays within the limit, valid UTF-8 input remains valid after truncation, and truncation is indicated

#### Scenario: Fail to retain a diagnostic
- **WHEN** a diagnostic backend cannot retain a record
- **THEN** the write failure is observable and native operation error reporting continues independently

### Requirement: Confirm live window title and swap interval requests

The live host SHALL accept separate title and VSync requests for its current window identity on the owner thread at a frame boundary outside callbacks and graphics recording. Title edits SHALL accept well-formed UTF-8 up to 255 bytes without embedded NUL. VSync requests SHALL select swap interval 0 or 1 on the owning drawable. The host SHALL provide distinct requested and last confirmed effective values for each field, with an unavailable effective value before native confirmation. It SHALL confirm a title from the actual window caption and a swap interval from supported native control on the current context and drawable. The confirmed interval describes the native setting. PresentWait and GPU completion retain their own observations.

An eligible request awaiting its application boundary SHALL remain pending. A rejected value or an unconfirmed native change SHALL expose a bounded reason and preserve the last confirmed effective value. Invalid input SHALL be rejected before applying it. Failure confined to one setting SHALL leave the other setting independently applicable and allow the editor to continue on a usable host. Startup environment snapshots SHALL retain their creation-time meaning.

#### Scenario: Apply a committed window title
- **WHEN** the editor submits a valid title for the live window at the request boundary
- **THEN** the actual caption and effective title agree with the request after confirmation, and editor layout and View edits keep their own owners

#### Scenario: Apply a supported swap interval
- **WHEN** the owner requests a VSync change on a live context and drawable that support native swap control
- **THEN** successful confirmation reports the requested interval as effective for subsequent presentation, independently of observed swap waiting and GPU completion

#### Scenario: Retain effective settings after a rejected request
- **WHEN** the title is invalid, native control is unsupported, or native confirmation fails
- **THEN** the affected field reports the reason and retains its last confirmed effective value, while an independent valid request can still succeed on the usable host

#### Scenario: Reject a request outside its owner boundary
- **WHEN** a settings request targets a stopped or replaced window identity or is called outside the owner thread
- **THEN** the host rejects the request before native mutation and keeps the live window and its settings intact

### Requirement: Prefer eligible high-performance hardware for every product window

创建产品窗口时，宿主 SHALL 在所选后端内优先使用满足完整窗口及渲染要求的高性能独立显卡。默认与显式 OpenGL、显式 Vulkan、可见与隐藏窗口、正常编辑与固定输入采样、开发树与安装副本 SHALL 遵循同一优先级。用户选择的后端和 GPU 选择分别生效。选择 OpenGL 不要求存在 Vulkan 运行时。

宿主 SHALL 优先选择独显组内可靠性能次序最高的合格候选，明确不可用后按优先级下降。相同优先级或无法取得可靠组内次序时使用稳定的原枚举顺序，不能只凭型号、厂商或显存大小推断性能。只有未发现独显，或该后端的独显均有明确的普通准入拒因，才 SHALL 允许满足同一准入合同的核显。宿主 SHALL 区分硬件与软件执行，不能把 CPU、软件光栅器、不可确认的适配器或一次错误路由当成核显退路。

就绪记录 SHALL 标出实际后端和设备、硬件类别、排序依据、优先候选与实际结果及适用的回退原因。无法确认选卡符合策略或无合格设备时，产品 SHALL 报告可定位的启动失败，回滚原生所有权并退出 1，不发布编辑器就绪、场景提交或性能样本，不自动更换后端。

#### Scenario: Honor the same preference across startup modes
- **WHEN** 系统同时提供合格独显和核显，用户分别启动默认编辑器、指定 OpenGL、指定 Vulkan 或隐藏窗口采样
- **THEN** 各次成功启动均可核实当前后端使用优先独显。无参数仍选择 OpenGL，显式选择不被改变。隐藏与采样不构成绕过设备选择的入口

#### Scenario: Start on verified integrated hardware only when eligible
- **WHEN** 当前后端只有核显可用，或所有独显均已因普通硬件条件不符被明确拒绝，且该核显满足全部条件
- **THEN** 可在这张核显上启动。记录说明独显缺席或各自拒因，核显的能力、窗口和渲染结果均来自本次实际设备

#### Scenario: Stop without eligible hardware
- **WHEN** 只发现软件实现，或所有硬件均未达到所选后端的要求
- **THEN** 产品未开始渲染，按失败阶段报告设备与首个实际原因。没有伪造的成功样本，释放资源后仍可重新启动

### Requirement: Verify the actual OpenGL adapter before accepting the host

OpenGL 宿主 SHALL 在窗口上下文创建前请求高性能 GPU，随后依据本次真实上下文及可核查的系统设备事实验证实际执行者，继续满足既有 OpenGL 上下文、默认帧缓冲和资源设备合同。请求标志、连接显示器的适配器及系统列表的第一项均不能单独证明实际选择。确认时不得永久修改系统或用户图形设置。

#### Scenario: Accept the rendering adapter behind a different display adapter
- **WHEN** 显示器连接核显，系统实际为编辑器创建了可核实的优先独显上下文
- **THEN** 宿主按渲染独显验证和报告，使用该上下文创建渲染设备，显示器归属不使其退回核显

#### Scenario: Detect an overridden high-performance preference
- **WHEN** 系统返回核显或较低优先级的上下文，仍有更高优先级硬件且无明确不合格证据，或现有身份信息无法消除误选风险
- **THEN** 未经纠正不得在该设备上进入编辑或采样。无法取得合规上下文时，诊断区分目标、实得和未确认项，指出当前程序及可执行的系统图形设置修正步骤，释放当前上下文与窗口后退出 1。修正后重新启动须重新核验实际设备

### Requirement: Honor initial maximization in a decorated application window

OpenGL 和 Vulkan 宿主 SHALL 支持在创建可见主窗口时请求初始最大化。请求生效时首次可见状态 SHALL 已是所在显示器可用工作区的系统最大化窗口，保留系统标题栏、任务栏的可用空间、还原、移动、调整大小及再次最大化能力。未请求时 SHALL 沿用原窗口化行为，隐藏窗口 SHALL 保持隐藏。尺寸校验仍适用于还原尺寸，原生创建错误 SHALL 按既有宿主失败及回滚合同报告。

首轮和后续输入发布 SHALL 分别提供当前实际客户区逻辑尺寸、帧缓冲像素尺寸与内容缩放。创建请求、桌面分辨率及上次停靠尺寸均不得替代实际观察。

#### Scenario: Observe the first visible state and restore the same window

- **WHEN** 宿主在带任务栏的显示器上以初始最大化请求创建可见窗口，用户还原、移动、缩放后再次最大化
- **THEN** 首显没有先出现普通尺寸窗口的过渡，窗口保持原生边框和系统操作，整个过程沿用同一窗口身份，各轮尺寸与缩放来自当时的窗口

#### Scenario: Start a windowed host after a maximized one

- **WHEN** 最大化宿主正常退出后，在同一进程创建未请求最大化的可见宿主，或创建隐藏宿主
- **THEN** 后继宿主按自己的可见性与窗口尺寸请求独立创建，初始最大化选择不会泄漏到下一次创建
