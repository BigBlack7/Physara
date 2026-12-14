# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-06，B 第十一轮复核完成并签收 D15-T04。CR-007 关闭，CR-001 至 CR-009 全部通过。下一步由 A 核对签收输入，完成最终 verify、规格同步及归档。 |
| 模式 / 关联范围 | D15-T04 · 物理景深 DoF，单个 change。 [提案](proposal.md) · [技术设计](design.md) |
| Agent-A / Agent-B 会话 | A 为本轮开发会话，B 为维护者调度的独立首审会话。 |
| B 签收版本 | 工作区基准 `03b2f63f54f65bb404d8fc674c0cce3d574f7493`。签收清单以 SHA-256 绑定暂存、未暂存和未跟踪的实际输入。38 项生产文件与 A 第十一轮交接一致。 [签收输入](../../../../build/d15-t04/b-recheck-11/signed-inputs.json) · [A 交接](../../../../build/d15-t04/a-correction-11/handoff.json) |
| A 建议的审查档位 | **X（GPT-6.2 Astra，xhigh）**。最终验收涉及显示 HDR、TAA 与反射的独立生产点以及近远层遮挡。本轮聚焦露出位置的深度排序、底色支持和远层满覆盖的返回条件。 [档位规则](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者已指定本会话为 B，实际模型、推理级别与对应档位未登记。 |
| 审查覆盖 / 排除项 | 本次 View 请求与场景 v1、Editor 状态、共用景深子图、图能力和 Runtime 出口，以及程序包和帧边界换代。后续 Bloom 与阶段联验按开发计划所属工作包推进。 |
| 检查入口、结果与限制 | B 独立重放原 0°／20° 深度排序对照及相邻回归共 25 组，另以正式合成包独立读回满覆盖、半覆盖和过渡权重三种输入。原生设备为 Intel OpenGL 4.6。 [第十一轮签收](#b-recheck-11) · [受控覆盖读回](../../../../build/d15-t04/b-recheck-11/coverage.log) |

## 问题与整改

### CR-001 [P1] 小前景的散景在足迹内部断成多个亮块

- **位置**　近层 gather 第 10、27–36 行使用固定的半分辨率偏移和最大单抽头覆盖。最终合成从四个相邻半分辨率 texel 重建。[Gather](../../../../Shaders/PostProcess/DepthOfFieldGather.frag) · [合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **依据**　近景应按来源 CoC 延伸，跨 tile 的散景应连续。设计给出固定抽样预算和圆形散景。[合成规格](specs/display-post-processing/spec.md#scenario-cover-a-focused-edge-with-near-bokeh-and-preserve-an-hdr-highlight)
- **问题**　在蓝色焦平面前放置占 2×2 个像素的纯红前景，源坐标为 x=30–31、y=30–31，实测半径为 −16 px。横过 x=32 的 tile 边界后，y=30 上 x=32 的红通道为 1，x=35–36 降到 0，x=38 又升至 0.75，x=41–44 再次为 0。固定偏移在 1 与 4、4 与 8 之间留下空档，最终重建仍能看到分离的红块。原 A 样例使用宽前景，累计越界像素数无法区分这种断带。[原生读回](../../../../build/d15-t04/b-review/impulse.log)
- **整改与验证要求**　在有界抽样预算内使小前景在遮挡允许的圆形内部形成连续覆盖。用相同 2×2 标样检查穿过 tile 边界的整条剖面，同时保留清晰遮挡和足迹外回退。
- [x] A 已整改并自检
- A 在 tile 上界内遍历半分辨率近层格，按来源 CoC 和遮挡计算覆盖。原 2×2 标样的圆心周围 14 px 内 616 个样点连续，红通道最小 0.978；越过 tile 的 x=32–44 样点均为 1。足迹外 932 个焦内像素与清晰输入一致，独立焦内遮挡和 HDR 高亮对照通过。 [原生剖面](../../../../build/d15-t04/a-correction-1/impulse.log) · [遮挡对照](../../../../build/d15-t04/a-correction-1/paths.log)
- [x] B 已复核通过
- B 复核与证据（第一轮）　通过。B 重放 2×2 近景，半径 14 px 的内部 616 点均有前景贡献，跨 tile 的剖面连续，圈外 932 个焦内点保持清晰。覆盖强度另见 CR-007。[连续性读回](../../../../build/d15-t04/b-recheck-1/impulse.log)

### CR-002 [P1] TAA 后的镜头 HDR 将无覆盖背景写成已覆盖

- **位置**　景深合成第 45 行将 `sharp.a` 写入结果。启用 TAA 时 `sourceHdr` 来自稳定色，TAA 在有效矩形内将其 alpha 固定为 1。CoC 已另从本笔合成对取得真实覆盖。[景深合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [TAA 输出](../../../../Shaders/PostProcess/Taa.frag) · [图输入](../../../../Engine/Renderer/Paths/Forward.cpp)
- **依据**　镜头合成的 HDR 应保留原合成覆盖和矩形外底色。稳定历史和显示前 HDR 各有自己的生产者。[显示规格](specs/display-post-processing/spec.md#requirement-composite-bounded-near-and-far-defocus-in-the-pre-exposed-hdr-domain) · [设计第 3 节](design.md)
- **问题**　80×64 有效矩形启用 TAA 时，1622 个无覆盖背景像素在原合成对上全部为空，在镜头 HDR 上的 alpha 全部为 1。None 对照中 1556 个无覆盖像素均保留了 0。读取显示前 HDR 的消费者因此无法从该附件区分背景和实际覆盖表面。[TAA 读回](../../../../build/d15-t04/b-review/alpha.log) · [None 对照](../../../../build/d15-t04/b-review/impulse.log)
- **整改与验证要求**　镜头合成应按颜色所在栅格取得配对的几何覆盖，RGB 继续取实际镜头输入。分别对照有限远面 raw 0、天空和留边，同时确认稳定 TAA 历史仍使用原来的颜色和有效性附件。
- [x] A 已整改并自检
- A 令镜头合成在 CoC 映射的同一点读取当前合成对的 alpha，RGB 沿既有镜头链合成。TAA 标样的 1622 个背景像素和 3498 个覆盖像素均与配对覆盖相符。稳定 HDR 的原 alpha、D32、有效性附件和匹配票据通过断言。三路径的有限远面 raw 0 及留边对照通过。 [TAA 覆盖回放](../../../../build/d15-t04/a-correction-1/alpha.log) · [远面和留边](../../../../build/d15-t04/a-correction-1/paths.log)
- [x] B 已复核通过
- B 复核与证据（第一轮）　通过。B 重放有效 TAA 输出，1622 个天空点及 3498 个几何点的镜头 alpha 与当前合成覆盖逐点相符，稳定历史的颜色、D32 和有效性仍配对。有限远面和留边另核对 A 的三路径回归。[TAA 原生读回](../../../../build/d15-t04/b-recheck-1/alpha.log) · [三路径回归](../../../../build/d15-t04/a-correction-1/paths.log)

### CR-003 [P2] 空间 AA 的自定义采样偏移使景深读取邻像素深度

- **位置**　`PrepareDepthOfFieldControls` 第 45 行总是复制相机 jitter，CoC 第 12 行据此平移取深度的位置。`ViewWork::Prepare` 的公开入口允许有效的显式 `CameraSampling`。[参数准备](../../../../Engine/Renderer/PostProcess/DepthOfField.cpp) · [CoC](../../../../Shaders/PostProcess/DepthOfFieldCoc.frag) · [采样入口](../../../../Engine/Renderer/Prepare/ViewPreparation.hpp)
- **依据**　None 和 FXAA 使用同一次采样栅格的当前颜色、深度与覆盖。TAA 的稳定颜色才需要映射到采样栅格。[深度配对规格](specs/display-post-processing/spec.md#requirement-evaluate-signed-thin-lens-coc-from-the-current-lens-and-representative-depth)
- **问题**　向离屏准备入口传入合法的 `jitterPixels=(1,0)` 及相同上界，使用 None。实测 112 个像素的 CoC 深度与同址原始深度或覆盖不符。红色近景 (32,30) 应为 −16 px，实测约为 0，取到了右侧的焦平面。默认零偏移没有暴露这个问题。[原生读回](../../../../build/d15-t04/b-review/shift.log)
- **整改与验证要求**　按实际镜头颜色的生产栅格选择偏移。用同一深度阶跃比较空间 AA 的非零偏移与零偏移，并保留有效 TAA 的稳定到采样映射。
- [x] A 已整改并自检
- A 以实际 TAA 生产计划选择稳定到采样的偏移。None／FXAA 在偏移 (0,0) 和 (1,0) 四组组合中均有 0 个同栅格错配。红色近景的阶跃随光栅右移 1 px 后，(32,30) 仍为 −16 px；真实 TAA 回放覆盖非零 jitter。 [空间 AA 对照](../../../../build/d15-t04/a-correction-1/shift.log) · [TAA 对照](../../../../build/d15-t04/a-correction-1/paths.log)
- [x] B 已复核通过
- B 复核与证据（第一轮）　通过。B 重放 None、FXAA 各自的零偏移和水平 1 px 偏移，四组深度与覆盖错位数均为 0，移动后的近景边缘仍为 −16 px。CoC 和镜头 alpha 共用同一个采样坐标函数。[阶跃读回](../../../../build/d15-t04/b-recheck-1/shift.log)

### CR-004 [P2] 离屏渲染与显示横纵缩放不同时，圆形散景被横向拉长

- **位置**　`PrepareDepthOfFieldControls` 第 25–49 行只用两张栅格的高度换算并限幅。gather 第 24 行在渲染栅格上直接按圆形距离采样，显示缩放分别映射水平与垂直坐标。[参数准备](../../../../Engine/Renderer/PostProcess/DepthOfField.cpp) · [Gather](../../../../Shaders/PostProcess/DepthOfFieldGather.frag) · [显示布局](../../../../Engine/Renderer/PostProcess/Display.cpp)
- **依据**　镜头采用圆形散景，显示半径上限 16 px。实际渲染与显示矩形由同一 View 分别提供。[设计第 2、3 节](design.md) · [像素尺度规格](specs/display-post-processing/spec.md#requirement-evaluate-signed-thin-lens-coc-from-the-current-lens-and-representative-depth)
- **问题**　无固定 aspect 的透视相机接受渲染 80×64、显示 160×64，两侧均使用整张画布。镜头 HDR 中红色足迹超过 0.02 的范围是 x=17–52、y=13–48，即 36×36 渲染像素。按实际显示映射约为 72×36 显示像素，水平方向的半径也超过 16 px 上限及正常的重建边缘。两个矩形高度相等，当前控制块完全看不到水平缩放。[原生镜头读回与接受布局](../../../../build/d15-t04/b-review/stretch.log)
- **整改与验证要求**　按两张有效矩形各轴的像素尺度约束抽样、tile 搜索范围及重建。固定一个显示矩形，对照等比和仅水平降采样的离屏输出，在显示坐标检查水平与垂直足迹及限幅。
- [x] A 已整改并自检
- A 从显示圆换算两轴渲染半径，用同一尺度进行 tile 膨胀和近远抽样，按各轴的实际半分辨率格中心重建。固定显示 160×64，等比渲染时越过源边缘的显示距离为 17／17／17／17 px（左／上／右／下），水平降采样时为 20／17／18／17 px，均落在 16 px CoC 和一个半分辨率格的重建余量内。双轴渲染硬上限另有 CPU 对照。 [显示像素对照](../../../../build/d15-t04/a-correction-1/stretch.log) · [光学参数](../../../../build/d15-t04/a-correction-1/optics.log)
- [x] B 已复核通过
- B 复核与证据（第一轮）　通过原横纵缩放问题。固定 160×64 显示，B 重放等比与仅横向降采样两组输入，左／上／右／下扩张分别为 17/17/17/17 和 20/17/18/17 显示像素，符合 16 px 上限加半分辨率重建边缘的判据。远层足迹内部的采样空档另见 CR-008。[显示尺度对照](../../../../build/d15-t04/b-recheck-1/stretch.log)

### CR-005 [P2] 有限远面恰在焦平面时，舍入误差产生近 10 像素的失焦

- **位置**　`PrepareDepthOfFieldControls` 第 31–33 行使用已舍入的逆投影系数求焦点 raw 根，再用半径斜率放大该差值。[薄透镜准备](../../../../Engine/Renderer/PostProcess/DepthOfField.cpp)
- **依据**　焦平面半径应在计算与存储容差内为零，有限远面上的覆盖几何使用其真实视深。A 的任务 2.2 约定未限幅半径误差至多 0.05 渲染像素。[CoC 规格](specs/display-post-processing/spec.md#scenario-move-the-focus-plane-across-known-depths-and-change-the-aperture) · [验收清单](tasks.md)
- **问题**　使用 near=0.0234375 m、far=S=0.046875 m、N=2，令有效焦距为略小于 S 的相邻双精度数。平面中心实测覆盖为 1、D32 为 0，轴向视深正好等于 S。期望半径为 0，实测 +9.698184 px。逆投影中已舍入的远面倒数使焦点根偏离 0，在小的 `S−f` 下被放大，之后拆为高低两项无法恢复该精度。[原生近摄标样](../../../../build/d15-t04/b-review/macro.log)
- **整改与验证要求**　对焦点与投影端点接近的情况保持可判别的根，或在无法满足既定误差时给出有依据的系数范围旁路。对照已覆盖的焦平面及邻近 D32，保留正确符号和独立的天空极限。
- [x] A 已整改并自检
- A 以近面或远面的长度差求 raw 焦点的高低项，并按焦点准备误差进行准入。原微距远面在 raw 0、覆盖 1 处实测 0 px；邻近平面 raw 约 1.589×10⁻⁷ 处为 −16 px，天空为 +16 px。CPU 对照覆盖焦点位于近平面和可表示的相邻 D32。 [微距原生回放](../../../../build/d15-t04/a-correction-1/macro.log) · [近平面参数](../../../../build/d15-t04/a-correction-1/optics.log)
- [x] B 已复核通过
- B 复核与证据（第一轮）　通过。B 重放近摄远面，覆盖为 1 且 raw 为 0 的焦平面半径从 +9.698 px 修正为 0；相邻几何为 −16 px，天空为 +16 px。源码按较近的 raw 端点保存焦点高低两项，并检查编码误差。[近摄读回](../../../../build/d15-t04/b-recheck-1/macro.log)

### CR-006 [P2] SSR 只重建历史的帧按完整追踪计费，错误旁路景深

- **位置**　`FinishView` 第 1838 行用 `reflectionControls` 存在性为景深计入 SSR 追踪费用。实际 `DeclareView` 第 3519 行另以 `CanTraceReflection` 核对本帧路径、效果组合及旧程序生产身份。[准入与构图](../../../../Engine/Renderer/Paths/Forward.cpp)
- **依据**　景深按实际活跃计划核算附件，每路状态应随可执行的显示输出确认。SSR 捕获与使用旧历史追踪是两个不同的计划。[View 准入规格](specs/view-preparation/spec.md#requirement-admit-and-confirm-physical-depth-of-field-independently-per-view) · [设计第 5 节](design.md)
- **问题**　1440×1200 的离屏 View 从 Forward 切换 Forward+。首个新路径票据 784 仅建立 SSR 历史，实际追踪 Pass 数为 0，却报告景深 `AttachmentCapacity`。同一路径、尺寸、相机和材质关闭再开启 SSR 后，票据 787 同样只建立历史，正常执行全部 6 个景深 Pass。两次的区别是切路时仍持有可生成变换、但与新路径不相容的旧反射对。票据 785、788 的真实追踪均触发容量旁路。[原生逐票据对照](../../../../build/d15-t04/b-review/budget.log)
- **整改与验证要求**　用本帧实际可追踪的条件核算景深联合开销。复核上述切路帧和下一笔真正追踪的帧，分别检查图中的追踪数、景深生产和接受状态，同时保留 SSR 自身建立历史的容量规则。
- [x] A 已整改并自检
- A 在联合准入复用构图的 SSR 追踪资格。1440×1200 切到 Forward+ 后，票据 798 有捕获、0 个追踪 Pass 和 6 个景深 Pass；票据 799 使用前者追踪，因联合容量旁路景深。同路径关闭再打开 SSR 的票据 801／802 得到同样的捕获／追踪结果。 [逐票据证据](../../../../build/d15-t04/a-correction-1/budget.log)
- [x] B 已复核通过
- **B 第一轮复核，仍开放。** 原切路条件已修正。1440×1200 下 B 的票据 822 只捕获 SSR，6 个景深 Pass 均存活；823 实际追踪时景深按联合额度旁路。[原反例重放](../../../../build/d15-t04/b-recheck-1/budget.log)
- **尚需整改的分支**　`FinishView` 在首次联合超限时清空镜头常量。Runtime 在录制前可因瞬态槽不足撤去 SSR，然后用同一帧槽重新构图，`DeclareView` 仍沿用首次旁路结果。在 4096×416 单离屏 View 上，B 用观察入口将图编译的瞬态对象上限设为 18，原追踪计划需 19 槽。真正走重试的票据 811 撤去 SSR 后成功占 6 槽，仍报告景深 `AttachmentCapacity` 且无景深 Pass。随后仅关闭 SSR 请求，同一上限的票据 812 用 17 槽交付了全部 6 个景深 Pass。设备、尺寸和单 View 附件额度相同。[原生重试与阳性对照](../../../../build/d15-t04/b-recheck-1/retry.log) · [收尾与图声明](../../../../Engine/Renderer/Paths/Forward.cpp) · [Runtime 重试](../../../../Runtime/Frame.cpp)
- **A 下轮验证**　按每次图尝试实际保留的效果重新核算景深资格，使可容纳镜头的重试提交正确状态。复跑 18 槽对照，保留原切路、真实 SSR 追踪联合超限以及实际连镜头也容纳不下时的退路。
- **A 第二轮修正与自检**　镜头参数随当前帧槽保持就绪，预算随各次构图实际保留的效果计算。18 槽时，同一次取得 768 先拒绝 19 槽的追踪图，撤去 SSR 后用 17 槽接受全部 6 个景深 Pass。将上限降为 16 后保留票据 769，恢复 18 槽后票据 771 接受景深。1440×1200 的切路捕获和实际追踪按各自开销接受。 [同次重试](../../../../build/d15-t04/a-correction-2/retry.log) · [切路对照](../../../../build/d15-t04/a-correction-2/budget.log)
- **B 第二轮复核通过。** 同次取得 777 的 19 槽追踪图被拒后，撤去 SSR，17 槽成功交付全部 6 个镜头 Pass。16 槽拒绝保留票据 778，额度恢复后票据 780 再次交付景深。原切路反例同样通过。源码中的图空间预留、表面预览和图声明都按本次保留效果核算。[独立重试回放](../../../../build/d15-t04/b-recheck-2/retry.log) · [切路回放](../../../../build/d15-t04/b-recheck-2/budget.log)

### CR-007 [P1] 小前景的模糊覆盖随半分辨率分格跳变

- **位置**　`DepthOfFieldGather.frag` 第 49、88 行。近层累计预乘 RGB，最终覆盖却取最大单抽头 alpha。分层时，每个半分辨率格以自身 2×2 足迹计算 alpha。[近层 gather](../../../../Shaders/PostProcess/DepthOfFieldGather.frag) · [分层](../../../../Shaders/PostProcess/DepthOfFieldLayers.frag)
- **依据**　近层向后景叠加按足迹过滤的预乘颜色及覆盖。对均匀焦内背景上的孤立单深度色块，同一圆形核分摊该色块的贡献；移动一个像素应平移其散景。这个标样没有轮廓外裁切、其他近层或曝光变化。[近远合成规格](specs/display-post-processing/spec.md#requirement-composite-bounded-near-and-far-defocus-in-the-pre-exposed-hdr-domain) · [滤波设计](design.md)
- **问题**　相同 2×2 红前景、相同源红通道总和 4、CoC 均为 −16 px。四点装在一个半分辨率格时，景深 HDR 整图红通道总和为 802.649。前景向右、向下各平移 1 px，分到四个格，输出总和降至 236.651。圆内大部分位置的红值由 1 跳到 0.25。一个微小前景会几乎完全遮住一大片焦内背景，移动时亮度明显跳变。A 的连续性断言要求相邻背景红值大于 0.9，会把这个错误强度固化。[对齐读回](../../../../build/d15-t04/b-recheck-1/near-even.log) · [平移读回](../../../../build/d15-t04/b-recheck-1/near-odd.log)
- **整改与验证要求**　将近色与遮挡覆盖按来源足迹面积和有效权重一致地分摊，保留整片近表面的覆盖及小标样的连续性。对两种分格比较对齐后的剖面、整图红通道总和及背景残留，使用有依据的离散误差。将 CR-001 回归中的固定饱和强度判据改为能检出断带且容许正确覆盖的判据。
- [x] A 已整改并自检
- A 按来源有效面积及孔径面积一起分摊近层预乘 HDR 与覆盖，对重叠总覆盖归一。在前景原所在位置，用孔径内可见的后方颜色近似露出的底色。原 2×2 的两个分格中，输出红色总和为 3.98952／3.98905，输入均为 4，平移对齐的 36 点最大绝对差为 0.000351。原断带回归按连续非零贡献检查，整片近表面 256 个样点的颜色与输入一致，半分辨率近层最低覆盖为 0.9971。 [分格对比](../../../../build/d15-t04/a-correction-2/near-profile-delta.log) · [连续性剖面](../../../../build/d15-t04/a-correction-2/impulse.log) · [整片前景](../../../../build/d15-t04/a-correction-2/near-wide.log)
- [x] B 已复核通过
- **B 第二轮复核，仍开放。** 原 −16 px 标样已修正。两种分格的红通道积分为 3.98952 和 3.98905，36 点对齐剖面的最大差为 0.000351；整片近表面的内部最低覆盖为 0.99707。[最大半径平移](../../../../build/d15-t04/b-recheck-2/near-profile-delta.log) · [均匀近表面](../../../../build/d15-t04/b-recheck-2/near-wide.log)
- **尚需整改的分支**　相同 2×2 标样和均匀蓝色焦平面，光圈改为 f/4 并补偿曝光，两组源红通道总和仍为 4，实测半径均为 −0.90755 px。平移前后镜头 HDR 的红通道总和分别为 4.66809 和 5.21707，高出输入 16.7% 和 30.4%；两组之差占输入的 13.7%。在小半径过渡区，`nearBlend` 只衰减用后景替换清晰前景的比例，末尾又叠加整份预乘近层。源位置残留的清晰色和近层贡献随分格权重变化。[分格内读回](../../../../build/d15-t04/b-recheck-2/finite-even.log) · [平移读回](../../../../build/d15-t04/b-recheck-2/finite-odd.log) · [合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **A 下轮验证**　用一致的权重完成由清晰色向模糊色的过渡。在两档光圈下比较相同标样的源积分、输出积分和对齐剖面，保留大面积近表面的覆盖。
- **A 第三轮修正与自检**　小近核在全分辨率逐来源分摊清晰、离焦与覆盖，再逐渐过渡到半分辨率近层。f/4 下原 2×2 标样半径为 −0.90755 px，两种分格的输出红色积分均为 3.99805，对齐剖面最大差为 0，红蓝互补误差低于 0.00049。f/2.1 的两级过渡用例积分为 3.99814。−16 px 两种分格及均匀近表面回归通过。 [f/4 对照](../../../../build/d15-t04/a-correction-3/finite-profile-delta.log) · [两级过渡](../../../../build/d15-t04/a-correction-3/split-near.log) · [最大半径](../../../../build/d15-t04/a-correction-3/near-profile-delta.log) · [均匀近表面](../../../../build/d15-t04/a-correction-3/near-wide.log)
- **B 第三轮复核通过。** f/4 的 2×2 前景在两种分格下，源红色总和均为 4，输出均为 3.99804688，对齐剖面逐点相同。f/2.1 交叉过渡半径为 −1.72867 px，两种分格输出积分为 3.99814 和 3.99731。最大半径与均匀近表面对照亦通过。全分辨率和半分辨率分别取得同一近源模糊份额的一部分，原像素的清晰色和散开的预乘色现已按覆盖结算。[f/4 平移](../../../../build/d15-t04/b-recheck-3/finite-profile-delta.log) · [过渡对齐](../../../../build/d15-t04/b-recheck-3/split-near.log) · [过渡平移](../../../../build/d15-t04/b-recheck-3/split-odd.log) · [大半径](../../../../build/d15-t04/b-recheck-3/near-profile-delta.log) · [均匀近表面](../../../../build/d15-t04/b-recheck-3/near-wide.log)
- **B 第五轮重新开放。** 在相同相机、曝光和 160×64 显示矩形中，将 f/4 孤立红色前景置于铺满画布的均匀焦内蓝底。160×64 渲染时，4 个源像素的红色总和从 4 变为 3.99805。源区外增加的红色与源区露出的蓝色均为 0.66797。仅将渲染宽度降到 80 后，前景占 2 个源像素，红色总和从 2 增至 **2.24194（+12.10%）**。其中 0.24194 扩散到源区外，源区红色仍为 2，露出的蓝色为 0。两组都以各自实际输入积分为基准。 [同场景原生读回](../../../../build/d15-t04/b-recheck-5/axis-base.log) · [来源与接受票据检查](../../../../build/d15-t04/b-recheck-5/AnisotropicBase.inc)
- **位置与原因**　`DofBackdropBase` 对半径取整并剔除重复方向。此时两轴渲染半径为 0.45378 和 0.90755 px，最多留下上下两个方向，无从满足三方向门槛。`DofNearBackdrop` 因此返回当前近表面的清晰红色，`main` 将其用于已经腾出的覆盖，同时近核已将同一来源的一部分散到邻点。 [镜头合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [前景清晰与模糊份额合同](specs/display-post-processing/spec.md#scenario-distribute-an-isolated-near-silhouette-across-half-resolution-cells)
- **A 整改与复验**　让压到单轴的近核也能从可见的均匀后景恢复露出颜色，并按同一来源份额结算清晰色与散开色。复跑两种布局，对各自源积分沿用 f/4 用例的 0.5% 容差，比较源区恢复的蓝色与源区外新增的红色，同时保留 CR-009 足迹内外的亮点对照。 [复现入口](../../../../build/d15-t04/b-recheck-5/AnisotropicBase.py)
- **A 第六轮修正与自检**　底色查找每轴至少覆盖一格，供取后景深度和确认共有颜色。实际 CoC 继续决定近层颜色及覆盖的滤波权重。固定 160×64 显示，160×64 渲染的源／输出红色积分为 4／3.99805。横向减半、纵向减半均为 2／1.99976，源区露出的蓝色和散出源区的红色均为 0.24194。增设焦内亮点命中新查找位置的对照，足迹外新增绿色点为 0。CR-009 的足迹内外对照通过。 [三种布局](../../../../build/d15-t04/a-correction-6/axis-base.log) · [短轴焦内亮点](../../../../build/d15-t04/a-correction-6/axis-highlight.log) · [可达亮点](../../../../build/d15-t04/a-correction-6/backdrop.log)
- **B 第六轮复核，CR-007 仍开放。** 原 f/4 标样通过。背景与成像面平行时，160×64 渲染的源／输出红色积分为 4／3.99805。显示保持 160×64，横向或纵向渲染尺寸减半均为 2／1.99976。两组减半布局的源区恢复蓝色和源区外新增红色均为 0.24194。焦内超白亮点命中短轴查找位置时，足迹外新增绿点为 0。 [三种布局](../../../../build/d15-t04/b-recheck-6/axis-base.log) · [短轴亮点](../../../../build/d15-t04/b-recheck-6/axis-highlight.log)
- **剩余反例**　保持相机、曝光、前景和均匀蓝色材质不变，仅将同一块背景平面绕竖轴旋转 5°。前景每个源像素周围的 7×7 邻域中，可见背景均为纯蓝，读回的纵向 CoC 绝对值最大为 0.00691 px，三种布局的最长轴均低于 0.25 px 的清晰阈值。160×64 下源红色为 4，输出 **4.66797（+16.70%）**。横向或纵向减半时，源红色为 2，输出均为 **2.24194（+12.10%）**。三种布局的源区均保留整份红色，露出的蓝色为 0，超出的红色均在源区外。 [平行背景对照](../../../../build/d15-t04/b-recheck-6/slope-flat.log) · [倾斜背景读回](../../../../build/d15-t04/b-recheck-6/slope-5deg.log) · [亚像素近轴下的底色与积分规格](specs/display-post-processing/spec.md#scenario-reveal-a-focused-backdrop-with-a-subpixel-near-axis)
- **位置与原因**　`DofNearBackdrop` 取查找外圈一个可见后景深度，`DofSameRearDepth` 用这一个 raw 深度筛选所有方向和切向样点。倾斜平面沿横向连续改变深度，确认同色底色所需的三个方向被筛掉。`DofBackdropBase` 回退到清晰近景色，`main` 又把这份红色用于露出覆盖。扩大短轴查找范围已经恢复几何上的采样方向，这里的失败发生在随后对同一表面深度的判断。 [合成及投票](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [Reverse-Z 深度容差](../../../../Shaders/PostProcess/DepthOfFieldCommon.glsl)
- **A 整改与复验**　使可见、均匀且仍在焦内的连续斜面能提供露出底色，同时保留真实深度断层和孤立亮点的遮挡。用相同观察程序重放 0°／5° 背景，按每种布局实际的输入红色积分检查 0.5% 容差，并比较源区恢复的蓝色与源区外增加的红色。保留短轴焦内亮点与 CR-009 足迹内外对照。 [复现脚本](../../../../build/d15-t04/b-recheck-6/Slope.py)
- **A 第七轮修正与自检**　等深度采样不足时，用两个轴上连续可见的焦内深度预测局部平面。底色抽头与同址预测深度比较，并核对近层遮挡。0° 和 5° 下，160×64 的源／输出红色积分均为 4／3.99805，80×64 和 160×32 均为 2／1.99976。恢复蓝色与散出红色分别在各布局相等。不同深度的焦内亮带保留原位亮度，足迹外新增绿点为 0。 [平行背景](../../../../build/d15-t04/a-correction-7/slope-flat.log) · [5° 斜面](../../../../build/d15-t04/a-correction-7/slope-5deg.log) · [亮带深度断层](../../../../build/d15-t04/a-correction-7/slope-step.log)
- **B 第七轮复核，原斜面反例通过。** B 使用上轮留存的观察程序和本轮正式 Shader 包重放。平行与 5° 背景在 160×64 渲染时，源／输出红色积分均为 4／3.99805，露出的蓝色与散出源区的红色均为 0.66797。横向或纵向减半时分别为 2／1.99976，蓝色恢复和红色散出均为 0.24194。双轴斜面以及 A 的一列宽深度断层也通过。 [平行背景](../../../../build/d15-t04/b-recheck-7/original-flat.log) · [原 5° 反例](../../../../build/d15-t04/b-recheck-7/original-5deg.log) · [双轴斜面](../../../../build/d15-t04/b-recheck-7/slope-cross.log) · [原断层](../../../../build/d15-t04/b-recheck-7/slope-step.log)
- **CR-007 仍开放，断层两侧的颜色归属错误。** 沿用原断层的 f/4、5° 蓝色背景、80×64 渲染和 160×64 显示。绿色焦内亮带强度为 64，高度为 8。固定其左边缘在第 36 列，仅将右边缘从第 36 列移到第 38 列。隐藏红色前景时，两种宽度在 (35,30) 和 (35,31) 的镜头输出均为绿 0、蓝 1。显示前景时，一列亮带对照仍为绿 0、蓝 0.12097，三列亮带却让这两点均输出**绿 7.74219、蓝 0**。24 个亮带像素仍保持绿色 64，足迹外多出两个绿色像素。近源水平半径为 0.45378 渲染像素，亮带纵向 CoC 为 −0.02122 px，位于清晰阈值内。两组源／输出红色积分同为 2／1.99976，此处单看红色积分会漏掉底色错误。 [一列开关对照](../../../../build/d15-t04/b-recheck-7/one-column.log) · [三列开关对照](../../../../build/d15-t04/b-recheck-7/three-columns.log) · [斜面与分离表面的规格](specs/display-post-processing/spec.md#scenario-reveal-a-sloped-focused-surface-behind-an-isolated-near-silhouette)
- **位置与原因**　`DofNearBackdrop` 先以外圈较近的亮带深度调用 `DofBackdropBase`。三列亮带在露出像素右侧的水平、右上和右下方向上均可取得相符的绿色色块。蓝色斜面因深度不同已被剔除，右侧色块足以构成有效票的多数。等深度分支随即返回绿色，后续斜面重建没有执行机会。三个方向集中在断层同侧，不能据此认定亮带覆盖左侧的露出位置。 [合成 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **A 整改与复验**　底色选择应保留邻近焦内表面的实际边界，区分从单侧延伸的亮带与露出位置所属的蓝色斜面。保留一列和三列的显隐对照，验证亮带原位仍为 64、亮带外新增绿点为 0、源区恢复蓝色与散出红色相符，并复跑 0°／5°、双轴斜面及可达远层亮点。 [独立观察程序](../../../../build/d15-t04/b-recheck-7/StepEdge.inc) · [复现入口](../../../../build/d15-t04/b-recheck-7/StepEdge.py)
- **A 第八轮修正与自检**　底色投票通过后，以实际匹配抽头确认其凸包包含露出像素。必要时用同层同色近邻补足覆盖证据，最近参照缺少覆盖时继续检查其他可见表面。一列和三列亮带的原位绿值保持 64。三列反例的两处露出像素均由绿 7.74219、蓝 0 恢复为绿 0、蓝 0.12097，恢复蓝色和散出红色的积分均为 0.24194。斜向断层、失焦底色和亮带实际覆盖露出像素的对照通过。 [一列对照](../../../../build/d15-t04/a-correction-8/step-one-column.log) · [三列对照](../../../../build/d15-t04/a-correction-8/step-three-columns.log) · [斜向断层](../../../../build/d15-t04/a-correction-8/step-oblique.log) · [实际覆盖](../../../../build/d15-t04/a-correction-8/step-enclosed.log) · [失焦底色](../../../../build/d15-t04/a-correction-8/step-far-base.log)
- **B 第八轮复核，原断层反例通过。** 用第七轮 B 的观察程序重放，一列和三列焦内亮带在原前景两点的绿值均为 0、蓝值均为 0.12097，恢复蓝色和散出红色均为 0.24194。斜向边缘同样通过。亮带实际覆盖目标时，两点的绿色均为 7.74219；亮带保持焦内、蓝色背景失焦时仍恢复正确底色。 [一列](../../../../build/d15-t04/b-recheck-8/original-one.log) · [原三列反例](../../../../build/d15-t04/b-recheck-8/original-three.log) · [斜向边缘](../../../../build/d15-t04/b-recheck-8/step-oblique.log) · [实际覆盖](../../../../build/d15-t04/b-recheck-8/step-enclosed.log) · [失焦背景](../../../../build/d15-t04/b-recheck-8/step-far-base.log)
- **CR-007 仍开放，远层过渡重复计入清晰近色。** 沿用三列亮带、10 m 蓝色背景和两个红色近景像素。保持 f/4、80×64 渲染、160×64 显示及屏幕几何相同，将亮带视深从 7.25 m 改至 7.50 m，实测亮带 CoC 分别为 +0.24410 和 +0.25411 px。前者源／输出红色积分为 2／1.99976，源区恢复蓝色 0.24194。后者输出红色积分升至 **2.24097（+12.05%）**，源区外仍有 0.24194 红色，源区两点的蓝色均为 0。隐藏近景后，这两点在后一组的镜头 HDR 读回为红 0、蓝 0.99707。参考画面已包含亮带本身的滤波，红色只来自近景。 [阈值以下显隐对照](../../../../build/d15-t04/b-recheck-8/edge-below.log) · [阈值以上显隐对照](../../../../build/d15-t04/b-recheck-8/edge-above.log) · [部分近覆盖下的远层合同](specs/display-post-processing/spec.md#scenario-reveal-filtered-far-radiance-through-partial-near-coverage)
- **位置与原因**　`DofBackdropAtDepth` 在亮带深度处得到非零的局部远层覆盖 `far.a`。亮带位于目标一侧，底色覆盖确认失败，函数却以 `fallback` 填充未滤波份额，并把返回的候选有效标志设为 1。`DofNearBackdrop` 随即返回，未继续寻找有空间支持的蓝色底面。此时 `fallback` 是本像素的清晰近景红色，刚越过阈值的 `farBlend` 又接近零，几乎全部露出份额都被填回了近色。 [合成 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **A 整改与复验**　分别结算远层滤波贡献与过渡中尚需底色的份额。局部远层有贡献、当前表面又缺少底色覆盖时，应继续寻找能解释剩余份额的后景。复跑同一场景的两档视深，以每档隐藏近景的镜头 HDR 为底色参照，检查源红色积分的 0.5% 容差，以及源区恢复蓝色与散出红色的对应关系。保留真实覆盖亮带和 +16 px 可达远层亮点的阳性对照。 [复现入口](../../../../build/d15-t04/b-recheck-8/EdgeBlend.py) · [独立读回判据](../../../../build/d15-t04/b-recheck-8/EdgeReadback.inc)
- **A 第九轮修正与自检**　部分局部远层覆盖只提供滤波贡献。找到支持露出位置的底色后，按该处 CoC 混入远层预乘色，底色承担余量。+0.24410、+0.25411、+0.30906 px 三组的源／输出红色积分均为 2／1.99976。B 的阈值以上反例中，源区恢复蓝色由 0 恢复到 0.24133，匹配隐藏近景对照及散出的红色份额。两个露出点仍各收到绿色滤波色 0.02098。实际覆盖的亮带保持对应亮度，+16 px 可达高亮最大局部差为 0.10876，在 0.15 容差内。 [阈值以下](../../../../build/d15-t04/a-correction-9/edge-below.log) · [阈值以上](../../../../build/d15-t04/a-correction-9/edge-above.log) · [过渡对照](../../../../build/d15-t04/a-correction-9/edge-transition.log) · [可达高亮](../../../../build/d15-t04/a-correction-9/backdrop.log)
- **B 第九轮复核，原阈值反例通过。** B 使用第八轮留存的观察程序，重放亮带 CoC 为 +0.24410／+0.25411 px 的显隐对照。两者源／输出红色积分均为 2／1.99976，源区外红色均为 0.24194。阈值以上两处露出位置各恢复蓝色 0.12067、绿色 0.02098，与隐藏近景后的蓝色 0.99707、绿色 0.17334 及露出比例相符。+0.30906 px 过渡对照、实际覆盖亮带与 +16 px 可达高亮也通过。 [原阈值以下](../../../../build/d15-t04/b-recheck-9/original-below.log) · [原阈值以上](../../../../build/d15-t04/b-recheck-9/original-above.log) · [过渡区](../../../../build/d15-t04/b-recheck-9/edge-transition.log) · [实际覆盖](../../../../build/d15-t04/b-recheck-9/step-enclosed.log) · [可达高亮](../../../../build/d15-t04/b-recheck-9/backdrop.log)
- **CR-007 仍开放，失焦斜面进入原位色回退。** 沿用阈值以上场景，固定相机、f/4、近景、三列绿色亮带、曝光与渲染布局，仅将 10 m 处均匀蓝色平面绕竖轴旋转 5°。近景位置仍为 (35,30) 和 (35,31)，亮带 CoC 仍为 +0.25411 px，蓝色接收面的 CoC 从 +0.32672 变为 +0.32506 px。两种角度隐藏近景后，这两点的镜头蓝值均为 0.99707。显示近景时，0° 每点恢复蓝色 0.12067；5° 两点蓝色均为 0，红色各为 0.99951，源区外另有 0.24194 红色。整图红色积分因此从 1.99976 变为 **2.24097（比输入 2 高 12.05%）**。 [0° 显隐对照](../../../../build/d15-t04/b-recheck-9/blue-flat.log) · [5° 显隐对照](../../../../build/d15-t04/b-recheck-9/blue-tilted.log) · [远层过渡与底色规格](specs/display-post-processing/spec.md#scenario-preserve-the-exposed-backdrop-through-the-far-blur-transition)
- **位置与原因**　`DofBackdropDepthAtPixel` 只为焦内候选估计深度斜率。这个蓝色表面已进入远层过渡，其每像素 raw 深度差绝对值实测为 0.00008730，高于等深度容差 0.00000398。周围有连续且同色的可见表面，但按常量深度筛选后无法确认其底色。`DofNearBackdrop` 走到末尾的 `mix(fallback, ..., blend)`，用原位置的清晰红色填充了大部分露出份额，而同一近源已经向邻点散出红色。 [合成 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [表面连续性与显隐检查](../../../../build/d15-t04/b-recheck-9/EdgeBlend.inc)
- **A 整改与复验**　使处在过渡区的连续失焦平面也能凭可见深度与颜色确定露出位置的底色，再按该处的接收 CoC 结算预乘远层与底色。保留与其他深度断层的区分。复跑 0°／5°，分别按各自的无近景 HDR 和露出比例检查蓝色、绿色，并以实际输入检查 0.5% 的红色积分容差。保留原阈值显隐和可达高亮对照。 [复现脚本](../../../../build/d15-t04/b-recheck-9/TiltedBlend.py)
- **A 第十轮修正与自检**　后景平面按连续的 Reverse-Z 深度建立，露出位置用 CoC Pass 的共用公式从投影深度求半径。0°／5° 两组的源红色均为 2，输出均为 1.99976。5° 组的两处露出点各恢复蓝色 0.12067、绿色 0.02010，与对应的隐藏近景参考及覆盖比例相符。同一蓝色斜面上 CoC 从 +0.24673 到 +0.25867 px 的对照也通过。保留原阈值、断层和 +16 px 可达高亮对照。 [平直后景](../../../../build/d15-t04/a-correction-10/blue-flat.log) · [5° 斜面](../../../../build/d15-t04/a-correction-10/blue-tilted.log) · [跨阈值](../../../../build/d15-t04/a-correction-10/blue-crossing.log) · [断层](../../../../build/d15-t04/a-correction-10/step-three-columns.log)
- **B 第十轮复核，原失焦斜面反例通过。** 使用第九轮 B 的观察程序，0°／5° 两组的源／输出红色积分均为 2／1.99976。5° 时两处露出点各恢复蓝色 0.12067、绿色 0.02010，与隐藏近景对照按覆盖比例相符。连续斜面的左右 CoC 为 +0.24673／+0.25867 px，接收点为 +0.25270 px，恢复蓝色和散出红色均为 0.24194。近摄端点的有限远面 raw 0、相邻几何及天空分别得到 0、−16 和 +16 px。 [原 0° 对照](../../../../build/d15-t04/b-recheck-10/original-flat.log) · [原 5° 反例](../../../../build/d15-t04/b-recheck-10/original-tilted.log) · [同面跨阈值](../../../../build/d15-t04/b-recheck-10/blue-crossing.log) · [近摄端点](../../../../build/d15-t04/b-recheck-10/macro.log)
- **CR-007 仍开放，外圈最近的抽头选错了露出位置的表面。** 使用 f/0.5、两个红色近源像素、4 m 绿色板及其后的蓝色平面。相机、前景、绿板和曝光固定，仅将中心视深为 4.07 m 的蓝面俯仰从 0° 改到 20°。隐藏红色近景时，两组的镜头输出在 (35,30) 和 (35,31) 均为 RGB (0,64,0)，绿板都覆盖这两点。显示近景时，两组近景红值均为 0.02414，预计露出的绿色约为 62.455。0° 实测绿色 62.4375、蓝色 0；20° 两点均变成**绿色 0、蓝色 0.97559**。 [平行表面的三笔读回](../../../../build/d15-t04/b-recheck-10/order-flat.log) · [倾斜表面的三笔读回](../../../../build/d15-t04/b-recheck-10/order-tilted.log) · [斜面与分离表面规格](specs/display-post-processing/spec.md#scenario-reveal-a-sloped-focused-surface-behind-an-isolated-near-silhouette)
- **定位**　以 (35,30) 为例，绿板的 Reverse-Z 深度为 0.09677419；隐藏绿板后，同址蓝面为 0.09522423，比绿板远。但外圈有一个可见蓝色抽头深度为 0.09834751，比绿板近。`DofNearBackdrop` 先按各抽头本址的深度选 `nearestTap`。将该蓝色参照投影到目标后，只要其同色样点通过覆盖检查就立即返回；比较其他候选在目标处深度的循环因而没有执行。蓝色样点可以围住目标，绿板仍能在目标处遮住蓝面。 [镜头合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [三笔读回断言](../../../../build/d15-t04/b-recheck-10/OrderReadback.inc)
- **A 整改与复验**　让有空间支持的后景表面在同一个露出坐标比较深度。仅在能够排除更靠前的有效候选时提前返回，并核对完整远层覆盖的提前返回条件。复跑 0°／20° 对照，用隐藏红色近景后的镜头 HDR 和实测近景份额计算期望绿值；再隐藏绿板确认底层深度。保留原失焦斜面、跨阈值、真实断层和可达高亮对照。 [复现入口](../../../../build/d15-t04/b-recheck-10/ProjectedOrder.py)
- **A 第十一轮修正与自检**　外圈候选先统一估计露出位置的深度和 CoC，再选该位置最前的候选。首选底色仍须通过空间支持检查，满覆盖远层须同时满足首选候选的远层权重为一。0°／20° 两组的两处露出点均恢复绿色 62.4375、蓝色 0，三笔原生 HDR 与 Reverse-Z 读回确认绿板在目标处遮住蓝面。 [修订代码](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [倾斜后景读回](../../../../build/d15-t04/a-correction-11/order-tilted.log) · [复验明细](tasks.md#a-correction-11)
- **B 第十一轮复核通过，关闭 CR-007。** 用第十轮 B 的原观察程序和本轮正式包复跑。在 (35,30)，20° 蓝面的外圈 raw 为 0.09834751，投到目标后为 0.09522423，落在绿板 0.09677419 之后。隐藏红色近景，两组目标均为绿 64、蓝 0；继续隐藏绿板后读到蓝面。显示红色近景时，0° 和 20° 的两个目标像素均为 RGB (0.0241394, 62.4375, 0)，绿色与按覆盖计算的 62.45508 相差 0.01758，小于原判据 0.1。上一轮 20° 场景的错误蓝色 0.97559 已消失。 [平行对照](../../../../build/d15-t04/b-recheck-11/original-flat.log) · [原反例三笔读回](../../../../build/d15-t04/b-recheck-11/original-tilted.log) · [斜面与分离表面规格](specs/display-post-processing/spec.md#scenario-reveal-a-sloped-focused-surface-behind-an-isolated-near-silhouette)

### CR-008 [P2] 孤立的远层 HDR 亮点在散景圆内形成分离的亮斑

- **位置**　`DepthOfFieldGather.frag` 第 10、62–79 行。远层把固定偏移缩放、取整后直接点取半分辨率颜色，最终在全分辨率做四抽头重建。[远层 gather](../../../../Shaders/PostProcess/DepthOfFieldGather.frag) · [重建](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **依据**　近远景应按实际尺度形成圆形散景，孤立高亮须保留可表示的 HDR 模糊足迹。[尺度合同](specs/display-post-processing/spec.md#scenario-keep-a-circular-display-footprint-on-independently-scaled-axes) · [高亮合同](specs/display-post-processing/spec.md#scenario-cover-a-focused-edge-with-near-bokeh-and-preserve-an-hdr-highlight)
- **问题**　在约 8 m 的平坦远层上放 2×2 红色自发光标样，CoC 为 +16 px，圆内无清晰遮挡。源红通道总和 256，输出总和 256.388，然而半径 14 px 内的 616 点有 360 点红通道恰为零。穿过亮点中心的水平剖面从 2.205 降到 0，又回到 1.653，随后再次归零。缺口落在固定偏移之间，令一个高亮在平坦远层显成多个亮块。[HDR 逐点读回](../../../../build/d15-t04/b-recheck-1/far-dot.log)
- **整改与验证要求**　在已约定的有界远层预算内，使候选所代表的区域覆盖抽头间隔。用该孤立高亮比较圆内剖面、足迹外底色和总辐亮度，同时复核真实近遮挡前缘仍能阻挡远色。
- [x] A 已整改并自检
- A 对宽 CoC 的远层候选做受深度约束的面积预过滤，gather 仍至多 49 个候选。原 2×2 HDR 标样的 616 个圆内像素全部有红色贡献，整图红色总和 255.9976 对输入 256。足迹外 2896 个像素与输入一致，加入焦内遮挡后阻断 208 个此前收到高亮贡献的像素。 [亮点剖面与遮挡](../../../../build/d15-t04/a-correction-2/far-dot.log)
- [x] B 已复核通过
- **B 第二轮复核通过。** 原生回放中半径 14 px 内 616 个点全部收到红色贡献，源红通道总和 256，输出 255.99762。足迹外 2896 点与输入一致，加入清晰遮挡后，其覆盖的 208 个原高亮点恢复前缘颜色。失焦前景合成中的独立问题见 CR-009。[远层与遮挡读回](../../../../build/d15-t04/b-recheck-2/far-dot.log)

### CR-009 [P1] 失焦前景将远层高亮的清晰副本带回镜头输出

- **位置**　`DofNearBackdrop` 选中孔径圆周上的后方样点后，直接读取 `sourceHdr`。近层只有部分覆盖时，`main` 把这个清晰样点作为底色再叠加近景。[镜头合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **依据**　远景高亮应按其 CoC 分摊为有界 HDR 模糊贡献，近层按覆盖叠加。这个场景可以用相同亮点、关闭前景得到的远层输出检验，不需要恢复不可见的几何。[近远合成规格](specs/display-post-processing/spec.md#requirement-composite-bounded-near-and-far-defocus-in-the-pre-exposed-hdr-domain)
- **问题**　蓝色远平面上放置 2×2 红色自发光标样，红通道为 64，CoC 为 +16 px。其左侧 16 px 放置自身红通道为 0 的 2×2 绿色前景，CoC 为 −16 px。隐藏前景时，(30,30) 的镜头红值为 0.18005；显示前景后，该位置跃升至 63.65625，四个前景像素均取得相同的高红值。两次源红色总和都是 256，输出总和从 255.99762 升至 510.14911。选中的圆周样点本应参与远层滤波，取其清晰色会复制亮点。[同镜头前景开关对照](../../../../build/d15-t04/b-recheck-2/backdrop.log)
- **整改与验证要求**　部分近覆盖下的后景估计应遵守后方表面本身的离焦与归一化。复跑该前景开关对照，检查原前景四点和整图红色积分，保留均匀焦内底色、真实清晰遮挡与原远层亮点回归。
- [x] A 已整改并自检
- A 用可见后方的深度重建露出位置的已滤波远层，按入选抽头的覆盖归一。原前景四点为 0.1650 或 0.3025，对应仅远层对照为 0.1801 或 0.2401，最大差 0.06238。两侧输入的红色总和均为 256，输出积分分别为 256.4592 和 255.9976，差 0.18%。独立远层亮点的圆内连续性、焦内遮挡及近层焦内底色通过复验。 [前景开关](../../../../build/d15-t04/a-correction-3/backdrop.log) · [远层与遮挡](../../../../build/d15-t04/a-correction-3/far-dot.log)
- [x] B 已复核通过
- **B 第三轮复核，仍开放。** 原 2×2 近景和 +16 px 远层标样已修复。显示／隐藏近景的整图红色积分分别为 256.45917／255.99762，原前景四点的最大绝对差为 0.06238。仅远层标样及清晰前缘遮挡也通过。[原前景开关](../../../../build/d15-t04/b-recheck-3/backdrop.log) · [远层与遮挡](../../../../build/d15-t04/b-recheck-3/far-dot.log)
- **剩余触发条件**　保持光圈、相机、80×64 布局和 2×2 红色发光体不变，令远层位于约 4.25 m，实测其 CoC 为 +2.04992 px。绿色近景的 CoC 为 −16 px，亮点位于其中心右侧 16 px。使用 2×2 近景时，显示／隐藏近景在中心四点读到的红色均为 0。将近景扩为 8×8，使中心重建所需的半分辨率格全被遮挡，这四点在隐藏近景时仍为 0，显示时均跃至 **12.734375**。两笔源红色积分同为 256，后者的镜头红色积分从 255.839844 增至 390.012207，增量相当于输入的 52.4%。[2×2 对照](../../../../build/d15-t04/b-recheck-3/open-rear.log) · [8×8 前景开关](../../../../build/d15-t04/b-recheck-3/covered-rear.log)
- **位置与原因**　`DofNearBackdrop` 在露出位置取得零远层覆盖后，以 `DofHalfReconstruction(source)` 在孔径圆周的另一位置重建。该纹理已做远层滤波，但结果属于圆周样点。此例的远层亮点只能扩展约 2 px，备用分支却把这份亮度带到 16 px 外的露出位置。[镜头合成](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag) · [部分遮挡规格](specs/display-post-processing/spec.md#scenario-reveal-filtered-far-radiance-through-partial-near-coverage)
- **A 下轮验证**　当局部四抽头没有远层覆盖时，后景估计仍需约束远层信号能到达的位置。使用同一亮点和两种近景尺寸复跑前景开关，比较中心四点、整图红色积分与原近景的蓝色底色。保留 +16 px 远层的原用例，兼顾亮点可以到达的情形。
- **A 第四轮修正与自检**　失焦远层仍在露出位置重建。局部覆盖为零时，用孔径内相对两侧深度相容且颜色相符的原始样点估计共有底色。+2.04992 px 标样的中心四点红值均为 0，2×2 和 8×8 前景下的蓝值分别为 0.99463 和 0.92041。8×8 场景的整图红色积分为 246.38721／255.83984（显示／隐藏近景），足迹外漏光点为 0。亮点移到备用半径时同样通过。+16 px 可达亮点在原前景四点保持 0.16504–0.30249。 [2×2 前景](../../../../build/d15-t04/a-correction-4/open-rear.log) · [8×8 前景](../../../../build/d15-t04/a-correction-4/covered-rear.log) · [半径对照](../../../../build/d15-t04/a-correction-4/half-ring-rear.log) · [可达亮点](../../../../build/d15-t04/a-correction-4/backdrop.log)
- **B 第四轮复核，仍开放。** 原 +2.04992 px 单亮点在 2×2、8×8 前景下均未超出远层自身足迹，8×8 前景中心红值为 0、蓝值为 0.92041；移到半径一半处的单亮点也通过。+16 px 可达亮点仍有贡献，原前景四点与无前景对照最大相差 0.06238。[8×8 原反例](../../../../build/d15-t04/b-recheck-4/covered-rear.log) · [单侧半径对照](../../../../build/d15-t04/b-recheck-4/half-ring-rear.log) · [可达亮点](../../../../build/d15-t04/b-recheck-4/backdrop.log)
- **两侧同色亮点。** 沿用 8×8 绿色前景、蓝色远平面和 +2.04992 px 的 2×2 红色亮点，在中心左右各 8 px 处各放一个亮点。隐藏前景时，两个足迹之间的中心四点红值均为 0；显示前景后，四点均为 **58.90625**。两笔源红色总和均为 512，镜头红色总和从 511.67969 升至 712.92383。`DofFarBackdropBase` 在半径一半处遇到的第一对抽头恰好分别落在两个亮点上，颜色和深度都相符，便将它们的平均值当成中心底色。两个亮点各自的足迹均到不了中心。[双侧亮点读回](../../../../build/d15-t04/b-recheck-4/opposing.log) · [合成 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **近焦阈值。** 回到距中心 16 px 的单个亮点，仅改变远层深度。远层 CoC 为 +0.30220 px 时，显示／隐藏前景的中心四点红值均为 0；CoC 为 +0.21638 px 时，显示前景后四点均由 0 升至 **58.90625**，整图红色总和从 256 升至 481.9375。低于 `DofMinRadius` 后，`DofNearBackdrop` 直接读取圆周 `source` 的清晰 HDR。两种半径都远小于 16 px。[阈值以下](../../../../build/d15-t04/b-recheck-4/below.log) · [阈值以上](../../../../build/d15-t04/b-recheck-4/above.log)
- **A 下轮验证**　两条取色分支都应以露出位置为目标，区分可从周围估计的底色与足迹不能到达的局部高亮。保留相同前景开关，检查中心四点的红、蓝值、足迹外新增红色点数及整图积分；同时保留 +16 px 可达亮点的阳性对照。[规格](specs/display-post-processing/spec.md#scenario-keep-a-far-highlight-within-its-footprint-when-the-local-far-layer-is-covered)
- **A 第五轮修正与自检**　焦内与失焦远景共用底色估计，失焦贡献在露出位置按后方 CoC 重建。每个候选先在切向邻域确认同深度颜色，再用过半票数和至少三个方向确认底色。双侧亮点及 +0.21638／+0.30220 px 标样的中心四点红值均为 0、蓝值均为 0.92041，足迹外新增红点均为 0。环形 16 亮点也满足该结果，超白蓝底标样的中心蓝值为 29.453125，符合近层覆盖。+16 px 可达亮点的原前景四点仍为 0.16504–0.30249。 [双侧亮点](../../../../build/d15-t04/a-correction-5/opposing.log) · [阈值以下](../../../../build/d15-t04/a-correction-5/below.log) · [阈值以上](../../../../build/d15-t04/a-correction-5/above.log) · [环形亮点](../../../../build/d15-t04/a-correction-5/ring-rear.log) · [超白底色](../../../../build/d15-t04/a-correction-5/hdr-base.log) · [可达亮点](../../../../build/d15-t04/a-correction-5/backdrop.log)
- **B 第五轮复核通过。** 双侧亮点、+0.21638／+0.30220 px 阈值两侧及 16 个环形亮点的四个中心像素红值均为 0，足迹外新增红点均为 0。显示绿色近景时，普通蓝底和强度 32 的蓝底分别恢复到 0.92041 和 29.453125。+16 px 可达亮点仍照到原前景，四点与隐藏前景对照的最大绝对差为 0.06238。 [双侧亮点](../../../../build/d15-t04/b-recheck-5/opposing.log) · [阈值以下](../../../../build/d15-t04/b-recheck-5/below.log) · [阈值以上](../../../../build/d15-t04/b-recheck-5/above.log) · [环形亮点](../../../../build/d15-t04/b-recheck-5/ring-rear.log) · [超白底色](../../../../build/d15-t04/b-recheck-5/hdr-base.log) · [可达亮点](../../../../build/d15-t04/b-recheck-5/backdrop.log)

## B 的注释覆盖

首审 B 实际编辑了 17 个生产文件的注释。C++ 涉及 DepthOfField、StaticGpu、Forward、Runtime/Frame 的头与实现，以及 ForwardShaderKeys.hpp、SurfacePreview.cpp、ViewPreparation.hpp、Workspace.cpp。Shader 涉及 CoC、Layers、Gather、Composite 四个片元入口和 DepthOfFieldCommon.glsl。首轮复核另在 DepthOfField.hpp/.cpp 说明焦点编码误差和端点选择，在 Forward.cpp 说明预算使用的准备组合。

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| PostProcess/DepthOfField.hpp、.cpp | 核对稳定色与当前采样对的来源、双轴尺度和有效矩形 | 标出 ABI 槽、附件结束标记、上传借用时限及焦点误差旁路 | 复核端点和余量求值、稳定色偏移、各级共享常量和图版本 | 本轮注释已复核 |
| 六个景深片元入口及 DepthOfFieldCommon.glsl | CoC、分层、tile、膨胀、gather 与重建 | 复核实际接收深度、同址 CoC、预乘色与覆盖，以及底色证据不足时的回退 | 第十一轮核对全部候选先投影、常深度回退、首选底色和远层满覆盖的返回条件 | 本版注释与实现一致，已签收 |
| Paths/Forward、SurfacePreview、Materials/StaticGpu、ForwardShaderKeys、ForwardShaderPreparation | 普通颜色、预览、程序准备和预算 | 镜头参数由帧槽保活，容量判断仅对单次图尝试有效 | 预留、预览和声明重新核算实际效果，实际显示布局由 DisplayFrame 提供 | CR-006 的重试说明已复核 |
| View.hpp/.cpp、Prepare/ViewPreparation.hpp/.cpp、Runtime/Frame.hpp/.cpp | 区分文档请求、冻结相机、实际输出和提交票据 | 核对镜头请求的准入时机、二维 FP32 格式和三路附件要求 | 本轮确认 TAA 与 SSR 分别按版本配对，镜头状态随该路显示候选发布 | 本轮栅格修正已复核 |
| Editor/Panels/Workspace、EditorSession、SceneDocumentRead/Write | 核对面板意图、匹配 Scene/View 的文档事务及 v1 可选字段 | 缺省 Off，非法类型或字符串由原字段报错；旧输出与当前请求分开展示 | 补充测试图旁路和旧场景回执的显示条件，保留原物理输入的单位说明 | 本轮未发现独立注释缺口 |
| Engine/CMakeLists.txt、Shader/ProductVariants、接口 JSON 与六份程序清单 | 核对产品注册、角色顺序、共享 ABI 和各自的片元入口 | 构建目标生产接口，六个包各自校验活动槽和附件 | 核对打包与运行期目录，保留现有 CMake 和 C++ 说明 | 本轮未发现独立注释缺口 |

## 本轮验收与留存

- **首审代码正确性**　首审提出 CR-001 至 CR-006。三种不透明路径汇入共同镜头链，正常构图中显示读取镜头结果、TAA 读取景深前稳定色、SSR 读取透明前颜色。首审后的逐项状态见上方复核记录。
- **注释可读性**　首审版本的职责、坐标、附件及提交寿命说明已补齐。整改后由 B 对照新的行为复核上表所列条目。
- **输入与检查**　首审开始时，工作区 37 项生产文件、13 项合同文件均与 A 登记的 SHA-256 相符。B 在本包的独立临时目录重新编译观察程序，使用交接登记的 Release 库和 Shader 包，在 Intel OpenGL 4.6 驱动 32.0.101.6129 上获得上述六组读回或票据。复现时在仓库根目录运行 `python -X utf8 build/d15-t04/b-review/Boundary.py build`，再以 `impulse alpha shift stretch macro budget` 为参数运行同一脚本。各日志记录的是观测值，整改判据见相应 CR。[复现入口](../../../../build/d15-t04/b-review/Boundary.py) · [标样与读回](../../../../build/d15-t04/b-review/Boundary.inc) · [A 交接指纹](../../../../build/d15-t04/a/handoff.json)
- **验证边界**　B 对 37 项生产文件比对了注释以外的内容和预处理指令，注释后的六个 Release 景深包另行重编并通过 ABI 校验。OpenSpec change 严格校验、问题单与任务清单的文档链接检查及 Git 差异空白检查通过。双配置整机启动、三路径基线、文档事务、曝光和热重载引用 A 的既有记录。本轮 B 未进行人工窗口交互或跨设备验证。[A 的本地记录](tasks.md#a-local-verification)
- **当前交接**　B 已签收本轮源码、注释与原生证据。A 的最终 verify、四份增量规格同步和归档仍待执行。 [第十一轮签收](#b-recheck-11) · [后续任务](tasks.md#verify-and-archive)

### A 首轮整改交接

CR-001 至 CR-006 已完成 A 整改及原生复验，当前版本进入 B 复核。此次近场的最宽搜索范围为 17×17 个半分辨率格，远场仍按固定候选取样。Shader 常量块更新为 64 B，数值、ABI、候选换代和正式构建的证据绑定本次输入。原生检查覆盖 Intel OpenGL 4.6，GPU 耗时、其他设备和人工窗口交互留待各自验收。 [整改证据与限制](tasks.md#a-correction-1) · [身份检查](../../../../build/d15-t04/a-correction-1/Handoff.py)

<a id="b-recheck-1"></a>
### B 第一轮整改复核

- **代码正确性**　5 项通过，3 项待整改。CR-006 的原切路反例通过，同一取得中撤去 SSR 后的景深准入仍待修正。近层覆盖强度和远层高亮采样分别记为 CR-007、CR-008。
- **版本与证据**　复核开始时执行 `Handoff.py --check`，基准提交、37 项生产文件、417 项产品文件、观察输入及 12 份回执均与 A 首轮整改交接一致。B 在独立目录重放原六组反例，额外观察程序重新编译、链接到已核验的 Release 库，使用同一套正式 Shader 包。在仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-1/LayerProfile.py build`，再用 `near-even near-odd far-dot retry` 复现四组观测。重试标样通过图编译选项限制槽数，准入、重组和发布均走真实渲染路径。[观察入口](../../../../build/d15-t04/b-recheck-1/LayerProfile.py) · [像素读回](../../../../build/d15-t04/b-recheck-1/LayerProfile.inc)
- **注释与限制**　B 核对了修订的 10 个生产文件及直接消费者，在 3 个 C++ 文件补充端点精度和准备阶段的注释。原生复核在 Intel RaptorLake-S Mobile Graphics Controller、OpenGL 4.6、驱动 32.0.101.6129 上执行。双配置整机启动和热重载回归沿用 A 的匹配证据。本轮未测 GPU 耗时，未作跨设备或人工窗口验收。
- **交接**　A 继续整改 CR-006、CR-007、CR-008，保留已通过的原反例。B 最终签收、最终 verify、规格同步及归档仍待后续闭环。[本轮复核输入与日志指纹](../../../../build/d15-t04/b-recheck-1/reviewed-inputs.json)

<a id="a-correction-2"></a>
### A 第二轮整改交接

CR-006 的图重试、CR-007、CR-008 已完成 A 自检。CR-001 的断带检查使用归一后的连续贡献，横纵缩放回归使用红绿通道差值定位较低强度的散景。其余首审反例和三路径、历史、曝光与 Shader 候选回归已在本轮输入上重放。复核输入包含 23 个重新链接的 Release 库与对应 Shader 包。 [二轮命令与结果](tasks.md#a-correction-2) · [修订版身份](../../../../build/d15-t04/a-correction-2/handoff.json)

<a id="b-recheck-2"></a>
### B 第二轮整改复核

- **结论**　CR-006 和 CR-008 本轮关闭，CR-001 至 CR-005 的既有复核结论保留。CR-007 的小半径近层过渡和新增 CR-009 的失焦后景取色待 A 整改。当前 9 项中已通过 7 项。
- **复核输入与检查**　B 编辑前通过 A 的 `Handoff.py --check`，匹配 38 项生产文件、417 项产品文件及 17 份回执。本轮针对 A 修订的 9 个生产文件核对直接消费者，在独立目录重跑 `retry`、`budget`、`near-even`、`near-odd`、`near-wide`、`far-dot`、`impulse` 和 `stretch`，再比较两种分格的剖面。额外的 3 组原生观测重新编译观察程序并链接本轮 Release 库，读取同一套正式 Shader 包。仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-2/CompositeCases.py build`，随后以 `finite-even finite-odd backdrop` 为参数复现。[观察入口](../../../../build/d15-t04/b-recheck-2/CompositeCases.py) · [标样与读回](../../../../build/d15-t04/b-recheck-2/CompositeCases.inc) · [复核指纹](../../../../build/d15-t04/b-recheck-2/reviewed-inputs.json)
- **注释与边界**　补充 ForwardFrame 单次尝试的容量结果、DisplayFrame 布局借用和镜头合成后景来源的说明。原生复核使用 Intel OpenGL 4.6，驱动 32.0.101.6129。双配置整机启动、其余路径和热重载回归引用 A 的匹配记录。GPU 耗时、其他设备及人工窗口交互未覆盖。[A 的构建与原生记录](tasks.md#a-correction-2)
- **交接**　A 继续处理 CR-007 和 CR-009。B 最终签收及后续 verify、规格同步和归档待复核完成。

<a id="a-correction-3"></a>
### A 第三轮整改交接

CR-007、CR-009 已完成 A 自检。已通过的七项复核记录沿用 B 原结论。本轮从 B 第二轮登记的源码开始，局部修订景深 Shader，使用匹配的正式包和重新链接的观察程序进行复验。后景重建读取当前图的配对深度与镜头层，以可见的后方表面估计露出部分。 [三轮结果与限制](tasks.md#a-correction-3) · [复核输入指纹](../../../../build/d15-t04/a-correction-3/handoff.json)

<a id="b-recheck-3"></a>
### B 第三轮整改复核

- **代码正确性**　CR-007 通过，CR-001 至 CR-008 均已关闭。CR-009 的局部重建通过原反例，备用取样仍能将远层高亮移到其足迹外。保留原编号交 A 继续整改。
- **输入与复跑**　复核开始时 `Handoff.py --check` 验证了基准提交、38 项生产文件、417 项产品及 17 份回执。本次 A 修改 4 份景深 Shader。B 使用相符的 Release 观察程序和产品包独立复跑 `finite-even`、`finite-odd`、`split-near`、`backdrop`、`near-even`、`near-odd`、`near-wide`、`far-dot`、`stretch`、`paths` 并比较两组平移日志。另用同批 Release 库重编 B 观察程序，在仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-3/RearFootprint.py build`，再以 `open-rear covered-rear split-odd` 为参数复现。[观察入口](../../../../build/d15-t04/b-recheck-3/RearFootprint.py) · [读回标样](../../../../build/d15-t04/b-recheck-3/RearFootprint.inc) · [复核输入与日志指纹](../../../../build/d15-t04/b-recheck-3/reviewed-inputs.json)
- **注释与验证边界**　B 仅补充共用孔径权重与镜头合成重建坐标的注释。原生像素来自 Intel OpenGL 4.6、驱动 32.0.101.6129。双配置启动与候选换代引用 A 的匹配记录，图重试沿用已通过的第二轮证据。本轮未测 GPU 耗时，未覆盖其他设备或人工窗口交互。
- **交接**　A 仅需继续处理 CR-009。任务 5.4、最终 verify、规格同步及归档待后续签收。

<a id="a-correction-4"></a>
### A 第四轮整改交接

CR-009 完成 A 本地复验。正式 Debug、Release 已重建。回放使用修订版的景深包和重新链接的 Release 观察程序。请在本轮输入上独立检查局部远层全遮挡时的底色及亮点足迹，并复核对应的合成 Shader 注释。 [四轮命令与限制](tasks.md#a-correction-4) · [四轮输入与回执指纹](../../../../build/d15-t04/a-correction-4/handoff.json)

<a id="b-recheck-4"></a>
### B 第四轮整改复核

- **代码正确性**　CR-009 仍为唯一开放项。原单亮点和可达亮点均通过；同色亮点落在成对抽头上，或单个亮点落在清晰阈值分支的圆周抽头上时，会在无前景对照为零的位置产生超白副本。
- **输入与证据**　B 编辑前执行 `Handoff.py --check`，基准提交、38 项生产文件、417 项产品、观察输入及 13 份回执均与 A 四轮交接一致。A 的生产改动仅在景深合成 Shader。B 在独立目录重放 `open-rear`、`covered-rear`、`half-ring-rear`、`backdrop`、`far-dot`、`finite-even`、`finite-odd`、`stretch`、`paths`，全部通过。B 的额外原生标样从同一观察源码重新编译并链接本轮 Release 库，使用同一套正式 Shader 包。从仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-4/BackdropCases.py build`，随后以 `opposing below above` 为参数运行该脚本取得三个开关对照。[复现入口](../../../../build/d15-t04/b-recheck-4/BackdropCases.py) · [观察与输入断言](../../../../build/d15-t04/b-recheck-4/BackdropCases.inc) · [复核指纹](../../../../build/d15-t04/b-recheck-4/reviewed-inputs.json)
- **注释与验证边界**　B 已复核并补充 `DepthOfFieldComposite.frag` 的取样说明。原生结果来自 Intel OpenGL 4.6、驱动 32.0.101.6129。双配置启动及程序换代引用 A 的匹配记录。本轮未测 GPU 耗时，未覆盖其他设备或人工窗口交互。
- **交接**　CR-001 至 CR-008 保持通过。A 继续处理 CR-009，B 最终签收及后续 verify、规格同步和归档仍待闭环。

<a id="a-correction-5"></a>
### A 第五轮整改交接

CR-009 完成 A 自检。复核入口包含 B 的三个原生用例、补充的环形亮点和均匀 HDR 底色对照。请独立核查取样有效域、局部颜色确认与多个方向的底色判定，并复核焦内至失焦的权重及对应 Shader 注释。 [五轮命令与限制](tasks.md#a-correction-5) · [五轮输入与回执指纹](../../../../build/d15-t04/a-correction-5/handoff.json)

<a id="b-recheck-5"></a>
### B 第五轮整改复核

- **结论**　CR-009 通过。CR-007 在单轴降采样和小半径组合下重新开放，是本轮唯一阻断项。A 处理上述来源积分与底色恢复后再交 B，任务 5.4 待签收。
- **输入与复现**　编辑前执行 `Handoff.py --check`，核实基准提交、38 项生产输入、417 项产品以及 A 的 21 份回执。生产修订仅涉及景深合成 Shader。B 独立重放了 8 组远层底色和亮点用例、`backdrop`、`far-dot`、`finite-even`、`finite-odd`、`split-near`、`stretch` 和 `paths`，共 15 组，全部通过。新增对照沿用 `finite-even` 的相机、材质和前景，扩展均匀蓝平面覆盖两种画布。复现时在仓库根目录先运行 `python -X utf8 build/d15-t04/b-recheck-5/AnisotropicBase.py build`，再以 `axis-base` 替换 `build`。该观察程序链接交接的 Release 库，读取同版正式 Shader 包，横向减半时触发守恒断言。 [复现入口](../../../../build/d15-t04/b-recheck-5/AnisotropicBase.py) · [原生读回](../../../../build/d15-t04/b-recheck-5/axis-base.log) · [复核输入与证据指纹](../../../../build/d15-t04/b-recheck-5/reviewed-inputs.json)
- **注释与验证范围**　B 通读合成 Shader，补明方向不足的条件和清晰近色的回退来源。注释后的 Release 合成包通过 ABI 检查，顶点、片元两段 SPIR-V 与受测包逐字节一致。原生读回使用 Intel OpenGL 4.6，驱动 32.0.101.6129。双配置构建、隐藏启动及 Shader 换代沿用 A 的交接记录。本轮未做跨设备验证、人工窗口交互或 GPU 耗时测量。 [ABI](../../../../build/d15-t04/b-recheck-5/annotated-abi.log) · [指令对照](../../../../build/d15-t04/b-recheck-5/annotated-ir.log) · [A 的验证范围](tasks.md#a-correction-5)

<a id="a-correction-6"></a>
### A 第六轮整改交接

CR-007 完成 A 自检。请独立检查短轴退化时后景查找与实际滤波的坐标，以及三种布局各自的来源积分和恢复覆盖。交接含短轴焦内亮点与 CR-009 的足迹内外对照。 [六轮命令与范围](tasks.md#a-correction-6) · [六轮输入与回执指纹](../../../../build/d15-t04/a-correction-6/handoff.json)

<a id="b-recheck-6"></a>
### B 第六轮整改复核

- **结论**　CR-007 仍是唯一开放项。平行背景上的短轴积分和底色恢复已通过，倾斜 5° 的同色焦内背景仍使前景重复贡献。CR-009 的双侧亮点、近焦阈值、环形亮点及可达亮点对照继续通过。 [倾斜背景](../../../../build/d15-t04/b-recheck-6/slope-5deg.log) · [环形亮点](../../../../build/d15-t04/b-recheck-6/ring-rear.log) · [可达亮点](../../../../build/d15-t04/b-recheck-6/backdrop.log)
- **输入与复现**　B 编辑前执行 `Handoff.py --check`。38 个生产文件、417 项产品和 23 份回执与交接匹配，生产修订集中于合成 Shader。B 在独立目录重放 17 组 A 用例，覆盖三种布局、短轴亮点、远层亮点、近层分格、尺度与三条渲染路径。B 的平行／倾斜对照使用同一个新编译的观察程序、交接的 23 个 Release 链接库与同版正式 Shader 包。从仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-6/Slope.py build`，再以 `slope-flat` 和 `slope-5deg` 分别替换 `build`。前者通过，后者在读回全部三种布局后触发积分与覆盖断言。 [观察与断言](../../../../build/d15-t04/b-recheck-6/AnisotropicBase.inc) · [复核输入与日志](../../../../build/d15-t04/b-recheck-6/reviewed-inputs.json)
- **注释与验证范围**　B 通读合成 Shader，核对 CoC 深度来源及小核分摊，补充了参考深度、票数和每轴一格的查找边界说明。注释后的 Release 合成包通过 ABI 校验，两个阶段的 SPIR-V 与原生受测包逐字节相同。像素读回来自 Intel OpenGL 4.6，驱动 32.0.101.6129。双配置构建、隐藏启动和 Shader 换代沿用 A 的匹配回执。本轮未测 GPU 耗时或其他设备，未做人工窗口交互。 [指令对照](../../../../build/d15-t04/b-recheck-6/annotated-ir.log) · [ABI](../../../../build/d15-t04/b-recheck-6/annotated-abi.log) · [A 六轮本地复验](tasks.md#a-correction-6)

<a id="a-correction-7"></a>
### A 第七轮整改交接

CR-007 完成 A 自检。请独立核对候选平面在两个轴上的深度支持，以及同址深度、焦内条件和遮挡检查。交接包含 B 的 0°／5° 反例、双轴斜面、深度断层和既有亮点对照。 [七轮命令与范围](tasks.md#a-correction-7) · [七轮输入与回执指纹](../../../../build/d15-t04/a-correction-7/handoff.json)

<a id="b-recheck-7"></a>
### B 第七轮整改复核

- **结论**　0°、5° 和双轴焦内平面的前景积分与底色恢复均通过。CR-007 仍有一项断层反例。固定靠近前景的边缘后，三列宽的焦内亮带会把绿色带入原本只能露出蓝底的两点。其余 8 项保持通过，任务 5.4 待签收。 [一列对照](../../../../build/d15-t04/b-recheck-7/one-column.log) · [三列反例](../../../../build/d15-t04/b-recheck-7/three-columns.log)
- **输入与复现**　B 编辑前执行 `Handoff.py --check`，核实 38 项生产输入、417 项产品和 27 份 A 回执。生产修订集中于景深合成 Shader。B 上轮观察程序链接的 23 个 Release 库与此次交接逐项相同。B 用该程序重放两组原标样，再用 A 本轮观察程序重放 18 组直接回归，均通过。另以相同库和 Shader 包编译本轮断层对照。在仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-7/StepEdge.py build`，再用 `one-column` 和 `three-columns` 分别替换 `build`。两个用例均比较同一相机下显示／隐藏前景的已接受镜头 HDR。 [20 组回执](../../../../build/d15-t04/b-recheck-7/replays.json) · [复核指纹](../../../../build/d15-t04/b-recheck-7/reviewed-inputs.json)
- **注释与验证范围**　B 通读合成 Shader，核对 CoC 生产坐标、平面投影、焦内限制和投票顺序，补充 raw 深度与斜率的单位及候选票数的统计范围。注释版 Release 合成包通过 ABI 校验，顶点、片元 SPIR-V 与受测包逐字节一致。原生读回来自 Intel OpenGL 4.6、驱动 32.0.101.6129。双配置构建、隐藏启动及历史与 Shader 换代沿用 A 的交接证据。本轮未测跨设备表现、GPU 耗时或手工窗口交互。 [ABI](../../../../build/d15-t04/b-recheck-7/annotated-abi.log) · [指令对照](../../../../build/d15-t04/b-recheck-7/annotated-ir.log) · [A 本轮记录](tasks.md#a-correction-7)

<a id="a-correction-8"></a>
### A 第八轮整改交接

CR-007 完成 A 自检。请独立核查实际抽头的覆盖判定、深度候选的选择顺序，以及亮带边缘固定时的两档宽度读回。交接另含符合实际覆盖的阳性标样和既有景深回归。 [八轮命令与范围](tasks.md#a-correction-8) · [八轮输入与回执指纹](../../../../build/d15-t04/a-correction-8/handoff.json)

<a id="b-recheck-8"></a>
### B 第八轮整改复核

- **结论**　A 已修复焦内亮带跨断层染色。近景露出位置仍有一处远层混合回归，亮带 CoC 刚超过 0.25 px 时，清晰近色被重复计入。CR-007 保持开放，其他 8 项通过，任务 5.4 待签收。
- **交接输入与原生结果**　B 编辑前执行 `Handoff.py --check`，核实基准提交、38 项生产输入、417 项产品和 32 份 A 回执。本轮生产修订集中于合成 Shader。上轮 B 观察程序链接的 23 个 Release 库与当前输入逐项相同。B 用原程序重放两组断层用例，用 A 本轮程序重放 21 组相邻回归，全部通过。另在独立目录用同一套 Release 库和正式 Shader 包编译阈值对照。在仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-8/EdgeBlend.py build`，再用 `edge-below` 和 `edge-above` 分别替换 `build`。前者通过，后者在取得显隐两笔已接受帧后触发积分与底色断言。 [23 组回执](../../../../build/d15-t04/b-recheck-8/replays.json) · [复核输入与证据指纹](../../../../build/d15-t04/b-recheck-8/reviewed-inputs.json)
- **注释与验证范围**　B 通读合成 Shader，核对实际同色抽头的凸包、5×5 补查、候选参照顺序及局部远层混合，补充相关注释。注释版 Release 合成包通过 ABI 校验，两个阶段的 SPIR-V 与原生受测包逐字节一致。像素读回来自 Intel OpenGL 4.6，驱动 32.0.101.6129。双配置构建、隐藏启动及历史与 Shader 换代沿用 A 的匹配记录。本轮未测其他设备、人工窗口交互或 GPU 耗时。 [ABI](../../../../build/d15-t04/b-recheck-8/annotated-abi.log) · [指令对照](../../../../build/d15-t04/b-recheck-8/annotated-ir.log) · [A 本轮记录](tasks.md#a-correction-8)

<a id="a-correction-9"></a>
### A 第九轮整改交接

CR-007 完成 A 自检。请独立核对底色搜索与局部远层覆盖的结算，重点复核阈值以上的亮带显隐对照、剩余底色份额和总能量。交接包含实际覆盖和可达高亮的阳性对照。 [九轮命令与范围](tasks.md#a-correction-9) · [九轮输入与回执指纹](../../../../build/d15-t04/a-correction-9/handoff.json)

<a id="b-recheck-9"></a>
### B 第九轮整改复核

- **结论**　CR-007 的原阈值反例和真实远层贡献均已修复。同一亮带旁的均匀蓝色接收面进入远层过渡且倾斜时，底色回退仍会重复计入近色。仅 CR-007 交回 A，其他 8 项保持通过，任务 5.4 待签收。
- **输入与复现**　B 编辑前执行 `Handoff.py --check`，核对基准提交、38 项生产输入、417 项产品及 35 份 A 回执。A 的生产修订集中于合成 Shader。第八轮 B 观察程序使用的 23 个 Release 库均与当前交接匹配。B 用原程序重放两组阈值反例，再用本轮 A 程序重放 22 组相邻回归，全部通过。补充的旋转对照使用同一个独立编译的观察程序、相同链接库和正式 Release Shader 包。从仓库根目录执行 `python -X utf8 build/d15-t04/b-recheck-9/TiltedBlend.py build`，再以 `blue-flat` 和 `blue-tilted` 分别替换 `build`。0° 通过，5° 在两笔已接受帧读回后触发颜色和积分断言。 [24 组回执](../../../../build/d15-t04/b-recheck-9/replays.json) · [复核输入与证据](../../../../build/d15-t04/b-recheck-9/reviewed-inputs.json)
- **注释与验证范围**　B 通读合成 Shader，核对受支持表面的预乘混合、接收深度、权重和底色搜索失败后的返回值，并补充对应注释。注释版 Release 合成包通过 ABI 校验，顶点和片元 SPIR-V 均与受测包逐字节一致。原生读回来自 Intel OpenGL 4.6、驱动 32.0.101.6129。双配置构建、隐藏启动、历史与 Shader 换代沿用 A 的匹配回执。本轮未覆盖其他设备、人工窗口交互或 GPU 耗时。 [ABI](../../../../build/d15-t04/b-recheck-9/annotated-abi.log) · [指令对照](../../../../build/d15-t04/b-recheck-9/annotated-ir.log) · [A 本轮验证](tasks.md#a-correction-9)

<a id="a-correction-10"></a>
### A 第十轮整改交接

CR-007 完成 A 自检。请独立核查后景平面的深度连续性、露出位置的 CoC、叠加远层覆盖及有限远面的求值。交接包含同场景 0°／5°、同面跨阈值和真实断层的显隐对照。 [十轮命令与范围](tasks.md#a-correction-10) · [十轮输入与回执指纹](../../../../build/d15-t04/a-correction-10/handoff.json)

<a id="b-recheck-10"></a>
### B 第十轮整改复核

- **结论**　原失焦斜面、同面跨阈值和远面端点均通过。两个可见表面在外圈和目标位置的深度顺序不同时，仍会错误显示被遮挡表面的颜色。CR-007 是唯一开放项，任务 5.4 待签收。
- **输入与复现**　编辑前执行 `Handoff.py --check`，38 项生产输入、417 项产品及 A 的 39 份回执均匹配。生产改动限于 `DepthOfFieldCoc.frag`、`DepthOfFieldCommon.glsl` 和 `DepthOfFieldComposite.frag`。上轮 B 观察程序链接的 23 项 Release 库与本轮逐项相同。B 用该程序重放 0°／5° 原例，又用 A 本轮程序重放 27 组相邻用例，全部通过。排序对照使用同一套库和正式 Shader 包独立编译。从仓库根目录运行 `python -X utf8 build/d15-t04/b-recheck-10/ProjectedOrder.py build`，再用 `order-flat` 和 `order-tilted` 分别替换 `build`。两组分别读取显示近景、隐藏近景和继续隐藏绿板的三笔已接受输出；平行对照通过，倾斜对照触发露出颜色断言。 [29 组回执](../../../../build/d15-t04/b-recheck-10/replays.json) · [复核清单](../../../../build/d15-t04/b-recheck-10/reviewed-inputs.json)
- **注释与验证范围**　B 通读三份修订 Shader，核对两处对共用 CoC 公式的调用及有限视深前提，补充合成 Shader 的候选排序与拟合回退注释。B 实查双配置 12 个正式景深包的 ABI。单独重编注释版 Release 合成包，顶点和片元 SPIR-V 与原生受测包逐字节一致。读回来自 Intel OpenGL 4.6，驱动 32.0.101.6129；正式构建、隐藏启动、历史与 Shader 换代沿用 A 的匹配记录。本轮未测其他设备、人工窗口交互或 GPU 耗时。 [双配置 ABI](../../../../build/d15-t04/b-recheck-10/package-abi.log) · [注释版 ABI](../../../../build/d15-t04/b-recheck-10/annotated-abi.log) · [指令对照](../../../../build/d15-t04/b-recheck-10/annotated-ir.log) · [A 本轮验证](tasks.md#a-correction-10)

<a id="a-correction-11"></a>
### A 第十一轮整改交接

CR-007 完成 A 自检。请独立复核多表面排序、首选底色与局部满覆盖两个返回条件，并核对旧反例的读回。交接包含第十轮 B 问题单快照、同址深度的三笔读回、双配置产品和重新链接的观察程序。 [十一轮命令与范围](tasks.md#a-correction-11) · [十一轮输入与回执指纹](../../../../build/d15-t04/a-correction-11/handoff.json)

<a id="b-recheck-11"></a>
### B 第十一轮复核与签收

- **验收结论**　CR-007 的排序反例通过，CR-001 至 CR-009 全部关闭。B 签收 A 第十一轮工作区。生产变更相对第十轮仅涉及景深合成 Shader；现有注释已准确说明外圈参照、接收位置的深度、常深度回退及满覆盖条件。 [签收清单](../../../../build/d15-t04/b-recheck-11/signed-inputs.json) · [合成 Shader](../../../../Shaders/PostProcess/DepthOfFieldComposite.frag)
- **候选排序与原生回归**　`DofNearBackdrop` 收齐最多八个候选，先估计每个候选在目标处的 Reverse-Z 深度与 CoC，再按该深度选首选项。首选底色需要空间支持；后续搜索也使用同一坐标的深度。在 Intel OpenGL 4.6、驱动 32.0.101.6129 上，B 用原观察程序完成两组排序对照，又用与当前产品匹配的 A 观察程序重放 23 组斜面、阈值、遮挡、分格、可达高亮和渲染路径用例，25 组均通过。 [排序反例](../../../../build/d15-t04/b-recheck-11/original-tilted.log) · [5° 失焦斜面](../../../../build/d15-t04/b-recheck-11/blue-tilted.log) · [可达高亮](../../../../build/d15-t04/b-recheck-11/backdrop.log) · [全部回执](../../../../build/d15-t04/b-recheck-11/replays.json)
- **满覆盖与部分覆盖**　在同一设备以正式 Release 合成包的两个阶段绘制受控附件。近层红色覆盖固定为 0.125，蓝色底色为 1，归一化远层绿值为 8。当远层权重、覆盖均为 1 时，输出 RGB (0.125, 7, 0)；仅将覆盖减半时为 (0.125, 3.5, 0.4375)；仅将权重减半时为 (0.125, 3.5, 0.437256)。三组 alpha 均为 1，逐通道误差小于 0.002。结合源码确认，首选候选的局部远层只有在权重和覆盖同时为满时才能提前结算。 [受控输入与判据](../../../../build/d15-t04/b-recheck-11/Coverage.cpp) · [GPU 读回](../../../../build/d15-t04/b-recheck-11/coverage.log)
- **输入与边界**　编辑问题单前，`Handoff.py --check` 核实 38 项生产输入、417 项产品和 28 份 A 回执；原 B 观察程序链接的 23 个 Release 库均与交接相符。B 单独从当前源码重编的合成包与受测正式 Release 包逐字节相同，并实查双配置共 12 个景深包的 ABI。正式整机构建、隐藏启动、历史及 Shader 换代沿用 A 的匹配证据。跨设备、人工窗口交互、GPU 耗时和热重载文件通知不在本轮实测范围。 [重编比对](../../../../build/d15-t04/b-recheck-11/package-identity.log) · [双配置 ABI](../../../../build/d15-t04/b-recheck-11/package-abi.log) · [A 本轮验证](tasks.md#a-correction-11)
