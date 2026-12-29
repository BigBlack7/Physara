# Design

## Context

[I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) · [动机与范围](proposal.md) · [对象页输入](specs/editor-session-input/spec.md) · [领域编辑](specs/editor-domain-edits/spec.md)

提案基线为 `v2.0` 的 `113e57a`。以下是源码核对结果，实际窗口对照留给实施自检。

| 当前路径 | 对设计的影响 |
|---|---|
| [Workspace](../../../../Editor/Panels/Workspace.cpp) 取得视口尺寸后向 Inspector 追加局部变换、物理属性与曝光。[PanelUi](../../../../Editor/Panels/PanelUi.cpp) 已按剩余宽度换行，通用字段占满余宽 | 保留停靠身份与视口测量顺序。数值另设适当宽度，路径仍可利用余宽 |
| [ScenePanels](../../../../Editor/Panels/ScenePanels.cpp) 逐轴识别旧项结束和新项开始，旋转暂存 XYZ 度数。[PhysicalInspector](../../../../Editor/Panels/PhysicalInspector.cpp) 多用 `%.9g` 与 Enter，[ConfirmNumber](../../../../Editor/Panels/ConfirmNumber.hpp) 只在 Enter 时检查数字全文 | 控件失活可能来自换字段、换目标或系统中断。单凭这一信号无法决定是否提交，显示文本也无法无损还原精确值和长路径 |
| [EditorSession](../../../../Editor/Session/EditorSession.cpp) 先结算手势，再处理选择与离散物理意图。现有输入错误交给公共提示。[EditHistory](../../../../Editor/Commands/EditHistory.cpp) 有一个活动字段，期间拒绝普通场景提交 | 新拖动可能挡住上一字段确认。需要按控件交接次序结算，并将错误送回原字段 |
| [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp) 在当前记录上合并单项，贴图与环境共享一个待发布来源。[Scene](../../../../Engine/Scene/Scene.cpp) 归并空覆盖 | 延续原有来源请求和稀疏记录。不能让换页丢掉已确认的加载，或由加载结果替换旧快照中的整槽 |

## Goals / Non-Goals

