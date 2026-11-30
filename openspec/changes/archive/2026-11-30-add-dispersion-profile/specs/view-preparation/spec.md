# Spec Delta

## ADDED Requirements

### Requirement: Confirm effective dispersion from the matching per-view color plan

每个 View SHALL 冻结自己的合法色散质量请求，缺省为 RGB。正常单样本 Physical Lighting SHALL 在体积可用、材质可产生可区分波段且该 Draw 存活时接受对应档位。Single IOR SHALL 对适用 Draw 接受中心 IOR 配方。无适用 Draw 的正常计划 SHALL 报告无色散需求。体积变换退路及纯薄壁仍按原计划和原因交付。诊断及隐藏状态 SHALL 由其实际用途决定是否有当前正常色散回执。逐 Draw 质量记录描述接受的着色配方，零透射或零厚度采样的逐片元结果仍由该配方的端点处理。

匹配的当前正常输出成功接受后，实际质量 SHALL 与该 View 的 Scene、内容、文档、布局、Shader 代及提交身份一起发布。候选准备或执行失败 SHALL 报告原因并保留该 View 上次接受的实际质量及身份，另一 View 独立交付。只改变 View 请求 SHALL 复用能共用的场景和 Shader 资源。实际生效的色散质量变化及有效色散材质内容变化 SHALL 在对应 View 接受时按生产兼容性结算历史；无适用色散的请求变化继续按实际颜色计划判断。

#### Scenario: Accept the quality switch independently of another view and an unaccepted candidate

- **WHEN** 两路 View 同时看到同一体积资产却请求不同档位，其中一路改变请求后先遭遇未接受的准备或背景失败，随后当前正常候选成功
- **THEN** 两路共享合法静态输入且各自确认与其正常输出相符的档位。失败期间只暴露该路真实准备原因及原有票据，匹配的成功提交才更新质量并结算其历史兼容性。另一 View 的接受和历史身份独立

#### Scenario: Distinguish thin fallback and diagnostic rendering from active dispersion

- **WHEN** 同一源在可交付体积的正常受光、剪切后的薄壁退路及有效诊断中出现，各 View 均保留 RGB 请求
- **THEN** 只有实际参绘的合格体积回执确认 RGB 配方，薄壁报告实际角色与限制，诊断显示自己的状态或有原身份的正常历史。未参加正常输出的目标没有当前色散回执
