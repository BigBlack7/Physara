# editor-frame-graph Specification

## Purpose

规定编辑器产品帧如何将上传、诊断视口、UI 采样及窗口颜色纳入同一张渲染图，使消费者能够确定本帧读取的资源版本、实际执行的工作和提交后的结果，并在裁剪、尺寸变化及帧槽复用时保持身份和资源寿命正确。

## Requirements

### Requirement: Compose the product frame through one compiled graph

每个可渲染的产品帧 SHALL 从封存的 UI、当前 View 请求和宿主取得的窗口目标形成一张图。图 SHALL 声明实际纹理及缓冲上传、匹配的视口颜色生产、UI 采样、窗口颜色初始化与合成，并导出 UI 写入后的原窗口目标。Forward 视口 SHALL 在本图声明实际几何、深度、工作颜色和显示色的生产与消费。各读取 SHALL 指向对应生产版本及范围。构图和编译 SHALL 只形成 CPU 声明与计划，存活 Pass 的资源物化和命令由图执行阶段完成。

产品帧 SHALL 使用编译计划驱动 Graphics 录制。图尾交付的呈现输出 SHALL 对应本次取得的纹理和所选宿主的出口。OpenGL 保留 `ShaderResource`、窗口末端复制与交换。Vulkan 直接合成本次取得的窗口图像并交回 `Present`。Runtime 负责关闭列表并经宿主处理提交、呈现或取消。两者 SHALL 使用同一编辑器合成、稳定纹理身份及上传和资源池准入合同。窗口目标与可保留的 View 显示输出仍是独立资源。

#### Scenario: Present an editor frame with graph-produced diagnostic color

- **WHEN** 主视口可见、诊断颜色和字体需要上传，并取得合法窗口目标
- **THEN** 计划中上传先于对应采样，窗口底色先于 UI 合成，合成后导出原目标。执行并获有效提交后，窗口显示标识明确的诊断图和正确 UI 像素

#### Scenario: Export an initialized target from an empty UI draw set

- **WHEN** 已封存的有效帧没有普通 UI draw，且没有其它图内消费者
- **THEN** 图仍初始化并导出本次窗口颜色，无消费者的几何和纹理上传缺席，窗口可呈现约定底色

#### Scenario: Compose forward color into the acquired window target

- **WHEN** 同一帧需要初次场景上传，并有会实际绘制的 Viewport Image 和基础 UI 纹理
- **THEN** 场景的真实写入、索引绘制、预览转换和 UI 样本读位于同一图的生产/消费链，原窗口目标经有效回执后可按已有合同呈现

#### Scenario: Render a real scene and clipped UI on Vulkan

- **WHEN** 主 View 的非对称场景、字体、半透明图标及带非零索引和顶点偏移的裁剪绘制出现在有像素缩放的窗口中
- **THEN** 场景经真实图生产并按当前 token 采样。窗口像素符合左上原点、当前 viewport、裁剪、正面约定与直通 alpha 的线性混合，sRGB 只编码一次。裁剪外哨兵和场景方向正确，窗口图像未充当长期 View 纹理

### Requirement: Resolve UI tokens to exact frame-local texture versions

UI SHALL 保持会话和代可校验的稳定纹理 token。长期 View 条目只关联 View 身份和输出角色，驻留条目持有外部纹理及导入事实。当前帧绑定 SHALL 在本图内把实际 draw 使用的 token 映射到确切纹理版本及采样范围。GraphId 的寿命 SHALL 限于所属图和帧槽使用期。

同一 token 的重复引用 SHALL 共享本帧解析结果。同一外部对象的多个 token SHALL 共享规范导入身份，并消费本帧更新产生的正确版本。UI 的实际纹理、视图和绑定 SHALL 由当前 Pass 的已声明权限解析。非基础图像的无效 token 或缺失 View 输出 SHALL 沿已有诊断占位合同处理，占位本身的上传及采样也进入图。实际 draw 必需的基础字体无法准备时 SHALL 按既有合同返回失败。

#### Scenario: Sample an updated texture through repeated or aliased tokens

- **WHEN** 多条普通 draw 使用同一 token，或两个有效 token 指向同一驻留纹理，且该纹理本帧有一次更新
- **THEN** 图中只有一份规范资源身份，所有相关 draw 采样同一更新后版本，各自的裁剪和几何顺序保持，更新只执行一次

#### Scenario: Resolve a newly produced view color during execution

- **WHEN** UI 在构图时引用本帧新声明且尚未物化的测试图或 Forward 显示色
- **THEN** 封存的绑定保存本图版本，构图无需实际颜色纹理或其采样 BindingSet，UI 执行阶段从已授权资源取得实际颜色并采样

#### Scenario: Diagnose a stale token and reject an old frame binding

- **WHEN** 当前非基础图像 draw 含过期会话或代的 token，或调用者尝试在后继图中消费先前帧的绑定
- **THEN** 过期 token 解析为带原因的占位，先前帧绑定被拒绝且不会访问后继图中碰巧同索引的资源

### Requirement: Cull unused editor producers from actual UI reads

UI 的资源读取集合 SHALL 由会实际绘制的普通命令确定，空裁剪和 reset-state 命令不产生纹理采样。隐藏或全裁剪且无其它消费者的视口生产，以及没有存活消费者的普通上传 SHALL 被裁剪或省去声明。未消费分支的图物理资源不得物化，其绘制和上传不得执行。保留为 View 或驻留纹理的输出 SHALL 只在本帧实际消费需要该版本时成为外部导出。

同一图版本只要仍有合法 Image 消费者，相关生产者 SHALL 保持存活。隐藏和恢复视口 SHALL 沿用逻辑身份，恢复帧以当前布局与 View 请求解析输出。

