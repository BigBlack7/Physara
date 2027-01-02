# Tasks

[I01-D02-T05](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05) · [试用 05、06、18、27、28](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks) · [提案](proposal.md) · [设计](design.md) · [诊断](specs/editor-diagnostics/spec.md) · [表面预览](specs/editor-viewport-output/spec.md) · [帧统计](specs/render-frame-statistics/spec.md)

2026-12-29 · **[B4 已双签](review-signed.md#b4-result)，CR-001–010 已全部通过。[最终验证](#final-input)已核对同版，三份增量已同步，[本 change 已归档](#archive-result)，[D02 整体验收通过](#d02-acceptance)。[首审结论](review-signed.md#b1) · [本轮交接](review-signed.md#handoff) · [本轮自检与限制](review-signed.md#a4) · [A3](review-signed.md#a3) · [A2](review-signed.md#a2) · [A 的首次验证范围](#a1)。** 提案起点 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6`，原工作区干净，无活动 change。[I01-D02-T04](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#archive-result) 已归档并提交。本 change 独立承接 T05。只由责任会话在取得对应证据后勾选。

复用[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)、[多灯构造](../../../../Docs/Performance/PathComparisons.md#many-lights-fixture)、[旧诊断用例](../2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md)及 T01–T04 的操作与判据。旧截图、性能数值和旧程序不能证明新候选。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)记录命令、版本、配置、生成输入、设备、真实画面和回执，分清本次实跑、核对后复用、未覆盖和不适用。临时脚本、夹具、故障输入和证据只放在 `build/I01-D02-T05/`。不接入产品测试开关。

## 1. A · 窗口、场景与图明细（试用 27）

- [x] 1.1 在原发布点补齐尝试、图、主路与离屏输出和窗口消费身份。按正常主图 → 普通仅 UI → 安全 UI 读旧色 → 仅离屏成功 → 提交后未交换逐步核对，另查取消、失败前缀和无票据。当前准备、最近场景、实际所见及最近采样互不冒认。
- [x] 1.2 只在可见采样时提取图内容关系。用双写者部分覆盖、导入、Load 与完全覆盖、同对 Pass 多资源、共槽和裁剪的小图，对照已知读写范围、实际存活顺序和出口。超过行数或追溯预算、复制失败、新图拒绝时保留带来源的可用部分或旧批，显示缺口。确认无需求时无新增提取。
- [x] 1.3 接入可展开的 Pass → 资源 → 消费者与反查。默认布局先开统计再开图，点查使用区间和物理槽，主图持续可见。故意隐藏主视口后区分 UI 图和场景明细。检查首次未采集、固定阅读、刷新间隔内换图和同名替换，旧点击不跳错行。
- [x] 1.4 从当前选灯和指定实例的 Primitive 定位已有记录，用多槽、同名、换文档、目标删除检验关联与缺失提示。核对诊断选择不改层级或历史。按实际入口更新[操作指南](../../../../Runtime/Runtime.md#view)与[统计范围](../../../../Docs/Architecture/Lifetime.md#diagnostics)，复走定位。

## 2. A · 历史曲线、容量与分箱账目（试用 05、06）

- [x] 2.1 补齐历史来源和状态、暂停、选点与恢复。在环满、迟到乱序、跳采、不可用、失败及有效零值下对照原票据。暂停期间选点稳定，恢复和换源有断点，淘汰点不复活。原查询、显式分项计时和退出照常完成。
- [x] 2.2 分组绘制耗时、等待与资源条，保留原指标。用零或未知额度、图池重叠持有、背压、实际分配与复用核对分母、单位、峰值和拒因。对照原生计数边界及固定输入报告，嵌套时间与共享容量不重复累计。
- [x] 2.3 将分箱耗时、有效工作及四类实际写入关联到对应 View 和票据。用有效行数为零但完整绑定、两路不同需求、裁剪和失败前缀核对。准备失败保留当时已知的灯数和原因，布局早退的未知值不补零。
- [x] 2.4 按试用 05 在 857×643 有效正交画面关闭环境、阴影和 AA。参考三灯外加 80 盏同处 (−2.5, −1.2, 2) m、0.01 cd、范围 40 m 的点光。另用单板前 16×16 盏 8 cd、范围 0.83 m 的分散组。各自对照全灯与分箱，核对 83、256 灯、有效索引、溢出格和每次退路，83 灯组应保全 82 行局部灯。按[既有画质判据](../../../specs/deferred-opaque-rendering/spec.md)核对匹配负载的 HDR、D32 和覆盖，格数不折算像素数。
- [x] 2.5 按试用 06 固定参考三灯、1920×1080 场景画幅、导航透视，关环境、阴影和后处理特效。三路径暖机后以实际写入和原生计数独立对账，能从面板追查原 2,163,496 B 差额及当前差异，分清有效量、整块、UI、整图和上传块复用。按[采样说明](../../../../Docs/Build.md#runtime-benchmark)复核口径，更新随包读图说明。

## 3. A · 预览画布与观察范围（试用 18）

- [x] 3.1 改工作区排布和 UI 成功图标签，接入适配、放大、移动、复位及图外可折叠图例和元数据。用默认底区、360×320 级别面板、窄窗和不同缩放检查阴影层与 AO，切换级联、面及 mip。实看边缘、文字遮挡、有效尺寸、命中和可见主图，不改场景或导航。
- [x] 3.2 将有效范围贯通请求、预览转换、图例和回执。用 [0.8, 1] 内外的已知样点和复位核对线性值与最终编码。拒绝相等、逆序、越界、非有限及转换后退化输入。查 Reverse-Z 零值和空背景、常规影深、G0 与屏幕 AO、共同粗糙度、金属度。切到 TAA 位、环境面、路由、法线与颜色后不串范围。
- [x] 3.3 依[产品角色](../../../../Engine/CMakeLists.txt)核对受影响接口、生成数据、反射、绑定、上传与图预算。按[生成流程](../../../../Docs/Build.md#shader-build)验证重建与增量依赖、随包和开发入口，检查不匹配包拒绝及恢复。固定生产输入与代，三路径对照开关预览前后的普通 HDR、D32、覆盖、显示色、历史资格和干净截图。
- [x] 3.4 交错换尺寸、路径、关闭 AO、层越界、无生产者、预览专属与共享压力、全裁剪和在途关闭。检查占位、同候选撤预览对照、空画布原因、独立拾取及截图、无可见消费时专属工作消失和真实完成退休。更新[预览说明](../../../../Runtime/Runtime.md#view)与受影响的[合成说明](../../../../Docs/Architecture/Output.md#editor-output)，按文复走。

## 4. A · 状态定位与可查日志（试用 27、28）

- [x] 4.1 从状态显露并选中对应编译、上传或呈现记录。交错等待、硬拒绝、旧图、交换未完成、并发问题及匹配恢复，核对首错、附因、预算与票据。检查底区收起、已开目标、专注、模态、过滤和记录淘汰。定位不误重试、改同步或使输入跳行，致命结果不再绘制。
- [x] 4.2 Log 默认突出警告与失败，聚合同类正常事件。用交替提交与呈现夹杂不同告警、重复正常记录、截断、淘汰和读取失败，按正文、级别与票据找原条目。核对展开计数、原文顺序、可见行及丢失提示。
- [x] 4.3 保留 Shader 首错与复制详情，覆盖标题和前导警告、多行 include、早期截断点、超限、无源码位置、剪贴板失败。逐字对照可得原文，不能靠悬停或只复印标题。检查程序角色、阶段、原文件行号、准备额度与累计耗时。
- [x] 4.4 只在隔离副本用 `--shader-source-root` 使实际使用的 DisplayColorGrading 片元或其 include 编译失败。核对旧代和可用图继续，修回原内容与发布新内容分别核对请求、代、票据及画面。覆盖过期结果、尚无可用代和随包普通启动。按新入口复走[热重载](../../../../Docs/Build.md#shader-build)与[故障说明](../../../../Runtime/Runtime.md#troubleshooting)。

## 5. A · 联合自检与交审

- [x] 5.1 按[安装说明](../../../../Docs/Build.md#runtime-install)验证 Release 产品和独立搬移副本。用 OpenGL、Vulkan 可见窗口重走 18、27、28 及状态定位。保留改前与改后同尺度原生画面及操作步骤，含 1280×720、宽窗与自定义停靠恢复。对照实际 View、画面和票据，运行 05、06 的双后端代表负载。
- [x] 5.2 逐项关闭、折叠、切走标签、全裁剪、只露标题、专注及重开。用读数和图内实际工作确认对应复制、文本、关系、日志、历史追加和预览停止，恢复遵守刷新上限。核对正常统计、显式计时、读回、退休及退出。显隐对照遵循[测量要求](../../../specs/render-frame-statistics/spec.md)，固定设备驱动、构建、场景、有效栅格、路径、灯、材质、效果、同步与预热。先对齐画质，再分列 CPU 工作及面板、快照、槽与呈现等待、对应 GPU、缺样、刷新、绘制、绑定、分配及上传，记录有效数、中位数和 p95。
- [x] 5.3 在本候选预演 [D02 整体验收](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02)。从参考场景新增灯、命名主灯、拾取并聚焦球体、调粗糙度、照度与曝光、查阴影层与渲染图，再撤销重做。无需拖动面板、查源码或改场景来放大。另查 BLEND 与透射同屏、迟到拾取、相机捕获失焦、Shader 失败恢复。在可见窗口操作飞行、环绕、平移和手柄交接，不能可靠验证的手势明列待验。
- [x] 5.4 核对文档、差异、链接和 OpenSpec 严格校验，更新迭代入口与任务状态。在[唯一问题单](review-signed.md#handoff)登记基准、候选、相关暂存与未暂存差异、未跟踪输入、消费者、检查入口、证据和限制。按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)给出 B 档位、模型与决定性风险，附填好的 04，停在待 B 首审。

<a id="a1"></a>
### A 的开发检查 · 2026-12-29

A1 产品输入 `2ee001adaee964cd3acf771ccbf16190eb6d401bf41d89f86c100645fd00c674`。[候选和复算入口](review-signed.md#a1-inputs) · [分项证据与限制](review-signed.md#a1-checks)。A 的 M 档为 D02 建议，实际调度未确认。交审时 B 尚未首审。以下是 A 自检，D02 全链只作预演。

- **1、2**　从尝试、提交和交换分别取回执，按图代固定阅读，按提交票据结算历史。实图从窗口清除跳到 PresentColor，再反查读取旧版本的 UI Pass。隐藏主视口后仅 UI 图继续推进，最近场景保持原票据。受控小图查多写者、导入、覆盖、Load、共槽、裁剪、溢出和内存拒绝。双 View 查一端不分箱、两端不同工作量。固定场景双后端、三路径的 [18 组计数](../../../../build/I01-D02-T05/A1/readings.log)和[有效画面](../../../../build/I01-D02-T05/A1/pixels-qc.log)均已核对。试用 06 现差额 2,163,588 B 含 UI 184 B，旧差额中的 92 B 仅作解释，未以旧总量反推逐笔事实。
- **3**　归一化范围随预览传递，缩放、平移和文字区归合成。六个包的增量依赖、原生绑定、不同范围、旧包拒绝与恢复、全裁剪、在途关闭及撤预览对照已查。360×320 实看后将工具换行，图像和图例分区。三路径深度开关、TAA 同相位和正式干净截图按各自来源对比。最初 TAA 夹具误用主图大小，作废该次读回，改取实际描述后[重测](../../../../build/I01-D02-T05/A1/aligned.log)。
- **4**　按记录定位并保留首错。实测连续缩减图曾每轮更换记录号，现按连续同目标同原因保留编号，另查中断、新故障和换目标。日志展开按钮按事件类型保持身份。开发副本实测片元报错、复制、旧代交付、原内容复用和新代恢复。[本候选第 49 行报错](../../../../build/I01-D02-T05/A1/ReloadFinal/copied.png)与[恢复票据](../../../../build/I01-D02-T05/A1/ReloadFinal/matched.png)可对照。
- **5**　静态运行库 Release 安装并搬移，两端实走 [D02 操作](../../../../build/I01-D02-T05/A1/flow.txt)，对照[客户区像素与退出](../../../../build/I01-D02-T05/A1/ui-checks.log)。另查混合、透射、迟到拾取、捕获失焦、显隐与[受控测量](../../../../build/I01-D02-T05/A1/f-meter-measures.log)。未制造真实设备丢失。试用 06 的三灯透视用试用 05 的 HDR 阈值另查，Deferred 各端有 9 个超限像素，逐路径对照基准和 A1 的 HDR、D32、显示色一致。未据此声明三灯跨路径等质或提速。

## 6. B · 独立首审与注释

- [x] 6.1 B 独立核对候选和实测边界，记录实际配置，未知写待确认。重点反查跨图错配、分箱与上传归属、预览像素及回退、失败定位、隐藏成本和联合路径。按[审查规则](../../../../.agents/skills/physara-review/SKILL.md)列原始 CR、触发、依据、影响、修正预期与复验方法，或无发现结论及覆盖限制。
- [x] 6.2 B 通读涉及的完整第一方文件及直接消费者，按[注释要求](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐身份、单位、寿命、失败与退出说明。按文件或模块登记覆盖、注释差异及宏、指令和续行核对。行为问题交 A。

## 7. A 整改与 B 复核

- [x] 7.1 A 保留 B 注释与历史证据，按原 CR 判断、修正和回归，更新候选、证据、限制和复核档位建议。无需修改或无发现时也写明依据，疑似误报交 B 核实。
- [x] 7.2 B 记录实际复核配置与最终输入，核对原 CR、回归及新增差异。未通过沿原编号退回，误报由 B 有据撤回。问题闭合且证据充分后签收代码正确性，注明版本、范围和限制。
- [x] 7.3 B 核对同一候选所有整改涉及的文件和注释覆盖，补齐说明并独立签收可读性，核对双项版本一致。

**B2 · 2026-12-29**　[独立复核与限制](review-signed.md#b2)覆盖 A2 输入 `4a4f245b…`，Win32 x64 Release，OpenGL、Vulkan。B 实际档位、精确模型及推理级别待确认。[图声明压力](review-signed.md#cr-001)仍会提前丢弃编辑叠加，[叠加程序恢复](review-signed.md#cr-002)仍缺少匹配票据。保留 A 自检，由 A 沿原编号整改。[注释更新后输入](review-signed.md#b2-notes)为 `b7476d6d…`，两项未签收，7.2、7.3 保持未勾。

**B3 · 2026-12-29**　[A3 输入与独立复验](review-signed.md#b3)覆盖 `230a6ab2…`，Win32 x64 Release、OpenGL 与 Vulkan。B 实际档位、精确模型及推理级别待确认。[CR-002](review-signed.md#cr-002) 的叠加恢复已通过。[CR-001](review-signed.md#cr-001) 双路同图时仍会覆盖拾取或选择轮廓声明的首错，两端均复现首次点击丢失。沿原编号退回 A。[补注释后输入](review-signed.md#b3-notes)为 `fddaa177…`。双项未签收，7.2、7.3 保持未勾。

**B4 · 2026-12-29**　独立 Agent-B 在 Codex 复核，实际档位、精确模型与推理级别待确认。[A4 与实际差异、证据及限制](review-signed.md#b4)已核对。Win32 x64 Release，OpenGL、Vulkan，16 个交互窗口均正常退出。原双路首次拾取、持续拒绝及新点击恢复通过，复建副本 13 次拾取均核到读回完成。[CR-001](review-signed.md#cr-001) 本轮关闭，CR-002 保留 B3、CR-003–010 保留 B2 通过，无撤回。只增加两行[说明](review-signed.md#b4-notes)。[代码正确性与注释可读性分别签收](review-signed.md#b4-result)，同一最终输入 `10206f8272637eb19db81da2e32e50dc520ce98e9ac4934513b456c78cba413a`。本次为受控声明失败，未制造真实内存耗尽或设备丢失，未作性能结论。第 8 组及 D02 联验待 A。

## 8. A · 签收后验证、归档及迭代交接

- [x] 8.1 核对双签与产品、构建输入，变化则保留现场交 B。保留签收原件与仅重定位链接的阅读副本。在本文件留存实际调度、签收版本、CR 处置、最终验证、覆盖和限制。核对签收候选上的 T05 与 5.3 联验，必要证明缺失保持待验收。
- [x] 8.2 执行 OpenSpec verify，核对每项增量的实现、场景与设计。按已验证范围仅同步未合入内容，核对三份主规格、原有场景及严格校验，确认无重复再归档本 change。
- [x] 8.3 移动后按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)核对工件、阅读副本、链接、活动列表、严格校验与 T05 承接。记录归档结果。复查 T01–T05 和 D02 整体验收，全部通过才完成 D02，给 [I02-D01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)开发档位建议。I01 全部 D 完成才移动原计划至 History、更新原索引及全部引用。全部成功后按模板复位问题单，失败保留现场。提交与下一次调度留给维护者。

<a id="final-input"></a>
### 签收输入与复验 · 2026-12-29

- A1 开发、A2–A4 整改和本次收尾由同一 Agent-A 会话执行。B1 首审和 B2–B4 复核由独立 Agent-B 在 Codex 执行。A 开发建议 M（GPT-6.3 Astra，`xhigh`），B 审查建议 X（同模型，`max`），实际档位、精确模型和推理级别待确认。[签收记录](review-signed.md#b4-result)中 CR-001 于 B4、CR-002 于 B3、CR-003–010 于 B2 通过，10 项均有 A 处置及 B 复核，无撤回。正确性和注释可读性同版。
- 在 `v2.0@3053485c9990a91916231a98cd6f4df825b245c6` 核对 [B4 清单](../../../../build/I01-D02-T05/Final/signed-inputs.json)。收尾前暂存 0，未暂存 64，未跟踪 12，含产品 58 + 5。2,047 项产品及构建输入合计 `10206f8272637eb19db81da2e32e50dc520ce98e9ac4934513b456c78cba413a`。相对 A4 仅 [Forward 的两行注释](review-signed.md#b4-notes)。[原件](../../../../build/I01-D02-T05/Final/CodeReview.signed.md)按字节复制，114,299 B，SHA-256 `7c0758109e08a11d96131965718a1cea1c4310aa0d339a0958c81a5cb1122017`。[阅读副本](review-signed.md#handoff)按最终位置从原件生成，只改相对链接。
- 核过 [B4 干净构建、补注释重编、安装与 178 项观察](review-signed.md#b4)。复用该次 Win32 x64、VS 2022、MSVC 19.44 静态运行库 Release，[438 件安装物、381 个程序包及 21 项生成接口](../../../../build/I01-D02-T05/Final/package.json)和 [25 件夹具](../../../../build/I01-D02-T05/Final/fixtures.json)逐项比对。搬移后正式程序 SHA-256 `9923bfcbc4a372892f3c9adcfdd8e803b66dc821184299e620898b8d76d445fc`。RTX 4080 Laptop GPU，LUID 87515，OpenGL 4.6 / 621.01、Vulkan 驱动号 2604679168。
- 本次在 `build/I01-D02-T05/Final` 隔离运行。[执行入口](../../../../build/I01-D02-T05/Final/run.py)使用 `flow opengl FinalGL current/bin/Release` 和 `flow vulkan FinalVK current/bin/Release`，开发源根用 `hot vulkan ReloadFinal current/bin/Release`。[延迟副本](../../../../build/I01-D02-T05/Final/delay.py)仅在读回处延时并记结果，用 `DELAY=1`、`token` 分端运行。[编译入口](../../../../build/I01-D02-T05/Final/compile.ps1)链接 B4 库，重跑[小图及发布 1,472 项](../../../../build/I01-D02-T05/Final/checks.log)、[交错 31 项](../../../../build/I01-D02-T05/Final/interleave.log)、[回执 73 项](../../../../build/I01-D02-T05/Final/more.log)。[复算](../../../../build/I01-D02-T05/Final/check.py)核对模型来源版本（含外部几何）、程序、退出、85 张图的 RGB 与[读数](../../../../build/I01-D02-T05/Final/check.log)。[本次证据清单](../../../../build/I01-D02-T05/Final/evidence.json) SHA-256 `64fc9f78b1bb3bccf83a0ab0406a54935daa28b323ba1234e4a9f523555a7680`。
- [固定输入](../../../../build/I01-D02-T05/Final/bench.py)在两端对 3、83、256 灯各跑 Forward、Forward+、Deferred。GL 间隔 1，VK FIFO，预热 4、每组 6 次，[18 组](../../../../build/I01-D02-T05/Final/measured/)共 108 个 GPU 样本 ready，全部正常退出。857×643 下 83 灯组占用 262,133 / 262,144 索引，10,340 / 13,608 格溢出，每次退回查 82 行局部灯。256 灯组 30,906 个索引，无溢出。1920×1080 三灯每帧分别写 82,028、2,245,616、2,245,616 B。结合[分块读回](review-signed.md#a1-checks)，差额 2,163,588 B 含四块 2,163,404 B 和 UI 184 B。旧差额 2,163,496 B 的余量 92 B 缺逐笔回执，不能确定来源。
- **复用边界。** [A1 图像、布局、显隐与测量](review-signed.md#a1-checks)、[B2 交错与边界](review-signed.md#b2)、[B3 程序恢复](review-signed.md#b3)、[A4 压力与干净截图](review-signed.md#a4-checks)按各自版本保留。A4 只改变主路首次声明失败时的中止条件，成功路径、采样和显示控件沿用前轮已核结果。该拒绝分支以 [B4 双路 16 窗口和读回](review-signed.md#b4)覆盖。旧像素与时序未当作本次重测。未制造真实设备丢失或内存耗尽，未重跑全套 DPI、计时与逐通道像素。额外套用多灯 HDR 判据时，三灯透视 Deferred 两端各有 9 个超限像素，同路径与改前一致，见[原对照](review-signed.md#a1-limits)。不作跨路径等质、提速或其它设备结论。

<a id="verify"></a>
### OpenSpec verify · `spec-driven`

按 [status](../../../../build/I01-D02-T05/Final/status.json) 和 [apply 上下文](../../../../build/I01-D02-T05/Final/verify-start.json)检查提案、设计、三份增量与任务。下表按各增量原顺序列出 10 条要求和 25 个场景。沿每条生产与消费路径核对，原有场景结合代码、先前验收和整改回归，新增行为对照实测或受控输入。

| 增量与场景数 | 实现与验收依据 |
|---|---|
| 诊断 · 图和对象 2 | [图关系](../../../../Editor/Diagnostics/Explorer.cpp)与[主体定位](../../../../Editor/Diagnostics/Overview.cpp)按原图、灯、实例和槽定位。[当前图](../../../../build/I01-D02-T05/Final/FinalVK/graph.png)及[使用者、同名替换与仅 UI](review-signed.md#a1-checks)，复查[固定另一图](review-signed.md#cr-005)。 |
| 诊断 · 历史与压力 2 | [发布与查询](../../../../Runtime/FrameStatistics.cpp)和[历史控件](../../../../Editor/Diagnostics/Panels.cpp)按票据回填，暂停选点、换源断线、淘汰与真零分开。[交错](../../../../build/I01-D02-T05/Final/interleave.log)、[换源](review-signed.md#cr-007)和[分母未知](review-signed.md#cr-008)覆盖缺样与压力。 |
| 诊断 · 故障定位 3 | [工作区状态](../../../../Editor/Panels/WorkspaceFeedback.cpp)指向[原问题](../../../../Editor/Diagnostics/Issues.cpp)，滚动日志外仍能区分等待、拒绝与过期。查[多行首错](../../../../build/I01-D02-T05/Final/ReloadFinal/copied.png)、[剪贴板原文](../../../../build/I01-D02-T05/Final/ReloadFinal/clipboard.txt)、[截断、无位置和复制失败](review-signed.md#b2)。 |
| 诊断 · 日志与显隐 2 | [事件源](../../../../Engine/Core/Diagnostics.cpp)和 [DrawLog](../../../../Editor/Diagnostics/Panels.cpp)保留分组前原序与搜索。[可见需求](../../../../Editor/Session/Diagnostics.hpp)按内容区传递。[分组、折叠、只露标题和恢复](review-signed.md#a1-checks)核到采集和图中实际工作。 |
| 视口 · 不透明通道 4 | [最终路由及遮挡](../../../../Shaders/Passes/SurfacePreview/GBuffer.frag)在取值前区分核心、辅助与空白。[来源及 mip](../../../../Engine/Renderer/Paths/SurfacePreview.cpp)保留远面、覆盖与越界语义。对照[深度](../../../../build/I01-D02-T05/A1/depth-final-qc.log)、[实际 Screen AO](../../../../build/I01-D02-T05/A1/readcompare.log)，材质 AO 仍读 G0。 |
| 视口 · 类型化来源 2 | [有效位、环境面和影深](../../../../Shaders/Passes/SurfacePreview/)沿本帧生产的子资源读取。[同相位与失效](review-signed.md#a1-checks)、[级联和层](../../../../build/I01-D02-T05/Final/FinalGL/magnified.png)、[无需求与恢复](review-signed.md#a3-shader)核对来源和回执。 |
| 视口 · 观察画布 3 | [画布与复位](../../../../Editor/Panels/Workspace.cpp)、[适配裁剪](../../../../Editor/ImGui/UiRenderer.cpp)及[量化前灰阶](../../../../Shaders/Passes/SurfacePreview/Gray.glsl)只改诊断。查[窄栏](review-signed.md#cr-010)、[非法端点与同帧图例](review-signed.md#cr-006)、[切换及标量](../../../../build/I01-D02-T05/A1/gray.log)、[撤预览保留普通交付](review-signed.md#cr-001)。 |
| 帧统计 · 窗口与图 3 | [图发布](../../../../Runtime/FrameStatistics.cpp)分开本次窗口、接受场景与可读快照。[按范围追溯](../../../../Engine/Renderer/RenderGraph/GraphInspection.hpp)对照[小图](../../../../build/I01-D02-T05/Final/checks.log)及[回执](../../../../build/I01-D02-T05/Final/more.log)，覆盖旧色、离屏、未交换、部分覆盖、导入、Load、共槽、缺页和截断。 |
| 帧统计 · 灯与上传 2 | [准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)和[四块写入](../../../../Engine/Renderer/Lighting/FroxelGpu.cpp)按 View 标记，[帧执行](../../../../Runtime/Frame.cpp)只计真实写入。对照[两端分箱和上传](../../../../build/I01-D02-T05/Final/check.log)、[分块和画质](../../../../build/I01-D02-T05/A1/pixels-qc.log)及[压力前缀](review-signed.md#a4-checks)。 |
| 帧统计 · 故障与恢复 2 | [编译首错](../../../../Engine/Shader/Compiler.cpp)经[热重载](../../../../Engine/Shader/Reload.cpp)发布。对照[真实换代](../../../../build/I01-D02-T05/Final/ReloadFinal/actions.json)、[无槽](review-signed.md#cr-003)、[同内容与实际绑定](review-signed.md#cr-002)及[上传和窗口恢复](review-signed.md#cr-009)，旧代可用与新画面已交换分别确认。 |

**正确性与一致性。** 10/10 条要求、25/25 个场景均有实现和验证依据。[设计](design.md)六项决定与实际消费者相符。保留原所有者、240 点历史、250 ms 明细刷新间隔和既有停靠身份。按实际内容关联，不从物理共槽推导依赖。未将预览写回场景或借普通成功清除未匹配的故障。未发现需改变产品或扩大验收范围的问题。完整性随第 8 组分步核对。

**同步核验。** 在上述 [3 份文件](../../../../build/I01-D02-T05/Final/merge-report.json)内，[诊断](../../../specs/editor-diagnostics/spec.md)新增 4 条，[视口](../../../specs/editor-viewport-output/spec.md)新增 1 条、修改 2 条，[帧统计](../../../specs/render-frame-statistics/spec.md)新增 3 条。只在原预览语义上区分默认灰阶与显式观察范围。保留原 124 个场景，合并后共 63 条要求、143 个场景，逐条比对无剩余。[主规格严格校验](../../../../build/I01-D02-T05/Final/specs-strict.json) 57/57。

<a id="archive-result"></a>
### 归档结果 · 2026-12-29

`visualize-and-link-editor-diagnostics` 独立承接 [I01-D02-T05](../../../../Docs/Iteration.md#i01) 的全部结果。[试用](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks) 05 和 06 对应多灯与三灯账目，18 对应预览，27 对应图与统计，28 对应编译定位和恢复。未拆分其它 change。

[归档前跟踪](../../../../build/I01-D02-T05/Final/verify-tracking.json)共 29 项，27 项完成。8.2 包含归档动作，8.3 依赖移后核验。工件四类齐全，[单项](../../../../build/I01-D02-T05/Final/strict-change.json)与[全量](../../../../build/I01-D02-T05/Final/strict-before.json)严格校验通过 58/58。按指定顺序执行 `openspec archive visualize-and-link-editor-diagnostics --skip-specs --yes --json`，[回执](../../../../build/I01-D02-T05/Final/archive.json)为 `specsUpdated=false`。[移动前](../../../../build/I01-D02-T05/Final/before-move.json)与[移动后](../../../../build/I01-D02-T05/Final/after-move.json)均为 8 件，含配置、提案、设计、3 份增量、任务与阅读副本，逐件同散列。重定位后 7 份 Markdown 的 888 处本地引用、156 处锚点可达。复比 3 份规格无待合入内容，[活动列表](../../../../build/I01-D02-T05/Final/list-moved.json)为空，[归档后严格校验](../../../../build/I01-D02-T05/Final/strict-moved.json)通过 57/57。

<a id="d02-acceptance"></a>
### I01-D02 整体验收 · 通过

- 依次核对 [T01 视口与拾取](../2026-12-26-align-viewport-preview-and-selection/tasks.md#archive-result)、[T02 层级与工具](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result)、[T03 属性事务](../2026-12-29-improve-object-inspector-editing/tasks.md#archive-result)、[T04 世界、镜头与渲染](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#archive-result)和 [T05 诊断](#verify)的归档、签收和前置。联验在同一签收候选重走。
- [参考操作](../../../../build/I01-D02-T05/Final/flow.txt)在 1280×720、96 DPI 可见窗口执行，[OpenGL](../../../../build/I01-D02-T05/Final/FinalGL/actions.json)和 [Vulkan](../../../../build/I01-D02-T05/Final/FinalVK/actions.json)各 28 张。新增方向灯并命名 Key Light，拾取 Smooth dielectric 并聚焦。[粗糙度](../../../../build/I01-D02-T05/Final/FinalGL/rough.png)转到金属度后保持 0.85。[照度](../../../../build/I01-D02-T05/Final/FinalGL/intensity.png)改为 48 lux，[曝光补偿](../../../../build/I01-D02-T05/Final/FinalVK/exposure.png)改为 +2 EV。启用阴影，在默认底区看[可用方向灯的级联并放大两倍](../../../../build/I01-D02-T05/Final/FinalGL/magnified.png)，新增灯的预算限制单列。无需移动面板或改变场景来放大。查看[图、旧采样与消费者](../../../../build/I01-D02-T05/Final/FinalVK/graph.png)。撤销阴影、曝光后分别重做，取景区与撤销前逐像素一致。
- 以客户区 `[265,842) × [140,476)` 对照。环绕、平移、飞行各有画面变化，Esc 后回到原图。相机捕获中最小化失焦再恢复也回到原图。按 W 交给手柄，拖动两端各改变 68,597 像素，撤销均归零。[混合与透射同屏](../../../../build/I01-D02-T05/Final/token.txt)的测试副本延迟首次读回 3.2 秒，[GL T170](../../../../build/I01-D02-T05/Final/DelayGL/stderr.txt) 和 [VK T210](../../../../build/I01-D02-T05/Final/DelayVK/stderr.txt) 的旧命中均被拒绝，保留[后选点光](../../../../build/I01-D02-T05/Final/DelayVK/late.png)。
- Vulkan 正式版使用[隔离开发源根](../../../../build/I01-D02-T05/Final/hot.txt)。DisplayColorGrading 第 49 行报错时活动代 2 继续出图，复制原文含四条 include。修回原内容后[恢复于 T1245](../../../../build/I01-D02-T05/Final/ReloadFinal/matched.png)，取景区未变。旧 ScreenSurfacePreview 入口[被拒绝](../../../../build/I01-D02-T05/Final/ReloadFinal/incompatible.png)，修复后区分[程序就绪与画面未确认](../../../../build/I01-D02-T05/Final/ReloadFinal/accepted.png)。发布不同内容改变 155,272 像素，复原后差异为零。实际查看粗糙度后才[确认 T4485](../../../../build/I01-D02-T05/Final/ReloadFinal/confirmedTicket.png)。五个联验窗口均正常退出。
- [D01 整体验收](../2026-12-22-unify-editor-actions-and-feedback/tasks.md#d01-acceptance)沿用已批准的英文范围。I01 的两个 D 和 9 个 T 均已通过。跨会话恢复仍由 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)承接。下一个可调度项为 [I02-D01-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t01)，未启动。

<a id="iteration-result"></a>
### I01 归档与追溯

2026-12-29 · [原计划](../../../../Docs/Iteration/History/I01-EditorWorkspace.md)移至 History，保留[索引原锚点](../../../../Docs/Iteration.md#i01)。9 个 T 均有独立归档和对应签收。本次 OpenSpec verify 收尾后完整性 29/29，正确性和一致性见[核验表](#verify)。[活动列表](../../../../build/I01-D02-T05/Final/list-history.json)为空，[严格校验](../../../../build/I01-D02-T05/Final/strict-history.json) 57/57。后续由维护者调度。

[签收副本](review-signed.md#b4-result)从[原件](../../../../build/I01-D02-T05/Final/CodeReview.signed.md)重算，最终 SHA-256 `886419d36ad23704c57fc4911f50933c07b6b9cdd9b90bfdd448388638129cc5`。[重定位清单](../../../../build/I01-D02-T05/Final/relocations.json)覆盖前 8 个 change 的 30 份文档、83 处计划链接。旧 tasks 的散列按当时位置保留。将这批文档链接内的 `/History/I01-EditorWorkspace.md` 还原为 `/Active/I01-EditorWorkspace.md` 即可逐字节复算迁移前的版本。旧签收原文、结论与勾选均保留。

本次工件、计划、索引及重定位的链接与锚点均可达。迁移前已有 [184 处临时证据引用](../../../../build/I01-D02-T05/Final/preexisting.json)在本机不可达，全部位于旧 T01（174 处）、T02（10 处），均指向本地 `build/`。逐一对比未新增、删改或替换这些引用。旧任务按存档验收结论核对，D02 联验使用本次签收候选实跑。
