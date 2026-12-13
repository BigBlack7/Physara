# Spec Delta

## MODIFIED Requirements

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