#### Scenario: Hide or fully clip the only diagnostic consumer

- **WHEN** 诊断视口隐藏，或其全部 Image 命令的像素裁剪为空，且其它 UI 正常可见
- **THEN** 其它面板继续呈现，诊断分支没有原生分配和上传，View 有效设置保持最后接受值

#### Scenario: Keep a producer for a remaining Image reference

- **WHEN** 同一候选视口颜色被多个 Image 引用，其中一条被裁剪而另一条实际绘制
- **THEN** 生产者保留且只执行一次，存活 Image 采样本帧版本，重复引用不形成多份资源或上传

#### Scenario: Cull forward work when its last viewport consumer disappears

- **WHEN** 静态场景是唯一候选视口的来源，该 Image 被隐藏或完全裁剪且没有其它图内消费者
- **THEN** 场景分支未物化图附件、未发 Draw 或上传，场景版本和 View 请求均未确认，其他 UI 可继续呈现

### Requirement: Admit the uploads that will actually execute

帧准备 SHALL 根据存活计划中实际上传的大小、次序及列表参数核对现有上传容量，并独立持有执行需要的字节。上传准入与实际命令 SHALL 使用一致的工作集合，涵盖保留的场景和 UI 上传。被裁剪的上传不得占用本次 GPU 上传额度或变为已确认内容。

场景或诊断颜色暂时无法纳入共享上传容量时，准备 SHALL 沿既有 UI 优先行为选择带原因的占位并重新确定完整正常帧的依赖与预算。确定超出本 profile 硬限制的场景候选 SHALL 报告具体拒绝原因。基础 UI 仍等待容量时 SHALL 在开放列表前归还本次呈现取得，保持待处理请求，继续输入与退休推进。

#### Scenario: Exclude a culled texture request from upload admission

- **WHEN** 合法纹理上传请求已规划，但它的结果在最终图中没有存活消费者
- **THEN** 本次准入和命令均不包含该上传，请求保持待处理，其后真正被 UI 消费时才进入新的准入和执行

#### Scenario: Preserve UI priority under upload backpressure

- **WHEN** 加入场景或诊断上传将超出当前共享上传额度，而使用占位的基础 UI 可以纳入
- **THEN** 当前帧呈现带等待原因的 UI，预算与最终执行计划一致，View 保留最后有效设置。若基础 UI 也等待容量，本轮没有新 Graphics 录制

### Requirement: Publish only accepted graph outputs

图执行成功 SHALL 交付所请求的版本和实际对象。场景与 UI 上传确认及 View 有效比例、尺寸和颜色代发布 SHALL 同时满足对应工作实际执行、当前图完整成功，以及本次宿主回执接受完整有效颜色。提交票据、帧槽、录制和准备值 SHALL 属于同一次工作。测试图与安全 UI 的 `NoSceneOutputs` 语义保持实际场景渲染记录。匹配的 Forward 预览获接受时 SHALL 确认本次场景、相机和布局，供该次输出的图像映射消费。

编辑合成被实际采样且其输入是当前正常主 View 物理颜色时，SHALL 视为对该物理颜色的实际消费。View SHALL 以本图确切物理颜色版本发布有效状态及可保留的输出。编辑合成色只属于当前图 UI。相机、深度和时域历史的配对继续使用自身的实际生产版本和本次正常接受回执。

构图、编译、执行、关闭或提交失败 SHALL 保留原始诊断, 结束该候选的 CPU 请求借用, 并阻止该候选成功输出发布。尚未发出命令时按安全 fallback 或归还取得的合同处理。已经发出的工作 SHALL 沿前缀提交或受控退出责任保活，失败目标不得进入有效颜色复制和交换。Vulkan 仅录制且确认未送至队列的失败工作 SHALL 撤销本次录制及其候选，合法归还取得。进入执行后同轮不得再尝试安全图。业务发布前 SHALL 检查本次错误、持久 Fatal、有效颜色与对应的真实接受事实。后续呈现结果独立于已接受的输出发布。

独立安全 UI 图成功 SHALL 只确认自身实际执行且获匹配有效回执的 UI 上传。失败主图中的上传、候选 View 及读回 SHALL 不借用 fallback 的成功票据发布。安全图重复显示旧输出时 SHALL 保持原 View 有效比例、尺寸和颜色代, 不轮转场景历史。未执行、被裁剪或失败的 UI 或场景请求 SHALL 保留可重试数据和未确认状态，本轮 UI 元数据借用 SHALL 在下一次 UI 帧前结束。

#### Scenario: Accept a sampled view version with its matching submission

- **WHEN** 当前请求对应的视口版本实际被 UI 采样，图及关闭成功，宿主接受完整有效颜色
- **THEN** View 发布对应比例、像素范围及颜色代，相关已执行上传可确认，Forward 预览确认该次实际渲染记录，诊断图沿 `NoSceneOutputs` 合同处理，后续交换状态单独报告

#### Scenario: Preserve pending state when graph work fails

- **WHEN** 某图候选在命令发出前失败, 或已发上传后发生执行错误并只获得前缀票据
- **THEN** 该候选不发布有效颜色、上传完成或 View 有效设置, 首错可定位; 无命令候选结束后才可独立 fallback 或取消取得, 已发前缀及引用按真实完成或受控退出收拢

#### Scenario: Confirm retried UI work only from the successful fallback

- **WHEN** 主图取消后一个 UI 更新在安全图中重新准备并实际执行, 另一个请求未被安全图消费, 且安全图完整获接受
- **THEN** 只有安全图实际完成的更新被确认, 未消费请求仍待处理, 主图候选 View 和读回没有成功结果, 旧 View 输出和有效设置保持原值

