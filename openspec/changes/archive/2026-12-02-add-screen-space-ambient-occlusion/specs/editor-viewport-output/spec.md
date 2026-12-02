# Editor Viewport Output Delta

## ADDED Requirements

### Requirement: Edit ambient occlusion and see its accepted state

主 View 的现有 Renderer 设置 SHALL 提供屏幕 AO 开关、质量档、世界半径、bias 和强度。面板 SHALL 使用当前合法请求和对应 Scene/View 身份。它 SHALL 分别显示请求、当前准备原因及最近匹配的正常帧实际采用的 AO 状态与档位。尚无有效普通回执时 SHALL 标明未确认。此前输出仍被沿用时 SHALL 显示其旧身份，带中性退路的正常提交 SHALL 标明该轮实际未启用 AO 及原因。

#### Scenario: Distinguish a requested ambient occlusion change from the frame using it

- **WHEN** 编辑者在 AO 设为开启时修改质量，先遇到不可准备或旧图回退，再提交带中性退路的普通图，最后准备出满足请求的正常图
- **THEN** 请求在整个过程中保持可辨认。旧图保持其原有效配置及身份。成功的中性帧显示实际关闭与原因，之后的匹配正常帧才确认请求档位。

## MODIFIED Requirements

### Requirement: Inspect typed opaque surface previews for the current view

编辑者 SHALL 能在主 View 的普通受光结果旁选择一种表面预览。三种策略在拥有可采样的配对主 D32 时 SHALL 提供标明近端为 1 的 Reverse-Z 深度。在完整不透明表面可交付时，三种策略 SHALL 提供世界着色法线、过滤后的感知粗糙度及按可用范围选择的代表性深度层级。Deferred 的最终表面可交付时 SHALL 继续提供 G0 线性基色与 AO、G1 核心金属度、G2 预曝光自发光和 G3 路由。前向策略的 GBuffer 专属选项显示当前不可用原因。

预览 SHALL 在同图以类型化读取将当前资源转换为普通可采样颜色，再通过显式图读取交给 UI。深度、法线、核心参数和路由 SHALL 使用同一生产 View 的实际渲染栅格、有效矩形及各自的最终版本。预览 SHALL 明确标示当前通道与颜色含义。深度灰阶用 `[0,1]` 设备深度值，值为 0 时保留其数值语义。层级预览 SHALL 标示所选 mip 及其实际像素尺寸，将该级映射回源有效矩形，并区分无效背景和有覆盖的零深度。越界或未交付的级 SHALL 显示可辨原因。G3 路由以有区别的颜色区分核心、Unlit、不透明前向扩展与无覆盖，资格扩展位不改变路由颜色。G0、G1 金属度、G2 只在最终核心分类有效时显示核心材质值。辅助覆盖处 SHALL 仍能检查最终法线、粗糙度及其路由。留边 SHALL 保持已定义的预览背景。

当普通主 View 实际消费 SAO 时，三条路径 SHALL 提供名为 Screen AO 的诊断通道，从配对的最终过滤可见性取样。灰阶 SHALL 表示 `[0,1]` 可见性，1 为无遮挡。界面 SHALL 保留可区分的 G0 材质 AO 通道。Screen AO SHALL 沿当前普通生产的有效渲染矩形映射，标明所属帧与结果尺寸。无实际 AO 输入或当前专属预览无法交付时 SHALL 显示具体原因。选择此通道只读取普通计划已产生的 AO。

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
