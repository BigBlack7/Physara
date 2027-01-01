# editor-asset-browser Specification

## Purpose

让编辑器在工作区浏览项目资源、查看当前可用版本与加载结果，并明确控制模型重导入、冲突处置和卸载。浏览结果与实际资产、场景和 GPU 资源的拥有关系保持一致。

## Requirements

### Requirement: Browse project assets from a bounded directory snapshot

编辑器 SHALL 提供可停靠的资产浏览面板，显示当前已确认项目中受支持的场景文档、glTF/GLB 模型、普通纹理和 EXR 环境，支持按类型及路径文本过滤。目录结果 SHALL 以有界的异步快照发布，公开刷新、不可读及容量截断状态。文件条目 SHALL 来自对应允许目录的普通文件。实际打开或加载沿项目资源读取规则重新核对。面板 SHALL 读取快照、加载状态和诊断，解析与解码由既有资产入口负责。

浏览器只在 `Assets/Scenes` 列出后缀前有名称且严格以小写 `.scene.json` 结尾的场景，在 `Assets/Models`、`Assets/Textures` 和 `Assets/Environments` 保持原有类型限制。目录 SHALL 遵守项目与分类边界，跳过重定向项并报告不完整，排除 `Assets/Editor` 等工具目录、Shader、普通 JSON 和不支持的依赖文件。列出场景不得读取正文、解析引用或占用加载登记。缺少分类目录按空处理，不自动创建。

刷新和过滤后的选择 SHALL 以当前可解析的项目相对来源及类型表示。完整刷新确认所选来源已消失时，编辑器 SHALL 清除对应的浏览选择及待应用意图。待提交的浏览器实例化 SHALL 先核对目录的匹配缺失结论。仍被活动实例固定的版本 SHALL 继续可读，并能显示其来源缺失。对枚举不完整的范围，部分目录结果 SHALL 保持未确认条目的身份结论待定。场景和原有三类资源的缺失判据 SHALL 相互独立，一侧截断不影响另一侧同轮已完整核对的结论。纹理和环境的文件名仅改变大小写且前后拼写仍指向同一逻辑来源时，加载状态、选择及卸载 SHALL 沿用同一登记。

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

#### Scenario: List a scene without opening a document

- **WHEN** 项目中存在子目录内的有效场景、同后缀但正文损坏的场景、`.scene.json`、`Other.Scene.json`、普通 JSON、放错分类的场景、模型目录内的外部 buffer 和贴图及项目中与程序同名的图标和 Shader
- **THEN** 两份名称合法的场景均可查找，列表不声称正文有效。其余文件不作为这些场景或独立可用资源出现。枚举过程没有场景读取、依赖解码、文档更换或最近场景登记

#### Scenario: Distinguish an empty directory from incomplete observations

- **WHEN** 项目缺少一类目录，另一目录可读但为空。另一次扫描遇到越界链接、无法读取的子目录或容量限制
- **THEN** 缺类和空目录不阻塞其它类别。部分结果展示已观察项和受影响范围的原因，未观察到的项不因此标成已删除。场景目录超限时仍能识别原三类完整刷新已确认的来源消失，反向亦然

#### Scenario: Refresh or switch projects during a scan

- **WHEN** 初次打开目录后刷新，期间取消、本轮失败或切换到有同名条目的另一项目，旧扫描结果随后到达
- **THEN** 用户能识别扫描进度、失败或取消并重新刷新。同一项目保留的旧结果不冒充新一轮成功。换根后不显示旧目录、旧选择或待激活动作，迟到结果不能覆盖新项目

### Requirement: Show versioned thumbnails on demand

浏览面板 SHALL 对可见的合格来源交付版本匹配的缩略图或有可辨认状态的占位。普通图像和环境的缩略图 SHALL 从有效资产像素准备，采用其所声明的显示解释。模型 SHALL 保留来源类型，按匹配的就绪源场景显示实际几何及其材质特征。缩略图 SHALL 以固定源版本及显示用途绑定，条目、像素、纹理和作业 SHALL 受明确容量限制。隐藏面板 SHALL 停止新的缩略图准备。淘汰、卸载或过期完成 SHALL 撤销新的 UI 解析，旧 GPU 工作继续保有已引用资源至安全退休。

