# Spec Delta

## MODIFIED Requirements

### Requirement: Resolve the supported configuration for each opaque strategy

View 准备 SHALL 依据当前路径、预览、单样本 profile 及实际图资源用途解析可运行配置。Forward、Forward+ 和 Deferred 的 Physical Lighting SHALL 在满足设备及布局条件时提供单样本 None、FXAA 和 1:1 TAA，经同一显示合同交付。Direct Lighting SHALL 在三路径沿用 LinearClamp/None，保留合法 AA 请求。材质预览、测试图及实际阴影诊断 SHALL 保留各自的输出语义和适用提示，受光策略的请求继续有效。显式组合 Deferred 受光与有效阴影诊断的单个输出请求 SHALL 按现有不兼容合同拒绝。

当前基线 SHALL 只承诺单样本。Deferred+MSAA 的能力 SHALL 为 false。有限和无限远透视及正交的常规物理渲染 SHALL 依据各自的投影合同准入 TAA。屏幕 AO 和反射各自关闭时 SHALL 分别提供单位可见性与零反射权重；获准的透视 Physical Lighting 可独立于 AA 消费其反射输入。材质 AO 和已有环境照明仍按受光合同消费。设备格式、深度读取、附件范围或预算等无法满足候选的实际需求时 SHALL 报告被拒的配置及原因，保留合法请求。路径切换 SHALL 保留兼容的 AA 设置，无法支持的组合 SHALL 有明确失败结果。

#### Scenario: Resolve the actual AA for the selected lighting preview

- **WHEN** 保有 FXAA 请求的 View 在三策略的 Physical Lighting 下切换，再进入 Direct Lighting 或独立诊断输出并返回物理预览
- **THEN** 各物理帧实际交付 FXAA，Direct Lighting 和诊断按各自显示合同报告实际 None，合法的 FXAA 请求保留。独立诊断的回执未确认新的受光路径

#### Scenario: Expose the single-sample profile and a concrete compatibility failure

- **WHEN** 检查当前策略的能力，同时一个带合法 None 或 FXAA 请求的 View 的 Deferred 候选超出附件能力而同输入的 Forward 仍可执行
- **THEN** 当前基线显示 Deferred+MSAA 不支持。Deferred 候选报告对应的附件限制，合法路径与 AA 请求可读取，已接受的 Forward 状态和真实画质可从自己的正常帧确认

### Requirement: Invalidate view history from the accepted plan compatibility

历史资格 SHALL 根据该 View 最近一次有效普通场景提交以及本轮实际生产合同按角色确定。共用的比较 SHALL 覆盖 View 和 Scene 身份、静态内容版本、相机身份和明确的 cut、实际投影、渲染与输出布局、路径、格式／样本、相关 ABI 及语义输入版本。连续相机位姿、曝光、逐帧抖动、物理池槽轮转及未参与本角色生产的 Shader 换代在生产合同兼容时 SHALL 保持历史资格。有效历史辐亮度 SHALL 以当前预曝光除以前次生产时的预曝光换算一次。

每个角色 SHALL 只按到达其导出点的实际生产设置与输入决定资格。AO、接触阴影、阴影或 SSR 的有效配置改变角色的生产内容时，系统 SHALL 为受影响的角色重新建立历史。有效的透明、雾和 TAA 解析配方共同决定 `TaaHdr` 的生产身份。下游专用设置或程序变化 SHALL 保留仍然兼容的上游历史。活跃的 SSR 消费者 SHALL 使用本 View 的成对透明前 `ReflectionHdr`，其历史资格独立于 TAA 开关与解析。无时域需求的配置继续以已接受的场景记录表达生产身份。

不兼容的候选 SHALL 从没有该角色历史输入的状态开始。新 Scene 的请求只可访问其自身的历史资格。各已启用角色的颜色、配对 raw 深度、实际图像栅格与覆盖、生产相机、抖动、曝光、配置及非零票据 SHALL 随匹配的普通场景结果一起确认。需要导出的成员全部匹配本次颜色的 View、角色、场景、生产图版本和票据时，才可发布相应历史。成功接受关闭该角色的普通计划时 SHALL 解除旧角色的后续取样资格。

请求变更、准备成功或失败、无消费、部分执行失败或安全 UI 的旧色读取 SHALL 保持相应候选未确认。仍获接受的原有效计划 SHALL 按它本轮真实输入结算历史兼容性。窗口暂停、单路隐藏或暂停、无场景输出及失败前缀 SHALL 保有该 View 上次成功的历史记录和票据，恢复后由兼容性决定可否读取。有效提交之后的独立窗口交换失败 SHALL 保留该次接受记录。另一 View SHALL 独立依据自己的接受记录，同一次提交可有多个独立的 View 结果。

