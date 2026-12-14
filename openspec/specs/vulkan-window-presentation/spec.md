# vulkan-window-presentation Specification

## Purpose

规定 Physara 原生 Vulkan 窗口宿主如何取得、交接和归还交换链图像，在窗口变化、取消和失效时维持单次所有权，并以可核查的设备与呈现完成事实保护同步对象和窗口寿命。

## Requirements

### Requirement: Own the native Vulkan window without changing product readiness

Vulkan 原生宿主 SHALL 与现有宿主共用进程独占、主线程创建、所属线程操作、窗口身份、输入发布和有界诊断规则。宿主 SHALL 自行管理实例、窗口表面、逻辑设备及其队列、交换链和原生同步对象的寿命。原生就绪 SHALL 只表明可按窗口状态推进呈现协议，不得发布未实现的 RHI 设备、资源或产品就绪结果。Engine SHALL NOT 接收窗口取得凭据或原生类型。

#### Scenario: Create without an OpenGL context
- **WHEN** 在支持的环境显式创建可见或隐藏的原生 Vulkan 窗口
- **THEN** 可以观察窗口身份、逻辑和像素尺寸、缩放、最小化及关闭请求，创建不要求当前 GL context、默认帧缓冲或 WGL 交换区间，既有产品启动与 OpenGL 就绪检查保持原样

#### Scenario: Protect the live owner
- **WHEN** 另一宿主尝试占用同一进程，或在错误线程、重入期间、停止后发起不允许的操作
- **THEN** 在对应原生操作前明确拒绝，保留当前宿主的回调、窗口、同步义务和活动取得

#### Scenario: Roll back partial ownership
- **WHEN** 已创建窗口、表面或设备后，后续原生步骤失败
- **THEN** 保留首次失败的阶段、候选或已分配身份、原生结果和自持说明，清理错误另记，按依赖反序撤销本次持有，释放后允许新身份重试

### Requirement: Admit only a verifiable presentation path

窗口路径 SHALL 在同一候选和实际 surface 上满足已采纳的 Vulkan 设备与同族单队列条件，并验证实际启用的呈现同步及安全退休能力。每次建链 SHALL 按最新表面约束选择合法的像素范围、图像数、变换、合成方式与呈现模式。窗口图像 SHALL 满足单样本、单层、单级、R8G8B8A8_SRGB 与 SRGB_NONLINEAR 配对、颜色附件混合及双向传输。宿主 SHALL 记录请求、实际选择和可定位的拒因。

#### Scenario: Keep device qualification separate from window qualification
- **WHEN** 基础设备可用，但当前窗口不支持指定格式与用途，或只有扩展名而没有可启用并可观察的安全退休条件
- **THEN** 保留基础结果和该候选的窗口拒因，允许检查其他候选，不拼接能力、不自动切换后端，也不尝试无法安全收尾的呈现

#### Scenario: Respect the native negotiation result
- **WHEN** 表面限定尺寸或图像数范围，驱动返回的图像数量与所请求的最少数量不同
- **THEN** 只交付符合表面限制的实际尺寸及图像集合，按真实数量管理图像身份，呈现模式仅作为选定设置记录

### Requirement: Acquire exactly one current image under bounded backpressure

宿主 SHALL 使用有界槽和有限等待，按最新窗口像素事实取得图像。一次成功取得 SHALL 唯一关联宿主代、槽、交换链代、取得序号和原生返回的图像，至多存在一个未结束的 CPU 取得。成功取得后即使后续交付失败，宿主仍 SHALL 承担清理责任。Debug 与 Release SHALL 同样校验所有者、索引、代与阶段，禁止过期身份回绕生效。

#### Scenario: Suspend and resume from current window facts
- **WHEN** 窗口最小化或像素任一维为零，随后恢复并连续改变尺寸
- **THEN** 暂停时返回 Suspended，不创建零尺寸链或新取得，事件及关闭处理保持可用，恢复时按最新有效像素范围继续

#### Scenario: Retry without acquiring an image
- **WHEN** 对应槽或同步对象仍忙，或原生取得返回 NOT_READY 或 TIMEOUT
- **THEN** 返回 Retry，无新凭据、图像访问、提交或对未发信号的等待，不增设槽来绕过背压

