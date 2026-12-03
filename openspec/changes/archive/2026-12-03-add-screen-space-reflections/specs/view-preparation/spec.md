# Spec Delta

## MODIFIED Requirements

### Requirement: Resolve the supported configuration for each opaque strategy

View 准备 SHALL 依据当前路径、预览、单样本 profile 及实际图资源用途解析可运行配置。Forward、Forward+ 和 Deferred 的 Physical Lighting SHALL 在满足设备及布局条件时提供单样本 None 和 FXAA，经同一显示合同交付。Direct Lighting SHALL 在三路径沿用 LinearClamp/None，保留合法 AA 请求。材质预览、测试图及实际阴影诊断 SHALL 保留各自的输出语义和适用提示，受光策略的请求继续有效。显式组合 Deferred 受光与有效阴影诊断的单个输出请求 SHALL 按现有不兼容合同拒绝。

当前基线 SHALL 只承诺单样本。Deferred+MSAA 的能力 SHALL 为 false，TAA SHALL 保持未启用。屏幕 AO 和反射各自关闭时 SHALL 分别提供单位可见性与零反射权重；获准的透视 Physical Lighting 可独立于 None/FXAA 消费其反射输入。材质 AO 和已有环境照明仍按受光合同消费。设备格式、深度读取、附件范围或预算等无法满足候选的实际需求时 SHALL 报告被拒的配置及原因，保留合法请求。路径切换 SHALL 保留兼容的 AA 设置，无法支持的组合 SHALL 有明确失败结果。

#### Scenario: Resolve the actual AA for the selected lighting preview

- **WHEN** 保有 FXAA 请求的 View 在三策略的 Physical Lighting 下切换，再进入 Direct Lighting 或独立诊断输出并返回物理预览
- **THEN** 各物理帧实际交付 FXAA，Direct Lighting 和诊断按各自显示合同报告实际 None，合法的 FXAA 请求保留。独立诊断的回执未确认新的受光路径

#### Scenario: Expose the single-sample profile and a concrete compatibility failure

- **WHEN** 检查当前策略的能力，同时一个带合法 None 或 FXAA 请求的 View 的 Deferred 候选超出附件能力而同输入的 Forward 仍可执行
- **THEN** 当前基线显示 Deferred+MSAA 不支持且 TAA 未启用。Deferred 候选报告对应的附件限制，合法路径与 AA 请求可读取，已接受的 Forward 状态和真实画质可从自己的正常帧确认

### Requirement: Invalidate view history from the accepted plan compatibility

历史资格 SHALL 根据该 View 最近一次有效场景提交及本轮实际生产合同确定。作用域 SHALL 包含 View 和 Scene 身份、静态内容版本、投影及明确的相机 cut、颜色／深度的渲染和输出栅格、路径及相关 ABI、格式／样本与语义输入版本。成功接受不兼容计划时 SHALL 使受其影响的先前历史失去资格。新计划的首帧 SHALL 从没有这些兼容历史输入的状态开始。兼容计划间仅有连续相机位姿或曝光变化时 SHALL 保持相应历史资格。仅未参与实际生产的角色或 Shader 代号改变，且实际生产合同兼容时，也 SHALL 保留该历史资格。颜色、配对深度及生产相机、曝光等元数据在各已启用角色中 SHALL 随同次有效提交确认。单样本 None/FXAA 中有实际 SSR 消费者时 SHALL 使用本 View 的成对反射历史，无时域需求的配置继续以已接受的场景记录表达生产身份。

历史失效和元数据推进 SHALL 发生在接受对应 View 的成功提交时。请求变更、准备成功或失败、无消费、部分执行失败或安全 UI 的旧色读取 SHALL 保持相应候选未确认。仍获接受的原有效计划 SHALL 按它本轮真实输入结算历史兼容性。另一 View SHALL 独立依据自己的接受记录。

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

### Requirement: Scope the refraction background to the live view graph

折射背景 SHALL 由当前 View 的合格颜色消费者请求，随同该 View 的冻结渲染布局、相机及工作色版本交付。首个交付 profile 为正常单样本 Physical Lighting。普通颜色计划无对应需求时不声明分支，已声明分支仅在图中有存活读者时执行所需生产者并占用物理槽。仅表面、有效诊断、隐藏及无有效布局的请求 SHALL 继续按其已有计划工作。普通 Alpha Blend 仍以合成工作色为目的色。

背景 SHALL 是图内瞬态数据，提交保留只供实际在途访问。图池 SHALL 按存活计划的完整描述和已承诺、已录制或在途容量准入。Resize、隐藏恢复或跨 View 独立消费 SHALL 使用各自新图的当前布局、曝光及输出版本。兼容存储只有在原访问真正完成且持有已解除时才可再借出。背景无跨帧导出。ReflectionHdr、配对历史深度及 TaaHdr 的分配与发布由它们各自启用的消费者驱动。

