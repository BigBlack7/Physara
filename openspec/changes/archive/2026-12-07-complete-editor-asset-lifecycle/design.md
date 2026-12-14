# Design

## Context

D16-T01 以 [提案](proposal.md) 的工作包边界为准。当前 `AssetManager` 按来源和导入选项合并作业，已发布记录随共享引用存活。源失效保留最后有效载荷，并且当前登记表按服务寿命计数。`EntityRecord::model` 固定实例源，`SceneTransactions::Resolve` 为普通编辑拒绝换绑并复用源节点指针。Renderer 在正常图接受后确认存活写入，按已观察的固定版本集合移除旧几何目录。`SceneDocuments` 已在 Save 和 Save As 后台核对快照中固定模型的实际依赖。 [资产服务](../../../../Engine/Asset/AssetManager.cpp) · [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp) · [驻留](../../../../Engine/Renderer/Paths/Forward.cpp) · [文档事务](../../../../Editor/Session/SceneDocuments.cpp)

## Goals / Non-Goals

### Goals

- 给目录快照、CPU 加载、固定模型绑定、候选驻留和正常 View 输出分别保留可辨认的拥有者与身份。
- 在现有 CPU 发布边界、RenderGraph 和完成票据上交付浏览、采用、回退、保存和卸载。

### Non-Goals

- D16-T02 处理场景字段与工作区持久化，D16-T06 处理综合诊断及面板成本报告。源资产延续项目内只读 glTF/GLB 和辅助图片合同，场景延续 v1 文件，暂存内容随当前运行期 owner 的实际寿命管理。

## Decisions

<a id="catalog-and-thumbnails"></a>
### 1. 目录读取与预览按需执行