#### Scenario: Accept the clean view through an overlay consumer

- **WHEN** 正常图先消费当前 View 的物理显示色以生成叠加，UI 从同图采样编辑合成色，且提交获接受
- **THEN** 窗口显示叠加，View 的保留色是对应的物理版本，TAA 和 SSR 各自发布其现有生产出口及配对深度。按原输入和 Shader 代比较时，叠加仅改变编辑器像素

#### Scenario: Discard an unsubmitted failed recording

- **WHEN** Vulkan 图已录制部分上传或绘制，随后执行或图尾失败，可确认没有队列访问
- **THEN** 不向队列发送失败图，不拼接另一张 UI 图，不确认上传、View、历史、拾取或截图。释放不再借用的录制占用，宿主仅处理本次取得的归还。可恢复错误后下一轮可重新准备

#### Scenario: Distinguish an accepted scene from its later presentation

- **WHEN** 有效场景图和对应上传已获可信票据，随后 Vulkan 呈现报告过期，下一轮仅安全 UI 图可用
- **THEN** 已接受 View、历史、上传和查询保持其原身份，前次呈现不记成功。安全图只确认自身工作，采样仍有效的旧代或显示原因明确的占位，不再次轮转场景历史

### Requirement: Retain frame bindings and resource generations until safe reuse

帧槽 SHALL 有界持有当前图的绑定、封存几何和上传数据。Pass 延迟使用的值及 CPU 载荷 SHALL 在消费期间有效，纹理请求元数据借用 SHALL 在下一次 UI 帧推进前通过确认或取消结束。GPU 使用的纹理、绑定及目标代 SHALL 至少保留至覆盖相应访问的真实完成。

逻辑 View 和 UI token SHALL 跨 resize 保持稳定。新帧可选择新颜色代，仍在途的工作继续使用原代。帧槽重新准备 SHALL 先取得真实安全复用证明，再销毁或清理旧图绑定并开始新图代，正常帧沿现有有界背压运行。

设备级图池 SHALL 为正常图和独立安全 UI 图提供相同的预算和首用合同。Runtime SHALL 在开放录制前依据各自的存活物理计划准入，区分计划硬超限、在途容量等待和有效外部持有占据的容量。主图无法准入时，只有重新声明并通过准入的独立安全 UI 图才可执行。安全图仍无法准入时 SHALL 归还取得并沿有界事件及退休流程继续，保持最初原因。执行中途失败按已发工作与未提交录制的实际边界处理。

View 的已接受输出和长期 UI 纹理 SHALL 持有对应的真实存储及跨帧入口事实。安全 UI SHALL 对旧输出重新声明采样，按实际使用更新最后一次访问的寿命。后继正常图 SHALL 为新请求使用自己的有效输出代。旧代仍可被合法读取时，新候选 SHALL 不覆写其受保留内容，即便描述和尺寸相同。窗口目标代由宿主管理，窗口图像不进入图池。每个帧槽 SHALL 按覆盖自身工作的真实完成证明解除引用。窗口图像下标和槽号不得互相替代。

#### Scenario: Resize while a previous binding remains in flight

- **WHEN** 先前提交仍持有视口颜色和 UI 绑定，当前布局或窗口尺寸要求新的目标代
- **THEN** 新帧的稳定 token 解析到正确的新输出，原提交继续引用旧对象，视口和窗口各按自身尺寸换代，真实完成后旧引用可退休

#### Scenario: Reuse a slot only after its submission completes

- **WHEN** 全部槽仍在途，随后某槽获得真实完成证明
- **THEN** 待完成期间输入和回收继续，槽存储及绑定保持有效，安全取得后旧帧数据被清理并建立新图代，旧准备值不能消费新帧内容

#### Scenario: Keep the accepted viewport while a new graph waits for pool capacity

- **WHEN** 新尺寸或格式的正常图受在途占用而未准入，上次接受的 View 输出在同一设备上仍可读，基础 UI 计划在现有容量内
- **THEN** 原计划没有开始录制。独立安全 UI 图实际采样旧代或按合同使用占位，保留请求原因及先前有效值。容量释放后可重试匹配候选，稳定 token 只在各图内解析自己的版本

#### Scenario: Cancel cleanly when even the safe graph cannot fit

- **WHEN** 可恢复容量压力仍阻止独立安全 UI 图准入
- **THEN** 归还本轮取得，没有新录制、无界重试或无效颜色提交。输入和退休继续推进，前一接受代与其资源依赖保持有效

#### Scenario: Keep the frame slots independent of window image rotation

- **WHEN** 三个帧槽已有在途工作，窗口图像取得顺序与槽轮转不相同，随后有一槽完成并发生窗口重建
- **THEN** 忙时保持有限等待、事件处理及退休，不另建槽。已完成槽可释放旧图和窗口引用，其他槽的绑定及上传仍有效。重建后稳定纹理身份解析为当前版本，不再引用旧窗口图像

### Requirement: Classify frame failures with owned diagnostics

产品帧 SHALL 区分准备、主图声明/编译、执行、关闭、呈现交接和提交失败, 并区分可恢复取消、上传等待与必须停止渲染的结果。每次失败 SHALL 保留拥有型有界诊断, 包含首个失败阶段和已有的 Pass、资源或 RHI 操作定位。图或帧内存储销毁后诊断仍可读。后续 fallback 或清理错误 SHALL 作为附加原因记录, 不覆盖主错。

可恢复帧错误 SHALL 继续事件处理、有限等待与非阻塞退休。已启动的编辑器在下一次可以成功合成的 UI 中 SHALL 显示最近失败及恢复状态; 当前 fallback 可以显示通用旧输出/缺失输出标识, 详细错误最迟进入下一次可绘制的面板。状态存储 SHALL 有界, 无需保留每帧错误对象。准备失败的原候选 SHALL 始终保持失败, 后续尝试的诊断起点不得把原候选改记成功。

