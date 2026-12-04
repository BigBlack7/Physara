# Spec Delta

## ADDED Requirements

### Requirement: Admit and confirm height fog from actual per-view production

每个 View SHALL 独立拥有 `Off` 或 `Analytic` 高度雾请求，初始为 `Off`。正常单样本 Physical Lighting 的有效合成有实际后处理读者，且 Scene 介质已配置并有正消光系数时，`Analytic` SHALL 在程序与本轮参数就绪后应用。具有正常天空出口的纯背景场景可使用该 profile。没有正常场景结果、仅表面或诊断、请求关闭、无介质或零密度时，SHALL 按现有通路继续；需要显示 HDR 时直接使用透明后合成色。未就绪时 SHALL 有具体原因并使用适用的普通中性计划或现有的图失败退路。中性计划 SHALL 省去雾专用图目标、参数上传和 Pass。

每个 View SHALL 依据实际存活的颜色生产与消费，连同所属 Scene 及内容版本、相机和曝光、代表性深度及覆盖、渲染矩形、实际路径、有效雾档位及相关程序身份，在本轮匹配的正常提交取得非零票据后确认物理结果。请求、等待、诊断、失败的图尝试、过期候选和安全 UI 旧色 SHALL 保留先前已接受的物理雾回执；后续匹配的正常中性生产成功时可确认其实际关闭状态。一 View 接受或失败 SHALL 仅影响该 View 所在的接受记录。

普通接受记录 SHALL 用雾的实际有效介质/profile 及参与生产的程序身份表达时域前颜色兼容性。仅本 View 的实际雾生产变化时，普通时域前颜色 SHALL 从无前驱开始，兼容的透明前 `ReflectionHdr` 保持其独立资格。保持同一生产设置时，连续相机位姿、曝光变化及雾资源池轮转 SHALL 沿用各角色原有兼容条件。Scene 介质编辑按静态 `RenderContentRevision` 保守失效规则处理。高度雾 SHALL 将代表性深度与透明可靠性交付下游时域消费者。

#### Scenario: Toggle a live fog stage on one view while reflections continue

- **WHEN** 同一静态 Scene 的两个正常 View 已各有兼容反射历史，主 View 只切换有介质的雾请求，随后在该档位移动相机并改变曝光
- **THEN** 切换的普通时域前颜色以零前驱接受，未更改的另一个 View 按其自身输入结算。主 View 反射可继续读取它自己的透明前颜色与深度对，后续兼容位姿和曝光帧接续各自角色的前驱。

#### Scenario: Bypass fog for a neutral or diagnostic consumer

- **WHEN** 同一有雾 Scene 的一个 View 关闭高度雾，另一个消费实际雾后 HDR。随后关闭的一路只执行材质诊断，并在 Scene 消光系数改为零后重新以 Analytic 请求正常颜色
- **THEN** 关闭或零密度的正常颜色直接使用透明后版本，没有该 View 的雾专用图资源和上传。先前启用的一路可独立接受雾后 HDR。诊断保有自身颜色语义及已有的物理雾接受记录。

#### Scenario: Accept a recovered normal color after an unaccepted fog candidate

- **WHEN** 一个有已接受物理结果的 View 尝试使用新雾设置或程序，但正常图失败或产物已被新输入取代，另一 View 仍能正常出图，其后受影响 View 以当前匹配输入成功
- **THEN** 先前同 View 的只读接受记录与票据在失败期间有效，另一 View 独立确认。恢复时以本次实际雾状态、切换对应的前驱及该次票据确认；失败时的候选从未成为接受记录。

#### Scenario: Advance static content identity after a medium edit

- **WHEN** 同一已打开 Scene 的雾消光或高度参数经有效领域编辑后，两个 View 再次分别接受正常物理帧
- **THEN** 两路的静态内容身份采用新版本，依该 Scene 的保守规则重新取得普通与反射的历史资格。介质与请求各自依所属 owner 保留。
