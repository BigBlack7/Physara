# Spec Delta

## MODIFIED Requirements

### Requirement: Inspect typed opaque surface previews for the current view

编辑者 SHALL 能在主 View 的普通受光结果旁选择一种表面预览。三种策略在拥有可采样的配对主 D32 时 SHALL 提供标明近端为 1 的 Reverse-Z 深度。在完整不透明表面可交付时，三种策略 SHALL 提供世界着色法线、过滤后的感知粗糙度及按可用范围选择的代表性深度层级。Deferred 的最终表面可交付时 SHALL 继续提供 G0 线性基色与 AO、G1 核心金属度、G2 预曝光自发光和 G3 路由。前向策略的 GBuffer 专属选项显示当前不可用原因。

预览 SHALL 在同图以类型化读取将当前资源转换为普通可采样颜色，再通过显式图读取交给 UI。深度、法线、核心参数和路由 SHALL 使用同一生产 View 的实际渲染栅格、有效矩形及各自的最终版本。预览 SHALL 明确标示当前通道与颜色含义。默认深度灰阶用 `[0,1]` 设备深度值，值为 0 时保留其数值语义。层级预览 SHALL 标示所选 mip 及其实际像素尺寸，将该级映射回源有效矩形，并区分无效背景和有覆盖的零深度。越界或未交付的级 SHALL 显示可辨原因。G3 路由以有区别的颜色区分核心、Unlit、不透明前向扩展与无覆盖，资格扩展位不改变路由颜色。G0、G1 金属度、G2 只在最终核心分类有效时显示核心材质值。辅助覆盖处 SHALL 仍能检查最终法线、粗糙度及其路由。留边 SHALL 保持已定义的预览背景。

当普通主 View 实际消费 SAO 时，三条路径 SHALL 提供名为 Screen AO 的诊断通道，从配对的最终过滤可见性取样。默认灰阶 SHALL 表示 `[0,1]` 可见性，1 为无遮挡。界面 SHALL 保留可区分的 G0 材质 AO 通道。Screen AO SHALL 沿当前普通生产的有效渲染矩形映射，标明所属帧与结果尺寸。无实际 AO 输入或当前专属预览无法交付时 SHALL 显示具体原因。选择此通道只读取普通计划已产生的 AO。选择增强灰阶时 SHALL 仍取同一输入，按图例标明的观察范围显示。

#### Scenario: Inspect the final visible material through a masked auxiliary surface

- **WHEN** Deferred 的前景 Unlit MASK 跨过有不同基色、AO、金属度与自发光的核心接收面，另一块辅助几何被核心遮挡，并选看同一渲染矩形的多个通道
- **THEN** 孔洞和遮挡处显示实际胜出的核心数据，前景覆盖处保留 Unlit 标记、最终 G1 法线和粗糙度，核心专属通道以无有效核心值表示。可识别整数路由类别的输出通过普通颜色采样进入 UI。

#### Scenario: Inspect reverse depth on each strategy and classify a covered far plane

- **WHEN** 有有效主 D32 的相同单样本 View 轮换三策略，固定比例相机的有效图像中包含 D32 为 0 的有限远面与空白
- **THEN** 三种策略的深度预览各自按当前渲染像素显示近深度与零深度。共同表面的法线及层级预览通过覆盖区分有效远面和空白。Deferred 的路由仍标识当前分类。图像外留边保持背景。前向的 GBuffer 专属选项报告缺少当前输入。

#### Scenario: Inspect the selected live level after a range change

- **WHEN** 从同一非对称奇数尺寸矩形依次选择相邻的两个有效 mip，随后渲染布局缩小到已选级超出合法范围
- **THEN** 每个正常接受的有效预览标示同帧的 mip、尺寸及采样结果。超界请求显示当前原因和可用范围。选择合法级后使用新布局的对应内容。

#### Scenario: Inspect the screen visibility sampled by the current opaque lighting

- **WHEN** 主视口在配对的正常 AO 帧中打开或裁剪 Screen AO 预览，随后直接切换不透明路径或关闭 AO，并存在不同材质可见性的 G0 样点
- **THEN** 实际可消费的预览显示同次普通票据使用的屏幕可见性及当前尺寸。Deferred 的材质 AO 仍能在自己的通道观察。关闭 AO 或缺少匹配输入时有相应占位。固定场景、相机、实际 AO 计划及 Shader 代时，预览变化只改变诊断消费，普通 HDR、主 D32 和生产兼容性维持同一结果。

### Requirement: Inspect typed temporal, environment and shadow resources for the main view

Surface Preview SHALL 在既有表面和 Reverse-Z 深度选项外提供以下当前主 View 诊断通道。图像 SHALL 标明输入类型、源代和匹配的 View/提交、选中子资源、实际源尺寸、预览尺寸及显示含义。

