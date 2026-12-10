# Spec Delta

## ADDED Requirements

### Requirement: Inspect typed temporal, environment and shadow resources for the main view

Surface Preview SHALL 在既有表面和 Reverse-Z 深度选项外提供以下当前主 View 诊断通道。图像 SHALL 标明输入类型、源代和匹配的 View/提交、选中子资源、实际源尺寸、预览尺寸及显示含义。

| 通道 | 有效来源与显示 |
|---|---|
| TAA Validity | 当前正常 TAA 实际生成的 `R8_UINT` 有效性图。整数按 texel 读取，将原始覆盖、原始反应性和稳定可靠三位分别映为 R、G、B，零值为黑，画布留边保留诊断背景。 |
| Environment Face | 当前普通场景实际使用的天空环境 cubemap。按已定义的 `+X / -X / +Y / -Y / +Z / -Z` 面序读取源 mip 0，保留所选面约定的方向，在预览内按每通道 `max(x, 0) / (1 + max(x, 0))` 映射场景线性辐亮度。 |
| Directional Shadow Layer | 当前普通 View 的已准入方向灯级联对应的已定义 `D32` 阴影 array 层，显示实际层、级联和光源身份。以同层的 `[0,1]` 常规设备深度显示灰阶，远端和清除值为 1。 |

新增通道 SHALL 仅在该来源本轮可交付时显示匹配内容。禁用效果或角色缺失、版本过期、索引超出实际范围、设备或 Shader 限制、预算顺延及可确认失败 SHALL 以相应的当前状态与原因显示。通道的显示变换 SHALL 局限于诊断颜色。普通颜色、深度、历史、路径和显示质量 SHALL 按既有生产及接受条件交付。

#### Scenario: Inspect distinct integer bits, cube faces and array layers
- **WHEN** 正常主 View 交付具有可区分有效位的 TAA 图、面序可辨的环境和至少两个内容不同的方向阴影层，用户选择各通道及其受支持的子资源
- **THEN** 名称与像素分别对应当前 R8_UINT 位、指定立方体面和方向阴影层，源尺寸与预览尺寸可区分，普通主 View 仍交付同口径颜色和深度

#### Scenario: Resolve the current producer after effects or inputs change
- **WHEN** 当前输入曾可用，用户关闭 TAA、切换环境请求，或使已选择的阴影层超出新有效范围，随后恢复其中一项合格输入
- **THEN** 各通道显示现在的 Pending、失败与不可用原因，恢复后只显示匹配新生产或资源代的内容。先前的回执只描述其原票据
