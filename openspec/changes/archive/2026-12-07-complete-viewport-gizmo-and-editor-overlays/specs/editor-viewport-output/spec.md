# Spec Delta

## ADDED Requirements

### Requirement: Draw stable grid and entity icons over the current scene image

具备当前正常场景显示色与配对深度的主视口 SHALL 在有效图像内显示世界网格、可见灯及相机的图标。网格以世界 XZ 平面为基准，图标锚点来自当前 Scene 的世界位置并区分灯与相机。Gizmo、网格和图标定位 SHALL 使用本 View 的稳定投影。网格点及图标锚点的遮挡 SHALL 使用同次生产相机的 Reverse-Z 采样投影、实际渲染矩形和实际 jitter 读取本轮配对深度。显示画布和渲染栅格分别按各自像素中心及有效矩形换算。留边、图像裁剪外、投影无效或位于相机后的几何 SHALL 退出对应显示。图标使用当前选择作显示提示，选择入口仍由会话管理。

#### Scenario: Keep visible marks aligned with a scaled jittered view

- **WHEN** 同一带前景遮挡物的场景在有留边的主视口以小于 1 的 render scale 显示，当前投影为透视或正交，TAA 采样偏移改变
- **THEN** 可见网格和图标锚点跟随稳定图像，遮挡按本帧深度版本、有效渲染矩形和采样偏移判定，前景遮住其后的标记，留边保持已定义的背景

### Requirement: Outline the visible coverage of the selected entity

主视口 SHALL 按当前选择的运行期实体身份，为该实体本轮实际可绘表面显示轮廓。轮廓 SHALL 来自与正常绘制配对的静态几何和有效材质覆盖，按当前显示像素邻域识别可见边缘。遮挡使用同 View 的配对深度，深度包含实际写入的折射入口。普通 BLEND 依其正有效覆盖加入选中表面，遮挡仍由写入配对深度的表面提供。主视口 SHALL 保留 MASK 孔洞、正确绕序和前景遮挡。选择实体失效、变为隐藏或没有匹配绘制时，轮廓 SHALL 随该资格消失。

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

## MODIFIED Requirements

### Requirement: Resolve a stable viewport token to the current output version

编辑器的主视口 SHALL 在其生命周期内保持稳定的 `ViewId` 和逻辑 `UiTextureId`。视口纹理注册 SHALL 关联 View 身份及显示色角色，当前帧的采样绑定 SHALL 解析到该 View 的有效输出代。测试图与 Forward 预览 SHALL 通过同一显示色角色和稳定 token 提供，输出代携带本帧内容种类和预览模式。视口布局变化及重新显示 SHALL 沿用逻辑身份。已发工作使用的旧纹理和绑定 SHALL 保留至相应完成或受控收拢。

正常帧 SHALL 使用匹配当前请求的输出。当前正常场景若交付可用编辑叠加，同一 token SHALL 采样基于当前物理输出的本图编辑合成色。若无匹配叠加，正常视口 SHALL 显示可交付的场景色。所需叠加生产暂不可用时，界面 SHALL 提供当前原因。诊断测试图、占位和安全 UI 的旧色 SHALL 按各自合同显示，只使用自身的图像内容及状态说明。

独立安全 UI 图 SHALL 显式选择同一 View/角色上次成功接受、内容未被覆写且状态可验证的输出; 该只读旧输出可以按当前面板矩形显示, 即使尺寸或请求代不同, 但 SHALL 标识为上次有效输出。该选择不允许过期 token、其它 View 或未接受候选冒充旧输出。安全图 SHALL 为其重新建立本图采样绑定, 长期状态不保存旧 GraphId。无符合条件的旧输出时 SHALL 使用带原因的占位。

#### Scenario: Resolve the same viewport token after a resize
- **WHEN** 视口由一个有效尺寸变为另一个有效尺寸, 旧代仍被先前的提交采样
- **THEN** 已准备的新正常帧用同一 token 解析新尺寸对应的输出代, 旧提交继续持有原纹理和绑定, 真实完成后原代可退休

#### Scenario: Resolve an expired or missing viewport binding
- **WHEN** UI 引用已失效的会话或 View 身份, 或正常帧没有与请求匹配的可用输出且未选择独立安全 UI 图
- **THEN** 视口呈现可辨认且带原因的占位, 过期的 token 和输出代不能解析到其它 View 或被复用的纹理

#### Scenario: Show a retained output after a resized candidate fails
- **WHEN** 新尺寸或比例的主图失败, 安全图选择同一 View 已接受的旧尺寸输出, 且旧输出仍被此前提交引用
- **THEN** 当前面板只读显示旧像素并明确标注恢复状态, 两次提交均保有各自依赖, 新候选没有覆写旧输出, 正常帧恢复后才可按当前请求发布新代

#### Scenario: Use the same viewport token for the first accepted scene preview
- **WHEN** 空文档的测试图已获接受，随后当前文档为同一主 View 提供可绘静态场景
- **THEN** 首次接受的 Forward 预览通过原 token 显示，标识与本次像素的实际模式一致，旧测试图保持自身输出代和接受记录

#### Scenario: Use clean retained color before a new overlay can be accepted

- **WHEN** 已有带叠加的正常显示，随后尺寸或相机改变且安全 UI 只能显示旧色，最后当前请求的正常图获接受
- **THEN** 稳定 token 在安全图绑定只读的旧物理颜色及恢复标签，当前手柄无命中资格。恢复正常后，叠加只使用该次当前图的颜色、深度、布局及选择
