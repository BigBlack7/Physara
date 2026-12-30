# editor-ui-rendering Specification

## Purpose

定义封存的编辑器 UI 帧如何经公共 RHI 产生离屏颜色输出，以及调用者可依赖的几何单位、纹理身份、内容确认和 GPU 在途寿命。使后续窗口呈现和图执行能够消费同一份 UI 绘制结果。

## Requirements

### Requirement: Compose a sealed UI frame on a supplied RHI target

已接入 renderer 的编辑器 SHALL 从本会话封存的 UI 帧准备自持绘制与上传数据，在调用者的图中声明上传及 UI 合成，并通过图执行器使用公共 RHI 写入目标。基线目标为非零单色、单样本二维 sRGB 附件，合成前 SHALL 有图中可追溯的初始化内容。调用者提供同帧的目标图版本和实际像素范围，并拥有提交和目标用途。UI 返回其写入后的图版本。初始化 SHALL 校验 UI Shader 接口，缺失资源、超出预算或不兼容目标 SHALL 有界报告。无新帧或有效像素范围为零时 SHALL 返回无工作。

#### Scenario: Record a sealed editor frame into an offscreen target

- **WHEN** 已接入 renderer 的会话封存一帧，调用者将兼容离屏目标及其已初始化版本提供给本帧图
- **THEN** 图声明本帧几何和纹理依赖，UI 在已有底色上合成。执行器消费计划且调用者提交有效工作后，可观察目标中的 UI 像素

#### Scenario: Reject incompatible rendering inputs

- **WHEN** UI 程序接口不匹配，或准备使用不兼容的非零目标或超预算输入
- **THEN** 返回指明受影响阶段的有界失败，不发布可提交的 UI 绘制结果

#### Scenario: Cancel a partial preparation on CPU allocation failure

- **WHEN** 批次建立或临时纹理身份已安装后的准备阶段发生 CPU 分配失败
- **THEN** 返回有界失败，撤回本次创建的临时身份，保留待处理请求和像素供后续重试

#### Scenario: Stop after rejection of a draw's graphics state

- **WHEN** 同一批中先有成功绘制，后续命令设置图形状态时收到同步 RHI 错误
- **THEN** 后续命令不发出该次索引绘制，图执行停止，保留已发前缀及其提交或收拢责任

#### Scenario: Leave a paused iteration without UI work

- **WHEN** 窗口暂停而没有新 CPU UI 帧，或本轮有效像素范围为零
- **THEN** UI renderer 不发出本轮绘制或上传，不分配替代目标。待处理纹理请求可由后续有效帧继续处理

### Requirement: Preserve UI coordinate and index semantics

UI 布局 SHALL 在 `DisplayPos` 和 `DisplaySize` 定义的逻辑空间投影。裁剪 SHALL 以该帧的 `FramebufferScale` 转到实际像素范围并夹取，空裁剪 SHALL 跳过。索引命令 SHALL 结合每列表基址、局部索引和顶点偏移及实际 16 位或 32 位索引宽度，受影响的范围与数值转换 SHALL 在录制前校验。

#### Scenario: Clip using nonzero logical origin and framebuffer scale
- **WHEN** 非零 `DisplayPos` 与非等比 framebuffer 比例映射带有部分越界和空裁剪的绘制命令
- **THEN** 实际目标在对应像素内出现 UI，目标范围以外被夹取，空裁剪不改变底色，行序与逻辑左上原点一致

#### Scenario: Draw multiple lists with nonzero local offsets
- **WHEN** 多个 draw list 含非零索引偏移和 base vertex，并分别以一致的 16 位或 32 位索引配置执行
- **THEN** 两种宽度都从指定范围获取顶点与索引并得到相同的预期图案，干扰前后缀不参与绘制

### Requirement: Dispatch reset-state commands separately from draws

Renderer SHALL 将已声明的 reset-state 回调解释为图形状态重建命令。此命令 SHALL 结束当前命令的处理，纹理解析和索引绘制只属于普通 draw。超出已声明能力的回调 SHALL 在准备时报告并拒绝该批。

#### Scenario: Reset between ordinary draw commands
- **WHEN** 两条有效 draw 之间出现没有可采样纹理的 reset-state 命令
- **THEN** reset 命令不取该命令的纹理或发出三角形，后一条 draw 在重建的 UI 状态下产生正确像素

#### Scenario: Reject an undeclared user callback
- **WHEN** UI 帧包含未声明资源和状态影响的任意回调
- **THEN** 准备返回可诊断的失败，不调用该回调或录制该 UI 批次

### Requirement: Composite straight-alpha UI in the linear display domain

顶点 RGB SHALL 按 sRGB 创作值解码，颜色图标 SHALL 按 sRGB 纹理语义采样，display-linear 输入以线性颜色参与运算。字体 alpha SHALL 表示覆盖率。UI 片元 SHALL 以直通 alpha 合成，RGB 使用 `SrcAlpha/OneMinusSrcAlpha`，alpha 使用 `One/OneMinusSrcAlpha`。sRGB 附件 SHALL 在存储时编码一次。

