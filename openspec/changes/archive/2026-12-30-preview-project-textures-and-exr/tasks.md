# Tasks

[I02-D01-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03) · [T02 归档结果](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result) · [提案](proposal.md) · [设计](design.md)

2026-12-30 提案基线 `v2.0@92ecbb6e1d5832e004218863c06b8fbe1ac3e30b`。立项前工作区干净，无活动 change。本 change 单独承接 T03。维护者已另行授权 A 实施、自检并交 B 首审。下列各项由对应责任人取得证据后勾选。

复用[旧版资产生命周期检查](../2026-12-07-complete-editor-asset-lifecycle/tasks.md#a-local-verification)和 [T02](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#a-checks) 的 rows、切根、隐藏、上传退休和实际窗口方法。旧检查只证明当时的已加载预览与操作，未覆盖只读读取、用途、放大、独立 EV 和新增压力。按[验证要求](../../../../.agents/skills/physara-verification/SKILL.md)记录本次输入、程序、设备、原始回执与复用条件。同一有效操作可覆盖多项风险。新增夹具、测试、隔离设置、临时工程和证据只放在 `build/I02-D01-T03/`，不接入正式构建。仓库素材只读。

## 1. A · 准备可信像素，保留正式资产状态

- [x] 1.1 按[只读输入](specs/cpu-asset-publication/spec.md)和[读取设计](design.md#decode)复用项目根、名称规则、受控读取及解码，明确公开接口的线程、寿命和限额。用独立 PNG、JPEG 与相对及已标定 EXR 对照同字节正式导入，核对指纹、尺寸、行序、像素和标定。读取前后登记、正式请求与已固定版本不变。
- [x] 1.2 核对目录只提供名称的边界。用错误分类、工具图片、枚举后根或路径换向、损坏输入、超出编码范围及相邻字节上限测试 Release 拒绝。核对越界正文未解码，无部分发布或同名兜底。只读项目仍可用，预览失败后其它合法请求可完成。
- [x] 1.3 按[准入规则](design.md#sources)接入当前版本和未登记来源。让正式登记满时浏览其它图像，再让只读工作在途时发生显式 Load、源刷新、正式失败与取消。核对两个方向的额度、请求号、旧读者、错误和完成资格互不冒用。按实际接口变化更新[资产归属与图像用途](../../../../Docs/Architecture/Scene.md#asset-types)中长期有效的说明。
- [x] 1.4 只在卸载成功后阻止该来源自动恢复。用纹理和 EXR 对照未加载、已加载、卸载及用户重新加载。穿插过滤、滚出、清缓存、目录刷新、同根换文档、大小写别名和旧完成。核对真实登记已释放、无自动复活、敏感目录独立项不被合并。检查记录满时的可见退路、失败操作无误记及换根清理。

## 2. A · 生成可辨认的纹理和全景

- [x] 2.1 按[显示规则](design.md#display)实现按比例缩放、覆盖率滤波及棋盘底。用非方形顶行标记图、非整数缩放、单像素窄边与细条纹检查方向、四角和面积。等面积黑白缩为一个不透明像素时 sRGB 约 188。透明红与不透明绿混合后复合到已知底色，扣除底色应无红色贡献。用独立期望核对，保留实际像素与量化误差。
- [x] 2.2 对同一普通图片提供颜色和数据查看，标明显示用途。均匀不透明中灰 128 在颜色预览中应约 128，按线性数据查看时显示编码约 188。再用透明但 RGB 非零的图核对数据可见、通道顺序和源字节未改。切换前后未新建材质、登记或历史项。
- [x] 2.3 从 EXR 线性 HDR 输入生成完整全景并提供可复位的预览曝光。用[参考 EXR](../../../../Assets/README.md#forward-参考场景)与已知方向、超白、alpha、单位白的 2:1 夹具，核对相对与绝对标签。等面积的三个黑样本和一个值 4 的样本合成后，在 0 EV 下应与均匀 1 的结果相同。加 1 EV 与复位对照高光、极亮有限值和主 View 曝光，确认没有预先截白或二次映射。

## 3. A · 集成浏览、放大和有界调度

- [x] 3.1 按[浏览规格](specs/editor-asset-browser/spec.md)在列表与网格收集实际可见的图像需求。用混合类型、长名、同名目录和仅文字可见的行，检查名字与图标先出现，图片分批清晰，未加载模型、场景、目录和工具输入不启动解码。核对既有模型材质参考、无图标文字退路、筛选后无误卸载及场景仍可单次打开。
- [x] 3.2 接入当前来源的放大查看、用途切换、曝光和关闭。用大图中小图无法分辨的标记对照实际细节。实点列表、网格和窄窗，检查滚动、切页、弹层焦点、Esc、失焦、重排、换文档和旧按下释放。曝光变化或失败提示不移动操作，旧输入不穿透。反复展开、刷新与关闭后窗口数量稳定，回归 [T02 的详情槽与候选操作](../2026-12-30-browse-project-assets-and-open-scenes/review-signed.md#cr-003)。
- [x] 3.3 按[身份和调度](design.md#identity)区分同源不同用途、尺寸、曝光及目录与登记版本。让同一路径在缩图与放大间换内容，穿插刷新失败、部分结果、完整删除、修复和新结果先到。核对旧像素与旧失败不改写当前来源、同代命中复用、损坏项不逐帧重试，目录 Refresh 和 Refresh source 各自恢复对应来源。
- [x] 3.4 按[预览预算](design.md#budget)接入作业、缓存及 Resources 数值。用超过缓存项数的可见集合、连续缩放和 EV 拖动，记录接收、取消未退出、完成待取、占用峰值和真实释放。检查选中末项可推进、隐藏及全裁剪停止新工作、重显恢复。分别核对整图输入、待取结果、缓存、UI 与在途口径，不把局部退路归给主场景。
- [x] 3.5 在[随包指南](../../../../Runtime/Runtime.md#browse)写明浏览、放大、用途、EXR 复位、失败重试和显式卸载的例外。按写出的步骤完成一次未加载查看、一次失败恢复与一次主动重载，核对英文标签、来源、状态和实际内容。

## 4. A · 交付预览并验证两端实际消费

- [x] 4.1 实现[可选预览独立准入](design.md#upload)。分别让上传字节、托管驻留和纹理身份刚好够用及仅差一个请求，混合字体更新、预览与图标。检查受限项不建立临时身份，文件名和操作仍可用。释放额度后仅合格需求重试，必要请求或非法输入仍按原规则报告。同步受影响的[UI 所有权说明](../../../../Docs/Architecture/Output.md#imgui-renderer)。
- [x] 4.2 按[UI 增量](specs/editor-ui-rendering/spec.md)核对实际上传、裁剪、取消、失效、失败和有效交接。用可区分的旧图和新图交叉换代、卸载、复用槽、切根及退出。追踪当前请求、临时身份、实际采样、执行回执和提交完成。覆盖已发前缀的保活，禁止仅凭 CPU 缓存命中或一次退出成功推断 GPU 安全。
- [x] 4.3 依[构建说明](../../../../Docs/Build.md#developer-build)构建受影响正式目标。从无关目录启动开发版，并在[搬移后的 Release](../../../../Docs/Build.md#runtime-install)以默认 OpenGL 和显式 Vulkan 实际操作。含中文与空格的两个项目放置同名异内容图像，覆盖切换失败、成功和只读根。核对实际根、窗口、显示比例、裁剪、呈现、输出文件与用户指南。按实际影响更新[安装检查](../../../../Docs/Build.md#scene-files)。
- [x] 4.4 固定文档、布局、相机、曝光和输入，对照相同素材在 T02 与当前版本获得可辨内容的步骤和 Load 次数。用两端实际画面核对透明边、比例、细节和全景曝光。核对窗口合成含查看区域，匹配的 ViewOutput 与 SceneHDR 无 UI 混入，场景选择、历史、脏状态、预算判定和截图来源未改变。记录程序与素材身份、后端、设备、配置、操作和限制，受控时序与正式程序实跑分列。不作性能结论。
- [x] 4.5 对照三份增量与[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中 T03 的部分，核对 Git 暂存、未暂存、未跟踪输入、链接及 OpenSpec 单项和全量严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md#handoff)登记候选、直接消费者、检查入口与限制，按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)说明 B 档位、模型与理由。更新计划及当前入口，停在待 B 首审。

## 5. B · 独立首审与注释

- [x] 5.1 对照实际候选、规格、设计和直接消费者独立选取反例。优先验证显式卸载和同名换根、色域及曝光、隐藏仍有工作、额度挤占与 GPU 在途交接。记录实际配置、操作、画面、证据和限制。按原问题单登记发现或无发现依据。
- [x] 5.2 通读本轮涉及的完整第一方文件，按[注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐接口条件、所有权、失败恢复和退休说明。记录覆盖与缺口，核对说明差异、预处理和实际非注释内容。

## 6. A · 整改与自检

- [x] 6.1 保留 B 注释与历史证据，沿原 CR 编号逐项判断、整改并重放触发条件与相邻消费者。无需修改时写明依据，误报交 B 核实。更新候选、回归、限制及复核档位建议，交维护者调度 B。

## 7. B · 复核与签收

- [x] 7.1 核对最终候选、每项差异、受影响的回归与注释，未通过沿原编号退回。正式问题均关闭或有据撤回后，分别签收代码正确性与注释可读性，写明版本、实际配置、证据及限制。

## 8. A · 最终验证、同步与归档

- [x] 8.1 核对双签和实际产品、构建及未跟踪输入，不一致时保留现场交 B 复核。一致后保留问题单原件和仅重定位链接的阅读副本。在本文件记录实际调度、候选、CR 处置、最终验证、复用范围与限制。
- [x] 8.2 执行 OpenSpec verify，逐项核对实现、场景和设计。按验证范围同步三份主规格，保留原场景，比较正文与场景确保无遗漏、无重复。单项及全量严格校验通过后归档，跳过已同步的增量。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)复查工件、链接、活动列表及严格校验。移后追加收尾结果，核对 T03 全部承接，更新计划与[当前工作](../../../../Docs/Iteration.md#current-stage)。全部成功才按模板复位，失败保留现场。T04 由维护者调度，D01 和 I02 仍在进行，Git 由维护者提交。

<a id="a-checks"></a>
## A1 · 2026-12-30 实施与自检

本轮只交首审。[交接与风险](review-signed.md#handoff) · [候选及验证输入](../../../../build/I02-D01-T03/candidate.json) · [回执核对](../../../../build/I02-D01-T03/audit.log)。实际会话配置待确认。以下实跑保留在本机 [build/I02-D01-T03](../../../../build/I02-D01-T03/)，不部署测试程序或夹具。

### 构建与输入

- Windows x64，VS 2022，MSVC 19.44.35228，静态 CRT。首次沙箱内 p 树停在 Checking Build System，核实进程后终止该次构建。换独立 q 树并在沙箱外运行。正式入口为 `cmake -S . -B build/I02-D01-T03/q -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'` 和 `cmake --build build/I02-D01-T03/q --config Release --target Physara --parallel 12 -- /nr:false`。以[最终增量构建](../../../../build/I02-D01-T03/stage3.log)为准。用 `cmake --install build/I02-D01-T03/q --config Release --prefix build/I02-D01-T03/install-r1` 安装后整体搬至 [r1](../../../../build/I02-D01-T03/搬移%20安装/r1/)。开发和安装版 exe SHA-256 均为 `54a0769491fbe702ef660c24d81dfa312fcdfee6c02097fd8a2e0be567438ec0`。
- [测试输入](../../../../build/I02-D01-T03/fixtures.py)取项目参考场景及墙砖 JPEG，生成带方向、透明边和细节的 PNG、全景 HDR 标记及 100 cd/m² 单位白。甲乙两个 Studio 使用同名异内容的 Pattern.png。原件按[指纹](../../../../build/I02-D01-T03/fixtures.json)复查。实际窗口工作目录为独立的 unrelated，个人设置按运行隔离。
- [只读核对](../../../../build/I02-D01-T03/audit.py)覆盖 12 次可见运行及 50 份原始 RGB 截取，含 T02 一次基线对照。按实际进程路径、参数、退出和像素摘要区分。常规 1280 × 720，窄窗 774 × 547，96 DPI。早期试点、坐标未命中和校准截图不作为通过依据。

### 实测与验收映射

| 任务 | 结果与证据 |
|---|---|
| 1.1–1.3 | [读取检查](../../../../build/I02-D01-T03/reader2.log) 46 项。两种 PNG、JPEG、相对和有标定的 EXR 与独立正式导入的指纹、像素及元数据吻合。正式登记容量 1 已占满时仍可读取。复查错误分类、损坏及不支持、取消、根被替换、查找证据改变和输入与输出字节边界。[并发对照](../../../../build/I02-D01-T03/stress-opengl/receipt.log)覆盖预览期间正式加载、源刷新失败和固定读者 |
| 1.4 | [卸载检查](../../../../build/I02-D01-T03/unload.log) 37 项，含实际改名、其他消费者加载、显式恢复、旧请求及 4096 条记录边界。实际 [Unload 后目录刷新](../../../../build/I02-D01-T03/gl2/refresh.png)仍为类型占位。重新明确 [Load](../../../../build/I02-D01-T03/again2/reload.png) 后大图标明 [Loaded version](../../../../build/I02-D01-T03/again2/registered.png) |
| 2.1–2.3 | [独立数值检查](../../../../build/I02-D01-T03/filter.log) 11 项，含黑白平均 188、透明红与绿合成后 (72,198,72)、非整数比例、单像素窄边、透明数据、超白和极亮值。两端实际图的灰阶由[颜色 128](../../../../build/I02-D01-T03/gl2/color.png)切到[数据 188](../../../../build/I02-D01-T03/gl2/data.png)，透明位置的数据可见。[Vulkan 0 EV](../../../../build/I02-D01-T03/vk1/env.png) 到 [5 EV](../../../../build/I02-D01-T03/vk1/exp.png) 的单位样本从 188 增至 252，[复位](../../../../build/I02-D01-T03/vk1/reset.png)后整幅预览区逐字节一致 |
| 3.1–3.2 | [行与过滤](../../../../build/I02-D01-T03/rows.log) 99 项、[控件](../../../../build/I02-D01-T03/controls.log) 434 项、[大图](../../../../build/I02-D01-T03/popup.log) 674 项。15 次弹层循环共保留 9 个测试上下文窗口，刷新、失焦、过滤、换文档及 Esc 不误操作。回归[两个展开槽](../../../../build/I02-D01-T03/slots.log)和[模型确认与历史](../../../../build/I02-D01-T03/history.log)。[窄窗滚到详情](../../../../build/I02-D01-T03/small3/scroll.png)后实点[大图](../../../../build/I02-D01-T03/small3/enlarged.png)，可关闭。参考场景仅 [Open #1](../../../../build/I02-D01-T03/devscene/status.png)，状态抓取时 HDR 仍在准备，[随后受光](../../../../build/I02-D01-T03/devscene/back.png) |
| 3.3–3.5 | [47 项压力](../../../../build/I02-D01-T03/stress-vulkan/receipt.log)中 32 个名额分批显示，连续 100 轮切换和 EV 交错，峰值 32 项、4 作业、结果预留 4,980,736 B、缓存 6,160,384 B。隐藏后收拢至零待办，放大时替换同名文件会重建卡片。按[指南](../../../../Runtime/Runtime.md#asset-preview)走过[读取失败](../../../../build/I02-D01-T03/repair1/failure.png)、[修复后 Refresh](../../../../build/I02-D01-T03/repair1/healed.png)与[重新放大](../../../../build/I02-D01-T03/repair1/fixed.png) |
| 4.1–4.2 | [容量对照](../../../../build/I02-D01-T03/pressure.hpp)分别调整上传、驻留或身份余量。请求数由 1 恢复到 2，非法尺寸仍拒绝，取消重试更换临时代号。两端切根前各有驻留 2,097,152 B、一份待办和 262,144 B 预留。GL 票据 219、225，VK 242、248。旧视口读回失效，窗口副本完成，退出无待办拾取和截图。失败前缀另见下文 |
| 4.3 | [开发版项目纹理](../../../../build/I02-D01-T03/dev1/grid.png)、[缩放](../../../../build/I02-D01-T03/dev1/zoom.png)和[全景](../../../../build/I02-D01-T03/dev1/cedar.png)来自仓库。搬移后从[随包项目](../../../../build/I02-D01-T03/bundle/view.png)看 128 × 64 相对全景，也可读独立项目的 [JPEG](../../../../build/I02-D01-T03/vk1/bricks.png)。[只读根](../../../../build/I02-D01-T03/readonly.log)先实证拒写，再[放大](../../../../build/I02-D01-T03/readonly/enlarged.png)，退出后权限复原。Vulkan 从[甲](../../../../build/I02-D01-T03/switch1/from.png)尝试[无效目录](../../../../build/I02-D01-T03/switch1/invalid.png)仍保留原路径及缩图，随后切到[乙 128 × 256](../../../../build/I02-D01-T03/switch1/portrait.png)，与甲 1024 × 512 明确区分 |
| 4.4 | 同一路径、素材和窗口条件。T02 r4 [未加载](../../../../build/I02-D01-T03/oldload/before.png)需一次 Load 才出现[缩图](../../../../build/I02-D01-T03/oldload/grid.png)。本轮 [列表](../../../../build/I02-D01-T03/gl2/list.png)、[网格](../../../../build/I02-D01-T03/gl2/grid.png)和放大图均零次 Load。旧网格丢失的黑白条纹平均亮度和透明棋盘可辨，放大能分辨细条。试用 23 仅计入 T03 对应部分，T04、T05 保留原范围 |

### 实际提交、受控条件与限制

- [OpenGL](../../../../build/I02-D01-T03/short-opengl.json) 与 [Vulkan](../../../../build/I02-D01-T03/short-vulkan.json) 在 RTX 4080 Laptop 的正式 r1 上短采样，GL 621.01、VK 原值 2604679168。[命令](../../../../build/I02-D01-T03/bench.py)固定 1280 × 720、3 轮预热、2 样本、vsync 1。实际票据 215、216 和 238、239，随包根、参考场景、5 个 Shader 包、12 个可见图元、3 盏灯及实际受光匹配。只核对功能，不作性能或内存峰值结论。
- [截图对照](../../../../build/I02-D01-T03/shot.py)在同一受光文档、同一布局和相机下改变前景预览需求。两端各 6 个请求全部完成。[GL](../../../../build/I02-D01-T03/final-compare-opengl/receipt.log) 及 [VK](../../../../build/I02-D01-T03/final-compare-vulkan/receipt.log) 各自的 SceneHDR 和 ViewOutput 前后逐字节相同，FrameOutput 前后不同。对照时文档代、无选择和未修改状态不变。正式窗口另测。
- [受控失败](../../../../build/I02-D01-T03/prefix.py)在图执行后、关闭前注入一次失败，不修改仓库产品。两端票据 4 的预览无消费者，临时身份撤回。[GL](../../../../build/I02-D01-T03/after-opengl/receipt.log) 已发前缀票据 5 未确认，新代票据 6 确认。[VK](../../../../build/I02-D01-T03/after-vulkan/receipt.log) 在宿主取消时无渲染票据，身份清零，重试票据 5 成功，后续完成值 12。初版测试只按 Finish 推进，VK 走取消路径导致反复注入至[测试限次](../../../../build/I02-D01-T03/late-vulkan/receipt.log)，校正驱动后重跑两端。GL 完成值为 0，依据真实接受、槽复用、读回及退出核对。
- 上述压力、切根交错、故障与三源截图使用隔离副本和正式库，未模拟设备丢失。原生大小写改名实跑，独立大小写敏感拼写、精确失焦与历史满额为受控输入。只测本机 Release 与 96 DPI，未跑 Debug、其它设备或跨屏。预算数字为逻辑占用，不代表解码库临时内存、驱动开销或整个进程峰值。
- 4.5 单项与全量严格校验通过，检查入口、对应候选及本次建议见[首审交接](review-signed.md#handoff)。试用项、主规格同步和归档仍依原计划及后续签收。

### 6.1 自检依据

- [交接与原编号处置](review-signed.md#handoff)记录本次候选、源文件差异、复验入口与限制。重建 Windows x64 静态 CRT Release。CPU 驱动核对卸载历史的两项限额。OpenGL 和 Vulkan 重放显示分配拒绝、32 个可见名额、闲置身份与驻留回收、取消和失败前缀。受控驱动与正式窗口分开记录。
- 实际拖动时半档读数与全景像素一致。各端三源截图对照只改变窗口合成。独立校验能拒绝仅改错 change 名的清单副本。OpenSpec 单项与全量严格校验通过，全量 58/58。仅本机 RTX 4080 Laptop、96 DPI，无性能结论。后续验收仍按 7.1 执行。

- 补充复验见[本轮交接](review-signed.md#handoff)。在收集完大图后核对普通卡片的最终名额。两端检查 35 项中单项和双项换位、旧图借用、重选、隐藏与上传顺延。正式窗口另核对筛回 32 项、网格与列表的解码失败提示，场景选择器和共用提示用 ImGui 驱动回归。仅本机 Release、96 DPI。

<a id="final-verification"></a>
## 最终验证 · 2026-12-30

### 签收与范围

- 维护者按 A 实施、B1 首审、A2 整改、B2 复核、A3 补充整改、B3 双项签收、A 收尾的顺序调度。A 开发建议 M，B 前两次建议 X、本轮建议 Y，实际模型和推理级别均待确认。六项均关闭，无撤回。分配失败恢复见 [CR-001](review-signed.md#cr-001)，超限卸载意图见 [CR-002](review-signed.md#cr-002)，闲置身份与驻留回收见 [CR-003](review-signed.md#cr-003)，32 项准入和超额换位提示见 [CR-004](review-signed.md#cr-004)，半档 EV 见 [CR-005](review-signed.md#cr-005)，候选标识纠错见 [CR-006](review-signed.md#cr-006)。以 [B3 的双项签收](review-signed.md#b3-signoff)为准。
- 签收版本为 `v2.0@92ecbb6e1d5832e004218863c06b8fbe1ac3e30b` 上的 A3/r3 加 B3 注释。暂存 0、未暂存 26、未跟踪 9。[35 份输入](../../../../build/I02-D01-T03/Final/signed-inputs.json)逐字节一致，22 份产品和构建输入键为 `0bd13caca9c6411201feb660847ab03349f180134689b47eb856ec32de6da46e`。[原问题单](../../../../build/I02-D01-T03/Final/CodeReview.signed.md)的 SHA-256 为 `4b9cda8094b32cada74221a8ca22693e0f9cf22645479f8f1ce84768cc72391b`。另存[签收时的任务单](../../../../build/I02-D01-T03/Final/tasks.signed.md)。随 change 留存的[阅读副本](review-signed.md)只重定位链接，可用[重定位脚本](../../../../build/I02-D01-T03/Final/paths.py)从原字节复算。
- [身份复查](../../../../build/I02-D01-T03/Final/check.py)包含分支、清单、原件、26 份链接库、10 份 Runtime 对象、439 份安装文件和 27 项夹具。B3 在七份源码中仅增加八行注释，[十个编译单元的预处理对照](../../../../build/I02-D01-T03/B3/l0.log)一致。沿用签收程序及库，未重建产品。开发和搬移版 exe 的 SHA-256 均为 `77cb3ecfcb41bd13047b5b1bd1a150725575e36dec841dcf5f39f245a80ca770`。

### 最终实跑和复用

- [最终回执](../../../../build/I02-D01-T03/Final/final-evidence.json)由 [results.py](../../../../build/I02-D01-T03/Final/results.py)核对。在独立目录重新链接读取、滤波、弹层、卸载与交错驱动。沿用 A3 和 B3 的已核对程序重放网格、选择器、名额矩阵、申请失败和设备压力。读取驱动沿用旧夹具的 C4834 提示，未接收 RefreshCatalog 返回值，随后独立检查目录发布和条目数。正式产品不依赖这些驱动。
- Windows x64、MSVC 静态 CRT Release，RTX 4080 Laptop。[搬移版短采样](../../../../build/I02-D01-T03/Final/bench.log)确认五份 Shader 包、场景、工作区及提交，GL 621.01 票据 233、234，VK 驱动原值 2604679168 票据 258、259。核对 B3 签收的 236 项证据，含 78 张 1280 × 720、96 DPI 的[正式窗口截图和操作](review-signed.md#b3)。本轮复用该批同程序的窗口结果。A1 的步数对照、窄窗和只读目录仅作对应历史样本。
- 在隔离宿主上重放失败前缀、三源截图、滚动和切根，实际执行与提交。故障、压力和交错时机由驱动控制。GL 完成值字段为 0，按接受回执、后续槽复用、读回与受控退出核实。大小写改名实跑，敏感邻项以规则输入对照。未覆盖原生大小写敏感目录、Debug、跨屏、设备丢失或其它硬件。无帧率、整机内存或整卡峰值结论。模型几何、放置和指派按后续任务保留。

<a id="verify-report"></a>
### OpenSpec verify · preview-project-textures-and-exr

按 [spec-driven 工件图](../../../../build/I02-D01-T03/Final/verify-status.json)与 [apply 上下文](../../../../build/I02-D01-T03/Final/verify-apply.json)逐项核对。场景按各增量中的顺序列出。

| 要求和场景 | 实现与证据 |
|---|---|
| [受控只读来源](specs/cpu-asset-publication/spec.md#L5) · 3 | [读取与解码](../../../../Engine/Asset/AssetManager.cpp#L232)至 280 行和[作业](../../../../Editor/ImGui/AssetThumbnails.cpp#L113)对照正式导入。[46 项检查](../../../../build/I02-D01-T03/Final/reader.log)覆盖五种样本的同字节结果、满登记、分类及根拒绝、损坏、修复、取消与相邻字节上限。[正式加载与旧读者](../../../../build/I02-D01-T03/Final/thumb-opengl/receipt.log)互不冒用 |
| [版本化缩略图](specs/editor-asset-browser/spec.md#L5) · 5 | [布局与回收](../../../../Editor/ImGui/AssetThumbnails.cpp#L350)至 657 行、[当前资格](../../../../Editor/Session/AssetBrowser.cpp#L365)与[可见行](../../../../Editor/Panels/DirectoryView.cpp#L577)覆盖复用与迟到、免 Load、过量、卸载和修复换根。[矩阵](../../../../build/I02-D01-T03/Final/matrix.log) 1,692 组、54,990 行，[别名与双限额](../../../../build/I02-D01-T03/Final/unload.log) 89 项。两端[单换](../../../../build/I02-D01-T03/Final/boundary-opengl.log)、[双换](../../../../build/I02-D01-T03/Final/boundary-vulkan.log)各 120 轮，隐藏 80 轮清空。切根前有驻留和待办，[同名内容](../../../../build/I02-D01-T03/Final/thumb-vulkan/receipt.log)由 1024 × 512 换为 512 × 1024，旧拾取失效，退出无在途拾取和截图 |
| [放大与颜色解释](specs/editor-asset-browser/spec.md#L39) · 2 | [源面积滤波](../../../../Editor/ImGui/PreviewPixels.cpp#L58)至 129 行、[查看区域](../../../../Editor/Panels/AssetPanel.cpp#L179)核对细节、透明边和用途。[数值检查](../../../../build/I02-D01-T03/Final/filter.log) 11 项，黑白平均 188，透明边合成 (72,198,72)。实际[颜色](../../../../build/I02-D01-T03/B3/exr-default/color.png)与[数据](../../../../build/I02-D01-T03/B3/exr-vulkan/data.png)中灰 128 与 188 |
| [全景与独立曝光](specs/editor-asset-browser/spec.md#L55) · 2 | [半档与滤波](../../../../Editor/ImGui/PreviewPixels.cpp#L132)至 154 行。读入相对与已标定 EXR，六组拖动按住与释放一致，复位还原。[弹层](../../../../build/I02-D01-T03/Final/popup.log) 15 轮刷新、过滤、失焦、文档切换和 Esc 保留读者。[GL](../../../../build/I02-D01-T03/Final/shot-opengl/receipt.log)与 [VK](../../../../build/I02-D01-T03/Final/shot-vulkan/receipt.log)各六次保存，各端 ViewOutput 和 SceneHDR 前后相同，FrameOutput 变化，选择、文档和脏状态不变 |
| [可选 UI 压力隔离](specs/editor-ui-rendering/spec.md#L5) · 2 | [准入与回收](../../../../Editor/ImGui/UiTextures.cpp#L177)至 430 行、[命令过滤](../../../../Editor/ImGui/UiRenderer.cpp#L416)、[逐项确认](../../../../Editor/ImGui/UiTextures.cpp#L727)。两端各六组压力，末槽与字节可回收，必要项占满、仍被借用或多差 4 B 时先顺延再恢复。[GL](../../../../build/I02-D01-T03/Final/prefix-opengl/receipt.log)票据 5 拒绝、6 恢复，[VK](../../../../build/I02-D01-T03/Final/prefix-vulkan/receipt.log)取消无渲染票据、5 恢复，后续完成值 11 |

| 维度 | 结论 |
|---|---|
| 完整性 | 四类工件齐备，五条要求均找到实现。签收时 21/24，完成 8.1 后 22/24。无移除或重命名 |
| 正确性 | 5/5 条要求和 14/14 个场景有实现与验证依据。正式操作、受控时序与历史样本的适用范围见上 |
| 一致性 | [六项设计决定](design.md#sources)与登记优先、受控读取、可见调度、显示解释、各层额度和提交确认吻合。沿用现有资产入口、UI 所有权、C++ 和 CMake 组织方式，无格式或持久化迁移 |

**归档前跟踪**　两项 CRITICAL 对应 8.2、8.3，均为依赖实际归档的收尾步骤。8.2 在同步、严格校验和移动成功后勾选，8.3 在移后核对工件、链接、活动列表、承接及迭代记录后勾选。无未完成的产品实现、WARNING、SUGGESTION 或跳过的适用检查。

<a id="archive-result"></a>
## 归档结果 · 2026-12-30

- **同步**　按 [status 指定的三份增量](../../../../build/I02-D01-T03/Final/synced-status.json)和[一次取得的规格指令](../../../../build/I02-D01-T03/Final/specs-rules.json)，核对[合并前内容](../../../../build/I02-D01-T03/Final/specs-plan.json)。[CPU 资产发布](../../../specs/cpu-asset-publication/spec.md)增加受控只读输入，[资产浏览](../../../specs/editor-asset-browser/spec.md)原位扩展按需缩略图并新增纹理和全景查看，[UI 渲染](../../../specs/editor-ui-rendering/spec.md)增加可选预览隔离。三份主规格从 22 条要求、64 个场景变为 26 条、77 个场景。原 Purpose、未涉及正文及全部原场景保留。[同步回读](../../../../build/I02-D01-T03/Final/specs-check.json)确认五条目标正文及其场景各出现一次，待合入 0。
- **归档**　[移动前进度](../../../../build/I02-D01-T03/Final/synced-progress.json) 22/24，余项只涉及归档和移后检查。单项和 [全量 58/58](../../../../build/I02-D01-T03/Final/synced-all.json) 严格校验通过。提案与设计中 [24 个源码行号](../../../../build/I02-D01-T03/Final/anchors.py)已按签收版本校正。执行 `openspec archive preview-project-textures-and-exr --skip-specs --yes --json`，[回执](../../../../build/I02-D01-T03/Final/archive.json)确认 `specsUpdated=false`。配置、提案、设计、任务、三份增量及阅读副本共八份，[移动前](../../../../build/I02-D01-T03/Final/before-move.json)与[移动后](../../../../build/I02-D01-T03/Final/after-move.json)逐字节相同。随后重定位链接，归档[签收副本](review-signed.md#b3-signoff) SHA-256 为 `36f4102ac3838d2b2da7bf38306262dd0b5de70c86e39d19d075b716a9385fdb`。
- **移后复查**　[活动列表](../../../../build/I02-D01-T03/Final/archived-list.json)为空，[三份规格回读](../../../../build/I02-D01-T03/Final/archived-specs-check.json)仍为零待合入。[工件链接](../../../../build/I02-D01-T03/Final/links-archived-artifacts.json)和三份主规格单项校验通过，[全量严格校验](../../../../build/I02-D01-T03/Final/archived-all.json) 57/57。[浏览规格](../../../../build/I02-D01-T03/Final/archived-editor-asset-browser.json)对未改动的第一条要求保留一条长度 INFO，无警告或错误。
- **承接**　[计划 T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t03)由本 change 完整承接。[T01](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result) 提供项目根，[T02](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result)提供目录、类型图标、列表网格与选择资格。核对[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)的纹理及全景辨认与过滤安全。模型只保留已加载的材质参考，实际几何预览由 [T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04)承接，放置和指派由 [T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05)承接。T04 前置已满足，待维护者调度。D01 未到整体验收，D02 仍依赖 D01，I02 留在活动计划，索引不变。

- **最终结论**　[迭代更新后的检查](../../../../build/I02-D01-T03/Final/links-iteration.json)覆盖 18 份文件、931 个本地链接和 386 个锚点，未发现失效目标。8.2、8.3 已按依赖顺序完成，24/24 项均有责任方记录。OpenSpec verify 的两项收尾提示解除，5 条要求、14 个场景及 6 项设计决定均已核对。无未解决的实现问题或警告。签收原件及实跑回执留在本机，复位前核对[签收输入](../../../../build/I02-D01-T03/Final/check.py)、[最终回执](../../../../build/I02-D01-T03/Final/results.py)和[归档状态](../../../../build/I02-D01-T03/Final/closed.py)。问题单复位后由维护者提交 Git。