列表和网格 SHALL 先显示名称、类型与可用图标，仅为实际可见的图像区域分批准备纹理和 EXR，无须逐项 Load。已登记项只用当前就绪版本，未登记的纹理和环境可用独立核验的只读快照。预览不得建立正式登记、掩盖加载失败或触发模型、场景及工具输入的导入。显式卸载后须等用户发起新加载才恢复预览。

来源、版本、用途、尺寸或曝光改变时 SHALL 重验显示资格，旧图与旧操作不得改投。等待、受限或失败时保留名称、类型和可查原因。额度恢复后合格需求可继续，损坏项不得逐帧重读。目录刷新可重试未登记来源。预览占用、上限及压力须可查，与主场景分开记录。

#### Scenario: Reuse visible thumbnails and discard stale work
- **WHEN** 同一图像反复进入可见列表，其间开始新版加载、面板隐藏或缓存淘汰该条目
- **THEN** 同版本同用途在有缓存时复用。隐藏期间没有新缩略图工作，旧请求完成无法覆盖新代或重新登记失效纹理，已发帧保持其原引用

#### Scenario: See supported content before any explicit load

- **WHEN** 从无关工作目录打开项目，分别在列表与网格浏览未加载的 PNG、JPEG、EXR、模型、目录和场景
- **THEN** 可见的合格图像分批显示正确内容，加载次数为零，正式登记仍为空。目录与场景保留各自标识，模型没有因此读取正文，图标不可用时名称和类型仍可辨认

#### Scenario: Scroll through more images than can be prepared together

- **WHEN** 连续滚动、改变网格尺寸并选中末行，随后遮掉整块图像区域、切换标签、收起再恢复 Assets
- **THEN** 未显示的项目和仅露出文字的条目不发起新预览。待办、像素和纹理不越过声明上限。可用名额腾出后当前可见项能够推进，超额时可辨认退路，选中项有机会查看。隐藏期间无新增预览工作，重复往返不会持续增加占用

#### Scenario: Respect an explicit unload across browsing and refresh

- **WHEN** 用户加载一份已自动预览的纹理或环境，再卸载它，筛选、滚动、刷新目录并重显同一来源，随后用户重新加载
- **THEN** 卸载撤掉旧预览，归还登记容量。重新加载前保持未加载与类型占位，查找规则确认的同源别名也不能绕过卸载。无关来源仍可预览，旧作业不能重建登记或替换新版本，固定读者仍可使用旧版本

#### Scenario: Repair an unreadable preview and replace the active project

- **WHEN** 可见图像损坏或被替换，用户修复后刷新目录。另在读取或放大时切到相对路径相同但内容不同的项目
- **THEN** 失败可定位且不妨碍其它条目。未登记来源按新快照恢复，已登记来源只按实际就绪代显示，刷新中的旧像素不代表刷新成功。切换失败保留原项目，成功后只显示新项目内容，过期成功与错误均不能串入

#### Scenario: Keep a model idle until a matching load is ready

- **WHEN** 用户在列表和网格浏览从未加载的 glTF 或 GLB，随后选择源 scene 并通过已有入口加载，期间其它纹理和环境也可见
- **THEN** 浏览和选择本身不读取模型正文或依赖，不发起导入或实例化。等待期间显示模型类型及状态。匹配的模型就绪后，可见卡片能分批显示对应几何，未登记的纹理与环境仍能独立预览

### Requirement: Control model refresh and observe the effective binding

编辑器 SHALL 允许浏览来源、按现有导入入口实例化、显式刷新源、取消候选、确认采用兼容版本及卸载。界面 SHALL 区分 CPU 加载的当前结果、场景有效版本、匹配候选的 GPU 准备状态和失败原因。只有已匹配普通画面时才可报告该版本实际绘制。路径、所选源 scene、支持报告以及可得的冲突节点、Primitive、材质槽或外部依赖 SHALL 可定位。