#### Scenario: Reject ordinary UI preparation without losing the acquisition

- **WHEN** 已完成基础 UI 初始化的会话在本轮 UI 准备中发生普通错误, 且尚未开放即时列表
- **THEN** 本轮准备被取消, 呈现取得被正确归还, 没有新录制、复制或交换; 请求保留待重试, 事件和后续安全帧继续, 错误阶段可观察

#### Scenario: Preserve the primary graph error after fallback also fails

- **WHEN** 主图编译失败后安全 UI 图准备或编译也失败, 随后两张候选图和帧内数据被释放
- **THEN** 首个图错误仍有完整的有界定位, fallback 失败作为附加原因, 下一次可绘制 UI 能解释本次未呈现的原因

#### Scenario: Keep a failed candidate failed across diagnostic scopes

- **WHEN** 主候选已记录失败, 随后独立 fallback 的准备和执行未产生新错误
- **THEN** 主候选仍不可发布输出, fallback 按自己的完整准备/执行结果决定资格, 两者的结果不因重新取样诊断而混同

### Requirement: Compile an independent safe UI fallback before recording

主图声明、封存、编译或图池准入失败且尚未开放即时列表, 已验证的基础 UI 程序仍可用、必需字体能够满足本次 UI 消费且没有 Fatal 时, 产品帧 SHALL 至多尝试一张独立的安全 UI 图。失败图及其帧内资源绑定 SHALL 结束后再建立新图身份与准备值。安全图 SHALL 使用同次合法呈现取得, 初始化并合成其窗口颜色, 沿相同的上传准入、图编译、图池准入、执行与宿主呈现合同运行。

安全图 SHALL 仅包含窗口初始化、必需 UI 上传和合成、合法驻留 UI 读取及同一 View 上次接受输出的显式读取; 不包含失败的诊断/场景生产分支或其读回与历史导出。旧输出 SHALL 具有有效内容、明确状态与独立寿命, 且未被失败候选覆写。无有效旧输出时 SHALL 显示带原因的占位。安全图的结果 SHALL 具有 `NoSceneOutputs` 语义。

安全图准备、编译或硬容量校验失败 SHALL 取消本次取得, 不递归 fallback。普通上传或图池容量等待 SHALL 归还取得并等待后续安全尝试。只要一次图执行已经开始, 即使在首次资源/recipe 创建处失败且尚无 Draw, 本轮也 SHALL NOT 拼接安全图, 而应按执行失败协议处理已开放录制。

#### Scenario: Replace a rejected main graph with a safe UI graph

- **WHEN** 主图被编译器拒绝, 同一 View 存在上次有效输出, 当前尚未开放列表
- **THEN** 失败主图没有执行上传或绘制命令, 新图只导入旧输出并合成 UI, 使用独立图代和新帧内绑定, 主图失败分支及其读回不执行

#### Scenario: Recover before any view output has been accepted

- **WHEN** 首次正常图失败, 没有可导入的已接受 View 输出, 基础 UI 可完成准备和上传
- **THEN** 安全图呈现明确缺失状态和编辑器界面, 不访问空或未初始化的旧纹理, 不伪造场景历史或有效 View 设置

#### Scenario: Cancel a failed fallback without another retry in the same acquisition

- **WHEN** 独立安全图准备、编译失败或其所需上传超过硬上限
- **THEN** 本次取得结束且无录制或交换, 不再生成另一张恢复图, 请求保持未确认, 后续事件和合法新帧仍可继续

#### Scenario: Refuse fallback after execution has started

- **WHEN** 正常图或安全图在首次物化、附件/绑定 recipe 或后续 Pass 执行时失败
- **THEN** 后续 Pass 和图尾成功发布停止, 本轮不执行另一张图, 窗口目标不获得复制或交换资格, 录制及可能已发前缀按真实提交或受控退出收拢

### Requirement: Latch fatal graphics diagnostics before further frame work

宿主已有消息入口 SHALL 在收到 Fatal 时锁存停止新渲染, 不依赖日志写入、字符串匹配或短期诊断作用域。Runtime SHALL 在每个可能产生图形诊断的准备阶段返回后检查该事实, 包括 UI、图消费者准备及 fallback 准备, 并在开放列表和发布结果前再次守住对应边界。Fatal SHALL 禁止继续准备、fallback、执行、成功发布和交换, 只允许符合原生设备健康状态的收拢。

Fatal 与 context/device 是否仍可用 SHALL 分别记录。原生环境仍可用时, 已发工作沿有效 fence 或仅限退出边界的收拢协议保活; 已确认失效时 SHALL 不再发原生命令或等待失败票据。普通 Error SHALL 使对应尝试失败, 不自动设置 Fatal。

#### Scenario: Stop after a late preparation producer reports Fatal

- **WHEN** UI 或图消费者的准备在先前准备成功后报告 Fatal
- **THEN** 不再编译或执行该候选, 不进入 fallback 或开放列表, 当前取得和已创建引用有明确退出 owner, 之前在途工作仍按适用关闭协议收拢

#### Scenario: Stop when fallback preparation reports Fatal

- **WHEN** 主图尚未执行, 安全图准备期间报告 Fatal
- **THEN** 不继续安全图执行或下一帧准备, 保留主图首错及 Fatal 原因, 不发布颜色、上传完成或历史

#### Scenario: Distinguish a fatal latch from native context loss

