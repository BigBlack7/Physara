# editor-screenshot-capture Specification

## Purpose

为编辑器提供可分别保存物理场景、干净视口和含 UI 窗口图像的截图合同，明确各出口的色彩域、像素范围、异步请求状态和文件发布资格，使结果可以按真实帧和请求辨认。

## Requirements

### Requirement: Request a specific screenshot source from the editor

编辑器 SHALL 提供 `SceneHDR`、`ViewOutput` 和 `FrameOutput` 三种截图动作，每次受理产生独立身份。前两种 SHALL 绑定当前文档的主 View，由其正常受光输出满足。窗口截图 SHALL 绑定当前窗口的物理客户区，由正常完成 UI 合成的窗口目标满足。动作在对应来源不可用时 SHALL 给出原因。当前视口隐藏、全裁剪或显示独立诊断色时，窗口在仍有正常 UI 合成的情况下 SHALL 可独立截图。临时等待帧槽或已就绪生产者的有效请求 SHALL 可取消。

编辑器 SHALL 显示每笔请求的类型及状态，区分等待、编码或写入、保存成功、用户取消、来源失效和实际失败。成功状态 SHALL 提供已发布文件路径。拒绝受理 SHALL 提供可定位原因。截图动作 SHALL 作为只读输出操作，并允许仍有资格的编辑、导航及选择继续进行。

#### Scenario: Choose a source without substituting another image
- **WHEN** 用户在正常主视口存在时可以发出三个明确动作，随后隐藏主视口或切换到独立诊断画面，窗口仍正常合成
- **THEN** 场景和干净视口动作的当前来源缺失可辨认，窗口动作仍指向本次合成的全窗口颜色

#### Scenario: Release requests when the viewport produces a diagnostic or test image
- **WHEN** 主 View 的实际候选是已生效的阴影诊断或空场景测试图，窗口仍完成正常 UI 合成
- **THEN** 两项主 View 截图给出原因且释放请求容量，窗口截图仍可保存本次合成。有诊断请求但当帧实际交付普通受光色时，正常主 View 截图仍可使用该生产者

#### Scenario: Report a hard rejection from main view preparation
- **WHEN** 当前主 View 准备硬拒绝，界面显示占位或保留的旧色
- **THEN** 仍待取源的主 View 请求报告具体的准备失败并释放槽位。已匹配且取得复制的请求继续按该次复制结算。仅处于暂时准备等待的合格请求保留排队资格

#### Scenario: Resolve a window request during a hard safe UI fallback
- **WHEN** 普通窗口合成的候选遇到确定的硬拒绝，当前帧只能采用安全 UI
- **THEN** 尚待取源的 FrameOutput 请求 SHALL 报告原因并释放槽位。已经获得有效复制的窗口请求继续按原票据与提交资格交付。暂时等待普通图的请求保留身份，普通 UI 绘制的占位仍有窗口截图资格

### Requirement: Export the main scene composite as scene linear EXR

`SceneHDR` SHALL 取同一次正常主 View 渲染中已完成天空、适用折射与排序混合的物理场景合成颜色，取样点位于高度雾、时域与镜头显示链之前。文件的像素宽高 SHALL 取该颜色源的有效渲染矩形，文件的左上像素对应矩形左上像素。每个 RGB 通道 SHALL 用生产该颜色的有限正 `preExposure` 去除一次预曝光，并以 32 位浮点保存可表示值及超白。EXR SHALL 标记 scene-linear 和 Rec.709/D65 色度，明确原始预曝光元数据的含义。源 alpha 属于渲染内部覆盖语义，截图 SHALL 交付 RGB。曝光或像素无法按该合同解释时 SHALL 报告失败。

#### Scenario: Preserve scene values across distinct accepted exposures
- **WHEN** 同一发光标样分别在两档实际预曝光下生产场景色，其中一笔捕获延迟到下一档曝光后才可读，且下游效果有可辨变化
- **THEN** 解码出的有效矩形保留可表示的超白，RGB 在实际源量化误差内对应同一场景线性颜色，文件标记色域及各笔生产预曝光，下游效果只在其自身的颜色出口出现

### Requirement: Export viewport and composed window PNG in display encoding

`ViewOutput` SHALL 取显示变换、实际启用的 AA 与缩放交付的干净视口颜色，尺寸为该 ViewOutput 像素画布，保留画布定义的留边。编辑叠加、选中标记及窗口 UI 只进入实际包含它们的窗口合成结果。`FrameOutput` SHALL 取 UI 生产者合成完成的当前窗口呈现源，尺寸为客户区 framebuffer 像素，包括实际绘制的面板、文字、视口内容和编辑叠加。

