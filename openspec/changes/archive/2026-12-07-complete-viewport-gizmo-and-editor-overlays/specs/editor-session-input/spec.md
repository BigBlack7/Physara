# Spec Delta

## ADDED Requirements

### Requirement: Route a gizmo drag in the current viewport

新手势 SHALL 使用当前输入批次中有资格的非 Alt 主键首次按下。按下的逻辑位置须位于当前顶层可交互视口的裁剪区与有效图像的交集，并命中当前选择的手柄。图像须来自与当前 Scene、相机、View 请求和布局匹配的正常接受帧。该帧须已实际绘制手柄。留边、测试图、标记为旧色的安全 UI 与占位均无 Gizmo 启动资格。

会话 SHALL 沿统一输入归属分配主键、导航按钮及快捷键。Alt 主键仍按 Orbit 归属处理。相机已取得捕获时，新 Gizmo SHALL 等待其释放。活动 Gizmo 在自身归属期间消费拖动和结束，使用逻辑指针和普通光标模式，越过图像边界时保留最近合法预览。仅正常释放结束并提交，释放后的同批移动不属于该事务。文本或模态取得业务输入优先权时 SHALL 结束被取代的手势。

Esc、失焦/暂停、隐藏或全裁剪、View/图像布局或取景依据失效、文档冻结或替换、以及选择或原目标失效 SHALL 取消活动手势。取景与布局依据仍有效时，活跃手势 SHALL 能跨自身预览产生的 Scene 版本和暂时的绘制槽等待继续。取消后 SHALL 由下一次有资格且新的按下重新开始。

#### Scenario: Keep navigation and gizmo presses exclusive

- **WHEN** 光标在手柄上，先用 Alt 主键开启 Orbit，在相对光标期间尝试开始 Gizmo，释放后再以普通主键操纵手柄
- **THEN** Orbit 捕获期间只更新导航位姿。其后正常主键只编辑选中实体，活动 Gizmo 期间导航和 Undo/Redo 不会响应同一输入

#### Scenario: Use the eligible press point inside the fitted image

- **WHEN** 固定宽高比的视口有留边，实际窗口像素比例与 render scale 不同，同批按钮坐标和最后的光标坐标不同，或同一位置被上层面板遮挡
- **THEN** 只有来自可见手柄的有资格按下能够开始。留边、遮挡和旧布局不因此命中，手柄位置与可见图像的同一逻辑点相符

#### Scenario: Cancel a drag when input or its viewport becomes invalid

- **WHEN** 活动拖拽收到 Esc、同批失焦后恢复、或因面板隐藏、布局改变或模态接管失去资格，随后输入包含旧移动及释放
- **THEN** 活动编辑按取消合同收束，捕获状态清除。恢复当前匹配图像后须有一次新的合格按下才能编辑

#### Scenario: Continue a drag across a derived culling distance change

- **WHEN** 无限远透视视口接受同一活动手势的新枢轴，场景边界改变了裁剪远面，实际取景及图像布局仍有效
- **THEN** 手柄跟随接受的枢轴，后续移动和释放仍属于同一事务。实际镜头变化仍触发取消
