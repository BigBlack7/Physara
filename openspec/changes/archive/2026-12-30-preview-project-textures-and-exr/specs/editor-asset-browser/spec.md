# Spec Delta

## MODIFIED Requirements

### Requirement: Show versioned thumbnails on demand

浏览面板 SHALL 对可见的合格来源交付版本匹配的缩略图或有可辨认状态的占位。普通图像和环境的缩略图 SHALL 从有效资产像素准备，采用其所声明的显示解释。模型 SHALL 能显示来源类型及可用的材质预览。缩略图 SHALL 以固定源版本及显示用途绑定，条目、像素、纹理和作业 SHALL 受明确容量限制。隐藏面板 SHALL 停止新的缩略图准备。淘汰、卸载或过期完成 SHALL 撤销新的 UI 解析，旧 GPU 工作继续保有已引用资源至安全退休。

列表和网格 SHALL 先显示名称、类型与可用图标，仅为实际可见的图像区域分批准备纹理和 EXR，无须逐项 Load。已登记项只用当前就绪版本，未登记项可用独立核验的只读快照。预览不得建立正式登记、掩盖加载失败或触发模型、场景及工具输入的导入。显式卸载后须等用户发起新加载才恢复预览。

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

## ADDED Requirements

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