#### Scenario: Refuse an invalid handoff without consuming the valid one
- **WHEN** 调用者使用越界槽、跨窗口或旧代凭据、错误阶段、重复结束或在活动取得期间再次取得
- **THEN** 返回明确拒因，不提交或归还错误图像，不改变合法取得的后续处理资格

#### Scenario: Distinguish acquisition results that require recreation
- **WHEN** 取得返回 OUT_OF_DATE 或 SUBOPTIMAL
- **THEN** 前者没有新图像和新等待义务，安排重建并返回 Retry，后者保留实际取得及其同步义务并标记待重建，先结束该次取得

### Requirement: Hand off one initialized image and its synchronization

每次取得的首次设备访问 SHALL 依赖本次 image-available 信号。宿主 SHALL 确保内容使用前已完整定义、队列访问与图像状态转换有序，并使正常呈现等待覆盖最后写入与交回 Present 状态的 render-finished 信号。呈现 SHALL 只引用本次取得对应的交换链代、图像与信号。提交接受、设备完成、呈现调用结果和呈现资源可退休 SHALL 分开记录。

#### Scenario: Submit and present a real initialized image
- **WHEN** 宿主在实际窗口上取得图像并完成最小颜色初始化提交
- **THEN** 同一队列上的有效提交产生可观察的完成值，只对相符的图像发起一次呈现，记录实际尝试和结果，成功返回不宣称 GPU 已完成或画面已经显示

#### Scenario: Distinguish image index from slot index
- **WHEN** 同一槽后续取得另一张图像，或之前的图像由不同槽再次取得
- **THEN** 按原生返回的图像确定状态与交接，槽的上次提交完成不能单独证明上次呈现等待的信号量可以重用

#### Scenario: Preserve accepted work across a failed present
- **WHEN** 本次图像的提交已被接受，随后呈现返回 SUBOPTIMAL、OUT_OF_DATE 或其他错误
- **THEN** 保留接受票据和实际原生结果，SUBOPTIMAL 记录可用但待重建，OUT_OF_DATE 不记成功并安排重建，按呈现操作是否入队分别保留或解除同步义务，不重复提交原工作

### Requirement: Discharge an unused acquisition without publishing a frame

未提交的取得被用户取消、准备失败、尺寸失效或关闭打断时，宿主 SHALL 接管并且仅消费一次取得信号，按已启用且可验证的原生协议归还对应图像。取消 SHALL 不依赖已退还的帧内存、不读取未定义或旧颜色、不确认产品帧成功。已提交工作 SHALL 保留正常提交与退休责任，禁止当作未提交取得再次取消。

#### Scenario: Cancel before any render work
- **WHEN** 首次取得或复用图像后，调用者在提交前取消并释放全部本帧 CPU 存储
- **THEN** 宿主独立完成取得等待与归还，不发布有效颜色或业务提交，安全结束后可再次取得，连续取消不会耗尽可用图像

#### Scenario: Fail while discharging an acquisition
- **WHEN** 取得成功但交接中断，或取消所需提交、完成观察或图像归还失败
- **THEN** 宿主保留已取得图像及未证实安全的对象，明确报告失败或待收拢，禁止按正常空闲状态复用，直到有合法退出依据

### Requirement: Recreate and retire swapchain generations by actual use

窗口像素变化和失配 SHALL 在取得边界合并处理，活动取得的责任 SHALL 留在原代。单独改变 View 尺寸 SHALL NOT 触发交换链重建。每代图像、命令与同步对象 SHALL 各自在最后一次设备访问完成且相关呈现引用满足安全释放条件后才允许相应复用或销毁。正常帧和重建 SHALL 维持有界占用，不以全设备空闲代替呈现完成依据。

#### Scenario: Drain a generation while presentation still holds resources
- **WHEN** 渲染完成值已达到，但关联呈现的安全释放条件未满足，此时连续收到重建或关闭请求
- **THEN** 保留仍被引用的对象，停止该代的新取得，允许有限重试及事件处理，证明安全后再回收，不随窗口变化累积无界旧代

#### Scenario: Recreate after a window change
- **WHEN** 旧代已收拢并有新的可用窗口范围
- **THEN** 复查表面与图像条件并以新代发布完整结果，即使尺寸恢复为原值也拒绝已失效凭据，单独调整离屏 View 不改变窗口代

#### Scenario: Reject an incomplete replacement
- **WHEN** 旧代已经停止取得而新链创建、图像枚举或配套对象准备失败
- **THEN** 不发布部分新代，不恢复已退休的旧链，准确报告原因并保留可依赖的清理路径

