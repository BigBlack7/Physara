# Spec Delta

## ADDED Requirements

### Requirement: Manipulate the selected entity in world or local space

主视口 SHALL 为当前有效选择提供移动、旋转、缩放及 World/Local 控件。Gizmo 的枢轴在目标世界原点，World 轴使用场景坐标轴，Local 轴使用目标开始拖拽时的世界刚体朝向。旋转和缩放围绕该枢轴，拖拽使用开始时的操作与轴。目标或其子树包含当前取景相机时，界面 SHALL 说明须先切换取景来源。

候选世界变换 SHALL 经当前有效父变换换算为 Scene 可表达的本地 TRS。移动只写本地平移，旋转保留本地平移与有符号缩放，缩放保留本地平移、朝向与已有轴符号。旋转涉及 Camera 或定向灯子树时，其世界刚体朝向也 SHALL 符合本次操作。Scene SHALL 只接受能重组为所需变换的有限候选。父变换不可逆、目标失效或候选含不可表示的 shear 时，编辑器 SHALL 显示原因，保留该采样前最后接受的值与历史状态。

#### Scenario: Move a child along the axis indicated by the gizmo

- **WHEN** 用户在一个旋转且带负/非均匀缩放的父级下，对同一子实体分别沿 World 轴和 Local 轴执行移动
- **THEN** 世界位移沿相应手柄显示的轴，数值经完整父逆变换换算到本地，子实体原朝向、符号缩放和其它领域字段得到保留

#### Scenario: Accept representable rotation and scaling while rejecting shear

- **WHEN** 用户旋转带镜像缩放的实体，再对一个局部轴与 World 轴对齐的实体作非均匀缩放，随后在斜交的父子缩放组合中尝试产生 shear 的操作
- **THEN** 先前合法操作得到对应世界旋转与尺度变化，枢轴、独立字段和已有轴符号得到保留。不能表达的操作显示原因，既有 TRS、文档版及历史仍对应最后接受的值

#### Scenario: Edit a camera or light from an independent camera

- **WHEN** 主视口使用某个场景相机，用户先选中它的祖先，再切到导航相机并选择一个有合法刚体朝向的相机或灯
- **THEN** 前一次显示取景来源限制，后一次合法旋转通过 Scene 更新目标的实际方向，图标和 Scene 的相机或灯贡献使用已提交的世界数据

## MODIFIED Requirements

### Requirement: Coalesce one continuous viewport edit

一次渲染比例拖拽或导航位姿手势 SHALL 从同一目标和字段的首个原值开始。Inspector 的本地 Transform 手势和主视口 Gizmo 拖拽 SHALL 遵循同一事务协议。每次有效的 CPU 帧边界 SHALL 应用该帧最后一个合法预览值。正常结束 SHALL 在末值与原值不同的情况下形成一条可撤销记录。取消 SHALL 通过同一字段入口恢复原值并结束本次事务。目标已退役时 SHALL 结束事务且不得向新目标写入首值。会话 SHALL 在一次活动事务结束前暂停历史重放。同一事务修改的字段之外的独立值 SHALL 保持有效。

Gizmo SHALL 在同一 Scene 和运行期实体代上连续预览。正常释放使用最后接受的本地值。保存、脏标记、受影响的世界变换及静态内容版本 SHALL 沿 Scene 已有事务合同响应实际值变化。仅改变工具、轴空间或选择时 SHALL 只更新相应会话状态。

#### Scenario: Preview several values and finish once
- **WHEN** 用户在同一滑块上完成跨数帧的拖拽，中间给出多个比例
- **THEN** owner 收到各有效帧最后的比例，释放后一次 Undo 恢复拖拽前的请求，一次 Redo 恢复最终请求

#### Scenario: Cancel an interrupted edit
- **WHEN** 活动拖拽收到取消输入，或输入失效边沿使活动交互终止
- **THEN** 该事务恢复首个请求值并丢弃未提交记录，迟到的拖拽或释放事件无法再次应用旧编辑，既有撤销重做记录保持有效

#### Scenario: Complete an edit with no net change
- **WHEN** 用户结束拖拽时比例已回到开始时的值，或离散操作提交当前值
- **THEN** 历史条数和可重做分支保持原状

#### Scenario: Commit an Inspector value when switching controls
- **WHEN** 用户在 Inspector 的一个轴输入有效数值，点击另一个字段或同一向量的另一轴，并修改该新控件
- **THEN** 旧控件的末值先完成提交，新手势从已接受的状态开始，两次有净变化的编辑按各自完成顺序撤销和重做

#### Scenario: Replay a completed navigation gesture
- **WHEN** 一次已捕获的导航手势连续更新主 View 位姿并正常结束，随后执行 Undo 和 Redo
- **THEN** 一条历史通过 View 请求分别恢复起始和最终位姿，Scene 文档和静态内容版本保持原值，变化由 View 的相机及持久化 revision 表达

#### Scenario: Replay a gizmo drag with a rejected final sample

- **WHEN** 同一拖拽在多次 CPU 帧边界应用合法变换，中途暂缺可用绘制槽，最后一个预览被拒绝，随后用户正常释放
- **THEN** 手势在可交互期间仍逐帧结算，释放使用最后接受值，只增加一个有净变化的历史条目。Undo/Redo 通过 Scene 分别恢复首值和该末值，静态内容改变按现有规则影响历史

#### Scenario: Retire an interrupted gizmo without writing to a replacement

- **WHEN** 拖拽开始后选择、目标或文档生命周期改变，随后收到旧目标的拖动与释放
- **THEN** 对仍有效的原目标按取消合同恢复首值。被删除或替换的目标只退役手势，迟到事件不能编辑新选择或复用槽中的实体，也不形成历史条目