Asset 与 Core IO 共享资源根和实际路径校验。目录作业枚举 `Assets/Models`、`Assets/Textures` 与 `Assets/Environments` 中符合当前类型入口的普通文件。目录快照有条目、扫描工作量和完成容量上限，刷新只发出拥有型结果。在浏览器首次可用及用户显式刷新时采样目录，路径和类型过滤读取快照。完整刷新可以确认文件消失，部分或失败的枚举仅报告已获事实。目录项的加载继续通过对应的 Asset 请求验证实际打开的文件。逐条即时解析会把文件工作带入 UI 构建，而且会为不可见资产占用额度。 [编辑器面板合同](../../../../Docs/Architecture/Scene.md#editor-input) · [资源根读写](../../../../Engine/Core/ResourceIO.hpp)

EditorSession 拥有浏览选择与短期意图。面板以项目相对路径、类型及适用的已解析源 scene 标识动作，通过工作区现有输入路由提交。SceneImport 保留浏览器意图最初选中的来源，在历史写入前读取本轮已发布目录，完整快照确认该来源缺失时撤销其提交资格。共享资产请求、已有实例及其他可用来源的意图仍有各自的寿命。若已有 Scene 引用，诊断从固定记录展示源和实际依赖，层级树继续指向存活实体。 [实例意图](../../../../Editor/Session/SceneImport.cpp) · [浏览会话](../../../../Editor/Session/AssetBrowser.cpp)

模型、普通纹理和环境的枚举条目都携带实际目录规则。选择与登记查询沿用当前目录条目的匹配结果，显式冷加载以打开的文件核对别名，成功的正文读取给出固定记录的路径。这样可将仅改变大小写的纹理或环境定位到已有 CPU 请求和预览，并从实际的新行卸载。大小写敏感目录中的独立路径各自占用登记。 [资源目录](../../../../Engine/Core/ResourceIO.cpp) · [资产登记](../../../../Engine/Asset/AssetManager.cpp)

无法核实路径的纹理或环境请求仍可报告有界诊断。一旦目录、显式打开或后台读取取得同源证据，AssetManager 优先保留已核实的登记。首次核实时优先交付已完成的读取，其次保留在途请求，同等条件下保留实际拼写对应的诊断。其余已证实同源且未核实的登记随关联作业一并退出。源查找规则来自文件观察，适用于首次成功加载及复用已发布内容。 [资产登记](../../../../Engine/Asset/AssetManager.cpp)

缩略图从已有 CPU 版本或可见项实际请求的解码结果生成有界显示像素。普通纹理按显示用途解释，环境使用明确的 SDR 预览变换，模型无可用基色预览时显示类型图标。工作区缩略图使用现有 `UiTextureId` 与图内上传、采样和接受合同，键包含固定版本、展示用途和尺寸。缓存按条目、像素字节及 GPU 占用计费，待上传、已提交未退休部分均纳入容量。只为实际可见项发起准备，隐藏时停止新的缩略图工作，令旧需求失效。淘汰先注销 UI token，再按 UI 帧和原提交保活结束。初始容量以目标资产集及现行 Asset、UI 上传预算核定，并在验证记录公开所用上限。 [UI 纹理合同](../../../specs/editor-ui-rendering/spec.md#requirement-resolve-and-retire-versioned-ui-texture-references) · [编辑器纹理 owner](../../../../Editor/ImGui/UiTextures.cpp)

<a id="source-mapping"></a>
### 2. 先证明源关联，再形成换绑计划

Asset 继续使用现有源失效、导入与发布序列。`sourceVersion` 仍覆盖所选 scene、主文件及实际参与导入的外部依赖。由 EditorSession 持有一次文档级模型候选，关联当前 Scene、规范模型路径、实际源 scene、当前请求/源代、新旧固定版本及适用组。普通导入与浏览器导入共用同组资格校验，默认导入选项和显式选择相同源 scene 时落入同一文档组。若导入会使该组混用不同源指纹，给出重导入恢复入口，等待用户完成组级处置。 [现有导入](../../../../Editor/Session/SceneImport.cpp) · [模型指纹](../../../../Engine/Asset/GltfImport.cpp) · [场景来源合同](../../../../Docs/Architecture/Scene.md#asset-persistence)

显式冷模型请求在 Core 读边界从已校验句柄取得文件的实际拼写，并记录各路径组件所在实际目录的大小写查找规则。主文件正文与依赖由后台读取，快照按同一规则核对登记证据。目录枚举从已有目录句柄取得同样的规则，可以继续定位仅改变大小写的路径，并为本次实际观察到的文件提供规则。固定记录各自持有原路径、源版本及依赖证据。 [资源路径](../../../../Engine/Core/ResourceIO.cpp) · [模型登记](../../../../Engine/Asset/AssetManager.cpp)

Scene 按精确路径和实际源 scene 识别同组，目录查找规则变化时该组继续受同一源版本约束。比较大小写不同的固定记录时，以较新的受控读快照所观察的目录规则查找旧拼写。记录的进程内观测时间来自读入路径与规则得到核实的时点，与解码完成及发布顺序独立。无法判断先后时，双方规则都须支持有差异的组件。事务预检按忽略大小写的拼写缩小范围，再逐对核对版本。冷请求以当前显式打开的文件查找原登记，面板和登记查询采用目录条目的当前观测。v1 打开在复算旧摘要前也先用当前文件核对旧拼写。大小写敏感目录中的独立文件可分别加载。 [模型分组](../../../../Engine/Asset/ModelAsset.hpp) · [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp)

基线的自动兼容证明使用同一选定 scene 的相同模型描述字节。对 glTF 使用已读取的主 JSON，对 GLB 使用现有导入校验的 JSON chunk。将其中能证明关联的摘要随固定记录交付，保存指纹沿现有算法。由相同源描述确定节点、mesh、源 Primitive 和材质引用的对应，再按解码结果核对组件与槽是否存在、UV 与切线是否可用、材质有效组合和全部保留的覆盖是否合法。这样允许修改引用的图像或几何载荷，也能拒绝同名同数量重排。描述发生变化且缺少可验证映射时，提供显式重新实例化。保守判定会拒绝一部分语义等价的主描述编辑，换绑的稳定目标可得到核对。 [模型读取](../../../../Engine/Asset/GltfDocument.cpp) · [固定记录](../../../../Engine/Asset/ModelAsset.hpp) · [实例覆盖](../../../../Engine/Scene/SceneTransactions.cpp)

候选校验读取完整受影响组，包含重挂到实例根外的存活源节点，尊重已经删除的节点及作者保存的创作参数。CPU 候选和 GPU 准备与可见面板分离。确认采用时使用原后台源核对入口复查候选实际依赖，最终在 CPU 发布边界检查请求、一致的 GPU 资格、Scene、组成员、原固定版本、来源目标和覆盖条件。无关编辑继续有效。有效组的相关条件变化时撤销旧资格并按最新输入重新准备。真实文档 Open 冻结期间门控采用，文档切换使旧流程失效。取消会话意图与取消共享导入的拥有权各有边界。 [源核对](../../../../Engine/Asset/SourceVerification.cpp) · [CPU 资产请求](../../../specs/cpu-asset-publication/spec.md)

<a id="adoption-and-recovery"></a>
### 3. 在 Scene 事务内发布组级操作

沿 Scene 的候选事务构建受影响版本变更，供 Renderer 准备只读资源需求。提交时重解受影响节点缓存、Primitive 槽、材料与世界范围，固定新版后推进所涉及的文档、渲染内容和提取结构版本。直接替换实例根指针会让仍绑定旧记录的节点缓存和下游帧数据失配。提交保留兼容组现有 ID、运行期代、选择、作者层级和覆盖。更新在正式 SceneFrame 提取之前，一次性对消费者可见。 [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp) · [帧提取](../../../../Engine/Renderer/Prepare/SceneFrame.cpp) · [文档与内容版本](../../../../Docs/Architecture/Scene.md#edits)

成功的显式采用进入现有有界 `EditHistory`，历史记录固定实际接受的两端，通过同一 Scene 校验重放并推进版本。历史回放只处理已经接受过的绑定，冷资源由当前正常画面准备，活动源的可保存性仍由磁盘核对决定。失败或取消只撤销当前候选。既有编辑历史对持久 ID 的处理保持有效，旧依赖跟随历史条目、快照和实例的真实寿命。 [编辑历史](../../../../Editor/Commands/EditHistory.cpp) · [Scene 重放](../../../../Engine/Scene/Scene.cpp)

结构冲突时给出可执行的组重新实例化入口。利用现有源节点清理与实例化规则形成完整替换候选，确认前显示将被替换的根、关联节点及影响的后代和覆盖。保留仍能判定的实例根名称、局部放置和父引用。若旧父将消失且目标无法验证，先通过现有层级命令调整，再确认替换。新组验证及驻留通过后同批退出旧节点和安装新节点，选择、活动相机和撤销按现有 Scene/Editor 事务处理。 [层级事务](../../../specs/static-scene/spec.md#requirement-apply-hierarchy-mutations-as-domain-transactions)

<a id="candidate-residency"></a>
### 4. 候选驻留用真实的后继绘制依赖确认

Renderer 按候选组的实际静态数据，复用现有的几何页、物理材质解析、纹理用途及子资源准备。旧活动数据和新候选并列计入预算，新版使用安全的物理范围。候选就绪针对匹配的固定资源与材质用途。Shader、相机、可见性和 View 的实际受光输出继续从正常准备及接受记录取得。把候选直接插入活动 SceneFrame 会提前改变 Draw 和历史资格，单靠新建 GPU 对象又无法证明已定义内容。 [GPU 驻留合同](../../../../Docs/Architecture/Frame.md#gpu-residency) · [静态驻留实现](../../../../Engine/Renderer/Materials/StaticGpu.cpp)

候选与正常绘制共用几何布局、覆盖绑定和辅助表面采样判定。匹配的角色包含颜色布局及适用退路、阴影 caster 的覆盖布局、独立覆盖材质和适用的独立表面。MASK 复用已准备的基色 alpha，含真实基色图的 OPAQUE 额外准备白图覆盖行。这些存储都参与图尾交付与接受检查。 [静态绘制](../../../../Engine/Renderer/Draw/StaticDraw.cpp)

借用安全帧槽，将候选写入追加到现有 RenderGraph 上传。采样纹理及材质表沿已有后继用途交付，顶点、索引页目前无法用 ShaderRead 表达其真实角色，补充限定在已导入页及精确区间的顶点/索引图尾交接。图尾状态仍使用该物理页原约定，下一图以相同 owner 持有的接受事实导入有效范围。候选分支服务后继正常绘制，无需将新源纳入当帧实际颜色。上传前沿原有图活性、设备与物理包预算作准入；丢弃可选分支时保留正常绘制和基础 UI。 [现有图出口](../../../../Engine/Renderer/RenderGraph/PassResources.cpp) · [图尾活性](../../../../Engine/Renderer/RenderGraph/GraphCompiler.cpp) · [几何交接增量](specs/render-graph-contract/spec.md)

在 `Runtime/Frame` 已有完整图接受边界，按同一候选身份检查实际需要的几何、材质和纹理写及匹配的物理持有。复用本来已接受的区间。裁剪、失败或只有前缀票据的工作继续按实际访问保活，只有完整接受结果可供采用。Renderer 持有已准备的必要资源直到撤销、失配或转交活动版本，准备或解除时以显式候选所有权变化驱动保留集合更新。继续沿 `ObserveModelTable` 消费成功提取的场景，分别处理未提取、已提取为空和已提取但无可绘几何。结束旧代的目录引用后，槽和 RHI 完成权威负责实际区段复用。 [提交边界](../../../../Runtime/Frame.cpp) · [上传确认](../../../../Engine/Renderer/Paths/Forward.cpp) · [在途保活](../../../../Docs/Architecture/Lifetime.md#retirement)

EditorSession 为已交付 Renderer 的候选保留退出通知。Runtime 在每轮 CPU 编辑收尾消费该通知，再领取新候选。即使同轮按最新组重规划并取消，退出回执也仍交付给上轮实际持有者。 [资产会话](../../../../Editor/Session/AssetBrowser.cpp) · [运行时循环](../../../../Runtime/Main.cpp)

候选准备只占一个活动模型采用流程，额度由旧活动预算、新代需求和实际在途占用共同决定。只有能随真实退休恢复的容量等待标作 Pending，旧有效集合与候选即使在可回收项清退后仍超限时交付硬限制和原因。后续轮次按已接受进度与实际预算推进。

<a id="unload-and-persistence"></a>
### 5. 卸载归还登记容量，保存仍以固定源快照为准

显式卸载撤销选定的已登记来源及导入配置和该登记中的旧请求，释放 AssetManager 持有的载荷与占用槽。允许同一槽之后以新 `AssetId` generation 登记，保留既有运行期版本键的唯一性。源刷新继续使用同一登记内的单调内容代。使用 `InvalidateSource` 模拟卸载会留下目录引用和登记容量。显式卸载会退役工作区的预览和匹配采用意图，该来源在列表中显示未加载，等待再次明确加载。Scene、历史和已捕获文档可继续使用自己的固定 CPU 记录。真实文件删除由后续目录和源核对观察。 [资产入口](../../../../Engine/Asset/AssetManager.hpp) · [版本退役增量](specs/cpu-asset-publication/spec.md)

文档依旧用项目相对模型路径、所选 scene 和原算法计算的 `sourceVersion` 恢复固定引用。统一同组判定并让已有 `VerifySource` 的错因带回对应资产恢复入口。Save 与 Save As 继续在捕获边界以实际固定内容组装快照，按实际源字节验证后经安全替换发布。成功确认仍只标记捕获的 Scene 和主 View revision。在保存尚未结束时完成重导入，已捕获的旧源仍按该快照校验，晚到回执不能清除新编辑的 dirty。 [源校验与保存](../../../../Editor/Session/SceneDocuments.cpp) · [持久化增量](specs/scene-document-persistence/spec.md)

打开 v1 引用时可恢复旧文档使用的大小写拼写。后台先核实该引用仍打开同一个规范来源，再用旧引用的父目录还原外部 URI 路径键，按 v1 算法核对固定字节的摘要。保存使用规范路径和对应的固定摘要。 [模型引用核对](../../../../Engine/Asset/SourceVerification.cpp) · [文档源解析](../../../../Editor/Session/SceneDocumentAssets.cpp)

## Risks / Trade-offs

- **源描述相同仍可能改变有效几何** → 在新记录中复验实际依赖、有效 Primitive/UV/材料语义与覆盖。用外部依赖改动的正例和表示能力变化的反例区分。
- **候选写入没有实际执行** → 用独立的精确图出口和正常接受事实追踪版本。原生验证比较旧画面、接受后的新画面及失败前缀。
- **旧代继续占用容量** → 将资产目录、Scene/历史、缩略图和 GPU 区段的拥有关系分别计数。通过卸载重载及在途轮转确认归还时点。
- **来源在确认与保存之间再变** → 采用按候选源快照复查，Save 与 Save As 独立核对各自捕获的实际固定版本，已写文件由现有提交边界保护。

## Migration Plan

先接入目录、请求和 Scene 候选资格，再贯通 Renderer 图准备和正式采用，最后从正式工作区交付诊断、冲突恢复与卸载。现有 v1 文档在原入口读取。回退只涉及本次新增的运行期流程，已成功写入的场景仍使用 v1 引用。 [实施任务](tasks.md)
