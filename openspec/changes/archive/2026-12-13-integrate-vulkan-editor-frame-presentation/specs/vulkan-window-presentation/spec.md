# Spec Delta

## ADDED Requirements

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
