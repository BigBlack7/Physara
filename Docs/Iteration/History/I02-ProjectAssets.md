# I02 · 项目资产与作品管理

[迭代索引](../../Iteration.md#i02) · [D01 项目与资产浏览](#i02-d01) · [D02 保存、刷新与导出](#i02-d02) · [下一份计划](../../Iteration.md#i03)

**Optimization · 编辑器界面美化与功能优化 · 2 / 3**

我已经在项目里找到一张贴图，就应该能把它放到选中物体的材质槽。打开场景、拖入模型和换天空也一样。默认流程里手输的路径数应为零。首次保存只填作品名就够了。

<a id="i02-d01"></a>
## I02-D01 · 从项目 Assets 浏览、预览和放置资源

**2026-12-29 · A 建议[开发 M 档](../AgentModels.md#development-tier)（GPT-6.3 Astra，`xhigh`）。** 切换项目时，资源解析、异步缩略图与场景编辑必须使用同一项目根和资源版本。旧项目的迟到结果不能落到新文档，切换失败还需保留原会话。[前置已满足](../../../openspec/changes/archive/2026-12-29-visualize-and-link-editor-diagnostics/tasks.md#d02-acceptance)。

**2026-12-31 · [D01 整体验收通过](../../../openspec/changes/archive/2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)。** [T01](#i02-d01-t01)、[T02](#i02-d01-t02)、[T03](#i02-d01-t03)、[T04](#i02-d01-t04) 与 [T05](#i02-d01-t05) 均已归档。开发版和搬移安装版走通浏览、放置、指派与定位。原版相机和桌子的完整出图与保存重开按计划交 [I03-D02-T01](../Active/I03-EditorRendering.md#i03-d02-t01)。

**问题与方案**　v1.0 的构建将源码树的 `Assets` 写入 `ASSETS_PATH`。本轮开始时，[资源定位](../../../Runtime/Resources.cpp)把项目根和程序位置绑在一起。[浏览器](../../../Editor/Panels/AssetPanel.cpp)不列场景，模型小图取第一张基色图，必须另找路径才能把资源指派到字段。恢复直接使用项目目录的便利，同时保住可搬移安装和单一来源。

**前置与范围**　[I01-D02](../../Iteration.md#i01) 整体验收通过。一个会话使用一个项目根，覆盖现有 glTF/GLB、PNG/JPEG、EXR、场景及其合法依赖。项目内的“导入模型”直接实例化已选来源。项目外用“打开项目”切换根。本轮不做多根合并、外部依赖搬运、通用文件管理器或新的资产数据库。

**依据**　[资源装配](../../Architecture/Runtime.md#runtime) · [资产就绪与采用](../../Architecture/Scene.md#asset-types) · [图像用途](../../Architecture/Scene.md#asset-images) · [安装与采样](../../Build.md#runtime-install) · [运行入口](../../../openspec/specs/runtime-lifecycle/spec.md) · [目录与缩略图](../../../openspec/specs/editor-asset-browser/spec.md) · [CPU 资产发布](../../../openspec/specs/cpu-asset-publication/spec.md) · [静态导入](../../../openspec/specs/static-gltf-import/spec.md)

| 任务 | 可观察结果与验收边界 | 前置 | 状态与 change |
|---|---|---|---|
| <a id="i02-d01-t01"></a>I02-D01-T01 | 区分项目、程序和用户目录。开发构建默认直接使用仓库根的 Assets。安装版保留随包项目，可在界面选择含 Assets 的项目目录并重新进入。显示真实根，验证重名、只读、搬移和取消 | I01-D02 | 已归档 · [select-and-switch-project-roots](../../../openspec/changes/archive/2026-12-29-select-and-switch-project-roots/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-29-select-and-switch-project-roots/review-signed.md#b3-signoff) |
| <a id="i02-d01-t02"></a>I02-D01-T02 | 浏览器增加场景、目录树、面包屑、搜索、类型筛选、列表与可缩放网格。双击打开场景，File 与 Ctrl+O 使用同一目录和动作。过滤后不可对不可见的旧资源误操作 | I02-D01-T01 | 已归档 · [browse-project-assets-and-open-scenes](../../../openspec/changes/archive/2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-30-browse-project-assets-and-open-scenes/review-signed.md#b3-result) |
| <a id="i02-d01-t03"></a>I02-D01-T03 | 目录和类型有图标。可见的纹理与 EXR 无须逐项 Load 就能看到清晰预览，支持放大查看。缩放、透明边、宽高比、HDR 压缩与用途标签可核对 | I02-D01-T02 | 已归档 · [preview-project-textures-and-exr](../../../openspec/changes/archive/2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-30-preview-project-textures-and-exr/review-signed.md#b3-signoff) |
| <a id="i02-d01-t04"></a>I02-D01-T04 | 模型卡片展示实际几何的三维缩略图，匹配源 scene、版本和构图。无贴图也能辨形。等待、失败或超预算用类型图标并说明，浏览不改变主视口与文档 | I02-D01-T03 | 已归档 · [render-model-geometry-thumbnails](../../../openspec/changes/archive/2026-12-30-render-model-geometry-thumbnails/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-30-render-model-geometry-thumbnails/review-signed.md#b4-signoff) |
| <a id="i02-d01-t05"></a>I02-D01-T05 | 双击或拖入视口实例化，完成后选中新实例并可聚焦。纹理拖到合适的槽，EXR 放到世界页或用菜单指派。每个拖放都有同等的选择器操作，成功可撤销，失效或取消无副作用 | I02-D01-T04 | 已归档 · [place-project-models-and-assign-assets](../../../openspec/changes/archive/2026-12-31-place-project-models-and-assign-assets/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-31-place-project-models-and-assign-assets/review-signed.md#b2-signoff) |

### 三处位置，各有用途

| 位置 | 解析和写入规则 |
|---|---|
| 项目根 | 选择包含 `Assets` 的目录，识别用户直接选中的 `Assets` 目录。场景读写、浏览、导入、刷新、依赖和采样都使用同一个已确认根。文档只记 `Assets/…` 相对引用 |
| 程序资源 | Shader 包、工具图标和随程序交付的字体等由本配置定位。开发时可从受控构建配置取得源码项目位置。安装副本整体搬移后不回访构建机，换项目不换程序资源 |
| 当前用户 | 本机布局、最近项目与场景入口、截图各有原属位置。最近记录按项目区分，失效可移除。缓存与预览不写入原模型、场景或素材目录 |

冷启动优先使用明确指定的项目，其次使用构建或安装副本的默认项目。最近项目提供快捷重开，不能暗中覆盖明确的根。项目切换允许建立新会话，沿未保存确认处理保存、放弃或取消，失败保留原会话。读取与保存都校验实际文件范围，拒绝目录越界及不合法的链接目标。显式根失效要告知并允许重选。禁止靠当前工作目录、逐级撞目录或逐文件拼接多个项目来兜底。

正式采样与隐藏运行可明确指定相同项目，保留旧安装包命令的缺省含义。报告可追溯真正使用的项目、输入及程序身份。同步核对[构建说明](../../Build.md#run-options)、[资产目录](../../../Assets/README.md)与[用户入口](../../../Runtime/Runtime.md#start)。

### 浏览和使用同一份资源

- **先找，再用。** 默认进入项目内容，显示当前目录和资源名，路径放详情。场景、模型、纹理、环境动作各不相同。场景用场景图标，不为一张卡片打开整个文档。图标与 Shader 等工具输入不混入普通材质选择。检索和缩放由可用面积决定行列，取消固定五行。过滤或目录刷新后要么目标仍明确可见，要么收起旧详情和动作。仅过滤不能当成源文件已删除。
- **看清内容。** 替换[最近点缩放与模型首张贴图](../../../Editor/ImGui/AssetThumbnails.cpp)。颜色图在正确色域滤波，透明图有棋盘底，数据图不冒充最终着色，EXR 提供可读的全景和独立预览曝光。模型按所选源场景的有效包围范围取景，统一中性背景和预览光，能区分同贴图不同轮廓、相同轮廓不同材质。简化材质要说明。不能把一块基色图标成模型实景。
- **预览有成本上限。** 首屏先有名字和类型，可见项分批细化，滚动不等待整库解码。复用现有资产与渲染能力，禁止逐卡创建长期驻留的完整编辑场景。检查连续滚动、缩放、隐藏、刷新、显式卸载、旧作业迟到和退出。缓存命中看版本和实际用途，未完成的 GPU 引用安全退休。预览不改变主场景选择、历史、曝光、预算结论或截图。
- **放置要有预期。** 默认实例化保留源内相对变换，拖放显示落点，优先有效表面，其次地面网格。无可靠落点时提供明确的原点放置。多 scene 资源可查看名称与编号并选择。完成后显示实例名、根和可编辑子节点，目标不在视野时可立即取景。加载期间若用户另选目标，旧请求不能抢回手柄。换文档或取消后不落入新场景。
- **指派要看目标。** 拖入贴图时标出可接收的槽及其颜色、通道和 UV 解释。无效组合给出原因，保留原值。环境显示背景和照明用途，后续接入 [I03-D01](../../Iteration.md#i03) 的来源选择。普通浏览不产生领域修改，选择器、拖放和菜单使用相同校验。

**整体验收**　从无关工作目录启动开发版，直接在仓库中找到参考场景、桌子、相机、纹理与 EXR，无需复制到 exe 旁。另用两个含同名文件但内容不同的可写项目和搬移安装验证，路径含中文和空格。双击场景、拖入小模型、换纹理和环境、定位来源，操作期间无需手输路径。验证两种不同几何的真实缩略图。大模型在此包检查浏览、放置意图和真实状态，原版大模型完整出图是 [I03-D02](../../Iteration.md#i03) 的硬性验收。

<a id="i02-d02"></a>
## I02-D02 · 刷新模型、保存场景和导出 PNG / EXR

**2026-12-31 · A 建议[开发 M 档](../AgentModels.md#development-tier)（GPT-6.3 Astra，`xhigh`）。** 保存中的编辑、撤销重做、关闭与切项目都要依据同一份已保存内容判断是否放行。刷新采用还要保护实体身份与材质覆盖，阴影和导出需跨后端核对重开后的作品与画面。[前置已满足](../../../openspec/changes/archive/2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)。

**2027-01-02 · [D02 整体验收通过](../../../openspec/changes/archive/2027-01-02-complete-screenshot-export-workflow/tasks.md#d02-acceptance)。** [T01](#i02-d02-t01)、[T02](#i02-d02-t02)、[T03](#i02-d02-t03)、[T04](#i02-d02-t04) 与 [T05](#i02-d02-t05) 均已归档。可写副本走通保存失败后修正、撤销回保存点、跨后端重开与三种导出。刷新冲突取消、确认重建和撤销均已核对。I02 两个工作包均已验收，后续由维护者调度 [I03-D01](../Active/I03-EditorRendering.md#i03-d01)。

**问题与方案**　漏写后缀会让弹窗消失，撤销回保存点仍被提示丢失修改。改四个空格也可能触发重建，保留当前版本又未说明保存限制。接触阴影能保存，依赖的普通阴影却会复位。把保存、版本采用、重开和导出连成一条有明确结果的工作流。

**前置与范围**　I02-D01 整体验收通过。继续采用只读源、稳定实体身份、场景 JSON、实例覆盖与主 View 请求。保留旧 v1 及已有缺省语义，不向旧文档补写新世界的太阳或天空。字段扩展和旧程序能否回读由对应 change 说明。禁止绕过未知字段、来源校验或现有文件保护。没有云项目、自动改写原模型和批量格式转换。

**依据**　[打开和保存](../../Architecture/Scene.md#asset-persistence) · [回读与截图](../../Architecture/Lifetime.md#readbacks) · [场景文档](../../../openspec/specs/scene-document-persistence/spec.md) · [稳定身份与模型采用](../../../openspec/specs/static-scene/spec.md) · [阴影规划](../../../openspec/specs/shadow-planning/spec.md) · [截图](../../../openspec/specs/editor-screenshot-capture/spec.md)

| 任务 | 可观察结果与验收边界 | 前置 | 状态与 change |
|---|---|---|---|
| <a id="i02-d02-t01"></a>I02-D02-T01 | 新建、打开、保存、另存、关闭和切项目共享未保存处理。首次保存选目录填名称，补全一次 `.scene.json`。Enter 确认，覆盖须确认，失败可在原位置修正草稿 | I02-D01 | 已归档 · [unify-scene-save-workflow](../../../openspec/changes/archive/2026-12-31-unify-scene-save-workflow/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2026-12-31-unify-scene-save-workflow/review-signed.md#b7-acceptance) |
| <a id="i02-d02-t02"></a>I02-D02-T02 | 以已成功保存的持久化内容识别保存点。撤销、重做、历史分支、保存中继续修改和取消关闭均不漏报或误放行 | I02-D02-T01 | 已归档 · [track-scene-savepoints-by-content](../../../openspec/changes/archive/2027-01-01-track-scene-savepoints-by-content/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2027-01-01-track-scene-savepoints-by-content/review-signed.md#b2-signoff) |
| <a id="i02-d02-t03"></a>I02-D02-T03 | 刷新能区分纯排版、可证明映射不变的材质或几何变更、结构歧义。显示新旧差异、覆盖影响和保存后果。采用、保留或确认重建都有明确结果 | I02-D02-T02 | 已归档 · [classify-model-refresh-and-preserve-overrides](../../../openspec/changes/archive/2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2027-01-01-classify-model-refresh-and-preserve-overrides/review-signed.md#b5-signoff) |
| <a id="i02-d02-t04"></a>I02-D02-T04 | 普通阴影与依赖它的接触阴影一起保存并重开。界面列明随作品保存与仅本次查看的选项，打开旧文件保留原缺省。核对实际投影与退路 | I02-D02-T03 | 已归档 · [persist-main-view-shadow-settings](../../../openspec/changes/archive/2027-01-02-persist-main-view-shadow-settings/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2027-01-02-persist-main-view-shadow-settings/review-signed.md#b5-signoff) |
| <a id="i02-d02-t05"></a>I02-D02-T05 | 截图前能辨认内容、尺寸、格式和输出位置。窗口截图避开触发菜单，完成可定位文件。失败、取消及目标失效有回执 | I02-D02-T04 | 已归档 · [complete-screenshot-export-workflow](../../../openspec/changes/archive/2027-01-02-complete-screenshot-export-workflow/tasks.md#archive-result) · [签收](../../../openspec/changes/archive/2027-01-02-complete-screenshot-export-workflow/review-signed.md#b4-signoff) |

### 对照时不能损失的行为

- **文件安全。** `Ctrl+S` 首次保存进入作品命名，再次保存原位更新。预览完整目标路径，列出合法目录。只读、名称冲突、源缺失、提交失败都不改变原文件或活动路径。另存成功后才更新路径与浏览器。取消打开、放弃失败和迟到结果不替换旧文档。先保存再退出时有新编辑必须重新确认。
- **保存点与异步版本各司其职。** 持久化内容回到成功保存点时星号消失。再重做则出现。分叉后即使历史深度相同也不能报已保存。新编辑仍受版本保护，保存中的旧快照不能放行一次过期关闭。切标签、选择、调整布局和查看诊断不弄脏场景。无须每帧序列化全场景。
- **刷新按证据分级。** [导入指纹](../../../Engine/Asset/GltfImport.cpp)仍标识真实来源字节。能否保留实例覆盖另看节点、Primitive、材质槽和依赖关系。用同一简单 GLB 依次只加 JSON 空白、只改基色、只移顶点作正例，三者都能在证明关联后显式采用。保留稳定 ID、变换和兼容覆盖。重排同名节点且缺乏可靠关联时必须列出影响并等待确认，不能按名称或数量猜配。选择保留时提示当前仅在会话内有效、保存受阻的原因与恢复入口。普通采用和确认替换均需实际验证撤销/重做。
- **重开核对成片。** 补齐主 View [普通阴影请求](../../../Engine/Renderer/Lighting/ShadowPlan.hpp)，包括总开关、过滤、边长、距离、级联、过渡、影响交付的预算等。用户设定与设备上限分开处理。保留接触阴影、环境、曝光、调色和路径等原有创作值。诊断层、GPU 句柄、票据、窗口同步、选择和布局留在各自运行期。用三灯、PCF 512 与 High 接触阴影同输入跨进程检查正常受光。容量不足时应能逐灯解释缺了哪些面及原因。
- **导出来源明确。** SceneHDR 是有效区域的场景线性 EXR，标清预曝光还原、雾和后处理边界。ViewOutput 是带留边的干净显示 PNG。FrameOutput 是真实窗口合成 PNG，等待触发菜单收起后取得符合请求的帧，不涂掉已录入的 UI。名称能辨别作品和类型且不覆盖同名文件。状态与定位入口独立于下拉菜单。窗口变更、队列满和取消按实际源资格收束。

**整体验收**　在可写副本中从浏览器打开参考场景，编辑灯、材质、阴影，另存中文名，继续编辑并撤销回保存点，退出并换后端重开。比较作品引用、被编辑字段和匹配画面，核对三类导出。另走一次保存失败后修正、一次刷新冲突和取消、一次确认重建并撤销。不得用破坏维护者素材或覆盖参考原件的方式检查。
