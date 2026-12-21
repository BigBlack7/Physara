# Spec Delta

## ADDED Requirements

### Requirement: Distinguish asset type icons from available previews

Assets SHALL 在可见条目没有适用预览时使用 `mesh` 标识模型、`texture` 标识普通图像与环境，并保留可区分的类型、来源及当前状态。已有匹配版本的内容预览 SHALL 优先占用主图位置。图标 SHALL NOT 代表加载成功、触发资产加载或占用项目缩略图作业名额。

#### Scenario: Replace a type marker with matching content

- **WHEN** 浏览未加载的模型、纹理和 EXR，再加载有预览的条目，随后卸载、刷新或收到过期结果
- **THEN** 用户能区分三类输入。就绪后可看清当前内容，类型图不遮住预览。失效后回到类型占位或已有文字退路，旧像素不得顶替新来源，加载失败仍可查原因

#### Scenario: Preserve selection and bounded work during filtering

- **WHEN** 用户按类型和相近路径过滤、滚动至末行、清空过滤并隐藏面板
- **THEN** 图标和路径随同一条目移动，原有选择、加载和卸载仍针对正确来源。图标变化不挤动相邻行，隐藏或全裁剪不启动新的缩略图工作
