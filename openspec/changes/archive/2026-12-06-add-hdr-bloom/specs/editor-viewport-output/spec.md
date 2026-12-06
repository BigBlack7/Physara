# Spec Delta

## ADDED Requirements

### Requirement: Edit the main view bloom request and inspect its accepted state

主 View 的设置 SHALL 提供 Off、Low、High、场景线性亮度阈值和线性增益编辑。编辑 SHALL 通过匹配当前 Scene 和 View 的请求事务及现有编辑许可生效，按其 View 请求计入保存版本。界面 SHALL 明示阈值在未预曝光域，强度为对滤波 RGB 的合成增益。确认时 SHALL 校验完整输入。Bloom 设置 SHALL 只写入本 View 的请求。

界面 SHALL 区分最新合法请求、匹配的已接受档位及层数、实际旁路或等待原因。仍显示旧帧时 SHALL 将旧结果标作先前接受。首次确认前显示未确认，诊断输出 SHALL 显示其旁路。生效比较 SHALL 依据同一 View 的可信普通显示输出来呈现。viewport 映射、拾取与编辑叠加 SHALL 依各自匹配的相机、颜色和深度继续工作。

#### Scenario: Edit bloom while the previous image is still visible

- **WHEN** 正常主 View 已成功使用 Low，编辑者确认 High 和新阈值，旧输出仍在展示，再成功交付对应的新图，随后切入诊断预览
- **THEN** 旧输出及其 Low 状态依旧票据标为先前接受，界面显示新请求在等待。匹配的 High 结果及层数随正常图确认，诊断显示适用的旁路。编辑只更新当前 View 请求及文档版本。

#### Scenario: Reject a malformed bloom number at commit

- **WHEN** 输入一段数字前缀后跟其余字符、非有限值或越界值并确认
- **THEN** 编辑入口报告字段问题，保留完整上个合法请求及对应文档版本。后续合法编辑仍可正常生效。
