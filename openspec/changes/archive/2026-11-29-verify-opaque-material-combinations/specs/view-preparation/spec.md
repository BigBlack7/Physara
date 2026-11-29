# View Preparation Delta

## MODIFIED Requirements

### Requirement: Preserve opaque appearance across matched supported strategies

Forward、Forward+ 与 Deferred SHALL 在匹配的单样本受光配置下，对同一冻结场景、有效材质与实例、可见灯、相机、曝光、渲染矩形、阴影和环境输入交付等价的不透明画质。最近表面的选择基于现有覆盖和深度合同。具有共同确定胜出者的像素 SHALL 保持相同几何覆盖、最终 Reverse-Z 深度和核心、Unlit 及当前受支持辅助表面的可见性。MASK 及有效实例覆盖 SHALL 影响同一批样点。天空及留边 SHALL 服从同一图像范围和遮挡语义。

等价 SHALL 在正常接受且确认了实际策略的显示前线性 RGBA16F 和配对主 D32 上判定。已定义像素 SHALL 有有限数值。允许的核心 HDR 差异 SHALL 有针对相应输入预先登记的范围，可追溯至 GBuffer 编码、屏幕位置重建、阴影采样或工作色精度。Unlit SHALL 保持共享的颜色与覆盖。使用 Froxel 的路径 SHALL 保留同一有效方向灯和无范围局部灯贡献。溢出或合法的不确定查询 SHALL 用完整可见灯表保持对应画质，受光样点保留可辨认的实际退路。

经校验的 D12 不透明组合 SHALL 在三路径消费相同的有效材质、覆盖、表面框架和叠层顺序。ForwardExtension 与 Unlit 的胜出表面 SHALL 在 Deferred 的最终深度参与同场遮挡，写入约定的辅助表面并取消该像素的核心受光资格。后续颜色 SHALL 使用胜出的 Primitive 及相同的 OPAQUE 或 MASK 采样。最终受光 SHALL 只消费胜出表面的材质数据。已支持组合 SHALL 复用现有 GBuffer 附件，并保留与同次接受的阴影及不透明覆盖对应的深度。

#### Scenario: Compare mixed static surfaces with the matching accepted outputs

- **WHEN** 三策略分别接受匹配的核心静态实例和 Unlit MASK 输入，包含不同实例覆盖、前后遮挡、有限远面和固定比例留下的边缘
- **THEN** 在相同像素得到配对的覆盖、D32 和预曝光线性颜色。孔洞保留后方实际颜色，胜出的 Unlit 保留标准基色，核心的差异落在登记的精度范围内。留边和远面可由范围、覆盖与深度配对独立核对。

#### Scenario: Compare shadowed and unshadowed lighting under one effective profile

- **WHEN** 同一冻结场景的三策略实际消费相同阴影质量、方向光级联和局部阴影组，以及匹配的 IBL、天空与曝光
- **THEN** 相同接收面、遮挡区、亮区及天空的工作色和深度满足已登记的画质判据。移除阴影或环境输入的独立对照能辨认其对应贡献。

#### Scenario: Preserve global local lights through compact and fallback traversal

- **WHEN** 同一受光工作集含有限和无范围局部灯，Forward 使用完整表，Forward+ 和 Deferred 在实际照明中同时遇到正常格与受限额度造成的溢出格
- **THEN** 正常格保留适用的紧凑候选及全局灯；溢出格沿完整可见灯表取得贡献。三策略均在代表性受光像素和整图落入登记的颜色、覆盖与深度范围，负对照能发现遗漏的灯贡献。

#### Scenario: Compare supported material combinations and their actual light contributions

- **WHEN** 三条路径分别接受同一含 lit 组合、核心和变换基色 Unlit 的单样本静态场景，按固定灯光、实际影图与环境分别运行 Direct、仅环境贡献和带阴影的 Physical 光照
- **THEN** 对应票据的工作色、覆盖和深度满足预先登记的判据。局部或方向光、IBL、阴影、带清漆的发射及 Unlit 基色各有独立的可辨见证，移除对应受光输入或活动层能揭示响应缺失

#### Scenario: Resolve an overlapping auxiliary surface and its masked holes

- **WHEN** 同一场景中带活动扩展的 OPAQUE 与有变换 alpha 的 MASK、Unlit 和核心表面前后相交，并包括按现有稳定顺序决定胜出者的等深样点
- **THEN** 三路径交付相同的最终覆盖与 D32。Deferred 的通过覆盖样点来自实际胜出的 SurfaceAux 或核心生产，MASK 孔洞显示后方实际表面，辅助胜出点的最终 G3 不具备核心受光资格。各路径在对应影图保有一致覆盖

#### Scenario: Change an effective layer and confirm the corresponding history boundary

- **WHEN** 一个固定实例的合法覆盖变更使其活动层或 MASK 覆盖变化，随后通过一次正常图提交，期间有等待或诊断输出
- **THEN** 实际接受的颜色、覆盖和配对深度反映该实例的新结果。对应的历史资格在接受时按有效内容版本结算，等待和诊断仍遵循已有的接受合同