切换 SHALL 复用兼容的共享驻留、管线和图资源，只有实际不兼容的布局、格式、尺寸、样本或相关绑定得到替换。切换禁止重新加载 Scene、重建 RenderEngine 或等待全设备空闲。先前输出可按既有规则供只读展示，旧存储 SHALL 由实际使用票据、完成及保留引用保护。

#### Scenario: Resize while a path switch waits and then accept the new path

- **WHEN** 新路径仍 Pending，原有效策略随 View resize 在新栅格成功出图，之后新路径才在该栅格成功提交
- **THEN** 尺寸和路径的历史不兼容分别对应各自产生变化的接受帧。陈旧尺寸候选无发布资格，另一兼容 View 的历史不受此切换影响

#### Scenario: Keep compatible history through a pose change and an unaccepted candidate

- **WHEN** 当前有效路径在连续相机移动中正常渲染，随后另一条路径的候选在正常提交之前失败
- **THEN** 纯位姿变化的同路径渲染继续使用其兼容性合同。失败候选无法推进相机、路径或历史。实际切换成功后，受路径变化影响的旧历史不可用于新计划

#### Scenario: Keep earlier submissions and retained output readable after a switch

- **WHEN** 新路径已确认，旧正常输出仍由合法读取方保留或有旧帧在途
- **THEN** 兼容的共享资源继续可用，旧输出快照可读且对应原票据；旧绑定及图存储按各自引用和完成证据退休

#### Scenario: Apply deferred history changes only to the view that accepted the plan

- **WHEN** 一个 View 在等待切入 Deferred 期间先以原策略接受相机移动及新尺寸的帧，再遇到 Deferred 未接受的图尝试，之后以匹配输入成功切换，另一个 View 的生产合同始终兼容
- **THEN** 该 View 的兼容位姿帧保持资格，栅格和路径的实际变化分别在对应接受帧结算。未接受的尝试保有原记录，另一个 View 继续从自己的兼容提交取得前驱

#### Scenario: Change only a producer upstream of the reflection export

- **WHEN** 两个连续接受帧保持相同内容与栅格，先仅改变显示映射或只更新透明着色器，再改变实际参与不透明光照的 AO、阴影或 SSR 档位
- **THEN** 前一变化保留配对反射历史及原生产曝光。后一变化的第一帧只用环境反射并建立新配对，随后兼容帧可引用新票据。单独改变 Scene 的静态内容版本时同样从新配对开始。

#### Scenario: Check shadow settings at both receiver poses

- **WHEN** 已建立反射历史的 View 在同一静态场景中移动相机，使点光进出覆盖范围，同时切换阴影设置。前后各自采用的设置均未产生影图，但两套设置在其中一个有接收者的位姿会交付不同的阴影
- **THEN** 受影响的普通合成从零前驱开始，SSR 以环境反射建史，后续相容帧可读取新票据。只移动相机或修改未影响任一有接收者位姿的设置时，相容的历史继续接续。

#### Scenario: Resume views from their own last successful histories

- **WHEN** 主 View 与离屏 View 在同一提交拥有可区分的历史，随后一路或窗口暂停，出现无场景输出、或只接受另一路普通颜色，再以同一场景恢复
- **THEN** 未出图的一路在暂停期间保有原票据。恢复时，相容的一路取得自己的前次生产相机和曝光，迟到的失败前缀只用于退休。恢复前若发生不兼容的内容、投影或尺寸变化，则由本路的新成功结果建史。

#### Scenario: Exclude a different scene before a new output is accepted

- **WHEN** 同一 View 已有成功历史，安装另一 Scene 后先接受诊断输出，随后新 Scene 的普通颜色首帧获接受
- **THEN** 新 Scene 准备时取样资格为空，诊断输出期间先前成功记录仍可按其原 Scene 和票据核对。新 Scene 由自己首次匹配的普通提交发布历史。

### Requirement: Confirm the composite against the accepted work of its own view

正常场景图 SHALL 为每个选中的颜色 View 交付同一冻结工作对应的合成色和代表性深度。该配对的来源 SHALL 随同一 View 的实际颜色生产者，以 Scene 身份及静态内容版本、生产相机及曝光、渲染布局、实际路径、Shader 代和正常提交票据确认。接受依据 SHALL 包括本图对该 View 的实际消费或出口。主 View 与离屏 View 具有各自的候选和已接受记录。仅表面和诊断 SHALL 沿自己的生产与接受合同交付。

