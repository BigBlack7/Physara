# Design

## Context

本设计只承接 [I01-D01-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t02)。现状以 `541bdd9` 为准。[前置实测](../2026-12-21-establish-default-editor-workspace/tasks.md#a-checks)可复用操作路线。其截图、命中坐标和采样尺寸仅描述上一版。

| 入口 | 已有行为与约束 |
|---|---|
| [GlfwPlatform](../../../../Editor/ImGui/GlfwPlatform.cpp)、[EditorSession](../../../../Editor/Session/EditorSession.cpp) | 主线程串接 GLFW 回调，开始帧时分别写逻辑尺寸和像素比。宿主另发内容缩放。会话在控件绘制前后收集键盘、弹层和活动项占用 |
| [WorkspaceLayout](../../../../Editor/Panels/WorkspaceLayout.cpp)、[ScenePanels](../../../../Editor/Panels/ScenePanels.cpp) | 已按字号限制分栏，宽度低于 66 em 会让出左栏。树按版本建立投影，以句柄标识行，按等高可见行绘制，尚无名称框 |
| [AssetPanel](../../../../Editor/Panels/AssetPanel.cpp)、[Log](../../../../Editor/Diagnostics/Panels.cpp)、[DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp) | 已有路径及消息过滤、打开、导入和另存路径草稿。部分可选项直接用路径或名称作标签。[Window 菜单](../../../../Editor/Panels/Workspace.cpp)已有标题缺字码点预览 |
| [UiRenderer](../../../../Editor/ImGui/UiRenderer.cpp)、[UiTextures](../../../../Editor/ImGui/UiTextures.cpp) | 正式会话使用默认字体和动态 Alpha8 图集。仅 CPU 的会话另走静态构建。纹理边长上限 2048，上传 16 MiB、驻留 32 MiB，上传按每像素 4 字节计。现有启动合同要求基础字体及首次上传成功 |

## Goals / Non-Goals

**目标**　用英文工作流检查当前字段、相近名称、路径及可见结果。跨屏前后的原生窗口、窗口截图和点击位置相符。按[输入与布局](specs/editor-session-input/spec.md)和[文字合成](specs/editor-ui-rendering/spec.md)验收。

**边界**　沿用单窗口、现有停靠、基础字体、输入接口、领域事务和文件格式。无新增图标、命令体系、翻译、外部字体、输入法协议、数值提交策略或项目浏览器。沿用原有预览和显示变换。

## Decisions

<a id="scope-decision"></a>
### 1. 按维护者的英文工作流收窄验收

2026-12-21，维护者明确个人使用英文界面，场景、模型等也用英文命名，层级检索交 A 判断。由此调整初稿的两处建议。

- **英语界面和输入。** 使用英文名称、数字、单位、空格及符号检查输入、显示、过滤、截图和另存重开。取消 T02 中文字形覆盖、中文输入法候选与中文检索专项。不随包引入补充字体，不增加对本机字体的依赖。这样能沿用已验证的启动和安装方式。仍遵守[文档持久化](../../../specs/scene-document-persistence/spec.md)及[窗口输入](../../../specs/window-input/spec.md)的 UTF-8 和已提交字符合同。英文是验收样本的选择，程序不会拒绝原本合法的非英文路径。
- **复用已有过滤入口。** Assets 的路径和 Log 的消息已经能检验文本输入、过滤、清空与焦点。Hierarchy 本次核对看清、选对和查看详情。另加临时过滤框需要提前决定折叠祖先、清空和选择定位的关系，这些交互随 [I01-D02-T02](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t02) 的搜索定位及改名一起设计。保留当前树投影、展开状态和稳定实体句柄。

**计划衔接**　依[职责分工](../../../../Docs/Iteration/Workflow.md#change-scope)，C 同步 [I01-D01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01) 的 T02 行、视觉细节及整体验收，并记录[试用 21](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中文专项取消的原因。保留试用 10。英文用例不能据此标成原中文验收通过。其他任务中的路径兼容性要求不随本项撤销。

### 2. 从同一份尺度生成布局与命中

- [窗口输入](../../../specs/window-input/spec.md)继续发布三个独立事实。平台适配在 `NewFrame` 前以有效的内容缩放从固定 100% 样式重建字号、行距、边距、滚动条和命中尺寸。每次从基准计算，避免在上一帧样式上重复乘算，关闭重复的自动放大。字号按当前尺度栅格化，内容缩放不再乘入逻辑鼠标或像素裁剪。无效尺度保留最后有效值，首次缺值用基准。零面积暂停。
- 用中性深灰画布和略亮的分组衬托正文。以分隔、留白与明度排出层次，控制字号种类。青色焦点边框、选中底色、独立悬停与禁用态，橙色保留给视口选中标记。异常带文字和几何提示。弹出菜单主体完全不透明，检查实际叠色。主操作保留文字，键盘焦点移动不抢占文本或触发场景导航。
- 以实际可用宽度、文本量测和最小操作宽度决定同行或换行。复查 `WorkspaceLayout` 的 66/80/40 em 阈值、工具栏、[物理属性](../../../../Editor/Panels/PhysicalInspector.cpp)的数值/单位/重置行、底栏和弹窗。直接放大旧阈值可能令 1280 宽窗口提前丢掉层级。先压缩空白、分行，再按 T01 顺序暂收底区和左栏，保留所选名称和恢复入口。沿用停靠身份、F11 和布局文件。
- 长说明和详情按宽度折行。树、资产行和日志维持当前字号下等高裁剪，缩略图、行高、点击区和滚动步幅一起更新。为长值提供可见的滚动或完整详情入口。避免在固定行距的裁剪器内临时增高单行，防止末行不可达、误点相邻行或隐藏页全量排版。

### 3. 区分显示、身份和原文

- 沿用[会话输入归属](../../../../Docs/Architecture/Scene.md#editor-input)和 [ActionRouter](../../../../Editor/Session/ActionRouter.cpp)。核实 Enter、Esc、Delete、Ctrl+Z、F11 在文字或模态占用时的行为，检查失焦、恢复、插入点和滚动。保持原有单次发布和已提交字符语义。
- 名称和路径中的 `##`、`###`、`%` 按字面显示。树、相机、阴影选择、资产与日志使用稳定行身份，文本与控件标识分开。借用现有标题预览的码点转义，缺字时保留可辨认的退路，区分字面反斜杠。长文本的详情、过滤和提交都能追溯到原值。
- 过滤仍使用原有快照、匹配规则、类型及级别限制。原文与路径校验、输入容量、撤销、脏状态及保存成功条件保持不变。显示截短或替代不得成为提交内容。按[领域编辑](../../../specs/editor-domain-edits/spec.md)核对重名实体选择。

### 4. 沿用内置字体与图内上传

优先用现有可缩放字体按实际字号栅格化。正文与标题共享有限的字号组合，避免在高 DPI 下直接拉伸低分辨率纹理。核对仅 CPU 的静态构建和产品动态图集。基础字体建立或首次有效上传失败仍按[启动合同](../../../specs/runtime-lifecycle/spec.md)处理，无须新增资源定位、打包或安装条款。

2048² × 4 字节已占满单次 16 MiB。为缩略图和新旧图集重叠预留空间，按实际变化更新字号，避免跨屏往返无界积累。沿用[图内合成](../../../../Docs/Architecture/Output.md#imgui-renderer)的直通 alpha、上传副本、实际执行和成功提交后的确认规则。取消不发布临时身份，在途依赖按票据退休。[视口后补状态](../../../../Editor/Viewport/Viewport.cpp)保留封存前预备的 ASCII 与路径转义。`FrameOutput` 核对产品合成内容，`ViewOutput` 保持无 UI。

## Risks / Trade-offs

- **窄栏与相近名称** → 比较 `Key Light 01` 和 `Key Light 10`、仅文件名后缀不同的模型、长路径及单位。实际点击并查看详情，核实滚动到末行仍能命中。
- **跨屏与焦点** → 在真实 96 → 144 → 96 DPI 显示器上观察菜单边沿、光标、相邻行、留边和新旧图像。缺少实机条件的项目保留待验收。
- **画布变化** → 在同一场景、后端、质量、叠加和灯光条件下记录实际 display/render、有效矩形和工作量。复查[正式采样](../../../../Docs/Build.md#runtime-benchmark)与[复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#replay)。短跑只核对功能与负载，不下性能结论。

## Migration Plan

场景、个人停靠、启动参数和安装布局无需迁移。更新[运行指南](../../../../Runtime/Runtime.md)中受影响的操作说明，回退时恢复上一版程序及其匹配资源，保留用户文档与布局。
