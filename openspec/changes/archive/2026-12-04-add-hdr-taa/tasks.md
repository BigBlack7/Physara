# Tasks

[D15-T03](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t03) 在 D15-T01 的 per-View 历史和 D15-T02 的雾后 HDR 之上实施。以 [技术设计](design.md) 和 [增量规格](specs/display-post-processing/spec.md) 为入口。在实际任务证据处登记命令、输入身份、结果、复用与缺口。临时程序、样例、回放和 GPU 读回只放 `build/d15-t03/`。 [验证约定](../../../../.agents/skills/physara-verification/SKILL.md)

## 1. AA 请求与每 View 采样准备

- [x] 1.1 沿 View、主 View 文档事务和 Workspace AA 入口增加 TAA。区分请求、待准备／拒绝原因和有效输出。通过真实 v1 保存／Open 验证省略字段取 None、未首帧确认的 `taa` 可以往返、无效值原子拒绝。在诊断预览核对实际 None 及请求保留，正常出图后核对接受凭据和映射。 [文件要求](specs/scene-document-persistence/spec.md) · [视口要求](specs/editor-viewport-output/spec.md)
- [x] 1.2 将从 View 最近接受记录取得的 Halton(2,3) 样本接入主和离屏候选。用非对称、奇数有效矩形的已知点核对稳定裁剪与实际投影，覆盖有限透视、无限远透视和正交。以本轮最偏样本检查固定 guard band 保留边界几何及正确拾取。对比 None／FXAA 与已确定的实际阴影诊断均以零 jitter 准备。 [按 View 采样要求](specs/view-preparation/spec.md)

## 2. 共享透明标记和 HDR 解析

