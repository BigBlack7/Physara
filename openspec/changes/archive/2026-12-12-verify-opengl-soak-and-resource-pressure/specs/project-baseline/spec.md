# Spec Delta

## ADDED Requirements

### Requirement: Qualify sustained operation of the OpenGL editor

OpenGL 候选的交付验收 SHALL 在同一持续的正式编辑会话中重复导入和卸载资产、切换场景、切换 Forward/Forward+/Deferred 及受支持的 AA 和效果、热重载、跨实际 DPI 缩放、调整窗口尺寸并最小化后恢复。覆盖 SHALL 以实际采用的文档和资产版本、窗口像素范围、有效画质、正常接受的 View 输出及对应的原生呈现为依据。暂停期间 SHALL 维持输入与退休进展，恢复后的正常帧 SHALL 使用当前有效尺寸及设置。

多 View 验收 SHALL 在同一真实图和 Graphics 队列中记录两路实际接受输出及各自的身份。历史 SHALL 由本 View 的合格提交发布，相同 View 的颜色和深度 SHALL 来自相容的同次生产。按已有时域合同发生失效时 SHALL 重新建立受影响的历史。取消、跳帧、只接受 UI 或未被接受的 View 候选 SHALL 保持历史的原提交事实。

#### Scenario: Sustain the editor across repeated scene and native window changes

- **WHEN** 同一编辑会话反复执行已登记的编辑、路径及显示变动，并在有工作的时段最小化后恢复
- **THEN** 暂停轮次继续响应事件和退休，暂停期间新普通提交为零。每次恢复以当前尺寸及设置取得正常输出和实际交换，前后能辨认文档、资产、Shader 代和原生窗口状态

#### Scenario: Observe both views after one rejects a new output

- **WHEN** 主 View 和离屏 View 同帧各自产生正常输出，随后一路候选被拒绝且另一路继续提交，之后被拒一路恢复
- **THEN** 两路的输出、有效设置和时域前驱可独立追溯。被拒一路没有借用同伴票据发布历史，恢复后按自身兼容性继续或先建史，至少有相应生产票据和实际输出见证

### Requirement: Qualify bounded resource pressure and real retirement

连续运行验收 SHALL 提供同一工作集在可比较轮次的占用、高水位及退休记录，覆盖帧内存储、图池、几何/材质/纹理驻留、绑定及 Shader/Pipeline 缓存、有界编辑器诊断和异步工作的活跃 owner。逻辑字节、实际对象、在途使用与可淘汰缓存 SHALL 有明确口径。热身和合法缓存扩容 SHALL 能解释，稳定检查点 SHALL 无持续累积的旧代、未结请求或未退休引用，实际占用 SHALL 满足适用的预算。

query 与上传 SHALL 通过达到容量、等待或降级、真实完成后重新使用的原生操作证明环回。CPU owner 的释放、提交接受、返回 Present 和设备完成 SHALL 各有身份。已卸载对象或过时区段 SHALL 保活至最后实际使用完成或受控收拢，同时释放过期外部持有。临时背压 SHALL 按已有协议解除，超过硬限的请求 SHALL 有可辨的拒绝结果。

#### Scenario: Reuse capacity after a real outstanding use retires

- **WHEN** 轮转的 query 或上传区段仍属于旧票据且又有新合法请求，随后真实设备报告旧票据或 query 结果就绪
- **THEN** 忙时保留在途引用并遵守容量，按相应协议等待、跳采或拒绝。随后取得的结果归原请求，安全区段可重复使用且读回内容保持正确

#### Scenario: Explain retained capacity without retaining a stale owner

- **WHEN** 固定工作集反复换代，旧输出先被 View、UI 或读回保留，且一个请求在空闲条件下仍超硬限
- **THEN** 持有期间的占用和背压可追溯到原 owner 及最后使用，超限请求有确定拒因。当前持有与在途工作解除后，旧代在规定回收条件内退休，重复的稳定检查点留在登记的容量范围内

### Requirement: Qualify bounded failure recovery on the OpenGL product chain

验收 SHALL 覆盖一项图声明、编译或准入失败、一次即时图执行已发合法前缀后的失败、一次 Shader 候选失败和一次资产候选失败，以及各自恢复。首个原因 SHALL 可追溯到本次操作。原有可用文档、资产或 Shader 代 SHALL 按各自生效合同保持有效。允许的安全 UI SHALL 保留独立身份。失败候选的接受输出、View 历史与已发工作退休资格 SHALL 可区分。

#### Scenario: Continue after a failed graph attempt with a valid predecessor

- **WHEN** 有可辨的上一正常输出，另一次图在录制前被拒绝，或即时执行在已经实际发出合法工作后失败
- **THEN** 录制前拒绝按已有取消或安全 UI 合同处理，执行失败的合法前缀保留真实退休资格。两个失败候选均无正常输出发布或历史确认，随后合法输入取得新的匹配输出

#### Scenario: Keep the effective asset and shader until a valid replacement is ready

- **WHEN** 已有正常画面时尝试有误的资产候选和 Shader 候选，随后提供各自的有效输入
- **THEN** 失败原因及被拒请求可查，上一有效结果按合同继续可用。只有完成准备且匹配当前请求的替换能生效，旧代按最后实际使用退休

### Requirement: Qualify in-flight shutdown and partial initialization rollback

验收 SHALL 分别覆盖在途关闭与初始化各可失败的所有权交接。关闭 SHALL 停止新工作和迟到发布，并按所属阶段取消或收拢 CPU 工作。有效 context 上的原生工作 SHALL 经真实完成或规定的受控收拢后释放，原生删除 SHALL 在对应 context 销毁前发生。已不可用的 context SHALL 走既有失效协议，完成及可复用状态 SHALL 仅反映已取得的证据。回调及进程宿主占用 SHALL 恢复，关闭 SHALL 保留首因并可安全重复。

验收记录 SHALL 将候选及产物、设备和显示条件、操作顺序、预登记的持续运行门槛和预算判据、原生回执及使用限制关联起来。当前实跑、匹配复用、受控注入、失败及未覆盖 SHALL 可查。必需场景缺证、超过硬限、无法归因的持续增长、死锁、过期历史、意外非法操作和应退未退的资源 SHALL 分别阻止相应验收。

#### Scenario: Close before accepted work and CPU jobs have retired

- **WHEN** 关闭得到授权时仍有已发 GPU 工作与在途文件、资产或 Shader 作业
- **THEN** 新发布停止，作业及真实 GPU 工作按协议收拢。记录可核对回调恢复、worker 终态、实际票据、原生删除与 context 销毁的顺序。发生完成故障时保留首因并使用适用的退出协议

#### Scenario: Fail at an initialization ownership boundary and reinitialize

- **WHEN** 在某个已登记的初始化失败交接点返回错误，随后在同进程沿合法入口再次构造宿主
- **THEN** 首因、是否已取得的 owner、逆序释放、回调恢复及重复清理结果可辨。未取得的资源没有析构副作用，后续合法构造可真正初始化和退出