兼容采用 SHALL 等待同一候选的映射验证与驻留资格，并取得用户确认。无法证明映射时 SHALL 给出保留旧版与显式重新实例化的处置入口，指出会被替换的范围。失效、失败、打开文档冻结及其他当前不可执行状态 SHALL 显示相应原因。取消本次应用意图 SHALL 保留其他合法消费者的共享导入资格。显式卸载 SHALL 释放浏览器为指定登记持有的载荷，并按资产服务合同撤销其状态。源文件仍可在目录中以未加载状态显示，用户发起新加载后才可恢复该来源的预览准备。

对于活动组，用户 SHALL 能在决定前对照当前固定来源与本次刷新结果，包括项目相对路径、实际源 scene、可区别的新旧版本、实例范围和差异依据。应能区分已是相同来源版本、仅 JSON 排版、关联可证的材质或几何等内容变化、关联不明或覆盖不再合法。多种变化同时存在时不得只报较轻的一种。无使用实例、读入失败、证据不足和驻留等待须各自如实说明。

说明 SHALL 能定位影响到的节点、Primitive、材质或实际依赖，区分继承更新、保留的显式覆盖和不兼容的覆盖。若需重建，先指出阻碍普通采用的原因，准备后列明实际退役范围及覆盖损失，等待另一次明确确认。确认前后均须辨明保存后果。摘要有界，数量较大时仍能查明实际影响范围，不能把截断当作没有影响。

用户明确选择保留当前版本后，工作区 SHALL 给出可再次查看的结果，指出原实例继续在当前会话使用旧版。已观察到来源失配时，说明 Save 与 Save As 在失配消除前均会受阻，并提供定位原来源、再次刷新和处理的入口。未能完成比较时说明尚未确认。不得因取消、目录筛选或过期回执误报成功。切换文档、组或固定版本后，旧结果不能充当新对象的状态或许可。

#### Scenario: Confirm a ready candidate from the current operation
- **WHEN** 同源实例继续绘制旧版，显式刷新先读到新版 CPU 数据，新代驻留随后获得匹配的接受回执
- **THEN** 面板分别显示有效旧版、候选和各自状态。用户确认前旧版继续生效。匹配确认成功后固定新版，普通画面尚未接受时继续如实显示其状态

#### Scenario: Cancel an adoption without cancelling an independent consumer
- **WHEN** 工作区取消一次采用意图后收到迟到结果，而另一个合法消费者仍观察同一加载
- **THEN** 该结果不得再修改本次浏览或场景选择，也不得采用旧意图指定的候选。共享资产服务继续按其原请求身份交付给合法消费者

#### Scenario: Compare the effective binding with the new source before deciding

- **WHEN** 两个实例共用有纹理的模型，其中一个覆盖基色。用户按顺序刷新只改排版、基色和顶点的源并在各次采用前查看详情
- **THEN** 每轮都能核对生效版、候选、差异类别及其位置，辨认继承值的变化和覆盖保留情况。纯排版也说明采用会更新保存引用。只查看详情或新缩略图不换绑、不改历史

#### Scenario: Keep the pinned version and find recovery again

- **WHEN** 已获得与固定模型不同的候选，用户筛选隐藏来源、选择保留当前版本，再查看结果并定位原来源
- **THEN** 旧组仍可用，能查到本次保留结果、会话限制、保存受阻原因和恢复方式。定位到正确来源及源 scene 后可重新刷新。来源已缺失时说明原因，不替用户选择同名文件或重复提交已取消的候选

#### Scenario: Review the costs of rebuilding an ambiguous group

- **WHEN** 两个同名节点重排而关联无法证明，用户查看原因，准备重建，检查两个实例各自的实体、覆盖和受影响的后代，再取消或明确确认
- **THEN** 冲突时不能普通采用。准备可查看会移除的范围、保留的根放置、覆盖去向和保存影响。取消保留整组，合法确认一次只提交所见范围，并给出实际结果

#### Scenario: Withdraw a stale confirmation without approving its successor

