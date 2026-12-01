# View Preparation Delta

## ADDED Requirements

### Requirement: Confirm the composite against the accepted work of its own view

正常场景图 SHALL 为每个选中的颜色 View 交付同一冻结工作对应的合成色和代表性深度。该配对的来源 SHALL 随同一 View 的实际颜色生产者，以 Scene 身份及静态内容版本、生产相机及曝光、渲染布局、实际路径、Shader 代和正常提交票据确认。接受依据 SHALL 包括本图对该 View 的实际消费或出口。主 View 与离屏 View 具有各自的候选和已接受记录。仅表面和诊断 SHALL 沿自己的生产与接受合同交付。

折射背景、独立后段深度和实际采样输入 SHALL 随当轮活跃消费者准入。无折射的合成深度 SHALL 直接使用已有 D32 版本。独占的背景需求仅由实际声明的消费者驱动，原有显式采样请求仍可独立使用背景。编译、准备、执行或提交未满足当前计划时，候选 SHALL 沿用现有失败原因和回退逻辑，上一可读输出保持其原身份。已发工作与受保留资源 SHALL 由实际图引用和票据保护至安全退休。

当前 None/FXAA 的接受记录 SHALL 表达合成的实际生产身份及相应的现有历史兼容性。按同一实际生产合同接受的连续相机位姿或曝光变化 SHALL 保持相应兼容性。已接受的静态内容或不兼容生产变化 SHALL 按受影响 View 的新记录重新结算。后续时域图资源 SHALL 由其实际消费者请求。

#### Scenario: Preserve a peer and an old output while composite resources change

- **WHEN** 主 View 与离屏 View 观察同一静态场景，但相机、矩形或可见折射需求不同。一次资源重载或当前计划准入失败使一路暂时无法接受新合成，且上次输出仍可读，之后恢复可用输入
- **THEN** 未接受的一路提供当前原因及原有实际票据。另一路可按自己的可用计划继续接受。恢复后新 HDR、代表性深度及成功回执对应各自本轮生产身份，在途工作和合法保留的旧输出仍可按原票据解释

#### Scenario: Limit composition to the live depth and color demand

- **WHEN** 先接受含折射的普通颜色，再使该 View 仅有普通 BLEND 或完全退出颜色消费，同时另一路仍消费折射背景
- **THEN** 继续交付的无折射颜色使用自己的最终不透明 D32，后段深度副本和独占折射资源随实际需求消失。仅表面请求继续取得对应的表面输出，另一 View 保留自己所需的独立背景与合成结果
