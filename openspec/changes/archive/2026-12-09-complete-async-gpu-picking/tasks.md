# Tasks

## 1. 点击路由与选择有效期

- [x] 1.1 在统一输入路由接入主视口单击和已接受图像映射。以包含实际事件位置移动、同批 Press/Release 和遮盖窗口的输入批次检查消费唯一性，再用带留边、裁剪、非整数窗口比例及 renderRect 偏移的不对称图像，核对有效点的左上原点像素与留边拒绝。手柄、相机、文本和模态使用已有输入路径，诊断和旧色无拾取资格。 [输入设计](design.md#pick-intent) · [输入规格](specs/editor-session-input/spec.md)
- [x] 1.2 在 EditorSession 建立统一选择意图顺序和映射代校验。以按已知时序交付的完成值核对连续点击、同一行重选、清空、删除后槽复用和场景替换。对同一请求分别改变 resize、DPI 或相机版本，再用相同取景的正常输出换代作为正例。当前 NoHit 清空，迟到命中及背景均保留当前选择。 [选择规格](specs/editor-domain-edits/spec.md)

## 2. 静态覆盖、整数 ID 与图标

- [x] 2.1 从实际可绘记录和 SceneFrame 生成请求独有的 pick index 表。用同一实体多个图元、同一模型的两个实例、`0`、最后合法值和紧邻越界值验证映射，在容量计算入口验证超出非零 `uint32_t` 时拒绝。当前覆盖已有身份边界即可，容量检查无需创建巨型场景。 [ID 设计](design.md#pick-raster) · [覆盖规格](specs/editor-viewport-output/spec.md)
- [x] 2.2 将整数拾取角色接入正式 Shader 构建、反射和准备，按真实生产者重放几何、alpha 和深度胜出规则。用同一不对称夹具运行当前 Forward、Forward+ 和 Deferred 的代表性原生像素，覆盖实例、MASK 孔洞、Unlit/扩展、近远或共面交叠、透射入口、普通 BLEND 穿透及天空。以预期实体和真实整数值为准。针对一处会改变实际覆盖的程序不匹配证明拾取拒绝，物理 View 仍可用。 [光栅设计](design.md#pick-raster) · [构建入口](../../../../Docs/Build.md)
- [x] 2.3 以实际被采样的叠加记录提供 CPU 图标候选，复用配对深度的锚点判断。沿同一原生夹具比较可见重叠图标、藏在前景后的图标和叠加未接受时的几何结果，验证稳定显示像素与带 jitter 的 renderRect 匹配。取到图标实体时核对与几何共享的请求身份表。 [图标设计](design.md#pick-icons)

## 3. 正常图复制、非阻塞完成与应用

- [x] 3.1 把 ID 与单像素 Copy→Staging 接入实际正常主 View 的图依赖及上传、附件预算。核对有请求的实际存活 Pass、整数版本和 copy 源坐标，并以空闲、主视口隐藏而离屏 View 存活、拾取专属准入拒绝三个状态验证裁剪与普通输出保留。只在已证明的真实预算入口加入定向检查。 [图编排规格](specs/editor-frame-graph/spec.md) · [读回设计](design.md#pick-readback)
- [x] 3.2 接入有界 staging/EventQuery 轮转和实际提交回执。在原生链上记录 Copy、录制恢复/Close、接受票据、Set、后续 Poll、Map/Unmap 与 pitch。用可控的 Pending、已发前缀失败和槽占满试验，证明在途取消保留资源、假票据或后继票据无法发表数据、复用后可处理最新请求。核对无拾取主动调用阻塞等待，复用现有退出收拢与 RHI 原生验证。 [寿命设计](design.md#pick-readback) · [完成查询合同](../../../specs/opengl-completion-queries/spec.md)
- [x] 3.3 让 Runtime 在后续轮将收拢的结果交会话，并在本轮编辑与输入后应用。通过一次实际延后应用的点击验证 Inspector、层级树与轮廓随后跟随，再以完成与新选择在同轮到达的时序检查新意图胜出。身份解码失败与过期结果按选择合同落定。 [选择规格](specs/editor-domain-edits/spec.md)

## 4. A 集成检查与交审

- [x] 4.1 构建受影响的产品和产品 Shader，运行受影响的既有启动检查及 Windows OpenGL Release 主视口联测。复用前述像素夹具，在同一有缩放和 jitter 的普通视口串联点击、票据、实际实体、背景及失效，并用采样输入匹配的普通帧核对拾取专用工作不会改变物理显示或提前确认 View 历史。涉及公开 ABI 时核对 Debug/Release 产物和直接消费者。开发探针和夹具存放在 `build/d16-t04/`，在本清单记录实际命令、配置、源码和包身份、结果及未覆盖范围。独立风险已有匹配证据即结束检查。 [验证约定](../../../../.agents/skills/physara-verification/SKILL.md) · [构建说明](../../../../Docs/Build.md)
- [x] 4.2 A 在本地检查通过后登记同一版本的源码、Shader 包、程序、夹具和实际提交证据，并在活页按分级记录建议的 B 档位。具体理由应覆盖静态遮挡重放、同一票据与在途退休，以及较新选择拦截旧结果的联合风险。交接时 B 审查及签收项保持待办。 [问题单](review-signed.md) · [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与复核

- [x] 5.1 B 核对交接版本及匹配证据，独立检查输入和取景、覆盖/图标与图准入、实际提交与结果寿命。2026-12-09 首审登记 CR-001 至 CR-004，补齐源码注释并记录原生对照。四项均待 A 整改，实际调度档位、模型与推理级别待维护者确认。 [本轮问题单与证据](review-signed.md) · [独立审查流程](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.2 A 完成 CR-001 至 CR-005 的两轮整改，按各轮实际产物运行问题对应的验证，记录整改版本、验证范围及需 B 核对的证据。 [首审整改](#a-correction-1) · [CR-005 整改](#a-correction-2) · [问题单](review-signed.md)
- [x] 5.3 B 独立复核两轮整改及注释，CR-001 至 CR-005 全部关闭，已签收第二次整改工作区与匹配产物。 [B 签收记录](#b-recheck-2) · [当前问题单](review-signed.md)

## 6. A 最终验证、规格同步与归档

- [x] 6.1 A 核对最终签收源码、产品、包与夹具身份，在相符的版本上完成正常拾取及叠加缺席回放，验证命中、迟到结果和失败回退。 [最终验证记录](#a-final-verify)
- [x] 6.2 完成四份规格同步与严格校验，保留签收问题单，归档 Change 并更新下一工作包入口。核对归档记录和链接后按模板重置活页。 [归档记录](#archive-closeout)

<a id="a-local-evidence"></a>
### A 本地验证与交审输入

- **构建与启动。** Windows x64、MSVC 和 Windows SDK 10.0.26100.0。对 Debug 和 Release 执行 `cmake --build build --config <配置> --target Physara --parallel 6`，本机显式指定 `WindowsTargetPlatformVersion` 与 `WindowsSdkDir`。产品和生成 Shader 均成功，两个 `Physara.exe` 均以 `--hidden --poll-limit=32 --width=1000 --height=640` 退出 0。产物与日志为 `build/d16-t04/{Debug,Release}-final.log` 和 `{Debug,Release}-smoke-final.log`。
- **原生入口。** 在仓库根运行 `python build/d16-t04/PrepareProbe.py` 生成夹具和探针源码，再通过 `build/d16-t04/CompileProbe.cmd` 链接 Release 产品对象和正式库。运行 `build/d16-t04/native/PickProbe.exe D:/MyWorkSpace/Physara/build/d16-t04`，另依次传 `unavailable`、`bad-coverage`、`no-overlay`。四组独立的 `native-*.log` 均退出 0，设备为 Intel RaptorLake-S Mobile、OpenGL 4.6，驱动 32.0.101.6129。
- **输入与选择。** 同批 Press/Release 后继续移动仍命中按下点，Alt、浮动窗口遮盖、裁剪和留边排除请求。Base Color 诊断无请求，切换 Direct Lighting 后有实际几何结果。相同值重选、新点击、DPI/尺寸/相机变化、删除并撤销后换代和文档替换均使旧结果无资格。隐藏主视口后离屏 View 仍取得自己的提交。Inspector 与层级树按会话选择读取，正常输出的覆盖和 Gizmo 继续按同一选择刷新。
- **像素与覆盖。** 同一非对称夹具覆盖 Forward、Forward+ 与 Deferred，包括共享模型的不同实例、多图元、负缩放 MASK 的孔洞与 Unlit、被前景遮住的图标、可见重叠图标、普通 BLEND 与透射入口。实际 `R32_UINT` 的 row pitch 为 4，最大捕获表索引为 7。截短一项后的紧邻越界数据走失败路径，真实 `0` 清空选择。读 ID 后的物理显示像素与空闲控制一致。同 ABI 但改变覆盖的本地包被拒，缺失包和叠加旁路的各自行为也通过。
- **完成与压力。** 试验拦截真实 GL fence 的完成观察，记录两次零时限 poll，ready 前四字节 Read Map 为零。三个读回位置都被占用时只保留最新等待意图。已发 Copy 的 Validation 恢复例中，失败前缀取得票据 58，接受颜色仍属 57，新的请求恢复。无可接受票据的 GL 原生错误单独观察到受控退出，记录在 `native-terminal-gl-fault.log`。临时图池预留在 13,275,560 字节的普通计划上触发拾取容量拒绝，主图继续，释放后恢复。TAA 拾取票据 78 在正常色与其成对历史发布到 79 后仍能交付。
- **证据边界。** Probe 通过实际 EditorSession、正常图及本机 OpenGL 执行，故障和容量注入仅在本地夹具。未做不同驱动或 Vulkan 回放。实际版本、构建产物、所有配置 Shader 包、链接输入与夹具摘要登记在 `build/d16-t04/a-handoff/handoff.json`。待独立 B 核对版本与风险后再进入签收流程。 [当前问题单](review-signed.md)

<a id="a-correction-1"></a>
### A 首审整改与自检

- **CR-001，源码接口。** 将拾取的阶段 IO 作为 `StaticForward` 源声明的具名变体。正式 Shader 工具和 SourceReload 从同一文件生成完整接口。两配置的 `StaticViewportPick` ABI 均为 `9f338f09088ac1a295f0235bb66e6ac8b0f3c51dd84e941b89d8fd3fa855370e`。仅含仓库源码的热重载夹具由 `Runtime::RenderFrame` 驱动，首次交付完整的 377 个产品角色。共享覆盖 include 的注释变化触发 323 次增量包构建尝试，第 3 代随匹配正常票据确认，实际几何点击读回 ID 3 并换选。 [ABI 清单](../../../../build/d16-t04/a-correction-1/interface-abi.log) · [热重载与拾取回放](../../../../build/d16-t04/a-correction-1/reload.log)
- **CR-002，释放后的输入。** 真实手柄捕获后的单独释放只结束手势。已跨帧捕获后再释放和整个手势落在同一批次两组输入，均将释放后的点击路由一次，保存原内容版本 14，并以实际票据 40、44 换选到另一实体。 [有序输入回放](../../../../build/d16-t04/a-correction-1/ordered.log)
- **CR-003，图能力。** 在设备创建前屏蔽 `glDispatchCompute`，二维整数附件的清零和复制准入，实际点击读回 ID 3 和背景 0。独立存储写入图在无 Compute 配置拒绝，在正常设备配置的 2D 与 2DArray 目标均通过编译。两组都核对了正常色提交与选择。 [图形能力对照](../../../../build/d16-t04/a-correction-1/graphics-only.log) · [存储图对照](../../../../build/d16-t04/a-correction-1/storage.log)
- **CR-004，冷包和整代准入。** 冷包与热候选使用相同内容摘要和阶段代码的缺项包。两条入口都明确报告 `PickIcons` 片元的 `sceneDepth`。候选尚无图标需求时拒绝，第 3 代继续取得正常票据 4138。首次恢复夹具逐字节还原源码，活动代复用并继续交付。发布验收使用恢复遮挡读取后的合法注释修订，第 4 代正常发布，实际被遮挡位置选中模型，可见重叠位置选中图标。 [冷入口](../../../../build/d16-t04/a-correction-1/cold-icon.log) · [热准入与恢复](../../../../build/d16-t04/a-correction-1/reload.log)
- **构建与回放。** 使用 MSVC 和 Windows SDK 10.0.26100.0 构建两配置的 `Physara` 及正式 Shader，双配置 `--hidden --poll-limit=32 --width=1000 --height=640` 均退出 0。在仓库根执行 `PrepareCorrection.py`、`BuildCorrection.cmd` 和 `RunCorrection.ps1`，探针链接本次 Release 产品对象、正式库及 B 的能力注入夹具。五组定向验证和正常回放均退出 0。正常回放再次覆盖三条路径、失败前缀保留颜色、资源压力恢复及跨后续颜色票据的 TAA 拾取。原生证据来自 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。 [Release 构建](../../../../build/d16-t04/a-correction-1/Release-final.log) · [Debug 构建](../../../../build/d16-t04/a-correction-1/Debug-build.log) · [正常回放](../../../../build/d16-t04/a-correction-1/normal.log)
- **待 B 复核。** 以整改清单中的源码、生成接口、产物和夹具为准，沿四个 CR 复核行为与注释。测试中的能力注入、缺项包和源码改动均位于本地夹具。 [整改交接清单](../../../../build/d16-t04/a-correction-1/handoff.json) · [独立复核问题单](review-signed.md)

<a id="b-recheck-1"></a>
### B 第一次整改复核

- 2026-12-09，B 核对整改清单与实际工作区，独立运行 Release 正常组及五组定向回放，均退出 0。CR-001 至 CR-004 已分别复核通过。B 补注手柄事件前缀和整数附件能力行，逐项票据、实体 ID、Shader 代与证据记入活页。 [本轮问题单](review-signed.md) · [正常组](../../../../build/d16-t04/b-recheck-1/normal.log) · [热重载及图标恢复](../../../../build/d16-t04/b-recheck-1/reload.log)
- 新增 CR-005。独立生成拾取变体时，工具接受缺少根名称或基础片元输出类型无效的声明，且能打包并通过检查。此项交 A 整改，5.3 最终签收待复核。 [生成对照](../../../../build/d16-t04/b-recheck-1/schema/compare.log) · [打包与检查](../../../../build/d16-t04/b-recheck-1/schema/pack.log)

<a id="a-correction-2"></a>
### A 第二次整改与自检

- **CR-005，生成失败与输出保留。** `ResolveInterface` 先以标准规则校验完整基础声明，再展开并校验所选图形 IO。使用 B 的缺少根名称与非法 `outColor.type` 两份反例，通过 Release 正式工具分别生成基础接口和拾取接口。八次失败均退出 1。四个空输出目录未写入产物，已有的七个生成文件及时间戳逐一与失败前相符。所选变体的 `outPick.type` 非法时，派生入口也明确拒绝。 [生成回归](../../../../build/d16-t04/a-correction-2/interface-regression.log)
- **合法接口与产品。** 两条生成入口重试均成功，基础与拾取的 ABI 和生成产物摘要分别与 B 的对照一致。使用 MSVC 和 Windows SDK 10.0.26100.0 构建 Debug、Release `Physara` 及正式包，两个角色在两配置均通过产品工具的 `check`，拾取阶段摘要与 B 的记录相符。双配置 `--hidden --poll-limit=32 --width=1000 --height=640` 启动检查均退出 0。 [包与阶段摘要](../../../../build/d16-t04/a-correction-2/package-identity.log) · [Debug 构建](../../../../build/d16-t04/a-correction-2/Debug-build.log) · [Release 构建](../../../../build/d16-t04/a-correction-2/Release-build.log)
- **直接消费者。** 在仓库根用 `PrepareReplay.py`、`BuildCorrection.cmd` 与 `RunCorrection.ps1 -Modes reload` 重链并运行 Release 探针。源码夹具仅含仓库 Shader 与接口声明，正常 View 随票据 3065 发布由 377 个角色组成的第 2 代，票据 3069 读回 ID 3 并选中预期模型。原生检查覆盖 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。三条渲染路径和此前其余场景的证据见 B 的第一次复核。 [原生回放](../../../../build/d16-t04/a-correction-2/reload.log) · [B 第一次复核](#b-recheck-1)
- **交接状态。** 按 CR-005 复核校验边界和生成合同。当前版本的产品、生成接口、包、反例与原生回放输入均登记在本轮清单，等待 B 独立复核。 [整改清单](../../../../build/d16-t04/a-correction-2/handoff.json) · [当前问题单](review-signed.md)

<a id="b-recheck-2"></a>
### B 第二次整改复核与签收

- 2026-12-09，B 签收 `v2.0` 基准 `800be3b7a77679f9ad1a402778b1151fdfc16d7e` 加第二次整改工作区。CR-001 至 CR-004 沿用上轮通过结论，CR-005 本轮关闭。A 建议 X 档；维护者已指定本会话为 B，实际档位、模型与推理级别未提供。源码实现和注释均通过。 [签收问题单](review-signed.md) · [版本与输入](../../../../build/d16-t04/b-recheck-2/signed-inputs.json)
- B 重放两个原始非法声明，两入口、两种输出状态的八次调用均正确拒绝，已有七个文件的内容和修改时间保持一致。非法派生 IO 也被拒绝。恢复合法源后基础包与拾取包均和交接 Release 包逐字节一致，Debug、Release 正式包通过检查。 [生成与恢复](../../../../build/d16-t04/b-recheck-2/schema.log) · [包核对](../../../../build/d16-t04/b-recheck-2/packages.log)
- B 在本机 Intel OpenGL 4.6、驱动 32.0.101.6129 运行 Release 源码热重载和正常组，均退出 0。377 个角色随正常 View 票据 2273 生效，票据 2277 选中预期实体 ID 3；正常组覆盖三条渲染路径和过期结果。双配置整产品构建与启动引用 A 的第二次整改记录。6.1、6.2 交 A 执行。 [热重载](../../../../build/d16-t04/b-recheck-2/reload.log) · [正常组](../../../../build/d16-t04/b-recheck-2/normal.log) · [A 构建与启动](#a-correction-2)

<a id="a-final-verify"></a>
### A 最终验证

2026-12-09，核对 `v2.0` 基准 `800be3b7a77679f9ad1a402778b1151fdfc16d7e`、空暂存区与 B 签收清单。908 项身份包含 55 个工作区文件、4 个产品与工具、42 个生成接口文件、756 个 Shader 包和 45 个原生回放输入。实际签收配置以 B 记录为准，A 建议 X 档，实际档位、模型与推理级别未提供。回放前后均核对源码和产物，复用身份匹配的双配置构建证据。 [签收清单](../../../../build/d16-t04/b-recheck-2/signed-inputs.json) · [身份复核](../../../../build/d16-t04/final-verify/signed-inputs-after-replay.log)

| 验证维度 | 结果 |
| --- | --- |
| 完整性 | B 关闭 CR-001 至 CR-005 并验收注释。四份增量包含 7 条需求和 20 个场景，按当前实现和对应证据核对。A 最终验证后完成 14/15，剩余规格同步与归档。 |
| 正确性 | 同一签收 Release 探针回放可见命中、背景、非法索引、取景变化和后续意图，另外核对失败前缀、槽满恢复及叠加缺席。热重载和声明拒绝采用身份匹配的 B 回放。 |
| 一致性 | EditorSession 拥有输入顺序与结果消费资格，Renderer 重放实际几何和遮挡，Runtime 按图提交与完成查询管理读回。现有 Scene 事务、RHI 接口及物理输出的所有权与设计一致。 |

| 能力 | 实现和证据 |
| --- | --- |
| `editor-session-input` | 会话按事件位置和已接受图像判定，现有控件、相机和 Gizmo 优先。最终回放验证同批点击及后续移动、遮盖、留边和诊断切换。按下、释放与缩放控件沿用 B 已验收记录，核对当前路由。 [输入实现](../../../../Editor/Session/EditorSession.cpp) · [B 有序输入](../../../../build/d16-t04/b-recheck-1/ordered.log) |
| `editor-domain-edits` | 票据 31 以 ID 3 选中预期实体，合法背景清空选择。越界和较早意图保留当前状态，同值重选、DPI、尺寸、相机、删除后恢复及换场景均按当前身份判断。原有层级树按活实体身份解析，父级变换和连续编辑沿原事务处理。 [会话选择](../../../../Editor/Session/EditorSession.cpp) · [编辑历史](../../../../Editor/Commands/EditHistory.cpp) |
| `editor-viewport-output` | 三条路径回放覆盖静态实例、MASK 孔洞、Unlit、普通 BLEND 穿透、透射入口与可见图标。无接受叠加时，票据 31 读回几何 ID 1 并选中预期模型。 [整数与图标生产](../../../../Engine/Renderer/Paths/Forward.cpp) · [叠加缺席回放](../../../../build/d16-t04/final-verify/native-no-overlay.log) |
| `editor-frame-graph` | 真正接受的复制使用 4 字节 row pitch，延迟探针记录两次零时限轮询且 ready 前 Map 为零。复制前缀失败的票据 56 保留正常色票据 55，下一次请求恢复。三槽占满后只保留最新意图，TAA 拾取票据 76 跨正常色票据 77 后完成，隐藏主视口时离屏 View 交付票据 94。 [图编排](../../../../Runtime/Frame.cpp) · [读回及退休](../../../../Runtime/PickReadbacks.cpp) |

Debug 与 Release 均以 `--hidden --poll-limit=32 --width=1000 --height=640` 正常退出。Release 程序驱动回放覆盖本机 Intel RaptorLake-S Mobile、OpenGL 4.6、驱动 32.0.101.6129。故障、完成延迟与容量刺激来自已签收夹具，原生提交和读取走产品链。 [最终原生回放](../../../../build/d16-t04/final-verify/native-final.log) · [Debug 启动](../../../../build/d16-t04/final-verify/Debug-smoke.log) · [Release 启动](../../../../build/d16-t04/final-verify/Release-smoke.log) · [B 热重载](../../../../build/d16-t04/b-recheck-2/reload.log) · [B 声明校验](../../../../build/d16-t04/b-recheck-2/schema.log)

<a id="archive-closeout"></a>
### 规格同步与归档

2026-12-09，`editor-session-input`、`editor-domain-edits`、`editor-viewport-output` 和 `editor-frame-graph` 的增量已并入主规格，新增 6 条需求、修改 1 条需求，逐条核对 20 个场景。OpenSpec 1.13.2 严格校验本 Change 与 50 份主规格均通过。 [同步核对](../../../../build/d16-t04/final-verify/spec-sync-verify.json) · [主规格校验](../../../../build/d16-t04/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t04/final-verify/openspec-validate-change.json)

B 签收问题单原件 SHA-256 为 `62e50a0fcc8f53b3b96cdf4bdf8b3202d02f8220d76abaa40b27dcd848fb6367`，阅读副本按归档位置调整了相对链接。开发计划已登记 D16-T04 完成，下一工作包为待提案的 D16-T05。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t04/final-verify/review-signed-original.md) · [归档回执](../../../../build/d16-t04/final-verify/openspec-archive.json) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)

归档记录及相对链接核对后，`Docs/CodeReview.md` 按模板逐字节重置。归档任务完成 15/15，OpenSpec 活动 Change 列表为空。 [链接核对](../../../../build/d16-t04/final-verify/archive-links-before-reset.log) · [活动列表回执](../../../../build/d16-t04/final-verify/post-archive-list.json)