- **WHEN** 在等待驻留、按住确认或复查来源期间，用户更新覆盖、发起新刷新、换文档，或源依赖再次改变。另在候选不可见时尝试确认
- **THEN** 旧操作不会确认新的范围或替代候选。已失配的源、请求或组不能提交，仍需处理时可了解原因并重新核对。隐藏的目标不能取得新的采用或重建许可，仍有效的保留操作可继续

#### Scenario: Report a refresh with no applicable change

- **WHEN** 刷新后输入与生效版相同、当前文档没有使用该来源的实例，或用户在加载尚未结束时选择保留
- **THEN** 分别说明已是当前版本、没有活动组或未完成核对。均不要求重建，不新增编辑，不凭未完成的刷新断言磁盘与当前版本相符或冲突

### Requirement: Distinguish asset type icons from available previews

Assets SHALL 用 `folder` 标识目录、`scene` 标识场景文档，在可见条目没有适用预览时使用 `mesh` 标识模型、`texture` 标识普通图像与环境，并保留可区分的类型、来源及当前状态。已有匹配版本的内容预览 SHALL 优先占用主图位置。目录与场景只用程序图标和文字，不请求内容缩略图。图标不可用时 SHALL 仍能凭文字区分并操作目标。图标 SHALL NOT 代表加载成功、触发资产加载或占用项目缩略图作业名额。

#### Scenario: Replace a type marker with matching content

- **WHEN** 浏览未加载的模型、纹理和 EXR，再加载有预览的条目，随后卸载、刷新或收到过期结果
- **THEN** 用户能区分三类输入。就绪后可看清当前内容，类型图不遮住预览。失效后回到类型占位或已有文字退路，旧像素不得顶替新来源，加载失败仍可查原因

#### Scenario: Preserve selection and bounded work during filtering

- **WHEN** 用户按类型和相近路径过滤、滚动至末行、清空过滤并隐藏面板
- **THEN** 图标和路径随同一条目移动，原有选择、加载和卸载仍针对正确来源。图标变化不挤动相邻行，隐藏或全裁剪不启动新的缩略图工作

#### Scenario: Identify folders and scenes without preview work

- **WHEN** 在列表和网格中同时观察目录、场景及有预览的图像，并在图标暂不可用或窗口尺度变化后再次操作
- **THEN** 文件夹和场景有各自的标识与名称，点击标识和名称命中同一目标。文字退路仍可操作。既有预览保持原用途和宽高比，目录和场景未占用预览工作或加载名额

### Requirement: Navigate and search the current project in list and grid views

Assets SHALL 默认展示当前项目的 `Assets` 内容。用户能用目录树进入子目录、用面包屑返回任一祖先，看到当前位置和直接子项。搜索按原始项目相对路径匹配，保留现有英文片段查找。非空搜索或指定文件类型时 SHALL 在当前目录及其子目录中取交集，提供场景、模型、普通纹理、环境及全部类型。清空一项不重置另一项。无匹配时显示空结果，用户仍能改条件或返回上级。

列表和可缩放网格 SHALL 呈现同一批条目。行列和裁剪随实际可用宽高、内容缩放及用户调整的网格尺寸变化，取消固定五行。主标签用资源名，同名结果可区分父目录，详情可查完整相对路径。显示退路、截短及换行不改原名、过滤结果或操作目标。滚动、切换视图和缩放 SHALL 保留位置语义与当前有效选择，浏览本身不修改活动文档、实体选择、主 View 或历史。

#### Scenario: Find a scene among siblings with matching names

- **WHEN** 从项目内容进入含多层子目录的 Scenes，在两个同名场景间按路径搜索、切换类型、清空文字，再通过面包屑切回 Assets
- **THEN** 树、当前位置和结果范围一致。筛选仅作用于当前子树，两条来源可独立辨认。清空文字后类型仍有效，清空全部条件恢复当前层级，找不到匹配项时没有可误选的旧文件

#### Scenario: Resize and scroll through the last partial row

