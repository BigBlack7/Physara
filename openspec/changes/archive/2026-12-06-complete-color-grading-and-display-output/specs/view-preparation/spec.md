# Spec Delta

## MODIFIED Requirements

### Requirement: Resolve the supported configuration for each opaque strategy

View 准备 SHALL 依据当前路径、预览、单样本 profile 及实际图资源用途解析可运行配置。Forward、Forward+ 和 Deferred 的 Physical Lighting SHALL 在满足设备及布局条件时正式提供以下单样本组合，并经同一显示合同交付。

| 实际不透明路径 | None | FXAA | TAA |
| --- | --- | --- | --- |
| Forward | 单样本 | 单样本 | 单样本 1:1 |
| Forward+ | 单样本 | 单样本 | 单样本 1:1 |
| Deferred | 单样本 | 单样本 | 单样本 1:1 |

None SHALL 旁路两个 AA 阶段。FXAA SHALL 在当前渲染栅格应用一次显示后过滤。1:1 TAA SHALL 在 HDR 域以当前渲染栅格解析一次，并直接沿镜头和显示变换进入后续需要的空间缩放。Direct Lighting SHALL 在三路径沿用 LinearClamp/None，保留合法 AA 请求。材质预览、测试图及实际阴影诊断 SHALL 保留各自的输出语义和适用提示，受光策略的请求继续有效。显式组合 Deferred 受光与有效阴影诊断的单个输出请求 SHALL 按现有不兼容合同拒绝。

当前基线 SHALL 只承诺单样本。Deferred+MSAA 的能力 SHALL 为 false。有限和无限远透视及正交的常规物理渲染 SHALL 依据各自的投影合同准入 TAA。屏幕 AO 和反射各自关闭时 SHALL 分别提供单位可见性与零反射权重；获准的透视 Physical Lighting 可独立于 AA 消费其反射输入。材质 AO 和已有环境照明仍按受光合同消费。设备格式、深度读取、附件范围或预算等无法满足候选的实际需求时 SHALL 报告被拒的配置及原因，保留合法请求。路径切换 SHALL 保留兼容的 AA 设置，无法支持的组合 SHALL 有明确失败结果。

#### Scenario: Resolve the actual AA for the selected lighting preview

- **WHEN** 保有 FXAA 请求的 View 在三策略的 Physical Lighting 下切换，再进入 Direct Lighting 或独立诊断输出并返回物理预览
- **THEN** 各物理帧实际交付 FXAA，Direct Lighting 和诊断按各自显示合同报告实际 None，合法的 FXAA 请求保留。独立诊断的回执未确认新的受光路径

#### Scenario: Expose the single-sample profile and a concrete compatibility failure

- **WHEN** 检查当前策略的能力，同时一个带合法 None 或 FXAA 请求的 View 的 Deferred 候选超出附件能力而同输入的 Forward 仍可执行
- **THEN** 当前基线显示 Deferred+MSAA 不支持。Deferred 候选报告对应的附件限制，合法路径与 AA 请求可读取，已接受的 Forward 状态和真实画质可从自己的正常帧确认

#### Scenario: Accept every path and AA combination at independent resolutions

- **WHEN** 使用同一场景、相机、物理显示 profile 和适用画质，主 View 逐一请求九种合法组合，固定显示布局并使用不同的渲染布局
- **THEN** 每项组合均取得实际正常输出及相应的有效路径、AA、单样本和两套布局。None 无 AA 阶段，FXAA 仅使用实际已调色颜色，TAA 具有匹配的稳定 HDR、采样深度和时域回执。图的实际阶段及尺寸与报告一致

### Requirement: Prepare and confirm an opaque strategy per view

主 View 和显式离屏 View SHALL 持有独立的 Forward、Forward+ 或 Deferred 请求，缺省 Forward。候选和原有效策略 SHALL 各自按当前输入解析路径、预览及显示配置。路径编辑 SHALL 保留同一 Scene、创作状态及兼容的驻留数据。每个 View SHALL 分别公开最新请求、当前 Scene 最近确认的有效路径和当前请求的准备状态。首次匹配的受光计划接受前，有效路径 SHALL 为空。

