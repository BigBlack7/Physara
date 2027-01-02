# Tasks

[I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04) · [提案](proposal.md) · [设计](design.md) · [交接顺序](../../../../Docs/Iteration/Workflow.md#handoff)。本 change 完整承接 T04。本轮已获 A 开发与自检授权，验收后由各自会话勾选。

沿用 [I01 的三灯与遮挡对照](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#a1)、[接触命中与未命中标样](../2026-12-03-add-screen-space-contact-shadows/tasks.md#final-verification)、[T02 保存点](../2027-01-01-track-scene-savepoints-by-content/tasks.md#final-verify)及 [T03 来源保护](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#final-verify)的输入和判据。旧结果不能证明新字段、历史、重开或新票据。按[验证规则](../../../../.agents/skills/physara-verification/SKILL.md)核对复用条件，记录命令、基准、实际配置、输入与结果身份、限制。检查脚本、夹具、证据、隔离设置和可写项目副本只放 `build/I02-D02-T04/`，不接入正式构建，不写参考原件。

## 1. A · 统一 View 请求与发布

- [x] 1.1 按[版本设计](design.md#publish)统一普通阴影的类型化值和校验，更新公开合同及实际消费者。以直接请求和文档请求对照同值、关闭中改参数、合法边界、非法枚举、非有限值、错误 View 和版本耗尽。核对成功推进对应代，失败无副作用，诊断独立，旧输出或拾取不能冒充新结果。
- [x] 1.2 接通[两路 View 准备](specs/view-preparation/spec.md)、不可用摘要、深度接收与固定采样。用同一场景、不同请求查主路改档及无有效画幅时另一 View 的请求和结果。对照短距离、非默认级数、零与非零过渡，用透视与正交区分分割权重是否真正参与投影。
- [x] 1.3 将退出诊断合入安装预检。以仅剩一个阴影版本及已耗尽为界，核对打开时同时改设置和退出诊断、只退出诊断、取消和拒绝。成功才一起发布 Scene、View、预览、路径与初始基线，失败保留旧状态。核对 New、Close 与切项目的缺省和原预览规则。

## 2. A · 补齐 v1 与保存边界

- [x] 2.1 实现[八字段读写](specs/scene-document-persistence/spec.md)，注明单位与省略规则。从非缺省文档转开旧 v1、仅 High、显式全缺省以及关闭但带自定义值的文件。用 Save 和 Save As 解析实际文件并冷重开，核对全部请求及原环境、曝光、调色、相机与路径。确认无诊断、窗口同步、布局、选择、设备、句柄或票据。对照旧版白名单验证新对象的兼容边界。
- [x] 2.2 在 Release 以相邻合法与非法输入核对[格式拒绝](design.md#format)。覆盖空值、缺项、未知或重复键、错误类型、非法预算或过滤、超界整数、距离与比例上下界、溢出和非零下溢。核对文件及字段原因和原文档完整性。重验受影响的编码限制、来源冲突与文件写入失败，原文件、路径和保存点不被误替换。

## 3. A · 接入编辑与用户说明

- [x] 3.1 将普通阴影控件接入[字段事务](design.md#edit)。检查同批改曝光或接触、撤销重做、同值与分叉、手势冲突、切页、失焦、Open 冻结和换文档后迟到释放。每笔有效离散修改只进一次历史，旧目标不能覆盖新值。仅切诊断、预览或布局不产生文档编辑。
- [x] 3.2 复用内容基线和操作版本。保存 512 后改为 1024，撤销、重做及直接改回，核对星号和详情。另在保存后关闭的快照与回执之间插入修改，含改回捕获值的分支。核对落盘、基线和新编辑各自的值，旧关闭或覆盖授权不能复活。
- [x] 3.3 按[诊断增量](specs/editor-diagnostics/spec.md)更新 `Render > Shadows`、[随包指南](../../../../Runtime/Runtime.md#shadow-settings)和受影响的长期说明。在普通与窄栏从页面及选灯入口实操，核对保存项、只读单位、查看项、旧文件缺省、依赖与恢复说明。确认指南和实际安装副本一致，可辨当前计划、上次受光和未确认。

<a id="evidence"></a>
## 4. A · 跨进程受光自检与交审

- [x] 4.1 按[构建说明](../../../../Docs/Build.md#developer-build)核对受影响的正式 Release 目标与[实际窗口](../../../../Docs/Build.md#scene-files)。用[参考三灯](../../../../Assets/Scenes/ForwardReference.scene.json)副本、四级、PCF 512、32 MiB 和 High，在 OpenGL 保存、退出，在新进程以 Vulkan 打开同一文件。固定资产、光照、相机、画幅、渲染路径、曝光和显示设置。无需手动补开，核对请求和正常受光的 4 + 1 + 6 层、PCF、主灯 High 上限 16 步、工作量及本次票据。用[固定采样入口](../../../../Docs/Build.md#runtime-benchmark)核对报告原有请求字段、单位和实际消费。
- [x] 4.2 另用有投射物、受光面及近距遮挡的三灯副本，保存前和换进程、换后端重开后比对[实际投影与接触](design.md#observe)。预先选定遮挡内外、过滤边缘及可命中与未命中的接触位置，记录颜色域、覆盖、容差和相应帧。单独切普通阴影、Hard / PCF 与接触 Off / High 核实作用来源。匹配正常受光的实际画面及数值，排除旧图、清空层、诊断和只看计划的误判。
- [x] 4.3 在三灯均覆盖且设备允许 16 层时以 PCF 512、8 MiB 重开，逐灯查四级加一层后点光需六余三、六面整组拒绝及直接光仍在，恢复 32 MiB 再查六面。另查 1024、4 MiB 四级降至 512，重存保持请求。普通阴影关或缺主组时 High 仍保存，接触中性有原因，恢复条件后按新票据确认。检查逻辑跨度与物理层的区别。
- [x] 4.4 核对三份增量与逐项证据、未覆盖范围、链接、差异及 OpenSpec 严格校验。按[审查规则](../../../../.agents/skills/physara-review/SKILL.md)在[唯一问题单](review-signed.md#handoff)登记基准、候选版本、相关暂存与未暂存差异、未跟踪输入、消费者、检查入口、回执、限制和 [B 档位与理由](../../../../Docs/Iteration/AgentModels.md#review-tier)，更新迭代状态并交维护者调度 B。必要证据缺失时保持待验收。

<a id="a1"></a>
## A1 · 2027-01-01 开发与自检

[本轮交接](review-signed.md#handoff) · [输入和回执清单](../../../../build/I02-D02-T04/A1/candidate.json)。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`。A 建议 B 首审 X 档，实际调度待确认。以下试验路径相对 `build/I02-D02-T04/`，均使用隔离项目，未修改仓库参考原件。

### 文档与编辑

| 任务 | 实现与核查 |
|---|---|
| 1.1–1.3 | [View](../../../../Engine/Renderer/View.cpp) 让直接请求和文档更新共用校验与阴影发布。直接入口只更新固定大小的值，避免在 `noexcept` 中复制相机 ID。安装时退出诊断与设置变化共用一次阴影版本更新。[views.cpp](../../../../build/I02-D02-T04/views.cpp) 在隔离检查中将版本置于上界附近，验证仅余一次、已耗尽、同值退出诊断、取消、New / Close / 切项目。另在同一提取上查两路 11 与 9 区域、无画幅、独立限额、短距离、分割和过渡。[169 项通过](../../../../build/I02-D02-T04/A1/views-final.log)。迟到颜色与拾取按 [View 发布](../../../../Engine/Renderer/View.cpp)和 [MatchImage / MatchGizmo](../../../../Editor/Session/EditorSession.cpp) 对照两代的实际使用，未注入迟到 GPU 提交 |
| 2.1、2.2、3.2 | [files.cpp](../../../../build/I02-D02-T04/files.cpp) 经实际文件队列、内容基线与编辑历史核对关闭仍保存、未渲染快照、冷打开、独立 High 与旧缺省、缺项和额外键、重复键、错误类型、越界及浮点上下溢。包含诊断中拒绝替换、字节预算、保存中改档及改回、覆盖授权过期、源字节变化、锁定及恢复。[341 项通过](../../../../build/I02-D02-T04/A1/files-final.log)。用 T03 留存的程序打开新文件，退出 1 并[定位未知字段](../../../../build/I02-D02-T04/A1/fixed-opengl-Reference-old.err)。全缺省写出无新键 |
| 3.1、3.3 | [inputs.cpp](../../../../build/I02-D02-T04/inputs.cpp) 在隐藏编辑器同步提供宿主事件与 ImGui 输入，覆盖按下后失焦、冻结及重开同名文档、旧目标拒绝、确认前改曝光及接触、逐笔重放和手势冲突。[174 项通过](../../../../build/I02-D02-T04/A1/inputs-final.log)。另在实窗从[选灯入口](../../../../build/I02-D02-T04/VK/light.png)跳转，检查[窄栏](../../../../build/I02-D02-T04/VK/narrow.png)、[查看和接触项](../../../../build/I02-D02-T04/VK/narrowContact.png)、[撤销](../../../../build/I02-D02-T04/GL/undo.png)和[重做](../../../../build/I02-D02-T04/GL/redo.png)。安装 Readme 与[随包源文](../../../../Runtime/Runtime.md#shadow-settings)逐字节一致 |

<a id="a1-images"></a>
### 正常受光与退路

固定同一台 NVIDIA GeForce RTX 4080 Laptop GPU，1280 × 720 客户区，96 DPI，Forward、Physical Lighting、AA None，编辑叠加关闭。文件正交相机 8 × 6 m，f/4、1/16 s、ISO 100，预曝光约 0.00325521。对照客户区起点 (250,183) 的 602 × 451 有效图像。窗口采集为 SDR 8 位 RGB，不据此推断 HDR 绝对辐亮度或性能。

- **4.1**　从旧 v1 在 [GL](../../../../build/I02-D02-T04/GL/actions.json) 调成四级、PCF 512、32 MiB 和 High。[正常受光票据 719](../../../../build/I02-D02-T04/GL/saved.png) 用 11 层。调整分辨率、撤销重做后在[级联诊断中保存](../../../../build/I02-D02-T04/GL/savedDiagnostic.png)并退出。新 [Vulkan 进程](../../../../build/I02-D02-T04/VK/actions.json) 打开同一文件，不手动补开。先见[准备中和未确认](../../../../build/I02-D02-T04/VK/lit.png)，再见[正常受光 455](../../../../build/I02-D02-T04/VK/reopened.png)。[485](../../../../build/I02-D02-T04/VK/confirmedtrace.png) 的 day 为 High、最多 16 步、271502 逻辑字节，[513](../../../../build/I02-D02-T04/VK/confirmedfaces.png) 的点光使用物理层 5–10。两端均为方向光四级、聚光一层、点光六面。
- **4.2**　[隔离输入](../../../../build/I02-D02-T04/fixtures.py) 保留三灯，移除环境。投影球与不投普通阴影的近距薄片相互独立。[预置样点](../../../../build/I02-D02-T04/A1/fixtures.log) 在 y=408 附近核对。x=428 从[关闭](../../../../build/I02-D02-T04/CastGL/off.png)的 (26,26,26) 降至 (1,1,1)，x=350 不变。x=375 边缘从 [Hard](../../../../build/I02-D02-T04/CastGL/hard.png) 的 26 降至 [PCF](../../../../build/I02-D02-T04/CastGL/noContact.png) 的 18。x=595 的薄片接触从 Off 的 (25,25,26) 降至 [High](../../../../build/I02-D02-T04/CastGL/saved.png) 的 (0,0,0)，x=581 不变。[Vulkan 重开 183](../../../../build/I02-D02-T04/CastVK/settled.png) 对应同一份 GL 保存文件。含原三灯在内共七组图像，最大通道差 0，逐项见[对照记录](../../../../build/I02-D02-T04/A1/observe.log)。
- **4.3**　[8 MiB 保存重开](../../../../build/I02-D02-T04/Gaps/reopen8.png) 使用五层。[Vulkan 326](../../../../build/I02-D02-T04/Limited/reason.png) 明示点光需六余三，隐藏及撤销使 (345,482) 从 (49,52,51) 变为 (48,51,50) 再恢复。[32 MiB 恢复六面](../../../../build/I02-D02-T04/Limited/faces.png)。[4 MiB 降档](../../../../build/I02-D02-T04/Limited/limitInfo.png) 后文件仍为 1024，安装版重开确认 512 四层。关普通阴影后 [High 保留且接触中性](../../../../build/I02-D02-T04/CastGL/neutral.png)，恢复后按新普通帧确认。最终开发程序另在 [Gaps](../../../../build/I02-D02-T04/Gaps/actions.json) 隐藏聚光，[10 区域跨 11 层](../../../../build/I02-D02-T04/Gaps/hole.png)，点光逻辑层 5–10 对应[实际 4–9](../../../../build/I02-D02-T04/Gaps/layers.png)。超预算的[单灯诊断](../../../../build/I02-D02-T04/Gaps/rejected.png)仍显示基础受光，恢复后[实际诊断](../../../../build/I02-D02-T04/Gaps/admitted.png)与最近受光票据分离。

<a id="a1-replay"></a>
### 4.4 · 复验与限制

- 从仓库根按[构建说明](../../../../Docs/Build.md#developer-build)配置 `build/I02-D02-T04/p` 与[独立静态 CRT](../../../../Docs/Build.md#runtime-install) 的 `package`，VS 2022 x64、MSVC 19.44、SDK 10.0.26100.0。两树均用 `cmake --build <树> --config Release --target Physara --parallel 12 -- /nr:false`。静态树用 `cmake --install <树> --config Release --prefix build/I02-D02-T04/delivery`。见[开发构建](../../../../build/I02-D02-T04/A1/release3.log)、[静态构建](../../../../build/I02-D02-T04/A1/delivery.log)、[安装](../../../../build/I02-D02-T04/A1/delivery-install.log)。沙箱内并行节点无法正常启动，停止本次进程树后在外部完成。隔离检查按开发库改用 /MD。首版探针修正了 Windows 名称冲突、缺少 ImGui 回调和冻结时重做返回空值的断言，最终以实际状态与版本为准。
- 在仓库根运行 `python -X utf8 -B build/I02-D02-T04/candidate.py` 可在 B 改注释前核实本候选。先核实再复跑，另建目录留存新结果。[编译入口](../../../../build/I02-D02-T04/compile.ps1) 参数 `views,files,inputs`，从仓库根构建后切到本 T 目录运行同名 exe。依赖 [fixtures.py](../../../../build/I02-D02-T04/fixtures.py) 的独立副本，已有材料直接复用，重建请用空的试验目录。实窗由 [window.py](../../../../build/I02-D02-T04/window.py) 与 [win.py](../../../../build/I02-D02-T04/win.py) 操作，按各组 `actions.json`、`in/` 和 `stdout.txt` 配对。窗口前台、输入坐标和 DPI 为当次条件。
- 最终开发版打开 Reference，最终安装版打开 Witness 与降档后的 Budget。指定对应 `--project` 和 `--backend`，追加 `--hidden --width=1280 --height=720 --benchmark-scene=Assets/Scenes/ForwardReference.scene.json --benchmark-warmup=3 --benchmark-samples=3 --benchmark-vsync=1`。两端[参考 GL](../../../../build/I02-D02-T04/A1/final-opengl-Reference-current.json)、[参考 VK](../../../../build/I02-D02-T04/A1/final-vulkan-Reference-current.json)、[遮挡 GL](../../../../build/I02-D02-T04/A1/final-opengl-Witness-static.json)、[遮挡 VK](../../../../build/I02-D02-T04/A1/final-vulkan-Witness-static.json)和[降档 GL](../../../../build/I02-D02-T04/A1/final-opengl-Budget-static.json)均完成采样并正常关闭。用 [observe.py](../../../../build/I02-D02-T04/observe.py) 复查文件摘要、请求、每次实际消费、票据和像素。
- GL、VK、CastGL、CastVK、Limited 五组窗口在最后调整 [View.cpp](../../../../Engine/Renderer/View.cpp) 两处换行前采集。[比对脚本](../../../../build/I02-D02-T04/identity.py) 核实恰为两处折行，开发与安装各自 EXE 仅 PE 文件头及调试目录的时间戳不同，439 个其余安装文件一致。[复用依据](../../../../build/I02-D02-T04/A1/identity.log)。Gaps 与上述五次固定采样、三组隔离检查均为重建后实跑。没有复测其它 GPU、DPI、Debug 或全部渲染路径矩阵，没有模拟原生设备丢失和 GPU 失败前缀。
- 单项、主规格、全量 OpenSpec 严格校验分别通过 1/1、57/57、58/58。三份增量保留两条修订要求下原有的 7 个场景，新增 8 个。暂存及未暂存差异检查通过。交接清单、链接与原始回执在本轮 A1 目录核对。
- 建议 [X 档](../../../../Docs/Iteration/AgentModels.md#review-tier)。版本耗尽、同值重开与保存后关闭均可能在请求值看似正确时误发布，需连同逐灯分配和正常受光票据核验。A 在首审交接停止，B 独立结论、实际档位和 CR 处置尚未产生。

## 5. B · 独立首审与注释

- [x] 5.1 独立核对实际候选和消费者，重点反证关闭时丢值、旧 v1 串值、部分安装、过期保存授权、降档写回及误认诊断为正常受光。按风险重放文件与画面，在同一问题单登记实际调度、范围、证据、限制及正式 CR 或无发现结论。
- [x] 5.2 通读本轮涉及的完整第一方文件，按[注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation)核对并补齐所有权、校验、发布及失败语义，记录逐文件或模块覆盖及注释差异验证，行为问题交 A。

2027-01-01 · [B1 独立首审](review-signed.md#b1)完成，实际档位、具体模型和推理级别均待确认。核对 A1 清单及直接消费者，实跑 Release 文件、隐藏编辑器输入和 OpenGL / Vulkan 采样，复查跨端画面与纯注释差异。首审未通过。[CR-001](review-signed.md#cr-001) 冻结期间的点击误提交、[CR-002](review-signed.md#cr-002) 降档仍计为合格采样、[CR-003](review-signed.md#cr-003) 超长未知键挤掉拒因均待 A 整改。未签收。

## 6. A · 整改与自检

- [x] 6.1 保留历史证据与 B 注释，沿原 CR 编号独立判断，修正并复验触发与相邻路径。无需改动或无发现也说明依据，疑似误报交 B 核实。更新候选、回归、限制和复核档位建议，交回 B。

2027-01-01 · [A2 整改自检](review-signed.md#a2)完成。[CR-001](review-signed.md#cr-001)、[CR-002](review-signed.md#cr-002)、[CR-003](review-signed.md#cr-003) 均成立，已修正并回放。九组探针 1704 次断言通过。两端固定采样 14 次合格、6 次预期拒绝，其中四次首帧降档均未进入预热。OpenGL 实窗复查普通编辑器降档、失败详情、重新编辑与撤销。限制与[候选清单](../../../../build/I02-D02-T04/A2/candidate.json)见问题单。建议 B 复核 X 档，实际调度待确认。

<a id="a3"></a>
2027-01-01 · [A3](review-signed.md#a3) 按 [CR-001](review-signed.md#cr-001) 再次整改。用 B2 原程序复现后，增加窗口待派发按下与 ImGui 事件的对应关系，分开核对主键和导航确认。12 组探针 2766 次断言通过，四种迟到误写均消失，两套键鼠对照的新点击均只提交一次。OpenGL 实窗核对重开、阴影、星号与撤销重做。单机 Release，同一来源积压时按旧输入隔离交接刻度内的按下，未重跑双后端采样。保留 B2 对 CR-002、CR-003 的通过记录。[候选](../../../../build/I02-D02-T04/A3/candidate.json)待 B 复核，建议 X 档，实际调度待确认。

<a id="a4"></a>
2027-01-02 · [A4](review-signed.md#a4) 沿 [CR-001](review-signed.md#cr-001) 修正旧消息排空后同刻度新点击被拒的问题。用回调时已完成的宿主发布序号限定原生时间判断，保留旧 ImGui 事件的归属。17 组探针共 4839 次断言，重放开关、长按、下拉菜单、同刻度跨轮询及撤销重做。OpenGL 实窗复查菜单、星号与投影，固定布局两端各一次正常采样、一次预期降档拒绝。仅单机 Release，同一未发布批次同来源同刻度仍无法排序时保守隔离。CR-002、CR-003 保持 B3 结论。[候选](../../../../build/I02-D02-T04/A4/candidate.json)待 B 复核，建议 X 档，实际调度待确认。

<a id="a5"></a>
2027-01-02 · [A5](review-signed.md#a5) 按 [CR-001](review-signed.md#cr-001) 修正等待已派发旧消息、下一次轮询尚未发布时丢失新点击的问题。宿主另记成功结束的等待次数，保留输入只累积、统一发布和跨帧隔离。22 组探针 6845 次断言，含连续等待、同刻度键鼠、两端计数耗尽和前轮回归。OpenGL 实窗核对菜单、投影和历史，两端固定布局共两次合格、两次预期拒绝。单机 Release，同次原生派发内仍无法区分先后的同来源同刻度按下继续隔离。CR-002、CR-003 保持通过。[候选](../../../../build/I02-D02-T04/A5/candidate.json)待 B 复核，建议 X 档，实际调度待确认。

## 7. B · 复核与签收

- [x] 7.1 核对最终差异、原 CR、回归及受影响注释，未通过按原编号退回。仅 B 可有据撤回误报。正式问题全部关闭或撤回后，分别签收代码正确性和注释可读性，注明实际配置、版本、证据与限制。

<a id="b2"></a>
2027-01-01 · [B2 复核](review-signed.md#b2)退回 A，7.1 尚未签收。A2 18 件产品及随包输入摘要为 `1a86c043…8b71d`，[B2 纯注释核验](../../../../build/I02-D02-T04/B2/annotations.log)后为 `e70a2ed1…bb7f4`。实际档位、具体模型和推理级别均待确认。原七组排队输入通过，[CR-001](review-signed.md#cr-001) 仍复现冻结期原生按下晚到后误写，以及旧空格按下与新鼠标点击同帧时漏写。请 A 按原编号整改和自检。[CR-002](review-signed.md#cr-002) 两端共 14 次合格、8 次预期拒绝，[CR-003](review-signed.md#cr-003) 长键、UTF-8 边界与文件事务复验通过。B2 在单机 x64 Release 实跑隐藏编辑器和 OpenGL / Vulkan，实窗图复用 A2，未重拍跨端矩阵。

<a id="b3"></a>
2027-01-01 · [B3 独立复核](review-signed.md#b3)退回 A。A3 候选 `449a370a…0930` 与工作区匹配，[纯注释核验](../../../../build/I02-D02-T04/B3/annotations.log)后 20 件摘要为 `7c94ffdf…d5d5`。实际档位、具体模型和推理级别均待确认。原迟到误写和混合键鼠均已通过。[CR-001](review-signed.md#cr-001) 在旧主键已消费、完成额外空轮询后仍丢弃同刻度新点击，开关和下拉框均复现。继续沿原编号整改。CR-002 双后端 22 次采样、CR-003 文件探针通过，保留 B2 勾选。单机 x64 Release，输入时序受控，实窗图复用 A3。代码正确性和注释可读性均未签收。

<a id="b4"></a>
2027-01-02 · [B4 独立复核](review-signed.md#b4)退回 A。A4 候选 `d87c5c37…3c1e` 与工作区匹配，[纯注释检查](../../../../build/I02-D02-T04/B4/annotations.log)后 21 件摘要为 `a013dce6…2b8a`。实际档位、具体模型和推理级别均待确认。原排空后开关、长按、菜单和混合键鼠通过。[CR-001](review-signed.md#cr-001) 仍丢弃等待已派发旧消息后、下次宿主发布前发起的同刻度新点击，沿原编号整改。CR-002 两端 22 次采样、CR-003 文件回归通过。单机 x64 Release，隐藏窗口受控时序，实窗图复用 A4。代码正确性和注释可读性均未签收。

<a id="b5"></a>
2027-01-02 · Agent-B [B5 双项签收](review-signed.md#b5-signoff)。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`，A5 加 B5 注释后 25 件产品与随包输入 SHA-256 为 `35506095913aaf8ef2811158352fdf1f0ec3f55472062a6352c30b65cd63b974`，实际档位、具体模型和推理级别均待确认。[CR-001](review-signed.md#cr-001) 在 GL、VK 重放等待交接，旧按下被拒，新按下只提交一次。复验序号回绕、两种菜单改值与历史、回调重入、队列溢出、等待上界及重建。CR-002 的 22 次采样与 CR-003 的长键文件回归保持通过。三项全部关闭，无撤回。核对 [A5 实窗图](../../../../build/I02-D02-T04/B5/rgb.log)和[纯注释差异](../../../../build/I02-D02-T04/B5/comments.diff)。实跑 A5 单机 x64 Release，B5 仅改注释与审查记录。范围及同次原生派发内无法排序的同刻度输入限制见 [B5 复验](review-signed.md#b5)。代码正确性、注释可读性分别签收，待维护者调度 A 收尾。

## 8. A · 最终验证与归档

- [x] 8.1 对照双项签收核实产品、构建和未跟踪输入，缺签或输入变化则保留现场交 B 复核。匹配后保存签收原件与只重定位链接的阅读副本，执行最终验证及 OpenSpec verify。本文件留存签收版本、调度、CR 结论、逐项证据和限制。
- [x] 8.2 按验证范围同步三份增量，回读核对八字段、两处会话语义修订及全部原场景。单项、主规格和全量严格校验通过后归档，跳过已同步的规格。
- [x] 8.3 按[归档顺序](../../../../Docs/Iteration/Workflow.md#iteration-close)移后核对工件、链接、活动列表与严格校验，追加结果并更新[迭代入口](../../../../Docs/Iteration.md#current-stage)及 T04 承接关系。全部成功才按[模板](../../../../Docs/CodeReview.md.tpl)复位问题单，失败保留现场。试用 17 留给 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联，[T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05) 和 D02 整体验收仍待调度。Git 由维护者提交。

<a id="final-verify"></a>
## A · 最终验证与 OpenSpec verify · 2027-01-02

### 签收与输入

[最终双项签收](review-signed.md#b5-signoff)和 7.1 齐全。A5 整改，B5 补注释并分别签收代码正确性、注释可读性。A 建议首审与末轮复核均用 X 档，实际 A/B 档位、具体模型和推理级别未确认。无误报撤回。基准 `v2.0@8a17b15e78822576a84aa66efe341e95c3f4257a`，签收时暂存 0、未暂存 30、未跟踪 7，七件均为 change 工件。25 件产品及随包输入的 SHA-256 为 `35506095913aaf8ef2811158352fdf1f0ec3f55472062a6352c30b65cd63b974`。[原地核对](../../../../build/I02-D02-T04/final-verify/intake.log)覆盖 HEAD、实际差异、[B5 输入清单](../../../../build/I02-D02-T04/final-verify/signed-inputs.json)、A5 构建产物 847 件、候选证据 165 件、B5 证据 130 件。加阅读副本后[再次匹配](../../../../build/I02-D02-T04/final-verify/guard-initial.log)，无新增产品或构建输入。

签收时 [CodeReview.md 原件](../../../../build/I02-D02-T04/final-verify/CodeReview.signed.md) SHA-256 为 `9ce3757c4d92141dada138fd4b6bde34fff64f844367be95a76986a2b457768d`，[tasks 原件](../../../../build/I02-D02-T04/final-verify/tasks.signed.md)为 `79099cb53ffa584feec012f6da4e27ca9b3412f2e8d9593d046636f25c71e244`。原件按签收时目录解释链接。[阅读副本](review-signed.md#handoff)只重定位链接。原件、脚本、日志和可写夹具均在本机 `build/I02-D02-T04/final-verify/`，以下记为 `F`，未加入正式目标。

### 签收源码实跑

从仓库根以 VS 2022、MSVC 19.44.35228、Windows SDK 10.0.26100.0、x64 Release [独立配置](../../../../build/I02-D02-T04/final-verify/config.log)。执行 `cmake --build F/p --config Release --target Physara --parallel 10 -- /nr:false` 和 `cmake --install F/p --config Release --prefix F/delivery`。[构建](../../../../build/I02-D02-T04/final-verify/release.log)与[安装](../../../../build/I02-D02-T04/final-verify/install.log)通过。B5 复核使用的 A5 程序仍为 `ee197a3d…b4b3`，本次重编两树 EXE 均为 `32a36883c6ad5cde543a4f10e87d9d211849dbb18177a783ffc8e28188c26b56`。安装树其余 439 件与 A5 逐件相同，含[随包指南](../../../../build/I02-D02-T04/final-verify/delivery/Readme.md)。用[隔离入口](../../../../build/I02-D02-T04/final-verify/check/compile.ps1)编译并分别运行 [29 组探针](../../../../build/I02-D02-T04/final-verify/receipts.py)对应的程序，[17,462 次断言全部通过](../../../../build/I02-D02-T04/final-verify/checked.log)。

| 已关闭项 | 本次核查 |
|---|---|
| [CR-001](review-signed.md#cr-001) | [等待完成](../../../../Platform/GlfwInput.cpp#L558)与轮询发布分别计数，[原生交接](../../../../Editor/ImGui/GlfwPlatform.cpp#L354)与[旧输入筛选](../../../../Editor/Panels/PanelUi.cpp#L54)分别处理键盘和鼠标。两次派发的旧按下不提交，交接后新按下只提交一次。对照 [GL](../../../../build/I02-D02-T04/final-verify/run-twopumps.log)、[VK](../../../../build/I02-D02-T04/final-verify/run-vktwopumps.log)、[同刻度键盘](../../../../build/I02-D02-T04/final-verify/run-waitkeys.log)、[计数耗尽](../../../../build/I02-D02-T04/final-verify/run-waitlimit.log)及[重入、溢出与重建](../../../../build/I02-D02-T04/final-verify/run-hostedge.log)。[字段提交](../../../../Editor/Session/EditorSession.cpp#L1539)和接触请求仍独立进入现有文档历史 |
| [CR-002](review-signed.md#cr-002) | [固定采样](../../../../Runtime/Benchmark.cpp#L273)在建立预热基线前比较实际边长和过滤。以 `python -X utf8 -B F/native.py` 在开发树 GL、安装树 VK 各跑 11 份[签收夹具](../../../../build/I02-D02-T04/final-verify/native.py)。[共 14 次合格、8 次预期拒绝](../../../../build/I02-D02-T04/final-verify/native.log)。六次 1024 降到 512、两次 High 无主组均无预热或样本，保留当帧原因。合格项各预热 3 帧、采集 3 帧，覆盖 2、4、5、11 层、Hard 与 TAA、无绘制或无接收者。全部正常关停 |
| [CR-003](review-signed.md#cr-003) | [诊断键名](../../../../Editor/Session/SceneDocumentRead.cpp#L70)只在展示时按 UTF-8 边界限长并转义控制字符。[236 项检查](../../../../build/I02-D02-T04/final-verify/run-keys.log)含长键、重复、越界和未知字段，仍能定位实际字段、原因与文件，拒绝后保留原文档 |

### 规格与消费路径

| 规格与场景数 | 实现、检查及复用依据 |
|---|---|
| [场景文档](specs/scene-document-persistence/spec.md) · 4 | [八字段读取](../../../../Editor/Session/SceneDocumentRead.cpp#L924)、[全缺省省略](../../../../Editor/Session/SceneDocumentWrite.cpp#L324)及[安装预检](../../../../Editor/Session/SceneDocuments.cpp#L345)对应旧 v1、独立 High、关闭和未确认请求、非法替换与取消、保存中改值及撤销重做。[文件队列 341 项](../../../../build/I02-D02-T04/final-verify/run-files.log)和[版本边界](../../../../build/I02-D02-T04/final-verify/run-views.log)通过。旧读取器遇到新对象按[原有未知键规则拒绝](../../../../build/I02-D02-T04/A1/fixed-opengl-Reference-old.err) |
| [View 准备](specs/view-preparation/spec.md) · 6 | [统一校验](../../../../Engine/Renderer/View.cpp#L150)、[直接请求](../../../../Engine/Renderer/View.cpp#L599)、[文档发布](../../../../Engine/Renderer/View.cpp#L759)及[无画幅结算](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L467)对应 [169 项检查](../../../../build/I02-D02-T04/final-verify/check/views.cpp)。同源双路 11 与 9 区域、无效请求保留旧值、尺寸恢复、4 MiB 降至 512、分割与过渡均通过。受限请求重存见 [4.3](#a1-images)，实际投影见下。对照[离屏附件拒绝分支](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp#L690)和[规划失败](../../../../Engine/Renderer/Lighting/ShadowPlan.cpp#L701)，复用既有[连续释放 6、0 及恢复](../2026-11-24-add-stable-directional-csm/tasks.md#L105)与[空区间、存储失败和重试](../2026-11-24-add-stable-directional-csm/tasks.md#L118)回放。本次无画幅改读统一请求，附件试算与失败结算分支未改 |
| [编辑器诊断](specs/editor-diagnostics/spec.md) · 5 | [保存项](../../../../Editor/Panels/Workspace.cpp#L158)、[逐灯身份与回执](../../../../Editor/Panels/ShadowInspection.cpp#L59)及[指南](../../../../Runtime/Runtime.md#shadow-settings)相符。沿用 [A1 诊断中保存、预算、点光整组恢复和接触中性对照](#a1-images)，[8 MiB 需六余三](../../../../build/I02-D02-T04/Limited/reason.png)、[诊断拒绝](../../../../build/I02-D02-T04/Gaps/rejected.png)与[逻辑及物理层](../../../../build/I02-D02-T04/Gaps/layers.png)可追溯。对照身份匹配逻辑复用 [I01 同名替代灯验证](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#L135)。当前双端再验 5 层、11 层、High、无主组及下述重开 |

**跨进程画面**　单机 NVIDIA GeForce RTX 4080 Laptop GPU，沿用 [4.2](#a1-images) 三灯遮挡副本、曝光、画幅和样点。由[初始关闭、Hard 1024](../../../../build/I02-D02-T04/final-verify/SignedGL/before.png)在 [GL 实窗](../../../../build/I02-D02-T04/final-verify/SignedGL/actions.json)选择 High、PCF 512、开启普通阴影并保存，退出后用[安装版 VK 新进程](../../../../build/I02-D02-T04/final-verify/SignedVK/actions.json)打开。两次读取[同一文件](../../../../build/I02-D02-T04/final-verify/SignedGL/saved.json)，SHA-256 为 `520831a2be498ca2b9b8d84733f8fb8804a1ec0f75646626d509e3c02cb5c312`。[GL 220](../../../../build/I02-D02-T04/final-verify/SignedGL/saved.png)与 [VK 127](../../../../build/I02-D02-T04/final-verify/SignedVK/settled.png)均为正常受光，四级、PCF 512、32 MiB、11 层，High 与本帧主方向光追踪记录匹配。分别切接触 Off、Hard、关闭普通阴影再撤销三次，恢复无修改标记。[六组 SDR RGB8 对照](../../../../build/I02-D02-T04/final-verify/rgb.log)有效区域 602 × 451，容差 2，最大通道差 0。y=408 的投影内亮度通道值从 26 降到 1，过滤边缘从 26 降到 18，近距接触红通道从 25 降到 0，外部对照点不变。采集摘要按解码后的 RGB 核对，12 张匹配。

**限制**　单机 x64 Release，未扩展到其它显卡、Debug、HDR 绝对值或性能。隐藏窗口输入使用受控时序。同一原生派发内无法排序的同来源同刻度按下仍保守隔离。继承场景的离屏专项、CPU 存储故障及同名灯替换以原回放和当前源码核对，未重做故障注入或模拟迟到 GPU 提交。旧程序回读边界保持不变。

| OpenSpec verify 维度 | 结果 |
|---|---|
| 完整性 | [spec-driven 四类工件](../../../../build/I02-D02-T04/final-verify/status.json)齐全。[签收时 16/19](../../../../build/I02-D02-T04/final-verify/apply.json)，三项 CRITICAL 均为 A 收尾。8.1 由本节解除，8.2 须同步并归档，8.3 须移后复查和登记承接 |
| 正确性 | [逐项比对](../../../../build/I02-D02-T04/final-verify/plan.log)新增 1 条、修改 2 条，删除和改名均为 0。3/3 条要求及 15/15 个场景有实现和相应证据 |
| 一致性 | [格式](design.md#format)、[版本发布](design.md#publish)、[编辑](design.md#edit)与[受光确认](design.md#observe)符合设计和现有工程约定。未引入新算法、依赖或测试构建目标 |

除按顺序完成的收尾项外，未发现遗漏实现或设计偏离。警告 0，建议 0，无跳过的核对维度。

<a id="archive-result"></a>
## 归档结果 · 2027-01-02

- **主规格**　[逐项同步](../../../../build/I02-D02-T04/final-verify/sync.log)在[场景文档](../../../specs/scene-document-persistence/spec.md)新增 1 条，修订 [View 准备](../../../specs/view-preparation/spec.md)和[编辑器诊断](../../../specs/editor-diagnostics/spec.md)各 1 条。7 个原场景逐字保留且顺序不变，增加 8 个场景。其余 71 条要求未改。[归档前](../../../../build/I02-D02-T04/final-verify/readback.log)和[归档后](../../../../build/I02-D02-T04/final-verify/post-sync.log)回读均无待合并项。
- **归档**　移前严格校验[本项](../../../../build/I02-D02-T04/final-verify/before-change.json) 1/1、[主规格](../../../../build/I02-D02-T04/final-verify/before-specs.json) 57/57、[全量](../../../../build/I02-D02-T04/final-verify/before-all.json) 58/58。[移前进度](../../../../build/I02-D02-T04/final-verify/list-before.json) 17/19，8.2 包含归档，8.3 依赖移后核查。按维护者指定的顺序执行 `openspec archive persist-main-view-shadow-settings --skip-specs --yes --json`。[回执](../../../../build/I02-D02-T04/final-verify/archive.json)确认未重复合并。[移前](../../../../build/I02-D02-T04/final-verify/before-move.json)与[移后](../../../../build/I02-D02-T04/final-verify/after-move.json)的元数据、提案、设计、任务、三份增量及签收阅读副本共 8 件，重定位链接前逐件字节及摘要相同。
- **追溯与复查**　[只重定位链接](../../../../build/I02-D02-T04/final-verify/relocated.log)后，从签收原件直接生成的文本与[阅读副本](review-signed.md#b5-signoff)逐字节相同，SHA-256 为 `4dfd78f4a57bdc72019b6f407fe5ff5ff3558b25388913e370a82fd9b0074eaa`。[链接](../../../../build/I02-D02-T04/final-verify/links-moved.log)、[工件](../../../../build/I02-D02-T04/final-verify/proof.log)及[签收输入](../../../../build/I02-D02-T04/final-verify/guard-moved.log)核对通过。[活动列表](../../../../build/I02-D02-T04/final-verify/list-after.json)为空。移后[主规格](../../../../build/I02-D02-T04/final-verify/after-specs.json)、[全量](../../../../build/I02-D02-T04/final-verify/after-all.json)严格校验均通过 57/57。
- **承接关系**　[前置 T03](../2027-01-01-classify-model-refresh-and-preserve-overrides/tasks.md#archive-result)已归档。本 change 完整承接 [I02-D02-T04](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t04)，无拆分遗漏。[试用 17](../../../../Docs/Iteration/Active/I03-EditorRendering.md#experience-checks)的普通阴影、PCF 512 和接触阴影跨会话恢复已验证，逐灯预算与指南对应 [I01-D02-T04](../2026-12-29-organize-world-shot-and-render-settings/tasks.md#L135)，由 [I03-D02-T06](../../../../Docs/Iteration/Active/I03-EditorRendering.md#i03-d02-t06) 串联。下一可调度项为 [I02-D02-T05](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02-t05)，核对三类导出及其回执。T05 和 [D02 整体验收](../../../../Docs/Iteration/History/I02-ProjectAssets.md#i02-d02)仍待完成，[I02](../../../../Docs/Iteration.md#i02) 继续保留在活动计划。

**最终结论**　19/19 项完成。OpenSpec verify 三项收尾提示均已解除，未关闭问题、警告和建议均为 0，无跳过的核对维度。验证限制见[终验记录](#final-verify)。[复位前检查](../../../../build/I02-D02-T04/final-verify/guard.py)通过后按[模板](../../../../Docs/CodeReview.md.tpl)复位。未启动下一项，Git 由维护者提交。
