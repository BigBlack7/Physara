# Spec Delta

## ADDED Requirements

### Requirement: Admit and confirm physical depth of field independently per view

View SHALL 保存默认 Off 的景深请求。Physical 请求 SHALL 仅在具有有效单样本正常颜色布局的透视 Physical Lighting 上按本次实际镜头、代表性深度、设备用途和就绪 Shader 组合准入。Forward、Forward+ 和 Deferred SHALL 消费同一种后处理 profile，适用于合格的主 View 和离屏正常输出。景深 SHALL 消费当前 View 冻结的参数，投影派生及镜头有效性在本次活动相机确定后检查。

关闭、正交、适用的预览或诊断旁路、无可用输出和景深未就绪时 SHALL 省去该 View 的景深专属图工作和瞬态分配。正交请求、无可用镜头参数、设备限制或 Shader 准备问题 SHALL 保留合法请求，提供对应原因并沿正常可运行的基线输出继续处理。图的真实容量、录制或提交失败 SHALL 遵循既有的失败和输出保留合同。

View SHALL 只对匹配请求、场景、相机和布局且实际接受的本图显示输出确认景深状态、有效 profile 及其成功工作身份。启用状态 SHALL 由该输出实际消费的存活镜头合成生产者确认。过期工作、拒绝或失败的图、未渲染的 View 和另一 View 的工作 SHALL 保有各自的原有接受状态。景深中间产物 SHALL 以当图资源和实际在途票据管理。

景深设置、仅用于景深的镜头参数变化以及景深专用 Shader 的变更 SHALL 保留仍相容的 `TaaHdr` 和 `ReflectionHdr` 前驱资格。光圈对曝光的作用按既有一次预曝光和必要的历史重标定处理。发生投影、上游生产身份或尺寸变化时 SHALL 继续采用各历史角色的兼容合同。

#### Scenario: Bypass an orthographic or optically inadmissible request

- **WHEN** 保有 Physical 请求的 View 使用正交投影，随后切到透视且对焦距离等于其有效焦距，最后编辑出可用镜头
- **THEN** 前两笔正常输出分别显示实际投影不支持和镜头条件无效，沿各自相机继续显示基线 HDR，图无景深专属工作。镜头及完整计划就绪后，由匹配的成功输出确认 Physical 生效。

#### Scenario: Preserve the two compatible predecessors through lens-only changes

- **WHEN** 同一透视 View 已建立 TAA 和反射历史，先后切换 DoF、编辑对焦距离并接受仅改变 DoF 角色的 Shader 更新，其上游生产条件仍相容
- **THEN** 正常输出的镜头合成和有效状态随实际准备变化。两种历史仍从各自同 View 的最近相容生产票据接续，二者的颜色生产点保持在景深之前。

#### Scenario: Confirm each scene output through independent matching work

- **WHEN** 同一提交准备不同景深请求的两个 View，随后一路景深未准备完、被拒绝或提交失败
- **THEN** 每个 View 以自己的实际显示生产和接受票据确认景深。有匹配的正常旁路输出时可确认 Off 及其原因。没有匹配普通输出的 View 保留自己的最近接受记录，另一 View 可独立确认其有效输出。

#### Scenario: Charge the actual reflection work in the joint attachment budget

- **WHEN** 路径切换使旧 SSR 历史与新路径失配，当前预算可以容纳景深加反射捕获，但不足以同时容纳景深及 SSR 追踪
- **THEN** 只建立新反射历史的票据可以确认景深。下一笔使用相容前驱实际追踪时计入追踪开销，并按预算确认景深旁路。

#### Scenario: Re-evaluate lens attachments on a reduced graph attempt

- **WHEN** 同一取得的初次构图因 SSR 与景深的联合附件开销旁路景深，随后图容量拒绝使另一次尝试撤去 SSR
- **THEN** 减少效果的图按实际剩余附件重新决定景深资格。该图包含且成功交付镜头合成时发布 Physical。若减少后的场景图仍因真实容量拒绝，该 View 保留此前接受的镜头结果。
