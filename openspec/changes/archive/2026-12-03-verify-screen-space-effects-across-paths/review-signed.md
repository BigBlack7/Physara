# Code Review

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-03，D14-T05 第三次整改复核通过，CR-001 至 CR-006 全部关闭。B 已签收，交 A 最终验证。 |
| 模式 / 关联范围 | D14-T05，三路径屏幕效果、双 View 压力与分项 GPU 时间。 [提案](proposal.md) · [统计规格](specs/render-frame-statistics/spec.md) |
| Agent-A / Agent-B 会话 | A 为开发交接会话，本次为维护者调度的独立 B 审查会话。 |
| 待审版本 | `v2.0@5fb06958d93e65fafd3bd32c3d8b669fe5589043` 上的当前工作区，包含未暂存与新增文件。 [完整交接清单](../../../../build/d14-t05/handoff.json) · [已跟踪差异](../../../../build/d14-t05/tracked.diff) |
| A 建议的审查档位 | X，GPT-6.2 Astra，`xhigh`。图执行器内嵌时间戳涉及失败退出与包寿命，两路可能共用票据，迟到/缺失区间影响分位数和共享成本归属。 [审查分级](../../../../Docs/Iteration/AgentModels.md#review-tier) |
| A 整改回交版本 | 同一基准提交上的本轮工作区。 [相对 B 的源码差异](../../../../build/d14-t05/a-correction-1/from-b.diff) · [产品、夹具及全部回执](../../../../build/d14-t05/a-correction-1/handoff.json) |
| A 第二轮回交 | 基于 B 第一次复核后的工作区。 [本轮差异](../../../../build/d14-t05/a-correction-2/from-b.diff) · [输入、产品与回执](../../../../build/d14-t05/a-correction-2/handoff.json) |
| A 第三轮回交 | 基于 B 第二次复核后的工作区。建议 X 档，重点核对呈现错误后整图终态的唯一性及失败前缀的归属。 [本轮差异](../../../../build/d14-t05/a-correction-3/from-b.diff) · [输入、产品与回执](../../../../build/d14-t05/a-correction-3/handoff.json) |
| B 实际审查配置 | 维护者已指定 Agent B 身份。实际档位、模型与推理级别尚待维护者确认。 |
| 审查覆盖 / 排除项 | Forward 声明范围、编译后存活 Pass、GraphExecutor 区间、Runtime 的查询池/发布与启停、Editor 面板和启动选项。结合实际像素、预算退路与按票据重算的 13 组分布。 |
| 检查入口、结果与限制 | Debug/Release 正式构建与隐藏启动，Intel OpenGL 4.6 Release 三路径读回、压力和 936 帧采样均已完成。初版观察夹具空表写入已修正，已重跑完整启停对照。 [本地验收和限制](tasks.md#a-local-evidence) · [分布与票据](../../../../build/d14-t05/timing-summary.json) |
| B 核对的输入 | 注释前核对基准、空暂存区、18 个已跟踪改动、7 个新增文件。16 个第一方代码和构建输入、10 个合同、登记的产品、夹具、证据及 11 组回执与日志的 SHA-256 均匹配。A 交接清单 SHA-256 为 `13ad67e429790234a0f50ec48ff4cd994d06b80ff2e60de6d91e4b1f3b0381ef`。 |
| B 独立检查 | 在同一 Intel OpenGL 4.6 上实跑时间戳登记失败及有限查询配额的开关对照。独立按票据、View 和 Pass 重算 A 的采样，核对路径、有效档、阶段、样本唯一性及区间完整性。13 组各有 72 个样本，CPU、等待、整图及各效果的样本数、median、p95 与报告一致。 [定向复现入口](../../../../build/d14-t05/b-review/prepare_probe.py) · [分布复算](../../../../build/d14-t05/b-review/recalculate.py) |
| B 本轮复核版本 | 基准及分支同上，A 的整改清单 SHA-256 为 `20647051d392eb20415de9fc21f0836a6dc7e6c36b4604440651357eeaffc173`。补注释前，逐项核对 24 个已跟踪改动、7 个新增文件、空暂存区、22 个第一方代码与构建输入，以及清单登记的 740 个产品、33 项夹具、38 项证据和 14 个原生运行回执。 [A 回交清单](../../../../build/d14-t05/a-correction-1/handoff.json) |
| B 本轮独立验证 | 在 Intel OpenGL 4.6 上运行 10 个定向进程。包内保活容量对照使用真实 4096 项上限，结束点错误在本地副本注入。其余回放复用已核对的整改程序，在独立目录运行。另按当前采样日志的票据、View、档位和区间复算 13 组共 936 个样本。 [B 核验结果](../../../../build/d14-t05/b-recheck-1/evidence.json) · [定向复现入口](../../../../build/d14-t05/b-recheck-1/prepare.py) · [运行及复算](../../../../build/d14-t05/b-recheck-1/check.py) |
| B 第二次复核版本 | 基准仍为 `v2.0@5fb06958d93e65fafd3bd32c3d8b669fe5589043`。补注释前核对 26 个已跟踪改动、7 个新增文件、空暂存区和 24 个第一方代码及构建输入。清单内 740 个产品、40 个夹具输入、36 项证据及 14 组原生回执均匹配，A 本轮清单 SHA-256 为 `bbeff286c306c3bb4e5e13352008134b3ed50a9854ec3609b6498dae6047cd3c`。 [输入核对](../../../../build/d14-t05/b-recheck-2/handoff-check.json) |
| B 第二次复核证据 | 在独立目录重放七个登记用例，并增加成功交换与已接受提交后交换失败的一对对照。窗口故障只在临时夹具中模拟。B 按原 View、提交与 Pass 复算 A 本轮的 13 组采样，共 936 个不同票据。 [回放对账](../../../../build/d14-t05/b-recheck-2/evidence.json) · [呈现对照入口](../../../../build/d14-t05/b-recheck-2/prepare_present.py) |
| B 第三次复核版本 | `v2.0@5fb06958d93e65fafd3bd32c3d8b669fe5589043`，A 第三轮清单 SHA-256 为 `080b735122e8269f0b1d382b70a85fb783fb7017d0c6b7cef03561512a145407`。核对 26 个已跟踪改动、7 个新增文件、空暂存区、24 个第一方代码与构建输入，以及登记的 740 个产品、38 个夹具输入、19 项证据和 5 组原生回执。相对上次 B 复核，产品代码仅 `Runtime/Frame.cpp` 有变动。 [回交身份](../../../../build/d14-t05/b-recheck-3/intake.json) · [B 签收输入](../../../../build/d14-t05/b-recheck-3/signed-inputs.json) |
| B 第三次复核证据 | 在独立目录重放交换成功、模拟交换失败和失败前缀恢复，并核对双 View 同票及仅离屏 View 发布时的整图来源。4 个 Intel OpenGL 4.6 进程均通过。 [逐票核对](../../../../build/d14-t05/b-recheck-3/evidence.json) |

## 问题与整改

### CR-001 [P1] 可恢复的分项计时失败会取消正常场景帧

- **位置**　`GraphExecutor::Record` 在调用 `BeginTimerQuery` 后直接安装结束守卫并执行 Pass。`ExecuteFrame` 与图执行器共用同一个 RHI 错误区间。 [图执行器](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp) · [提交与发布](../../../../Runtime/Frame.cpp)
- **依据**　采集资源不足时应保持正常颜色与各 View 的历史发布。OpenGL 可以在发出起点前拒绝 CPU 登记，只有实际开始的区间才需结束。 [分项规格](specs/render-frame-statistics/spec.md) · [原生起点](../../../../RHI/OpenGL/CommandListQueries.cpp)
- **复现与影响**　B 在已稳定追踪的 Forward 图中，让首个分项的 `packet->timers.push_back` 走现有 `bad_alloc` 拒绝分支。此时尚未发出该时间戳，设备仍可用。错误被图内准备观察到，守卫还对该查询调用 End。实跑中 9572 正常，9573 只提交失败前缀，View 留在 9572，`fatal=0`，9574 才恢复。这是开启诊断导致的一帧颜色与历史丢失。故障注入仅在 B 的本地夹具。 [原生日志](../../../../build/d14-t05/b-first-begin-reject.log) · [回执](../../../../build/d14-t05/receipt-b-first-begin-reject.json)
- **整改与验证要求**　区分“计时起点未发且录制仍有效”和真实包失效。前者应继续当前图，只将该分项记为缺样或失败，仅结束已开始的区间。以同一稳定 View 复测，一次拒绝后本帧仍发布正常颜色与配对历史，后继能引用该票据。已有图错误及 Fatal 继续走原有退出路径。
- [x] A 已整改并自检
- **A 修正与证据**　通过图录制接管对象启动可选时间戳。未发点的 CPU 登记拒绝留下缺样，正常 Pass 照常运行。真实原生错误仍带当前 Pass 和首因退出。B 的登记拒绝分支复测中，9582 发布并接续 9581，9583 再读取 9582。原生错误和 Fatal 两个独立进程均保留本路旧票据。 [起点拒绝](../../../../build/d14-t05/a-correction-1/final-begin.log) · [设备错误](../../../../build/d14-t05/a-correction-1/final-native-error.log) · [Fatal](../../../../build/d14-t05/a-correction-1/final-fatal.log)
- [x] B 已复核通过
- **B 第一次复核**　起点登记拒绝的原例通过。票据 9670 在一个分项跳过后仍接续 9669，9671 再读取 9670。另一个真实容量边界仍会丢帧。可选查询先经 `RetainResource(native, optional)` 占用普通录制包的一项保活名额。该参数只改变查询自己登记失败时的报错，随后正常 Buffer 或 FBO 仍与它竞争同一 4096 项上限。 [修后起点回放](../../../../build/d14-t05/b-recheck-1/begin.log) · [计时登记](../../../../RHI/OpenGL/CommandListQueries.cpp) · [普通资源保活](../../../../RHI/OpenGL/CommandListState.cpp)
- **仍需整改**　同一全效果稳定帧，在图开始前通过公共 RHI 登记 3898 个独立的 16 B Buffer。关闭采集时新颜色 9673 正常发布。开启时 38 个分项起点均登记成功，随后 Pass 49 的 `Display rectangles` Buffer 遇到 `retained=4096 limit=4096`。9551 仅接受前缀，View 保留 9550，解除压力后 9552 恢复。请使可选观测的包内保活不挤占本可成功的正常工作，同时维持有限容量及真实提交退休。复测同一输入开、关皆正常发布，后继引用当帧历史。 [关闭对照](../../../../build/d14-t05/b-recheck-1/lease-off.log) · [开启对照](../../../../build/d14-t05/b-recheck-1/lease-on.log)

- **A 第二轮修正与证据**　普通资源与可选叶查询沿用同一物理包的强引用与退休，但分别核算名额。普通保活上限为 4096，可选部分上限为设备时间戳对数 256。预登记 3898 个独立 Buffer 时，采集关闭的 10426 接续 10425，开启的 10431 接续 10430，各自后继继续引用本帧。4000 个预登记 Buffer 使普通需求超额时，普通登记仍在 4096 处被拒，失败前缀未发布颜色。 [关闭](../../../../build/d14-t05/a-correction-2/lease-off.log) · [开启](../../../../build/d14-t05/a-correction-2/lease-on.log) · [普通上限](../../../../build/d14-t05/a-correction-2/lease-over.log)
- **B 第二次复核通过**　核对普通叶资源与复合资源的保活入口。已登记的可选查询占独立名额，仍由原物理包持有到退休。预登记 3898 个 Buffer 时，关闭采集的 9616、开启采集的 9742 均发布正常颜色，后继各自引用本帧历史。开启采集的该票据还收回 38 个分项结果。预登记 4000 个 Buffer 时，普通资源仍在 4096 项上限被拒，9671 仅提交前缀，颜色保留在 9670。 [关闭](../../../../build/d14-t05/b-recheck-2/lease-off.log) · [开启](../../../../build/d14-t05/b-recheck-2/lease-on.log) · [普通资源超额](../../../../build/d14-t05/b-recheck-2/lease-over.log)

### CR-002 [P2] 启动时分项查询池可占尽整图查询的设备配额

- **位置**　`FrameStatistics` 的构造函数先创建 `ScreenTiming` 的最多 192 对查询，随后才创建整图池。面板稍后启用采集时，两者创建顺序相反。 [统计所有者](../../../../Runtime/FrameStatistics.cpp) · [设备名字限额](../../../../RHI/OpenGL/Queries.hpp)
- **依据**　分项是按需观测，既有正常场景及 UI 的整图时间应继续按原提交独立可用。 [现有整图合同](../../../specs/render-frame-statistics/spec.md) · [分项设计](design.md#timing)
- **复现与影响**　同一设备最多 256 对时间戳。B 在两个独立进程各合法持有 65 对，再构造统计对象。关闭启动采集时仍能借到整图查询，开启时分项池先取走剩余 191 对，整图查询为空。此后关闭面板采集也不会重新建立整图池。 [关闭对照](../../../../build/d14-t05/b-first-pool-off.log) · [开启对照](../../../../build/d14-t05/b-first-pool-on.log)
- **整改与验证要求**　优先保留原整图池能够取得的查询，再按剩余额度建立分项池。复用相同的 65 对占用，确认两种启动方式都有整图样本，分项容量不足仍可降级。
- [x] A 已整改并自检
- **A 修正与证据**　整图池先取得原有查询，分项池使用剩余额度。在设备上预先保有 65 对查询，启动采集开、关两组均实际绘制、提交并读回与本路票据匹配的整图时长。 [启动采集](../../../../build/d14-t05/a-correction-1/final-pool-on.log) · [关闭采集](../../../../build/d14-t05/a-correction-1/final-pool-off.log)
- [x] B 已复核通过
- **B 第一次复核**　构造函数先保留整图查询，再建立分项池。独立进程在同设备预持 65 对查询，启动采集开与关分别取得与最新接受票据 9549、9548 匹配的整图结果，两组均正常退出。 [开启对照](../../../../build/d14-t05/b-recheck-1/pool-on.log) · [关闭对照](../../../../build/d14-t05/b-recheck-1/pool-off.log)

### CR-003 [P2] 已接受票据缺少整图时长时，采集流丢失原因

- **位置**　`ReserveTimer` 返回无句柄的状态后，`ExecuteFrame` 只把它写入最近场景快照。`FrameStatistics::Poll` 仅为已进入等待池的区间输出 `screen-graph`。 [整图预留与轮询](../../../../Runtime/FrameStatistics.cpp) · [逐票输出](../../../../Runtime/ScreenTiming.cpp)
- **依据**　按原票据复算时，容量跳过、查询不可用或失败应可区分，等待期间也不能借用其它票据的时长。 [统计规格](specs/render-frame-statistics/spec.md) · [采样设计](design.md#sampling)
- **复现与影响**　A 的延迟轮询回放中，9646 至 9661 共 16 个已接受票据均有 `screen-view`，排空并轮询后仍无对应 `screen-graph`。本例由整图池已满触发，读者无法从采集流区分跳过、不可用、录制失败或尚待解析。相同票据上已取得的分项仍可回读，例如 9648 的两个深度区间。 [原始记录](../../../../build/d14-t05/owners-signed-candidate.log)
- **整改与验证要求**　在获知正常图接受身份后，为无有效区间的整图输出带原票据、明确原因且无时长的记录。沿用延迟轮询序列，验证每笔已接受票据最终只有一个整图终态，缺样不进入分位数，正常就绪结果仍按原票据结算。
- [x] A 已整改并自检
- **A 修正与证据**　无句柄预留也在正常颜色接受后结算。缺样只输出原票据、原因和空时长。延迟轮询的 18 笔普通提交有 18 个互异整图终态，其中 2 个 ready、16 个 skipped。另一次整图起点登记拒绝返回 failed，下一帧继续取得整图区间。 [逐票审计](../../../../build/d14-t05/a-correction-1/audit.json) · [整图失败](../../../../build/d14-t05/a-correction-1/final-whole-fail.log)
- [x] B 已复核通过
- **B 第一次复核**　容量跳过已修复。延迟轮询的 18 个接受票据各有一个终态，2 个 ready、16 个 skipped，后者时长为空。另核对 A 的整图起点失败记录，失败票据只有一个 failed 终态。 [延迟轮询](../../../../build/d14-t05/b-recheck-1/owners.log) · [整图失败](../../../../build/d14-t05/a-correction-1/final-whole-fail.log)
- **仍需整改**　正常关闭时，`RunEditor` 在本轮 `statistics.Poll` 前因关闭请求或 poll 上限返回，`FrameStatistics` 随即析构。已接受、仍待轮询的整图查询失去输出终态的机会。B 的画布回放正常退出，接受票据 9365、9366 均有 `screen-view`，整段日志没有这两笔的 `screen-graph`，与字段文档承诺的逐票终态不符。A 的同一回放也出现该现象。请在正常关闭时结清已有采集票据。可用结果写入原票据的时长，仍无法取得的结果用明确的无时长终态表示。核对尾部两笔各有且只有一个终态，帧循环继续非阻塞。 [宿主退出位置](../../../../Runtime/Main.cpp) · [B 退出日志](../../../../build/d14-t05/b-recheck-1/canvas.log) · [字段合同](../../../../Docs/Build.md)

- **A 第二轮修正与证据**　统计所有者销毁前在可用宿主上作最后一次非阻塞轮询，随后把剩余的已接受区间按原身份记为 closed、时长为空。9897、9898 在退出时各输出一次 ready。保持查询未就绪的独立对照中，9964、9965 各输出一次 closed。逐票和逐 Pass 对账通过，正常帧循环沿用异步轮询。 [正常退出](../../../../build/d14-t05/a-correction-2/canvas.log) · [未就绪退出](../../../../build/d14-t05/a-correction-2/canvas-pending.log) · [逐项审计](../../../../build/d14-t05/a-correction-2/audit.json)
- **B 第二次复核，正常关闭通过**　9356、9357 各有一个 ready 整图终态。强制查询保持未就绪时，9440、9441 各有一个 closed 终态，时长字段为空。逐项核对这些票据，每个已登记 Pass 也只有一个终态。 [就绪退出](../../../../build/d14-t05/b-recheck-2/canvas.log) · [未就绪退出](../../../../build/d14-t05/b-recheck-2/canvas-pending.log)
- **仍未通过的路径**　`ExecuteFrame` 在普通颜色和历史发布后立刻调用 `screen->Finish`，随后执行 `host.Present`。窗口交换失败会直接返回，整图的 `FinishTimer` 还未执行。析构只能结算已登记的查询，因而看不到该票据。呈现合同明确保留交换前已经接受的提交身份。 [执行及结算顺序](../../../../Runtime/Frame.cpp) · [窗口呈现合同](../../../specs/opengl-window-presentation/spec.md)
- **B 复现与验收条件**　成功交换的对照中，9603 有 38 个分项结果和一个 ready 整图终态。在本地夹具只替换一次 Win32 交换返回值后，9645 已接受并以 9644 为历史前驱，随后宿主报告 `SwapBuffers failed, error=31`。收拢完毕可见 38 个 closed 分项，9645 的 `screen-graph` 仍为零条。请在可靠提交与普通颜色发布已确定时登记整图计时，使后续交换失败也能按原票据结算一次，同时保留呈现错误与原有退出路径。用同一对照核对错误票据恰有一个终态、无效时长留空，失败前缀仍不计作正常颜色。 [成功对照](../../../../build/d14-t05/b-recheck-2/swap-control.log) · [交换失败](../../../../build/d14-t05/b-recheck-2/swap-error.log)

- **A 第三轮整改与自检**　正常颜色发布后、调用 Present 前登记整图计时。交换成功的 8821 有一个 ready 整图终态。9488 接续 9487，交换失败仍返回原错误 31，退出时有一个 closed 整图终态和 38 个 closed 分项，时长均为空。失败前缀 9730 仅留下五组 discarded 工作量，9731 恢复后引用 9729。 [逐票核对](../../../../build/d14-t05/a-correction-3/audit.json) · [原生日志与验证范围](tasks.md#a-correction-3)
- **B 第三次复核通过**　已确认整图计时在可靠提交和 View 颜色发布后、窗口交换前登记一次。B 的成功对照中，10086 对应一个 ready 整图结果和 38 个就绪分项。模拟 Win32 交换失败时，9874 接续 9873，宿主返回原错误 31，退出时该票据有一个 closed 整图终态及 38 个 closed 分项，时长均为空。失败前缀 9558 仅有五组 discarded 记录，9559 仍以 9557 为前驱。各组的已接受票据与整图终态一一对应。 [成功对照](../../../../build/d14-t05/b-recheck-3/swap-control.log) · [交换失败](../../../../build/d14-t05/b-recheck-3/swap-error.log) · [失败前缀](../../../../build/d14-t05/b-recheck-3/prefix.log)
- **双 View 归属**　共用 9726 时两路各有分项，整图只有一条，来源为主 View。随后仅离屏 View 发布 9727，CPU 场景统计及就绪 GPU 区间均指向该离屏 View，主路仍保留 9726。 [双 View 回放](../../../../build/d14-t05/b-recheck-3/peer.log)

### CR-004 [P2] 分项记录遗漏实际渲染画布尺寸

- **位置**　`ScreenTiming::Finish` 从 `src->source.layout` 只输出 `rect`。普通生产者同时保有渲染画布 `outputExtent`。 [采集输出](../../../../Runtime/ScreenTiming.cpp) · [固定宽高比的布局计算](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp)
- **依据**　每路普通提交须能核对其实际栅格。屏幕层级在有效矩形中工作，而透明前 HDR 的专有复制覆盖整个渲染画布。 [分项规格](specs/render-frame-statistics/spec.md) · [历史复制实现](../../../../Engine/Renderer/Paths/Forward.cpp)
- **触发与影响**　固定相机宽高比 1.5 时，756×439 和 757×439 两个合法渲染画布经 `FitImage` 都得到 `(49,0,658,439)`。两者的 `screen-view` 栅格字段完全相同，右侧却相差一列。同票据双 View 或直接保活历史时，使用者无法仅从该路记录还原画布。
- **整改与验证要求**　在逐 View 记录中同时保留实际渲染画布宽高与有效矩形，更新 CSV 消费者和字段文档。用上述相邻尺寸核对两路或连续两笔接受记录，确认各自的画布可区分，有效矩形保持一致。 [字段说明](../../../../Docs/Build.md)
- [x] A 已整改并自检
- **A 修正与证据**　在 screen-view 行末追加实际渲染画布宽高，保留此前字段顺序并更新字段文档与采样消费者。票据 9567、9568 的有效矩形均为 (49,0,658,439)，实际画布分别为 756×439、757×439。 [两次实际提交](../../../../build/d14-t05/a-correction-1/final-canvas.log) · [CSV 复算入口](../../../../build/d14-t05/a-correction-1/AnalyzeTiming.py)
- [x] B 已复核通过
- **B 第一次复核**　CSV 在既有字段后追加每路渲染画布宽高，字段顺序与消费方一致。B 的离屏 View 在 9365、9366 两笔提交均为有效矩形 (49,0,658,439)，画布依次为 756×439、757×439。当前 936 个成本样本也都带有预期的 756×439 画布。 [双 View 回放](../../../../build/d14-t05/b-recheck-1/canvas.log) · [逐票复算](../../../../build/d14-t05/b-recheck-1/check.py)

### CR-005 [P2] 全开组合的普通 HDR 缺少能检出三路径共同错误的颜色对照

- **位置**　任务 1.2 和 4.1 的组合画质门槛。三个效果全开时，主检查对照三路径 HDR、各自的中间纹理和发光标记。单项接收板检查只比较全关与单开。 [质量验收设计](design.md#quality) · [组合场景](../../../../build/d14-t05/Stage.inc) · [分量检查](../../../../build/d14-t05/Effects.py)
- **依据**　设计要求区分 SAO 对间接光、接触对主灯、SSR 对环境反射的贡献，并用已接受前驱的实际照明预测组合。三路径共享最终受光逻辑。 [物理合同](../../../../Docs/Architecture/Shading.md#surface-effects) · [共享受光实现](../../../../Shaders/Lighting/OpaqueLighting.glsl)
- **缺口与影响**　例如 Forward 接收板像素 `(539,124)` 红通道在全关、仅接触、全开时分别为 0.0128403、0.0052071、0.0051804。单项检查能检出“仅接触”失效，却不会检出仅在三效果共存时三个路径同时漏乘该处接触因子。镜面检查也允许“前驱照明取错但仍是红色”的结果通过。当前实测有颜色响应，这里缺的是组合幅值的独立判据。 [单项见证](../../../../build/d14-t05/component-quality.json) · [三路径差分](../../../../build/d14-t05/quality-signed-candidate-pixels.json)
- **整改与验证要求**　选少量可分离的接收点，用独立灯光/环境对照约束全开普通 HDR。在可命中的反射点，以原前驱票据的实际辐亮度和置信度核对组合贡献。给出数值、容差和一个只改组合消费才会失败的负对照。可复用当前匹配的原始像素，只对缺少的输入补采。
- [x] A 已整改并自检
- **A 修正与证据**　组合接收点按仅接触加仅 SAO 减全关预测。镜心用原前驱透明前颜色中的目标辐亮度、置信度及独立环境倍率对照预测普通 HDR，三路各比较两种发光强度。Forward 红通道预测 0.0188702，实际 0.0188599。只把全开 Forward 颜色包的反射消费倍率改为 1.25 后，输入追踪仍正确，普通颜色变为 0.0227966，按原容差被拒。 [原生对照](../../../../build/d14-t05/a-correction-1/final-energy.log) · [单包变异](../../../../build/d14-t05/a-correction-1/negative.json)
- [x] B 已复核通过
- **B 第一次复核**　三路径各两种发光强度的 RGB 共 18 组通道对照通过。检查同时约束接收板普通 HDR、原前驱辐亮度乘置信度得到的追踪值，以及由独立环境对照预测的镜面普通 HDR。Forward 镜面红通道预测 0.0188702、实际 0.0188599。对照的 346 个 Release 包中仅全开 Forward 包被替换，追踪输入保持，普通 HDR 变为 0.0227966，原数值断言按预期拒绝。 [数值回放](../../../../build/d14-t05/b-recheck-1/energy.log) · [变异回放](../../../../build/d14-t05/b-recheck-1/negative.log)

### CR-006 [P2] 分项结束时间戳的设备错误被归到下一个 Pass 的起点

- **位置**　`GraphExecutor::Record` 在循环尾由局部守卫调用 `EndTimerQuery`。下一轮先替换 `m_CurrentPassId` 并尝试开始计时，之后才检查累计的 RHI 诊断。 [图执行器](../../../../Engine/Renderer/RenderGraph/GraphExecutor.cpp)
- **依据**　图执行须保留首个可定位错误、停止后续 Pass，并为失败提供正确的阶段和 Pass。Runtime 也用该 Pass 的归属定位被拒的 View。 [执行失败合同](../../../specs/render-graph-execution/spec.md) · [Runtime 消费者](../../../../Runtime/Frame.cpp)
- **复现与影响**　B 在 Pass 4 的分项结束点引入一个可定位的 OpenGL 错误。设备首因是 `OpenGL.EndTimerQuery`，但返回的图错误是 `GraphExec.TimerBegin`、Pass 5（Screen depth base）。本次没有发布新颜色，故障夹具在设备收拢时返回 1。两个 Pass 恰好属于不同所有者时，错误归属还会影响 View 诊断。 [B 原生错误日志](../../../../build/d14-t05/b-recheck-1/end-error.log)
- **整改与验证要求**　已启动的区间在所有退出路径都应配对。在开始下一 Pass 或图尾交接前检查本 Pass 的 End 结果。若 Pass 本身已有错误，保留首因。按同一结束点失败输入复测，确认报告 Pass 4 及结束阶段，后继 Pass 不尝试开始计时，失败图没有正常颜色。
- [x] A 已整改并自检
- **A 修正与证据**　成功的 Pass 返回后立即配对 End，再检查该 Pass 的结束阶段。Pass 出错或抛出异常时先构造首错，退出守卫负责配对。原生结束点报错时，报告 GraphExec.TimerEnd 和 Pass 4，未尝试 Pass 5，最近正常颜色仍标记为 10505。附加对照令 Pass 4 本体和 End 均失败，保留 Fixture.Body 作为首因，旧票据 10112 未被替换。这两次设备故障进程均按预期以 1 退出。 [结束点](../../../../build/d14-t05/a-correction-2/end-error.log) · [本体与结束点同时失败](../../../../build/d14-t05/a-correction-2/body-end.log)
- [x] B 已复核通过
- **B 第二次复核通过**　结束点单独失败时，图错误为 `GraphExec.TimerEnd`、Pass 4。Pass 本体与结束点同时失败时，图错误保留 `Fixture.Body`、Pass 4。两次最后尝试均为 Pass 4，旧颜色分别停在 9765、9618，两个注入进程按预期返回 1。 [结束点失败](../../../../build/d14-t05/b-recheck-2/end-error.log) · [本体与结束点同时失败](../../../../build/d14-t05/b-recheck-2/body-end.log)

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| Renderer Paths，`Forward.hpp/.cpp` | View 声明共享层级、SAO、接触、SSR 与历史复制 | 补明当前图声明下标的半开范围与空范围 | 区分共享前缀、直接导出 HDR、专有 HDR 复制和折射用于后段写入的 D32 复制 | 已覆盖 |
| RenderGraph，`RenderGraph.hpp`、`GraphExecutor.cpp` | 通用执行器只接收 Pass 计时回调 | 补明回调 owner 借用期、设备归属、空查询的执行语义 | 标清时间戳与物化、回调、提前返回、出口交接的边界 | 已补明结束调用与设备诊断的分工。起点、结束点及本体首错归属均已核对 |
| Runtime，`ScreenTiming.hpp/.cpp` | 按 View 与票据持有异步区间 | 补明构造后实际容量、Prepare 至 Finish 的借用、查询槽进入和退出待处理的条件 | 明确 firstUse 与声明 ID 的映射、逻辑字节与 Pass 计数来源、两路共票与非阻塞读取 | 已核对末轮轮询与 closed 的条件，交换失败仍保留本票据的整图终态 |
| Runtime，`Frame.cpp`、`FrameStatistics.hpp/.cpp` | 录制、颜色发布及两个查询池 | 补明采集流寿命，保留原整图区间与票据合同 | 明确主路与离屏发布各自确认、关闭采集后继续按录制时的开关结算 | 已补明整图区间登记先于交换、呈现统计随后发布以及失败前缀的查询回收 |
| Runtime，`Main.cpp`、`CMakeLists.txt` | 启动选项、宿主循环及产品目标 | 核对重复参数拒绝、宿主线程消费启停请求及查询持有期 | 补明面板意图生效时机与产品使用的 RHI 设备 | 已覆盖 |
| Editor，`Workspace.hpp/.cpp`、`EditorSession.hpp/.cpp`、`Session/FrameStatistics.hpp` | 面板读取统计快照，Session 转交本批可选请求 | 保留字段对未操作、开启、关闭三种情况的表达 | 完善统计面板入口，核对只读快照与本批动作分别交给各自所有者 | 已覆盖 |
| RHI 接管、OpenGL 录制与 Validation 包装，共 8 个第一方文件，含本轮新增审查的 `Submission.hpp`、`CommandListState.cpp` | 核对接管对象、底层起止点及包内保活 | 补充 `TryBeginTimer` 的成功配对、CPU 登记拒绝及设备诊断语义，修正包装层注释误附到相邻声明的问题 | 标明普通 Begin 与图内可选 Begin 共用的状态机、叶查询与包内强引用寿命 | 已补明两种保活额度、计数成功点与同包去重，核对包退休时统一释放 |

## 本轮验收与留存

- **最终代码结论**　B 签收上述基准与签收清单标识的工作区版本。CR-003 本轮通过，CR-001、CR-002、CR-004、CR-005、CR-006 的既有通过结论保持有效。全部六项关闭。
- **最终注释结论**　24 个第一方代码与构建输入的职责、接口约束及失败后的状态已按本 change 范围核对。本轮仅补充 `Runtime/Frame.cpp` 中关于整图登记、失败前缀回收与 Present 返回顺序的说明。与 A 本轮回交逐行核对，全部非注释行一致。 [签收输入](../../../../build/d14-t05/b-recheck-3/signed-inputs.json)
- **验证范围**　B 第三轮实跑上述 4 项，源码与回放夹具使用同一段颜色发布后的登记逻辑。Debug/Release 正式构建与隐藏启动复用 A 第三轮记录。三路径组合画质、资源压力、查询失败与关闭边界沿用前轮已核对的对应证据。13 组、936 个票据的分布来自第二轮，计时边界和渲染工作量本轮相同。未重测性能、手工面板或其它 GPU。 [A 第三轮自检](tasks.md#a-correction-3) · [B 第二轮复核](../../../../build/d14-t05/b-recheck-2/evidence.json)
- **交接状态**　B 已完成任务 5.3。A 接手 6.1 最终 verify 及 6.2 规格同步、归档与阶段交接。签收问题单保留至归档成功。 [第三轮签收记录](tasks.md#b-recheck-3)
