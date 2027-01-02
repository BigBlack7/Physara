# Design

## Context

[I02-D01-T02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t02) 的[前置](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)已把读写约束在一个确认的项目根内。以下是提案基线 `8fbbb5e` 的行为。

| 位置 | 当前事实 | 本项要处理的后果 |
|---|---|---|
| [Core 枚举](../../../../Engine/Core/ResourceIO.cpp#L534)与[资产扫描](../../../../Engine/Asset/AssetManager.cpp#L207) | 只返回普通文件和一个不完整原因，扫描三个分类后才筛后缀 | 空目录无从展示。简单追加 Scenes 会让场景占满现有额度，或让场景目录错误阻止原有模型缺失判定 |
| [Assets 面板](../../../../Editor/Panels/AssetPanel.cpp#L106) | 每帧生成过滤索引，按枚举序号筛类型，固定五行。详情直接读会话选择，模型候选另画 | 旧选择在筛选后仍可操作。单独隐藏选中行也挡不住候选确认 |
| [工作区](../../../../Editor/Panels/Workspace.cpp#L1125)与[会话](../../../../Editor/Session/EditorSession.cpp#L1184) | File 与 Ctrl+O 共用 OpenScene，进入路径框。只有可见 Assets 触发初次扫描 | 选择器可能在空快照上一直等待。切根时仅重置后端选择也会遗留旧控件 |
| [已有文档入口](../../../../Editor/Panels/DocumentPanel.cpp#L61) | 最近场景已有自持路径，干净文档直接请求，脏文档进入带版本的确认 | 可复用已选目标的处置与 [Open 校验](../../../../Editor/Session/SceneDocuments.cpp#L402)，避免平行实现 |

## Goals / Non-Goals

**目标**　一次目录发布供两处 UI 读取。用户在某个项目、目录和结果内发起操作，直到会话接收都能核对原目标。文档和加载服务继续分别裁决真实读写与版本采用。

**边界**　遵守[启动与项目归属](../../../../Docs/Architecture/Runtime.md#runtime)、[工作区输入](../../../../Docs/Architecture/Scene.md#editor-input)、[资产就绪](../../../../Docs/Architecture/Scene.md#asset-types)和[文档提交](../../../../Docs/Architecture/Scene.md#asset-persistence)。仅增加内存中的浏览状态。不改变项目默认值、存档格式、扫描以外的加载策略、图形接口或现有目录权限。无文件监听、写入探测、重命名、移动或跨项目合并。

## Decisions

<a id="catalog"></a>
### 1. 共用一次扫描请求，分别保留场景与资产的完整性

[目录合同](specs/editor-asset-browser/spec.md)由 [AssetManager](../../../../Engine/Asset/AssetManager.hpp#L283) 的现有目录作业交付。同一请求携带固定的 ProjectRoot，在同一后台作业内分别枚举原三类和 Scenes，完成后一次发布。保留 [Core](../../../../Engine/Core/ResourceIO.hpp#L151) 固定祖先、核对项目与 Assets 身份、跳过重解析项、逐组件记录名称规则的路径。补充实际观察到的可进入目录，包括空目录。目录打开与身份检查通过后才登记。缺少分类按空处理，跳过重定向、枚举失败或截断时指出不完整范围。文件列表不能证明正文可读或允许直接访问。

- 原三类保持合计 4096 个文件、16384 次访问、路径 1,048,576 个原生字符单元和深度 32 的现有上限。Scenes 单独沿用同一组上限。两次枚举分别限制新增目录记录，拟各不超过 4096 项和 1,048,576 个路径单元，不挤占文件额度。目录表满则显式标记导航不完整，仍按文件额度枚举。已列文件的祖先可从其受控路径恢复，派生节点同样计入目录上限，无法展开时仍可从所属分类检索文件并查完整路径。
- 快照内原三类有序条目保留 [FindExact、FindModel 和 Missing](../../../../Engine/Asset/AssetManager.cpp#L186) 的输入。另带 Scenes 中普通文件的完整相对路径、逐组件查找规则及独立的完整性结果。Editor 在换快照时用 [SceneDocumentPath::Parse](../../../../Editor/Session/SceneDocumentRead.cpp#L27) 识别后缀前有名称的 `*.scene.json`，保持后缀大小写和组件规则。只解释路径。Engine 不依赖 Editor，场景与文件夹均不加入三种可加载的 CatalogKind，避免落入[纹理别名归并](../../../../Engine/Asset/AssetManager.cpp#L496)、[登记查找](../../../../Engine/Asset/AssetManager.cpp#L872)或缩略图分支。
- [发布](../../../../Engine/Asset/AssetManager.cpp#L690)沿用请求号、取消和关闭规则。原三类完整性继续决定 [SceneImport](../../../../Editor/Session/SceneImport.cpp#L65) 与[模型采用](../../../../Editor/Session/AssetBrowser.cpp#L485)能否判定缺失。场景侧、目录展示侧分别报告问题。作业未获接纳、执行失败或被取消时保留同项目上次快照，标明本轮状态。部分结果可浏览，未观察项待定。分开枚举增加一次有界的目录工作，换取独立的缺失证据。另建 File 专用扫描器会产生两套取消点、排序和发布时间。

<a id="views"></a>
### 2. 同一目录，两份临时视图

[AssetBrowser](../../../../Editor/Session/AssetBrowser.hpp) 在 CPU 边界随已发布快照更新可浏览的名称、分类和父子关系。索引只在其对应快照内有效，借用期间保留该快照。新索引准备失败时报告原因并允许重试，禁止用旧索引访问新快照。节点按父目录和真实组件区分，精确拼写优先，仅凭本次观察到的目录规则匹配合法别名。相似名称、仅大小写不同且可独立打开的文件不得合并。路径匹配与排序使用原文，显示才经过 [PanelUi](../../../../Editor/Panels/PanelUi.cpp#L261)。

| UI 所有者 | 初始位置与状态 | 退出与恢复 |
|---|---|---|
| [AssetPanel](../../../../Editor/Panels/AssetPanel.hpp) | 首次从 Assets 展示直接子项，默认列表。保留本次会话的目录、展开、查询、类型、显示方式与格子尺寸 | 同根隐藏再开可继续浏览。当前目录经刷新无法定位时退回仍可确认的祖先并说明，不把未确认当成删除 |
| [DocumentPanel](../../../../Editor/Panels/DocumentPanel.hpp) | Open 时使用同一导航和检索逻辑，仅显示 Scenes。沿用 Assets 当前有效的场景子目录，否则从 Scenes 根开始。独立查询和临时目标 | 允许回到 Scenes 根。取消不更改 Assets 的目录、过滤和选择。下次进入重新取当前项目 |

[WorkspaceFrame](../../../../Editor/Panels/Workspace.hpp#L251) 分开表达目录需求与缩略图需求。两处任一需要目录便在绘制后调用现有 ShowCatalog，重复请求合并。选择器可查看状态、刷新和重试，关闭选择器只撤销自己的交互，不误取消另一处使用的扫描。已发布后仅在明确刷新时重扫，本项不承诺磁盘实时同步。切根成功在 [ResetProject](../../../../Editor/Session/EditorSession.cpp#L857) 同一边界清理两处旧目录、过滤、选中、焦点请求和按下记录。取消或切根失败保留原浏览上下文。

目录树与面包屑共享当前位置。无条件时显示直接子项，非空路径搜索或指定类型时返回当前子树内满足所有条件的文件，保留现有英文片段匹配。选择器限定 Scenes 是范围限制，未输入查询时仍可逐级浏览。用相对父路径区分同名结果，详情可查完整路径。键入、切换类型、导航及换快照时重算当前结果，滚动与网格尺寸变化仅重排。过滤不启动扫描或解码。另建一套持久索引需要处理项目迁移和失效，当前有界快照足够支撑本项。

<a id="eligibility"></a>
### 3. 把可操作的目标与在途工作分开

- [会话选择](../../../../Editor/Session/AssetBrowser.cpp#L250)仍由浏览器持有。文件目标是带类型的值，区分场景路径与原有 BrowserAsset，后者保留默认源 scene 和显式 0 的区别。目录导航不产生文件选择。只在当前结果重新定位到原来源时显示匹配的详情，单纯滚出裁剪区可保留明确标有来源的详情。条件排除或部分刷新找不到时，立即收起旧详情、草稿及按钮，保留待定位身份。清空条件可恢复同一选择，必须重新激活。完整刷新确认缺失才按原规则退役。
- 控件身份使用项目与文档上下文、类型、完整路径及适用的源 scene。通过原始字节区分 `##`、`###` 和截短后同名的标签。交互开始时记住对应条目与当时的结果、命中范围和操作资格。结果变化或重排时撤销失效手势，双击要求两次均落在同一有效目标。仅反馈文本变化不改变控件位置。候选按钮另核对候选号与其指定来源。隐藏目标时收起旧操作，候选进度仍可查。重新定位并核对来源后才允许采用或重新实例化，按原候选号保留取消途径。
- 绘制时从当轮结果收集值意图，不能把旧索引带到提交阶段。封存后由 [EditorSession](../../../../Editor/Session/EditorSession.cpp#L1713) 统一复核目标、当前项目、文档与操作资格，覆盖单独转入 SceneImport 的 Instantiate 和 [Handle](../../../../Editor/Session/AssetBrowser.cpp#L294) 内的 Load、刷新、卸载、模型源选择及候选处置。只给按钮加禁用样式遗漏了快捷键和延后的释放。已接受的导入、共享加载和源核对仍按原请求结算，过滤不调用卸载或取消。
- [Scene status 定位](../../../../Editor/Panels/WorkspaceFeedback.cpp#L584)现只[清过滤并唤起面板](../../../../Editor/Panels/WorkspaceLayout.cpp#L271)。改为带原模型和源 scene 定位父目录、展开并滚到对应条目。若目录尚未到达，保留同项目的单次定位，用户另选或换根后作废。部分结果、确实缺失及固定版本分别说明，保留原来的恢复入口。

<a id="open-scene"></a>
### 4. 选择和替换分两步，所有入口只提交一次 Open

按[工作区输入增量](specs/editor-session-input/spec.md)和[文档增量](specs/scene-document-persistence/spec.md)扩展 [OpenScene](../../../../Editor/Panels/Workspace.cpp#L1125)。File、Ctrl+O 和状态详情的 Open 重试在没有预选目标时进入同一个选择器。Assets 中已有明确目标的双击或 Enter 走同一动作的已选路径分支。最近场景也复用已选分支，保留其按项目身份验证的独立来源。用模态承载短期选择可在底区收起、视口专注时直接打开，强制切换停靠页会打断用户布局。

1. **选目标。** 列表与网格单击只选中。选择器提供可见 Open 按钮。场景条目明确取得键盘焦点后，首次 Enter 确认。搜索框内的 Enter 只归编辑控件。保留可切换的项目相对路径输入，手输和目录选择显式互斥，允许访问快照尚未列到的合法文件。目录选定的 UTF-8 路径直接按值传递，不经过 [2048 字节草稿](../../../../Editor/Panels/DocumentPanel.hpp#L116)。选择器状态变化时不自动打开首项。
2. **取资格。** 快捷键沿 [ApplyShortcut](../../../../Editor/Panels/Workspace.cpp#L2370) 与 [ActionRouter](../../../../Editor/Session/ActionRouter.cpp) 处理。工作区核对文件占用、输入有效性、文档、手柄和相机状态，模态只允许自己的操作。目录服务不可用时说明原因，保留原有路径入口的可用条件。[DrawDialog](../../../../Editor/Panels/Workspace.cpp#L1913) 先于 Assets 绘制，快捷键在[布局后](../../../../Editor/Session/EditorSession.cpp#L1584)解释。在原有弹层层级登记下一次确认。首个合格文件意图占用本轮入口，后续操作不能改写它。当次鼠标释放、Enter、Repeat、Esc 和失焦批次不能传给接替的控件或视口。
3. **固定路径。** 共享 [RequestRecent](../../../../Editor/Panels/DocumentPanel.cpp#L61) 已有的固定目标处理，提取通用的已选场景入口。选择阶段的行号只用于本帧。接收后持有项目身份、原始路径和文档版本，不再从光标或过滤结果推导。干净文档发出一次 FileIntent。未保存时清楚显示打开目标，保留独立 Save to 草稿、保存后继续、放弃和取消。确认版本改变时撤销旧按下，再对新版本明确确认。原生关闭、切根或换文档使旧请求失去资格。
4. **按原合同打开。** [ApplyFileIntents](../../../../Editor/Session/EditorSession.cpp#L932) 交给 [SceneDocuments](../../../../Editor/Session/SceneDocuments.cpp#L508)。保存后继续仍取实际保存结果和持久化版本。打开时重新检查项目根、分类、路径与正文，按 [v1 恢复](../../../specs/scene-document-persistence/spec.md)核对实际依赖。目录没有固定文件字节，同一路径重新打开的是当时通过校验的内容。只在完整发布后切换文档、主 View 请求并登记最近场景。失败或取消保留原会话及已成功的保存，在 Scene status 区分目标、当前路径、失败阶段与重试。原有冻结、取消和迟到回执规则不变。

<a id="layout"></a>
### 5. 让可用面积决定布局，图标与内容共用一次命中

[Assets](../../../../Editor/Panels/AssetPanel.cpp#L115) 按实测字号、间距和剩余区域安排导航、内容和详情。目录树在窄区可收起，面包屑保留当前层及可回退祖先。优先保留可滚动的内容区，详情可折叠或独立滚动，扫描和加载反馈使用稳定位置。按实测宽度取至少一列，末行向上取整，列表按项、网格按行裁剪，缩放控件调整格子边长。切换布局时用原目标或首个可见来源重新定位。避免沿用原五行占位，也不靠加载完成的图片尺寸决定行高。

- [folder 与 scene](../../../../Editor/ImGui/EditorIcons.hpp) 使用已有[程序图集](../../../../Docs/Architecture/Output.md#imgui-renderer)。文字与装饰共享一个焦点和命中框。适配英文界面、长路径与缺字显示退路，不改变真实 UTF-8 字节。
- 沿用 [AssetThumbnails](../../../../Editor/ImGui/AssetThumbnails.cpp#L250) 的版本、用途和预算。只对真实进入裁剪区的预览框取当前登记，优先提交有合格内容的需求。目录、场景和未加载项不占用每帧有限的预览需求名额。超出预算时保留可辨的类型与状态。缩放只改变显示框，保持纵横比。沿用 64 像素边长、32 项、4 作业的上限，不引入自动 Load 或更换模型预览算法。
- [封存 UI](../../../../Editor/Session/EditorSession.cpp#L1156) 前交付当轮需求，隐藏、全裁剪和失效目标撤去新需求。切根清理和[在途保活](../../../../Docs/Architecture/Lifetime.md#retirement)继续依照原提交处理。列表与网格复用同一条目呈现与操作逻辑，避免添加第二套缩略图缓存和销毁路径。

## Risks / Trade-offs

- **额外目录开销** → 场景与资产分别受限，目录仅在需要时启动。用单侧超量、空目录及取消后重试验证另一侧仍可用。界面只处理已发布名称，不能等待正文或依赖。无提速承诺。
- **异步重排与旧动作** → 在按下和松开之间换过滤、刷新、换项目、切布局，核对实际加载登记、模型候选、文档和磁盘。已接受工作看真实回执，不能只看按钮是否消失。
- **可见空间与缩略图预算** → 窄栏、长路径和小网格可能同时显示超过缓存上限的项目。核对末行、输入焦点、图标退路及两端实际画面。预览质量改版由 T03、T04 承接。
- **复用 Open 时误写或误开** → 同名不同目录及两个项目做对照，分别在确认前后换目标、取消、令依赖失效及保存期间再编辑，检查目标和实际保存结果。

## Migration Plan

重新构建受影响模块和正式程序，随 [Runtime 指南](../../../../Runtime/Runtime.md#example)更新打开、浏览、刷新和失败恢复步骤，核对[参考输入](../../../../Assets/README.md#forward-参考场景)。保留 `Assets###Physara.Assets` 停靠身份、英文命令、旧路径输入和最近记录格式。无需重写项目、场景、布局或个人记录。回退使用上一完整程序及配套资源，仍可按原相对路径打开。
