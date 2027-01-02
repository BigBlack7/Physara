# Tasks

[I02-D01-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) · [提案](proposal.md) · [设计](design.md) · [前置 T04](../2026-12-30-render-model-geometry-thumbnails/tasks.md#archive-result)

2026-12-30 提案基准 `v2.0@dcc89d60bf11de4ff61ca9c71225d11cedcdec25`，创建前工作区干净，无活动 change。维护者已另行授权 A 实施至待 B 首审。以下按依赖推进，各自只勾本人已验收的项。实际配置未知时写待确认。按[证据约定](../../../../.agents/skills/physara-verification/SKILL.md)把临时脚本、夹具与回执限于 `build/I02-D01-T05/`，不进入正式构建。先核对旧证据的源码、配置、设备、输入和产物，区分当前实跑、匹配复用、未覆盖与不适用。历史回执不能证明新增入口、放置或画面。

## 1. A · 选定同一项目来源

- [x] 1.1 实现[只读 scene 查询](design.md#source-scenes)。以 glTF、GLB 的默认、唯一、无默认、多项同名与无名、显式 0、越界和仅未选场景含蒙皮作对照。核对[列表](specs/static-gltf-import/spec.md)名称、顺序与正式导入编号。用无效容器、输入及结果超限、取消后迟到验证有界失败。普通浏览不读模型正文，查列表不解码外部依赖、不生成加载登记。更新[导入说明](../../../../Docs/Architecture/Scene.md#asset-import)。
- [x] 1.2 将列表选择关联到实际模型主文件。用主文件重排、依赖单独变更、旧登记命中、卸载后重载、同名异根和刷新期间改选，核对选项、卡片、正式请求和固定版本。失配不按旧编号换源，原 Load、Refresh source、采用及手输 scene 保持各自语义。
- [x] 1.3 按[入口表](design.md#actions)复用目录与独立选择器状态。实点列表、网格、File、Object 与 World，验证同名父目录、长路径、空目录、部分枚举、类别过滤、取消和原路径退路。对照 [T02](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#final-verification) 的场景双击、Ctrl+O、搜索 Enter、加载和卸载。核对[浏览指南](../../../../Runtime/Runtime.md#browse)。

## 2. A · 限定接收动作与实例事务

- [x] 2.1 接入[输入归属](specs/editor-session-input/spec.md)。从未选中行拖起，交叉测试双击、松开后移动、遮挡、搜索、弹层、相机、手柄和层级拖放。按住期间切过滤、重排、换目标、失焦同批恢复及 Esc，复测 [T02 取消反例](../2026-12-30-browse-project-assets-and-open-scenes/review-signed.md#cr-004)。各次至多一个合法动作，未确认操作不穿透、不改历史。
- [x] 2.2 支持[一次创建并定位新根](specs/static-scene/spec.md)。对照多根、嵌套、镜像、复用网格的原点与非零平移，比较源节点局部值、独立根和重放身份。非有限位置、不合法 TRS、同源异指纹整体拒绝，旧固定实例、选择、版本和重做分支不变。
- [x] 2.3 串联双击、Instantiate、File 手输与选择器的[单操作导入](design.md#instance)。分别在加载、CPU 就绪等待手势、取消后迟到、第二次请求忙、仅过滤、完整刷新确认缺失、冻结和换文档时核对实例数、版本与共享读者。显示真实进度、支持报告、根和子节点，不能以提交成功确认绘制。同步[模型操作](../../../../Runtime/Runtime.md#import)。
- [x] 2.4 复用 [I01 选择检查](../2026-12-26-align-viewport-preview-and-selection/tasks.md#final-verify) 的方法。先选灯再导入，交错旧命中、旧背景、稍后新点击、重选同一灯和显式清空。实看名称、层级、Object、手柄和已封存帧，旋转核对实际实体。验证视野外实例定位、F 取景、独立撤销与重做，保持全局页焦点和旧灯值。同步[选择说明](../../../../Docs/Architecture/Scene.md#viewport-input)。

## 3. A · 主视口落点与实际读回

- [x] 3.1 按[取样设计](design.md#point)接入单点程序、ABI、角色、按需准备与安装。按[构建入口](../../../../Docs/Build.md#shader-build)核对干净和增量 Release、反射、热重载换代与拒绝、包缺失的实际消费结果。确认无需求时无专用图工作，未破坏普通点击或已接受 Shader 代。
- [x] 3.2 接入[配对覆盖与完成回执](specs/editor-frame-graph/spec.md)。在真实 OpenGL 和 Vulkan 检查图读取、样点、复制、提交、呈现、Poll 和映射。对照槽忙、延迟、取消、专属准备或额度拒绝、失败前缀与安全图、切根及退出。证明无过早读取、串票或无界积压，主图和离屏合格输出可继续。更新[读回说明](../../../../Docs/Architecture/Lifetime.md#readbacks)。
- [x] 3.3 将拖放与选择器点选接到[同一反馈与根位置](specs/editor-viewport-output/spec.md)。用已知平面和孔洞覆盖三路径、透视与正交、有限远面与天空同深度、透射和 BLEND、缩放留边、抖动和叠加开关。比较独立世界点、重投影像素、可见标记与根平移。背景按地面交点验，近平行、背向、诊断、旧图和失败不得默落原点。
- [x] 3.4 快速跨表面移动并在另一处释放，在读回前换图、换相机、隐藏重显或取消，再对照锁定点后仅移动相机。确认仅当前点能落地。固定输入对照空闲、等待和取消的预算、场景状态及窗口与干净输出，复查 [T04 临界 UI 条件](../2026-12-30-render-model-geometry-thumbnails/tasks.md#final-verification)，区分额外取样成本与主图退路。

## 4. A · 指派图像并核对实际消费者

- [x] 4.1 接入[项目纹理](design.md#bindings)。逐类核对现有槽的可用性与用途提示，用同图在基色、线性数据和扩展槽分别拖放、选择及手输，比对目标实例与另一同源实例的实际覆盖和受光。覆盖 JPEG、带 alpha 的 PNG、仅 UV1、继承采样、缺 UV、切线不足、受限组合及错误类型。对照 [I01 对象编辑](../2026-12-29-improve-object-inspector-editing/tasks.md#final-verify)，更新[槽操作](../../../../Runtime/Runtime.md#object-fields)。
- [x] 4.2 接入 World 投放、EXR 菜单与选择器。无选择时初设、仅天空或仅照明时换源，在等待期间改变倍率、朝向及用途。比较原路径、相对与标定源的请求、匹配普通帧及可见结果。保留雾、灯、主图曝光与 [T03 独立预览](../2026-12-30-preview-project-textures-and-exr/tasks.md#final-verification)，同步[世界页说明](../../../../Runtime/Runtime.md#view)。
- [x] 4.3 按[编辑增量](specs/editor-domain-edits/spec.md)核验原目标结算。交错切页、同槽采样更新、重置或移除、同路径重试、独立取消、跨类型取代、换版、删除后撤销、缺失、越界、解码及准入失败。核对原请求与操作号、保留值、零或一笔历史及重做分支。验证只撤销本次意图，拒绝的手势不挤掉其它合法工作。显式卸载后指派图像不恢复预览，再明确 Load 才按当前就绪版本显示。
- [x] 4.4 实现并核对[定位来源](specs/editor-asset-browser/spec.md)。从模型及子节点、继承图像、项目纹理和 EXR 返回 Assets，比较过滤、同名、部分结果及版本冲突。验证正常指派、清除、撤销、重做、按现有 v1 另存重开，比较稳定 ID、根位置、相对引用及有效设置。原模型和参考作品保持不变。

## 5. A · 联合自检与交审

- [x] 5.1 在当前候选按[安装检查](../../../../Docs/Build.md#scene-files)补齐可复测操作并实跑双后端。覆盖常用与窄布局、缩放、手势打断及恢复。留存实际输入、窗口操作与同尺度画面、目标值、提交和退出回执。分别对照拖放与选择器路径，无需手输、取消零修改、每项净变化一步撤销。明确未验证设备与条件。
- [x] 5.2 串联 [D01 全部 T](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01) 与[试用 22、23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。从无关目录启动开发版，直接找仓库参考场景、Camera、Gallinera Table、纹理和 EXR。另用[搬移安装](../../../../Docs/Build.md#runtime-install)与两个含中文和空格的可写项目，对照同路径异内容。双击场景、看两种不同几何缩略图、选灯再拖小模型、旋转聚焦、换纹理和环境、定位来源、筛选防误卸载。记录复制到 exe 目录及手输资源路径次数均为零。按[素材边界](../../../../Assets/README.md#distribution)仅查原版大模型浏览、放置意图和真实状态，完整出图与保存重开归 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。
- [x] 5.3 核对计划、七份增量、说明与直接消费者，检查链接、Git 差异及 OpenSpec 单项和全量严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md#handoff)登记基准、实际候选、暂存与未暂存差异、未跟踪输入、检查入口、证据和限制，给出 [B 档位与风险](../../../../Docs/Iteration/AgentModels.md#review-tier)。更新当前入口与任务状态，停在待 B 首审。

## 6. B · 独立首审与注释

- [x] 6.1 对照实际候选和证据独立查验，组合重放落点失配与退休、旧选择抢回、来源改投、指派兼容与 D01 流程。按 CR 编号登记触发、影响、依据和复验，或写无发现依据。记录实际配置、覆盖与限制。
- [x] 6.2 通读本轮涉及的完整第一方文件及直接消费者，按[注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐说明，核对 C++、Shader、CMake 各自的注释影响，登记覆盖与缺口。

## 7. A · 整改与自检

- [x] 7.1 保留 B 注释与历史证据，沿原 CR 独立判断、整改并自检。无须修改也写依据，误报交 B 核实。更新候选、回归、限制与复核档位建议，交回维护者调度。

## 8. B · 复核与双项签收

- [x] 8.1 核对最新实际输入，沿原编号复验，回归受影响消费者并补齐注释。未通过沿原编号退回，全部关闭或有据撤回且证据充分后分别签收代码正确性与注释可读性，写明版本、配置、范围和限制。

## 9. A · 最终验证、同步与归档

- [x] 9.1 核对双签和实际候选。缺签或产品、构建输入有变化时保留现场并交 B 复核。相符才留存签收原件与只重定位链接的阅读副本，在本文件登记实际调度、版本、CR 结论、覆盖、证据和限制。
- [x] 9.2 最终验证并执行 OpenSpec verify，逐项核对要求、场景、设计和 D01 证据。按验证范围同步主规格，逐项回读新增与修改内容，保留原场景，不重复合并。严格校验后归档。
- [x] 9.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后复查工件、链接、活动列表及严格校验，追加收尾结果，更新[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05)和[迭代入口](../../../../Docs/Iteration.md#current-stage)。核对全部承接与整体验收，通过才完成 D01 并建议 D02 开发档位。I02 计划仍在原位。全部成功才按模板复位问题单，失败保留现场。Git 和后续调度交维护者。

<a id="a1"></a>
## 2026-12-31 · A 实施与自检

基准与输入见[交接](review-signed.md#handoff)。A 实际模型与推理级别待维护者确认。前置 T01 至 T04 已归档。沿用七份增量，未修改主规格、文档格式、渲染路径或全局额度。检查资料在 [I02-D01-T05](../../../../build/I02-D01-T05/)，下文相对目录均以此为根。早期调试产物不作候选证据。

交审检查覆盖 7 份增量、7 项新增、2 项修改、29 个场景。保留原有 6 个场景。OpenSpec 严格校验单项 1/1、全量 58/58。工作区与索引分别执行 Git 差异检查，未跟踪输入另按清单核对。链接、候选与复测入口见[问题单](review-signed.md#a1-inputs)。

### 来源与文档

- 只读查询复用主文件快照与解析器。限制一名工作线程和两个作业位置，列表对象与名字合计限 1 MiB。正式请求以实际主文件指纹核对场景编号，版本还包括依赖。拖动在按下时记录来源、登记和文档。选择器独立于底栏的显式 scene。复测 [同名](../../../../build/I02-D01-T05/VK4/pickwhich.png)、[独立选项](../../../../build/I02-D01-T05/VK4/separate.png)、[显式 0](../../../../build/I02-D01-T05/GL4/choice.png)。
- [领域与会话用例](../../../../build/I02-D01-T05/cpu.cpp)链接本次 Release 库。[GL](../../../../build/I02-D01-T05/check-GL.log) 和 [Vulkan](../../../../build/I02-D01-T05/check-VK.log) 各 169 项断言。含 glTF/GLB、重名与无名、无默认、非法默认、仅被选项含蒙皮、缺依赖仍可列名、解析前取消、源与结果超限。交换两项目的主文件、只换外置 PNG，分别核对旧登记、失效、刷新、卸载与重选。旧列表不授权新内容。导入取消后共享请求可完成，等待手势、换文档、忙、完整刷新缺失、非有限位移及同源冲突均未误写。
- 同一模型的两棵子树分别放在原点与指定平移，按源节点比局部属性。撤销后旧句柄不可用，重做按稳定身份恢复。验证基色、金属粗糙度、清漆、UV1、缺 UV、缺切线、损坏与越界、替代与独立取消、删除重放、保留采样和重做分支。显式卸载后指派仍抑制预览，明确 Load 才恢复。环境初设两用，换源时关闭天空、改旋转和倍率，验证撤销与移除。以 [v1 另存](../../../../build/I02-D01-T05/cpu-43760801896300/Assets/Scenes/Proof.scene.json)重开，核对实体 ID、根位置、纹理 UV 及环境。

### 设备与时序

- Windows x64，MSVC 19.44.35228，VS 2022，NVIDIA RTX 4080 Laptop，621.01。两棵 Release 构建树，[干净构建](../../../../build/I02-D01-T05/clean.log)后在两树分别[补编最终面板改动](../../../../build/I02-D01-T05/clean4.log)和[构建交审程序](../../../../build/I02-D01-T05/app4.log)。[接口清单](../../../../build/I02-D01-T05/product/Generated/Shader/Release/PlacementSample/Manifest.json)与生成文件逐项核对，包在两树和安装版相同。交审程序取 product，未以 clean 的 exe 替代。[安装](../../../../build/I02-D01-T05/install4.log)后搬移。
- [固定几何](../../../../build/I02-D01-T05/probe-scenes.py)给出已知平面、MASK 孔、BLEND 后层、透射入口和有限远面。[诊断驱动](../../../../build/I02-D01-T05/gen4.py)在独立副本提供坐标、延迟 Poll 和故障，走真实图、提交、映射与退出。[26 组回执核对](../../../../build/I02-D01-T05/validate.log)包括双端三路径、正交、透视、0.75 渲染比例及 TAA。98 个有效世界点，检验平面 Z、稳定重投影和地面交点，取样中心相对目标最大偏差 0.5 渲染像素。深度 0 有覆盖仍命中，空白、近平行与背向不猜原点。
- 取消旧悬停并推迟 5 轮 Poll，旧值不交付。[GL 失败前缀](../../../../build/I02-D01-T05/probe4-opengl-late/receipt.log)有票，[Vulkan](../../../../build/I02-D01-T05/probe4-vulkan-late/receipt.log)无票，均无旧结果交付，后续样点成功。录制前注入专属拒绝和实际移去包分别有原因。热重载在隔离源码副本使片元编译失败，保留代 2，修复后代 3 有取样提交。每端空闲、连续移动和取消分别有 0、39、13 次复制，三次相同条件的 FrameOutput、ViewOutput 与 SceneHDR 各自在同端逐字节一致。该组在面板之后注入需求，不含可见拖动提示。
- [选择次序](../../../../build/I02-D01-T05/ordergen.py)另跑两端各三组。旧命中与旧背景延迟到创建后，选择仍为新根。导入后再发新点击，场景更新使点击过期，保留原灯。读回未完成时撤销原映射，恢复后原样本不再适用。源版本、更晚重选与显式清空另在会话用例核对。
- [T04 压力对照](../../../../build/I02-D01-T05/edgegen.py)按 HEAD 差异把原诊断插回本次源码，重新编译。固定 12 行、悬停和窗口截图。GL 显式清空选择的 [4139 × 4046](../../../../build/I02-D01-T05/rowsHoverClearshot-card/receipt.log) 顺延预览后余 10 B。自动选中新根增加属性与手柄开销，同一尺寸两侧均超限，安全图保留旧内容，截图失败，诊断按预期返回 84。保留新选择，宽度减一后 [GL](../../../../build/I02-D01-T05/rowsHoverSelectedshot-card/receipt.log) 顺延后余 68 B，[Vulkan](../../../../build/I02-D01-T05/rowsHoverVkshot-card/receipt.log) 可直接接收。成功组均连续 7 帧为内容代 2、13 次绘制，截图只录制一次。GL 同组差异仅在预览状态提示，见[像素比较](../../../../build/I02-D01-T05/compare.log)。

<a id="a1-d01"></a>
### D01 联合自检与试用 22、23

- 从无关目录实际操作正式程序，96 DPI，1280 × 720 和 890 × 612。四组共 150 张客户区图，退出均为 0。[开发版](../../../../build/I02-D01-T05/Dev4/actions.json)不指定项目，找到仓库参考场景、纹理与 EXR。分别拖入原版 [Camera](../../../../build/I02-D01-T05/Dev4/camState.png) 和 [Gallinera Table](../../../../build/I02-D01-T05/Dev4/tableState.png)，有缩略图、实例根、子节点和导入状态。主图明确显示 Upload failed 和只读旧图，撤销后恢复。完整出图与保存重开按原分界交 I03-D02-T01。
- 搬移安装版分别打开 [甲项目 Vulkan](../../../../build/I02-D01-T05/VK4/actions.json) 与 [乙项目 GL](../../../../build/I02-D01-T05/GL4/actions.json)。同路径异内容，子节点为 First mesh 和 Second mesh，两项目共 96 个文件哈希未变。默认流程手输资源路径 0 次，手动把项目素材复制到 exe 旁 0 次。双击场景，先选灯，从未选中的行拖过两处表面，最终在 (410,249) 放置，根平移约为 (−2.39149, 0.985836, 0.577485) m。旋转 Z 到 −88.3278° 后撤销，F 取景并撤销，原灯仍为 96 lux。File 点选 (504,249) 创建另一棵根，X 为 −0.791489 m。对照[两种几何](../../../../build/I02-D01-T05/VK4/twogrid.png)、网格 Esc、关闭叠加后的标记、筛选收起旧详情、场景列表与来源定位。
- 检查基色 PNG、JPEG 选择与撤销，变化只在模型处，撤销后主图矩形像素一致。核对[线性槽](../../../../build/I02-D01-T05/GL4/linearResult.png)、[受限槽](../../../../build/I02-D01-T05/GL4/locked.png)、[清漆回执](../../../../build/I02-D01-T05/GL4/coatDetail.png)。EXR 拖放、菜单与选择器均实点。甲项目从[准备中的旧图](../../../../build/I02-D01-T05/VK4/envPending.png)到[标定源匹配](../../../../build/I02-D01-T05/VK4/envApplied.png)，错投 PNG 被拒。乙的两份 EXR 内容相同，用路径与票据核对。同尺度图和像素差异保留在各组目录。
- [窄布局与兼容](../../../../build/I02-D01-T05/Narrow4/actions.json)单独测试 Ctrl+O、搜索 Enter、测试图、留边、取消、显式原点、正常点选、恢复尺寸。向测试窗口连续投递失焦与恢复消息，释放未创建模型，后续明确操作有效。专测旧入口时手输模型和 PNG 路径各一次，查显式编号、继承图像与 Nearest 采样。未写入仓库素材。
- 以前各 T 只复用方法、既有边界及隔离夹具。仅本机 Release，未测其他设备、跨屏 DPI、真实设备丢失或系统耗尽。未逐项重放历史盘符、极长路径、部分目录及全部摄像机与手柄组合。未注入每一种驱动错误、在途切根或并发独立离屏请求，按映射退役、文档替换和共享路径核查。预览临界与落点拒绝为受控条件，未据此推断性能。实际 B 配置与独立结论均待 B 登记。

<a id="a2"></a>
## 2026-12-31 · A 整改自检

承接 B 首审的 8 项发现，逐项判断、修改及复验见[同一问题单](review-signed.md#a2)。A 实际模型与推理级别待确认。使用独立静态 CRT Release 树重新构建、安装和搬移。实测两端点选取消及恢复、旧列表刷新和重选、原目标指派与分开的拒绝反馈、跨槽释放、双窗图标顺延、近面地面距离及对应回归。见[检查汇总](../../../../build/I02-D01-T05/A2/validate.log)。仅勾 A 整改项，B 复核、双签和后续收尾均待进行。原 A1 与 B1 证据保留。

<a id="a-final"></a>
## 2026-12-31 · A 核对最终签收

- 维护者依次调度 A 开发、B 首审、A 整改、B 复核、A 收尾。D01 建议 M（GPT-6.3 Astra，`xhigh`），两轮审查建议 X（GPT-6.3 Astra，`max`）。A 实际模型与推理级别待确认。B1 为独立 Codex 会话，B2 记录为 Codex（GPT-6 系列），实际档位、修订与推理级别待确认。
- [B2 双签](review-signed.md#b2-signoff)覆盖代码正确性与注释可读性。[CR-001 至 CR-008](review-signed.md#问题与整改)由 A2 整改、B2 逐项复核关闭，2 项 P1 为取消穿透和旧列表重建错配，6 项 P2 涉及材质准入、反馈归属、跨槽释放、缩略图回退、地面距离与静态 CRT 安装。无撤回或遗留项。历史记录按当轮状态保留。
- [签收前后核对](../../../../build/I02-D01-T05/Final/preflight.log)以 `v2.0@dcc89d60bf11de4ff61ca9c71225d11cedcdec25` 为基准。写入前暂存 0，未暂存 54，未跟踪 18。B2 清单 72 项工作区文件与 1159 项证据全部匹配。54 项产品与构建输入的 SHA-256 为 `5852a80deae5d54f74cbb77f7e45d8276eed12c8445fdd43b35d250a0c2d2e49`。收尾仅变更规格和交接文档，按[阶段检查](../../../../build/I02-D01-T05/Final/identity.py)复验产品输入。
- [签收清单原件](../../../../build/I02-D01-T05/Final/signed-inputs.json) SHA-256 为 `43e8927c25685d6afa31d028553d03a665cb8e20668f15d38f8da7f77c686bea`。[原问题单](../../../../build/I02-D01-T05/Final/CodeReview.signed.md)为 `d3729283c11d465bbef763ce4b988ad52a71e5116a77160c1d10404d59194f60`，[原任务表](../../../../build/I02-D01-T05/Final/tasks.signed.md)为 `5cd19d81bab637161ae8d869e0822ef6eafae7177c7e420937947d6c86334719`。原件保留原相对路径。[阅读副本](review-signed.md#handoff)由原件[仅重定位链接](../../../../build/I02-D01-T05/Final/paths.py)，可按 CR 回查各轮证据。`build/` 下的原件、脚本与运行回执保留在本机。

<a id="final-verification"></a>
### 最终实跑与复用

- 在本机 Windows x64、VS 2022、MSVC 19.44、RTX 4080 Laptop（621.01）上，从签收源码空树[配置](../../../../build/I02-D01-T05/Final/configure.log)、[构建](../../../../build/I02-D01-T05/Final/build.log)静态 CRT Release，[安装](../../../../build/I02-D01-T05/Final/install.log)后搬到 `Final/搬移 终验`。复现沿用[静态 CRT 命令](review-signed.md#a2-build)，构建树改为 `Final/product`。开发和搬移程序 SHA-256 均为 `78f71a7a818bb0ef291f72e458811743bd3a5f39d71273d13735c45ade4dafed`。[440 个文件对照](../../../../build/I02-D01-T05/Final/package.log)中 439 个与 B2 完全一致，程序仅两个 PE 时间戳字段内的 4 字节不同。再次核对仓库 764 项登记输入与两个可写项目的 96 个文件，内容未变。
- 以[相同的 Release 库](../../../../build/I02-D01-T05/Final/compile.ps1)重链 A2 会话和 B2 反例。[OpenGL](../../../../build/I02-D01-T05/Final/cpu-opengl.log)与[Vulkan](../../../../build/I02-D01-T05/Final/cpu-vulkan.log)各 169 项，含独立实例、指派、撤销重做、[v1 另存](../../../../build/I02-D01-T05/Final/cpu-3770098772900/Assets/Scenes/Proof.scene.json)重开与实际会话。复验[旧 scene、准入与跨页反馈](../../../../build/I02-D01-T05/Final/report.log)、[15 组目标释放](../../../../build/I02-D01-T05/Final/drop.log)、[双端图标顺延与尺寸、scene 隔离](../../../../build/I02-D01-T05/Final/tests.log)。[原生核对脚本](../../../../build/I02-D01-T05/Final/native.py)比对可执行文件、项目、操作、原始 RGB 与退出，见[回执](../../../../build/I02-D01-T05/Final/native.log)及[本机证据清单](../../../../build/I02-D01-T05/Final/evidence.json)。
- 复算 [A1](../../../../build/I02-D01-T05/Final/A1.log) 和 [A2](../../../../build/I02-D01-T05/Final/A2.log) 的既有回执。A1 的三路径、热重载、受控缺包、临界压力和窄布局用于未变化路径。涉及整改的取消、重排、指派、图标和近面距离以 A2、[B2 独立复验](review-signed.md#b2)和本次复测为准。B2 与 A2 间的产品差异限九份文件注释，B2 构建与本次重建又核对了可执行内容。未把 A1 的旧二进制视为签收版本。
- 限本机 Release。未覆盖其它设备、跨屏 DPI、真实设备丢失和系统耗尽。切项目途中失效、并发独立离屏请求及各类驱动错误按提交与撤销分支、映射失效和已有受控失败对照，未穷举故障组合。可见窗口与诊断驱动分列，固定压力只检查交付边界，不推断性能。

<a id="d01-acceptance"></a>
### I02-D01 整体验收

1. 复核 [T01 项目根](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)、[T02 目录与场景](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result)、[T03 图片与环境](../2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result)、[T04 真实几何](../2026-12-30-render-model-geometry-thumbnails/tasks.md#archive-result)的任务、双签与前置，分别完成 24、23、24、21 项。T05 接通对应入口、目标和实际结果。[三次新运行](../../../../build/I02-D01-T05/Final/native.log)均从无关目录启动，1280 × 720、96 DPI，共 67 张客户区截图，退出 0。仅输入搜索词，手输资源路径、手动复制项目素材到程序目录均为 0 次。
2. [开发版](../../../../build/I02-D01-T05/Final/Dev/actions.json)未指定根，直接打开仓库参考场景，查找[纹理](../../../../build/I02-D01-T05/Final/Dev/images.png)和 [EXR](../../../../build/I02-D01-T05/Final/Dev/exr.png)。原版 [Camera](../../../../build/I02-D01-T05/Final/Dev/camState.png) 和 [Gallinera Table](../../../../build/I02-D01-T05/Final/Dev/tableState.png)分别显示几何缩略图、放置目标、实例根、源子节点与支持信息。主视口明确提示 `Upload failed` 与 `Old image`，撤销后有效图像区均逐像素恢复。按[计划边界](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01)，两件原版物品的冷导入完整绘制、保存重开仍交 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。
3. 搬移版分别打开[甲 项目 · Vulkan](../../../../build/I02-D01-T05/Final/VK/actions.json)与[乙 项目 · OpenGL](../../../../build/I02-D01-T05/Final/GL/actions.json)。双击场景，先选 96 lux 灯，从未选中行拖过两处表面，释放在 (410,249)。同路径模型的子节点分别为 [First mesh](../../../../build/I02-D01-T05/Final/VK/root.png) 和 [Second mesh](../../../../build/I02-D01-T05/Final/GL/root.png)，层级、手柄和属性均指向新根，根位置约 (−2.39149, 0.985836, 0.577485) m。实转 [Z 轴](../../../../build/I02-D01-T05/Final/GL/rotated.png)后撤销、[F 取景](../../../../build/I02-D01-T05/Final/VK/focused.png)后撤销，灯属性区与原图一致。结合旧拾取和新意图时序回执，满足[试用 22](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。
4. 指派 PNG、[定位来源](../../../../build/I02-D01-T05/Final/GL/show.png)、改选 [JPEG](../../../../build/I02-D01-T05/Final/VK/jpeg.png) 后，GL、Vulkan 分别仅在模型处改变 236、246 像素。撤销后二者图像区均无差异。甲的 EXR 从[只读旧图](../../../../build/I02-D01-T05/Final/VK/envPending.png)切到[已采用](../../../../build/I02-D01-T05/Final/VK/envApplied.png)。乙两份 EXR 字节相同，按[来源与票据](../../../../build/I02-D01-T05/Final/GL/exrShown.png)核对。换成[模型筛选](../../../../build/I02-D01-T05/Final/VK/filtered.png)时旧详情和动作已收起，网格能辨认[阶梯和门架](../../../../build/I02-D01-T05/Final/GL/twogrid.png)。结合[选择器、菜单、原点与失效路径](#a1-d01)，T02 至 T05 共同满足试用 23。

<a id="final-verify"></a>
### OpenSpec verify · place-project-models-and-assign-assets

[状态与路径](../../../../build/I02-D01-T05/Final/verify-status.json)、[任务与上下文](../../../../build/I02-D01-T05/Final/verify-apply.json)、[逐条增量对照](../../../../build/I02-D01-T05/Final/spec-plan.json)均来自同一项目。以下按各要求内的场景顺序核对。实跑与复用范围见[最终验证](#final-verification)。

| 要求与场景数 | 实现和直接消费 | 对照结果 |
|---|---|---|
| [直接使用与选择器](specs/editor-asset-browser/spec.md#L5) · 3 | [模型确认](../../../../Editor/Panels/AssetUse.cpp#L170)、[选择器](../../../../Editor/Panels/AssetUse.cpp#L290) | [列表、网格、File 与选择器](#a1-d01)共用导入与目标校验。核对未加载来源、显式与无默认 scene、取消、JPEG 和 EXR 菜单。双窗共用预览顺延时保留图标，见[双端对照](../../../../build/I02-D01-T05/Final/tests.log) |
| [定位来源](specs/editor-asset-browser/spec.md#L26) · 1 | [槽与环境来源](../../../../Editor/Panels/AssetUse.cpp#L466)、[目录定位](../../../../Editor/Session/AssetBrowser.cpp#L351) | [项目图像](../../../../build/I02-D01-T05/Final/GL/show.png)与[环境](../../../../build/I02-D01-T05/Final/VK/exrShown.png)回到准确路径。结合原实例与继承来源、缺失和筛选检查，旧登记不会被当作新绑定 |
| [编辑器实例化](specs/editor-domain-edits/spec.md#L5) · 7 | [匹配导入、延迟与提交](../../../../Editor/Session/SceneImport.cpp#L56)、[选择次序](../../../../Editor/Session/EditorSession.cpp#L923) | [会话断言](../../../../build/I02-D01-T05/Final/cpu.cpp)核对手势等待、两次同源、取消和换文档、失效和加载失败。[新根操作](#d01-acceptance)与[延迟拾取](../../../../build/I02-D01-T05/Final/A2.log)对照旧灯命中、旧背景、新选择或清空、只筛选与确认缺失 |
| [纹理与环境指派](specs/editor-domain-edits/spec.md#L46) · 4 | [准入](../../../../Editor/Commands/PhysicalEdits.cpp#L303)、[按原目标提交](../../../../Editor/Commands/PhysicalEdits.cpp#L382)、[World](../../../../Editor/Panels/PhysicalInspector.cpp#L1033) | [跨页反馈与拒绝](../../../../build/I02-D01-T05/Final/report.log)及[两端会话](../../../../build/I02-D01-T05/Final/cpu-vulkan.log)覆盖同图分槽、采样保留、UV 与切线、取代和撤销、环境用途与倍率、更换及移除后的迟到。对照[实际采用](../../../../build/I02-D01-T05/Final/VK/envApplied.png)与 v1 重开 |
| [主图取样与退休](specs/editor-frame-graph/spec.md#L5) · 2 | [专用样点](../../../../Engine/Renderer/Paths/Forward.cpp#L3601)、[原提交结算](../../../../Runtime/Frame.cpp#L3194)、[读回交付](../../../../Runtime/PickReadbacks.cpp#L136) | [A1 压力与失败前缀](../../../../build/I02-D01-T05/Final/A1.log)、[A2 延迟与映射](../../../../build/I02-D01-T05/Final/A2.log)。空闲无复制，准备或额度拒绝保留合格输出。核对独立槽、交换撤销、完成后映射和失败丢弃分支，旧结果不借安全图交付 |
| [单一手势归属](specs/editor-session-input/spec.md#L5) · 3 | [主键预留](../../../../Editor/ImGui/GlfwPlatform.cpp#L392)、[跨槽](../../../../Editor/Panels/AssetUse.cpp#L399)、[释放和失效](../../../../Editor/Panels/AssetUse.cpp#L547) | 未选中行起拖、遮挡与竞争输入、原目标替换、失焦与筛选、文本和取消优先。对照 [15 组释放](../../../../build/I02-D01-T05/Final/drop.log)、[B2 取消与恢复](review-signed.md#b2)及[窄布局](#a1-d01) |
| [主视口落点](specs/editor-viewport-output/spec.md#L5) · 3 | [配对深度和覆盖](../../../../Shaders/Passes/EditorOverlay/PlacementSample.frag#L8)、[反投影与近面](../../../../Editor/Viewport/PlacementProbe.cpp#L20)、[确认时复核](../../../../Editor/Session/EditorSession.cpp#L1787) | [三路径、遮罩孔、透射与混合](../../../../build/I02-D01-T05/Final/A1.log)，移动后按[释放点](../../../../build/I02-D01-T05/Final/VK/drag.png)落根。两种投影、缩放及抖动最大偏差 0.5 渲染像素。地面按近面斜距，[B2 临界反例](../../../../build/I02-D01-T05/Final/preflight.log)区分 999.85 和 1000.20 m。无可靠点只能显式选原点 |
| [导入前查 scene](specs/static-gltf-import/spec.md#L5) · 2 | [有界主文件查询](../../../../Engine/Asset/AssetManager.cpp#L230)、[主文件指纹](../../../../Editor/Session/SceneImport.cpp#L104) | [只读查询](../../../../build/I02-D01-T05/Final/cpu-opengl.log)覆盖同名、无名、无默认、未选场景不支持和超限。与[重排及重新选择](../../../../build/I02-D01-T05/Final/report.log)、[B2 重建](review-signed.md#b2)核对旧编号不能换投或污染登记 |
| [独立实例事务](specs/static-scene/spec.md#L5) · 4 | [场景计划](../../../../Engine/Scene/Scene.cpp#L498)、[提交并取根](../../../../Editor/Session/SceneImport.cpp#L124) | [原点与非零根、重放](../../../../build/I02-D01-T05/Final/cpu.cpp)覆盖同源独立编辑、已固定版本、嵌套多根、镜像及网格复用、无效位置与同源冲突。拒绝不留下部分实体或历史 |

| 维度 | 核对结果 |
|---|---|
| 完整性 | `spec-driven` 四类工件齐备。B2 签收时 22/25，完成 9.1 后 [23/25](../../../../build/I02-D01-T05/Final/before-archive-list.json)。新增 7 条、修改 2 条，无移除、改名 |
| 正确性 | 9/9 条要求、29/29 个场景均有实现和核验依据，含原有 6 个场景。运行、匹配复用及分支核对按上表区分 |
| 一致性 | [六项设计决定](design.md#actions)分别对应独立交互状态、有界列表、单样点、按原提交退休、实例事务与选择次序、原目标指派。沿用现有工作区、资产服务、帧图与历史，v1 无迁移，正式构建不依赖测试目录 |

移前有两项 CRITICAL 流程检查。9.2 需完成增量回读、严格校验及实际归档，9.3 需移后核对工件、链接、活动列表、验收和迭代记录。依维护者明确的[收尾顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)在各自完成后勾选，保留此时的计数。未发现未实现的要求、设计偏离或缺乏依据的场景，无 WARNING、SUGGESTION 或跳过的核对项。

<a id="archive-result"></a>
## 归档结果 · 2026-12-31

- [七份增量](specs/)按[移前对照](../../../../build/I02-D01-T05/Final/compare.log)仅合并一次。主规格中[资源浏览](../../../specs/editor-asset-browser/spec.md)新增 2 条，[领域编辑](../../../specs/editor-domain-edits/spec.md)新增 1 条并修改 1 条，[帧图](../../../specs/editor-frame-graph/spec.md)、[会话输入](../../../specs/editor-session-input/spec.md)、[视口输出](../../../specs/editor-viewport-output/spec.md)、[静态导入](../../../specs/static-gltf-import/spec.md)各新增 1 条，[静态场景](../../../specs/static-scene/spec.md)修改 1 条。[逐条回读](../../../../build/I02-D01-T05/Final/recheck.log)确认 23 个新场景、6 个原场景及其它要求保留，待合并 0。移前严格校验[本项](../../../../build/I02-D01-T05/Final/strict-change.json) 1/1、[主规格](../../../../build/I02-D01-T05/Final/strict-specs.json) 57/57、[全量](../../../../build/I02-D01-T05/Final/strict-before.json) 58/58。
- [活动清单](../../../../build/I02-D01-T05/Final/list-active.json)仅本项，移前 23/25，余下两项依赖归档。使用 `openspec archive place-project-models-and-assign-assets --skip-specs --yes --json`，[归档回执](../../../../build/I02-D01-T05/Final/archive.json)确认未再次写入规格。[移动前](../../../../build/I02-D01-T05/Final/before-move.json)与[移动后](../../../../build/I02-D01-T05/Final/after-move.json)的 12 项摘要完全一致，含元数据、三份工件、七份增量与签收副本。随后[重定位链接](../../../../build/I02-D01-T05/Final/paths-after.log)，把设计中的 12 个行号指向签收源码对应入口。阅读副本 SHA-256 为 `39f95a52badb624f0293c620d759e44731d74e4250c8c5d60e08f9b9805f897d`，与原问题单仅链接目标不同。
- 移后[增量再核](../../../../build/I02-D01-T05/Final/post-sync.log)无待合并，[活动列表](../../../../build/I02-D01-T05/Final/list-after.json)为空，[全量](../../../../build/I02-D01-T05/Final/strict-after.json)与[主规格](../../../../build/I02-D01-T05/Final/specs-after.json)严格校验均 57/57，仅有 INFO 提示。已查[归档及关联链接](../../../../build/I02-D01-T05/Final/links-moved.log)和[签收输入](../../../../build/I02-D01-T05/Final/identity-moved.log)。
- [I02-D01-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05) 完成后，[D01 联合验收](#d01-acceptance)通过。试用 22、23 的结果供 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 最终串联。试用 08 的场景入口由 T02 提供，普通启动去掉测试图由 [I03-D01-T04](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d01-t04)承接。世界页的日光、EXR、关闭和高级分配由 [I03-D01-T03](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d01-t03)承接。[I02-D02](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02) 建议 M，首项 [I02-D02-T01](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t01) 前置满足，未启动。保存点、刷新采用、阴影重开、导出依次由 T02 至 T05 承接。I02 尚未完成，保留[活动计划与原索引](../../../../Docs/Iteration.md#i02)。Git 和后续调度交维护者。

**最终结论**　[迭代登记后复查](../../../../build/I02-D01-T05/Final/prepare.log)覆盖 28 份文档的 927 个本地链接、396 个锚点，核实五个 T 的前置、归档和双项签收，1065 份本机终验文件与清单相符。9.2、9.3 按依赖顺序完成，任务 25/25。OpenSpec verify 的两项流程提示均已解除，未遗留产品问题。按[收尾检查](../../../../build/I02-D01-T05/Final/closed.py)再次核对输入、工件、任务、链接和严格校验，全部成功才将活动问题单按模板复位，原件与阅读副本保留。