- [x] 2.1 在共享 Refractive / Alpha Blend 生产逐像素失效标记，接上实际管线附件、生成接口和图用途。以一个有折射、覆盖零的 BLEND、重叠、多层、遮挡及 MASK 孔的同轮读回核对标记和原有 HDR alpha／D32。用无透明读者对照确认附件按需缺省。 [合成要求](specs/static-forward-rendering/spec.md)
- [x] 2.2 登记并构建 1:1 TAA Shader 产品包及 C++ 入口，按现有生成 ABI 和反射核对颜色附件、D32、标记、采样器及常量域。完成仅当前重建分支、留边和有效矩形。用固定 3×3 非对称色块和独立点位期望值验证滤波方向、归一化及负瓣约束，检查首帧图只依赖已初始化的数据。 [重建要求](specs/display-post-processing/spec.md#requirement-reconstruct-one-stable-hdr-image-at-the-scene-render-resolution)
- [x] 2.3 完成稳定色与 raw 深度的独立重投影采样、覆盖识别、深度一致性、曝光倍率、HDR 处理、邻域裁剪和有效权重。用一组相容斜面及前后表面 readback 验证 Y 方向、深度点与 stable 双线性位置、双向显露及极点退路。给出 raw 判定阈值及近远精度。用可区分的曝光标样分别检查有效历史一次换算、当前透明和前次受污染的样点退回当前重建。 [积累要求](specs/display-post-processing/spec.md#requirement-reproject-only-reliable-history-and-accumulate-in-the-current-exposure)

## 3. 共享图接入、准入和成功提交

- [x] 3.1 在共用后段从雾后采样对声明 TAA，接续现有 ColorGrading 和缩放。对照编译图的有效读取、写入、保留出口和上传所用 ABI，确认三路径共用解析且有序。分别验证 FXAA 的现有入口，以及 TAA 图使用稳定显示输入和正确的独立 D32 视图。按实际画布和活跃读者核算 TAA 附件与上传，一次真实容量拒绝可区分本路待选、对端成功与恢复后有效选择。 [显示出口要求](specs/display-post-processing/spec.md) · [View 准入要求](specs/view-preparation/spec.md)
- [x] 3.2 在本轮最终选中的上游生产配方上检查 TAA 前驱。沿用 T01 阴影实际采样兼容及 T02 雾合同，验证静态内容、cut、路径／栅格、有效雾或解析代变更先重建再积累。纯相机移动导致的一组透明绘制进出可见集、曝光和未参与的后段设置各自按仍相容的配方接续。在 TAA 开关及 TAA 专用程序变更时独立检查可接续的 SSR 前驱。验证完整 Shader 代就绪切换、拒绝不兼容 ABI 时原有效代仍可使用，并以包及实际绑定身份区分。 [时域资格](specs/view-preparation/spec.md)
- [x] 3.3 在现有 Runtime 接受路径核对 `TaaHdr`、代表性 raw D32 和覆盖／失效标记的准确出口，原子发布 per-View 历史及样本进度。用一条有主／离屏不同矩形与相机的回放核对同票据双路、错配导出拒绝、只成功一路及一次未接受工作；已保留的旧输出继续按其票据解释。检查正常接受关闭回收后续取样资格；被合规裁去的合成或诊断结果仅确认自己的出口。 [提交合同](../../../../Docs/Architecture.md#history-commit)

<a id="local-verification"></a>
## 4. A 的本地综合验证

- [x] 4.1 构建受影响的正式 Physara 目标及 Shader 包，在支持的 Windows x64/MSVC 和 OpenGL 后端完成 Debug、Release 隐藏启动。记录设备、驱动、构建配置以及用于回放的源码和包身份，按最小覆盖复用前节通过且输入匹配的证据。以严格 OpenSpec 校验、修改范围 diff 和本地链接核对确认交付文档。 [构建说明](../../../../Docs/Build.md)
- [x] 4.2 在原生后端回放固定细节和相机运动序列。按设计登记 ROI、两轮 16 样本、当前重建和独立空间参考，确认像素时域亮度标准差 RMS 和空间误差门槛。合用有深度显露、折射／BLEND、前次透明退出、曝光跨一档、留边和有限远面覆盖的工作输入，量化与独立参考或同相位当前重建的 FP16 误差。以 Shader 版本、pass 生产点和 HDR／D32 读回核对三路径、有效高度雾和有限透视、无限远透视与正交的共同合同。三路径间轮换原生标样和路径切换，不复制整套数值矩阵。 [误差门槛](design.md#risks--trade-offs)
- [x] 4.3 回放有历史的相机连续移动、明确 cut、静态内容修改、路径切换、退出／恢复 TAA 和双 View 异步接受。联合检查实际路径、有效 AA、渲染矩形、前驱／当前票据、样本序号、反射与透明后的两个导出点和失败后的恢复。复用匹配的遮挡、超限、仅诊断、隐藏或安全 UI 证据。只在像素错误、生产身份变化或独立风险缺口扩充原生回放，记录实际未覆盖的设备与交互范围。 [接受要求](specs/view-preparation/spec.md)

## 5. 独立 A/B 交接

- [x] 5.1 A 完成实现与本地验收后填写当前问题单，登记基准提交、完整待审实际输入、可定位的构建及读回产物、回放入口和边界。按当时风险给出 B 的 X/Y/Z 档位建议及模型。重点交付 stable／sample 坐标、实际透明拒绝和跨票据成对引用证据，交由维护者调度 B。 [问题单](review-signed.md) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 5.2 B 完成首审并补充第一方文件注释。2026-12-04 在 A 交接的 `0c9fde5` 工作区输入上登记 CR-001 至 CR-007（2 项 P1、5 项 P2），待 A 整改。NVIDIA 原生回放、Shader 包对照、注释覆盖及调度字段见[本轮问题单](review-signed.md)。 [独立审查约定](../../../../.agents/skills/physara-review/SKILL.md)
- [x] 5.3 A 完成 CR-001 至 CR-007 的首轮整改与自检，并完成 CR-002 二轮整改与自检。保留 B 的审查记录及注释，按修订版重建并回放，登记实际输入、检查和证据。 [首轮整改](#a-correction-1) · [二轮整改](#a-correction-2) · [待复核的问题单](review-signed.md)
- [x] 5.4 B 已复核修订版实现、原生回放及最终注释。首轮关闭 CR-001、CR-003 至 CR-007，二轮关闭 CR-002 并签收 D15-T03。 [首轮记录](#b-recheck-1) · [签收记录](#b-recheck-2)

<a id="final-verification"></a>
## 6. 最终验证、规格同步和归档

- [x] 6.1 A 在 B 签收后核对签收的实际交付输入，最终 OpenSpec verify 和签收产物原生复验通过。按实现、直接消费者和实际证据核对工作包目标与验证范围。 [签收后最终验证](#signed-verification)
- [x] 6.2 A 同步五份增量规格，确认既有场景和新合同在主规格完整保留。严格校验和本地链接核对通过，已保存 B 签收原件并准备可阅读的归档记录。 [规格同步记录](#archive-closeout)
- [x] 6.3 A 归档已验收 change，更新 D15 当前工作包和引用。归档、任务状态、主规格、开发计划和已保留问题单核对通过，当前问题单已按模板恢复。 [归档记录](#archive-closeout) · [开发状态规范](../../../../Docs/Developments/Developments.md#22-change-的准备与追踪)

<a id="a-local-evidence"></a>
## A 本地验证记录

正式目标用 Windows x64、MSVC 14.44.35207 和 SDK 10.0.26100.0 构建。原生图读回使用 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129。最小回放程序复用实际 Runtime 图提交和 Release 库，观察代码仅登记图资源、从图导出读回并在指定回放中注入失败。 [证据目录](../../../../build/d15-t03/a)

| 任务 | 执行与结果 |
|---|---|
| 1.1、1.2 | `Run.py document` 用实际 v1 Open/Save As 核对省略字段、首帧待确认时保存与非法字段原子拒绝。`history` 核对有限透视、无限远透视、正交、缩放和诊断。`sampling` 在奇数画布验证 16 相位的保守可见集和稳定拾取，极值分别为 0.46875 和 0.462963 px。实际 CSM 诊断使用零偏移。 [文档](../../../../build/d15-t03/a/handoff-document.log) · [历史](../../../../build/d15-t03/a/handoff-history.log) · [边界采样](../../../../build/d15-t03/a/handoff-sampling.log) |
| 2.1、3.1 | `paths` 用三路径实际图核对薄壁、体积折射、多层 BLEND、零覆盖、遮挡、MASK、有限远面，以及 Fog、TAA、ColorGrading 的输入和顺序。`quality` 核对无透明读者时省去标记，`history` 核对 FXAA 仍有效。`sampling` 中 3713 × 1871 的离屏布局只使 TAA 超出附件预算，主 View 继续提交，离屏恢复后从自己的旧票据继续。 [三路径](../../../../build/d15-t03/a/handoff-paths.log) · [容量](../../../../build/d15-t03/a/handoff-sampling.log) |
| 2.2、4.1 | `cmake --build build --config <Debug/Release> --target Physara` 双配置通过。`Run.py hidden-<Debug/Release>` 退出码均为 0。`PhysaraShaderBuild check` 按生成 ABI 验证每配置 17 个 TAA 相关包。常量上传使用 144 B 生成结构，首帧图无历史读取。严格 OpenSpec、改动范围 whitespace 检查和本地链接检查通过。 [Debug](../../../../build/d15-t03/a/build-Debug-volume-abi.log) · [Release](../../../../build/d15-t03/a/build-Release-volume-abi.log) · [Shader ABI](../../../../build/d15-t03/a/verified-abi.log) · [规范](../../../../build/d15-t03/a/verified-openspec.log) · [链接](../../../../build/d15-t03/a/verified-links.log) |
| 2.3、4.2 | `quality` 在 (8,61) 起的 157 × 1 ROI 运行两个 16 相位周期，用第二周期比较同相位仅当前重建和解析条纹空间参考。时域亮度标准差 RMS 比为 0.11974，空间 MSE 比为 0.101644。157 个样点区分一档曝光的正确换算。`slope` 核对 3,867 个可区分的斜面样点及位于前次眼点后的回退。`motion` 的双向深度不一致、前次透明和越界样点分别为 777／76、11,071 和 1,174 个，通过当前重建的 2 FP16 ULP 对照。`hdr-limit` 在输入 63,808 时保持有限超白，稳定 R 为 63,776。深度容差基线为 `4e-7 + 1e-6 * scale`，局部坡度增量最高为 `0.02 * scale`。 [收敛与曝光](../../../../build/d15-t03/a/handoff-quality.log) · [斜面](../../../../build/d15-t03/a/handoff-slope.log) · [显露](../../../../build/d15-t03/a/handoff-motion.log) · [HDR 上限](../../../../build/d15-t03/a/handoff-hdr-limit.log) |
| 3.3、4.3 | `history` 核对同轮主、离屏两路精确的颜色／D32／标记出口。单路错配、未接受的原生前缀和隐藏各保持原有配对及样本相位，合规关闭和重开、cut、静态内容及路径切换按各自票据处理。 [提交与恢复](../../../../build/d15-t03/a/handoff-history.log) |
| 3.2 | `delivery` 使用正式编译器生成的整代候选，经 Runtime 实际预检、创建和发布 Pipeline。TAA 专用包变化先重建、随后累积，并接续 SSR。只改 ColorGrading 同时接续两种历史。错误 ABI 退回仍在使用的有效代，实际绑定的 Prime／Resolve 角色、包内容和代号已记录。纯相机移动使透明绘制进出可见集，TAA 继续积累。Fog 生效使 TAA 重新建立，SSR 在雾的变更和 TAA 开关中维持自己的前驱。 [候选编译](../../../../build/d15-t03/a/verified-candidates.json) · [图与代号](../../../../build/d15-t03/a/handoff-delivery.log) |

本地检查覆盖上述 OpenGL 设备及自动回放。窗口手工交互、其它设备和后端留在本次证据范围之外。首次目录监听至完整冷编译回放达到时限，保留原日志。本轮从已编译候选的交付入口提交完整 Shader 代，沿正式 Runtime 预检和切换。带标记的体积折射角色首次整代准入因缺少色散字段反射被拒绝，修正后验证了整代准入及三路径的实际体积折射。 [目录监听记录](../../../../build/d15-t03/a/verified-reload.log) · [首轮拒绝](../../../../build/d15-t03/a/delivery-volume-reflection-failure.log)

离屏 View 成功调整渲染与显示画布后，首次接受只重建，第二次从新的布局接续。A 交接建议为 X 档，GPT-6.2 Astra `xhigh`。 [布局变化](../../../../build/d15-t03/a/handoff-sampling.log) · [本轮交接](review-signed.md)

<a id="a-correction-1"></a>
## A 首轮整改记录

基准为 `0c9fde525ab006c4fbb2d32c08e93989d83bf5a6`。整改前核对 B 的 28 份源码及构建输入的注释审计，以及 A 原交接的 760 个构建文件。保留 B 原问题单和本轮实际源码清单。回放在 Windows x64、MSVC 14.44.35207、NVIDIA GeForce RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01 执行，使用重建的 Release 库、Shader 包和从当前 Runtime 生成的观察入口。 [B 原始记录](../../../../build/d15-t03/a-correction-1/review-b-original.md) · [回放入口](../../../../build/d15-t03/a-correction-1/Run.py)

| 发现 | A 修正与自检 |
|---|---|
| CR-001 | 查询冻结的活动代。匹配 Prime／Resolve 齐备时继续接受提交，缺管线时报告准备原因。离屏纯不透明 TAA 在候选等待和错误 ABI 下各连续提交 3 帧，前驱相接且错误诊断可见。合法代生效后重新建立并积累。 [活动代回放](../../../../build/d15-t03/a-correction-1/reload-in-use.log) |
| CR-002 | 用齐次投影的项幅与实际深度量级估计舍入，在前次 raw 单位核对误差和局部坡度。复跑 0.1 米与 0.000002 米近平面的同一显露序列，各 1,560 个像素均在 2 FP16 ULP 内。斜面独立参考核对了 3,867 点，三路径继续区分覆盖的有限远面零深度与空背景。 [普通近平面](../../../../build/d15-t03/a-correction-1/depth-control.log) · [小近平面](../../../../build/d15-t03/a-correction-1/depth-small.log) · [斜面](../../../../build/d15-t03/a-correction-1/slope.log) · [三路径](../../../../build/d15-t03/a-correction-1/paths.log) |
| CR-003、CR-004 | Scene 静态内容代判断环境创作变更，活动 IBL 位随受光 Draw 进出。透明物双向进出时历史连续，未受影响的墙面保持可靠，实际环境强度修改重新建立历史。水平零偏移的 62 个干净邻列保留可靠位，非零偏移下的对应有效足迹和标记中心仍拒绝历史。 [可见性与足迹](../../../../build/d15-t03/a-correction-1/visibility.log) · [前次透明回退](../../../../build/d15-t03/a-correction-1/motion.log) |
| CR-005 | HDR 还原结果保持在线性邻域范围内。恒定三通道精确保留 65,152／32,576／16,288。有纹理高亮峰值 62,016，2,351 个样点的历史贡献大于 4 FP16 ULP。固定细节和一档曝光复跑通过，157 个样点区分有无正确重标定。 [恒定 HDR](../../../../build/d15-t03/a-correction-1/hdr-limit.log) · [纹理高亮](../../../../build/d15-t03/a-correction-1/hdr-pattern.log) · [收敛与曝光](../../../../build/d15-t03/a-correction-1/quality.log) |
| CR-006、CR-007 | 包摘要加入规范角色与实际宏。四个解析角色和普通／标记材质对的六个摘要不同，原样重编译与正式包摘要一致，各组 ABI 相符。公开 C++ 入口的未知角色和非法结构值均返回可定位的 `UnsupportedProfile`，进入 GLSL 编译的阶段数为 0。 [编译器回放](../../../../build/d15-t03/a-correction-1/compiler-preflight.log) |

正式 Debug、Release 构建和隐藏启动通过，TAA 常量块保持 144 B，两配置各 17 个包通过 ABI 核对。复跑双 View 失败隔离以及 TAA、SSR、雾与后段显示的独立换代。热切换从已编译候选交付入口验证，覆盖边界为本设备的自动回放。首次组合回放在本设备的 SSR 预热触及原 18 秒上限，保留日志并按同一标样调整预热上限。 [Debug](../../../../build/d15-t03/a-correction-1/build-Debug.log) · [Release](../../../../build/d15-t03/a-correction-1/build-Release.log) · [ABI](../../../../build/d15-t03/a-correction-1/verified-abi.log) · [双 View](../../../../build/d15-t03/a-correction-1/history.log) · [换代](../../../../build/d15-t03/a-correction-1/delivery.log) · [首次预热](../../../../build/d15-t03/a-correction-1/delivery-initial-warm.log)

<a id="b-recheck-1"></a>
## B 首轮整改复核

2026-12-04，B 核对首轮整改清单后，在 RTX 4080 Laptop GPU / OpenGL 4.6 上独立复跑原显露、斜面、换代、透明足迹、HDR 和编译器检查。CR-001、CR-003 至 CR-007 已关闭。两种透视近平面各 1,560 个显露点均通过；正交镜头的补充对照仍未满足 CR-002。同一对 5 米与 12 米的静态平面，在 20 米远面下 697 点全部通过，远面为 1,048,576 米时 410 点超出 2 FP16 ULP。B 已补充重投影接口的投影匹配前提和误差单位；下一轮需复核正交深度容差及其说明。 [问题单](review-signed.md) · [标样源码](../../../../build/d15-t03/b-recheck-1/Ortho.inc) · [短远面](../../../../build/d15-t03/b-recheck-1/ortho-short.log) · [长远面](../../../../build/d15-t03/b-recheck-1/ortho-long.log)

<a id="a-correction-2"></a>
## A 二轮整改记录

CR-002 根据投影类型估计舍入。正交使用 W=1 的仿射 Z 及两端实际光栅项，透视使用齐次 Z/W 的量级。生成 ABI 增加正交标志，常量块为 144 B。A 已核对上一轮 B 的工作区输入、751 个构建文件和 10 份回放回执，以当前 Runtime 和正式 Release 库重建 B 的正交标样。 [数值设计](design.md) · [B 复核输入](../../../../build/d15-t03/a-correction-2/review-b-input.json) · [回放入口](../../../../build/d15-t03/a-correction-2/Run.py)

| 验证 | 实际结果 |
|---|---|
| 正交显露和同表面累积 | `ortho-short`、`ortho-long` 复跑 20 米和 1,048,576 米远面的同一场景。每组 697 个显露像素逐通道在 2 FP16 ULP 内。分别核对 6,313 个同背景像素，有 3,103 和 2,996 个像素朝前次稳定色变化超过 4 FP16 ULP。 [短远面](../../../../build/d15-t03/a-correction-2/ortho-short.log) · [长远面](../../../../build/d15-t03/a-correction-2/ortho-long.log) |
| 深度和画质回归 | 两种透视近平面各 1,560 个显露像素通过。斜面 3,867 点及眼后退路通过。Forward、Forward+、Deferred 的有限远面零深度和覆盖对照通过。固定细节的收敛及一档曝光对照通过。 [普通近平面](../../../../build/d15-t03/a-correction-2/depth-control.log) · [小近平面](../../../../build/d15-t03/a-correction-2/depth-small.log) · [斜面](../../../../build/d15-t03/a-correction-2/slope.log) · [三路径](../../../../build/d15-t03/a-correction-2/paths.log) · [收敛](../../../../build/d15-t03/a-correction-2/quality.log) |
| 正式目标和交接 | Windows x64 MSVC 的 Debug、Release 构建与隐藏启动通过，两个配置的四个 TAA 包各通过生成 ABI 核对。严格 OpenSpec、文档链接和 diff 检查通过。交接清单绑定本轮输入及成功回放。图像读回在 RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01 执行。 [Debug](../../../../build/d15-t03/a-correction-2/build-Debug.log) · [Release](../../../../build/d15-t03/a-correction-2/build-Release.log) · [ABI](../../../../build/d15-t03/a-correction-2/verified-abi.log) · [证据目录](../../../../build/d15-t03/a-correction-2) |

<a id="b-recheck-2"></a>
## B 二轮整改复核与签收

2026-12-04，B 在 `0c9fde525ab006c4fbb2d32c08e93989d83bf5a6` 的二轮整改工作区签收。CR-002 关闭，七项发现均已通过。B 独立重编原生回放并登记 23 个工作区链接库。20 米和 1,048,576 米正交远面各 697 个显露像素均在 2 FP16 ULP 内；此前长远面有 410 点超差。同一背景各 6,313 个匹配样点中，分别有 3,103 和 2,996 点显示超过 4 FP16 ULP 的历史贡献。 [原生回执](../../../../build/d15-t03/b-recheck-2/replays.json) · [签收清单](../../../../build/d15-t03/b-recheck-2/signed-inputs.json)

B 核对 CPU 标志到 Shader 的传递、双配置生成 ABI，以及正交与透视误差项的注释。两种透视近平面、斜面、三路径、画质与曝光、编译器对照通过。二轮运行覆盖 RTX 4080 Laptop GPU / OpenGL 4.6，驱动 621.01；双配置隐藏启动复用 A 记录。调度沿用原独立 B 会话，档位建议与实际配置记录见问题单。 [问题单](review-signed.md) · [ABI 对照](../../../../build/d15-t03/b-recheck-2/abi.json)

<a id="signed-verification"></a>

## A 签收后最终验证

2026-12-04，A 在 `v2.0@0c9fde525ab006c4fbb2d32c08e93989d83bf5a6` 核对 40 项实际工作区输入、3 项合同、753 项正式构建产物、34 个 B 回放链接库和 63 个登记证据文件。各项 SHA-256 匹配，签收阶段相对 A 二轮交接只追加了 B 的任务记录。B 的 8 份回放及 A 二轮的 9 份回放和启动回执均匹配登记产物。CR-001 至 CR-007 的复核及注释结论随原件留存。A 建议 X 档（GPT-6.2 Astra，`xhigh`），B 实际调度配置待维护者登记。 [签收核对](../../../../build/d15-t03/final-verify/signed-verification.json) · [签收清单](../../../../build/d15-t03/final-verify/b-signed-inputs.json) · [问题单原件](../../../../build/d15-t03/final-verify/review-signed.original.md)

复用 SHA-256 匹配的签收构建、双配置 Shader ABI 和 B 回放程序。在 Windows x64、NVIDIA GeForce RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01 复跑 `ortho-long`、`paths`、`history`、`document`，并以签收的 Debug 和 Release 正式程序执行 `--hidden --poll-limit=3`。六项退出码均为 0。 [回放入口](../../../../build/d15-t03/final-verify/Replay.py) · [最终运行回执](../../../../build/d15-t03/final-verify/final-replays.json) · [签收 ABI](../../../../build/d15-t03/b-recheck-2/abi.json)

| 规格范围 | 实现与验收依据 |
|---|---|
| `display-post-processing`，4 项需求、7 个场景 | 共享解析以 3×3 Lanczos-2 重建稳定 `TaaHdr`，独立处理原始深度点采样和稳定色双线性采样，显示阶段接收实际 AA 对应的 HDR。长远面 697 个显露像素都在 2 FP16 ULP 内，6,313 个同背景样点中有 2,996 个显示超过 4 FP16 ULP 的历史贡献。复用签收画质对照的时域 RMS 比 0.119841、空间 MSE 比 0.104078 及一档曝光的 157 个区分点。既有 FXAA、缩放和首次采样的合同由显示入口与本地记录核对。 [解析 Shader](../../../../Shaders/PostProcess/Taa.frag) · [显示入口](../../../../Engine/Renderer/PostProcess/Display.cpp) · [正交复验](../../../../build/d15-t03/final-verify/ortho-long.log) · [签收画质](../../../../build/d15-t03/b-recheck-2/quality.log) |
| `editor-viewport-output`，1 项需求、10 个场景 | Workspace 通过匹配本次接受帧确认实际 AA 与图像映射，诊断和等待期间保留请求。双 View 回放核对实际 AA、关闭与恢复、投影和布局切换。偏移画布的稳定拾取和容量恢复复用已记录证据。 [Viewport 消费](../../../../Editor/Panels/Workspace.cpp) · [双 View 复验](../../../../build/d15-t03/final-verify/history.log) · [采样证据](../../../../build/d15-t03/a/handoff-sampling.log) |
| `scene-document-persistence`，1 项需求、12 个场景 | 核对主 View 原有持久化字段和 AA 字符串的读写分支。最终 Open／Save As 回放通过 v1 缺省、待首帧确认的 TAA 往返及非法 AA 值原子拒绝。 [读取](../../../../Editor/Session/SceneDocumentRead.cpp#L814) · [写入](../../../../Editor/Session/SceneDocumentWrite.cpp#L299) · [文档复验](../../../../build/d15-t03/final-verify/document.log) |
| `static-forward-rendering`，1 项需求、6 个场景 | Forward、Forward+、Deferred 读回覆盖了代表性 D32、雾后解析顺序、体积折射、BLEND 和 MASK。三路径的有限远面样点均为 D32=0 且覆盖为 1，按 View 需求准入透明失效标记。 [共享图](../../../../Engine/Renderer/Paths/Forward.cpp) · [三路径复验](../../../../build/d15-t03/final-verify/paths.log) |
| `view-preparation`，4 项需求、15 个场景 | 从 View 最近接受记录获得 Halton 相位，Runtime 按实际导出口校验并成对发布颜色、深度和标记。错配及未接受图前缀保持旧票据，双 View 独立推进。复用已复核的整代等待、非法 ABI 拒绝、可见集变化及上游生产配方切换证据，核对 TAA 与透明前 `ReflectionHdr` 各自的前驱。 [采样准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L553) · [接受入口](../../../../Runtime/Frame.cpp#L864) · [View 发布](../../../../Engine/Renderer/View.cpp#L1102) · [双 View 复验](../../../../build/d15-t03/final-verify/history.log) · [B 活动代复核](../../../../build/d15-t03/b-recheck-1/reload-in-use.log) · [生产配方](../../../../build/d15-t03/a-correction-1/delivery.log) |

按五份增量规格核对 11 项需求和 50 个场景的实现及证据，活动 change 通过 OpenSpec 1.13.2 严格校验。本轮复验使用签收产物，先前的自动回放另有 Intel OpenGL 4.6 证据。手工编辑器交互、其它设备与后端尚未覆盖。热换代证据覆盖从正式编译候选进入 Runtime 到实际发布，目录监听至冷编译的首次尝试达到时限。 [Change 校验](../../../../build/d15-t03/final-verify/openspec-change-verify.json) · [本地覆盖和边界](#a-local-evidence)

<a id="archive-closeout"></a>

## 规格同步与归档

- 五份主规格合入 3 项新增需求、8 项修改需求和 10 个新增场景。原有 40 个场景全部保留，其中 4 个按增量更新。活动 change、49 份主规格和归档前本地链接均通过检查。 [显示处理](../../../specs/display-post-processing/spec.md) · [视口](../../../specs/editor-viewport-output/spec.md) · [场景文档](../../../specs/scene-document-persistence/spec.md) · [共享渲染](../../../specs/static-forward-rendering/spec.md) · [View 准备](../../../specs/view-preparation/spec.md) · [合并核对](../../../../build/d15-t03/final-verify/sync-audit.json) · [主规格校验](../../../../build/d15-t03/final-verify/openspec-prearchive-validation.json) · [链接核对](../../../../build/d15-t03/final-verify/prearchive-link-audit.json)
- OpenSpec 1.13.2 于 2026-12-04 归档本 change。归档时沿用已核对的同步结果，归档后五份主规格与增量再次匹配，全部 49 份主规格通过严格校验。B 签收记录随归档保留，可阅读副本更新了链接，签收原件按 SHA-256 留存。 [归档回执](../../../../build/d15-t03/final-verify/openspec-archive.json) · [归档后规格校验](../../../../build/d15-t03/final-verify/openspec-post-archive-validation.json) · [签收记录](review-signed.md) · [签收原件](../../../../build/d15-t03/final-verify/review-signed.original.md)
- D15-T03 已验收，开发计划已指向具备前置的 D15-T04，物理景深 DoF 待规划。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D15-T04](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t04)
- 归档与计划链接核对通过后，`Docs/CodeReview.md` 已按模板逐字节复位。归档内 18 项任务全部完成，OpenSpec 无活动 change。 [复位前归档核对](../../../../build/d15-t03/final-verify/archive-audit-before-reset.json) · [OpenSpec 活动清单](../../../../build/d15-t03/final-verify/openspec-final-list.json)
