# Spec Delta

## ADDED Requirements

### Requirement: Route a pick from the accepted main viewport image

主视口 SHALL 将当前输入批次中未被消费的非 Alt 主键首次按下解释为一次单选替换请求。按下的实际逻辑位置 SHALL 命中当前顶层可交互视口及裁剪后的有效图像，图像来自与当前 Scene、View、取景和布局匹配的正常接受帧。文本、模态、其它拥有输入的控件、活动相机或 Gizmo 捕获及可启动的 Gizmo 手柄 SHALL 沿统一输入归属优先。Alt 主键、导航按钮和单独的移动或释放 SHALL 由原有路由处理。同批的正常按下与释放 SHALL 仍能产生一次拾取。

请求 SHALL 从已接受图像的有效显示矩形得到稳定归一化位置，使用匹配的有效渲染矩形与生产相机映射到一个左上原点整数像素。窗口逻辑坐标只转换一次，实际渲染 jitter 只在渲染像素空间应用一次。留边、全裁剪、占位、测试图、诊断输出、只读旧色和文档冻结时的按下均无拾取资格。输入处理 SHALL 只产生意图和 CPU 图标候选，完成结果由后续帧交付。

#### Scenario: Give the press to one current input owner

- **WHEN** 用户依次在当前 Gizmo 手柄、被浮动面板盖住的图像和可交互图像内按主键，最后一次按下与释放同批到达且后续事件移动了光标
- **THEN** 手柄和浮动面板按现有归属消费各自事件，只有最后一次按下产生拾取，位置使用该按下事件

#### Scenario: Reserve modified and captured input for navigation

- **WHEN** Alt 主键、已捕获相机的输入和普通无捕获主键依次落在同一有效位置
- **THEN** 只有普通无捕获主键产生拾取，相机、Gizmo 和文本各按当帧资格处理自己的输入

#### Scenario: Map the accepted image through fit, scale and clipping

- **WHEN** 带留边及裁剪的主视口采用非整数窗口比例、非满 render scale 和带偏移的采样矩形，点击一个有效标记及其旁边的留边
- **THEN** 有效点落到该标记对应的一个渲染像素，留边无请求。仅显示旧安全图像或诊断图像时，曾经有效的位置也无请求
