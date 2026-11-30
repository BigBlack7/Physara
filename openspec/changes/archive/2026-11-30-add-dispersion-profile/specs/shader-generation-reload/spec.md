# Spec Delta

## MODIFIED Requirements

### Requirement: Admit the finite volume roles with the resources they consume

体积颜色角色 SHALL 验证生成的材质及实例接口、厚度纹理与 sampler、透明前 D32 采样、背景 mip 和匹配受光资源。设备限额 SHALL 由实际声明及用法验证。薄壁角色继续按自己的 ABI 与输入准入，体积连续数值及纹理有无沿数据接口表达。冷包和完整热候选 SHALL 对所有体积角色完成实际接口核对，包含当前 View 未选角色。角色失败或预算未完成 SHALL 沿既有兼容代及正常提交保留合同处理。

体积角色 SHALL 在冷包和完整 Shader 候选中验证生成的材质波段输入和 View 质量输入在其 ABI 中的表示及实际消费。两档 SHALL 共用原体积角色的逻辑纹理、sampler、背景范围和设备能力合同。运行 CPU 和 Shader 对新增字段的语义或布局不匹配时 SHALL 定位并拒绝候选，即使其它槽及步幅兼容。仍兼容的活动代或各 View 的配对已接受输出沿既有规则交付。

#### Scenario: Reject a mismatched volume resource in cold and hot preparation

- **WHEN** 含体积和薄壁产品的一个同 ABI 候选在必需的体积采样资源上缺项或形状错误，随后提供合法且设备准入的配对包
- **THEN** 冷准备和完整热代拒绝相应的问题角色，原因定位实际绑定，已有合法代继续交付。合法包在工作预算内完整准备后接受，取得匹配的体积与薄壁回执

#### Scenario: Keep the accepted generation through a mismatched dispersion interface

- **WHEN** 冷启动包或热候选具有旧的体积材质或 View 接口身份或错误的新增字段形状，随后提供与运行 CPU 及真实设备资源匹配的完整包
- **THEN** 不匹配阶段报告接口原因，当前可用活动代和接受记录依各自合同保有。恢复的完整代确认后两档请求以各自实际质量获取体积颜色，配对资源按原票据保活
