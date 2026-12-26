# 第二篇 · 编辑与场景

[全书目录](../Architecture.md) · 上篇 [系统与启动](Runtime.md) · 下篇 [工作集与帧图](Frame.md)

**改动灯光或更换模型，什么会写入文档，什么会失效？**

[输入](#input) · [编辑与撤销](#edits) · [视口](#viewport-input) · [版本发布](#asset-types) · [导入](#asset-import) · [读写](#asset-persistence) · [失效](#static-content) · [曝光](#camera)

<a id="stage-2"></a>
## 2. 让一次输入只产生一次编辑

在[参考场景](../../Assets/Scenes/ForwardReference.scene.json)里选中 `Directional 96 lux`，将强度改为 48 并确认。这个动作涉及三个不同的问题。哪个控件取得输入？谁能写入灯光值？即使当前窗口暂时无法绘制，编辑能否保留？

<a id="input"></a>
### 2.1 事件属于一次轮询

[Platform](../../Platform/Input.hpp) 区分逻辑窗口尺寸、帧缓冲像素尺寸和内容缩放。指针位置使用逻辑坐标。绘制、裁剪和拾取使用经过布局换算的像素坐标。跨屏移动时，三个量可以在不同事件中变化。

[InputState](../../Platform/InputState.cpp) 同时保留按键最终状态和批次中的按下、松开等变化。一次快速点击可以在同一批次内结束。文本输入来自已提交字符，快捷键使用按键语义。失焦释放持有状态并重置相对移动，防止返回窗口时继续旧的拖动。

宿主封存一次输入后，消费者按借用期读取。等待事件期间到达的回调并入下一批。关闭事件交给编辑器决定是否先保存。窗口、光标等原生修改由宿主在安全边界执行。[窗口输入规格](../../openspec/specs/window-input/spec.md)

<a id="editor-input"></a>
### 2.2 会话与面板

[EditorSession](../../Editor/Session/EditorSession.cpp) 持有停靠工作区、活动文档、选择、交互和编辑历史。面板读取快照并提交意图。[ActionRouter](../../Editor/Session/ActionRouter.cpp) 根据模态窗口、文本输入、活动手柄、相机捕获和当前命中决定动作归属。

[工作区](../../Editor/Panels/Workspace.cpp)从同一份快照判断菜单与按键的动作资格。会话按输入顺序处理首次按下，更新历史与选择后再判断后续动作。普通保存按动作到达时的版本捕获快照，同批后续编辑仍可提交。替换和关闭确认绑定文档版本，换版撤销旧激活并保留草稿。文件、导入和截图取消分别绑定实际操作号。回执预览在控件旁预留固定空间，完整内容按需展开。展开和收起只改变工作区展示。

[平台适配](../../Editor/ImGui/GlfwPlatform.cpp)在开始 UI 帧前按当前内容缩放从基准样式生成字号、间距和滚动尺寸。鼠标命中仍使用同一份窗口观察中的逻辑坐标。面板按实际剩余宽度放置字段，[显示辅助](../../Editor/Panels/PanelUi.cpp)将原始名称和路径与控件身份分开。缺字预览、截短和折行只影响展示，过滤与文件操作沿用原文。

菜单、变换选项与灯光行的图标随原控件绘制，不注册独立动作。灯光标识来自实体当前组件。资产主图先使用匹配当前来源版本的内容，缺少预览时才显示[类型图标](Output.md#imgui-renderer)或文字。工具图标不进入项目目录快照、加载登记或文档引用。

| 交互 | 接收方 | 结果 |
|---|---|---|
| 在强度框里输入数字 | [物理属性面板](../../Editor/Panels/PhysicalInspector.hpp) | 提交类型化灯光编辑 |
| 拖动手柄 | [ViewportGizmo](../../Editor/Viewport/ViewportGizmo.hpp) | 持续预览，一次确认或取消 |
| 在有效画面中单击 | [视口](../../Editor/Viewport/Viewport.hpp) | 发出带图像身份的拾取意图 |
| 调整停靠位置 | [工作区](../../Editor/Panels/Workspace.hpp) | 保存本机布局，场景内容保持原样 |

UI 可以在暂时没有可用帧槽时继续处理操作。可绘制轮次先封存 CPU UI 数据，随后才把视口引用解析为[图内纹理](Output.md#imgui-renderer)。[会话规格](../../openspec/specs/editor-session-input/spec.md)

<a id="edits"></a>
### 2.3 事务和撤销

面板经会话的 `EditScene` 或 `EditMainView` 提交意图。Scene 校验实体、引用和物理参数，View 校验自己的请求。[EditHistory](../../Editor/Commands/EditHistory.hpp) 将接受的场景、视图和可撤销的界面操作放入同一顺序。撤销与重做通过拥有相应状态的模块回放。

拖动手柄时需记住开始状态，结束时合并成一次编辑。取消则恢复原值。删除子树会使选择、手柄及未完成的拾取失去目标，运行时还要检查晚到的结果。GPU 资源的回收留给[驻留系统](Frame.md#gpu-residency)。

灯强度从 96 改成 48 会影响场景内容。如果同时把实体名称改成“主光”，名称也需要保存，但名称本身不会改变光照。[编辑规格](../../openspec/specs/editor-domain-edits/spec.md)

<a id="viewport-input"></a>
### 2.4 屏幕上的点属于哪幅图

一块面板可能有裁剪、留边和渲染缩放。工具栏与图例独占画布外的区域。按下时先核对文本、弹层、活动捕获和顶层窗口，再用该事件的位置命中画布与有效图像的交集。扣除面板位置和留边后换算到稳定归一化坐标。渲染采样偏移只在定位目标栅格像素时应用一次。

弹层开合消费本批输入，单纯查看说明不撤销仍匹配的拾取。每次编辑生效后检查视口显隐，包括撤销与重做。隐藏立即使旧图的输入映射失效，同批恢复显隐也要等新图呈现。

[会话](../../Editor/Session/EditorSession.cpp)只按主视口实际采样、正常发布且交换成功的图像建立映射。普通受光图上，实际显示的手柄先接收主键，随后按可见图标、几何覆盖和背景解释拾取。材质和阴影诊断不提供手柄与拾取。阴影诊断请求未获分配时，按实际交付的基础模式判断。测试图、只读旧图和占位不授予编辑命中。GPU 完成后还要复核[请求身份](Lifetime.md#readbacks)。

选择由会话持有。层级和属性面板使用带代的实体身份。若封存面板后选择变化，本轮省略选中标记，后续布局再统一显示新选择。开关[编辑叠加](Output.md#editor-output)不会清空选择。主视口的基础预览和阴影诊断也属于会话请求，只有成功安装打开的文档时才自动切回物理受光。

[导航相机](../../Editor/Viewport/ViewportNavigation.hpp)支持飞行、环绕和平移。离散取景沿当前视线，用导航镜头和切换后的完整画幅拟合世界范围。聚焦汇总所选子树，无几何时取实体世界原点。全景汇总全部可见几何，无几何时可用可见灯和相机位置。解绑场景相机与更新导航位姿共用一次可保存的主 View 事务。发生净变化时，提交及重放都随相机版本一同发布镜头跳转。

<a id="stage-3"></a>
## 3. 从只读模型到可编辑文档

模型描述可复用的源数据。场景描述哪些实例使用哪个版本，以及作者实际做过哪些修改。打开一个场景需要恢复两者的关系。

<a id="asset-types"></a>
### 3.1 三个不同的就绪时刻

| 时刻 | 得到了什么 | 尚需谁确认 |
|---|---|---|
| 资产请求被接受 | 一次可查询、可取消的请求 | 后台读取、解码和校验 |
| `PublishCompleted` 发布 `CpuReady` | 不可变的 CPU 版本，可由实例持有 | 渲染器准备实际需要的资源 |
| 相关绘制进入接受的输出 | 某个 View 已消费该版本 | 旧版本仍由其它持有者及在途提交决定退休时间 |

[AssetManager](../../Engine/Asset/AssetManager.hpp) 限制请求队列、读取和解码预算。作业产出独立结果，所有者在 CPU 边界检查请求是否仍然有效。取消、刷新和卸载不能让迟到结果重新占用已经换代的条目。[发布规格](../../openspec/specs/cpu-asset-publication/spec.md)

[资产浏览器](../../Editor/Session/AssetBrowser.hpp)刷新后，当前实例仍固定原版本。采用候选需要核对规范路径、源 scene、实例组、版本、覆盖映射和驻留资格。兼容时整组提交。映射冲突时明确告知影响范围，由用户决定是否重新实例化。[浏览器规格](../../openspec/specs/editor-asset-browser/spec.md)

<a id="asset-import"></a>
### 3.2 导入 glTF 与 GLB

[导入器](../../Engine/Asset/GltfImport.cpp) 读取 `Assets/Models` 下的 glTF 2.0 / GLB。显式选择的源 scene 优先，其次是合法默认项，最后才使用唯一的 scene。多个 scene 缺少默认项时需要指定。

1. [验证层级](../../Engine/Asset/GltfScene.cpp)。保留节点身份、源槽和局部变换。所选场景使用蒙皮或 Morph 时拒绝。含动画的静态输入使用节点初始变换并报告不播放动画。
2. [校验访问范围](../../Engine/Asset/GltfAccessor.cpp)。根据偏移、步长、计数和元素类型解码。三角形、带和扇统一成保持源绕序的索引三角形，剔除退化面。
3. [构造几何](../../Engine/Asset/GltfGeometry.cpp)。按实际材质需要核对法线、UV 和切线空间。缺少合格切线且满足生成条件时使用 [MikkTSpace 适配](../../Engine/Asset/GltfTangents.cpp)。
4. 处理材质与依赖。不能支持的 required 扩展阻止导入。optional 扩展只有在合法退路存在时才能忽略，并说明保留了什么。材质组合还要满足[实际着色路径](Shading.md#materials)。
5. 发布包含依赖身份、所选场景和支持报告的[模型记录](../../Engine/Asset/ModelAsset.hpp)。外部几何或图像发生变化也会影响源版本。

[静态导入规格](../../openspec/specs/static-gltf-import/spec.md) · [资产来源与使用范围](../../Assets/README.md)

<a id="asset-images"></a>
### 3.3 图像的意义由用途决定

同一张解码图可以被多个材质槽引用。图像记录保存像素，纹理引用携带采样器、UV 集和变换，用途决定颜色域与通道解释。基色和自发光 RGB 需要 sRGB 解码，法线与 ORM 按线性数据取样。ORM 的 R、G、B 分别承载遮蔽、粗糙度、金属度。

[环境图](../../Engine/Asset/EnvironmentDecode.cpp)保留线性辐亮度、编码与标定依据。文件未提供有效的绝对标定时按相对亮度处理。场景分别请求照明和天空，预滤波、旋转和强度的消费见[环境光](Shading.md#lighting)。

<a id="asset-persistence"></a>
### 3.4 打开与保存的提交点

[参考场景](../../Assets/Scenes/ForwardReference.scene.json)展示实际格式。UTF-8 `*.scene.json` 保存在 `Assets/Scenes`。模型、外置纹理和环境分别从 `Assets/Models`、`Assets/Textures`、`Assets/Environments` 解析。路径相对于项目资源根，文件边界检查真实位置和访问范围。

| 写入文档 | 留在当前会话 |
|---|---|
| 稳定实体 ID、名称、父子关系、局部 TRS、可见性及组件 | 活动句柄、GPU 对象、图版本、帧票据 |
| 实例源路径、源 scene、`sourceVersion`、节点映射和稀疏覆盖 | 模型字节、加载进度、候选版本、缩略图 |
| 环境、介质、主 View 导航位姿、相机引用和支持的画面请求 | 本机停靠布局、选择、撤销栈、离屏请求、有效输出和历史 |

[SceneDocuments](../../Editor/Session/SceneDocuments.cpp) 串行协调文件操作。JSON 只在[读取](../../Editor/Session/SceneDocumentRead.cpp)和[写出](../../Editor/Session/SceneDocumentWrite.cpp)等文件边界解释，Scene 和 View 使用类型化记录。

- **打开** 冻结文档修改，仍可显示进度或取消。验证格式、引用、依赖和参数，完整候选在 CPU 边界一起替换活动 Scene 与主 View 请求。失败仍保留原文档。
- **保存** 捕获独立快照，允许继续编辑。先写目标目录中的临时文件，写完关闭后才替换。成功只确认捕获的版本。此后有新编辑仍显示未保存。另存成功才改变路径。
- **关闭** 对未保存内容处理保存、放弃或取消。等待保存时又发生编辑，需要重新确认。已经进入文件提交阶段的请求按实际结果处理。

[持久化规格](../../openspec/specs/scene-document-persistence/spec.md) · [用户操作](../../Runtime/Runtime.md#edit)

<a id="stage-4"></a>
## 4. 准备可供渲染的状态

<a id="scene"></a>
### 4.1 实体、实例和变换

[Scene](../../Engine/Scene/Scene.hpp) 以文档内稳定 ID 保留跨保存的引用。运行时身份还包含 Scene 和槽代号。撤销删除可以恢复同一稳定 ID，旧的运行时句柄仍然失效。

[事务](../../Engine/Scene/SceneTransactions.cpp)校验父子关系、无环约束和引用。[世界变换](../../Engine/Scene/SceneTransform.cpp)从受影响的根向下传播，按 `worldFromParent × T × R × S` 合成。几何使用完整仿射矩阵，镜像会改变绕序和切线朝向。相机和有方向的灯使用独立单位朝向。保持世界姿态换父级时，新父级必须可逆，结果也要能表示为局部 TRS。

<a id="static-content"></a>
### 4.2 为什么需要多个版本

| 变化 | 主要受影响的状态 | 下游动作 |
|---|---|---|
| 仅重命名 | 文档版本 | 重新判断是否已保存 |
| 改灯光强度、材质覆盖或静态物体 | 文档与渲染内容版本 | 更新受影响记录，旧内容历史失效 |
| 增删灯、几何或更换固定源布局 | 渲染结构与内容 | 重建对应提取布局 |
| 连续移动相机 | 相机输入和视图状态 | 用新旧相机评估重投影，独立检查镜头跳转 |
| 调整主 View 的持久化请求 | View 自己的文档版本 | 重新准备请求，按实际结果判断历史兼容性 |

`RenderChanges` 记录结构代、起止内容版本和变更明细。只改环境时明细可能为空，内容版本仍能前进。运行时把增量分发给所有帧槽后才确认消费。[静态场景规格](../../openspec/specs/static-scene/spec.md) · [快照更新](Frame.md#prepare)

<a id="camera"></a>
### 4.3 投影和曝光

[CameraSnapshot](../../Engine/Renderer/Prepare/CameraSnapshot.hpp) 同时保留稳定投影与实际采样投影。稳定投影使用有限裁剪范围，不带抖动。采样投影保留原近远面语义，允许无限远透视，并在需要时加入本次抖动。固定宽高比投影在画布中形成有效矩形，后续深度重建要使用对应矩形。

[View](../../Engine/Renderer/View.cpp) 以光圈数 N、快门秒数 t、感光度 S 和补偿档数计算预曝光。导航相机用传感器高度与焦距决定视场，场景相机保留源投影。

```text
EV100       = log2((N² / t) × (100 / S))
preExposure = 2^(补偿档数 − EV100) / 1.2
```

例如 f/2、1/4 秒、ISO 200 得到 EV100 = 3。增加一档补偿，工作域内相同光照的值翻倍，物理灯强度保持不变。历史颜色必须按生产时的曝光换算。[相机与视图规格](../../openspec/specs/view-preparation/spec.md)

<a id="physical-inputs"></a>
### 4.4 物理量由谁解释

方向光给定照度 lux，点光与聚光给定发光强度 cd，世界距离用米。灯节点缩放不会同时改写光强、范围或锥角。环境强度是对环境源的倍率，材质自发光写入表面贡献，不会创建额外的局部灯。

回到 96 → 48 lux 的编辑。其它条件相同且数值未饱和时，这盏灯的线性直接光贡献减半。场景还含有局部灯、环境光和显示映射，最终屏幕色码不要求减半。要验证这次修改，应先定位[实际灯表](Frame.md#light-preparation)，再比较对应的[线性光照](Shading.md#lighting)。

---

[全书目录](../Architecture.md) · 上篇 [系统与启动](Runtime.md) · 下篇 [工作集与帧图](Frame.md)