两个 PNG SHALL 交付左上起行的 8 位 SDR sRGB RGB，并标记 sRGB。对当前基线已按 sRGB 保存的附件，解码文件中的 RGB SHALL 保持实际存储色码。窗口截图表示应用自己的合成目标，完成依据是图工作被接受并实际完成。

#### Scenario: Distinguish view padding, editor overlays and window pixels
- **WHEN** 同一输入含非对称四角色、中间灰、带留边的缩放视口、编辑叠加和已知颜色的 UI 控件
- **THEN** 视口 PNG 有该画布的尺寸、留边和干净视口像素，窗口 PNG 有不同的实际客户区像素范围并包含已绘制的 UI，两个文件的方向和中间色都符合一次显示编码

### Requirement: Preserve request identity through cancellation and target changes

连续截图 SHALL 在可用额度内独立受理并以原身份完成。队列饱和 SHALL 即时报告忙。取消仅适用于被指名且仍可取消的请求。文档替换、View 身份或匹配的图像布局失效 SHALL 使受影响的主 View 请求过期，窗口目标失效 SHALL 使受影响的窗口请求过期。同一有效目标随后继续发布正常帧、调整相机或曝光，已经取得匹配源的截图 SHALL 仍使用冻结的原图像和元数据。关闭截图状态面板时，已受理请求 SHALL 继续按原状态推进。

取消或失效在文件提交前获准时 SHALL 撤销文件发布资格。文件提交已取得资格时 SHALL 以实际文件提交结果收束。关闭应用时 SHALL 停止接受新截图，处理未开始和在途截图，收拢 CPU 作业和已有 GPU 保活责任。

#### Scenario: Cancel a delayed screenshot and complete an independent request
- **WHEN** 第一笔截图仍在等复制完成，用户接受第二笔并取消第一笔，随后另一笔仍有效的复制跨同尺寸正常帧完成
- **THEN** 第一笔以取消收束，第二笔以及仍有效的复制按各自身份返回文件，已发复制仍遵守实际退休

#### Scenario: Invalidate a queued or submitted source before file commit
- **WHEN** 已受理的主 View 或窗口截图在文件提交取得资格前发生来源代或像素布局失效
- **THEN** 该请求收束为过期，后续图或迟到的编码结果均无该笔成功文件资格

### Requirement: Publish only a completed independently owned screenshot file

CPU 编码 SHALL 只接收来自有效完成复制的自持像素、颜色元数据、来源身份和保存目标。像素 SHALL 在结束有效映射后独立于设备、图、帧槽和窗口寿命。编码及文件写入 SHALL 在 CPU 作业执行。成功文件 SHALL 以独立命名完整发布到当前用户的 Physara 截图目录。取消、编码或写入失败时，SHALL 保留已有文件，并清理当前请求的临时输出。

#### Scenario: Keep rendering while encoding and publishing a capture
- **WHEN** 一笔已经取得并脱离 staging 的截图因编码或写入仍未完成，窗口继续产生帧
- **THEN** 渲染和输入继续推进，状态显示该请求仍在处理，完整发布后才出现成功路径

#### Scenario: Resolve cancellation at the file commit boundary
- **WHEN** 用户分别在文件提交资格取得前、后请求取消
- **THEN** 前者没有新成品且临时文件清理，后者按实际提交成功或文件错误收束，已有截图保留

#### Scenario: Recover from an encoder allocation failure
- **WHEN** 合格图像进入编码后，编码器无法分配压缩状态或输出缓冲
- **THEN** 该笔请求报告失败，普通渲染继续，后继合格请求仍可编码和发布

### Requirement: Follow screenshot requests outside the capture menu

关闭截图菜单后，工作区 SHALL 仍能从统一状态入口查看活动请求、拒绝原因和有界的最近结果。操作 SHALL 绑定原请求和来源，继续沿用各自的目标资格、取消时限、文件发布和退出规则。状态查看不得发起新截图。

#### Scenario: Cancel by request while entries change

- **WHEN** 两个请求并行，用户按下其中一个的取消入口时有请求完成或另一请求开始，随后用户松开
- **THEN** 只可能取消原来选中的仍可取消请求。已失效或已越过取消边界时不误报取消成功，不转向新请求。详情能区分各自的来源、编号、阶段、终态与已有路径或原因

#### Scenario: Distinguish refusal, old results and new captures

- **WHEN** 队列饱和或来源不可用，之后窗口或文档目标改变，用户关闭并重开详情，再从当前合格来源发起截图
- **THEN** 未受理原因和已受理请求分别可查，失败不冒充已发布文件。旧结果仍归原请求，不替代新任务或改变来源。合格的窗口截图不因主视口不可用被连带禁用，成功路径只来自实际文件发布