候选计划 SHALL 对应当前 View、Scene、路径请求代，以及本轮相机、布局、实际画质、调色设置与冻结的 Shader 代。图声明前，所需表面与颜色角色、Shader/Pipeline、绑定配方、附件、相应调色 LUT 和上传需求 SHALL 作为同一个可执行计划就绪。缺项或瞬时额度未就绪 SHALL 报告 Pending。实际拒绝 SHALL 报告 Failed 和可定位原因。被取代或退役请求的完成、失败或取消 SHALL 无法修改当前请求的状态或确认其路径。相同路径的重复请求 SHALL 保持幂等。

当最新请求 Pending 或 Failed，原有效策略仍能满足当前输入时，该 View SHALL 继续正常绘制该策略。新帧 SHALL 使用当前相机、布局、Scene 内容及画质，确认实际执行的计划并继续呈现最新路径请求及原因。原有效策略也无法准备时 SHALL 使用仍有读取资格的先前输出或现有占位。当当前请求已就绪而原有效策略不再适合输入时，该请求仍 SHALL 有资格独立取得本轮工作。构图和 Draw SHALL 消费完整封存计划，使用帧前准备的对象。

就绪候选 SHALL 从帧边界进入正常图。只有当前候选实际用于匹配且有效的正常提交时，View 才 SHALL 一起确认有效路径、实际 AA 与显示配置、颜色及配对深度、生产相机和布局、实际阶段与 Shader 代及提交身份。主视口 SHALL 满足正常图的实际采样条件，显式离屏 View SHALL 有自己本轮匹配的输出回执。候选失配、被裁剪、取消、执行失败或只得到安全 UI 旧图读取时，原有效记录 SHALL 保持，直至匹配的正常输出被接受。测试图、材质预览和实际诊断着色的提交 SHALL 遵循各自的输出合同，保持受光计划确认状态独立。

已接受场景的统计快照及延迟 GPU 计时 SHALL 保有对应票据实际接受的策略和 View/Scene 身份。新的请求、待选方案及后台完成结果 SHALL 与已接受票据的事实独立。

#### Scenario: Activate a ready strategy at a frame boundary for either supported AA mode

- **WHEN** 同一静态场景的 Physical Lighting View 分别在 None 和 FXAA 配置下从 Forward 请求 Forward+，所需计划在帧边界就绪
- **THEN** 下一次匹配的正常接受记录对应实际执行的 Forward+ 计划、原 AA 请求及实际 Shader 代和票据。Scene、同版本的几何与材质驻留和编辑状态继续可用

#### Scenario: Switch the opaque strategy while keeping an HDR TAA request

- **WHEN** 同一 Physical Lighting View 保持 TAA 请求，从 Forward 经 Forward+ 切换至 Deferred，各候选在匹配的正常帧接受
- **THEN** 每次有效路径切换与该次真实 TAA 解析、稳定 HDR 和配对深度及票据一起确认。旧路径的不兼容时域对从新路径的取样资格中移除，资源仍依真实读者寿命保活

#### Scenario: Continue the effective strategy while the requested one is pending or failed

- **WHEN** 已接受 Forward 的 View 请求 Forward+，候选先等待实际需要的 Pipeline，之后发生可定位的编译失败，期间用户移动相机
- **THEN** 可执行的 Forward 继续提交使用新相机的正常帧，路径仍为 Forward。状态依次报告待选请求 Pending 和 Failed 及相关原因。修复后只有匹配的有效 Forward+ 输出才确认切换

#### Scenario: Preserve the last usable output while the new plan is pending or failed

- **WHEN** 最新路径还在准备或已被拒绝，原有效策略也无法满足当前布局或资源需求
- **THEN** 状态说明当前拒绝或等待原因，仍可读的旧结果保留其原有身份。首次尚无可读颜色时使用现有占位，有效路径仍待确认

#### Scenario: Ignore a superseded switch result

- **WHEN** 一个 View 从已接受的 Forward 请求 Forward+，随后在候选完成前回到 Forward，之后发起新的 Forward+ 请求
- **THEN** 首个 Forward+ 的完成或错误无法发布或覆盖当前请求状态。复用的结果在匹配最新输入后才有资格为新请求服务

#### Scenario: Confirm the selected plan only after actual normal use

- **WHEN** 候选达到帧前就绪，但可见主视口没有采样本轮颜色，或该图只交付了失败工作的保活票据或安全 UI
- **THEN** 有效路径、接受输出和对应票据仍由上次正常记录证明。之后只有满足当前输入和实际消费条件的渲染可以发布新路径

#### Scenario: Resolve independent plans from the same scene frame

