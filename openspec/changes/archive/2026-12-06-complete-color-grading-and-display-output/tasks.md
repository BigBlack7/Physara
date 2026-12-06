# Tasks

## 1. View 请求与场景 v1

- [x] 1.1 A 将色温、色偏、对比度和饱和度接入 `ViewDocumentRequests`、文档 revision 及 `PreparedView` 的冻结输入。通过类型化入口核对整组拒绝、同值幂等、两个 View 的请求隔离及 Scene 内容版本保持。 [请求设计](design.md#grade-request) · [View 规格](specs/view-preparation/spec.md)
- [x] 1.2 A 在 v1 读写入口接入可省略的完整对象，沿现有数值路径跟踪报告 DOM 建树前的调色成员上溢。执行 V5 的文件部分，以旧 v1、待确认非默认值和恢复中性检查兼容与快照，以非法对象及一个数值上溢检查诊断路径和活动文档原子性。 [持久化规格](specs/scene-document-persistence/spec.md)

## 2. 固定显示变换与 LUT 资源

- [x] 2.1 A 扩展现有 CPU LUT 求值，将固定快照的白平衡、对比度、饱和度接在 ACES 之前，沿用 D07 的成对原色转换、单位倍率、gamut mapping 和 atlas。涉及上游代码时同步更新实际来源、裁切和许可记录。执行 V1 的 CPU 参考与查表精度检查。 [颜色设计](design.md#lut-transform) · [显示规格](specs/display-post-processing/spec.md)
- [x] 2.2 A 以完整设置选择有界、不可变的 LUT 代，调整准备预留、取消重算、图存储估计及每路导入和声明。用 V2 的实际存活写入和图版本检查同值一份、异值两份、热表零写，并以只容纳一份冷表的有效边界区分去重与漏计。 [驻留与预算](design.md#lut-residency)
- [x] 2.3 A 接通逐表确认及安全退休。用 V2 确认被裁剪或未接受的表可重新上传、另一合法 View 可独立交付，仍在途的图能读取自己的旧表。沿实际显示包的绑定和原生取样执行 V1 的输出码值检查。 [资源确认](design.md#lut-residency) · [提交资源合同](../../../../Docs/Architecture.md#history-commit)

## 3. 组装显示链并确认三路径 AA

- [x] 3.1 A 沿现有共享 HDR 尾段绑定本 View 的 LUT，交付本图实际预显示 HDR、调色、可选 FXAA 和终端颜色。用 V3 的代表帧核对生产顺序、双布局和 1:1 直写，核对 TAA/SSR 的颜色与深度历史仍取各自上游生产者。 [阶段设计](design.md#display-chain) · [颜色角色](specs/display-post-processing/spec.md)
- [x] 3.2 A 在 View 及 Runtime 完成调色、路径、AA、布局和实际输出版本的同笔确认。执行 V3 的九项正向验收和 V4 的兼容失败及恢复，核对诊断、过期输出、独立提交和失败前缀的接受条件。只改调色的帧以 V4 核对 TAA/SSR 各自的有效前驱。 [接受设计](design.md#display-acceptance) · [View 规格](specs/view-preparation/spec.md)

## 4. 编辑入口及输出标示

- [x] 4.1 A 在主 View 设置接入四项数值和恢复中性，通过现有编辑许可与 `EditMainView` 提交。用 V5 的真实面板输入验证数值全段消费、字段诊断及合法恢复。 [视口规格](specs/editor-viewport-output/spec.md)
- [x] 4.2 A 在现有状态区用匹配的回执展示当前请求、有效调色、路径、AA、单样本 SDR sRGB 及渲染和显示尺寸。更新构建说明中的产品使用、v1 增量和输出承诺。用 V4 同尺寸的等待、旧图、诊断和恢复核对状态，以 V3 的样点检查线性 UI 合成及实际窗口编码。 [编辑器合同](specs/editor-viewport-output/spec.md) · [构建与运行入口](../../../../Docs/Build.md)

## 5. A 本地集成与交接

- [x] 5.1 A 检查本工作包三项计划与增量规格、任务及证据的对应关系。通过正式构建验证受影响产品和 Shader 包，按本清单记录 V1–V5 各自执行、按输入匹配复用及缺口。执行 OpenSpec 严格校验和链接检查。记录基准与工作树、实际包及链接输入、夹具、可执行文件、设备、驱动、命令与结论。 [验收表](#verification-scope) · [开发验证规则](../../../../.agents/skills/physara-verification/SKILL.md)
- [x] 5.2 A 在当前问题单登记可复核的候选、证据、范围和 B 审查档位建议。先核对 LUT 内容身份、双 View 活跃写入与预算、显示回执及两类历史的独立性，再向维护者交接审查。交接时审查任务保持待确认。 [当前问题单](review-signed.md) · [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

## 6. 独立审查、整改与复核

- [x] 6.1 B 独立核对实际提交或共享工作树上的候选、架构及增量规格，按约定审查并补齐本轮第一方文件注释。2026-12-06 首审退回 A。CR-001 至 CR-004 涉及调色查表误差、零饱和度灰阶、独占 LUT 写入归属和面板与画面的票据配对。首审版本、注释覆盖、复现和调度信息见[本轮问题单](review-signed.md)。 [独立审查规范](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 6.2 A 整改问题单指出的实际缺陷，在同一 CR 条目记录修正、自检和对应复现，按风险重放受影响的回归。2026-12-06 复交第三轮 CR-001 整改。 [首轮整改](#a-correction-1) · [第二轮整改](#a-correction-2) · [第三轮整改](#a-correction-3) · [审查闭环](../../../../AGENTS.md#review-loop)
- [x] 6.3 B 已完成独立复核和注释验收。CR-001 至 CR-004 全部关闭。签收版本为基准 `7903a0a13d807fd5bfbb2192841defb0ee12d0d6` 加 B 签收清单中的 30 个生产输入及配套产物。A 建议 X 档；实际档位、具体模型与推理级别由维护者确认。 [签收问题单](review-signed.md) · [签收指纹](../../../../build/d15-t06/b-recheck-3/signed-inputs.json)
  - 第一次整改复核关闭 CR-002（零饱和度灰阶）、CR-003（独占上传归属和恢复）与 CR-004（同帧视口与状态文字）。CR-001 保持开放。两组未标记 LUT 单元的非网格样点实测 display-linear 误差为 0.055151 和 0.026562，超过 V1 的 0.02 门槛；原生终端色与各自插值的编码相符。已按原编号记录输入、正常图读回及整改要求。 [问题单](review-signed.md) · [彩色反例](../../../../build/d15-t06/b-recheck-1/cell-color.log) · [灰阶亮度反例](../../../../build/d15-t06/b-recheck-1/cell-gray.log)
  - 第二次整改复核确认上述两笔插值反例已修复，原生均为零码差。CR-001 仍开放：暖色设置下，参考判定前的 R 恰等于色域上界时，CPU 有效求值与独立参考一致，实际 ViewOutput 蓝通道为 132，参考为 118，超过 V1 的两码容差。相邻外侧对照为零码差。CR-002 至 CR-004 保持关闭，待 A 继续整改。 [本轮问题单](review-signed.md) · [原生反例](../../../../build/d15-t06/b-recheck-2/neighbor-upper-inside.log) · [原生对照](../../../../build/d15-t06/b-recheck-2/neighbor-upper-outside.log)
  - 第三次整改复核关闭 CR-001。B 核对 160 B 常量块及补偿计算路径，补注后重建两种配置的正式调色包。最终 Release 包对上界相等和相邻外侧分别读回 `(255,241,118)`、`(255,239,132)`，两笔均为零码差；追加的红色下界内、外侧误差分别为 0、1 码。本机 Intel OpenGL 4.6 SDR 验收通过，其他驱动与阶段性能未重测。 [原反例](../../../../build/d15-t06/b-recheck-3/final-neighbor-upper-inside.log) · [相邻对照](../../../../build/d15-t06/b-recheck-3/final-neighbor-upper-outside.log) · [下界对照](../../../../build/d15-t06/b-recheck-3/final-red-lower-outside.log)

## 7. 最终验证、同步和归档

- [x] 7.1 A 已核对 B 签收的工作树、生成 ABI、产品、链接库、回放输入及结果。签收版定向原生复验通过，已记录四份增量的验收与复用范围。 [最终验证](#final-verification)
- [x] 7.2 A 已同步四份增量规格，新增 4 项要求，修改 3 项并保留其 11 个既有场景。同步结果与增量一致，49 份主规格通过严格校验。 [同步核对](../../../../build/d15-t06/final-verify/spec-sync-check.json) · [主规格校验](../../../../build/d15-t06/final-verify/openspec-spec-validation.json)
- [x] 7.3 A 已留存 B 的签收问题单和证据，记录审查配置的确认状态。归档与链接核对通过后重置当前问题单，工作包三项判据和 D15-T07 后继入口已更新。 [规格同步与归档](#archive-closeout) · [重置前核对](../../../../build/d15-t06/final-verify/archive-before-reset-audit.json)

<a id="verification-scope"></a>
## 验证范围与停止条件

| 检查 | 具体风险 | 足够的证据 |
| --- | --- | --- |
| V1 · 调色参考与存储 | 白平衡轴、计算顺序、饱和度和色域边界，查表寻址或二次编码 | 用独立固定快照和 D07 中性参考对照黑、灰阶、暗部非格点、高亮和饱和色、查表边界内外。覆盖暖色、品红、对比度和去饱和。对照有效 atlas 求值，包括单元标记触发的同变换复算，标样逐通道 display-linear 误差 ≤0.02。复验审查的非格点颜色和明亮灰阶，并比较量化到 RGBA16F 的单元中心、偏心及近面输入。用原生输出复验上述反例和浮点色域阈值附近的颜色，SRGBA8 与有效求值参考差 ≤2 码值，灰阶核对三个通道的码值跨度。用实际色域映射与限幅的差异及同一标样的 +1 EV 对照，确认映射路径和预曝光各自正确。 [D07 V1/V2](../2026-11-19-add-forward-display-profile/tasks.md#verification) |
| V2 · 双 View、真实上传与寿命 | 不同表错误共用、上传准入漏计、失败或裁剪导致假初始化、在途读取被覆写、错误归给其它 View | 同图同值冷表写一次，异值冷表分别写入并匹配各自的图版本，热表零写。核对共享和独占写的 Pass 归属，以及单路恢复后的归属。选择一处真实项数边界，使一份表可准入、两份触发回退或拒绝。为一路冷表定向拒绝执行，核对该路的具体原因、两路旧票据及首次有效读的补写。结合读者裁剪、旧图读回及完成票据验证帧寿命。 |
| V3 · SDR 显示链和完整兼容矩阵 | 路径或 AA 仅标称支持，显示取错 HDR 或两栅格，错误的线性合成与窗口编码 | 用一幅包含斜边、非对称四角、平色、高亮及偏移留边的静态标样，以相同曝光、调色、相机、适用画质及非 1:1 的奇数双布局经正常调度交付九种组合。每笔核对实际路径、阶段、View 和票据，对 TAA 见稳定 HDR、采样 D32、有效相位与后继尺度。选择代表性 TAA/DoF/Bloom 帧核对真正的显示 HDR 读者，选择 FXAA 帧对照平面与有对比边缘，并从实际滤波输入核对独立双线性样点和画布。取一个等布局组合核对直写。用同一方向标样的已知 UI 颜色和覆盖率比较线性混合与真实窗口码值，存储容差沿用 V1。 [D07 V3/V4](../2026-11-19-add-forward-display-profile/tasks.md#verification) · [Bloom 已接受 HDR 来源](../2026-12-06-add-hdr-bloom/tasks.md#final-verification) |
| V4 · 接受状态、诊断与历史 | 同尺寸旧图确认新请求，失败回退虚报 AA 或路径，调色打断上游历史 | 用同尺寸切换覆盖旧候选、真实准备/容量拒绝、可执行的原路径及正常恢复。逐帧核对同时可见的面板实际文字、UI 读版本和 View 回执，执行一次真实上传准入拒绝引发的安全 UI，核对原票据以及有效诊断的调色旁路。在 TAA 和 SSR 已形成前驱的同一 View 固定上游设置，只改调色，核对 HDR/D32 及实际前驱。投影、透明等已有行为引用对应签收输入的验证。 [TAA 历史证据](../2026-12-04-add-hdr-taa/tasks.md#final-verification) · [既有视口证据](../2026-11-19-add-forward-display-profile/tasks.md#final-verification) |
| V5 · v1 与编辑事务 | 非法值局部生效、误存有效值、旧 v1 外观变化或上溢定位丢失 | 从正式 Open/Save/Save As 和操作面板进入。用一个旧 v1、一次待确认的非默认设置与恢复中性验证保存快照及省略规则。以最小无效形态组覆盖对象校验及 DOM 前上溢，检查具体路径和活动文档。用数值后缀和随后合法确认验证 UI 的完整解析。 |

V2、V3 及 V4 的实际 GPU 语义需要当前产品的原生 backend、可辨认的成功提交和对应读回。先复用已有工具、参考标样和匹配输入的运行，新增的开发夹具只保存在 `build/d15-t06/`。同一图与夹具尽量共用证据，按实际依赖顺序执行各组检查。九项路径与 AA 组合全部具备匹配的正常产物、新风险有对应证据且覆盖范围已登记后停止扩大验证。D15-T07 负责阶段序列和独立 CPU/GPU 性能门槛。 [原生与回归合同](../../../../Docs/Architecture.md#tests)

<a id="a-local-evidence"></a>
## A 实施与本地验证

2026-12-06，以 `v2.0@7903a0a13d807fd5bfbb2192841defb0ee12d0d6` 为基线。用 MSVC 14.44.35207 和 Windows SDK 10.0.26100.0，通过 `cmake --build build --config Debug|Release --parallel 3 --target Physara` 构建正式产品和 Shader 包。两种配置均以 `Physara.exe --hidden --poll-limit=5` 退出 0。Release 库链接的六项回放共用同一可执行文件，在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129 上实跑。原生窗口观察走实际 sRGB 后缓冲。 [Debug 构建](../../../../build/d15-t06/product-Debug.log) · [Release 构建](../../../../build/d15-t06/product-Release.log) · [回放回执](../../../../build/d15-t06/a/replay-results.json)

| 验收 | 运行结果 |
| --- | --- |
| V1 | 固定快照的标量参考与半精度 atlas 插值最大线性误差为 0.005285，饱和度为零的中性轴样点相差 1 个 SDR 码值。超色域样点的映射结果与逐通道限幅可区分。原生 LUT 对照最多相差 1 个码值，+1 EV 使选中超白样点的 HDR 由 9.07812 翻倍。 [CPU 参考](../../../../build/d15-t06/a/cpu.log) · [原生颜色](../../../../build/d15-t06/a/matrix.log) |
| V2 | 两路同值和异值冷表分别实际写入 1 笔及 2 笔，热表为零。正常图一份冷表使总写入达到 4096 并获准，两份使其到 4097 并触发真实上传上限。恢复后重新请求仍待初始化的表。在另一 View 提交期间撤去唯一的主 View 读者时无该表写入，恢复读者后补写一次，保留的旧图在之后读回逐像素一致。 [双 View 与上传](../../../../build/d15-t06/a/residency.log) |
| V3 | 三路径与三 AA 的九种单样本组合均从正常调度接受，实际票据 847–855。独立尺寸为 758×442 渲染与 1007×587 显示。代表帧核对 TAA、DoF、Bloom 及显示 HDR 的版本关系，FXAA 改变 437 个有对比边缘像素。按实际 FXAA 源独立计算的双线性标样与终端相差至多 1 个码值。等布局直写。已知 UI 色块与实际窗口合成 RGB 为 (208, 178, 209)，与独立 sRGB 解码、线性混合和编码对照相符。 [兼容矩阵与读回](../../../../build/d15-t06/a/matrix.log) |
| V4 | 调色变更的失败前缀 837 保留上次正常票据 836。恢复帧 838 重新上传 LUT，TAA 和 SSR 均使用 836，选中的稳定 HDR 和代表性 D32 分别保持 5.27734 与 0.0284757。首轮以预选记录检查面板格式。同尺寸从 Forward/TAA 840 切换到 Deferred/FXAA 841。另一路真实 Deferred 附件拒绝时继续交付 Forward/FXAA 843 及当前调色，缩小后接受 Deferred/FXAA 844。 [回执与恢复](../../../../build/d15-t06/a/acceptance.log) |
| V5 | 正常 Open/Save/Save As 验证旧 v1 中性、保存待确认的非中性组、恢复中性后省略对象。显式空值、超出值域和 DOM 前数值上溢分别报告原文件及字段，原文档和已接受图保持可读。实际 View Settings 数值入口拒绝 `0.42suffix`，并以完整请求确认 `0.42`。 [v1 与类型事务](../../../../build/d15-t06/a/v1.log) · [面板控件](../../../../build/d15-t06/a/panel.log) |

回放复用了 D15-T05 的场景、上传压力和观察夹具组织，从本轮 `Runtime/Frame.cpp` 与 Workspace 源生成仅供本地验证的观察副本，并链接现有 Release 产品库。D07 中性参考独立编译。D15-T03 至 T05 归档证据用于相机投影、透明和镜头原有算法合同。本轮实跑覆盖当前变更所触及的显示交付和历史兼容条件，设备范围为上述 OpenGL 及 sRGB 窗口路径。D15-T07 负责阶段级序列、在途压力和性能验收。 [构造观察器](../../../../build/d15-t06/a/Prepare.py) · [编译与链接](../../../../build/d15-t06/a/BuildReplay.py) · [本机回放](../../../../build/d15-t06/a/Run.ps1)

OpenSpec 1.13.2 严格校验通过本 Change 和 49 份主规格，实施文档及引用路径检查通过。待审清单记录基准、已改及新增输入、Debug/Release 产品、Release 实际链接库、观察器、原生日志及其 SHA-256。A 建议 B 按 X 档审查，映射为 GPT-6.2 Astra、`xhigh`。实际配置由维护者确认后由 B 登记。 [Change 校验](../../../../build/d15-t06/a/openspec-validate-change.json) · [主规格校验](../../../../build/d15-t06/a/openspec-validate-specs.json) · [待审清单](../../../../build/d15-t06/a/handoff.json) · [问题单](review-signed.md)

<a id="a-correction-1"></a>
## A 首轮整改与自检

2026-12-06，基准 `v2.0@7903a0a13d807fd5bfbb2192841defb0ee12d0d6`。保留 B 首审注释并从整改源码重建 Debug、Release 正式产品，两个隐藏启动均退出 0。生成的 `DisplayPost` 块为 112 字节，变更当轮重新生成调色、FXAA 和缩放包。Release 库链接的七项回放均退出 0，原生证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6.0 Build 32.0.101.6129 和 SDR sRGB 窗口。 [回放回执](../../../../build/d15-t06/a-fix-1/replay-results.json) · [版本与输入指纹](../../../../build/d15-t06/a-fix-1/handoff.json)

| 发现 | 首轮整改与对应证据 |
| --- | --- |
| CR-001 | 取样遇到标记的节点时直接按同一固定 profile 求值，保留 D07 中性响应。B 的三组非中性颜色栅格中最大 display-linear 差为 `0.00606841`。原生 HDR `(0, 0.125, 1)` 和 `(1, 2, 16)` 的 SRGBA8 分别为 `(0, 82, 167)` 与 `(248, 193, 244)`，存储差为 0 和 1 码。 [CPU 对照](../../../../build/d15-t06/a-fix-1/cpu.log) · [原生读回](../../../../build/d15-t06/a-fix-1/corrections.log) |
| CR-002 | 零饱和度以映射后的 Rec.709 亮度统一通道。四个 CPU 灰阶标样通道跨度为 0，离屏 HDR `(0, 2, 16)` 的实际 SDR 读回为 `(235, 235, 235)`。 [CPU 对照](../../../../build/d15-t06/a-fix-1/cpu.log) · [原生读回](../../../../build/d15-t06/a-fix-1/corrections.log) |
| CR-003 | 异值双冷表和独占单路恢复获得所属 View，同值一笔冷写保持共享。在实际 `Texture upload` 回调边界定向拒绝离屏独占写，只有该 View 收到具体原因。前缀 `1752` 保有主路 `1751` 和离屏 `880` 的接受记录，恢复 `1753` 重写两份冷表。 [故障注入与回放](../../../../build/d15-t06/a-fix-1/corrections.log) |
| CR-004 | 从正常和安全 UI 的实际样本版本及同批生成的文字观察配置。同尺寸切换后本轮场景票据 `878`、`879` 对应颜色代 2、3，文字标为待确认、饱和度为 `0`。上传上限触发的安全 UI `881` 采样并标示原票据 `880`、饱和度 `0.65` 及失败原因。正常恢复随后确认新候选，诊断回放检查调色旁路。 [实际 UI 与颜色读者](../../../../build/d15-t06/a-fix-1/corrections.log) |

同版回归重新覆盖三路径九项 AA 组合、758×442 与 1007×587 双栅格、FXAA、窗口线性合成、双 View 写入容量与寿命、TAA/SSR 的兼容前驱、原路径回退和 v1 的真实保存及面板数值事务。原生九项正常接受票据为 `901`–`909`。一份冷表占满 4096 项，两份达 4097 并拒绝。调色失败前缀 `878` 后，`879` 补写冷表且 TAA、SSR 都使用 `877`。OpenSpec 1.13.2 严格校验本 Change 及 49 份主规格。其它设备及阶段性能按各自工作范围验收。 [显示链](../../../../build/d15-t06/a-fix-1/matrix.log) · [驻留与上传](../../../../build/d15-t06/a-fix-1/residency.log) · [接受与历史](../../../../build/d15-t06/a-fix-1/acceptance.log) · [v1](../../../../build/d15-t06/a-fix-1/v1.log) · [数值输入](../../../../build/d15-t06/a-fix-1/panel.log) · [Change 校验](../../../../build/d15-t06/a-fix-1/openspec-validate-change.json) · [主规格校验](../../../../build/d15-t06/a-fix-1/openspec-validate-specs.json)

夹具复用首轮 A 和 B 的色样、D07 独立参考和本地正常调度探针。环境夹具按实际像素确定各自源摘要，故障注入与观察副本保存在 `build/d15-t06/a-fix-1/`。本轮由 A 自检并复交，三项工作包完成判据等待签收后核对。 [问题单](review-signed.md) · [观察入口](../../../../build/d15-t06/a-fix-1/Prepare.py) · [回放入口](../../../../build/d15-t06/a-fix-1/Run.ps1)

<a id="a-correction-2"></a>
## A 第二轮整改与自检

2026-12-06，基准仍为 `v2.0@7903a0a13d807fd5bfbb2192841defb0ee12d0d6`。本轮针对 CR-001 的未标记单元和固定色域阈值。用半精度 atlas 比较中心及六个面中心的计算误差，标记高误差单元的全部角点。白平衡和创作调整在 CPU 以双精度计算至固定 ACES 的输入边界。Shader 用 `precise` 约束色域映射前的计算。在 GPU 浮点收窄时保留合法正饱和度的正值，使零端点的亮度投影与烘焙一致。 [实现](../../../../Engine/Renderer/PostProcess/ColorLut.cpp) · [设计](design.md#lut-transform) · [问题单](review-signed.md#cr-001-p1-非中性-lut-在蓝色色样上超过显示精度门槛)

| 检查 | 实际证据 |
| --- | --- |
| V1 CPU | 用固定快照的独立参考和四组调色检查 63³ 个单元的中心及两组偏移位置，其中一组沿近面采样。共比较 `3,000,564` 个量化至 RGBA16F 的输入，最大逐通道线性误差 `0.00395077`。B 两个精确反例的单元均被标记。D07 中性标样和零饱和度灰阶对照通过。 [单元扫查](../../../../build/d15-t06/a-fix-2/cells.log) · [固定 profile 对照](../../../../build/d15-t06/a-fix-2/cpu.log) |
| V1 原生 | Forward / None 等布局读到 B 两个确切 HDR。直接参考与有效求值在两点均为零差，ViewOutput 分别为 `(244,243,208)`、`(173,173,173)`，编码差均为 0。同一灰阶样点改为极小正饱和度 `1e-50` 后实际读回 `(173,173,171)`，与参考相符。 [彩色](../../../../build/d15-t06/a-fix-2/cell-color.log) · [灰阶与近零](../../../../build/d15-t06/a-fix-2/cell-gray.log) |
| V1 阈值及首审样点 | 偏移采样发现暖色上侧阈值受浮点运算融合影响。正式 Shader 在同一 HDR 上读回 `(255,240,133)`，与参考相差 1 码。下侧样点读回 `(0,131,0)`。首审蓝色与深对比色读回 `(0,82,167)`、`(248,193,244)`，相差 0 与 1 码。 [上侧读回](../../../../build/d15-t06/a-fix-2/cut-upper.log) · [下侧读回](../../../../build/d15-t06/a-fix-2/cut-lower.log) · [首审重放](../../../../build/d15-t06/a-fix-2/corrections.log) |
| V2 / V3 / V4 受影响回归 | 重跑九项路径 / AA、显示与渲染双栅格、FXAA 与窗口混合。复验独占 LUT 写失败及补写、两路旧票据和安全 UI 与实际颜色配对。持久化和编辑事务沿用首轮已登记结果。 [显示矩阵](../../../../build/d15-t06/a-fix-2/matrix.log) · [上传及面板回放](../../../../build/d15-t06/a-fix-2/corrections.log) · [首轮回归证据](#a-correction-1) |

Debug、Release 正式构建和隐藏启动通过，两配置均生成正式调色包。八项回放共用链接当前 Release 库的观察程序，原生范围为本机 Intel RaptorLake-S Mobile / OpenGL 4.6.0 Build 32.0.101.6129 / SDR sRGB。OpenSpec 1.13.2 对本 Change 和 49 份主规格的严格校验通过。本轮记录颜色精度，阶段性能按 D15-T07 验收。 [双配置构建](../../../../build/d15-t06/a-fix-2/product-Debug.log) · [Release 构建](../../../../build/d15-t06/a-fix-2/product-Release.log) · [回放回执](../../../../build/d15-t06/a-fix-2/replay-results.json) · [整改版本清单](../../../../build/d15-t06/a-fix-2/handoff.json) · [Change 校验](../../../../build/d15-t06/a-fix-2/openspec-validate-change.json)

<a id="a-correction-3"></a>
## A 第三轮整改与自检

2026-12-06，基准仍为 `v2.0@7903a0a13d807fd5bfbb2192841defb0ee12d0d6`。原实现把 B 上界相等样点的 ACES 前工作色 R 算高 4 个 FP32 档位，最终判定前的 R 为 `0x3f83d70c`，超过固定上界。Shader 现对边界邻域重算，保留白平衡矩阵、创作参数及相关运算的舍入余量，并按标量顺序完成 ACES 和原色转换。色域判断沿用含等号的原比较，表格式、标记与上传笔数沿用原合同。Debug 和 Release 生成块均为 160 字节，正式调色 Shader 包通过原管线编译、反射和绑定。 [整改前 GPU 读回](../../../../build/d15-t06/a-fix-3/trace-neighbor-upper-inside.log) · [颜色设计](design.md#lut-transform) · [生成接口](../../../../Engine/Shader/Interface/DisplayPost.json) · [固定算子](../../../../Shaders/PostProcess/FilamentSdrGrade.glsl)

| 检查 | 实际证据 |
| --- | --- |
| V1 上界相等与相邻外侧 | 暖色请求下，两笔精确 RGBA16F HDR 的 GPU 判定前 R 分别为 `0x3f83d70a` 和 `0x3f83d70b`，与独立 CPU 参考逐位相同。正式包的 ViewOutput 分别为 `(255,241,118)` 和 `(255,239,132)`，两笔均为零码差，CPU 有效求值与独立线性参考均为零差。 [CPU 判定前参考](../../../../build/d15-t06/a-fix-3/trace-reference.log) · [GPU 上界相等](../../../../build/d15-t06/a-fix-3/resolved-raw-neighbor-upper-inside.log) · [GPU 相邻外侧](../../../../build/d15-t06/a-fix-3/resolved-raw-neighbor-upper-outside.log) · [正式包相等](../../../../build/d15-t06/a-fix-3/neighbor-upper-inside.log) · [正式包相邻](../../../../build/d15-t06/a-fix-3/neighbor-upper-outside.log) |
| V1 其余边界与灰阶 | 上一轮上界样点的判定前 R 为 `0x3f83d70b`，正式包读回 `(255,240,133)`，与参考至多相差一码。下界相邻内、外样点为 `(0,131,0)` 和 `(0,126,25)`，与参考均为零码差。此前彩色单元、零饱和度灰阶及 `1e-50` 正请求均重放。 [上一轮上界](../../../../build/d15-t06/a-fix-3/cut-upper.log) · [下界内侧](../../../../build/d15-t06/a-fix-3/neighbor-lower-inside.log) · [下界外侧](../../../../build/d15-t06/a-fix-3/neighbor-lower-outside.log) · [彩色单元](../../../../build/d15-t06/a-fix-3/cell-color.log) · [灰阶和近零](../../../../build/d15-t06/a-fix-3/cell-gray.log) |
| CPU 扫查与集成回归 | 四组调色、三种相位共 3,000,564 笔，最大逐通道 display-linear 误差为 `0.00395077`。重放三条路径共九项 AA 组合，以及首审色样、独占 LUT 写入和同图视口状态回归。 [CPU 扫查](../../../../build/d15-t06/a-fix-3/cells.log) · [路径与 AA](../../../../build/d15-t06/a-fix-3/matrix.log) · [整改回归](../../../../build/d15-t06/a-fix-3/corrections.log) |

Debug 和 Release 构建及隐藏启动通过。正式结果来自重新链接当前 Release 库的观察器，12 项回放均退出 0。映射前逐位比较另用只在 `build/` 中生成的观察包，通过正常图回读 FP32 位型。OpenSpec 1.13.2 严格校验通过本 Change 和 49 份主规格。本轮原生范围为本机 Intel RaptorLake-S Mobile / OpenGL 4.6.0 Build 32.0.101.6129 / SDR sRGB，阶段性能归 D15-T07。CR-001 等待 B 独立复核。 [Debug 构建](../../../../build/d15-t06/a-fix-3/product-Debug.log) · [Release 构建](../../../../build/d15-t06/a-fix-3/product-Release.log) · [回放回执](../../../../build/d15-t06/a-fix-3/replay-results.json) · [Change 校验](../../../../build/d15-t06/a-fix-3/openspec-validate-change.json) · [主规格校验](../../../../build/d15-t06/a-fix-3/openspec-validate-specs.json) · [同版交接清单](../../../../build/d15-t06/a-fix-3/handoff.json)

<a id="final-verification"></a>
## A 最终验证

2026-12-06，CR-001 至 CR-004 均由 B 签收，代码正确性和注释可读性通过。A 核对基准 `7903a0a13d807fd5bfbb2192841defb0ee12d0d6`、完整及暂存差异、43 项已改或新增输入和 B 签收清单中 30 个生产文件、20 项合同、751 项产品、4 项生成绑定、23 个 Release 链接库、34 项夹具、36 项 A 结果及 19 项 B 证据的 SHA-256。两份诊断包也与记录一致。相较 A 第三轮，生产侧差异是 `DisplayGradePrecision.glsl` 的 B 注释及重建的两份正式调色包。Debug 和 Release 的 `DisplayRects` 均为 160 B，两个标量余量偏移为 52、56，矩阵主值及余量偏移为 64、112。 [签收清单](../../../../build/d15-t06/b-recheck-3/signed-inputs.json) · [签收输入核对](../../../../build/d15-t06/final-verify/signed-input-audit.log) · [生成合同](../../../../Engine/Shader/Interface/DisplayPost.json)

| 增量合同 | 实现与验证 |
| --- | --- |
| 固定 SDR profile 与创作调整 | CPU 烘焙及标记节点直接求值遵循 D07 固定色域与 ACES 顺序。重放 B 的上界相等、相邻外侧和红色下界内外，正式输出依次为 `(255,241,118)`、`(255,239,132)`、`(197,0,0)`、`(183,0,30)`，CPU 有效求值与独立线性参考均为零差，原生最大差依次为 0、0、0、1 码。零饱和度和 `1e-50` 正请求分别读回 `(173,173,173)` 和 `(173,173,171)`。复用 A 同输入的 3,000,564 笔 CPU 扫查，最大逐通道线性误差 `0.00395077`。 [LUT 烘焙](../../../../Engine/Renderer/PostProcess/ColorLut.cpp) · [正式回放](../../../../build/d15-t06/final-verify/signed-replays.json) · [CPU 扫查](../../../../build/d15-t06/a-fix-3/cells.log) |
| 统一显示链与独立颜色阶段 | `DisplayFrame` 和 Runtime 配对实际前驱、图写版本与 View，FXAA 和缩放消费上一实际阶段。回执区分预显示 HDR、调色、FXAA 与终端色。复用 A 的正常图读回，覆盖镜头链实际 HDR、双栅格和等布局直写、窗口线性合成及一次 sRGB 编码。 [显示图](../../../../Engine/Renderer/PostProcess/Display.cpp) · [回执核对](../../../../Runtime/Frame.cpp) · [V3 矩阵](../../../../build/d15-t06/a-fix-3/matrix.log) |
| 三路径兼容矩阵 | Forward、Forward+、Deferred 各自的 None、FXAA、1:1 HDR TAA 均在渲染 `758 × 442`、显示 `1007 × 587` 的单样本正常图中获接受。复用 A 的九项同版轨迹，结合本轮 Deferred 附件拒绝复验，Forward 继续交付实际 FXAA，资源恢复后 Deferred 获确认。 [路径准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [V3 矩阵](../../../../build/d15-t06/a-fix-3/matrix.log) · [本轮回执](../../../../build/d15-t06/final-verify/acceptance.log) |
| 每 View 路径准备及确认 | 实际正常图的采样、通过的候选及对应票据共同确认路径、AA、调色和布局。重放同尺寸 Forward/TAA 到 Deferred/FXAA 切换及真实资源拒绝后的恢复。保持 HDR TAA 的三路径切换和旧路径时域资格结合已签收矩阵、TAA 历史与既有准备场景核对。 [Runtime 确认](../../../../Runtime/Frame.cpp) · [实际切换](../../../../build/d15-t06/final-verify/acceptance.log) · [TAA 验收](../2026-12-04-add-hdr-taa/tasks.md#final-verification) |
| 每 View 调色准入与确认 | 同值、异值与热表分别实写 1、2、0 笔。一份冷表达到 4096 笔时准入，两份超过至 4097 笔时拒绝。读者恢复后补写，未接受候选保留旧票据，恢复帧继续使用两类匹配前驱。本轮失败前缀 858 后的 859 接回 TAA 与 SSR 的票据 857，代表 HDR、D32 与原值相同。独占上传错误、共享归属及重建沿用 B 回归。 [写入与归属](../../../../Engine/Renderer/Paths/Forward.cpp) · [上传门槛](../../../../build/d15-t06/final-verify/residency.log) · [历史复验](../../../../build/d15-t06/final-verify/acceptance.log) · [B 回归](../../../../build/d15-t06/b-recheck-3/corrections.log) |
| 主视口编辑与实际配置 | 复用 B 的同帧面板与颜色读者记录，覆盖候选待确认、旧图与失败原因、恢复确认、诊断旁路。复用正式控件拒绝 `0.42suffix` 并接受完整合法数值的结果，核对面板、View 与会话事务的输入指纹。 [面板](../../../../Editor/Panels/Workspace.cpp) · [图像状态](../../../../Editor/Viewport/Viewport.cpp) · [B 回归](../../../../build/d15-t06/b-recheck-3/corrections.log) · [控件回放](../../../../build/d15-t06/a-fix-1/panel.log) |
| 场景 v1 调色持久化 | 读写边界保留默认省略、合法请求快照和整文档拒绝。复用首轮整改正式 Open/Save As 的旧文件、待接受组往返、恢复中性、路径定位及旧活动记录证据，已核对读写与 View 源码指纹仍匹配。 [v1 读取](../../../../Editor/Session/SceneDocumentRead.cpp) · [v1 写入](../../../../Editor/Session/SceneDocumentWrite.cpp) · [文档回放](../../../../build/d15-t06/a-fix-1/v1.log) |

本轮直接运行签收版观察器七项及 Debug、Release 产品隐藏启动，均退出 0。两种配置完整构建、CPU 扫查、九项路径 / AA 和不受注释影响的回归沿用已登记证据。OpenSpec 1.13.2 严格校验通过本 Change。验证范围为本机 Intel RaptorLake-S Mobile、OpenGL 4.6.0 Build 32.0.101.6129、SDR sRGB。其他设备、驱动和阶段级序列、在途压力与性能留在既定验证范围。 [回放入口](../../../../build/d15-t06/final-verify/RunSigned.ps1) · [颜色与启动回执](../../../../build/d15-t06/final-verify/signed-replays.json) · [集成回执](../../../../build/d15-t06/final-verify/signed-integration.json) · [Change 校验](../../../../build/d15-t06/final-verify/openspec-change-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 四份主规格已同步，新增 4 项要求，修改 3 项并保留 11 个既有场景，另有 72 项既有要求保持原文。归档后四份主规格与增量仍一致，49 份主规格均通过 OpenSpec 1.13.2 严格校验。 [显示后处理](../../../specs/display-post-processing/spec.md) · [View 准备](../../../specs/view-preparation/spec.md) · [主视口输出](../../../specs/editor-viewport-output/spec.md) · [场景 v1](../../../specs/scene-document-persistence/spec.md) · [同步复查](../../../../build/d15-t06/final-verify/spec-post-archive.json) · [归档后校验](../../../../build/d15-t06/final-verify/openspec-post-archive-validation.json)
- B 签收留存 CR-001 至 CR-004、三次整改复核及注释验收。A 建议 X 档，对应 GPT-6.2 Astra、`xhigh`。B 由维护者调度独立会话，实际档位、模型及推理级别未获确认。可读副本按归档位置重定位链接，签收问题单和 tasks 的原件保留字节指纹。 [签收问题单](review-signed.md) · [问题单原件](../../../../build/d15-t06/final-verify/signed-snapshot/CodeReview.md) · [签收任务原件](../../../../build/d15-t06/final-verify/signed-snapshot/tasks.md) · [签收清单](../../../../build/d15-t06/final-verify/signed-snapshot/signed-inputs.json)
- 2026-12-06 已归档本 Change，活动 Change 列表为空。每 View 的固定调色、共用显示链与颜色阶段、三路径九项 AA 和独立栅格均达到本工作包判据。开发计划推进至 D15-T07 的阶段序列、镜头和颜色门槛。 [归档回执](../../../../build/d15-t06/final-verify/openspec-archive.json) · [活动 Change 列表](../../../../build/d15-t06/final-verify/openspec-list-after.json) · [工作包验收](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t06) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage)
