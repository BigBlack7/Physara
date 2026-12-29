# I01 · 编辑器工作区

[迭代索引](../../Iteration.md#i01) · [D01 默认布局与视觉识别](#i01-d01) · [D02 场景编辑与可视化检查](#i01-d02) · [下一份计划](../../Iteration.md#i02)

**Optimization · 编辑器界面美化与功能优化 · 1 / 3**

打开参考场景，左边选一盏灯，右边改照度，眼睛能一直盯着中间的受光面。用这个动作检验工作区。目标是给静态场景作者一张能长期使用的工作台，围绕模型、材质、灯光、相机和出图组织功能。没有游戏运行模式、脚本编辑和动画时间轴。

## 这套工作区如何使用

```text
+--------------------------------------------------------------------------+
| File  Edit  Add  View  Window  Help        Project / Scene *    Capture  |
+---------------+------------------------------------+---------------------+
| Hierarchy     | Move Rotate Scale   World   Focus  | Inspector     Shot  |
| Find     Add  | Camera     Physical     Overlays   | World       Render  |
|               |                                    +---------------------+
| Sun           |                                    | Selection / Scope   |
| Table         |              Viewport              | Transform           |
|   Mesh        |                                    | Material            |
|               |                                    |  Base Color    [ ]  |
|               |                                    |  Roughness     0.5  |
+---------------+------------------------------------+                     |
| Assets    Console    Diagnostics                   |                     |
| Folders       | Search   Filter   List / Grid      |                     |
+---------------+------------------------------------+---------------------+
| Ready / Current task         Effective path   Size   Warnings   Details  |
+--------------------------------------------------------------------------+
```

这是默认的空间关系。右栏一次只展示一个清楚命名的页，底区可以收起、拉高或固定。窄窗口优先收起底区和左栏，保留视口与当前属性，入口和选中对象名仍可见。大窗口才展开更多列。允许用户自由停靠。参考 [Unity Project 窗口的目录与预览](https://docs.unity3d.com/6000.0/Documentation/Manual/ProjectView.html)和 [UE 编辑器的内容抽屉](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-editor-interface)，保留 Physara 的单主窗口。

| 现有入口 | 调整后归属 |
|---|---|
| Hierarchy、Viewport | 左侧组织场景，中央只放取景和当前选择需要的操作。切其它面板不替换视口 |
| Inspector、View Settings、分散的相机与环境字段 | 右侧 **对象 / 世界 / 镜头 / 渲染**。选中对象时能快速回对象页，主动调世界或镜头时不被异步选择抢走焦点 |
| Assets、File 中的路径框 | 底部项目浏览器和同源选择器。I01 提供位置与开合，[I02](../../Iteration.md#i02)交付完整文件操作 |
| Scene status、Frame status、截图进度 | 一条当前状态和可展开的操作详情，失败贴近触发动作。历史首错带原文档，不冒充当前故障 |
| Log、Frame Statistics、Render Graph、Resources、Surface Preview | 底部控制台与诊断页，可并排或放大。日常界面只露出有用的摘要与跳转 |

沿用现有 ImGui 停靠、输入路由、UI 纹理和双后端。重换界面框架会连带重做输入、图内采样和截图合成。此次把精力用在布局、可读性和操作结果上。合并展示入口后，状态仍由原来的 Scene、View、EditorSession、Runtime 各自维护。

<a id="i01-d01"></a>
## I01-D01 · 默认工作区、视觉识别与 DPI 适配

**2026-12-22 · 已完成。** T01 至 T04 均已归档。[整体验收](../../../openspec/changes/archive/2026-12-22-unify-editor-actions-and-feedback/tasks.md#d01-acceptance)覆盖双后端、照度编辑、重启恢复、DPI 和状态反馈。按[英文范围](../../../openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)验收，原中文专项已取消，相关计划文字待 C 同步。应用标识只验运行窗口。

**问题与方案**　试用版把最常用的四页叠在一起。切到设置页可能让视口失去布局，改完还得回去看图。小字、长串数字和诊断信息抢占操作空间，中文名称显示成问号。先让同一幅画面、操作目标和编辑控件同时可见，再统一文字、图标和反馈。

**前置与范围**　首项无前置。交付工作区外观、布局恢复、常用动作和反馈位置。此包用已有场景验收。新建世界的内容由 [I03-D01](../../Iteration.md#i03)交付，不制作临时天空或伪造场景帧。

**依据**　[会话和输入](../../Architecture/Scene.md#editor-input) · [UI 合成](../../Architecture/Output.md#imgui-renderer) · [停靠与输入规格](../../../openspec/specs/editor-session-input/spec.md) · [UI 渲染](../../../openspec/specs/editor-ui-rendering/spec.md) · [产品装配](../../../openspec/specs/runtime-lifecycle/spec.md) · [资产用途](../../../Assets/README.md#distribution)

| 任务 | 可观察结果与验收边界 | 前置 | 状态与 change |
|---|---|---|---|
| <a id="i01-d01-t01"></a>I01-D01-T01 | 普通启动时主窗口默认最大化。按上图分区，同时看见层级、视口和属性，资产有明确入口。支持自由还原与缩放、一键专注视口和恢复默认布局。验证停靠、显隐、重启、旧布局迁移和损坏配置恢复 | 无 | 已归档 · [establish-default-editor-workspace](../../../openspec/changes/archive/2026-12-21-establish-default-editor-workspace/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-21-establish-default-editor-workspace/review-signed.md#b3) |
| <a id="i01-d01-t02"></a>I01-D01-T02 | 统一暗色面板、文字层级、间距、焦点、菜单、滚动和窄栏折行。中文名称与路径可读、可输入、可检索。切换 DPI 后文字与点击区一致 | I01-D01-T01 | 已按[英文范围](../../../openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/design.md#scope-decision)归档 · [improve-editor-readability-and-dpi](../../../openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-21-improve-editor-readability-and-dpi/review-signed.md#b3-acceptance)。原中文专项已取消，正文待 C 同步 |
| <a id="i01-d01-t03"></a>I01-D01-T03 | 接入项目 13 张图标及不同尺寸的清晰呈现。检查已有工具、菜单、层级与资源占位。文件夹与场景卡片随 I02-D01-T02 验收。开发构建、源码归档和搬移安装均可用 | I01-D01-T02 | 已归档 · [integrate-editor-icons](../../../openspec/changes/archive/2026-12-21-integrate-editor-icons/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-21-integrate-editor-icons/review-signed.md#b3-acceptance) |
| <a id="i01-d01-t04"></a>I01-D01-T04 | 统一菜单、工具栏、快捷键的可用性与状态反馈。当前进度、失败、旧图和已恢复历史可分辨。异步消息不挤动正在操作的控件，Vulkan 固定 FIFO 明示只读 | I01-D01-T03 | 已归档 · [unify-editor-actions-and-feedback](../../../openspec/changes/archive/2026-12-22-unify-editor-actions-and-feedback/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-22-unify-editor-actions-and-feedback/review-signed.md#b5-acceptance) |

### 交付时看这些细节

- **启动即最大化。** OpenGL 和 Vulkan 的普通可见编辑器每次启动时，主窗口首次显示即最大化到所在显示器的可用工作区，保留系统标题栏和任务栏。用户随后可自由还原、移动、调整大小或再次最大化。打开场景、切换面板或重置布局均不强制改变窗口状态。专注视口是独立的面板操作。
- **显式尺寸优先。** [启动参数](../../Build.md#run-options)中只要指定了 `--width` 或 `--height`，就沿用窗口化尺寸规则，未指定的一维保留原默认值。隐藏运行和固定输入采样保持原有尺寸规则，不自动最大化。首轮布局与拾取按[窗口宿主](../../../openspec/specs/native-window-host/spec.md)实际报告的客户区、帧缓冲尺寸和缩放计算。
- **布局有记忆。** 在[现有停靠入口](../../../Editor/Panels/Workspace.cpp)处理首启与恢复。有效的自定义布局继续使用，旧版未调整的全叠页布局升级到新默认。无法可靠识别时保留用户布局并提供显眼的重置。屏幕变化后能找回漂出窗口的面板。布局不改场景、选择和文档保存状态。
- **画布要能核对。** [正式采样](../../Build.md#runtime-benchmark)继续隔离个人布局和输入，报告实际画布、有效栅格、叠加和工作量。默认布局改变会改像素数，应同步固定场景的复测方式。不可把相同窗口尺寸直接当作相同负载，也不能为采样绕开正式 UI。
- **视觉有轻重。** 用中性深灰衬托画面，较亮面板分隔层级。青色呼应项目图标，橙色保留给视口选择，警告和错误配文字与形状。菜单背景不透出后一层文字。正文、分组标题、辅助值、禁用态可区分，主操作不靠悬停发现。实际读图检查中文、英文、数字、符号及相近名称。缺字给可辨认的退路，字体有可核对的使用依据，不把系统字体直接打进安装包。
- **图标有明确位置。** `physara` 用于应用标识，`folder/file/scene/mesh/texture` 用于目录、文件和资产类型，`light` 标灯，`translate/rotation/scale` 标变换，`panel/shortcut/info` 用于窗口、快捷键和帮助。已有清晰内容预览时让出主图。保留文字、提示和选中态。1254² 的原图需在小尺寸检查轮廓、透明边和对齐，避免每帧缩解原图。13 张授权原图已逐项列入[导出规则](../../../Assets/.gitattributes)和[安装与通知](../../Build.md#runtime-install)。换用户项目后工具图标依然有效。
- **交互连续。** 展开阴影下拉菜单时反复出现等待、成功和失败，指针下选项不移动。错误可定位、复制和重试，恢复后不再报警。OpenGL 仍区分请求与实际交换间隔。文字输入、组合输入、模态、手柄和导航各自消费一次事件。失焦不继续拖动。

**整体验收**　新配置启动即最大化，打开[参考场景](../../../Assets/Scenes/ForwardReference.scene.json)，不拖任何面板就能选灯、改照度、看结果、打开资产区和诊断。还原并缩放后继续编辑，以小窗口退出再启动，主窗口重新最大化，自定义停靠布局仍能恢复。另查显式尺寸、隐藏运行和固定输入采样。对照 1280×720、最大化及 100% / 150% 缩放的代表组合，保留同尺度原生画面，检查菜单遮挡、图标、中文、键盘焦点和命中位置。小窗口仍能打开场景和恢复视口。

<a id="i01-d02"></a>
## I01-D02 · 联动视口、Inspector 与场景诊断

**2026-12-29 · 已完成。** T01 至 T05 均已归档。[整体验收](../../../openspec/changes/archive/2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)覆盖两端编辑、可视化诊断、撤销重做、相机与手柄交接、迟到拾取和 Shader 恢复。冷启动拾取按[维护者授权的决定](../../../openspec/changes/archive/2026-12-26-align-viewport-preview-and-selection/design.md#cold-pick)验收，相关计划文字待 C 同步。A 当时建议[开发 M 档](../AgentModels.md#development-tier)（GPT-6.3 Astra，`xhigh`）。预览模式、已呈现图像、拾取回执和当前选择需要对应同一个对象。还要让层级、手柄和 Inspector 的编辑事务、撤销及诊断在切换文档或失焦时保持一致。

**问题与方案**　默认查看基色时网格不可点，原来选中的灯却能被手柄旋转。改粗糙度时小数过长，点下一栏可能丢草稿。相机、灯和环境挤在同一页。让当前编辑对象、数值的作用范围和最终图像在操作中保持对应。

**前置与范围**　I01-D01 整体验收通过。面向现有静态场景与已支持的组件。保留六种主预览、三条不透明路径、表面及阴影诊断和全部已支持的材质扩展。不新增材质节点语言、场景物理模拟或通用图编辑器。

**依据**　[事务和撤销](../../Architecture/Scene.md#edits) · [视口映射](../../Architecture/Scene.md#viewport-input) · [编辑叠加](../../Architecture/Output.md#editor-output) · [统计范围](../../Architecture/Lifetime.md#diagnostics) · [领域编辑](../../../openspec/specs/editor-domain-edits/spec.md) · [视口输出](../../../openspec/specs/editor-viewport-output/spec.md) · [预览](../../../openspec/specs/static-forward-rendering/spec.md) · [诊断](../../../openspec/specs/editor-diagnostics/spec.md)

| 任务 | 可观察结果与验收边界 | 前置 | 状态与 change |
|---|---|---|---|
| <a id="i01-d02-t01"></a>I01-D02-T01 | 正常打开场景默认 Physical Lighting。模式切换有图例、可选范围和跳过对象的原因。选中名称、轮廓、层级与手柄一致。可聚焦选择、回到全场景、切换叠加 | I01-D01 | 已归档 · [align-viewport-preview-and-selection](../../../openspec/changes/archive/2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-26-align-viewport-preview-and-selection/review-signed.md#b2-signoff) |
| <a id="i01-d02-t02"></a>I01-D02-T02 | 层级支持搜索定位、重命名、显隐、添加空组、相机及三类灯、受控改父级和删除。变换工具提供世界与本地空间，导航与快捷键互斥。操作可撤销、重做和重开验证 | I01-D02-T01 | 已归档 · [complete-hierarchy-editing-and-transform-shortcuts](../../../openspec/changes/archive/2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/review-signed.md#b12-result) |
| <a id="i01-d02-t03"></a>I01-D02-T03 | 对象页支持紧凑数值、颜色、贴图槽、继承与覆盖、常用和扩展材质分组。拖动有预览，合法输入按 Enter 或转到另一字段均提交一次，Esc 取消，错误可就地改正 | I01-D02-T02 | 已归档 · [improve-object-inspector-editing](../../../openspec/changes/archive/2026-12-29-improve-object-inspector-editing/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-29-improve-object-inspector-editing/review-signed.md#b4-result) |
| <a id="i01-d02-t04"></a>I01-D02-T04 | 世界、镜头、渲染页归并重复入口，显示当前相机、单位、请求与画面差异。逐灯显示阴影层、预算与接触阴影依赖。关闭不支持的操作并给原因 | I01-D02-T03 | 已归档 · [organize-world-shot-and-render-settings](../../../openspec/changes/archive/2026-12-29-organize-world-shot-and-render-settings/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-29-organize-world-shot-and-render-settings/review-signed.md#b2-result) |
| <a id="i01-d02-t05"></a>I01-D02-T05 | 图形化检查表面、帧耗时、资源和 Pass 依赖。区分当前窗口与最近正常场景。编译、上传和呈现问题可由状态直达相应记录，隐藏面板停止昂贵刷新 | I01-D02-T04 | 已归档 · [visualize-and-link-editor-diagnostics](../../../openspec/changes/archive/2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-29-visualize-and-link-editor-diagnostics/review-signed.md#b4-result) |

### 从一个操作检查到最终消费者

**选择与取景。** 正常受光模式保留图标、手柄、遮挡、MASK、透射与 BLEND 穿透的现有规则。点不到的对象可从层级找到并聚焦。诊断模式就地给出返回受光入口、不可拾取或缺席数量及原因。Material Channels 标识 R 遮蔽、G 粗糙度、B 金属度及 Unlit 例外。没有资格的旧图、诊断图和被遮挡区域不能误改上一个选择。只在最新意图、文档、实体和呈现图像仍匹配时应用拾取。

**场景组织。** 层级新建与编辑通过[已有场景事务](../../../openspec/specs/static-scene/spec.md)。拖动重设父级默认保持世界位姿，成环、不可逆或无法保留变换与灯/相机朝向时说明原因并保持原状。导入节点仍受来源关系约束。删除活动相机时回到导航，撤销后恢复有效引用。工具栏与快捷键共享动作，建议 W/E/R 切换工具、F 聚焦。飞行和输入文本时不触发工具。实体选择不改文档。

**属性编辑。** 名称在前、值在后，重置、单位和覆盖状态可见。窄栏改为多行，数值不靠极宽输入框填满。未编辑的精确值不因显示舍入被回写。粗糙度输入 `0.85` 后切到金属度，回看仍为 `0.85`。色块可展开选择，明确线性值与显示色的转换。切换实体或 Primitive 后从标有新目标的合理位置开始。旧草稿绝不能落到新对象。一次手势只记一条历史，取消、系统失焦与非法输入不产生半次修改。

**范围分明。** 对象页管理局部变换、组件、材质和纹理覆盖。世界页管理环境与雾介质。镜头页管理取景来源、镜头、曝光和对焦。渲染页按路径与质量、阴影、屏幕效果、成像分组，列明当前 View 的雾、景深、抗锯齿和调色等请求。全局快捷入口跳转同一编辑器，选灯时不再附带一长列曝光参数。现行规格要求的 Inspector 与 View Settings 双入口在相应 change 中明确调整，仍可查实际值和历史。不要从绘制结果反写请求。

**图形化诊断。** 表面预览优先给图像留空间，比例、通道、层、观察范围和图例可调，元数据折叠到图旁。观察范围只影响诊断图。用小曲线、容量条和可展开的 Pass → 资源 → 消费者关系解释成本。点选对象能定位有关记录。正常场景与仅 UI 的图分开标识，历史采样可暂停查看，GPU 缺样留空，详细数据尚未采集时说明。控制台默认突出警告与失败，重复正常记录合并后仍可查询。Shader 失败直接显示首条错误、文件和位置，可复制全文，保留上一有效代并显示恢复结果。

**整体验收**　沿参考场景完成“新增灯 → 命名主灯 → 拾取并聚焦球体 → 调粗糙度 → 调照度与曝光 → 检查阴影层和渲染图 → 撤销并重做”。不需挪面板、查源码或修改场景参数来放大诊断图。另用混合与透射同屏、迟到拾取、相机捕获中失焦和 Shader 失败后恢复各查关键边界。飞行、环绕、平移与手柄交接需在可见窗口操作，无法可靠模拟的手势保留待验证。
