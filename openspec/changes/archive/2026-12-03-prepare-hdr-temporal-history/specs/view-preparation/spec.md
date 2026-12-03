# Spec Delta

## MODIFIED Requirements

### Requirement: Separate stable and sample projections

相机快照 SHALL 提供右手系、列向量的世界／视空间变换、稳定有限投影、当前渲染投影和相应逆变换，光轴局部朝 `-Z`。主视图深度 SHALL 使用 `[0,1]` Reverse-Z。有限透视和正交 SHALL 保留其明确的近远面，近平面映到 1、远平面映到 0。无 far 的透视相机 SHALL 保持无限远渲染投影，另有有限、未抖动的裁剪范围，覆盖当前有界可绘静态几何的正向深度。采样抖动 SHALL 以有效渲染像素转换到当前渲染投影，稳定投影独立于本次偏移。正交视线 SHALL 具有固定方向及随图像位置变化的起点，透视视线 SHALL 具有共同眼点及随位置变化的方向。

相机快照 SHALL 同时给出与实际 raw 深度映射成对的无抖动投影及其逆变换。该投影 SHALL 保留本次光栅使用的近远面语义，包含无限远透视的 `near / viewDepth` 映射。有限稳定裁剪投影继续服务裁剪与空间范围。当前采样相机、有效图像矩形和以渲染像素表示的抖动 SHALL 共同解释实际深度栅格。使用稳定颜色的重投影 SHALL 在对应采样边界换算一次像素偏移，使用实际采样颜色的重投影 SHALL 按该生产投影定位。

#### Scenario: Project an off-axis witness into each depth profile

- **WHEN** 同一非对称世界点通过带平移和旋转的相机分别进行有限透视、无限远透视与正交准备
- **THEN** 得到对应的 NDC 和 Reverse-Z 深度，逆变换回到原位置，正交的不同采样点射线保持平行

#### Scenario: Keep a distant object eligible for an infinite render projection

- **WHEN** 一个无 far 的透视 View 观察到沿视线方向很远的有效有界 Primitive，同帧相机采样使用非零 jitter
- **THEN** 有限稳定裁剪区间仍覆盖该 Primitive 深度，渲染投影保持无限远且使用本次偏移，稳定投影不随 jitter 改变

#### Scenario: Reproject a raster depth with the matching unjittered encoding

- **WHEN** 无限远透视相机以非零抖动生成一个可区分的离轴表面，随后沿视线方向移动，且有限裁剪远面随可见域确定
- **THEN** 无抖动投影重建出的正向视深符合实际无限远深度。前次所需的 raw 深度编码与光栅参考一致，抖动仅影响已声明的采样位置。有限透视及正交仍交付各自的近远面语义。

### Requirement: Invalidate view history from the accepted plan compatibility

历史资格 SHALL 根据该 View 最近一次有效普通场景提交以及本轮实际生产合同按角色确定。共用的比较 SHALL 覆盖 View 和 Scene 身份、静态内容版本、相机身份和明确的 cut、实际投影、渲染与输出布局、路径、格式／样本、相关 ABI 及语义输入版本。连续相机位姿、曝光、逐帧抖动、物理池槽轮转及未参与本角色生产的 Shader 换代在生产合同兼容时 SHALL 保持历史资格。有效历史辐亮度 SHALL 以当前预曝光除以前次生产时的预曝光换算一次。

每个角色 SHALL 只按到达其导出点的实际生产设置与输入决定资格。AO、接触阴影、阴影或 SSR 的有效配置改变角色的生产内容时，系统 SHALL 为受影响的角色重新建立历史。下游专用设置或程序变化 SHALL 保留仍然兼容的上游历史。当前 None／FXAA 配置在有实际 SSR 消费者时 SHALL 使用本 View 的成对透明前 `ReflectionHdr`。无时域需求的配置继续以已接受的场景记录表达生产身份。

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