- **WHEN** 有足够多的条目填满底区，用户调整停靠区宽高，切换列表与网格，缩放网格并滚动到不满一行的末尾
- **THEN** 增高后可显示更多行，网格随宽度和缩放重新排列，窄区仍可导航。首末项、长名与相近名称可查可选，内容和命中一致。仅实际可见且合格的图像区域提出有界预览需求，隐藏或完全裁剪的区域不新增预览工作

### Requirement: Limit browser actions to identifiable current results

选择与操作 SHALL 绑定当前项目、实际来源、类型及适用的模型源 scene。切换目录、修改过滤或刷新使旧目标不再属于当前结果时，工作区 SHALL 当轮收起其详情及依赖该目标的操作，撤销未完成的激活。目标仍在结果内时，动作区须明确标识所作用的来源。仅滚出可见区域不等同于从结果中移除。替补行、同名文件或清空条件后再出现的条目不得接收先前的释放、双击或键盘确认。

过滤本身 SHALL NOT 报告源缺失、卸载、撤销已受理的导入或重置已固定的版本。已受理工作按原文档、来源及操作继续结算。需再次确认的模型采用或重新实例化须能明确核对原候选和当前可见目标。由文件冲突或导入问题定位来源时，工作区 SHALL 显示正确的来源及源 scene，或说明尚未找到的原因。

#### Scenario: Filter models after selecting a texture

- **WHEN** 选中已加载的纹理后只显示模型，再尝试原来的卸载、加载或刷新操作，随后清空筛选
- **THEN** 模型结果中没有上一张纹理的详情和动作，旧激活不改变任何登记。纹理仍可在恢复显示后定位，新的明确卸载只影响该来源

#### Scenario: Reorder a row while an action is held

- **WHEN** 在列表按下操作或点完双击的第一下，随后改变查询、目录、布局或刷新使原位置改为另一条目，再松开或点击
- **THEN** 原输入没有操作新目标，也没有操作已隐藏的旧目标。用户可重新明确选择并操作新目标一次

#### Scenario: Return to a model from a diagnostic

- **WHEN** 在另一子目录过滤出纹理后，从场景保存冲突或导入失败的详情定位模型，或在核对候选前隐藏其来源
- **THEN** 定位使所属目录、模型和指定源 scene 可核对，不能定位时不误选同名行。旧候选不随筛选改换对象，隐藏后不能误确认或重新实例化，已接受的独立工作不丢失

### Requirement: Inspect texture color and data at an enlarged size

用户 SHALL 能从当前选中的普通纹理放大查看原始来源，并核对文件、源尺寸及预览用途。列表、网格和放大图 SHALL 保持顶行方向、原始比例和完整范围，按显示尺寸从源像素取得细节。放大有足够源分辨率的图像时，须能辨认小图采样未保留的细节。

独立纹理默认标明按 sRGB 颜色预览，允许在放大查看时切换为线性 RGB 数据。颜色缩放 SHALL 在线性光下按覆盖率加权，有透明度时显示棋盘底，完全透明的颜色不得染边。数据查看 SHALL 保持通道次序，按线性值滤波，不能把数据 alpha 当作覆盖率。显示方式不推断文件的材质用途，不写入像素或材质绑定。

#### Scenario: Distinguish fine detail and transparent edges

- **WHEN** 在列表、小网格、大网格和放大查看中比较带方向标记、细条纹、半透明边及透明彩色像素的非方形图
- **THEN** 图像无拉伸、翻转或意外裁切。缩小时条纹的平均亮度符合线性光，棋盘可见，边缘不出现透明色光晕。可用像素更多时从原图恢复细节，界面控件位置不因预览到达而跳动

#### Scenario: Inspect one file under two display interpretations

- **WHEN** 将同一份含中灰、独立 RGB 通道和非覆盖率 alpha 的图在颜色与数据之间往返切换
- **THEN** 标签与当前像素解释相符，数据值不经过颜色输入解码，透明区域的数据仍可见。两种用途不互认缓存或覆盖源内容，未创建材质指派

### Requirement: Inspect a panorama with independent preview exposure