### Requirement: Stop and release the host without inventing completion

宿主 SHALL 在关闭时先停止新工作，处理活动取得、已接受提交及所有相关呈现引用，再按所有权反序释放。普通错误、验证失败、surface 丢失和确认的设备丢失 SHALL 保持可区分。失败提交 SHALL NOT 发布成功、推进有效历史或导致等待未被接受的完成值。原生结果和实际限制 SHALL 可在两种配置复核。

#### Scenario: Retry a pending shutdown and release only once
- **WHEN** 关闭遇到尚未完成的有效工作或呈现引用
- **THEN** 给出可重试状态并保留所属环境，确认安全后销毁一次，重复关闭无副作用，后续宿主不受旧宿主影响

#### Scenario: Stop a usable device after submission or surface failure
- **WHEN** 未确认设备丢失，但提交失败或 surface 丢失
- **THEN** 停止新工作，保留首错、既有有效票据和仍需履行的呈现责任，不凭错误严重度跳过收拢，也不等待失败编号

#### Scenario: Exit after confirmed device loss
- **WHEN** 取得、提交、呈现或回收明确返回设备丢失
- **THEN** 锁存失效并停止后续正常操作，沿失效设备的清理路径退出，不等待不可达的值、不伪造完成或透明重启

### Requirement: Expose the selected window's real rendering conditions

Vulkan 产品宿主 SHALL 以该窗口所属设备的实际启用能力、表面格式与有效像素范围支持编辑器查询。请求、确认的有效设置、暂不可用和明确不支持的能力 SHALL 可区分。窗口标题与输入沿用现有窗口身份及所有者规则。垂直同步 SHALL 按实际选定的呈现模式说明，不借用 OpenGL 的交换区间。无法兑现的更改 SHALL 保留原有效设置并给出原因，不影响独立有效的请求。

#### Scenario: Report the effective presentation policy

- **WHEN** 当前窗口使用 FIFO，用户修改标题并请求一个当前无法确认的关闭垂直同步设置
- **THEN** 标题按窗口实际确认结果更新，呈现模式仍为 FIFO，未满足的请求有独立原因。不得报告已切换为无同步模式或给出虚构的原生交换区间

#### Scenario: Apply the selected device limits

- **WHEN** 当前设备满足基础编辑器能力，但某个请求的格式、层数、着色写入或组合限制不能满足
- **THEN** 编辑器使用当前设备的限制拒绝或按已有约定降级该请求，保留具体原因，不混入其他候选或另一后端的能力

### Requirement: Authorize exactly one graphics submission for the acquired target

窗口图像的包装、附件或已关闭的命令列表 SHALL NOT 单独授予访问或提交权限。使用窗口图像的渲染工作 SHALL 与本次活动取得、所属设备、窗口代、原生图像和对应录制一致。只有经授权的有效图形批次才能消费本次取得。失败的预检 SHALL 不消耗同步对象、不遗留能被无关提交取走的授权，不破坏原取得的合法处理资格。

正常图或安全 UI 图 SHALL 通过一次实际的 Graphics 批次接受获得该图的 RHI 票据。取得等待 SHALL 覆盖首次布局转换及所有后续访问，呈现所等待的信号 SHALL 覆盖最终颜色、可选读回复制和交回 Present。该提交的窗口身份与 RHI 票据 SHALL 可核对。孤立清色、额外空提交或宿主内部序号不得替代该图的提交。取消的同步工作不得发布业务票据。

#### Scenario: Bind synchronization to the batch that wrote the image

- **WHEN** 在本次取得前后有不使用窗口的普通工作，随后提交实际合成到该图像的编辑器图并尝试再次提交同一录制
- **THEN** 只有该图批次等待本次取得并发出供呈现消费的信号。图、槽、读回及呈现记录能关联到同一接受事实，无关工作不消耗信号，重复提交不产生新的工作或等待

#### Scenario: Reject a stale or unrelated recording without stealing the acquisition

- **WHEN** 把前一次取得的录制、另一设备或图像的录制、没有匹配交接的列表用于当前窗口，或试图经普通提交绕过窗口授权
- **THEN** 在原生窗口访问或提交前拒绝相应操作，取得仍能由合法所有者处理。下一次离屏提交不携带本次等待或信号，过期录制不能随原图像再次取得而生效

