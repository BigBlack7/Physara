# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-03，B 第四轮复核通过，CR-001 至 CR-007 全部关闭。D14-T04 代码与注释已签收，待 A 最终验证、同步规格及归档。 |
| 模式 / 关联范围 | D14-T04，透视单样本屏幕空间反射。 [change 与六份增量](proposal.md) · [开发计划](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-t04) |
| Agent-A / Agent-B 会话 | A 为本次 `add-screen-space-reflections` 实施会话。B 为维护者本次指定的独立 Code Review 会话。 |
| 首审时的版本 | `v2.0`，基准 `24d6823df7a5f45d30b45fd118fefb148e32c8dd`。实际交付含工作区修改与新增 Shader、产品角色表和 change，暂无暂存改动。清单按路径保存字节数及 SHA-256，另附基准以来的跟踪文件差异。 [首审前输入清单](../../../../build/d14-t04/handoff.json) · [首审前工作区 diff](../../../../build/d14-t04/tracked.diff) |
| A 首轮回交版本 | 同一基准 `24d6823df7a5f45d30b45fd118fefb148e32c8dd`。整改前已核对 B 的 39 个第一方输入。本轮在 B 注释版上修改了 10 个第一方文件。清单另列源码、未跟踪文件、产品、夹具和原生回执的 SHA-256。 [相对 B 的差异](../../../../build/d14-t04/a-correction-1/from-b.diff) · [整改交接清单](../../../../build/d14-t04/a-correction-1/handoff.json) |
| A 建议的审查档位 | **X**。两路可共享提交票据，透明前 HDR/D32 的范围、原生状态和持有期仍须逐路对应。兼容性取决于实际生产角色及本次退路，部分置信度的预乘能量又跨三个受光入口。建议结合失败前缀、双向容量重试与原生像素检查。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 本会话元数据为 GPT-6.2 Astra，推理级别 `max`。维护者已指定 B 的角色，实际 X/Y/Z 档位待确认。 |
| B 首轮复核版本 | 核对 A 的整改清单 `eb15606a1caf2ce55194628267995dd7b22d85d8f22150dce822bf79b0a4888a`，分支、基准、暂存区、已跟踪与新增文件均匹配。首审 39 个第一方输入中 10 个有整改，清单登记的合同、产品、夹具和回执哈希均匹配。 [A 的整改清单](../../../../build/d14-t04/a-correction-1/handoff.json) · [B 的复核输入与证据](../../../../build/d14-t04/b-recheck-1/evidence.json) |
| A 第二轮回交版本 | 同一 `v2.0` 基准。A 逐字节核对 B 的 39 个输入及问题单、任务单，并留存两个原先与基准一致的阴影划分文件。本轮修改 10 个第一方文件。41 个代码与声明输入、正式产品及夹具在最终回放前后分别核对 SHA-256。建议本轮继续按 X 档复核阴影质量边界、同代冷包恢复和独立 AO 的实际回执。 [相对 B 的差异](../../../../build/d14-t04/a-correction-2/from-b.diff) · [第二轮交接清单](../../../../build/d14-t04/a-correction-2/handoff.json) |
| B 第二轮复核版本 | A 的第二轮清单 SHA-256 为 `1dd292cbe127b45cb5a8b2d5d28b6f4ef7b1596d33df6eb61e909134a0dbc1d0`。分支、基准和空暂存区一致。逐项核对 38 个已跟踪改动、18 个新增文件、19 个合同输入、41 个第一方代码与声明输入，以及清单登记的 827 个产品、109 个夹具输入和 31 项证据。 [B 复核输入与回执](../../../../build/d14-t04/b-recheck-2/evidence.json) |
| A 第三轮回交版本 | 同一 `v2.0` 基准。A 核对 B 的 41 个第一方输入、问题单和任务单，并留存两份与基准一致的 ShadowPlan 文件。第三轮修改 9 个第一方文件，清单登记相对 B 注释版的差异及最终原生输入。建议继续按 X 档复核，重点核对两个位姿下的实际灯组、投影和紧邻普通票据。 [整改 diff](../../../../build/d14-t04/a-correction-3/from-b.diff) · [回交清单](../../../../build/d14-t04/a-correction-3/handoff.json) |
| B 第三轮复核版本 | A 回交清单 SHA-256 为 `a1d569e12f486aea5fc2a417ed0195c05d44618af66e2e02454acd3aca3b7b17`。分支、基准及空暂存区一致。40 个已跟踪改动、18 个新增文件、19 个合同输入、43 个第一方代码与声明输入，以及清单登记的 827 个产品、53 个夹具输入和 23 项证据均匹配。较 B 上轮注释版有 9 个第一方文件改动。 [本轮输入和运行回执](../../../../build/d14-t04/b-recheck-3/evidence.json) |
| A 第四轮回交版本 | 同一 `v2.0` 基准。A 核对 B 的 43 个第一方输入及问题单、任务单，回交 5 个修改文件和 2 个新增的阴影编码文件，均为第一方。建议继续按 X 档复核点光等价输入、写深度偏移与投射物边界。 [相对 B 注释版的差异](../../../../build/d14-t04/a-correction-4/from-b.diff) · [源码、产品和回执清单](../../../../build/d14-t04/a-correction-4/handoff.json) |
| B 第四轮签收版本 | `v2.0@24d6823df7a5f45d30b45fd118fefb148e32c8dd` 加清单中的工作区改动。A 回交清单 SHA-256 为 `5ac14a8ffdb7f075be120308a8187eb91dc8a9b2f336c5c59e63921e52ab488f`。40 个已跟踪改动、20 个新增文件、20 个合同输入、45 个第一方输入、827 个产品、58 个夹具输入和 23 项证据逐项匹配，暂存区为空。B 签收清单另记录本轮注释和文档的最终字节。 [签收输入与回放](../../../../build/d14-t04/b-recheck-4/signed-inputs.json) |
| 审查覆盖 / 排除项 | View 与 v1 文档/面板、静态材质和实际绘制、Forward/Forward+/Deferred、深度层级与 Gaussian、热候选和冷包、Runtime 发布与图池准入、生成接口和 CMake 产品声明。以 change 范围内第一方输入及直接消费者为代码审查范围。原生证据在 build/d14-t04。 |
| 首审检查入口、结果与限制 | A 已完成 Debug/Release 正式构建与隐藏启动、Release 文档事务及六组 OpenGL 回放。B 在写注释前核对清单中的 36 个已跟踪文件、18 个新增文件及 14 个合同文件，字节数和 SHA-256 全部匹配，暂存区为空。B 独立运行首审 Release 定向回放和 OpenSpec 严格校验。组合压力与成本归 D14-T05。 [A 的逐项记录](tasks.md) · [B 的首审原生回放](../../../../build/d14-t04/b-review/native.log) |

