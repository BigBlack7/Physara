# Spec Delta

## ADDED Requirements

### Requirement: Explain preview meaning and interaction at the viewport

主视口 SHALL 就地标明实际显示的模式和可用操作，区分新请求、已呈现画面、只读旧图、测试图、占位及其原因。普通受光图 SHALL 说明可见手柄和图标的优先级、几何遮挡、MASK 孔洞和 BLEND 点击穿透。透射仅在物理受光实际写入深度时可选中入口表面。无法直接点选时提供层级选择与聚焦指引。材质与阴影诊断 SHALL 明示视口不可拾取或拖动手柄，并提供可直接操作的返回物理受光入口。尚无匹配结果时也能退出诊断请求。状态变化不得使旧图看起来已经换成新模式。

图例 SHALL 对应实际显示的内容。Base Color 表示基色，World Normal 表示映射到 RGB 的世界着色法线，Material Channels 标明 R 为材质遮蔽、G 为感知粗糙度、B 为金属度，Emissive 表示线性自发光。材质诊断须说明 Unlit 沿用基色。Direct Lighting 说明直接光与自发光及线性限幅，Physical Lighting 说明物理显示和实际环境用途。阴影诊断按真实级联或局部灯类型解释。关键信息 SHALL 无需悬停或查看源码即可获得，窄窗可展开详情。

#### Scenario: Read material channels without guessing the Unlit pixels

- **WHEN** 用户在含标准材质和 Unlit 几何的场景依次切换四种材质预览，并在窄窗查看 Material Channels
- **THEN** 图例跟随实际画面，可读出三个通道与 Unlit 例外、不可拾取提示和返回动作，不把 R 解释成屏幕空间 AO

#### Scenario: Explain a shadow override and its fallback

- **WHEN** Physical Lighting 请求上叠加方向光级联或局部灯诊断，随后选中的灯失去分配而正常受光画面仍可交付
- **THEN** 诊断期间显示实际阴影类型与交互限制。回退时分别说明诊断不可用原因和已呈现的普通受光模式，交互提示随实际画面更新

### Requirement: Quantify unavailable targets for the displayed preview

主视口 SHALL 使用该画面的场景、View、实际模式及绘制范围，按原因列明未参与当前预览的对象数量。对诊断视图说明整幅不可拾取的范围和受影响数量。以本视图裁剪后进入准备的实体为对象，同一实体多槽不重复计作多个对象。全部缺席与部分源 Primitive 缺席 SHALL 可区分，分原因的槽数须标单位。不得将被视锥剔除、作者隐藏、像素遮挡、投影只覆盖 MASK 孔洞或批次合并当成模式跳过。普通 BLEND 参与颜色但点击穿透时 SHALL 与缺席分开解释。

缺席数量与原因 SHALL 在当前视口可见，不能依赖先选中缺席对象。只读旧图沿用原身份，尚未取得完整结果时 SHALL 说明未确认或受限原因，不借用上一受光票据补数。完成准备却全部跳过时仍须能查本次拒因与已知数量，保留恢复入口。预览诊断不确认该对象的正常受光角色。

#### Scenario: Explain two missing transmission targets among twelve spheres

- **WHEN** 同一画幅内十二个单槽球体都可在物理受光下绘制，其中一颗薄壁透射、一颗体积透射、一颗普通 BLEND，用户切到 Base Color 再切 Direct Lighting
- **THEN** 物理受光显示十二球。后两种模式各显示其余十球，明确两个对象因透射需要 Physical Lighting 而缺席。基色图标明十二个候选对象均不可拾取，直接光可拾取合格对象。普通 BLEND 仍显示且未计入缺席，返回物理受光后两颗透射球恢复可见且入口表面可选

#### Scenario: Separate partial support from culling and stale counts

- **WHEN** 一个实体有一个正常槽和两个仅物理受光能绘制的透射槽，同源另一实例在视锥外，切换到材质诊断后又遇到一次布局变化与旧图回退
- **THEN** 诊断图中该实体仅部分缺席，可识别受限的两个槽，视锥外实例不计。回退期间旧图统计属于旧画面，新的模式与布局需等匹配结果

#### Scenario: Return from a preview with no eligible draws

- **WHEN** 只有活动透射几何的场景切到不支持透射的材质模式，准备已确认所有候选均被跳过
- **THEN** 显示本次已知缺席数量、透射条件和不可交付原因，旧色或占位不假装已显示诊断图。用户可直接请求返回物理受光
