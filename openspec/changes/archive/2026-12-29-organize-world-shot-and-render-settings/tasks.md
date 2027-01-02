# Tasks

[I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04) · [试用 12、17](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks) · [提案](proposal.md) · [设计](design.md) · [输入](specs/editor-session-input/spec.md) · [领域](specs/editor-domain-edits/spec.md) · [诊断](specs/editor-diagnostics/spec.md) · [统计](specs/render-frame-statistics/spec.md)

2026-12-29 · **[A2 整改自检](#a2)后，[B2 已双签](#b2)，[A 已完成最终验证](#final-verify)并[同步归档](#archive-result)。** 前置 [I01-D02-T03](../2026-12-29-improve-object-inspector-editing/tasks.md#archive-result) 已归档并提交。提案起点 `v2.0@5eece5eb148637d25fecaa1103a7b14dd22825f1`，工作区原先干净。本 change 独立承接 T04。只由责任会话在得到对应证据后勾选。[A1 结果](#a1)和[候选](review-signed.md#handoff)已登记。[B1 首审](review-signed.md#b1-result)未签收。

可复用[参考输入](../../../../Assets/Scenes/ForwardReference.scene.json)、[对象页操作](../2026-12-29-improve-object-inspector-editing/tasks.md#final-verify)、[原有安装检查](../../../../Docs/Build.md#scene-files)及[阴影准入边界](../../../specs/shadow-planning/spec.md)。旧回执不能证明新页、层映射或交互。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)记录实际命令、配置、产品与输入身份、设备、回执、复用条件及缺口。测试与临时材料只放在 `build/I01-D02-T04/`，不接入正式产品。前五组由 A 执行，本轮不代签或归档。

## 1. A · 属性页定位与输入归属

- [x] 1.1 保留两窗口身份，建立四页导航和显式跳转。比较改前与改后默认、窄栏和已有分离停靠布局，检查隐藏重开、重复跳转、专注恢复、Ctrl+Shift+I 及重启。切页不需要搬动面板，无选择仍可达全局页，视口和文档历史保持。
- [x] 1.2 隔离各页的焦点、滚动和未确认输入。交错验证迟到拾取、异步长消息、阴影菜单、失焦、冻结与换文档。有效全局输入保持位置，失效后的旧释放和 Enter 不改替代目标。回查对象粗糙度转字段及拖动中切页，分别只确认一次或取消。
- [x] 1.3 更新[工作区说明](../../../../Runtime/Runtime.md#view)与[对象页说明](../../../../Runtime/Runtime.md#object-fields)。按文从选灯到全局页再回对象，核对名称、ID、单位和入口，确认没有第二组全局字段。

## 2. A · World 与 Shot 的编辑和反馈

- [x] 2.1 将环境、雾介质和相应来源操作移入 World，保留对象贴图的状态、取消和原目标。验证相对或绝对标定、旋转、倍率、只关天空、最后一个用途禁用及移除重放。用失败路径和切页后的候选取消或取代检查迟到结果不新增历史、不写其它目标。
- [x] 2.2 无 EXR 时添加和编辑介质，从 Render 请求 Analytic，移除再撤销。核对高度、消光、衰减、雾程和散射颜色域，分清无介质、零密度与有效画面。两页定位互通，Scene 与 View 各有自己的历史项。
- [x] 2.3 合并曝光到 Shot，区分选中相机和当前来源。用参考正交、同名透视及导航切换，核对固定视角、等效焦距、mm 与 m、曝光和对焦。检查只读原因、导航恢复、删除活动相机及撤销后的引用和画面，选择本身不能切相机。
- [x] 2.4 从 Inspector 跳转并提交 +1 EV，按原镜头核对 EV100 不变、预曝光翻倍，撤销重做各一次。用零快门、非法尾缀、同值及 Open 冻结验证只报告相应原因，合法请求和历史保持。更新[相机与环境指南](../../../../Runtime/Runtime.md#edit)，按文复查进入路径及单位。

## 3. A · Render 请求与画面对照

- [x] 3.1 按设计四组安置现有控件和当前相机说明。核对六种预览、三条路径、比例、色散质量、阴影、AO、SSR、雾、景深、Bloom、AA 和调色均可达。保留视口预览共用动作、调色重置、缩放手势与效果原有字段和限制。窄栏检查点击与键盘命中、禁用原因及恢复操作。
- [x] 3.2 分列请求、准备、接受及实际采样状态。让新路径等待或拒绝而原路径继续交付，另查同尺寸新请求后旧图回退与恢复。对照相机、环境、模式、配置与票据。首帧无确认、占位、测试图、另一 View 及失败前缀均不能确认新请求。
- [x] 3.3 在正交下请求景深及 High SSR，再切入满足条件的透视物理受光。核对正交旁路、景深对焦限制、反射建史与实际追踪。用非中性调色和 AA 进入诊断再返回，对照实际尺寸、AA None、调色旁路及原请求恢复。抽查 AO 与 Bloom 的实际档位、工作量或中性原因，更新并复走[画面设置](../../../../Runtime/Runtime.md#view)。

## 4. A · 逐灯阴影与接触依赖

- [x] 4.1 为单灯和 Render 可见行提供同源有界明细。在灯数超过一屏且有同名灯的场景切换相机和画幅，隐藏、裁剪、删除灯并复用槽位。检查上一轮的结果不会落到另一盏灯，缺失、未入可见集、额外方向光与实际拒因可分。折叠或关闭后无相应新增明细，不引入额外阴影工作或等待。
- [x] 4.2 分别关联逻辑区域和已接受受光查询。移除已分配的中间聚光组，核对剩余逻辑地址、含空位跨度、实际紧排六面及再分配代。用诊断、失败或安全 UI、其它 View 与随后无查询的正常帧核对接受边界。采样身份只来自对应受光票据。
- [x] 4.3 接入逐灯层、边长、逻辑字节、有效上限与组拒因。参考三灯均有覆盖时，在设备支持下以 32 MiB 比较 Hard 1024 的 4 + 1 层和 PCF 512 的 4 + 1 + 6 层。核对点光被拒时仍有直接贡献，能从界面读出需六层而仅余三层。另用 4 MiB、请求 1024 的四级主灯确认降到 512 时请求不变。
- [x] 4.4 以普通阴影关、接触 High 起步，再开启 PCF 512、切级联和局部灯诊断、退出并关普通阴影。对照灯、过滤、各面、追踪栅格、步数上限 16、工作量及票据。检查诊断失去分配回到基础画面，接触中性及其恢复均不串灯。对照普通受光与诊断的实际遮挡和可见差异。
- [x] 4.5 在[随包指南](../../../../Runtime/Runtime.md#view)标明实际入口、逐灯读法、预算退路和接触依赖。重开 v1 副本查接触档位可保存，普通阴影仍是会话请求。明确试用 17 的跨会话联动由 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)承接。

## 5. A · 联合自检与交审

- [x] 5.1 按[构建与安装说明](../../../../Docs/Build.md#runtime-install)核对受影响目标及 Release 产品。在独立可写安装副本上用 OpenGL、Vulkan 可见窗口复走试用 12。默认工作区选灯 96 → 48 lux、Shot 补偿 0 → +2 EV、World 只关天空，逐步对照同尺度画面、受光面、背景、原灯名、预曝光四倍和接受用途。逐次撤销重做，另存重开比对字段和实际结果。核对 T03 对象操作仍可衔接。
- [x] 5.2 两端按更新后指南复走 4.3 和 4.4 的三灯主线，至少一组收窄右栏。固定非目标变量，记录相机、有效画幅、曝光、输入、票据及原生画面，交叉核对可见反馈与真实消费者。区分本轮实跑、匹配复用、未覆盖和不适用，缺少必要证据保持待验收。
- [x] 5.3 复查差异、链接和 OpenSpec 严格校验，更新迭代入口及 T 状态。在[唯一问题单](review-signed.md#handoff)登记基准、候选、相关暂存与未暂存差异、未跟踪输入、直接消费者、检查入口、证据、限制及[B 建议档位](../../../../Docs/Iteration/AgentModels.md#review-tier)、模型与理由。附填好的 04 提示词，停在待 B 首审。

## 6. B · 独立首审与注释

- [x] 6.1 B 按[审查规则](../../../../.agents/skills/physara-review/SKILL.md)核对实际候选与证据，记录实际配置，未知写待确认。独立检查输入交接、合法但未生效的请求、异步回执和跨视图误认、逻辑层与实际层、接触退路及指南。按 CR 编号记录复现、依据、影响和验证方法，或无发现结论及覆盖限制。
- [x] 6.2 B 通读涉及的完整第一方文件，按[注释要求](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)核对职责、单位、身份、寿命和失败状态，补写必要说明。登记各文件覆盖、注释差异及宏、续行和指令核对结果，行为问题交 A。

2026-12-29 · Agent-B（Codex，具体型号、档位与推理级别待确认）完成 [B1 候选核对](review-signed.md#b1)、[受控输入、统计与双后端实窗检查](review-signed.md#b1-checks)及注释 L0。记录 [CR-001 至 CR-007](review-signed.md#问题与整改)，其中 P1 两项、P2 五项。代码与注释均待整改后复核。

## 7. A 整改与 B 复核

- [x] 7.1 A 保留 B 注释和历史证据，按原 CR 判断并修正，重放反例与受影响回归。无需修改时写依据，疑似误报交 B。更新候选、检查结果、限制和复核档位建议。无发现也说明依据并交 B 复核。
- [x] 7.2 B 登记复核调度与实际候选，复核全部未关闭项、周边回归与新增差异。未通过按原编号退回，有据误报由 B 撤回。问题闭合且证据充分后签收代码正确性，注明版本、范围与限制。
- [x] 7.3 B 对同一候选复核整改涉及的完整文件和消费者，补齐并核对注释覆盖，单独签收注释可读性，确认两项签收版本一致。

<a id="b2"></a>
2026-12-29 · 维护者调度 Agent-B 复核，Codex（基于 GPT-6），实际档位、具体型号及推理级别待确认。[A2 输入与 B2 最终版本](review-signed.md#b2-inputs)已核对。CR-001 至 CR-007 全部通过，未撤回，无新增正式问题。[六项受控程序和双后端实窗](review-signed.md#b2-checks)复验跨布局失效、原文粘贴、异步来源、逐灯可见性及绑定、容量限制和历史配置。仅在本机 RTX 4080 Laptop、96 DPI 验证，未注入 GPU 故障或双 View 竞争，不评估性能。

[代码正确性和注释可读性分别签收](review-signed.md#b2-result)，共同产品摘要 `a349b3091ea26e1cb655d71dc75a7b40d2113d578ed115c8a451c1bd5c2f7970`。[注释核对](review-signed.md#b2-coverage)覆盖 A2 整改及直接消费者。相对已实跑的 A2 仅 13 份 C++ 整行注释变化，L0 通过。待 A 核对签收输入并执行第 8 组。

## 8. A · 最终验证与归档

- [x] 8.1 A 核对最终双签与实际候选。缺签或产品、构建输入变化时保留现场交 B。匹配后保留签收原件与仅重定位链接的阅读副本，执行最终验证与 OpenSpec verify。在此记录实际调度、签收版本、CR 处置、覆盖、证据及限制。
- [x] 8.2 A 按验证范围同步四份增量，核对原三条要求完整更新、其余保障保留，已同步部分不重复合并。严格校验后按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移入归档。移动后检查工件、链接、活动列表和严格校验，补记结果与承接关系，更新迭代入口和 T 状态。全部成功才按模板复位问题单，失败保留现场。[T05](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05) 另行调度，Git 由维护者提交。

<a id="a1"></a>
## A1 · 开发与自检

2026-12-29 · Agent-A 完成第 1–5 组，待 B 首审。[候选与直接消费者](review-signed.md#a1-inputs) · [核对入口](../../../../build/I01-D02-T04/A1/check.py) · [像素和身份结果](../../../../build/I01-D02-T04/A1/observations.txt)。A1 产品摘要 `4c66d6b7779c58e1a3d88f8614c23a0d72d26968315dc64dbf3a1f16dc6b0c14`，静态 Release 程序 SHA-256 `c89e64e66f1d4652b6816399262eeff749f3c816bdf808285091dab2d7d7e9e5`。开发建议 M，建议 B 首审 X，实际配置待确认。

### 操作与结果

| 检查 | 观察与依据 |
|---|---|
| 1 · 布局与交互 | 对照 T03 B4 [原布局](../../../../build/I01-D02-T03/B4/Narrow/selected.png)和[原窄栏](../../../../build/I01-D02-T03/B4/Narrow/narrow.png)，两张图核对[历史清单](../../../../build/I01-D02-T03/B4/narrow-inputs.json)后只作改前对照。保留两个窗口 ID。新[默认](../../../../build/I01-D02-T04/A1/GL/original.png)和[约 256 px 侧栏](../../../../build/I01-D02-T04/A1/VK2/narrowShadow.png)都能从固定页头换页。拖动[分离](../../../../build/I01-D02-T04/A1/World/layout.png)后用同一布局[重启](../../../../build/I01-D02-T04/A1/Restart/restored.png)，View Settings 保持 (653,144)、416×604，隐藏、显式跳转、重复跳转、F11 和 Ctrl+Shift+I 均可恢复。[对象粗糙度](../../../../build/I01-D02-T04/A1/GL/rough.png)从 0.24 改到 0.85 后直接移到金属度，撤销回原值 |
| 1–2 · 输入与来源 | [会话 39 项](../../../../build/I01-D02-T04/A1/input2.log)覆盖 Shot 草稿期间更新选择、+1 EV 预曝光翻倍、零快门、非有限及非法文本、同值、失焦、零尺寸、切页、Open 冻结取消、拖动中切离。[换文档 20 项](../../../../build/I01-D02-T04/A1/docinput.log)连续打开同一个文件，旧 Enter 不写入新场景，最后用途双向禁用。[环境与菜单 18 项](../../../../build/I01-D02-T04/A1/worldinput.log)确认切页后取消、迟到发布、改选后仍投给原 Scene、撤销重做和准备原因变化时的菜单位置。[贴图 35 项](../../../../build/I01-D02-T04/A1/source.log)验证原目标、UV 合并、贴图与环境互相取代、取消、环境回执不清除槽内草稿及分步重放 |
| 2 · World | Vulkan [无 EXR](../../../../build/I01-D02-T04/A1/World/noMap.png)，Analytic 无介质、添加、[零密度](../../../../build/I01-D02-T04/A1/World/zero.png)、消光 0.12、移除及撤销重做。零密度与移除的画面一致，撤销精确恢复浓雾。缺失 EXR [失败](../../../../build/I01-D02-T04/A1/World/failed.png)后改为相对辐亮度源。CPU 已应用时[只读旧图](../../../../build/I01-D02-T04/A1/World/waiting.png)仍标票据 833、未用环境，与此前无环境画面相差 183 个像素，均在三个隐藏的灯标记处。[接受](../../../../build/I01-D02-T04/A1/World/accepted.png)后才显示新用途。Y 转 30°、倍率 2、移除、撤销和[另存](../../../../build/I01-D02-T04/A1/candidate/bin/Release/Assets/Scenes/WorldResult.scene.json)匹配 |
| 2–3 · 镜头与路径 | 只[选中同名相机](../../../../build/I01-D02-T04/A1/FXClean/selectedOnly.png)仍用正交，显式切入 [studio-B](../../../../build/I01-D02-T04/A1/FXClean/lens.png)后传感器高 24 mm、等效 40 mm、垂直 33.3985°。0.04 m [对焦限制](../../../../build/I01-D02-T04/A1/FX/invalidLens.png)可[定位回 Shot](../../../../build/I01-D02-T04/A1/FX/lensJump.png)。Vulkan [删除活动相机](../../../../build/I01-D02-T04/A1/Timed/delete.png)回导航，[撤销](../../../../build/I01-D02-T04/A1/Timed/undo.png)恢复稳定 ID 且实体代更新。检查[六模式](../../../../build/I01-D02-T04/A1/Timed/modes.png)、[缩放](../../../../build/I01-D02-T04/A1/Timed/scaled.png) 0.78 倍与撤销、色散原因和 [Forward+](../../../../build/I01-D02-T04/A1/Timed/plus.png)。OpenGL [请求 Deferred](../../../../build/I01-D02-T04/A1/FXClean/switching.png)时上次有效仍为 Forward，着色器准备中，票据 382。随后[票据 510](../../../../build/I01-D02-T04/A1/FXClean/path.png)确认 Deferred |
| 3 · 屏幕效果 | 正交下 [High SSR](../../../../build/I01-D02-T04/A1/FX/orthoSSR.png)和[物理景深](../../../../build/I01-D02-T04/A1/FX/orthoDOF.png)可保留。[切到透视后](../../../../build/I01-D02-T04/A1/Timed/stdout.txt)同一 View 在 490 建史，491 以前一帧追踪，SSR 工作从 0 到 22 个 Pass，SAO 3、景深 7、Bloom 9。对比[基础色诊断](../../../../build/I01-D02-T04/A1/Timed/diagnostic.png)的 AA None、调色旁路与[恢复](../../../../build/I01-D02-T04/A1/Timed/recovered.png)的 FXAA、对比度 1.1、饱和度 0.8。调色重置再撤销，另存值匹配 |
| 4 · 层与预算 | 两端从接触 High、普通阴影关开始。32 MiB 下 [Hard 1024](../../../../build/I01-D02-T04/A1/GL/hardRows.png) 4 + 1 层，点光[需六余三](../../../../build/I01-D02-T04/A1/GL/rejection.png)。Vulkan 在 (345,482) 隐藏点光，RGB 从 (104,110,106) 到 (102,108,103)，撤销恢复。PCF 512 [共 11 层](../../../../build/I01-D02-T04/A1/VK2/pcfRows.png)，点光[物理层 5–10](../../../../build/I01-D02-T04/A1/GL/physical.png)。改为 4 MiB [1024 降到 512](../../../../build/I01-D02-T04/A1/GL/limitDetails.png)仍保留请求。核对级联、点、聚光诊断及[失去分配](../../../../build/I01-D02-T04/A1/VK2/fallback.png)后回基础画面 |
| 4 · 逐灯身份 | Vulkan 十灯[翻页](../../../../build/I01-D02-T04/A1/Many/second.png)区分同名灯的隐藏、视野外和非主方向光。[窄栏键盘确认](../../../../build/I01-D02-T04/A1/Many/keyboardEV.png)、换相机和画幅后删除聚光，剩 [10 区域、跨度 11、11 MiB](../../../../build/I01-D02-T04/A1/Many/firstAfter.png)。点光逻辑 5–10，受光[票据 2052](../../../../build/I01-D02-T04/A1/Many/compact.png)紧排到 4–9。[撤销](../../../../build/I01-D02-T04/A1/Many/restoreLayers.png)恢复 11 区域。[统计 23 项](../../../../build/I01-D02-T04/A1/stats.log)另测空位复用换代、无需求、设备限额及普通无查询清除旧映射 |
| 4 · 接触与可见遮挡 | [普通受光](../../../../build/I01-D02-T04/A1/GL/trace.png)将 High 归给主灯 day，最多 16 步，602×451，271,502 逻辑字节。原场景 12 个网格均关闭投影。额外在隔离副本移除环境、旋转主灯、移动并启用一个投影球。对照[关](../../../../build/I01-D02-T04/A1/TimedCast3/before.png)、[Hard](../../../../build/I01-D02-T04/A1/TimedCast3/hard.png)、[级联](../../../../build/I01-D02-T04/A1/TimedCast3/csm.png)、[PCF](../../../../build/I01-D02-T04/A1/TimedCast3/pcf.png)，(350,501) 从 (90,91,92) 降到 (5,5,5)，级联遮挡同位。边界 (342,501) 在 PCF 为 (51,51,52)。[逐灯回执](../../../../build/I01-D02-T04/A1/TimedCast3/directional.png)与[工作记录](../../../../build/I01-D02-T04/A1/TimedCast3/stdout.txt)均对应 595。遮挡对照证明普通阴影，接触追踪另按票据和工作量核实 |
| 5 · 试用 12 和 17 本项 | [OpenGL](../../../../build/I01-D02-T04/A1/GL/actions.json) 与 [Vulkan](../../../../build/I01-D02-T04/A1/VK2/actions.json)，1280×720、96 DPI、Forward、文件正交相机 8×6 m、f/4、1/16 s、ISO 100。day 从 96 改到 48 lux 保留原名。+2 EV 后 EV100 仍为 8，预曝光 0.00325520826 → 0.013020833。只关天空后背景 (274,200) 从 (100,84,102) 到 (12,13,13)，受光面 (349,480) 保持 (104,110,106)。逐次撤销、重做和重开回到对应画面。两端从 (250,131) 起 602×556 的 11 组视口，10 组完全相同，调灯一组最大差 1 个 8 位码值。[GLResult](../../../../build/I01-D02-T04/A1/candidate/bin/Release/Assets/Scenes/GLResult.scene.json) 与 [VKResult](../../../../build/I01-D02-T04/A1/candidate/bin/Release/Assets/Scenes/VKResult.scene.json) 解析相同。[新进程](../../../../build/I01-D02-T04/A1/Restart/loaded.png)保留接触 High，普通阴影回会话默认关 |

### 核对方法与限制

- 根目录运行 `python -X utf8 -B build/I01-D02-T04/A1/check.py`。按[输入](../../../../build/I01-D02-T04/A1/inputs.json)和[回执](../../../../build/I01-D02-T04/A1/receipts.json)复算。安装包 438 件与候选逐件相同，候选额外四份[场景夹具](../../../../build/I01-D02-T04/A1/fixtures.py)和四份另存文件。未用先前的产品回执替代新检查。
- 本次使用 VS 2022，MSVC 19.44，Windows SDK 10.0.26100.0，x64。配置 `cmake -S . -B build/I01-D02-T04/A1/static -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`。执行 `cmake --build build/I01-D02-T04/A1/static --config Release --target Physara --parallel 8` 和 `cmake --install build/I01-D02-T04/A1/static --config Release --prefix build/I01-D02-T04/A1/package`。[初建](../../../../build/I01-D02-T04/A1/static.log) · [最后增量](../../../../build/I01-D02-T04/A1/static1.log) · [安装](../../../../build/I01-D02-T04/A1/install-package.log)。早期沙箱构建未完成，编辑中间态缺头文件及动态运行库安装被拒的记录不作通过依据。
- [实窗驱动](../../../../build/I01-D02-T04/A1/run.py)按 `light opengl GL`、`lightVK vulkan VK2`、`world vulkan World`、`restart vulkan Restart`、`timed vulkan Timed`、`many vulkan Many`、`cast3 opengl TimedCast3` 实跑，末参均为 `candidate/bin/Release`。复测用独立可写副本、新目录和独立 LOCALAPPDATA，Restart 延用 World 的布局，等待实际就绪再操作。七个进程退出 0，共 182 张记录。World 最后一张后驱动把同行 end 当成操作，已将终止符单列。另取 FX、FXClean 在焦点保护中止前记录完整的片段共 28 张，未用未记录动作或中止后的结果。调试窗口和未取得焦点的尝试均排除。
- 从可写副本运行两端 `Physara.exe --backend=<opengl 或 vulkan> --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=3 --benchmark-vsync=1`。[GL](../../../../build/I01-D02-T04/A1/sample-opengl.json) 与 [VK](../../../../build/I01-D02-T04/A1/sample-vulkan.json) 均为 RTX 4080 Laptop GPU，LUID 87235，无回退，间隔 1 与 FIFO，三个槽均 ready，正常关闭。仅核身份和交付，不作性能比较。
- [受控入口](../../../../build/I01-D02-T04/A1/compile.ps1)按 `input`、`docinput`、`worldinput`、`source`、`stats` 链接本次 Release 库或对象。在独立设置目录下分别传入候选资源根，source 传 `sourceProbe`（复用 T03 两槽模型和两张 PNG 输入），stats 无资源参数。共 135 项。input 初次读取非默认布局，隔离后以 input2 为准。迟到选择用会话选择变化模拟，统计使用真实 View 准备和受控采样表。实际层号另由原生窗口核实。安全 UI、失败前缀、其它 View 与测试图沿消费条件核查，未注入 GPU 故障或双 View 竞争。未覆盖其它设备和 DPI。普通阴影跨会话保存仍归 I02-D02-T04。
- `git diff --check` 与 `git diff --cached --check` 通过，另查 10 件未跟踪文件的行尾及冲突标记。14 份文档共核对 483 个本地链接，其中 195 个锚点。`openspec validate organize-world-shot-and-render-settings --type change --strict --no-interactive` 与 `openspec validate --all --strict --no-interactive` 均通过，1 个 change、57 份主规格。A 仅完成 1.1–5.3，剩余 7 项依次由 B 首审、A 整改、B 复核、A 收尾。

<a id="a2"></a>
## A2 · 7.1 整改自检

2026-12-29 · [B1 首审](review-signed.md#b1)的 [CR-001 至 CR-007](review-signed.md#问题与整改)均成立。按原编号记录修正和证据。保留 B 注释，建议 B 复核 X 档（GPT-6.3 Astra，`max`），实际配置待确认。[候选版本与差异](review-signed.md#a2-inputs) · [复核入口与未覆盖](review-signed.md#a2-checks)。A 只执行 7.1，未签收、未同步主规格或归档。

- **构建**　独立目录 `build/I01-D02-T04/A2`，仓库根执行 `cmake -S . -B build/I01-D02-T04/A2/static -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`。用 `cmake --build build/I01-D02-T04/A2/static --config Release --target Physara --parallel 8` [重编](../../../../build/I01-D02-T04/A2/build3.log)，再以 `cmake --install build/I01-D02-T04/A2/static --config Release --prefix build/I01-D02-T04/A2/package3` [安装](../../../../build/I01-D02-T04/A2/install3.log)。`final` 是本轮 A2 的可写副本。中间程序曾暴露[旧稿提交](../../../../build/I01-D02-T04/A2/paste-first.log)和[错误未清](../../../../build/I01-D02-T04/A2/retry-2.log)，修正后重编、重放。交审以新程序及 `*-final.log` 为准。
- **输入与统计**　在 A2 下隔离每次 LOCALAPPDATA。从仓库根以 `pwsh -NoProfile -File build/I01-D02-T04/A2/compile.ps1 <名称>` 分别编译 retry、paste、retire、events、targets、plan、demand、input、source、docinput、worldinput 和 stats。运行同名 exe，传入 `build/I01-D02-T04/A2/final/bin/Release`，retire 改用 `A2/saveRoot` 单独保存，source 改用 `A2/sourceProbe`，plan 和 stats 不消费资源根。386 个断言含前置及对照检查。事件探针使用真实 ImGui 和会话，来源交错、冻结、失败、替换、撤销及窄化后的层数均按原反例加断言。限制和各条日志见问题单。
- **实窗回放**　[驱动](../../../../build/I01-D02-T04/A2/run.py)以脚本名、后端、输出目录、`final/bin/Release` 为参数。运行 `combined opengl TimedLighting3`、`receipt3 vulkan TimedReceipt3`、`light opengl GL3`、`lightVK vulkan VK3`。前两组启用 `--screen-timing`。分别验证灯换代及配置回执。参考场景重做 96 → 48 lux、+2 EV、只关天空、对象转字段、撤销重做、阴影预算与诊断、另存重开。两端 11 组 602×556 视口与各自核过原图摘要的 A1 对照一致。跨端仅调灯一组最大差 1 码值。另用两端 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=3 --benchmark-vsync=1` 核对程序、设备和交付。
- **复算**　`python -X utf8 -B build/I01-D02-T04/A2/check.py` 核对[候选](../../../../build/I01-D02-T04/A2/inputs.json)、[证据](../../../../build/I01-D02-T04/A2/receipts.json)与[结果](../../../../build/I01-D02-T04/A2/observations.txt)。真实操作的对照位置、受控采样及故障覆盖限制见[本轮交接](review-signed.md#a2-checks)。
- **交接检查**　当前 change 与全量 OpenSpec 严格校验通过（58/58）。`git diff --check`、`git diff --cached --check`、10 件未跟踪输入的格式检查通过。复查 14 份文档的 660 个本地链接，其中 223 个含锚点。逐段对照 A1、B1 历史与 B 的验收区，原文保留。本轮仅新增勾选 7.1 及七条 CR 的 A 栏。

<a id="final-verify"></a>
## 最终验证与签收留存

2026-12-29 · I01-D02-T04 由本 change 单独承接。维护者分阶段调度 A 提案、开发、自检、整改和收尾，B 独立首审与复核。A 开发建议 M，B 两轮建议 X。B 记录为 Codex（基于 GPT-6），未确认的实际档位、具体型号和推理级别仍待确认。[B1 首审](review-signed.md#b1-result)的 CR-001、002 为 P1，CR-003 至 007 为 P2。A2 全部整改，[B2 代码正确性和注释可读性](review-signed.md#b2-result)签收同一版本，七项均通过，无撤回、遗留或新发现。

- **身份**　基准 `v2.0@5eece5eb148637d25fecaa1103a7b14dd22825f1`。收尾前暂存 0、未暂存 28、未跟踪 10，24 份产品或构建差异含两份 ShadowInspection 源码。按[B2 清单](../../../../build/I01-D02-T04/final-verify/signed-inputs.json)重新枚举原始路径及内容，2,039 件输入全部匹配，产品摘要为 `a349b3091ea26e1cb655d71dc75a7b40d2113d578ed115c8a451c1bd5c2f7970`。对照 A2 只有 13 份 C++ 的说明变化，138 条预处理指令和非注释行一致。
- **留存**　[问题单签收原件](../../../../build/I01-D02-T04/final-verify/CodeReview.signed.md)共 48,538 字节，SHA-256 为 `eb64c912fa4b37e1f89e2c980c372883cf0d48c11a13d2d929d8b58ee5601e0b`。[阅读副本](review-signed.md#handoff)根据[重定位规则](../../../../build/I01-D02-T04/final-verify/paths.py)从原件直接重算，只改相对链接。[收尾前清单](../../../../build/I01-D02-T04/final-verify/baseline.json)对应 43 份原始输入，含本次四份主规格和问题单模板。

### 最终实跑与证据适用范围

本轮在独立目录 `build/I01-D02-T04/final-verify` 从双签源码构建。下文以该目录为 `$f`，在仓库根运行。最终程序、安装及原始回执见[核对脚本](../../../../build/I01-D02-T04/final-verify/results.py)、[结果](../../../../build/I01-D02-T04/final-verify/results.log)和[190 件记录](../../../../build/I01-D02-T04/final-verify/receipts.json)。

1. 用 VS 2022、MSVC 19.44、SDK 10.0.26100.0 [配置](../../../../build/I01-D02-T04/final-verify/configure.log) `cmake -S . -B "$f/static" -G "Visual Studio 17 2022" -A x64 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>'`。执行[干净构建](../../../../build/I01-D02-T04/final-verify/release.log) `cmake --build "$f/static" --config Release --target Physara --parallel 8` 和[安装](../../../../build/I01-D02-T04/final-verify/install.log) `cmake --install "$f/static" --config Release --prefix "$f/package"`。[438 件安装物](../../../../build/I01-D02-T04/final-verify/installed.json)与 A2 的区别仅为重编程序。新程序 SHA-256 为 `2a62e75539c84823606c6afe9960f63e762f79fee459ac946bd73d8d3e97c787`，与构建和可写副本相同。
2. 通过[编译入口](../../../../build/I01-D02-T04/final-verify/compile.ps1)重新链接新库与统计对象。在各自隔离的 LOCALAPPDATA 下运行 [edges](../../../../build/I01-D02-T04/final-verify/edges-run.log)、[paste](../../../../build/I01-D02-T04/final-verify/paste-run.log)、[retry](../../../../build/I01-D02-T04/final-verify/retry-run.log)、[retire](../../../../build/I01-D02-T04/final-verify/retire-run.log)、[targets](../../../../build/I01-D02-T04/final-verify/targets-run.log)、[plan](../../../../build/I01-D02-T04/final-verify/plan-run.log)、[caps](../../../../build/I01-D02-T04/final-verify/caps-run.log)，合计 249 个断言含前置和对照。retire 和 targets 使用 `saveRoot` 及同内容不同路径的 Second.exr，其余使用 `final/bin/Release` 或无需资源。核对旧释放、反向选区、超长与原文粘贴、同值清错、保存和撤销、候选换代、设备 3/4 层及 4/32 MiB 拒因、空查询和跨灯身份。
3. 在独立副本用[驱动](../../../../build/I01-D02-T04/final-verify/run.py)执行 `light opengl GL3 final/bin/Release` 与 `lightVK vulkan VK3 final/bin/Release`，确认 [OpenGL 44 张](../../../../build/I01-D02-T04/final-verify/GL3/actions.json) 与 [Vulkan 48 张](../../../../build/I01-D02-T04/final-verify/VK3/actions.json)截图，两个进程均退出 0。默认 1280×720、96 DPI、文件正交相机、Forward，96 → 48 lux、+2 EV、[只关天空](../../../../build/I01-D02-T04/final-verify/GL3/world.png)、逐次撤销重做、粗糙度转字段、诊断回退和窄栏均与指南一致。两端另存的 v1 逐字节相同，重开保留接触 High。以 (250,131) 起 602×556 视口核对 11 组画面，同端与 A2 一致，跨端仅调灯一组最大差 1 个 8 位码值。
4. [Hard 1024](../../../../build/I01-D02-T04/final-verify/GL3/hardRows.png)主灯四层、聚光一层，点光需六余三。被拒点灯仍贡献直接光，隐藏后 (345,482) 从 (104,110,106) 降至 (102,108,103)，撤销恢复。[PCF 512](../../../../build/I01-D02-T04/final-verify/GL3/pcfRows.png)三组共 11 层。[Vulkan 票据 1287](../../../../build/I01-D02-T04/final-verify/VK3/physical.png)点光物理层 5–10，[1238](../../../../build/I01-D02-T04/final-verify/VK3/trace.png)显示主灯 High、最多 16 步、602×451、271,502 逻辑字节。原参考场景未开启网格投影，实际遮挡的专门对照保留在 [A1](#a1)。
5. 两端另用 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=3 --benchmark-vsync=1` 核对 [GL](../../../../build/I01-D02-T04/final-verify/sample-opengl.json) 和 [VK](../../../../build/I01-D02-T04/final-verify/sample-vulkan.json)。同一 RTX 4080 Laptop GPU，LUID 87235，无回退，三个帧槽均 ready，正常关闭。仅核身份和提交。
6. [B2 复算](../../../../build/I01-D02-T04/final-verify/b2-audit.log)和[历史清单核对](../../../../build/I01-D02-T04/final-verify/historical.log)分别核实 A1、B1、A2、B2 的 317、73、248、78 件记录。A2 到 B2 的等效复用限已核对的注释差异、资源、配置和消费者，包含同名替代、隐藏视口时查询上次 AA 与调色等。A1、B1 仅作各自版本的操作及反例，未将历史程序当作新产物。剪贴板与受限设备、空表票据为受控输入。未在 GPU 注入故障、未做双 View 竞争、跨设备、跨 DPI 或性能评估，失败前缀、安全 UI 及仅离屏发布沿消费条件核对。

### OpenSpec verify

依据 `spec-driven` 的 status 和 apply 跟踪，从 CLI 列出的 proposal、design、tasks 和四份增量核到消费者。[覆盖表](../../../../build/I01-D02-T04/final-verify/coverage.json)逐条保留要求与场景名。下表的行号对应 B2 签收源码，场景按各增量文件内的顺序列出。

| 能力与场景 | 实现和消费依据 | 验证结果 |
|---|---|---|
| editor-session-input · 定位 1–3 | [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1778–1823、1970–2201，[布局](../../../../Editor/Panels/WorkspaceLayout.cpp) | 默认及窄栏从灯往返，空选择可达全局页。分离、隐藏、重启和重复定位按原窗口 ID。有效选择变化和状态消息不挤动输入。见双端工作区回放、[分离恢复](#a1)、[菜单与迟到输入](review-signed.md#cr-001) |
| editor-session-input · 写入资格 4–5 | [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1946–2079，[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 192–292、653–682，[PanelUi.cpp](../../../../Editor/Panels/PanelUi.cpp) 14–138 | 不可编辑的镜头说明切回导航的方法，合法 SSR 和景深请求可保留。冻结、失焦、换页、介质或镜头失效取消旧交互。有效原文重试与历史恢复核到 [CR-001](review-signed.md#cr-001)、[CR-002](review-signed.md#cr-002) 和 [CR-003](review-signed.md#cr-003) |
| editor-domain-edits · 相机 1–4 | [ScenePanels.cpp](../../../../Editor/Panels/ScenePanels.cpp) 84–248，[EditHistory.cpp](../../../../Editor/Commands/EditHistory.cpp) 519 起 | Inspector 定位到唯一 Shot，合法曝光、单位换算、同名相机、导航回退、零快门与冻结分别验证。+1 EV 预曝光翻倍、+2 EV 四倍，镜头请求及 Undo/Redo 独立于实体选择 |
| editor-domain-edits · 环境 5–7 | [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 303–335、1021–1094、1184–1232，[PhysicalEdits.cpp](../../../../Editor/Commands/PhysicalEdits.cpp) 303–480 | 照明与天空分开，最后用途禁用。使用相对 EXR 核对旋转、倍率、移除和撤销。按原目标核对候选取消、取代、同页新稿，未重算绝对标定 |
| editor-domain-edits · 雾 8–9 | [PhysicalInspector.cpp](../../../../Editor/Panels/PhysicalInspector.cpp) 1095–1148，[Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 614 起，[EditorSession.cpp](../../../../Editor/Session/EditorSession.cpp) 1386–1392、1424–1460 | 无 EXR 时介质可独立编辑，缺失、零密度和非零画面可区分。跨页定位不改请求。以 [World 回放](#a1)对照介质与档位，以本轮 retire 和 targets 对照替换、旧确认及重放 |
| editor-diagnostics · 图像与设置 1–2 | [Workspace.cpp](../../../../Editor/Panels/Workspace.cpp) 1825–1945，[Viewport.cpp](../../../../Editor/Viewport/Viewport.cpp) 295–379，[UiRenderer.cpp](../../../../Editor/ImGui/UiRenderer.cpp) 814、1260 | 请求、准备、上次接受与本次采样各有来源。照度、EV、天空、旧图和路径等待，以及[隐藏视口改 AA 与调色、诊断和恢复](review-signed.md#cr-007)都可核对 |
| editor-diagnostics · 阴影与接触 3–5 | [ShadowPlan.cpp](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp) 44–203，[ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp) 59–234，[View.cpp](../../../../Engine/Renderer/View.cpp) 462、837 起 | 需六余三、PCF 六面、主灯接触、中性退路和诊断拒绝按实际票据核对。删除恢复与同名复用、关闭时可见性和设备限制对应 [CR-004](review-signed.md#cr-004) 至 [CR-006](review-signed.md#cr-006) |
| render-frame-statistics · 逐灯 1–3 | [FrameStatistics.cpp](../../../../Runtime/FrameStatistics.cpp) 102–185，[Frame.cpp](../../../../Runtime/Frame.cpp) 1198–1241、2561，[ShadowInspection.cpp](../../../../Editor/Panels/ShadowInspection.cpp) 235 起 | 逻辑空位与实际紧排映射分别核到 [A1 原生记录](#a1)、本轮 plan 及 [B2](review-signed.md#b2-checks)。实际需求按六行和独立选灯去重，换代、无查询、缺行和外来 View 分开，未增加 GPU 等待或生产 |

| 维度 | 结论 |
|---|---|
| 完整性 | 首次读取 23/25。8.1 是本次签收核对与验证，8.2 含移动后检查。分别在验证与归档检查完成后勾选，执行结果见[归档核对](#archive-result) |
| 正确性 | 8/8 条要求、22/22 个场景已逐项核查。5 条新增、3 条修改，无删除或重命名。实跑、匹配复用及代码核查的边界见上文 |
| 一致性 | 两窗四页、目标与草稿作用域、可编辑性与有效输出分列、逻辑层与物理查询分列均与设计一致。沿用 Scene、View 和历史边界。核对文件组织、命名、注释、构建与运行指南，无额外接入 |

初查的两个未勾项仅为本轮顺序依赖。8.1 由上列核对完成。8.2 涉及移动后的核查，按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)留至移动后完成。产品与双项签收无未完成项，未发现实现缺失、规格偏离或待补的必要证据。

<a id="archive-result"></a>
## 归档核对

2026-12-29 · `organize-world-shot-and-render-settings` 按 `spec-driven` 流程归档至 `openspec/changes/archive/2026-12-29-organize-world-shot-and-render-settings/`。本次仅承接 [I01-D02-T04](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t04)。

- **主规格**　从 CLI 确认的四份增量逐块比对，[同步前](../../../../build/I01-D02-T04/final-verify/specs-preview.log)没有已合入的条目。[会话输入](../../../specs/editor-session-input/spec.md)和[设置诊断](../../../specs/editor-diagnostics/spec.md)各新增两条，[帧统计](../../../specs/render-frame-statistics/spec.md)新增一条，[领域编辑](../../../specs/editor-domain-edits/spec.md)更新相机、环境和高度雾三条。保留原有场景、其它要求及 Purpose。四份合计 87 → 92 条要求，226 → 242 个场景。[合入后](../../../../build/I01-D02-T04/final-verify/sync.log)待同步项为零，[主规格摘要](../../../../build/I01-D02-T04/final-verify/merged.json)在移动后复算一致。
- **移动**　归档前主规格严格检查 57/57，单项通过，全量 58/58。[归档前跟踪](../../../../build/I01-D02-T04/final-verify/verify-tracking.json)为 24/25，仅 8.2 依赖后续核对。按维护者指定顺序执行 `openspec archive organize-world-shot-and-render-settings --skip-specs --yes --json`，[回执](../../../../build/I01-D02-T04/final-verify/archive.json)确认未重复更新规格。移动前后的 [9 件输入](../../../../build/I01-D02-T04/final-verify/before-move.json)与[输出](../../../../build/I01-D02-T04/final-verify/after-move.json)逐件一致。随后重定位链接，补齐本项结果。[签收阅读副本](review-signed.md#b2-result)按归档位置从原件重算，SHA-256 为 `b6525b508b905c6784614237ccb2f62fa2db6162a6b9a0f3a5ccbbcee1da2ab5`。
- **验收与承接**　OpenSpec verify 完整性 25/25，正确性 8/8 条要求和 22/22 个场景，设计及代码一致性通过，无未关闭问题。[活动列表](../../../../build/I01-D02-T04/final-verify/list-after-move.json)为空，[归档后全量严格校验](../../../../build/I01-D02-T04/final-verify/strict-moved.json)通过 57/57。[试用 12 与 17](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)中，属性归属、唯一曝光、逐灯解释和随包指南已完成。普通阴影与接触档位跨会话联动仍归 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)。图形化表面、帧耗时和资源依赖归 [I01-D02-T05](../../../../Docs/Iteration/History/I01-EditorWorkspace.md#i01-d02-t05)，前置已满足，未自动启动。D02 整体验收及 I01 计划归档尚未到期。
