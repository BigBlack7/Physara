# Tasks

## 1. 世界操作与本地事务

- [x] 1.1 实现受字段约束的 Scene TRS 换算，通过现有父逆、仿射重组和刚体朝向规则接纳可表达的结果。用一个旋转且带负/非均匀缩放的层级，按已知世界位置验证 World 和 Local 移动的不同轴及本地位移。使用可表示的镜像旋转、对齐轴缩放和相机或定向灯朝向作正例，使用同一夹具派生的斜轴 shear 与奇异父变换作拒绝例。检查实际世界变换、原轴符号、TRS 重组和领域版本，合法与拒绝路径均能区分错误换算后结束本组检查。 [变换设计](design.md#local-transform) · [领域规格](specs/editor-domain-edits/spec.md)
- [x] 1.2 经现有 `EditHistory` 应用 Gizmo 预览、完成、取消及重放。用同一目标的多次合法预览、暂时没有新绘制槽及末值拒绝验证一次 Undo/Redo，核对首值、最后有效末值、相关版本和无净变化的 Redo 分支。沿已有实体代与稳定 ID 的生命周期入口核对一次仍在场景中的取消以及一次旧目标退休和迟到输入，验证恢复只写原目标。 [连续编辑规格](specs/editor-domain-edits/spec.md#requirement-coalesce-one-continuous-viewport-edit)

## 2. 视口工具与输入归属

- [x] 2.1 将固定的 ImGuizmo 私有接入 Editor，落实 Move、Rotate、Scale、World/Local、取景相机限制及实际变换拒绝原因。在工作区使用当前正常图像的稳定相机与 fitted/clip 矩形生成、命中和封存手柄。以固定比例、偏心裁剪及非整数 framebuffer/client 关系核对逻辑手柄位置，覆盖正交和透视可命中的已知点、留边及顶层遮挡。以已接受的场景帧核对一次预览后手柄枢轴与实际位置。 [输入设计](design.md#gizmo-input) · [输入规格](specs/editor-session-input/spec.md)
- [x] 2.2 在会话路由内处理按下位置及先后次序、活动捕获和取消，补充产品操作说明。复用同一宿主手势序列检查 Alt 主键 Orbit、相对捕获期间请求 Gizmo、普通主键拖动、释放后移动以及快捷键互斥。以有序输入回放核对 Press 与批末位置不同，以及当前模态/文本归属。触发一次同批失焦恢复和一次隐藏/重开，核对首值恢复、旧边沿退役及新有效按下。结合 1.2 核对冻结、目标与选择失效，重复路径可复用已有证据。 [输入规格](specs/editor-session-input/spec.md) · [产品操作](../../../../Docs/Build.md)

## 3. 显示线性叠加与本图消费

- [x] 3.1 在主路正常图接通 Editor 合成、正式 Shader 包及绑定，把物理显示色导出与稳定 token 的本图采样分开。以实际提交的网格覆盖像素验证显示线性混合及窗口一次编码。对同输入、实际相机采样和 Shader 代核对物理对照色、配对 D32、TAA/SSR 生产身份和接受票据。用实际 UI 像素证明叠加被采样，并确认保留的是该图物理版本。 [合成设计](design.md#overlay-graph) · [图规格](specs/editor-frame-graph/spec.md)
- [x] 3.2 绘制世界 XZ 网格及灯、相机图标，落实裁剪和同 View 深度采样。复用一个有偏心地面线、灯/相机锚点及前景遮挡的非对称场景，在带留边、非 1 render scale 的真实帧用独立世界投影预期核对像素。用至少两个不同的实际 TAA 抖动和两类投影覆盖相位与深度映射，核对近遮挡、无遮挡和留边位置，组合已有场景避免完整配置矩阵。 [深度设计](design.md#overlay-depth) · [视口规格](specs/editor-viewport-output/spec.md)
- [x] 3.3 从当帧实际可绘记录生成选中覆盖与窄轮廓，复用已有静态几何、有效 alpha 与绕序，使用合成 D32 只读遮挡。用同批共享模型的两个实例、MASK 孔洞、镜像和前景交叉核对选中实例的轮廓，切换选择或删除后检查实际输出。从同一夹具加一个透明见证，比较正/零 BLEND 覆盖和折射入口对轮廓及遮挡的影响。 [轮廓规格](specs/editor-viewport-output/spec.md#requirement-outline-the-visible-coverage-of-the-selected-entity)
- [x] 3.4 依真实主路消费和存活工作结算附件、上传及图池，并沿既有接收/退休协议交付图资源。用主路与独立离屏 View 并存的真实会话覆盖隐藏或全裁剪、旧图仍在途的 resize、叠加专属准备或额度不足后恢复。核对无主路叠加工作的真实计划、附加 View 的持续输出、安全 UI 的旧物理色及无手柄命中。使用现有拒绝检查覆盖共享图错误，只有新增失效路径缺少证据时才增加定向回放。 [图规格](specs/editor-frame-graph/spec.md) · [稳定 token](specs/editor-viewport-output/spec.md#requirement-resolve-a-stable-viewport-token-to-the-current-output-version)

## 4. A 本地集成与交审

- [x] 4.1 以当前输入构建正式 Windows x64 Debug、Release `Physara`，验证 Shader 生成与实际加载、隐藏启动及受控退出。用正式主视口完成从层级选择、操纵、撤销到显示的使用链。三种正常渲染路径各确认一份配对输出，复用第 3 组的实际回执，补齐未覆盖的生产分支即可。记录实际驱动、配置、源码及产物身份、运行和复用证据、未覆盖范围。开发检查和夹具位于 `build/d16-t03/`。严格校验 OpenSpec、文档链接及差异后，所有变更风险有对应证据即结束本地验证。 [构建说明](../../../../Docs/Build.md) · [验收范围](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 4.2 A 登记当前基准及待审工作区、复核所需的源码/夹具/二进制身份、实际配对像素和票据证据。在当前问题单根据父级仿射、捕获竞争、覆盖重画和合成输出寿命的实际风险给出 B 审查档位建议及理由，实际调度由维护者确定。完成可追溯交接后将独立审查项交给 B。 [当前问题单](review-signed.md) · [B 档位](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-evidence"></a>
### A 本地验证记录

本轮基准为 `v2.0` 上的 `737bd2739e9efa43b18a0b9b0b46163a62973288`，待审范围为当前工作树及新增文件。正式 Windows x64 Debug、Release 由 MSVC 17.14 和 Windows SDK 10.0.26100.0 构建，均以隐藏窗口运行 32 次宿主轮询后受控退出。原生联合回放链接当前 Release 对象及库，设备为 Intel Raptor Lake-S Mobile Graphics，OpenGL 4.6.0 Build 32.0.101.6129。 [输入身份](../../../../build/d16-t03/review-inputs.json) · [回放入口](../../../../build/d16-t03/RunReview.ps1) · [检查回执](../../../../build/d16-t03/RunReview.log)

| 合同 | 本轮证据 |
|---|---|
| TRS 与手势历史 | Release CPU 探针核实旋转父级、负/非均匀缩放下的两种移动轴、可表达的旋转和缩放、相机刚体朝向、shear 及奇异拒绝。原生回放核实连续预览、末值拒绝后的一次 Undo/Redo、净零保留 Redo、取消原目标及退役代。 [CPU 结果](../../../../build/d16-t03/TransformProbe-final.log) · [原生回执](../../../../build/d16-t03/ViewportProbe-final.log) |
| 手柄与输入 | 实际操作层级与工具栏，完成平移、镜像实例的 Local 旋转及 World 缩放。透视和正交手柄使用拟合逻辑坐标，非整数窗口比例、偏心裁剪及浮窗遮挡通过。核对同批按下和末位置、相对捕获、Alt Orbit、释放截断、模态文本、快捷键互斥、Esc、焦点恢复、面板隐藏/再开、选择退役及 Open 冻结。活动预览颜色出现在实际接受的枢轴。 [原生回执](../../../../build/d16-t03/ViewportProbe-final.log) · [像素回执](../../../../build/d16-t03/Pixels-final.log) |
| 同图像素及历史 | Forward、Forward+ 和 Deferred 各有同票据的物理色与窗口样本。采用 0.62 render scale，Forward 和两次实际 TAA 抖动各有 430 个网格样点在参考值的 4 个 sRGB 码以内，各有 76 个留边样点与物理色一致。透视两相位及正交均核对可见灯、被遮挡灯和相机图标。轮廓随选中实例迁移，切换选择时物理色逐字节一致。MASK 孔洞、镜像、近遮挡、正/零 BLEND 和折射轮廓均有样点。检查 TAA 与 SSR 各自的实际配对 D32、相机、Shader 代及接受票据。 [像素回执](../../../../build/d16-t03/Pixels-final.log) · [生产票据](../../../../build/d16-t03/ViewportProbe-final.log) |
| 准入、回退及寿命 | 只缺叠加包时原生正常图有 9 个存活 Pass，补上原包后以同 token 使用 12 个存活 Pass，物理色逐字节一致。主面板隐藏时附加 View 继续发布。调整尺寸时旧输出仍有在途资源，同池额度压力触发安全图，5,925 个采样窗口像素匹配旧物理色。恢复后新画布以新物理代发布。 [缺包回放](../../../../build/d16-t03/ViewportProbe-recovery.log) · [缺包像素](../../../../build/d16-t03/Pixels-recovery.log) · [回退及恢复](../../../../build/d16-t03/ViewportProbe-final.log) |

验证覆盖本机一个原生设备及登记的单样本夹具。手势通过可重复的宿主事件回放验证。未进行跨设备、人工操作或性能对比。构建回执及严格 OpenSpec 校验随输入清单留存。 [Release 构建](../../../../build/d16-t03/Release-final.log) · [Debug 构建](../../../../build/d16-t03/Debug-final.log) · [严格校验](../../../../build/d16-t03/openspec-validate.json)

### A 交审

建议 B 档位 **X**，当前映射为 **GPT-6.2 Astra · xhigh**。首审核对方向包括父级仿射与字段事务、实际指针竞争、透明后 D32 与覆盖重画、正常合成和安全回退的版本寿命。实际审查配置由维护者调度后由 B 登记。 [当前问题单](review-signed.md) · [档位映射](../../../../Docs/Developments/AgentModels.md#model-mapping)

## 5. 独立审查、整改与复核

- [x] 5.1 B 独立核对代码与证据，重点复核 TRS 正反例、实际手柄和导航所有权、同帧 D32 映射及正常/回退版本的实际消费者。按约定审查并补齐所涉第一方文件注释，在活页登记稳定 CR、手动检查或证据、实际档位/模型及待确认信息。 [独立审查](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.2 A 按活页 CR 整改，以可区分失败的定向原生或 CPU 检查证明变化，登记受影响输入、证据和仍需 B 核对的项目，并交付与当前源码匹配的复核版本。 [A/B 交接](../../../../AGENTS.md#review-loop)
- [x] 5.3 B 复核整改、最终注释和实际证据，按原 CR 记录开放或通过状态。对全部发现及验收证据独立签收所核版本后结束本组。 [当前问题单](review-signed.md)

B 第 1 轮首审使用 X 档（GPT-6.2 Astra · xhigh），完成源码审查与注释并登记 7 项问题。A 已按原编号完成整改和本地检查，待 B 独立复核。 [当前问题单](review-signed.md) · [首审活页快照](../../../../build/d16-t03/a-fix-1/b-first-review-ledger.md)

<a id="a-correction-evidence"></a>
### A 首审整改与本地检查

| 问题 | 可区分的检查 |
|---|---|
| CR-001、CR-006 | 无限远透视拖拽跨两个实际接受位置，先前诱发中断的裁剪远面随枢轴变化。回放核对位移、单次 Undo/Redo 和实际 FOV 改变时的取消。Release CPU 对照同一朝向的两种合法四元数、带符号尺度、逐轴世界变换、旋转与真实 shear 拒绝。 [无限远回放](../../../../build/d16-t03/a-fix-1/far.log) · [变换回执](../../../../build/d16-t03/a-fix-1/scale.log) |
| CR-002、CR-003 | 使用 B 的替换 BLEND 包与正式包对照，同配置的有效轮廓从 0 个手柄外变化像素恢复至 562 个。实际热重载拒绝活动资源缺项，保留代 1 的选中视口和物理颜色，修正后首次接受的代 2 使用改变后的轮廓。 [失配回执](../../../../build/d16-t03/a-fix-1/mismatch.log) · [配对回执](../../../../build/d16-t03/a-fix-1/matched.log) · [热重载](../../../../build/d16-t03/a-fix-1/reload.log) |
| CR-004、CR-005、CR-007 | 上传边界只撤编辑工作并保留真实 Bloom、主路和离屏 View 的同票据物理色。3200×1800 Depth 预览在单 View 额度下继续获接受，关闭预览后窗口网格回归。接近 8 MiB 的封存 UI 保留基本绘制，手柄省略后旧位置的按下无资格，恢复后同位置完成新旋转。 [上传](../../../../build/d16-t03/a-fix-1/upload.log) · [附件](../../../../build/d16-t03/a-fix-1/attachments.log) · [手柄预算](../../../../build/d16-t03/a-fix-1/ui.log) |

当前 Windows x64 Debug、Release 产品全量构建及隐藏启动均通过。同一 Release 探针重跑普通场景、三条物理路径、缺包恢复、离屏、TAA/SSR 和安全图配对像素。上传笔数仅由探针替换的宿主准入输入补齐，真实 OpenGL 额度、Runtime 重建和实际提交照常执行。手柄压力用无绘制引用的额外顶点重现。紧凑表面与 mip 的共同计费、模型候选在上传试算中的保留通过源码核对。原生覆盖限本机 Intel OpenGL，无跨设备或人工桌面回放。 [复现入口](../../../../build/d16-t03/a-fix-1/RunReplay.ps1) · [回执](../../../../build/d16-t03/a-fix-1/RunReplay.log) · [像素核对](../../../../build/d16-t03/a-fix-1/Pixels.log) · [冷包恢复像素](../../../../build/d16-t03/a-fix-1/Pixels-recover.log) · [严格校验](../../../../build/d16-t03/a-fix-1/openspec-validate.json) · [修正版输入清单](../../../../build/d16-t03/a-fix-1/review-inputs.json)

### B 第一次整改复核

B 已复核 A 首轮整改版本，七项原回归均通过。CR-001、002、003、005、006、007 已勾选 B 通过。CR-004 的上传笔数回归通过；相同字节压力下，旋转手柄的 13,472 B 并入 UI 上传，当前重建仍携带手柄，主路和离屏均未获得新票据。保留 CR-004 交 A 再次整改，5.3 待签收。 [原问题单](review-signed.md) · [B 设备账单与票据](../../../../build/d16-t03/b-recheck-1/gizmo-upload.log)

<a id="a-second-correction-evidence"></a>
### A 第二次整改与本地检查

- **手柄上传边界**　同一份已封存 UI 记录顶点、索引两笔写入各自的手柄字节。保存实际存活写入顺序试算，再省去手柄列表重建并校验实际账单。复用 B 的压力后新图在 64 MiB 限制内接受。主路 Bloom 和两路物理色同票据保留，窗口 4,425 个样点与无手柄的选中轮廓对照一致。该票据后的按下保持原 TRS，解除压力后恢复手柄及旋转。 [原生账单与输入回执](../../../../build/d16-t03/a-fix-2/gizmo-upload.log)
- **组合与既有回归**　两种单项省略均不足时，只有同时省去两项才能让原物理计划准入。4,097/4,095 笔回归、8 MiB 封存几何、3200×1800 附件回退及普通、离屏、安全图和缺包恢复配对像素通过。Debug 和 Release 构建与隐藏启动通过。 [全套回放](../../../../build/d16-t03/a-fix-2/RunReplay.log) · [组合字节](../../../../build/d16-t03/a-fix-2/joint-upload.log) · [隐藏启动](../../../../build/d16-t03/a-fix-2/Smoke-status.log)
- **复核范围**　额外压力项只进入原生准入账单，实际 UI、物理绘制和票据沿正式 Runtime。原生覆盖限本机 Intel OpenGL 4.6。首次已通过的 TRS 和热重载沿用 B 的独立回放。本轮待 B 复核 CR-004 与更新后的 UI、图计费接口说明。 [复现入口](../../../../build/d16-t03/a-fix-2/RunReplay.ps1) · [交审清单](../../../../build/d16-t03/a-fix-2/review-inputs.json) · [严格校验](../../../../build/d16-t03/a-fix-2/openspec-validate.json)

<a id="b-final-acceptance"></a>
### B 第二次复核与签收

2026-12-07，B 按 X 档（GPT-6.2 Astra · xhigh）确认 CR-004 第二次整改通过，全部 7 项 CR 关闭。第一次复核的 B 探针以当前 Release 对象和库重编，原先取消的手柄压力帧取得主路和离屏票据 25，Bloom 保留。独立重跑只省手柄、同时省去两项和 4,097/4,095 笔用例，核对了正常票据、两路物理色、旧位置失去命中和恢复后的旋转；8 MiB UI、预览附件、普通和安全图及缺包像素回归通过。本机设备、压力方式及复用证据见[签收问题单](review-signed.md#b-final-acceptance)。

签收基准为 `737bd2739e9efa43b18a0b9b0b46163a62973288` 加 [B 签收清单](../../../../build/d16-t03/b-recheck-2/signed-inputs.json) 所列工作区输入。代码与注释均通过。B 在图上传计量和 Runtime 重建处分别补充一行说明，核对均为纯注释改动。A 最终 verify、规格同步与归档待执行。 [原反例重放](../../../../build/d16-t03/b-recheck-2/b-original-byte-boundary.log) · [字节及配对像素](../../../../build/d16-t03/b-recheck-2/gizmo-upload.log) · [组合回退](../../../../build/d16-t03/b-recheck-2/joint-upload.log)

<a id="a-final-verify"></a>
## 6. A 最终验证、同步与归档

- [x] 6.1 B 签收后，A 校对签收源码、编译/程序包、夹具和实际运行产物，在最终版本完成原生主视口变换与叠加的联合回放。核对一次正常票据的物理及编辑读者、另一次终止/恢复，复用与当前身份一致的其余覆盖。记录实际结果、限制、签收配置和验收证据。 [关闭前验证](../../../../.agents/skills/openspec-verify-change/SKILL.md)
- [x] 6.2 最终验证通过后，A 同步四份已验收增量、严格校验主规格和 change 并归档。保留签收问题单及建议和实际审查配置的记录、验证证据和限制。更新 D16-T03 状态及下一工作包引用，按归档位置核对相对链接后依模板重置活页。 [开发计划](../../../../Docs/Developments/Developments.md#current-stage) · [归档流程](../../../../.agents/skills/openspec-archive-change/SKILL.md)

### A 最终验证记录

2026-12-07，核对 `v2.0` 基准 `737bd2739e9efa43b18a0b9b0b46163a62973288`、空暂存区、55 个签收工作区文件，以及正式程序、Shader、链接输入、夹具和回放证据，共 989 个唯一签收文件。B 在 `FrameGraph.cpp` 和 `Frame.cpp` 各增一行独立注释，分别移除该行后与 A 第二次整改的文件摘要一致。保留签收源码、构建输入和问题单原件，再按最终源码重建 Debug、Release 并重编 Release 探针。752 个正式 Shader 包与两份覆盖参照头的身份匹配签收记录。B 的建议和实际签收配置均为 X 档，GPT-6.2 Astra · xhigh。 [签收核对](../../../../build/d16-t03/final-verify/signed-intake.json) · [签收问题单](review-signed.md#b-final-acceptance) · [最终原生回执](../../../../build/d16-t03/final-verify/native-receipt.json)

| 验证维度 | 结果 |
| --- | --- |
| 完整性 | 四份增量的 8 条需求、31 个场景均按实现和已登记证据核对。B 关闭 CR-001 至 CR-007 并验收注释。A 最终验证后任务为 14/15，剩余项是规格同步和归档。 |
| 正确性 | 同一正常票据核对物理色与窗口叠加，另以安全图、上传容量拒绝及缺包恢复观察终止、回退和继续交付。已有 Inspector 事务、失败前缀及 viewport token 场景沿用前置验收，核对当前直接消费者。 |
| 一致性 | Scene 保持父逆换算和权威 TRS，Editor 会话和历史管理手势，图按实际存活上传选择回退。Editor 合成供当轮窗口，View 和时域历史消费自己的配对物理出口。 |

| 能力 | 实现和证据 |
| --- | --- |
| `editor-domain-edits` | 最终回放确认本地旋转、World 缩放、有效预览、结束后一次 Undo/Redo 与退役目标保护。旋转及非均匀父级换算、四元数归一化和 shear 对照沿用已签收的数值证据。沿用 Inspector 模式切换及导航历史的前置行为。 [变换实现](../../../../Engine/Scene/SceneTransform.cpp) · [历史事务](../../../../Editor/Commands/EditHistory.cpp) · [原生联合回放](../../../../build/d16-t03/final-verify/original.log) · [数值复核](../../../../build/d16-t03/b-recheck-1/scale.log) · [前置编辑证据](../2026-11-17-edit-static-scenes/tasks.md#final-verification) |
| `editor-session-input` | 回放覆盖有序按下和释放、Orbit 互斥、遮挡和离散像素布局、相机约束、焦点中断、Esc 和文档冻结。无限远相机的裁剪远面变动沿用 B 的实际拖拽证据。上传或几何受压时，票据省去手柄，只有恢复后的正常绘制才能授予下一次按下资格。 [输入与回执](../../../../Editor/Session/EditorSession.cpp) · [无限远复核](../../../../build/d16-t03/b-recheck-1/far.log) · [输入与上传恢复](../../../../build/d16-t03/final-verify/gizmo-upload.log) |
| `editor-viewport-output` | 票据 20 的有效枢轴、物理底色与带叠加窗口配对。Forward 和两个 TAA 相位各通过 430/430 个网格样点，另核对 MASK 孔洞、BLEND 正与零覆盖、折射及遮挡图标。选中切换保留相同物理像素。沿用 B 的覆盖不配对及 Shader 热重载对照。 [覆盖生产](../../../../Engine/Renderer/Paths/Forward.cpp) · [窗口与物理配对](../../../../build/d16-t03/final-verify/Pixels.log) · [覆盖失配复核](../../../../build/d16-t03/b-recheck-1/mismatch.log) · [热重载复核](../../../../build/d16-t03/b-recheck-1/reload.log) |
| `editor-frame-graph` | 最终回放在同次接受中分别核对编辑读者与 View 的物理输出、TAA 和 SSR 生产身份。安全图票据 118 的 5,925 个窗口样点匹配仍在途的旧物理票据 117，缺包与恢复前后物理色一致。64 MiB 字节边界、4,097/4,095 笔、8 MiB 手柄几何与 3200×1800 预览附件均保留各自可交付的物理读者。通用失败的提交收拢沿用前置验收。 [图与提交](../../../../Runtime/Frame.cpp) · [普通与安全图回放](../../../../build/d16-t03/final-verify/original.log) · [缺包恢复](../../../../build/d16-t03/final-verify/Pixels-recover.log) · [字节回退](../../../../build/d16-t03/final-verify/gizmo-upload.log) · [前置失败合同](../2026-11-15-handle-frame-graph-failures/tasks.md) |

Debug 与 Release 均以 `--hidden --poll-limit=32` 在独立工作目录正常退出。最终回放使用 Windows x64、Intel RaptorLake-S OpenGL 4.6.0 Build 32.0.101.6129。上传压力由探针添加到账单，其余准入、重建及提交走正式运行时。覆盖范围为本机程序驱动回放，人工拖拽与其它驱动仍为边界。 [构建](../../../../build/d16-t03/final-verify/build-status.log) · [启动](../../../../build/d16-t03/final-verify/Smoke-status.log) · [回放入口](../../../../build/d16-t03/final-verify/RunReplay.ps1) · [回放状态](../../../../build/d16-t03/final-verify/RunReplay.log)

<a id="archive-closeout"></a>
### 规格同步与归档

2026-12-07，同步 `editor-domain-edits`、`editor-session-input`、`editor-viewport-output` 和 `editor-frame-graph` 的增量，新增 5 条需求，修改 3 条需求。逐条确认增量中的 31 个场景已并入主规格，保留其余需求和原有场景。OpenSpec 1.13.2 严格校验本 change 与 50 份主规格。 [同步逐条核对](../../../../build/d16-t03/final-verify/spec-sync-verify.json) · [主规格校验](../../../../build/d16-t03/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t03/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `35cb6135e5a3c3c7074334c184e56d7d3330c4956a9ffe40419390a9adde7c0a`。按归档位置更新阅读副本的相对链接，保留签收正文。归档核验后按模板重置活页，开发计划登记 D16-T03 完成，并进入待提案的 D16-T04。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t03/final-verify/review-signed-original.md) · [归档回执](../../../../build/d16-t03/final-verify/openspec-archive.json) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)