#### Scenario: Close the uncertain interval after submission

- **WHEN** 提交被明确拒绝、返回值伴随 Fatal，或原生已接受后完成观察登记失败
- **THEN** 先核对本次错误和持久故障，均不凭返回数字发布有效帧。确认未发出且取得仍属宿主的工作按取消或退出协议处理。已接受或可能在途的访问继续保活并停止不安全复用，不重复消费取得、不等待失败编号

### Requirement: Reclaim product and presentation references by their actual last use

宿主 SHALL 区分图形工作及其引用的最后设备访问、取得与提交同步对象、呈现引擎对图像和等待信号的最后使用。图形票据完成可解除相应帧内占用。仍被任一合法借用、排队访问或呈现使用的对象 SHALL 继续保留。窗口变化或挂起后 SHALL 能回收已经安全的引用，不能要求先从待销毁的旧代再次成功取得才释放它们。正常帧及重建不得以全设备空闲或无界等待替代这些条件。

#### Scenario: Drain an obsolete generation without reacquiring its images

- **WHEN** 旧代仍有帧内附件引用和在途呈现，窗口缩至零再恢复，渲染完成先于呈现退休
- **THEN** 挂起期间不新增图像工作，输入和回收继续。符合条件的帧内引用可独立解除，剩余呈现对象仍保活。最后义务解除后允许按最新范围重建并成功呈现，期间无旧代覆盖、重复释放或无限等待

#### Scenario: Keep synchronous resize observations coherent

- **WHEN** 一次取得或呈现期间又收到新的 framebuffer 尺寸通知或仅发生 View 布局更改
- **THEN** 本次取得使用同一代的尺寸与图像事实，未提交的失效取得安全归还，已提交工作仍按原代结算。下一次取得合并最新窗口变化，仅改变 View 尺寸不重建交换链

### Requirement: Prefer eligible discrete GPUs for a Vulkan window

Vulkan 窗口宿主 SHALL 先尝试硬件独显，再尝试合格核显。组内按同一宿主可核实的高性能偏好从高到低尝试，优先级相同或无可靠组内次序时保留原枚举顺序。性能排序不得取代准入。各候选 SHALL 独立满足已有设备、队列、窗口及实际启用要求，CPU、软件或身份不明的实现不得替代合格硬件。

普通准入拒绝后 SHALL 释放该候选已取得的资源并继续尝试。设备或表面丢失仍按原有失效协议终止。诊断 SHALL 保留原枚举编号、实际尝试次序、拒因及最终设备身份。没有合格候选时显式 Vulkan 请求 SHALL 失败并报告首个实际拒因，不能切换到其他后端。

#### Scenario: Prefer a later discrete GPU when both GPUs qualify
- **WHEN** 同一窗口可由先枚举的核显和后枚举的独显分别完整支持
- **THEN** 选用独显，设备、队列和窗口回执都来自该独显。同组内选用性能优先级最高的合格设备，等优先级时取原枚举靠前者

#### Scenario: Use an eligible integrated GPU after ordinary rejections
- **WHEN** 没有独显，或全部独显因各自的普通能力缺项而被拒绝，核显独立满足同一窗口的全部要求
- **THEN** 选用合格核显，已尝试的失败候选有相应原因，核显不继承其他设备的启用状态或资源

#### Scenario: Reject Vulkan when no candidate qualifies
- **WHEN** 显式选择 Vulkan 且所有候选都缺少必要条件，即使 OpenGL 可用
- **THEN** 进程退出 1 并保留首个实际拒因与可用的原候选编号，无窗口工作采纳、无自动后端切换，清理后允许再次启动

#### Scenario: Retain original identities while trying faster devices first
- **WHEN** 候选原编号依次为 0 号核显、1 号较低优先级独显、2 号较高优先级独显，2 号在当前 surface 上不满足呈现条件，1 号合格
- **THEN** 先记录 2 号的原始拒因并归还其资源，再启用 1 号。就绪消息、逻辑设备、队列和交换链均对应 1 号，未尝试 0 号。若同次枚举无可靠组内次序，则先试 1 号

#### Scenario: Preserve a terminal loss during candidate admission
- **WHEN** 高优先级候选在准备时报告设备丢失或表面丢失，即使仍有可用候选
- **THEN** 终止本次启动，保留对应候选和原生失效原因，按已取得的所有权清理，不尝试下一张卡
