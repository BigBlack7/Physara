# Physara 2.0 · OpenGL 与 Vulkan 运行指南

[首次启动](#start) · [参考场景](#example) · [浏览项目](#browse) · [导入模型](#import) · [编辑与保存](#edit) · [画面设置](#view) · [诊断](#diagnostics) · [截图](#capture) · [排查问题](#troubleshooting)

<a id="start"></a>
## 打开编辑器

系统标题栏显示 Physara 标志。菜单、变换工具和灯光行保留英文文字，按菜单右侧实际键名操作。Assets 中类型图标表示资源类别，有内容预览后优先显示预览。若标志或图标缺失，查看 Log 中的角色与原因，核对程序旁的 `Resources/Editor/` 和 `Licenses/RuntimeNotices.md`，恢复同一版本的完整安装后重启。不要将图标放入场景项目替代缺件。

请使用 Windows x64 桌面环境和当前显卡驱动。MSVC 运行库已静态链接。每个配置只有一份程序，双击默认为 OpenGL。在安装目录用 PowerShell 运行下列命令也可明确选择后端。

```powershell
.\bin\Release\Physara.exe --backend=opengl
.\bin\Release\Physara.exe --backend=vulkan
```

| 后端 | 本机条件 |
|---|---|
| OpenGL | 4.6 Core、双缓冲窗口、硬件加速及足够的格式与资源能力。无需 Vulkan 加载器。 |
| Vulkan | 系统 Vulkan 1.3 加载器和驱动，同一队列族支持图形、计算和窗口呈现。需要时间线信号量、同步 2、动态渲染、深度钳制、FIFO 和支持安全释放图像及呈现完成的 surface / swapchain maintenance1。无需 SDK 或验证层。 |

程序优先使用合格独显，同类优先采用系统高性能顺序，无法排序时沿原顺序。仅在没有可用独显时允许合格核显。若无法确认 OpenGL 实际使用了优先设备，或所选后端无合格硬件，程序会停止启动。不会自动更换后端。请按当前驱动的诊断和实际生效配置判断可用功能。

双后端在 Windows 11 x64、RTX 4080 Laptop、NVIDIA 621.01 上核对过。OpenGL 需要系统提供可用的 DXGI 和 DXCore 硬件信息。其他显卡及驱动须通过相同检查，未做兼容性承诺。

把整个目录复制到个人可写的位置，保留 `bin`、`Shaders` 和 `Licenses` 的相对位置。用户版请双击 `bin/Release/Physara.exe`。本机开发验证版的入口是 `bin/Debug/Physara.exe`。每份目录只有一种配置。更新时另用新目录，备份自己的文档及其引用资源，按原相对路径迁移。

安装版默认打开空场景并使用 **Physara.exe 所在目录** 的随包项目。搬移时保留 `Resources/DefaultProject.txt` 和 `Resources/Editor/`。从其他工作目录启动也无需源码、编译工具或旧 Shader 缓存。开发构建则默认打开源码项目。

**切换项目**　在 File 菜单查看 `Current project`，用 `Open Project...` 选择项目文件夹或它的 `Assets` 文件夹。文件夹可含空格和中文。也可运行 `.\bin\Release\Physara.exe "--project=D:\My Projects\Studio"`。使用本机盘符的绝对路径。选择器取消、目标无效或重选当前项目时，原文档保留。启动时选定的项目不可用可重选，隐藏、采样或设定轮询上限的运行会报告失败。

有未保存修改时，可保存后继续、放弃或取消。先保存会写入原项目。未命名时在原项目选场景目录并填作品名。保存期间有新编辑或目标项目失效时留在原项目，查看 `Scene status` 核对保存和切换的各自结果。只读项目可以打开与编辑，写入失败不会改存别处。

**重新进入**　切换成功后进入空文档。用 `File > Recent Projects` 重开项目，`Recent Scenes` 只列当前项目最近成功打开或保存的场景。`Remove` 只移除快捷记录。最近记录位于 `%LOCALAPPDATA%\Physara\RecentProjects.json`，不会替你选择下次启动的项目。

普通可见窗口每次启动都最大化。用系统标题栏还原、移动或再次最大化。要以窗口方式启动，可指定 `--width=1280` 或 `--height=720`，省略的宽或高分别取 1280、720。隐藏和固定采样均保留窗口化尺寸。

如需确认实际用卡，可在安装目录运行下面的短检查。把 `opengl` 改成 `vulkan` 可检查另一后端。等待参考场景完成后，在报告中查看 `device.renderer` 和 `device.adapter`。其中 `kind` 为 `discrete` 表示独显，`integrated` 表示核显，`fallback` 说明是否回退。该检查会打开隐藏窗口，需有可用的图形桌面。

```powershell
.\bin\Release\Physara.exe --hidden --width=656 --height=440 --backend=opengl --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=2 --benchmark-samples=1 --benchmark-vsync=1
```

命令可追加 `"--project=D:\My Projects\Studio"`。核对报告的 `project.resolvedRoot`、`scene.openedPath`、场景摘要和程序身份。报告含本机路径，对外分享前请检查。

<a id="example"></a>
## 打开参考场景，编辑并另存

1. 选择 `File > Open Scene` 或按 Ctrl+O。在 `Scenes` 下单击 `ForwardReference.scene.json`，按 Enter 或点 `Open`，等待模型和环境就绪。也可以在底部 `Assets` 双击这个场景。
2. 确认视口请求已自动切到 `Physical Lighting`。等只读旧图或占位消失后，应能看到材质球、灰板、彩色标记和环境。在 `Render > Path & quality > Requested opaque path` 切换 Forward、Forward+ 或 Deferred，核对 `Effective opaque path`。单样本支持 None、FXAA 和 1:1 HDR TAA。
3. 在左侧 `Hierarchy` 中选择 `Directional 96 lux`，切回右侧 `Object`，将灯光的 `Intensity (lux)` 改成 48 后按 Enter。观察受光面。名称仍是作者写下的 `Directional 96 lux`。
4. 点 `Shot > Exposure`，把 `Exposure compensation (EV)` 改为 2 并确认。再到 `World > Environment`，只关掉 `Sky background`，保留 `Indirect lighting`。检查背景、球面反光和各页的实际结果。按 Ctrl+Z 依次撤销三次，再用 Ctrl+Y 重做。
5. 用 `File > Save Scene As` 或 Ctrl+Shift+S，选 `Assets/Scenes`，把名称改为 `MyLighting`。核对 `Save to` 已显示 `Assets/Scenes/MyLighting.scene.json`，按 Enter。如果已存在，点 `Edit name` 换一个新名称。确认保存成功后退出，再次启动并打开这个新文件，检查照度、曝光补偿和天空用途。保留原始参考文件可随时对照。

项目使用只读的静态 glTF/GLB 模型。模型及其外部文件放在 `Assets/Models`，环境放在 `Assets/Environments`，场景 JSON 只保存引用与编辑结果。不要拆散模型与它引用的文件。动画播放、蒙皮和形变不在支持范围内。

<a id="browse"></a>
## 浏览项目，选择场景

点底栏 `Assets` 或选 `View > Assets`。从项目的 `Assets` 开始，单击文件夹进入，用上方路径返回上级。`Tree` 显示目录树。窄栏中可用它打开临时目录树。把底区上沿向上拖可看到更多内容。点 `Grid` 切换网格，拖动 `Size` 缩放，点 `List` 返回列表。

- **查找文件**　在搜索框输入文件名或相对路径的一部分，或将 `All types` 切到场景、模型、图片或环境。检索包含当前目录的子目录，两项条件同时生效。清空文字并恢复 `All types` 可回到当前目录的直接子项。悬停查看完整路径，选中文件查看详情。搜索时按 Enter 不会打开结果。
- **打开场景**　单击场景后按 Enter、双击或点详情的 `Open Scene`。从 File 或 Ctrl+O 进入时可在同一目录中找场景，取消不影响底区。若按下另一项后拖出松开，请重新单击目标或用方向键明确移焦后再确认。要手输或粘贴项目相对路径，点 `Enter path`，例如输入 `Assets/Scenes/ForwardReference.scene.json`。点 `Browse scenes` 可返回目录。替换前如有修改，先决定保存后继续、放弃或取消。另存路径与待打开目标分别确认。
- **更新目录**　另存成功后，Assets 与打开选择器会自动更新。目录和筛选仍保留，找不到时先核对所在目录和查询条件。外部改动可点 `Refresh`，扫描期间用 `Stop scan` 取消。点状态按钮查看原因。`Partial` 表示部分目录未能读完，可修复后再刷新。刷新失败不撤销成功的保存。目录枚举只记录名称，打开时才检查正文和依赖。
- **找回操作**　过滤后不再显示的文件收起操作区，已加载内容仍保留。清空条件或回到原目录可重新选择。保存冲突或导入失败时，可从 `Scene status` 定位模型来源，核对路径和源 scene 再处置。目录刷新与读取某个模型的新版本是两项独立操作。

<a id="asset-preview"></a>
### 看清纹理和环境

1. 在 `Assets` 搜索图片或环境，或从树进入 `Textures`、`Environments`。先显示类型和文件名，可见的 PNG、JPEG 与 EXR 会分批显示内容。悬停查看路径与状态。缩略图就绪时文件仍可为 `Unloaded`，无需逐个点 `Load`。模型在匹配的源 scene 加载就绪前保留类型标识。
2. 单击文件，在详情中点 `Preview` 放大。小窗口可拉高底区并向下滚动找到详情。查看文件、原始尺寸和状态，用 `Close` 或 Esc 关闭。放大查看不写入项目，也不改变场景选择、历史或相机。
3. 普通图片默认 `Color (sRGB)`，透明处显示棋盘。切到 `Data (Linear RGB)` 按线性通道检查数据，alpha 不会遮住 RGB。两种方式只改变预览，文件名不能确定材质槽用途。
4. EXR 显示整幅全景。相对亮度显示 `Relative radiance`，已标定文件显示 `White` 和单位白亮度。拖动 `Preview` 曝光查看亮部或暗部，点 `Reset EV` 回到 0 EV。关闭后设置不保留。

未加载的图片损坏时，查看提示或打开大图读原因。修复后点目录 `Refresh`。已有加载登记时，检查详情中的加载结果，文件更新后用 `Refresh source`。主动 `Unload` 后即使重新筛选和刷新目录，该文件也保持类型占位，点 `Load` 可恢复。预览名额不足时可选中目标优先查看，在 `Resources` 核对预览的待办和容量。

<a id="import"></a>
## 导入与更新模型

1. 把模型和外部依赖按原相对路径放入 `Assets/Models`。在底部 `Assets` 双击模型可直接在原点创建实例。也可拖到主视口，或从 `File > Import Model` 选文件，再点 `Place at origin` 或 `Pick in viewport`。要输入项目相对路径和可选的 scene 编号，点 `Enter path`。
   - 拖动或点选时，等 `Checking point...` 变为 `Surface` 或 `Ground`。落点是新根的位置，保留源内的偏移和朝向。没有可靠位置时可取消或明确选 `Place at world origin`。留边、测试图和诊断图都不提供表面坐标。
   - 用 `Scene status` 查看进度或取消导入。成功后核对根名称和 ID，在 Hierarchy 展开子节点。按 F 聚焦整棵子树，可单独撤销取景。若等待时改选了别的对象，用 `Scene status > Select instance root` 返回新根。视口可能仍在准备资源。
   - 从实例根或源节点的 Object 页点 `Show model source`，可回到对应模型和源 scene。
2. 在 `View > Assets` 按类型或路径查找模型、纹理与环境，查看缩略图，加载、实例化或卸载。列表和网格的模型行显示 `Model` 和所在目录。对模型点 `Load`，缩略图就绪后会替换类型图标。悬停查看完整路径、`3D preview` 简化说明、状态、解析的 scene 与 CPU 版本，选中后在 `Registered` 查源指纹和导入报告。点 `Scenes...` 可按名称和编号选择。无默认且有多项时须明确选择。也可取消 `Use default source scene`，输入从 0 开始的编号，按 Enter 后再 Load。只有当前选中行使用明确的编号，其余行按默认选项查找。
   - 缩略图显示源层级的初始几何，采用固定视角和简化光照。保留基色、金属粗糙度和遮罩，混合透明近似为样本覆盖，省略扩展层、正式环境与实例覆盖。它不代表主视口的受光、绘制或采用状态。
   - 空图、超限或上传顺延时查悬停提示。可尝试缩小网格降低采样开销，或选中条目优先准备。目录刷新不会重新导入模型。用 `Refresh source` 检查外部变更，已有实例可继续固定旧版。
   - 卸载归还登记容量，已在场景中使用的版本仍由实例保留。要恢复对应卡片，请对同一来源和 scene 选项重新加载。
3. 模型文件变化后，选中原模型，点 `Refresh source`。在下方 `Model refresh` 查看当前版本与候选的短指纹、源 scene 和变化类型。点 `...` 展开进度、保存影响和失败原因。若旧 scene 列表已失效或默认 scene 改了，请通过 `Scenes...` 重新选择，或取消 `Use default source scene` 并指定编号。重复刷新或点 `Load` 不会确认新的默认目标。若原固定版本的默认项一致，且尚未确认新目标，恢复原文件后可直接刷新核对原版。同一文件可以有多个 scene。如果默认项是 0，作品只使用了显式选择的 1，刷新 0 会显示没有活动实例。要更新 1，请先选 1。显式选择新的默认项并刷新，确认采用、重建或看到该组已是当前版后，可重新勾选 `Use default source scene`。若同一文件的多个固定版本仍指向不同默认项，请继续指定编号。
   - 点 `Review impact`，在成员列表中点 `View` 核对稳定 ID、父级、源节点、Primitive、材质编号和几何范围。候选含没有对应成员的节点时，点 `Show new nodes`，再点 `View` 查看源节点、网格和贴图。多个实例共用这份列表，新增节点不计入退役数量。点 `Show members` 返回旧成员。槽多时可用 `Primitive page` 翻页，在页内滚动。`Base color factor inherited` 表示基色因子随源更新，`Fixed base factor` 保留显式值。按用途查看源纹理、图像和像素变化。源 UV、采样器、环绕或过滤方式改变时，可对照新旧值。`Fixed` 标明实例单独设置的分量。`candidate only` 和 `current only` 分别标出新增和缺失的槽，冲突时同号槽仅供比较。`Image inherited` 可以同时有采样覆盖，`External image` 表示实例另有图像。仅改 JSON 排版也会改变保存引用。
   - 看到 `GPU ready` 后，等按钮可用再点 `Adopt candidate`，复查通过才会一次更新同源同 scene 的实例。卡片或 CPU 版本更新时，主视口可能还在画原版本。在选中项的登记详情核对 `fixed source` 与 `drawn in the accepted viewport`。
   - 如果对应关系不明或有覆盖失效，先查看原因。遇到 `Cannot restore the current version on undo`，说明撤销无法恢复原覆盖。即使新版已修复 UV，也要先处理提示中的原法线贴图覆盖，或评估重建损失。切线工作预算不足时请先降低源几何复杂度或移除相关覆盖再重试。点 `Prepare reinstantiation` 准备重建，再点 `Review impact` 逐项检查将移除的实体、附加后代、覆盖和相机。根放置会保留。准备完成后需单独点 `Confirm reinstantiation` 并通过复查才会替换。若本次要移除的取景相机发生变化，请重新核对回退影响再确认。两种提交都可用 Ctrl+Z 撤销、Ctrl+Y 重做。
   - 要放弃这次候选，点 `Keep current version`。筛选隐藏来源时也能保留。读入尚未完成时，保留结果会说明匹配情况未知。保留或采用后显示的根与覆盖数量随当前组更新，已重建移除的覆盖另列。用 `Show source` 找回原来源，重新刷新后再决定。目录不全或来源缺失时检查目录提示，恢复文件后刷新目录。

<a id="edit"></a>
## 编辑与保存

- **保存**　按 Ctrl+S 首次保存，或按 Ctrl+Shift+S 另存。在 `Folder` 选项目内已有的场景目录，在 `Scene name` 只填名称。核对 `Project` 和 `Save to`，按 Enter 或点 `Save`。名称末尾自动补一次 `.scene.json`。也可点 `Enter path` 输入完整项目相对路径，如 `Assets/Scenes/Example.scene.json`。目录缺失时请先在项目中准备好目录再点 `Refresh`。
- **同名文件**　首次保存或另存遇到同名文件时，点 `Overwrite` 才替换所示文件。`Edit name` 或 Esc 返回改名，`Cancel` 取消操作。已命名作品按 Ctrl+S 会直接更新当前文件。保存失败后可在原处修正。若正在操作其它控件，从 `Scene status > Resume save...` 返回草稿。用 `Cancel file` 取消在途操作，进入文件提交阶段后以最终结果为准。
- **保存点**　`Scene status *` 表示场景或主视口中随作品保存的内容有变化。比如把灯调到 48 lux 保存，再改为 36 lux。按 Ctrl+Z 回到 48，若其它内容都与保存时一致，星号消失，详情显示 `Unmodified`。按 Ctrl+Y 重做，星号再次出现。手动改回原值也有效。切页、选择、调整布局和查看诊断不影响星号。
- **保留旧模型后保存**　旧模型在当前会话中仍可用。即使没有星号，只要磁盘文件与固定版本不符，保存和另存都会失败。打开 `Scene status` 查看失败文件、模型路径和源 scene，点 `Show conflicting model in Assets` 定位。可先在外部恢复原文件及依赖再重试，也可以[刷新并采用新版](#import)后再保存。保存会再次核对实际文件。撤销到已保存的旧组可能清除星号，磁盘上的模型不会随撤销改变。
- **未保存修改**　新建（Ctrl+N）、打开（Ctrl+O）、`Close Scene`、切项目或退出时可先保存、放弃或取消。先保存时，未命名文档会进入上述命名步骤。保存期间又有新编辑，即使撤销回这次保存的内容，也须重新发起后续动作。放弃后若打开或切换失败，仍可继续编辑原文档。`Close Scene` 成功后回到空白未命名场景。`After save` 表示保存已完成，后续动作未能开始。
- **选择**　在 `Hierarchy` 选实体，或在正常的 `Direct Lighting`、`Physical Lighting` 画面中单击。可见手柄优先，其次是未被挡住的灯和相机图标，再是最近的有效表面。MASK 孔洞和普通 BLEND 让点击穿过，物理受光中写入深度的透射入口可选。命中背景会清空选择。选中后查看层级高亮、`Inspector` 或视口 `Guide` 中的名称和 ID。
- **查找与定位**　在 `Hierarchy` 顶部输入名称或稳定 ID 的一部分，英文字母忽略大小写。搜索会展开匹配路径，浅灰色祖先给出位置。悬停查看完整名称和 ID。点 `X` 清空查询。若从画面选中了搜索结果外的对象，点 `Locate`（窄栏中为 `Go`）清空查询并定位一次。折叠状态会保留，定位时会展开必要的父行。
- **创建**　空场景也能点层级里的 `Add`。空组、相机、方向灯、点灯和聚光灯都建在根级并自动选中。新相机复制导航位姿和透视镜头。选行只选择对象，需要换镜头时到 `Shot > Camera` 选择来源。方向灯从 1 lux 开始，点灯和聚光灯从 (0, 0, 2) m、1 cd 开始。可在 `Inspector` 提高强度观察受光。
- **改名与显隐**　选行后点层级里的 `Edit > Rename`，输入例如 `Key Light`，按 Enter 或点 `Apply` 确认，Esc 取消。空名显示为 `(Unnamed)`。含换行或空字符的原名不能在此单行框修改。`Visible` 控制该对象自己的表面、灯光和图标，窄栏时从 `Edit` 找到它。按住期间若该值已改变，松开会保留新值并提示重新确认。带 `[off]` 的对象仍可在层级编辑，其手柄与轮廓隐藏。子节点保持各自状态，隐藏相机仍能取景。
- **改父级**　从行的名称拖到目标行，或拖到上方的 `Root` 落点移回根级。放下后保持世界姿态。拖到空白处或按 Esc 取消。自身、后代、零缩放父级或无法用本地变换表示的结果会被拒绝，可在 `Guide !` 或层级的 `Edit` 查看原因。
- **等待拾取**　首次点击可能需要分帧准备。看到 `Picking...` 时可以打开或收起 `Guide`，原点击仍可完成。较新点击或层级选择会取代旧意图。切换预览、叠加、实体显隐、取景或失去有效图像会撤销原请求。隐藏视口后即使立即撤销隐藏，也要等新图显示后重新点击。若显示 `Pick failed`，在 `Guide` 查看原因，恢复后重新点击。旧图、测试图、占位、材质和阴影诊断都不能拾取或启动手柄。
- **取景**　按 F 或在视口用 `Frame > Frame Selection` 聚焦选中实体或组。没有选择时 F 不执行取景。无几何时对准该实体的世界位置。`Frame All` 容纳全部可见几何，没有几何时可按灯和相机取景。绑定场景相机时，按钮上的 `F->Nav` 提示聚焦会切到 `Navigation`。切换和取景一起保存、撤销和重做。聚焦不改变显隐或遮挡关系，F11 只切换布局。
- **编辑叠加**　`Overlays` 一起控制网格、图标、轮廓和手柄。关闭后可点选原图标后方的几何。选择和保存状态保持不变。开关在换文档时保留，新会话默认开启。
- **操作手柄**　选中可见对象后，用 W 移动、E 旋转、R 缩放，或在视口选择 `Move`、`Rotate`、`Scale`。`World` 和 `Local` 分别沿世界轴和本地轴操作。空间不足时打开 `Tools`，再窄时用视口内的 `View` 找到工具、预览、取景和叠加。左键拖动，松开提交一次编辑，Esc 或失焦取消。也可在 `Object > Local Transform` 调节数值或 Ctrl+单击输入。旋转用 XYZ 度数，缩放保留符号。编辑取景相机或其祖先前先切换相机。父变换导致无法表达本地变换时查看面板提示。
- **删除与历史记录**　用层级的 `Edit > Delete`、顶栏的 `Edit > Delete` 或 Delete 键删除所选子树。删除模型实例根时，先前移到别处的源节点和它们的子树也会删除，搜索和折叠不能保护它们。若取景相机被删除，视口回到导航。Ctrl+Z 一次撤销删除并恢复取景，需重新选择要编辑的对象。Ctrl+Y 重做。主视口显隐与比例也可通过 `Edit` 撤销。
- **对象属性**　在 `Inspector > Object` 顶部核对名称和 ID。网格有多个源 Primitive 时用 `Surface` 切换。选择灯时可调线性颜色、照度（lux）或光强（cd）、范围（m）及适用的内外锥角（度）。环境、雾和主视图曝光不依赖选择。
- **关闭窗口**　未保存时可选 `Save and Close`、`Discard` 或 `Cancel`。若提示期间文档变化，请重新确认。普通保存尚未完成就撤销回上一次保存的内容，关窗时可能看到 `Waiting for the save result.`。此时 `Cancel` 只取消关窗。写入成功后，文件记录的是按下保存时的内容，当前撤销后的内容会重新标为未保存。保存失败时，检查 `Scene status` 并重试。下次启动从空场景开始，请重新打开保存的文件。

<a id="object-fields"></a>
### 在 Inspector 的 Object 页调整对象

1. 打开参考场景，选中 `Smooth dielectric`。单击 `Roughness`，输入 `0.85`，直接点 `Metallic`。粗糙度从继承的 `0.24` 变成实例覆盖。按 Enter 或用 Tab、Shift+Tab 转到另一输入框也能确认。只看数值不会把显示小数写回文件。粘贴数值或路径时请使用完整单行。制表符、换行或超长粘贴会整段拒绝。输入有误时，在原框改正后重新确认，或用 Esc 放弃。
2. 从尚未激活的数值框按住左键水平拖动，观察视口变化，松开完成一次编辑。进入文字编辑后，拖动用于选择文字。按 Esc、系统失焦或切换目标会放弃未完成的编辑。一次撤销恢复拖动前的状态。窄栏会把分量或操作放到下一行。
3. 颜色数字用线性值。点击色块展开 sRGB 选色器，选择显示色会换算成线性 RGB，透明度单独编辑。从输入框直接点已展开的色板，先前的文字修改和这次选色可分两次撤销。超过显示范围的镜面色可直接输入线性值。基色下方按用途展开覆盖模式、镜面、清漆、织物、薄膜和透射等适用项。`Inherited` 表示继承，`Reset override`（窄栏可显示 `Reset`）恢复这一项的源值。薄膜等支持显式固定的字段可用 Enter 保留与源相等的值。Unlit 实例若保存了粗糙度等不参与受光的覆盖，可在 `Surface & coverage` 查看并逐项重置。
4. 在网格子节点的 `Texture slots` 中，把 Assets 里的 PNG 或 JPEG 拖到目标槽标题，或展开后点 `Choose texture...`。也能输入 `Assets/Textures` 下的项目相对路径。点 `Show source` 可定位外置图像。基色 RGB 使用 sRGB，粗糙度和金属度分别取线性 G、B。已有图像可展开 `Sampling & UV` 调整采样器、UV 集和变换。继承图像也能覆盖采样参数。`Reset texture slot` 撤销该槽待处理的来源并清除整槽覆盖。
5. 路径确认后等待加载。改选其它对象不会把已确认的来源转给新对象。可用 `Cancel source edit` 取消待处理请求，失败时在原槽改正路径。场景接受后，核对该 Primitive 的受光回执和视口。准备期间显示的上一幅画面仍属于原提交。

<a id="view"></a>
## 画面设置

默认布局中央是 `Viewport`。右栏顶端的四个按钮可直接换页，目标面板关闭时也能重新打开。两个窗口可分开停靠。选择变化不会把你从正在编辑的全局页带走。切页前按 Enter 确认正在输入的全局数字，未确认的草稿不会带到另一页。

| 窗口 | 页 | 用途 |
|---|---|---|
| Inspector | `Object` | 当前实体的变换和组件。选灯后可用 `Inspect shadows in Render` 前往阴影设置 |
| Inspector | `World` | 场景环境和雾介质，无选择时也能编辑 |
| View Settings | `Shot` | 取景相机、曝光、镜头和对焦。选灯时也从这里改曝光 |
| View Settings | `Render` | 当前视图的路径与质量、阴影、屏幕效果和成像。各组显示取景来源 |

底部点击 `Assets`、`Log` 或 `Diagnostics` 打开资产、日志或帧统计，拖分隔线调高度，再点当前入口收起。其它诊断从 `View` 打开。窗口缩小时会先收起底区和左栏，可从底栏或 `View` 找回面板。

工作区保持英文。切换显示器时，字号、控件间距和滚动条跟随当前屏幕缩放。青色边框标出键盘焦点，较暗的辅助文字显示最近结果。菜单和弹层盖住下方内容，操作前可先看当前选项、单位和禁用提示。

收窄右栏后，较长的字段名会移到输入框上方。在层级和资产列表中，将指针停在显示不全的名称上可读完整内容。在 `Assets` 输入路径片段并选类型，在 `Log` 输入消息片段并选最低级别。清空输入框会保留类型或级别限制。窄窗底栏用 `Tree`、`Stats`、`Reset` 和 `Focus` 表示层级、统计、重置和专注。空间不足时，面板入口收进 `Panels`，更窄时 `Focus` 也在其中。极窄时从底栏 `UI` 找到 `Reset Layout`、面板和当前选择。悬停选中对象的短名称或详情按钮可读全名。

建议用英文命名场景和模型。保留 UTF-8 文件和路径，内置字体没有覆盖的字符可在名称预览中显示为 `\u{...}`。输入和保存使用原值，无须把预览中的码点写进文件。

在 `View` 里切换面板。Ctrl+Shift+I 可切换 `Inspector`。输入框、确认弹窗、活动手柄和相机导航会占用各自的输入。先完成或取消当前操作，再使用工作区快捷键。正在打开场景时暂停场景编辑。保存期间仍能继续编辑，新修改需要再次保存。

按 F11 或用 `View > Focus Viewport` 临时专注画面，再按 F11 或点 `Exit Focus` 回到原布局。用 `View > Viewport` 重新打开已关闭的主视口。底栏或 `View` 中的 `Reset Layout` 恢复默认分区和面板显隐，保留场景和选择。若重置时重新打开了视口，撤销只会再次隐藏它。

底栏 `Details`（极窄时为 `...`）旁的摘要优先显示故障、降级、进行中的操作，再显示就绪状态。`+N` 表示还有其它提示。点击进入对应页，或用顶栏 `Scene status`、`Frame status` 直达。`Scene status *` 表示有未保存修改。按 Esc 收起详情，文件作业继续。设置旁的 `...` 可展开完整回执。

- `Scene` 分列当前文件与本次操作目标。很长的路径先显示父目录和文件名，可在 `Full file target` 查看并复制完整相对路径。保存成功但后续打开未能开始时，过长的打开目标单列在 `Open not started`。已开始的打开单独报告结果。打开失败用 `Open...` 重选。保存失败先检查目录、权限和来源，修正[保存草稿](#edit)或用 `Save As...` 改存。导入失败用 `Import...`。仅 CPU 准备好时还需等待实例化，再到 `Assets` 查看固定模型是否已参绘。`Copy` 复制该条原因，无法确认剪贴板时仍可阅读正文。
- `Frame` 分列当前输出、请求、最近接受的画面和故障。`Old image` 只供查看。可恢复的问题会自动重试，匹配输出后在 `Frame history` 保留首错及恢复结果。`Previous document` 和 `Request replaced` 指向原目标。
- `Capture` 按请求号追踪截图。`Window` 核对同步策略、确认结果和拒因。

`Requested` 是请求值，`Effective` 或 `Last accepted preview` 显示已生效的结果。等待资源时可能看到上次画面或带原因的占位。在属性页下方点最近场景票据旁的 `...`，即使关闭了视口也能查上次接受的渲染路径、画幅、抗锯齿、显示配置和调色。重新打开视口后，对照当前画面和新票据。

视口下拉框与 `Render > Path & quality > Preview` 共用基础模式。每次成功打开场景自动请求物理受光并退出阴影诊断，随后可自行改选。空场景启动仍请求基色。直接关闭 `Shadow diagnostic` 恢复原基础模式。用视口的 `Return to Physical Lighting`（窄栏为 `Return`）同时退出阴影诊断并请求物理受光，等待时也可操作。预览选择不写入文件。

图像上方的摘要说明实际显示内容。`Guide` 展开最近窗口回执的图例、选择和限制。`candidates` 是视锥裁剪后进入准备的对象数，`missing` 表示整个对象缺席，`partial` 表示部分源槽缺席。详情按原因列出对象数和源槽数，同一对象可涉及多个原因。被遮挡不算缺席。透射需要普通物理受光，普通 BLEND 仍参与颜色。全部跳过时查看这次请求的拒因和数量。准备提前中止时统计未确认，旧图只说明原来的画面。

| 操作 | 位置与效果 |
|---|---|
| 导航 | 选择导航相机，在有效图像内按住右键配合鼠标和 WASD/QE 飞行，W 前进，E 上升。已用于切换工具或输入文字的 W/E 需松开再按，窗口暂停恢复后也一样。Alt+左键环绕，中键平移，Esc 取消手势 |
| 取景与曝光 | 在 `Shot` 的 Camera 选择相机。`Exposure` 集中编辑光圈 f 数、快门秒数、ISO 和 EV 补偿，按 Enter 确认。可比较请求和最近接受的 EV100、预曝光与票据。正交相机也可调曝光 |
| 镜头 | `Shot > Lens & focus` 以毫米编辑传感器高度和导航焦距，对焦距离用米。场景透视相机保留源视角并显示等效焦距。要改导航焦距或使用飞行操作，先切回 Navigation |
| 材质诊断 | `Base Color` 看基色，`World Normal` 把世界着色法线映射到 RGB，`Material Channels` 的 R 为材质遮蔽、G 为感知粗糙度、B 为金属度，`Emissive` 看线性自发光。Unlit 在这四种模式均显示基色 |
| 受光 | `Direct Lighting` 看直接光与自发光，和材质诊断一样按线性值限幅。`Physical Lighting` 使用物理曝光与 ACES 显示，`Guide` 说明实际环境光照和天空用途。将 EXR 拖到 `World > Environment` 的 `Drop EXR here`，或点 `Choose EXR...`。也可在 Assets 的 EXR 详情点 `Use... > Assign to World`，或在 World 输入 `Assets/Environments` 下的路径并按 Enter。首次设置同时打开天空与照明，换源保留已有用途、倍率和朝向。可取消来源编辑、调整旋转角度和倍率。天空与间接光照至少保留一项，全部关闭请用 `Remove environment` |
| 缩放与抗锯齿 | `Render > Path & quality` 的 `Render scale` 调节场景栅格，范围为 0.50 至 1.00。视口按面板物理像素显示。在 `Render > Imaging` 选择 None、FXAA 或 TAA，诊断预览使用自身的显示设置 |
| 雾与景深 | `World > Fog medium` 设置雾介质，未指定 EXR 也可添加。`Render > Imaging` 选择 Analytic 雾、Physical 景深和 Bloom。点 `Edit medium in World` 或 `Focus and lens in Shot` 调整输入。物理景深需要透视镜头和大于有效焦距的对焦距离 |
| 颜色 | 在 `Render > Imaging` 修改调色值后按 Enter，或用 `Reset color grading` 恢复中性。物理画面使用 SDR sRGB 输出。`Pending acceptance` 表示新画面待确认，旧画面保留原提交票据与原因 |
| 阴影 | 在 [Render > Shadows](#shadow-settings) 开启普通阴影，核对过滤、分辨率、预算、逐灯分配和接触追踪 |
| 表面与反射 | `View > Surface Preview` 可检查深度、法线、粗糙度和屏幕环境遮蔽等。`Render > Screen effects` 可调屏幕 AO 和 SSR。正交相机保留 SSR 请求并使用环境反射。切换透视后可查建立历史或实际追踪的结果 |
| 窗口同步 | OpenGL 中 `Window > VSync` 的勾选表示请求。用 `Effective interval` 看生效值，失败时保留上次确认或标明未确认，可再次请求。Vulkan 固定 FIFO，只读。`Presentation not confirmed` 表示尚无当前交换链确认，确认后显示 `Vulkan presentation: FIFO`。 |
| 窗口标题 | 在 `Window > Title` 输入标题并回车，核对请求和实际结果。字库缺字时，标题回执可显示 Unicode 码点 |

正常退出时，主窗口的停靠位置、分组和浮窗保存在 `%LOCALAPPDATA%\Physara\imgui.ini`。新会话恢复普通布局，按缺省显隐打开面板，选择和撤销记录为空。旧版原始四页叠放会升级，无法确定的布局保留，想改用新分区可点 `Reset Layout`。缺少可用配置时采用默认布局。布局写入失败时保留原文件，不影响场景保存。

<a id="shadow-settings"></a>
### 哪盏灯在投影

在 `View Settings > Render > Shadows` 查看以下两类选项。选灯后也可以从 Object 点 `Inspect shadows in Render` 跳到这里。

- **随场景保存**　`Shadows` 开关、过滤、边长、每视图预算和 `Contact shadows` 档位可编辑、撤销和重做。只读摘要列出同样随作品保存的距离（米）、方向光级联数、透视分割权重和过渡半宽比例。关闭普通阴影仍保留其它参数。文件记录请求值，换设备重开后会按当时的上限重新分配。
- **仅本次查看**　预览模式和 `Shadow diagnostic` 中的级联、聚光或点光选择不随场景保存。成功打开场景会退出诊断并请求物理受光。等待匹配的新画面后再核对结果。

向下滚到 `Shadow budget and lights`，点每盏灯旁的 `...` 查看完整结果。灯多时可翻页，不用改变层级选择。关闭普通阴影后仍可查看灯是否隐藏、是否进入本轮视野或还在等待准备。

- **分配**　参考场景三灯都有覆盖时，开启 `Shadows`，以 1024、32 MiB 为例。每层 D32 占 4 MiB，设备允许时共 8 层。主方向光用 4 级，聚光用 1 层，余下 3 层放不下点光的 6 面。点光仍参与照明。改为 PCF 3×3 和 512，额度允许时可见共 11 层。
- **容量**　`at admission` 是轮到该灯时可用的层数，`Final` 是后续分配结束时的余额。设备层数不足时，加大字节预算也无法容纳整组。删除再撤销恢复的灯在新受光图确认前显示 `unconfirmed`。
- **画面**　`Plan` 列逻辑层和分配代，按含空位的跨度计算字节。`Last lit` 下的物理层来自该次受光票据，可能与逻辑层号不同。用 `Shadow diagnostic` 看方向光级联、聚光或点光面，色相区分级联权重或点光面，明暗表示可见性。没有完整分配时可退回基础画面。选 Off 退出诊断。
- **接触阴影**　普通阴影和接触档位可分别设置。接触阴影只补充已分配普通阴影的主方向光，还需要可用的不透明受光表面和屏幕输入。查看实际灯、档位、步数上限与票据。只有普通受光能确认追踪，High 请求在条件不足时仍可保留。
- **旧文件**　没有 `mainView.requested.shadows` 的 v1 打开时普通阴影关闭，使用 Hard、1024、32 MiB、50 m、4 级、分割权重 0.5、过渡比例 0.05。已有的接触档位会保留。要让它生效，请开启普通阴影并检查主方向光。八项全为缺省时保存会省略该对象。旧版程序拒绝带此对象的文件，需要旧版回读时请保留原件并另存。

<a id="diagnostics"></a>
## 检查画面与运行成本

从底栏 `Diagnostics` 或 `View` 打开诊断。先看 `Window` 与 `Last scene`。G 是一张图的编号，T 是提交票据。窗口可以仅画 UI、暂用旧图或没有成功交换。最近接受的场景可能来自离屏 View。两者的票据不同，数字也会不同。

### 放大阴影和 AO

1. 用物理受光画面打开 `View > Surface Preview`。选 `Directional Shadow Layer` 后用 `Cascade` 换级联。普通阴影必须已有方向光层。常规影深的远端和清除值是 1，主深度 Reverse-Z 的近端是 1。
2. 用 `+`、`-` 等比缩放，放大后按住左键拖动图像。点 `Legend` 展开图例和上次接受的来源，窄栏可向下滚动。图外的尺寸和 `View` 帧号随本次图像更新。`Rev` 是输入内容代，方向阴影的 `C` 和 `L` 分别表示所选级联和实际纹理层，`Light` 标出灯的索引与代号。历史票据另列。点 `Less` 收起。
3. `Screen AO` 需要当前不透明受光实际使用屏幕环境遮蔽。1 表示无遮挡。接近白色时，在图例的 `Black` 输入 `0.95` 并按 Enter，保持 `White` 为 1。黑白端点限于 0 到 1，黑点必须小于白点。`Reset` 恢复完整画幅和原始灰阶。检查不会调整场景 AO 半径。`Material AO (G0)` 读取 Deferred 材质遮蔽，和屏幕 AO 分开。
4. 层级深度按 mip 查看，环境面按立方体方向查看。关闭了对应效果、层越界或资源不足时查看占位原因，等当前来源可用再检查。收起、切到别的标签或完全裁掉画布会停止预览专用工作。

### 找到同一帧的记录

| 入口 | 操作与读法 |
|---|---|
| Frame Statistics | `History` 中点击曲线固定样本，拖动查看相邻点，也可用 `Pause` 和 `Resume`。CPU 工作和整图 GPU 以毫秒表示，GPU 缺样留空。详细等待、准备和绘制范围见 `Details` |
| Lighting & uploads | 查看可见灯与交付灯、分箱时间、溢出格及每次完整查询的局部灯行。尚未建表或构造失败时只列可知的预算和准备事实。格数不能推算像素比例。四块分箱写入已含在 View 写入内。整图还包括 UI 几何等工作，分配与复用次数另计 |
| Render Graph | 在 `Passes` 或 `Resources` 选行固定该次采样。看右侧顺序条、读写版本、范围和消费者，向下滚动可点关联项反查。取消 `Hold` 恢复采样，并清除两页上一次选中的行。`Last sampled scene` 只查最近采到的正常场景，可能早于最近的接受票据。`PARTIAL` 表示不完整，不能从缺行判断工作被裁剪 |
| Selection | 在层级选灯或网格，打开 Render Graph 的 `Selection`。查看对应灯的准备和阴影，或对象页所选 Primitive 的受光记录。一个批次的成本不能分摊成单个对象的实测值 |
| Resources | `Capacity` 显示占用和上限。图池中外部持有与在途可重叠。查看 `Uploads`、`Shader`、`Present` 可追到相应操作。`Details` 展开其它分项 |
| Log | 默认查看警告及以上。将最低级别改为 Info 或更低，展开合并的提交和呈现，或取消分组。按原文或票据过滤，注意保留范围与淘汰计数 |

点击底栏 `Details` 的 `Shader`、`Uploads` 或 `Present` 可直接前往对应记录。原操作可能没有票据。编译失败时先读首错、文件与位置，使用 `Copy details` 复制正文，展开 `Compiler output` 查上下文。超限时只可复制已保留部分。修复源后分别核对请求、有效代和恢复票据。恢复相同内容时可以沿用原代。

<a id="capture"></a>
## 截图

从 `File > Capture Screenshot` 比较三种输出。菜单按当前布局测量预计文件宽高，单位为物理像素。首次展开时等候尺寸出现，输出目录见 `Output folder`。展开菜单不会写文件。若停靠、窗口度量或文档变化使原选择失效，请核对尺寸后重新选择。

| 动作 | 文件内容 |
|---|---|
| `SceneHDR (.exr)` | 只取有效渲染矩形，无留边。天空与透明合成后的场景线性 RGB，已按生产帧去除一次预曝光。位于高度雾、时域、镜头和显示处理之前 |
| `ViewOutput (.png)` | 干净的完整视口画布，保留留边及实际生效的雾、后处理、抗锯齿和缩放。sRGB，不含界面、选择标记或手柄 |
| `FrameOutput with UI (.png)` | 整个窗口客户区的 sRGB 合成图，保留实际绘制的面板、文字和叠加。等 File 下拉和截图子菜单收起再取图。其它可见弹层也会拍入 |

前两项需要正常受光画面。主视口隐藏、显示测试图或阴影诊断时仍可截取正常合成的窗口。三槽全满时请等待或按编号取消。菜单等待期间重新打开 File 会推迟窗口取图。调整画布或切换文档后过期的请求须重新发起。进入文件提交后可能无法取消，请核对最终结果。

关掉菜单，从底栏 `Details > Capture` 查看活动请求、拒因和最近三项结果。成功记录列出文件实际宽高和取得像素的提交票据。窄窗可悬停请求文字或 `Cancel` 查完整状态。其它来源成功不会消除原来的失败。若有 `Unresolved capture`，修正原因后从原入口重试。

截图写入当前用户的 `%LOCALAPPDATA%\Physara\Screenshots`。文件名保留类型、取图时的作品名（未命名时为 `Untitled`）、时间、进程和编号，不覆盖已有文件。成功后在详情点 `Show in folder` 在资源管理器选中文件，或用 `Copy path` 复制完整路径。文件移走或系统定位失败时保留原保存结果与路径。

<a id="troubleshooting"></a>
## 遇到问题时

| 现象 | 处理方法 |
|---|---|
| 报错 OpenGL adapter not verified | 查看失败操作、设备名称和 LUID。若查询失败或类别未确认，先检查驱动和系统图形组件。若分配错卡，打开 Windows「设置 → 系统 → 屏幕 → 图形」，添加报错路径中的 Physara.exe，在选项中指定高性能独显，彻底退出后重启。搬移、切换配置后需要核对新路径。显示器接在核显上并不直接说明渲染设备。 |
| 指定 Vulkan 失败 | 从 PowerShell 检查首个拒因、候选编号和设备。先检查系统运行时和显卡驱动，再核对窗口、队列与所需特性。需要改用 OpenGL 时请明确重新启动。 |
| 启动即退出 | 从 PowerShell 运行对应 exe 查看标准错误。检查显卡驱动及同一配置的 `Shaders/<配置>/EditorUi.pshader`。请恢复完整运行包，避免混用版本 |
| 视口报告资源缺失或准备失败 | 保持视口可见，在 `Frame status` 查看当前请求的准备错误，在 `Scene status` 查看文件错误。检查项目相对路径和模型依赖。缺少某个 Shader 时可改用资源齐全的路径，随后恢复同版本完整包并重启 |
| 保存报告模型源冲突 | 在 `Scene status` 使用 `Show conflicting model in Assets` 找到对应路径和源 scene，处理冲突后重试 |
| 无法保存 | 保持编辑器打开，在当前项目的 `Assets/Scenes` 中选择可写的新目标，解除文件占用后重试。确认新路径及保存状态再关闭 |
| 提示热重载失败 | 普通启动请省略开发选项 `--shader-source-root`。通过 `Details > Shader` 查看原因，有效的随包 Shader 可继续使用 |

运行 `Physara.exe --help` 可查看参数。`--hidden --poll-limit=12` 会用同一图形及编辑器入口短暂运行并退出，仍需要真实图形环境。正常退出及有效帮助返回 0，启动、运行或关闭失败返回 1，参数语法错误返回 2。

随包来源、参考资产授权和第三方通知见 `Licenses/RuntimeNotices.md`，许可原文保存在同级各组件目录。