- **WHEN** 主 View 与离屏 View 各自在当前相机、布局和画质下请求另一条路径，其中一路先达到正常接受条件
- **THEN** 该路独立确认实际路径和输出，仍在准备的一路继续使用自己的可执行策略。后到计时显示原提交记录的路径

#### Scenario: Continue the effective view and another view after deferred preparation fails

- **WHEN** 主 View 已接受一条前向策略并请求 Deferred，其实际所需表面或屏幕颜色角色先等待准备额度，随后被拒绝，另一路仍有可执行的独立计划
- **THEN** 主 View 分别报告 Deferred 的等待和具体失败原因，兼容的原策略按当前输入继续正常交付，另一 View 按自身准备和导出独立确认。恢复合法输入后，主 View 只在实际提交匹配的 Deferred 结果时确认切换

#### Scenario: Resolve a ready forward request when the previous deferred layout no longer fits

- **WHEN** 一个已确认 Deferred 的 View 请求 Forward，同时新布局超出该 View 的 Deferred 附件预算而仍满足 Forward
- **THEN** 旧策略的独占限制只影响旧策略，已就绪的 Forward 可以使用新布局正常提交。有效路径、生产身份和历史资格由该帧真实回执确认

## ADDED Requirements

### Requirement: Admit and confirm color grading independently for each view

每个 View SHALL 保存独立的类型化调色请求。无量纲的 `temperature`（色温）和 `tint`（色偏）各为 [-1, 1]，默认 0。无量纲的 `contrast`（对比度）为 [0.5, 1.5]，默认 1。无量纲的 `saturation`（饱和度）为 [0, 2]，默认 1。全默认值 SHALL 表示 D07 中性调色。输入 SHALL 为有限值，非法请求 SHALL 作为整组拒绝，相同合法值重复提交 SHALL 保持幂等。

正常 Physical Lighting 候选 SHALL 封存本 View 的合法请求与文档身份，实际显示图 SHALL 读取与其选定 profile 和调色值相符的 LUT。等价输入在同设备同一图内 SHALL 共用一份 LUT 及其所需的一次写入，可复用的已初始化 LUT SHALL 直接供后继使用。不同调色值 SHALL 独立读取各自的数据，在途及准备中的读取 SHALL 保有自身的资源。处理布局、AA、路径、相机曝光、场景及与此 LUT 无关的 Shader 变化时，仍可使用同一可用的表。待初始化的 LUT SHALL 从包含实际存活写入的完整可靠提交取得可复用状态。仅准备写入、图取消、写分支被裁剪或提交失败前缀时，待初始化的表仍需在后续有需求的图中写入。

本图独占的冷表写入 SHALL 以其消费 View 接收 Pass 失败原因。共享写入 SHALL 保持共享归属。重建 SHALL 按新图的消费关系确定归属。

View SHALL 只从匹配当前请求、实际消费其 LUT 的正常场景颜色确认有效调色值及提交身份。主视口确认 SHALL 具备本图的有效 UI 消费，离屏输出 SHALL 具备自己的有效交付回执。另一 View 可以独立接受。准备或图执行失败、过期候选、隐藏无消费者及安全 UI 的旧图读取 SHALL 保有旧配置和结果来源。诊断或测试输出 SHALL 保留合法请求并显示各自的旁路状态。调色值、显示专用程序和 LUT 代 SHALL 只影响显示及下游结果；在上游生产条件兼容时，两类时域历史 SHALL 继续沿各自前驱使用。

#### Scenario: Share equal grading while keeping different grading independent

- **WHEN** 同笔主 View 与离屏 View 先采用相同合法调色，随后只改变一路的调色并交付两个正常结果，再以相同值继续渲染
- **THEN** 同设置仅有一份实际使用的 LUT，异设置各读相应的 LUT 及颜色，另一 View 的合法配置继续可用。确认初始化后后继使用现有表，各路票据和有效设置对应其实际显示

#### Scenario: Recover after an unaccepted grading change

- **WHEN** 兼容的 TAA 与 SSR 已获得前驱，一个新调色候选缺少可用 LUT 准备或正常图未成功接受，同 View 后续用相同合法请求恢复
- **THEN** 失败期间报告候选状态并保有先前有效图及其配置。恢复图只有实际消耗该调色 LUT 并成功接受后才确认新值。若上游条件保持兼容，前驱仍取该 View 最后成功的历史，调色编辑对 HDR、代表性深度及物理曝光的生产合同无影响
