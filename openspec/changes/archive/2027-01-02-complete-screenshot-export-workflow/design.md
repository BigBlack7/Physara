# Design

## Context

[I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) 的动机见[提案](proposal.md)。[布局](../../../../Editor/Panels/WorkspaceLayout.cpp#L255)先画菜单和底栏，再测视口。[菜单](../../../../Editor/Panels/Workspace.cpp#L1347)只交出来源枚举。[会话](../../../../Editor/Session/EditorSession.cpp#L1306)封存 ImGui 绘制数据后应用编辑，最后才交出视口请求。[主循环](../../../../Runtime/Main.cpp#L497)交给截图队列受理，同轮即可构图。关闭菜单的输入已处理时，封存的绘制数据仍可能包含菜单。

[取源](../../../../Runtime/ScreenshotReadbacks.cpp#L436)已区分三路颜色。[当前命名](../../../../Runtime/ScreenshotEncoding.cpp#L72)在复制完成后使用类型、时钟、进程和请求号，没有作品信息。[工作区详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L234)已有固定活动槽、按号取消、最近结果、拒绝和各来源未解决问题，成功路径目前只作为文字出现。

## Goals / Non-Goals

- 让用户选择的输出、实际接受的复制和最终文件可按同一请求核对。保持[现有所有权](../../../../Docs/Architecture/Runtime.md#owners)，UI 只提供值意图，Runtime 持有队列和发布资格，Platform 执行显式系统操作。
- 复用[既有像素合同](../../../specs/editor-screenshot-capture/spec.md)与[图内读回](../../../../Docs/Architecture/Lifetime.md#readbacks)。不增加截图专用渲染、桌面抓取、清屏重画、持久化图库、导出配置或任意路径执行入口。

## Decisions

<a id="choice"></a>
### 1. 先说明预计输出，受理时复核目标

保留三个英文菜单动作，固定行位展示来源、格式与预计宽高。紧邻可查范围和目录，长路径在有界区域展开或滚动。窄窗保留动作和完整说明的入口，键盘操作可达。目录取自 [Runtime 解析结果](../../../../Runtime/ScreenshotEncoding.cpp#L53)，只展示解析所得的绝对目录。无目录时明确拒绝，能解析也不预告一定写入成功。展开菜单不创建目录、占用请求号或申请 GPU 资源。

| 来源 | 选择前的像素依据 | 最终匹配的颜色与边界 |
|---|---|---|
| SceneHDR | `layouts.render.rect.extent` | [场景合成](../../../../Engine/Renderer/Paths/Forward.hpp#L239)的 `composite.hdrColor`，从矩形本身的左上角复制。透明后、雾前，排除时域、镜头、显示处理及 UI。按该帧有限正预曝光除一次，FLOAT RGB EXR 保存超白、scene-linear、Rec.709/D65 和原始曝光元数据 |
| ViewOutput | `layouts.display.outputExtent` | [干净显示色](../../../../Docs/Architecture/Output.md#editor-output)，保留完整画布和留边，随实际生效的雾、后处理、AA、缩放和显示变换，排除编辑叠加与 UI |
| FrameOutput | `WindowState.framebufferSizePixels` | 本次取得目标的客户区合成色，保留正常绘制的面板、文字、图例、手柄、叠加或占位。两个 PNG 均从左上起行，保持实际 8 位 sRGB RGB 色码及标记，不再转一次 Gamma |

[菜单早于测量](../../../../Editor/Panels/WorkspaceLayout.cpp#L267)，采用按需回传的值快照。菜单展开时通过 [ScreenshotActions](../../../../Editor/Session/ScreenshotTypes.hpp) 申请刷新。Runtime 在本轮 [Advance](../../../../Runtime/ScreenshotReadbacks.cpp#L138) 按最终请求生成下一轮可展示的预计值，合用已有的目标判定。主路按导航或实体相机和 [Viewport::Request](../../../../Editor/Viewport/Viewport.cpp#L432) 的两套独立取整结果调用 [ResolveViewLayouts](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L113)。窗口直接用宿主度量，独立于主路。首次缺测、已知失配或暂停后资料不再适用时标出待测或不可用，后续有效轮次刷新。没有展示或请求需求时不持续解析截图布局。

[工作区](../../../../Editor/Panels/Workspace.cpp#L1230)随窗口交换回执保留已显示的菜单与详情控件。确认和主键按下即使尚在 ImGui 的未消费队列，也用事件序号关联原来的焦点或命中区域。排队及按住期间保留结果的行序和滚动范围，动作仍按当前资格、原来源、完整请求号及控件身份复查。失焦、入口消失或记录淘汰即撤销对应操作。

选择随动作带回该项展示依据。主路比较 Scene、View 和两套完整布局，窗口比较窗口身份、物理宽高和度量代。目标换代时旧按下不能转给新行。受理前若编辑、停靠或尺寸变化使选择不符，提示目标已变，要求重新选择，不签发编号。已受理后遵守原失效条件，主路暂停无布局时待恢复再核，窗口目标不因文档切换单独过期。同目标的普通相机移动和曝光修改无需使已获复制失效。历史有效画布可能仍是旧图，直接拿它填尺寸会掩盖缩放或固定宽高比变化。预计尺寸只用于选择，不能证明合格颜色已经产生。

<a id="capture-frame"></a>
### 2. 按当帧 UI 内容准入窗口复制

- [Workspace](../../../../Editor/Panels/Workspace.cpp#L1488) 在绘制 File 下拉、截图子菜单及附属提示时记录这一批的可见性，含点击关闭的当轮。随[当轮 EditorFrame](../../../../Editor/Session/EditorSession.hpp#L31)交给 Runtime，下一轮重新产生。常驻菜单栏、其它面板、无关弹层和普通状态摘要仍是可拍内容。仅查点击后的弹层开关会漏掉已提交的绘制，固定延迟一轮也无法处理重开、无槽或重试。
- 触发时正常占一个请求槽，等待菜单期间仍为原排队项，详情标明等待原因。[正常候选](../../../../Runtime/Frame.cpp#L1782)只在本次 UI 确实合成且不含触发菜单时提供窗口颜色给截图队列。其它时候仅撤去窗口截图来源，保留图本身的 UI 和呈现终态。重建候选沿用同批 UI 事实，再核当前来源。不会通过修改绘制列表、擦像素、补旧图或等待桌面交换去除菜单。
- [选择器](../../../../Runtime/ScreenshotReadbacks.cpp#L503)按原序挑选最早可准入的一笔。菜单遮挡不能阻塞合格的主路复制。主路仍核对实际受光角色、两种阴影诊断、测试图、可见采样及布局。诊断未获准而实际交付普通受光时仍可使用。窗口可以独立截取正常 UI 中的诊断或占位。[安全 UI 硬拒绝](../../../../Runtime/Frame.cpp#L2627)按原原因收束待取源的窗口请求，实际已发复制仍归原提交。暂忙、无呈现槽或可恢复等待不虚构硬失败。
- 沿用三槽、单图 64 MiB、整块 staging 与紧密原始像素各 96 MiB 的额度。[准入](../../../../Runtime/ScreenshotReadbacks.cpp#L392)与 [OpenGL](../../../../RHI/OpenGL/Staging.cpp#L109)、[Vulkan](../../../../RHI/Vulkan/CommandTextures.cpp#L114) 创建缓冲共用[行距计算](../../../../RHI/Common/Utils.cpp#L39)。端点按包含末行填充的整块缓冲计费，复用较小矩形仍按原分配计算，CPU 只计有效像素。无合格窗口源时不为它申请端点或声明复制。截图专属拒绝与共享压力仍按[原候选对照](../../../specs/editor-frame-graph/spec.md)区分。仅完整接受的实际复制取得交付资格。按原 Graphics 票据设置 EventQuery，后续非阻塞轮询，按实际行距复制，成功解除映射后交给独立 CPU 作业。无效前缀只退休，图计时、窗口呈现与文件发布各用自己的结果。

<a id="file"></a>
### 3. 作品名跟随实际取源，文件提交仍由原作业裁决

[场景路径](../../../../Editor/Session/SceneDocumentTypes.hpp#L116)可在另存回执时独立改变。统一按复制所选生产帧固定作品标签。主路使用与实际场景匹配的活动文档，窗口使用该批 UI 所属工作区的作品名。窗口若在排队时跨文档，名称反映实际拍到的工作区。取得复制后改名、切项目或切文档不得重算标签。主路原有过期检查仍生效。只在有取源需求时传递有界自持值，候选撤回则丢弃。标签随 [ScreenshotImage](../../../../Runtime/ScreenshotEncoding.hpp) 进入槽和作业，不借用文档、绘制数据或列表行。直接等到 [CopyToJob](../../../../Runtime/ScreenshotReadbacks.cpp#L646) 再读当前文档会把旧图归错作品。

使用 `类型-作品-时间-进程号-请求号.扩展名`，例如 `ViewOutput-展厅.v2-20270102T140305-8240-7.png`。保留类型前缀，时间只帮助排序。只取文件叶名并整体去掉末尾的 `.scene.json`，保留内部点号及合法 Unicode。未命名或无作品使用 `Untitled`。只清理文件名片段中的分隔符、控制字符、非法字符及危险结尾，按完整字符缩短并为类型、区分后缀和扩展名留空间。不可表示的路径或分配失败返回该笔原因。合法文件名不经界面转义后写回。

[编码作业](../../../../Runtime/ScreenshotEncoding.cpp#L287)继续向 `%LOCALAPPDATA%\Physara\Screenshots` 写入，目录与项目、工作目录和安装位置独立。复用 [WriteNewLocalFile](../../../../Engine/Core/ResourceIO.cpp#L954) 的单叶名校验、同目录临时文件及无覆盖重命名。直接以最终提交裁决重名，避免预查和提交之间的竞争。失败保留已有文件，清理本次临时输出，无成功路径。取消或过期在 [ResourceCommit](../../../../Engine/Core/ResourceIO.hpp#L175) 取得提交资格前可撤销发布，之后按实际结果结束。退出时仍停止受理、撤销可取消写入、收拢作业并完成原 GPU 保活责任。

<a id="locate"></a>
### 4. 从成功记录定位，独立反馈系统操作

[截图详情](../../../../Editor/Panels/WorkspaceFeedback.cpp#L360)沿用请求号、固定槽、最近三条和各来源未解决错误。保留入队拒绝、过晚取消、前一文档和失败信息。只在已发布的成功记录提供 `Show in folder` 和 `Copy path`。动作按完整请求号、来源及该次实际路径绑定，复用原来固定按下行和滚动范围的处理，补齐定位按钮。记录被淘汰或中断时撤销旧手势。新结果、其它来源的成功和定位操作都不能清除无关故障。

- 本轮按实际绘制顺序登记全部结果行，含按住或释放期间追加的行。只由已交换布局确认行序和内容坐标。下一次操作即使紧跟上次释放，也能保持原记录的位置。已淘汰的行不进入新布局。
- [结果列表](../../../../Editor/Panels/WorkspaceFeedback.cpp#L202)随同一子窗口的交换回执保存滚动偏移、内容高度和窗口度量。ImGui 在开始子窗口时就可能按上一轮布局收紧滚动范围。原操作仍在排队或按住、或上轮布局未交换时，先为已显示的内容保留范围。只在未收到主动滚动时恢复被自动缩减的偏移。已交换且没有操作待完成时恢复自然高度，菜单和详情不共用位置。
- [截图结果行](../../../../Editor/Panels/WorkspaceFeedback.cpp#L449)分别分配 ImGui 控件作用域。同一入口只有原记录与正文仍匹配才延续作用域。新行避开本轮和上次交换中已有的编号，防止同秒文件名中的请求号与上层编号一起造成按钮冲突。这个编号只服务界面。动作仍核对原请求号、来源和具体控件，复制读取当前记录的完整原文。
- 复制沿用[剪贴板核对](../../../../Editor/Panels/WorkspaceFeedback.cpp#L132)。显示可以折行或转义，复制使用原始完整路径，保留中文、空格、百分号和字面 `##`。清楚区分复制成功、不可用和无法确认。
- 定位由 UI 交出指名动作，Runtime 在更新最近结果前向原成功记录核对并取得自持路径。参照[原生目录操作时机](../../../../Runtime/Main.cpp#L398)，交还呈现目标后在宿主线程处理一次。退出优先，不在绘制、录制或截图 worker 里调用系统界面。Platform 沿用[系统目录选择](../../../../Platform/FolderPicker.cpp)的 COM 寿命约定，用 `SHOpenFolderAndSelectItems` 定位并选中已发布的本机文件，由 [PhysaraPlatform](../../../../Platform/CMakeLists.txt) 私有链接 `shell32`。无需新第三方依赖，不拼接命令行，不执行图片或打开任意用户输入。
- 文件已移走、路径无效、系统拒绝或无法请求选中时，按编号说明定位问题并保留完整路径，保存终态不变。定位依据是该笔已发布路径，不跟踪外部移动或根据文件名搜索替代项。系统调用返回只代表请求被受理，实际选中效果由实窗验收。单独显示路径仍需用户手找，自动弹出文件夹又会打断连续截图，因此定位只由用户显式触发。

## Risks / Trade-offs

- 预计值需要一次布局才可用 → 保留稳定行位并说明等待原因。无效输入经[会话规则](../../../specs/editor-session-input/spec.md)收束，不能透传触发拾取或修改作品。
- 菜单反复打开使取源推迟 → 等待原因和按号取消持续可查，保持其余请求与渲染推进。针对窗口度量变化、硬拒绝和在途取消分别核验。
- 成功路径很长或本机无可用 Shell → 在[常驻详情](../../../specs/editor-diagnostics/spec.md)提供原文复制和失败反馈。沿用英文字体与缺字转义，单独验证中文作品在文件系统与复制原文中无损。
- 排除菜单后只看截图容易把旧色当成新图 → [验收](tasks.md#output-checks)同时对照操作、当帧可见标记、真实复制票据和解码像素，保持[两端交付](../../../specs/project-baseline/spec.md)口径。

## Migration Plan

本次只影响后续截图的取帧、名称和操作入口。既有截图保留原位，场景 v1、启动参数、个人设置与已发布文件不迁移。同步[操作指南](../../../../Runtime/Runtime.md#capture)和[安装核查](../../../../Docs/Build.md#scene-files)。回退到旧版仍可使用相同目录，旧版会恢复先前的取帧时机和命名。依赖旧文件名分段的外部工具应改用实际路径。
