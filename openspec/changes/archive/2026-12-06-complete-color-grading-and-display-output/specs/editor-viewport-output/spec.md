# Spec Delta

## ADDED Requirements

### Requirement: Author color grading and show the actual SDR viewport configuration

主 View 的设置 SHALL 提供色温、色偏、对比度和饱和度编辑及恢复中性值。编辑 SHALL 通过匹配当前 View 和 Scene 的类型化事务，在已有文档编辑许可下接受。界面 SHALL 对完整数值进行校验，报告非法值的字段原因。有效变更 SHALL 只提交主 View 请求及其文档代。

界面 SHALL 同时展示当前合法请求与实际正常接受的调色、路径、AA、SDR sRGB profile 及渲染和显示尺寸，使用与所示画面同一 View 的接受记录说明有效值和出处。首次无匹配正常结果时 SHALL 显示未确认。仍显示旧图时 SHALL 标为先前结果，并给出当前请求等待或拒绝的可定位原因。实际采用 LinearClamp 的直接照明、材质预览和阴影诊断以及测试图 SHALL 显示适用的旁路，保有已编辑请求。只有新的匹配物理画面获接受时才确认对应调色。命中、叠加、UI 合成和窗口交换 SHALL 沿用各自匹配的布局、显示线性颜色与接受边界。

同次 UI 合成 SHALL 从主视口实际采样的颜色取得图像配置。新候选在构图时 SHALL 使用本轮颜色代并标明待确认，完整接受后才产生该颜色的正常回执。安全图实际采样旧颜色时 SHALL 携带原接受身份，占位 SHALL 显示未确认。

#### Scenario: Confirm grading and AA from the image that was actually used

- **WHEN** 物理视口在画布尺寸不变时编辑调色并请求另一组路径及 AA，新的匹配候选等待或失败且安全 UI 读取旧图，之后新的正常图实际采样相应 ViewOutput
- **THEN** 旧图显示原调色、路径、AA 与接受身份，最新请求及其状态独立可辨。完整正常提交确认实际采用的新配置与图像布局。仍能按新调色交付的原有效路径图只确认它实际执行的路径，待选路径继续展示当前准备状态

#### Scenario: Preserve the authored grade through a diagnostic preview

- **WHEN** 主 View 以非中性调色和合法 TAA 或 FXAA 请求交付正常物理画面，随后接受诊断预览再返回 Physical Lighting
- **THEN** 诊断画面遵循自己的线性显示合同并提示调色旁路，仍可读取合法请求。返回物理预览后用本次正常图确认对应的调色和实际 AA

#### Scenario: Reject a partial or out-of-range edit transaction

- **WHEN** 编辑者确认带非法尾部字符的数值，或提交一个包含非有限或越界参数的完整请求
- **THEN** 编辑入口定位对应字段，保留上一个完整合法请求及文档代，后续合法的确认仍可生效