## 问题与整改

CR-001 至 CR-006 保留首审现场。CR-007 来自首轮整改复核。本轮新证据与验收条件见 CR-003，冷包恢复的签收证据见 CR-007。

### CR-001 [P1] Forward 与 Forward+ 接受了使用错误 sampler 的反射颜色包

- **位置**　`CheckStaticForwardResources` 保留派生角色 `colorRole` 后，将 `role` 转为基础材质角色，末尾却用基础角色调用 `CheckReflectionSampling`。冷准备与热候选共用此检查。 [角色转换](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp#L294) · [配对检查](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp#L562) · [热候选入口](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp#L1034)
- **依据**　SSR 受光角色必须核对活动图像和 sampler 的配对，过滤后的反射使用环境 sampler。 [Shader 准入规格](specs/shader-generation-reload/spec.md)
- **问题**　B 只将两处 `sampler2D(screenReflection, environmentSampler)` 改用已活动的 `baseColorSampler`，保留其余绑定。正式冷入口在 Intel OpenGL 上接受了错误的 `StaticForwardIblSsr` 和 `StaticForwardPlusIblSsr` 包；两个原包也均可加载。基础角色使 `IsReflectionColor` 恒为假，材质的过滤设置因此可以影响粗糙反射。Deferred 分支传入的是完整角色。 [对照包生成](../../../../build/d14-t04/b-review/PrepareChecks.py) · [实跑结果](../../../../build/d14-t04/b-review/native.log)
- **整改与验证要求**　以实际派生角色验证屏幕反射配对。用相同错误包走冷准备及完整热候选，确认两处均定位 `screenReflection`，失败期间旧代可继续出图，恢复正确配对后可提交。保留 DFG 和环境贴图合法共用同一 sampler 的正例。
- [x] A 已整改并自检
- A 修正与证据：冷准备和热候选都保留产品的完整派生角色，基础角色只用于选择材质与 IO。B 的两份原始错误包逐一走冷入口，并分别替换完整 345 角色候选中的一个成员。两处均报出 `screenReflection` 与 `environmentSampler` 的配对错误。旧代继续交付非零反射。两份正式正包可共享环境 sampler，恢复完整正确候选后新代正常提交。 [冷热实跑](../../../../build/d14-t04/a-correction-1/pairs.log)
- [x] B 已复核通过
- B 复核与证据：两份原始错配包在冷入口及各自的 345 角色完整热候选中均被准确拒绝，诊断指出 `screenReflection` 与所需的 `environmentSampler`。被拒时旧代继续交付置信度 0.541992 的红色反射，恢复正确候选后在票据 9871 接受第 2 代。 [B 冷热回放](../../../../build/d14-t04/b-recheck-1/pairs.log)

### CR-002 [P1] 近面裁剪的浮点相消会丢失视锥内的反射命中

- **位置**　`TraceReflection` 先计算到近面的距离，再用 FP32 的 `origin + distanceLimit * direction` 重建端点。端点的 `clip1.w` 舍入到零或负值时，整个可见线段在 DDA 开始前被丢弃。 [近面裁剪和退出条件](../../../../Shaders/ScreenSpace/ReflectionTrace.glsl#L57)
- **依据**　合法透视相机的反射须在近面和有效矩形内追踪。可重建且深度匹配的可见目标应提供命中。 [追踪规格](specs/screen-space-reflections/spec.md)
- **问题**　镜面中心在视深 1.5 m，旋转 22.5°，反向朝相机的射线命中视深约 1.28 m 的红色板。只把近面从 0.1 m 改为合法的 `1e-8` m，再恢复原值。中心 5×5 栅格的命中数依次为 **25、14、25**，目标覆盖一直为 1。仅给上述退出分支加颜色标记的私有 Shader 在中间一帧准确标出漏掉的 11 个像素。 [正式包像素](../../../../build/d14-t04/b-review/native.log) · [分支读回](../../../../build/d14-t04/b-review/clip.log)
- **整改与验证要求**　让实际裁剪到近面的端点保有可表示的正齐次深度。用上述几何核对小近面和普通近面的合法命中、覆盖与置信度，同时保留矩形外或真正越过近面的零贡献对照。
- [x] A 已整改并自检
- A 修正与证据：近面交点直接取相机近面 z，并以末端齐次 w 缩放屏幕位移及 Q/k 参数，沿有效像素步进。普通近面、`1e-8 m`、`1e-36 m` 及恢复普通近面时，中心 25 个样点全部命中，目标覆盖为 1，置信度与普通近面对照相同。近面移至 1.4 m 后镜面仍可见，已裁去的目标对应 25 个零 RGBA。 [原生 HDR 与覆盖](../../../../build/d14-t04/a-correction-1/near.log)
- [x] B 已复核通过
- B 复核与证据：实际裁剪端点使用投影近面深度，DDA 在同一缩放坐标中求步长与 Q/k。近面 0.1、`1e-8`、`1e-36` m 和恢复 0.1 m 均为 25/25 命中，与普通近面相比置信度最大差为零。近面移至 1.4 m 后目标失去覆盖，25 个样点 RGBA 全零。 [B 原生读回](../../../../build/d14-t04/b-recheck-1/near.log)

### CR-003 [P2] 反射历史未按实际生效的阴影质量判定兼容性

- **位置**　`PlanReflectionForView` 将阴影请求代写入反射兼容键；`SetShadowDiagnostic` 在切换诊断时也推进该代。 [兼容键](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L1571) · [诊断请求](../../../../Engine/Renderer/View.cpp#L554) · [前驱比较](../../../../Engine/Renderer/Paths/Forward.cpp#L337)
- **依据**　反射历史资格取决于导出点之前实际采用的生产配置，未接受的请求和仅诊断操作应保留最近普通结果。 [View 历史规格](specs/view-preparation/spec.md)
- **问题**　在有实际方向阴影且 High 正在追踪的 View，两次普通提交之间打开再关闭级联诊断，中途没有渲染。相机、路径、Shader 代、阴影组和有效配置均相同，阴影请求代从 1 增至 3。票据 9408 的回执变为 `Primed`、前驱 0，镜面丢失了本可从 9407 读取的一帧反射。 [回放输入](../../../../build/d14-t04/b-review/ReviewChecks.inc) · [票据记录](../../../../build/d14-t04/b-review/native.log)
- **整改与验证要求**　按导出点前实际生效的阴影配置判断反射历史。复验上述诊断往返后仍从原票据追踪，同时用真正改变普通颜色的 Hard→PCF 切换确认先建史再追踪。
- [x] A 已整改并自检
- A 修正与证据：历史按正常照明使用的滤波、实际边长和规划参数比较，诊断请求代仅供原有请求与回执核对。配置有变化时再比较实际灯组、级联分段和局部灯范围。级联诊断开关使请求代从 1 到 3，下一笔普通提交仍追踪原票据。未生效的分段或额度调整也可接续。Hard 切至 PCF 的首帧建史，后一帧从该笔新票据追踪。 [阴影票据与质量对照](../../../../build/d14-t04/a-correction-1/shadows.log)
- [x] B 已复核通过
- **B 首轮复核**　诊断开关往返后 9664 正确读取 9663，Hard→PCF 在 9666 建史、9667 追踪。无限远透视、单方向光、单级联下，连续移动相机 0.25 m，级联远端随接收范围从 3.73016 变为 3.98016 m，9715 正常读取 9714。回到原位后重复同一移动，同时把此单级联用不到的 `splitLambda` 从 0.5 改为 0.85。终点相机、实际逐层数据、内容代和 Shader 代都与纯移动的对照相同，9717 却报告 `Primed`、前驱 0，丢失了 9716 的合法历史。单独改回该参数时又能接续。首轮保留此项。 [原整改回放](../../../../build/d14-t04/b-recheck-1/shadows.log) · [单变量与组合对照](../../../../build/d14-t04/b-recheck-1/compound.log)
- **首轮整改要求**　核对设置变化对实际阴影质量的影响，允许相机自然改变接收范围。复验纯位姿、纯未用设置、两者同帧改变及真正更换滤波四种情况，读取紧邻普通票据和实际追踪 Pass。 [历史比较](../../../../Engine/Renderer/View.cpp#L24) · [级联划分](../../../../Engine/Renderer/Lighting/ShadowVolumes.cpp#L772)
- **A 第二轮修正与自检**　按实际层数、使用的层额度和采样距离判断设置变化。单级联允许相机改变接收远端。多级联用生产端同一算法，在前后各自的接收段上核对另一组权重产生的 FP32 边界。纯位姿、纯未用设置以及两者同帧改变均读取紧邻票据。Hard→PCF、收紧有效距离及改变实际内部分割时，首帧建史、次帧追踪。 [兼容判断](../../../../Engine/Renderer/View.cpp#L24) · [原生四组对照与扩展边界](../../../../build/d14-t04/a-correction-2/compound.log) · [诊断及闲置额度](../../../../build/d14-t04/a-correction-2/shadows.log)

- **B 第二轮复核，仍开放**　原单级联用例已修正。相机移动并改变未用权重时，9466 读取 9465。Hard→PCF、固定相机收紧有效距离、移动时改变实际内部分割均先建史，次帧才追踪。以下两个用例中，变化的设置确实改变了终点的普通光照，第一帧却仍使用原配对。 [原用例与正反对照](../../../../build/d14-t04/b-recheck-2/compound.log) · [诊断与闲置预算](../../../../build/d14-t04/b-recheck-2/shadows.log)
- **距离上限**　单级联、无限远透视，相机沿 Z 移动 0.25 m。50 m 上限下实际远端从 3.8125 增至 4.0625 m，纯移动正常追踪。回到原位再做同一移动，同时将上限改为 3.9375 m。新上限只在终点截短阴影，10022 却读取 10021 并执行一次追踪。固定终点、关闭 SSR，只切换距离，D32 逐像素相同，744 个像素的 HDR 至少一个 RGB 通道差值大于 0.01。遮挡处红通道从 0.00578308 变为 0.868164，再次使用短距离得到相同图像。 [复现输入](../../../../build/d14-t04/b-recheck-2/MovingShadowLimit.cpp) · [票据与读回](../../../../build/d14-t04/b-recheck-2/moving-limit.log)
- **层预算**　512×512 D32、单级联。8 MiB 下，起点只用一层方向阴影，移动到可见点光的终点后分配七层。回到原位再做同一移动，同时将预算降至 4 MiB。点光所需六个面无法整组分配，终点只用一层，10417 却读取 10416 并执行一次追踪。固定终点、关闭 SSR，只切换预算，D32 逐像素相同，868 个 HDR 像素越过相同的 0.01 阈值，阴影处红通道从 0.00578308 变为 0.404053。 [灯组准入](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp#L157) · [复现输入](../../../../build/d14-t04/b-recheck-2/MovingShadowBudget.cpp) · [票据与读回](../../../../build/d14-t04/b-recheck-2/moving-budget.log)
- **第二轮整改要求**　当时的 `Compatible` 将两帧已截短的远端、已分配的字节数与较小上限比较。在上述两例中，3.9375 m 恰好等于上限，1 MiB 也在两个预算以内，旧配对因此获准。应能识别同一位姿下新旧设置对接收范围或灯组准入的实际影响。两例变化的首帧均应为 `Primed`、前驱 0、追踪 Pass 为 0，次帧再读取刚导出的新对。纯位姿、未用设置、闲置预算及不改变 FP32 分段的微调仍应接续原票据。 [第二轮比较分支](../../../../build/d14-t04/a-correction-3/reviewed/Engine/Renderer/View.cpp#L36) · [第二轮历史数据来源](../../../../build/d14-t04/a-correction-3/reviewed/Engine/Renderer/Draw/StaticDraw.cpp#L1578) · [透明前生产者规格](specs/view-preparation/spec.md#scenario-change-only-a-producer-upstream-of-the-reflection-export)
- **A 第三轮修正与自检**　历史保存接受帧的阴影请求、设备额度、视锥侧界与体积出口范围。设置变化时，先在当前位姿用生产规划器试算旧设置并比较实际灯组、级联、投影和投射物。若两套设置在终点等价，再于旧位姿核对。两组反例现在均首帧建史、前驱及追踪 Pass 为零，下一帧只读新对。反向移动并放宽设置也能识别旧位姿上生效的变化。距离恰等于自然远端、两个预算均能容纳七层、单级联未用权重以及 FP32 分段相同的微调均接续原票据。 [位姿与历史比较](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L331) · [只读灯组规划](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp#L466) · [距离及 HDR/D32](../../../../build/d14-t04/a-correction-3/moving-limit.log) · [预算及 HDR/D32](../../../../build/d14-t04/a-correction-3/moving-budget.log) · [原级联对照](../../../../build/d14-t04/a-correction-3/compound.log)

- **B 第三轮复核，原两例通过**　相机移动且距离上限首次生效时，9829 建史，9830 读取 9829。移动且预算排除点光六面时，10700 建史，10701 读取 10700。两组首帧均导出两项、前驱及追踪 Pass 均为 0。反向放宽上限也正确重建。距离恰等于自然远端、预算仍能容纳七层，以及仅由位姿引起的 0→6→0 层可见性变化均保留前驱。 [距离回放](../../../../build/d14-t04/b-recheck-3/moving-limit.log) · [预算和可见性回放](../../../../build/d14-t04/b-recheck-3/moving-budget.log)
- **第三轮复核时仍开放的点光用例**　固定相机、点光、两个投射物和 512×512 的六面影图。将阴影距离从 1.125 m 改为 1.125000001 m，两次提交给 Shader 的近远面均为 0.0010986328125 m 和 1.125 m。六面的查询矩阵、写入偏移、接收偏移和投射物列表均相同。9795 却报告 `Primed`、前驱 0、追踪 Pass 为 0，9796 才恢复追踪。固定同一场景并关闭 SSR 后，331,884 个 HDR 像素及对应主 D32、六个阴影面共 1,572,864 个 D32 样点全部相同。再将距离缩短到 0.55 m，868 个 HDR 像素至少一个通道改变超过 0.01，此时 9797 建史、9798 追踪符合预期。 [复现代码](../../../../build/d14-t04/b-recheck-3/PointRangePrecision.cpp) · [实际票据和像素](../../../../build/d14-t04/b-recheck-3/point-precision.log)
- **第三轮原因与整改要求**　`SameShadowSamplingAt` 对灯组的 `views` 使用整体相等比较，`LocalShadowPlan` 会连同 `LocalShadowVolume` 的双精度近远面一起比较。查询行以 FP32 交付这两个距离，写深度程序使用从它们算出的投影和偏移，本例两组交付值均相同。请保留位置、灯组、投射物、读写投影和偏移的有效变化，按受光与写深度程序实际消费的值判断历史资格。上述相近距离切换首帧应继续 `Traced`，读取紧邻普通票据并执行一次追踪。0.55 m 及上轮两项有效质量切换仍应先建史。 [第三轮灯组比较](../../../../build/d14-t04/a-correction-4/reviewed/Engine/Renderer/Lighting/ShadowPlan.cpp#L507) · [局部体积](../../../../Engine/Renderer/Lighting/ShadowPlan.hpp#L163) · [查询行编码](../../../../build/d14-t04/a-correction-4/reviewed/Engine/Renderer/Draw/StaticDraw.cpp#L1799)
- **A 第四轮修正与自检**　普通受光、阴影深度绘制与历史试算共用逐层编码。比较覆盖三段原点、查询矩阵、近远面、级联与接收偏移，有投射物的层还比较实际写入矩阵的齐次 Z。灯、子视图及投射物身份独立核对。B 的 1.125→1.125000001 m 点光首帧现在执行一次追踪并读取紧邻票据，0.55 m 仍先建史。另在同一 2560 字节查询缓冲下，实测写入偏移只变一个 FP32 间隔和仅增加一个投射物两种情况，均先建史、次帧读取新对。单面聚光及上轮的移动距离、层预算对照也通过。 [共用编码](../../../../Engine/Renderer/Lighting/ShadowSampling.cpp#L37) · [灯组比较](../../../../Engine/Renderer/Lighting/ShadowSampling.cpp#L110) · [点光与原生读回](../../../../build/d14-t04/a-correction-4/point-precision.log) · [聚光回执](../../../../build/d14-t04/a-correction-4/spot-precision.log)

- **B 第四轮复核通过**　固定相机与点光，距离从 1.125 改到 1.125000001 m 时，9600 读取 9599，执行一次追踪。关闭 SSR 后全部 331,884 个普通 HDR 像素及对应主 D32、六面共 1,572,864 个阴影深度样点一致。真正缩短到 0.55 m 后 868 个 HDR 像素改变超过 0.01，9602 先建史，9603 再读取新对。单面聚光也分别通过等价距离接续和有效距离重建。 [点光读回](../../../../build/d14-t04/b-recheck-4/point-precision.log) · [聚光票据](../../../../build/d14-t04/b-recheck-4/spot-precision.log)
- **查询相同的三种情况**　两次查询缓冲的 2,560 字节完全一致。有投射物时，写深度矩阵的 Z 偏移只改变一个 FP32 间隔，9605 建史、9606 追踪。仅投射物从 2 项增到 3 项时，9616 建史、9617 追踪。B 用同一对偏移值另测空影图，六面均无投射物和深度绘制批次，9619 继续读取 9618，导出两项并执行一次追踪。移动时收紧与放宽距离或预算、闲置预算、级联与诊断对照也通过。 [有投射物](../../../../build/d14-t04/b-recheck-4/point-precision.log) · [无投射物](../../../../build/d14-t04/b-recheck-4/empty-point.log) · [移动距离](../../../../build/d14-t04/b-recheck-4/moving-limit.log) · [移动预算](../../../../build/d14-t04/b-recheck-4/moving-budget.log)

### CR-004 [P2] 固定附件上限下，View 每隔一帧重复建立无法消费的历史

- **位置**　`FinishView` 只在已有可追踪前驱时核算完整追踪附件。容量退回的普通提交释放旧对，下一帧又按只捕获历史的较小计划准入。 [追踪预算](../../../../Engine/Renderer/Paths/Forward.cpp#L1574) · [建史入口](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L1568) · [普通提交释放旧对](../../../../Engine/Renderer/View.cpp#L1148)
- **依据**　可选效果因容量拒绝时要能稳定交付中性光照和具体原因，并在限制解除后重新建立可用配对。 [View 准入与恢复](specs/view-preparation/spec.md)
- **问题**　已预热的 High 离屏路从 192×128 放大到 1920×1400，使用正式的 128 MiB 单 View 附件上限，保持场景、画布与预算不变。连续六笔普通提交 9413–9418 在 `Primed` 与 `Capacity/AttachmentCapacity` 之间交替，六帧均未执行追踪，却捕获并释放了三对历史。缩回 192×128 后，9419 建史，9420 开始追踪。 [逐帧回执与出口](../../../../build/d14-t04/b-review/native.log)
- **整改与验证要求**　对同一布局和绘制配方下可确定的硬上限，持续给出容量退路并裁剪无用捕获。限制解除时按该路的新正常提交建史，再读取它。复核连续票据、两项导出、追踪 Pass 和另一 View 的独立状态。
- [x] A 已整改并自检
- A 修正与证据：建史准入按当前 View 的路径、布局、实际绘制及已准入 AO/接触组合预核完整追踪附件成本。冷帧只声明实际捕获。正式 128 MiB 上限下，1920×1400 离屏路连续六笔普通提交均为 `AttachmentCapacity`，历史导出与追踪 Pass 均为零。同期主路逐帧接续自己的票据。缩回 192×128 后先交付两项导出，再从该票据追踪。双向动态瞬态容量重试也已回放。 [固定上限](../../../../build/d14-t04/a-correction-1/capacity.log) · [动态重试](../../../../build/d14-t04/a-correction-1/pressure.log)
- [x] B 已复核通过
- B 复核与证据：在 128 MiB 固定单路附件上限下，1920×1400 离屏路连续六笔 9634–9639 均为 `AttachmentCapacity`，配对导出及追踪 Pass 数均为 0；同票据主路继续追踪自己的前驱。缩至 192×128 后 9640 同时导出 HDR/D32，9641 才读取该对。 [B 固定容量回放](../../../../build/d14-t04/b-recheck-1/capacity.log)

### CR-005 [P2] 已经显示测试图时，面板仍把当前 SSR 标为等待

- **位置**　`DrawReflections` 仅从 `CurrentScenePreview` 取当前原因。测试图的显示色没有 `RenderedScene`，该查询会持续返回空。 [SSR 面板](../../../../Editor/Panels/Workspace.cpp#L211) · [当前场景查询](../../../../Engine/Renderer/View.cpp#L743) · [测试图入口](../../../../Runtime/Frame.cpp#L1821)
- **依据**　面板须区分当前请求、当前准备或不支持原因及最近正常回执，诊断画面的原因应可见。 [编辑器规格](specs/editor-viewport-output/spec.md)
- **问题**　只有透视相机、没有几何或天空的场景请求 High。测试图已接受，View 状态正常。真实面板仍持续显示 `Current SSR: Awaiting current view`。此时已有明确的测试图和无 SSR 消费者结论；面板的历史行 `Accepted SSR: Unconfirmed` 则是正确的。 [面板实际文本](../../../../build/d14-t04/b-review/panel.log)
- **整改与验证要求**　以该 View 当前已显示的内容或已知准备原因说明 SSR 状态。对比尚在等待的首帧和已接受的测试图，保留独立的最近普通票据或未确认提示，打开面板不引入反射工作。
- [x] A 已整改并自检
- A 修正与证据：面板先使用匹配场景回执。正在准备时显示 View 提供的具体原因，已接受测试图时显示 `Test pattern has no reflection consumer`。空几何场景首帧显示等待接受输出，测试图接受后该提示转为无反射消费者。请求维持 High，两次历史行均为 Unconfirmed，图中没有反射追踪。 [实际 ImGui 文本](../../../../build/d14-t04/a-correction-1/panel.log)
- [x] B 已复核通过
- B 复核与证据：空场景请求 High，实际 ImGui 文本从首帧的等待接受输出变为 `Test pattern has no reflection consumer`。两阶段最近普通回执均保持 `Unconfirmed`，没有历史或追踪 Pass。 [B 面板文本](../../../../build/d14-t04/b-recheck-1/panel.log)

### CR-006 [P2] 在 Direct Lighting 切换 SSR 会重传无人读取的 View 常量

- **位置**　`PrepareViewRow` 依据请求档位计算 `reflectionLodOffset` 并据此判脏，之后 `PlanReflectionForView` 才判定有无消费者。 [LOD 常量](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L664) · [上传判定](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L704)
- **依据**　Direct Lighting 没有独立 SSR 消费者，专属上传应随需求裁剪。 [View 裁剪合同](specs/view-preparation/spec.md)
- **问题**　在相机、布局和画面均固定的 Direct Lighting 下，预热后三个帧槽的 View 行都已就绪。只将 Off 切到 High，票据 11–13 各新增一次 192 B 的存活 View 上传，回执均为 `NoConsumer`，没有历史或追踪；切回 Off，票据 17–19 又各上传一次。前后稳定帧的对应写入数为零。 [图中存活的写入](../../../../build/d14-t04/b-review/idle.log)
- **整改与验证要求**　让无消费者时的 SSR 请求变化不单独使共享 View 行变脏，同时保证真正追踪时取得当前投影和有效栅格的 LOD。复验上述往返以及启用透视 Physical Lighting 后的有效粗糙度取样。
- [x] A 已整改并自检
- A 修正与证据：反射输入计划先于共享 View 行编码。无合格追踪读者时沿用槽内 LOD 字段，真正追踪时按当前投影和有效矩形计算。Direct Lighting 三槽预热后，切到 High 与切回 Off 各连续六笔提交均为零次 192 B View 行上传。透视 Physical Lighting 在 p=0.65 的普通与宽视场下，原生反射符合独立参考的约 2.75 与 1.80 LOD。 [上传计数与能量读回](../../../../build/d14-t04/a-correction-1/idle.log)
- [x] B 已复核通过
- B 复核与证据：三槽预热后，Direct Lighting 切至 High 及切回 Off 各连续六笔提交，均为零次 192 B View 行上传。随后在透视 Physical Lighting 对 p=0.65 的镜面读回 HDR，普通与宽视场下分别符合 2.75458、1.79509 LOD 的参考值。 [B 上传计数与像素](../../../../build/d14-t04/b-recheck-1/idle.log)

### CR-007 [P2] 持续被拒的冷包使普通帧反复报告建史成功

- **位置**　`PlanReflectionForView` 在没有前驱时先记为 `Primed`。追踪颜色角色只在已有控制量时才加入需求；中性提交清除旧对，下一帧的需求因此缺少该角色，`AdvanceShaders` 随即移除其已知拒绝记录。 [建史入口](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L1570) · [角色需求](../../../../Engine/Renderer/Draw/StaticDraw.cpp#L2144) · [失败记录清理](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp#L1273)
- **依据**　SSR 角色不可用时，普通帧应交付中性照明并说明原因，限制解除后从新配对恢复追踪。 [View 可恢复拒绝规格](specs/view-preparation/spec.md#scenario-keep-ordinary-lighting-usable-during-a-recoverable-reflection-rejection)
- **问题**　B 在私有包目录只替换 `StaticForwardIblSsr`，使用 CR-001 的原始错误 sampler 包。High 请求、场景、栅格和活动 Shader 第 1 代均固定。869 首次明确报告 `ShaderUnavailable`。相同错包仍在时，870、872、874 又报告 `Primed` 并各导出两项历史，871、873、875 再次报同一拒绝。整段均无追踪。只恢复正确包后，876 建史，877 才追踪 876。持续拒绝期间，面板回执与捕获工作隔帧变动。 [独立原生回放](../../../../build/d14-t04/b-recheck-1/rejected.log)
- **整改与验证要求**　同一角色已确认不可用且条件未变时，后续普通提交应持续带有具体拒绝原因，停止无用历史捕获。保留发现角色恢复的途径。用同一错包保持数帧，再恢复正包，检查接受状态、实际出口数、追踪 Pass 和前驱票据；兼容的可用旧代仍按原有热候选合同出图。
- [x] A 已整改并自检
- **A 修正与自检**　建史候选持续登记该路实际受光组合所需的 SSR 角色，当前组合通过程序准入才可导出配对。冷包拒绝保留实际路径和首因，文件重写或限频重读可在同代恢复；原生额度耗尽时继续交付已知拒绝。B 的原始错包在首次确认后再连续八笔普通提交均为 `ShaderUnavailable`，历史导出、追踪 Pass 和前驱均为零。直接换回正包后首笔建史、下一笔读取它。保留文件时间的替换、AO 与 SSR 两个方向的独立退路，以及坏热候选期间旧代出图也已验证。 [逐帧回执](../../../../build/d14-t04/a-correction-2/rejected.log) · [同时间戳恢复](../../../../build/d14-t04/a-correction-2/preserved-time.log) · [联合角色拒绝](../../../../build/d14-t04/a-correction-2/ao-rejected.log) · [AO 单独拒绝](../../../../build/d14-t04/a-correction-2/ao-fallback.log) · [旧代可见像素](../../../../build/d14-t04/a-correction-2/pairs.log)
- [x] B 已复核通过
- **B 第二轮复核与证据**　原错包下，连续普通票据 857–865 均为 `ShaderUnavailable`，前驱、历史导出和追踪 Pass 均为 0。恢复正包后，同代票据 866 导出 HDR/D32，867 才追踪 866。保留写入时间和包长度的独立替换经过 72 笔稳定拒绝后也在同代恢复。 [持续拒绝与恢复](../../../../build/d14-t04/b-recheck-2/rejected.log) · [同时间戳替换](../../../../build/d14-t04/b-recheck-2/preserved-time.log)
- **组合与热候选**　AO+SSR 颜色包被拒时 AO 持续工作。单独拒绝 AO 时，SSR 接续实际不含 AO 的普通颜色，AO 恢复后 9716 建立新对，9717 才读取。Forward 与 Forward+ 的完整热候选分别拒绝两份错包，旧代仍输出置信度 0.541992 的反射，正确候选在票据 9892 发布第 2 代。 [联合角色](../../../../build/d14-t04/b-recheck-2/ao-rejected.log) · [AO 独立退路](../../../../build/d14-t04/b-recheck-2/ao-fallback.log) · [冷热准入](../../../../build/d14-t04/b-recheck-2/pairs.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Editor 的 Workspace、EditorSession、SceneDocument 声明和读写 | 面板发意图，Session 按 View/Scene 应用，v1 保存冻结请求 | 核对 Off 省略、非法候选整体拒绝及已接受票据查询 | 本次补明当前场景、准备状态、测试图和最近普通回执各自的来源 | 本轮已核对 |
| View、ViewPreparation、Forward 公共接口及 Runtime/Frame | View 持有配对及该帧的阴影请求、设备额度和接收范围，Runtime 在接受普通输出时发布 | 核对相机与内容代前提、实际采样可空的含义及同票据多 View | 补明同策略下的可见性变化、同位姿查询行的初步比较和完整规划各自负责的判断 | CR-003 已签回 |
| Lighting/ShadowPlan 的实现与声明 | 正式规划分配逻辑层，只读试算复用灯组选择与拟合 | 补明可见灯下标、视锥和体积出口对应同一位姿，临时列表分配失败时仍可用正式计划 | 按灯身份、子视图和投射物比较，交付精度由共用编码处理 | CR-003 已签回 |
| Lighting/ShadowSampling 的实现及声明 | 同一编码供普通受光、写深度和历史比较使用 | 补明有效边长、同一冻结场景的投射物下标及编码失败的返回值 | 核对级联矩阵的坐标约定、组首行与逐层字段、空层的写偏移处理 | 已签收 |
| Lighting/ShadowVolumes 的实现及声明 | 在接收段上划分级联并交付 FP32 端点与过渡带 | 补正透视与正交近平面的前提，标明传入的远端已受阴影距离约束 | 核对生产与历史比较共用舍入后的分段，末级以自身远端结束 | 已核对 |
| StaticDraw、StaticGpu、Forward、ScreenInputs、SurfacePreview 的实现及声明 | 准备 Draw 与绑定，声明有效表面、精确 D32、追踪、过滤和显示 | 核对布局可用层数与实际分配数、建史与读史各自的条件 | 核对点光的 FP32 查询行、六面写入投影，以及阴影输入随正常颜色发布的时机 | 已核对，作为 CR-003 的交付精度依据 |
| ForwardShaderKeys、ForwardShaderPreparation、Compiler、ProductVariants、Reload、ReflectionPrograms、Engine CMake 及五份接口/产品 JSON | 产品目录和构建规则派生反射角色，冷热入口消费同一 ABI | 核对完整派生角色的 sampler 配对、磁盘拒绝与内存热候选的寿命 | 补明文件写入时间及单调时钟各自何时允许重读，已知拒绝持续到实际重试 | CR-007 已核对 |
| ReflectionTrace 公共实现与两个入口、ReflectionGaussian、OpaqueLighting、Forward/Deferred 受光入口 | 从当前表面追踪，重投影到历史画布，输出预乘辐亮度和权重 | 核对局部/画布像素、米制视深、基础级命中门和四通道过滤 | 本次补明屏幕比例 t、步进参数 u、端点 w 及齐次深度区间的关系 | 本轮已核对 |

## 本轮验收与留存

- **代码结论**　B 已签收第四轮注释后的工作区版本。CR-001 至 CR-007 全部关闭，本轮没有新增正式问题。
- **首审注释**　B 核对 39 个本包第一方输入，在 22 个文件补充说明；两个追踪角色、Gaussian 和三条路径 SSR 颜色角色的 SPIR-V 与首审交接产品逐字节相同。 [首审输入身份](../../../../build/d14-t04/b-review/evidence.json) · [首审载荷对照](../../../../build/d14-t04/b-review/annotated/modules.log)
- **首审实跑**　Windows x64/MSVC Release，Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0，驱动 32.0.101.6129。 [主回放](../../../../build/d14-t04/b-review/native.log) · [近面分支](../../../../build/d14-t04/b-review/clip.log) · [面板](../../../../build/d14-t04/b-review/panel.log) · [上传](../../../../build/d14-t04/b-review/idle.log)
- **A 首轮整改**　六项均已完成本地自检。Debug 与 Release 正式构建并隐藏启动，Release 在 Intel OpenGL 4.6 上运行六组定向回放和三路径、双路动态容量两组相邻回归，均通过。 [实施清单与运行边界](tasks.md#a-correction-1) · [本轮输入与运行回执](../../../../build/d14-t04/a-correction-1/handoff.json)
- **B 首轮复核实跑与范围**　同一 Intel OpenGL 4.6 设备上，使用与整改清单匹配的 Release 可执行文件，独立重放六个原用例，均通过。B 另以相同正式库和观察对象运行两组对照，分别读取单级联下的实际阴影层和前驱，以及冷包持续被拒和恢复时的普通票据、配对出口及追踪 Pass。补充程序的退出码表示完成观测，观察值与规格的差异见 CR-003、007。Debug 构建与启动、三路径常规像素、双向动态容量沿用 A 对应版本的记录。 [六组复跑](../../../../build/d14-t04/b-recheck-1/runs.json) · [补充用例](../../../../build/d14-t04/b-recheck-1/Adjacent.inc) · [回放入口](../../../../build/d14-t04/b-recheck-1/RunAdjacent.ps1) · [补充回执](../../../../build/d14-t04/b-recheck-1/adjacent-runs.json)
- **首轮复核注释**　B 调整五个第一方文件的注释，说明内容与该轮实际分支对应。去除独立注释行和空行后，39 个交审输入与 A 首轮回交版本一致。注释后的两份追踪 Shader 以正式编译器重建，SPIR-V 与 A 的 Release 产品逐字节相同。 [首轮复核输入](../../../../build/d14-t04/b-recheck-1/evidence.json) · [Shader 对照](../../../../build/d14-t04/b-recheck-1/annotated/modules.log)
- **A 第二轮整改**　Debug、Release 正式构建与隐藏启动通过。最终 Release 在同一 Intel OpenGL 4.6 设备上完成十组回放，含两项开放问题、AO 组合、热候选、三路径及两路容量。 [实施与验证记录](tasks.md#a-correction-2) · [输入与回执](../../../../build/d14-t04/a-correction-2/handoff.json)
- **B 第二轮实跑与范围**　Windows x64/MSVC Release，Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0，驱动 32.0.101.6129。独立运行阴影、冷包恢复、AO 组合及冷热角色七组既有回放，全部通过。另用同一批正式库、Shader 包及观察对象构建两组终点对照，均在完成票据和 HDR/D32 检查后以码 2 退出，表明生效的质量切换仍错误追踪旧对。Debug/Release 正式构建和隐藏启动、三路径常规回放、固定及动态容量沿用核过身份的 A 记录。组合压力与成本属于 D14-T05。 [七组回放](../../../../build/d14-t04/b-recheck-2/runs.json) · [距离回执](../../../../build/d14-t04/b-recheck-2/moving-limit-receipt.json) · [预算回执](../../../../build/d14-t04/b-recheck-2/moving-budget-receipt.json)
- **第二轮复核注释**　B 核对本轮修订的 10 个第一方文件及直接消费者，在 View 的声明与实现、StaticDraw、ForwardShaderPreparation 和 ShadowVolumes 声明共 5 个文件完善注释。排除独立注释与空行后，41 个代码与声明输入与 A 回交时一致。下轮随 CR-003 复核最终的数据合同。 [注释文件与输入身份](../../../../build/d14-t04/b-recheck-2/evidence.json) · [对应任务记录](tasks.md#b-recheck-2)
- **A 第三轮整改**　Debug、Release 正式构建及隐藏启动通过。六组 Release/OpenGL 回放覆盖两组新反例、原级联及诊断对照、三路径、双 View 与失败前缀。仅 CR-003 等待 B 复核。 [第三轮实施与验收记录](tasks.md#a-correction-3) · [输入与运行回执](../../../../build/d14-t04/a-correction-3/handoff.json)
- **B 第三轮实跑与范围**　Windows x64/MSVC Release，Intel RaptorLake-S Mobile Graphics，OpenGL 4.6.0，驱动 32.0.101.6129。在独立目录用本轮正式库及 Shader 包运行距离、预算、级联、诊断、双 View 与失败前缀、三条受光路径六组回放，全部通过。点光精度用例在票据、投射物、投影和原生读回检查完成后以码 2 退出，记录了 CR-003 的剩余行为。Debug/Release 正式构建与隐藏启动沿用 A 本轮记录。CR-007 冷包与热候选沿用第二轮 B 的签回，组合成本归 D14-T05。 [六组回放](../../../../build/d14-t04/b-recheck-3/runs.json) · [点光回执](../../../../build/d14-t04/b-recheck-3/point-precision-receipt.json)
- **第三轮复核注释**　B 核对本轮 9 个改动的第一方文件及直接消费者，在 ShadowPlan 和 ViewPreparation 的声明与实现共 4 个文件完善注释。排除独立注释与空行后，43 个第一方输入均与 A 回交版本一致。下轮随 CR-003 核对最终的比较语义。 [输入与注释清单](../../../../build/d14-t04/b-recheck-3/evidence.json) · [对应任务记录](tasks.md#b-recheck-3)
- **A 第四轮整改**　六组 Release/OpenGL 阴影回放与 Debug、Release 两套正式构建和隐藏启动通过。CR-003 待 B 对最终代码与注释复核。 [本轮实施与验证边界](tasks.md#a-correction-4) · [输入与回执](../../../../build/d14-t04/a-correction-4/handoff.json)
- **B 第四轮实跑与签收**　Windows x64/MSVC Release、Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0，驱动 32.0.101.6129。B 独立运行六组既有回放，并以同一正式库和 Shader 包运行无投射物的补充用例，七组均通过。正式 Debug/Release 构建与隐藏启动复用 A 第四轮证据。三路径和双 View 失败前缀复用 B 第三轮，冷热包恢复复用 B 第二轮。组合成本属于 D14-T05。 [六组回执](../../../../build/d14-t04/b-recheck-4/runs.json) · [空层回执](../../../../build/d14-t04/b-recheck-4/receipt-empty-point.json)
- **最终注释结论**　B 核对第四轮改动的 7 个第一方文件，在 ShadowSampling 声明与实现、StaticDraw 实现共 3 个文件补充注释。45 个代码与声明输入的非注释内容与 A 回交时一致，接口、流程与失败状态均已核对。 [签收清单](../../../../build/d14-t04/b-recheck-4/signed-inputs.json)
- **A 最终验证与归档**　5.5 已由 B 签收。6.1 最终原生验证及 6.2 规格同步与归档待 A 执行，当前问题单保留至归档完成。 [任务记录](tasks.md#b-recheck-4)
