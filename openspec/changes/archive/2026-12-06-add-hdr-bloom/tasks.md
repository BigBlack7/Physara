# Tasks

## 1. View 请求和帧前快照

- [x] 1.1 在 `ViewDocumentRequests`、类型化校验和 `PreparedView` 接入整组 Bloom 请求。`Run.py requests` 核对默认值、Off 配预设、文档代仅在合法净变化时推进、越界整组拒绝及待确认旧颜色的身份。改变 Bloom 后场景内容、相机和布局代保持对应的输入，准备值冻结同轮请求。 [View 规格](specs/view-preparation/spec.md) · [请求与回执](../../../../build/d15-t05/a/requests.log)

## 2. Shader 产品和 HDR 子图

- [x] 2.1 在正式 Shader 产品和 Renderer/PostProcess 接入四个专用角色。Debug 和 Release 各四包通过生成 ABI 校验，常量块 32 B，`threshold`、`intensity` 和 `levelStep` 分别位于 16、20、24 B。正常 OpenGL 图沿实际角色加载活动绑定并用 RGBA16F 附件完成各级读写。 [滤波设计](design.md#用有限层级和归一化权重重建光晕) · [Debug ABI](../../../../build/d15-t05/a/abi-Debug.log) · [Release ABI](../../../../build/d15-t05/a/abi-Release.log)
- [x] 2.2 使用当前预曝光换算场景线性阈值，按 Rec.709 亮度超额提取，最后以线性增益合成。`Run.py pixels` 在原生 RGBA16F 检查低于、等于及高于亮度阈值和彩色标样。灰阶亮度 `4`、阈值 `2`、增益 `0.25` 在预曝光 `1` 和 `2` 时的均匀区增量分别为 `0.5` 和 `1.0`，超上界的合成得到有限的 `65504`。 [亮度规格](specs/display-post-processing/spec.md#requirement-extract-hdr-bloom-in-an-absolute-scene-linear-luminance-domain) · [像素读回](../../../../build/d15-t05/a/pixels.log)
- [x] 2.3 按有效矩形声明有界的紧凑降采样、逐级重建和边缘合成。使用同一组带偏移的 `65 × 33` 标样验证恒色、末格、增益、alpha 和留边，Low／High 的末角光晕增量分别覆盖 64／1024 个像素。`1 × 7` 的最粗单元测得 `2.2832`，接近独立面积均值 `16 / 7`。 [多尺度规格](specs/display-post-processing/spec.md#requirement-reconstruct-and-compose-bounded-bloom-at-the-render-rectangle) · [像素读回](../../../../build/d15-t05/a/pixels.log)

## 3. 共享路径和接受规则

- [x] 3.1 共享 HDR 尾段在 Forward／None、Forward+／FXAA、Deferred／TAA 分别确认实际 Bloom 子图。透视 TAA 检查雾、折射、BLEND、DoF、SSR、非零 jitter、真实显示前 HDR 和各自配对深度。旁路 DoF 后 Bloom 读取稳定 TAA，旁路 Bloom 时显示读取前序 HDR。现有 `KHR_materials_emissive_strength` 标样产生超白和正光晕，开关对照的镜头前 HDR、D32 和 3 个可见灯匹配。 [显示输入规格](specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source) · [三路径](../../../../build/d15-t05/a/views.log) · [自发光读回](../../../../build/d15-t05/a/emissive.log)
- [x] 3.2 接入每 View 的程序、格式和附件容量准入，使图声明、图存储和上传取实际配置。`Run.py views` 通过冷程序等待后恢复，同一票据确认主 View 的 Low 与正交离屏 View 的 High。Off、零强度及无正常消费者时检查各自的图工作和回执。在隔离折射预算的 `2571 × 1921` 离屏尺寸触发 Bloom 容量旁路，缩小后恢复 High，主 View 的接受按自身输入独立推进。 [准入与成本设计](design.md#以本轮实际图的剩余容量准入) · [双 View 与容量](../../../../build/d15-t05/a/views.log)
- [x] 3.3 Runtime 核对终端 Pass 实际写出的显示输入及本路在图中存活的读者，按 View 和成功票据发布。`Run.py history` 的透视序列证明设置变化和只更换 Bloom 产品的 `1 → 2` 换代均接续两类有效前驱。原生图的录制失败回放保留上一正常 Bloom 回执及两个角色的票据，下一成功帧继续接续。 [View 规格](specs/view-preparation/spec.md) · [历史与换代](../../../../build/d15-t05/a/history.log)

## 4. 编辑和 v1 文档

- [x] 4.1 主 View 面板通过现有事务提交整组 Bloom 请求。`Run.py input` 以 ImGui Enter 驱动共用完整数值确认，拒绝 `2.5suffix` 后可接受 `2.5`。实际主视口切换检查旧票据的等待状态、匹配帧的有效档位与层数、诊断旁路及稳定 UV。 [视口规格](specs/editor-viewport-output/spec.md) · [控件输入](../../../../build/d15-t05/a/input.log) · [视口接受](../../../../build/d15-t05/a/emissive.log)
- [x] 4.2 在 v1 读写边界严格验证可省略对象。`Run.py document` 用正式 Open／Save As 检查旧文件、High、Off 配非默认参数和默认省略。显式 null、未知档位、越界增益、词法溢出及非零值下溢分别定位字段，原 Scene、合法请求与活动路径按完整事务保留。 [文档规格](specs/scene-document-persistence/spec.md) · [读写与拒绝](../../../../build/d15-t05/a/document.log)

## 5. 产品集成和资源测量

- [x] 5.1 Windows x64，MSVC 14.44.35207／SDK 10.0.26100.0 的 Debug、Release 正式产品构建与三次轮询的隐藏启动通过。每配置四包经产品目标生成并核对 ABI。OpenSpec 1.13.2 严格校验、文档链接与差异检查通过。 [构建与运行](../../../../Docs/Build.md) · [Debug 构建](../../../../build/d15-t05/a/product-final-Debug.log) · [Release 构建](../../../../build/d15-t05/a/product-final-Release.log) · [Debug 启动](../../../../build/d15-t05/a/hidden-Debug.json) · [Release 启动](../../../../build/d15-t05/a/hidden-Release.json)
- [x] 5.2 `Run.py cost` 用同一场景、相机、曝光及渲染布局对照 Off／Low／High。记录层数、存活 Pass、附件和图池数据，按实际尺寸、抽头与格式折算逻辑字节，确认关闭时增量为零。附同范围的 CPU／GPU 样本和观测限制。 [测量合同](../../../../Docs/Architecture.md#benchmark) · [成本样本](#bloom-cost)

## 6. 独立审查、整改及复核

- [x] 6.1 A 已将实现及本地验证交接给 B。建议 Y 档（GPT-6.2 Astra，`high`），重点复核数值边界、图内版本和双 View 的旁路与恢复。输入指纹绑定源码、生成包、实际原生回放及链接库。实际调度和配置由维护者确认。 [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier) · [当前问题单](review-signed.md) · [交接指纹](../../../../build/d15-t05/a/handoff.json)
- [x] 6.2 B 已完成首轮独立审查和注释，核对交接输入并重放 Release 像素检查。CR-001 至 CR-003 分别涉及 Bloom 上传超限时的正常输出、显式折射背景的附件计价及 v1 词法上溢的字段定位，待 A 整改。 [当前问题单](review-signed.md) · [B 边界结果](../../../../build/d15-t05/b/boundaries.log)
- [x] 6.3 A 已整改并自检 CR-001 至 CR-003。B 第一次复核通过 CR-001、CR-003，并给出 CR-002 的 2080 × 2080 反例。A 已将该路附件结算移到图活性确定之后、物理存储规划之前，确认原反例和真实基线拒绝。沿同一问题单交 B 复核。 [当前问题单](review-signed.md) · [首轮自检](#a-correction-1) · [第二次自检](#a-correction-2) · [整改输入指纹](../../../../build/d15-t05/a-fix-2/handoff.json)
- [x] 6.4 B 已完成两次整改复核及注释验收，签收基准 `c075d19ecd073a2ab3fcfc50ef6fe9546e4a1c66` 加 A 第二次交接的 39 个工作区生产文件。CR-001 至 CR-003 全部关闭。A 建议 Y 档，B 为维护者指定的独立 Codex 会话，实际档位、具体模型及推理级别未获确认。 [问题单](review-signed.md) · [A 交接清单](../../../../build/d15-t05/a-fix-2/handoff.json) · [B 签收清单](../../../../build/d15-t05/b-recheck-2/signed-inputs.json)
  - 第一次整改复核关闭 CR-001 和 CR-003。CR-002 的 2048 与 1792 用例通过；2080 × 2080 时保活背景的基线可提交，开启 High 却在背景结算前触发整图容量拒绝，连续四次未取得新票据。待 A 按原编号继续整改。 [问题单](review-signed.md) · [B 原生反例](../../../../build/d15-t05/b-recheck-1/background-compile.log)
  - 第二次整改复核关闭 CR-002。B 核对图活性、导出与存储规划的顺序及各 View 生产者身份。在 Intel OpenGL 4.6 的 2080 × 2080 回放中，保留背景的 High 请求以新票据 16 确认容量旁路，原 D32 和背景末级读回均匹配。再加 64 MiB 使基线也过限后保留票据 16。2048、1792、上传、文档和像素回放通过。复用 A 的双配置构建及历史换代检查，未新增其他设备或性能样本。 [B 原反例复验](../../../../build/d15-t05/b-recheck-2/background-compile.log) · [B 原边界复验](../../../../build/d15-t05/b-recheck-2/background-boundary.log)

## 7. 最终验证和归档

- [x] 7.1 A 已核对 B 签收版本，完成 OpenSpec 实现验证和基于签收产品的原生复验。 [最终验证](#final-verification)
- [x] 7.2 A 已同步四份增量规范，核对四个既有显示生产者场景的继承及 49 份主规格的严格校验。B 签收问题单、实际配置和结论均已留存。 [规格同步与归档](#archive-closeout) · [签收问题单](review-signed.md)
- [x] 7.3 A 已归档 change，核对主规格、签收问题单及开发计划指向。当前问题单已按模板复位。 [规格同步与归档](#archive-closeout) · [归档检查](../../../../build/d15-t05/final-verify/archive-before-reset-audit.json)

<a id="final-verification"></a>
## A 最终验证

2026-12-06，A 核对 B 签收的 `v2.0@c075d19ecd073a2ab3fcfc50ef6fe9546e4a1c66` 及实际工作区。39 个生产文件、12 项合同、756 项产品、23 个 Release 链接库、21 项回放输入、17 项 A 证据、9 项复用记录和 5 份 B 日志的 SHA-256 匹配。B 记录的两份签收文档按原始字节留存。A 建议 Y 档，B 的实际档位、模型和推理级别沿用签收记录中的未确认状态。 [签收核对](../../../../build/d15-t05/final-verify/intake.json) · [B 签收清单](../../../../build/d15-t05/b-recheck-2/signed-inputs.json) · [问题单原件](../../../../build/d15-t05/final-verify/review-signed.original.md) · [任务签收原件](../../../../build/d15-t05/final-verify/tasks-signed.original.md)

| 维度 | 核验结果 |
|---|---|
| 完成性 | 需求、设计、实施及 B 验收记录齐备。四份增量含五项新增、一项修改和 18 个场景。OpenSpec 1.13.2 严格校验通过。 [计划状态](../../../../build/d15-t05/final-verify/openspec-status.json) · [严格校验](../../../../build/d15-t05/final-verify/openspec-change-validation.json) |
| 正确性 | 6 项需求均核对到正式实现和对应行为证据。显示比较修改保留四个既有生产者场景，增加可用镜头效果之后的 Bloom 比较。 [显示比较增量](specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source) |
| 一致性 | 同一 Forward HDR 尾段承接三条路径。暂态资源沿图活性与录制票据管理，View 请求沿用编辑事务，Scene v1 保存作者请求。生成接口驱动四个正式 Shader 产品。 [图与输出](../../../../Engine/Renderer/Paths/Forward.cpp) · [View 事务](../../../../Editor/Session/EditorSession.cpp) · [产品定义](../../../../Engine/Shader/ProductVariants.cpp) |

| 需求 | 实现及证据 |
|---|---|
| 场景线性阈值和自发光 | `PrepareBloom` 将绝对阈值换算一次，提取按 Rec.709 亮度。B 的像素回放覆盖曝光、灰阶和彩色拒绝。本轮重放标准场景，自发光峰值 5372，新增光晕像素 23727，可见灯仍为 3，镜头前 HDR 与 D32 对照匹配。 [布局与阈值](../../../../Engine/Renderer/PostProcess/Bloom.cpp) · [B 像素](../../../../build/d15-t05/b-recheck-2/pixels.log) · [自发光复验](../../../../build/d15-t05/final-verify/emissive.log) |
| 有界重建与合成 | 逐级过滤按有效覆盖计量，末格与留边、均匀增益、单像素轴、超白及 alpha 沿用 B 的签收像素检查。 [过滤及采样](../../../../Shaders/PostProcess/BloomCommon.glsl) · [合成](../../../../Shaders/PostProcess/BloomComposite.frag) · [B 像素](../../../../build/d15-t05/b-recheck-2/pixels.log) |
| 显示前 HDR 与历史身份 | 显示读实际镜头出口，TAA 和反射沿各自生产点发布。复用签收版本的三路径、缩放和双 View 回放，以及换代和失败候选序列。 [显示和镜头排序](../../../../Engine/Renderer/Paths/Forward.cpp) · [接受验证](../../../../Runtime/Frame.cpp) · [三路径](../../../../build/d15-t05/a-fix-2/views.log) · [历史](../../../../build/d15-t05/a-fix-2/history.log) |
| 各 View 准入及容量旁路 | B 的上传硬上限和 2048／1792 对照保持有效。本轮重放 2080 保活读者，High 请求经旁路取到新票据 17，保持原 D32 及背景末级读回。另加 64 MiB 时基线仍按 167,772,164 B 整图限额拒绝并保留票据 17。 [图编译准入](../../../../Engine/Renderer/RenderGraph/GraphCompiler.cpp) · [B 上传](../../../../build/d15-t05/b-recheck-2/upload-boundary.log) · [B 原边界](../../../../build/d15-t05/b-recheck-2/background-boundary.log) · [本轮附件回放](../../../../build/d15-t05/final-verify/background-compile.log) |
| 主视口请求及生效展示 | 本轮自发光场景确认编辑事务、等待、接受票据和诊断旁路。ImGui 的数值确认回放拒绝 `2.5suffix` 并接受 `2.5`。 [设置面板](../../../../Editor/Panels/Workspace.cpp) · [主视口复验](../../../../build/d15-t05/final-verify/emissive.log) · [数值输入](../../../../build/d15-t05/final-verify/input.log) |
| Scene v1 持久化 | 复用 B 在签收产品上的实际 Open／Save As 回放，覆盖默认省略、预设往返、字段定位和原活动文档保留。 [解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [快照写入](../../../../Editor/Session/SceneDocumentWrite.cpp) · [B 文档](../../../../build/d15-t05/b-recheck-2/document.log) |

本轮直接运行签收的 Release 原生程序，证据范围为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129。Debug／Release 正式构建、隐藏启动及生成 ABI 沿用匹配的交接证据。其他设备和在途上传等待未实测。 [回放身份](../../../../build/d15-t05/final-verify/background-compile.json) · [签收回执](../../../../build/d15-t05/a-fix-2/handoff.json)

按首轮同一固定场景、曝光、视口与 VSync 配置重测 Off／Low／High，仍为 0／6／10 个 Bloom Pass、0／3／5 笔控制写入，逻辑附件为 0／7,370,784／7,472,720 B。每档 30 笔 CPU 样本，GPU 整图样本为 20／23／29 笔。读取和写入按抽头和附件格式核算。 [首轮口径](#bloom-cost) · [签收版本成本回放](../../../../build/d15-t05/final-verify/cost.log)

<a id="archive-closeout"></a>
## 规格同步与归档

- 四份主规格同步了五项新增需求和一项修改需求。显示前 HDR 的四个既有场景保留各自输出条件和断言，并纳入 Bloom 旁路条件。复查主规格与增量一致，49 份主规格通过 OpenSpec 1.13.2 严格校验。 [显示后处理](../../../specs/display-post-processing/spec.md) · [View 准备](../../../specs/view-preparation/spec.md) · [主视口](../../../specs/editor-viewport-output/spec.md) · [场景 v1](../../../specs/scene-document-persistence/spec.md) · [同步核对](../../../../build/d15-t05/final-verify/spec-sync.json) · [主规格校验](../../../../build/d15-t05/final-verify/openspec-spec-validation.json)
- B 签收问题单保留三个审查项、两次复核、注释范围和独立证据。可阅读副本按 change 的位置调整相对链接，原文与已签收 tasks 的字节指纹另行保留。 [签收问题单](review-signed.md) · [问题单原件](../../../../build/d15-t05/final-verify/review-signed.original.md) · [任务签收原件](../../../../build/d15-t05/final-verify/tasks-signed.original.md)
- 2026-12-06，OpenSpec 1.13.2 将 change 归入 `2026-12-06-add-hdr-bloom`。归档后四份主规格与增量仍一致，49 份主规格通过严格校验，活动 change 列表为空。开发计划将当前工作包推进到 D15-T06，等待该包提案。 [归档回执](../../../../build/d15-t05/final-verify/openspec-archive.json) · [主规格复查](../../../../build/d15-t05/final-verify/spec-post-archive.json) · [归档后校验](../../../../build/d15-t05/final-verify/openspec-post-archive-validation.json) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage)

<a id="a-correction-2"></a>
## A 第二次整改验证

- CR-002 的 2080 × 2080 用例沿用 B 的全矩形 Forward／None 单离屏输入及正式整图瞬态预算 167,772,164 B。裁掉读者的 High 编译为 126,851,608 B；读者存活且请求 Off 的基线为 115,370,376 B。保活同一读者并恢复 High 后，先结算逐 View 预算，再以 115,370,376 B 接受新图。回执为 `AttachmentCapacity`，High 请求、原 D32 和背景末级读回均匹配。 [B 反例](../../../../build/d15-t05/b-recheck-1/background-compile.log) · [本轮回放](../../../../build/d15-t05/a-fix-2/background-compile.log)
- 同一布局加入 64 MiB 的独立存活附件，旁路后的基线仍被整图预算拒绝。离屏保留上一接受票据及其 Bloom 状态。2048 × 2048 仍按读者活性分流，1792 × 1792 仍可接受存活读者与 High。 [基线超限](../../../../build/d15-t05/a-fix-2/background-compile.log) · [原边界复验](../../../../build/d15-t05/a-fix-2/background-boundary.log)
- Debug、Release 正式构建和隐藏启动通过。Release 链接本轮实际产物后，复验上传硬上限、三路径与双 View、SSR／TAA 历史及程序换代。原生结果覆盖 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129。文档事务沿用 B 的通过记录，Shader ABI 和像素结果沿用指纹匹配的首轮证据。本轮未重采成本、未覆盖其他设备或在途上传等待。 [Release 构建](../../../../build/d15-t05/a-fix-2/product-Release.log) · [Debug 构建](../../../../build/d15-t05/a-fix-2/product-Debug.log) · [Release 启动](../../../../build/d15-t05/a-fix-2/hidden-Release.json) · [Debug 启动](../../../../build/d15-t05/a-fix-2/hidden-Debug.json) · [上传](../../../../build/d15-t05/a-fix-2/upload-boundary.log) · [三路径和双 View](../../../../build/d15-t05/a-fix-2/views.log) · [历史](../../../../build/d15-t05/a-fix-2/history.log) · [B 文档回放](../../../../build/d15-t05/b-recheck-1/document.log)

<a id="a-correction-1"></a>
## A 首轮整改验证

- CR-001 使用正式图的独立缓冲区写入把存活账单推到边界。Off 和旁路后的候选各以 4094 笔获得设备准入，初始 High 的 4099 笔返回 `ExceedsLimit`。旁路帧保留实际 SSR 追踪、雾和 TAA，继续接续两类历史。释放额度恢复 High。必需写入也过限时保留上一已接受帧，双路预算不足时优先保留主 View 的 Bloom。 [上传回放](../../../../build/d15-t05/a-fix-1/upload-boundary.log)
- CR-002 在无折射 Draw 的 2048 × 2048 Forward／None 全矩形比较同一独立读者存活及裁掉。存活时预算计入 44,739,240 B 背景层级，重试保留该读者并旁路 Bloom。裁掉读者时 High 的 55,869,440 B 得以准入。1792 × 1792 的存活背景与 High 同时交付，合成配对沿用原 D32。 [附件回放](../../../../build/d15-t05/a-fix-1/background-boundary.log)
- CR-003 通过正式 Open 复现 `bloom: 1e400` 及 `quality: 1e400`，文件名、对象或字段路径均随失败返回。复验阈值上溢、非零值下溢、v1 默认及往返保存，核对失败前后的活动 Scene、路径、文档版本与合法请求。 [文档回放](../../../../build/d15-t05/a-fix-1/document.log)
- Windows x64 正式 Debug、Release 构建及隐藏启动通过。Release 重新链接当前产品库，复验三路径与双 View、两类历史及 Bloom 程序换代。设备为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129。复用指纹匹配的 Shader ABI 和首轮像素结果。本轮未触发在途上传等待，也未重采性能或覆盖其他设备。 [Release 构建](../../../../build/d15-t05/a-fix-1/product-Release.log) · [Debug 构建](../../../../build/d15-t05/a-fix-1/product-Debug.log) · [Release 启动](../../../../build/d15-t05/a-fix-1/hidden-Release.json) · [Debug 启动](../../../../build/d15-t05/a-fix-1/hidden-Debug.json) · [三路径与双 View](../../../../build/d15-t05/a-fix-1/views.log) · [历史](../../../../build/d15-t05/a-fix-1/history.log)

<a id="a-verification"></a>
## A 本地验证

正式构建使用 Visual Studio 17 2022 x64、MSVC 14.44.35207 和 Windows SDK 10.0.26100.0。每个配置由 `cmake --build build --config <配置> --parallel 3 --target Physara` 生成产品和包，本机将已安装 SDK 路径传给 MSBuild。Release 原生回放使用 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。Debug 的原生证据覆盖正式启动；图像与历史回放使用 Release。其他设备、驱动及后端没有本轮原生样本。

从仓库根目录运行 `python -X utf8 build/d15-t05/a/BuildReplay.py` 重新链接原生观察器，再用同目录的 `Run.py <case>` 执行已登记场景。数值标样直接消费正式 Shader 包。原生完整图回放从本轮 Runtime 源构造观察入口，使用正式库、现有场景事务及产品 Shader。失败录制的受控触发只在观察器中。独立 Shader 换代可用 `BuildCandidate.py` 按本轮接口重建。用 `Handoff.py --check` 核对对应源码、产物、输入和检查输出。 [回放入口](../../../../build/d15-t05/a/Run.py) · [证据清单](../../../../build/d15-t05/a/handoff.json)

<a id="bloom-cost"></a>
### 同口径成本

固定本轮回放的 ReflectionScene、Forward／None、主视口 `1008 × 586`、有效矩形 `879 × 586`、预曝光 1、阈值 1、增益 0.25、VSync Off；每档预热 12 笔后取 30 笔正常接受的 CPU 样本，GPU 计时只统计同组票据中已返回的样本。CPU 为现有统计覆盖的 UI、准备、构图、编译及执行区间之和，GPU 为该整图正常区间。读写字节按存活着色阶段、有效抽头和实际附件格式计算。显存流量未采集硬件计数器。两档均为同输入下各自的画质配置。

| 档位 | 层／Pass／常量上传 | Bloom 逻辑附件 B | Bloom 逻辑读取／写入 B／帧 | 整图计划 B | 测量段池新增／命中 | CPU 中位／P95 ms | GPU 样本数及中位／P95 ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| Off | 0／0／0 | 0 | 0／0 | 17,303,648 | 0／204 | 1.611／1.905 | 18，2.154／4.319 |
| Low | 3／6／3 | 7,370,784 | 33,069,744／7,370,784 | 24,674,528 | 0／510 | 1.714／2.483 | 19，2.454／4.843 |
| High | 5／10／5 | 7,472,720 | 33,558,144／7,472,720 | 24,776,528 | 0／714 | 1.760／2.113 | 25，1.921／2.164 |

原始记录包含观察器身份、产品包、图成本及计时样本数。 [原始样本](../../../../build/d15-t05/a/cost.log) · [成本回执](../../../../build/d15-t05/a/cost.json)