**目标**　把一次操作从可见对象追到[场景事务和历史](../../../../Docs/Architecture/Scene.md#edits)、[视口准备](../../../../Docs/Architecture/Frame.md#prepare)和[文件往返](../../../../Docs/Architecture/Scene.md#asset-persistence)。沿用英文工作区和原始 UTF-8 值。以当前 Inspector 的对象区交付，保留 Ctrl+单击变换数值输入和键盘移焦。

**边界**　只组织已有组件和支持的材质。相机实体沿用本地变换和现有取景、投影查询，不新增镜头编辑、任意组件装配或材质组合。Inspector 保留环境和雾介质编辑，曝光保留 [Inspector 与 View Settings 双入口](../../../specs/editor-domain-edits/spec.md)，无选择时仍可用。T04 再调整归属。保留现有诊断，无新面板、资产选择器、拖放导入、保存基线或渲染改动。

## Decisions

<a id="layout"></a>
### 1. 让对象和源槽决定编辑位置

在现有 Inspector 中设明确的 Object 区，先显示可区分同名的名称、ID 与组件，再给出局部 TRS、适用灯字段与网格表面。单槽直接标出，多个源槽提供切换入口，每次聚焦一个源 Primitive。相比同时展开多棵长树，当前重置范围和切换位置更易确认。切实体时在对象标题定位一次，换槽时在源槽标题定位一次。普通回执、原位修改和打开详情不抢焦点或重复滚动。无选择、无网格或不具备来源时保留明确空状态。

标签、单位、短数值和继承或重置区按实际字体和余宽排列，宽栏限制数值区，窄栏拆成多行，向量标清各分量。状态摘要沿用固定高度和可展开详情。继承与覆盖状态切换时保留相同操作空间，避免点金属度时上一行刚出现的重置按钮挤走目标。重置按现有语义显示字段、整槽或采样项的作用范围，普通 TRS 和灯没有材质继承关系，取消恢复首值，灯范围另有无截断入口。

<a id="draft"></a>
### 2. 以明确的确认和取消事件交接草稿

[面板](../../../../Editor/Panels/ScenePanels.hpp)只持有当前目标的展示状态、原始草稿及可修正错误。控件绑定场景身份、实体槽位和代号，按需附加固定模型身份与版本、源 Primitive、贴图用途槽、字段和分量。控件按相同范围隔离，显示名和行号不作身份。每次激活区分新旧操作，离散按钮也从按下到释放核对资格。跨帧只留自持值或身份，不保留借用的记录、组件或文本指针。

[工作区帧](../../../../Editor/Panels/Workspace.hpp)分别交回原控件的结束和新控件的开始。会话在 UI 封存后按下列次序处理，避免依赖面板绘制顺序。

1. 先检查[输入归属](../../../../Editor/Session/ActionRouter.cpp)、文档、选择和当前源槽。Esc、失焦或暂停边沿、冻结、面板隐藏、选择或版本替换等使原操作失去资格时取消。层级选择、拾取完成和文档安装都要退役旧激活，即便再次选择同名对象。未匹配的释放不启动编辑。
2. 仅 Enter 或有明确目的字段的主动移焦确认文字。鼠标转字段、Tab 和反向移焦走同一入口，先完成旧项再允许新手势占用历史。区分未修改的聚焦和明确提交，去重同一次 Enter、失活与 Repeat。切换查看目标、单纯滚动或打开说明不冒充确认。
3. 合入前复核最新字段。若原字段已被其它操作替换，撤销旧输入资格并提示重新编辑。新分量基于刚接受的向量更新，不能整行覆盖。同目标的同步拒绝保留原文和就地提示，允许改正再确认或取消，不把原输入带入下一控件。回执按目标和操作匹配，过期结果不抢走新草稿。选色器在原字段内展开，沿用控件输入归属，避免普通阻塞弹窗触发全局手势取消。

<a id="precision"></a>
### 3. 分开显示、文本确认与选色

静态数字用适合读数的短表示，`0.85` 不展开成二进制浮点尾数。进入编辑从真实类型和显示单位生成可往返文本，跟踪是否实际输入。只查看不重解析。按完整数字、有限性、单位、范围和窄化检查，拒绝截断、尾字符、溢出及会把有效非零意义丢成零的窄化。保留[体积、色散和灯光的既有约束](../../../specs/editor-domain-edits/spec.md)，比如先用宽值检查衰减色，色散复用 [NarrowNonnegativeFloat](../../../../Engine/Asset/ModelAsset.hpp)。Scene 最终校验[材质组合](../../../../Engine/Scene/SceneMaterial.cpp)和[灯参数](../../../../Engine/Scene/SceneTransform.cpp)。不放宽 v1 值域。聚光角以度编辑、弧度保存，灯强度使用 lux 或 cd。有符号缩放与 XYZ 度数的本地编辑继续保留，未改旋转不从欧拉角重建四元数。

颜色沿[显示合成](../../../../Docs/Architecture/Output.md#imgui-renderer)用 sRGB 色块和选择器，标出数值输入为 linear RGB 或 RGBA。面板仅在色块边界对 RGB 作一次 sRGB 编码，实际选取才反向转换。[UI 顶点](../../../../Shaders/UI/EditorUi.vert)照常解码，alpha、强度、材质数据槽不参与转换。若把线性值直接用作顶点色，中间调会偏暗。镜面色允许大于 1，限制只用于色块预览并明示，保留精确数值入口。只动 alpha 或单个数值分量时不往返其余通道。

<a id="history"></a>
### 4. 让物理字段预览使用现有单手势和历史

沿用 [EditHistory](../../../../Editor/Commands/EditHistory.hpp) 的单一活动事务。TRS 沿原字段通路。灯光、材质和 UV 数值、颜色从[物理编辑](../../../../Editor/Commands/PhysicalEdits.hpp)复用同一目标校验和最新记录合并，形成单实体的 `EditProperties` 或 `EditOverride`。把命令形成与历史入栈分开。离散项仍直接提交，拖动在每个 CPU 编辑边界只应用本轮合法预览，经 Scene 真实更新。每帧调用普通离散入口会逐次截断 Redo，只在面板里改数字又无法让视口预览。

物理字段拖动可利用 Scene 返回的实际单实体变更，保留第一次变更前和最后接受后的记录，中间不入栈。只合并同一存活目标、同一字段且前后连续的记录。既有手势门控继续阻止其它场景写入与重放，[导入](../../../../Editor/Session/SceneImport.cpp)、[模型采用](../../../../Editor/Session/AssetBrowser.cpp)和来源提交等待手势结束。取消时核对原目标，再经原事务恢复。回到继承的起点时恢复初始稀疏项，不能仅写一个等值覆盖。拒绝的采样不前进，正常释放以最后合法值完成，首末记录有净变化才入栈一次。结束后通过原历史按稳定 ID 重放。恢复被拒时报告错误、保留可核对的状态，不能宣称取消成功或继续写入替代对象。

[场景版本](../../../../Docs/Architecture/Scene.md#static-content)随合法预览和恢复正常推进，取消不倒拨版本。[普通保存](../../../../Editor/Session/SceneDocuments.cpp)仍按实际捕获时刻保存已接受状态，草稿不入文件。手势不增加第二份已保存基线，后续修改继续受保护。Open 冻结前按原合同先取消手势，文档退役后不跨文档恢复。

<a id="surface"></a>
### 5. 对照稀疏记录、有效材质与实际结果

[场景材质](../../../../Engine/Scene/SceneMaterial.hpp)的可选成员决定是否覆盖，解析值决定显示值。比较数值无法识别显式零、false、显式同值和无限衰减距离。保留薄膜等字段明确固定同值的入口，与原样移焦分开。恢复单项或整槽后按最终配方校验，不能绕过切线空间、UV、光学层或来源限制。

- 常用组保留基色、金属度、粗糙度、法线、遮蔽、自发光、覆盖模式和双面等适用输入。扩展按 IOR / specular、清漆、sheen、各向异性、薄膜、透射、体积与色散组织。复用当前适用性和[组合限制](../../../../Docs/Architecture/Shading.md#materials)，保留 Unlit、只读 IOR 0、MASK cutoff、BLEND 与透射的限制和恢复入口。已有覆盖即使暂不生效也要能找到。
- 逐一映射现有 17 种槽，独立显示来源与采样覆盖。按[用途](../../../../Docs/Architecture/Scene.md#asset-images)标示 sRGB、线性和通道，沿用 sampler、实际 UV 集和偏移、缩放、弧度旋转。无合格 UV 给原因，仅有 UV1 的新槽保留初始 UV1。路径用完整 UTF-8 原文，拒绝截断。清空文字不等于整槽重置。
- 确认变更后的路径只产生一次 `PhysicalResourceIntent`。保留 `Assets/Textures` 边界和与环境共用的一个候选。等待时显示原目标，保留可纠错的路径。仅在请求代、原来源、文档、实体和源槽仍匹配时合并到最新稀疏记录。重置同槽即使尚无覆盖也要撤销候选，独立采样编辑不撤销它。保持显式取消、替换和历史重放后的资格检查。
- [SceneFrame](../../../../Engine/Renderer/Prepare/SceneFrame.cpp)更新实际材质与灯表，[绘制](../../../../Engine/Renderer/Draw/StaticDraw.cpp)按有效组合消费。沿用 [View](../../../../Engine/Renderer/View.cpp) 对应目标的正常颜色、角色、路径、程序代、票据及跳过原因，保留选灯时对视口尺寸、当前预览、相机和阴影版本的匹配。[诊断](../../../specs/editor-diagnostics/spec.md)详情按可见性请求。CPU 就绪、场景接受和可见画面分别举证。

## Risks / Trade-offs

- [相同数值掩盖漏提交] → [参考模型](../../../../Assets/Models/ForwardReference/Reference.gltf)的 `Matte dielectric` 已是 0.85。改用 `Smooth dielectric` 从 0.24 起步，并核对历史、稀疏值和实际画面。参考网格各只有一个 Primitive，换槽另用最小多槽输入。
- [显示色与光照混淆] → 选色用已知中灰和独立 alpha 对照。受光另固定曝光、画布与对象，观察匹配正常帧。材质通道预览只辅助辨认 G，不代替物理受光确认。
- [预览触发多轮准备] → 每个编辑边界合并采样，明确显示等待与旧图。保持原预算和历史失效规则，不承诺每个输入事件都产生可见帧，不作性能结论。

## Migration Plan

先接对象字段与回执，再接预览和历史，随后迁移分组、颜色与纹理，联验实际窗口。保持 [v1 读写](../../../specs/scene-document-persistence/spec.md)、场景和布局文件兼容。没有新增持久化状态。回退时一并撤下对象控件、对应手势接入及操作说明，既有文件仍按原字段读取。实施时更新[操作指南](../../../../Runtime/Runtime.md#edit)、[复测入口](../../../../Docs/Build.md#scene-files)和发生长期变化的架构说明。
