# Design

## Context

[I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04) 承接 [T03](../2026-12-29-improve-object-inspector-editing/tasks.md#archive-result) 的对象页和对象输入事务。[提案](proposal.md)覆盖的两处问题来自不同环节。

- [PhysicalInspector](../../../../Editor/Panels/PhysicalInspector.cpp) 在对象输入结束后继续画环境、介质和来源状态。[Workspace](../../../../Editor/Panels/Workspace.cpp) 又追加曝光，同时在 View Settings 串接相机与全部效果。[ScenePanels](../../../../Editor/Panels/ScenePanels.cpp) 的两组曝光控件共读同一 View 请求。需要收拢的是可写入口。
- [Runtime](../../../../Runtime/FrameStatistics.cpp) 的 `PublishLight` 只响应当前所选灯，`AcceptLight` 用普通受光的查询层确认该灯有无绑定。现有[帧统计页](../../../../Editor/Diagnostics/Panels.cpp)能查预算总数，但总数不能还原每个灯组。具体分配与受光查询在不同阶段产生。

## Goals / Non-Goals

**目标**　按[状态归属](../../../../Docs/Architecture/Runtime.md#owners)组织页面，保留[编辑边界](../../../../Docs/Architecture/Scene.md#edits)，使作者能从一个设置追到对应画面，从一盏灯追到分配或具体拒因。成败以实际操作、接受票据和可见结果为准。

**边界**　沿用英文界面、主窗口及两种后端，不增加相机投影写入、阴影参数档位、屏幕效果、诊断图、GPU 读回或通用设置系统。保留已有渲染策略、画质、预算、历史和 v1。只调整展示与必要的只读事实，不以此评估性能。

## Decisions

### 1. 两个停靠窗口承载四页

按[分页规格](specs/editor-session-input/spec.md)保留 `Physara.Inspector` 与 `Physara.ViewSettings` 身份和[布局恢复](../../../../Editor/Panels/WorkspaceLayout.cpp)。默认选中 Inspector 的 Object。两窗口提供清楚的四页导航，窄栏换行。每个窗口只画属于自己的当前页，自定义分开停靠时仍可并排。四个新窗口会让旧布局缺两个目标，合为单窗会破坏已有拆分。

| 现有窗口 | 页面 | 字段与关联入口 |
|---|---|---|
| Inspector | Object | 沿用 T03 的变换、组件、材质、贴图与结果。灯保留物理单位和本灯摘要，可直达 Render 的阴影区 |
| Inspector | World | 现有 EXR 路径、来源进度与取消、元数据、旋转、倍率、照明和天空用途、雾介质。可直达 Render 的雾请求 |
| View Settings | Shot | 来源、导航提示或实体投影、镜头、对焦和唯一的曝光编辑区。Inspector 的曝光快捷入口及景深参数链接都定位到这里 |
| View Settings | Render | 显示取景来源。路径与质量含预览、路径、渲染比例、色散质量。阴影含普通、诊断和接触。屏幕效果含 AO、SSR。成像含雾、景深、Bloom、AA、调色。介质和对焦链接回对应页 |

已有规格中的 Renderer 设置由 View Settings 的 Render 页承接。保留[视口预览](../../../specs/static-forward-rendering/spec.md)与 Render 共用的入口及返回物理受光动作。原 View 菜单、Ctrl+Shift+I 继续切换窗口显隐。显式跳转走工作区既有显示与定位逻辑，打开目标页、展开所需组并定位一次。跳转到已打开页也不反转显隐。页、分组与滚动位置只属工作区。选择更新只改变对象内容和关联标识，不能触发切页或自动聚焦。

### 2. 编辑目标独立于页面

[领域增量](specs/editor-domain-edits/spec.md)完整替换原曝光双入口要求，保留 Inspector 可达性。移除单独的 `DrawExposure` 编辑分支，由 Shot 调用同一份相机字段编辑。只读摘要从权威值生成。绑定相机按稳定 ID 解析到当前句柄，名称相同仍显示可辨身份。相机选择与层级选择独立，沿用删除回退导航及撤销恢复引用。导航焦距仅对导航可写，源透视保留原垂直视角，正交继续使用 View 曝光。[镜头换算](../../../../Docs/Architecture/Scene.md#camera)只在展示边界换单位，传感器和焦距用 mm，对焦用 m。

- [EditorSession](../../../../Editor/Session/EditorSession.cpp) 在 UI 封存后复核文档、Scene、View、相关实体代和字段资格。相机及效果只合入本次字段到最新请求，经现有 View 编辑与[历史](../../../../Editor/Commands/EditHistory.cpp)重放。数值保留已有明确确认方式，校验完整有限输入、单位换算及领域范围。同值、冻结及非法输入不改版本。保留原比例拖动的预览、释放与取消。
- World 通过 [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp) 提交 Scene 事务。环境移除与只关天空分开，保留至少一个用途。无 EXR 也可编辑雾介质。已有单个来源操作按目标区分环境与贴图，保留操作号、原目标、失败、取代和取消。查看另一页不产生新操作或改变已确认的投递目标。环境回执不得清除另一槽的输入。
- 在布局前处理显式跳转，结合现有 [ObjectFields](../../../../Editor/Panels/ObjectFields.cpp) 的取消和会话手势收尾。撤掉对象入口时不能误作 T03 的主动转字段。全局未确认输入按原页、目标和字段隔离，失效即撤销交互。已提交的操作仍沿用原事务。避免用整份页面副本回填覆盖同批其它编辑。

### 3. 先判断能否编辑，再解释为何没有效果

没有可编辑文档、目标已失效、最后一个环境用途或场景相机下的导航焦距等不可写操作，显示原因和可行入口，拦住鼠标与键盘并在应用时复查。保留合法的恢复和退出动作。正交下的 Physical 景深和 SSR、无介质时的 Analytic、普通阴影关闭时的接触 High、诊断时的 AA 均是[合法请求](../../../specs/editor-viewport-output/spec.md)。一律禁用会破坏预设和恢复能力，自动改 Off 又会污染保存值。按实际消费标明旁路、等待或失败，不反写请求。

[说明区](specs/editor-diagnostics/spec.md)区分以下来源，利用现有固定高度摘要和可展开详情，避免异步文字推移控件。

| 要回答的问题 | 依据与失效处理 |
|---|---|
| 作者改了什么 | Scene 和 [View](../../../../Engine/Renderer/View.hpp) 的当前请求，环境源候选另标 CPU 进度。受光路径准备、阴影诊断拒因各自保留 |
| 哪一帧实际用了它 | 按 [View 匹配规则](../../../../Engine/Renderer/View.cpp)核对场景内容、View 文档及相机、预览、画幅、阴影请求与相关代。按效果读取有效回执，保留 SSR 建史与追踪、AO 中性、雾缺介质、景深镜头限制、Bloom 层数及调色旁路。旧记录标原身份和票据，无证据显示未确认 |
| 正在看哪张图 | [UI 合成](../../../../Editor/ImGui/UiRenderer.cpp)在已封存区按实际采样的 [ViewOutput](../../../../Editor/Viewport/Viewport.cpp) 填路径、尺寸、AA、调色等。新候选标待确认，安全 UI 标旧图或占位。CPU 面板的最近接受值另列，不能预告提交或窗口交换成功 |

### 4. 复用逐灯事实，分开记录逻辑层与物理层

按[统计增量](specs/render-frame-statistics/spec.md)扩展既有[明细请求](../../../../Editor/Session/Diagnostics.hpp)和[统计快照](../../../../Editor/Session/FrameStatistics.hpp)。保留对象页单灯请求，Render 可独立按可见行分批查询，无需轮流改选灯。用 Scene 的灯名、类型、ID 与带代句柄标识每行。两窗口同时出现时合并相同目标的需求。隐藏、折叠、全裁剪时停止相应明细，保留必要的正常统计。避免每帧复制全场灯表或持有帧槽借用。

1. **准备**　由 [Frame](../../../../Runtime/Frame.cpp) 交付的同轮主路准备读取可见集和 [ShadowLightLink、Regions 与统计](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp)。按 Scene、View、灯句柄、输入版本、预览与实际画幅核对，附准备轮次及计划版本。分清隐藏、未入可见集、尚无准备、计划拒绝和完整准入。逐级或逐面记录逻辑地址、分配代。有限行请求换页后，旧记录不补新行。无可用快照显示缺口，不能把缺数据当零层。
2. **额度**　直接读[规划结果](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp)的质量及限制原因、边长、层上限、区域数、跨度、逻辑字节与上限。层跨度含空位，用它核对 D32 字节。可复用空位计入可用层，不能用字节余量推断分配。预算拒绝解释该组需要几层、同轮允许多少、已给哪些组，设备限额与作者请求分列。避免在 UI 另写分配器。
3. **受光**　[实际查询](../../../../Engine/Renderer/Draw/StaticDraw.cpp)将消费组紧排，逻辑区域号可以不连续。沿现有 `AcceptLight` 的正常受光条件，从同次 `PreparedShadowHistory.sampling` 提取至多 `MaxShadowLayers` 个带灯身份的物理层，按子视图顺序解释，保留该次过滤、边长和票据。保留无查询的正常结果。明细未采集或身份不符只能说明未确认。诊断另读本次选中组和诊断票据。不能把绑定解读为某一像素被遮挡。
4. **接触**　按[主方向光合同](../../../../Docs/Architecture/Shading.md#shadows)解释普通阴影组、完整不透明表面、受光读者及屏幕输入。将正常颜色的接触回执按灯和票据配对，保留档位、步数上限、追踪范围、逻辑字节和退路。局部灯、额外方向光、阴影诊断均不继承该结果。只有匹配普通帧可确认追踪或中性。

## Risks / Trade-offs

- [旧标签页抢焦点] → 工作区只消费一次显式定位。用分离停靠、异步拾取和打开中的弹层核对，不因每次重绘强制切页。
- [上一轮准备与新画面交错] → 分别标记准备轮次和颜色票据。[统计范围](../../../../Docs/Architecture/Lifetime.md#diagnostics)允许不同步。新一页明细可能需等下一次准备，等待期间保持稳定占位。
- [预算看似有余却放不下整组] → 对照[完整组规则](../../../specs/shadow-planning/spec.md)和实际采样。三灯 1024、32 MiB、设备允许时可用 8 层，四级和聚光先占 5，余 3 放不下 6。512 同预算受 16 层上限约束，三组可用 11。实际分配、退路及可见阴影仍须实测。
- [误以为保存接触档位即保存普通阴影] → 就地说明当前差异，保持[写出边界](../../../../Editor/Session/SceneDocumentWrite.cpp)，不改变文件或擅自联动开关。

## Migration Plan

按原停靠身份加载，沿用 v1 与现有 View 请求，不迁移布局或文件。随实现更新[运行指南](../../../../Runtime/Runtime.md#view)的示例、字段路径、阴影及限制说明，按安装副本复走。回退时一起还原面板、只读统计扩展及指南，原文档仍可打开。变更确认范围时先交维护者决定。
