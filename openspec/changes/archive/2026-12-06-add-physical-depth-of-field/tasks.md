# Tasks

[D15-T04](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t04) 的每项实现以 [设计](design.md) 和对应增量规格为准。临时检查、样例和读回放入 `build/d15-t04/`。各项登记实际命令、版本和产物身份、结果、可复用证据及未覆盖范围，验证达到本项门槛即停止。 [验证约定](../../../../.agents/skills/physara-verification/SKILL.md)

## 1. View 请求、文档与镜头准备

- [x] 1.1 在 View 请求与主 View 文档事务加入 Off／Physical，接入现有场景／View 身份校验的编辑命令。真实 Save／Open 已核对旧 v1 缺省 Off、尚未生效的 Physical 与原物理参数往返、Off 省略，以及未知值、null 和类型错误的原子拒绝。对焦和开关推进 View 文档代，灯光值和 Scene 渲染内容代与编辑前一致。 [v1 规格](specs/scene-document-persistence/spec.md) · [本地回执](../../../../build/d15-t04/a/document.json)
- [x] 1.2 从冻结的相机及有效渲染／显示矩形准备景深参数，使用现有有效焦距解析和薄透镜边界。用固定源 yfov 与导航输入各核对一次焦距来源。用独立标样 `f=0.05 m, N=2, S=2 m, Hs=0.024 m, Hr=720 px` 核对视深 1、2、4 m 与无穷远的未限幅渲染直径分别为约 −19.231、0、+9.615、+19.231 px。光圈 f 数加倍时检查未限幅半径减半，`S=f` 及无法表示的派生参数给出可定位旁路。 [CoC 规格](specs/display-post-processing/spec.md#requirement-evaluate-signed-thin-lens-coc-from-the-current-lens-and-representative-depth)

## 2. Shader 接口与景深子图

- [x] 2.1 在正式 Shader 产品和 PostProcess 入口登记有限的角色、生成 ABI、数据量及采样／附件用途。双配置各六包通过 ABI 检查，OpenGL 正常输出使用这些 Pass 及绑定。完整源码代能接纳同 ABI 兼容候选，缺失活动绑定的候选被拒绝。 [图形合同](../../../../.agents/skills/physara-graphics/SKILL.md) · [ABI 检查](../../../../build/d15-t04/a/abi.log)
- [x] 2.2 接入实际代表性 D32 和合成覆盖，从当前采样对准备稳定或采样栅格对应的 CoC。用一组非对称、奇数且带偏移的渲染矩形验证有限／无限远透视、近焦两侧、非零 jitter、raw 0 远面覆盖、天空和折射／BLEND。比对至少两种 render scale，以独立标样检查未限幅的渲染半径误差至多 0.05 渲染像素，显示域的半径与主动限幅符合设计。登记被读版本和稳定到采样的映射。 [深度与单位规格](specs/display-post-processing/spec.md#requirement-evaluate-signed-thin-lens-coc-from-the-current-lens-and-representative-depth)
- [x] 2.3 完成近远层降采样、tile 统计与膨胀、有限 gather/filter 和 HDR 合成。原生样例同时放置跨 tile 的失焦前景、独立清晰近遮挡、焦内细节和失焦超白标样。读取近场覆盖、远层遮挡处及最终 HDR，核对有源足迹的延伸、留边和奇数边缘、无贡献处的清晰回退、平坦色与稳定有限的超白。用输入标样及已知几何关系定位检查区域，避免从被测输出推导预期。 [合成规格](specs/display-post-processing/spec.md#requirement-composite-bounded-near-and-far-defocus-in-the-pre-exposed-hdr-domain)

## 3. 共用显示链、准入与接受

- [x] 3.1 在唯一的合成后段接入景深，拆开实际显示输入与专用 `TaaHdr`。同时更新 Runtime 导出声明和配对查找。以一个有活动 SSR、雾、透明、非零 jitter 和源 HDR 亮点的原生渲染核对图生产点、实际 ColorGrading 输入、当前颜色与代表性 D32、两类历史导出的确切图版本。Forward、Forward+、Deferred 各取得一份匹配的景深结果，覆盖组合中的 None、FXAA 和 TAA，核对它们绑定同一子图并遵循各自 AA 位置。 [显示输入规格](specs/display-post-processing/spec.md#requirement-preserve-the-matching-pre-display-hdr-comparison-source)
- [x] 3.2 将实际 Shader 需求、设备准入、图存储和瞬态描述接到已有的帧前准备。核对 Off、正交、无效透视镜头、实际诊断或无合格输出经由旁路且省去本 View 的专属工作。用一条可区分失败的准备／容量和恢复路径证明未完成的景深未被宣告生效，既有图预算、出口保留和票据寿命合同成立。只用实际可达的限制，复用同输入的旁路与恢复证据。 [View 准入规格](specs/view-preparation/spec.md)
- [x] 3.3 在 Runtime 接受和 View 回执中确认实际存活的景深生产，把当前请求、上次接受状态及原因接到主 View 设置，沿用物理相机面板。主／离屏 View 按各自镜头及布局确认同一票据的不同结果。过期请求与旧回执可分别查询，未接受的票据不发布。正常编辑器图消费实际显示输出，接受后的视口 UV 和稳定拾取射线通过开关对照。 [视口规格](specs/editor-viewport-output/spec.md) · [接受合同](../../../../Docs/Architecture.md#history-commit)

## 4. A 的本地综合验证

- [x] 4.1 Windows x64/MSVC 正式 Physara 入口、受影响的 Shader 包及 Debug、Release 原生隐藏启动通过。记录源码、包、编译配置、设备和驱动身份，核对 OpenSpec 严格校验、文档链接和 diff。 [构建与运行](../../../../Docs/Build.md)
- [x] 4.2 固定透视 TAA／SSR 序列验证上游前驱、稳定 HDR、实际显示输入、景深开关、对焦和 DoF 专用 Shader 更新。成功候选在帧边界换代，缺失活动绑定的候选保留上一可用代。相同采样相位的 49 个超白区域标样稳定，曝光提高一档的最大相对误差为 0.229%。 [序列规格](specs/display-post-processing/spec.md) · [历史准入规格](specs/view-preparation/spec.md)

## 5. 独立 A/B 交接

- [x] 5.1 A 已登记待审源码、构建、Shader 产品和回放证据，建议 B 采用 X 档（GPT-6.2 Astra，xhigh）。关注同笔多 HDR 角色的导出身份、深度与覆盖的坐标、前景遮挡、双 View 准入和换代。实际调度及审查配置由维护者确定。 [问题单](review-signed.md) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 5.2 B 完成首审及源码注释，在 Intel OpenGL 上取得六组独立观测。CR-001 至 CR-006 待 A 整改，本版未签收。 [问题单、复现与注释覆盖](review-signed.md) · [独立审查约定](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.3 A 保留 B 首审发现和注释，完成 CR-001 至 CR-006 的逐项整改与原生复验，并登记修订版输入等待 B 复核。 [首轮整改](#a-correction-1) · [问题单](review-signed.md)
- [x] 5.4 B 已复核修订实现、回归和最终注释。第十一轮关闭 CR-007，九项发现全部通过，签收本轮实际交付输入。 [B 签收记录](#b-recheck-11)

第十轮 B 用原观察程序确认 0°／5° 失焦后景均恢复正确底色，源／输出红色积分均为 2／1.99976。同面跨阈值、真实断层和有限远面端点对照也通过。另在已覆盖目标的绿色板后倾斜蓝面，使外圈与目标处的深度排序相反。隐藏红色近景时目标仍为绿 64，显示近景后应约为绿 62.455，实测却为绿 0、蓝 0.97559。CR-007 的接收位置排序待 A 整改，其余 8 项保持通过，5.4 待签收。 [第十轮 B 复核](review-signed.md#b-recheck-10) · [原 5° 反例](../../../../build/d15-t04/b-recheck-10/original-tilted.log) · [排序对照](../../../../build/d15-t04/b-recheck-10/order-tilted.log) · [A 第十轮复验](#a-correction-10)

第十一轮 B 用原观察程序确认上述深度顺序反例已经修复，独立验证满覆盖与部分覆盖的返回条件，完成 5.4。后续由 A 核对签收输入并执行第 6 节。 [A 第十一轮复验](#a-correction-11) · [B 签收](#b-recheck-11)

## 6. 最终验证、规格同步和归档

- [x] 6.1 A 核对 B 签收输入，按增量规格和设计完成实现核验，使用签收的产品完成原生复验。 [最终验证](#final-verification)
- [x] 6.2 四份增量规格已同步，原有场景完整保留，全部主规格严格校验通过。签收问题单及回执已留存。 [规格同步](#archive-closeout)
- [x] 6.3 A 归档签收且验证通过的 change，核对归档、主规格、已留存的问题单及开发计划。当前问题单已按模板复位。 [归档记录](#archive-closeout) · [进度规范](../../../../Docs/Developments/Developments.md#22-change-的准备与追踪)

<a id="a-local-verification"></a>
## A 本地验证记录

2026-12-05，基准提交为 `03b2f63f54f65bb404d8fc674c0cce3d574f7493`。正式 Debug／Release 构建使用 Windows x64、MSVC 14.44.35207、SDK 10.0.26100.0。沙箱拒绝 MSBuild 枚举用户目录下的 SDK 后，使用 MSBuild 入口显式指定同一个已安装 SDK。原生检查在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129 上完成。 [Release 构建](../../../../build/d15-t04/a/product-Release.log) · [Debug 构建](../../../../build/d15-t04/a/product-Debug.log)

| 任务 | 已运行的检查与结果 |
|---|---|
| 1.1–1.2 | `Run.py document` 通过产品会话的 Open／Save As 核对旧文档、合法请求和非法值。灯光、Scene 内容代及相机几何代保持匹配。 `Run.py optics` 核对导航／固定投影焦距、解析直径、光圈比例和派生范围拒绝。 [文档回执](../../../../build/d15-t04/a/document.json) · [光学数值](../../../../build/d15-t04/a/optics.log) |
| 2.1–2.3 | `PhysaraShaderBuild check` 核对双配置 12 个包及生成的 48 B 常量块。原生完整景深图使用 RG32F CoC、两组 RGBA16F 半分辨率颜色层、RGBA32F 分层元数据、RG32F tile 与遮挡元数据、RGBA16F 显示前 HDR。 `Run.py paths` 比较 321×257 和 213×171 有效矩形，CoC 最大绝对误差为 3.91×10⁻⁷ 渲染像素。同一读回覆盖 928 个有限远面 raw 0 像素、483 个跨 tile 近场样点、149 个超白扩散样点及 5654 个保持源值的留边像素。 [ABI](../../../../build/d15-t04/a/abi.log) · [原生图与像素](../../../../build/d15-t04/a/paths.log) |
| 3.1–3.3 | Forward／None、Forward+／FXAA 与 Deferred／TAA 实际接受同一个子图。SSR、有效高度雾、折射和 BLEND 共同场景检查稳定历史、代表性 D32、镜头 HDR 与显示输入。 `Run.py bypass` 覆盖正交、焦距相等、诊断、未接受录制和真实单 View 附件预算旁路与尺寸恢复。合格主／离屏 View 可以在同票据确认不同状态。正常视口的 UV 与稳定射线在启用前后匹配。 [三路径](../../../../build/d15-t04/a/paths.json) · [旁路和恢复](../../../../build/d15-t04/a/bypass.log) |
| 4.1 | `cmake --build build --config <Debug/Release> --target Physara` 双配置通过，两个正式程序的 `--hidden --poll-limit=3` 都以 0 退出。 [Debug 启动](../../../../build/d15-t04/a/hidden-Debug.json) · [Release 启动](../../../../build/d15-t04/a/hidden-Release.json) |
| 4.2 | `Run.py history` 在帧前额度受限时观察到 ShaderPending 旁路，再接受完整景深图。同相位 HDR 对照的 49 个预定区域样点重复结果一致，曝光翻倍的最大相对误差为 0.229%。通过实际编译包的完整代交付，验证景深独有程序的成功换代和缺少活动深度绑定的拒绝，TAA／SSR 继续各自的前驱。 [历史、曝光与候选](../../../../build/d15-t04/a/history.log) |

临时观察程序基于当前 Runtime 生成，通过产品平台、RHI 和 Renderer 执行原生图。复用 D15-T03 的会话和提交观察基础，景深读回、光学标样、容量旁路和源码候选均使用本轮输入。源码候选通过本地观察入口交给真实帧前发布，文件观察通知与人工可见窗口交互留在本轮证据范围之外。原生像素证据覆盖登记的 Intel OpenGL 设备。 [复现入口](../../../../build/d15-t04/a/Prepare.py) · [身份检查入口](../../../../build/d15-t04/a/Handoff.py)

<a id="a-correction-1"></a>
## A 首轮整改与复验

2026-12-05，以 B 首审后含注释的源码为输入。修正从近场采样、覆盖、光学系数及资源准入四处回到共用景深链。风险是连续散景失去遮挡、横纵尺寸改变显示足迹、TAA 的覆盖语义污染镜头色或历史，以及旁路错误归因给某一路。本轮增加的断言放在工作包的 build 临时目录，复用了原 A 观察链和 B 的场景标样。 [问题单](review-signed.md) · [编译观察程序](../../../../build/d15-t04/a-correction-1/PrepareCorrection.py) · [CR 断言](../../../../build/d15-t04/a-correction-1/Boundary.inc)

| 复验范围 | 修订输入的结果 |
|---|---|
| CR-001 · `Run.py impulse` | 跨越 tile 的 2×2 红色标样，以 14 px 半径检查了 616 个足迹内部样点，红通道最小 0.978。932 个足迹外焦内样点保持清晰。三路径回放还检查了独立清晰遮挡和超白亮点。 [剖面与圆内样点](../../../../build/d15-t04/a-correction-1/impulse.log) |
| CR-002 · `Run.py alpha` | TAA 两类覆盖共 5120 个像素对照差异为 0，原稳定 HDR 和 D32、有效性附件仍成对发布。三路径回放逐像素对照了有限远面 raw 0、天空以及奇数偏移的留边。 [TAA 覆盖](../../../../build/d15-t04/a-correction-1/alpha.log) · [原生三路径](../../../../build/d15-t04/a-correction-1/paths.log) |
| CR-003 · `Run.py shift` | None／FXAA 各在 (0,0)、(1,0) 下取得深度阶跃，四组均为 0 个错位。非零 TAA jitter 的原生对照与显式像素映射的 CPU 对照通过。 [阶跃](../../../../build/d15-t04/a-correction-1/shift.log) · [参数标样](../../../../build/d15-t04/a-correction-1/optics.log) |
| CR-004 · `Run.py stretch` | 80×64 和 160×64 共同映射 160×64 显示矩形。两种渲染的足迹均在 16 px CoC 加一个半分辨率重建格内，左右与上下的合计扩张差至多 4 px。水平过采样的参数对照同时限制两个渲染轴。 [显示足迹](../../../../build/d15-t04/a-correction-1/stretch.log) |
| CR-005 · `Run.py macro` | 已覆盖、焦点位于有限远端且 raw 为 0 的样点读回 0 px。实际读到 raw 约 1.589×10⁻⁷ 的相邻表面保持负半径，天空采用独立正极限。近端点和相邻 D32 的 CPU 对照通过。 [原生近摄](../../../../build/d15-t04/a-correction-1/macro.log) |
| CR-006 · `Run.py budget` | 1440×1200 切路后的票据 798 捕获反射且保有 6 个景深 Pass。票据 799 用它作为前驱执行 1 个追踪 Pass，该帧景深因联合附件容量旁路。关闭和重新开启 SSR 的对照同样区分两种工作。 [逐票据记录](../../../../build/d15-t04/a-correction-1/budget.log) |
| 相邻行为 · `Run.py optics/paths/bypass/history` | 薄透镜单位及范围拒绝、Forward／None、Forward+／FXAA、Deferred／TAA 通过。有限／无限投影最大 CoC 误差 3.91×10⁻⁷ 渲染像素。双 View 接受、预算恢复和丢弃票据通过。DoF 专用候选换代及不兼容候选拒绝通过，两份历史持续接续，一档曝光对照最大相对误差 0.229%。 [三路径](../../../../build/d15-t04/a-correction-1/paths.log) · [旁路](../../../../build/d15-t04/a-correction-1/bypass.log) · [历史](../../../../build/d15-t04/a-correction-1/history.log) |
| 产品和合同 | 官方 Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 的 Debug 和 Release `Physara` 构建、隐藏启动通过。六个角色每配置的 ABI 均通过，生成常量块为 64 B。OpenSpec 1.13.2 严格校验、改动链接和 Git 差异检查通过。 [Debug 构建](../../../../build/d15-t04/a-correction-1/product-Debug.log) · [Release 构建](../../../../build/d15-t04/a-correction-1/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-1/abi.log) |

从仓库根目录运行 `python -X utf8 build/d15-t04/a-correction-1/PrepareCorrection.py`、`BuildReplay.py` 和 `BuildCandidates.py`，再使用同目录的 `Run.py <case>`，其中双配置启动使用 `hidden-Debug` 与 `hidden-Release`。临时观察程序链接修订版 Release 静态库。通过 `Handoff.py --check` 核验本轮指纹。文档往返沿用 A 初始回放，该输入事务的生产文件与初始验证字节一致。 [修订版清单](../../../../build/d15-t04/a-correction-1/handoff.json) · [身份检查入口](../../../../build/d15-t04/a-correction-1/Handoff.py)

本轮原生证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。近层候选的最宽范围增至 17×17，GPU 耗时留待单独量测。热重载覆盖从实际构建候选交给帧前发布的路径。文件通知、人工窗口交互和其他设备待对应验收。

<a id="a-correction-2"></a>
## A 第二轮整改与复验

2026-12-05，核对 B 首轮复核登记的 37 个生产输入及旧版证据指纹，从补注后的源码继续。复用 B 的视深、亮点和图容量标样，覆盖景深在同次取得的图重试、近层辐亮度与遮挡、远层连续性。冻结参数供各图尝试使用，程序和观测与当前 Release 库重新链接。 [输入快照](../../../../build/d15-t04/a-correction-2/reviewed-inputs.json) · [观察程序生成](../../../../build/d15-t04/a-correction-2/PrepareCorrection2.py) · [边界断言](../../../../build/d15-t04/a-correction-2/LayerProfile.inc)

| 复验范围 | 本轮结果 |
|---|---|
| CR-006 · `Run.py retry`、`budget` | B 的 4096×416 单离屏标样在 18 槽上限下拒绝 19 槽追踪图。同次取得 768 撤去 SSR 后实际使用 17 槽，票据 768 交付全部 6 个景深 Pass。关闭 SSR 正常对照的票据为 769，16 槽拒绝保留该票据，恢复 18 槽后票据 771 交付景深。1440×1200 切路帧只需捕获，后续实际追踪仍可触发联合附件旁路。观察程序只改变编译的可用槽数，图准入、重试和发布使用正式路径。 [重试与容量](../../../../build/d15-t04/a-correction-2/retry.log) · [切路](../../../../build/d15-t04/a-correction-2/budget.log) |
| CR-007 · `Run.py near-even`、`near-odd`、`near-wide` | 同一近层 2×2 来源由单格移到四格，输入红色总和为 4，两组输出分别为 3.98952 与 3.98905，差异约占输入的 0.012%。对齐剖面的最大差为 0.000351，低于 0.00124 的半分辨率边缘误差判据。两组圆内 616 个样点均连续。平坦近表面的 256 个内部样点保持原色，近层最低覆盖为 0.9971。 [对齐剖面](../../../../build/d15-t04/a-correction-2/near-profile-delta.log) · [均匀近表面](../../../../build/d15-t04/a-correction-2/near-wide.log) |
| CR-008 · `Run.py far-dot` | 远层面积预过滤覆盖宽 CoC 的候选间隔，gather 使用至多 49 个区域中心。圆内 616 点的断带数由 360 降到 0，原始与输出红色总和为 256／255.9976。足迹外 2896 点一致，加入焦内遮挡后，208 个此前受亮点影响的样点恢复原前缘颜色。 [HDR 与近遮挡](../../../../build/d15-t04/a-correction-2/far-dot.log) |
| 原始反例 | 用归一后的 2×2 近层剖面重新断言连续性和圈外回退。160×64 显示的两种像素尺度，左右上下扩张仍为 17／17／17／17 和 20／17／18／17 px。缩放标样采用红绿通道差值确认低强度足迹，初次单通道阈值记录予以留存。覆盖、显式 jitter 和近摄端点原生回放通过。 [剖面](../../../../build/d15-t04/a-correction-2/impulse.log) · [双轴尺度](../../../../build/d15-t04/a-correction-2/stretch.log) · [覆盖](../../../../build/d15-t04/a-correction-2/alpha.log) · [偏移](../../../../build/d15-t04/a-correction-2/shift.log) · [近摄](../../../../build/d15-t04/a-correction-2/macro.log) |
| 相邻行为 | `optics`、`paths`、`bypass` 和 `history` 通过。正式三路径及两套有效矩形均通过深度配对和遮挡检查。回放包含实际暂态拒绝、双 View 回执、兼容 DoF 程序换代、不兼容候选保留旧代和一档曝光。文档事务沿用首轮登记证据。 [原生三路径](../../../../build/d15-t04/a-correction-2/paths.log) · [旁路](../../../../build/d15-t04/a-correction-2/bypass.log) · [换代与曝光](../../../../build/d15-t04/a-correction-2/history.log) |
| 正式产品 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 的 Debug 与 Release 正式 `Physara` 构建和隐藏启动通过。双配置的六个景深角色均通过 ABI 校验，常量块 64 B。OpenSpec 1.13.2 严格校验、改动链接和 Git 差异检查通过。 [Debug](../../../../build/d15-t04/a-correction-2/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-2/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-2/abi.log) |

在仓库根目录依次运行 `python -X utf8 build/d15-t04/a-correction-2/PrepareCorrection2.py`、同目录的 `BuildReplay.py` 与 `BuildCandidates.py`。使用 `Run.py <case>` 复跑各项，随后运行 `CompareNear.py` 比较两个分格的剖面。通过 `Handoff.py --check` 核对源码、实际链接库、产品和回执。 [二轮清单](../../../../build/d15-t04/a-correction-2/handoff.json) · [身份检查入口](../../../../build/d15-t04/a-correction-2/Handoff.py)

原生验证使用 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。远层宽 CoC 的准备包含面积预过滤，近层合成估计当前唯一可见合成对中的后方底色。GPU 耗时、热重载文件通知、其他设备和人工窗口交互留待对应验收。

<a id="a-correction-3"></a>
## A 第三轮整改与复验

2026-12-05，核对 B 第二轮的 38 个生产输入、417 项上一轮产品及复核证据，从已补注的版本继续。本轮修订近层清晰与模糊份额及露出后景的取样。复用 B 的两种分格和前景开关场景，并补充处于全／半分辨率重叠范围的光圈对照。 [输入快照](../../../../build/d15-t04/a-correction-3/reviewed-inputs.json) · [标样与断言](../../../../build/d15-t04/a-correction-3/CompositeCases.inc)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `finite-even`、`finite-odd`、`split-near` | f/4 的半径为 −0.9075508 px。两种分格的输入红色总和均为 4，输出均为 3.9980469，对齐的 8 个剖面值逐点一致。受影响点获得相应的蓝色底色，红蓝互补误差不超过 0.000489。f/2.1 的半径为 −1.7286682 px，混合全／半分辨率核时输出积分为 3.9981384。−16 px 原标样和均匀近表面给出与上一轮相符的范围及强度。 [小半径剖面](../../../../build/d15-t04/a-correction-3/finite-profile-delta.log) · [两级过渡](../../../../build/d15-t04/a-correction-3/split-near.log) · [最大半径](../../../../build/d15-t04/a-correction-3/near-profile-delta.log) · [近表面覆盖](../../../../build/d15-t04/a-correction-3/near-wide.log) |
| CR-009 · `backdrop` 和 `far-dot` | 开关绿色近景的源红色积分均为 256。原前景位置读回 0.16504–0.30249，对应仅远层对照 0.18005–0.24011，最大绝对差为 0.06238。整图输出积分为 256.45917 和 255.99762，相差源积分的 0.18%。独立远层标样的 616 个内部点连续，焦内前缘阻断 208 个原高亮点。 [前景开关](../../../../build/d15-t04/a-correction-3/backdrop.log) · [高亮与遮挡](../../../../build/d15-t04/a-correction-3/far-dot.log) |
| 相邻回归 | `impulse`、`stretch`、`paths`、`alpha`、`shift`、`macro` 和 `history` 通过。原 2×2 断带、各轴缩放、覆盖与几何采样、近摄焦点、三路径、一次曝光与 Shader 换代均在当前包重放。图重试、联合预算和文档事务复用前轮已登记的原生证据。 [三路径](../../../../build/d15-t04/a-correction-3/paths.log) · [显示足迹](../../../../build/d15-t04/a-correction-3/stretch.log) · [历史与换代](../../../../build/d15-t04/a-correction-3/history.log) · [先前复核](review-signed.md#b-recheck-2) |
| 正式产品 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 的 Debug 与 Release 正式构建及隐藏启动通过。双配置的 12 个 Shader 包与 64 B ABI 通过校验。OpenSpec 1.13.2 严格校验、Git 差异及改动链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-3/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-3/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-3/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-3/PrepareCorrection3.py`、同目录的 `BuildReplay.py` 与 `BuildCandidates.py`。用 `Run.py <case>` 执行各标样，再用 `CompareFinite.py` 和 `CompareNear.py` 分别检查小半径和最大半径两种分格。共登记 17 份本轮回执，清单绑定实际链接库、Shader 包、原生读回及验证记录。 [三轮清单](../../../../build/d15-t04/a-correction-3/handoff.json) · [指纹核验入口](../../../../build/d15-t04/a-correction-3/Handoff.py)

原生验证覆盖 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。近层合成的小半径部分使用最多 3×3 个全分辨率样点。露出后景由单层可见输入估计，边缘容差有原生开关对照。GPU 耗时、其它后端和设备、人工窗口交互与热重载文件通知留待对应验收。

<a id="a-correction-4"></a>
## A 第四轮整改与复验

2026-12-05，核对 B 第三轮的 38 个生产输入、417 项上一轮产品和复核证据。CR-009 只修订景深合成。失焦远层仅在露出坐标重建滤波色。局部远层覆盖归零时，使用同深度且完整颜色相符的双侧样点估计底色。逐通道下界的初次试验去掉了足迹外红色，但把 8×8 对照的蓝色一并压到 0，已据此修订并保留失败记录。 [B 记录快照](../../../../build/d15-t04/a-correction-4/b-recheck-3.md) · [输入指纹](../../../../build/d15-t04/a-correction-4/reviewed-inputs.json) · [首次试验](../../../../build/d15-t04/a-correction-4/covered-rear-channel-min.log)

| 复验范围 | 本轮结果 |
|---|---|
| CR-009 · `open-rear`、`covered-rear` | 原 80×64 标样中，两种前景的 CoC 均为 −16 px，远层 CoC 为 +2.04992 px，源红色积分为 256。2×2 和 8×8 前景下的中心四点红值均为 0，蓝值分别为 0.99463 和 0.92041。整图红色积分分别为 255.24670／255.83984、246.38721／255.83984（显示／隐藏近景）。足迹外漏光点均为 0，衰减在近景覆盖的界限内。 [2×2](../../../../build/d15-t04/a-correction-4/open-rear.log) · [8×8](../../../../build/d15-t04/a-correction-4/covered-rear.log) |
| CR-009 · `half-ring-rear`、`backdrop`、`far-dot` | +2.04992 px 亮点移到距中心 8 px 的备用位置时，中心仍为红 0、蓝 0.92041，且足迹外漏光点为 0。+16 px 亮点能到达原前景，开关的整图红色积分为 256.45917／255.99762，原前景四点的最大绝对差为 0.06238。独立远层标样的圆内 616 点连续，清晰前缘阻断 208 个高亮点。 [半径对照](../../../../build/d15-t04/a-correction-4/half-ring-rear.log) · [可达对照](../../../../build/d15-t04/a-correction-4/backdrop.log) · [连续性与遮挡](../../../../build/d15-t04/a-correction-4/far-dot.log) |
| 相邻回归 | `finite-even`、`finite-odd`、`near-wide`、`stretch`、`paths`、`history` 通过。含小半径分格对齐、整片近层、双轴尺度、三路径的配对采样和 CoC、SSR/TAA 历史连续、一次曝光和景深候选换代。 [分格对齐](../../../../build/d15-t04/a-correction-4/finite-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-4/paths.log) · [历史](../../../../build/d15-t04/a-correction-4/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 的 Debug 与 Release 正式构建及隐藏启动通过。双配置的 12 个 Shader 包和 64 B ABI 通过校验。OpenSpec 1.13.2 严格校验、Git 差异及改动链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-4/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-4/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-4/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-4/PrepareCorrection4.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>`执行各用例，双配置启动参数为 `hidden-Debug` 与 `hidden-Release`，再用 `CompareFinite.py` 比较 f/4 的分格。`Handoff.py --check` 核对正式产品、23 个观察程序链接库、13 份回执和源文件指纹。 [观察入口](../../../../build/d15-t04/a-correction-4/PrepareCorrection4.py) · [标样与断言](../../../../build/d15-t04/a-correction-4/RearFootprint.inc) · [四轮清单](../../../../build/d15-t04/a-correction-4/handoff.json)

原生证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。底色估计使用可见样点，适用于两侧能观察到共有底色的情形。观测范围沿用先前复核约定，GPU 耗时、其他设备、人工窗口交互和热重载文件通知留待对应验收。

<a id="a-correction-5"></a>
## A 第五轮整改与复验

2026-12-05，核对 B 第四轮的 38 项生产输入、417 项上一轮产品和登记的复核证据。只修订合成 Shader。焦内与失焦共用底色估计，局部远层滤波沿用 CoC 过渡。初次采用方向中心的多数判定，环形 16 个亮点对照仍复现中心漏光。加入切向局部颜色确认后，同一标样通过。 [B 记录快照](../../../../build/d15-t04/a-correction-5/b-recheck-4.md) · [输入指纹](../../../../build/d15-t04/a-correction-5/reviewed-inputs.json) · [仅按中心判定的失败记录](../../../../build/d15-t04/a-correction-5/ring-rear-point-votes.log)

| 复验范围 | 本轮结果 |
|---|---|
| CR-009 · `opposing`、`below`、`above` | B 的双侧亮点及 CoC 为 +0.21638／+0.30220 px 的标样在 8×8 近景开关对照中，中心四点均为红 0、蓝 0.92041／1（显示／隐藏近景），足迹外新增红点均为 0。整图红色积分分别为 477.29883／511.67969、246.31250／256、246.29987／255.94611，衰减均符合近景覆盖界限。 [双侧亮点](../../../../build/d15-t04/a-correction-5/opposing.log) · [阈值以下](../../../../build/d15-t04/a-correction-5/below.log) · [阈值以上](../../../../build/d15-t04/a-correction-5/above.log) |
| 补充对照 · `ring-rear`、`hdr-base` | 16 个远层亮点覆盖两圈的方向中心，整图源红色积分为 4096。中心红值为 0，蓝值为 0.92041，足迹外新增红点由 4 个降为 0。双侧亮点置于蓝值为 32 的均匀底色前时，中心蓝值为 29.453125，按近景覆盖衰减。 [环形亮点](../../../../build/d15-t04/a-correction-5/ring-rear.log) · [超白底色](../../../../build/d15-t04/a-correction-5/hdr-base.log) |
| 原反例及可达对照 | `open-rear`、`covered-rear`、`half-ring-rear`、`backdrop`、`far-dot` 通过。+16 px 可达亮点的原前景四点为 0.16504–0.30249，距无前景对照的最大差为 0.06238。原 616 个足迹内部点连续，清晰前缘阻断 208 个高亮点。 [8×8 前景](../../../../build/d15-t04/a-correction-5/covered-rear.log) · [可达对照](../../../../build/d15-t04/a-correction-5/backdrop.log) · [连续性与遮挡](../../../../build/d15-t04/a-correction-5/far-dot.log) |
| 相邻回归 | `finite-even`、`finite-odd`、`split-near`、`near-even`、`near-odd`、`near-wide`、`stretch`、`paths`、`history` 通过。覆盖小半径与最大半径的分格对齐、分辨率级间权重过渡、整片近层、双轴尺度、三路径的代表性采样、曝光和景深 Shader 候选切换。 [小半径](../../../../build/d15-t04/a-correction-5/finite-profile-delta.log) · [最大半径](../../../../build/d15-t04/a-correction-5/near-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-5/paths.log) · [历史](../../../../build/d15-t04/a-correction-5/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建及隐藏启动通过。双配置 12 个 Shader 包与 64 B ABI 通过校验。OpenSpec 1.13.2 严格校验、Git 差异及改动链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-5/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-5/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-5/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-5/PrepareCorrection5.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（启动参数为 `hidden-Debug` 与 `hidden-Release`），以 `CompareFinite.py` 和 `CompareNear.py` 比较近层分格。`Handoff.py --check` 核对 21 份回执、23 个观察程序链接库及正式产品和源文件指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-5/PrepareCorrection5.py) · [标样与断言](../../../../build/d15-t04/a-correction-5/BackdropCases.inc) · [五轮清单](../../../../build/d15-t04/a-correction-5/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。底色由当前可见层的同深度样点估计。B 已通过的图准入、文档事务及其他未受影响项沿用既有记录。GPU 耗时、其他设备、人工窗口交互和热重载文件通知留待对应验收。

<a id="a-correction-6"></a>
## A 第六轮整改与复验

2026-12-05，核对 B 第五轮的 38 项生产输入、417 项上一轮产品及其问题单、任务清单和复核证据。仅在景深合成中为底色查找设置每轴一个渲染像素的下限，该范围共同用于选择后景深度和确认颜色。前景颜色与覆盖的分摊权重使用实际 CoC。 [B 问题单快照](../../../../build/d15-t04/a-correction-6/b-recheck-5.md) · [输入指纹](../../../../build/d15-t04/a-correction-6/reviewed-inputs.json)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `axis-base` | 同一 f/4 场景以 160×64 显示。160×64 原布局的源／输出红色积分为 4／3.99805，源区恢复的蓝色与源区外增加的红色均为 0.66797。80×64 原反例输出从 2.24194 修正为 1.99976，源积分为 2。补测 160×32 换轴得到相同结果。两种减半布局的源区恢复蓝色和源区外增加红色均为 0.24194，积分误差均为 0.0122%，在 0.5% 判据内。 [B 原反例](../../../../build/d15-t04/b-recheck-5/axis-base.log) · [三种布局](../../../../build/d15-t04/a-correction-6/axis-base.log) |
| 短轴邻域 · `axis-highlight` | 横向减半，两个绿色焦内超白像素落在前景相邻列的新查找位置。其足迹外新增绿点为 0。源区恢复蓝色和散出红色仍均为 0.24194。 [原生读回](../../../../build/d15-t04/a-correction-6/axis-highlight.log) |
| CR-009 回归 | 双侧亮点、近焦阈值两侧、环形亮点、超白底色和三组原前景开关通过。+16 px 可达亮点的原前景四点仍为 0.16504–0.30249，清晰前缘阻断 208 个高亮点。 [双侧亮点](../../../../build/d15-t04/a-correction-6/opposing.log) · [近焦阈值](../../../../build/d15-t04/a-correction-6/below.log) · [环形亮点](../../../../build/d15-t04/a-correction-6/ring-rear.log) · [可达亮点](../../../../build/d15-t04/a-correction-6/backdrop.log) · [清晰前缘](../../../../build/d15-t04/a-correction-6/far-dot.log) |
| 相邻回归 | 小半径与最大半径的近层平移、全／半分辨率过渡、均匀近表面与双轴显示尺度通过。三路径、历史接续、曝光和景深候选换代按新的产品重放。 [小半径](../../../../build/d15-t04/a-correction-6/finite-profile-delta.log) · [最大半径](../../../../build/d15-t04/a-correction-6/near-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-6/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-6/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建及隐藏启动通过。双配置 12 个 Shader 包与 64 B ABI、OpenSpec 1.13.2 严格校验、Git 差异与链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-6/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-6/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-6/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-6/PrepareCorrection6.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（双配置启动参数为 `hidden-Debug` 和 `hidden-Release`），以 `CompareFinite.py` 和 `CompareNear.py` 检查分格。`Handoff.py --check` 核对 23 份回执、23 个观察程序链接库及正式产品和源文件指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-6/PrepareCorrection6.py) · [栅格与覆盖断言](../../../../build/d15-t04/a-correction-6/AnisotropicBase.inc) · [六轮清单](../../../../build/d15-t04/a-correction-6/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。底色仍由当前可见层的证据估计。图准入和文档事务沿用既有记录，GPU 耗时、其他设备、人工窗口交互和热重载文件通知留待对应验收。

<a id="a-correction-7"></a>
## A 第七轮整改与复验

2026-12-05，核对 B 第六轮的 38 项生产输入、417 项上一轮产品、交接文档和登记的复核证据。等深度票数不足时，合成从可见的焦内深度估计局部平面，按抽头各自的预测深度匹配颜色。该支路限定在近层之后的焦内后景，深度和颜色容差沿用原合同。 [B 问题单快照](../../../../build/d15-t04/a-correction-7/b-recheck-6.md) · [输入指纹](../../../../build/d15-t04/a-correction-7/reviewed-inputs.json)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `slope-flat`、`slope-5deg` | 0°／5° 使用同一 f/4 前景、曝光和 160×64 显示矩形。160×64 的源／输出红色积分为 4／3.99805，源区恢复蓝色和散出红色均为 0.66797。80×64、160×32 均为 2／1.99976，恢复蓝色和散出红色均为 0.24194。三种布局误差均低于 0.05%，原 5° 下的 16.70%／12.10% 超量消除。 [B 反例](../../../../build/d15-t04/b-recheck-6/slope-5deg.log) · [平行背景](../../../../build/d15-t04/a-correction-7/slope-flat.log) · [5° 斜面](../../../../build/d15-t04/a-correction-7/slope-5deg.log) |
| 补充对照 · `slope-cross`、`slope-step` | 双轴倾斜的均匀底色通过积分与覆盖对照。80×64 的断层标样在斜面旁加入焦内绿色亮带，实测相邻 Reverse-Z 深度阶跃为 0.00448。8 个亮点像素保留原位值 64，足迹外新增绿色点为 0，源区恢复蓝色与散出红色继续相等。 [双轴斜面](../../../../build/d15-t04/a-correction-7/slope-cross.log) · [深度断层](../../../../build/d15-t04/a-correction-7/slope-step.log) |
| 短轴与 CR-009 | 既有短轴模糊、短轴焦内亮点、双侧亮点、近焦阈值两侧、环形亮点、超白底色和三组原前景开关通过。+16 px 可达亮点仍提供局部滤波色，清晰前缘仍阻断 208 个高亮点。 [短轴亮点](../../../../build/d15-t04/a-correction-7/axis-highlight.log) · [环形亮点](../../../../build/d15-t04/a-correction-7/ring-rear.log) · [可达亮点](../../../../build/d15-t04/a-correction-7/backdrop.log) · [清晰前缘](../../../../build/d15-t04/a-correction-7/far-dot.log) |
| 相邻回归 | 小半径与最大半径近层分格、全／半分辨率过渡、均匀近表面、双轴显示尺度、三条路径、历史接续、曝光及 Shader 候选换代通过。 [小半径](../../../../build/d15-t04/a-correction-7/finite-profile-delta.log) · [最大半径](../../../../build/d15-t04/a-correction-7/near-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-7/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-7/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建和隐藏启动通过。双配置 12 个 Shader 包与 64 B ABI、OpenSpec 1.13.2 严格校验、Git 差异和链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-7/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-7/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-7/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-7/PrepareCorrection7.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（双配置启动参数为 `hidden-Debug` 和 `hidden-Release`），用 `CompareFinite.py` 和 `CompareNear.py` 检查分格。`Handoff.py --check` 核对 27 份回执、23 个观察程序链接库及正式产品和源码指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-7/PrepareCorrection7.py) · [栅格与覆盖断言](../../../../build/d15-t04/a-correction-7/AnisotropicBase.inc) · [七轮清单](../../../../build/d15-t04/a-correction-7/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。平面估计依赖可见且连续的焦内深度。GPU 耗时、其他设备、人工窗口交互与热重载文件通知留待对应验收。

<a id="a-correction-8"></a>
## A 第八轮整改与复验

2026-12-05，核对 B 第七轮的 38 项生产输入、417 项上一轮产品、交接文档及复核证据。底色选择以实际同层同色抽头的凸包确认露出位置，候选深度不支持该处时检查其余可见表面。首轮仅检查环上投票抽头，三列反例虽然去掉漏绿，却未恢复蓝底。用同层同色近邻补查覆盖后通过，颜色平均仍取原有投票。 [B 问题单快照](../../../../build/d15-t04/a-correction-8/b-recheck-7.md) · [输入指纹](../../../../build/d15-t04/a-correction-8/reviewed-inputs.json) · [首次复验](../../../../build/d15-t04/a-correction-8/step-three-columns-ring-only.log)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `step-one-column`、`step-three-columns` | 固定 160×64 显示、80×64 渲染及第 36 列内边缘。显隐前景时，亮带的 8／24 个像素原位绿值均为 64。三列反例的两处露出像素由绿 7.74219、蓝 0 改为绿 0、蓝 0.12097。两种宽度的源／输出红色积分均为 2／1.99976，源区恢复的蓝色与源区外散出的红色均为 0.24194，足迹外新增绿点为 0。 [B 反例](../../../../build/d15-t04/b-recheck-7/three-columns.log) · [一列](../../../../build/d15-t04/a-correction-8/step-one-column.log) · [三列](../../../../build/d15-t04/a-correction-8/step-three-columns.log) |
| 覆盖与参照 · `step-oblique`、`step-enclosed`、`step-far-base` | 斜向亮带在屏幕两轴的范围都跨过测试点，实际表面位于斜边同侧，露出位置绿值仍为 0。亮带实际覆盖两处目标时，露出的绿值各为 7.74219，符合覆盖比例。后方蓝面失焦时也恢复蓝底，三组的恢复底色和散出红色积分均为 0.24194。 [斜向边缘](../../../../build/d15-t04/a-correction-8/step-oblique.log) · [实际覆盖](../../../../build/d15-t04/a-correction-8/step-enclosed.log) · [失焦底色](../../../../build/d15-t04/a-correction-8/step-far-base.log) |
| 斜面、短轴与 CR-009 | 0°／5°、双轴焦内斜面、短轴与短轴亮点、双侧亮点、近焦阈值两侧、环形亮点、超白底色和原前景开关通过。+16 px 远层高亮仍能到达原前景位置，清晰前缘阻断 208 个高亮点。 [原 5° 标样](../../../../build/d15-t04/a-correction-8/slope-5deg.log) · [双轴斜面](../../../../build/d15-t04/a-correction-8/slope-cross.log) · [短轴亮点](../../../../build/d15-t04/a-correction-8/axis-highlight.log) · [可达高亮](../../../../build/d15-t04/a-correction-8/backdrop.log) · [清晰前缘](../../../../build/d15-t04/a-correction-8/far-dot.log) |
| 相邻回归 | 小半径与最大半径近层分格、全／半分辨率过渡、均匀近表面、双轴显示尺度、三条路径、历史接续、曝光及 Shader 候选换代通过。 [小半径](../../../../build/d15-t04/a-correction-8/finite-profile-delta.log) · [最大半径](../../../../build/d15-t04/a-correction-8/near-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-8/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-8/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建和隐藏启动通过。双配置 12 个 Shader 包、64 B ABI、OpenSpec 1.13.2 严格校验、Git 差异和链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-8/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-8/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-8/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-8/PrepareCorrection8.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（双配置启动参数为 `hidden-Debug` 和 `hidden-Release`），用 `CompareFinite.py` 和 `CompareNear.py` 检查分格。最终 Shader 重建后核对了观察程序使用的 23 个 Release 库身份。`Handoff.py --check` 核对 32 份回执和正式产品、源码及观察输入指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-8/PrepareCorrection8.py) · [断层与覆盖断言](../../../../build/d15-t04/a-correction-8/StepEdge.inc) · [八轮清单](../../../../build/d15-t04/a-correction-8/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。颜色估计限于当前可见图像支持的表面。GPU 耗时、其他设备、人工窗口交互与热重载文件通知留待对应验收。

<a id="a-correction-9"></a>
## A 第九轮整改与复验

2026-12-05，核对 B 第八轮的 38 项生产输入、417 项上一轮产品、交接文档及复核证据。局部远层覆盖只结算其滤波份额，底色搜索继续确认露出位置的接收表面。已有底色时，共用普通远层的预乘合成。 [B 问题单快照](../../../../build/d15-t04/a-correction-9/b-recheck-8.md) · [输入指纹](../../../../build/d15-t04/a-correction-9/reviewed-inputs.json)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `edge-below`、`edge-above`、`edge-transition` | 固定三列亮带、两个近源红色像素与 80×64 渲染、160×64 显示，亮带 CoC 为 +0.24410、+0.25411 和 +0.30906 px。三组源／输出红色积分均为 2／1.99976，误差为 0.0122%，低于 0.5% 判据。阈值以上两组的恢复蓝色积分为 0.24133，与散出红色 0.24194 及无前景蓝色参考 0.99707 相符。每个露出点的绿值为 0.02098，匹配无前景绿值 0.17334 经近景覆盖后的份额。阈值以下的亮带为清晰色，露出点的绿色为 0。 [B 反例](../../../../build/d15-t04/b-recheck-8/edge-above.log) · [阈值以下](../../../../build/d15-t04/a-correction-9/edge-below.log) · [阈值以上](../../../../build/d15-t04/a-correction-9/edge-above.log) · [过渡区](../../../../build/d15-t04/a-correction-9/edge-transition.log) |
| 断层与远层阳性对照 | 一列、三列、斜向断层及失焦底面的前景显隐对照通过。亮带实际覆盖时，两处露出像素的绿色为 7.74219。+16 px 可达亮点的四个露出点保留 0.07166–0.13135 红色，对照最大差为 0.10876，低于 0.15。该用例的整图红色积分为 255.93012／255.99762。 [实际覆盖](../../../../build/d15-t04/a-correction-9/step-enclosed.log) · [斜向边缘](../../../../build/d15-t04/a-correction-9/step-oblique.log) · [可达高亮](../../../../build/d15-t04/a-correction-9/backdrop.log) |
| 相邻回归 | 短轴与斜面、近层分格及全／半分辨率过渡、均匀近表面、双轴显示尺度、原 CR-009 足迹内外、三路径、历史接续、曝光及 Shader 候选换代通过。 [5° 斜面](../../../../build/d15-t04/a-correction-9/slope-5deg.log) · [近层分格](../../../../build/d15-t04/a-correction-9/finite-profile-delta.log) · [环形亮点](../../../../build/d15-t04/a-correction-9/ring-rear.log) · [三路径](../../../../build/d15-t04/a-correction-9/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-9/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建和隐藏启动通过。双配置 12 个 Shader 包、64 B ABI、OpenSpec 1.13.2 严格校验、Git 差异和链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-9/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-9/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-9/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-9/PrepareCorrection9.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（双配置启动参数为 `hidden-Debug` 和 `hidden-Release`），用 `CompareFinite.py` 和 `CompareNear.py` 检查分格。`Handoff.py --check` 核对 35 份回执、23 项观察程序链接库及产品、源码与观察输入指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-9/PrepareCorrection9.py) · [前景显隐断言](../../../../build/d15-t04/a-correction-9/EdgeBlend.inc) · [九轮清单](../../../../build/d15-t04/a-correction-9/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。底色依赖可见表面证据。GPU 耗时、其他设备、人工窗口交互和热重载文件通知留待对应验收。

<a id="a-correction-10"></a>
## A 第十轮整改与复验

2026-12-05，核对 B 第九轮的 38 项生产输入、417 项上一轮产品、交接文档和复核证据。用连续的有限几何深度拟合露出位置的后景，焦内与远层样点使用同一表面判定。CoC Pass 与合成共享纵向半径求值，合成以投影后的深度结算当前接收位置的过渡。 [B 问题单快照](../../../../build/d15-t04/a-correction-10/b-recheck-9.md) · [输入指纹](../../../../build/d15-t04/a-correction-10/reviewed-inputs.json)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `blue-flat`、`blue-tilted` | 同一亮带和近景，以 160×64 显示、80×64 渲染，蓝色接收面分别旋转 0° 和 5°。两组源／输出红色均为 2／1.99976，误差为 0.0122%，低于 0.5% 判据。5° 组的蓝色 CoC 为 +0.32506 px，实测相邻 raw 深度差为 −0.00008730。两处露出像素各恢复蓝色 0.12067、绿色 0.02010，与隐藏近景后的蓝色 0.99707、绿色 0.16614 经覆盖后的份额相符。 [B 反例](../../../../build/d15-t04/b-recheck-9/blue-tilted.log) · [平直后景](../../../../build/d15-t04/a-correction-10/blue-flat.log) · [5° 斜面](../../../../build/d15-t04/a-correction-10/blue-tilted.log) |
| 同面跨阈值与真实断层 | 另用无亮带的连续斜面，左右实测 CoC 为 +0.24673、+0.25867 px，露出位置为 +0.25270 px。恢复的蓝色和散出红色均为 0.24194，输出红色 1.99976。一列、三列、斜向断层与亮带实际覆盖目标的对照通过。 [跨阈值](../../../../build/d15-t04/a-correction-10/blue-crossing.log) · [三列断层](../../../../build/d15-t04/a-correction-10/step-three-columns.log) · [斜向断层](../../../../build/d15-t04/a-correction-10/step-oblique.log) · [实际覆盖](../../../../build/d15-t04/a-correction-10/step-enclosed.log) |
| 远层过渡及 CoC 端点 | 原阈值上下及 +0.30906 px 过渡对照通过。+16 px 可达高亮最大局部差为 0.10876，低于 0.15。近摄回放中，焦点处有限远面 raw 0 的 CoC 为 0，相邻几何符号为负且限幅为 −16 px，天空独立为 +16 px。 [阈值上方](../../../../build/d15-t04/a-correction-10/edge-above.log) · [可达高亮](../../../../build/d15-t04/a-correction-10/backdrop.log) · [近摄端点](../../../../build/d15-t04/a-correction-10/macro.log) |
| 相邻回归 | 焦内双轴斜面、短轴与短轴亮点、近层分格、均匀近层、双轴尺度、CR-009 足迹内外、三路径、历史接续、曝光及 Shader 候选换代通过。 [双轴斜面](../../../../build/d15-t04/a-correction-10/slope-cross.log) · [近层分格](../../../../build/d15-t04/a-correction-10/finite-profile-delta.log) · [环形亮点](../../../../build/d15-t04/a-correction-10/ring-rear.log) · [三路径](../../../../build/d15-t04/a-correction-10/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-10/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug、Release 构建和隐藏启动通过。双配置 12 个 Shader 包、64 B ABI、OpenSpec 1.13.2 严格校验、Git 差异和链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-10/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-10/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-10/abi.log) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-10/PrepareCorrection10.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行各用例（双配置启动参数为 `hidden-Debug` 和 `hidden-Release`），用 `CompareFinite.py` 和 `CompareNear.py` 检查分格。`Handoff.py --check` 核对 39 份回执、23 项观察程序链接库及产品、源码和观察输入指纹。 [观察程序生成](../../../../build/d15-t04/a-correction-10/PrepareCorrection10.py) · [斜面显隐断言](../../../../build/d15-t04/a-correction-10/BlueBackdrop.inc) · [十轮清单](../../../../build/d15-t04/a-correction-10/handoff.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。颜色估计使用当前可见的局部表面。GPU 耗时、其他设备、人工窗口交互和热重载文件通知留待对应验收。

<a id="a-correction-11"></a>
## A 第十一轮整改与复验

2026-12-06，核对第十轮 B 的 38 项生产输入、417 项上一轮产品、46 份 B 证据及交接文档。合成 Shader 先为全部外圈候选估计露出位置的深度和 CoC，再选最前候选。它的底色通过空间检查后可直接结算。远层权重为一且该位置重建的局部覆盖为满时，可直接采用远层色。若首选缺少有效底色且远层覆盖不足，继续比较其余有空间支持的候选。 [B 问题单快照](../../../../build/d15-t04/a-correction-11/b-recheck-10.md) · [输入指纹](../../../../build/d15-t04/a-correction-11/reviewed-inputs.json) · [修订 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)

| 复验范围 | 本轮结果 |
|---|---|
| CR-007 · `order-flat`、`order-tilted` | 沿用 B 的 f/0.5、80×64 渲染、160×64 显示及三笔已接受结果。20° 组在 (35,30) 的外圈蓝色 raw 为 0.09834751，目标处蓝色 0.09522423、绿色 0.09677419，实证两处深度排序相反。隐藏近景时两点的镜头 HDR 均为绿 64、蓝 0。两组显示近景时，两点均为红 0.0241394、绿 62.4375、蓝 0，与按近景份额求出的绿色 62.45508 相差 0.01758，低于 0.1 判据。 [B 反例](../../../../build/d15-t04/b-recheck-10/order-tilted.log) · [本轮平行](../../../../build/d15-t04/a-correction-11/order-flat.log) · [本轮倾斜](../../../../build/d15-t04/a-correction-11/order-tilted.log) |
| 斜面、断层及远层滤波 | 原 5° 失焦斜面和同面跨阈值仍恢复相符底色，红色积分均为 2／1.99976。邻接三列亮带未带入绿色，实际遮挡的绿板仍能恢复绿色。三档远层过渡均通过显隐对照，+16 px 可达高亮的最大局部差为 0.10876，低于 0.15。环形及被遮挡的亮点仍无足迹外泄漏。 [5° 斜面](../../../../build/d15-t04/a-correction-11/blue-tilted.log) · [同面跨阈值](../../../../build/d15-t04/a-correction-11/blue-crossing.log) · [亮带断层](../../../../build/d15-t04/a-correction-11/step-three-columns.log) · [可达高亮](../../../../build/d15-t04/a-correction-11/backdrop.log) · [环形高亮](../../../../build/d15-t04/a-correction-11/ring-rear.log) |
| 相邻回归 | 三种渲染布局、斜面双轴斜率、小半径分格、−16 px 分格、均匀近表面和三条渲染路径通过。正式包下历史接续、曝光及 Shader 候选换代通过。 [小半径分格](../../../../build/d15-t04/a-correction-11/finite-profile-delta.log) · [大半径分格](../../../../build/d15-t04/a-correction-11/near-profile-delta.log) · [三路径](../../../../build/d15-t04/a-correction-11/paths.log) · [历史与换代](../../../../build/d15-t04/a-correction-11/history.log) |
| 正式产品与合同 | Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 的 Physara Debug、Release 构建及原生隐藏启动通过。两配置共 12 个景深包的 ABI 检查通过，控制块为 64 B，`maxRadius` 偏移为 40 B。OpenSpec 1.13.2 严格校验、Git 差异空白及链接检查通过。 [Debug](../../../../build/d15-t04/a-correction-11/product-Debug.log) · [Release](../../../../build/d15-t04/a-correction-11/product-Release.log) · [ABI](../../../../build/d15-t04/a-correction-11/abi.log) · [规格校验](../../../../build/d15-t04/a-correction-11/openspec-validation.json) |

从仓库根目录执行 `python -X utf8 build/d15-t04/a-correction-11/PrepareCorrection11.py`、同目录的 `BuildReplay.py` 和 `BuildCandidates.py`。用 `Run.py <case>` 执行指纹清单所列用例，用 `CompareFinite.py` 和 `CompareNear.py` 核对来源对齐后的分格剖面。`Handoff.py --check` 验证 26 组原生观察、2 次隐藏启动及 23 项 Release 链接库与当前源码和产品的一致性。文档往返沿用先前记录。 [观察程序生成](../../../../build/d15-t04/a-correction-11/PrepareCorrection11.py) · [排序读回断言](../../../../build/d15-t04/a-correction-11/ProjectedOrder.inc) · [交接清单](../../../../build/d15-t04/a-correction-11/handoff.json) · [文档回执](../../../../build/d15-t04/a/document.json)

原生像素证据来自 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。远层满覆盖的提前返回条件经源码核对，本次原生用例验证局部远层贡献和遮挡。其他设备、人工窗口交互、GPU 耗时及热重载文件通知留待对应验收。

<a id="b-recheck-11"></a>
## B 第十一轮复核与签收

2026-12-06，B 在 `v2.0@03b2f63f54f65bb404d8fc674c0cce3d574f7493` 的实际工作区签收 D15-T04。CR-007 关闭，CR-001 至 CR-009 全部通过。38 项生产文件、417 项产品及已登记的回放输入与 A 第十一轮交接指纹一致。A 建议 X 档，B 实际模型与推理配置沿用问题单中的“未登记”。 [签收输入与产品指纹](../../../../build/d15-t04/b-recheck-11/signed-inputs.json) · [完整问题单与注释核对](review-signed.md#b-recheck-11)

| B 独立复核范围 | 结果 |
|---|---|
| 露出位置的遮挡顺序 | 使用第十轮 B 的原程序，在相同 23 个 Release 链接库与本轮 Shader 包上重放。0°／20° 各取显示近景、隐藏近景、继续隐藏绿板的三笔结果。20° 时外围蓝色 raw 为 0.09834751，目标 (35,30) 的蓝色 raw 为 0.09522423，绿色为 0.09677419。两处露出点均为绿 62.4375、蓝 0，绿色与期望相差 0.01758，低于 0.1。 [平行对照](../../../../build/d15-t04/b-recheck-11/original-flat.log) · [倾斜对照](../../../../build/d15-t04/b-recheck-11/original-tilted.log) |
| 两种提前返回与回归 | 源码确认全部候选先在露出坐标比较，首选底色须有空间支持。正式合成包的受控 GPU 读回分别改变远层权重和覆盖。两者均满时蓝色为 0，单独把覆盖或权重减半时蓝色分别为 0.4375 和 0.437256，三组 alpha 均为 1。除排序对照外，23 组正常渲染回归也通过。 [受控附件读回](../../../../build/d15-t04/b-recheck-11/coverage.log) · [场景回执](../../../../build/d15-t04/b-recheck-11/replays.json) |
| 注释、产物与验证范围 | B 确认合成 Shader 的排序、满覆盖和回退说明与实现一致。独立重编 Release 合成包的字节与正式包一致，双配置 12 个景深包通过 ABI 检查。原生设备为 Intel OpenGL 4.6，驱动 32.0.101.6129。正式构建、隐藏启动、历史与程序换代复用 A 的交接回执。本轮未覆盖其他设备、人工窗口交互、GPU 耗时或热重载文件通知。 [重编结果](../../../../build/d15-t04/b-recheck-11/package-identity.log) · [ABI](../../../../build/d15-t04/b-recheck-11/package-abi.log) · [A 的验证范围](#a-correction-11) |

<a id="final-verification"></a>
## A 签收后最终验证

2026-12-06，A 核对 B 签收的 `v2.0@03b2f63f54f65bb404d8fc674c0cce3d574f7493`。49 项工作区文件含全部 38 项生产输入，另核对 14 项合同、417 项产品、其中的 23 项 Release 链接库、28 项 A 回执和 39 项 B 证据。生产文件及产品与 A 第十一轮交接逐项相同。CR-001 至 CR-009 的复核、注释和签收结论完整留存。 [签收核对](../../../../build/d15-t04/final-verify/intake.json) · [B 清单](../../../../build/d15-t04/b-recheck-11/signed-inputs.json) · [签收问题单](review-signed.md) · [问题单原件](../../../../build/d15-t04/final-verify/review-signed.original.md)

沿用 SHA-256 匹配的 Windows x64 MSVC 14.44.35207／SDK 10.0.26100.0 正式 Debug 和 Release 构建。复查两配置共 12 个 Shader 包的 ABI，控制块为 64 B，`maxRadius` 偏移为 40 B。在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129 上执行 `python -X utf8 build/d15-t04/final-verify/Replay.py`，本次 6 项检查和 2 次 `--hidden --poll-limit=3` 正式启动的退出码均为 0。 [运行回执](../../../../build/d15-t04/final-verify/final-replays.json) · [双配置 ABI](../../../../build/d15-t04/final-verify/package-abi.log) · [Debug 构建](../../../../build/d15-t04/a-correction-11/product-Debug.log) · [Release 构建](../../../../build/d15-t04/a-correction-11/product-Release.log)

| 验证范围 | 实现与证据 |
|---|---|
| `display-post-processing`，3 项需求、18 个场景 | 按冻结的镜头及有效渲染矩形求有符号 CoC，合成从配对附件取代表性深度及覆盖。共享的六个 Pass 在 TAA 后生成显示前 HDR，两类历史仍按原生产点配对。最终三路径回放包含两种带偏移的渲染矩形，CoC 最大绝对误差为 3.91×10⁻⁷ 渲染像素。0°／20° 排序对照的露出绿值均为 62.4375。满覆盖、半覆盖和半过渡权重分别读回蓝 0、0.4375、0.437256。分格、短轴、有限远面、断层、可达与不可达高亮及空间 AA 的覆盖沿用已核对的签收和整改记录。 [CoC 与图](../../../../Engine/Renderer/PostProcess/DepthOfField.cpp) · [共享显示输入](../../../../Engine/Renderer/Paths/Forward.cpp#L3625) · [三路径](../../../../build/d15-t04/final-verify/paths.log) · [排序](../../../../build/d15-t04/final-verify/order-tilted.log) · [覆盖](../../../../build/d15-t04/final-verify/coverage.log) · [相关标样](#a-correction-11) |
| `view-preparation`，1 项需求、5 个场景 | 从 View 冻结请求决定镜头准入及每次图尝试的实际附件开销。Runtime 只在匹配的接受输出包含有效镜头生产者时确认 Physical。旁路、双 View、SSR 捕获与追踪预算差异及缩减重试沿用已复核的证据。最终回放复查两份历史前驱跨镜头设置、曝光及适配／不兼容候选持续接续。 [图准入](../../../../Engine/Renderer/Paths/Forward.cpp#L1209) · [Runtime 接受](../../../../Runtime/Frame.cpp#L894) · [旁路与双 View](../../../../build/d15-t04/a/bypass.log) · [预算重试](../../../../build/d15-t04/a-correction-2/retry.log) · [历史](../../../../build/d15-t04/final-verify/history.log) |
| `editor-viewport-output`，1 项需求、1 个场景 | 核对主 View 请求、相机参数输入、匹配的有效结果与等待原因。Editor 通过 Scene 和 View 匹配的事务修改请求，以实际交付图像显示效果。使用已有的旁路、双 View、视口映射和拾取回放证据。 [面板](../../../../Editor/Panels/Workspace.cpp#L1000) · [事务](../../../../Editor/Session/EditorSession.cpp#L722) · [本地回放记录](#a-local-verification) |
| `scene-document-persistence`，1 项需求、2 个场景 | v1 省略景深时为 Off，合法 Physical 请求与镜头值一起恢复。最终 Open／Save As 回放通过缺省、待生效、往返、省略和非法值原子拒绝。 [读取](../../../../Editor/Session/SceneDocumentRead.cpp#L886) · [写入](../../../../Editor/Session/SceneDocumentWrite.cpp#L336) · [文档回放](../../../../build/d15-t04/final-verify/document.log) |

验证覆盖 4 份增量、6 项需求及 26 个场景的实现和证据。六段镜头子图沿用共用的渲染组装、资源声明和接受事务，符合设计与项目镜头合同。OpenSpec 1.13.2 严格校验通过。原生证据覆盖登记的 Intel 设备及自动回放，未覆盖其他设备、人工窗口交互、GPU 耗时及从文件通知开始的热重载。 [架构合同](../../../../Docs/Architecture.md#lens-effects) · [Change 校验](../../../../build/d15-t04/final-verify/openspec-intake-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- 四份主规格合入 5 项新增需求、1 项修改需求和 23 个新增场景。原有 180 个场景均保留，其中 3 个按增量更新。Change 和全部 49 份主规格通过 OpenSpec 1.13.2 严格校验。 [显示处理](../../../specs/display-post-processing/spec.md) · [View 准备](../../../specs/view-preparation/spec.md) · [编辑器视口](../../../specs/editor-viewport-output/spec.md) · [场景文档](../../../specs/scene-document-persistence/spec.md) · [同步核对](../../../../build/d15-t04/final-verify/sync-audit.json) · [主规格校验](../../../../build/d15-t04/final-verify/openspec-prearchive-validation.json)
- 2026-12-06，OpenSpec 1.13.2 归档本 change，沿用已核对的规格同步结果。归档后四份主规格与增量比对一致，49 份主规格再次通过严格校验。完整签收记录随归档保留，可阅读副本调整了相对链接，原件按签收指纹另行留存。 [归档回执](../../../../build/d15-t04/final-verify/openspec-archive.json) · [归档后规格校验](../../../../build/d15-t04/final-verify/openspec-post-archive-validation.json) · [签收记录](review-signed.md) · [签收原件](../../../../build/d15-t04/final-verify/review-signed.original.md)
- D15-T04 已验收，开发计划的当前包为 D15-T05，HDR Bloom 待规划。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D15-T05](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t05)
- 归档及计划链接核对后，`Docs/CodeReview.md` 已按模板逐字节复位。归档内 17 项任务全部完成，OpenSpec 无活动 change。 [复位前链接核对](../../../../build/d15-t04/final-verify/before-reset-link-audit.json) · [活动 change 清单](../../../../build/d15-t04/final-verify/openspec-final-list.json)