折射背景、独立后段深度和实际采样输入 SHALL 随当轮活跃消费者准入。无折射的合成深度 SHALL 直接使用已有 D32 版本。独占的背景需求仅由实际声明的消费者驱动，原有显式采样请求仍可独立使用背景。编译、准备、执行或提交未满足当前计划时，候选 SHALL 沿用现有失败原因和回退逻辑，上一可读输出保持其原身份。已发工作与受保留资源 SHALL 由实际图引用和票据保护至安全退休。

各正常单样本配置的接受记录 SHALL 表达合成的实际生产身份及对应角色的历史兼容性。按同一实际生产合同接受的连续相机位姿或曝光变化 SHALL 保持相应兼容性。已接受的静态内容或不兼容生产变化 SHALL 按受影响 View 的新记录重新结算。TAA 解析从实际时域前 HDR 及其代表性深度交付独立的稳定颜色角色。时域图资源 SHALL 由其实际消费者请求。

#### Scenario: Preserve a peer and an old output while composite resources change

- **WHEN** 主 View 与离屏 View 观察同一静态场景，但相机、矩形或可见折射需求不同。一次资源重载或当前计划准入失败使一路暂时无法接受新合成，且上次输出仍可读，之后恢复可用输入
- **THEN** 未接受的一路提供当前原因及原有实际票据。另一路可按自己的可用计划继续接受。恢复后新 HDR、代表性深度及成功回执对应各自本轮生产身份，在途工作和合法保留的旧输出仍可按原票据解释

#### Scenario: Limit composition to the live depth and color demand

- **WHEN** 先接受含折射的普通颜色，再使该 View 仅有普通 BLEND 或完全退出颜色消费，同时另一路仍消费折射背景
- **THEN** 继续交付的无折射颜色使用自己的最终不透明 D32，后段深度副本和独占折射资源随实际需求消失。仅表面请求继续取得对应的表面输出，另一 View 保留自己所需的独立背景与合成结果

## ADDED Requirements

### Requirement: Admit and publish a per-view TAA sample and history

实际采用 TAA 的普通颜色候选 SHALL 使用本 View 的 Halton(2,3) 16 样本环。序列起于首次启用的成功采样，只在本 View 接受匹配的 TAA 场景提交时推进。稳定裁剪、阴影拟合和图像交互使用各自的稳定投影，当前场景采样使用带本次偏移的生产投影。普通 None、FXAA 及诊断输出 SHALL 使用零时域抖动。设备、Shader、当前图资源及预算须满足本次 TAA 计划。准备失败 SHALL 保留合法请求和最后确认的输出身份，报告具体原因。获接受的输出 SHALL 标明实际采用的 AA 计划。只在实际有效的 TAA 计划中分配、声明或保留新的 TAA 专用图资源。

每笔成功 TAA SHALL 在同一 View 与场景票据下交付稳定 `TaaHdr`、当前合成 raw D32、历史覆盖与透明可靠性、实际生产相机、两种栅格、jitter 和预曝光。View SHALL 原子检查各图版本与接受身份，发布同笔配对并区别只重建当前颜色与有相容前驱这两种状态。普通输出确认关闭 TAA 时，旧角色 SHALL 解除取样资格。没有本 View 的普通接受结果时保持既有回执，资源释放遵循图保留引用和实际完成票据。`ReflectionHdr` SHALL 继续在透明前独立确认，符合相同 raw 深度版本时双方可共享只读 D32。

#### Scenario: Consume the corresponding accepted sample from each view

- **WHEN** 两个 View 在同一提交获接受但相机和栅格不同，随后主 View 遇到图失败或仅有安全 UI，离屏 View 独自提交，再恢复主 View
- **THEN** 离屏 View 仅推进自己的序列和历史，主 View 恢复使用它自己的下一样本，失败尝试未推进或拼接其他 View 的成员。成功恢复只读自己的相容前驱并发布同笔的下一组出口。

#### Scenario: Prime when the temporal producer changes and preserve independent reflection

- **WHEN** 已有两种历史的 View 保持合法配置连续移动及调整曝光，然后先切换有效雾或 TAA 解析程序，再切换实际路径或明确 camera cut，最后正常接受关闭 TAA
- **THEN** 连续相机与曝光变化可接续。每次不兼容生产只从对应角色新建历史。雾与 TAA 专有变化保持兼容的反射历史。关闭后的新图只保留其余实际读者所需的出口，从关闭恢复的首个 TAA 提交重新建史。

#### Scenario: Preserve accepted quality when a temporal candidate cannot be prepared

- **WHEN** 当前已有正常输出，用户请求 TAA，匹配的管线未就绪或本轮所需的附件和图存储超限，而另一路仍可提交
- **THEN** 本路显示其最新请求、实际等待或拒绝原因以及先前确认的配置，另一 View 独立提交。条件满足后只有实际执行 TAA 且匹配当前请求的普通提交才确认 TAA、当前样本及配对历史。
