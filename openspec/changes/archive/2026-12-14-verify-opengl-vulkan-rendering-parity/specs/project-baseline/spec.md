# Spec Delta

## ADDED Requirements

### Requirement: Qualify backend profiles against real device and window capabilities

双后端一致性验收 SHALL 分别列出 OpenGL 与 Vulkan 的产品最低能力条件和实际验证环境。每项结论 SHALL 关联操作系统、GPU、驱动、API、必要功能与实际启用项、所用队列和窗口、格式用途与样本、绑定和工作规模限制，以及对应操作的结果。设备侧、窗口侧和特定渲染配置的资格 SHALL 分开判断。声明实测通过的设备 SHALL 有匹配的真实操作证据。各项下限 SHALL 以真实功能、用途和活动布局需求为依据，并有缺项时的拒绝对照。受控缩减能力不构成相应硬件通过的证据。缺少指定环境时该项保持待验收。

用户对同一设置的请求 SHALL 能追溯到各自实际输出的有效设置或具体的拒绝、等待及降级原因。只有符合已有合同的退路才有资格按其实际范围验收。任一后端的限制不得缩减另一后端已支持的配置，或使某项必需工作静默缺失。

#### Scenario: Separate offscreen success from product admission
- **WHEN** 一台设备可完成离屏绘制和读回，但缺少窗口必需条件，另一台设备可实际启动所选后端并呈现
- **THEN** 记录分别保留前者的离屏范围和窗口缺项、后者的实际窗口及呈现结果。两台设备的能力不能合并，未实测的更低配置仍无通过结论

#### Scenario: Distinguish a supported fallback from a comparable output
- **WHEN** 两端请求相同效果，其中一端的实际用途组合或活动绑定需求超限
- **THEN** 能从该端的限制和可见原因核对被拒、保留的原输出或确实生效的合法退路。另一端保留自身可用范围。不同有效配置不计为原请求的等价结果，必需配置的缺口仍可查

### Requirement: Compare matched native frames across OpenGL and Vulkan

同一候选的两后端 SHALL 对正常单样本 Physical Lighting 下 Forward、Forward+、Deferred 各自的 None、FXAA、1:1 HDR TAA 提供成对原生结果。每对 SHALL 对齐固定场景及依赖、实际 Shader 内容、相机、曝光、灯和环境、有效质量、渲染与显示矩形、历史前驱及适用的采样相位。各侧 SHALL 从自身 View 和正常接受票据追溯到实际生产的颜色、深度及成功呈现的窗口。旧色、诊断或安全 UI、未接受候选及仅完成录制的图不得替代目标帧。

验收 SHALL 按阶段在取得结果前登记比较域、有效区域、独立预期、格式量化或算法误差界及边缘规则。对定义域内的样点，离散身份、覆盖类别和数据归属 SHALL 正确，数值 SHALL 有限且在对应界内。记录 SHALL 可复核候选与运行输入、配对依据、比较规模、极值、越界位置和限制。必需结果缺失、工作被省略或无法解释的超差 SHALL 阻止相应验收。

#### Scenario: Match the nine effective combinations by production identity
- **WHEN** 两端在不同的提交编号及等待轮次下接受同一系列路径和 AA 设置，期间某轮仍展示先前输出
- **THEN** 九组各按真实生效的帧及相位配对。可核对时域前 HDR 及代表性 D32、适用的稳定历史、显示变换实际输入、干净视口及含 UI 窗口。保留旧色的一轮不填补新组合

#### Scenario: Detect a localized error in an otherwise matching image
- **WHEN** 连续受光区出现少量超界样点，或应可见的物体在两端都未贡献颜色，即使整体平均误差很小
- **THEN** 比较可定位失败的实际阶段、区域和输入。全图平均值、事后扩大边缘区、两个后端相互吻合均不能抵消失败

#### Scenario: Reconcile candidate evidence before claiming parity
- **WHEN** 维护者核对一份较早的读回或一次受控能力对照
- **THEN** 可区分当前实跑、有效输入及环境匹配的复用、受控对照、失败、未覆盖和不适用。程序、资源或实际工作不符的回执不能代替该候选的原生结果

### Requirement: Preserve static geometry and physical contributions on both backends

对共同支持的输入，两后端 SHALL 保持同一静态几何、表面覆盖、目标 glTF 扩展语义、物理单位和光照模型。验收 SHALL 从实际来源、材质和实例追溯到三路径中适用的绘制角色与可辨贡献。两端 SHALL 保持相同的逻辑坐标、深度和图像行序，以及完整的可见灯贡献、阴影、背景、折射和排序混合。比较 SHALL 覆盖有效的非零实例与索引寻址以及真实静态批次。

