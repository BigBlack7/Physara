# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | D16-T03 第二次整改复核已通过，B 已签收全部 7 项。待 A 最终 verify、规格同步及归档。 |
| 模式 / 关联范围 | 单个 change `complete-viewport-gizmo-and-editor-overlays`。 [开发计划](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t03) · [提案、设计、规格和任务](.) |
| Agent-A / Agent-B 会话 | A 为本轮开发会话；B 为维护者调度的独立审查会话 CR16-T03。 |
| 待审版本 | `v2.0` 基准 `737bd2739e9efa43b18a0b9b0b46163a62973288` 加当前未暂存变更和新增文件。清单记录工作树各文件、原生链接输入、固定夹具、正式程序、Shader 包、回执和配对像素的 SHA-256。 [第二次整改输入](../../../../build/d16-t03/a-fix-2/review-inputs.json) · [B 第一次复核活页快照](../../../../build/d16-t03/a-fix-2/b-first-recheck-ledger.md) |
| A 建议的审查档位 | **X**，映射 **GPT-6.2 Astra · xhigh**。独立回放需同时核对镜像及非均匀父级下的字段约束、原生控件与相机捕获、同帧透明后深度与选中覆盖，以及正常和安全图对各自纹理版本的持有及发布。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) · [模型映射](../../../../Docs/Developments/AgentModels.md#model-mapping) |
| B 实际审查配置 | X，GPT-6.2 Astra · xhigh。已核对本次独立会话配置，与 A 建议一致。 |
| 审查覆盖 / 排除项 | 核对 Scene 仿射换算、Editor 视口/输入/UI、静态覆盖重画、Runtime 图与 Shader 包及直接消费者。检查底层导出、设备绑定和首次缺包退路对正常帧的影响。拾取和截图分别归后续工作包。 [设计](design.md) |
| 检查入口、结果与限制 | 当前 Windows x64 Debug/Release 产品构建及隐藏启动通过。Release 以 Intel Raptor Lake-S OpenGL 4.6 回放 CR-004 的字节和笔数边界、8 MiB 手柄边界、正常和安全图及配对像素。额外的小额写入只用于设备准入计费。 [回放入口](../../../../build/d16-t03/a-fix-2/RunReplay.ps1) · [退出状态](../../../../build/d16-t03/a-fix-2/RunReplay.log) · [验证范围](tasks.md#a-second-correction-evidence) |

## 问题与整改

首审登记 7 项问题。第一次整改复核通过 6 项，第二次整改复核关闭 CR-004。**全部 7 项已由 B 验收。** 各编号下保留发现、整改与复核记录。

### CR-001 [P1] 无限远透视下，移动最远模型会取消正在进行的拖拽

- **位置**　`ViewportGizmo.cpp` 的 `SameStableCamera`、`Matches`、`Geometry`，`EditorSession::Advance` 的活动手柄分支。远面来源见 `ViewPreparation.cpp` 的 `CullingFar`。
- **依据**　活动手势须跨自身预览产生的场景版本继续，正常释放提交一次历史。 [输入规格](specs/editor-session-input/spec.md) · [手势设计](design.md#gizmo-input)
- **问题与证据**　未指定 zfar 时，View 用可绘包围盒推导稳定裁剪远面。B 在唯一网格的世界 Y 轴上持续拖动，Y 从 0.8 到 1.08066599，票据 10 接受了该位置，远面从 6.44636680 变成 6.33707031。视点、轴和画布都没变，但整张 stableClipFromView 的相等检查失败，下一次移动使捕获退出并将 Y 恢复到 0.8。待提交的手势丢失。 [原生回执](../../../../build/d16-t03/b-first-review/GizmoFar.log) · [回放输入](../../../../build/d16-t03/b-first-review/GizmoFar.cpp)
- **整改与验证要求**　按真实取景来源、稳定屏幕映射及当前枢轴的有效性判断是否能继续。用上述无限远夹具跨一次实际出图、继续移动再释放，检查手柄对齐、末值和一次 Undo/Redo。保留真实相机或布局改变时的取消检查。
- [x] A 已整改并自检
- **A 修正与证据**　手势核对实际近远裁剪、相机身份、位姿、屏幕映射和枢轴，活动代理保留按下时投影。原生回放的裁剪远面从 6.44637 变为 6.33707，接受的枢轴移动约 21.46 逻辑像素。两次预览和释放各有不同结果，单次 Undo/Redo 往返首末值。活动期间实际改变 FOV 时恢复该次手势首值。 [原生回执](../../../../build/d16-t03/a-fix-1/far.log)
- [x] B 已复核通过
- **B 复核与证据**　**通过。** B 在无限远相机下连续取得票据 11、12。裁剪远面由 6.44637 变为 6.33707，手柄跟随枢轴移动约 21.46 个逻辑像素，释放时 Y 为 1.26637833。一次 Undo/Redo 往返首末值，实际 FOV 变化会取消。源码按稳定 XY/W、位姿、真实近远面及枢轴资格匹配，按下时的库投影用于后续增量。 [B 回放](../../../../build/d16-t03/b-recheck-1/far.log)

### CR-002 [P1] 选中重画可在物理图完全没有表面的区域产生轮廓

- **位置**　`Forward.cpp` 的 `PrepareEditorOverlay`、`AddSelectionMask`，`Shaders/Passes/EditorOverlay/Selection.frag`。直接对照为 `SurfacePreview.cpp` 对等深重画的覆盖配对检查。
- **依据**　轮廓须来自本轮实际可绘表面与有效材质覆盖，普通 BLEND 仅在正有效覆盖处入选。 [视口输出规格](specs/editor-viewport-output/spec.md)
- **问题与证据**　重画按实体、实例行和光栅键选 Draw，片元重新按基色 alpha 求覆盖。正常颜色程序可以在相同 ABI 下改变片元覆盖，重画准入只检查其专用 Pipeline 已存在。B 给 Base Color 的 StaticForward 测试包增加 BLEND 的 UV 裁剪，同一四边形的 UV 均在丢弃区间，遮罩沿用正式包。票据 8 和 12 的物理图均有 540,531 个 RGB(36,36,36) 背景像素。选中时，距手柄中心至少 60 像素的区域仍有 674 个橙边变化像素，清除选择后消失。 [配对票据](../../../../build/d16-t03/b-first-review/Coverage.log) · [像素核对](../../../../build/d16-t03/b-first-review/CoveragePixels.log) · [测试颜色入口](../../../../build/d16-t03/b-first-review/source/Passes/Forward/Color.glsl)
- **整改与验证要求**　使选中覆盖来自实际绘制，或在重画前证明所用位置及覆盖程序与本帧生产者配对。无法配对时撤去对应叠加并报告原因。复用该 BLEND 对照核对空覆盖和恢复匹配后的正覆盖，保留物理色及正常提交。
- [x] A 已整改并自检
- **A 修正与证据**　正式构建编入位置和覆盖配对程序的阶段字节摘要。每次候选按实际不透明、透明和配对深度的生产角色验证冻结程序，失配只省去轮廓。B 的冷包夹具仍输出完整的 540,531 个背景像素，手柄外橙边变化为 0，回执定位到 `StaticForward`。恢复正式包后手柄外有 562 个选中橙边变化像素。两种程序各自对照选中和清除，物理色逐字节一致。 [失配回执](../../../../build/d16-t03/a-fix-1/mismatch.log) · [正式包对照](../../../../build/d16-t03/a-fix-1/matched.log) · [生成规则](../../../../Engine/Shader/SelectionCoverage.cmake)
- [x] B 已复核通过
- **B 复核与证据**　**通过。** B 对照同一 BLEND 实例。替换颜色包时，票据 9 的物理图全部为背景色，手柄外橙边变化为 0；正式配对程序得到 562 个橙边变化像素。各组内部清除选择后物理色逐字节相同。核对了实际几何角色与遮罩两侧的阶段摘要，并在独立路径重生成 Debug、Release 参照头，两份分别与交接件逐字节一致。 [失配回放](../../../../build/d16-t03/b-recheck-1/mismatch.log) · [正常对照](../../../../build/d16-t03/b-recheck-1/matched.log)

### CR-003 [P1] 缺少遮罩采样的热重载候选可以替换有效 Shader 代

- **位置**　`ForwardShaderPreparation.cpp` 的 `CheckCandidatePackages`、`AdvanceCandidateAdmission`，`Runtime/Frame.cpp` 的 `AdvanceFrameShaders` 与之后的 `PrepareEditorOverlay`，冷准备配方见 `StaticGpu.cpp` 的 `PrepareEditorOverlay`。
- **依据**　候选须验证角色的实际绑定，在帧边界完整发布，失败时保有有效代。 [Shader 代发布规格](../../../specs/shader-generation-reload/spec.md) · [编辑合成设计](design.md#overlay-graph)
- **问题与证据**　EditorOverlay 的四项片元资源只在准备具体 Pipeline 时核对。候选包通用准入跳过该配方，设备预检又从排在它之后的 IOR/specular 角色起步。Runtime 在请求当帧编辑程序之前已经允许发布。B 在正常显示且已选中网格的计划上提交同 ABI、同产品名但缺少活动 selectedCoverage 的包。正式角色配方指出缺项，准备器仍返回 ready=1，调用发布后 active 从 1 变为 2。 [原生准备与发布回执](../../../../build/d16-t03/b-first-review/Reload.log) · [测试包身份](../../../../build/d16-t03/b-first-review/Package.log)
- **整改与验证要求**　让冷包与热候选共用 EditorOverlay 的角色校验，使本轮需用的编辑 Pipeline 进入发布前需求。验证缺项被定位到角色、片元和资源，旧代的已选中画面持续交付，恢复合法包后再切换。
- [x] A 已整改并自检
- **A 修正与证据**　冷包和热候选使用同一活动资源配方，变化的 `EditorOverlay` 进行设备绑定预检，当前叠加与选中变体在 Runtime 选代前登记。实际文件通知、worker 编译及产品帧边界拒绝缺少 `selectedCoverage` 的片元候选，活动代保持 1，选中视口区域和物理图分别与各自先前的像素一致。合法候选首次出图随代 2 同时使用改色轮廓，手柄外有 331 个变化像素。 [热重载回执](../../../../build/d16-t03/a-fix-1/reload.log)
- [x] B 已复核通过
- **B 复核与证据**　**通过。** B 通过实际文件通知、编译和正常帧发布入口回放。缺少片元 selectedCoverage 的请求 3 被拒，票据 1717 继续使用代 1 的物理色和选中画面；修正后票据 2141 首次接受代 2，手柄外 331 个轮廓像素随新色改变。核对了共用活动资源配方、设备绑定预检，以及原生需求登记在选代之前。 [B 热重载回放](../../../../build/d16-t03/b-recheck-1/reload.log)

### CR-004 [P1] 叠加导致上传超限时，Runtime 会先关闭原本可交付的 Bloom

- **位置**　`Runtime/Frame.cpp` 的 `TryFrame` 上传准入分支与 `BloomUploadFallbacks`。叠加的两笔独立上传在 `ViewportOverlay::Declare`，Bloom 各级常量在 `PostProcess/Bloom.cpp`。
- **依据**　只有编辑工作使额度超限时，应退回同输入的正常物理图；附加 View 和物理生产者仍按原合同交付。 [帧图规格](specs/editor-frame-graph/spec.md)
- **问题与证据**　TryFrame 在尝试去掉叠加之前已处理模型候选，并试算先去掉附加 View 或主 View 的 Bloom。B 实测同一 OpenGL 设备的笔数边界：含 Bloom 的 4,095 笔可准入，加上编辑常量和实例记录后 4,097 笔超限，仅去掉一笔 Bloom 后 4,096 笔又可准入。按当前分支顺序，这组账单会返回 RebuildWithoutBloom；用户打开编辑叠加即可改变物理颜色。设备结果来自独立账单，重建次序依据产品源码。 [设备准入回执](../../../../build/d16-t03/b-first-review/Upload.log)
- **整改与验证要求**　共同候选超限时先核对保留完整物理工作、撤去编辑专属工作的账单，再按既有策略处理仍存在的超限。以有 Bloom 的正常图和仅加编辑工作超限的同输入图核对物理色、Bloom 状态及票据；若有离屏读者，同时保住其原有结果。
- [x] A 已整改并自检
- **A 修正与证据**　试算仅滤去编辑叠加的两笔存活上传，容纳现有物理工作时先重建无叠加的正常图。探针在宿主准入侧向实际账单增加 4,088 个小项，使用真实 OpenGL 准入得到 4,097 拒绝、4,095 试算通过和 4,095 重建通过。重建后主路 Bloom 仍为 Applied，主路与离屏 View 同票据、各自物理色逐字节一致。 [原生准入与票据](../../../../build/d16-t03/a-fix-1/upload.log) · [测试侧压力注入](../../../../build/d16-t03/a-fix-1/UploadHost.cpp)
- [x] B 已复核通过
- **B 第一次复核与证据**　**当时未通过，保留 CR-004。** A 的笔数反例已修复，B 回放得到 4,097 笔拒绝、4,095 笔通过，主路 Bloom 与离屏色同票据交付。字节额度仍有一个独立反例。 [笔数边界](../../../../build/d16-t03/b-recheck-1/upload.log)

  B 在同一选中网格、旋转工具、相机、Bloom 和离屏请求下，只改变上一帧的手柄输入资格以得到无手柄对照。两组在宿主准入入口补入相同的 67,088,482 B 小额写入，使用真实 OpenGL 的 64 MiB 上限。结果如下。 [探针入口](../../../../build/d16-t03/b-recheck-1/GizmoUpload.cpp) · [设备账单适配](../../../../build/d16-t03/b-recheck-1/UploadHost.cpp)

  | 同一选区的正常候选 | 准入字节 | 实际提交 |
  |---|---:|---|
  | 有网格和选中轮廓，省去手柄 | 67,108,352 | 主路、离屏均获票据 24，Bloom 保留 |
  | 加入旋转手柄 | 67,121,824 | 超过 67,108,864 B |
  | 保留手柄，按当前算法去掉编辑合成的两笔上传 | 67,121,536 | 仍超限。各次重试后返回 Cancelled，主路停在旧票据 24，离屏无新票据 |

  旋转手柄实际增加 13,472 B，已经并入 `UiBatch::ordinary` 的顶点和索引。三种候选来自同一套正常构图入口；`TryFrame` 的试算只扣除 EditorOverlay 标记的 288 B，重建再次封存了含手柄的 UI。解除压力后主路和离屏均收到票据 25。两次运行均观察到同一失效。额外载荷仅用于准入计费。 [B 原生账单和票据](../../../../build/d16-t03/b-recheck-1/gizmo-upload.log)

  **再次整改与复核条件**　在开放录制前，能用同一份已封存 UI 单独移去手柄的顶点、索引及对应绘制，按实际余量重新准入。用上述相同字节压力验证主路和离屏获得新票据、物理色和 Bloom 保留、省去的手柄无新按下资格；恢复后再显示并允许命中。保留原 4,097 笔回归。

- **A 第二次整改与自检**　UI 在实际顶点和索引写入中标出手柄字节。Runtime 先以存活上传试算省去合成、手柄或两项的容量，再用同一封存帧重建并重新准入。复用 B 的 67,088,482 B 压力，完整候选 67,121,824 B 被拒，仅省合成后的 67,121,536 B 也被拒。只去掉 13,472 B 手柄后，试算与重建均为 67,108,352 B，两路在票据 29 保留逐字节相同的物理色及 Bloom，窗口 4,425 个采样与有轮廓的无手柄对照一致。票据 29 的旧环位置无法开始手势，解除压力后的票据 34 恢复旋转及提交。 [手柄字节边界](../../../../build/d16-t03/a-fix-2/gizmo-upload.log)
- **A 对照检查**　共同超限用例让两种单项试算均被拒，省去两项后以 67,108,704 B 取得正常双路票据并保留 Bloom。原 4,097 笔候选仍拒绝，省去合成后按 4,095 笔正常交付。8 MiB 几何超限及安全图回归通过。 [共同边界](../../../../build/d16-t03/a-fix-2/joint-upload.log) · [笔数回归](../../../../build/d16-t03/a-fix-2/upload.log) · [封存几何回归](../../../../build/d16-t03/a-fix-2/ui.log) · [像素回归](../../../../build/d16-t03/a-fix-2/Pixels.log)

- **B 第二次复核与证据　通过。** 将第一次复核的 B 原始探针按当前 Release 对象和库重新编译。对同一选中实体和 67,088,482 B 压力，无手柄的对照获票据 24。加入旋转手柄后，全图 67,121,824 B 被拒，仅省合成后的 67,121,536 B 仍被拒。扣除 13,472 B 手柄后，试算和实际重建同为 67,108,352 B。原先取消的帧现获主路及离屏票据 25，主路 Bloom 保持 Applied。 [上轮反例](../../../../build/d16-t03/b-recheck-1/gizmo-upload.log) · [同探针重编回放](../../../../build/d16-t03/b-recheck-2/b-original-byte-boundary.log)
- B 另行运行整改回放。仅省手柄时，两路物理色分别与对照逐字节相同，4,425 个窗口样点与保留选中轮廓的无手柄对照一致；票据 29 后的旧环位置不能开始编辑，票据 34 恢复显示后新按下完成旋转。仅省任一项均超限时，同时省去合成与手柄后按 67,108,704 B 交付，两路在票据 28 接受，Bloom 保留。原笔数边界仍由 4,097 笔降至 4,095 笔，两路获正常票据 18。 [手柄字节](../../../../build/d16-t03/b-recheck-2/gizmo-upload.log) · [组合字节](../../../../build/d16-t03/b-recheck-2/joint-upload.log) · [上传笔数](../../../../build/d16-t03/b-recheck-2/upload.log)

### CR-005 [P2] 表面预览和编辑合成共存时会少算单 View 附件

- **位置**　`Forward.cpp` 的 `ForwardFrame::Declare` 在声明编辑覆盖前构造 `AttachmentEffects`；`SurfacePreview.cpp` 的 `PreparedSurfacePreview::NeedsSurface`、`Declare` 和 `ForwardRenderer::PrepareSurfacePreview`。
- **依据**　同一 View 实际存活的附件须共同计入既有额度，编辑工作单独超限时省去叠加。 [帧图规格](specs/editor-frame-graph/spec.md) · [合成设计](design.md#overlay-graph)
- **问题与证据**　Depth 预览也创建一张完整 SRGBA8，但它的 NeedsSurface() 为 false。编辑检查把这个值用作 surfacePreview，并直接传入 view.needs，因而还可能漏掉仅由预览请求的紧凑表面和层级。以 3200×1800、scale 1、Forward、无 AA 和其它效果、无选中遮罩为例，基本 D32、HDR 和物理显示色共 92,160,000 B；Depth 预览及编辑显示色各需 23,040,000 B。分别检查各得 115,200,000 B，实际合计 138,240,000 B，已超过单 View 的 134,217,728 B。整图瞬态上限另有余量。此例按源码格式与尺寸核算。
- **整改与验证要求**　按最终存活的预览颜色、额外表面或 mip、编辑色和选中遮罩使用同一份需求算账，共享资源只计一次。用上述边界核对保留正常图与 Depth 预览、撤去编辑色并报告原因；关闭预览后应能恢复叠加。
- [x] A 已整改并自检
- **A 修正与证据**　任意有效预览计入实际 SRGBA8，普通图和预览共用紧凑表面及最大所需 mip 范围。R8 仅在轮廓配对时计费。3200×1800 Forward 原生回放交付 23,040,000 B 的 Depth 预览和逐字节一致的正常物理色，组合超限时只省去编辑色。关闭预览后采样确认网格恢复。紧凑面和 mip 共用由源码核对。 [附件和窗口像素回执](../../../../build/d16-t03/a-fix-1/attachments.log)
- [x] B 已复核通过
- **B 复核与证据**　**通过。** B 在 3200×1800 的 Forward 主路重放。Depth 预览开启时，138,240,000 B 的组合超过 128 MiB，票据 18 保住 23,040,000 B 的预览及相同物理色；关闭预览后票据 22 的窗口有 21,367 个网格样点恢复。核对了紧凑表面和预览 mip 前缀共用一份需求，以及遮罩只在配对可绘时计费。 [B 附件回放](../../../../build/d16-t03/b-recheck-1/attachments.log)

### CR-006 [P2] Scene 接受的近单位四元数会使合法均匀缩放误报 shear

- **位置**　`SceneTransform.cpp` 的 `SolveScale`、`SolveRotation` 与同文件中实际生成世界矩阵的 `ComputeWorld`。
- **依据**　对于可表示的本地 TRS，缩放须保留原有朝向及尺度符号，只有无法重组的结果才拒绝。 [领域编辑规格](specs/editor-domain-edits/spec.md)
- **问题与证据**　Scene 接受模长偏差在 1e-5 内的四元数，ComputeWorld 在构造几何基前会归一化。Gizmo 拟合直接将存储的首值传给 mat3_cast。B 在根实体上比较同一 Z 轴 90° 朝向的两种合法编码：模长 1 和 1.000009 的世界 X 轴相同，把三个尺度同时乘 2 时，前者得到 (2,2,2)，后者报需要 shear。缩放没有父级或斜轴约束。 [Release CPU 回执](../../../../build/d16-t03/b-first-review/Scale.log) · [输入](../../../../build/d16-t03/b-first-review/Scale.cpp)
- **整改与验证要求**　用与 ComputeWorld 相同的单位基计算及重组，缩放仍保留原始四元数字段。对两个合法编码核对相同的世界增量、原朝向及符号，并保留真正 shear 的拒绝对照；同时复核旋转分支对同一基的用法。
- [x] A 已整改并自检
- **A 修正与证据**　旋转和缩放使用与 ComputeWorld 一致的单位基，缩放保留原四元数编码。模长 1 和 1.000009 均把尺度 `(-1, 2, -3)` 变为 `(-2, 4, -6)`，逐轴核对世界矩阵。两种编码的旋转得到相同世界结果，斜轴非均匀缩放仍因不可表示的 shear 被拒。 [Release CPU 回执](../../../../build/d16-t03/a-fix-1/scale.log)
- [x] B 已复核通过
- **B 复核与证据**　**通过。** B 的 Release 回放分别输入模长 1 和 1.000009 的四元数，两组都由 (-1,2,-3) 得到 (-2,4,-6)，缩放保留原四元数字段，应用后的各轴与预期一致；等价旋转结果一致，斜轴 shear 仍被拒绝。旋转和缩放的基与 ComputeWorld 的归一化语义一致。 [B 数值回放](../../../../build/d16-t03/b-recheck-1/scale.log)

### CR-007 [P2] 手柄几何单独超限会取消整帧 UI

- **位置**　`UiRenderer.cpp` 的 `Prepare` / `insertAfter`，`Runtime/Frame.cpp` 的 `TryFrame` 对 `PrepareUiFrame` 错误的处理，`EditorSession::SetAcceptedViewport`。
- **依据**　手柄 UI 几何应计入编辑成本。若只有这项工作不能准入，应保留可交付的普通视口，并使输入资格与实际显示相符。 [合成设计](design.md#overlay-graph) · [视口输出规格](specs/editor-viewport-output/spec.md)
- **问题与证据**　封存 UI 和状态标签尚在 8 MiB 几何上限内时，若插入旋转手柄使 AddGeometry 超限，Prepare 立即返回错误。TryFrame 按一般 UI 准备失败退出，有效字体已建立时返回 Cancelled。去掉编辑合成的重试参数也不控制手柄列表，因此一个本来可正常提交的视口丢失该帧。分支依据为源码，本轮未构造近 8 MiB 的 UI。
- **整改与验证要求**　为独占手柄的预算失败保留同次已封存的基本 UI 和物理色，记录省略原因。只有实际进入获接受 UI 的手柄才可给下一帧按下授予资格。用不含手柄可准入、含手柄跨线的同一批 UI 核对正常票据、命中关闭及有余量后的恢复。
- [x] A 已整改并自检
- **A 修正与证据**　先为封存 UI、状态标签和原可用预览保留几何，再尝试插入手柄。实际可见绘制命令随正常票据接受才授予下次按下资格。压力回放把普通封存几何填到 8 MiB 附近，旋转手柄因预算省去，窗口和同票据物理色仍获接受。原环位置的按下与移动无法编辑，释放几何压力后同位置的新按下完成旋转。 [封存 UI、票据及输入回执](../../../../build/d16-t03/a-fix-1/ui.log)
- [x] B 已复核通过
- **B 复核与证据**　**通过本项 8 MiB 封存几何边界。** B 回放使用 8,382,594 B 基本 UI，票据 9 正常接受物理色并报告省去手柄；旧环位置无法开始编辑。恢复后的票据 12 显示手柄，新按下可完成旋转。核对了先为既有 UI 和预览留量、仅对获接受的 Drawn 手柄授予下次按下资格。设备共享上传的字节边界另在 CR-004 跟进。 [B 手柄回放](../../../../build/d16-t03/b-recheck-1/ui.log)

## B 的注释覆盖

### 首审覆盖记录

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Scene、SceneState、SceneTransform | 核对层级查找、刚体姿态与完整仿射链。补充 `Scene.hpp`、`SceneTransform.cpp` | 求解只返回候选或原因；领域提交才改变正式值及版本 | 说明以手势首值约束字段，以及平移和非零轴分别如何处理 | CR-006 修正后核对归一化说明 |
| ViewportGizmo、Workspace、EditorSession | 补充 `ViewportGizmo.hpp/.cpp`、`Workspace.hpp`、`EditorSession.cpp`。核对 Workspace.cpp 工具栏及 Session 公开操作 | 区分工具意图、库捕获和历史事务；说明已显示目标的按下资格、列表借用和取消责任 | 当前稳定矩阵、同批边沿截止点、增量旋转、最后有效枢轴及列表裁剪 | CR-001、007 改变续拖或输入资格后复核 |
| ViewportOverlay、Overlay.vert/.frag、Selection.frag、接口及程序 JSON | 补充 `ViewportOverlay.hpp/.cpp`、`Overlay.frag`。核对实例零、图标记录和两支实际绘制入口 | 准备冻结 Scene 锚点；同图声明失败时放弃候选；未选中时复用合法纹理槽 | 说明显示像素四邻域取内边、整枚图标共用锚点深度、遮罩配对及后段遮挡 | CR-002、003 整改后核对覆盖来源及 Shader 契约 |
| StaticDraw、StaticGpu、Forward、ForwardShaderKeys / Preparation、ProductVariants | 补充 `StaticGpu.hpp`、`Forward.hpp/.cpp`、`ForwardShaderKeys.hpp`。核对选中索引与静态绘制编码、产品角色和槽表 | 说明帧槽内工作集借用、每实例的页内行号、同代 Pipeline 与重画前置 | 核对不透明、折射及 BLEND 工作集、独立 R8、只读 D32、活动与候选程序以及单 View 附件核算 | CR-002 至 005 修正后的生产者、需求及清单 |
| UiRenderer、UiFrame 与 Runtime Frame | 补充 `UiRenderer.hpp`、`UiFrame.hpp`、`Runtime/Frame.cpp`。核对 UI 列表插入、绑定导出及正常/安全图接受 | 说明临时编辑色供本图采样，物理色由调用方明确导出；已发工作沿原票据保活 | 核对 Frame.hpp 能力表、声明、编译、上传及池准入重试和安全图旧色 | CR-004、005、007 的降级顺序与实际呈现回执 |
| Editor、Engine、Runtime 的 CMake，Runtime/Resources，产品构建说明 | 修订 `Editor/CMakeLists.txt` 对生成接口的消费说明。核对另两个 target、静态包名、配置及相对路径 | Editor 私有链接 ImGuizmo，Runtime 定位与该配置匹配的包 | 核对两种程序、生成头依赖与部署位置，保留原有单写入者 | 这些构建入口未发现独立问题 |

## 本轮验收与留存

### 首审与 A 交回记录

- **B 验收版本与结论**　首审对应 `v2.0@737bd2739e9efa43b18a0b9b0b46163a62973288` 加 A 登记的实际工作树。开始注释前核对 48 项工作区 SHA-256 以及清单列出的探针输入、链接对象、库、包、可执行文件和证据。CR-001 至 CR-007 均开放，代码正确性未通过，交 A 整改。
- **B 实际检查**　独立运行 Release CPU 变换、隐藏 OpenGL 拖动、设备上传边界、Shader 候选准入/发布及 BLEND 重画核对；详见各 CR。对 A 留存的像素重新运行普通与缺包两组检查。Forward 及两个 TAA 相位各有 430/430 个网格样点通过，安全图 5,925 个样点匹配旧物理色，缺包恢复前后的物理色相同。Debug/Release 产品全构建和启动、其余路径及操作回放沿用 A 的交接证据。 [A 检查记录](tasks.md#a-evidence)
- **注释可读性**　本轮补充上表列明的 17 个源码及构建文件，核对改动均为独立注释行，代码、Shader 指令、宏和构建命令保持原义。最终可读性随 A 修正后的行为复核。 [注释约定](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)
- **证据边界**　原生结果来自本机 Intel OpenGL 4.6。CR-003 直接交付已编译的 CPU 候选到产品准备器，CR-004 运行设备账单并核对重建分支，CR-005 为逐附件字节核算，CR-007 为源码审查。完整桌面人工交互、近上限 UI 及跨设备回放未执行。
- **A 整改版本**　7 项完成本地自检，覆盖当前正式构建、同图物理及 UI 回执、实际热重载和容量恢复。扩展的 Shader 构建链、上传分类及手柄接受接口纳入 B 对修正版的注释复核。 [整改证据及范围](tasks.md#a-correction-evidence) · [输入清单](../../../../build/d16-t03/a-fix-1/review-inputs.json)
- **交回时的状态**　A 已完成第一次整改自检，交由维护者调度 B 复核。 [change 任务](tasks.md)

### B 第一次整改复核

本次核对 `v2.0@737bd2739e9efa43b18a0b9b0b46163a62973288` 加 A 的整改清单（SHA-256 `ffaad9d1290ce7fefcd0071495c6dbfb63d43a33a40212778f729efbc773ab14`）。B 注释前逐项核对 55 个工作树文件、27 个链接输入、756 项产品及参照、21 项探针输入和 81 项证据，散列均匹配。 [A 整改清单](../../../../build/d16-t03/a-fix-1/review-inputs.json)

- **代码正确性**　6 项通过，CR-004 仍开放。A 已完成的笔数修正有效，共享上传字节超限仍会使可交付的主路和离屏落空。待 A 在原编号下补充后续修正，5.3 尚未签收。
- **注释复核**　核对了新增的 Shader 参照生成、原生程序身份、上传分类和正常 UI 接受接口。B 在 `SelectionCoverage.cmake` 补充两行 stamp 的含义，在 `Forward.cpp` 补充物理生产者和遮罩的双侧配对，在 `UiRenderer.cpp` 和 `Runtime/Frame.cpp` 说明手柄已并入普通 UI 上传及当前试算的扣除范围。四个文件均核对为纯注释差异。CR-004 的计费说明随下次修正再核对。
- **证据范围**　B 独立运行七项整改的八个交接用例和新字节边界探针。后者复用了相同 Release 对象与库，在测试侧向真实设备准入函数传入额外小额写入；Runtime 负责重建及提交。Debug/Release 全构建、其余路径和安全图像素沿用已核对的 A 记录。原生结果限本机 Intel OpenGL 4.6。

### A 第二次整改交回

- **A 交回时状态**　CR-004 的手柄字节和组合降级均已通过 A 自检。B 的下次复核核对 UI 字节标记、设备准入重建、正常票据的输入资格及受影响的注释。现有六项保留第一次复核记录，5.3 待 B 签收。 [第二次整改验证](tasks.md#a-second-correction-evidence) · [当前交审输入](../../../../build/d16-t03/a-fix-2/review-inputs.json)

<a id="b-final-acceptance"></a>
### B 第二次复核与签收

2026-12-07，B 以 X 档（GPT-6.2 Astra · xhigh）签收 D16-T03。CR-004 第二次整改通过，CR-001、002、003、005、006、007 的通过记录继续有效，全部 7 项关闭。代码正确性与最终注释可读性均通过，5.3 已完成。A 接手最终 verify、规格同步及归档。 [任务交接](tasks.md#b-final-acceptance)

- **签收版本**　分支 `v2.0`，基准 `737bd2739e9efa43b18a0b9b0b46163a62973288` 加签收清单中的未暂存和新增文件。复核前逐项匹配 A 清单所列 55 个工作区文件、27 个 Release 链接输入、756 项产品与参照、19 项探针输入、4 项前序复核输入及 63 项证据。B 的最终清单记录复核后的源码、文档和回放身份。 [A 第二次整改输入](../../../../build/d16-t03/a-fix-2/review-inputs.json) · [B 签收清单](../../../../build/d16-t03/b-recheck-2/signed-inputs.json)
- **代码与注释**　核对了 UI 从实际复制的手柄列表取得顶点和索引字节，图编译按存活写入、顺序及每笔大小进行试算，Runtime 用同一封存帧重建所选组合；只有真正提交并被主视口接受的手柄才授予下次按下资格。B 在 `Engine/Renderer/FrameGraph.cpp` 和 `Runtime/Frame.cpp` 补充逐笔扣减及重建票据的说明，已逐文件核对两处均为独立注释行。
- **受影响回归**　本轮独立执行手柄字节、组合字节、上传笔数、8 MiB 封存 UI、3200×1800 预览附件、普通图和缺包恢复七个场景，并重跑两组像素核对。正常图的三个网格对照各 430/430 个样点通过，安全图 5,925 个样点匹配旧物理色。 [封存 UI](../../../../build/d16-t03/b-recheck-2/ui.log) · [预览附件](../../../../build/d16-t03/b-recheck-2/attachments.log) · [普通和安全图像素](../../../../build/d16-t03/b-recheck-2/original-pixels.log) · [缺包恢复像素](../../../../build/d16-t03/b-recheck-2/original-recover-pixels.log)
- **验证范围**　原生结果来自本机 Intel OpenGL 4.6。字节和笔数压力在测试侧附加到真实设备的准入账单，渲染、重建和提交走产品 Runtime。正式 Debug/Release 全构建与隐藏启动复用本次 A 的证据；TRS、覆盖程序配对及热重载的结论沿用第一次 B 复核。 [A 验证记录](tasks.md#a-second-correction-evidence)
