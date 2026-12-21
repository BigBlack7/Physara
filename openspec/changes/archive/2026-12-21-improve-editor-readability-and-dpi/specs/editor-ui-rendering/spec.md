# Spec Delta

## ADDED Requirements

### Requirement: Render distinguishable editor text and opaque menus

编辑器 SHALL 在 OpenGL 和 Vulkan 的窗口及对应 `FrameOutput` 中清楚呈现英文名称、路径、数字、单位与符号。菜单及子菜单的内容区 SHALL 遮住后方的文字和画面。纯 `ViewOutput` SHALL 保持不含工作区内容。

#### Scenario: Read similar names on screen and in a capture

- **WHEN** 用户在层级和详情中查看 `Key Light 01` 与 `Key Light 10`，在资产列表查看带有百分号、字面 `##` 和相近后缀的合法路径，并捕获窗口画面
- **THEN** 可见文本保留原义，相近名称能直接辨认，符号不会吞掉后缀。窗口和窗口截图中的相同区域一致，纯视口截图没有这些控件

#### Scenario: Open menus over contrasting content

- **WHEN** 在亮暗交替的视口及密集文字上展开菜单和子菜单，切换焦点或悬停到禁用项
- **THEN** 面板后方内容不能透过菜单主体读出，行文字、焦点、选中标记和禁用态清楚，字形边缘保留正常覆盖率

#### Scenario: Preserve the source when a glyph is unavailable

- **WHEN** 已有场景中的名称含当前字体无法呈现的字符，用户查看完整名称或路径并选取该项
- **THEN** 用户可通过缺字标识或原文预览辨认目标，视图中的替代文本不会改变原值或选取身份

### Requirement: Keep text legible through display scale transitions

显示缩放改变时，编辑器 SHALL 为当前字号提供清晰的文字和与之匹配的裁剪。重复调整尺度时，字体图集和上传 SHALL 保持在既有资源预算内，遵守上传确认和在途引用寿命。

#### Scenario: Return to a previous display scale with live previews

- **WHEN** 在有缩略图或预览的工作区反复跨越 100% 和 150% 显示器，回到原缩放和窗口尺寸
- **THEN** 正文、细小数字和相邻行不发虚、不叠字，边缘不会错裁。旧图集仍被引用时保持有效，资源使用不会随往返次数无界增长

#### Scenario: Interrupt a font texture replacement

- **WHEN** 在途工作仍引用旧图集，新字号所需上传被裁剪、取消或提交失败
- **THEN** 旧工作在实际完成前仍有有效资源，未接受的内容不获确认，临时身份撤回，后续可安全重试或依原有失败合同收拢退出