#### Scenario: Locate distinct instances and oriented surfaces
- **WHEN** 有不同标记的实例和索引区间使用非零起点，非对称画面同时含负缩放、正反面、裁剪、遮罩孔及近远遮挡
- **THEN** 两端均命中预期实例和几何，位置、覆盖、剔除与裁剪正确。主深度按 Reverse-Z 选择可见面，阴影按自身深度约定判断，角标在读回和呈现中的方位一致

#### Scenario: Observe each active extension in its actual role
- **WHEN** 同一批静态 glTF/GLB 样件在三路径中使用已支持的目标扩展，并含可区分的核心材质、Unlit、扩展着色与合法组合边界
- **THEN** 两端保留各自应有的纹理和材质响应、光源与覆盖。Deferred 的辅助着色与核心照明无遗漏或重复。未激活、明确省略和拒绝有可定位结论，不计作有效贡献

#### Scenario: Preserve light and transparent contributions
- **WHEN** 正常局部灯候选和溢出退路分别生效，接收面有方向和局部阴影，另有可区分的天空、薄壁、体积色散及前后两层混合
- **THEN** 两端的受光和阴影符合完整灯集及相应遮挡参考。折射使用透明前背景，吸收和色散可辨，混合顺序与独立合成结果相符，透明前深度和最终代表性深度可分别核对

### Requirement: Preserve temporal, lens and display semantics across backends

两后端 SHALL 使用同一相机与静态内容的时域规则。SSR 消费对应的透明前历史，TAA 消费匹配的颜色与深度，适用的重投影、拒绝、退路和曝光换算 SHALL 可辨。镜头效果和最终显示 SHALL 在正确的上游版本、颜色域和栅格上产生可比较的结果，保持各自接受的 AA 模式和一次窗口编码。

#### Scenario: Track history through motion, exposure and invalidation
- **WHEN** 两端从无历史开始，在同相位积累细节后移动相机、显露后景、改变曝光并做一次影响静态内容的编辑
- **THEN** 可信表面有正确历史贡献，显露及不可靠覆盖按既定规则使用当前数据。SSR 命中与未命中时的环境退路可区分。曝光换算一次，受影响历史从编辑后的首个合格输出重新建立

#### Scenario: Distinguish lens work, display filtering and UI
- **WHEN** 配对帧包含焦平面、近远亮点、超白、灰阶、细边、留边与已知覆盖率的 UI，分别启用景深和 Bloom 并比较实际 AA 输出
- **THEN** 两端的失焦方向、亮部扩散和调色符合对应参考。None 和 FXAA 的零抖动上游可核对，FXAA 只在显示阶段过滤，TAA 交付稳定 HDR。视口以显示线性值参与合成，窗口保留正确裁剪、方向和一次 sRGB 编码

### Requirement: Preserve editor results and completion ownership across backends

两端 SHALL 按实际接受的视图、窗口和请求身份交付拾取与截图，按有效 Shader 代及各自原生完成条件保护图资源、在途读回和关闭中的工作。通过结论 SHALL 有实际选择、解码文件、代际输出、复用及退休结果支持。

#### Scenario: Pick and export the same asymmetric scene
- **WHEN** 在有留边与非对称角标的主视口选择已知实例，再以新选择取代一笔未完成的拾取，并分别保存 SceneHDR、ViewOutput 与 FrameOutput
- **THEN** 两端选择正确且迟到结果不覆盖新意图。EXR 对应有效合成矩形及一次去预曝光的场景线性 RGB，视口 PNG 保留干净画布，窗口 PNG 保留实际 UI，各自尺寸、行序、色码和完成身份正确。截图成功不能代替窗口呈现证明

#### Scenario: Retain the working shader until replacement succeeds
- **WHEN** 在旧代仍有在途工作的开发会话中，先提交失败的 Shader 候选，再提供具有可辨颜色变化的兼容修订
- **THEN** 两端报告失败原因并继续使用上一有效代，完整修订在合格帧一致生效。可核对新旧颜色、使用票据及旧代最后使用后的释放

#### Scenario: Reuse bounded storage and close with outstanding work
- **WHEN** 旧输出仍被持有或设备尚未完成，后续请求遇到池容量限制，随后条件解除，并在另一笔工作仍在途时关闭
- **THEN** 两端均无提前覆盖、越限或错代读回。释放持有且实际完成后容量可安全复用。退出停止新发布并收拢在途工作，原生资源按有效设备或上下文的寿命释放，Vulkan 窗口还满足独立呈现退休条件