环境 SHALL 以完整的 2:1 全景显示，标明 EXR、线性辐亮度预览以及相对亮度或文件声明的单位白。缩放使用线性 HDR 数据，忽略源 alpha，压缩到可显示范围。放大查看 SHALL 提供独立、可回到初值的曝光调节，明暗、方向和高光差异可核对。

所有放大查看 SHALL 只作用于明确选中的有效来源。关闭、过滤失效、切换文档或项目后不得继续控制旧目标。预览输入不得穿透到原有动作或视口。预览不改变实体选择、文档、历史、主 View、环境、相机曝光或截图请求。窗口合成可包含可见界面，纯视口和场景 HDR 输出不得包含浏览器内容。

#### Scenario: Compare relative and calibrated environments

- **WHEN** 查看含暗区、单位白和超白标记的相对与已标定 EXR，改变放大图曝光后再复位
- **THEN** 上下及左右标记与源一致，亮区未在滤波前被截到单位白，明暗变化有序，复位恢复原显示。两种标定可区分，曝光数值与当前图匹配，世界设置与主图曝光保持原值

#### Scenario: Dismiss or invalidate an enlarged preview

- **WHEN** 打开纹理或全景大图，关闭后重新选择，或在操作期间失焦、重排、隐藏来源或更换文档
- **THEN** 原按下、释放和确认不改投其它目标，不触发卸载、打开场景或视口编辑。失效的大图不继续发出需求。主图和编辑状态保留，独立窗口与纯视口截图各遵守原来源

### Requirement: Show the geometry and material of the registered source scene

在 OpenGL 和 Vulkan 上，Assets SHALL 为可见、已就绪且在预览能力内的静态 glTF 和 GLB 模型显示三维缩略图。主图 SHALL 取自所选源 scene 的有效三角形，反映源层级的初始变换、多根、重复实例、镜像、表面朝向和遮挡。取景 SHALL 覆盖整体、保持比例、留有可辨边缘，忽略未选场景、无效空表面及非几何对象对范围的干扰。无贴图时仍能辨认形状。不得用单张贴图、包围盒或当前主视口截图代替模型。

卡片 SHALL 采用一致的中性背景、观察约定和预览光，能辨别相同贴图下的不同轮廓，以及相同轮廓下基色、纹理分布或金属粗糙度造成的明显材质差别。材质使用源值，保持可见的颜色分区、纹理方向及遮罩开孔。用户 SHALL 能在卡片或对应说明中辨认简化预览及其限制，尤其是透明和扩展材质。不得宣称已验证正式受光效果或场景采用状态。

#### Scenario: Frame the selected geometry rather than the file or the active scene

- **WHEN** 同一文件的默认和显式 scene 含不同几何，选中层级有多个根、父子变换、共享网格和负缩放，另有空表面、远处相机或未选节点
- **THEN** 每次成功加载后显示该选择的完整有效几何，实例的相对位置、朝向和前后遮挡正确。改变列表、网格或显示尺寸不拉伸或裁掉主体，非绘制输入不挤小主体。无默认且无法唯一选择时保留可操作原因，不借用任意场景

#### Scenario: Recognize a shape without relying on a texture

- **WHEN** 同屏比较两件共用同一基色图但轮廓不同的模型及一个没有贴图的有效模型，随后放大网格
- **THEN** 两件模型的轮廓或开口可分别识别，无贴图模型也显示可辨的立体表面。放大后有与显示尺寸相称的几何细节，文件名和模型类型仍可查

#### Scenario: Compare source materials on the same silhouette

- **WHEN** 同一几何分别使用可区分的材质因子、带方向标记的贴图、顶点色、遮罩或不同的金属粗糙度，另有使用混合透明或扩展材质的版本
- **THEN** 在一致取景和光照下能辨别对应的代表性材质差异，颜色和开孔落在正确表面。可查简化范围，无法可靠显示的内容给出原因，不把透明区域、单张基色或局部结果冒充完整成图

### Requirement: Keep model cards current and independent of scene editing