- **WHEN** Fatal 到达时已有先前在途工作, 后端分别处于仍可用和已确认失效的状态
- **THEN** 前者完成合法的退出收拢后释放依赖, 后者只走失效退出且不等待失败编号; 两者均不伪造完成或清除停止事实

### Requirement: Execute and publish independent offscreen view outputs

Runtime SHALL 在同一正常产品图中声明存活的主视口与附加离屏 View 生产者，并按各自实际消费决定活性。主视口的显示版本 SHALL 沿现有 UI 采样合同交付。显式离屏消费者 SHALL 声明所需 View 的确切显示色出口，并从本图执行结果取得对应对象。各路颜色和设置 SHALL 按 View 身份、当前请求和独立输出代交付。普通离屏输出 SHALL 使用既有外部着色读交接，窗口目标的呈现交接仍归宿主。

只有本轮实际被消费或显式导出、其生产已完整执行、且同图获得可靠的正常提交回执的 View SHALL 确认对应输出和有效状态。未准备、裁剪或失败的路 SHALL 保留自身最近已接受输出和可辨认的当前状态。正常图整体失败时 SHALL 沿既有安全 UI、前缀提交及退出合同处理。已发工作引用的旧输出 SHALL 由真实完成机制保活。

#### Scenario: Accept two distinct offscreen images from one graph submission

- **WHEN** 当前主视口被 UI 实际采样，且同一 Scene 的附加 View 以另一相机、尺寸或曝光显式导出
- **THEN** 一次正常图与提交交付两份匹配各自请求的颜色资源和输出代，主视口仍采样自己的颜色，两个 View 分别更新各自的有效设置

#### Scenario: Keep a live export when another view loses its consumer

- **WHEN** 两个 View 曾被接受，后续主视口图像被全裁剪且失去最后一个消费者，同时附加离屏出口仍被请求
- **THEN** 主视口分支未物化且保留原有效输出，附加 View 的导出及其真实消费的共享生产者继续执行，成功回执只推进符合确认条件的 View

### Requirement: Freeze a ready Shader generation before composing scene work

产品帧 SHALL 在声明正常图前固定可执行 Shader 代、各 View 已就绪计划及其绑定和资源代。帧内各消费路径 SHALL 使用相同的世代事实。因请求等待或准备失败而缺少已就绪计划时，帧 SHALL 使用仍合法的旧计划、上次接受的输出或带原因的占位，保持请求与有效结果可区分。安全 UI SHALL 能使用其已准备的基础程序独立合成。

Shader 代发布和 View 输出确认 SHALL 是独立事实。只有该 View 的匹配版本被正常图实际消费且相关 Graphics 提交获得接受，才确认新代对应的有效 View 结果。过期请求、失败前缀、安全 UI 和已经发布但尚未被匹配提交使用的 Shader 代 SHALL 保留上一有效 View 结果及其来源。

#### Scenario: Keep a compatible viewport while new preparation is unavailable

- **WHEN** 主视图请求需要新 Pipeline 的配置，该候选仍 Pending 或 Failed，已有一个可采样的 View 输出
- **THEN** 本轮图选择已就绪的正常计划或显式续用旧输出。当前请求及原因可见，旧输出的代和接受票据保持可追溯

#### Scenario: Confirm a new generation only through its actual submitted frames

- **WHEN** 新代已在帧边界激活，正常图已准备主视图及离屏结果，但一个出口未参与本次实际接受的工作
- **THEN** 仅与实际有效输出和接受提交匹配的 View 更新确认。另一 View 保留上次确认，安全 UI 同样可以继续消费合法旧输出

### Requirement: Compose editor overlays from matched graph outputs

编辑叠加已开启、主视口实际消费普通受光图像且配对输入可用时，Editor SHALL 在同一正常图内声明需要的编辑叠加生产者。其读取 SHALL 指向本次同一 View 的实际物理显示色、配对的只读 SceneDepth 和所需的当前帧资源。编辑合成色 SHALL 供本图 UI 采样。物理显示色与编辑合成色 SHALL 各有明确版本。图内版本与绘制资源 SHALL 沿现有帧槽、准入和提交寿命管理。附加离屏 View 与类型化物理预览各消费原有生产角色。

关闭编辑叠加、视口隐藏、全裁剪、显示材质或阴影诊断、测试图、占位以及安全 UI 时，编辑叠加 SHALL 缺席，不产生该分支专用的绘制、上传、轮廓目标与图标候选。用户主动关闭 SHALL 不报告叠加故障。合格的普通受光点击仍可按需产生独立几何拾取。选择、图例和叠加开关 SHALL 不写入场景 HDR、深度、时域历史或干净 ViewOutput。窗口输出只包含实际交付的界面与编辑标记。叠加独有的准备未就绪或其存活工作单独超出额度时，准备 SHALL 给出原因，并在开放录制前选择无该叠加的正常候选，只在其余图工作完整有效时交付当前物理颜色。编译、执行及提交的通用失败继续按既有安全 UI 和前缀收拢合同处理。叠加读取和写入 SHALL 使用公开 RHI 及图的声明权限。

#### Scenario: Keep a peer view when the main viewport loses its consumer

- **WHEN** 普通主 View 有叠加需求，面板随后隐藏或完全裁剪，且同场景的另一离屏 View 仍有实际导出请求
- **THEN** 主路叠加的目标、上传和 Draw 都没有实际工作，另一 View 仍按自己的相机、布局和提交结果交付物理显示色

#### Scenario: Recover from a missing overlay program or excess overlay budget

- **WHEN** 当前主视口拥有可交付的正常图，只有叠加子图的程序或资源准入暂不可用，之后恢复
- **THEN** 不可用期间以自己的读写关系交付正常场景色并报告叠加原因。条件恢复时使用同一 token 采样本帧匹配的编辑合成色，其他 View 和时域生产身份继续沿原合同确认