#### Scenario: Blend a tinted color icon on a known background
- **WHEN** 一块半透明、含 sRGB 创作顶点色和 sRGB 纹理颜色的 UI 覆盖已知底色
- **THEN** 像素的存储 RGB 和 alpha 符合独立推导的线性合成及单次输出编码，未覆盖区域保留底色

#### Scenario: Preserve font coverage at glyph edges
- **WHEN** 实际字体 atlas 被 UI 文本采样，字形边缘含部分覆盖 texel
- **THEN** 边缘的混合符合原覆盖率，透明处保留底色，覆盖率不会被颜色解码改变

### Requirement: Confirm texture requests only after their upload is accepted

Renderer SHALL 独立持有本次 create/update 所需的像素及范围。临时 `TexID` 可以供该次准备解析，内容有效状态 SHALL 在对应上传 Pass 实际执行、完整图执行及颜色交接成功且同批获有效提交后逐请求确认。仅声明或编译入图不构成确认，被裁剪的上传保持待处理。取消、执行或提交失败 SHALL 保留请求和 CPU 数据，清理未发布的临时身份。已发的失败前缀沿实际提交退休或受控退出收拢。

#### Scenario: Publish a managed texture after its first accepted upload

- **WHEN** `WantCreate` 准备出一张供同帧 draw 采样的纹理
- **THEN** 图保证上传先于采样，只有对应上传实际执行且该批获有效提交后才设置 `OK`。提交前的 `TexID` 只供这次准备解析

#### Scenario: Apply an independently owned texture update

- **WHEN** `WantUpdates` 提供一个已验证的更新区域，准备完成后源像素借用结束
- **THEN** 实际命令消费本次拥有的区域字节，受影响 texel 按新内容采样，区域外像素保留，更新前后使用同一有效纹理身份

#### Scenario: Stop recording at a rejected upload

- **WHEN** RHI 同步拒绝本批所需的暂存纹理或几何缓冲写入
- **THEN** 录制在拒绝处停止，依赖该写入的复制或绘制不发出。暂存写入被拒绝时对应驻留区域保留原内容，请求保持待处理，已发前缀沿真实提交或受控退出退休

#### Scenario: Keep a request pending after cancelled or failed work

- **WHEN** 上传被取消、图执行区间报告失败，或该批未获有效提交
- **THEN** 请求保持待处理，临时创建身份失效。即使已发前缀取得票据也只用于保护依赖，下一次安全尝试仍可处理请求

#### Scenario: Confirm only the executed requests in a successful frame

- **WHEN** 一帧中两个独立纹理请求均已准备，其中只有一个上传被存活 UI 消费，另一个被裁剪，且当前帧成功提交
- **THEN** 仅已执行的请求变为 `OK`，被裁剪请求保留像素和待处理状态，其临时创建身份被撤回。后续真正使用该请求的帧可重新准备并确认

### Requirement: Resolve and retire versioned UI texture references

UI 纹理 SHALL 使用可校验会话和代的稳定逻辑身份，并解析为当前工作使用的纹理和采样绑定。过期的非基础图像引用 SHALL 产生可辨认的占位和诊断。删除请求 SHALL 结束新解析，之前已发工作引用的纹理及绑定 SHALL 保留至实际最后使用的完成或受控退出，正常帧使用有界资源并避免隐式全设备等待。

#### Scenario: Reject a stale texture token after slot reuse
- **WHEN** 已删除的纹理槽位被新代复用，后续 UI 帧仍引用旧 token
- **THEN** 旧 token 只能得到有诊断的占位，新代正常采样自己的像素

#### Scenario: Retire a texture referenced by an earlier submission
- **WHEN** 先前的有效提交已引用一张纹理，随后收到删除或 atlas 重建请求并释放 CPU 句柄
- **THEN** 新帧不再解析旧代，已发工作的引用保持到实际退休，后续有效代可继续绘制，关闭会话沿同一设备寿命收拢

### Requirement: Render distinguishable editor text and opaque menus

编辑器 SHALL 在 OpenGL 和 Vulkan 的窗口及对应 `FrameOutput` 中清楚呈现英文名称、路径、数字、单位与符号。菜单及子菜单的内容区 SHALL 遮住后方的文字和画面。纯 `ViewOutput` SHALL 保持不含工作区内容。

#### Scenario: Read similar names on screen and in a capture

- **WHEN** 用户在层级和详情中查看 `Key Light 01` 与 `Key Light 10`，在资产列表查看带有百分号、字面 `##` 和相近后缀的合法路径，并捕获窗口画面
- **THEN** 可见文本保留原义，相近名称能直接辨认，符号不会吞掉后缀。窗口和窗口截图中的相同区域一致，纯视口截图没有这些控件

