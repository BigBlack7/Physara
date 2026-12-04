# Code Review

> 本页保留 D15-T03 的两轮独立复核与 B 最终签收记录。签收原件和 A 的复验见 [签收后最终验证](tasks.md#signed-verification)。

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-04，B 二轮整改复核通过并签收 D15-T03。CR-001 至 CR-007 全部关闭，待 A 最终验证、规格同步与归档。 |
| 模式 / 关联范围 | 单 change。D15-T03 HDR TAA。 [工作包](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d15-t03) · [add-hdr-taa](proposal.md) |
| Agent-A / Agent-B 会话 | A 原实施会话 / 本次维护者指派的独立 B 审查会话 |
| 待审版本 | `v2.0`，基准 `0c9fde525ab006c4fbb2d32c08e93989d83bf5a6`。二轮整改以 `a-correction-2/handoff.json` 的 `sourceAndChange` 和 `correctedSinceB` 为准，登记实际源码、change、构建、包和回放身份。 [二轮证据目录](../../../../build/d15-t03/a-correction-2) · [首轮整改](../../../../build/d15-t03/a-correction-1/handoff.json) · [原始交接](../../../../build/d15-t03/a/handoff.json) |
| A 建议的审查档位 | X，GPT-6.2 Astra `xhigh`。同时核对两种栅格的重投影、透明的历史拒绝、旧 GPU 资源的读取寿命，以及双 View 安全接受和 Shader 整代切换。高后果边界需结合图和原生回放。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | B 独立会话已执行审查。实际调度档位、具体模型和推理级别未由维护者确认；保留上行 A 的 X 档建议。 |
| 审查覆盖 / 排除项 | 核对 View 请求、文档与 Workspace、稳定裁剪与采样光栅、三路径共享合成和整数标记、生成接口与体积折射反射、HDR 重投影、Runtime 成对接受及失败隔离。按 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 读实际改动的完整第一方文件和直接消费者。build 中只按需查登记的回放证据。 |
| 检查入口、结果与限制 | B 在注释前执行 `python build/d15-t03/a/Handoff.py --check` 通过。以下为 A 的登记证据，B 实跑见本页末段。`Run.py` 的 `sampling`、`paths`、`delivery`、`slope`、`motion`、`hdr-limit`、`quality`、`history`、`document` 与双配置隐藏启动记录在任务单。整代候选来自正式编译器，测试从 Runtime 候选交付入口观察原生切换。目录监听至完整冷编译的首轮回放达到时限。设备覆盖为 Intel OpenGL 4.6 自动回放。 [本地验证记录](tasks.md#a-local-evidence) |
| A 整改检查 | 从仓库根执行 `python build/d15-t03/a-correction-1/Handoff.py --check` 复核输入。用同目录 `Run.py`、Debug／Release 正式构建及 ABI 校验验证本轮修正。RTX 4080 Laptop GPU，OpenGL 4.6，驱动 621.01。热切换从已编译候选的交付入口验证，证据范围为本设备自动回放。 [整改记录](tasks.md#a-correction-1) |
| A 二轮整改检查 | 从仓库根运行 `python build/d15-t03/a-correction-2/Handoff.py --check`。同目录 `Run.py` 的 `ortho-short` 和 `ortho-long` 复用 B 的显露样点，并读回同一背景中的历史贡献。两种透视近平面、斜面、三路径和固定细节序列也已复跑。 [整改记录](tasks.md#a-correction-2) |

## 问题与整改

首审登记 7 项正式发现。首轮整改复核关闭 CR-001、CR-003 至 CR-007；二轮复核关闭 CR-002。各项保留首审依据、A 的修正和 B 的逐轮实测。

### CR-001 [P1] Shader 候选等待或被拒时，已就绪的 TAA View 停止出图

- 位置　`ForwardRenderer::FinishView` 第 1679 行对 Prime、Resolve 都调用 `CheckSwitchShader`。该函数先查新源码请求的等待或失败，再查活动代。 [View 收尾](../../../../Engine/Renderer/Paths/Forward.cpp) · [程序准入](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)
- 依据　已接受的完整 Shader 代在替代代准备或失败期间须能继续渲染。A 的任务 3.2 也要求验证 ABI 拒绝后的有效代。 [整代发布合同](../../../specs/shader-generation-reload/spec.md#requirement-publish-only-complete-compatible-shader-generations)
- 问题　已积累的纯不透明离屏 TAA 使用第 1 代、票据 9。新请求待编译时，对端提交 10–12；交付正式编译的错误 ABI 后，对端提交 13–15。六次离屏均无新票据，最后一次 TAA 一直是 9。A 的错误 ABI 回放使用有透明标记的 View，首先报错的 `TaaPrime` 恰好不属于该 View 的活动角色。 [B 回放](../../../../build/d15-t03/b/reload-in-use.log)
- 整改与验证要求　持续执行已就绪的活动代；为首次请求或缺少匹配活动管线的 View 保留准备原因。重放上述等待及失败两段，要求每帧在旧代产生新票据且前驱连续，同时保留新代错误诊断。再交付合法代，核对只在实际切换后按新生产配方建史。
- [x] A 已整改并自检
- A 修正与证据　`FinishView` 先查询本帧冻结的管线，缺管线才查询候选诊断。旧代在等待和错误 ABI 两段分别接受 3 笔连续票据，前驱匹配且候选错误仍可见。合法代生效后先 Prime，再以该票据 Resolve。 [View 收尾](../../../../Engine/Renderer/Paths/Forward.cpp) · [活动代回放](../../../../build/d15-t03/a-correction-1/reload-in-use.log)
- [x] B 已复核通过
- B 复核与证据　通过。复验已冻结的第 1 代，两路在候选等待时共同接受票据 9–11，错误 ABI 被拒后继续接受 12–14，每笔前驱连续，面板保留候选错误。合法第 2 代在票据 17 建史、18 恢复累积。源码中缺失管线仍由 `CheckSwitchShader` 返回原因。 [B 换代回放](../../../../build/d15-t03/b-recheck-1/reload-in-use.log)

### CR-002 [P1] 固定 raw 深度容差让已显露的远表面读到前景历史

- 位置　`ReadHistory` 第 147 行给所有 Reverse-Z 比较加上 `4e-7` 的绝对底限。 [解析 Shader](../../../../Shaders/PostProcess/Taa.frag)
- 依据　实际深度显露应回退当帧重建；本 change 为该对照登记了逐通道 2 个 FP16 ULP 的误差门槛。 [积累要求](specs/display-post-processing/spec.md#requirement-reproject-only-reliable-history-and-accumulate-in-the-current-exposure) · [数值门槛](design.md#risks--trade-offs)
- 问题　固定 5 米前景、12 米条纹背景，平移无限远透视相机。选取前次深度足迹完全在前景、当次中心位于背景的 1,560 点。近平面 0.1 米时全部符合当前重建；仅将近平面改为合法的 0.000002 米，有 1,430 点超差。画布 (116, 54) 的前后 D32 分别为 `4e-7` 和 `1.66667e-7`，相距 7 米的两表面通过深度门槛，稳定 R 为 0.0843506，当前重建应为 0.057607。 [普通近平面对照](../../../../build/d15-t03/b/depth-control.log) · [失败读回](../../../../build/d15-t03/b/depth-small.log)
- 整改与验证要求　为实际投影与 D32 数值误差确定有依据的比较范围。保留斜面所需容差，同时拒绝本例清晰分离的平面。复核两种近平面的相同显露像素，再复用已有斜面和有限远面零深度用例。
- [x] A 已整改并自检
- A 修正与证据　按 FP32 投影项幅和实际 D32 量级估计舍入，以导数将当前误差和局部坡度换到前次 raw 深度单位。两种近平面各 1,560 个显露像素逐通道符合 2 FP16 ULP 约定。斜面和三路径有限远面零深度回放通过。 [普通近平面](../../../../build/d15-t03/a-correction-1/depth-control.log) · [小近平面](../../../../build/d15-t03/a-correction-1/depth-small.log) · [斜面](../../../../build/d15-t03/a-correction-1/slope.log) · [有限远面](../../../../build/d15-t03/a-correction-1/paths.log)
- [x] B 已复核通过
- B 首轮复核与证据　**首轮未通过。** 原无限远透视缺陷已修正，两种透视近平面各 1,560 个显露像素均符合 2 FP16 ULP，斜面 3,867 个参考点通过。当时的 `ReadHistory` 把有限投影的抵消项同时加到两端的舍入预算；正交近平面为 0 时 `depthCancellation = 1`。在接近 1 的 raw 深度处，舍入预算可涵盖下面两个可区分表面的深度差。 [透视小近平面](../../../../build/d15-t03/b-recheck-1/depth-small.log) · [斜面对照](../../../../build/d15-t03/b-recheck-1/slope.log)
- B 原生反例　静态 5 米前景、12 米条纹背景，正交相机偏航 0.18 弧度。用射线与两平面求交选出显露区域，并确认历史落点周围 5×5 全为可靠前景、当前 D32 与背景相符。远面 20 米时 697 点全部通过。只把远面改为 1,048,576 米，仍是这 697 点，410 点超过 2 FP16 ULP。画布 (175, 66) 的前帧背景预期 D32 为 0.9999885559，旧前景实测为 0.9999952316，相差 112 个 D32 步长；当前重建 R 为 0.0003485777，解析却输出 0.0003530979。 [独立像素标样](../../../../build/d15-t03/b-recheck-1/Ortho.inc) · [短远面对照](../../../../build/d15-t03/b-recheck-1/ortho-short.log) · [长远面失败读回](../../../../build/d15-t03/b-recheck-1/ortho-long.log)
- 再次整改要求　校准正交投影的舍入预算，使上例可区分的前景被拒绝。复核两个正交远面的同一显露区域，并在长远面下检查确实匹配的纹理仍可积累。保留本轮已通过的透视深度、斜面及覆盖远面零深度对照。
- A 二轮修正与证据　正交以 W=1 的仿射 Z 点积和两帧光栅深度的实际相减项估计舍入。20 米和 1,048,576 米远面各 697 个原显露样点均在 2 FP16 ULP 内，长远面由 410 个超差降为 0。长远面另有 2,996 个相容背景样点可辨别出历史贡献。两种透视近平面、斜面和三路径的有限远面零深度对照通过。 [短远面](../../../../build/d15-t03/a-correction-2/ortho-short.log) · [长远面](../../../../build/d15-t03/a-correction-2/ortho-long.log) · [回归记录](tasks.md#a-correction-2)
- B 二轮复核与证据　**通过。** 核对相机标志、生成常量与 `ReadHistory` 的两条投影分支，并使用独立重编的程序回放上一轮的 5 米前景和 12 米背景。20 米、1,048,576 米远面各 697 个显露像素均符合逐通道 2 FP16 ULP，长远面超差数由 410 降至 0。两种远面各另取 6,313 个前后均可见的背景像素，分别有 3,103、2,996 个输出向实际前帧颜色变化超过 4 FP16 ULP，确认同表面仍可积累。 [B 短远面](../../../../build/d15-t03/b-recheck-2/ortho-short.log) · [B 长远面](../../../../build/d15-t03/b-recheck-2/ortho-long.log)

### CR-003 [P2] 最后一个受光透明物体进出视锥会清空整幅 TAA 历史

- 位置　`CanUseTaaHistory` 第 3318 行比较完整 `environment`，`PrepareEnvironment` 第 292 行将本轮是否实际需要 IBL 写入 `applied.settings.lighting`。 [历史比较](../../../../Engine/Renderer/Paths/Forward.cpp) · [环境生产](../../../../Engine/Renderer/Lighting/EnvironmentGpu.cpp)
- 依据　相容位姿导致透明批次进出可见集时，应在受影响像素通过深度和透明标记处理。 [设计决策 5](design.md) · [历史资格](specs/view-preparation/spec.md#requirement-invalidate-view-history-from-the-accepted-plan-compatibility)
- 问题　静态场景为 Unlit 墙、天空和一个受光 BLEND。仅平移相机让 BLEND 离开、再回到画面。环境源和创作设置未改，场景内容版本始终为 2。IBL 活动位随可见性 `1 → 0 → 1`，进、出两帧前驱均变成 0；相机停在原位的对照帧正常接续。仍可见的墙也被迫重新建史。 [票据与活动位](../../../../build/d15-t03/b/visibility.log)
- 整改与验证要求　区分环境生产语义变化与接收该光照的 Draw 进出可见集。复核双向运动的前驱、墙面可靠像素和透明位置的拒绝，再确认真正改变有效环境时能重建。
- [x] A 已整改并自检
- A 修正与证据　环境源及设置变化沿用 Scene 静态内容代，删除 TAA 配方对本轮活动 IBL 位的比较。受光透明 Draw 进出时前驱连续，墙面可靠位保持。环境强度由 8 改为 4 后重建并恢复积累，前次透明足迹继续拒绝历史。 [可见性与环境](../../../../build/d15-t03/a-correction-1/visibility.log) · [透明退出](../../../../build/d15-t03/a-correction-1/motion.log)
- [x] B 已复核通过
- B 复核与证据　通过。核对 Scene 环境事务：源或创作设置变更推进静态内容代，`TaaProfile` 已移除随可见性变化的活动 IBL 位。B 回放中内容代保持 2，透明物进、出两次都接续前驱，墙面可靠；修改环境强度后票据 1062 建史、1063 接续。 [B 可见性与环境回放](../../../../build/d15-t03/b-recheck-1/visibility.log)

### CR-004 [P2] 水平零抖动仍会把相邻列的透明标记计入重建足迹

- 位置　`FilterWeights` 第 20 行以浮点 `sin(πx)` 求整点权重；解析片元按 `tapWeight != 0.0` 判定贡献。 [滤波权重](../../../../Engine/Renderer/PostProcess/Taa.cpp) · [足迹判定](../../../../Shaders/PostProcess/Taa.frag)
- 依据　历史可靠性应由实际参加重建的抽头决定。 [透明拒绝规格](specs/display-post-processing/spec.md#requirement-reproject-only-reliable-history-and-accumulate-in-the-current-exposure)
- 问题　Halton 第 1 点的 X 偏移正好为 0，横向 ±1 处的 Lanczos 权重数学值为 0，浮点求值得到非零尾数。B 在该相位读到 62 个有几何覆盖、中心列三个垂直抽头均无透明的像素，因为邻列标记而丢失 `StableReliable`。这个位还会使后续稳定色双线性采样拒绝相应历史。 [标记读回](../../../../build/d15-t03/b/visibility.log)
- 整改与验证要求　使数学上的零权重在重建和足迹判定中保持一致。零水平相位应保留上述干净像素的可靠位；已标记中心和确有非零贡献的邻域仍应拒绝历史。
- [x] A 已整改并自检
- A 修正与证据　零偏移轴使用精确的 `[0, 1, 0]`。零水平偏移时 62 个干净的相邻列像素保持可靠，非零偏移的 62 个受影响像素及两相位的标记中心均按实际足迹拒绝。 [滤波权重](../../../../Engine/Renderer/PostProcess/Taa.cpp) · [可靠位读回](../../../../build/d15-t03/a-correction-1/visibility.log)
- [x] B 已复核通过
- B 复核与证据　通过。`FilterWeights(0)` 交付精确的 `[0,1,0]`。B 在零／非零水平相位分别核对 62 个邻列像素和 372 个透明中心，两次标记错误均为 0。 [B 标记读回](../../../../build/d15-t03/b-recheck-1/visibility.log)

### CR-005 [P2] 恒定高亮区域在有效历史累积后超过 FP16 误差门槛

- 位置　`CompressHdr` 第 39 行与 `main` 第 228 行的逆变换。接近 1 的压缩值在 FP32 舍入，逆变换中的 `1 - maxRGB` 放大误差。 [解析 Shader](../../../../Shaders/PostProcess/Taa.frag)
- 依据　可表示的恒定 HDR 应在所登记的 2 个 FP16 ULP 内保持。 [重建规格](specs/display-post-processing/spec.md#requirement-reconstruct-one-stable-hdr-image-at-the-scene-render-resolution) · [精度约定](design.md#risks--trade-offs)
- 问题　同一均匀发光面、固定相机和曝光，前驱已确认。采样 R 为精确可表示的 65,152，累积后的稳定 R 为 65,024，相差 128，即 4 个 FP16 ULP。A 的接近上限回放断言绝对误差小于 256，可以通过这个失真。 [恒定色读回](../../../../build/d15-t03/b/hdr-limit.log)
- 整改与验证要求　在工作域往返时保住可表示恒定色，核对本标样的三个通道均在 2 ULP 内。继续验证有纹理的亮部能实际混合历史、一次曝光换算和逆变换的有限性。
- [x] A 已整改并自检
- A 修正与证据　逆变换后按线性邻域范围约束。恒定标样三通道精确保留 65,152／32,576／16,288。纹理高亮保持有限，2,351 个样点对照仅当前重建相差超过 4 FP16 ULP。一档曝光的 157 个可区分样点通过。 [恒定色](../../../../build/d15-t03/a-correction-1/hdr-limit.log) · [纹理](../../../../build/d15-t03/a-correction-1/hdr-pattern.log) · [曝光](../../../../build/d15-t03/a-correction-1/quality.log)
- [x] B 已复核通过
- B 复核与证据　通过。逆变换结果约束在线性邻域范围内。B 读回恒定三通道 65,152／32,576／16,288；有纹理的高亮保持有限，2,351 个样点可辨别历史贡献。曝光调高一档的 157 个区分点复用已匹配的 A 证据。 [B 恒定色](../../../../build/d15-t03/b-recheck-1/hdr-limit.log) · [B 纹理](../../../../build/d15-t03/b-recheck-1/hdr-pattern.log) · [A 曝光对照](../../../../build/d15-t03/a-correction-1/quality.log)

### CR-006 [P2] 不同 TAA 程序写出相同的包内容身份

- 位置　`Compiler::Build` 第 330 行添加结构宏，第 533 行生成 `contentHash` 时使用原始清单摘要，未纳入派生后的程序身份和 defines。 [编译器](../../../../Engine/Shader/Compiler.cpp) · [包字段合同](../../../../Engine/Shader/Types.hpp)
- 依据　`ShaderPackage::contentHash` 表示完整构建输入。TAA 的有无历史、有无标记是不同结构配方。 [Shader 构建合同](../../../../Docs/Architecture.md#shader-build) · [包复用规格](../../../specs/shader-build/spec.md#requirement-reuse-cpu-shader-packages-only-for-verified-build-inputs)
- 问题　在 A 的 4 个正式 Release 包中，4 份 SPIR-V 载荷摘要两两不同，而 `contentHash` 同为 `087f040e…`。普通 `StaticForwardPhysical` 与其标记版也同为 `74033b98…`。按角色加载仍可选对包，但构建 stamp 和接受记录中的程序摘要不能区分实际生产程序。B 以同一正式编译器重建也得到同样的角色间碰撞。 [逐角色对照](../../../../build/d15-t03/b/shader-identity.json)
- 整改与验证要求　使用实际送入编译器的规范化角色和结构字段生成完整内容身份。验证相同输入的重复编译得到相同摘要，四个解析角色各得不同摘要，普通与带标记的同一材质包可区分；保留同一生成 ABI。
- [x] A 已整改并自检
- A 修正与证据　内容摘要加入规范产品角色和实际编译宏。六个正式包按角色取得唯一摘要，重复编译与正式产物一致，四个解析角色共用同一生成 ABI，普通和标记材质对共用原材质 ABI。 [身份对照](../../../../build/d15-t03/a-correction-1/compiler-preflight.log)
- [x] B 已复核通过
- B 复核与证据　通过。编译器将规范产品名及实际送入 GLSL 的有序宏表写入包内容摘要。B 重跑公开编译入口，四个全屏角色及普通／标记材质共六个摘要各异；每个角色两次编译与已登记 Release 包相符，各组 ABI 一致。 [B 编译器回放](../../../../build/d15-t03/b-recheck-1/compiler-preflight.log)

### CR-007 [P2] 带 TAA 字段的未知产品角色跳过编译器的失败返回

- 位置　`Compiler::Build` 第 335 行直接读取 `FindProductProgram(baseRole)->key`。 [派生入口](../../../../Engine/Shader/Compiler.cpp) · [公开 BuildRequest 和返回合同](../../../../Engine/Shader/Compiler.hpp)
- 依据　对非法角色及组合应返回可定位的失败，检查在进入编译前完成。 [产品目录规格](../../../specs/shader-build/spec.md#requirement-resolve-product-shader-variants-from-an-explicit-catalog)
- 问题　公开 C++ 构建请求可携带无匹配目录项的角色和非零 TAA 结构字段。该分支在 `CheckProductProgram` 的未知角色检查前解引用空目录项，无法返回约定的 `Failure`。正式 CLI 会先按名称查询目录，本项影响直接 C++ 调用者。由调用顺序确认。
- 整改与验证要求　在派生前确认角色有合法目录项，并从获准的角色配方选择派生方式。验证非法请求得到 `UnsupportedProfile`、没有编译阶段或部分包，同时合法的四种 TAA 配方仍通过。
- [x] A 已整改并自检
- A 修正与证据　派生前查产品目录，按批准角色选基础清单，用外部字段核对最后的配方。公开 C++ 入口的未知角色和非法结构值返回可定位的 `UnsupportedProfile`，进入 GLSL 的阶段数为 0，合法四种 TAA 角色继续编译。 [公开入口回放](../../../../build/d15-t03/a-correction-1/compiler-preflight.log)
- [x] B 已复核通过
- B 复核与证据　通过。编译器先核对目录中的角色，合法角色按目录派生，再校验调用方字段。B 核对未知角色、已知角色搭配非法字段，两者均返回含清单位置的 `UnsupportedProfile`，进入 GLSL 的阶段数为 0；合法配方及其重复编译共完成 24 个阶段。 [B 公开入口回放](../../../../build/d15-t03/b-recheck-1/compiler-preflight.log)

## B 的注释覆盖

审查对象包括交接清单中的 28 个第一方源码、Shader、声明和构建文件。表中列出按模块核对的职责，以及此次直接落在文件里的注释。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Editor 的 `Workspace.cpp`、`SceneDocumentRead.cpp`、`SceneDocumentWrite.cpp` | 核对 AA 选择器、已接受快照、v1 保存和读取 | 缺省 None；未知值或类型不符由读取事务拒绝 | 补明选择器和帧统计各自用哪个值取名；保留读写端字段合同 | 无 |
| `View.{hpp,cpp}`、`ViewPreparation.{hpp,cpp}` | 每 View 的相位、相机、冻结候选与接受记录 | 区分同场景旧出口、可读前驱及当前相位；失败保留旧回执 | 补明相位 0、裁剪上界、旧出口暂持及三项票据核对；将发布说明移回 `Publish` | CR-003 已复核 |
| `StaticDraw.cpp`、`StaticGpu.{hpp,cpp}`、`ForwardShaderKeys.hpp`、`ForwardShaderPreparation.cpp` | 批次程序、材质管线、全屏角色和活动绑定 | 核对整数第二附件、Prime 无历史、Resolve 读取 D32、完成配方的布局检查 | 补明标记派生、全屏 IO 和槽位含义、图重试使用的冻结输入 | CR-001 已复核 |
| `Forward.{hpp,cpp}`、`Runtime/Frame.{hpp,cpp}` | 共享透明、雾、TAA、显示及精确导出 | 按图 ID、深度面、用途和提交配对；无折射时 TAA 与反射可共用 D32 | 补明标记首次清零／后续加载、两个历史角色、共用 D32 的导出条件；修正声明入口的错位说明 | CR-001、003 已复核 |
| `PostProcess/Taa.{hpp,cpp}`、`Taa.frag`、`Color.glsl`、`TaaPrime.json`、`Interface/Taa.json` | 1:1 当前重建、两套历史采样坐标及不同位的所有者 | 明确重投影准备失败后的可用数据、纹理 ID 的寿命、raw 覆盖与稳定足迹的读取位置 | 核对留边、覆盖、曝光与输出 alpha，以及正交仿射 Z、透视 Z/W 和局部坡度换算到前帧 raw D32 的说明 | CR-002、004、005 均已复核 |
| `Engine/CMakeLists.txt`、`ProductVariants.{hpp,cpp}`、`TaaMarkerPrograms.inc`、`Compiler.cpp`、`Spirv.cpp` | 共享清单生成产品角色和包目标，编译器派生结构宏 | 核对构建目标、热重载直接消费者、活动反射及标记版体积色散 | 补明清单触发重新配置的原因，以及全屏／材质程序的基础清单；保留体积成员依赖说明 | CR-006、007 已复核 |

## 本轮验收与留存

- **B 最终签收**　2026-12-04，`v2.0` 基准 `0c9fde525ab006c4fbb2d32c08e93989d83bf5a6` 加 A 二轮交接中的实际工作区改动。代码正确性与注释可读性均通过，7 项正式发现全部关闭。产品输入由 [A 二轮清单](../../../../build/d15-t03/a-correction-2/handoff.json) 固定，清单 SHA-256 为 `b7dedc70737cca88c7f19d3dcb809b04d31aa53b8666dcf11578e9f14c297986`。签收时的问题单、任务单和输入摘要见 [B 签收清单](../../../../build/d15-t03/b-recheck-2/signed-inputs.json)。
- **B 二轮实跑**　核对 39 个源码及 change 输入、753 个登记构建文件和 9 项 A 自检。确认原显露断言保留，Runtime 观察入口对应当前源码；额外固定链接的 23 个 Release 静态库，并在独立目录重新编译和链接回放程序。NVIDIA RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01 上的正交、两种透视近平面、斜面、三路径及画质回放通过。两种透视近平面各 1,560 个显露像素零超差，斜面 3,867 个参考点通过，曝光对照有 157 个可区分样点。公开编译入口复验通过。 [B 回放回执](../../../../build/d15-t03/b-recheck-2/replays.json) · [链接输入](../../../../build/d15-t03/b-recheck-2/link-inputs.json)
- **接口、注释与范围**　Debug 和 Release 各 4 个 TAA 包与生成 ABI 一致，常量块 144 B，正交标志偏移 136 B。投影匹配前提、正交截距、两端光栅误差与透视分支的注释对应签收源码。双配置隐藏启动复用 A 的匹配记录；本轮图像读回覆盖上述 NVIDIA 设备，手工编辑器交互及目录监听至冷编译结束沿用先前记录的验证边界。A 的最终 verify、规格同步和归档见任务 6.1–6.3。 [ABI 对照](../../../../build/d15-t03/b-recheck-2/abi.json) · [任务单](tasks.md#final-verification)

- **B 首轮整改复核**　2026-12-04，六项通过。CR-002 仍开放，D15-T03 暂未签收，交 A 继续整改。上方首审及 A 首轮自检保留为历轮记录。本轮复核以校验通过的 [A 整改清单](../../../../build/d15-t03/a-correction-1/handoff.json) 为准（SHA-256 `d0ec0939eb1b722543011e20bab530274d57118e5813dede7e47c7186b1e0c94`）。
- **B 本轮验证范围**　核对 39 个源码及规格输入、751 个构建文件和 15 项 A 自检身份，复查整改涉及的 6 个源码／接口文件及其消费者。在 RTX 4080 Laptop GPU、OpenGL 4.6、驱动 621.01 上，使用已登记的 Release 回放程序独立复跑 8 个模式，均通过。另以同一组产品库、Shader 包和 Runtime 观察入口编译 B 的正交对照，短远面通过，长远面失败。回放日志和可执行文件摘要保存在 [B 复核目录](../../../../build/d15-t03/b-recheck-1)。曝光、三路径有限远面覆盖、双配置启动及其它已匹配项复用 A 证据。窗口手工交互及从目录监听开始的完整换代未在本轮执行。
- **B 本轮注释结论**　已核对活动代选取、环境内容代、零权重、HDR 还原、深度比较及包身份的说明。在 `AddTaaReprojection` 声明旁补明投影匹配前提和误差单位；CR-002 的最终容差及说明随下一次整改复核。 [重投影接口](../../../../Engine/Renderer/PostProcess/Taa.hpp)

- **首审代码正确性**　B 首审不通过。CR-001 至 CR-007 均待 A 整改及独立复核。A 的最终验证、规格同步和归档仍待 B 签收。
- **注释可读性**　已补齐本版的职责、坐标、图资源与票据说明。对 28 个代码及构建输入逐文件与注释前比对，非注释行及宏续行保持一致。用 A 交接的 Release 编译器把四个全屏角色单独构建到 B 的证据目录，各角色与其原包的 ABI、反射和 SPIR-V 载荷一致。注释属于源码指纹输入，整改交接需登记新摘要。 [注释校验](../../../../build/d15-t03/b/AnnotationAudit.py) · [四包对照](../../../../build/d15-t03/b/shader-identity.json)
- **B 实跑**　Windows x64，NVIDIA GeForce RTX 4080 Laptop GPU，OpenGL 4.6，驱动 621.01。原生回放复用 A 登记的 Release 库、产品包及 Runtime 观察入口，B 独立构建回放程序。最终程序 SHA-256 为 `864548a1bde99b19341fcab779b1075685963e81734e58053e1d636e6fb3c748`。从仓库根运行 `python build/d15-t03/b/Run.py depth-control depth-small visibility hdr-limit reload-in-use history`。常规深度对照与双 View 历史回放通过；另四个模式各有失败断言，分别对应 CR-001 至 CR-005。CR-006 以正式包和独立编译对照，CR-007 以公开接口和源码确认。 [回放入口](../../../../build/d15-t03/b/Run.py) · [原生标样](../../../../build/d15-t03/b/ReviewChecks.inc) · [双 View 对照](../../../../build/d15-t03/b/history.log)
- **复用与限制**　B 在编辑前执行 `python build/d15-t03/a/Handoff.py --check`，39 个源码与 change 输入、760 个登记构建文件及 11 项成功检查身份吻合。三路径透明／雾、斜面运动、两周期收敛、文档事务及 Debug／Release 隐藏启动沿用 A 的 Intel OpenGL 4.6 记录。B 的热重载回放从候选交付入口开始；目录监听至冷编译结束及手工窗口交互未在 B 轮验证。 [A 的证据和限制](tasks.md#a-local-evidence)
- **交付检查**　18 个第一方文件有 B 的注释改动。严格 OpenSpec 校验、`git diff --check` 以及 11 份 Markdown 中的 389 个本地链接检查均通过。
- **首审交接要求**　A 按稳定 CR 编号记录实际修正和结果。复用上述标样时，按修订版重建受影响的 Release 库和包，并重新生成相应 Runtime 观察代码及回放程序，记录其身份。B 依据新交接复核行为、回归和注释。
- **A 首轮整改交接**　CR-001 至 CR-007 已整改并自检。B 原问题单字节保留，复核以本轮清单中的实际输入和回放为准。 [B 首审记录副本](../../../../build/d15-t03/a-correction-1/review-b-original.md) · [A 验证记录](tasks.md#a-correction-1)
- **A 二轮整改交接**　CR-002 已复修并自检，待 B 复核。首轮 B 复核问题单按原字节保留，二轮清单绑定当前源码、构建及原生回放。 [B 复核记录副本](../../../../build/d15-t03/a-correction-2/review-b-original.md) · [A 二轮验证记录](tasks.md#a-correction-2)