| 通道 | 有效来源与显示 |
|---|---|
| TAA Validity | 当前正常 TAA 实际生成的 `R8_UINT` 有效性图。整数按 texel 读取，将原始覆盖、原始反应性和稳定可靠三位分别映为 R、G、B，零值为黑，画布留边保留诊断背景。 |
| Environment Face | 当前普通场景实际使用的天空环境 cubemap。按已定义的 `+X / -X / +Y / -Y / +Z / -Z` 面序读取源 mip 0，保留所选面约定的方向，在预览内按每通道 `max(x, 0) / (1 + max(x, 0))` 映射场景线性辐亮度。 |
| Directional Shadow Layer | 当前普通 View 的已准入方向灯级联对应的已定义 `D32` 阴影 array 层，显示实际层、级联和光源身份。默认以同层的 `[0,1]` 常规设备深度显示灰阶，远端和清除值为 1。可按标明的观察范围增强同层灰阶。 |

新增通道 SHALL 仅在该来源本轮可交付时显示匹配内容。禁用效果或角色缺失、版本过期、索引超出实际范围、设备或 Shader 限制、预算顺延及可确认失败 SHALL 以相应的当前状态与原因显示。通道的显示变换 SHALL 局限于诊断颜色。普通颜色、深度、历史、路径和显示质量 SHALL 按既有生产及接受条件交付。

#### Scenario: Inspect distinct integer bits, cube faces and array layers
- **WHEN** 正常主 View 交付具有可区分有效位的 TAA 图、面序可辨的环境和至少两个内容不同的方向阴影层，用户选择各通道及其受支持的子资源
- **THEN** 名称与像素分别对应当前 R8_UINT 位、指定立方体面和方向阴影层，源尺寸与预览尺寸可区分，普通主 View 仍交付同口径颜色和深度

#### Scenario: Resolve the current producer after effects or inputs change
- **WHEN** 当前输入曾可用，用户关闭 TAA、切换环境请求，或使已选择的阴影层超出新有效范围，随后恢复其中一项合格输入
- **THEN** 各通道显示现在的 Pending、失败与不可用原因，恢复后只显示匹配新生产或资源代的内容。先前的回执只描述其原票据

## ADDED Requirements

### Requirement: Inspect a surface without obscuring or changing its source

Surface Preview SHALL 在普通主视口旁提供等比适配、放大、查看放大后的其它区域和复位，保留通道、mip、立方体面和方向光级联选择。无需手动停靠或调整场景参数即可查看。有效图像上 SHALL 不叠放说明文字。图旁可展开或收起图例与元数据，仍能识别通道、显示范围和是否可用。查看时可核对当前候选来源、有效尺寸、子资源、含义及已确认的票据。上一回执只说明原图。无图时保留可辨认的原因或原有容量限制下的空画布和诊断。

对归一化标量通道，默认和复位 SHALL 保留原灰阶。用户可显式选取有限的黑白端点 `0 ≤ low < high ≤ 1`。有效值按 `clamp((x − low) / (high − low), 0, 1)` 映至线性诊断灰阶，图例 SHALL 标明端点及原量含义。无效输入需给出原因并保留最后有效范围。无效背景、留边和非标量通道保持原解释。切换通道或来源时，显示参数、图例及回执必须能与本次实际选项对应。

缩放、观察范围及图例 SHALL 仅影响会话中的诊断展示。不得修改场景、选择、撤销历史、取景、画质请求、普通颜色与深度或既有历史资格。不得仅为放大提高生产分辨率、激活已关闭效果或绕过预览准入。预览输入归当前控件，不能穿透为视口拾取或导航。

#### Scenario: Enlarge a directional layer in a compact panel

- **WHEN** 在 360×320 级别的可见面板中从一个有内容的方向光级联切到另一层，放大、移动观察区域、收展图例再复位
- **THEN** 可见图像不受说明遮挡，能核对该灯、级联、实际层、源与预览尺寸、常规深度方向及原票据。放大后可查看边缘，复位恢复完整比例，主视口仍可见

#### Scenario: Resolve faint occlusion without changing the authored radius

- **WHEN** 在 Screen AO 选择 0.8 至 1 的范围，查看可见性 0.9 的样点，再输入相等、反向或非有限端点并复位
- **THEN** 该点增强后在线性诊断颜色中约为 0.5，非法输入不替换有效显示，复位后约为 0.9。实际 AO、G0 材质 AO、普通 HDR、主深度和撤销历史不因查看变化

#### Scenario: Keep a range change local to its channel and frame

- **WHEN** 调整阴影灰阶后切换到 TAA 有效性、环境面或路由，再选到已失效的层，随后恢复或全裁剪
- **THEN** 位、方向与分类颜色保持原语义，失效时不套用旧图或旧标签。恢复后只交付匹配的新图，完全裁剪后停止专属工作，在途引用照常退休
