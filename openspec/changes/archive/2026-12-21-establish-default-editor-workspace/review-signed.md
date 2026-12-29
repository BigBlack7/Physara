# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-21 · **[B3 已签收](#b3)**。CR-001 至 CR-005 全部关闭，无撤回。下一步由维护者调度 A 核对签收输入并最终验证 |
| 完整任务编号、change 与审查边界 | [I01-D01-T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t01) · [establish-default-editor-workspace](proposal.md) · 首显、默认分区、布局恢复与实际视口和采样消费。无前置，不含 T02 或 D 整体验收 |
| A / B 会话及候选版本 | Agent-A 本轮实施，实际档位待确认。候选 A1 为 `v2.0` 的 `ec31303320fa0cccb3944f91324a488806af16f1` 加下列工作区输入。Agent-B 独立会话 B1 在此输入上首审并补注释。Agent-A 原会话在 B1 上整改，[A2](#a2) 经 [B2](#b2) 退回。A 原会话继续整改，当前候选为 [A3](#a3) |
| A 建议的审查档位 | A3 复核沿用 **Y · GPT-6.3 Astra · xhigh**。普通光标重入、宿主按钮坐标、ImGui 消费顺序与相对捕获互相影响，须分别核对同批与分批、后续移动及失焦取消。未修改 GPU 同步或资源寿命 |
| B 实际审查配置 | B1 首审、B2 与 B3 复核均为 Agent-B 同一独立 Codex 会话。实际档位、具体模型及推理级别待确认 |
| 检查入口、覆盖与限制 | [任务与自检](tasks.md#a-checks) · [设计](design.md) · 下列清单与原始结果 |

<a id="b3"></a>
### B3 的复核与签收输入

- **版本**　I01-D01-T01 · `establish-default-editor-workspace` · `v2.0@ec31303320fa0cccb3944f91324a488806af16f1` 加 [A3](#a3) 工作区与本轮 B 注释。证据根为 `build/I01-D01-T01/`。`A3/handoff.json` 的 SHA-256 为 `b462dc22048dd11fef01ebdb686d9a8814bdccd19e2c959478fd0afd840c54c6`。暂存区为空，20 份未暂存、3 份未跟踪均与清单原始字节一致。核对 `B2/source.json`、`A3/before/` 和 `fromB2`，差异为两份实现与五份文档。Debug、Release 正式与隔离程序、Editor、Platform 和 GLFW 库、每配置 381 个 Shader 包及 4 份参考输入匹配。
- **交还 A**　`B3/before/` 留存 B 补注释前的输入。`B3/source.json` 列出签收的 13 份第一方源码与构建文件和 1 份 GLFW 本地适配文件，清单 SHA-256 为 `382747e973a5d8b070eaf14f85185688dd8b927c20bdd9652944acc5e9c8d617`。`B3/signed.json` 另列全部 23 份工作区输入、相对 A3 的三处文件差异和复验证据。A 核对时使用留存原件，产品或构建输入变化须交回 B。本节其余 B3 证据均相对 `B3/`，重放须另建隔离目录并核对屏幕坐标。
- **实跑**　Win32 x64，RTX 4080 Laptop GPU，Release OpenGL（621.01）与 Vulkan，隔离本机用户目录。正式程序和核对过的 A3 观测副本分别运行。首击、后继移动和失焦取消见 [CR-005](#cr-005)。观测副本记录回调、请求和读回，未启用延迟注入。
- **CR-001、003**　`actions.py` 和 `additional.py` 实操。`narrow/` 从无参首显 2560×1417 还原，870×570 保留三栏，740×430 切 Assets 和 Diagnostics 后仍见受光图，(85,128) 选中 Matte dielectric。`recover.py` 用 B1 的 `resize2/final.ini` 复得 312×532 中央面板，分隔参考尺寸不变。`tiny32/`、`tiny40/` 放大后均能浮出 Inspector，Vulkan 再启位置仍为 (639,129)，分组保持，分隔参考尺寸均大于零。维持 B2 通过。
- **CR-002、004**　`recover.py` 回放 B1 的 `central`、`duplicated` 和三份 `missing-*`，每份恢复一个中央节点、三处独立分区，右侧两页同组。`partial/` 用缺左栏原件在 Vulkan 打开参考场景，选灯、切页、关视口、重置、撤销和重做，画面与显隐对应。沿用 B2 的带断言检查和完整布局矩阵。维持 B2 通过。
- **固定采样**　`verify.py` 复核 A3 OpenGL 可见窗口 F11 与底栏输入对照（间隔 1，票据 230–235）和 B3 `bench-vk/` 隐藏窗口实跑（FIFO，票据 229）。正式程序与场景身份匹配。1280×720 下两端显示和渲染均为 612×624，有效矩形 [0,82,612,459]，Forward、无 AA、12 项绘制、3 盏灯，实际提交编辑器叠加，正常退出。A2 个人叠页原件字节未变。
- **交接检查**　单 change 和全量严格校验通过（58/58）。14 份文档的 320 个本地引用和其中 159 个锚点均有效。工作区与暂存区差异检查通过，另查 3 份未跟踪源码行尾。相对 A3 只勾选 CR-005 的 B 项和任务 7.1。
- **证据边界**　沿用 B1、B2 未受影响的首显组合、旧版迁移、写入失败、迟到拾取及画面对照。复核 A3 的构建日志、静态 GLFW 目标与通知安装规则。B3 未重跑 Debug、完整旧配置矩阵、写锁或延迟注入，未制作完整静态安装包。短测只证明功能与工作量，未作性能比较。范围止于 T01。

#### 非阻塞建议

`tabs.py` 在正式 OpenGL 先开 Frame Statistics 再开 Assets，1280×720 缩至 900×535 后还原，底区前台页变为 Frame Statistics。见 `tabs-after/{both,return}.png`。与 `tabs-before/final.ini` 对照，缩放及 F11 往返后的 `tabs-after/final.ini` 仅底区 `Selected` 改变。两页仍打开，分组、顺序、参考尺寸及入口保留。[增量规格](specs/editor-session-input/spec.md)要求保留个人停靠和显隐，未约定底区前台页。建议后续恢复时优先显示折叠前的活动页。

<a id="a3"></a>
### A3 的候选范围与复核入口

- **基准**　`v2.0`，HEAD `ec31303320fa0cccb3944f91324a488806af16f1`。接手时核对 B2 注释后的 13 份产品输入。当前 `git diff --cached` 为空，`git diff HEAD` 涉及 20 个文件，另有 3 个未跟踪输入。相对 A2 总清单新增的已跟踪路径是 `ThirdParty/glfw/src/win32_window.c`、`ThirdParty/README.md`、`Runtime/RuntimeNotices.md`。未跟踪仍为 `Editor/ImGui/WorkspaceIni.hpp`、`Editor/ImGui/WorkspaceIni.cpp`、`Editor/Panels/WorkspaceLayout.cpp`，其余路径见 A1 清单。
- **本轮差异**　相对 B2 只有 [GLFW Win32 窗口过程](../../../../ThirdParty/glfw/src/win32_window.c)与 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 改变行为。更新[依赖说明](../../../../ThirdParty/README.md)、[随包通知](../../../../Runtime/RuntimeNotices.md)、迭代入口、本单和 [change 自检记录](tasks.md#a3-checks)。I01 计划已恢复为待 B 复核，与 B2 接手时字节一致。保留 B 的注释，关于批末位置与按钮边沿的说明随旧补偿逻辑更新。已通过的四项及 B2 结论原样保留。
- **候选与证据**　以下 A3 路径均相对 `build/I01-D01-T01/A3/`。只读 `handoff.json` 的 `fromB2`、工作区及产物哈希，按需对照 `before/` 中的 B2 工作区与原库。A2 和 B2 的原样本未覆盖。重放另建隔离目录，脚本依赖当时的屏幕坐标。用 `snapshot.py` 留存输入，`manifest.py` 核对 A2 历史、B2 输入、A3 产物、事件序列和图片。不要在 B 改动后重新生成 A 的清单。
- **构建**　Win32 x64、VS 2022、RTX 4080 Laptop GPU。沿 A1 的 `cmake --build build --config <配置> --target Physara --parallel 6 -- /nr:false /v:minimal`，用 `../stage.ps1 A3/candidate <配置>` 复制到隔离目录。以 `ReleaseFinal.log`、`Debug.log` 为准。早期 Release 的 C4133 已按 GLFW 公开句柄转换方式修正。Release SHA-256 为 `c730e039b1c57bba64d41a19f39e9cf686004bf1a5066b8ca56e72afe3359a3a`，Debug 为 `95db7f423226ced3b4433238ce8ea51e60b7b48fc56bd12237a4e4538259b92f`。程序与对应隔离副本一致，每配置 381 个包和 4 份参考输入与 A2 相同。
- **复核重点**　由 `WM_MOUSEMOVE` 追到 [GLFW 位置去重](../../../../ThirdParty/glfw/src/input.c)、[官方平台回调](../../../../ThirdParty/imgui/backends/imgui_impl_glfw.cpp)、[宿主记录](../../../../Platform/GlfwInput.cpp)、[按钮位置封存](../../../../Platform/InputState.cpp)、[ImGui 事件队列](../../../../ThirdParty/imgui/imgui.cpp)及 [底栏](../../../../Editor/Panels/WorkspaceLayout.cpp)。再核对 [视口导航](../../../../Editor/Viewport/ViewportNavigation.cpp)和 [拾取回执](../../../../Runtime/PickReadbacks.cpp)。`probe.ps1` 在隔离目录从本轮源码生成观测副本，链接本轮 Release 对象和库，记录位置、模式、按钮、面板需求和实际读回。未在产品增加测试入口。
- **回归与限制**　`isolate.py` 用 A2 的真实叠页配置运行正式 OpenGL 固定采样，按 F11 和点击 Assets 后仍为默认分区，ini 未改写。`isolate/out.log` 预热 3、成功采样 6，票据 230–235，间隔 1，612×624、有效矩形 [0,82,612,459]。本轮仅作功能核对。CR-001 至 CR-004 沿用 B2 已通过的分区与恢复结论，未重跑完整旧配置矩阵、写锁、Vulkan 固定采样或延迟注入。开发构建的安装被静态运行库检查拒绝，见 `install.log`。另按[安装说明](../../../../Docs/Build.md#runtime-install)在 `static/` 配置静态运行库并编译 Release 的 glfw 目标，核对生成规则中的通知和许可路径，见 `static-config.log`、`static-glfw.log`、`static/Runtime/cmake_install.cmake`。未构建或发布完整静态安装包。
- **交审检查**　`git diff --check` 与 `git diff --cached --check` 通过，另查 3 份未跟踪源码行尾。`links.py` 核对 14 份文档的 311 个本地引用及其中 155 个锚点。单 change 和全量严格校验通过，见 `openspec-validation.json`，共 58/58。A2 原件 468 项及取用的 B2 材料 43 项哈希未变。

<a id="b2"></a>
### B2 的复核范围与交还

- **输入**　核对 [A2](#a2) 原清单 SHA-256 `a9e6af31ed17a43ca2faaa8a06ee232fb16f367d2b9a738adb768bddecff569b`。分支、HEAD、空暂存区、17 份未暂存和 3 份未跟踪原始字节一致。`A2/before/` 的 13 份产品输入与 `B1/source.json` 一致。相对 B1 的 5 份产品和 4 份文档差异均与 `fromB1` 相符。正式与隔离的两套 exe、Editor / Platform 库、各 381 个包和 4 份参考输入均匹配。沿用已通读且内容未变的部分，核对新逻辑及实际消费者。
- **本轮实跑**　证据根为 `build/I01-D01-T01/`。B2 在 `B2/` 新建隔离目录，使用 A2 Release 双端、Win32 x64、RTX 4080 Laptop GPU、96 DPI。以 `dockcheck.ps1` 重编带断言探针，`restore.py` 对 13 组布局先用 OpenGL、再用 Vulkan 启动，另有 4 次未布局退出。用 `actions.py` 实操窄窗受光选取、极矮窗口放大与浮动、缺页恢复和显隐历史。收起及首击观察还使用已核对的 A2 探针，`quick.py` 以正式程序交叉验证。详见[原编号记录](#问题与整改)。
- **回归与复用**　`B2/verify.py` 复核 A2 的 7 份原始短测，程序、场景、窗口、同步、画布及矩形、12 项绘制、3 盏灯、实际叠加、合格交换票据与隔离 ini 均符合 A2 交接。重读 A2 两端 FrameOutput，(364,301) 从 (27,49,56) 降至 (19,36,40)，(546,495) 保持 (247,191,136)。核对探针源码差异及 OpenGL 迟到拾取的拒绝与成功票据 380、474。保留 A1 首显、宿主重建、写锁和 B1 的适用证据，A2 修正范围以上述复验为准。
- **边界**　`B2/pick.py` 在 Vulkan 受光图移窗后首次点击 (369,307) 命中 Matte dielectric。未观测该次输入是否同批，不能据此推断底栏反例也影响拾取。本轮未重跑产品 Debug、150% 跨屏调灯、锁文件及延迟故障注入，未比较性能。复验脚本使用当时的屏幕坐标，重放时另建空目录，保留原件。
- **交还**　`B2/before/` 保留补注释前的 A2 原件，`B2/source.json` 登记 B2 注释后的 13 份产品输入。A 保留注释与通过项，沿 CR-005 补充修正、新候选及回归，再交维护者调度复核。

<a id="a2"></a>
### A2 的候选范围与复核入口

- **基准与差异**　仍为 `v2.0` 的 `ec31303320fa0cccb3944f91324a488806af16f1` 加工作区。暂存为空，未暂存 17 份、未跟踪 3 份，路径沿用下方 A1 清单。接手时逐份核对 B1 的 13 个产品输入并留存原件。相对 B1，产品改动仅涉及未暂存的 `Editor/Panels/Workspace.cpp`、`Workspace.hpp`、`Editor/Session/EditorSession.cpp` 和未跟踪的 `Editor/Panels/WorkspaceLayout.cpp`、`Editor/ImGui/WorkspaceIni.cpp`。另更新本单、迭代入口、I01 计划和 change tasks。保留 B1 注释和历史回执。
- **A 建议复核**　沿用 **Y · GPT-6.3 Astra · xhigh**。要分开核对受损树准入、有效分组保留、分隔线尺寸和真实画布，另查光标重新进入时的输入归属。场景、渲染算法、RHI 和采样协议未改。实际档位与 B 复核结论由 B 填写。
- **直接消费者**　沿用 A1 路径，另从 `GlfwInput` 发布的光标位置和进入事件追到 `EditorSession::Advance`、ImGui 命中、`Workspace::DrawPanels`、缩略图需求和诊断页。通过 `WorkspaceIni` 准入后，核对固定版 ImGui 的 `DockNodeFindInfo`、`DockNodeTreeUpdatePosSize` 和分隔线更新。
- **证据目录**　下列 A 修正记录均相对 `build/I01-D01-T01/A2/`，B1 记录仍相对原目录。以 `handoff.json` 的 `fromB1` 和 `before/` 对照原始输入，工作区总差异仍须含未跟踪文件。A1 的程序和包保留在原隔离副本，重建前已另存 A1 的两种配置库。只读原件，重放使用新目录。中间排查结果与最终候选分开，最终复测以 `verified*`、`verifyInput.py`、`case-*` 和下列回归清单为准。
- **构建**　VS 2022、Win32 x64、RTX 4080 Laptop GPU，按 A1 命令依次构建两种配置。见 `ReleaseFinal.log`、`DebugFinal.log`，以 `../stage.ps1 A2/candidate <配置>` 准备独立副本。Release SHA-256 为 `f79e3e052c2ddf4b873b2f4e56f2c333fb7f9578eb47578bb5101ed63659b7d4`，Debug 为 `c80414099d23cde62d69db1ab254ab991d6dd93e578774e5da1ebd21e1e43a58`。
- **实跑**　`dockcheck.ps1` 复用 B1 的探针源码，重新编译后跑 7 组带断言检查。`verifiedTree.py` 以独立配置跑 14 组各两次启动及 4 组未布局退出。`verifiedHit.py`、`verifiedPanels.py` 操作正式窗口，原图及 `state.jsonl` 与各组放在一起。`probe.ps1` 临时链接带位置、可见性及拾取观测的程序，`trace.py` 记录光标修正前反例，`verifyInput.py` 在本次库上重测，不改变正式构建。
- **固定采样**　`bench.py` 与 `isolation.py` 按[原配方](tasks.md#a-checks)在隔离副本运行。四份 `bench-candidate-*/out.log` 和 `isolation/out.log` 均完成，1280×720 下 display 与 render 同为 612×624、有效矩形 [0,82,612,459]，Forward、AA None、12 项绘制、3 盏交付灯和 UI 叠加。OpenGL 间隔 1，Vulkan FIFO，均为预热 3、成功样本 6，隔离 ini 字节保持原样。另用 `boundary.py` 重放 B1 的 656×440 隐藏短测，`small-{opengl,vulkan}/out.log` 均为 363×344、[0,36,363,272]，成功票据分别为 201、247。
- **产品回归**　`verifySuite.py` 依次调度各原操作脚本。见 `final-{opengl,vulkan}/` 原图、状态和 FrameOutput，`pixels.log` 两端 (364,301) 均从 RGB (27,49,56) 降至 (19,36,40)，自发光点 (546,495) 不变。实测 96 → 144 → 96 DPI，画面与选取一致。`pickFinal/err.log` 的 OpenGL 票据 380 被拒，恢复后票据 474 生效，View 与纹理身份未变。`regroup{,-second}` 重新合并四页后重启保持同组，`controls2`、`restart2`、`edges`、`debugSmoke` 覆盖模态、专注、显隐重放、失焦恢复和 Debug Vulkan 重置。
- **复用与限制**　A1 首显参数矩阵、同进程宿主重建和锁文件诊断仅沿用原验证结论，相关参数、宿主和原子替换逻辑没有行为变化。重建程序与隔离副本逐项核对，两个配置各 381 个包及 4 份场景输入与 A1 一致。未测试锁文件与场景另存并发，未对 Vulkan 注入延迟。相对光标排除条件按源码核对，未实测飞行中跨屏。未穷举任意手改 ini 与复杂自定义树。短测只判功能。T02、D01 整体验收与最终签收均不在本轮。
- **自检入口**　`links.py`、`openspec-validation.json`、`manifest.py`。严格校验通过 58/58。核对两侧 Git 差异和 3 个未跟踪输入。B1 的菜单、专注说明随入口移至 `WorkspaceLayout.cpp`，头文件的建树前提从工作区为空更新为可用空间不足。

### A1 的输入

开工时分支与 `origin/v2.0` 一致，工作区干净。交审时 `git diff --cached` 为空。以 `git diff HEAD` 和 `git ls-files --others --exclude-standard` 共同核对，新增源文件也参与构建。

| 状态 | 文件 |
|---|---|
| 未暂存，首显 | `Runtime/Main.cpp`、`Platform/DeviceHost.hpp`、`Platform/GlfwWindow.cpp` |
| 未暂存，窗口与会话 | `Editor/CMakeLists.txt`、`Editor/ImGui/GlfwPlatform.cpp`、`Editor/Session/EditorSession.cpp` |
| 未暂存，面板 | `Editor/Panels/` 下的 `Workspace.hpp`、`Workspace.cpp`、`DocumentPanel.cpp`、`ScenePanels.cpp` |
| 未跟踪，产品必需 | `Editor/ImGui/WorkspaceIni.hpp`、`Editor/ImGui/WorkspaceIni.cpp`、`Editor/Panels/WorkspaceLayout.cpp` |
| 未暂存，文档与状态 | `Runtime/Runtime.md`、`Docs/Build.md`、`Docs/Performance/OpenGLQualityCostBaseline.md`、`Docs/Iteration.md`、`Docs/Iteration/Active/I01-EditorWorkspace.md`、本问题单、`openspec/changes/establish-default-editor-workspace/tasks.md` |

**直接消费者**　沿 [Runtime](../../../../Runtime/Main.cpp) 的参数出现位追到 OpenGL 与 Vulkan 共用的 [GLFW 窗口](../../../../Platform/GlfwWindow.cpp)和 [GlfwInput](../../../../Platform/GlfwInput.cpp)。从 [Workspace](../../../../Editor/Panels/Workspace.cpp) 追到 [EditHistory](../../../../Editor/Commands/EditHistory.cpp) 的显隐记录、[Viewport](../../../../Editor/Viewport/Viewport.cpp) 的有效矩形、[EditorSession](../../../../Editor/Session/EditorSession.cpp) 的图像匹配与拾取失效、[PickReadbacks](../../../../Runtime/PickReadbacks.cpp) 的迟到完成。核对 [Frame](../../../../Runtime/Frame.cpp) 的实际采样需求、[Benchmark](../../../../Runtime/Benchmark.cpp) 的计样条件和 [BenchmarkReport](../../../../Runtime/BenchmarkReport.cpp) 的实测值。布局文件在 [GlfwPlatform](../../../../Editor/ImGui/GlfwPlatform.cpp) 读入和发布，固定采样绕开个人配置。

### A1 的本地证据

以下相对路径均在 `build/I01-D01-T01/`，仅按需查看。先查 `handoff.json` 中基准、工作区原始字节 SHA-256、两种配置的程序与库、包清单、参考输入和证据路径。清单冻结在 B 改动前，复查时勿覆盖。临时脚本、探针与隔离副本均被 Git 忽略，不属于产品构建。交互脚本按当时屏幕坐标操作，重放需另用空白测试目录。

- **构建与实机**　Win32 x64，VS 2022，RTX 4080 Laptop GPU，NVIDIA 621.01。仓库根执行 `cmake --build build --config Release --target Physara --parallel 6 -- /nr:false /v:minimal`，Debug 同式。见 `dialog.log`、`debug2.log`。核对 `candidate/bin/<配置>/Physara.exe`、`candidate/Shaders/<配置>/` 的 381 个包及场景、模型、几何、环境与对应构建或源文件一致。Release 程序 SHA-256 为 `9e00de72c5cfe5de3c91b8d374ed17c84e3a7b37a88ad55302fc7e155b7c66e7`，Debug 为 `2b082e037754dd0d53881007a7e83093a92f4d0481982bf195b58efb80dd99a7`。
- **首显**　`launch.py` 的 `launch0` 至 `launch8/state.jsonl` 记录客户区、DPI、最大化、可见、最小化与前台标志。无参及显式两端首次可见均最大化，实测 2560×1417，能还原至 1280×720、移屏改成 845×512 并再次最大化。单维、双维和隐藏保持窗口化。`launch8/args*.log` 首行依次为 2、1、0、0。另见 `host.ps1`、`host.log` 同进程两端连续重建结果。
- **迁移与恢复**　复用 `9418d7a` 的旧程序，至基准只差文档与 change，程序 SHA-256 为 `5f9476c6ceb420a7d3bb9be0aa6fb94a7f3fa8abff780b57c5e2b293dd9266b5`。本轮实取 `old2`、`split2`、`floating` 的图和 `final.ini`。按 `restore.py` 对照 `restore-*/final.ini`、`regroup{,-second}` 和 `roundtrip`。实拖重叠后四页仍同组。超限和坏树回退，漂出浮窗可找回。对照 `restore-{none,locked}/Physara/imgui.ini` 与旧拆分样本。另用 `lock.ps1` 拒绝实际替换，`lock.log` 有失败诊断，旧字节及文档版本、路径、清洁状态未变。
- **布局与输入**　`controls.py` 对应 `controls2`、`restart2`，`edges.py` 对应 `edges`、`debugSmoke`。核对展开和拖高、逐级收起、窄窗打开、失焦、留边、专注和重置前后图、撤销重做、异目录重启。Debug 实跑 Vulkan 专注往返和重置，其余主体实跑 Release。
- **画面**　`exercise.py`、`screens.json`、`final-opengl/`、`final-vulkan/`。对照 `state.jsonl`、原尺寸 `before/after`、`assets/diag`、`pick150/max/pick` 各 PNG 及各自 `Physara/Screenshots/FrameOutput-*.png` 末尾 1、2、3 的调灯前、后、最大化合成。见 `pixels.ps1`、`pixels.log` 的受光点与自发光对照。使用隔离的 `LOCALAPPDATA` 和资源副本，退出放弃临时修改。
- **拾取**　`probe.ps1` 在工作包内从源码生成带观测点的临时副本，链接本次 Release 对象与库。用 `pickFinal.py` 取得 `pickFinal/err.log` 及同目录图。真实 OpenGL 读回延后约 2.3 秒，专注切换前的票据 392 在映射 1 返回索引 3，被拒绝。恢复后同位置票据 485 在映射 3 命中同一索引并应用。View 和纹理均保持 0.1。延迟只在探针程序中引入。
- **固定采样**　`bench.py` 的 `bench-candidate-{opengl,vulkan}{,-hidden}/out.log` 是四份原始 JSON。另见 `isolation.py` 及 `isolation/` 的可见 OpenGL 输入对照。各次报告程序身份一致，正常退出，隔离 ini 字节未变。详见任务中的配方和栅格。

**交审检查**　`git diff --check`、`git diff --cached --check` 通过，未跟踪源码另查行尾。`links.py` 核对文档跳转，`openspec-validation.json` 记录严格校验 58/58 通过。`manifest.py` 是生成 A1 清单时使用的临时脚本。

**限制**　首次可见以 Win32 窗口观察和稳定状态核对，未录制每一帧。失焦实测为分隔线拖动中最小化。双端均实测选取，延迟注入仅覆盖 OpenGL。写入失败在干净文档上验证，未同时触发场景另存。未遍历任意手改 ini、全部屏幕组合或其他 GPU。短采样仅证明功能，长期性能对比和新同步机制验收不适用。

<a id="问题与整改"></a>
## 审查发现与整改

**B1 首审未通过。** 以下位置按补注释后的工作区标注。依据为 [T01](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d01-t01)、[工作区增量](specs/editor-session-input/spec.md)和[设计](design.md)。B1 证据均相对 `build/I01-D01-T01/B1/`。复验请复制输入到新目录，保持 A1 和 B1 原件。

### CR-001 [P1] 从最大化还原后，打开底区会挤掉主视口

- **位置与依据**　[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 62–69、155–164、206–221，沿 [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 的 `DrawViewport` 到 [Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) 308–338。工作区增量要求缩窗优先让出底区、左栏，切页后主画面仍有内容面积。
- **触发与影响**　空配置无参数启动 OpenGL，首次最大化 2560×1417，打开参考场景选方向灯。未拖分隔线，缩至 740×430 后从底栏点 Assets。原底区参考高度仍为 414，挤掉工具栏下的画布，Inspector 显示 `Pending - waiting for viewport layout`。对照 `shrink/compact.png`、`shrink/stats.png`（实际打开的是 Assets）、`shrink/wide.png`。另一例从同样首显还原到 870×570，左右栏仍同时提交，中央面板只剩 32 像素宽，缩至 840 后反而恢复。见 `resize2/at870.png`、`at840.png`、`final.ini`，同尺寸直接启动的 `fresh-870` 视口宽 351。
- **修正与复验**　按本轮可用空间和已恢复的分区尺寸保证视口实际可用，显式展开底区也须保留画面。重放以上两条缩放路径，核对左右栏、底区、有效图像和选中灯名，切到受光模式再点选。放大后保留个人分组和可用的拖动尺寸，重查固定采样栅格。
- [x] A 已整改并自检
- A 修正与证据　按中央叶相邻分区和本轮菜单后的逻辑空间临时限制两栏与底区的参考尺寸，保留用户拖动结果。`verifiedHit.py` 与 `verified-hit/` 从 2560×1417 最大化打开参考场景，依次缩至 870×570、840×570、740×430。选中方向灯，打开 Assets 和 Diagnostics 后受光画面与灯名仍可见，点击 (85,128) 命中 Matte dielectric。`case-restoredMax{1,2}` 用 B1 的 `resize2/final.ini` 连续启动，中央面板宽从 32 增至 312，左右参考宽仍为 318、563，底区参考高仍为 414。`controls2/` 另查拖高与显隐。固定采样见 A2 回归。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 从 2560×1417 还原，870×570 中央面板宽 312，840×570 左栏让位。740×430 依次打开 Assets、Diagnostics，实际受光图和方向灯名保持可见，(85,128) 命中 Matte dielectric。放大及 F11 往返后仍可编辑。见 `B2/narrow/`、`restore{1,2}/`，两次启动保留左右 318、563 及底高 414 的参考尺寸。补充临时限制的作用期和分隔线写回说明。

### CR-002 [P1] 非法中央节点通过导入检查，触发 ImGui 建树断言

- **位置与依据**　[WorkspaceIni.cpp](../../../../Editor/ImGui/WorkspaceIni.cpp) 114–144 只统计拆分和子节点，未检查后续中央标记。[GlfwPlatform.cpp](../../../../Editor/ImGui/GlfwPlatform.cpp) 152–159 将原文交给 ImGui。设计第 4 节要求在导入前阻止不安全的树。[固定版 ImGui](../../../../ThirdParty/imgui/imgui.cpp) 的 `DockNodeFindInfo` 19213–19217 要求同一树中至多一个中央节点且必须为叶。
- **触发与影响**　从恢复后的默认 ini 出发，分别在根的 `Split=X` 后、左叶的 `SizeRef=232,476` 后加入 ` CentralNode=1`，保留原中央叶。见 `central/initial.ini` 和 `duplicated/initial.ini`。Release 实跑两份均正常退出但把冲突标记原样写回。带断言的 CPU 探针用候选检查器和仓库 ImGui 加载同一原文后调用 `DockSpaceOverViewport`，两份都返回 `ValidDockTree=1`，分别在 19216、19215 断言终止，退出 3。正常对照退出 0。见 `tree.py`、`DockCheck.cpp`、`dockcheck.ps1`、`dockcheck.log`。
- **修正与复验**　导入前按实际读取语义检查每棵树的中央标记，冲突时安全恢复，防止下次启动重现。以两份反例及默认、用户拆分、独立浮动组作对照。检查带断言路径、Release 启动及第二次启动，确认正常分组未被误删。
- [x] A 已整改并自检
- A 修正与证据　在 ImGui 导入前按固定版字段顺序读取标记，按根登记中央叶，拒绝非叶标记或同树重复。`dockcheck.log` 中 B1 两份反例及 NoResize 后的非零冲突均返回 `ValidDockTree=0`，进程退出 0。默认、拆分、独立浮动组和两棵树各自有中央叶的对照均正常建树。`case-{central,duplicated}{1,2}` 分别用 Debug 打开原反例、Release 再启动，回写仅一个中央叶。`case-separate{1,2}` 保留两棵树。最终 Release 另直接打开两份原反例，见 `raw-central`、`raw-duplicated`。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 重编固定版 ImGui 断言探针，原两份坏树和带 `NoResize=1 CentralNode=-2` 的变体均在导入前拒绝，4 份合法树通过。两份原始坏树均经 Release OpenGL 直接启动、Vulkan 再启动，输出只保留一个中央叶。独立浮动组与主树各有中央叶的对照保留。见 `B2/dockcheck.log`、`central{1,2}`、`duplicated{1,2}`、`separate{1,2}`。补充每棵树的约束和非零标记语义。

### CR-003 [P2] 极矮窗口首启后放大，出现全叠页或无法读回的布局

- **位置与依据**　[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 46–69、150，[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1521–1549，[WorkspaceIni.cpp](../../../../Editor/ImGui/WorkspaceIni.cpp) 54–57、94。设计第 2、4 节要求推迟到首次有效工作区分区，普通布局应能跨会话恢复。
- **触发与影响**　两次均从空配置启动，再放大到 1280×720。传 `--height=32` 时，建树早退后仍提交 DockSpace，放大后把临时根当成已恢复的根，四页全部叠放并以新版布局保存。传 `--height=40` 时，剩余高度 2，建树产生 `SizeRef=232,0` 和 `628,0`。放大后拖出 Inspector，正常退出仍写出零高参考尺寸。下次导入整树被拒，浮窗丢失。见 `compact.py`、`init32/standard.png`、`init32-again/final.ini`、`init40/custom.png`、`init40/final.ini` 和 `init40-again/second.png`。
- **修正与复验**　区分等待首次可布局的临时根和真实个人布局。只有能够生成可读回的分区时才确认布局已建立。用上述两个高度从小窗放大，检查默认分区、自由浮动、正常退出及重启。尚未建立布局就退出时保留旧文件。
- [x] A 已整改并自检
- A 修正与证据　按窗口最小尺寸和分隔线判断是否可分区，空间不足时不创建临时根或面板记录。已建立的树仅保活。`verified-init32`、`verified-init40` 分别用 Release、Debug 启动，放大到 1280×720 后均为三栏，拖出 Inspector 再正常退出。`-again` 的 Release 重启保留浮窗及其余分组，参考尺寸为正。`verified-skip{32,40}` 未放大直接退出，旧拆分字节不变。`verified-absent{32,40}` 未创建 ini。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 空配置分别以 `--height=32`、`--height=40` 启动，放大至 1280×720 均为三栏。拖出 Inspector 后所有参考尺寸为正，次启仍为浮窗 (639,129)，其余分组未变。未放大退出时，原拆分字节不变，无文件时不创建。见 `B2/tiny{32,40}`、对应 `again` 和 `keep*`、`empty*`。补充首次建树的可用尺寸前提。

### CR-004 [P2] 已有停靠树缺失侧栏记录时，把缺页补进中央视口

- **位置与依据**　[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 57–58、71–138。恢复分支没有为缺失的 Hierarchy 找回左侧位置，右侧两页均缺失时同样没有目标。空目标统一回落到 `middle`。工作区增量的损坏恢复场景要求保留可独立恢复的安排，无有效位置的面板回到可达的默认位置。
- **触发与影响**　仅从正常三栏配置移除 `[Window][Physara.Hierarchy]` 一节，保留全部节点、右栏与视口。1280×720 启动后，左侧叶仍在，Hierarchy 却与 Viewport 同为 `DockId=0x00000006`。Vulkan 打开参考场景后切到 Hierarchy，场景消失，Inspector 等待视口布局，手动 Reset 才恢复。见 `missing-left/initial.ini` 和 `Physara/imgui.ini`、`left-check/scene.png`、`hierarchy.png`、`reset.png`。另见 `missing-right`，同时缺 Inspector 和 View Settings 时两页都进入中央组。
- **修正与复验**　按面板角色补齐缺失位置，不改已有的可用分组。分别缺左页、缺两张右页、仅缺视口，再用用户主动合并四页的完整样本作对照。检查初次显示、切页和再次启动，避免误拆有效自定义组。
- [x] A 已整改并自检
- A 修正与证据　查原设置中的叶节点归属，补缺先复用同组或对应方向的空叶，必要时拆分中央叶并让原组整体继承。`case-missing-{left,right,view}{1,2}` 逐一恢复，层级、右栏、视口分别占用 5、2、6 号叶。`verified-missing-*-visible/` 在 Vulkan 打开场景、选灯、切换右栏，中央画面持续可见。`case-fallback*` 覆盖没有可用侧叶，`case-{stack,ambiguous,split,offgroup}*` 保留真实叠页、近似旧版、旧拆分与浮动组。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 通过。** 缺左侧、缺整组右侧、仅缺视口，另加仅缺 Inspector、同时缺两侧，均恢复三个独立区域，右侧两页同组。用户主动合并和旧版改选的叠页均保持原组。Vulkan 从缺左页原件打开参考场景，选灯、切右页、关闭视口、重置、撤销和重做均符合预期。见 `B2/restore.log`、`partial/`。补充拆分后原组继承与提交时机。

<a id="cr-005"></a>
### CR-005 [P2] 用户手动收起的底区在缩放往返后自行展开

- **位置与依据**　[WorkspaceLayout.cpp](../../../../Editor/Panels/WorkspaceLayout.cpp) 213–221、280–293。底栏再次点击只写 `m_FoldBottom`，与尺寸触发的临时收起共用同一值。[设计](design.md)第 2 节要求空间恢复时仍尊重用户显式隐藏。
- **触发与影响**　1280×720 下点 Assets 展开，再点同一入口收起。缩至 900×535 再恢复 1280×720，全程不点其他入口。Assets 自行重开，中央画布再次变矮，资产页重新产生可见需求。见 `more.py` 和 `fold/{open,closed,smaller,wide}.png`。
- **修正与复验**　区分显式收起与临时让出空间。以上步骤应保持收起，原先保持展开的对照组应自动恢复，显式重开仍有效。用诊断页重复，确认收起期间不新增页面需求，专注往返保留普通状态。
- [x] A 已整改并自检
- A 修正与证据　显式收起和按尺寸临时让位分别记录，面板及 Surface Preview 共用收起判断。`verified-fold-{assets,statistics}` 在 1280×720 → 900×535 → 1280×720 和 F11 往返后仍尊重手动收起，显式重开有效，未手动收起的对照自动恢复。复测发现跨屏移窗后直接回到同一客户区坐标会漏掉首次点击。`trace-assets/err.log` 记录宿主 (26,710) 与 ImGui 屏外旧值。现在只在正常输入重新进入时补齐已发布的位置，不改按钮边沿。`verified-{assets,statistics}/err.log` 显示两端坐标一致，首次点击生效，收起后可见标志归零，资产缩略图请求从 2 降到 0。
- [x] B 已复核通过
- B 复核、回归与注释结论　**B2 未通过，沿 CR-005 退回 A。** 显式收起和临时让位已分离。Assets、Frame Statistics 在原缩放和 F11 往返后保持用户选择，先悬停再按也能重开。资产收起时需求从 2 归零。见 `B2/fold-{assets,statistics}/`。已补两种状态与 Surface Preview 的说明。A2 新增的移窗后首次命中修正仍有以下反例。
- **剩余触发与影响**　Release OpenGL，96 DPI，1280×720 下在 (26,710) 打开并收起 Assets。移到另一屏缩至 900×535，再放大到 1280×720。保持测试窗口在前台，移回同一客户区点，立即按下，约 130 ms 后原地释放。第一次只高亮入口，底区未展开。相同点再点一次才打开。正式程序与观测副本各 3 次均复现，9 对截图逐字节相同。见 `B2/quick.py`、`fast-product/{before,fast,second}0.png` 及编号 1、2 的对照，`quick/err.log` 第 24–27、46–49、68–71 行。
- **位置与依据**　[工作区增量](specs/editor-session-input/spec.md)要求缩放后可从入口找回面板，[输入规格](../../../specs/editor-session-input/spec.md)要求按本轮输入顺序判定归属。[事件类型](../../../../Platform/Input.hpp) 331 的 `4 2 3` 对应进入、按钮、位置。[输入累积](../../../../Platform/InputState.cpp) 194–204 在按钮处封存位置，[宿主补查](../../../../Platform/GlfwInput.cpp) 342–381 可在其后才发布新坐标。[EditorSession](../../../../Editor/Session/EditorSession.cpp) 852–865 追加的是批末位置。[ImGui](../../../../ThirdParty/imgui/imgui.cpp) 11408–11431 在按钮变化后将后续位置推迟处理。第一次按下时宿主批末已为 (26,710)，ImGui 仍为 (2658,805) 或 (−2606,615)，释放时位置才一致。`verifyInput.py` 的 140 ms 悬停使进入与按下分批，原成功记录仍有效。
- **整改与复验**　保证普通模式重新进入时，首次按下按当时有效位置处理且仅消费一次。不得以批末坐标覆盖同批按下后的真实移动。分别重放立即点击和分批点击，检查按钮顺序、首击开关、收起后需求及后继点击。回归视口按下后移动、失焦恢复、相对捕获、固定采样输入隔离。保留已通过的显式收起行为。
- [x] A3 已按原编号补充整改并自检
- **A3 判断与修正**　确认反例。A2 在批末追加位置，只覆盖进入和按下分批的情形。`beforeClick.py` 复用 B2 的 `quick.py`，A2 正式程序本轮 3 次里 2 次丢首击。Win32 已有进入消息的真实坐标，但 GLFW 对与缓存相等的位置去重。现在仅对普通光标首次重入且坐标相同的情况补发这条消息的位置，先进入、再位置、后按钮。不同坐标走原去重路径，相对捕获不进入补发分支。移除会话的批末追加，按下后的移动保留原顺序。固定上游版本、许可及原始归档校验值不变，本地差异已标注。
- **A3 复验**　`buttons.py` 在 96 DPI 重放 B2 的 130 ms 立即点击。正式程序和观测副本各 3 次，均首击展开、后继点击收起，`fast-product/` 与 `fast-probe/` 9 对 PNG 的字节一致。`fast-probe/err.log` 第 103、212、321 帧均为同批 4、3、2，按下边沿和 ImGui 同为 (26,710)。释放后可见，后继收起使缩略图需求从 2 降至 0。`fold-assets/` 与 `fold-statistics/` 分别用 OpenGL、Vulkan 覆盖先悬停再点、立即点击、显式收起及临时折叠、F11 和缩放往返。
- **A3 按下后移动**　`pick.py` 用正式 Vulkan 受光图重放 B2 首击，见 `fast-pick/firstPress.png`。`litMotion.py` 在 96 和 144 DPI 往返两球，`lit-motion/err.log` 第 495、565、639、714 帧均为同批 4、3、2、3。按下点 (369,307) 与 (487,304) 交替，批末已到另一球。票据 494、564、638、711 各只应用一次，索引依次为 3、4、3、4，画面选中按下时的对象。
- **A3 取消与恢复**　`motion.py` 的 Base Color 只核对坐标和导航，受光选取依据上一项。Vulkan 导航相机两次实际进入相对模式，一次正常释放，一次最小化失焦。恢复时第 503 帧为普通模式、导航结束、丢弃失效批次，随后底栏可开关。见 `motion/err.log` 及原图。`edges.py` 另查 OpenGL 分隔线拖动中最小化、恢复后不续拖和 Debug Vulkan 专注往返。固定输入对照见 [A3 交接](#a3)。
- **B3 复核通过，关闭 CR-005。** `B3/replay.py` 复用与 B2 字节一致的 `quick.py`。Release OpenGL 96 DPI 正式程序及观测副本各 3 次，原 (26,710) 同点重入后立即按下，约 130 ms 后释放，均首击展开、再击收起。`fast-product/` 与 `fast-probe/` 的 9 对 PNG 一致。后者 `err.log` 第 100、208、317 帧均按进入、位置、按下（4、3、2）到达，宿主按钮与 ImGui 坐标一致，释放后缩略图需求为 2，再次收起归零。
- **显隐与顺序**　`B3/buttons/` 用 Vulkan 重放 Assets 及 Frame Statistics 显式收起、缩放及 F11 往返，均保持收起。第 138、403 帧同批 4、3、2、2，原点及改点重入各有一次按下与一次释放。Assets 在第 310 帧收到进入与位置，第 311 帧同时收到按下和释放，ImGui 分两帧消费，第 312 帧可见且需求为 2。未手动收起的统计页随空间恢复。保留 B2 分批和自动恢复对照。
- **视口与取消**　`B3/run_motion.py` 在 Vulkan 受光图跨 96、144、96 DPI，按下一球立即移到另一球。`lit/err.log` 第 499、573 帧同批 4、3、2、3，第 647、648 帧分批 4、3 和 2、3。票据 498、570、644 各应用一次，选中索引 3、4、3，与 (369,307)、(487,304)、(369,307) 按下点及原图一致。`B3/capture.py` 在 OpenGL 进入两次相对导航，分别释放和最小化失焦。`relative/err.log` 第 486 帧已回普通模式、退出导航并丢弃失效批次，后续底栏开关正常。对照 A3 Vulkan `motion/err.log` 第 503 帧一致。重入位置只在普通模式补发，已复核 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 的位置说明并补充按下点的用途。

## B1 的核对与证据

- **候选**　改注释前复核 `v2.0`、HEAD、空暂存区和 A1 原始字节。17 份未暂存、3 份未跟踪、Debug / Release 各自的正式与隔离 exe、Editor / Platform 库、每配置 381 个包及 4 份参考输入全部匹配。原 `handoff.json` 的 SHA-256 为 `96b77a3ba717181dc34bb15a993e599c09156ff02929f9c4049fb6ef7aa3d42f`。旧样本基准 `9418d7a` 至 HEAD 只差文档和 change。保留 `B1/before/`、`B1/source.json` 供 A 对照注释前后输入。
- **B 实跑**　Win32 x64，RTX 4080 Laptop GPU，OpenGL 驱动 621.01。使用 A1 Release 副本、隔离的 `LOCALAPPDATA` 和不同工作目录。OpenGL 无参首个可见观察为最大化 2560×1417，Vulkan 单独传默认高度为窗口化 1280×720。96 DPI 下实操参考场景、缩放、切页、F11、重置、浮动和重启。首次窗口未取得前台，关闭后移至第二屏核对前台再操作。证据见 `B1/interaction.py`、`more.py`、`compact.py`、`shrink.py` 与各目录的 `state.jsonl`、原图和 ini。
- **布局读写**　`B1/rounds.py`、`tree.py`、`float.py` 以 Release 隐藏窗口和 `--poll-limit=12` 检查保存结果。改选标签的旧版四页仍同组，仅缺视口时能回中央。将 Inspector 和 View Settings 组成屏外浮动组，位置从 (1920,840) 回到 (940,431)，再次启动仍同组。复查 A 的拒绝替换和未布局退出原件，均与旧拆分字节一致。冲突中央节点的断言由 VS 2022 临时 CPU 程序复现，未在产品 Debug 窗口触发。
- **画面与命中**　复核 A1 的双端 FrameOutput 原图，方向灯 96 → 48 lux 后 (364,301) 的 RGB 从 (27,49,56) 降至 (19,36,40)，(546,495) 保持 (247,191,136)。另查跨屏状态、选中目标图和最大化输出尺寸。核对延迟探针源码与原实现的差异及回执，OpenGL 票据 392 的旧映射被拒，485 的新映射命中同一索引 3。沿 [输入归属](../../../../Editor/Session/ActionRouter.cpp)、[显隐历史](../../../../Editor/Commands/EditHistory.cpp)、[像素裁剪](../../../../Editor/ImGui/UiRenderer.cpp)、[画面发布](../../../../Runtime/Frame.cpp)和[读回](../../../../Runtime/PickReadbacks.cpp)核查。复用 A 的隐藏后重置、撤销与重做图。
- **固定采样**　`B1/verify.py` 独立解析 A 的四份报告和输入隔离对照。每次预热 3、合格交换 6，实际显示和渲染均为 612×624，有效矩形 [0,82,612,459]。B 另按[随包短测](../../../../Runtime/Runtime.md#start)跑两端隐藏 656×440，预热 2、采样 1，`B1/smallGL` 与 `B1/smallVK` 的票据分别为 210 和 238，均为 363×344、[0,36,363,272]。七次均为 Forward、AA None、12 项绘制、12 个可见图元、3 盏灯、叠加已呈现，GL 间隔 1、Vulkan FIFO，均正常结算，个人配置与各自输入逐字节一致。
- **限制**　首显依据首次可见观察，未逐帧录屏。B 没有重跑 Debug 整机、150% 跨屏调灯、写锁或延迟注入，相关结论按已核身份的 A 证据范围使用。未覆盖 Vulkan 延迟注入、写入失败与场景另存并发、其它 GPU 或任意手改 ini。短测只判断功能。T02 视觉细化、D01 整体验收和性能比较不在本轮。

## B 的注释覆盖

**B3 完成复核。** 在前两轮完整通读基础上，复核 [EditorSession](../../../../Editor/Session/EditorSession.cpp) 全文与按下位置的消费者。保留 A3 在 `BeginFrame` 前对重入顺序和批末补偿局限的说明，补写第 1178 行拾取和手势如何共用按下点。其余 12 份第一方文件沿用 B2。核对 GLFW 的 Win32 局部适配、原许可、[依赖说明](../../../../ThirdParty/README.md)和[运行时通知](../../../../Runtime/RuntimeNotices.md)，保留上游声明。`B3/l0.py` 确认相对 A3 的产品差异仅一行独立注释，行号、代码、宏、指令、续行及行尾不变。无遗留注释缺口。

下表保留 B1 记录。B2 另核对并补充 `WorkspaceIni.hpp/.cpp` 的中央叶规则、`Workspace.hpp/.cpp` 与 `WorkspaceLayout.cpp` 的建树前提、补位继承、分隔线参考尺寸和收起状态，以及 `EditorSession.cpp` 中批末位置与按钮边沿的区别。相对 A2 这 6 份文件只改注释，其余 7 份产品文件字节不变。CR-005 整改后需再核对实际输入顺序的说明。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Runtime/Main.cpp，Platform/DeviceHost.hpp、GlfwWindow.cpp | 保留启动出现位、还原尺寸、双端共用窗口与回滚说明，补固定采样隔离边界 | 追到实际窗口度量与输入发布。首显例外未见新增缺口 |
| Editor/CMakeLists.txt，ImGui/GlfwPlatform.cpp、WorkspaceIni.hpp/.cpp | 补编译归属、原文借用、字段解析、旧版精确匹配、导入顺序和同文件发布 | 说明无定位记录的去向和保存缓冲寿命。CR-002、003 修正后再核对准入条件 |
| Panels/Workspace.hpp/.cpp、WorkspaceLayout.cpp | 补稳定窗口键、动作范围、跨帧请求、聚焦与普通树、补位及浮窗恢复 | 核对未选标签的需求门控及 Inspector 测量顺序。CR-001、003、004、005 修正后复查布局和状态说明 |
| Panels/DocumentPanel.cpp、ScenePanels.cpp，Session/EditorSession.cpp | 补窄窗路径草稿、曝光说明、保存前提和旧映射失效，保留事务与输入取消说明 | 核对文档与布局分离、视口 token、迟到选择及图像消费。布局修正后回归实际命中 |

## B 的验收

- **代码正确性 · 已签收**　2026-12-21，Agent-B 签收 [B3 所列 A3 版本与范围](#b3)。CR-001 至 CR-004 维持通过，CR-005 本轮关闭，五项均有修复与复验依据，无撤回、未决正式问题或待补证项。底区活动页建议单列。
- **注释可读性 · 已签收**　同一版本的第一方职责、调用条件、关键流程和失败状态说明已核对，输入顺序与实际消费者一致。按上述 L0 结果沿用 A3 可执行文件的运行证据。

### B2 复核记录

- **B2 · A2 退回整改**　CR-001 至 CR-004 复核通过。CR-005 有正式程序反例，无撤回项。
- **代码正确性**　未通过。移窗后同批重新进入和按下可能丢失首击，须由 A 修正并自检。
- **注释可读性**　本轮补写及 L0 差异核对完成，输入修正尚待复核。两项均未最终签收。

### B1 首审记录

- 版本与正式问题处置　B1 止于首审。A1 的 CR-001 至 CR-005 全部开放。请 A 保留 B 注释，逐项整改、自检并登记新候选和证据，交维护者安排复核。
- 代码正确性与证据　未通过。优先保证默认缩放下的真实画面和损坏配置的安全恢复。
- 注释可读性与未覆盖项　已通读本轮 13 份第一方源码及构建文件、相关文档与变更规格。11 份仅调整说明，2 份保留原文。`B1/l0.py` 核对非注释行、预处理指令、续行、标点和行尾。行为变化后的说明与最终签收留待复核。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
