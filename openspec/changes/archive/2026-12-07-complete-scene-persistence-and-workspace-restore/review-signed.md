# Code Review

> 本页保留 B 签收时的问题单。 [A 最终验证](tasks.md#a-final-verify) · [规格同步与归档](tasks.md#archive-closeout)

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | B 第二次复核通过，CR-001 至 CR-006 全部关闭。待 A 最终验证、同步及归档。 |
| 模式 / 关联范围 | D16-T02，单个 change。 [提案](proposal.md) · [设计](design.md) |
| Agent-A / Agent-B 会话 | A 为本次实施会话，B 为维护者调度的本次独立审查会话。 |
| 待审版本 | `v2.0`，基准 `895030f44652d2358ea4abb99487cca32f6fdc9e`，含 B 第一次复核的注释及 CR-005 第二轮整改。 [整改输入与产物清单](../../../../build/d16-t02/a-fix-2/review-inputs.json) · [本轮平台差异](../../../../build/d16-t02/a-fix-2/layout-correction.diff) · [未暂存差异](../../../../build/d16-t02/a-fix-2/unstaged.diff) · [暂存差异](../../../../build/d16-t02/a-fix-2/staged.diff) |
| A 建议的审查档位 | **Y，GPT-6.2 Astra，high**。保存失败跨 Win32 位置校验和文件替换。Close Scene 的继续与撤销要同时核对 Scene、主 View 版本及挂起意图的归属。本机布局另走 ImGui 和原生替换边界，各风险有可重放的独立证据。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指定本会话担任 B。实际档位、模型及推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | 审查 v1 兼容、固定资产与路径、Close Scene 的替换事务、迟到回执、停靠布局和失败保留。按实际变更和直接消费者核对，回放产物按清单查阅。 |
| 检查入口、结果与限制 | 当前版本 Debug 和 Release 正式构建及隐藏退出通过。原生回放重跑 CR-005 的四组输入与缺失、残缺、有效布局对照。已通过的场景数值、导入和文件诊断沿 B 首次复核证据。 [A 二次整改](tasks.md#a-correction-2) · [复现入口](../../../../build/d16-t02/a-fix-2/RunLayouts.ps1) · [回执](../../../../build/d16-t02/a-fix-2/native-receipt.json) |

## 问题与整改

### CR-001 [P2] 越界的渲染比例被接受并保存为 1

- **位置**　`ReadView` 第 908 行先取 `Number<float>()`，之后才由 View 校验比例。 [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [View 校验](../../../../Engine/Renderer/View.cpp)
- **依据**　主 View 渲染比例的合法区间为 `[0.5, 1.0]`，非法数字应使 Open 失败并保留活动文档。 [编辑合同](../../../specs/editor-domain-edits/spec.md) · [v1 格式校验](../../../specs/scene-document-persistence/spec.md)
- **问题**　B 在组合场景中仅把 `mainView.requested.renderScale` 改为 `1.00000001`。该值在转成 float 时舍入为 1，Open 安装了新 Scene，Save As 写回 `1.0`。 [原生记录](../../../../build/d16-t02/b-review/fresh-profile.log)
- **整改与验证要求**　在窄化前按原数值校验该区间。通过 Open 对比 `1.00000001` 和合法端点 `1.0`，前者应指明比例字段并保留原 Scene、主 View 和路径，后者应能保存重开。
- [x] A 已整改并自检
- A 在解码 `mainView.requested.renderScale` 时用原 double 数值及 View 的上下限校验，再转成 float。实际 Open 对 `1.00000001` 指出该字段并保留活动文档、主 View、路径、选择和历史；`1.0` 经 Save As 和重开保留。 [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [原生回放](../../../../build/d16-t02/a-fix-1/workflow.log)
- [x] B 已复核通过
- B 第一次复核通过。核对 double 范围校验早于 float 转换。原生 Open 拒绝原反例并指出 `/mainView/requested/renderScale`，旧文档仍可撤销编辑。端点 `1.0` 经另存和重开保持。 [B 原生回放](../../../../build/d16-t02/b-recheck-1/workflow.log)

### CR-002 [P2] 非零负厚度在 v1 解码中变成显式零覆盖

- **位置**　`SceneJsonNumberLocation::CheckUnderflow`、`SceneJsonSax::number_float` 和 `ReadMaterial` 第 593 行。 [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [非负值窄化](../../../../Engine/Asset/ModelAsset.hpp)
- **依据**　体积厚度是非负材质值，省略时继承，显式零可以覆盖正源厚度。非法值应在候选安装前被拒绝。 [v1 格式与体积覆盖合同](../../../specs/scene-document-persistence/spec.md)
- **问题**　组合场景仅将 `volume-finite` 的 `thicknessFactor` 从 `0.25` 改成 `-1e-999`。词法转换先得到负零，厚度字段未保留原文中的非零信息，后续非负校验接受该值。B 实测 Open 安装成功，Save As 将覆盖写成 `-0.0`。 [原生记录](../../../../build/d16-t02/b-review/fresh-profile.log)
- **整改与验证要求**　在丢失词法信息前辨别非零厚度下溢，复用厚度现有的可表示性规则。分别检查该负值、无法交付为 float 的正非零厚度、合法显式零和省略字段；前两者拒绝并定位厚度，后两者保持各自的覆盖语义。
- [x] A 已整改并自检
- A 将厚度接入既有 SAX 非零下溢检查，进入字段解码后继续沿现有可表示性规则。`-1e-999` 与 `1e-50` 均定位厚度并拒绝发布。源厚度为 `0.625` 的独立夹具经 Save As 和重开，显式零维持覆盖，省略字段维持源继承。 [定向用例](../../../../build/d16-t02/a-fix-1/CorrectionCases.hpp) · [原生回放](../../../../build/d16-t02/a-fix-1/workflow.log)
- [x] B 已复核通过
- B 第一次复核通过。非零尾数在 double 解码下溢时保留拒绝信号，正值转 float 的下溢由厚度入口拒绝。两种原反例均定位到厚度字段。对照实例的显式零与省略字段重开后分别为 0 和继承值 0.625。 [B 原生回放](../../../../build/d16-t02/b-recheck-1/workflow.log)

### CR-003 [P2] Close Scene 后，空文档仍显示旧模型导入失败及恢复入口

- **位置**　`ObserveDocumentReplacement` 调用 `SceneImport::Retire`，`DrawStatus` 直接读取保留的终态。 [会话](../../../../Editor/Session/EditorSession.cpp) · [实例意图](../../../../Editor/Session/SceneImport.cpp) · [状态菜单](../../../../Editor/Panels/DocumentPanel.cpp)
- **依据**　成功关闭后，原文档关联的文件诊断与恢复提示应随其退役。共享 Asset 请求继续由资产服务管理。 [设计决策 3](design.md) · [关闭场景合同](specs/scene-document-persistence/spec.md)
- **问题**　一次导入因源文件缺失进入 Failed 后，从 File 菜单关闭场景，新空文档的 `ImportStatus` 仍返回旧路径和失败正文。另一次让活动实例与刷新后的源版本冲突，关闭后仍满足显示 `Show model source in Assets` 的条件。失败已释放 Pending，`Retire` 因而没有处理该终态。 [原生记录](../../../../build/d16-t02/b-review/fresh-profile.log)
- **整改与验证要求**　将已完成导入的展示状态绑定到所属文档，或在成功安装时退役其展示资格。用上述冲突检查关闭前入口可用、关闭后在新文档消失，同时保留同一文档内的失败恢复，以及取消待实例化操作后其他消费者的共享结果。
- [x] A 已整改并自检
- A 在成功安装新文档时清理旧导入的挂起意图与展示状态，保留会话内操作号。同一文档仍能查看缺失来源及同源版本冲突的恢复入口；真实 File 菜单关闭后两者均消失。另一次关闭撤销了旧实例意图，共享 Asset 请求仍完成原代的 CPU 发布。 [导入状态](../../../../Editor/Session/SceneImport.cpp) · [原生回放](../../../../build/d16-t02/a-fix-1/workflow.log)
- [x] B 已复核通过
- B 第一次复核通过。Open 开始冻结时撤销待实例化资格，成功安装新 Scene 时清理旧导入展示状态并保留操作号。从实际菜单关闭后，旧缺失路径及模型冲突恢复项均消失，共享消费者取得原请求代的 CPU 结果。 [B 原生回放](../../../../build/d16-t02/b-recheck-1/workflow.log)

### CR-004 [P2] 长场景路径占满诊断，保存失败时无法定位缺失资产

- **位置**　`VerifyReferencedFile` 产生资产诊断，`ProcessDocument` 第 211 行再用 `PathError` 把场景目标放到最前面。 [保存 worker](../../../../Editor/Session/SceneDocuments.cpp) · [有界文本](../../../../Engine/Core/Error.hpp)
- **依据**　外置图或环境路径失效时，Save 和 Save As 必须指出对应资产，并保留目标与保存基线。 [项目根引用合同](specs/scene-document-persistence/spec.md)
- **问题**　B 先在真实存在的 2039 字节 UTF‑8 相对路径成功另存。移走 `Assets/Textures/Swap/paint.png` 再向同一目标另存，操作正确失败，路径与版本保留，但 2048 字节诊断只剩场景路径及截断标记，缺失的资产名称和原因均不可见。该目标长度可由文件面板输入。 [原生记录](../../../../build/d16-t02/b-review/fresh-profile.log)
- **整改与验证要求**　按诊断含义分配有界文本空间，使较长的外层路径仍留出来源和失败原因。复用同一目标与缺图场景，确认状态菜单可以辨认资产及原因，并比较失败前后的旧文件字节、当前路径和保存基线。
- [x] A 已整改并自检
- A 优先保留原因与资产上下文，用剩余空间附加文件路径，目录太长时显示文件名。以首审同样的 2039 字节目标先成功另存，再移走 `paint.png`。Scene status 实际显示资源路径和读取失败原因，旧文件字节、活动路径、Scene/View 版本和 Dirty 状态均保留。 [诊断组合](../../../../Editor/Session/SceneDocuments.cpp) · [原生回放](../../../../build/d16-t02/a-fix-1/workflow.log)
- [x] B 已复核通过
- B 第一次复核通过。2039 字节目标先成功另存，移走贴图后重试。实际菜单同时显示读取失败原因、`Assets/Textures/Swap/paint.png` 及缩短的目标名 `bad.scene.json`。目标文件逐字节相同，当前路径、两个版本及 Dirty 状态保留。 [B 原生回放](../../../../build/d16-t02/b-recheck-1/workflow.log)

### CR-005 [P2] 不含任何布局值的窗口记录会屏蔽默认停靠

- **位置**　`LoadWorkspaceLayout` 第 67 行导入设置，`Workspace::Draw` 第 1594 行按 `ImGuiCond_FirstUseEver` 指定默认节点。 [平台接入](../../../../Editor/ImGui/GlfwPlatform.cpp) · [工作区](../../../../Editor/Panels/Workspace.cpp) · [ImGui 的 ApplyWindowSettings](../../../../ThirdParty/imgui/imgui.cpp)
- **依据**　无法取得可用本机布局时应采用可继续操作的缺省工作区。 [布局增量](specs/editor-session-input/spec.md)
- **问题**　新进程的 ini 只有 `[Window][Physara.Viewport]` 节标题，既无位置也无停靠记录。ImGui 仍为此窗口建立设置并清除 FirstUseEver。两个真实工作区帧后，Hierarchy 位于主节点 `146626941`，Viewport 的 DockId 为 `0`；缺失 ini 的对照进程中两者均在主节点。 [残缺设置](../../../../build/d16-t02/b-review/partial-profile.log) · [缺失设置对照](../../../../build/d16-t02/b-review/fresh-profile.log)
- **整改与验证要求**　对没有可用位置或停靠信息的记录恢复首次布局。验证节标题残片和缺失 ini 都取得缺省停靠，同时保留用户已有的有效拆分、标签组和有位置的浮动窗口。
- [x] A 已整改并自检
- A 在 ImGui 解析后标记没有可用位置或停靠节点的空窗口记录，使面板首帧使用默认停靠。缺失 ini 与仅含 Viewport 节标题的 ini 均得到主节点 `146626941`。第三个进程验证已有拆分、标签组及浮动窗口位置和尺寸能够恢复。 [缺失布局](../../../../build/d16-t02/a-fix-1/workflow.log) · [残缺布局](../../../../build/d16-t02/a-fix-1/partial-profile.log) · [布局恢复](../../../../build/d16-t02/a-fix-1/restore.log)
- [x] B 已复核通过
- **B 第一次复核未通过，沿用 CR-005。** 原节标题反例已恢复到主节点，完整拆分、标签组和已有位置的浮窗也能恢复。剩余问题在 `LoadWorkspaceLayout` 的 `hasPosition` 判定。ImGui 解析后的 `Pos=(0,0)` 同时可能来自显式原点或缺少 Pos，仅凭正尺寸无法区分。 [实现](../../../../Editor/ImGui/GlfwPlatform.cpp) · [正常恢复](../../../../build/d16-t02/b-recheck-1/restore.log)
- **B 实测**　在四个独立进程中只改变 Viewport 的 ini 记录，各观察两个真实工作区帧。仅有 `Size=410,280` 时没有位置或停靠信息，Viewport 却浮在原点（DockId 为 0）。仅有 `Pos=0,0` 时，有位置的浮窗反而进入主节点 146626941。仅有 `Pos=168,106` 和显式原点加相同尺寸的两个对照都保持浮动。 [四组原始输入与实测值](../../../../build/d16-t02/b-recheck-1/docking-observations.json)
- **交 A 再整改**　按该窗口记录是否实际提供可用位置或有效停靠关系决定恢复资格。只有尺寸的记录应随 Hierarchy 进入默认主节点；显式浮动原点应与其他合法位置同样恢复。复用上述对照及已有合法布局回放。
- **A 第二轮整改与自检**　在 ImGui 读入每条 Window 记录时保留 `Pos` 是否有效的事实，并按已还原的停靠叶节点核对关系。仅尺寸时 Viewport 与 Hierarchy 进入默认节点 `146626941`；仅原点时保留读入的 `(0,0)`，实际窗口以 `DockId=0` 浮动，自动尺寸触发 ImGui 将可见位置约束至 `(0,3)`。原点加尺寸及非原点两个对照保持浮动，先前的拆分、标签组、浮窗和省略 `Pos` 的有效停靠均通过原生恢复。 [平台接入](../../../../Editor/ImGui/GlfwPlatform.cpp) · [仅尺寸](../../../../build/d16-t02/a-fix-2/size-only.log) · [仅原点](../../../../build/d16-t02/a-fix-2/origin-only.log) · [运行回执](../../../../build/d16-t02/a-fix-2/native-receipt.json)
- **B 第二次复核通过。** 核对 ImGui 的同步读入、回调还原和停靠树建立顺序，并在独立目录重编探针。仅有尺寸时 Viewport 与 Hierarchy 同在主节点 146626941；显式原点在首帧前读为 (0,0)，两个工作区帧后仍浮动，自动尺寸受 ImGui 可见区域约束，实际位置为 (0,3)。原点加尺寸时保留 (0,0) 和 410×280；另一个浮窗保留 (168,106)。缺失、节标题和越界位置回退正常；悬空停靠引用可回退到已存位置。完整拆分、标签组及省略 Pos 的有效停靠关系均经重启恢复。 [B 原生回执](../../../../build/d16-t02/b-recheck-2/native-receipt.json) · [无位置的有效停靠](../../../../build/d16-t02/b-recheck-2/dock-only-restore.log)

### CR-006 [P3] 操作说明中的用户布局路径缺少目录分隔符

- **位置**　工作区操作说明第 141 行。 [Docs/Build.md](../../../../Docs/Build.md)
- **依据**　任务 4.1 要求记录实际布局文件位置。 [实施任务](tasks.md)
- **问题**　文档给出 `%LOCALAPPDATA%Physaraimgui.ini`，按此路径无法定位程序保存的文件。程序从用户目录依次拼接 `Physara` 和 `imgui.ini`。 [路径实现](../../../../Editor/ImGui/GlfwPlatform.cpp)
- **整改与验证要求**　将示例改为 `%LOCALAPPDATA%\Physara\imgui.ini`，对照原生回执中的实际文件位置检查可复制的路径。 [A 的回执](../../../../build/d16-t02/a-local/native-receipt.json)
- [x] A 已整改并自检
- A 修正操作说明中的 `%LOCALAPPDATA%\Physara\imgui.ini`，并与隔离用户目录下正常退出实际写出的文件核对。 [操作说明](../../../../Docs/Build.md) · [运行回执](../../../../build/d16-t02/a-fix-1/native-receipt.json)
- [x] B 已复核通过
- B 第一次复核通过。已将操作说明、平台路径拼接与本轮实际落盘位置三者比对。隔离用户目录下存在 `Physara\imgui.ini`，Debug 和 Release 隐藏启动后均正常退出。 [操作说明](../../../../Docs/Build.md) · [B 运行回执](../../../../build/d16-t02/b-recheck-1/native-receipt.json)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| `Editor/Session/SceneDocumentTypes.hpp`、`SceneDocuments.hpp/.cpp` | 区分关闭场景、停止会话和文件作业取消 | 补清空文档可立即编辑，取消收尾仍占用作业槽 | 模型按固定记录验证，外置图按路径去重；标明放弃授权所绑定的版本 | 已核对先保留原因及内部资产、再附外层路径的说明 |
| `Editor/Session/EditorSession.hpp/.cpp` | 会话协调 Scene、主 View 及输入映射 | 补清同步替换后旧 Scene 指针的借用期 | 注明 Open 冻结和成功安装各自退役的状态，标出 UI 帧内旧 Scene 的最后使用边界 | 已核对冻结、成功安装与共享请求的边界 |
| `Editor/Panels/DocumentPanel.cpp`、`Workspace.hpp/.cpp` | 菜单和模态只收集意图，布局由工作区持有 | 区分替换目标与未命名文档的保存目标 | 稳定面板 ID、显隐快照和默认停靠申请分别说明 | 导入展示、默认停靠和浮动窗口均已核对 |
| `Editor/ImGui/GlfwPlatform.hpp/.cpp`、`Runtime/Main.cpp` | 平台持有 ImGui context 和本机布局，Runtime 编排退出 | 补清导出时的 context 寿命、零帧保留和读取跳过条件 | 记录暂存句柄关闭与替换顺序，指出文档 worker 收拢后报告布局写入失败的位置 | 已核对显式 Pos、有效叶节点及回调还原，并补清按窗口 ID 留存标记的原因 |
| `Editor/Session/SceneDocumentRead.cpp` | v1 解码负责字段路径与数值表示 | 比例在窄化前校验；材质厚度沿用非负可表示性规则 | 补注释说明只检查尾数，保留真正的显式零 | 已核对 |
| `Editor/Session/SceneImport.hpp/.cpp` | 导入意图、终态展示及操作号归本会话 | 文档切换时清理状态，共享资产请求继续 | 补清操作号连续性与迟到取消请求的关系 | 已核对 |

## 本轮验收与留存

- **B 首审结论**　2026-12-07，`v2.0` 基准 `895030f44652d2358ea4abb99487cca32f6fdc9e` 加 A 交接的工作区变更。CR-001 至 CR-006 均开放，交 A 整改。本轮注释已核对，行为验收与最终版本签收待 B 复核。
- **输入和实测**　B 编辑前核对交接清单中 15 个已跟踪文件、7 个未跟踪 change 文件及 Debug、Release 两个产品程序的 SHA-256。新编译的 B 探针复用 A 的宿主装配、独立夹具副本及正式 Release 库；核对所登记的共享链接输入与 Release Shader 包，共 401 项匹配。在 Intel OpenGL 4.6 的两个独立进程中复现 CR-001 至 CR-005，CR-006 由操作文档与程序路径比对确认。日志中的 `PASS shutdown` 仅指正常退出。 [交接清单](../../../../build/d16-t02/a-local/review-inputs.json) · [B 探针](../../../../build/d16-t02/b-review/DocumentProbe.cpp) · [缺失布局](../../../../build/d16-t02/b-review/fresh-profile.log) · [残缺布局](../../../../build/d16-t02/b-review/partial-profile.log)
- **复用和限制**　正常 v1 组合往返、旧版默认值、模型依赖和 Win32 替换失败、保存中两个 owner 的版本变化、迟到候选以及合法布局跨进程恢复，复用 A 的原生回执并核对源码消费者。B 未重跑整套构建、手工鼠标操作或多驱动矩阵。 [A 的验证范围](tasks.md#a-local-verification)
- **注释与文档检查**　逐文件对照 A 的 SHA-256 基线，11 个第一方 C++ 文件的非注释行均相同，宏续行边界已核对。当前 change 严格校验和 Git 差异空白检查通过。
- **A 首轮整改**　2026-12-07，六项定向证据已登记。本轮正式构建、原生回放、严格 OpenSpec 和文档链接检查通过，交 B 复核行为及注释。 [整改验证](tasks.md#a-correction-1) · [B 首审快照](../../../../build/d16-t02/a-fix-1/b-first-review.md)
- **B 第一次复核**　同一基准加 A 首轮整改。5 项通过，CR-005 保持开放。B 编辑前按 A 清单核实 18 个已跟踪文件、7 个 change 文件、2 个产品程序、28 个链接输入、748 个着色器包以及登记的回放材料和夹具，SHA-256 均匹配。B 在独立目录重编探针，运行场景事务、合法布局恢复、节标题残片与 4 个位置/尺寸对照。首两次在 18 秒时仍等待 Shader；仅将探针渲染等待上限调至 120 秒后，原断言通过，正交输出取得票据 900。设备为 Intel OpenGL 4.6，未覆盖其他驱动或手工鼠标。 [B 运行回执](../../../../build/d16-t02/b-recheck-1/native-receipt.json) · [初次超时](../../../../build/d16-t02/b-recheck-1/initial-workflow.log) · [第二次超时](../../../../build/d16-t02/b-recheck-1/retry-18s.log) · [布局对照](../../../../build/d16-t02/b-recheck-1/docking-observations.json)
- **A 第二轮整改**　2026-12-07，CR-005 的原生回归、正式构建与隐藏启动、严格 OpenSpec 和文档链接检查通过。交 B 复核实际位置判定、有效停靠关系与注释。 [A 二次整改记录](tasks.md#a-correction-2) · [B 第一次复核快照](../../../../build/d16-t02/a-fix-2/b-recheck-1.md)
- **B 验收版本与结论**　2026-12-07，`v2.0` 基准 `895030f44652d2358ea4abb99487cca32f6fdc9e` 加签收清单所列工作区变更。CR-005 第二次复核通过，其余五项沿用第一次复核并核对输入。六项行为及本轮第一方注释均已通过 B 验收。 [签收清单](../../../../build/d16-t02/b-recheck-2/signed-inputs.json)
- **B 本轮实测与限制**　校验 A 二次交接文件、库、程序、Shader 包、布局夹具和回执的 SHA-256。用相同 Release 链接输入独立重编探针，完成八组启动观察和两次有效布局恢复，覆盖场景重开及布局替换失败时保留旧文件。Debug 和 Release 正式程序均隐藏启动、正常退出并写出布局。设备为 Intel OpenGL 4.6；场景数值、导入状态及长路径诊断复用第一次 B 原生回放。未做其他驱动或手工拖拽验证。 [本轮原生回执](../../../../build/d16-t02/b-recheck-2/native-receipt.json) · [第一次复核回放](../../../../build/d16-t02/b-recheck-1/workflow.log)
- **A 最终验证**　待 A 对照签收版本执行最终 verify、规格同步和归档。
