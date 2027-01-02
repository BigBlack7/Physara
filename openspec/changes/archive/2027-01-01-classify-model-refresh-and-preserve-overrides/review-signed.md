# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2027-01-01 · [B5 已签收](#b5-signoff)。[CR-003](#cr-003) 本轮复核通过，八项正式问题全部关闭，无误报撤回。交维护者调度 A，先核对签收输入，再按[第 8 节](tasks.md#L83)收尾。 |
| 上轮 B4 交接 | 2027-01-01 · [B4 复核 A4](#b4) **退回整改**。请维护者调度 A 沿 [CR-003](#cr-003) 处理首次刷新前的默认加载，风险为 P1。[CR-006](#cr-006) 本轮通过，其余六项复验仍通过。无误报撤回，代码和注释均未签收。 |
| 上轮 B3 交接 | 2027-01-01 · [B3 复核 A3](#b3) **退回整改**。请维护者调度 A 沿 [CR-003](#cr-003)、[CR-006](#cr-006) 处理两项 P2。[CR-005](#cr-005) 本轮通过，其余五项复验仍通过。无误报撤回，代码和注释均未签收。 |
| 上轮 B2 交接 | 2027-01-01 · [B2 复核](#b2) **退回整改**。请维护者调度 A 继续 [CR-003](#cr-003)、[CR-005](#cr-005) 两项 P1 和 [CR-006](#cr-006) 一项 P2。其余五项复核通过，无误报撤回，代码和注释均未签收。 |
| 完整任务编号、change 与审查边界 | [I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) · [classify-model-refresh-and-preserve-overrides](proposal.md) · [设计](design.md) · [任务与自检](tasks.md#a-checks)。仅模型刷新、整组采用或重建、影响展示与来源恢复。未改 v1、保存点、渲染协议，未启动 T04。 |
| A / B 会话及候选版本 | Agent-A · A5，`v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0，未暂存 22，未跟踪 11。21 个产品及构建输入的 SHA-256 为 `5bb44836d98b0baf8f626eed8b411be448dc49f088b0d60fa5833589c4530781`。Agent-B · B5 签收 A5 加本轮注释的版本，最终摘要见[签收记录](#b5-signoff)。 |
| 原 A4 候选 | Agent-A · A4，`v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0，未暂存 22，未跟踪 11。21 个产品及构建输入的 SHA-256 为 `c6f743a8b38dfdb0752ea053b49a1ee8e7384c7802fcf632ea57eba404ad422c`。B4 已核对该候选，补注释后的摘要见[本轮记录](#b4)。 |
| 原 A3 候选 | Agent-A · A3，`v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0，未暂存 22，未跟踪 11。21 个产品及构建输入的 SHA-256 为 `28544671eeb07e8428e180399e0a6d335a6ed6e4101c8288cf7648ef3899f7c8`。B3 以此为复验输入，补注释后的摘要见[本轮记录](#b3)。 |
| 原 A2 候选 | Agent-A · A2，`v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0，未暂存 21，未跟踪 11。20 个产品及构建输入的 SHA-256 为 `3ded32bb18dc96f974ab516329311f87645bb338facd607ef94b948500e0e8de`。B2 对此候选复核，补注释后的摘要见[复核记录](#b2)。 |
| 原首审候选 | Agent-A · A1，实际模型及推理级别待确认。Agent-B · B1 审查 A1。`v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0，未暂存 19，未跟踪 11。A1 的 18 个产品及构建输入的 SHA-256 为 `509bc42443447dc8f34686811bd2adaf3dc59f8dcb2db57264e30524ca022670`。 |
| A 建议的复核档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。CR-003 已升为 P1。默认项判断会决定哪一组能进入重建，误放行可能导致实例和覆盖退役。建议从 Y 调回 X，组合复验普通发布、混合固定版、异组更新、重选、重建及历史。 |
| 原 A4 复核建议 | [Y · GPT-6.3 Astra · xhigh](../../../../Docs/Iteration/AgentModels.md#review-tier)。两项 P2 限于浏览器的默认选择与重建前明细。可分别复验显式重选、卸载换代、重试与无关组，以及候选节点、覆盖隔离和旧实体计数。已通过的换绑、历史写入和驻留协议未改，建议从 X 调整为 Y。 |
| 原 A3 复核建议 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。默认与显式登记、同源多组及旧文档的法线覆盖会影响实际退役对象和撤销能力。两项 P1 需跨加载、规划、历史与保存点复核，并与用户确认前看到的明细核对。 |
| 原 A2 复核建议 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。决定的原生按下、窗口交换、实际闭包、取景和磁盘复查跨帧交错。还需独立验证材质角色、覆盖和资源失败的边界。A 实际配置待确认。 |
| A 建议的首审档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。仍可解码的错绑可能悄悄改写实例。需跨原始来源、组事务、异步确认、驻留、历史和文件端点核对，特别留意重建闭包变化与迟到授权。 |
| B 实际审查配置 | Agent-B · B1 至 B5 同一独立 Codex 会话。实际档位、具体模型与推理级别待确认。A 的建议档位仅作调度参考。 |
| 检查入口、覆盖与限制 | [B5 复验与限制](#b5) · [A5 输入与复测](#a5) · [B4 证据与限制](#b4) · [A4 输入与复测](#a4) · [B3 证据与限制](#b3) · [A3 输入与复测](#a3) · [B2 复核与限制](#b2) · [A2 输入与复测](#a2) · [A1 四份增量、窗口实测与复现步骤](tasks.md#a-checks) · [B1 版本、覆盖与限制](#b1) · [B 的注释覆盖](#b-comments) · [验收状态](#b-status) |

### A1 输入与消费者

以 `git status --short --branch --untracked-files=all`、`git diff --cached`、`git diff` 和 `git ls-files --others --exclude-standard` 核对。未跟踪文件需直接读取。以下使用仓库相对路径。

| 模块 | 已跟踪未暂存 | 未跟踪 | 核对到的消费者 |
|---|---|---|---|
| Engine/Asset | `CMakeLists.txt`、`GltfImport.cpp`、`ModelAsset.hpp`、`SourceVerification.cpp` | `GltfRefresh.hpp`、`GltfRefresh.cpp` | AssetManager 的作业发布与旧代复用、Scene 事务、预览与渲染的模型读取、SceneDocumentAssets 和 SceneDocuments 的来源核验 |
| Engine/Scene | `Scene.cpp`、`Scene.hpp`、`SceneState.hpp`、`SceneTransactions.cpp` | 无 | AssetBrowser、SceneImport、EditHistory、稳定实体与相机引用、SceneSavepoint、Renderer 的结构提取和正式 View |
| Editor | `CMakeLists.txt`、`Panels/AssetPanel.cpp`、`Panels/AssetPanel.hpp`、`Panels/WorkspaceFeedback.cpp`、`Session/AssetBrowser.cpp`、`Session/AssetBrowser.hpp` | `Panels/ModelImpact.cpp` | DirectoryView 可见性、EditorSession 输入和文档冻结、缩略图、Runtime/Frame 的候选准备、Forward 的驻留回执、Runtime/Main 的释放 |
| 说明与流程 | `Runtime/Runtime.md`、`Docs/Architecture/Scene.md`、`Docs/Iteration.md`、`Docs/Iteration/Active/I02-ProjectAssets.md`、本问题单 | 本 change 的 `.openspec.yaml`、proposal、design、tasks 及 static-gltf-import、static-scene、editor-asset-browser、scene-document-persistence 四份增量，共 8 件 | [模型刷新](../../../../Runtime/Runtime.md#import)、[保存恢复](../../../../Runtime/Runtime.md#edit)、[模型来源](../../../../Docs/Architecture/Scene.md#asset-import) |

开始实施时已有迭代入口、计划的提案状态和 change 八件。无其它暂存、未暂存或未跟踪输入。A1 按相对路径排序，每项以路径、NUL、文件字节的 SHA-256 小写十六进制、LF 串接，再取 SHA-256。产品集合包括上表 Engine、Editor 各项及 Runtime 使用说明。其余文档与 change 另逐文件登记。

### A1 检查入口

全部临时材料相对 `build/I02-D02-T03/`。从仓库根执行 `python -X utf8 -B build/I02-D02-T03/manifest.py` 只读对照 `candidate.json`，含基准、工作区、未跟踪输入、源码、库、程序、夹具、日志与截图逐文件摘要。编辑问题单或补注释前先核对原候选。后续差异单独登记，保留 A1。

- **构建**　`config.log`、`releaseA1.log`，独立 VS 2022 x64 Release /MT。正式 `p/bin/Release/Physara.exe` SHA-256 为 `7839947aed7f9fbc98289414123583ef14242d22befac1e65fc76fed51a09c81`。正式目标只新增导入比较和影响明细编译单元。临时工程与脚本不参与交付。
- **领域与文件**　`compileA1.log`、`guard-build.log`、`A1-{import,group,browser,guard,references,decisions}.log` 与同名检查源码。六项分别通过 94、211、377、23、73、667 个断言。后两项复用 T02 夹具与检查逻辑，已在本候选重编实跑。差异和链接已检查，OpenSpec 单项及全量严格校验 58/58 通过。
- **实际窗口**　`GL-results.log`、`VK-results.log`、两目录的 `actions.json`、同名 PNG 与 JSON、`Project/Assets/Scenes/Refresh.scene.json`。两后端各三次启动、退出码均为 0。优先看 `colorFixed`、`moveImpact`、`replaceImpact`、`hidden`、`kept`、`failedSave`、`failedAs`、`swapUndo`、`coldSwap`、`recheckFailed`，结合 `*Draw.png` 和 `VK/*Ticket.png` 判断是否为匹配的正常画面。恢复脚本及输入见[自检记录](tasks.md#a-checks)。
- **限制**　仅本机、固定取景的简单带纹理 GLB 和定向外部依赖。受控 UV 缺失、部分快照、历史失配及 GPU 等待、拒绝、迟到回执与真实窗口证据分列。未注入原生设备故障，未覆盖任意重编号、全部外部文件竞态或性能矩阵。

<a id="a2"></a>
### A2 · 整改自检与复核交接

- **范围**　沿用 A1 全部输入，新增 [SceneMaterial.cpp](../../../../Engine/Scene/SceneMaterial.cpp) 和 [SceneMaterial.hpp](../../../../Engine/Scene/SceneMaterial.hpp) 两件已跟踪文件。相对 B1 的产品差异限于 Engine/Asset 的 `GltfRefresh.cpp`、`ModelAsset.hpp`，Engine/Scene 的 `SceneState.hpp`、`SceneTransactions.cpp` 与上述两件，Editor 的 `AssetBrowser.cpp/.hpp`、`AssetPanel.cpp/.hpp`、`ModelImpact.cpp` 及 `Runtime/Runtime.md`。另更新架构、迭代入口、计划、本单、design 行号与 tasks。CMake、v1、保存点、Renderer 和 RHI 沿用原输入。B1 的注释与证据保留，随实现变化同步说明。
- **核对**　以下路径相对 `build/I02-D02-T03/A2/`。仓库根执行 `python -X utf8 -B build/I02-D02-T03/A2/manifest.py` 只读核对 `candidate.json`、`delta.diff`、A1 和 B1 原件。本目录的 `B1/` 是整改前 30 件输入快照，B1 的行号按此副本阅读。原 `../B1/review-inputs.json`、`../candidate.json` 以及 68 与 348 项历史证据未动。A2 按 A1 的相同规则计算产品摘要，工作区另用 `git diff --cached`、`git diff`、`git ls-files --others --exclude-standard` 核对。
- **复现与构建**　原 B1 的四个探针在独立夹具上重现八项，见 `before/`。VS 2022 x64 Release /MT 独立构建，仓库根命令为 `cmake --build build/I02-D02-T03/A2/p --config Release --target Physara --parallel 12 -- /nr:false`。见 `config.log`、`release2.log`。正式 EXE SHA-256 为 `e89ad7239a89c1d9f2e31ead08af71b7d6d0084362e688f8c03a120110372009`。早期重复定义已清除，首批链接早于新 Editor 库，未用于交审。新库生成后重新编译并链接全部探针。长按测试的局部循环上限与断言计数器重名，终止该次测试，修正重跑。
- **领域回归**　`compile2.log`、`compile-clicks.log`、`run-{press,boundary,extra,normal,uv,impact,import,group,browser,guard,references,decisions}.log` 和 `retry-clicks.log` 对应 13 个程序，共 2,548 个断言通过。原观察型探针另核对实际输出。复测使用新副本，按 `compile.ps1` 链接本轮 Release 库。references 和 decisions 从 `regression/` 运行，其余从 A2 运行。新增输入见 `variants2.py`，原始变体同 A1 及 B1 的 `cases.py`。
- **窗口回归**　`window.py`、`uvwindow.py`、`texturewindow.py` 对应 NativeGL、NativeVK、Textures 三次专项实操。另用 `drive.py` 在独立项目和设置上跑 GL 与 VK。每个后端三次启动、三次正常退出。以 `python -X utf8 -B observe.py GL` 和 `python -X utf8 -B observe.py VK` 复算。见各目录的 `actions.json`、截图、同名场景文件与 `GL-results.log`、`VK-results.log`。四轮采用或重建、保存两侧的历史、文件保护、冷重开、窄布局与按住期间改源均通过。两端视口、星号区域及文件记录与 A1 合法操作结果一致。
- **限制**　仅本机 96 DPI、固定简单场景。迟到原生按下和桌面等待由 ImGui 探针控制时序。相机交错、单组和双组重试、数量变化在实际领域与历史接口上控制驻留回执。双击和纹理明细专项实窗使用 OpenGL，法线冲突专项实窗使用 Vulkan。没有注入驱动故障或穷举所有文件及设备时序。超限用真实切线工作预算触发。未做性能结论，未扩大任意重排的兼容范围。
- **文本和规格**　`links.py` 检查暂存、未暂存及 11 件未跟踪文本。13 件文档和工件共 413 个本地链接，其中 280 个锚点或行号可达。OpenSpec 单项及全量严格校验通过，1 个活动 change 与 57 份主规格共 58/58。仅新增 A 项 6.1，进度 16/20，未勾 B 复核或收尾项。
- **复核重点**　请 B 沿原编号检查决定显示前后的输入、改指后不同登记与活动组的关系、换绑与回放中的法线失败分类、重复角色与合法位置更新、相机回退和覆盖明细。以下 A 勾选均表示已修正和自检，八项仍待 B 复核。

<a id="a3"></a>
### A3 · 第二轮整改与复核交接

- **结论**　[CR-003](#cr-003)、[CR-005](#cr-005)、[CR-006](#cr-006) 均在 B2 版本复现，按原编号修正并自检，无误报申请。请 B 核对默认来源选择、旧覆盖能否撤销、影响页两端值和本轮涉及文件的注释。另五项保留 B2 结论，相关消费者已回归。A、B 实际模型和推理级别待确认。
- **输入**　沿用 A2 全部路径，另有已跟踪未暂存的 [GltfScene.cpp](../../../../Engine/Asset/GltfScene.cpp)。相对 B2 还改了 `ModelAsset.hpp`、`AssetBrowser.cpp`、`SceneTransactions.cpp`、未跟踪的 `ModelImpact.cpp` 和[使用说明](../../../../Runtime/Runtime.md)。其余差异限于[场景架构](../../../../Docs/Architecture/Scene.md)、[设计行号](design.md)和本单。未跟踪仍为三件源码与八件 change 工件。CMake、四份增量规格和验收范围未变。B 的原注释与证据已留存，随逻辑修订默认推断、两端校验、借用及分页说明。
- **核对**　仓库根执行 `python -X utf8 -B build/I02-D02-T03/A3/manifest.py`，写入 B 记录前只读核对 `candidate.json`、33 件输入、`delta.diff` 及原始回执。以下临时路径相对 `build/I02-D02-T03/A3/`。改前实跑 B2 的 `audit.py`，见 `b2.log`。B2 清单 SHA-256 为 `def715ed7f81c266983600066fa4f8f1f5f2502505160644b9d24da565f46bc1`，`B2/` 保存其 32 件输入和原行号。A1、B1、A2、B2 的 348、68、442、143 件历史证据均按原摘要复查。`before/` 保留四个 B2 探针的本次复现日志和六份面板文本。
- **构建与复测**　VS 2022 x64 Release、C++20、/MT。独立配置 `r/` 并构建 Physara，见 `clean-config.log`、`clean-release.log`、`release-final.log`。正式 EXE 的 SHA-256 为 `d4f095fe92c695134e905c57f9c4521139d1af753d21ee32b3034526c7f40792`。早期 `p/` 与 `run-*` 混入旧面板构建，未采信。最终按 `compile.ps1` 重编译并链接，见 `final-build2.log` 与 `verified-*.log`。复跑请使用独立副本，仓库根执行副本的 `compile.ps1 'selection,choice,endpoints,pages'`，程序在副本中运行。全量的 `references` 和 `decisions` 从 `regression/` 运行。
- **回归**　13 个原有程序、4 个 B2 观察程序及新增的 `selection/choice/endpoints/pages` 共 3,865 项断言通过。另按下列原编号比对观察输出。最初对越界默认项的测试预期有误，`invalid.cpp` 分别链接 A2 与 A3 库，默认和显式 0 均由解码器拒绝越界默认 7，返回 InvalidModel，未发布。见 `recheck-prior-invalid.log` 与 `verified-invalid.log`。保留原导入行为。
- **实窗**　`target.py` 的五组专项见 `focused.log`。每组使用独立项目和设置，核对视口、修改星号、场景字节与面板明细。其后仅调整面板续行缩进再构建，两个 EXE 仅 COFF 和调试目录时间戳不同。最后澄清一行导入注释，L0 核对无宏、续行或代码变化，见 `format/` 和 `layout.py`、`layout.log`。正式 EXE 另用 `drive.py` 完成 `FullGL`、`FullVK` 各三次启动和正常退出。可从本目录运行 `python -X utf8 -B observe.py FullGL`，Vulkan 换成 `FullVK`。两份 `Full*-results.log` 的视口、星号、v1 文件及指纹与 A2 正例一致，覆盖四次采用或重建、保存两侧往返、拒写保护和冷重开。清单按各组 `actions.json` 校验 168 张截图的原始像素与所用程序。
- **限制与状态**　本机 96 DPI，五组专项为 1280 × 720。默认项、旧端失败及新增槽专项用 OpenGL，UV 与采样器专项用 Vulkan。跨页和部分时序用 ImGui 与实际领域接口控制，驻留回执按用例提供。未穷举设备、文件竞态及大模型，未测性能。文本差异、未跟踪输入和文档链接见 `links.log`。OpenSpec 单项及全量严格校验通过，1 个活动 change 和 57 份主规格。A 项 6.1 已勾，进度 16/20。7.1 与 8.1 至 8.3 待办，未签收。

<a id="a4"></a>
### A4 · 第三轮整改与复核交接

- **结论**　[CR-003](#cr-003) 和 [CR-006](#cr-006) 均复现，按原编号修正并自检，无误报申请。请 B 复核重选生效与失效、无关组保护、旧成员和新增节点的界面边界，以及四件 C++ 文件中的注释。其余六项保留 B3 结论。A、B 的实际模型和推理级别待确认。
- **候选**　分支、HEAD 及文件清单沿用 A3，暂存为空。相对 B3，已跟踪未暂存的产品差异为 [AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp)、[AssetBrowser.hpp](../../../../Editor/Session/AssetBrowser.hpp)、[AssetPanel.hpp](../../../../Editor/Panels/AssetPanel.hpp) 和[运行指南](../../../../Runtime/Runtime.md)。未跟踪的 [ModelImpact.cpp](../../../../Editor/Panels/ModelImpact.cpp) 随面板一起核对。另改[架构](../../../../Docs/Architecture/Scene.md)、本单和未跟踪的 [design](design.md)。其余输入未变，包括 CMake、引擎、四份增量规格及 tasks。B 的注释保留，按重选和明细逻辑更新相关说明。未改变 v1、历史协议、渲染接口或验收边界。
- **入口**　仓库根在 B 写入前运行 `python -X utf8 -B build/I02-D02-T03/A4/manifest.py`，只读核对 `candidate.json`、工作树 33 件输入、`delta.diff` 和证据。以下临时路径相对 `build/I02-D02-T03/A4/`。写入前实跑 B3 的 `audit.py`，见 `b3.log`。B3 清单 SHA-256 为 `37342a4d99b92c1e85c32368d7f77c14baef2582690d4df8c8b000c185435c37`。`B3/` 保留对应 33 件输入与行号。A1 至 B3 历轮原件均按摘要复查。独立副本重跑 B3 的两个观察程序，见 `before/`，12 份界面文本与 B3 相同。
- **构建与回归**　VS 2022 x64、C++20、Release、/MT。首次隔离构建停在 MSBuild 检查，已停止，`r/` 不作证据。按 A3 配置独立构建 `p/` 的 Physara，见 `config.log` 和 `release-mt.log`。正式 EXE SHA-256 为 `3f4983af5bf2c3a626a17cd212d1c91b9ccac78cc369fc3fc6efdd8d6cdde013`。26 个程序共 5,003 项断言通过，观察程序另按各 CR 对照实际结果。含原 21 个程序、B3 的 `rounds/nodes` 和新增的 `chooser/pinned/added`。另查 `verified-invalid.log` 的越界默认项拒绝行为。按独立副本从仓库根执行其 `compile.ps1 'chooser,pinned,added,rounds,nodes'`，在副本内运行。回执用 `verified-*.log`，以下三项以 `checked-{added,references,decisions}.log` 为准。首次新增节点检查的行号与断言计数器同名，改名后重编。两项历史回归首次缺少夹具，运行 `regression/fixtures.py` 核对与 A3 相同的输入后从 `regression/` 重跑。
- **实窗与限制**　`focused.py` 分别执行 Vulkan `RetryVK choice` 和 OpenGL `AddGL nodes`，共 37 张截图。两项使用独立项目与设置，1280 × 720、96 DPI。另用 `drive.py` 和 `observe.py` 实跑 `FullGL`、`FullVK`，各三次启动及正常退出。`FullGL-results.log` 和 `FullVK-results.log` 显示视口、星号、保存两侧历史、拒写、冷重开及 v1 文件均与 A3 正例一致。四组实窗共核对 161 张截图及相应操作。未在每个后端互换专项。多组、复查失败及跨页使用实际领域接口或 ImGui 控制操作和驻留回执。未穷举设备、文件竞态、DPI 或超大模型，未测性能。
- **文本与状态**　暂存及未暂存差异、11 件未跟踪文本、文档链接见 `links.log`。OpenSpec 单项及全量严格校验通过，1 个活动 change 和 57 份主规格。A 的 6.1 已勾，仍为 16/20。7.1 及 8.1 至 8.3 未勾，代码和注释留待 B 签收。

<a id="a5"></a>
### A5 · 第四轮整改与复核交接

- **范围**　仅 [CR-003](#cr-003) 开放，已复现并按原编号整改，无误报申请。请 B 复核首次刷新前普通加载的影响、混合固定版的重选要求、恢复原文件及失败后的保护，核对同文件证据和登记寿命的说明。A、B 实际模型和推理级别待确认。
- **差异**　相对 B4，产品只改 [AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp) 及[运行指南](../../../../Runtime/Runtime.md)。其余差异为[场景架构](../../../../Docs/Architecture/Scene.md)、本单和未跟踪的 [design](design.md)。沿用 A4 的文件清单，暂存为空，11 件未跟踪输入仍含 3 件源码和 8 件 change 工件。B4 的头文件与面板注释原样保留，浏览器实现的说明随核对顺序更新。复查 [Load 和 Refresh](../../../../Editor/Panels/AssetPanel.cpp#L487)、[共享发布](../../../../Engine/Asset/AssetManager.cpp#L1110)、[固定模型](../../../../Engine/Scene/Scene.cpp#L347)、[组规划](../../../../Engine/Scene/Scene.cpp#L609)、[会话推进](../../../../Editor/Session/EditorSession.cpp#L943)与[历史提交](../../../../Editor/Commands/EditHistory.cpp#L475)。导入、保存点、渲染与构建协议及验收范围未改。
- **核对**　仓库根在 B 写入前执行 `python -X utf8 -B build/I02-D02-T03/A5/manifest.py`，只读核对 `candidate.json`、33 件输入、`delta.diff` 和证据。以下路径相对 `build/I02-D02-T03/A5/`。写入前实跑 B4 的 `audit.py`，见 `b4.log`。B4 清单 SHA-256 为 `09b32f5436309b4ffa32f24c6e382e45dbe78ce3cfd9487a8c0c595da8d8d389`。`B4/` 保留其 33 件输入与原行号，历轮清单与回执均按原摘要核对。复测请用独立副本。
- **构建**　VS 2022 x64、C++20、Release、/MT，独立目录 `p/`，见 `config.log` 和 `deps.log`。首次构建在 ViewportNavigation 编译期间遇到 MSVC C1001，位置为 GLM 的 `type_vec2.hpp`，见 `release.log`。未改源码及编译选项，`cmake --build build/I02-D02-T03/A5/p --config Release --target Physara --parallel 1 -- /nr:false` 通过，见 `release-retry.log`。正式 EXE SHA-256 为 `3e8315fbaf9119aae18a2e674abcda4bacacbc997fe7d0f4e6eaf9dbcc467b08`。
- **回归**　仓库根调用副本中的 `compile.ps1 'preload,replacement,evidence'`，程序在副本内执行。实际重编 A4 的 26 个程序、B4 的三个观察程序及新增的 `evidence`，共 6,118 项断言通过。观察程序另对照真实阶段、文本和文件。原探针因错误采用分支不再触发，计数随之减少。见 `compile.log`、`link.log` 和 `verified-*.log`。新增检查以 `evidence-rebuild.log`、`checked-evidence.log` 为准，首轮 `verified-evidence.log` 在取消后改写夹具时碰到共享读取，已改为等发布完成后再还原。另查越界默认项仍拒绝发布。`references/decisions` 在 `regression/` 下用 `fixtures.py` 重建并核对 A4 输入后执行。
- **窗口与限制**　独立项目及设置，本机 1280 × 720、96 DPI。用 `recover.py RestoreVK choice` 与 `repeat.py RetryGL choice` 实跑两组专项，见下方 CR。另用 `drive.py vulkan FullVK replay` 和 `observe.py FullVK` 核对连续刷新、重建、保存两侧往返、拒写及冷重开。三组共核对 97 张截图。Vulkan 完整回归三次正常退出，`FullVK-results.log` 中视口、星号和 v1 文件与 A4 正例一致。本轮未在 OpenGL 重跑完整长流程。混合来源、删除及迟到确认等用实际领域接口和 ImGui 控制时序与驻留回执。未穷举设备、文件竞态或大模型，未测性能。
- **状态**　文本与本地链接见 `links.log`。OpenSpec 单项及全量严格校验通过，1 个活动 change 和 57 份主规格。A 项 6.1 已勾，仍为 16/20。7.1 和 8.1 至 8.3 未勾，未签收。

<a id="b5"></a>
### B5 · 独立复核 A5

- **版本**　核对 [I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03)、前置 T02、架构、设计、四份增量及直接消费者。写入前实跑 A5 `manifest.py`。`candidate.json` 的 SHA-256 为 `d5f981457d405434b729b215e980b4d12bdee9689b1e2548ceddce82454341e0`。分支、HEAD、暂存 0、未暂存 22、未跟踪 11、33 件输入及 504 项证据相符。A1 至 B4 原件按历轮摘要核对。相对 B4 只变更浏览器实现、运行指南、场景架构、设计及本单。
- **配置与实跑**　以下路径相对 `build/I02-D02-T03/B5/`。使用 A5 串行重试构建成功的 VS 2022 x64、C++20、Release、/MT 程序与库。复核了首次 C1001 和成功重试的原日志。正式 EXE SHA-256 为 `3e8315fbaf9119aae18a2e674abcda4bacacbc997fe7d0f4e6eaf9dbcc467b08`。独立项目重跑 30 个程序，6,118 项检查通过，含重建夹具后从 `regression/` 执行的 `references/decisions`。另跑越界默认项和 B5 新编的 `isolation.cpp`，后者 217 项通过。见 `prepare.log`、`check-*.log`、`isolation.log`。原观察程序另按实际状态、界面、历史和文件判定。
- **取证区分**　干净副本生成的 82 份面板文本均与 A5 对应文件逐字节一致。首次比对预期多了三件，已单独核实 A5 根目录的 `order2mixedready.txt`、`order2singleready.txt`、`withPrepared.txt` 与其 `before/` 及 B4 失败现场完全一致。A5 拒绝了这些分支，复跑不再生成三件。仅作为修正前证据保留，见 `compare.py`、`compare.log`。
- **窗口与复用**　交换 A5 专项后端，正式 OpenGL `RestoreGL` 和 Vulkan `RetryVK` 各在独立项目和设置下退出 0。检查 `actions.json`、33 张截图、视口、星号及 v1 文件。按 A5 的 `FullVK` 原件复算 `FullVK-observe.log`，三次启动和退出、排版、基色、位置、重建、保存两侧历史、失配拒写及冷重开均一致。排版不改视口，换色后左绿右红，移动后每侧着色像素从 13,556 降至 7,893。
- **其余七项**　`check-{press,clicks,boundary,extra,uv,endpoints,added,members,pages,group,browser}.log` 等证实 CR-001 排队双击只准备，CR-002 歧义换色双向拒绝，CR-008 两种位置更新可采用及重放。CR-004 仅回退对象变化的三种交错要求重新确认。CR-005 两端法线失败与预算超限分开，合法端点可往返。CR-006 新节点、同号外部后代、跨页和覆盖明细保持隔离。CR-007 保留后删根更新到 1 根、0 覆盖，采用后计数和历史同步。
- **限制**　实际窗口 1280 × 720、96 DPI。B5 实操两项专项，完整长流程用 A5 Vulkan 原始回执复算，未在 A5 上重跑 OpenGL 完整长流程。混合固定版、确认交错、迟到回执及登记换代在真实编辑接口上控制时序与驻留回执。未穷举设备、文件竞态、DPI 或模型规模，未评估性能。GPU、驱动版本及实际模型档位与推理级别待确认。

<a id="b4"></a>
### B4 · 独立复核 A4

- **版本**　核对[当前 T](../../../../Docs/Iteration.md#current-stage)、T02 前置、计划、架构、设计及四份增量。写入前实跑 A4 `manifest.py`，`candidate.json` 的 SHA-256 为 `ec6dfec09c57a8dfb2fc04430a660a35f7ab809a71e2245e793c535d80307f03`。HEAD、暂存 0、未暂存 22、未跟踪 11、33 件输入及 576 项证据均相符。相对 B3 的八件差异为四份编辑器 C++ 文件、随包说明、场景架构、设计和本单。A1 至 B3 原件复查通过。
- **实跑**　以下路径相对 `build/I02-D02-T03/B4/`。在独立测试副本上使用 A4 的 VS 2022 x64 Release、C++20、/MT 库和 `p/bin/Release/Physara.exe`，程序 SHA-256 为 `3f4983af5bf2c3a626a17cd212d1c91b9ccac78cc369fc3fc6efdd8d6cdde013`。重跑 24 个程序，4,263 项检查通过，另查越界默认项拒绝。49 份面板文本与 A4 一致。`references/decisions` 复用 A4 回执。`prepare.log` 和 `check-*.log` 对应本轮重放。新增 `preload`、`replacement` 和 `members` 三个程序，按实际结果判断，退出成功只表明取证完成。
- **窗口与限制**　独立设置及项目，1280 × 720、96 DPI。用 `native.py` 交换 A4 专项后端，OpenGL `RetryGL` 与 Vulkan `NodesVK` 各核对冲突、确认及历史。另用 `restore.py` 跑 OpenGL `RestoreGL`。三次正常退出，核对动作、50 张截图原始像素、视口、星号及场景文件。首次 Vulkan 操作因失去前台中止，未计入结论。`FullGL-observe.log` 和 `FullVK-observe.log` 为用 A4 原件复算的三次启动、三次退出、v1、图像及星号结果，均与原回执一致。双组交错、重建退役及跨页另用真实领域接口与 ImGui 控制操作和驻留回执。未穷举设备、DPI、文件竞态和超大场景，未测性能。实际 GPU 与驱动版本待确认。
- **回归**　`check-{press,clicks,boundary,extra,uv,endpoints,group,browser}.log` 中 CR-001 单击及同批双击都只准备，迟到按下未确认。CR-002 两类互换双向拒绝，CR-008 两种位置变更均可采用和往返。CR-004 五种交错仅回退对象变化时撤销旧确认。CR-005 两端法线退化与预算失败分类正确，有效覆盖及无覆盖正例可重放，保存前后星号正确。CR-007 保留后删根变为 1 根、0 覆盖，采用后计数随当前组变化。文件保护和外部依赖变化未见回归。
- **留存**　`A4/` 保存写入前 33 件原文。B4 补注释后 21 件产品及构建输入 SHA-256 为 `a9d34d1e8ddabfb8a53d1ad4e05547905e4084ab230d685936fc2549c4ccae15`。仓库根运行 `python -X utf8 -B build/I02-D02-T03/B4/audit.py` 只读核对 `review-inputs.json`、注释差异与原始回执。此为退回现场，复跑请另用副本。新增夹具由 `replacement.py` 从 `one.glb` 生成，编译入口为本轮 `compile.ps1`，从仓库根调用，程序在副本目录中运行。

<a id="b3"></a>
### B3 · 独立复核 A3

- **版本**　核对[当前 T](../../../../Docs/Iteration.md#current-stage)、前置、计划、架构、四份增量和工作树。写入前实跑 A3 `manifest.py`，`candidate.json` 的 SHA-256 为 `ed8be7725eaeb5b3f3c481dec928b922858ab6515ce46cc258df5d0a5079ea35`。HEAD、暂存、未暂存、未跟踪、33 件输入和 544 件证据匹配。相对 B2 为五件 C++ 源及头、随包说明、架构、设计与本单共九件。复验 A1 至 B2 原件。`layout.py` 复算 A3 专项 EXE 与最终 EXE 仅两处时间戳不同。
- **复验**　以下临时路径相对 `build/I02-D02-T03/B3/`。使用 A3 的 VS 2022 x64 Release、C++20、/MT 库及 `r/bin/Release/Physara.exe`，正式程序 SHA-256 为 `d4f095fe92c695134e905c57f9c4521139d1af753d21ee32b3034526c7f40792`。隔离副本实跑 19 个已有程序共 3,125 项检查，含 B2 四个原探针，另跑越界默认项。见 `prepare.log`、`check-*.log`。`references/decisions` 复用 A3。按 A3 原始截图、v1 和动作复算 `FullGL-observe.log`、`FullVK-observe.log`，结果与 A3 两端各三次启动一致。
- **回归**　CR-001 单击与同批双击均只发一次准备，迟到按下被拒，新按下及长按可用。CR-002 两种键序的歧义互换双向拒绝，CR-008 两种位置更新可采用和往返。CR-004 五种取景交错中仅回退对象变化的三种要求重新确认。CR-007 保留后删除第二根显示 1 根、0 覆盖，采用后的增删及撤销重做也与当前组一致。另查外部依赖改变、过期确认、文件保护和文档切换。见 `check-{press,clicks,boundary,extra,group,browser,guard}.log`。
- **独立反查**　`cases.py` 在交接夹具副本上生成附加输入。仓库根用本轮 `compile.ps1 'rounds,nodes'` 链接 A3 库，工作目录为测试副本。`rounds.cpp` 检查显式重选后回到默认选项、清除失效覆盖及旧确认。`nodes.cpp` 在冲突和准备后逐个激活所有成员的 `View`，核对源表、实际替换计划及界面文本。两程序记录观察结果，是否符合规格按下文判定。
- **实窗和限制**　正式编辑器在独立设置和项目中实跑 Vulkan `RetryVK`、`ReverseVK` 和 OpenGL `AddGL`，均为 1280 × 720、96 DPI、退出 0。核对三份 `actions.json`、38 张截图的像素、星号和场景文件。首次输入未选中 1、打开对话框未完成及定位失败的尝试不计入结论。重试用数字键和实际对话框位置。`choicerun.py`、`native.py` 留存步骤。领域探针控制驻留回执与交错时机。未穷举设备、文件竞争、模型规模及 DPI，未作性能结论。实际 GPU 与驱动版本待确认。
- **留存**　`A3/` 保存写入前 33 件输入，A3 的源码行号按该副本。B3 补注释后 21 件产品及构建输入 SHA-256 为 `6c630403c2279c16905413c839dad7d6d64720edb25d0ffd4235576beafc0b7e`。仓库根执行 `python -X utf8 -B build/I02-D02-T03/B3/audit.py` 只读核对 `review-inputs.json`、输入和回执。请在下轮写入前核对，复跑请另取副本。此为退回现场。

<a id="b2"></a>
### B2 · 独立复核 A2

- **候选与现场**　核对[当前 T](../../../../Docs/Iteration.md#current-stage)、前置、计划、架构、四份增量和直接消费者。写入前实跑 A2 的 `manifest.py`，候选清单 SHA-256 为 `991185a57c0e96eab5d111b953e2b860ca23112181f72c3c3050f96b701c423a`。分支、HEAD、暂存、未暂存、未跟踪、32 件输入和 442 项证据均吻合。相对 B1 的 18 件变化含 12 件产品输入和 6 件文档。A1、B1 各 30 件输入和 348、68 项历史证据均复核原件。B1 行号按 `A2/B1/`，A2 行号按 `B2/A2/`，均相对 `build/I02-D02-T03/`。
- **独立重放**　以下 B2 路径相对 `build/I02-D02-T03/B2/`。沿用 A2 的 VS 2022 x64 Release、C++20、/MT 库和上述正式 EXE。隔离副本重跑 `check-{press,clicks,boundary,extra,normal,uv,impact,import,group,browser,guard}.log`，11 个程序共 1,808 项检查通过。另编译实跑 `defaults/catalog/replay/slots`，沿下列编号核对实际端点、历史、文本与文件。观察程序的退出码只代表完成取证。`references/decisions` 复用 A2 原回执。
- **正式窗口**　B2 用独立项目和设置跑 `window.py InputVK`、`uvwindow.py NormalGL`、`reversewindow.py ReverseGL`。1280 × 720、96 DPI，三次退出 0。逐一核对 `actions.json`、21 张原图、场景字节、普通视口和星号区域。另按 A2 原始文件和截图复算 `GL-observe.log`、`VK-observe.log`，两端各三次启动的 v1、画面、撤销重做和保存结果均与 A2 一致。
- **范围与限制**　实窗交互限排队点击和法线覆盖双向更新。默认 scene、相机交错、数量、UV 与采样器差异等用实际领域接口或 ImGui 控制时序和驻留回执。未穷举设备、文件竞争、DPI 或超大模型，未测性能。GPU 及驱动版本待确认。原正例证据继续有效，三项反例见下。
- **留存**　`A2/` 保存本次写入前的 32 件输入。补注释后 20 件产品及构建输入的 SHA-256 为 `429defda32638b32f48606290a7b7e5075ab1752a80628361654d9114a2668b8`。仓库根运行 `python -X utf8 -B build/I02-D02-T03/B2/audit.py` 核对 `review-inputs.json`、注释差异、清单与复验回执。此为退回现场，未签收。复跑请另用副本，仓库根沿用 `compile.ps1`，程序在副本目录执行，`slots.py` 生成补充 GLB。

<a id="b1"></a>
### B1 · 独立首审

- **首审结论**　A1 退回整改。CR-001 至 CR-003 为 P1，CR-004 至 CR-008 为 P2。优先阻止旧点击批准重建、歧义材质错配和默认 scene 改投。八项均未关闭。保留 A1 证据和 B1 注释，由维护者调度 A。
- **版本**　已核对 [D01 验收](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)、[T02 归档](../2027-01-01-track-scene-savepoints-by-content/tasks.md#archive-result)、[试用 24](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks) 与四份增量。写入前按交接实跑 `manifest.py`，分支、HEAD、暂存与工作树、11 件未跟踪输入、30 件文件和 348 项证据相符。`candidate.json` 的 SHA-256 为 `eee27981767e23c7d23160bef059e0a84a145cd48c892ae660b23d3f1cd713bb`。B1 同口径 18 件摘要为 `c96a000cf2cb3f9ce64e1c03c0e6f69899b8050f0adb1a0cab5904a259ccef98`，只改其中 17 件的注释。下列源码行号按 B1。
- **实跑**　沿用 A1 的 VS 2022 x64 Release、C++20、/MT 库与正式 EXE。隔离副本重跑 `import/group/guard/browser`，94/211/23/377 项通过。另编译并实跑 `boundary/press/impact/normal`，分别用真实导入与历史、ImGui 队列及目录判定、实际面板文本与槽记录、正式切线生成器核对。探针退出成功只说明完成取证，以下反例仍成立。另用同一 EXE 各启动一次 OpenGL 与 Vulkan，1280 × 720、96 DPI、独立项目和设置，均退出 0，场景文件保持原字节。
- **复用**　复查 [作业发布](../../../../Engine/Asset/AssetManager.cpp#L750)、[卡片](../../../../Editor/ImGui/AssetThumbnails.cpp#L96)、[实例化](../../../../Editor/Session/SceneImport.cpp#L104)、[会话推进](../../../../Editor/Session/EditorSession.cpp#L943)、[历史重放](../../../../Editor/Commands/EditHistory.cpp#L329)、[保存点](../../../../Editor/Session/SceneSavepoint.cpp#L47)、[写出](../../../../Editor/Session/SceneDocuments.cpp#L160)、[重开](../../../../Editor/Session/SceneDocumentAssets.cpp#L127)和[提取](../../../../Engine/Renderer/Prepare/SceneFrame.cpp#L151)。追到[候选准备](../../../../Engine/Renderer/Paths/Forward.cpp#L1022)、[完整提交](../../../../Runtime/Frame.cpp#L1209)与[释放](../../../../Runtime/Main.cpp#L542)。按 A1 操作、场景和截图原件复算两端 `observe.py`，结果与各自日志一致。排版画面相同，换色后左绿右红，移动后每侧着色像素从 13,556 降至 7,893。另核对重建、撤销重做、星号、失配拒写和冷重开。A1 的 `references/decisions` 仅复用。
- **证据与限制**　以下临时路径相对 `build/I02-D02-T03/B1/`。从仓库根执行 `python -X utf8 -B build/I02-D02-T03/B1/audit.py` 可核对此轮输入与回执。`A1/` 保留补注释前的 30 件原文，`review-inputs.json` 仅为首审摘要。新增 GLB 位于 `variants/`，由 `cases.py` 生成，编译入口为 `compile.ps1`。独立复测请换用副本及新输出目录，保留原件。领域探针控制驻留回执和交错时点，窗口实测限 CR-001 与 CR-005，未在另一后端重复这两个反例。未注入原生设备故障、穷举文件竞态或测性能。实际 GPU 与驱动版本待确认。

<a id="问题与整改"></a>
## 审查发现与整改

<a id="cr-001"></a>
### CR-001 [P1] 准备按钮上的排队点击能直接批准重建

- **位置与依据**　见 [AssetPanel](../../../../Editor/Panels/AssetPanel.cpp#L615)、[DirectoryView](../../../../Editor/Panels/DirectoryView.cpp#L267) 和 [Handle](../../../../Editor/Session/AssetBrowser.cpp#L637)。[重建规格](specs/static-scene/spec.md#L52)要求先准备再独立确认。[输入规格](../../../specs/editor-session-input/spec.md#L329)禁止旧按下转交替补控件。
- **触发与影响**　打开双实例场景，改成可解码且所选场景未引用网格的 `empty.glb`，刷新后在 `Prepare reinstantiation` 同一位置一次入队两对按下和松开。ImGui 分四帧消费，第二帧才发出准备，剩余两条事件随后激活新候选号的确认按钮。同位置换 ID 无法拦截还未分派的按下。单击对照只准备。见 `press.cpp`、`press.log`。在正式 OpenGL 窗口中，向测试进程客户区 (634,608) 连投两对主键消息，未另点确认便显示 `Rebuilt in scene`，两网格消失、星号出现。一次 Undo 恢复，场景文件保持原字节。见 `window.py` 和 `NativeGL/{actions.json,prepare.png,after.png,afterUndo.png}`。
- **修正与复验**　新决定须在可核查后取得新的有效按下。覆盖更换候选、准备转确认、等待转就绪、先前排队与迟到派发，可参照 [ActivationBoundary](../../../../Editor/Panels/PanelUi.cpp#L42)。复跑单击、同批双击、跨帧长按及看到新按钮后再次确认，旧输入不得换绑或动历史，新确认只提交一笔。普通采用也要回归。
- [x] A 已整改并自检
- A 修正与证据　[AssetPanel](../../../../Editor/Panels/AssetPanel.cpp#L299) 按候选、动作及会退役的相机区分输入，准备和保留核对交换前缀，确认另等可用按钮的绘制与桌面回执。原按下不能跨候选、等待或被裁掉的确认控件。见 `run-press.log`、`retry-clicks.log`，单击与同批双击都只准备，另查迟到原生消息、等候转就绪、有效长按、换代和新按下。正式 OpenGL 的 `NativeGL/{prepare,after,ready,explicit,afterUndo}.png` 显示两次连投后原画面和星号未变，另点确认才重建，一次撤销恢复，文件未改。
- [x] B 已复核通过
- B2 复核通过　`check-press.log` 单击和同批双击均为 `prepare=1 confirm=0`。`check-clicks.log` 覆盖换代、迟到消息、等待转就绪、有效长按与重新按下。沿用 A2 OpenGL 证据，另在 Vulkan 正式窗口向原坐标连投两对消息，画面和星号不动。新按下才重建，一次撤销恢复，文件未变。见 `InputVK/{after,explicit,afterUndo}.png`。已补按钮身份与显示回执说明。

<a id="cr-002"></a>
### CR-002 [P1] 材质成员的书写顺序能绕过基色互换检查

- **位置与依据**　见 [Mapping](../../../../Engine/Asset/GltfRefresh.cpp#L215)、[CompareModelSources](../../../../Engine/Asset/GltfRefresh.cpp#L328) 和 [根校验](../../../../Engine/Scene/SceneTransactions.cpp#L390)。按[关联设计](design.md#mapping)，只能靠可变值区分的来源需要排除互换。
- **触发与影响**　两个 Primitive 各引用一份同名、同用途、仅基色不同的材质，槽 0 有显式覆盖。`pair → exchanged` 交换两种基色时正确拒绝。让第二个对象始终使用另一种 JSON 键顺序，再做语义完全相同的交换，`orderPair → orderExchange` 却产生普通计划并成功提交。屏蔽颜色后直接比较文本，字段顺序被当成区分材质的依据。覆盖仍留在原槽，无法证明该槽还对应原材质。见 `cases.py`、`boundary.cpp` 的 `roles` 与 `boundary.log`。
- **修正与复验**　按实际来源关系判断能否唯一配对。仅对象键序不同不能授予新资格。双向比较两组等价输入都应停止普通采用，检查两实例的覆盖、版本、历史不动，另测有稳定区分依据的合法换色。
- [x] A 已整改并自检
- A 修正与证据　[MaterialRole](../../../../Engine/Asset/GltfRefresh.cpp#L134) 用同一记录内已解码的纹理用途及非基色参数识别重合角色。仅有键序、名称或基色差别时保留完整基色参与比对，跨版本仍按有序描述核对。`run-boundary.log`、`run-extra.log` 对两种键序的互换均双向拒绝。两根、原句柄、覆盖、版本与历史不变。另以不同双面属性区分的角色换色，及第三个唯一角色在两份重合材质旁换色，均可采用、撤销、重做。
- [x] B 已复核通过
- B2 复核通过　`check-boundary.log` 和 `check-extra.log` 中，`pair ↔ exchanged` 与 `orderPair ↔ orderExchange` 均拒绝普通采用，两根的句柄、覆盖、版本和历史不动。`unique → uniqueColor` 及 `three → threeColor` 的可辨角色换色均能采用并往返。已注明比较键只借用同次解码的材质字段。

<a id="cr-003"></a>
### CR-003 [P1] 默认 scene 改指后的重选与恢复

- **位置与依据**　见[默认目标推断](../../../../Editor/Session/AssetBrowser.cpp#L723)和[发布后的拒绝](../../../../Editor/Session/AssetBrowser.cpp#L891)。[源 scene 选择规格](specs/static-gltf-import/spec.md#L41)及[设计](design.md#mapping)要求重新核对选择。
- **触发与影响**　默认 0 和显式 1 各实例化一组。只把默认值改为 1。第一次刷新要求重选，却已将 scene 1 发布到默认登记。保持原选择直接再点 `Refresh source`，推断值取自这份新记录，进入 scene 1 的冲突与重建。继续明确准备及确认后，原默认组存活，另一组旧根退役。见 `zero.glb`、`one.glb`、`boundary.cpp` 的 `defaults` 及 `boundary.log` 的 `RETRY`。此处仍需要重建确认，缺失的是重新指定源 scene。
- **修正与复验**　区分最近 CPU 发布和用户已核对的源 scene。重复刷新或普通加载不能代替改指后的重选。复跑双组与单组，确认重新明确选择前均不为替代组生成可处置计划，重新选择后仅处理对应组，旧列表摘要失配仍须拒绝。
- [x] A 已整改并自检
- A 修正与证据　[默认目标](../../../../Editor/Session/AssetBrowser.cpp#L773) 从活动固定组及原默认登记的完整身份推断。多组且无法确定原目标时要求明确选择。最新 CPU 发布和 Load 不能改投。`run-extra.log` 单组、双组重复刷新，穿插 Load 和旧列表摘要，均无替代处置资格。明确选 1 后仅处理组 1，单组对照没有适用的实例。另见 `run-boundary.log` 的 RETRY。
- [x] B 已复核通过
- **B2 退回 A · P1**　原有默认 0 活动组的单组、双组、Load 后重试和过期列表已通过，见 `check-{boundary,extra}.log`。遗漏的是默认已加载、仅显式组活动。[目标推断](../../../../Editor/Session/AssetBrowser.cpp#L774)在唯一同路径组来自显式登记时也沿用其 scene，[加载后复查](../../../../Editor/Session/AssetBrowser.cpp#L954)遂与错误编号比较。与[原选择约束](specs/static-gltf-import/spec.md#L41)及[无活动组处理](design.md#L42)不符。已补注当前单组分支。
- **反例与影响**　`catalog.cpp` 和 `catalog.log` 用真实目录和 Load，先只实例化显式 1，再选默认并加载 0。面板同时显示默认已选、CPU 0、固定组 1。`zero → zero` 误报默认改指。仅改默认字段的 `zero → one` 反而允许对组 1 准备重建，显示将替换两个实体。`defaults.cpp` 和 `defaults.log` 另测先加载默认的顺序，未重选即可在另行确认后退役显式组，撤销能恢复。缺的是源 scene 重选，仍需重建确认。
- **修正与复验**　区分已核对的默认选择、最近发布和显式活动组。原默认不变且无对应实例时报告无活动组。改指后重选前不得给另组处置资格。按两种加载顺序复跑上述两对，保留双组、连续刷新、穿插 Load 和过期列表对照，明确重选后只处理所选组。
- **A3 整改与自检**　[导入](../../../../Engine/Asset/GltfScene.cpp#L153)分别记录所选编号和[文件当时的默认项](../../../../Engine/Asset/ModelAsset.hpp#L442)。[默认刷新](../../../../Editor/Session/AssetBrowser.cpp#L800)按文档和完整登记身份保留原选择，[组规划](../../../../Editor/Session/AssetBrowser.cpp#L369)再核对同文件各固定版本的默认项。仅显式 1 活动时，默认 `0 → 0` 报没有对应实例，`0 → 1` 要求重选，无比较、准备或确认资格。`verified-{catalog,defaults,selection,choice,extra}.log` 覆盖两种加载顺序、首次冷刷新、单组与双组、连续刷新穿插 Load、还原、旧列表、唯一或缺省项、卸载换代和新文档。明确选 1 后只重建组 1，撤销重做核对两组。OpenGL 见 `DefaultGL/{loaded,unchanged,changed,retry}.png`。
- **B3 退回 A · 剩余风险由 P1 降为 P2**　`check-{defaults,catalog,selection,choice,extra}.log` 证实原单组、双组、冷刷新和穿插 Load 均无误投，旧列表失配被拒。仅显式 1 活动时，默认 0 不变会报无对应实例，改指 1 须重选。新反例是重选成功后仍沿用过期编号，显式指定 1 可以继续，未观察到错换组。
- **位置与依据**　[默认登记](../../../../Editor/Session/AssetBrowser.cpp#L800)优先取同文档同登记缓存的原编号。[记录选择](../../../../Editor/Session/AssetBrowser.cpp#L833)只在默认请求时写入，显式重建成功后旧编号仍在。[结果检查](../../../../Editor/Session/AssetBrowser.cpp#L968)先于[实际组比较](../../../../Editor/Session/AssetBrowser.cpp#L369)拒绝了已匹配的版本。见[相同输入反馈](specs/editor-asset-browser/spec.md#L45)、[排版采用](specs/static-scene/spec.md#L13)和[原选择约束](specs/static-gltf-import/spec.md#L41)。
- **触发与影响**　仅实例化显式 1，曾加载默认 0。`zero → one` 改指被拒后，手动指定 1，刷新、准备、明确确认重建并保存。此时仅有的固定组、默认登记最新发布、磁盘默认项均为 1。重新勾选 `Use default source scene`，文件原样刷新仍报 `The default source scene changed`，仅加四个 JSON 空格的 `oneLayout` 也被拦截。正式 Vulkan `RetryVK/{explicitOne,confirmed,saved,sameVersions,unchangedAgain,layoutAgain}.png` 和 v1 证实两侧指纹同为 `be8fc9fdc951`。`rounds.log` 的 `pick01` 与 `pick11` 只改变此前是否加载过默认 0，后者同版报 Current，排版进入 Preparing。`pick00/10` 另查未先触发拒绝的顺序。
- **修正与复验**　重新核对并确认新目标后，已失效的默认选择不能永久否决与当前来源一致的请求。复跑上述四组，原样须报当前版，纯排版可正常准备、采用和往返。仍要拒绝未经重选的改指，不得用 Load、重复刷新或无关显式组越过保护。
- **A4 整改与自检**　[显式请求](../../../../Editor/Session/AssetBrowser.cpp#L1051)只有选中本次文件的默认项时才记录同一路径的默认登记代。[该组已匹配](../../../../Editor/Session/AssetBrowser.cpp#L495)或[确认提交成功](../../../../Editor/Session/AssetBrowser.cpp#L1092)才更新同文档的选择，不改 CPU 发布和导入选项。`verified-{rounds,chooser}.log` 的 `pick00/01/10/11` 均在重建保存后对原样报告 Current，对四空格排版进入 Preparing。实际通过默认选项采用并撤销重做两轮，另查显式采用、准备后取消和磁盘复查失败。Vulkan `RetryVK/{explicitOne,saved,unchangedAgain,layoutAgain,layoutApplied,layoutUndo,layoutRedo}.png` 可对照版本和星号。
- **A4 补查**　未加载过默认 0 时，第一次拒绝改指 1 后，仅显式重建 0，再让 1 有实例，原实现会允许通过默认选项为 1 的纯排版更新取得采用计划。见 `previous.ps1` 以 B3 头文件和对应 A3 库编译的 `unrelated.cpp` 及 `before-unrelated.log`。现在[首次核对](../../../../Editor/Session/AssetBrowser.cpp#L413)从同文件固定版本保留旧默认项。未能确定唯一原编号时要求明确选择。`verified-{chooser,pinned}.log` 的冷热两条路径都拒绝无关组授权。显式核实 1 后才可恢复。另查无默认项、多个固定版冲突、Undo 使冲突复现时撤下旧计划和 Redo 后恢复。`verified-{selection,choice,defaults,catalog,extra}.log` 复跑单组、双组、Load、过期列表、卸载换代与新文档。
- **B4 退回 A · 由 P2 升为 P1**　`check-{rounds,chooser,pinned,selection,choice}.log` 及正式 OpenGL `RetryGL` 证实 B3 的重选恢复已修复。显式重建 1 并保存后，默认原样刷新报告 Current，纯排版可采用并往返。准备后取消、复查失败、卸载换代、旧列表和 A4 给出的无关组对照通过。遗漏的是文件改指后、第一次默认刷新前先让普通 Load 完成。此时既能误拒绝原版，又能跳过针对新默认项的重选，最终可进入移除覆盖的重建。
- **位置与依据**　[首次取值](../../../../Editor/Session/AssetBrowser.cpp#L875)将普通 Load 已发布的编号 1 写入[默认登记缓存](../../../../Editor/Session/AssetBrowser.cpp#L909)。[CheckDefault](../../../../Editor/Session/AssetBrowser.cpp#L428)发现固定版不符会拒绝本次请求，但只有 `current.sourceScene` 为空时才记下原编号或歧义。此后缓存仍为 1。[结果比较](../../../../Editor/Session/AssetBrowser.cpp#L1043)会拦截已恢复的 0，旧证据随别组重建消失后又允许 1。见[重选设计](design.md#L38)、[原选择约束](specs/static-gltf-import/spec.md#L41)、[相同输入反馈](specs/editor-asset-browser/spec.md#L45)和[场景架构](../../../../Docs/Architecture/Scene.md#L103)。
- **重建反例**　`replacement.cpp` 保持同一文档和登记。先从 `zero` 实例化显式 0，再从 `one` 实例化显式 1，并给 1 的子节点一条基色覆盖。两固定版的文件默认项分别是 0 和 1。分支间只改变首次默认刷新前是否对 `one` 点 Load 并等到 CPU 就绪。两边首次刷新都要求重选。随后只显式刷新并确认重建 0，切回默认，换成 `oneMore`，仅给 scene 1 增加一个根。未预加载分支仍要求重选。预加载分支却允许准备组 1，另行确认后退役该组 2 个实体并移除 1 条覆盖，组 0 未动。撤销恢复完整快照。缺少的是拒绝后对 1 的重新核对，重建仍需独立确认。见 `replacement.log`、`withoutRebuild.txt`、`withRebuild.txt` 和 `withPrepared.txt`。
- **恢复与对照**　`preload.cpp` 交叉核对不预加载、改指前加载 0、改指后加载 1 三种顺序。只有第三种在原样还原 `zero` 后仍拒绝同版，并在只更新 0 后允许通过默认项采用组 1 的排版变更。见 `preload.log` 中 `order2restore/single/mixed`。正式 OpenGL `RestoreGL/{afterLoad,originalFile,sameVersions,originalRetry,recovered}.png` 证实恢复后 CPU 与固定组均为 scene 0、`c7033ec1b2fb`，重复刷新仍说默认改指。显式核对 0 后默认恢复，场景文件、视口与星号未变。
- **修正与复验**　首次发现不一致时，须保留同文件固定版可证明的原默认项，无法确定唯一编号时保留重选要求。普通加载的发布时间和别组更新不能为新目标授权。按上述顺序复跑，恢复唯一原版时应报 Current，混合版本未核对 1 前不得取得其比较、准备或确认资格。明确核对 1 后两分支均应正常恢复。保留 A4 的冷启动、已登记、取消、复查失败、撤销重做和登记换代对照。
- **A5 整改与自检**　独立复现 B4 两组反例。此前普通 Load 的编号和已核实的默认选择共用一次提前比较。它既能挡住还原后的原版，也会让首次拒绝漏记原选择。[请求受理](../../../../Editor/Session/AssetBrowser.cpp#L868)只把先前发布作为无固定组时的参考。[默认项核对](../../../../Editor/Session/AssetBrowser.cpp#L412)先按同文件固定版本取证，再判断候选。首次有固定版时记住其唯一默认项，缺失或互相矛盾时保留重选要求。重试、普通加载及更新别组都不能解除。撤销恢复不一致时阻止本轮规划，保留以前已核实的选择。仍须显式选中实际默认项并[匹配活动组](../../../../Editor/Session/AssetBrowser.cpp#L490)或[确认提交](../../../../Editor/Session/AssetBrowser.cpp#L1084)才能更新选择。
- **原例复验**　`before/{preload,replacement}.log` 和 32 份原文本与 `verified-{preload,replacement}.log` 对照。不预加载、先加载 0、改指后加载 1 三种顺序，恢复 `zero` 均为 Current。原单组和混合两组只显式重建 0 后，六条路径的默认 `oneLayout` 均被拒绝，比较不可用。明确核实 1 后均可正常准备。增根的 `oneMore` 两分支都先拒绝，见 `withRebuild.txt`、`withoutRebuild.txt`。显式核实 1 后才进入该组的冲突查看，取消后旧快照不变。
- **补充断言**　`checked-evidence.log` 共 650 项。交叉检查第一次刷新前还原、拒绝后还原、加载中取消和先无活动组再加入原固定版，分别核对当前版与无对应实例。原编号不唯一或无有效默认项时，即使重建 0 或移除该组，仍不能取得 1 的比较、重建计划、驻留或确认资格。过期列表和准备后取消不能授权。显式刷新 1 匹配后再单独确认重建，核对退役 2 个实体、移除 1 条覆盖，组 0 存在时不动。两轮撤销重做核对完整快照、保存点和文件字节。
- **可见结果**　Vulkan `RestoreVK/{afterLoad,changed,retried,originalFile,sameVersions,originalRetry}.png` 可见加载 1 后改指仍受阻，恢复原文件后 CPU 与固定组均为 scene 0、`c7033ec1b2fb`，直接刷新报告匹配。原视口、星号和文件不变。OpenGL `RetryGL/{confirmed,saved,unchangedAgain,layoutAgain,layoutApplied,layoutUndo,layoutRedo}.png` 核对重选 1 后保存、默认原样刷新和纯排版采用往返。
- **B5 复核通过**　按[原选择约束](specs/static-gltf-import/spec.md#L41)和[重选设计](design.md#L38)重放 B4 的 `preload/replacement`。不预加载、先加载 0、改指后先加载 1 三种顺序还原原文件均报告 Current。单组与混合组的六条路径均不能在只重选 0 后为 1 取得排版采用资格。增根的两条路径都没有可查看或可准备的计划。经显式刷新核实 1 后，才允许核对该组的重建范围。`check-evidence.log` 另核对无默认项、混合固定版、删除旧组、加载中取消、过期列表、准备后取消以及正式确认后两轮撤销重做，旧文件和保存点符合预期。
- **正式窗口**　`RestoreGL/{afterLoad,changed,originalFile,sameVersions,originalRetry}.png` 证实首次刷新前先加载改指后的 1 仍要求重选。恢复 0 后，未显式重选即可核对同版，文件、视口与星号不变。`RetryVK/{explicitOne,confirmed,saved,unchangedAgain,layoutAgain,layoutApplied,layoutUndo,layoutRedo}.png` 证实显式重建 1 并保存后，默认同版和纯排版均恢复，采用与历史只改变应变的引用和星号。
- **独立反查**　`isolation.cpp` 将改指方向反转为 1 → 0，核对显式零、旧列表、等待确认期间卸载后重新登记、Undo 和 Redo，旧登记的决定未传给新代。在确认与消费磁盘回执之间加入默认项冲突的同文件实例，本次采用被拒，旧确认不能用于后继计划。换成另一文件的实例则不误拦，逐步撤销回原保存点。两组文件均保持原字节。已补默认编号证据及失效说明，未见新的正式问题。

<a id="cr-004"></a>
### CR-004 [P2] 重建复查期间新增的取景相机回退沿用旧确认

- **位置与依据**　见[影响标记](../../../../Editor/Panels/ModelImpact.cpp#L234)、[计划复查](../../../../Editor/Session/AssetBrowser.cpp#L912)和[提交时相机回退](../../../../Editor/Commands/EditHistory.cpp#L487)。[重建合同](specs/static-scene/spec.md#L52)要求影响变化后旧确认失效，[事务设计](design.md#transaction)包含相机影响。
- **触发与影响**　组内 `two-empty` 有相机，确认重建时仍用导航。在 `Verifying` 到消费回执之间经 `ApplyView` 改用该相机。仅 View 改变，Scene 文档版不动，候选 #2 仍被提交。新选相机立即被删除，取景退回导航，确认时未涉及这次回退。改选组外相机则保留。见 `boundary.cpp` 的 `camera` 和 `boundary.log` 的 `CAMERA`。Undo 能恢复组内相机。
- **修正与复验**　在确认与提交间复核会随本次退役一起失效的取景绑定。新增或改变受影响相机时重新展示影响并要求新确认。验证组内、组外及单改曝光，后两者应保留仍有效的资源准备。重新确认后的撤销、重做应恢复各端相机请求。
- [x] A 已整改并自检
- A 修正与证据　[确认意图](../../../../Editor/Panels/AssetPanel.cpp#L305) 只携带闭包内会触发回退的相机句柄。[消费复查](../../../../Editor/Session/AssetBrowser.cpp#L976) 时重新比对，变化退回 Ready 并要求新确认，沿用相同的驻留准备。`run-extra.log` 覆盖导航切入、组内互换、从组内切出、导航切向组外及仅改曝光。前三种旧决定均未提交，后两种保持有效，重新确认及 Undo/Redo 核对了两端取景。
- [x] B 已复核通过
- B2 复核通过　`check-boundary.log` 和 `check-extra.log` 的五种交错中，导航切入、组内互换及切出均退回 Ready，原句柄存活，旧确认未提交。重新确认沿用准备，Undo/Redo 恢复对应取景。组外切换及仅改曝光不误拦。已注明 [RetiringCamera](../../../../Editor/Session/AssetBrowser.hpp#L184) 的文档前提及消费时复查。

<a id="cr-005"></a>
### CR-005 [P1] 普通法线覆盖的换绑失败处置与双向重放

- **位置与依据**　见[换绑覆盖预检](../../../../Engine/Scene/SceneTransactions.cpp#L557)、[有效材质检查](../../../../Engine/Scene/SceneMaterial.cpp#L412)、[候选几何准备](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L569)和[拒绝处理](../../../../Editor/Session/AssetBrowser.cpp#L963)。[组事务](specs/static-scene/spec.md#L15)和[刷新设计](design.md#transaction)区分实例覆盖失效和资源失败。
- **触发与影响**　以 `lit.glb` 建两个实例，只有 `entity-5` 的 Primitive 0 使用外置法线贴图覆盖。新版 `litBadUV.glb` 只把三点 UV0 置为同一点，模型本身仍可解码。正式切线生成器拒绝该覆盖。带清漆的对照进入 `Override` 冲突，普通材质却给出普通采用计划，随后准备失败，比较、保留和重建入口都被撤下。Vulkan 正式窗口显示 `Refresh or adoption failed` 及切线错误，未给出受影响实例和槽。旧组及文件未改。见 `normal.cpp`、`normal.log`、`uvwindow.py` 和 `NativeVK/{initial.png,prepare.png,actions.json}`。
- **修正与复验**　在换绑时按实际依赖验证保留的法线框架。候选自身合法而仅实例覆盖失效时，定位实例、Primitive 与法线槽，整组保持旧版并允许保留或另行准备重建。复跑正常 UV、退化 UV、有无清漆、无该覆盖及真正的资源超限，不能把资源错误一律转成冲突。
- [x] A 已整改并自检
- A 修正与证据　[事务](../../../../Engine/Scene/SceneTransactions.cpp#L467) 与[材质校验](../../../../Engine/Scene/SceneMaterial.cpp#L425) 在换绑和重放时复验实际依赖的普通法线 UV。正式生成器拒绝退化框架才报告覆盖冲突，工作预算失败撤下该分类。`run-normal.log`、`run-uv.log` 对照基础材质、清漆、无覆盖、正常 UV 和焊接扇区真实超限。正式 Vulkan `NativeVK/{prepare,impact,ready,kept}.png` 定位到 entity-5 的 Primitive 0 及 normalTexture，准备后可保留，原组与文件未动。
- [x] B 已复核通过
- **B2 退回 A · 由 P2 升为 P1**　正向 `lit → litBadUV` 已修正。`check-normal.log`、`check-uv.log` 和正式 OpenGL `NormalGL/{prepare,impact,ready,kept}.png` 校验了冲突定位、准备后保留及旧组不变。与 A2 Vulkan 结果一致。真实工作预算超限仍为普通失败。反向更新却能把不可撤销的采用写入历史，阻断继续撤销。
- **位置与依据**　[普通法线检查](../../../../Engine/Scene/SceneMaterial.cpp#L425)在无清漆、无各向异性时依赖 `rebind`。普通[贴图赋值](../../../../Engine/Scene/SceneMaterial.cpp#L476)和新建记录没有该标志。[换绑](../../../../Engine/Scene/SceneTransactions.cpp#L459)只检查本次目标，直至[倒置两端](../../../../Engine/Scene/Scene.cpp#L825)才因旧几何失败，[历史游标](../../../../Editor/Commands/EditHistory.cpp#L378)留在原处。违反[已接受端点须能重放](specs/static-scene/spec.md#L11)和[双向约束](specs/static-scene/spec.md#L15)。已补目标几何及错误分类说明。
- **反例与影响**　`replay.cpp` 和 `replay.log` 用 [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp#L303) 给 `litBadUV` 双实例中的 `entity-5`、Primitive 0 指派 `Blue.png` 普通法线。允许赋值、保存及重开 v1。只修好 UV0 换成 `lit`，正常采用成功。直接操作和保存重开两条路径中，两次 Undo 均报 `normalTexture.texCoord` 无法生成切线，`canUndo=1 canRedo=0`，仍固定新版，文档保持已修改，文件未变。`fan → fanBefore` 同样到撤销才报焊接扇区工作预算超限。无覆盖修 UV、合法覆盖换色两组均能撤销重做。
- **实窗与复验**　`ReverseGL/` 原版能打开，画面已提示 `Missing tangent`。采用后两次 Ctrl+Z 均被拒，见 `{initial,adopt,undo1,undo2,status}.png`。此时 `original.json` 与 `afterUndo.json` 字节相同。其后仅在隔离副本显式保存，两个根均从 `a309413d9a8e` 变为 `80d57511cca1`，法线覆盖仍在。请在首次提交前保证两端按同一约束可重放，兼顾已保存的 v1。不能安全往返时保留旧组和历史，准确区分覆盖失效与预算失败。复跑正反方向、重开及两项对照，成功采用须能连续 Undo/Redo，检查两端的覆盖、版本和保存点。
- **A3 整改与自检**　[换绑前](../../../../Engine/Scene/SceneTransactions.cpp#L559)用原网格和原覆盖独立核验撤销端，再对候选应用[同一校验](../../../../Engine/Scene/SceneTransactions.cpp#L586)。`verified-{replay,endpoints,normal,uv}.log` 覆盖直接赋值及保存重开 v1。`litBadUV → lit` 的退化法线定位到 `entity-5`、Primitive 0、`normalTexture.texCoord`，提示无法撤销，保留旧组，可另行准备并确认重建。`fan → fanBefore` 真实工作预算超限仍是普通失败。两者均未写入采用历史，场景版本、游标、保存点和文件未动。显式重建往返两轮。无覆盖修 UV、有效覆盖换色均往返三轮，保存后再往返，逐端比对快照与文件。正向退化及清漆对照通过。OpenGL 见 `ReverseGL/{initial,impact,ready,kept,undo}.png`，保留后两次 Ctrl+Z 未进入失败的采用记录。
- **B3 复核通过**　`check-{replay,endpoints,normal,uv}.log` 复验原始正反例、清漆、无覆盖、直接编辑及 v1 重开。旧端退化在普通采用前定位到 `entity-5` 的 Primitive 0 法线槽，显式重建能往返。两方向工作预算超限仍为普通失败，旧版本、历史和文件不变。有效覆盖换色及无覆盖修 UV 多次往返和保存点均正确。正式 Vulkan `ReverseVK/{impact,prepared,kept,undo}.png` 显示旧端拒因，保留后两次 Ctrl+Z 不触发失败的采用记录。旧文件本来就缺切线，保留后仍提示该缺失。
- **额外回归与注释**　`rounds.log` 先清除失效的普通法线覆盖取得新计划，再撤销清除，旧确认失效。重做清除并采用后连续两轮跨两笔编辑往返，均能回到原保存点，句柄和文件保持原值。已更正[材质检查](../../../../Engine/Scene/SceneMaterial.cpp#L424)中只查目标的过期说明，补充[两端槽校验](../../../../Engine/Scene/SceneTransactions.cpp#L559)的记录归属及错误分类。

<a id="cr-006"></a>
### CR-006 [P2] 影响明细遗漏候选新增节点上的内嵌图像与槽

- **位置与依据**　见[比较摘要](../../../../Editor/Session/AssetBrowser.cpp#L111)、[槽明细](../../../../Editor/Panels/ModelImpact.cpp#L25)和[依赖明细](../../../../Editor/Panels/ModelImpact.cpp#L99)。按[工作区增量](specs/editor-asset-browser/spec.md#L13)及[候选设计](design.md#candidate)，决定前应能定位影响，区分继承与显式覆盖。
- **触发与影响**　两个 Primitive 各用一张嵌入图。槽 0 只覆盖粗糙度，槽 1 另有外置基色图。`redPair → blueSecond` 只改图 1 的像素，摘要仅有 `Image data`。面板两行都显示 `overridden` 和 `Base color inherited`，只列相同因子和几何，无法判断改了哪个图、哪个实例槽继续用外置图。`redPair → rewire` 把第二处纹理引用从 1 改成 0，冲突也看不到这处改指。见 `impact.cpp`、`impact.log`、ImGui 输出 `blueSecond.txt` 和 `rewire.txt`。
- **修正与复验**　从两端各自解析纹理用途、源纹理与图像，显示变化位置、关联是否确定及对应覆盖去向。复跑上述两组，另对照继承图片但仅覆盖采样、共享源图和同像素改指。不能把基色因子继承等同于基色图继承。
- [x] A 已整改并自检
- A 修正与证据　[槽明细](../../../../Editor/Panels/ModelImpact.cpp#L42) 分别解析两端的用途、源纹理和图像编号，分清像素、引用、图像覆盖和采样覆盖。每页最多八个 Primitive，页内可以滚动。`run-impact.log`、`blueSecond.txt`、`blueSecondSampling.txt`、`sharedBlueSampling.txt`、`rewire.txt`、`replace.txt` 验证仅覆盖粗糙度、外置图、仅采样覆盖、共享图与重建损失。OpenGL `Textures/blueSecondSecond.png` 显示图 1 变化并保留外置图，`Textures/rewireSecond.png` 显示 1 改指 0、像素相同且转移未确认。
- [x] B 已复核通过
- **B2 退回 A · P2**　原 `blueSecond`、外置图、仅覆盖采样、共享图、同像素改指与重建损失均通过，`check-impact.log` 和五份面板输出与 A2 对照。复用 A2 `Textures` 窗口记录。[纹理明细](../../../../Editor/Panels/ModelImpact.cpp#L55)仅比对纹理号、图片号和像素，[页数](../../../../Editor/Panels/ModelImpact.cpp#L107)与[遍历上限](../../../../Editor/Panels/ModelImpact.cpp#L124)仅取旧网格，仍有可得的[关联变化](design.md#L44)无法按[工作区要求](specs/editor-asset-browser/spec.md#L13)定位。已补借用、同号对照和分页边界说明。
- **反例与影响**　`slots.py`、`slots.cpp` 和 `slots.log` 让槽 1 仅覆盖缩放。一组仅将其基色图 UV 从 0 改为 1，两套坐标均可用。另一组仅改纹理 1 的采样器，wrapS 从 10497 变为 33071。冲突和准备后，`uv1`、`sampler1` 的 `Review impact` 文本分别逐字相同，两槽均报 `Same indices / same pixels`。另将 `redPair` 追加 Primitive、材质、纹理及图像 2，候选为三槽，`append` 两阶段仍只列旧槽 0、1。均挡住普通采用，取消后场景未动，但决定前无法定位变化。
- **修正与复验**　列出可得的源 UV、采样器关联变化和候选独有槽，区分源变化与实例覆盖的去向，保留映射未证提示。复跑 `{uv1,sampler1,append}{conflict,prepared}.txt`，核对具体用途和两端值，覆盖新增、缺失及跨页槽，确保无错误转移承诺。
- **A3 整改与自检**　[源采样](../../../../Editor/Panels/ModelImpact.cpp#L45)和[显式覆盖](../../../../Editor/Panels/ModelImpact.cpp#L88)分列。[分页](../../../../Editor/Panels/ModelImpact.cpp#L176)覆盖两版槽号并集，单端槽标出 `candidate only` 或 `current only`，新增槽不借用旧覆盖。`verified-{slots,pages,impact}.log` 和 `{uv1,sampler1,append}{conflict,prepared}.txt` 核对基色图 UV `0 → 1`、采样器 `0 → 1`、wrapS `10497 → 33071`、新增 Primitive 2 与图像 2。两阶段均能读到固定缩放 `0.8 0.9`，冲突时转移未确认，准备重建后提示移除。另查同号采样器参数、共享图、仅图片变化、缺槽，并在 `2 ↔ 10` 槽两阶段实际操作 ImGui 滑块往返第二页。Vulkan 见 `SlotsUV`、`SlotsSampler`，OpenGL 见 `SlotsAdded`，各查 `last.png` 和 `lastPrepared.png`。
- **B3 退回 A · P2**　`check-{slots,pages,impact}.log` 和 29 份面板文本复核通过。原 UV、采样器、同号参数变化、图片改指、同一网格增删槽和 2 ↔ 10 槽的第二页均可定位。`uv0 → uvTransform` 也能区分源 UV、旋转和实例固定缩放。剩余缺口出现在新槽只属于候选新增的源节点时。
- **位置与依据**　[组明细](../../../../Editor/Session/AssetBrowser.cpp#L338)按旧实体收集句柄。[成员入口](../../../../Editor/Panels/ModelImpact.cpp#L387)只枚举这些句柄，再[按旧节点号](../../../../Editor/Panels/ModelImpact.cpp#L433)查候选。因此[两端槽分页](../../../../Editor/Panels/ModelImpact.cpp#L176)无法到达全新节点。按[可定位要求](specs/editor-asset-browser/spec.md#L7)及[影响范围](specs/editor-asset-browser/spec.md#L13)，数量和类别摘要之外还要能查到已知变化位置。
- **触发与影响**　`inactiveNode → newNode` 只把 scene 根列表从 `[0,1]` 改为 `[0,1,2]`，其余 JSON 字段和 BIN 相同。候选新选入节点 2 `GreenPart`，网格 1、Primitive 0、材质 2、纹理 2、图像 2。`nodes.log` 和 `inactiveNode-newNode-{conflict,ready}.txt` 逐个查看全部 3 个旧成员，两阶段均找不到该节点或图像，重建计划却明确含节点 2。正式 OpenGL `AddGL/{ready,prepared,lastPrepared,confirmed,undo}.png` 显示会从 3 个实体换成 4 个。明细只见旧网格两槽，确认后层级出现 `GreenPart`，视口增加绿色三角形。一次撤销恢复，未写场景文件。
- **修正与复验**　让用户在冲突及准备后查到候选独有的源节点、实际网格、槽及图像，不给它分配旧实体的覆盖或把它计入退役数。对照 `redPair → oldNode` 将同一新网格放在已有节点 1 上时能查到图像 2，`redPair → newNode` 和上述只增根列表的情况也应可查。保留跨页、仅旧槽、取消及确认后往返检查。
- **A4 整改与自检**　[组说明](../../../../Editor/Session/AssetBrowser.cpp#L360)按同源活动节点编号找出没有同号成员的候选节点，独立于旧实体与附加后代。[明细](../../../../Editor/Panels/ModelImpact.cpp#L390)点 `Show new nodes`，按候选层级顺序用 `View` 查看，`Show members` 返回。共用[槽分页](../../../../Editor/Panels/ModelImpact.cpp#L177)，只读候选紧凑表，没有旧实体、旧图像或覆盖。`verified-nodes.log` 按 B3 原探针仍只遍历旧成员，`oldNode` 可见图像 2，`newNode` 不混入旧行。新增 `checked-added.log` 与 `*-new.txt` 实际切换两种列表，验证 `redPair` 和 `inactiveNode` 到 `newNode` 的冲突及准备两阶段均可见 `GreenPart`、节点 2、网格 1、Primitive 0、材质和纹理及图像 2，退役仍是 3 个实体、1 项覆盖。
- **A4 回归**　`inactiveNode-multiNew-*-new-page2.txt` 另查两个实例共用节点 8、9，源编号与紧凑下标不同。无网格父节点、子节点十槽、第二页及换行重置通过。旧组 6 个成员，重建 10 个实体。取消未改场景，明确确认后往返两轮。`verified-{pages,slots,impact}.log` 对照同号节点增减槽、旧槽、图片和采样覆盖。OpenGL `AddGL/{conflictNode,readyNode,readyImage,readyMembers,confirmed,undo,redo}.png` 对照新节点明细、旧成员、绿色三角形和撤销重做，原场景文件未写入。
- **B4 复核通过**　`check-{nodes,added,pages,slots,impact}.log` 覆盖 B3 原例和新入口。正式 Vulkan `NodesVK/{conflictNode,readyNode,readyImage,readyMembers,confirmed,undo,redo}.png` 证实 `inactiveNode → newNode` 两阶段均能定位 `GreenPart`、源节点 2、网格 1、Primitive 0、材质和图像 2。切回旧列表仍为 3 个成员和 1 项覆盖。确认后绿色三角形出现，撤销及重做恢复两端，文件未改。多实例的节点 8、9、无网格父级、十槽分页与切行重置也通过。
- **追加回归与注释**　`members.cpp`、`members.log` 用两个实例分步删除同号成员，另挂一个来自其它文件且含同号节点 2 的模型。仅一个实例删节点 0 时独有列表仅列节点 2，两个都删后列节点 0 和 2。附加后代进入退役范围，未遮掉新节点，未借出旧覆盖。撤销删除后旧确认失效，重新准备并确认后 Undo/Redo 快照一致。见 `partial.txt`、`bothDeleted.txt`、`fullRemoval.txt`、`replanned.txt`。已补候选下标、借用期限和列表重置说明。

<a id="cr-007"></a>
### CR-007 [P2] 保留后组成员改变仍显示旧实例数和覆盖数

- **位置与依据**　见[终态失效判断](../../../../Editor/Session/AssetBrowser.cpp#L839)与[摘要](../../../../Editor/Panels/AssetPanel.cpp#L551)。[工作区增量](specs/editor-asset-browser/spec.md#L15)要求组变化后旧结果不能代表新对象。
- **触发与影响**　两个根共一条覆盖。明确保留后删除带覆盖的第二个实例，推进浏览器。仍有一个根匹配原指纹，`Kept` 继续给出 `2 roots / 1 overrides`，实际只剩 1 根、0 覆盖。再删最后一根才撤下。见 `boundary.cpp` 的 `kept` 及 `boundary.log` 的 `KEEP`。这是展示过期，未观察到保存绕过。
- **修正与复验**　区分当次决定的历史范围与当前状态。成员或覆盖变化时更新或撤下过期数量，仍适用的保存限制和恢复路径应可查。复验增删同组实例、修改覆盖、撤销重做、换文档及无关编辑，也检查 `Applied` 的同类摘要。
- [x] A 已整改并自检
- A 修正与证据　[ObserveGroup](../../../../Editor/Session/AssetBrowser.cpp#L441) 在保留、采用结束及文档改变时按实际固定端点重新统计，最后一根消失则撤下。已重建移除数单列。`run-boundary.log` 的 KEEP 回到 1 根、0 覆盖。`run-extra.log` 对 Kept 和 Applied 分别核对增删根、覆盖编辑、撤销重做、无关编辑和最后一根删除，保留说明仍可查。`run-browser.log` 另查换文档与卸载。
- [x] B 已复核通过
- B2 复核通过　`check-boundary.log` 的 KEEP 删除后实际和显示均为 1 根、0 覆盖。`check-extra.log` 覆盖 Kept、Applied 两端增删根、覆盖编辑、无关修改及 Undo/Redo。最后一根消失会撤下结果。`check-browser.log` 与 `check-uv.log` 另查文档替换、卸载及已移除数。已区分实时数量和当次重建损失。

<a id="cr-008"></a>
### CR-008 [P2] 无关的重复材质让单纯顶点更新退回重建

- **位置与依据**　见[重复材质判断](../../../../Engine/Asset/GltfRefresh.cpp#L231)和[两端比较](../../../../Engine/Asset/GltfRefresh.cpp#L323)。[兼容采用规格](specs/static-scene/spec.md#L13)明确包含随位置更新的合法范围。与 CR-002 不同，本例两端完整材质表逐字相同。
- **触发与影响**　沿用双槽 `pair.glb`，仅移动顶点。范围不变的 `pairInner` 可以普通采用与重放，同步更新 `POSITION.max.y` 的 `pairRange` 却触发映射冲突。两个原有材质去掉基色后同形，单端即放弃整份 mapping。没有材质、层级或访问器引用变更，却只剩保留旧组或确认重建两条路径，选重建就会丢失覆盖。见 `boundary.cpp` 的 `roles`、`cases.py` 和 `boundary.log` 的 `PAIR`。
- **修正与复验**　对实际发生变化的部分判断歧义。完整材质和关联未变时，应能单独核对位置及范围。两种移动均须保留 ID、句柄、覆盖并更新范围，Undo/Redo 往返正确。同时回归 CR-002，真正有歧义的互换仍拒绝。
- [x] A 已整改并自检
- A 修正与证据　[UniqueColors](../../../../Engine/Asset/GltfRefresh.cpp#L146) 只限制角色重合材质的基色屏蔽，整份关联摘要仍保留。材料表不变时可单独核对 POSITION 范围。`run-boundary.log` 与 `run-extra.log` 中 pairInner 和 pairRange 均可普通采用，两根、句柄、显式覆盖、实际范围和两端回放一致。CR-002 的两类互换仍失败。
- [x] B 已复核通过
- B2 复核通过　`check-boundary.log`、`check-extra.log` 的 `pairInner` 和 `pairRange` 均生成普通计划。双实例保持 ID、句柄和覆盖，核对位置范围及撤销重做。CR-002 两组歧义互换仍被拦截。已说明角色排序与原表标记各自的用途。

<a id="b-comments"></a>
## B 的注释覆盖

**B1 首审**　通读 A1 清单内所有第一方文件，包括未跟踪实现、两处 CMake、操作指南、架构、计划和 change 八件。按模块补写或修正如下。

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Engine/Asset · CMake、GltfImport.cpp、GltfRefresh.hpp/.cpp、ModelAsset.hpp、SourceVerification.cpp | 标明 worker 取证时间、输入借用、工作区、可选摘要、版本和同项目比较前提，统一标点 | 说明紧凑副本与标记的寿命、排序用途、取消和部分失败、复读边界。CR-002、008 修正后复查关联依据 |
| Engine/Scene · Scene.hpp/.cpp、SceneState.hpp、SceneTransactions.cpp | 区分空计划、普通失败和首个换绑冲突。说明反向索引、重建父引用与固定两端 | 核对提交前验证、结构失效、派生范围和回放。CR-005 需按最终切线条件复查 |
| Editor · CMake、Session/AssetBrowser.hpp/.cpp | 说明状态与授权、旧组计数、计划和句柄借用，区别明确保留与内部撤销 | 补充复查重试、确认和驻留释放顺序。CR-001、003、004、005、007 涉及的变化待复核 |
| Editor/Panels · AssetPanel.hpp/.cpp、ModelImpact.cpp、WorkspaceFeedback.cpp | 说明目录可见性、定位选项、准备和提交、槽表与工作区错误来源 | 核对弹层与列表寿命、附加后代、几何摘要和保存冲突定位。CR-001、004、006、007 需与最终交互一致 |
| Runtime/Runtime.md 及配套文档 | 对照实际入口、恢复路径、持久化字段和两种历史。原文保留 | A 整改后同步核对用户说明与实际行为 |

L0 对照 `B1/A1/` 的原始字节与 `B1/comments.diff`。15 件 C++ 源及头、2 件 CMake 的非注释行、指令与构建命令一致，核对行尾、BOM、续行与行号依赖。随包说明未改。B1 使用补注释前匹配的 A1 二进制，未重编产品。暂存及未暂存差异检查、未跟踪件文本检查、问题单与 tasks、design 的 168 处本地链接检查及本 change 的 OpenSpec 严格校验通过。

**B2 复核**　按 B1 原件逐件核对 A2 差异。沿用首审完整通读记录，逐段核对修改，通读本轮新增的两件 SceneMaterial 文件，复查直接消费者、随包说明、架构和规格。

| 模块 | 本轮核对与补写 | 剩余缺口 |
|---|---|---|
| Engine/Asset | `GltfRefresh.cpp` 说明角色比较键的借用范围、原表标记与位置范围的独立性。`ModelAsset.hpp` 的摘要条件与解码结果一致 | CR-002、008 已通过 |
| Engine/Scene | `SceneTransactions.cpp`、`SceneState.hpp`、`SceneMaterial.cpp` 说明换绑标记、目标几何的复查与预算失败分类。核对 `SceneMaterial.hpp` 的覆盖含义、Scene 逆向提交和历史拒绝路径 | CR-005 两端校验条件需跟随修正复查 |
| Editor/Session | `AssetBrowser.cpp/.hpp` 说明单组及登记推断、取景复查、保留和采用后的当前计数。复核加载、准备、文档切换及释放路径 | CR-003 原选择与活动组的关系待修正 |
| Editor/Panels | `AssetPanel.cpp/.hpp` 说明准备、确认与输入回执。`ModelImpact.cpp` 说明两端纹理借用、缺槽及按旧槽分页。对照 `Runtime/Runtime.md` 和正式窗口反馈 | CR-006 新增槽及源采样变化待补，届时核对使用说明 |

B2 按 L0 核对 `A2/` 与 `comments.diff`。9 件 C++ 源及头只改独立注释行，非注释字节、指令、行尾和 BOM 一致，无续行或行号依赖。其余 11 件产品及构建输入逐字节不变，复用注释前的 A2 库及 EXE，未重编产品。暂存和未暂存差异、未跟踪文本、本地链接及本 change 严格校验通过。

**B3 复核**　以 B2 已通读的完整输入为基准，核对本轮所有差异，通读五份变更的 C++ 文件，追到导入、组规划、历史、保存点和面板。对照随包说明、场景架构及设计，复用未变文件的审查记录。

| 模块 | 注释核对与补写 | 剩余缺口 |
|---|---|---|
| Engine/Asset | `GltfScene.cpp`、`ModelAsset.hpp` 区分实际导入编号和同次读取的默认项，说明显式选择、解析失败和同文件跨 scene 核对，统一标点 | 导入边界未见新缺口 |
| Engine/Scene | `SceneTransactions.cpp`、`SceneMaterial.cpp` 说明活动根与拟提交根、两端独立校验、撤销方向和资源错误 | CR-005 已通过 |
| Editor/Session | `AssetBrowser.cpp` 说明完整登记身份、文档、首次结果与缺少默认编号时的处理 | CR-003 需按最终重选与失效规则再查 |
| Editor/Panels | `ModelImpact.cpp` 说明采样字段缺省、指针寿命和按旧成员查候选网格的边界。核对 `Runtime/Runtime.md` 中重选、恢复与明细说明 | CR-006 需按新增节点的实际查看入口复查 |

B3 按 L0 对照 `A3/` 和 `comments.diff`。6 件 C++ 源及头仅改独立注释行，非注释字节、预处理指令、BOM 和行尾一致，无续行及行号依赖。其余 15 件产品及构建输入原字节不动，实跑使用匹配的 A3 库与程序，未因注释重编产品。暂存、未暂存、未跟踪文本、本地链接与本 change 的严格校验通过。

**B4 复核**　对照 B3 原件，通读本轮四份 C++ 文件并复查直接消费者。随包运行指南、场景架构及设计变更已核对，未变内容保留前轮记录。

| 模块 | 核对与补写 | 剩余缺口 |
|---|---|---|
| Editor/Session · `AssetBrowser.cpp/.hpp` | 说明默认登记的代、文档与原编号，区分普通发布和显式匹配。说明候选紧凑下标、同源成员与附加后代。追到加载登记、固定组、重建提交和历史 | CR-003 的首次预加载与拒绝后保留规则待 A 修正后再查 |
| Editor/Panels · `AssetPanel.hpp`、`ModelImpact.cpp` | 补充列表切换、行和页的有效期、空旧模型与覆盖的条件。对照 `AssetPanel.cpp`、`Runtime/Runtime.md` 和实际窗口检查可见性、计数及槽展示 | CR-006 通过，默认项恢复说明随 CR-003 复查 |

B4 按 L0 对照 `A4/` 和 `comments.diff`。四件 C++ 源及头仅改独立注释行，非注释字节、预处理指令、行尾和 BOM 一致，无续行或行号依赖。其余 17 件产品及构建输入逐字节不变，沿用匹配的 A4 库与 EXE，未因注释重编产品。暂存和未暂存差异检查、未跟踪文本、文档链接及本 change 严格校验通过。

**B5 复核**　通读 [AssetBrowser.cpp](../../../../Editor/Session/AssetBrowser.cpp)，沿用前轮已核对的未变内容。复查[请求入口](../../../../Editor/Panels/AssetPanel.cpp#L487)、[共享发布](../../../../Engine/Asset/AssetManager.cpp#L1110)、[固定模型](../../../../Engine/Scene/Scene.cpp#L347)、[同组规划](../../../../Engine/Scene/Scene.cpp#L609)、[会话推进](../../../../Editor/Session/EditorSession.cpp#L943)、[历史提交](../../../../Editor/Commands/EditHistory.cpp#L475)及[运行指南](../../../../Runtime/Runtime.md#L88)。

| 模块 | 说明与合同 | 复核结果 |
|---|---|---|
| Editor/Session · [DefaultChoice](../../../../Editor/Session/AssetBrowser.cpp#L178) 与 [CheckDefault](../../../../Editor/Session/AssetBrowser.cpp#L412) | 区分无固定版时的临时参考值、已核实的编号和须明确重选的空值。说明为何先用固定版取证再判断候选，以及撤销造成临时冲突时保留的状态 | 可解释登记代、文档、固定记录与重选的寿命。未动控制流 |
| Editor 与配套说明 | 核对显式选择和默认登记、失败后重试和实际覆盖结果。保留 B1 至 B4 未受影响的说明和结论 | A5 相比 B4 仅一份产品源码有行为调整，未见未说明的失败状态 |

L0 按 `B5/A5/` 原文和 `B5/comments.diff` 核对。仅替换 7 行独立注释，非注释字节、指令、行数、行尾和 BOM 一致，无续行及行号依赖。其余 20 件产品及构建输入保持 A5 原字节。复用注释前匹配的 A5 程序和库，未为注释重编产品。暂存与未暂存差异、11 件未跟踪文本、13 份文档和工件的本地链接检查通过。OpenSpec 本 change 及全量严格校验通过，合计 58/58。

<a id="b5-signoff"></a>
<a id="b-status"></a>
## B 的验收

- **版本与正式问题处置**　2027-01-01 · Agent-B 以 [B5 复验](#b5)签收 I02-D02-T03 的 `classify-model-refresh-and-preserve-overrides`。基准 `v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，A5 加 B5 注释后的 21 件产品及构建输入 SHA-256 为 `0d316d6e47e420d57e124fadae34a4aac0e38bfdea561a3918e319ea7d6867b6`。CR-001 至 CR-008 全部复核通过，无撤回，未发现新增正式问题。
- **代码正确性 · 已签收**　范围为模型刷新分类、源 scene 选择核对、覆盖保留与冲突、组采用或重建、影响说明、历史、保存及恢复的直接消费路径。按[本轮证据与限制](#b5)及前轮有效回执判定。未扩展到 T04 或 D02 整体验收。
- **注释可读性 · 已签收**　按[分轮覆盖](#b-comments)核对完整第一方文件和直接消费者。使用条件、证据来源、撤销与失败后的状态可追溯，本轮无待补注释项。
- **交给 A**　[任务 7.1](tasks.md#L81) 已勾。`build/I02-D02-T03/B5/review-inputs.json` 记录签收时 33 件输入、原程序与构建产物、测试及回执摘要。A 写入收尾记录前可在仓库根运行 `python -X utf8 -B build/I02-D02-T03/B5/audit.py` 只读核对。若产品或构建输入变化，保留签收现场并将受影响范围交 B 复核。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