#### Scenario: Open menus over contrasting content

- **WHEN** 在亮暗交替的视口及密集文字上展开菜单和子菜单，切换焦点或悬停到禁用项
- **THEN** 面板后方内容不能透过菜单主体读出，行文字、焦点、选中标记和禁用态清楚，字形边缘保留正常覆盖率

#### Scenario: Preserve the source when a glyph is unavailable

- **WHEN** 已有场景中的名称含当前字体无法呈现的字符，用户查看完整名称或路径并选取该项
- **THEN** 用户可通过缺字标识或原文预览辨认目标，视图中的替代文本不会改变原值或选取身份

### Requirement: Keep text legible through display scale transitions

显示缩放改变时，编辑器 SHALL 为当前字号提供清晰的文字和与之匹配的裁剪。重复调整尺度时，字体图集和上传 SHALL 保持在既有资源预算内，遵守上传确认和在途引用寿命。

#### Scenario: Return to a previous display scale with live previews

- **WHEN** 在有缩略图或预览的工作区反复跨越 100% 和 150% 显示器，回到原缩放和窗口尺寸
- **THEN** 正文、细小数字和相邻行不发虚、不叠字，边缘不会错裁。旧图集仍被引用时保持有效，资源使用不会随往返次数无界增长

#### Scenario: Interrupt a font texture replacement

- **WHEN** 在途工作仍引用旧图集，新字号所需上传被裁剪、取消或提交失败
- **THEN** 旧工作在实际完成前仍有有效资源，未接受的内容不获确认，临时身份撤回，后续可安全重试或依原有失败合同收拢退出

### Requirement: Render bounded editor icons at the displayed size

OpenGL 与 Vulkan SHALL 在实际显示尺寸下绘制有透明边的彩色控件图标。图形 SHALL 随布局与像素尺度清晰呈现，与文字、裁剪区和交互位置对齐。UI 图标只进入包含该界面的合成结果。重复绘制和缩放 SHALL 复用有界资源，遵守已有 UI 上传、确认和退休合同。

#### Scenario: Compare both scales and screenshot sources

- **WHEN** 同一窗口在 100% 和 150% 间往返，在明暗及选中背景上查看小图和较大的资产占位，分别捕获窗口与视口
- **THEN** 图形方向和主要轮廓可辨，无明显黑白边、串色、错裁或累计漂移。`FrameOutput` 的客户区图文与对应画面一致，系统标题栏、工具图标均不写入 `ViewOutput` 或 `SceneHDR`，系统标题栏也不写入 `FrameOutput`

#### Scenario: Reuse icon pixels alongside text and previews

- **WHEN** 多行重复显示同一图标，同时产生新字号和缩略图，再反复切页、跨屏并最小化恢复
- **THEN** 不按行或每帧重新解码和缩放原图。稳定输入不重复上传已接受内容，累计驻留受限，字体和内容预览仍能正常工作

#### Scenario: Interrupt an icon upload

- **WHEN** 图标首次准备时没有可见消费者、可用额度不足、工作被取消或提交失败
- **THEN** 无实际消费的上传可被裁剪，未接受内容不获确认。额度不足保留可操作的文字或类型提示，不挤掉基础 UI。临时身份可撤回，已发引用受保护至真实完成或受控退出，后续有效尝试可恢复

### Requirement: Isolate optional asset previews from UI texture pressure

在 OpenGL 与 Vulkan 上，若其它必要界面资源可用，但新资产预览超出当次 UI 上传、驻留或可用纹理身份额度，工作区 SHALL 允许单独推迟未获准的预览，保留名称、可用操作和可辨认的退路。没有合格内容时沿用类型图标或文字。已满足条件的当前内容预览优先于可选装饰。仅在需求仍有效且额度允许时继续，不得将推迟解释为已成功上传或主场景资源拒绝。

已进入上传的工作 SHALL 保留逐请求执行、有效提交和颜色交接的确认条件。被撤销或替换的图像不能在新帧解析到其它版本，已发引用按实际完成退休。基础 UI 失败、非法输入与录制或提交错误仍沿用原有拒绝及恢复规则。

#### Scenario: Preserve controls under local preview pressure

- **WHEN** 字体或其它必要 UI 纹理与多张大图和小图争用当次额度，仅可选预览无法全部容纳，随后释放额度
- **THEN** 字体、文件名和操作仍可用，未获准的预览不发生上传或成功确认。可查受限原因，已隐藏项不补传，仍可见项能够继续显示正确版本

#### Scenario: Replace a preview with an upload or draw in flight

- **WHEN** 大图更换用途或曝光，同一来源的旧请求已准备、被取消或已有提交，期间出现裁剪、上传失败、槽位复用或退出
- **THEN** 只有实际执行并被完整接受的匹配请求可确认，取消或失败不冒充成功。仍有资格的请求可安全重试，已过期的图不能采样替代槽的新像素，旧图所需资源保留到真实完成或受控退出
