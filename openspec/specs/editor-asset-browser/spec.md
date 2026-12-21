# editor-asset-browser Specification

## Purpose

让编辑器在工作区浏览项目资源、查看当前可用版本与加载结果，并明确控制模型重导入、冲突处置和卸载。浏览结果与实际资产、场景和 GPU 资源的拥有关系保持一致。

## Requirements

### Requirement: Browse project assets from a bounded directory snapshot

编辑器 SHALL 提供可停靠的资产浏览面板，显示项目资源根下受支持的 glTF/GLB 模型、普通纹理和 EXR 环境，支持按类型及路径文本过滤。目录结果 SHALL 以有界的异步快照发布，公开刷新、不可读及容量截断状态。目录条目 SHALL 来自对应允许目录的普通文件。实际加载沿项目资源读取规则重新核对。面板 SHALL 读取快照、加载状态和诊断，解析与解码由既有资产入口负责。

刷新和过滤后的选择 SHALL 以当前可解析的项目相对来源及类型表示。完整刷新确认所选来源已消失时，编辑器 SHALL 清除对应的浏览选择及待应用意图。待提交的浏览器实例化 SHALL 先核对目录的匹配缺失结论。仍被活动实例固定的版本 SHALL 继续可读，并能显示其来源缺失。部分目录结果 SHALL 保持未确认条目的身份结论待定。纹理和环境的文件名仅改变大小写且前后拼写仍指向同一逻辑来源时，加载状态、选择及卸载 SHALL 沿用同一登记。

#### Scenario: Filter the project catalog without loading every asset
- **WHEN** 在不同当前目录启动编辑器，打开浏览面板并切换类型和路径过滤
- **THEN** 列表按同一项目资源根解释可浏览条目。过滤使用已发布快照，显示范围之外的条目不因此启动解码

#### Scenario: Retire a selected source removed from the catalog
- **WHEN** 选中的源随后在磁盘上消失，完整刷新先确认缺失，被取消的旧缩略图或导入结果之后才交回
- **THEN** 浏览选择及旧意图失效，迟到结果不恢复该条目。引用该源的活动实例仍用其固定内容，并显示缺失诊断

#### Scenario: Retire a held browser instantiation before it can edit the scene
- **WHEN** 浏览器的模型实例化等待编辑手势结束，完整目录先确认其来源缺失
- **THEN** 该意图失去提交资格，活动实体、文档版本和历史保持原值。独立的共享请求和固定版本继续可读

#### Scenario: Preserve a registered image or environment through a case-only rename
- **WHEN** 所选普通纹理或 EXR 环境仅改变文件名大小写且目录证据确认别名仍有效
- **THEN** 选择仍可定位到当前条目，重新加载复用登记，当前条目可卸载该登记。大小写敏感目录中的独立文件仍各自拥有状态

#### Scenario: Recover a registered source after a failed alias request
- **WHEN** 已加载的纹理或环境一度不可读，另一大小写拼写留下失败登记，源恢复后目录确认两个拼写仍可定位同一来源
- **THEN** 当前条目显示原可用版本，加载复用原登记与请求。一次卸载后当前条目显示未加载，已有读者仍可使用其固定版本

#### Scenario: Recover both failed spellings before the first successful load
- **WHEN** 纹理或环境的两个大小写拼写在首次加载成功前均曾失败，文件恢复后取得证明它们同源的查找规则
- **THEN** 当前行沿用一条登记。成功加载后一次卸载，两种拼写均回到未加载，固定读者仍可使用已取得的版本

### Requirement: Show versioned thumbnails on demand

浏览面板 SHALL 对可见的合格来源交付版本匹配的缩略图或有可辨认状态的占位。普通图像和环境的缩略图 SHALL 从有效资产像素准备，采用其所声明的显示解释。模型 SHALL 能显示来源类型及可用的材质预览。缩略图 SHALL 以固定源版本及显示用途绑定，条目、像素、纹理和作业 SHALL 受明确容量限制。隐藏面板 SHALL 停止新的缩略图准备。淘汰、卸载或过期完成 SHALL 撤销新的 UI 解析，旧 GPU 工作继续保有已引用资源至安全退休。

#### Scenario: Reuse visible thumbnails and discard stale work
- **WHEN** 同一图像反复进入可见列表，其间开始新版加载、面板隐藏或缓存淘汰该条目
- **THEN** 同版本同用途在有缓存时复用。隐藏期间没有新缩略图工作，旧请求完成无法覆盖新代或重新登记失效纹理，已发帧保持其原引用

### Requirement: Control model refresh and observe the effective binding

编辑器 SHALL 允许浏览来源、按现有导入入口实例化、显式刷新源、取消候选、确认采用兼容版本及卸载。界面 SHALL 区分 CPU 加载的当前结果、场景有效版本、匹配候选的 GPU 准备状态和失败原因。只有已匹配普通画面时才可报告该版本实际绘制。路径、所选源 scene、支持报告以及可得的冲突节点、Primitive、材质槽或外部依赖 SHALL 可定位。

兼容采用 SHALL 等待同一候选的映射验证与驻留资格，并取得用户确认。无法证明映射时 SHALL 给出保留旧版与显式重新实例化的处置入口，指出会被替换的范围。失效、失败、打开文档冻结及其他当前不可执行状态 SHALL 显示相应原因。取消本次应用意图 SHALL 保留其他合法消费者的共享导入资格。显式卸载 SHALL 释放浏览器为指定登记持有的载荷，并按资产服务合同撤销其状态。源文件仍可在目录中以未加载状态显示，用户发起新加载后才可恢复该来源的预览准备。

#### Scenario: Confirm a ready candidate from the current operation
- **WHEN** 同源实例继续绘制旧版，显式刷新先读到新版 CPU 数据，新代驻留随后获得匹配的接受回执
- **THEN** 面板分别显示有效旧版、候选和各自状态。用户确认前旧版继续生效。匹配确认成功后固定新版，普通画面尚未接受时继续如实显示其状态

#### Scenario: Cancel an adoption without cancelling an independent consumer
- **WHEN** 工作区取消一次采用意图后收到迟到结果，而另一个合法消费者仍观察同一加载
- **THEN** 该结果不得再修改本次浏览或场景选择，也不得采用旧意图指定的候选。共享资产服务继续按其原请求身份交付给合法消费者

### Requirement: Distinguish asset type icons from available previews

Assets SHALL 在可见条目没有适用预览时使用 `mesh` 标识模型、`texture` 标识普通图像与环境，并保留可区分的类型、来源及当前状态。已有匹配版本的内容预览 SHALL 优先占用主图位置。图标 SHALL NOT 代表加载成功、触发资产加载或占用项目缩略图作业名额。

#### Scenario: Replace a type marker with matching content

- **WHEN** 浏览未加载的模型、纹理和 EXR，再加载有预览的条目，随后卸载、刷新或收到过期结果
- **THEN** 用户能区分三类输入。就绪后可看清当前内容，类型图不遮住预览。失效后回到类型占位或已有文字退路，旧像素不得顶替新来源，加载失败仍可查原因

#### Scenario: Preserve selection and bounded work during filtering

- **WHEN** 用户按类型和相近路径过滤、滚动至末行、清空过滤并隐藏面板
- **THEN** 图标和路径随同一条目移动，原有选择、加载和卸载仍针对正确来源。图标变化不挤动相邻行，隐藏或全裁剪不启动新的缩略图工作
