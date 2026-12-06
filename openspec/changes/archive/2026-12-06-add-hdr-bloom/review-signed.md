# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | B 第二次整改复核通过。CR-001 至 CR-003 全部关闭，当前版本已签收，待 A 最终验证 |
| 模式 / 关联范围 | D15-T05 HDR Bloom，`add-hdr-bloom`。 [设计](design.md) · [实施与证据](tasks.md) |
| Agent-A / Agent-B 会话 | A 为 D15-T05 开发会话，B 为维护者指定的本次独立审查会话 |
| B 签收版本 | 基准 `c075d19ecd073a2ab3fcfc50ef6fe9546e4a1c66`，含 B 第一次复核的注释及本轮 CR-002 修正。按清单核对未暂存实现、新增文件、正式产物、回放及实际链接库。 [第二次整改输入指纹](../../../../build/d15-t05/a-fix-2/handoff.json) |
| A 建议的审查档位 | Y（GPT-6.2 Astra，`high`）。重点检查绝对阈值的一次预曝光和奇数尾格归一化、图内合成与实际显示消费的身份、双 View 剩余预算与旁路确认，以及下游程序换代对两个历史前驱的影响。可以用现有逐项原生回放独立核对。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 独立 Codex 会话。档位、具体模型及推理级别待维护者确认。 |
| 审查覆盖 / 排除项 | Bloom 图及 Shader ABI、共享 HDR 尾段、状态确认、编辑与 v1 事务，及其直接消费者。D15-T06 显示扩展、D15-T07 阶段出口和 D18-T05 flare 按各自工作包跟踪。 |
| 检查入口、结果与限制 | A 重建 Windows x64 Debug／Release 正式产品并完成隐藏启动。以本轮 Release 原生回放验证存活背景及真实基线容量拒绝，设备为 Intel RaptorLake-S Mobile Graphics，OpenGL 4.6，驱动 32.0.101.6129。 [第二次整改验证](tasks.md#a-correction-2) |

## 问题与整改

### CR-001 [P1] Bloom 常量上传触顶会使本可提交的主视口退回旧画面

- **位置**　`DeclareBloom` 每级新增一次常量上传（Bloom.cpp:140）。`DeclareView` 将其统一标为 `ForwardView`。`TryFrame` 在录制前检查上传容量，超限后的单路分支在 Frame.cpp:1373–1396。 [Bloom 子图](../../../../Engine/Renderer/PostProcess/Bloom.cpp) · [共享 HDR 尾段](../../../../Engine/Renderer/Paths/Forward.cpp) · [Runtime](../../../../Runtime/Frame.cpp)
- **依据**　当 Bloom 增量超出预算且前序 HDR 能交付时，该 View 应接受基线输出、保留请求并报告旁路原因。 [View 准入规格](specs/view-preparation/spec.md) · [设计决定](design.md#以本轮实际图的剩余容量准入)
- **问题**　单路 Physical Lighting、无表面预览和其他可撤回的屏幕效果时，High 的五笔 32 B 上传可单独触发 `ExceedsLimit`。本机正式 `DeviceHost::CheckUploadCapacity` 对 4094 笔小写入返回 `Ready`，加五笔后返回 `ExceedsLimit`（设备上限 4096）。Runtime 此时走 `RebuildWithoutViewport`，失去本应可发布的正常帧。若同路还有 SSR、接触阴影或 AO，代码会先撤这些上游工作。该判断发生在命令列表打开之前。 [B 边界实测](../../../../build/d15-t05/b/boundaries.log)
- **整改与验证要求**　让上传预检能识别并旁路致使基线超限的该路 Bloom，然后按真实存活上传重新准入。用一笔接近上传上限的单 View 工作先确认 Off 正常，再开 High，核对正常颜色获得新票据、前序效果保留、Bloom 有具体容量原因。释放额度后 High 应恢复；基线自身也超限时应保留原有失败结果。
- [x] A 已整改并自检
- A 修正与证据　为 Bloom 常量标记所属分支，用编译后的存活账单试算旁路，保持上游和其他消费者。实际重组后重新预检才录制。Off 的 4094 笔写入在票据 839 获准，High 的 4099 笔被设备拒绝。随后只撤 Bloom，4094 笔重新获准并以票据 840 接受含 SSR、雾及 TAA 的正常画面。额度恢复后的 High 票据 841 在必需写入也过限时继续有效。双路票据 845 保留主 View High，只旁路离屏 Bloom。 [上传回放](../../../../build/d15-t05/a-fix-1/upload-boundary.log)
- [x] B 已复核通过
- B 复核与证据　已对照 `ForwardBloom` 的逐级标记、所属 View 的 Pass 范围、存活上传试算与重建后的设备预检。B 重放 Release 硬上限序列：Off 的 4094 笔获准，High 的 4099 笔被拒，重组以 4094 笔取得新票据 794，保留 SSR、雾、TAA。解除压力后 High 在票据 795 恢复，必需上传也超限时保留该票据。双路在票据 799 共同交付，只旁路离屏 Bloom。 [B 上传回放](../../../../build/d15-t05/b-recheck-1/upload-boundary.log)

### CR-002 [P2] 显式读者保活的折射背景未计入 Bloom 的剩余附件预算

- **位置**　`CheckPreparedAttachmentBytes`（Forward.cpp:1188）按折射绘制批次决定背景费用，`LensEffectsForGraph` 据此准入 Bloom。`AddRefractionAndSortedTransparency`（同文件 3383 行）还会为显式的 `refractionBackground` 需求声明完整 mip 链。 [附件定价和图声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [显式背景接口](../../../../Engine/Renderer/Paths/Forward.hpp)
- **依据**　Bloom 只可使用该 View 当前计划的剩余容量。现行规格允许同图独立读者使用透明前背景，并规定无存活读者时裁掉该分支。 [Bloom 规格](specs/view-preparation/spec.md) · [现行背景合同](../../../specs/view-preparation/spec.md#requirement-scope-the-refraction-background-to-the-live-view-graph)
- **问题**　取 2048 × 2048 全矩形、Forward / None、无缩放、无折射 Draw，由同图后继显式采样背景。D32、工作 HDR 和显示色共 67,108,864 B，背景占 44,739,240 B，基线可独立交付。正式 `PrepareBloom` 的 High 计划另需 55,869,440 B。当前判断只见 122,978,304 B；算上存活背景为 **167,717,544 B**，超过单 View 的 134,217,728 B。于是会声明本应旁路的 Bloom。整图池另有额度，不能替代逐 View 的判断。 [B 容量核算](../../../../build/d15-t05/b/boundaries.log)
- **整改与验证要求**　区分背景 mip 链的实际消费者和后段 D32 的实际写者。以上述布局对照存活与裁掉的独立背景读者：前者应继续交付正常基线及 `AttachmentCapacity`，后者应允许 High。两组均无折射 Draw，合成深度应沿用原 D32。
- [x] A 已整改并自检
- A 修正与证据　独立背景的 mip 链与折射 Draw 的后段 D32 分别计费。编译计划确认背景读者存活且组合超限时，只撤该 View 的 Bloom。全矩形 2048 × 2048 无折射 Draw，裁掉读者时票据 14 接受 High，保活读者时票据 15 确认 `AttachmentCapacity`，且真实复制背景末级。1792 × 1792 的同一读者与 High 在票据 16 同时交付。各次合成沿用原 D32。 [附件回放](../../../../build/d15-t05/a-fix-1/background-boundary.log)
- [x] B 已复核通过
- **B 第一次复核未通过。** 原 2048 × 2048 用例已修正。B 重放时，读者被裁掉的一帧以票据 15 接受 High，读者存活的一帧以票据 16 接受 `AttachmentCapacity`。1792 × 1792 时读者与 High 同时交付。 [原边界复验](../../../../build/d15-t05/b-recheck-1/background-boundary.log)
- **第一次复核的反例**　取相同场景、无折射 Draw、单离屏 View、Forward / None，改为 2080 × 2080 全矩形。裁掉读者时 High 成功（整图 126,851,608 B）；保活读者时 Off 也成功（115,370,376 B，票据 15，沿用原 D32）。保活读者并只将 Off 改为 High，连续四次编译返回 `Transient plan exceeds byte budget`，图预算为 167,772,164 B。离屏新票据为 0，最近 Bloom 仍属票据 15。B 使用交接的实际库和相同读者，保留正式编译预算，只增加上述对照与编译错误输出。 [B 原生反例](../../../../build/d15-t05/b-recheck-1/background-compile.log) · [回放用例](../../../../build/d15-t05/b-recheck-1/BloomReplay.cpp)
- **第一次复核记录的根因与验收条件**　`TryFrame` 在编译失败时直接进入 `RejectGraphAdmission`（Frame.cpp:1383），逐 View 的存活背景结算在取到成功计划后才运行（1392 行）。请让这类已知可能因显式背景而超限的候选，在失去整路输出前有机会只撤该路 Bloom，再以真实基线图核对容量。用更新后的 Runtime 观察入口重放 2080 三组对照：最后一组须保留读者与原 D32，以新票据确认 `AttachmentCapacity`。同时保留 2048 与 1792 两组的结果及基线自身过限时的正常拒绝。 [Runtime 准入顺序](../../../../Runtime/Frame.cpp) · [图编译容量检查](../../../../Engine/Renderer/RenderGraph/GraphPlanStorage.cpp)
- A 第二次修正与证据　图编译完成活性和导出校验后，先让 Runtime 以存活的背景基础级复制和 Bloom 合成为依据结算逐 View 额度。旁路仅撤对应 View 的 Bloom。2080 × 2080 对照中，裁掉读者的 High 以票据 14 交付，读者存活的 Off 以票据 15 交付。同一读者和 High 请求重组后以票据 16 确认 `AttachmentCapacity`，保留原 D32，并实际复制背景末级。三组使用 167,772,164 B 整图预算。加入 64 MiB 的独立存活附件后，撤去 Bloom 的基线仍被此预算拒绝，保留票据 16。2048 与 1792 的原对照也通过。 [2080 回放](../../../../build/d15-t05/a-fix-2/background-compile.log) · [原边界复验](../../../../build/d15-t05/a-fix-2/background-boundary.log)
- **B 第二次复核通过。** 核对图编译顺序、基础级复制与上层 mip 的依赖及各 View 独立重组。编译器在导出检查后交付同步借用的存活 Pass 清单，仅当本路背景复制与 Bloom 合成都存活且合计超限时，Runtime 才撤该路 Bloom；基线重建后再次按正式预算编译。B 在相同 Intel OpenGL 4.6 设备独立重放：2080 × 2080 裁掉读者时 High 取得票据 14，读者存活时 Off 取得票据 15，同一读者重新请求 High 时以票据 16 确认 `AttachmentCapacity`。原 D32 与前序 HDR 匹配，High 请求保留，末级背景实际读回。基线另加 64 MiB 后触发 `TransientBudgetExceeded`，保留票据 16。2048 × 2048 按读者活性分别接受 High 或旁路；1792 × 1792 同时接受背景与 High。 [B 2080 回放](../../../../build/d15-t05/b-recheck-2/background-compile.log) · [B 原边界回放](../../../../build/d15-t05/b-recheck-2/background-boundary.log)

### CR-003 [P2] Bloom 对象或质量字段发生词法上溢时丢失 JSON 路径

- **位置**　`SceneJsonNumberLocation::Observe` 只登记 `threshold` 和 `intensity`（SceneDocumentRead.cpp:97）。`SceneJsonSax::parse_error` 在其他 Bloom 位置把 406 交回通用解析器（同文件 168 行），Open 作业沿用异常正文。 [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp) · [Open 作业](../../../../Editor/Session/SceneDocuments.cpp)
- **依据**　Bloom 对象或成员类型非法时，候选须被拒绝，诊断须指出文件及具体的 Bloom 路径。 [v1 持久化规格](specs/scene-document-persistence/spec.md)
- **问题**　B 直接调用正式 Release 解码器。分别令 `bloom` 为 `1e400`，或令完整对象的 `quality` 为 `1e400`，均只返回 `[json.exception.out_of_range.406] number overflow parsing '1e400'`。错误发生在 DOM 字段类型检查之前；Open 作业可补文件名，但无法补回字段路径。相同字面量放在 `threshold` 时正确给出 `/mainView/requested/bloom/threshold`。 [解码器对照输出](../../../../build/d15-t05/b/boundaries.log)
- **整改与验证要求**　保留词法失败发生时的 Bloom 位置。通过正式 Open 分别验证上述两笔候选，诊断须包含文件及 `/mainView/requested/bloom` 或 `/mainView/requested/bloom/quality`，原活动场景、请求和路径仍有效。保留现有阈值溢出的字段诊断。
- [x] A 已整改并自检
- A 修正与证据　SAX 在 DOM 完成前保留 Bloom 对象与直接成员的位置。实际 Open 分别报告带文件名的 `/mainView/requested/bloom` 与 `/mainView/requested/bloom/quality`，阈值上溢的位置也通过复验。错误类型的嵌套成员和未知成员仍能定位，活动 Scene、文档版本、路径和合法 High 请求继续有效。 [Open 回放](../../../../build/d15-t05/a-fix-1/document.log)
- [x] B 已复核通过
- B 复核与证据　已检查 SAX 记录直接成员名的寿命及对象结束时的状态清理。B 用正式 Open 重放 `bloom: 1e400`、`quality: 1e400`、嵌套非法值、未知成员和阈值上溢，分别得到文件名及对应字段路径。失败前后的活动 Scene、版本、路径与合法 High 请求一致，随后正常重开和保存通过。 [B 文档回放](../../../../build/d15-t05/b-recheck-1/document.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| `PostProcess/Bloom.{hpp,cpp}`、四个 Bloom 片元、BloomCommon | 补充层级规划、临时附件和全画布合成职责 | 补充逻辑附件字节及程序角色前提；保留图失败后丢弃本次尝试的合同 | 补明最粗层直接作为重建起点、粗层步长和单层路径。核对 Shader 中曝光阈值、实际面积、尾格中心、alpha 和留边的说明 | 已复核附件与上传准入 |
| `Paths/Forward.{hpp,cpp}`、`Materials/StaticGpu.{hpp,cpp}`、`ForwardShaderKeys.hpp`、`ForwardShaderPreparation.cpp` | 核对设备程序、帧槽和两路独立镜头计划 | 校正全屏键范围终点，补明图尝试的容量回执与帧槽规划寿命 | 核对可选程序的活动槽、就绪检查及 DoF → Bloom → 显示的实际连接 | 两项均已复核 |
| `View.{hpp,cpp}`、`Prepare/ViewPreparation.{hpp,cpp}`、`Runtime/Frame.cpp` | 说明每 View 持有请求、主 View 的持久化边界 | 补明最近正常回执的借用寿命，以及显示时仍须匹配提交票据 | 补明同票据双 View 的 Pass 和纹理版本配对；复查 TAA 与反射历史的独立生产点 | 上传旁路已复核 |
| `ConfirmNumber.hpp`、`PhysicalInspector.cpp`、`Workspace.{hpp,cpp}`、`EditorSession.cpp` | 核对共享数值输入、编辑意图和会话提交责任 | 补明未确认或解析失败的返回值；整组请求交当前 Scene / View 事务处理 | 将渲染比例控件的错位说明移回其函数；核对旧票据、等待和诊断展示 | 本轮未发现独立的控件注释缺口 |
| `SceneDocument.hpp`、`SceneDocument{Read,Write}.cpp` | 核对 v1 默认值、完整对象解码和快照写入 | 检查省略、显式 null、越界、词法错误及拒绝后的状态归属 | 核对带预设的 Off、枚举字串及 SAX 报错位置 | 路径定位已复核 |
| `Engine/CMakeLists.txt`、`Editor/CMakeLists.txt`、`ProductVariants.{hpp,cpp}`、Bloom 接口和四份产品 JSON | 核对生成接口、四个产品角色及编辑器共享头的注册 | 核对 ABI、阶段源、Shader 产品目标与 Runtime 包清单 | 核对编译生成的依赖文件覆盖传递 include，沿用现有构建说明 | 本轮未发现注释缺口 |
| `RenderGraph/GraphCompiler.{hpp,cpp}`、`GraphResources.hpp` | 核对封存图的活性判定、导出校验、存储规划顺序 | 准入回调同步借用 Pass 和上下文；拒绝时以 `LivePassesRejected` 结束本次编译 | `Forward` 记录背景基础级的 Pass 身份，`Runtime` 据此逐路重组；真实存储超限仍走原拒绝处理 | 已复核 |

第一次整改另核对 `FrameGraph.hpp` 的上传分类、Frame.cpp 的试算与重建、面板两种上传旁路原因，以及 v1 的对象与成员定位；在 `Paths/Forward.hpp` 补明逐路旁路原因的寿命、背景结算需要成功编译的计划。第二次整改已将该前提更新为同图的存活 Pass 清单。B 核对了声明、生产者和调用处的说明，现有注释与实测顺序一致。

## 本轮验收与留存

- **代码正确性**　CR-001、CR-003 在第一次复核通过，CR-002 在第二次复核通过。全部 3 项关闭，B 签收本轮工作区版本。
- **注释可读性**　已核对本轮 35 个生产输入，在 8 个 C++ 文件补充或校正注释。与补注前逐文件比较，所有非注释行一致。两次整改的注释复核见上表。第二次复核确认新增编译接口的借用、拒绝及基线重组合同，签收源码与 A 第二次交接一致。
- **版本与复用**　HEAD 与 A 的基准一致。B 补注前逐项核对交接清单的生产输入、合同、链接库、产品、回放输入及证据指纹。复用 A 的双配置正式构建、ABI、三路径、双 View、历史换代、编辑和成本记录。 [A 输入清单](../../../../build/d15-t05/a/handoff.json) · [A 检查记录](tasks.md#a-verification)
- **B 实测**　Intel OpenGL 4.6 上独立重放 Release 像素检查。曝光 1 / 2 的均匀区增量分别为 0.5 / 1.0，Low / High 的末角足迹为 64 / 1024，1 × 7 的最粗层为 2.2832，饱和值为 65504。另链接正式 Release 库核对附件数值、设备上传预检及 v1 解码。B 未重跑完整产品构建、其他驱动、整套场景序列或性能采样。 [B 像素日志](../../../../build/d15-t05/b/pixels-b.log) · [B 定向检查](../../../../build/d15-t05/b/ReviewBoundaries.cpp) · [边界结果](../../../../build/d15-t05/b/boundaries.log)
- **A 整改自检**　三个 CR 的定向原生回放通过，另复验三路径和双 View、SSR／TAA 历史以及双配置启动。新增审查触点为图上传来源字段及重新准入入口。 [整改记录](tasks.md#a-correction-1)
- **B 第一次整改复核的输入与限制**　补注前核对 A 整改清单全部 36 个生产文件、12 项合同、756 项产品、23 个链接库、18 项回放输入、17 项证据及 6 项复用记录，SHA-256 均匹配。B 在同一 Intel OpenGL 4.6 设备重放三个定向入口，另链接 Release 反例。复用 A 的双配置构建及启动、三路径和历史换代结果；本轮未实测在途上传等待，未重采性能。 [整改清单](../../../../build/d15-t05/a-fix-1/handoff.json)
- **A 第二次整改自检**　2080 反例、原 2048 与 1792 对照、基线自身容量拒绝均通过。下一轮需复核活性与存储规划之间的调用合同，以及 Runtime 对本路回退决定的使用。 [整改记录](tasks.md#a-correction-2)
- **B 最终签收**　基准 `c075d19ecd073a2ab3fcfc50ef6fe9546e4a1c66` 加 A 第二次交接的全部工作区生产输入。核对 39 个生产文件、12 项合同、756 项产品、23 个链接库、21 项回放输入、17 项证据与 9 项复用记录。交接清单 SHA-256 为 `bef9cfb1acbded2771ff2dd0c30dd9c14ac8b23888001033c00b4d93aa0fd4b2`。B 写入验收记录后，以签收清单定位最终问题单、tasks 和 B 的五份日志。 [A 输入清单](../../../../build/d15-t05/a-fix-2/handoff.json) · [B 签收清单](../../../../build/d15-t05/b-recheck-2/signed-inputs.json)
- **相邻回归和限制**　B 用匹配的 Release 回放复验上传超限后正常出图、双 View、文档拒绝的字段路径与事务保留，以及正式 Shader 的曝光、超白和奇数边缘。复用 A 本轮 Debug / Release 构建、隐藏启动、三路径和历史换代证据。未新增其他驱动、在途上传等待或性能采样。 [上传](../../../../build/d15-t05/b-recheck-2/upload-boundary.log) · [文档](../../../../build/d15-t05/b-recheck-2/document.log) · [像素](../../../../build/d15-t05/b-recheck-2/pixels.log)
- **A 最终验证与归档**　B 签收完成。7.1–7.3 由 A 执行，归档成功后再按模板重置本单。