#### Scenario: Keep available physical work when editor costs cross a budget

- **WHEN** 普通主 View 及其现有读者可交付，合入存活的编辑叠加后才超过共享上传或单 View 附件额度
- **THEN** 省去该编辑工作并报告原因，保留原有物理效果、存活预览和附加 View。只有手柄几何超过 UI 额度时，普通 UI 及正常视口继续提交，该次图像只确认实际交付的输入资格

#### Scenario: Rebuild the same sealed UI without upload-limited gizmo geometry

- **WHEN** 已封存普通 UI 可与物理视口及其读者一起准入，合入手柄的顶点及索引才超过设备上传容量
- **THEN** 同一封存帧可省去手柄几何与绘制后重新准入，实际提交确认普通 UI、正常视口和原有物理读者。该次票据携带手柄省略原因，恢复绘制以前的票据不授予新按下资格

#### Scenario: Remove only the optional work in a clean viewport

- **WHEN** 同一有效场景、取景、采样和画质下关闭编辑叠加，随后在普通受光图点击模型，再进入阴影诊断
- **THEN** 关闭叠加时普通颜色继续被采样，编辑标记没有新增工作，点击仍有匹配的几何拾取和单像素复制。阴影诊断不触发拾取。干净视图和独立出口不混入编辑器内容

#### Scenario: Keep a delivered gizmo distinct from a delivered icon overlay

- **WHEN** 叠加已开启，但同轮图在录制前因预算只省去图标合成或只省去手柄，随后恢复
- **THEN** 原因与实际缺少的部分对应，仍可交付的部分保持原合同。未呈现的图标不拦截几何，未呈现的手柄不能启动拖拽，恢复后各自按新图重新获得资格

### Requirement: Schedule picking as a bounded normal graph readback

正常主 View 的合格请求 SHALL 按需声明图内 ID 光栅生产者及显式单像素 Copy→Staging 消费者。ID 与复制 SHALL 使用同图匹配的 View、几何、相机和布局，图标确认读取该图的配对代表深度。仅拾取所需的附件、程序、上传和复制 SHALL 受现有图准入与真实存活工作的额度约束。空闲、诊断、旧输出安全 UI 和无主视口消费者的图中 SHALL 缺席拾取工作。

在途 staging、查询和捕获表 SHALL 有明确容量。全部在途位置忙或正常分帧原生准备尚未覆盖本次拾取所需的所有程序变体时，SHALL 最多保留仍有效的最新未提交点击。等待期间主色继续交付，界面标明正在拾取。后续按原额度非阻塞推进，全部就绪且来源仍匹配才生产 ID 和一次复制。发生程序拒绝、覆盖不配对或硬容量失败时 SHALL 终止该请求并保留选择。仅拾取的准备或硬容量拒绝 SHALL 有可定位原因，并在录制前以普通图候选保留其余合格输出。实际执行、提交或设备失败 SHALL 沿帧失败及资源退休合同处理。

#### Scenario: Keep the pick branch live only for the matching request

- **WHEN** 相同场景先运行空闲帧，再接受合格点击，随后主视口隐藏而离屏 View 继续渲染
- **THEN** 只有点击对应的正常主 View 图具备存活的 ID 与单像素复制，离屏 View 和普通合成继续交付各自输出

#### Scenario: Continue without an unavailable optional pick producer

- **WHEN** 拾取专用程序被拒绝、覆盖不匹配或实际准备超过拾取专用硬预算，其它主 View 和窗口资源有效
- **THEN** 该请求以可诊断失败收束，正常候选仍能提交物理色和其它已获准的图工作

#### Scenario: Preserve a cold click across bounded preparation

- **WHEN** 一次合格点击需要多种顶点布局、绕序或图标程序，当轮原生准备额度只能完成其中一部分
- **THEN** 普通视口正常提交，未就绪时不声明拾取复制。同取景连续帧可继续准备，全部就绪后仅为原点击提交一次复制。新点击、改选、冻结或图像映射失效立即撤销旧需求

### Requirement: Complete and retire exactly the submitted pick readback

运行时 SHALL 在成功执行图内像素复制、关闭录制并取得接受该次复制的非零提交票据之后捕获该提交的 EventQuery。运行时 SHALL 等待后续轮的非阻塞 Poll 确认该票据完成，再映射该次 staging，按返回的真实行跨度取得已复制的整数并结束映射。有效查询未完成 SHALL 保持 `Pending`。缺少复制、有效提交或查询关联，或实际 Poll、Map 与 Unmap 出错，SHALL 结束受影响的结果交付并报告失败。

取消或取代 SHALL 立即撤销选择结果的消费资格。已发复制、图资源和 staging SHALL 继续由原提交及已有退休机制保护，实际安全后才复用。没有有效票据的已发前缀 SHALL 沿受控退出处理。正常拾取过程 SHALL 只使用非阻塞轮询，窗口暂停与退出遵循既有宿主寿命合同。

#### Scenario: Poll a delayed completion without observing another result

- **WHEN** 复制已经接受而查询在后续轮暂未 ready，同一 Graphics 队列继续接受正常帧
- **THEN** 查询持续指向原提交，早期保持 `Pending` 且无 Map，实际完成后只借用与该复制对应的像素一次

#### Scenario: Supersede a request while its copy still owns the slot

- **WHEN** 旧点击的复制仍在途，用户发出更新点击且读回位置用尽
- **THEN** 旧结果失去消费资格，staging 仍受在途保护，仅保留最新有效意图并在安全复用后继续

#### Scenario: Refuse a failed copy or a rejected graph submission

