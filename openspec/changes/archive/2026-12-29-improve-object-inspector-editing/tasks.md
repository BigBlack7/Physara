# Tasks

[I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) · [试用 11](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks) · [提案](proposal.md) · [设计](design.md) · [输入](specs/editor-session-input/spec.md) · [领域](specs/editor-domain-edits/spec.md)

2026-12-29 · **[已归档](#archive-result)**。[A4 自检](#a4)和 [B4 双项签收](review-signed.md#b4-result)完成，维护者调度 A 完成[最终验证](#final-verify)。前置 [I01-D02-T02](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result) 已归档。实施、审查、整改复核及收尾由维护者分别调度。各步骤由责任会话取得证据后勾选。

[物理编辑 V1/V2](../2026-11-19-add-physical-scene-authoring/tasks.md#final-verification)、[窄栏及 DPI](../2026-12-21-improve-editor-readability-and-dpi/tasks.md#final-verify)、[T02 选择与手势](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#final-verify)可复用输入与操作路线，未证明本轮转字段、物理预览、选色和新布局。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)核对来源、配置、程序、资源、设备与回执，区分本次实跑、等效复用、未覆盖和不适用。临时材料只放在 `build/I01-D02-T03/`，不接入正式产品。必要证据不足保持待验收。

## 1. A · 字段值和焦点交接

- [x] 1.1 对照[紧凑数字](design.md#precision)接入对象字段的展示、编辑和完整解析。用高精度平移、多轴旋转、负缩放、带小数的锥角和颜色分量，分别检查只查看、原样移焦与只改一项的结果。对比精确值、稀疏状态、版本和历史，防止显示精度写回。保留局部变换拖动及 Ctrl+单击。
- [x] 1.2 按[草稿交接](design.md#draft)接入 Enter、点击、Tab 和反向移焦。对比改前改后同一路径，在 `reference-02` 的粗糙度输入 `0.85` 后直接点金属度，再改金属度按 Enter。检查两次撤销及重做顺序。交换分量编辑顺序，交错文本确认与新拖动，验证旧值先结算，Repeat 或随后失活不重送。
- [x] 1.3 把同步解析与领域拒因送回原字段。用 `2-3`、不完整或超长粘贴、非有限数、窄化前超界的衰减色和非法聚光锥角验证无前缀写入、无新历史、原处能修正或 Esc 取消。成功后确认旧错误消退。按[操作指南](../../../../Runtime/Runtime.md#edit)补写并复走输入与纠错步骤。

## 2. A · 连续预览与目标失效

- [x] 2.1 按[单次手势](design.md#history)接入灯、材质及适用 UV 数值的预览。用继承粗糙度跨帧拖动、聚光锥最后采样被拒和短暂的绘制槽等待，对照释放前的实际场景、合法末值及一次撤销重做。手势中历史重放不可用，原变换、手柄、比例与导航消费不混用。
- [x] 2.2 在已有 Redo 时分别拖回继承起点、Esc、同批失焦恢复及零尺寸暂停。核对精确值、原覆盖是否存在、迟到输入和原重做。切换实体、模型版本、删除后撤销、隐藏面板或冻结文档时检查旧输入退役，不能向替代目标恢复。核对导入、来源和采用候选只在手势结束且仍有效时发布。
- [x] 2.3 在[事务说明](../../../../Docs/Architecture/Scene.md#edits)同步实际变化的长期约定，记录所有权、预览、取消与历史的边界。对照保存中的后续编辑、Open 取消和文档替换，核对保存回执只确认捕获版本，未确认文本不入文件，不改变现有脏标记规则。

## 3. A · 对象布局、颜色和分组

- [x] 3.1 按[布局](design.md#layout)组织对象标题、组件、源槽和常用项。用同名对象、灯、相机、空选择及多 Primitive 网格，从列表底部切换对象或源槽，再手动滚动。对照普通与窄栏下的长名、单位、分量、路径及重置点击位置，另查按住重置后换目标，释放不得误改。检查切换后定位一次，异步消息不挤动目标或抢焦点。
- [x] 3.2 接入[颜色转换](design.md#precision)和选色拖动。以 sRGB 中灰 0.5 对照线性约 0.214，按实际色码和采样精度说明误差，核对色块、独立 alpha、灯强度、镜面色大于 1 的保留与提示。验证仅展开无修改，拖动可预览，Esc 回滚，接受后一次历史，选色和输入不穿透到快捷键或视口。
- [x] 3.3 按[材质分组](design.md#surface)核对既有核心与扩展字段可达性。以清漆和薄膜联用、无效果层、体积及色散覆盖为代表，对照显式零、同值、false、无限与单项重置。检查 Unlit、兼容 IOR、MASK 和受限 BLEND 的区别，非法组合或重置保留原记录，诊断与旧票据不能确认新着色。
- [x] 3.4 更新[对象编辑说明](../../../../Runtime/Runtime.md#edit)，按文执行选灯改照度、切到球体和恢复继承。无选择时核对环境、雾与曝光仍可用，Inspector 与 View Settings 两处曝光保持同一请求与历史。

## 4. A · 纹理来源和采样

- [x] 4.1 对照[槽定义](../../../../Engine/Scene/SceneMaterial.cpp)逐项核对 17 个纹理槽的用途、颜色域、通道与分组。用一处继承图像叠加采样器和 UV 变换，对照基色与线性数据槽、单项继承、整槽重置和重放。查仅 UV1 的新槽、无有效 UV 和法线切线框架缺失的结果与原因，保留其它槽及同源另一实例。
- [x] 4.2 接入[路径确认与发布](design.md#surface)。从 Enter 和转字段分别发起加载，核对每次仅一项请求。等待时修改采样值、改选另一实例，检查只向原槽合入图像且不回写旧采样。路径未确认就切换 Primitive 不发请求。清除同槽（含原本无覆盖）、取消、替换或目标过期后，迟到结果不得回填。用越界、截断与解码失败验证原位纠错，复查环境共用候选的行为。
- [x] 4.3 在[运行指南](../../../../Runtime/Runtime.md#edit)写明贴图路径、用途、重置和等待状态。按文操作一次有效替换并对照实际采样、场景接受及正常颜色票据，另在等待或失败时核对旧画面身份正确。

## 5. A · 联合验收与交审

- [x] 5.1 按[构建说明](../../../../Docs/Build.md#developer-build)检查受影响目标及 Release 产品，更新[场景复测入口](../../../../Docs/Build.md#scene-files)。用 OpenGL 和 Vulkan 可见窗口打开[参考场景](../../../../Assets/Scenes/ForwardReference.scene.json)，沿默认布局拾取、聚焦 `Smooth dielectric`，完成 0.24 → 0.85 转字段、拖动预览、重置、调灯与重放。原本为 0.85 的 `Matte dielectric` 只作对照。留存实际输入、画布、曝光、对象、回执和同尺度前中后画面，至少一组收窄右栏，核查试用 11。记录无法可靠模拟的操作。
- [x] 5.2 在独立可写副本另存重开。按稳定 ID、模型版本和源槽比对 [v1](../../../specs/scene-document-persistence/spec.md) 的灯、材质、纹理和采样覆盖及未改字段，确认共享源未变。核对重开后实际受光与当前请求一致，旧草稿、旧手势和旧历史均失效。
- [x] 5.3 检查实现差异、链接与 OpenSpec 严格校验，在[唯一问题单](review-signed.md#handoff)登记基准、候选、相关暂存与未暂存差异、未跟踪输入、消费者、复查入口、证据和限制。按[调度表](../../../../Docs/Iteration/AgentModels.md#review-tier)建议 B 档位、模型及理由，更新迭代入口与 T 状态，附填好的 04 提示词，停在待 B 首审。

## 6. B · 独立首审与注释

- [x] 6.1 B 按[审查规则](../../../../.agents/skills/physara-review/SKILL.md)核对实际候选及证据，登记实际档位、模型和推理级别，未知写待确认。独立反证同值掩盖、换字段顺序、失焦与换代、稀疏恢复、色域和来源迟到，沿画面与重开核实。记录 CR 编号、依据、复现、后果及验证方法，或无发现结论和覆盖限制。
- [x] 6.2 B 通读涉及的完整第一方文件，对照[注释要求](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)补齐职责、寿命、单位、流程和失败状态。登记文件覆盖、注释差异及宏、续行、指令核对结果，行为问题交给 A。

2026-12-28 · [B1 首审记录](review-signed.md#b1)及[注释核对](review-signed.md#b1-annotation)。独立复测 A1 的转字段与选色、旋转换轴、越界首样与异步发布、粘贴、重置和非活动覆盖。3 个可见窗口另存重开，受控会话和来源回放另列。CR-001 至 CR-007 交 A 执行 7.1，正确性和可读性均未签收。实际档位、具体模型及推理级别待确认。

## 7. A 整改与 B 复核

- [x] 7.1 A 沿原 CR 逐项判断，保留 B 注释及历史证据。修正后复验原反例与受影响回归。无需整改也要说明依据，疑似误报交 B 核实。更新问题单的候选、结果、限制与建议复核档位，交回 B。
- [x] 7.2 B 登记复核配置，独立核对最终差异、原反例、周边回归与新问题。未通过按原编号退回，有据误报由 B 撤回。正式问题全关闭且证据充分时签收代码正确性，注明版本、范围和限制。
- [x] 7.3 B 对同一候选补齐整改影响的注释，复核完整文件与消费者，核实注释覆盖并独立签收注释可读性，确认双项记录一致。

2026-12-28 · [B2 复核 A2](review-signed.md#b2)退回整改。6 项通过，[CR-005](review-signed.md#cr-005) 仍有旧输入写入问题，新增 [CR-008](review-signed.md#cr-008) 本地旋转换算下溢。已核对 4 个窗口、62 张截图、另存重开和受控回放，完成[本轮补注](review-signed.md#b2-annotation)。实际档位、具体模型及推理级别待确认。7.2 与 7.3 均未签收，待 A 整改自检后再次复核。

2026-12-28 · [B3 复核 A3](review-signed.md#b3)退回整改。原六项继续通过，[CR-008](review-signed.md#cr-008) 复核通过。[CR-005](review-signed.md#cr-005) 在 MASK 阈值和 UV 入口失效后仍会错写，新增 [CR-009](review-signed.md#cr-009) 跨字段点击重置漏交。独立复跑 11 组受控输入、Vulkan 和 OpenGL 各一个窗口、33 张截图与 v1 文件，完成 [8 份文件补注核对](review-signed.md#b3-annotation)。Agent-B · Codex，实际档位、具体模型及推理级别待确认。7.2、7.3 未签收，待 A 整改自检后再交审。

2026-12-28 · [B4 复核 A4](review-signed.md#b4)，CR-005、CR-009 通过，其余七项回归通过，无撤回。Agent-B · Codex，实际档位、具体模型和推理级别待确认。[代码正确性与注释可读性分别签收](review-signed.md#b4-result)，同一[补注后版本](../../../../build/I01-D02-T03/B4/signed-inputs.json)的 `sourceId` 为 `33bf74584ae8109f1ec329a71f045977d71885edb214c1712b03a2955d7c64fb`。独立重编 11 组原输入，新增 3 组交错验证。OpenGL 和 Vulkan 共 3 个窗口、61 张截图，试用 11 窄栏、另存重开及 22 处两端画面对照通过。3 份 C++ 文件仅改注释。覆盖限制与回执见问题单。8.1 和 8.2 留给 A。

## 8. A · 最终验证、同步及归档

- [x] 8.1 A 核对双签与实际候选，缺签或产品、构建输入变化时保留现场交 B。匹配后保留原件及仅重定位链接的签收阅读副本。完成最终验证及 OpenSpec verify，在本文件记录实际调度、签收版本、CR 处置、覆盖、回执和限制。
- [x] 8.2 A 只同步已验证的两份规格增量，逐条复查并严格校验，避免重复合并。按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)归档，移动后核对工件、链接、活动列表与严格校验，追加结果，核对全部承接并更新迭代入口与 T 状态。全部成功才按模板复位问题单，失败保留现场。T04 另行调度，Git 由维护者提交。

<a id="a1"></a>
## A1 · 开发与自检

2026-12-28 · 维护者授权至待 B 首审。前置 [T02](../2026-12-28-complete-hierarchy-editing-and-transform-shortcuts/tasks.md#archive-result) 已归档，未合并其它 T。基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`，候选及直接消费者见[本轮问题单](review-signed.md#a1-inputs)。下文测试路径以 `build/I01-D02-T03/A1/` 为根。A 开发建议沿用 D02 的 M 档，建议 B 首审 X 档，实际调度待确认。

### 实现与验收对应

| 任务 | 检查与实测 |
|---|---|
| 1.1–1.2 | [对象字段](../../../../Editor/Panels/ObjectFields.cpp)按实际激活和移焦结算，区分短显示、编辑原文与精确值。[旧版输入](../../../../build/I01-D02-T03/A1/baseline-edit/typed.png)为 0.85，[点击金属度后](../../../../build/I01-D02-T03/A1/baseline-edit/switch.png)退回 0.239999995。新版选 `reference-02`，0.24 → 0.85 后直接转字段，金属度 0 → 0.36 后 Enter，两次撤销及重做顺序正确。`Color5` 的 G → Shift+Tab → R 保留 0.67、0.33，其它分量不变。另存的 X 为 -0.800000000000031，Y 旋转 10.5°，X 缩放 -0.58，重开保持 |
| 1.3 | [不完整数字](../../../../build/I01-D02-T03/A1/Color5/invalid.png)保留 `2-3` 并标明已接受 0.24，改成 0.81 成功。[聚光锥](../../../../build/I01-D02-T03/A1/Lamp5/cone.png)拒绝内锥 88°，原 15° 和外锥 25° 保留，修正 8° 后文件内为 0.13962634… 弧度。控件级另验非有限、溢出、下溢、超长、尾字符和舍入到 1 的越界宽值。单位区间沿同一解析入口，衰减色单独沿材质校验 |
| 2.1–2.2 | [共享历史](../../../../Editor/Commands/EditHistory.cpp)合并单实体预览。帧槽延后提取 0.81、0.71、0.61，下一次看到 0.61，取消恢复继承。聚光末次拒绝仍能撤销到手势首值。`Lamp5` 真实窗口按住灯强度从 96 到 116 lux，最小化恢复回到 96。另以 [EditorSession 受控输入](../../../../build/I01-D02-T03/A1/edges.cpp)检查同批失焦再恢复、同批零尺寸、持续暂停、换选择、Redo、重置按住后换对象和迟到 Enter。目标失效另查删除恢复与固定版本检查，核对隐藏、导入、采用候选的失效及等待分支 |
| 2.3 | [文档实跑](../../../../build/I01-D02-T03/A1/probe.cpp)在灯值 9 时开始保存，随后改到 10，完成仍为未保存。预览到 11 后开始 Open，冻结前恢复 10。取消打开保留 10，重新打开恢复文件中的 9，旧目标与历史失效。[架构说明](../../../../Docs/Architecture/Scene.md#edits)已同步 |
| 3.1 | [窄栏](../../../../build/I01-D02-T03/A1/Narrow5/switch.png)转字段后保留 0.85，重置为 0.24，撤销回到 0.85。深处改选灯再返回能看到正确标题和 ID。双槽同名夹具在 `entity-4` 输入 0.68 后切换至 [Primitive 1](../../../../build/I01-D02-T03/A1/Slot5/next.png) 显示其继承的 0.85，选择器仍可见。随后修改 `entity-16`，文件只在后者的槽 0 写入 0.35 |
| 3.2 | [选色](../../../../build/I01-D02-T03/A1/Color5/picked.png) sRGB 0.5，色块内部 RGB 字节均为 128，v1 线性三通道均为 0.21404114365577698，与独立逆变换差小于 0.000001，alpha 为 1。另查展开、拖动中 Esc、单次撤销重做。镜面红 1.5 提示 [显示限制](../../../../build/I01-D02-T03/A1/Layers5/mirror.png)，原样关闭未被限幅 |
| 3.3–3.4 | [清漆与薄膜](../../../../build/I01-D02-T03/A1/Layers5/delivery.png)显示实际受光组合和票据，MASK、受限 BLEND 提示和重置可达。体积、显式无限、色散 0、双面 false 另存保持。另验无效组合拒绝及源 IOR 0 禁止覆盖。无选择时环境和雾仍可用，Inspector 改 +1 EV 后 [View Settings](../../../../build/I01-D02-T03/A1/Globals5/settings.png) 读到 1，撤销回到 0。已更新[操作指南](../../../../Runtime/Runtime.md#object-fields) |
| 4.1–4.3 | [物理面板](../../../../Editor/Panels/PhysicalInspector.cpp)逐槽核对 17 个用途位置。独立采样器、UV 偏移、整槽清除、仅 UV1、无 UV、清漆法线无框架、图像用途、异步取消与被取代均查到实际记录。图像等待时只合入匹配源，保留采样修改和另一实例。[坏图](../../../../build/I01-D02-T03/A1/Image5/bad.png)在原位修正为红图，随后改灰图直接点 UV 选择器，Esc [只关下拉](../../../../build/I01-D02-T03/A1/Image5/afterTransfer.png)。保存重开仍为灰图，视口区域逐字节相同 |
| 5.1–5.2 | 按[复测说明](../../../../Docs/Build.md#scene-files)在两端执行拾取 → F → 改粗糙度和金属度 → 拖动、取消、重置与历史重放 → 调灯 → 另存重开。两份 v1 内容相同，方向灯 48 lux，球体覆盖 0.85 和 0.36，未改实例不含新增覆盖。保存时选灯，重开后改选球体，因此比较无遮挡受光区，并确认重开后 Undo 不再修改场景 |

### 实跑与复查

- Windows x64、VS 2022、MSVC 19.44、SDK 10.0.26100.0、Release 静态 CRT。按[安装入口](../../../../Docs/Build.md#runtime-install)在 `out` 隔离配置，构建 `Physara` 并安装到 `before` 和 `candidate`。最终 [构建](../../../../build/I01-D02-T03/A1/build5.log)与[安装](../../../../build/I01-D02-T03/A1/install-candidate.log)成功。产品不依赖临时脚本、夹具或额外测试目标。安装集 438 份，除程序和随包指南外与基线逐字节相同。
- [编译入口](../../../../build/I01-D02-T03/A1/compile.ps1)以本轮库运行 [probe](../../../../build/I01-D02-T03/A1/probe.log) 与 [edges](../../../../build/I01-D02-T03/A1/edges.log)。前者本次 154 次检查，含文件轮询，次数依完成时序变化。后者 27 次。受控输入不作原生画面证明。模型、纹理和覆盖夹具见 `fixtures.py`、`layers.py` 和 `probe.cpp`。换源与卸载继续由资产模块负责。
- [窗口脚本](../../../../build/I01-D02-T03/A1/native.py)及 `win.py` 只在隔离副本操作。[GL5](../../../../build/I01-D02-T03/A1/GL5/actions.json) 与 [VK5](../../../../build/I01-D02-T03/A1/VK5/actions.json) 运行相同主路径，另有表内 7 个 OpenGL 专项目录。9 个候选窗口及 1 个基线窗口均退出 0，共 120 张截图。首轮窄栏坐标命中标签，已按实际控件重跑。初版 Esc 误折叠贴图组与角度提示长尾数已修正，以上使用最终候选结果。
- [画面对照](../../../../build/I01-D02-T03/A1/observations.json)记录 1280×720 客户区内从 (250,131) 开始的 602×556 视口。相同后端两步撤销、重做、取消和恢复各自回到对应画面。拖动中已出现不同的受光结果。两端 19 个对应检查点逐通道最大差 1 个 8 位码值。重开前后另比 (592,444) 起 50×50 的受光区。固定输入另取 [OpenGL](../../../../build/I01-D02-T03/A1/sample-opengl.json) 和 [Vulkan](../../../../build/I01-D02-T03/A1/sample-vulkan.json) 各 3 帧，设备均为 RTX 4080 Laptop GPU，未回退，覆盖三个帧槽，结果 ready 并正常退出。固定输入只核对程序、设备、画布和提交，不推断交互性能。
- 复查运行 `python -X utf8 -B build/I01-D02-T03/A1/check.py`。逐项检查 [A1 输入](../../../../build/I01-D02-T03/A1/inputs.json) 与 [657 份回执及相关输入](../../../../build/I01-D02-T03/A1/evidence.json)。本轮没有直接复用旧任务的二进制或通过结论。实际窗口限 100% 缩放、单机 Release。未重跑其它设备、跨屏、Debug 或所有材质与路径组合。特殊组合、同批事件和资源竞态按风险选代表输入或定向核对分支，未做全面故障注入。
- 5.3 已登记 A1 候选。单项及全量 OpenSpec 严格校验 1/1、58/58。暂存与未暂存差异检查、未跟踪文本检查通过，11 份文档的 397 条本地链接（含 183 条锚点引用）无断链。候选核验从仓库根复跑通过。1.1–5.3 由 A 勾选，6.1 起留给后续独立会话，A1 当时待 B 首审。

<a id="a2"></a>
## A2 · 7.1 整改自检

2026-12-28 · [首审](review-signed.md#b1)的七项均成立。逐项处理、复测依据与限制留在[原问题单](review-signed.md#问题与整改)。[A2 交接](review-signed.md#a2-inputs)按原基准登记，7.2 和 7.3 仍由 B 负责。维护者调度复核前不进入收尾。未改变 T 范围或已采纳规格。

- **输入和手势**　[CR-001](review-signed.md#cr-001) 将文字确认与色板预览按序分开。[CR-002](review-signed.md#cr-002) 在首样之前保留手势资格。[CR-003](review-signed.md#cr-003) 拒绝不能完整插入的剪贴板原文。加测发现 Tab 到重置按钮只获焦点，不会激活，已补上显式键盘移焦，确认原框且不会执行重置。
- **目标和值**　[CR-004](review-signed.md#cr-004) 在相邻轴之间传递和实际四元数匹配的角度。[CR-005](review-signed.md#cr-005) 只比较按下时的目标字段，整槽另查待发请求。[CR-006](review-signed.md#cr-006) 区分主动输入零和度转弧度时下溢。[CR-007](review-signed.md#cr-007) 允许在 Unlit 实例上逐项查看和重置非活动覆盖。已同步[随包操作说明](../../../../Runtime/Runtime.md#object-fields)。

### 本次实跑

路径以 `build/I01-D02-T03/A2/` 为根。[配置](../../../../build/I01-D02-T03/A2/configure.log)为 VS 2022 x64、MSVC 19.44、SDK 10.0.26100.0、Release 静态 CRT。隔离构建 Physara，分别安装到干净的 `package` 和可写的 `candidate`。按[清单](../../../../build/I01-D02-T03/A2/inputs.json)核对产品及构建输入。复查运行 `python -X utf8 -B build/I01-D02-T03/A2/check.py`，补注后复算历史证据用 `--receipts`。本次 [1,088 份回执及相关输入](../../../../build/I01-D02-T03/A2/evidence.json)清单 SHA-256 为 `e30926f58a87339a14357bccf1cdd9fde6cde3c8ac83e35c824f2554d19b0f3a`。

- [会话](../../../../build/I01-D02-T03/A2/session.cpp)及[来源](../../../../build/I01-D02-T03/A2/resource.cpp)在 B1 复现基础上改用本轮库，断言真实字段、版本、覆盖、重放、待发及发布。[控件](../../../../build/I01-D02-T03/A2/controls.cpp)另查先画色板的反向移焦、Shift+Insert、剪贴板回调恢复和更换待发图像后的旧释放。复跑 A1 的 [probe](../../../../build/I01-D02-T03/A2/probeFinal.log) 与 [edges](../../../../build/I01-D02-T03/A2/edgesFinal.log)。早期只向 ImGui 注入 Esc，未经过会话读取的宿主事件。正式回放补入 Press 和 Release，另以真实窗口取消核对。
- [选色](../../../../build/I01-D02-T03/A2/PickerFinal/actions.json)、[旋转换轴](../../../../build/I01-D02-T03/A2/RotFinal/actions.json)、[重置与聚光灯](../../../../build/I01-D02-T03/A2/RecoverFinal/actions.json)在正式窗口分别核对撤销、重做、另存与重开，三组保存前后视口各自逐字节相同。旋转重开姿态为 (34.5, 27, 0)°，按四元数反算有浮点尾差。Unlit 已保存的三项受光覆盖中仅清除金属度，保留另两项和未使用的 MASK 阈值。
- [OpenGL](../../../../build/I01-D02-T03/A2/GLMain/actions.json) 与 [Vulkan](../../../../build/I01-D02-T03/A2/VKFinal/actions.json) 重走拾取、聚焦、粗糙度转金属度、拖动、Esc、重置、调灯、撤销重做与重开。共同路径保存内容相同。沿 A1 坐标核对 602×556 视口，[19 个对应检查点](../../../../build/I01-D02-T03/A2/observations.json)的最大差为 1 个 8 位码值。五个正式窗口均退出 0。此前有启动或拾取前失焦，驱动停止输入，未计入通过结果。另两端各 3 帧固定采样确认程序、设备和提交。
- [复查与限制](review-signed.md#a2-checks)区分实际窗口、受控输入和前轮回执。A1 的 657 份及 B1 的 68 份仅作原记录核对。当前测试单机 96 DPI，剪贴板使用进程内回调。未重做原生系统剪贴板、跨屏 DPI、其它设备、Debug 或全部材质和资源时序。建议 B 复核 X 档，实际配置由 B 登记。
- 本 change 与全量 OpenSpec 严格校验分别通过 1/1、58/58。暂存和未暂存差异检查、未跟踪文本检查通过。核对 11 份文档的 594 条本地链接与其中 217 条锚点引用，无断链。除 A 栏外，问题描述、B1 历史、复核框及签收结论保留。

<a id="a3"></a>
## A3 · 7.1 追加整改自检

2026-12-28 · [B2 退回](review-signed.md#b2)后沿 [CR-005](review-signed.md#cr-005) 处理跨布局失效，按 [CR-008](review-signed.md#cr-008) 处理本地旋转下溢。均成立。详细差异、候选与限制见 [A3 交接](review-signed.md#a3-inputs)。六项已通过的 B2 结论保留，7.2 和 7.3 仍待 B 独立复核，未签收。

- **原操作资格**　[对象输入](../../../../Editor/Panels/ObjectFields.cpp)保存字段的读取方式与起始值。逐笔观察原目标，覆盖缺席和显式同值分开比较。离散操作也核对按下、展开和释放。来源申请使用会话内单独的操作号，加载仍以资产服务请求为准。既有有效输入的确认、取消和历史规则保持不变。
- **单位转换**　旋转的非零度数若经弧度和半角变为零，在原轴拒绝。检查只针对本次修改的轴，原样聚焦不回写四元数。[受控回放](../../../../build/I01-D02-T03/A3/cyclesFinal.log)核对 12 组正负输入与移焦，另查原样查看、显式零、正负小角度、修正和重做。微小角度与零在本次设备的视口分辨率下看不出区别，另核对四元数与读数。
- **构建与复查**　`build/I01-D02-T03/A3/` 内单独配置 VS 2022 x64，MSVC 19.44，SDK 10.0.26100.0，Release 静态 CRT。构建 Physara，安装到 `package` 和 `candidate`，夹具只放可写副本。仓库根运行 `python -X utf8 -B build/I01-D02-T03/A3/check.py`。核对 [2,037 份产品与构建输入](../../../../build/I01-D02-T03/A3/inputs.json)、[1,096 份回执及相关输入](../../../../build/I01-D02-T03/A3/evidence.json)和原 B2 证据。回执清单 SHA-256 为 `d16e0d96d1a5d25c5ffce7a087d9480258b5fe79139d3d725c83f643659b1bbc`。补注后历史材料用 `--receipts` 复算。
- **受控输入**　[cycles](../../../../build/I01-D02-T03/A3/cycles.cpp)、[targets](../../../../build/I01-D02-T03/A3/targets.cpp)和 [held](../../../../build/I01-D02-T03/A3/held.cpp)从 B2 步骤补充断言，整槽按新控件接口绑定实际稀疏槽和来源操作号，仍要求两次资产请求相同。[neighbors](../../../../build/I01-D02-T03/A3/neighbors.cpp)另查普通保存、同批重放、分量合并和弹层中断。复跑 more、session、edges、probe、resource，共 9 组通过。剪贴板走进程内回调，未用真实系统剪贴板。
- **实际窗口**　[极小角度](../../../../build/I01-D02-T03/A3/TinyA/actions.json)、[换轴](../../../../build/I01-D02-T03/A3/AxisA/actions.json)、[选色](../../../../build/I01-D02-T03/A3/ColorsA/actions.json)、[Unlit 与锥角](../../../../build/I01-D02-T03/A3/UnlitA/actions.json)、[贴图与采样](../../../../build/I01-D02-T03/A3/TextureA/actions.json)共 79 张截图。五组分别对照 v1 文件与重开后的 602×556 视口。双端固定采样各 3 帧均 ready，无回退。[覆盖边界与复核入口](review-signed.md#a3-checks)区分本次实跑和前轮材料。建议复核 X 档，实际配置由 B 登记。
- **交接核对**　单项和全量 OpenSpec 严格校验通过 1/1、58/58。暂存、未暂存差异与未跟踪文本检查通过。核对 11 份文档的 741 条本地链接，含 238 条锚点引用，无断链。问题单中 B1、B2 历史、原问题描述、复核勾选与签收栏保持不变。

<a id="a4"></a>
## A4 · 7.1 追加整改自检

2026-12-28 · [B3 退回](review-signed.md#b3)后复查，两项均成立。保留此前七项通过结论，原 7.1 继续有效。详见 [A4 候选与差异](review-signed.md#a4-inputs)。建议 B 用 X 档核对跨字段移焦、两步历史及条件短暂失效，实际配置由 B 登记。7.2、7.3 与收尾仍待调度。

- **[CR-005](review-signed.md#cr-005)**　显示和逐笔检查共用表面入口条件。按住的 BLEND 还要检查该选项是否持续可用。分别在有、无中间布局时复跑 [MASK 阈值](../../../../build/I01-D02-T03/A4/qualifyFinal.log)与 [UV 偏移](../../../../build/I01-D02-T03/A4/uvFinal.log)，过期操作不改变版本，保留原重做。另查[组件和选项](../../../../build/I01-D02-T03/A4/conditionsFinal.log)、普通保存、相邻采样与恢复后的新操作。
- **[CR-009](review-signed.md#cr-009)**　按下另一字段重置时确认原框，释放时才判断能否重置。按下后移出只保留原框的确认。自身或整槽重置直接取代相应草稿。[正反向与键盘对照](../../../../build/I01-D02-T03/A4/transferFinal.log)、[取消与纠错](../../../../build/I01-D02-T03/A4/resetFinal.log)、[整槽重置](../../../../build/I01-D02-T03/A4/slotresetFinal.log)通过。
- **复查与限制**　VS 2022 x64、MSVC 19.44、SDK 10.0.26100.0、Release 静态 CRT。复跑 17 组受控输入和 OpenGL、Vulkan 共 6 个实窗，82 张截图。两方向各撤销、重做两次，另存重开后只保留输入的 0.68 覆盖。固定 alpha 0.5，[阈值 0.42](../../../../build/I01-D02-T03/A4/Mask/expanded.png)时球体可见，[确认 0.61](../../../../build/I01-D02-T03/A4/Mask/reset.png)后消失，[恢复继承 0.5](../../../../build/I01-D02-T03/A4/Mask/own.png)后重新可见。透明剔除时金属度变更不反映画面差异，另核对字段与文件。两次布局之间的编辑与重放由受控会话验证。[复查入口和覆盖限制](review-signed.md#a4-checks)。
- **证据**　仓库根执行 `python -X utf8 -B build/I01-D02-T03/A4/check.py`。核对 2,037 份产品与构建输入、438 份安装文件、[1,139 份回执及相关输入](../../../../build/I01-D02-T03/A4/evidence.json)与 87 份 B3 证据。A4 清单 evidence.json 的 SHA-256 为 `a3374b10bfd666537c0003b1592f08275944fe1e4a73d64aec8d2cae18b5b94d`。
- **交接核对**　OpenSpec 单项和全量严格校验通过 1/1、58/58。暂存、未暂存差异及未跟踪文本检查通过。11 份文档共 886 条本地链接，含 265 条锚点引用，无断链。比对 B3 原件，保留 B 的问题描述、补注、勾选和双项结论。只补勾 CR-009 的 A 项，任务仍为 19/23。

<a id="final-verify"></a>
## A · 最终验证与 OpenSpec verify

2026-12-29 · `I01-D02-T03` 由 `improve-object-inspector-editing` 独立承接，含[试用 11](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)。前置 T02 已归档。维护者分别调度 Agent-A 提案、开发和三轮整改、Agent-B 首审与三轮复核，B4 双签后授权 A 收尾。A 开发建议为 M，A 对 B 的复核建议为 X，双方会话实际模型、档位和推理级别未确认。前文与签收单中的待办指对应轮次。

### 签收与输入

- [B4 对代码正确性和注释可读性分别签收](review-signed.md#b4-result)，9 项均通过，无撤回。B2 通过 CR-001 文字转选色、002 首样拒绝时的手势、003 粘贴、004 旋转换轴、006 锥角、007 非活动覆盖，B3 通过 008 旋转下溢，B4 通过 005 过期操作和 009 跨字段重置并回归其余七项。逐项见[问题与整改](review-signed.md#问题与整改)。
- 分支 `v2.0`，基准 `113e57a3e1ea4823739e54235c3d944718bf2ec8`。收尾前暂存 0、未暂存 19、未跟踪 8，含两个对象控件文件和六份 change 工件。按[签收清单](../../../../build/I01-D02-T03/final-verify/signed.json)从工作树独立复算 2,037 份原始输入，无出入。签收 `sourceId` 为 `33bf74584ae8109f1ec329a71f045977d71885edb214c1712b03a2955d7c64fb`，清单 SHA-256 为 `33cc1974b4668ca364cd2cfeb8942c2282b5663b5216c0d2e935e697bf17d45d`。
- [问题单原件](../../../../build/I01-D02-T03/final-verify/CodeReview.signed.md)保留原始字节和签收时链接，共 86,697 字节，SHA-256 为 `96d4df0d02536abb16e92d527b40581595bc2cc0b9b0f90a3ff4b319327b907f`。[阅读副本](review-signed.md#handoff)由原件只重定位相对链接。[收尾前清单](../../../../build/I01-D02-T03/final-verify/baseline.json)对应 `before/` 下 32 份副本，含源文件、文档、主规格与复位模板。

### 最终实跑与复用

- A4 至 B4 的差异只涉及三份 C++ 注释。核对[差异](../../../../build/I01-D02-T03/B4/annotations.diff)、指令、续行和去注释后的内容。核实 A4 的 VS 2022 x64 Release 静态 CRT 产物、库、安装包 438 份、操作资源与设备回执，复用程序 `ba917301b3f92697f0860b8c9a436ff56df31e20b9126239a211bc2bf6c511ce`，未另建产品。复算 [A4](../../../../build/I01-D02-T03/final-verify/a4.log) 的 1,139 份记录、[B4](../../../../build/I01-D02-T03/final-verify/audit.log) 的 106 份记录与[窄栏](../../../../build/I01-D02-T03/final-verify/panel.log)的 25 份记录。A1 至 A3 的 657、1,088、1,096 份按各自原版本复算，保留为历史依据。
- 本轮隔离副本实跑 [OpenGL](../../../../build/I01-D02-T03/final-verify/GL/actions.json) 与 [Vulkan](../../../../build/I01-D02-T03/final-verify/VK/actions.json)。默认曝光、Physical Lighting / Forward、1280×720、96 DPI，各 23 张截图，均退出 0。拾取并聚焦 `reference-02`，粗糙度从 0.24 改至 [0.85 后直点金属度](../../../../build/I01-D02-T03/final-verify/GL/switch.png)，金属度确认 0.36。两次撤销重做分明。核对[释放前预览](../../../../build/I01-D02-T03/final-verify/GL/preview.png)、末值、Esc、重做、[重置到继承](../../../../build/I01-D02-T03/final-verify/VK/reset.png)和撤销。方向灯改至 48 lux，再另存重开。两份 v1 文件逐字节相同，仅目标实体槽 0 增加上述两项覆盖，重开后旧 Undo 无效。
- [19 个对照点](../../../../build/I01-D02-T03/final-verify/observations.json)取客户区 (250,131) 起 602×556 视口，两端逐通道最大差为 1 个 8 位码值。保存时选灯、重开时选球，叠加不同，各端另比 (592,444) 起 50×50 受光区，逐字节相同。窄栏 0.85 移焦、重置、滚动和换对象复用 [B4 试用 11](review-signed.md#b4) 同一程序的 19 张图与 v1，无旧草稿或错位。未将提示框覆盖算作球体差异。
- 本轮另跑 [gate](../../../../build/I01-D02-T03/final-verify/gate.log)、[scope](../../../../build/I01-D02-T03/final-verify/scope.log)、[overlap](../../../../build/I01-D02-T03/final-verify/overlap.log)，程序与输出分别和 B4 一致。在实际衰减色 R 框[补测](../../../../build/I01-D02-T03/final-verify/attenuation.cpp) `1.000000001`，保留原稿、0.625、记录与版本。改为 1 后只改该通道，G/B、显式零和无限距离不变，[13 次检查通过](../../../../build/I01-D02-T03/final-verify/attenuation.log)，两次撤销与重做未影响同源另一实例。
- 仓库根运行 `python -X utf8 -B build/I01-D02-T03/final-verify/gate.py` 复核签收输入，运行同目录 `check.py` 复算窗口和交错输入的 [552 份回执及相关输入](../../../../build/I01-D02-T03/final-verify/receipts.json)。衰减色另用同目录 `compile.ps1 attenuation` 连接已核对的 A4 Release 库，从收尾目录运行 `./attenuation.exe stage/bin/Release`。测试、夹具和回执仅存本机 `build/`。复测路线见[构建说明](../../../../Docs/Build.md#scene-files)和[对象操作指南](../../../../Runtime/Runtime.md#object-fields)。

### OpenSpec verify 结论

按[状态](../../../../build/I01-D02-T03/final-verify/status-context.json)和[实施清单](../../../../build/I01-D02-T03/final-verify/apply-context.json)核对本地 `spec-driven` change。提案、设计、两份增量及任务齐全。核对所有新增要求与 19 个场景，无移除或改名。证据按场景归并，行号对应 B4 签收源码。

| 要求与场景数 | 实现和直接消费者 | 核验依据 |
|---|---|---|
| [对象与当前表面](specs/editor-session-input/spec.md) · 2 | `Workspace.cpp:1979–2029`、`ScenePanels.cpp:41–81`、`PhysicalInspector.cpp:1218–1265`、`ObjectFields.cpp:176–225,434–469` | B4 窄栏重置和换对象，A1 Slot5 的双槽同名实例，A4 probe 的实例与采样隔离 |
| 主动转字段 · 3 | `ObjectFields.cpp:227–329,350–386,574–767`、`EditorSession.cpp:386–450,1431–1440` | 双端直点、反向与键盘移焦、拒因与就地修正见 [A4](#a4) 和 B4 overlap |
| 旧输入退役 · 2 | `ObjectFields.cpp:22–174,388–480`、`EditorSession.cpp:192–198,279–290,604–683,1038–1154` | A4 edges、cycles、held 复验失焦、零尺寸、替换和迟到释放，B4 gate 核对同批恢复 |
| [精度与覆盖](specs/editor-domain-edits/spec.md) · 3 | `ObjectFields.cpp:649–811,963–1019`、`ScenePanels.cpp:41–81`、`PhysicalInspector.cpp:140–248` | A4 neighbors、targets、precision 和 probe 覆盖分量、原样查看、显式值与回放，另实测衰减色边界、B4 scope |
| 单次预览与历史 · 3 | `EditHistory.cpp:61–166,393–452`、`PhysicalEdits.cpp:160–270`、`EditorSession.cpp:400–452` | 继承首值、拖回和重做用 A4 probe，拒绝末样、手势期间发布与取消用 session、more 及双端实窗 |
| 颜色域 · 2 | `ObjectFields.cpp:813–923`、`PhysicalInspector.cpp:166–224,959–1014` 到既有 UI 合成和文件写出 | A4 Controls 的 sRGB 0.5 对应线性 0.21404114，alpha 0.37 单独重放。镜面 1.5 用 A1 Layers5 和现有数值域复查，灯强度独立 |
| 分组、槽与来源 · 4 | `PhysicalInspector.cpp:258–300,433–603,783–958`、`ObjectFields.cpp:1020` 起，`PhysicalEdits.cpp:303–484` | A4 adjacent、probe、resource、Texture 及 B4 gate、scope 核对受限组合、继承采样、换对象、失败重试与迟到结果 |

**完整性**　初查 21/23，未勾的 8.1、8.2 是本次收尾自身。完成验证后勾 8.1，余下 8.2 依赖移动后的工件和链接核验，按顺序留到归档后勾选。没有未完成的产品或 B 验收任务。

**正确性与一致性**　7/7 条要求、19/19 个场景均有实现与验证依据。按[设计](design.md#layout)的五项决定核对，面板交付字段意图，封存后按原目标校验，Scene 和 View 保有创作值与请求，沿用单手势历史、稀疏覆盖、来源发布与 v1 文件。C++ 布局、命名、注释和构建接入沿用现有模式，未引入运行时依赖或正式测试目标。除按序执行的收尾项，无未决缺陷、设计偏差或需追补的规格场景。

**限制**　实际窗口限本机 RTX 4080 Laptop、Release、100% 缩放。失焦、同批重放和粘贴边界含受控事件及进程内回调，不据此推断系统剪贴板、跨屏 DPI 或所有原生快捷键。未复跑 Debug、其它设备、全部材质组合与异步时序。未测性能，不替代 T04、T05 或 D02 整体验收。

<a id="spec-sync"></a>
### 主规格同步 · 2026-12-29

[按变更工件逐条比较](../../../../build/I01-D02-T03/final-verify/specs-before.json)，两份增量都只有新增项，原主规格中尚无这 7 条要求。按当前规格规则分别追加，无删除、改名或修改已有条款。复查每条正文、所有场景、原始文件前缀及标题唯一性，结果见[对照记录](../../../../build/I01-D02-T03/final-verify/specs-check.json)。

| 主规格 | 原要求 / 场景 | 新增 | 同步后 |
|---|---|---|---|
| [editor-domain-edits](../../../specs/editor-domain-edits/spec.md) | 27 / 88 | 4 / 12 | 31 / 100 |
| [editor-session-input](../../../specs/editor-session-input/spec.md) | 20 / 61 | 3 / 7 | 23 / 68 |

再次比对待同步项为 0，`openspec validate --specs --strict` 通过 57/57。[任务核对](../../../../build/I01-D02-T03/final-verify/verify-tracking.json)只余 8.2，按维护者指定的归档顺序执行，移动时不再合并主规格。

<a id="archive-result"></a>
### 归档结果 · 2026-12-29

`openspec archive improve-object-inspector-editing --skip-specs --yes --json` 已归档至 `openspec/changes/archive/2026-12-29-improve-object-inspector-editing/`。[归档回执](../../../../build/I01-D02-T03/final-verify/archive.json)确认原目录移出且未重复更新规格。比对[移动前](../../../../build/I01-D02-T03/final-verify/before-move.json)和[移动后](../../../../build/I01-D02-T03/final-verify/after-move.json)清单，元数据、提案、设计、任务、两份增量及签收阅读副本均逐字节一致。随后只重定位相对链接并更新收尾记录。[签收阅读副本](review-signed.md#b4-result)由问题单原件直接重算一致，归档路径下 SHA-256 为 `68ae4e9a03c6e8b89a715f12225929a88da7731f1c3e55eff7892999f7963891`。

**承接关系**　[I01-D02-T03](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t03) 和试用 11 由本 change 完整承接，无并行或待补 change。前置 T02 已归档，接续项 [I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04) 可由维护者在提交后另行指定，T05 依赖 T04。全局分页、曝光归并与逐灯阴影说明仍属 T04，图形诊断属 T05。D02 未到整体验收，I01 继续保留在活动计划。

**后续复查**　试用 11 结果供 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 在届时的最终候选上复查。I02 仍依赖 I01-D02 整体验收。维护者负责 Git 提交，未启动下一项。

**完成**　OpenSpec verify 已闭合 23/23 项任务、7/7 条要求、19/19 个场景，无遗留发现。移动前单项和全量严格校验分别通过 1/1 和 58/58。移动后[活动列表](../../../../build/I01-D02-T03/final-verify/list-after-move.json)为空，[全量严格校验](../../../../build/I01-D02-T03/final-verify/strict-after.log)通过 57/57。两份主规格与同步结果同字节，原件和阅读副本按各自路径核对一致。归档工件、迭代入口、链接和工作树检查通过后才按模板复位问题单。