所需背景未能准入、生成或交付时，本次候选 SHALL 沿现有失败合同返回原因及保留相应的上一接受记录。已发前缀 SHALL 按原录制及真实完成条件退休。恢复后只有本 View 的匹配正常提交能确认其新场景结果。

#### Scenario: Remove work without a surviving background consumer
- **WHEN** 正常图只有普通颜色及排序透明，或声明了背景但其唯一采样分支没有可达的输出。另有仅表面或诊断请求
- **THEN** 无背景复制、生成及物理槽进入实际执行计划，仍可见的表面预览按存活计划和当时的池占用准入，现有各路的匹配消费照常交付。折射背景需求本身不生成时域历史；同一 View 独立获准的 SSR 依其自身消费者取得透明前历史

#### Scenario: Resize and resume without borrowing in-flight contents
- **WHEN** 某 View 的背景仍由未完成的提交持有时，隐藏该 View 后以新渲染尺寸、有效矩形或曝光恢复，同帧另一 View 也有有效背景消费者
- **THEN** 隐藏的图无该 View 的新背景工作，CPU 图回调预留以本轮选中的 View 为准。恢复时每个 View 的采样结果对应各自的现行布局和曝光，原资源及其计量保持至真正完成和释放，恢复成功后由各自匹配的提交确认

#### Scenario: Preserve the accepted output when background work fails
- **WHEN** 有存活采样需求，但其背景存储超出可用容量或生产命令失败，随后限制解除并重试
- **THEN** 失败的候选报告相关原因且无新成功输出，已发工作继续受到提交保活保护。重试用当前输入重新产生背景，只有完整成功的新提交更新接受记录

## ADDED Requirements

### Requirement: Admit and publish reflections for the normal color of each view

View SHALL 独立持有 Off、Low 或 High 的合法请求，新 View 缺省 Off。准备 SHALL 按当轮选中的正常单样本透视 Physical Lighting、实际环境照明及有机会消费基底反射的 OPAQUE/MASK 绘制选择计划。正交请求保留原值并报告该投影不支持。Direct、仅天空或仅透明着色、诊断或仅表面读取没有独立的 SSR 需求。Off 或没有消费者时，SSR 专有历史导出、追踪、过滤及上传 SHALL 随需求裁剪；其他读者所需的表面和深度继续按原合同交付。

获准且没有兼容历史的普通颜色 SHALL 使用零屏幕输入，并在本次成功提交后建立可供下一帧使用的颜色/深度对。已有兼容历史时 SHALL 从该路最近的合格提交取样。该 View 的回执 SHALL 分辨本次是否只建立历史、是否执行追踪及所属实际档位、读自哪笔提交和本次提交；单像素命中情况不改变已执行计划的档位。

可恢复的可选资源或程序准备、录制前容量拒绝 SHALL 允许该路沿现有有界重试选用可准入的中性计划并报告原因，另一路按本轮实际选择独立结算。匹配的正常色接受且关闭或退回无历史计划后，旧角色失去后续追踪资格；恢复请求后由新的成功配对启动。没有该 View 的正常接受（含暂停、仅诊断、安全 UI、失败前缀和 Fatal）时 SHALL 保留其原记录与原票据。颜色及两项导出身份不匹配时不得拼装新历史；已执行工作的资源按真实票据退休。

#### Scenario: Prime a cold history and trace without a second cold start

- **WHEN** 合格透视 View 首次启用 Low，连续两次成功提交相容的正常图，之后以 Off 接受正常颜色再恢复 Low
- **THEN** 首次以 IBL 出图并发布同次颜色和深度，第二次可追踪并标明读取首次票据。Off 帧裁掉专用工作及旧历史资格。恢复后的首个正常提交重新建立配对。

#### Scenario: Accept one view while its peer retains a readable old pair

- **WHEN** 两个 View 拥有可区分的最近成功历史，双路图在录制前被拒，最终只有一路成功提交；另有一次失败尝试已发出带退休票据的命令前缀
- **THEN** 只给获得匹配输出的 View 确认新状态。失败、暂停或仅被旧颜色展示的一路保持自己的旧记录和原始来源，前缀票据不能发布历史。资源恢复后两路依据各自最近接受的配置和配对决定能否取样。

#### Scenario: Keep ordinary lighting usable during a recoverable reflection rejection

- **WHEN** 请求 High 的一条普通颜色计划因 SSR 角色或可选存储暂时不可用，仍可接受原环境光照，且同一表面被 AO 或接触阴影读取
- **THEN** 该颜色可接受中性 SSR 和本轮具体原因，独立屏幕读者保持实际准入的输入。限制解除后先建立新的有效配对，后继兼容帧才确认追踪。
