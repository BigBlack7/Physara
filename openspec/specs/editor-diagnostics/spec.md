# editor-diagnostics Specification

## Purpose

使编辑者在工作区定位场景、视口与提交所对应的实际渲染成本、资源压力和降级原因。诊断面板消费有界只读事实，并按实际可见需求刷新展示。

## Requirements

### Requirement: Inspect diagnostics in dockable panels

编辑器 SHALL 在主工作区通过 View 菜单提供可停靠的 Frame Statistics、Log、Render Graph 和 Resources。它们 SHALL 通过现有会话管理显隐和停靠身份。诊断显隐、过滤、历史曲线和资源预览选择 SHALL 属于工作区展示状态。新会话 SHALL 使用对应面板的缺省显隐。面板 SHALL 通过快照及已有命令入口消费领域状态。

#### Scenario: Reopen diagnostics in the current workspace
- **WHEN** 用户将诊断面板停靠到工作区后关闭，再从 View 菜单重新打开，并在期间切换活动文档
- **THEN** 面板沿同一逻辑身份继续布局，按当前文档更新可用事实及占位，显隐与过滤操作只更新会话展示状态

### Requirement: Explain current work and pressure from owner snapshots

Frame Statistics SHALL 分别显示 CPU 工作与阶段、FrameSlot 背压、事件等待、PresentWait、整图 GPU 采样状态及最近可用区间。整图原生 Draw、Dispatch、绑定、上传次数及字节、barrier 和实际资源创建 SHALL 按其采样范围显示。共享提取、实际绘制批次和记录、View 裁剪、材质路由及 Froxel 工作 SHALL 按各自单位及范围显示。Froxel 退路的灯行遍历量 SHALL 标示为单次查询的工作量，布局早退时按未知显示。整图、各 View 和当前准备各自显示来源和可用的票据。

Render Graph SHALL 显示当前准入结果、最近编译摘要和可用的图明细。Resources SHALL 显示各 owner 的容量、使用量、高水位与压力结果，覆盖 FrameArena 与绘制临时工作集、上传池、图池、几何页、材质及绑定缓存、纹理与环境驻留、Shader/PSO 准备缓存，以及诊断缩略图、读回与查询的实际容量。逻辑字节、驻留估计、Native 分配次数和实际传输各自标明单位与口径。带历史身份的已接受结果 SHALL 可与当前失败、顺延和安全 UI 区分。

#### Scenario: Explain fallback alongside a previously accepted scene frame
- **WHEN** 带 ForwardExtension 和 Froxel 溢出的正常场景已有接受记录，后继候选因图存储压力只接受安全 UI，GPU 计时随后就绪
- **THEN** 面板分别定位当前图压力与安全图、原正常场景与其各项计数、当前 Froxel 规划以及该 GPU 区间的原票据，逻辑容量和实际操作使用各自单位

### Requirement: Identify requested and effective settings at their subjects

Inspector SHALL 标识所选实例和 Primitive 使用的固定资产版本、材质及纹理请求、实际参绘角色或跳过原因。选中灯 SHALL 显示原有物理编辑字段和单位，以及当前 View 的可见灯准备、阴影准入或退路及其原因。View Settings SHALL 显示请求的导航或场景相机、实际接受投影和曝光、路径、AA、阴影与各效果所请求和实际采用的配置。各项 SHALL 按对应的 Scene、目标、View 及所需版本关联状态。匹配接受时 SHALL 显示实际值与票据。未就绪、拒绝、不可用及当前采用的退路 SHALL 可区分。历史结果在仍可提供时 SHALL 标注其原目标和票据。字段编辑 SHALL 继续遵循现有冻结、验证和 Undo/Redo 事务。

#### Scenario: Inspect a pending edit and then the matching output
- **WHEN** 用户编辑材质纹理、灯的阴影条件、相机或效果，新的请求尚在等待或被拒绝，而先前颜色仍可显示，随后有效请求由正常帧接受
- **THEN** 面板在各自目标位置显示当前请求与实际状态，先前颜色、光源计划或镜头曝光仍可按原身份辨认。匹配的实际配置仅随其接受票据确认，选择或文档已经换代的结果只可作为有来源的历史事实

### Requirement: Bound presentation refresh by visible demand

Log SHALL 从有界诊断快照展示最近记录，支持级别和文本过滤、可见行裁剪，公开保留量、截断、淘汰和读取失败。Frame Statistics SHALL 提供有限 CPU/GPU 历史曲线，按原接受票据配对有效读数，并把缺样留作间断。日志、统计文本和图明细 SHALL 在实际可见时按有上限的频率更新，首次展开可立即请求一轮刷新。历史或图明细超过展示容量时 SHALL 标明保留边界或截断。缩略图 SHALL 按合格的可见条目及源版本复用，发送量受待办额度约束。隐藏、折叠、停靠在非活动标签或全裁剪的内容 SHALL 停止对应的昂贵复制、格式化、明细生成、缩略图准备和预览工作。普通 owner 统计与已登记 GPU 工作 SHALL 按各自协议继续发布和退休。

#### Scenario: Inspect a full diagnostic buffer and hide its consumers
- **WHEN** 新日志和帧样本持续到达，诊断历史达到容量，用户过滤记录然后折叠、关闭或切走面板标签
- **THEN** 显示可解释的保留量、丢弃与刷新状态，仅构建可见行。隐藏期间诊断展示停止请求对应的日志快照、图明细和预览，已在途工作继续按原身份回收，恢复显示后按当前事实和有界历史继续
