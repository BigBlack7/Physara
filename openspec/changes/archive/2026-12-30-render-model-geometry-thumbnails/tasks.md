# Tasks

[I02-D01-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04) · [提案](proposal.md) · [增量](specs/editor-asset-browser/spec.md) · [设计](design.md) · [T03 已归档](../2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result)

2026-12-30 提案基准 `v2.0@5c4eb80107d01b039aa49853879e0b81ab978c7c`。创建前工作区干净，无活动 change。本项只承接模型卡片。维护者已单独授权 A 实施至首审交接。按[验证约定](../../../../.agents/skills/physara-verification/SKILL.md)将开发检查、脚本、夹具和证据放在 `build/I02-D01-T04/`，不加入正式构建。复用 [T03 的方法](../2026-12-30-preview-project-textures-and-exr/tasks.md#final-verification)及[历史反例](../2026-12-30-preview-project-textures-and-exr/review-signed.md#cr-004)。先核对源码、配置、输入和驱动身份。旧基色参考和 2D 图像结果不能证明几何成图。

## 1. A · 固定可预览的模型来源

- [x] 1.1 按[来源准入](design.md#eligibility)接入本行的默认或显式 scene 选项与当前就绪版本。用多 scene 无默认、唯一 scene、合法默认、显式 0、越界和失败登记对照。观察浏览时无模型正文读取、无新增登记或实例，别的 scene 已就绪也不能移用。核对列表与网格切选后各行的实际来源。
- [x] 1.2 将内容代、源 scene、几何用途和尺寸档贯穿需求、作业、结果与缓存。用同名异内容项目、只改外部几何或材质贴图、刷新失败后成功、旧版固定实例与新候选并存验证。旧完成和错误不串图，卡片刷新不采用候选，原实例绘制及取消、确认、撤销仍有独立依据。
- [x] 1.3 维持[卸载与恢复条件](specs/editor-asset-browser/spec.md#L78)。对照失败卸载、成功卸载、同源别名、不同 scene、同根换文档、其它消费者重登记、明确重载被拒或受理、记录满和切根。核对旧版读者可用，预览仅按匹配的新资格恢复，纹理和 EXR 的原抑制规则无回退。按实际归属核对[资产架构说明](../../../../Docs/Architecture/Scene.md#asset-types)。

## 2. A · 从有效三角形生成可辨卡片

- [x] 2.1 在 Editor 私有范围实现[源层级和取景](design.md#framing)，核对正式目标的包含与链接边界。用项目内自制 glTF 与 GLB 对照独立计算的角点和屏幕范围，覆盖多根、父级矩阵与 TRS、重复引用、镜像、非均匀缩放、大平移、无效空槽、离群未引用顶点及未选 scene。主体完整、等比、居中且有边距，灯和相机不扩大取景。
- [x] 2.2 实现深度、面向和覆盖。用前后相交且交换提交次序的异色面、负缩放、单双面、薄片、开孔及无贴图形体验证。检查无遮挡标记与遮挡结果、顶行方向、空场景和无有效样本退路。同图异形至少两件模型的轮廓能独立辨认，禁止以贴图或包围盒代替证据。
- [x] 2.3 实现[固定预览光与材质简化](design.md#material)。保持同一几何、构图和光照，分别改变基色因子、顶点色、带方向标记的纹理、UV 集及变换、重复边界、金属度和粗糙度。核对颜色域与对应表面，比较 OPAQUE、MASK 阈值两侧、BLEND 零覆盖、unlit 和扩展材质的可见结果及简化说明。更新[运行指南](../../../../Runtime/Runtime.md#asset-preview)中的模型卡片含义。
- [x] 2.4 落实[几何与工作区限额](design.md#budget)。用实例展开、空槽、深层级、遮挡重叠、精确上限及相邻超限分别触发拒绝，记录节点、面、候选样本、临时存储及失败原因。注入分配拒绝并在长遍历中取消，确认无半图、无泄漏、正常小模型随后可完成。将实测值和取舍留在本 change。

## 3. A · 接入可见调度与真实界面

- [x] 3.1 替换旧模型材质取图分支，按物理尺寸使用卡片档位。混排模型、纹理、EXR 和场景，检查首屏图标和名称、列表与网格、缩放、仅露文字、过滤、末项选择及 2D 大图开合。复跑 31、32、超额换位和隐藏对照，比较提示与最终需求。等待、失败、受限可区分，操作始终命中原来源。
- [x] 3.2 在[现有队列和缓存](../../../../Editor/ImGui/AssetThumbnails.cpp#L505)内核算模型作业与取消未退的读者。连续滚动、换档、刷新、卸载、隐藏和恢复，检查同代复用、确定性失败不逐帧重算、临时压力恢复、旧结果不能发布。复查[资源统计](../../../../Editor/Diagnostics/Panels.cpp#L490)与各所有者实际上限和峰值，不占用新的正式导入名额。
- [x] 3.3 按[交付路径](design.md#delivery)提供 mesh 图标和文字退路，替换旧的基色标签，核对真实 scene、版本及简化说明。用最后一槽、刚好足够及仅差一个请求的上传或驻留额度、字体竞争、图集不可用和已借图换位对照。检查受限时无空白卡片或假成功，恢复后图标不遮挡内容。核对 [UI 架构](../../../../Docs/Architecture/Output.md#imgui-renderer)和[模型操作说明](../../../../Runtime/Runtime.md#import)与实际界面一致。
- [x] 3.4 在 OpenGL 和 Vulkan 追踪新旧预览的实际上传、采样、取消、失败前缀、接受与退休。复用 T03 压力驱动的方法并加入模型图，检查被裁剪、被替换、切根和退出时没有旧引用错采、提前确认或滞留工作。新模型图须有实际可见画面对照。

## 4. A · 集成验证与首审交接

- [x] 4.1 按[构建入口](../../../../Docs/Build.md#developer-build)构建受影响的正式目标。在仓库开发版核对[素材范围](../../../../Assets/README.md#distribution)内的 Camera 与 Gallinera Table，记录实际加载和预览结果。使用随包参考模型及独立小夹具，从无关目录启动开发版和搬移后的 Release。两端实点选择、指定源 scene、Load、滚动缩放、Refresh source 与 Unload，核对[安装检查](../../../../Docs/Build.md#scene-files)与实际标签、轮廓、材质和恢复状态。保留程序、素材、设备、配置、动作和截图身份，不将额外项目素材加入安装。
- [x] 4.2 固定主场景、布局、相机、曝光及主图负载，对照浏览前后与预览受限时的主图接受结果、预算判定、实体选择、编辑历史及脏状态。核对主动请求的 FrameOutput、ViewOutput、SceneHDR 的实际范围与像素。重放 T03 的纹理用途、EXR 曝光及 T02 的过滤防误操作。核对[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中模型辨认部分，明确大模型未交付原因，不以本项签收原版大模型完整出图。
- [x] 4.3 对照计划、增量和直接消费者，核对 Git 暂存、未暂存及未跟踪输入、链接、change 单项与全量严格校验。按[审查规范](../../../../.agents/skills/physara-review/SKILL.md)在[问题单](review-signed.md#handoff)登记基准、候选版本、检查入口、实测、复用条件、限制和 [B 档位建议及理由](../../../../Docs/Iteration/AgentModels.md#review-tier)。更新迭代入口与任务状态，停在待 B 首审。

## 5. B · 独立首审与注释

- [x] 5.1 独立核对候选及实际输入，对照规格、设计和消费结果选择反例，重点覆盖错误 scene、材质伪影、有限工作量、可见退路和主图隔离。记录实际配置、路径、两端回执、限制及原编号问题或无发现依据。
- [x] 5.2 按[注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)通读本轮涉及的完整第一方文件，补齐职责、输入域、变换、颜色、借用与失败说明，核对注释影响并登记覆盖与缺口。

## 6. A · 整改与自检

- [x] 6.1 保留 B 的注释与证据，逐项判断原编号、修正并复验相邻消费者。无需修改时写依据，误报交 B 核实。更新候选、回归、限制和复核档位建议，交维护者调度 B。

## 7. B · 复核与签收

- [x] 7.1 对照最新实际候选复核原问题、回归与注释，未通过沿原编号退回。全部问题关闭或有据撤回后分别签收正确性与可读性，注明实际配置、版本、覆盖与限制。

## 8. A · 最终验证、同步与归档

- [x] 8.1 核对最终双签与实际候选。缺签或产品、构建输入变化时保留现场，列出需复核的范围。相符后留存原件与仅重定位链接的阅读副本，将实际调度、版本、CR 结论、最终验证和限制记入本文件。
- [x] 8.2 完成 OpenSpec verify，核对各项行为、场景与设计。按实际验证范围同步资产浏览主规格，保留原场景，逐项回读、严格校验后归档，已同步内容不重复合并。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后核对工件、链接、活动列表及严格校验，追加结果并更新[计划](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04)和[当前入口](../../../../Docs/Iteration.md#current-stage)。全部通过才按模板复位问题单。T05 由维护者调度，D01 与 I02 仍在进行，不提交 Git。

<a id="a1-checks"></a>
## 2026-12-30 · Agent-A 开发自检 A1/r3

[问题单与候选范围](review-signed.md#a1) · [检查清单](../../../../build/I02-D01-T04/candidate.json) · [命令与参数](../../../../build/I02-D01-T04/commands.json) · [复查结果](../../../../build/I02-D01-T04/verify.log)。以下短路径均在 `build/I02-D01-T04/`。沿用 T02、T03 方法和夹具，在本轮重编、重跑。自制模型只在隔离项目，正式构建无测试入口。保留原设计的可见行为、预算及验收范围。

### 来源、成图和作业

| 核对 | A 实测与定位 |
|---|---|
| 1.1–1.2 · 来源 | `integration.cpp` 配合 `models.py`，两端见 `integration.log`、`integration-vk.log`。未登记的浏览、选中与加载中的请求均无预览需求。模型无独立读取分支。默认 1 为阶梯、显式 0 为拱门，唯一 scene 可用，无默认的多 scene 和编号 9 分别报选择与越界。切选后原行回到默认。移走外部几何、写入不匹配的 POSITION 范围均失败，旧实例仍固定 1。仅修订合法几何得到 2，仅换色图得到 3，卡片分别改变，采用仍在 Preparing，取消不改原实例和文档。另见 `r3-history.log` 的确认、撤销、重做、失效依赖和 `r3-slots.log` 的旧控件隔离 |
| 1.3 · 主动卸载 | `quota.log` 35 项，`r3-unload.log` 89 项。单槽拒绝、卸载成功与失败、别名、默认与显式 0、同根新文档、其它消费者占槽、Load / Refresh source / 手动导入请求和项目复位均对照。模型记录 4096 条及再加一条，纹理与 EXR 共用原额度，另测其路径单元边界。明确请求恢复只认完整身份 |
| 2.1–2.3 · 画面 | `projection.py` 从自制盒体角点独立投影。矩阵父级、旋转、非均匀缩放和镜像实例整体在 256 档预期边界 (20.48, 77.93)–(235.52, 178.07)，实际像素外沿 (20, 78)–(236, 178)。64 / 128 档、无贴图 GLB 和同形 glTF 均通过，未用顶点、远相机与其它 scene 无取景贡献。见 `projection.log`、`model-*.rgba` 和 `ui-r3-gl/zoom.png`。固定视角下可区分阶梯、拱门与开孔 |
| 2.2–2.4 · 反例 | `r3-raster.log` 8112 项断言，含逐像素检查。交叉异色面调序、单面与双面、共享边、极大父平移、降维与退化、首行、顶点色、UV1 与变换、镜像与重复边界、线性过滤均通过。曾复现常量 alpha 恰等于 cutoff 时权重舍入误删，r3 改用差量插值，0.5 保留、0.499 丢弃。半覆盖红绿交界为 188 / 188。固定表面漫反射、金属、粗糙金属的红通道分别为 190、148、167。unlit、透明无样本和扩展层简化见 `cards.png`、`coat.png` |
| 2.4、3.2 · 有界工作 | 深层 4096 节点、16384 次含空槽访问、实例累计 262144 面及 16777216 次候选测试各自刚好通过，分别再加一个节点、槽、三角形或 1×1 矩形均拒绝，无半图。256 档深层节点和样本数组共 6946816 B，低于 8 MiB，结果另计 262144 B。长工作取消和 6 MiB 数组分配拒绝后能恢复。阻住模型作业再取消，8 MiB 逻辑预留持续至退出，另一模型等待，图像与 EXR 同时入队，共 3 项及 786432 B 结果预留。失败延迟重试，确定超限 120 帧不重算，减到 64 档恢复 |

### 真实 UI、设备和文档隔离

- **4.1 正式程序。** 独立 `q/`，VS 2022 x64、MSVC 19.44.35228、Release /MT。构建 `Physara` 连同 Editor 成功，安装后搬移到 `搬移 安装/r3`，与开发程序 SHA-256 均为 `a2c411233a5be7f215b435032095911c79503f7570400672d1e5b4980bb3c493`。随包 Readme 与 Runtime 文档相同。RTX 4080 Laptop，OpenGL 4.6 NVIDIA 621.01 与 Vulkan 驱动值 2604679168。参考场景正式短测各预热 3、采 2，末两票分别为 223 / 224、251 / 252。程序、项目、Shader 内容和关闭核对见 `short-*.json`、`r3-bench.log`。
- **3.1、4.1 实点。** 从无关目录、隔离设置和同一 1280×720 布局启动，Win32 实际输入及客户区 RGB 在 `ui-r3-*/actions.json` 与同名 PNG。开发版用仓库项目，`devgl/devvk` 的 Camera 和 Gallinera Table 分别能看到相机、镜头与背带，以及桌面、支柱与柜体。长路径令按钮下移，核对位置后重跑了桌子与随包参考模型的 Load、Refresh source、Unload 和再加载。安装版 `refgl/refvk` 不传项目参数，`gl/vk` 另指向含中文空格的独立项目。源指纹、简化说明与操作区均可见。列表切档的一次中间捕获中，OpenGL 的 Card10 仍为图标，Vulkan 已交付，随后两端均为阶梯。其余配对画面 RGB 一致。该差异体现分批交付。
- **3.1–3.3 容量和退路。** `r3-rows.log` 99 项覆盖筛选后拒绝旧卸载、只露文字、滚动与缩放。`r3-grid.log`、`r3-boundary*.log` 对照 31、32、35 项、晚到选择、大图二次换位、已借图和隐藏 80 帧。两端 `r3-thumb-*/receipt.log` 记录滚动峰值 32 项、4 作业、4980736 B 结果预留和 6160384 B 缓存像素。必要上传与可选纹理竞争核对三类边界。另用 `r3-{slots,bytes,pinned,short,full,alloc}-*/receipt.log` 将 31 纹理和 1 模型放进真实 UI，注入最后槽、刚好够与少 4 B 的逻辑驻留、保留旧图和分配失败。满额三轮后释放可恢复。仅诊断副本 `gate.cpp` 控制剩余 8192 B 与图集可用性。两端 `ui-r3-gate*/` 的 `denied/reason/text/restored` 依次可见图标、驻留原因、无图集时的名称与 Model 文字、恢复的完整卡片。
- **3.4 原生交付。** 诊断副本走实际 UI 准备、图录制与提交，明细见 `r3-prefix-*/receipt.log`。无可见采样时票 4 后仍待创建。录制后拒绝时 GL 票 5 未确认，重发票 6 才接受。Vulkan 丢弃无票录制，重发票 5 接受。两端 `r3-thumb-*/receipt.log` 同路径换根前驻留 262144 B，另有 65536 B 换档待办。切根后旧拾取失效，模型像素摘要与纹理身份均变化，退出前拾取、错误与截图在途均为零。
- **4.2 对照。** `shot.py` 固定 ForwardReference、主相机和布局，在工作区前景交付一张真实卡片，分别主动请求无图、正常、采样超限三个条件的三源截图。两端 `r3-shot-*/` 各 9 份，逐次主图 12 draws，未观察到图预算拒绝、压力或上传错误，文档 2、无修改、无选中及无可撤销或重做历史保持。各后端内 ViewOutput 和 SceneHDR 文件逐字节不变。FrameOutput 仅正常卡片组变化。独立窗口 `imagesgl/imagesvk` 复查 sRGB、数据、EXR 0 到 +3.5 EV 再复位。试用 23 本项只核对模型辨认与相关防误操作。

<a id="a1-limits"></a>
### 限制与交接

受控拒绝、失败前缀、切根时序与三源截图使用隔离诊断程序。拒绝来自检查驱动的受控注入。相同设置的主图对照采用固定前景位置，正常列表、网格和退路另有窗口实点。Camera 与桌子均交付了缩略图。卡片只读 CPU 源，无主视口实例或绘制承诺。原版大模型的主场景上传、持久化与完整绘制仍由 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01) 验收。未测 Debug、其它 GPU、跨屏 DPI、设备丢失或系统级耗尽。无性能或正式受光等价结论。

**4.3** 核对[交接清单](review-signed.md#a1)、Git 差异、工件和本地跳转。单项严格校验无问题，全量严格校验 58/58 通过，暂存和未暂存差异检查通过。待 B 独立首审 5.1、5.2，未执行签收、主规格同步、归档或提交。

<a id="a2-checks"></a>
## 2026-12-30 · Agent-A 整改与回归 A2/r4

[B1 原交接](review-signed.md#b1) · [A2 输入、差异与复核建议](review-signed.md#a2) · [动作记录](../../../../build/I02-D01-T04/A2/commands.json) · [回归核对](../../../../build/I02-D01-T04/A2/verify.log)。本轮只处理 6.1。沿用 `v2.0@5c4eb80107d01b039aa49853879e0b81ab978c7c`，先核对 A1/r3 原件和 B1 的 14 份注释变更，再在 `build/I02-D01-T04/A2/` 独立配置、构建并搬移 Release。下列路径相对此目录。五项均确认成立并由 A 整改，待 B 逐项复核。

| 原编号 | 修正与结果 |
|---|---|
| [CR-001](review-signed.md#cr-001) | 录制前按同图存活写入决定是否顺延新预览，保留已接受纹理和其它工作。重编 `pressure.py` 的 Main、EditorSession 和 Frame 副本，未改后端上限。GL 的 4096×4080 两组首帧均为内容代 2、13 draws、无拒绝。加卡片的首次预检超额，重建后保留全部 82658 B 缓冲，下一帧再传 262144 B。Vulkan 同输入直接通过。GL 4074 行刚可含卡片，4075 行多 738 B 后顺延，4091 行去掉卡片仍超限，两组都明确拒绝。见 `{gl4074,gl4075,gl4080,gl4091,vk4080}-{control,card}/receipt.log`。另以 `waiting.cpp` 仅向隔离副本注入 Pending，两端原图仍在，新项显示 mesh 和共享上传原因，恢复后交付 |
| [CR-002](review-signed.md#cr-002) | `counter.cpp` 复用 B1 的 probe，三档 Mask 和 Layer 在 204/255 恰等于 cutoff 时均保留前层，CPU 图与 205 相同，203 透底。最近点、双线性、因子和顶点组合、比相等值高一个 float 间距的阈值另见 `edges.log`。两端同一窗口中的三列前层红像素均为 0 / 7717 / 7651，另核对前后层内部颜色 |
| [CR-003](review-signed.md#cr-003) | `bounds.log` 中 base、flat、rotate 同档逐字节相同，solo 不可绘。远处 plane 仍参与整体范围，不能保证缩小后命中。另测单独平面、薄片、退化父级与子级旋转、反向根顺序、镜像和大平移。加上面积矩阵后 4096 节点与 256 档样本数组共 7241728 B，仍在 8 MiB 内 |
| [CR-004](review-signed.md#cr-004) | 按已受理来源消去点组件，保留默认和显式编号的独立性。`counter.log` 的四种拼写均恢复到一条需求。实际 File > Import Model 在 GL 输入含 U/../ 的路径，Vulkan 输入含 ./ 的路径。两端导入前、卸载后、重新导入的红像素为 16126 / 0 / 16126。见 `fileGL/`、`fileVK/` 的输入记录与画面。另测单槽拒绝、满额、换代、换根和旧实例 |
| [CR-005](review-signed.md#cr-005) | 保留中性背景，在接近底色的已覆盖样本内侧描边。Grey 的非背景像素按档位为 222、594、1218。五种邻近灰值见 `ui-neutral-*/`，用 `edges.cpp` 对照不透明内色、覆盖外区域、遮罩空洞和全透明退路 |

**相邻消费者。** 本轮重新编译并运行光栅、角点、候选历史、过滤、卸载、批次换位和取消检查。两端 `r4-*/receipt.log` 复查 UI 额度、失败前缀、切根、提前确认和截图。GL 拒绝票 5 未确认，票 6 重发成功。Vulkan 无票丢弃后票 5 接受。三源各端各 9 份对照，ViewOutput 与 SceneHDR 在各自后端内保持一致，仅正常卡片组 FrameOutput 改变。正式参考短测 GL 票 223 / 224，Vulkan 245 / 246。原 Camera、桌子与 EXR 交互材料只保留作 A1 历史记录，本轮未重跑这些窗口步骤。

**证据边界。** 自制 glTF 用正式导入和用户设置隔离的搬移程序。初次 GL 脚本在层级面板输入，未作为验收，改用 `gl2/` 与 `vk/`。同组对照排除客户区底部两个 8×7 角，原图完整保留。Pending 是受控输入，未声称观察到原生等待。主场景和 UI 交付合同、设定额度与验收范围未改。单项与全量严格校验、Git 差异和本地跳转在交接前复查。下一责任人为 B，复核和双项签收仍待完成。

<a id="a3-checks"></a>
## 2026-12-30 · Agent-A 再次整改与回归 A3/r6

[交接与版本](review-signed.md#a3) · [CR-001 复验](review-signed.md#a3-grid) · [清单](../../../../build/I02-D01-T04/A3-r6/candidate.json) · [逐组结果](../../../../build/I02-D01-T04/A3-r6/verify.log)。本轮只处理 6.1。B2 已关闭 CR-002 至 CR-005，7.1 仍待 B。基准、前置、范围与验收要求不变。沿用 Windows x64、VS 2022、Release /MT，重新构建、安装并搬移。下列证据相对 `build/I02-D01-T04/A3-r6/`。

- **CR-001。** 确认 B2 反例。模型图与类型标识共用一个矩形。取实际目录行、同名同位置的 16 张卡片和 B2 的 Plate，重建 pressure 与 edge，保留实际额度、整图预检、撤回和提交。GL 首次顺延与已驻留两组都实减 1472 B，和各自对照同帧带叠加发布内容代 2、13 次绘制。第 2 帧真实等待，第 3 帧接受，第 4 帧全部驻留。已驻留组 7 帧身份稳定。无图集与仅露边缘分别余 670 B 和 574 B。Vulkan 同负载直接通过。单卡 GL 4074 直接通过，4075 和 4080 顺延，4091 移除可选项后仍真实拒绝。共 20 组、40 个进程，各跟踪 7 帧，见 `pairs.py`。
- **交付。** 同帧 FrameOutput 重建前未录制，重建后只录制一次。顺延图标、缺图 M 与各自对照逐字节相同，GL 驻留组与 Vulkan 首次成功的整张 PNG 相同。两端三源各 9 次，只有含工作区的成功卡片改变 FrameOutput，ViewOutput 和 SceneHDR 各自在三组内一致。GL 票 5 被拒，票 6 重发确认。Vulkan 无票丢弃后票 5 确认。另测换根、取消、已借图换位、隐藏、字体与预览竞争、最后槽、临界字节及失败重试。`shape*.log` 记录首次图集只有备用读者、非零顶点基址和异常索引对照，矩形处理函数从本次源码取出，仅在诊断程序中构造异常输入。
- **可见结果和限制。** 搬移程序两端各 9 张，核对灰色轮廓、遮罩、默认和显式源 scene。两种诊断窗口各端各 5 张，分别注入 Pending、限制逻辑驻留并移除图标来源。图标或 M、名称、原因、已接受的相邻图与恢复均可辨。19 对窗口图排除底角各 8×7 像素后 RGB 一致。参考短测 GL 226 / 227，Vulkan 271 / 272，核对程序、资源、Shader 和关闭回执。多卡临界条件由隐藏窗口固定，未在正式窗口手动撞限。未重跑此前所有模型、手输别名及 EXR 实点，未覆盖 Debug、其它设备、跨屏 DPI、原生设备丢失或系统耗尽。无性能或大模型主图结论。

<a id="a4-checks"></a>
## 2026-12-30 · Agent-A 整改回归 A4/r8

[交接与输入](review-signed.md#a4) · [CR-001 处置](review-signed.md#a4-rows) · [复验结果](../../../../build/I02-D01-T04/A4-r8/verify.log)。本轮限于 6.1，基准与验收范围不变。确认 B3 列表反例。CR-002 至 CR-005 沿用 B 的关闭结论，7.1 和两项签收仍待 B。以下路径相对 `build/I02-D01-T04/A4-r8/`。

- **同条件准入。** 模型行用文件名、类型和所在目录识别来源。用途和简化说明保留在悬停与选中详情。12 行 600×43.2 列表不再因 CPU 有图多出 480 个顶点和 720 个索引。4125×4060 的 GL 对照、顺延和已驻留首帧均为 67,099,362 B，保留叠加、内容代 2、13 次绘制和后续新票据。宽余量下原来相差 10,695 像素的首帧 PNG 完全一致。GL 已驻留与 Vulkan 首次交付的列表和网格各自整图一致。
- **悬停与退路。** 仅改副标题的 r7 仍有 552 B 的悬停文字差额。第一轮隐藏窗口在对照预热时禁用了预览入口，导致提示窗口尺寸不同，未据此下结论。改用 `steady.py` 保持同一来源和悬停，只在触发前延迟对照的调度。r7 首帧驻留组拒绝，r8 的准备、上传、受限和成功状态各 16 个可见字形。余 10 B 的同条件对照全部首帧发布。后续改动英文状态文案时需复测实际字形与准入。另查不可见样本的完整诊断、窄栏截短与图集缺失。仅露行顶时缓冲降到 84,338 B，保留原 4127×4060 组并用 4119×4068 补测余 158 B 的两种驻留状态。未改变共享上限、主图质量或提交规则。
- **相邻消费者。** Windows x64、MSVC 19.44.35228、Release /MT，重新构建并搬移安装。两端正式参考短测 GL 票 220 / 221、Vulkan 260 / 261。26 组容量对照共 52 次运行，各 7 帧。GL 4074 直接准入，4075 与 4080 顺延，4091 两组均保留真实拒绝。GL 票 5 未接受后票 6 确认，Vulkan 无票丢弃后票 5 确认。各端三源各 9 次截图，只有含工作区的正常预览改变 FrameOutput。列表 99 项、网格、最后名额、隐藏和恢复通过。实际窗口核对 glTF、GLB、默认与显式 scene、滚动、PNG 和 EXR，加载前后的同一未选中行文字像素一致。
- **限制。** 共享容量由固定布局的独立原生入口重放，额外窗口注入等待和驻留限制。无手动撞限、跨屏 DPI 或其它硬件结论。r7 首次试点误落目录树，改按可见行坐标重跑。首个独立字形检查窗口未显式给尺寸，参考文本被裁剪，保留 `initial-*`，改为 1000×620 后按原断言重跑两端。34 对客户区图除底角各 8×7 像素外，仅 EXR 输入光标的 14 个像素有差异。未重做旧轮的全部大型素材、手输别名和换根操作。等待 B 复核，不进入收尾。

<a id="final-verification"></a>
## 最终验证 · 2026-12-30

### 签收与版本

- 维护者依次调度 A1 开发、B1 首审、A2 整改、B2 复核、A3 再整改、B3 复核、A4 整改、B4 复核与 A 收尾。开发建议 M，复核建议 X。实际模型和推理档位未登记。[B4 正确性与注释可读性双签](review-signed.md#b4-signoff)覆盖 A4/r8 加 B4 四份纯注释。五项全部关闭，无撤回。[CR-001](review-signed.md#b4-rows)涉及存活上传、单矩形与文字几何，[CR-002](review-signed.md#cr-002)为遮罩等值，[CR-003](review-signed.md#cr-003)为降维取景，[CR-004](review-signed.md#cr-004)为手输别名恢复，[CR-005](review-signed.md#cr-005)为低对比轮廓。
- `v2.0@5c4eb80107d01b039aa49853879e0b81ab978c7c`，签收时暂存 0、未暂存 26、未跟踪 7。先执行 B4 核对，33 份工作树输入、224 份 B4 证据匹配。22 份产品与构建输入键 `1846382a76d86bc7719fbe9c178f64b2495688ab3d9ce9d6d2fc8c0549f930bc`。[签收清单](../../../../build/I02-D01-T04/Final/signed-inputs.json)和[任务原件](../../../../build/I02-D01-T04/Final/tasks.signed.md)逐字节保留。[问题单原件](../../../../build/I02-D01-T04/Final/CodeReview.signed.md) SHA-256 为 `116b585e01ef372597bf52393be323896c57f6207cbb15eedf16205faf9bd1d1`。[阅读副本](review-signed.md)只重定位 375 个链接，可用[路径核对](../../../../build/I02-D01-T04/Final/paths.py)从原件复算。
- [身份核对](../../../../build/I02-D01-T04/Final/check.py)覆盖实际分支、工作树、补注差异、26 库、10 个对象、439 份安装文件、357 份夹具与 1979 份 A4 证据。B4 只改整行注释，非注释字节一致。A4 旧脚本对目录代码作含注释的逐字比较，直接对 B4 工作树运行时该项不匹配。[按 r8 冻结源码重算](../../../../build/I02-D01-T04/Final/r8-original.py)通过，另对当前源码独立核对 B4。保留原脚本和[首次输出](../../../../build/I02-D01-T04/Final/r8-check.log)。沿用签收的 Release /MT 程序，未改产品或重建，开发版、搬移安装和最终重放副本 SHA-256 均为 `fc3fe1e6a4d4c3b2e21e60574d7f4db9f82cda0f1eb82a9c21b08a489c073a1b`。

### 最终实跑与复用

[重放入口](../../../../build/I02-D01-T04/Final/replay.py)用本机 Windows x64、RTX 4080 Laptop，将夹具、程序资源和设置隔离在本工作包。用 [results.py](../../../../build/I02-D01-T04/Final/results.py)复查 [1112 份输入](../../../../build/I02-D01-T04/Final/run-inputs.json)和[最终证据](../../../../build/I02-D01-T04/Final/final-evidence.json)。[正式 OpenGL](../../../../build/I02-D01-T04/Final/reference-opengl/report.json) 4.6 NVIDIA 621.01，票 208、209。[正式 Vulkan](../../../../build/I02-D01-T04/Final/reference-vulkan/report.json) 驱动值 2604679168，票 234、235。各端预热 3 帧、取 2 帧，核对安装根、场景、5 份 Shader、12 个可见 Primitive、3 盏灯、叠加和退出，只验证功能。

五组临界条件均用签收诊断程序，固定布局、来源与准备时机，保持实际额度和正式提交流程。每组两侧各 7 帧，均带叠加发布内容代 2、13 次绘制且票据递增。[GL 首传](../../../../build/I02-D01-T04/Final/rowsGL-card/receipt.log)顺延后与首次请求同为 67,099,362 B，第 2 帧实际等待，第 4 帧全驻留。[GL 复用](../../../../build/I02-D01-T04/Final/rowsGLhot-card/receipt.log)身份稳定。[保持悬停](../../../../build/I02-D01-T04/Final/rowsHoverEdgehot-card/receipt.log)余 10 B 仍直接通过。[失败行](../../../../build/I02-D01-T04/Final/rowsHoverFailshot-card/Physara/Screenshots/FrameOutput-17986430856834143-9248-1.png)可读出无样本原因，其余 11 项恢复。[Vulkan 列表](../../../../build/I02-D01-T04/Final/rowsVKshot-card/Physara/Screenshots/FrameOutput-17986431149197581-31664-1.png)首帧直接交付 12 张。显式截图各只录制一次，成图与 B4 一致。

[重算 r8 记录](../../../../build/I02-D01-T04/Final/r8-original.log)覆盖 26 组容量对照、34 对窗口图，沿用原 96 DPI、底角排除与 EXR 输入光标说明。本轮没有重新手动撞限。[历史输入核对](../../../../build/I02-D01-T04/Final/history.py)按清单复查 A1 的 78 份窗口材料和 A2 的 43 份记录。原版 Camera、Gallinera Table 和 EXR 曝光等实点为对应版本历史样本。A2 的模型光栅、登记、过滤与会话实现核对非注释行，相邻 UI 结果按 A4 与 B4 复验。未覆盖其它设备、跨屏 DPI、Debug、设备丢失或系统耗尽。字形结论限当前字体与文案。没有性能、正式受光等价或原版大模型主图验收结论。

<a id="verify-report"></a>
### OpenSpec verify · render-model-geometry-thumbnails

| 增量要求与场景数 | 直接实现与检查 |
|---|---|
| [按需版本化缩略图](specs/editor-asset-browser/spec.md#L5) · 6 | [选择与请求](../../../../Editor/ImGui/AssetThumbnails.cpp#L419)至 515 行、[可见借用与收拢](../../../../Editor/ImGui/AssetThumbnails.cpp#L516)至 704 行、[加载与显式卸载](../../../../Editor/Session/AssetBrowser.cpp#L399)。核对复用与失效、首次浏览、滚动换位、显式卸载、修复换根、模型等待匹配加载。[目录 99 项](../../../../build/I02-D01-T04/Final/rows/receipt.log)、[双换与隐藏](../../../../build/I02-D01-T04/Final/boundary-vulkan/receipt.log)、[别名与容量](../../../../build/I02-D01-T04/A2/unload.log)、[切根与退休](../../../../build/I02-D01-T04/A2/r4-thumb-opengl/receipt.log)及[实点](../../../../build/I02-D01-T04/A4-r8/ui-actual-opengl/actions.json) |
| [源几何与材质](specs/editor-asset-browser/spec.md#L44) · 3 | [层级与限额](../../../../Editor/ImGui/ModelPreview.cpp#L78)、[材质与覆盖](../../../../Editor/ImGui/ModelPreview.cpp#L196)至 289 行、[有效面和深度](../../../../Editor/ImGui/ModelPreview.cpp#L310)至 496 行、[整体取景](../../../../Editor/ImGui/ModelPreview.cpp#L554)。核对选定 scene、实例变换和遮挡，同图异形、无贴图辨形与同形异材。[投影](../../../../build/I02-D01-T04/A2/projection.log)、[8112 项光栅断言](../../../../build/I02-D01-T04/A2/raster.log)、[双模型](../../../../build/I02-D01-T04/A4-r8/ui-actual-vulkan/gridinfo.png)、[降维](../../../../build/I02-D01-T04/Final/cpu-bounds/receipt.log)与[三档遮罩和灰阶](../../../../build/I02-D01-T04/Final/probe/receipt.log)。两份 CPU 日志和 8 张原始 RGBA 与 B4 完全一致 |
| [当前来源与浏览隔离](specs/editor-asset-browser/spec.md#L65) · 4 | [源版本](../../../../Editor/ImGui/AssetThumbnails.cpp#L92)、[候选与固定实例](../../../../Editor/Panels/AssetPanel.cpp#L381)、[图集与请求](../../../../Editor/ImGui/UiTextures.cpp#L177)、[单矩形](../../../../Editor/ImGui/UiRenderer.cpp#L388)、[整图顺延](../../../../Runtime/Frame.cpp#L1971)。[依赖刷新](../../../../build/I02-D01-T04/A2/integration-vk.log)旧实例固定第 1 代，几何和纹理产生第 2、3 代。[采用历史](../../../../build/I02-D01-T04/A2/history.log)、[卸载边界](../../../../build/I02-D01-T04/A2/quota.log)及[压力和重试](../../../../build/I02-D01-T04/Final/shape-opengl/receipt.log)核对迟到、取消、空结果与恢复。[GL 拒绝票 5](../../../../build/I02-D01-T04/Final/prefix-opengl/receipt.log)后票 6 确认，[Vulkan 无票丢弃](../../../../build/I02-D01-T04/Final/prefix-vulkan/receipt.log)后票 5 确认。[GL](../../../../build/I02-D01-T04/Final/shot-opengl/receipt.log)、[VK](../../../../build/I02-D01-T04/Final/shot-vulkan/receipt.log)各 9 次截图，纯视口与场景 HDR 各自不变，只有成功卡片改变 FrameOutput，选择、文档和主图保持 |

| 维度 | 结论 |
|---|---|
| 完整性 | `spec-driven` 四类工件齐备，3 条目标均有实现，无移除或改名。[签收时](../../../../build/I02-D01-T04/Final/apply.json) 18/21，完成 8.1 后 19/21 |
| 正确性 | 3/3 条要求、13/13 个场景有实现及验证依据。受控测试、正式操作与历史样本按上列范围区分 |
| 一致性 | [六项设计决定](design.md#eligibility)与登记、CPU 作业、取景、材质、限额和交付相符。遵循 Editor 私有实现、单一状态所有者和[正式目标](../../../../Editor/CMakeLists.txt#L81)组织方式，无运行时测试依赖或磁盘迁移 |

归档前有两项 CRITICAL，分别是同步与归档 8.2、移动后核对与迭代登记 8.3。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)在实际完成后逐项勾选。没有未完成的产品行为、WARNING、SUGGESTION 或跳过的适用检查。

<a id="archive-result"></a>
## 归档结果 · 2026-12-30

- **同步**　按 [status](../../../../build/I02-D01-T04/Final/status.json) 唯一增量与[规格指令](../../../../build/I02-D01-T04/Final/specs-rules.json)核对[合并前内容](../../../../build/I02-D01-T04/Final/specs-plan.json)。[资产浏览](../../../specs/editor-asset-browser/spec.md)原位更新按需缩略图，增加模型等待匹配加载的场景，新增源几何与材质、时效及浏览隔离两条要求。8 条要求、28 个场景变为 10 条、36 个场景。Purpose、未涉及的正文及 28 个原场景保持。[回读](../../../../build/I02-D01-T04/Final/specs-synced.json)确认 3 条目标正文与 13 个对应场景均只出现一次，待同步 0。
- **移动**　[归档前](../../../../build/I02-D01-T04/Final/synced-list.json) 19/21，仅余依赖归档操作的 8.2、8.3。单项与[全量 58/58](../../../../build/I02-D01-T04/Final/synced-all.json) 严格校验通过。执行 `openspec archive render-model-geometry-thumbnails --skip-specs --yes --json`，[回执](../../../../build/I02-D01-T04/Final/archive.json)确认 `specsUpdated=false`。配置、提案、增量、设计、任务和阅读副本共六份，[移动前](../../../../build/I02-D01-T04/Final/before-move.json)与[移动后](../../../../build/I02-D01-T04/Final/after-move.json)逐字节相同。随后重定位相对链接，并按签收源码校正提案和设计的 [13 个行号](../../../../build/I02-D01-T04/Final/anchors.py)。[阅读副本](review-signed.md#b4-signoff)仅变更链接位置，SHA-256 为 `c3a5000281bea607aa6c9578cf766b1fd732577166282b16723620d2ced8d669`。
- **移后检查**　[活动列表](../../../../build/I02-D01-T04/Final/archived-list.json)为空，[主规格回读](../../../../build/I02-D01-T04/Final/specs-archived.json)待同步仍为 0。[工件与规格](../../../../build/I02-D01-T04/Final/links-archive.json)的 564 个本地链接有效。资产浏览单项和[全量 57/57](../../../../build/I02-D01-T04/Final/archived-all.json)严格校验通过。单项有两条正文长度 INFO，无错误或警告。
- **承接**　[计划 T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t04)由本 change 完整承接。[T01](../2026-12-29-select-and-switch-project-roots/tasks.md#archive-result)提供项目根，[T02](../2026-12-30-browse-project-assets-and-open-scenes/tasks.md#archive-result)提供目录、筛选和选择资格，[T03](../2026-12-30-preview-project-textures-and-exr/tasks.md#archive-result)提供类型图标、按版本交付和纹理及 EXR 查看。本项完成[试用 23](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中的模型辨认与相关防误操作。多 scene 名称选择、双击或拖放实例化、聚焦、纹理和环境指派、对应选择器及试用 22 由 [T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d01-t05)承接，前置满足，待维护者调度。原版桌子和相机的主图完整出图、保存重开仍归 [I03-D02-T01](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t01)。D01 未到整体验收，D02 仍依赖 D01，I02 计划和索引保持原位。

**最终结论**　[迭代登记后的核对](../../../../build/I02-D01-T04/Final/links-iteration.json)检查 16 份文件的 939 个本地链接和 448 个锚点，未发现失效目标。8.2、8.3 已按归档依赖顺序完成，任务 21/21。OpenSpec verify 中的两项流程提示已解除，3 条要求、13 个场景、6 项设计均有依据，无遗留实现问题。按[收尾核对](../../../../build/I02-D01-T04/Final/closed.py)确认输入、工件及承接关系后复位问题单。原件和本机回执保留，Git 由维护者提交。