- **WHEN** 正常图已经发出部分工作，但复制、录制恢复或提交失败，后续安全图仍可能获得一个有效票据
- **THEN** 拾取无法借用安全图票据交付旧数据，已发前缀的退休和受影响请求的失败各自完成

### Requirement: Route screenshot copy to the live producer of the requested color

正常产品图 SHALL 只为已准入的截图，在对应实际生产版本上声明明确的 `CopySource` 读取及有根 Copy→Read staging Pass。`SceneHDR` 的来源是当前主 View 的场景合成色及其渲染矩形，`ViewOutput` 的来源是同图交付的干净显示色画布，`FrameOutput` 的来源是正常 UI 合成写入后的本次取得颜色。图 SHALL 在窗口交接时仍满足呈现源终态。每笔复制 SHALL 使用该版本的合法子资源、物理像素范围和同格式 staging。空闲帧 SHALL 缺席截图的 GPU 资源准备及图工作。

主 View 截图 SHALL 使用当前正常主 View 已有的存活生产者。诊断图、上次留存的画面、独立离屏 View 和应急安全 UI 的票据均无新主 View 截图资格。窗口截图 SHALL 只以当前正常图实际完成的 UI 合成作为来源。截图来源的选择 SHALL 随本次候选一起封存，录制前重建时重新匹配其资格。

对 `FrameOutput`，仍含触发截图的 File 下拉、截图子菜单或其附属提示的窗口合成 SHALL 暂无取源资格。同次取得的候选重建也须遵守该限制。暂缺合格合成时 SHALL 保留仍有效的请求，不为它发出复制，不阻塞其它可准入的读回或正常绘制。后续符合条件的正常窗口合成 SHALL 按原调度规则交付完整图像，禁止擦除已画的 UI 或以视口色代替。硬拒绝、目标失效、已发复制与文件提交仍按各自原有条件结算。

#### Scenario: Retain the exact copy and its producer on demand
- **WHEN** 同一固定场景先运行空闲帧，再分别请求 SceneHDR、ViewOutput 与 FrameOutput
- **THEN** 空闲帧没有截图复制，捕获帧只增加相应版本的复制，三次分别排在实际场景合成、干净显示色和 UI 合成的生产者之后，窗口颜色仍满足本次呈现交接

#### Scenario: Skip an obstructed window while keeping another producer eligible

- **WHEN** 最早的窗口请求遇到仍绘制触发菜单的正常图，同次取得重建候选，另有一笔来源合格且有额度的视口截图
- **THEN** 这些候选均不复制被遮挡的窗口。视口可独立从干净显示色复制。窗口请求保持原编号，直到后续无触发菜单的正常合成可准入，再按该合成自己的接受票据完成

#### Scenario: Separate a temporary menu wait from a hard window rejection

- **WHEN** 排队中的窗口截图先经历无呈现槽的一轮，随后仅有硬拒绝后的安全 UI，另一笔窗口截图已在更早的合格帧完成复制提交
- **THEN** 无呈现槽不产生可用颜色。仍待取源的一笔按硬拒绝报告原因并释放名额。已发复制继续依原票据和文件资格结算，安全 UI 不提供替代票据

### Requirement: Admit screenshot work separately from required frame work

产品 SHALL 对截图请求、在途 staging 和 EventQuery、拥有型像素及交付作业设置有限容量。可恢复的截图专属准备或硬容量拒绝 SHALL 在开放录制前撤去该截图并给出原因，同一次取得的正常帧候选仍可提交其余合格工作。可用额度暂被旧请求占用时，既有端点 SHALL 仍归原请求和退休条件所有，新请求只在有效且有额度时受理或调度。正常帧 SHALL 继续推进，无同步等待截图额度。

#### Scenario: Reject optional screenshot work before recording
- **WHEN** 截图专用 staging 或图准入可恢复地拒绝，当次正常 View、UI 和拾取仍满足各自的准入条件
- **THEN** 该截图得到明确结果，现有正常工作仍按本次实际图和票据处理，录制只执行所选候选

#### Scenario: Submit a UI-only frame after rejecting a window capture
- **WHEN** 一张只有正常 UI 的候选在录制前拒绝窗口截图的单图容量或 staging 申请
- **THEN** 截图收到明确失败且没有复制，同一次取得仍可提交正常 UI。在尺寸或额度恢复后可正常截图

#### Scenario: Retain an eligible capture when another consumer rejects the candidate
- **WHEN** 含截图的候选图拒绝准入，去掉截图后同一候选的其它工作仍无法准入
- **THEN** 原截图请求保留身份和排队资格，可在后继合格正常图获得其实际复制票据

#### Scenario: Schedule the oldest admissible capture
- **WHEN** 在途读回或编码占用预算，较早请求暂时放不下，而较晚请求具有合格来源且可准入
- **THEN** 本图可录制较晚请求的复制，较早请求保持身份与排队资格，额度可用后仍能完成

### Requirement: Consume screenshot pixels only after their own accepted copy completes

Runtime SHALL 只对真实发出复制、完整执行并关闭且获接受的正常录制建立截图交付。在取得接受该次复制的非零票据之后、后续 Graphics 提交之前，SHALL 用 EventQuery 捕获该票据。后续轮 SHALL 非阻塞轮询。有效未就绪 SHALL 保持 `Pending`，真实就绪且身份仍有效时才可 Map。每行 SHALL 按返回的实际字节步长读出本次定义范围的逻辑像素，成功 Unmap 后转移自持数据。图执行、提交关联、查询、Map 或 Unmap 失败时 SHALL 报告该笔实际失败。

