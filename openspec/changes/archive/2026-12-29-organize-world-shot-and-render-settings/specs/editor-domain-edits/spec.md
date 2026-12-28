# Spec Delta

## MODIFIED Requirements

### Requirement: Edit physical camera fields through the main View transaction

View Settings 的 Shot 页 SHALL 集中提供主 View 的取景来源、光圈 f 数、快门（秒）、ISO、曝光补偿（EV）、传感器高度、导航焦距与对焦距离输入。Inspector 的曝光入口 SHALL 定位到同一 Shot 编辑区。主 View 只有这一组可写曝光字段，所有入口共用同一请求、字段事务和历史。Shot SHALL 显示当前 EV100、请求预曝光与最后正常接受的场景曝光。切页不得带入退役文档的输入草稿。

当前来源 SHALL 标明导航或可辨认的场景相机及投影类型。传感器高度和焦距 SHALL 以毫米显示和编辑，对焦距离 SHALL 以米显示和编辑。场景透视 Camera SHALL 可读回源垂直 FOV（度）与按传感器推得的有效焦距，导航焦距输入只在导航相机生效。正交 Camera SHALL 展示其投影类型并继续允许 View 曝光设置。

编辑器 SHALL 在已有编辑边界向当前 Scene/View 所属的 View 事务提交相应字段。成功的有净变化提交 SHALL 形成一条可撤销重做的记录。冻结、目标过期或非法输入 SHALL 通过现有诊断报告原因，保留此前接受的请求和历史。

#### Scenario: Edit, undo and redo physical camera controls

- **WHEN** 用户在主 View 中提交新的镜头或曝光值，随后执行 Undo 和 Redo
- **THEN** View 请求和对应的派生值随每次成功重放恢复，保存状态记录主 View 的请求变化，活动 Scene 的创作参数和其他 View 各自保持原值

#### Scenario: Keep accepted controls after a rejected physical camera edit

- **WHEN** 用户提交零快门，或打开场景文件期间尝试提交物理相机文档编辑
- **THEN** 会话报告拒绝原因，已接受参数、最后成功渲染值和 Undo/Redo 记录保持有效

#### Scenario: Share exposure across both main View entry points

- **WHEN** 选灯后从 Inspector 跳到 Shot，提交 +1 EV，改选另一个实体，再从 View Settings 查看并撤销
- **THEN** 两条路径定位同一组字段，预曝光请求翻倍，最后正常接受的值独立确认。一次撤销恢复原请求。选择不修改曝光、灯或 glTF 相机参数

#### Scenario: Distinguish the selected camera from the active lens

- **WHEN** 用正交相机取景，在层级选中另一台同名透视相机，再在 Shot 明确启用它并切回导航
- **THEN** 选择本身不切镜头。正交时可改曝光，透视场景相机显示源视角及换算的焦距，二者均不能编辑导航焦距并给出原因。回到导航后原位姿及焦距仍可用

### Requirement: Edit the current scene environment from the Inspector

Inspector 的 World 页 SHALL 在有无选择时都提供当前 Scene 环境的设置和移除入口。用户 SHALL 能选择 `Assets/Environments` 下的受支持 HDR 源，编辑以度呈现的朝向（提交单位旋转）、有限非负倍率，以及独立的照明和天空用途。配置存在时至少 SHALL 启用一个用途，无环境由移除表达。路径有效且产生当前请求所需的 CPU 版本后，编辑 SHALL 通过同一 Scene 边界提交，并与数值或用途编辑使用同一撤销历史。面板 SHALL 显示源的相对或绝对标定、实际元数据、当前用途和正常画面采用的用途，旋转、倍率与 View 曝光按各自合同消费。

#### Scenario: Apply and undo an environment settings edit
- **WHEN** 已接受环境 A，用户保留源并改变环境朝向、倍率或用途，再 Undo 与 Redo
- **THEN** Scene 通过相应字段事务恢复和重放请求。匹配的正常帧显示实际接受的环境状态，查询空间修改复用匹配的同源预计算资源

#### Scenario: Remove a configured environment
- **WHEN** 用户明确移除环境并再次获得正常 Physical Lighting 帧
- **THEN** Scene 和随后保存的 v1 文档均无环境请求，当前帧沿已有无环境合同显示核心直接光及自发光，Undo 可恢复原环境请求

#### Scenario: Change only the sky and retire an environment candidate

- **WHEN** 用户在 World 关闭天空并保留环境照明，再提交另一环境源，切换查看对象并在发布前取消请求
- **THEN** 只关天空产生一次 Scene 编辑，未改动所选灯或 View 曝光。候选的原目标、等待与取消可查，迟到结果不替换当前环境或产生历史。最后一个用途不能直接关掉，有原因和移除入口

### Requirement: Author the scene medium and request per-view height fog

Inspector 的 World 页 SHALL 在场景环境创作区允许添加、移除及编辑高度雾介质，并标出高度、消光、高度衰减、最大雾程和相对散射辐亮度的单位或颜色域。无环境贴图时该入口仍可用。View Settings 的 Render 页 SHALL 提供 Off 和 Analytic 的主 View 档位。两页 SHALL 能定位到对方的对应设置，不替对方创建、清除或重写请求。Scene 介质编辑与主 View 档位 SHALL 分别提交给其 owner，沿用当前文档与目标身份、冻结和 Undo/Redo 的检查。有效离散编辑 SHALL 以实际字段变化形成一条历史。校验拒绝与同值输入沿现有编辑合同处理。

面板 SHALL 区分请求、目前准备状态和最近一次正常物理场景所接受的有效档位。尚无有效记录、关闭、缺介质、零密度、诊断范围、等待和准备失败 SHALL 以与本轮实际状态匹配的说明显示。界面 SHALL 明示该 profile 使用有限背景雾程和透明代表性深度近似。

#### Scenario: Edit fog from the current document and see the actual quality

- **WHEN** 用户在无环境贴图的活动 Scene 编辑有效介质、从 Render 请求 Analytic，在新色尚未被正常图接受时查看状态，并撤销和重做一次设置
- **THEN** 两项编辑各按所属文档请求重放，请求与已接受档位可辨。成功提交后面板才确认本次有效结果，界面给出当前限制。被冻结或过期的编辑沿原合同拒绝。

#### Scenario: Keep the fog request when its medium is absent

- **WHEN** 主 View 请求 Analytic，用户从 Render 前往 World 移除介质，随后撤销
- **THEN** 无介质期间 Render 仍显示 Analytic 请求和缺少介质的原因，前一次有雾画面保留原身份。一次撤销恢复介质，实际雾效等匹配画面确认
