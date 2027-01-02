# Design

## Context

[I02-D01-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) 的[目标](proposal.md#why)横跨浏览、视口和编辑事务。提案基准为 `v2.0@dcc89d6`。下表是现状，后文是拟议改动。

| 现有入口 | 消费者与缺口 |
|---|---|
| [DirectoryView](../../../../Editor/Panels/DirectoryView.cpp#L728)、[AssetPanel](../../../../Editor/Panels/AssetPanel.cpp#L296)、[DocumentPanel](../../../../Editor/Panels/DocumentPanel.cpp#L321) | 双击分支只打开场景。模型可显式填 scene 编号并 Instantiate，File 导入仍要求路径。目录视图的选择器只选场景。 |
| [SceneImport](../../../../Editor/Session/SceneImport.cpp)、[实例计划](../../../../Engine/Scene/Scene.cpp#L498) | 已有单个待导入意图，直接调用历史创建原点实例，成功只报告阶段。缺少落点、返回新根和自动选择的步骤。 |
| [视口映射](../../../../Editor/Session/EditorSession.cpp#L1972)、[拾取](../../../../Engine/Renderer/Paths/Forward.cpp#L3709) | 有已呈现图像的身份及整数像素换算。现有结果是实体索引，图标还可覆盖几何，不能据此求世界位置。 |
| [Object](../../../../Editor/Panels/PhysicalInspector.cpp#L500)、[World](../../../../Editor/Panels/PhysicalInspector.cpp#L1033) | 从文字路径进入 [PhysicalEdits](../../../../Editor/Commands/PhysicalEdits.cpp#L303)。两类来源共享一个待发布位置，已区分目标、操作号、旧值与正式资产请求。 |

## Goals / Non-Goals

**目标**　让同一项目来源从看见、选取、确认到提交可以逐步核对。面板只收集意图，EditorSession 决定当前归属，Asset 交付只读版本，Scene 和历史拥有修改，Renderer 与 Runtime 证明落点及实际出图。一个 change 联合验收这条链，避免拖放与选择器分期交付不同语义。

**边界**　只处理项目内现有类型。保留[单根](../../../specs/runtime-lifecycle/spec.md#requirement-keep-project-consumers-bound-to-the-confirmed-root)、[文档版本和来源保护](../../../specs/scene-document-persistence/spec.md#requirement-resolve-scene-and-asset-references-from-the-project-root)、[普通浏览不导入](../../../specs/editor-asset-browser/spec.md#requirement-show-versioned-thumbnails-on-demand)。不做系统文件拖入、批量放置、物理碰撞、自动对齐法线或连续模型幽灵预览。沿用现有英文 UI 和原始 UTF-8 路径。保存点、兼容刷新、日光与高级环境来源分配各留在后续计划。

## Decisions

<a id="actions"></a>
### 1. 共享目录和校验，分开保存交互状态

扩展 [DirectoryView](../../../../Editor/Panels/DirectoryView.hpp) 的选择用途。File > Import Model、槽选择器、World 选择器各借同一项目的只读 BrowserIndex，限定模型、图像、环境类别。沿用搜索、面包屑、当前目录、同名父目录、完整相对路径、显式确认和取消。保留 Enter path、原编号和现有操作。选择器取消不改底区。用独立窗口状态可避免临时筛选污染 Assets，也避免新增一次项目扫描。实例、槽和环境的 Show source 借用 [定位入口](../../../../Editor/Session/AssetBrowser.cpp#L346)，按实际来源定位，继承图回到所属模型。

| 操作 | 不拖动的等效入口 | 交付目标 |
|---|---|---|
| 拖模型到主视口 | File 选模型后点选视口。双击、Instantiate 或 File 也可直接选原点 | 一次新建，使用明确的来源、scene 选项和位置 |
| 拖 PNG/JPEG 到槽 | Object 同一槽选择图像 | 当前实体代、固定版本、源 Primitive 和槽 |
| 拖 EXR 到 World 环境区 | World 选择器或 Assets 当前 EXR 的指派菜单 | 当前 Scene 的环境，与实体选择无关 |

工作区持有一次手势的值快照，拖放载荷只作类型和本次操作标识。按下记录项目、文档、目录与交互代、原始路径、类型、适用的 scene 选项和可得的登记身份。拖未选中行取该行，不能依赖松开才更新的浏览选择。经过阈值后撤掉本次双击资格。绘制顺序不能决定目标，封存后复核来源仍属于本视图结果及实际释放处的目标。仅滚动与目标被替换分开判断。已确认的动作自持全路径，不借行号、显示摘要、控件或跨帧指针。

沿 [ActionRouter](../../../../Editor/Session/ActionRouter.cpp) 处理优先级，视口点选期间消费该次按键和释放，保留现有层级拖动及 Open 语义。禁用按下不能等到可用后重放。布局、目标或输入失效撤销未确认动作，异步状态在固定区域更新。用操作号取消已确认请求，不让按钮因就绪而换位。另行确认的请求按自身寿命结算。[输入增量](specs/editor-session-input/spec.md) · [浏览增量](specs/editor-asset-browser/spec.md)

<a id="source-scenes"></a>
### 2. 显式查 scene，按实际导入版本确认

[现有导入器](../../../../Engine/Asset/GltfImport.cpp#L217)先解析主文件，再处理选中层级和依赖。复用受控 [ResourceIO](../../../../Engine/Core/ResourceIO.hpp)、[容器解析](../../../../Engine/Asset/GltfDocument.cpp#L177)和[选择规则](../../../../Engine/Asset/GltfScene.cpp#L153)。仅在明确查列表或需要补选时，在 Asset 的受限后台工作中读取主文件，按顺序返回编号、名称、默认信息及主文件指纹。一次只保留当前查询，限制输入、解析和结果字节，检查编号范围。把取消、资源不足、无可选项、待选择与格式错误按类型交回，不解析错误文案。无需为列出名字逐个尝试导入或给每张卡片常驻一份文档。

显式编号优先，否则沿合法默认、无默认且仅一项的次序。多项无默认时保留操作上下文并等待用户选定，取消即终止。查询本身不建登记。默认与显式编号继续用各自的登记键，列表选择携带来源及主文件身份，在实际加载时对照 [ModelRecord 首项输入](../../../../Engine/Asset/ModelAsset.hpp#L415)与解析编号。列表和当前登记不符时提示重新查看或显式刷新，不借缓存换版。正式版本仍含所用依赖，复用同代请求，不绕过同源指纹冲突、卸载和显式采用。纯目录刷新不承诺自动发现全部字节变化。[导入增量](specs/static-gltf-import/spec.md)

<a id="point"></a>
### 3. 只取受光图的一个样点

采用[实际合成覆盖和代表深度](../../../specs/static-forward-rendering/spec.md#requirement-deliver-the-shared-scene-composite-and-its-representative-reverse-depth)。CPU 包围盒会挡住孔洞，遍历源三角形还要重做当前参绘、实例材质和透明判定。直接把 D32 复制到 staging 也缺少 [OpenGL 传输资格](../../../../RHI/OpenGL/Formats.cpp#L346)。因此在两端复用同一条图内路径。

1. Editor 以实际交换且仍可交互的主图为起点。用当次逻辑位置、顶层命中、裁剪与有效显示矩形求稳定 UV。拖动显示指针和等待状态。只留最新位置，移动使旧提示失效。点选或松开时锁定本次位置，匹配已显示点则直接复用，否则显示等待并只接受最后位置的结果。输入失效或用户取消后不再兑现该次操作。
2. [正常图](../../../../Engine/Renderer/Paths/Forward.cpp)按需在主路读取同一 `composite` 的 `hdrColor.a` 几何覆盖和 `depth`。沿 [PickPixel](../../../../Engine/Renderer/Picking.hpp) 使用实际渲染矩形和该图 jitter。新增单样点 Shader，用整数寻址将有效 D32 位型或独立背景标志写入 1×1 `R32_UINT`，再声明匹配的 CopySource 与 MarkReadback。无效值须可拒绝。避免全图读回，也不重画几何。有限远面深度 0 可有覆盖，BLEND 保留后层，透射取入口。灯图标和手柄不参与取样。
3. Runtime 保存本次生产的像素、相机、图像身份、提交与位置序号。[相机快照](../../../../Engine/Renderer/Prepare/CameraSnapshot.hpp)用有效渲染矩形内的像素中心、Reverse-Z 和 `viewFromRenderClip` 反投影，除以齐次分量后用 `worldFromView` 得到世界点。避免再次扣抖动。只有已证实的背景才按稳定射线求与世界 `y=0` 的交点，沿[网格](../../../../Shaders/Passes/EditorOverlay/Overlay.frag#L34)核对近平行、前向、裁剪及可靠距离。地面依据与网格开关分开，关叠加时仅显示当前操作的提示，不重启网格绘制。
4. Editor 检查有限性与可表示范围，用稳定投影标出当前点和 Surface 或 Ground。等待或失败有明确反馈，无法定位时保留另选原点和取消。旧图、诊断、测试图、留边和遮挡处不生成空间点。确认有效位置后将世界坐标交给原文档，加载时移动相机不会重新解释已确认的位置。只移动创作根枢轴，源模型离中心很远时仍可按 F 取景。

<a id="readback"></a>
### 4. 分开放置与选择，沿用真实提交的退休规则

[Runtime 帧](../../../../Runtime/Frame.cpp)仅在存在合法需求时准备落点角色，使用独立用途的有界端点，至多一个在途样点和一个最新待取位置。复用 [PickReadbacks](../../../../Runtime/PickReadbacks.cpp) 的票据、查询和 staging 处理方式，结果按用途分派。避免挤掉普通点击或把深度位型解释为实体索引。忙或冷准备时不阻塞主色。专属准备或额度拒绝在录制前撤去本分支，保留正常候选和原因。通用错误沿原安全 UI、前缀和退出路径处理。

复制确实执行、提交被接受后立即关联原票据的事件，后续轮在[文档及输入更新后](../../../../Runtime/Main.cpp#L526)非阻塞轮询，核对实际行跨度和映射结果。交付前复核本次需求、场景及内容代、视图与映射代、相机、布局、实际路径、程序代和有效呈现。同取景的新帧可服务原位置，保存原呈现与实际生产两份依据，禁止挪用安全图票据。失配立即撤销消费资格，原生资源仍按原提交退休。空闲和纯离屏不申请工作。

沿[程序目录](../../../../Engine/Shader/ProductVariants.cpp)、[准备与 ABI 检查](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)、[管线槽](../../../../Engine/Renderer/Paths/ForwardShaderKeys.hpp)、[生成规则](../../../../Engine/CMakeLists.txt)、[运行入口](../../../../Runtime/Resources.cpp)和[安装清单](../../../../Runtime/CMakeLists.txt)接入新角色。跟踪真实输入、接口、反射和换代，按既有额度准备，不提高全局预算或新增 RHI 能力。[落点增量](specs/editor-viewport-output/spec.md) · [读回增量](specs/editor-frame-graph/spec.md)

<a id="instance"></a>
### 5. 同一笔事务交付位置和新根，自动选择服从更新的意图

[EditorSession](../../../../Editor/Session/EditorSession.cpp#L220)统一接入所有实例化入口。保留一个导入操作，包括待补 scene 或待定位时的可取消阶段，后继冲突操作报告忙。只在确认来源和位置后进入正式加载，明确受理才通知浏览器恢复对应的模型预览资格。若此时发现没有默认且存在多个 scene，转为待补选，沿原操作保留已确认的位置，选定后再按明确编号请求一次。提交前复查活动根和文档、来源选项、完整目录缺失结论、请求代与 CpuReady。显式路径仍按原读取资格。手势未结束则延后，重复检查。原有 New/Open/Close、切项目和退出顺序保持，旧意图不能跨文档。取消不终止共享读者。

[Scene::Instantiate](../../../../Engine/Scene/Scene.hpp#L249) 增加缺省为零的根平移，本入口创建无父级的根。沿用层级新建的办法，从同一创建计划取得新根稳定 ID，经 [ApplyPlannedScene](../../../../Editor/Commands/EditHistory.cpp#L468)提交一次，成功后才在本 Scene 解析存活句柄。避免按名称或最后一行猜测，避免先实例化再补一次位移。旋转、尺度和源根下所有相对变换原样保留。Undo/Redo 只回放领域事务。

会话在放置操作获准时记录[选择意图顺序](../../../../Editor/Session/EditorSession.cpp#L686)，使更早的拾取不能迟到覆盖。再选同一项、清空、新点击等也推进顺序，不能只比较实体值。成功且没有更新意图才经 Select 选择新根。后来的点击若因场景内容改变而无效，依原拾取规则保留当前选择，不能补选新根。失败及取消不清空原选择。封存后换选时旧手柄立即不可操作，下一轮统一层级、属性和标记。反馈提供实例名和定位入口，过滤挡住根时可主动定位并展开子节点。保持全局页、焦点与取景来源，F 沿[已有取景事务](../../../specs/editor-domain-edits/spec.md#requirement-frame-a-selection-or-the-scene-through-the-main-view)。[实例增量](specs/static-scene/spec.md)

<a id="bindings"></a>
### 6. 只替换原目标的图像来源

[材质槽](../../../../Editor/Panels/PhysicalInspector.cpp#L500)沿用当前分组、可见性与[有效材质校验](../../../../Engine/Scene/SceneMaterial.cpp)。把可接受的槽标题也做成明确的目标，折叠时仍能辨认用途。区分仅可重置的覆盖与可接收新图像的槽。按槽说明颜色域、通道及有效 UV，检查 Primitive、切线与组合限制。初建空槽仅有 UV1 时沿用现有起始覆盖。World 常驻环境入口保留原路径和移除，菜单操作无需改选实体或跳页。

[PhysicalResourceIntent](../../../../Editor/Commands/PhysicalEdits.hpp#L110) 持有完整路径与类型化目标。封存后先核对原目标、来源和可编辑性，再让通过准入的新操作取代前一项。当前 Begin 会先 Reset，需把无效目标、类型及准入拒绝挡在取代之前，反馈与仍有效的旧请求分开。只保留一份已确认的图像或环境候选，按操作号取消。保留 [T03 卸载规则](../2026-12-30-preview-project-textures-and-exr/design.md)。属性指派可以请求正式图像，但不替用户解除预览抑制，仍由受理的 Load 或 Refresh source 解除。缩略图像素和预览曝光都不作为调用输入。

完成时核对请求、目录来源、原绑定与存活目标。逐次观察重置、移除、换版、删除与重放，防止中途失效又恢复同值。保留确认后编辑的采样参数或最新环境设置，复用 [WriteSurface 与 SetEnvironment](../../../../Editor/Commands/PhysicalEdits.cpp#L440) 提交净变化。沿用初设倍率 1、默认旋转、天空与照明均开启。验证拒绝或等待时保留旧值，画面只按匹配的[材质与环境回执](../../../specs/editor-domain-edits/spec.md#requirement-report-source-support-and-distinguish-requested-resources-from-accepted-rendering)报告。[编辑增量](specs/editor-domain-edits/spec.md)

## Risks / Trade-offs

- [点位反馈有延迟] → 只显示匹配样点，区分等待、背景和失败。小物体边界按实际像素中心解释，固定视角用已知平面及重投影核对。精确位置不承诺物体底部贴地。
- [界面与图预算相互影响] → 对照相同场景的空闲、拖动、取消与临界容量。核对实际输出、UI 反馈、附加资源和票据，不用提高预算掩盖失败，不做提速结论。
- [同名或异步换代误写] → 对照原请求、固定版本与实际目标，复测迟到、失焦、切项目和取消时机。原版大模型只按计划验证可操作性和状态。

## Migration Plan

不改场景格式、素材、默认启动、项目目录或用户配置。新根位置写入原有局部变换，纹理和环境沿 v1 既有字段，重新打开仍校验真实依赖。程序和同配置整套 Shader 一同生成、安装、搬移及回退。缺项须按实际消费边界报告。回退程序及其资源无需转换作品。实施时更新操作说明和稳定架构，实测条件与结论留在本 change。