取消、来源失效或候选失败 SHALL 结束该次复制的结果资格。已发访问 SHALL 按实际提交完成或受控退出退休，之后才可安全复用能复用的端点。未接受前缀和仅用于保活的票据 SHALL 只服务于退休。CPU 结果和 GPU 退休进展 SHALL 可在设备合法且暂时不能取得呈现槽时继续处理。

#### Scenario: Poll a delayed accepted copy with padded native rows
- **WHEN** 一笔具有大于逻辑行字节数的真实 staging pitch 的合法复制已获接受，后续轮先观察到 Pending，期间另一帧也获得提交票据
- **THEN** 没有早期映射，完成对应的仍是原票据，借用的行按实际 pitch 解出精确多行像素，Unmap 后的数据和 staging 可各自推进

#### Scenario: Preserve resource retirement after a failed prefix
- **WHEN** 截图复制已经发出但原正常图未完整成功，运行时之后得到另一笔正常或安全 UI 提交
- **THEN** 原请求没有可发布像素，后续提交各自结算，原访问按真实完成或受控退出保活

### Requirement: Convert live typed diagnostics through the frame graph

类型化资源预览 SHALL 只为主 View 正常生产和预览 Image 均有存活 UI 消费的候选生成。一项实际可见的通道 SHALL 声明精确的生产版本、aspect、mip 与面或层范围。帧内新生产的数据 SHALL 从写入后的图版本读取。驻留数据 SHALL 通过其 owner 的规范导入身份和状态关联本轮实际使用的代。Preview Pass SHALL 转换为单样本二维 display-linear 颜色，UI 通过本图显式的采样读取消费它。预览请求与输出回执 SHALL 可关联 Scene、View、通道、子资源、布局、资源代及已知提交票据。只有预览 Pass 与其读取确实随正常图接受才可确认当前预览。引用 SHALL 随实际提交安全退休。

#### Scenario: Sample a matching subresource and replace its frame-local binding
- **WHEN** 当前图生成整数有效性图或阴影层，并使用匹配的环境资源，各通道被逐个选择，期间发生环境换代、尺寸变化或资源重新分层
- **THEN** 每次存活 UI 读取对应 Pass 本图写入的颜色，读取范围与实际版本及当次选择一致。旧或缺失输入仅能产生当前可解释的占位，已有在途帧保持原访问有效至完成

#### Scenario: Cull the typed conversion when its consumer disappears
- **WHEN** Surface Preview 关闭、折叠、全裁剪或只有安全 UI，普通视口或其它合法出口仍有消费
- **THEN** 新的类型化 Preview Pass、专用物化及预览上传停止，其它出口按各自合同继续，旧预览资源依法退休

### Requirement: Admit optional typed preview work before recording

每个正常候选 SHALL 最多携带一个类型化资源预览。新增通道的诊断颜色 SHALL 受独立的像素上限和现有图池、UI 及上传额度共同限制。明确归于预览的可恢复准备拒绝 SHALL 以有界原因交付占位。若共享准入拒绝的来源有歧义，SHALL 以保留其他输入与消费者的同一候选撤去预览再检查准入。只有比较成功或有明确的专属拒绝证据时 SHALL 将失败或额度退路归于预览。已有视口、独立离屏输出、拾取与截图合同 SHALL 按各自来源、准入和接受状态继续执行。部分录制、已提交工作与宿主 Fatal SHALL 服从既有失败及退休协议。

#### Scenario: Recover the same graph without a rejected optional preview
- **WHEN** 主 View、正常 UI 与独立读回可用，但新增预览的专用准备或总容量检查失败，保留其它消费者的比较候选满足准入
- **THEN** 普通候选仍能接收各合格工作，预览只交付原因或有该原因的空画布。窗口截图若实际执行，取当次真实 UI 合成，源和复制回执沿原截图合同交付

#### Scenario: Preserve the original rejection when the comparison still fails
- **WHEN** 含预览的正常候选与去掉预览的同一候选都因必需工作无法准入
- **THEN** 主要拒绝按其实际原因报告，已受理的拾取或截图按自身条件继续等待或终止，接收的安全图只确认自身工作

### Requirement: Resolve only current placement samples from the normal main view

仅有合格的放置定位需求时，产品帧 SHALL 按需读取正常主 View 同一次合成的有效覆盖和代表深度。结果须能追溯到原呈现依据、实际采样像素、配对相机和本次提交。跨帧继续须保持项目、文档、内容、视图、映射、路径和相关程序一致。落点不得占用实体选择结果或以其它视图、诊断、旧色或未交换图作为匹配证据。

额外准备、复制和在途存储 SHALL 有限且非阻塞。暂时繁忙只保留当前仍合格的最新需求。专属准备失败或硬额度不足须有原因，在录制前保留其余合格的普通输出。只有本次复制确实执行、提交获接受且其真实完成已确认，才可读取并交付。取消或失效立即撤销交付资格，已发工作按原提交或失败前缀安全退休。不得借其它提交的完成、失配值或读回错误推断背景。

#### Scenario: Preserve ordinary delivery while placement waits

- **WHEN** 连续移动指针，遇到冷准备、在途位置全忙或专属额度拒绝，随后取消，另有正常主图和独立离屏请求
- **THEN** 工作量有界，普通输出按原条件继续，等待或拒因可查。空闲及不合格帧没有专属取样，取消后不补发。新的合格操作仍能完成，普通拾取和干净输出保持原有结果

#### Scenario: Match completion and retire old copies

- **WHEN** 复制后延迟完成，期间换相机、隐藏再显示、切项目或取消，另遇到交换失败、复制或查询失败、通用提交失败后安全图成功
- **THEN** 未完成时不读像素。旧点与失败结果均无放置资格，不能从后续成功票据取值。资源在安全前不复用，退出时收拢。未失效的匹配样本仅交付给原操作
