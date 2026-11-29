# Spec Delta

## MODIFIED Requirements

### Requirement: Report extension support and valid core fallback

模型 SHALL 公布足以定位的支持报告。在全文件声明中，任何当前未支持的 `extensionsRequired` 成员 SHALL 拒绝。当前 CPU 支持 `KHR_lights_punctual`、`KHR_materials_unlit`、`KHR_materials_emissive_strength`、`KHR_texture_transform`、`KHR_materials_ior`、`KHR_materials_specular`、`KHR_materials_clearcoat`、`KHR_materials_sheen` 、`KHR_materials_anisotropy` 和 `KHR_materials_iridescence` 在本规格中的标准描述。其它 optional 扩展有完整可用的核心回退时 SHALL 沿该回退导入并报告降级，缺少选定场景必需的可用核心数据时 SHALL 报告不支持。对于所选静态场景，anisotropy 与 iridescence 的 CPU 支持 SHALL 按实际通过校验的材质与组合报告。

#### Scenario: Reject a required extension outside the current profile
- **WHEN** 文件声明当前未支持的 required 扩展，即使存在核心字段或它只关联另一个 scene
- **THEN** 拒绝加载并列出该扩展，模型未发布

#### Scenario: Allow only an available optional fallback
- **WHEN** 未支持的 optional 扩展出现于带有效核心回退的输入，或出现在没有可用核心数据的活动内容
- **THEN** 前者发布核心结果并报告扩展降级，后者给出定位明确的未支持结果

#### Scenario: Report required IOR and specular as CPU capabilities
- **WHEN** 合法文件在 extensionsUsed 和 extensionsRequired 中声明 IOR 与 specular，所选静态内容通过字段与引用校验
- **THEN** 模型可发布对应 CPU 材质数据，报告标明两个扩展的 CPU 支持，Renderer 和编辑器仍按实际帧的就绪结果报告受光状态

#### Scenario: Report required clearcoat after CPU validation
- **WHEN** 文件的 extensionsUsed 和 extensionsRequired 声明 clearcoat，且活动的标准材质通过字段、纹理及切线校验
- **THEN** 模型公布清漆的 CPU 支持。面板按实际覆盖模式、颜色准备和已接受帧报告受光状态

#### Scenario: Report validated sheen as a CPU capability

- **WHEN** 合法文件在 extensionsUsed 和 extensionsRequired 中声明 sheen，活动内容通过对应的材质和静态几何校验
- **THEN** CPU 发布对应 sheen 数据与支持报告。受光准备和已接受颜色状态由 Renderer 和 Editor 按实际交付另行确认

#### Scenario: Report validated iridescence as a CPU capability

- **WHEN** 所选场景包含合法通过字段、引用和组合校验的 required 薄膜材质
- **THEN** CPU 发布对应固定材质和实际支持说明。受光状态仍由实际颜色准备与接受票据决定

## ADDED Requirements

### Requirement: Import the standard opaque iridescence inputs

所选静态 glTF/GLB 的兼容 lit metallic-roughness 材质 SHALL 保留 `KHR_materials_iridescence` 声明、有限 FP32 `iridescenceFactor`（[0,1]，默认 0）、`iridescenceIor`（至少 1，默认 1.3）以及 `iridescenceThicknessMinimum` 和 `iridescenceThicknessMaximum`（各自非负，默认 100 和 400 nm）。厚度端点可相等或反向，按源次序保留。薄膜 IOR 独立于基底 IOR，兼容值 0 仅适用于基底。

`iridescenceTexture` 和 `iridescenceThicknessTexture` SHALL 分别解释为线性 R 和线性 G。保留各槽的 sampler、有效 UV0/UV1、适用的 `KHR_texture_transform` 及实际读取的图像依赖。合格的零效果声明也 SHALL 保留字段和槽，并核对引用与有效 UV。薄膜槽沿用静态几何的 UV 校验，无独立切线前提。非法标量、已保留槽的引用无效，或同一材质同时声明 iridescence 与 unlit 或旧 pbrSpecularGlossiness 时，SHALL 定位错误并拒绝候选。

本颜色范围包括核心或 IOR/specular 基底，以及外覆已支持清漆的组合。可产生非零薄膜效果的材质需要同时求值活动 sheen 或活动 anisotropy 时，required iridescence SHALL 指出实际材质及组合并拒绝发布。optional iridescence 在其余响应可用时 SHALL 省略薄膜及其专用槽，并随固定材质保留可定位的降级原因。已有其它扩展的组合规则先行确定保留的响应。BLEND 仍按现有透明边界报告。

#### Scenario: Import defaults, reversed endpoints and independent linear slots

- **WHEN** 可达材质包含缺省薄膜声明，以及两个槽共享非对称 RGBA 图像但使用不同有效 UV、变换或 sampler 的薄膜材质，且该材质的 minimum 大于 maximum，之后只替换参与导入的外部图像
- **THEN** 缺省值为 0、1.3、100 nm 和 400 nm，反向端点保留，两个槽保持各自的数据用途与采样设置。外部图像变更产生新源版本，已有固定版本仍可读。同一输入在 glTF 和 GLB 上遵循相同合同

#### Scenario: Reject invalid film fields and unusable source slots

- **WHEN** 可达材质包含小于 1 的薄膜 IOR、非法厚度或缺失的槽有效 UV，或薄膜声明与 unlit 或旧 pbrSpecularGlossiness 并存
- **THEN** 拒绝候选并定位到对应字段、Primitive 槽或排斥项，已有固定模型继续可读。有有效 UV 且无需 base normal 或清漆 normal 槽的标样可在无切线下使用薄膜

#### Scenario: Diagnose an iridescence combination outside the delivered color profiles

- **WHEN** 一个可达材质需要同时求值非零薄膜和活动 sheen 或 anisotropy，文件分别声明 iridescence 为 required 与 optional，另有零效果或允许清漆联用的对照
- **THEN** required 冲突在该材质报告失败。optional 冲突交付有效的其余响应并报告仅省略薄膜，省略的槽不产生专用图像依赖。其余对照按实际材质和几何校验保留薄膜声明
