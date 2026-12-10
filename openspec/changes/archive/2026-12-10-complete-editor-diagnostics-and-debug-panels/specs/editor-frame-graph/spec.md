# Spec Delta

## ADDED Requirements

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
