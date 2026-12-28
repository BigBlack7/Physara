# Spec Delta

## ADDED Requirements

### Requirement: Navigate to one editor for each property scope

默认工作区右侧 SHALL 清楚标明 Object、World、Shot、Render，保持视口可见，一次展示一页。Inspector 提供 Object 和 World，View Settings 提供 Shot 和 Render。Object SHALL 聚焦所选实体及其组件、材质和纹理，不附带环境、介质或主 View 曝光编辑。全局页 SHALL 在没有实体选择时仍服务当前 Scene 或主 View。已有停靠、显隐、重开、专注与自定义拆分能力保持有效。

用户 SHALL 能直接回到当前对象，或从快捷入口定位到同一全局编辑区，即使目标面板已隐藏。跳转只改变工作区展示，不创建第二套可写字段，不重设停靠、选择、取景、文档或历史。异步选择、准备及保存反馈 SHALL NOT 使全局页换页、丢失合法输入或挪动活动控件。

#### Scenario: Move between a light and global settings without arranging panels

- **WHEN** 在默认 1280×720 工作区选中方向灯，依次到 World、Shot、Render，再回到 Object，最后清空选择
- **THEN** 全程可见视口和当前页。灯和主 View 曝光分开，返回对象可直接核对同一灯的名称、身份与照度。空选择时 Object 有明确空状态，三个全局页入口仍可用

#### Scenario: Reveal a hidden destination in a custom workspace

- **WHEN** 用户将两个属性窗口分开停靠，隐藏 View Settings，从 Inspector 前往曝光，又从 Render 的景深说明前往对焦
- **THEN** 原窗口在自己的位置打开并显示同一个 Shot 的相应字段。用户的分组不被重排，重复定位不切换显隐、不提交编辑。原面板菜单和 Ctrl+Shift+I 仍按各自的显隐语义工作

#### Scenario: Keep focus through delayed selection and status changes

- **WHEN** 用户正在 World 输入倍率或在 Shot 输入快门，此前的有效拾取完成，或在窄栏展开阴影菜单后准备状态多次变化
- **THEN** 当前页、焦点、插入点、有效草稿和操作位置保持。选择按其自身规则更新，回到 Object 才查看新的编辑目标。菜单点击只命中原项一次

### Requirement: Gate unavailable operations without discarding valid requests

World、Shot 和 Render SHALL 在字段旁标明作用范围、单位或颜色域，窄栏可读且可操作。缺少必要目标、文档冻结、字段只读或操作本身不受支持时，相关写入 SHALL 停用并给出具体原因，鼠标、键盘及其它入口遵守同一资格。当前模式、投影、依赖或额度只限制画面消费时，仍可编辑已有合同允许的请求并看到未生效原因及恢复途径。

未确认的输入 SHALL 只对开始时的文档、目标与字段有效。切离编辑区、失焦、冻结或资格失效时，不得将旧草稿、按下或释放交给下一页或恢复后的同名目标。已确认的异步请求继续按原目标与操作身份结算。原有对象字段切换与连续手势的提交或取消规则保持有效。

#### Scenario: Disable an impossible write but allow a future image setting

- **WHEN** 正交相机取景时尝试修改导航焦距，请求 Physical 景深与 High SSR，再查看窄栏里的限制说明
- **THEN** 导航焦距只读且可知如何切回导航。两项合法请求都能保留，当前投影不支持的原因可查。切入满足条件的透视画面后，按实际结果更新，无需重填请求

#### Scenario: Retire an old interaction before the target is replaced

- **WHEN** 曝光文字还未确认或阴影选择尚未释放时切页、失焦或开始 Open，随后恢复或换入另一份同名文档并收到旧确认
- **THEN** 失效输入不改任何请求、历史或保存状态。冻结时有说明，恢复后重新发起的合法操作只生效一次，已确认的旧文档操作不能污染新文档