模型缩略图 SHALL 匹配当前项目、实际来源和选择的源 scene、就绪内容版本、预览用途及尺寸。用户可核对来源、解析出的 scene 和版本。源场景选择或版本变化时，旧图、旧错误和迟到完成不得说明新目标。已固定的场景实例、刷新候选和卡片各自表达真实状态。显式卸载后，只有用户针对相应来源发起的新加载被受理并就绪才可恢复。

模型预览 SHALL 限制在途工作、几何处理、临时存储、结果、缓存和界面纹理开销。等待、不可绘制、失败或预算受限时 SHALL 显示模型类型图标和可查原因，图标不可用时有类型文字。仍可按原资格选择和操作来源。永久性失败不得逐帧重复准备。临时压力解除后仅当前合格需求继续。隐藏、失效、换根和退出须停止不再需要的工作，已交付的引用在使用结束前保持有效。

单纯浏览与准备缩略图 SHALL 保持文档、选择的场景实体、历史、主视口相机、曝光、渲染设置和主场景预算结论不变。预览仅进入包含工作区的合成结果，不得触发截图、污染纯视口或场景 HDR 输出，也不得用预览成功确认模型在主场景已绘制。

#### Scenario: Retain the distinction between new source and fixed instance

- **WHEN** 已有实例仍固定旧版，用户只修改模型依赖后刷新源，依次经历在途、失败、成功、待确认或取消采用
- **THEN** 卡片不以旧图掩盖在途或失败。当前登记就绪后显示新源的几何和材质，可与仍然生效的旧实例区分。预览完成既不采用候选，也不改变原确认、取消和绘制回执

#### Scenario: Reject stale requests after selection, unload or project replacement

- **WHEN** 等待、上传或显示期间切换源 scene、过滤、改变尺寸、显式卸载，或切到具有相同相对路径但内容不同的项目
- **THEN** 失去资格的工作不再更新卡片或提示。卸载后重新浏览、目录刷新和其它消费者持有旧版均不能恢复旧图。换根失败时原上下文保留，成功时仅接受新项目的匹配内容，旧帧不会解析到复用位置的新图

#### Scenario: Recover from pressure without displaying a partial model

- **WHEN** 可见集合同时含无有效面、超过预览能力、正常可绘制的模型及纹理和 EXR，发生可见名额换位、准备失败或 UI 上传顺延，随后释放额度、隐藏和重显面板
- **THEN** 空表面、无可见样本、永久超限、实际等待和临时受限可区分。被换出的卡片说明限制与恢复操作，不长期误报准备中。不显示残图、不误报成功、积压有上限，隐藏期间不补发，正常条目仍能推进，必要控件可用

#### Scenario: Observe the preview without editing the document

- **WHEN** 固定文档和主视口，在列表、网格间切换并重复滚动或关闭浏览面板，对照预览前后的场景状态以及同一条件下主动取得的三种截图
- **THEN** 只有工作区显示和相应预览开销发生变化。实体选择、脏状态、撤销历史、主视口及其预算判定不被改变，窗口合成可见卡片，纯视口和场景 HDR 均不含卡片，退出时无遗留预览工作

### Requirement: Use project assets directly or through a matching chooser

用户 SHALL 能从 Assets 的列表和网格直接使用当前项目资源，无须先 Load 或手输路径。双击 glTF/GLB 默认在世界原点新建实例，拖到视口指定位置。File > Import Model SHALL 提供同目录的模型选择器，可选原点或进入视口点选同样的落点。原 Instantiate 和显式项目相对路径导入继续可用。每条入口都能识别默认或明确选择的源 scene。用户显式查阅时能按名称和从零开始的编号选择，无默认且只有一项时沿用唯一项，无默认且有多项时须经明确选择才继续。

项目纹理 SHALL 能从 Assets 拖至对象页的材质槽，EXR 能拖至 World 的环境区域或从当前 EXR 的菜单直接指派。对象槽和 World 各有只选对应类别的选择器。所有选择器 SHALL 可区分同名来源，可导航、搜索、确认和取消，沿用项目目录的完整性提示。原手输、预览、打开场景、加载、卸载、刷新与采用各自独立。单击选择、滚动或筛选不启动模型正文读取或领域编辑。

