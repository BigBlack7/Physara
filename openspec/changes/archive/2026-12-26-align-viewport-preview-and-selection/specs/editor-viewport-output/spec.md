# Spec Delta

## MODIFIED Requirements

### Requirement: Draw stable grid and entity icons over the current scene image

主视口的编辑叠加 SHALL 在新会话默认开启。开关在会话内保留，独立于文档、视口显隐、布局专注与预览选择，切换不改变选择、保存状态或撤销历史。关闭时 SHALL 隐藏世界网格、场景图标、轮廓和变换手柄，保留模式说明、限制、当前名称和恢复入口。材质和阴影诊断期间同样隐藏这些编辑标记，返回受光后沿用开关值。

开启编辑叠加且具备当前普通受光显示色与配对深度的主视口 SHALL 在有效图像内显示世界网格、可见灯及相机的图标。网格以世界 XZ 平面为基准，图标锚点来自当前 Scene 的世界位置并区分灯与相机。Gizmo、网格和图标定位 SHALL 使用本 View 的稳定投影。网格点及图标锚点的遮挡 SHALL 使用同次生产相机的 Reverse-Z 采样投影、实际渲染矩形和实际 jitter 读取本轮配对深度。显示画布和渲染栅格分别按各自像素中心及有效矩形换算。留边、图像裁剪外、投影无效或位于相机后的几何 SHALL 退出对应显示。图标使用当前选择作显示提示，选择入口仍由会话管理。

#### Scenario: Keep visible marks aligned with a scaled jittered view

- **WHEN** 同一带前景遮挡物的场景在有留边的主视口以小于 1 的 render scale 显示，当前投影为透视或正交，TAA 采样偏移改变
- **THEN** 可见网格和图标锚点跟随稳定图像，遮挡按本帧深度版本、有效渲染矩形和采样偏移判定，前景遮住其后的标记，留边保持已定义的背景

#### Scenario: Pick through an intentionally hidden icon

- **WHEN** 一个可见灯图标位于可选模型上方，用户关闭叠加并在匹配画面点击原图标位置，随后重新开启
- **THEN** 关闭期间只对可选几何或背景解析，隐藏图标和手柄没有命中区域。重新开启后，实际呈现且通过遮挡判定的图标重新取得原有优先级

#### Scenario: Remember the overlay choice across diagnostic views

- **WHEN** 用户分别以开、关两种状态进入材质或阴影诊断并返回受光，再打开另一文档
- **THEN** 诊断期间仍有模式与返回入口。回到受光及换文档后按本会话选择显示，无旧文档的选中标记，下一会话重新默认开启

### Requirement: Outline the visible coverage of the selected entity

仅在普通受光且启用编辑叠加时，主视口 SHALL 按当前选择的运行期实体身份，为该实体本轮实际可绘表面显示轮廓。轮廓 SHALL 来自与正常绘制配对的静态几何和有效材质覆盖，按当前显示像素邻域识别可见边缘。遮挡使用同 View 的配对深度，深度包含实际写入的折射入口。普通 BLEND 依其正有效覆盖加入选中表面，遮挡仍由写入配对深度的表面提供。主视口 SHALL 保留 MASK 孔洞、正确绕序和前景遮挡。选择实体失效、变为隐藏或没有匹配绘制时，轮廓 SHALL 随该资格消失。

叠加 SHALL 在 ToneMap/ColorGrading、实际 AA 和空间缩放之后在 display-linear 域合成，颜色编码沿存储和窗口合同执行。选择及绘制叠加仅更新编辑器显示，View 的物理显示色、HDR、深度、曝光与时域生产者仍由其原生产链交付。

#### Scenario: Outline a visible masked selection without highlighting another instance

- **WHEN** 当前选中实例和另一同源实例共用模型，选中实例有实例覆盖、MASK 孔洞及局部前景遮挡，随后将选择切到另一实例或删除目标
- **THEN** 轮廓只随当前选中实体本轮实际可见覆盖出现，孔洞和被挡区域没有填亮，原实体失去选择或退役后对应轮廓消失

#### Scenario: Outline transparency according to its displayed coverage

- **WHEN** 选择含普通 BLEND、透明零覆盖区域或实际写入入口深度的折射表面，且场景中有更近深度生产者
- **THEN** 可见轮廓沿本次接受的颜色几何覆盖与配对深度变化，零覆盖 BLEND 不产生轮廓，普通 BLEND 不成为其它叠加的深度遮挡

#### Scenario: Omit an outline whose coverage cannot be paired

- **WHEN** 当前场景可正常提交，选中重画无法证明位置和覆盖程序与实际物理生产者配对
- **THEN** 当前视口省去轮廓并报告原因，继续使用当次物理色及其余可用标记。程序重新配对后恢复正确轮廓

#### Scenario: Stop outlining a selection without discarding it

- **WHEN** 已选中一块有正常可见覆盖的表面，随后关闭叠加、切入诊断或只读旧图，最后恢复到启用叠加的匹配受光图
- **THEN** 中间各图不显示选择轮廓。实体仍存活且没有新选择时保持其身份，恢复后只标出本次实际可见的部分
