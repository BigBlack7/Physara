# Tasks

仅承接 [I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03) 和[试用 24](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。提案基准 `v2.0@8e5ea46`，已核对 [D01 整体验收](../2026-12-31-place-project-models-and-assign-assets/tasks.md#d01-acceptance)及[前置 T02 归档](../2027-01-01-track-scene-savepoints-by-content/tasks.md#archive-result)。维护者已指定本项实施。A 自检见[交审证据](#a-checks)，[B 已双项签收](review-signed.md#b5-signoff)，见[最终验证](#final-verify)。依[分工](../../../../Docs/Iteration/Workflow.md#handoff)各自验收后勾选。

复用[模型生命周期](../2026-12-07-complete-editor-asset-lifecycle/tasks.md#a-final-verify)的双实例、依赖更新、候选驻留与回放判据，以及 [T02 保存点](../2027-01-01-track-scene-savepoints-by-content/tasks.md#final-verify)的实际来源、文件及历史检查。旧结论不能证明本轮的主描述变化、歧义拒绝和保留后的说明。[按风险验证](../../../../.agents/skills/physara-verification/SKILL.md)，先核对材料与候选适用性。历史临时夹具不可用时按下列操作在 `build/I02-D02-T03/` 重建最小可写副本，临时测试、脚本、输出及用户设置都留在该目录。不得覆盖项目原件，正式构建不接入测试入口。

## 1. A · 导入时保留可核对的证据

- [x] 1.1 在[受控导入](design.md#evidence)补齐[固定模型的比较依据](specs/static-gltf-import/spec.md#requirement-publish-complete-model-records-with-dependency-identity)，写明来源、寿命和预算。独立记录同一简单 GLB 各版主文件、JSON、BIN 和实际依赖，核对原样刷新复用，增加四个字符串外空格且合法更新长度后源版本变化、可识别为纯排版。用字符串内空格、转义、同 JSON 换 BIN 及排版同时改外部图像排除误判。保留旧记录再次比较，不重读旧版文件。
- [x] 1.2 接入源节点、组件、Primitive、属性、材质槽及依赖关系的比较。对照基色因子、只移顶点及同步更新位置范围，检查变化类别与实际源位置。用 glTF 外部 buffer 和图像单独更新、共享引用改指及同数量换槽核对依赖关系和原有加载能力。验证损坏、超限、取消及迟到作业不能提供可用的新候选，补齐[导入边界](../../../../Docs/Architecture/Scene.md#asset-import)说明。

## 2. A · 验证整组采用和确认重建

- [x] 2.1 让[组规划与提交](design.md#mapping)共用[关联判定](specs/static-scene/spec.md#requirement-adopt-an-explicitly-confirmed-model-version-as-one-scene-transaction)。用同一源 scene 的默认和显式选择、两个独立实例、外移节点、删除结果、显式同值和继承覆盖，逐次验证排版、基色和顶点三个正例。每次采用前后查稳定 ID、存活句柄、父链、局部 TRS、组件、实际材质与派生范围，确认同组一次提交，异组不变。覆盖原样刷新和普通导入不得混入新旧指纹。
- [x] 2.2 用同名同数量节点重排、Primitive 交换材质、槽或依赖无法对应、单实例 UV 或材质组合失效验证整组拒绝。对照实际失败位置和覆盖影响，确认没有部分换绑、丢弃覆盖或移动历史。区分合法候选的映射冲突与加载、资源或事务失败。按[事务设计](design.md#transaction)补充判定与失败说明。
- [x] 2.3 从实际删除闭包提供[重建计划](specs/static-scene/spec.md#requirement-replace-a-conflicted-model-group-through-explicit-reinstantiation)。核对外移源节点、附加后代、覆盖、根放置和活动相机。准备、取消、失效父级均不得替换。明确确认后逐一比对实际退役和新增成员、选择失效、相机回退与无关实体。
- [x] 2.4 接入[编辑历史](../../../specs/editor-domain-edits/spec.md#requirement-replay-completed-edits-with-undo-and-redo)，分别对普通采用和确认重建执行一次 Undo 及一次 Redo。加入目录更晚版本，核对重放始终恢复已接受的两端、稳定 ID、重挂和删除、覆盖、相机及提取版本。已退役句柄保持无效，失败时游标不动，新分支取消 Redo。核对[场景编辑说明](../../../../Docs/Architecture/Scene.md#edits)。

## 3. A · 在实际入口展示差异并约束决定

- [x] 3.1 按[候选设计](design.md#candidate)接通[模型刷新面板](specs/editor-asset-browser/spec.md#requirement-control-model-refresh-and-observe-the-effective-binding)。在常规与窄布局核对路径、实际 scene、可区分的新旧版本、差异位置、受影响实例和覆盖去向、保存后果与重建范围。多条明细可查，异步长反馈不挪动有效按钮。无实例、相同版本、尚未读完、失败各有准确反馈。按[原操作入口](../../../../Runtime/Runtime.md#import)更新操作说明。
- [x] 3.2 区分明确保留、内部取消和卸载。对照加载中保留、已知不符后保留、隐藏目标、目录不完整或确实缺失、共享加载及切根。核对保留后说明仍可查，能定位原路径与源 scene 或说明原因，重新刷新需新决定。核对旧列表选项、默认 scene 改变及同名来源不能改投，[缩略图](../../../specs/editor-asset-browser/spec.md#requirement-keep-model-cards-current-and-independent-of-scene-editing)不代表采用。
- [x] 3.3 验证准备、确认、磁盘复查和最终提交使用同一有效计划。交错修改成员、覆盖、重建后代，再次刷新、变更依赖、Open 冻结、切文档和活动手势。核对旧按下、迟到结果及过期 GPU 回执不能授权后继候选，无关编辑不会被覆盖。按[驻留合同](../../../specs/static-gpu-residency/spec.md#requirement-prepare-a-model-candidate-before-adopting-its-fixed-version)核对匹配存储、等待、硬失败、取消和退出，未完整接受不可确认，原提交仍按实际访问退休。
- [x] 3.4 接通[保留结果与文件恢复](design.md#persistence)。按[保存点和来源校验](specs/scene-document-persistence/spec.md#requirement-keep-model-source-validity-separate-from-the-scene-savepoint-after-refresh)实测无星号仍拒绝 Save 和 Save As、修复原来源后可重试、新源采用后再变、旧保存回执晚到。逐次核对目标字节、活动路径、最近记录、星号和后续决定，确认恢复入口可用，旧授权不复活。更新[保存与恢复指南](../../../../Runtime/Runtime.md#edit)。

## 4. A · 联合自检与交审

- [x] 4.1 按[构建说明](../../../../Docs/Build.md#developer-build)核对受影响的正式 Release 目标。用同一简单 GLB 连续只改 JSON 空白、基色、顶点，每轮从 Assets 实际刷新、核对差异、明确采用、撤销及重做。固定取景、光照、曝光与输出条件，对照当前绑定、匹配的普通帧及画面，证明排版未误改画面、继承与显式覆盖分开、顶点移动确实到达正式几何。区分上一帧、准备、真实交付与失败。原生后端按[影响范围](../../../../.agents/skills/physara-verification/SKILL.md)核验，记录配置与限制。
- [x] 4.2 再在可写副本实操歧义重排、保留与失败恢复、重建前取消和重新明确确认，实际执行确认替换后的 Undo、Redo。两类提交均走保存前后重放、保存和冷重开，比较 v1 实际指纹、稳定引用、创作值、覆盖与画面，确认没有更改原件。留存操作、截图、提交及文件回执，指出受控输入和未覆盖项。
- [x] 4.3 对照本次每份增量登记覆盖、失败依据和复用条件，执行差异、链接及 OpenSpec 单项和全量严格校验。在[问题单](review-signed.md#handoff)列出基准、实际候选、相关暂存与未暂存差异、未跟踪和构建输入、直接消费者、检查入口、证据、限制及 [B 档位建议](../../../../Docs/Iteration/AgentModels.md#review-tier)与具体风险。更新迭代状态，停在待 B 首审。

<a id="a-checks"></a>
## A · 2027-01-01 实施与自检

基准 `v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`。产品、构建输入及直接消费者见[问题单](review-signed.md#handoff)。没有改动 v1 序列化、源版本算法、保存点、Renderer、RHI、Shader 或项目原件。以下路径相对 `build/I02-D02-T03/`。临时验证材料均留在此目录，正式构建不引用它们。

### 从输入到结果

| 规格 | 本轮依据与反例 |
|---|---|
| [固定模型与依赖](specs/static-gltf-import/spec.md) | [GltfRefresh](../../../../Engine/Asset/GltfRefresh.cpp) 从同批原文、GLB 后续块和解码输出生成定长摘要。紧凑文本和按实际表长计的标记、材质视图受解析工作区上限约束。Primitive 摘要随几何记录计费。只将已使用的标准基色（含未写的默认值）与 POSITION 范围单列。描述相同的依赖更新保留原路径。新增证明缺失、原关系不同、仅以可变基色区分的多个材质等情况不猜配。`A1-import.log` 94 项，独立算 v1 摘要，原样复用、字符串外四空格、带转义的原文、名称内空格、同 JSON 换 BIN、排版与图像同改、外部 buffer、共享图像改指、交换槽、损坏、超限、取消及较早作业晚发布。 |
| [整组采用与重建](specs/static-scene/spec.md) | [事务预检](../../../../Engine/Scene/SceneTransactions.cpp) 区分关联、覆盖与普通失败。[历史](../../../../Editor/Commands/EditHistory.cpp) 复用提交的真实两端。`A1-group.log` 211 项，三轮正例逐次查两个根、存活句柄、外移、删除、局部值、显式同值与继承、材质和范围。混版本普通导入、换槽、单实例失去 UV 都整组拒绝。另查无效父级、附加后代、活动相机回退、重放与分叉。`A1-guard.log` 23 项，旧目标被改时撤销失败仍可在恢复后重试，仅靠颜色区分的材质交换不能证明对应。 |
| [浏览与决定](specs/editor-asset-browser/spec.md) | [浏览器](../../../../Editor/Session/AssetBrowser.cpp) 分开存放比较与进度。查看[影响范围](../../../../Editor/Panels/ModelImpact.cpp)只借用当前计划。保留释放准备与候选，只留身份、摘要和说明。`A1-browser.log` 共 377 项（含下一行的联合操作）。默认与显式 scene 合并三个根，另一目录同名模型不变。核对无实例、原样、加载中保留、共享请求、旧列表与默认改指、卸载、切项目、文档冻结、完整目录缺失与部分目录未知。交错更换覆盖、附加后代、新请求、手势、无关编辑、过期驻留回执、外部图像变更。重建范围变化退回重新判断，旧批准无效。 |
| [保存与恢复](specs/scene-document-persistence/spec.md) | `A1-browser.log` 实际读写和冷装载。无星号仍拒绝失配的 Save/Save As，原文件、活动路径和最近列表不变。来源匹配后可重试。新版采用后再次改变依赖仍拒写。用已生成文件且尚未消费回执的窗口插入换绑，晚到成功只更新原快照。两类提交都查保存前后撤销重做、v1 内容及独立服务重开。`A1-references.log` 73 项、`A1-decisions.log` 667 项，重编 T02 的引用和文件决定检查，覆盖纹理、环境、覆盖稀疏性、旧覆盖许可与保存后续动作。 |

### 正式窗口与画面

从仓库根按 [Release 构建](../../../../Docs/Build.md#developer-build)配置独立目录 `p`，VS 2022 x64、C++20、静态 CRT。执行 `cmake --build build/I02-D02-T03/p --config Release --target Physara --parallel 12 -- /nr:false`。见 `config.log`、`releaseA1.log`。同一正式 EXE 分别以 `--backend=opengl` 和 `--backend=vulkan` 从非项目工作目录运行。每个后端用独立项目与设置，三次启动均正常退出。

用含白色纹理的 unlit 三角形，两个根横向位置为 −0.92 m、0.92 m。左侧继承，右侧显式固定与旧源相等的红色。固定导航相机 z=5 m、f/4、ISO 100、1/16 s、补偿 0、相同照明及输出，Physical Lighting / Forward，1280 × 720 客户区、96 DPI、602 × 253 普通视口。通过原生鼠标键盘从 Assets 刷新、查看、确认。每轮都在保存前后分别撤销、重做。对照 `GL/`、`VK/` 同名截图、同名场景 JSON、`actions.json` 和 `GL-results.log`、`VK-results.log`。

| 动作 | 文件源指纹前 12 位 | 普通视口观察 | Vulkan 窗口与已接受票据 |
|---|---|---|---|
| 初始 → JSON 块增加四空格并更新长度 | `1b7b8cc9009b` → `1397148c398f` | 红 / 红，视口字节相同，采用后出现星号 | `layoutTicket.png` 422 |
| 只改源基色 | `7af21a37383b` | 绿 / 红，左右各 13,556 个着色像素。缩略图可先变绿 | `colorTicket.png` 747 |
| 移动顶点并修改 max.y | `a1eba0019a45` | 局部上界 1 → 0.33，两侧各 7,893 个着色像素 | `moveTicket.png` 1050 |
| 两个同名节点重排，重新明确确认重建 | `1c7c23a860a4` | 绿 / 绿。六个新 ID，网格改指源节点 1，旧选择失效，原覆盖未转投 | `swapTicket.png` 829（重开后的另一进程） |

- `layoutReview`、`colorImpact`、`colorFixed`、`moveImpact` 可查两端与槽值。`*Draw.png` 对照固定指纹和匹配普通画面的回执。票据取同一稳定状态的相邻帧。每轮 `Apply / Undo / Redo / Saved / SavedUndo / SavedRedo` 的星号依次为有、无、有、无、有、无。仅成功保存改文件。两后端的视口、星号区域摘要及 v1 文件核对结果一致。
- `conflict`、`replaceImpact`、`hidden`、`kept`、`located`、`failedSave`、`failedAs`、`restored`、`prepared` 串联准备后保留、恢复原件、重试与重新确认。两次拒绝均未改旧文件或生成 Denied。用 `coldMoveFixed` 和 `coldSwap` 核对重开。`narrowCheck`、`narrowImpact`、`pressed`、`recheckFailed` 在 974 × 731 客户区复查多项变化，按住确认期间再改源，松开后拒绝，未动旧组。

### 复测入口及限制

- 运行 `python -X utf8 -B build/I02-D02-T03/manifest.py` 校对交审现场。在该工作包目录执行 `python -X utf8 -B observe.py GL` 或 `python -X utf8 -B observe.py VK` 可离线复算。按需用 `python -X utf8 -B drive.py opengl ReviewGL replay` 或 `python -X utf8 -B drive.py vulkan ReviewVK replay` 在相同桌面条件重新操作，目录名使用未占用的字母数字组合。仅向新启动且持有前台的进程输入。以实际截图、文件和退出为准。
- `fixtures.py`、`regression/fixtures.py` 生成可写输入。仓库根用 `build/I02-D02-T03/compile.ps1 'import,group,browser,references,decisions,guard'` 链接本次 Release 库。import、group、browser 和 guard 从工作包目录运行，references 和 decisions 从下层 `regression/` 调用上层 EXE。重新构建或生成输入请另用副本以保留交审证据。
- 补充验证用受控 UV 能力缺失、历史目标偏离、部分快照和 GPU 等待、硬拒绝、迟到回执。窗口实跑覆盖正常交付、候选退出和确认复查，未制造驱动故障或穷举队列时序。沿用 [Runtime 的完整接受判断](../../../../Runtime/Frame.cpp#L1213) 和[释放入口](../../../../Runtime/Main.cpp#L542)，没有改变设备提交或退休规则。颜色计数只用于该固定输入，不作性能、画质或通用重排支持承诺。
- 早期夹具的越界顶点、未填纹理用途、unlit 下未消费的第二纹理引用以及脚本误点或缺操作名均已修正并重跑。窗口试用发现窄栏摘要挤出类别、增长的源文件被误报为导入预算问题，已调整说明和明细。仅上述最终候选的日志和窗口目录用于交审。
- `git diff --check` 与暂存检查通过。另查 11 个未跟踪文件的编码、尾空白和冲突标记。迭代、问题单、架构、使用说明和 change 共 13 件，342 个相对链接、211 个锚点及行号均可达。`openspec validate classify-model-refresh-and-preserve-overrides --strict --no-interactive` 与 `openspec validate --all --strict --no-interactive --json` 通过，1 个活动 change、57 份主规格。尚未进行 B 首审、签收或归档。

## 5. B · 独立首审与注释

- [x] 5.1 独立核对候选、规格及消费者，重点尝试用仍可解码的错误关联、过期决定、覆盖静默丢失、回放端点错配和保留后误保存推翻结论。按需重放实际窗口与磁盘，在同一问题单记录配置、覆盖、限制及原编号发现、证据与复验要求，无发现也写结论。
- [x] 5.2 通读涉及的完整第一方文件，按[注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)核对并补齐合同与失败说明。记录逐文件或模块覆盖及注释差异验证，行为问题交 A。

## 6. A · 按原编号整改与自检

- [x] 6.1 保留 B 注释与历史证据，沿原 CR 独立判断，修正后复验触发输入及相邻路径。无需修改时写明依据，疑似误报交 B 核实。在同一问题单更新候选、回归结果、限制和复核档位建议，交回 B。

## 7. B · 独立复核与签收

- [x] 7.1 核对最终差异，复验原 CR、回归和受影响注释，未通过沿原编号退回。仅由 B 有据撤回误报。所有正式问题关闭或撤回后，分别签收代码正确性及注释可读性，注明版本、实际调度、覆盖和限制。

## 8. A · 最终验证、规格同步与归档

- [x] 8.1 核对双项签收和实际产品、构建与未跟踪输入。缺签或产品、构建变化则保留现场交 B 复核。匹配后保留签收原件和只重定位链接的阅读副本，执行最终验证与 OpenSpec verify。本文件留存签收版本、实际调度、CR 结论、逐项覆盖、证据及限制。
- [x] 8.2 只同步通过验证的四份增量，逐项核对原有场景、无遗漏或重复。单项、主规格和全量严格校验通过后归档本 change，跳过已同步的规格。
- [x] 8.3 按[归档流程](../../../../Docs/Iteration/Workflow.md#iteration-close)移后核对工件、链接、活动列表和严格校验，追加结果并更新[当前入口](../../../../Docs/Iteration.md#current-stage)及 T03 的全部承接关系。全部成功才按模板复位问题单，失败保留现场。[T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04) 待维护者调度，试用 24 交 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。Git 由维护者提交。

<a id="final-verify"></a>
## 最终验证与 OpenSpec verify · 2027-01-01

### 双项签收与版本

- **签收范围**　[Agent-B 第五轮签收](review-signed.md#b5-signoff)覆盖代码正确性与注释可读性。基准 `v2.0@8e5ea46073da569911029a1bf8eab8fdf164c07b`，暂存 0、未暂存 22、未跟踪 11。[签收清单](../../../../build/I02-D02-T03/final-verify/signed-inputs.json) SHA-256 为 `fc60e762b1729e5624fcc2137c852a223260d4ca6a94933860f7082170334f2b`。实跑 [B5 核对](../../../../build/I02-D02-T03/final-verify/signed-check.log)，33 件输入及所列程序、库、着色器包和回执一致。21 件产品及构建输入摘要为 `0d316d6e47e420d57e124fadae34a4aac0e38bfdea561a3918e319ea7d6867b6`。相对 A5 仅 AssetBrowser.cpp 中 7 行独立注释变化，L0 已核对指令、续行与行号。使用同一 Release 程序，未重编或修改产品。
- **留存**　[签收原件](../../../../build/I02-D02-T03/final-verify/CodeReview.signed.md) SHA-256 为 `f69be94ad96c6a29fea591526bf0ae8e70943414cf4898a9ffde8c7a16774838`，[原任务表](../../../../build/I02-D02-T03/final-verify/tasks.signed.md)为 `6a2b69b9604bfb9a1a754e07b2608d65b9662780044459a41f2df3de81feafef`。[阅读副本](review-signed.md#handoff)由[路径核对脚本](../../../../build/I02-D02-T03/final-verify/paths.py)从原件生成，仅重定位链接。所有临时原件和最终回执位于本机 `build/I02-D02-T03/final-verify/`，下述命令均在该目录运行。
- **调度与处置**　维护者调度独立 A、B 会话，A1 交审，A2 至 A5 按原编号整改。A 建议开发 M，首审及前两轮复核 X，A4 建议 Y，A5 因误投风险建议恢复 X。双方实际模型、档位与推理级别待确认。B1 至 B5 确认 [CR-001](review-signed.md#cr-001) 排队输入、[002](review-signed.md#cr-002) 材质歧义、[003](review-signed.md#cr-003) 默认项改指与重选、[004](review-signed.md#cr-004) 相机回退、[005](review-signed.md#cr-005) 法线覆盖双向校验、[006](review-signed.md#cr-006) 纹理及候选节点明细、[007](review-signed.md#cr-007) 保留后计数、[008](review-signed.md#cr-008) 位置更新全部通过，未撤回问题。

### 最终实跑与限制

- [执行记录](../../../../build/I02-D02-T03/final-verify/rerun.log)来自 `python -X utf8 -B rerun.py`。用独立可写项目及重建的回归夹具，重跑 A5 的 30 个程序共 6,118 项检查，B5 的隔离检查另 217 项，共 6,335 项。另核对越界默认项的两种请求都拒绝发布。82 份面板文本与 B5 原件一致。A5 目录中另有 3 份 B4 的旧反例文本，独立重跑未生成，不作为通过依据。
- [双后端核对](../../../../build/I02-D02-T03/final-verify/runs.log)使用 VS 2022 x64、C++20、Release、/MT，正式 EXE SHA-256 为 `3e8315fbaf9119aae18a2e674abcda4bacacbc997fe7d0f4e6eaf9dbcc467b08`。A5 首次构建曾遇 MSVC C1001，相同源码和选项串行重试成功，详见[原记录](review-signed.md#a5)。用 `drive.py opengl FinalGL replay` 和 `drive.py vulkan FinalVK replay` 分别在新项目及独立设置中操作实际窗口，再用 `observe.py FinalGL` 和 `observe.py FinalVK` 复算。复跑请换用新目录名。每端三次启动及正常退出，共核对 124 张截图、操作、星号和 v1 文件。
- [OpenGL](../../../../build/I02-D02-T03/final-verify/FinalGL-results.log) 和 [Vulkan](../../../../build/I02-D02-T03/final-verify/FinalVK-results.log) 的四轮操作与 A5 Vulkan 正例一致。仅排版后视口不变，换色后左绿右红，顶点变化使两侧各从 13,556 个着色像素降至 7,893 个。歧义重排先保留，拒写和另存失败不破坏原件，重新确认重建后两侧均绿。两类提交分别核对保存前后往返、冷重开及窄窗确认期间再改源。
- 配置和复现步骤见[实施自检](#a-checks)。窗口证据仅限本机 96 DPI、1280 × 720 与 974 × 731 的固定简单场景。混合固定版、资源拒绝、迟到回执等按实际编辑接口和 ImGui 控制时序及驻留回执。原生重选、节点与法线明细专项复用[签收回执](review-signed.md#b5)及前轮已核对证据。未穷举设备、驱动故障、文件竞态、其他 DPI 或大模型，不作性能、画质及 D02 整体验收结论。

### 要求、场景和实现对照

| 增量和场景数 | 实现与直接消费者 | 终验依据 |
|---|---|---|
| [模型发布与依赖](specs/static-gltf-import/spec.md#L5) · 7 | [导入与真实身份](../../../../Engine/Asset/GltfImport.cpp#L217)、[观察与分类](../../../../Engine/Asset/GltfRefresh.cpp#L254)、[发布](../../../../Engine/Asset/AssetManager.cpp#L1132)、[来源核验](../../../../Engine/Asset/SourceVerification.cpp#L54)、[默认项](../../../../Editor/Session/AssetBrowser.cpp#L412) | [导入](../../../../build/I02-D02-T03/final-verify/import.log)覆盖共享作业、外部 buffer 和图片、同输入复用、损坏、取消、晚到、固定版核验、JSON 空白与载荷。[默认预加载](../../../../build/I02-D02-T03/final-verify/preload.log)、[混合版本](../../../../build/I02-D02-T03/final-verify/evidence.log)、[独立登记](../../../../build/I02-D02-T03/final-verify/isolation.log)分别核对正反向改指、旧列表、登记换代和明确重选。[越界编号](../../../../build/I02-D02-T03/final-verify/invalid.log)仍不发布 |
| [普通采用](specs/static-scene/spec.md#L5) · 7 | [组规划](../../../../Engine/Scene/Scene.cpp#L540)、[双向关联](../../../../Engine/Asset/GltfRefresh.cpp#L321)、[事务](../../../../Engine/Scene/SceneTransactions.cpp#L390)、[两端覆盖](../../../../Engine/Scene/SceneTransactions.cpp#L559)、[历史重放](../../../../Editor/Commands/EditHistory.cpp#L329) | [组](../../../../build/I02-D02-T03/final-verify/group.log)与双后端逐轮对照依赖、重挂、删除、稳定实体和两种基色。[过期目标](../../../../build/I02-D02-T03/final-verify/guard.log)、[材质互换与位置](../../../../build/I02-D02-T03/final-verify/extra.log)、[重开前后法线](../../../../build/I02-D02-T03/final-verify/endpoints.log)覆盖歧义、单实例冲突、资源超限和固定端点往返。新文件、旧组或更晚的刷新不改变历史端点 |
| [确认重建](specs/static-scene/spec.md#L48) · 3 | [删除闭包及父级](../../../../Engine/Scene/Scene.cpp#L563)、[计划复核](../../../../Editor/Session/AssetBrowser.cpp#L449)、[相机与提交](../../../../Editor/Commands/EditHistory.cpp#L475) | [组与相机](../../../../build/I02-D02-T03/final-verify/extra.log)、[附加成员](../../../../build/I02-D02-T03/final-verify/members.log)、[跨组拒绝](../../../../build/I02-D02-T03/final-verify/replacement.log)和实窗核对准备后取消、拓扑重建、父引用无效、闭包或相机变化、旧句柄失效和重放 |
| [浏览器与决定](specs/editor-asset-browser/spec.md#L5) · 7 | [候选与进度](../../../../Editor/Session/AssetBrowser.cpp#L359)、[按下与确认](../../../../Editor/Panels/AssetPanel.cpp#L298)、[影响查看](../../../../Editor/Panels/ModelImpact.cpp#L330)、[复查](../../../../Editor/Session/AssetBrowser.cpp#L1054)、[完整接受](../../../../Runtime/Frame.cpp#L1213) | [浏览器](../../../../build/I02-D02-T03/final-verify/browser.log)核对共享加载、取消、无实例、同版、保留与恢复、失效及驻留回执。[双击](../../../../build/I02-D02-T03/final-verify/clicks.log)、[新增节点](../../../../build/I02-D02-T03/final-verify/added.log)、[分页](../../../../build/I02-D02-T03/final-verify/pages.log)及[按住期间改源](../../../../build/I02-D02-T03/final-verify/FinalGL/recheckFailed.png)核对两次决定、差异定位和旧确认拒绝 |
| [保存点与来源](specs/scene-document-persistence/spec.md#L5) · 4 | [实际来源](../../../../Editor/Session/SceneDocuments.cpp#L169)、[保存点](../../../../Editor/Session/SceneSavepoint.cpp#L47)、[写出引用](../../../../Editor/Session/SceneDocumentWrite.cpp#L204)、[旧回执](../../../../Editor/Session/SceneDocuments.cpp#L854)、[打开核验](../../../../Editor/Session/SceneDocumentAssets.cpp#L138) | [保留说明](../../../../build/I02-D02-T03/final-verify/FinalGL/kept.png)、[联合读写](../../../../build/I02-D02-T03/final-verify/browser.log)、[引用](../../../../build/I02-D02-T03/final-verify/references.log)、[操作决定](../../../../build/I02-D02-T03/final-verify/decisions.log)及双后端复测无星号失配拒写、还原后重试、采用或重建后保存和冷重开、保存两侧历史、再次改源和迟到快照 |

| OpenSpec verify 维度 | 核对结果 |
|---|---|
| 完整性 | [工件状态](../../../../build/I02-D02-T03/final-verify/status.json)为 spec-driven，四类工件齐全。[签收时任务](../../../../build/I02-D02-T03/final-verify/apply.json) 17/20，三项 CRITICAL 均为 A 收尾。8.1 以本节终验完成，8.2 须同步并归档，8.3 须完成移后复查及承接登记 |
| 正确性 | [逐项比对](../../../../build/I02-D02-T03/final-verify/plan.log)为新增 1 条、修改 4 条，无删除或改名。5/5 条要求与 28/28 个场景有对应实现和证据 |
| 一致性 | [同批证据](design.md#evidence)、[保守关联](design.md#mapping)、[事务与重放](design.md#transaction)、[候选身份](design.md#candidate)和[保存后果](design.md#persistence)与实际实现一致。正式构建无临时验证依赖，未改变 v1 或扩大任意重排的兼容范围 |

除上述按顺序完成的收尾任务外，未发现缺失实现或设计偏离。无警告、建议或未核对的维度。

<a id="archive-result"></a>
## 归档结果 · 2027-01-01

- **主规格**　[逐项合并](../../../../build/I02-D02-T03/final-verify/sync.log)修改[模型导入](../../../specs/static-gltf-import/spec.md)与[资产浏览器](../../../specs/editor-asset-browser/spec.md)各 1 条、[场景事务](../../../specs/static-scene/spec.md) 2 条，在[场景文档](../../../specs/scene-document-persistence/spec.md)新增 1 条。原有 11 个相关场景逐字保留并维持顺序，新增 17 个。用途和其余 66 条要求未动。[移前回读](../../../../build/I02-D02-T03/final-verify/readback.log)与[移后回读](../../../../build/I02-D02-T03/final-verify/post-sync.log)均无待合并项。
- **归档**　严格校验通过，[单项](../../../../build/I02-D02-T03/final-verify/before-change.json) 1/1、[主规格](../../../../build/I02-D02-T03/final-verify/before-specs.json) 57/57、[全量](../../../../build/I02-D02-T03/final-verify/before-all.json) 58/58。[移前](../../../../build/I02-D02-T03/final-verify/list-before.json) 18/20，8.2 包含归档，8.3 依赖移后检查。按维护者授权执行 `openspec archive classify-model-refresh-and-preserve-overrides --skip-specs --yes --json`。[回执](../../../../build/I02-D02-T03/final-verify/archive.json)确认未再次同步。元数据、提案、设计、任务、4 份增量及签收阅读副本共 9 件，[移前](../../../../build/I02-D02-T03/final-verify/before-move.json)与[移后](../../../../build/I02-D02-T03/final-verify/after-move.json)摘要逐件相同。
- **追溯与检查**　[重定位](../../../../build/I02-D02-T03/final-verify/relocated.log)后，直接从签收原件生成的[阅读副本](review-signed.md#b5-signoff)与归档副本逐字节一致，SHA-256 为 `af16320e4bebf420fe4d558bd0dd20cb1ed73ed3806d5f03875e0db55053031f`。核对[链接](../../../../build/I02-D02-T03/final-verify/links-moved.log)、[签收输入及回执](../../../../build/I02-D02-T03/final-verify/guard-moved.log)后，[活动列表](../../../../build/I02-D02-T03/final-verify/list-after.json)为空，[主规格](../../../../build/I02-D02-T03/final-verify/after-specs.json)与[全量](../../../../build/I02-D02-T03/final-verify/after-all.json)严格校验均通过 57/57。
- **承接关系**　[前置 T02](../2027-01-01-track-scene-savepoints-by-content/tasks.md#archive-result)已归档。本 change 完整承接 [I02-D02-T03](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t03)，无拆分遗漏。[试用 24](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)的刷新、覆盖和保留行为已验证，后由 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。下一可调度项为 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)。T04 阴影重开、[T05 导出](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05)及 [D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)尚未完成，[I02](../../../../Docs/Iteration.md#i02) 继续保留在活动计划。

**最终结论**　20/20 项完成，OpenSpec verify 的三项收尾提示已逐项解除，无未关闭问题、警告、建议或未核对维度。保留上述验证限制。[复位前检查](../../../../build/I02-D02-T03/final-verify/guard.py)核对通过后，用[模板](../../../../Docs/CodeReview.md.tpl)复位问题单。未启动下一项，Git 由维护者提交。