#### Scenario: Place an unloaded model in either view

- **WHEN** 在列表中双击未登记的模型，再在网格中将同名但不同目录的模型拖入视口，另从 File 分别选取同样的来源与位置
- **THEN** 每次明确操作仅实例化所指来源一次。原点与所选视口点均可不拖动完成，来源相对路径、源 scene 和结果与对应直接操作一致，双击场景仍只打开场景

#### Scenario: Choose a particular scene before using a model

- **WHEN** 查阅一个有默认项的多 scene 模型并选择另一项，再双击另一个没有默认项的多 scene 模型，分别尝试取消和选择
- **THEN** 可核对名称、编号和默认项。显式选择对应的卡片、加载与实例使用同一项。缺少选择时可补选，无须猜编号，取消不创建实例

#### Scenario: Assign without dragging or entering a path

- **WHEN** 从材质槽选择一张 JPEG，再从 World 选择 EXR，并从另一张 EXR 的菜单换源，期间尝试取消选择器
- **THEN** 只列适用的项目文件，工具图标、模型内依赖和不匹配类型不作为候选。每次确认与相应拖放的目标、校验和历史相同，取消保留底区浏览位置、已接受值和在途的独立操作

### Requirement: Locate the project source of the current binding

用户 SHALL 能从新实例或其源节点、外置纹理槽及世界环境定位实际使用的项目路径，模型可核对所选源 scene。继承的模型图像须能辨认来自哪个模型，不冒充独立项目纹理。定位 SHALL 使目标在 Assets 中可辨，或说明缺失、目录不完整等原因，不把同名项或新版本当作原绑定。定位本身不加载、刷新、采用或改变场景选择及历史。

#### Scenario: Return to a source outside the current results

- **WHEN** 当前只显示另一目录的纹理，从使用处依次定位模型子节点、外置图像和 EXR，期间完整刷新确认一项缺失
- **THEN** 可见来源的目录、文件和适用的源 scene 正确，缺失来源仍有原身份和原因。定位不会卸载前一张纹理，也不会把当前登记的版本标成固定版本

### Requirement: Reflect a successfully saved scene in its project catalog

首次保存、另存成功或普通保存重新创建场景文件后，仍处于原项目的工作区 SHALL 使 Assets 与场景选择器自动取得能反映这次提交的目录。目录未显示时可在下次需要时更新。目标仍存在且位于完整刷新范围时，用户 SHALL 能在相应目录和筛选条件下找到并打开实际文件，无须手动重扫或重进项目。更新不得强行跳转目录、清空筛选、替用户打开场景或改变实体选择。

目录更新与保存分别反馈。提交前的旧观察不能证明新文件不存在或刷新已完成。目录刷新被拒、取消、失败或不完整时 SHALL 说明实际状态并可重新刷新，保留已经成功的保存结果。未提交的草稿不得作为新场景发布。切换项目后旧项目的更新不得改变新项目目录。

#### Scenario: Find the new file despite an earlier in-flight scan

- **WHEN** 用户在一次目录刷新尚未返回时成功另存到子目录，较早的结果没有该文件，随后在 Assets 和打开选择器查找
- **THEN** 两处最终都能按适用目录与筛选找到新文件并打开已保存内容，未要求用户重扫。旧结果不会造成永久缺项，原来正在浏览的其它目录和查询保持可用

#### Scenario: Keep publication separate from catalog refresh

- **WHEN** 用户取消一次另存，另一次写入失败，随后成功另存但目录更新失败或被截断，之后恢复条件并重新刷新
- **THEN** 前两次不虚构新文件。第三次活动路径和最近记录仍反映成功保存，用户能辨认目录限制并恢复。完整刷新后条目对应实际新文件

#### Scenario: Keep delayed catalog results in the saving project

- **WHEN** 用户先在甲项目保存后切换到乙项目，乙项目有同名目录，甲的目录结果迟到
- **THEN** 实际保存与最近场景归甲，乙只展示自身文件。重进甲时仍能按它的实际目录找到新场景
