# Editor Frame Graph Spec Delta

## ADDED Requirements

### Requirement: Route screenshot copy to the live producer of the requested color

正常产品图 SHALL 只为已准入的截图，在对应实际生产版本上声明明确的 `CopySource` 读取及有根 Copy→Read staging Pass。`SceneHDR` 的来源是当前主 View 的场景合成色及其渲染矩形，`ViewOutput` 的来源是同图交付的干净显示色画布，`FrameOutput` 的来源是正常 UI 合成写入后的本次取得颜色。图 SHALL 在窗口交接时仍满足呈现源终态。每笔复制 SHALL 使用该版本的合法子资源、物理像素范围和同格式 staging。空闲帧 SHALL 缺席截图的 GPU 资源准备及图工作。

主 View 截图 SHALL 使用当前正常主 View 已有的存活生产者。诊断图、上次留存的画面、独立离屏 View 和应急安全 UI 的票据均无新主 View 截图资格。窗口截图 SHALL 只以当前正常图实际完成的 UI 合成作为来源。截图来源的选择 SHALL 随本次候选一起封存，录制前重建时重新匹配其资格。

#### Scenario: Retain the exact copy and its producer on demand
- **WHEN** 同一固定场景先运行空闲帧，再分别请求 SceneHDR、ViewOutput 与 FrameOutput
- **THEN** 空闲帧没有截图复制，捕获帧只增加相应版本的复制，三次分别排在实际场景合成、干净显示色和 UI 合成的生产者之后，窗口颜色仍满足本次呈现交接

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
