# Code Review

[当前工作](../../../../Docs/Iteration.md#current-stage) · [审查规范](../../../../.agents/skills/physara-review/SKILL.md) · [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) · [调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)

<a id="handoff"></a>
## 本轮交接

| 项目 | 记录 |
|---|---|
| 状态、轮次与下一责任人 | 2026-12-31，B2 已复核 [A2](#a2)。CR-001 至 CR-008 全部关闭，代码正确性和注释可读性[分别签收](#b2-signoff)。下一步由维护者调度 A 核对 [B2 输入](#b2)并执行 9.1 至 9.3。未归档。 |
| 完整任务编号、change 与审查边界 | [I02-D01-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) · [place-project-models-and-assign-assets](proposal.md) · [设计](design.md) · [七份增量与分工](tasks.md)。从项目目录、手势、放置到新根选择、图像指派、撤销与实际出图，含新增 Shader 及构建安装。 |
| A / B 会话及候选版本 | A 技术主管，实际模型和推理级别待确认。B 测试总监，独立首审会话。A1 基准 `v2.0@dcc89d60bf11de4ff61ca9c71225d11cedcdec25`，索引无差异。[逐文件清单](../../../../build/I02-D01-T05/candidate.json)与[核对方法](#a1-inputs)。[B1 记录](#b1)单列注释差异。整改候选为 [A2](../../../../build/I02-D01-T05/A2/candidate.json)，[相对 B1 的差异](../../../../build/I02-D01-T05/A2/from-B1.patch)含本轮整改和交接。最终版本见 [B2 签收清单](../../../../build/I02-D01-T05/B2/signed-inputs.json)。 |
| A 建议的审查档位 | [X · GPT-6.3 Astra · max](../../../../Docs/Iteration/AgentModels.md#review-tier)。A2 复核仍建议 X。两个 P1 关系到未授权编辑和整组实例替换。还需联查主键事件分批、异步准入、双窗口共用 GPU 上传和两端深度判定，错误可能在旧版本仍能显示时静默改写文档。 |
| B 实际审查配置 | B1 为独立 Codex 会话。B2 由维护者在本会话调度 Agent-B 独立复核，Codex（GPT-6 系列）。实际档位、具体模型修订与推理级别待确认。上列 X 为 A 的建议。 |
| 检查入口、覆盖与限制 | [A 自检记录](tasks.md#a1) · [D01 联合操作](tasks.md#a1-d01) · [A 回执](../../../../build/I02-D01-T05/validate.log) · [首审入口](#a1-checks) · [B 实跑和复用](#b1) · [问题与整改](#问题与整改)。B1 勾选 6.1 和 6.2，B2 仅新增 8.1 和八项 B 复核。A2 的[复核入口与限制](#a2)及[回归结果](../../../../build/I02-D01-T05/A2/validate.log)单列。[B2 实跑、复用和限制](#b2)。 |

<a id="b2"></a>
### B2 · 2026-12-31 独立复核

**版本**　写入前两次核对 A2 清单，基准 `v2.0@dcc89d60bf11de4ff61ca9c71225d11cedcdec25`，暂存为零，54 个跟踪修改、18 个未跟踪文件均匹配。A2 清单 SHA-256 为 `830895c65d79b64c23d9c628d4f95f90b5948eadaa4484d43197c235eba1f8c3`。相对 B1 的 19 个产品文件和 3 个文档与实际差异一致。B2 仅补注与登记复核，最终 54 项摘要见[双签](#b2-signoff)，逐文件值见[签收清单](../../../../build/I02-D01-T05/B2/signed-inputs.json)和[签收副本](../../../../build/I02-D01-T05/B2/source/)。

**核对方式**　在 A 收尾写入前，从仓库根执行 `python -X utf8 -B build/I02-D01-T05/B2/verify.py`。该[只读核对](../../../../build/I02-D01-T05/B2/verify.py)比较当前工作区、原候选及指定证据，含未跟踪项。A2 的 candidate.py 用于补注前的原始候选。另用 [links.py](../../../../build/I02-D01-T05/B2/links.py)核对七份增量、链接、原发现、交接和勾选归属。B2 目录已留证，后续重建另用空目录。

| 证据范围 | 方法、观察与限制 |
|---|---|
| B 实跑正式程序 | Windows x64 10.0.26300，VS 2022、MSVC 19.44.35228、静态 Release，RTX 4080 Laptop、621.01。独立项目副本和本机配置，无关工作目录，1280 × 720，96 DPI。A2 搬移版跑 GL 点选及 Vulkan 重排，B 独立搬移版跑 Vulkan 点选。三组共 38 张图，[逐图校验 RGB](../../../../build/I02-D01-T05/B2/results.py)及关键区域，标准错误为空，均退出 0。GL 关闭时脚本第一次等候超时，核对原进程和[未保存提示](../../../../build/I02-D01-T05/B2/GLPoint/closing.png)后在同一窗口放弃测试副本改动。 |
| B 独立构建 | [空树配置](../../../../build/I02-D01-T05/B2/configure.log)后首次并行构建停在 [Checking Build System](../../../../build/I02-D01-T05/B2/build.log)。停止本次构建进程，在沙箱外按同一命令[重跑成功](../../../../build/I02-D01-T05/B2/retry.log)并[安装](../../../../build/I02-D01-T05/B2/install.log)。构建、安装和搬移 exe 的 SHA-256 均为 `0abb5e28d148f6f8bd6272b55a265e9d7d4284c58b15fd976ece587a1a4571bc`。对照 A2R 所列 440 项，439 项字节相同，exe 仅 PE 文件头和调试目录时间戳不同。两份实跑程序均对应补注前的 A2。 |
| B 独立回归 | [编译](../../../../build/I02-D01-T05/B2/compile.ps1)链接独立构建的 Release 库。基于原触发增加缺 UV、连续拒绝、目标可用性、相邻槽换版和任一图标缺失的对照。领域用例受控提供采用准备回执，正式重建另在 Vulkan 窗口验证。拖放用实际 ImGui 输入和固定矩形，跨页拒因取 Inspector 文本，图标检查实际 Prepare 的顶点。另用 A2 已登记的 test4 在两端隐藏窗口运行[独立地面夹具](../../../../build/I02-D01-T05/B2/ground.py)。见[汇总](../../../../build/I02-D01-T05/B2/results.log)。 |
| 复用与未覆盖 | A1 的 764 项输入、3166 项证据，B1 的 87 项证据，A2 的 1829 项证据摘要一致。重跑 A2 的只读结果校验，复用两端各 169 项断言、14 组取样和选择顺序、44 个有效世界点、T04 上传临界组及 72 张窗口图。保留 A1 未受整改影响的 D01 操作、热重载和缺包记录。B2 未逐项重跑全矩阵，未覆盖其它设备、Debug、跨屏 DPI、设备丢失或所有并发时序。原版大模型完整出图和保存重开仍属 I03-D02-T01，无性能结论。 |

<a id="a2"></a>
### A2 · 2026-12-31 整改交审原记录

**输入**　维护者调度 A 整改，B1 首审基准和原始结论保留在下方。修改前复查[首审清单](../../../../build/I02-D01-T05/B1/review-inputs.json)和[结果](../../../../build/I02-D01-T05/A2/baseline.log)。B1 的 63 个工作区文件一致，A1 的 764 项输入、3166 项产物和 B1 的 87 项证据均保留。A2 仍基于 `v2.0@dcc89d60bf11de4ff61ca9c71225d11cedcdec25`。产品及构建输入 54 项，按原方法汇总 SHA-256 为 `d5512eff38a795f58a1314d62a243cd4e91d00dd13c9be020bf714f879998818`。

- [暂存差异](../../../../build/I02-D01-T05/A2/staged.patch)为空，[未暂存差异](../../../../build/I02-D01-T05/A2/unstaged.patch)含 54 个跟踪文件。未跟踪仍为 A1 所列 7 个第一方输入和 11 个 change 文件。[清单](../../../../build/I02-D01-T05/A2/candidate.json)逐文件登记基准、B1 输入、本轮变更、未跟踪内容和复验材料。对照[修改前](../../../../build/I02-D01-T05/A2/before/)与[A2 定版](../../../../build/I02-D01-T05/A2/source/)。
- 相对 B1 为 19 个产品文件加本单、迭代入口和 change tasks。B1 的注释随原逻辑保留，已失效的单行图标与拒因描述随合同更正。请 B 补查本轮新增涉及的 9 个文件，即 Editor/ImGui 的 GlfwPlatform、UiTextures 各自的头与实现、AssetThumbnails.hpp、UiRenderer.cpp，Editor/Panels/ObjectFields.cpp 及 Engine/Scene/SceneMaterial 的头与实现。未改 Shader、RHI、CMake、项目素材及主规格。
- 首次写入前在仓库根运行 `python -X utf8 -B build/I02-D01-T05/A2/candidate.py`。仅比较已登记范围，B 写入后按差异核对，不更新 A2 原件。[检查脚本](../../../../build/I02-D01-T05/A2/validate.py)只读核对现有结果，重新编译或重跑请用独立目录。

<a id="a2-build"></a>
#### 静态 CRT 构建及检查

A2 实际目录为 `build/I02-D01-T05/A2/product`，从空目录配置，先建 PhysaraRenderer 再建 Physara，最终增量后安装到 `A2/installedR` 并搬移到 `A2/搬移 A2R`。以下在仓库根运行，独立重建只替换路径。沿用[构建说明](../../../../Docs/Build.md#runtime-install)的 PowerShell 单引号以保留生成表达式。

```powershell
$tree = 'build/I02-D01-T05/B2/product'
$install = 'build/I02-D01-T05/B2/installed'
cmake -S . -B $tree -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'
cmake --build $tree --config Release --target Physara --parallel 10 -- /nr:false
cmake --install $tree --config Release --prefix $install
python -X utf8 -B build/I02-D01-T05/A2/validate.py
openspec validate place-project-models-and-assign-assets --strict
openspec validate --all --strict
```

**产物**　[配置](../../../../build/I02-D01-T05/A2/configure.log)、[编译](../../../../build/I02-D01-T05/A2/app.log)、[末次增量](../../../../build/I02-D01-T05/A2/line-wrap.log)、[安装](../../../../build/I02-D01-T05/A2/installR.log)。末次只在 GlfwPlatform.cpp 内折行，编译前后词元相同。逐字节比对该 obj 和 exe，差异仅在 COFF 及 PE 调试目录时间戳。[复验汇总](../../../../build/I02-D01-T05/A2/validate.log)列出偏移。初版 exe 为 `4566779ba7dbf890124822348ac9c68e13819f0cd9eb9859abfd9f45d76bbae3`，末次构建与搬移 exe 均为 `159ac44e41fa40dc37b94a1216fb20ea79313bf5e8209e4b87b5e14127adf97d`。末次搬移版已实跑两端点选回归。其余交互和诊断以这次等价性为复用依据，分别保留原程序与原回执。

**回归与限制**　Windows x64、VS 2022、MSVC 19.44.35228、静态 Release、RTX 4080 Laptop、621.01。五组正式窗口共 72 张 1280 × 720、96 DPI 客户区图，逐图校验 RGB 摘要及关键区域，退出均为 0。两端[领域与会话](../../../../build/I02-D01-T05/A2/cpu.cpp)各 169 项断言通过。两端各重跑 Forward、抖动、透视、失败前缀及旧命中、旧背景和新点击共 14 组，核对 44 个有效世界点，旧点和失效选择均未交付。另按 CR 分别检查构建、临界组与地面距离。

受控检查分别使用实际 ImGui 字段、界面准备和隐藏窗口。跨页同时在途的拒因用实际 Inspector 输出文本核对，未在正式窗口人为拖慢解码。当前未重跑全部 A1 矩阵，特别是热重载、缺包、原版大模型和全部并发交错。未测其它设备、Debug、跨屏 DPI、真机丢失和系统耗尽，不作性能结论。A2 的独立结论与双签留给 B。

<a id="a1-inputs"></a>
### A1 · 输入与复现

- 工作区有 45 个跟踪文件修改，其中 38 个产品与构建输入、7 个说明及交接文件。见[未暂存差异](../../../../build/I02-D01-T05/unstaged.patch)，[暂存差异](../../../../build/I02-D01-T05/staged.patch)为空。原提案的迭代入口、计划与 change 也计入候选。未跟踪 18 个，含以下 7 个第一方输入和本 change 的 11 个文件（含 `.openspec.yaml`）。无其它任务改动。审查要包括未跟踪文件。
- [AssetUse.hpp](../../../../Editor/Panels/AssetUse.hpp)、[AssetUse.cpp](../../../../Editor/Panels/AssetUse.cpp)、[PlacementProbe.hpp](../../../../Editor/Viewport/PlacementProbe.hpp)、[PlacementProbe.cpp](../../../../Editor/Viewport/PlacementProbe.cpp)、[取样接口](../../../../Engine/Shader/Interface/PlacementSample.json)、[程序声明](../../../../Shaders/Passes/EditorOverlay/PlacementSample.json)、[片元程序](../../../../Shaders/Passes/EditorOverlay/PlacementSample.frag)。
- 根目录运行 `python -X utf8 -B build/I02-D01-T05/candidate.py` 只读比对基准、差异、未跟踪内容、[A1 定版副本](../../../../build/I02-D01-T05/A1/)、样本与回执。B 写入前检查。写入后按原编号和清单比较变更，保留原件。45 个产品与构建输入按相对路径及 SHA-256 汇总为 `f19fbba2d6e32148855757995dafffea20206f40db6c2c2bf46cda0a9b971a58`。文件清单以仓库根为基准，限定本次材料，生成物仅作身份核对。
- `build/I02-D01-T05/` 下 product 与搬移安装版的 Release exe 均为 `662303dca680ea20916b2379d3f5883abb9b6d43d2545c9917c7570c4733cdd5`。独立 clean 树另列。实际窗口由 [play.py](../../../../build/I02-D01-T05/play.py) 操作，命令、程序哈希、输入顺序、窗口坐标与退出见各组 actions.json。自检夹具和注入程序仅在本机 build 内，不进入正式构建。
- **A1 原命令漏写静态 CRT，保留供 CR-008 追溯。重建请使用 [A2 命令](#a2-build)，勿复用已有 B1 目录。** 以下为原交接文字。若独立重建，请用新空目录，保留 A1。按[安装检查](../../../../Docs/Build.md#scene-files)从无关目录运行，项目可用已登记的 `甲 项目` 和 `乙 项目` 副本。下列命令对应 A 的构建配置，测试目录和安装前缀已分开。

```powershell
cmake -S . -B build/I02-D01-T05/B1 -G "Visual Studio 17 2022" -A x64
cmake --build build/I02-D01-T05/B1 --config Release --target Physara --parallel 10 -- /nr:false
cmake --install build/I02-D01-T05/B1 --config Release --prefix build/I02-D01-T05/B1-install
python -X utf8 -B build/I02-D01-T05/validate.py
openspec validate place-project-models-and-assign-assets --strict
openspec validate --all --strict
```

<a id="a1-checks"></a>
### A1 · 首审入口与限制

| 入口与直接消费者 | 本次实跑与优先反证 |
|---|---|
| [只读列表](../../../../Engine/Asset/AssetManager.cpp) → [目录](../../../../Editor/Panels/DirectoryView.cpp) → [手势](../../../../Editor/Panels/AssetUse.cpp) → [导入](../../../../Editor/Session/SceneImport.cpp) → [实例](../../../../Engine/Scene/Scene.cpp) | [169 项](../../../../build/I02-D01-T05/cpu.cpp)分别在 GL/Vulkan 会话执行。可用 [Choose.gltf](../../../../build/I02-D01-T05/VK4/names.png) 对照重排、显式零、缓存命中、依赖单变与取消迟到。注意不同窗口的选项、按住时反馈替换、手势等待与旧选择。 |
| [会话](../../../../Editor/Session/EditorSession.cpp) → [主路](../../../../Engine/Renderer/Paths/Forward.cpp) → [取样](../../../../Engine/Renderer/Materials/StaticGpu.cpp) → [提交](../../../../Runtime/Frame.cpp) → [查询](../../../../Runtime/PickReadbacks.cpp) → [反投影](../../../../Editor/Viewport/PlacementProbe.cpp) | [脚本核对](../../../../build/I02-D01-T05/validate.py)及 [GL 旧命中](../../../../build/I02-D01-T05/order-opengl-hit/receipt.log)、[VK 旧背景](../../../../build/I02-D01-T05/order-vulkan-bg/receipt.log)、[新点击](../../../../build/I02-D01-T05/order-vulkan-newer/receipt.log)、[抖动](../../../../build/I02-D01-T05/probe4-vulkan-jitter/receipt.log)、[专属拒绝](../../../../build/I02-D01-T05/probe4-opengl-budget/receipt.log)、[热重载](../../../../build/I02-D01-T05/probe4-vulkan-hot/receipt.log)。复查程序代、映射与安全图票据，区分已发复制与获准交付。 |
| [面板](../../../../Editor/Panels/PhysicalInspector.cpp) → [来源编辑](../../../../Editor/Commands/PhysicalEdits.cpp) → [材质](../../../../Engine/Scene/SceneMaterial.cpp)、历史与文档 → 实际受光帧 | [GL4](../../../../build/I02-D01-T05/GL4/actions.json)、[VK4](../../../../build/I02-D01-T05/VK4/actions.json)、[Narrow4](../../../../build/I02-D01-T05/Narrow4/actions.json)、[Dev4](../../../../build/I02-D01-T05/Dev4/actions.json)。优先试等待时删除与重放、改采样、跨类型取代和卸载抑制。对照[落点](../../../../build/I02-D01-T05/VK4/drag.png)、[旋转](../../../../build/I02-D01-T05/VK4/rotated.png)、[错投](../../../../build/I02-D01-T05/VK4/wrong.png)、[像素差异](../../../../build/I02-D01-T05/compare.log)。 |

仅复用以前的夹具和诊断方法，结论取自当前候选。正式窗口未人为撞上传限额，临界组与时序组使用独立诊断驱动。显式清空选择后旧临界样本余 10 B，新根自动选中时同一输入超限，开关卡片两侧结论一致。原版 Camera 和 Gallinera Table 均有根，主图显示上传失败与旧图。完整出图按计划留给 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。未测其它设备、Debug、跨屏 DPI、真机丢失和系统耗尽，目录极限、并发离屏与换根等未逐项注入，详见 [A 自检范围](tasks.md#a1-d01)。未作性能结论。

<a id="b1"></a>
### B1 · 独立首审与证据

**输入与环境**　写入前从仓库根执行 `python -X utf8 -B build/I02-D01-T05/candidate.py` 和同目录的 `validate.py`。分支、提交、空暂存区、45 个跟踪修改、18 个未跟踪文件、定版副本与 A1 一致。清单 SHA-256 为 `e3b5e69fe8064ad1580f7077b4ae72bf905029b7caab9285f2c76f27edc7712d`。Windows x64 10.0.26300，VS 2022，MSVC 19.44.35228，Release，RTX 4080 Laptop，驱动 621.01。产品实跑用上述搬移 exe。独立用例以 [B1 编译脚本](../../../../build/I02-D01-T05/B1/compile.ps1)链接 product 的静态 Release 库。A1 的示例配置命令缺项见 CR-008，B1 目录已存首审证据，后续构建另用空目录。

| 核对方式 | 证据与结果 |
|---|---|
| B 实跑正式编辑器 | 从无关目录、隔离的本机配置启动。1280 × 720，96 DPI。[乙项目 GL](../../../../build/I02-D01-T05/B1Guard/actions.json)、[甲项目 Vulkan](../../../../build/I02-D01-T05/B1Aim/actions.json)和[重排副本 Vulkan](../../../../build/I02-D01-T05/B1Replay/actions.json)共 23 张客户区图，三组退出 0。点选取消、明确放置、层级、场景选择、刷新重建、拒绝和撤销见 CR-001、002。早先一次重排试跑在退出确认框超时，使用完整重跑记录。 |
| B 重跑 A1 已登记的诊断程序 | [十组重放](../../../../build/I02-D01-T05/B1/replay.py)使用原 test4、order-host、sample 和 order-project，隐藏窗口 960 × 672。两端各跑 late、jitter、hit、bg 和 newer，均正常退出。[GL 失败复制](../../../../build/I02-D01-T05/B1/opengl-late/receipt.log)票据 17，[VK 失败复制](../../../../build/I02-D01-T05/B1/vulkan-late/receipt.log)票据 0，均未交付失败点。四组各交回 8 个新结果，区分深度零表面和无覆盖。延迟五轮后[旧命中](../../../../build/I02-D01-T05/B1/opengl-hit/receipt.log)与[旧背景](../../../../build/I02-D01-T05/B1/vulkan-bg/receipt.log)未抢回新根，[较新点击](../../../../build/I02-D01-T05/B1/vulkan-newer/receipt.log)阻止自动选择。映射 3 退役后旧点失效，恢复为 4。另用独立透视场景检验网格边界，见 CR-007。 |
| B 独立构造反例 | [来源与指派](../../../../build/I02-D01-T05/B1/checks.log)、[相邻槽释放](../../../../build/I02-D01-T05/B1/drop.log)、[双目录预览](../../../../build/I02-D01-T05/B1/icons.log)分别覆盖请求替代、输入批次、同图多处绘制。拖放用实际 ImGui 输入与固定标题矩形。图标用隐藏 GL 窗口和实际选择器，受控顺延后检查 UI 准备的顶点。均在 build 内独立副本执行，未修改正式程序。 |
| 核验后复用 A1 | 复算两端 26 组取样的回执与 98 个有效点，核对缺包、热重载、额度、空闲与取消、T04 临界对照、两端各 169 项检查终态和四组窗口记录。抽查[两种源几何](../../../../build/I02-D01-T05/VK4/twogrid.png)、[拖动](../../../../build/I02-D01-T05/VK4/drag.png)、[旋转](../../../../build/I02-D01-T05/VK4/rotated.png)、[错投](../../../../build/I02-D01-T05/VK4/wrong.png)及[受光回执](../../../../build/I02-D01-T05/VK4/envApplied.png)。独立复算相同的 468 × 350 区域，GL 和 VK 的 PNG 换 JPEG 分别改变 236 和 246 像素，撤销后均为 0。乙的两份 EXR 同内容，依据路径和票据判断。以上复用部分未由 B 逐项重新操作。 |

**范围与限制**　按计划、架构、主规格及七份增量核对。D01 的开发版默认项目、原版 Camera 和 Gallinera Table 以 A1 记录核验浏览、根和真实上传失败，完整出图及保存重开属于 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。B 未另做完整产品重编和安装，未覆盖其它设备、Debug、跨屏缩放、真机丢失、系统耗尽和同时换项目与离屏提交的全部交错。受控驱动的注入点和正式交互分别记录。未作性能结论。

<a id="问题与整改"></a>
## 审查发现与整改

以下位置以 A1 为准，B 注释会移动行号。复现项目均为本地测试副本，不改仓库素材。

### CR-001 [P1] 视口点选取消时，同一次点击仍能隐藏灯或改选实体

- 位置与依据　[AssetUse::Aim](../../../../Editor/Panels/AssetUse.cpp#L477) 在画布外遇到按下只做 Cancel。[Workspace::Draw](../../../../Editor/Panels/WorkspaceLayout.cpp#L315) 此前已把按下交给各面板。[会话](../../../../Editor/Session/EditorSession.cpp#L1219) 的 `usingAsset` 只挡后续路由，未撤销[层级](../../../../Editor/Panels/Hierarchy.cpp#L378)已取得的激活，松开仍可[提交层级命令](../../../../Editor/Session/EditorSession.cpp#L1374)。违反[单一动作归属及取消](specs/editor-session-input/spec.md)和[输入设计](design.md#actions)。
- 触发与影响　搬移版 [OpenGL 乙项目](../../../../build/I02-D01-T05/B1Guard/actions.json)打开参考场景，选 Directional 96 lux，从 File 选 Models/Small.gltf 并点 Pick in viewport。[正常 Surface](../../../../build/I02-D01-T05/B1Guard/point.png) 后移到[层级 Visible](../../../../build/I02-D01-T05/B1Guard/aim.png)，按下并松开。模型未创建，灯变为 [off，文档变脏](../../../../build/I02-D01-T05/B1Guard/leaked.png)，一次[撤销恢复](../../../../build/I02-D01-T05/B1Guard/undo.png)。[Vulkan 甲项目](../../../../build/I02-D01-T05/B1Aim/actions.json) 在准备旧图期间按另一行也从[原灯](../../../../build/I02-D01-T05/B1Aim/point.png)切到[另一根](../../../../build/I02-D01-T05/B1Aim/after.png)。
- 修正预期与复验　让点选手势独占确认或取消这次按下及配对释放，涵盖同批、跨帧和 Esc 后松手。对可见性、行选择、浮窗及底层控件重试，原选择、属性、历史和镜头须保持。新的独立点击仍可编辑，重新定位到 (504,249) 应只[创建并选中新根](../../../../build/I02-D01-T05/B1Guard/placed.png)一次。
- [x] A 已整改并自检
- A 修正与证据　成立。原路由只能拦住布局后的事件。现在 [GlfwPlatform](../../../../Editor/ImGui/GlfwPlatform.cpp) 在 NewFrame 前移除点选独占的主键边沿，宿主仍按原按下坐标确认，ImGui 未收到按下也不会补出后续释放。实跑 [GL](../../../../build/I02-D01-T05/A2/GLFinal/actions.json) 和 [Vulkan](../../../../build/I02-D01-T05/A2/VKFinal/actions.json)，覆盖分批按下和松开、连续投递、按住后 Esc、菜单、Visible 和旧图时点另一行。[取消](../../../../build/I02-D01-T05/A2/GLFinal/after.png)仍为 96 lux 且文档干净，[独立点击](../../../../build/I02-D01-T05/A2/GLFinal/fresh.png)可关闭灯并撤销。重新在 (504,249) [放置](../../../../build/I02-D01-T05/A2/VKFinal/placed.png)只增加一个 Small，根为 (−0.791489, 0.985836, 0.577485) m。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[GL 乙项目](../../../../build/I02-D01-T05/B2/GLPoint/actions.json)从只读旧图点 Visible，[VK 甲项目](../../../../build/I02-D01-T05/B2/VKPoint/actions.json)从 [Surface](../../../../build/I02-D01-T05/B2/VKPoint/point.png) 点同一处。分帧按放、另一行连续按放、按住再 Esc 均保留原灯、96 lux 和干净文档。[下一次点击](../../../../build/I02-D01-T05/B2/VKPoint/fresh.png)才关灯，撤销恢复。两端在 (504,249) 只建一个 Small，根为 (−0.791489, 0.985836, 0.577485) m，[乙为 Second mesh](../../../../build/I02-D01-T05/B2/GLPoint/placed.png)，[甲为 First mesh](../../../../build/I02-D01-T05/B2/VKPoint/placed.png)，撤销后由 13 回到 12 个候选。核对布局前主键归属和宿主坐标。

### CR-002 [P1] 按旧列表选择的 scene 可经刷新重建成重排后的另一项

- 位置与依据　[AssetBrowser::Handle](../../../../Editor/Session/AssetBrowser.cpp#L603) 记录目标和编号，[Advance](../../../../Editor/Session/AssetBrowser.cpp#L693) 只比编号，随后检查的是新候选与磁盘。未像[卡片](../../../../Editor/ImGui/AssetThumbnails.cpp#L442)和[普通实例化](../../../../Editor/Session/SceneImport.cpp#L102)那样核对列表的 `inspected` 与实际主文件。见[旧列表退役](specs/static-gltf-import/spec.md)、[来源选择](design.md#source-scenes)及[整组重建](../../../specs/static-scene/spec.md#requirement-replace-a-conflicted-model-group-through-explicit-reinstantiation)。
- 触发与影响　[Vulkan 实跑](../../../../build/I02-D01-T05/B1Replay/actions.json)中双击 Choose.gltf，按[列表](../../../../build/I02-D01-T05/B1Replay/source.png)选 0 Left panel，得到 [Drag target](../../../../build/I02-D01-T05/B1Replay/open.png)。只交换主文件 scenes[0] 与 scenes[1]，点击 Refresh source。卡片已[要求重选](../../../../build/I02-D01-T05/B1Replay/stale.png)，仍可 Prepare reinstantiation，弹出的[影响列表](../../../../build/I02-D01-T05/B1Replay/affected.png)只列旧实体。未重选 scene，明确点 Confirm reinstantiation 后整组变为 [Choice B](../../../../build/I02-D01-T05/B1Replay/adopted.png)。同一选择再双击却[拒绝](../../../../build/I02-D01-T05/B1Replay/reject.png)。[撤销](../../../../build/I02-D01-T05/B1Replay/rolled.png)能恢复。这需要用户确认重建，但确认时没有核对替代项的身份，旧编号能作用于整组实例。
- 修正预期与复验　允许正式刷新读取新版本。由列表派生且已知主文件失配的候选，在重新核对来源前不得沿旧编号采用或重建，旧确认不得复活。复跑以上次序，复查新列表后明确选中再走整组操作，覆盖取消与撤销。对照无列表的手填编号、默认登记以及只改外部依赖且主文件未变的合法采用。
- [x] A 已整改并自检
- A 修正与证据　成立。新版本仍可发布，[AssetBrowser](../../../../Editor/Session/AssetBrowser.cpp) 在调用 Plan 之前核对候选自持的列表指纹与实际首项输入，失配即结束候选，旧确认不再有效。[Vulkan 重排](../../../../build/I02-D01-T05/A2/VKReplay/actions.json)得到[失配提示](../../../../build/I02-D01-T05/A2/VKReplay/stale.png)，[旧根保留](../../../../build/I02-D01-T05/A2/VKReplay/blocked.png)。[重选 0 Right panel](../../../../build/I02-D01-T05/A2/VKReplay/reordered.png)后重新刷新并明确确认才得到 [Choice B](../../../../build/I02-D01-T05/A2/VKReplay/adopted.png)，一次[撤销](../../../../build/I02-D01-T05/A2/VKReplay/rolled.png)恢复 Drag target。[领域用例](../../../../build/I02-D01-T05/A2/checks.cpp)另验手填编号、取消、旧确认、默认登记与只替换依赖，采用准备回执在该用例中受控提供。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[Vulkan 重放](../../../../build/I02-D01-T05/B2/VKSwap/actions.json)选 0 Left panel 后只交换主文件两项。刷新得到 CPU 版本 2，[提示重选](../../../../build/I02-D01-T05/B2/VKSwap/reason.png)，未开放重建，旧子树和视口不变。明确[重选 0 Right panel](../../../../build/I02-D01-T05/B2/VKSwap/reordered.png)再确认才出现 [Choice B](../../../../build/I02-D01-T05/B2/VKSwap/adopted.png)，一次[撤销](../../../../build/I02-D01-T05/B2/VKSwap/rolled.png)恢复原子树和画面。[另验](../../../../build/I02-D01-T05/B2/report.log)旧确认、普通放置、手填编号、取消和仅依赖变化。保留建组前核对列表指纹的说明。

### CR-003 [P2] 已知与材质冲突的槽会挤掉合法的待指派请求

- 位置与依据　[对象页](../../../../Editor/Panels/PhysicalInspector.cpp#L946) 在已有活动各向异性时仍允许清漆强度图。[PhysicalEdits::Begin](../../../../Editor/Commands/PhysicalEdits.cpp#L303) 取得共享请求便 Reset，直到 Advance 写入才由 [ValidateOverride](../../../../Engine/Scene/SceneMaterial.cpp#L379) 拒绝此组合。见[只允许合格替代](specs/editor-domain-edits/spec.md#requirement-assign-project-images-to-the-intended-material-slot-or-world)与[指派设计](design.md#bindings)。
- 触发与影响　[独立 Release 用例](../../../../build/I02-D01-T05/B1/checks.cpp)在 Small.gltf 的 Primitive 0 先装入有效法线图，设各向异性强度 0.5。让 World 的 Range.exr 等待，再向 Clearcoat 强度槽确认已就绪的 Pattern.png。此时组合必然冲突，与加载结果无关。[回执](../../../../build/I02-D01-T05/B1/checks.log)中操作 2 被 3 取代，随后 3 报组合冲突，2 虽已 CPU 就绪仍未提交，净编辑为 0。独立的合法请求丢失。
- 修正预期与复验　指派前按有效配方判定目标可接收性，拖放、选择器和路径一致。在撤回旧请求前拦下已知冲突，保留完成时的复验。以上时序应只应用一次原 EXR，清漆槽与其它实例不变。另测去掉冲突后合法取代成功、撤销一步和非法路径保留原操作。无需为尚未知的解码结果增加第二份长期候选。
- [x] A 已整改并自检
- A 修正与证据　成立。旧实现在取得请求后才验配方。现在 [SceneMaterial](../../../../Engine/Scene/SceneMaterial.cpp) 共享组合判定，布局检查声明，确认时另查新增切线框架，再决定能否替换旧操作。合入时仍对完整图像和最新覆盖复验。[回执](../../../../build/I02-D01-T05/A2/checks.log)显示各向异性 0.5 时原 World 操作 2 不变，EXR 完成一次编辑，清漆未写入。[实际拖入](../../../../build/I02-D01-T05/A2/GLGuard/coat.png)和[展开槽](../../../../build/I02-D01-T05/A2/GLGuard/disabled.png)可见拒因，选择器禁用，路径框不提交。解除冲突后[可合法指派](../../../../build/I02-D01-T05/A2/GLGuard/coatValue.png)，一步撤销。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[Release 实跑](../../../../build/I02-D01-T05/B2/report.log)中有效法线加各向异性 0.5 时，清漆强度图未抢占 World 操作 2，Range.exr 只产生一笔编辑。解除冲突可合法取代并撤销。另用 NoUV.gltf 确认拒绝 23 不取代 22。复查对象页、手输、拖放和提交复验共用的组合规则，补明三个阶段各检查什么。

### CR-004 [P2] 新指派的准入拒因归到了另一笔在途操作

- 位置与依据　[PhysicalEdits::Begin 的 reject 分支](../../../../Editor/Commands/PhysicalEdits.cpp#L310) 在旧候选存在时只写旧 `m_Status.reason`，丢弃新目标和路径。[DrawResourceStatus](../../../../Editor/Panels/PhysicalInspector.cpp#L1165) 按旧类型和阶段展示，[对象路径框](../../../../Editor/Panels/ObjectFields.cpp#L974)也取不到新目标的失败。与[拒绝反馈须独立](design.md#bindings)、[拒绝时给出目标和原因](specs/editor-domain-edits/spec.md)不符。
- 触发与影响　在 World 的 Range.exr 等待时，给对象基色槽确认 `Assets/Editor/tool.png`。[独立调用 PhysicalEdits 实测](../../../../build/I02-D01-T05/B1/checks.log)保住操作 4，但目标仍是 World，路径仍为 Range.exr，拒因却要求选择 Textures 图像。旧操作完成后阶段为 Applied，界面不再显示此原因。若完成早于下一次布局，用户没有机会从新槽核对失败。
- 修正预期与复验　独立保留被拒尝试的目标、路径摘要和原因，不修改原操作的身份、进度和取消资格。双向交叉测试 EXR 与槽，分别让旧操作继续等待、下一轮即成功、失败或取消。新拒因须能查到且不会混入旧回执，只有合法净变化写历史。
- [x] A 已整改并自检
- A 修正与证据　成立。保留唯一加载候选，另用有界的 SourceRejection 保存被拒尝试的操作号、目标、路径和原因。旧操作的阶段、路径、原因及取消资格独立。ObjectFields 按原槽显示，Inspector 按拒绝目标分到 Object 或 World。下一次受理或重置文档时清除。[实测 Inspector](../../../../build/I02-D01-T05/A2/report.cpp)双向交错旧操作等待、应用、取消和解码失败，[12 次页面文本核对](../../../../build/I02-D01-T05/A2/report.log)均可读到对应的新拒因且原回执未串入，历史只增加合法净修改。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[实际 Inspector 用例](../../../../build/I02-D01-T05/B2/report.cpp)双向交错 World 与基色槽，旧请求等待到成功、取消或失败，共 12 次配对核对两页。新目标、路径与拒因均独立可见。追加在同一 World 目标拒绝 PNG，拒绝 24 与加载 22 分离，取消未写历史，再次合法请求清掉旧提示并可撤销。见[文本回执](../../../../build/I02-D01-T05/B2/report.log)。已说明原操作与最近拒绝的寿命及字段显示顺序。

### CR-005 [P2] 从相邻可用槽移入目标并在同一批松开时，合法投放被取消

- 位置与依据　[AssetUse::Field](../../../../Editor/Panels/AssetUse.cpp#L421) 把有释放事件的所有情况都纳入旧悬停目标比较，即使光标确已移动且两个控件始终未变。[Finish](../../../../Editor/Panels/AssetUse.cpp#L557) 先取消再检查投放，连提示也一并清掉。对照[按实际确认位置投放](specs/editor-session-input/spec.md)及[手势归属](design.md#actions)。
- 触发与影响　[固定布局用例](../../../../build/I02-D01-T05/B1/drop.cpp)使用实际目录和 A1 的 Drag、Field、Finish，同一 Primitive 的两个可用槽标题固定在 y=200 和 226。拖 Pattern.png 经过基色槽 (320,210)，下一批移动并在金属粗糙度槽 (320,236) 松开。[模式 0](../../../../build/I02-D01-T05/B1/drop.log)结束手势却无指派意图。模式 1 仅在目标多停一帧，模式 2 不经过前槽，均交出槽 1。模式 3 在原处释放交出槽 0。结果受帧间隔影响。
- 修正预期与复验　区分主动跨槽移动和旧目标在原处被替换，按释放事件处实际可见且身份有效的控件结算。上述前三组均只交出槽 1，第四组只交出槽 0。再测悬停期间真实的换版、换 Primitive、滚动重排、浮窗遮挡和释放后继续移动光标，防止旧输入改投。
- [x] A 已整改并自检
- A 修正与证据　成立。按[实际接收槽](../../../../Editor/Panels/AssetUse.cpp)分别记录上帧目标、绑定版本、可用性和位置。释放处与本槽先前状态匹配即可跨槽，不再要求先悬停一帧。[十组实际 ImGui 输入](../../../../build/I02-D01-T05/A2/drop.cpp)的[结果](../../../../build/I02-D01-T05/A2/drop.log)前四组依次为 1、1、1、0。换版、换 Primitive、重排、遮挡和目标槽换版均未改投。释放后批末指针移回基色仍只交给槽 1。正式窗口另核对[金属粗糙度槽](../../../../build/I02-D01-T05/A2/GLGuard/assigned.png)。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[固定布局实跑](../../../../build/I02-D01-T05/B2/drop.log)共 15 组。跨槽同批释放、多停一帧、直接到目标均交槽 1，原处交槽 0。换版、换 Primitive、重排、遮挡均未改投，释放后移动仍交槽 1。新增原先禁用、未绘制、目标身份变化及 Esc 同批均无意图，只有相邻槽换版仍能交槽 1。补明逐槽登记与相邻帧比较条件。

### CR-006 [P2] 底栏和模型选择器共用缩略图时，顺延上传会漏掉底栏图标

- 位置与依据　[两处目录的 DrawEntry](../../../../Editor/Panels/DirectoryView.cpp#L662) 都写入同一份 [modelFallback](../../../../Editor/ImGui/AssetThumbnails.cpp#L519)。同版本、同选项和尺寸命中同一缓存，后绘制的行覆盖前一行的列表和顶点位置。[AppendGeometry](../../../../Editor/ImGui/UiRenderer.cpp#L462) 遇到异列表直接跳过。原有[单行假设](../../../../Editor/ImGui/AssetThumbnails.hpp#L34)已失效。见[预算受限时仍显示可用的模型图标](../../../specs/editor-asset-browser/spec.md#L220)。
- 触发与影响　[OpenGL 诊断](../../../../build/I02-D01-T05/B1/icons.cpp)在甲项目副本将 Small.gltf 另存为 A.gltf 以保证两窗首屏可见。用默认 scene 加载，底栏列表与 File 模型选择器同显，在首次上传前置本帧顺延标志，走实际 UiRenderer::Prepare。[准备结果](../../../../build/I02-D01-T05/B1/icons.log)显示 Mesh 图集可用，单窗替换 1/1。双窗只有选择器 (735,492) 替换成功，底栏 (184,65) 的图像命令被跳过，余下名称与类型。未影响模型数据。
- 修正预期与复验　像素与上传继续按键复用，按每个可见绘制位置保留独立、受限的备用图标。复验同键两窗应替换 2/2，关闭选择器后 1/1。对照不同大小、不同 scene、图集不可用和下轮恢复，确认几何与上传额度、裁剪和源身份不变。
- [x] A 已整改并自检
- A 修正与证据　成立。每键共享像素与上传，按底栏与选择器各一处保存备用矩形。UiTextures 合并图集需求，UiRenderer 按原列表匹配并复验四角。受控顺延下 [GL](../../../../build/I02-D01-T05/A2/icons-opengl.log) 和 [VK](../../../../build/I02-D01-T05/A2/icons-vulkan.log) 均为单窗 1/1、双窗 2/2、关闭后 1/1。另查无备用图、仅一处可用、恢复原图、[异尺寸和不同 scene](../../../../build/I02-D01-T05/A2/variants.log)。重新编译 T04 临界驱动，GL [余 10 B](../../../../build/I02-D01-T05/A2/rowsHoverClearshot-card/receipt.log) 和[余 68 B](../../../../build/I02-D01-T05/A2/rowsHoverSelectedshot-card/receipt.log)均顺延后保住主图，[Vulkan](../../../../build/I02-D01-T05/A2/rowsHoverVkshot-card/receipt.log)直接通过。三对各 7 帧，截图均只录制一次。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[GL](../../../../build/I02-D01-T05/B2/icons-opengl.log) 和 [VK](../../../../build/I02-D01-T05/B2/icons-vulkan.log) 受控顺延，单窗、双窗、关窗的实际几何替换均为 1/1、2/2、1/1。两处图集都缺时替换 0/2，分别去掉任一处时只替换另一处，恢复上传后使用原图。[两种尺寸](../../../../build/I02-D01-T05/B2/variants-opengl.log)和[两个源 scene](../../../../build/I02-D01-T05/B2/variants-vulkan.log)保持三份独立预览。核对并补明备用矩形的借用、排列和列表归属。

### CR-007 [P2] 透视相机的地面距离从眼点计，能看见网格的位置仍可能无法放置

- 位置与依据　[PlacementProbe::Resolve](../../../../Editor/Viewport/PlacementProbe.cpp#L28) 对 [RayAt](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L252) 返回的射线直接检查距离小于 1000 m。透视射线从眼点开始，正交射线和[网格](../../../../Shaders/Passes/EditorOverlay/Overlay.frag#L34)从近面开始。同一距离阈值作用在不同起点。见[定位设计第 3 步](design.md#point)与[可靠背景交点](specs/editor-viewport-output/spec.md)。
- 触发与影响　[独立夹具](../../../../build/I02-D01-T05/B1/ground.py)的相机从 (100,1050,0) m 竖直向下，yfov 为 0.1 rad，近远面为 900 和 1400 m。UV (0.5,0.8) 的背景射线与 y=0 交于约 (100,0,31.52628) m，视深 1050 m 在裁剪范围内。沿射线离近面约 150.07 m，离眼点约 1050.47 m。匹配配置的 [GL 窗口](../../../../build/I02-D01-T05/B1/ground/opengl-eye1050near900-shot/Physara/Screenshots/FrameOutput-17986501261541948-37208-3.png)可见网格，[干净视口](../../../../build/I02-D01-T05/B1/ground/opengl-eye1050near900-shot/Physara/Screenshots/ViewOutput-17986501250876487-37208-1.png)无几何。另轮 [GL](../../../../build/I02-D01-T05/B1/ground/opengl-eye1050near900/receipt.log) 和 [Vulkan](../../../../build/I02-D01-T05/B1/ground/vulkan-eye1050near900/receipt.log) 都读到无覆盖，却报 Ground outside the usable view。仅把眼高改为 [950 m](../../../../build/I02-D01-T05/B1/ground/opengl-eye950near900/receipt.log) 就能返回 Ground。
- 修正预期与复验　放置应沿用网格从近面起算的稳定射线距离，保留独立的前向、平行和裁剪校验。确认上述两种高度都能命中且重投影正确。把 1050 m 组的近平面改回 [0.1 m](../../../../build/I02-D01-T05/B1/ground/opengl-eye1050near0.1/receipt.log) 应仍超距。覆盖斜射、正交、地平线、近面前交点及叠加关闭，不改变其它射线消费者。
- [x] A 已整改并自检
- A 修正与证据　成立。[PlacementProbe](../../../../Editor/Viewport/PlacementProbe.cpp) 仅对透视射线按前向分量将起点移至近面。正交起点、RayAt 及其余消费者不变，保留平行、前向、距离和裁剪检查。[两端各五组、每组两条斜射线](../../../../build/I02-D01-T05/A2/ground.log)，近面 900 m 时眼高 950 和 1050 m 均命中。后一组在 (0.5,0.8) 还原 (100,0,31.526276) m 并重投到原 UV。近面 0.1 m 超距、眼高 895 m 在近面前、1460 m 在远面后均拒绝。[正交平行对照](../../../../build/I02-D01-T05/A2/probe4-vulkan-forward/receipt.log)保持拒绝。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。[两端复跑](../../../../build/I02-D01-T05/B2/ground.log)各三组相机、每组两条射线。眼高 1050 m、近面 900 m 时还原 (100,0,31.526276) m 并重投到 (0.5,0.8)，近面 0.1 m 时超距。新增眼高 1899.4 m、远面 2400 m，同一画面从近面沿射线 999.85038 m 命中，1000.20053 m 拒绝。复用 A2 的近面前、远面后和正交平行对照。原注释已说明起点和斜距，未改 RayAt。

### CR-008 [P2] A1 交接的复现命令无法通过安装预检

- 位置与依据　[A1 重建命令](#a1-inputs)没有设置静态运行库。与[交审树](../../../../build/I02-D01-T05/product/CMakeCache.txt#L106)、[安装说明](../../../../Docs/Build.md#runtime-install)和[根工程安装条件](../../../../CMakeLists.txt#L36)不符。
- 触发与影响　B 用空目录分别按交接和安装说明配置。在本机 VS 2022 x64 下，前者的 [Release 安装脚本](../../../../build/I02-D01-T05/B1/configure-default/cmake_install.cmake#L90)把空属性与 MultiThreaded 比较，执行安装在[检查 CRT 时退出 1](../../../../build/I02-D01-T05/B1/default-install.log)。加上静态库参数的[对照](../../../../build/I02-D01-T05/B1/configure-static/cmake_install.cmake#L90)两侧均为 MultiThreaded。本次只比对配置和前置条件，A1 已登记的实际安装包身份和运行证据有效。
- 修正预期与复验　A 在下一轮交接给出与实际候选一致的配置命令，沿用构建说明的静态 CRT 参数和新空目录。核对配置缓存、Release 安装和搬移程序，保留现有安装约束。
- [x] A 已整改并自检
- A 修正与证据　成立。A1 示例确实漏写静态 CRT，保留原文和 B 的失败证据，复核改用 [A2 完整命令](#a2-build)。新空树的[缓存](../../../../build/I02-D01-T05/A2/product/CMakeCache.txt#L106)及[安装脚本](../../../../build/I02-D01-T05/A2/product/cmake_install.cmake#L90)确认 Release 使用 MultiThreaded。构建、安装、实际搬移及两端启动退出通过，搬移程序与构建程序 SHA-256 相同。未放宽安装条件。
- [x] B 已复核通过
- B 复核、回归与注释结论　通过。用 [A2 命令](#a2-build)从空树配置。[缓存](../../../../build/I02-D01-T05/B2/product/CMakeCache.txt#L106)与[安装检查](../../../../build/I02-D01-T05/B2/product/cmake_install.cmake#L90)均确认静态 Release。完成构建、安装、搬移，从无关目录启动搬移版 Vulkan，见 [B2 核对结果](../../../../build/I02-D01-T05/B2/results.log)。保留 A1 失败对照和原构建约束，未改 CMake。

## B 的注释覆盖

### B2 · 整改影响与补注

沿 B1 的 45 项全文核对结果复查 19 项整改差异，补读新增涉及的 9 份完整第一方文件，共覆盖本 T 的 54 项产品和构建输入。对照原消费者确认以下说明，未留待澄清的注释缺口。

| 模块 | 本轮核对与处理 |
|---|---|
| 输入与选择 | 通读 GlfwPlatform 头和实现，追到 EditorSession、Workspace 和 AssetUse。补注 BeginFrame 的调用时机、Field 的登记条件及 World 索引。保留队列分批、源 scene 指纹验证和放置距离的说明。 |
| 材质与反馈 | 通读 SceneMaterial 头和实现、ObjectFields.cpp，复查 PhysicalInspector、PhysicalEdits、Scene 校验和历史回放。补注初建 UV、组合预检、切线验证、真实提交和新旧请求反馈，修正薄膜有效性说明。 |
| UI 图像 | 通读 AssetThumbnails.hpp、UiTextures 头和实现、UiRenderer.cpp，沿 DirectoryView 到 Prepare、构图与退休核对。补注跨帧清空、首个空位和按列表查找的依据。保留像素上传、预算和失败恢复说明。 |

[B2 与 A2 的差异](../../../../build/I02-D01-T05/B2/from-A2.patch)中仅 9 个 C++ 文件调整注释，另有本单和 tasks 8.1。按 L0 比较非注释正文、行尾说明、宏、续行和指令，验证未改可执行逻辑。Shader、JSON、构建规则和运行资源沿用已核对版本。

### B1 · 首审原记录

| 文件或模块 | 职责与接口合同 | 流程、失败状态与剩余缺口 |
|---|---|---|
| Editor 面板及目录 | 通读 AssetPanel、AssetUse、DirectoryView、Workspace、WorkspaceLayout、WorkspaceFeedback、PhysicalInspector 与本轮对应头。补明目录结果借用期、独立选择器、手势各阶段、释放坐标及意图交接。 | 追到 ActionRouter、Hierarchy、ObjectFields、Viewport 和会话消费顺序。已有目录行激活与来源说明保留。取消和移动跨槽见 CR-001、005，整改后重查跨帧归属。 |
| Editor 会话、编辑与预览 | 通读 AssetBrowser、AssetThumbnails、EditorSession、SceneImport、SceneDocumentTypes、PhysicalEdits 及本轮对应头。补明原图与新取样、列表主文件身份、新根交付窗口、选择顺序与原绑定。 | 核对 EditHistory、场景读写、UiTextures、UiRenderer 及模型图标。状态拒因和替代按 A1 实际行为说明。CR-002 至 004、006 整改后应更新相应注释，尤其是原有唯一模型行的前提。 |
| Engine 资产和场景 | 通读 AssetManager、Scene 的源与头。补明同步列表读取、调用线程和容量、根在事务中的顺序与坐标单位。 | 保留实现中取消、缓存和原子修改说明。追查 glTF 容器与选项、SceneTransactions 的同源限制、SceneMaterial 的有效组合及历史重放。 |
| 主路与落点 | 通读 PlacementProbe、Picking、Forward、StaticGpu、ForwardShaderKeys、ForwardShaderPreparation 及本轮对应头。补充合成对、整数位型、生产相机、像素中心、独立程序槽与失败后的处理。 | 复查 CameraSnapshot、实际投影、透明后段及叠加网格。保留原程序预检与发布说明。CR-007 修正后需明确距离的起点。 |
| Runtime 与交付 | 通读 Frame、PickReadbacks、Resources、ProductVariants 及本轮对应头，三份 CMake、两个 JSON 和 PlacementSample.frag。补明读回分组、提交与交换独立、失败前缀和 Editor 构建职责。 | 保留现有片元覆盖、深度哨兵及生成安装说明。核对活动绑定、角色清单、覆盖签名、主循环轮询及随包加载。Shader、JSON、Engine 和 Runtime 构建规则均未改。CR-008 是交接命令缺项。 |

[B1 差异核对](../../../../build/I02-D01-T05/B1/verify.py)按 [A1 清单](../../../../build/I02-D01-T05/candidate.json)逐项校验原副本、两份补丁、764 份输入和 3166 份登记产物及回执。核对 173 张客户区图的 RGB 摘要。29 个文件仅调整 C++ 或 CMake 注释，逐段核对宏、续行、指令、行尾说明和非注释正文，未改产品行为。两棵独立空目录均完成 CMake 配置生成。B1 的 45 项产品与构建输入摘要为 `de0498ef57973e452a1242e77dd8f51719263a7208c9c3c14bdf4619b93f76c9`，见[首审清单](../../../../build/I02-D01-T05/B1/review-inputs.json)。执行程序和原始交接证据保持 A1 身份。

OpenSpec 本 change 及全量严格校验均通过，全量 58 项，0 失败。Git 暂存与未暂存差异检查通过，新增文件单独查尾空白。用 [B1 链接检查](../../../../build/I02-D01-T05/B1/links.py)按首审阶段核对七份增量、链接、任务勾选和八组未关闭项。

## B 的验收

<a id="b2-signoff"></a>
### B2 · 2026-12-31 复核签收

- 版本与正式问题处置　签收 [B2](#b2) 的 54 项产品与构建输入，SHA-256 为 `5852a80deae5d54f74cbb77f7e45d8276eed12c8445fdd43b35d250a0c2d2e49`。CR-001 至 CR-008 均由 A 整改、B 独立复核通过。2 项 P1、6 项 P2 全部关闭，无撤回、待补证或新增正式问题。
- 代码正确性　**已签收**。范围为 I02-D01-T05 的七份增量及直接受影响的消费者。实际操作、失败边界、回归与复用条件见 [B2 证据](#b2)及各 CR。该结论不代替 A 的最终验证及 D01 整体验收。
- 注释可读性　**已签收**。本 T 完整第一方文件的覆盖、补写和保留说明见上节，未改行为。签收后若产品或构建输入变化，由 A 保留现场并将影响范围交回复核。
- 交接　只新增 B 的八项复核勾选和 8.1。OpenSpec 本 change 及全量严格校验通过，58 项无失败。Git 暂存与未暂存差异检查通过，未跟踪文件另验行尾。交 A 按 9.1 至 9.3 核对、验证并留存签收记录。未改迭代状态或主规格，未归档，未暂存或提交。

### B1 · 首审原结论

- 版本与正式问题处置　B1 首审 A1，2 项 P1、6 项 P2 均开放。交 A 先处理取消穿透和旧 scene 重建，再处理指派、跨槽投放、双窗图标、地面距离及重建命令。逐项保留 B 注释和证据，记录新候选、正反例及回归后交维护者调度复核。
- 代码正确性与证据　**首审不通过**。有可重现的非预期编辑和来源错配，未签收本 T 或 D01。
- 注释可读性与未覆盖项　已完成本轮 45 个第一方产品与构建文件的全文核对及必要补注。上述未决行为随整改重新核对，首审不代替最终注释签收。

A 将最终验证记入 change tasks，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留存签收记录后复位。
