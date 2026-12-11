# Tasks

## 1. 产品入口、场景与固定运行条件

- [x] 1.1 在正式 `Physara` 启动解析中接入采样选项组，沿用宿主的窗口尺寸和 VSync 请求。用 `--help`、一组可启动参数及一组代表性冲突核对提示与退出码，覆盖新采样选项和普通参数同时存在的兼容入口。 [Runtime 规格](specs/runtime-lifecycle/spec.md)
- [x] 1.2 从同一 `RunProduct` 装配触发编辑器场景打开。用默认内存布局、物理预览和固定交互范围运行，普通启动继续恢复本机布局。用带既有布局的隔离配置验证从其他当前目录打开实际资源树、同一 Profile 的文件保持原字节，以及缺失或损坏场景返回实际失败。 [场景和工作区](design.md#startup-configuration)
- [x] 1.3 从负责发布的 owner 取得场景原字节 SHA-256、已采用资产与 Shader、产品及构建身份、宿主和有效显示条件。以第一方参考场景核对实际打开文件及依赖身份，并在同一测试路径换用内容不同的有效场景副本，确认身份跟随实际采用的字节。记录独立驱动版本的来源、能复用的已有清单及缺失项。 [输入身份](design.md#input-identity)

## 2. 合格帧、冻结条件与退出

- [x] 2.1 在正式帧循环按当前主 View、已接受提交和同票据交换推进准备、预热与采样。验证冷打开中的未就绪/安全 UI、旧快照和接受但未交换的轮次保持原身份。分别核对最后一笔预热和第一/最后一笔采样的票据，达到样本数即停止新增录制。
- [x] 2.2 按本次接受结果确认相机、栅格、VSync、渲染路径、AA/效果、扩展材质及灯表和实际 Froxel 模式。以一个带扩展项和灯的工作集及一个减少应交付工作的对照判定合格与无效。核对同一计数下错误的实际配置也能被识别，并用匹配的既有全灯表证据或受控回执核对合法 fallback 的工作量口径。 [有效配置与工作集](design.md#input-identity)
- [x] 2.3 接入准备/采样无进展时限、窗口关闭及 Fatal 退出的正常收拢。在代表性未就绪路径核对有界失败、首因与已有样本。通过有在途提交时的关闭检查证明资源继续由原有退休链处理。等价的既有设备失败验收只在路径和构建输入匹配时引用。 [阶段与收尾](design.md#sampling-phases)

## 3. 统计归属、异步结算与报告

- [x] 3.1 从接受快照及宿主轮次收集 CPU 区间、FrameSlot 背压、分类等待、PresentWait、分配/上传/绑定和驻留。用槽忙后恢复的一段日志独立核对等待与交换各归本轮/本票据；用冷到暖变化核对 native 创建、上传、复用与逻辑容量的单位和范围。CPU 合计纳入图声明，嵌套子区间保留可分辨的口径。 [成本归属规格](specs/render-frame-statistics/spec.md)
- [x] 3.2 沿现有计时池逐项消费就绪或失败区间，最后一帧后非阻塞结算。用一组带预热、迟到、同轮多结果和容量缺样的受控序列检查原票据归属，覆盖最后采样后的到达与有界未就绪。将计时配对和真实 GPU 收拢分别以可复算数据和原生退出回执核对。 [GPU 计时与报告](design.md#metrics-and-report)
- [x] 3.3 输出版本化 JSON 并补齐 `Docs/Build.md` 的启动示例、范围与退出说明。独立解析一组有奇偶样本量和一个空 GPU 分布的结果，复算 median/p95，区分实测零和缺样。检查输出错误返回失败，正式程序在成功刷新报告后返回 0。报告样本和格式化成本各有明确的收集边界。 [报告规格](specs/render-frame-statistics/spec.md)

## 4. A 本地原生验收与交接

- [x] 4.1 构建当前正式产品并用普通启动检查编辑器及配置匹配的 Shader。以当前可用且已验收的 Windows x64/OpenGL 4.6 设备、Release 产品、第一方 Forward 参考场景、固定窗口、VSync 0 和同一配置连续独立运行两次，计划每组 120 帧预热、240 个样本。核对实际像素、配置与工作集匹配、精确帧数、有效原生整图 GPU 样本和各分布，按输出逐项复算；观察时长波动并记录设备/驱动及 UI 范围。 [第一方参考资产](../../../../Assets/README.md#forward-参考场景) · [当前 Native 基线](../2026-12-11-verify-opengl-baseline-conformance/coverage.md)
- [x] 4.2 用一组已有或派生的固定文档，经同入口短跑 Deferred 与 1:1 HDR TAA，核对稳定阶段、扩展材质与灯的实际交付。画质见证使用同一配置的既有匹配输出或单独的正常 View 捕获，捕获工作在计时区间之外。用一次采样期间的实际 resize 或 DPI 变化核对尺寸漂移拒绝，若使用 2560×1600 屏幕则记录实测缩放、客户区和 View 栅格。复用 D17-T01 对相同渲染合同的覆盖，验收止于新采样风险及工作包要求均有证据时。 [既有三路径/AA 验收](../2026-12-11-verify-opengl-baseline-conformance/coverage.md) · [既有跨屏回执](../2026-12-11-verify-opengl-baseline-conformance/tasks.md#公共接口和本机窗口)
- [x] 4.3 在本 change 记录运行命令、源码和实际产物/场景/包身份、结果、复算、匹配复用与覆盖限制。开发验证材料放在 `build/d17-t02/`，采样输出放在 `build/artifacts/d17-t02/`。完成本地检查后，在 `Docs/CodeReview.md` 交接当前候选，按实际的采样归属、画质准入及收尾风险注明 B 审查档位与建议配置，交由维护者调度。 [当前问题单](review-signed.md) · [档位规则](../../../../Docs/Developments/AgentModels.md#review-tier)

## 5. 独立审查、整改与复核

- [x] 5.1 B 在独立会话核对候选输入、实现合同、实际原生链和最小证据，核验可能串票据、掩盖降级或错过退出的路径。按规范完善本次涉及的第一方注释，在当前问题单编号记录发现与依据。 [独立审查流程](../../../../AGENTS.md#review-loop) · [首审登记 CR-001 至 CR-007](review-signed.md#问题与整改)
- [x] 5.2 A 按登记的问题整改并自检。针对原问题复用有效检查或定向重放，更新候选身份和 A 负责的状态。 [首轮整改与本地复验](#a-correction-1) · [CR-006 第二轮整改与自检](#a-correction-2)
- [x] 5.3 B 独立复核剩余问题、受影响的注释和整改证据，按问题单签收明确的最终候选并登记尚未覆盖的范围。A、B 各自在自己的会话填写对应项。 [首轮复核](#b-recheck-1) · [第二轮复核及签收](#b-recheck-2)

## 6. A 最终验证、同步与归档

- [x] 6.1 B 签收后核对签收源码及构建产物、包、场景和实际设备，完成同候选的最终正式 Runtime 原生回放。按两份规格核对完成、失败、等待、GPU 结算与可复算输出，记录当前实跑、匹配复用及局限。 [A 最终验证](#a-final-verify)
- [x] 6.2 核对最终 verify 后将两份增量同步至相应主规格，严格验证 OpenSpec，保持原有需求及场景可查。 [主规格同步](#spec-sync)
- [x] 6.3 在重置问题单前保留签收原文和可读归档引用，保存审查建议、实际 B 配置、整改复核及验收证据。归档 change、检查链接、更新 D17-T02 和下一工作包状态，再按模板复原当前问题单。 [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [归档与复原](#archive-closeout)

<a id="a-local-evidence"></a>
## A 本地验证

### 候选与环境

基准 `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889`。Windows x64 `10.0.26300.10251`，MSVC `19.44.35228`、SDK `10.0.26100.0`，Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。在隔离目录重新配置并构建 Debug/Release 的 `PhysaraRenderer`、`PhysaraEditor` 和正式 `Physara` 目标，使用 D17-T01 签收的同配置依赖库、生成头和 Shader 包。每个配置对 381 个包、31 个生成头与 22 个复用库逐项核对摘要。 [候选输入清单](../../../../build/d17-t02/a-handoff.json) · [Release 构建](../../../../build/d17-t02/release-stack-fix-Physara.log) · [Debug 构建](../../../../build/d17-t02/debug-stack-fix-Physara.log)

Debug 的固定场景首次回放暴露主线程 `__chkstk` 溢出，符号化栈落在正常受光构图的 `ImportTexture`。跨帧统计、设备 Renderer 和显式采样会话改为各自装配点的拥有分配后，Debug 普通隐藏启动、Forward 和去环境的 Deferred + TAA 各自通过，两个采样回放均取得完整原生 GPU 结果。带 IBL 的 Debug Deferred 在该设备上达到 60 秒准备时限，报告环境烘焙待完成并退出 1。Release 同一带 IBL 文档完成采样。 [故障栈](../../../../build/d17-t02/debug-stack-symbols.log) · [Debug Forward](../../../../build/artifacts/d17-t02/debug-sampling-final.json) · [Debug Deferred + TAA](../../../../build/artifacts/d17-t02/debug-deferred-no-ibl.json) · [带 IBL 的 Debug 时限结果](../../../../build/artifacts/d17-t02/debug-deferred-final.json)

### 正式程序回放与复算

`python build/d17-t02/RunNative.py stage smoke hash matrix failures capture fallback no-progress` 从隔离资源树及不同当前目录运行。帮助与参数冲突分别退出 0、2。普通启动写出隔离布局，随后固定采样期间改写过的布局文件字节保持一致。损坏场景退出 1，报告实际路径和解析错误。VSync 1 的两次同路径回放仅改变场景文件尾部一个换行，摘要随读入的字节变化，资产版本和接受画质一致。 [回放入口](../../../../build/d17-t02/RunNative.py) · [损坏输入结果](../../../../build/artifacts/d17-t02/broken-document.json) · [同路径原输入](../../../../build/artifacts/d17-t02/same-path-original.json) · [同路径新输入](../../../../build/artifacts/d17-t02/same-path-changed.json)

两组正式 Forward 均使用第一方参考场景、正常编辑器合成、VSync 0、`1280×720` framebuffer、`1264×643` View 画布和 `857×643` 相机有效矩形。逐行核对原票据、CPU 区间之和、上传与资源池单位，并分别从样本复算下列毫秒值。两组的有效配置、场景及资产摘要、Shader 内容和工作集一致。 [第一组原始报告](../../../../build/artifacts/d17-t02/forward-1.json) · [第二组原始报告](../../../../build/artifacts/d17-t02/forward-2.json)

| 组 | 预热 / CPU / GPU 样本 | CPU 工作 median / p95 | 整图 GPU median / p95 | PresentWait median / p95 |
|---|---:|---:|---:|---:|
| Forward 1 | 120 / 240 / 240 | 2.031 / 2.822 | 3.245 / 5.020 | 0.170 / 0.220 |
| Forward 2 | 120 / 240 / 240 | 2.168 / 2.674 | 3.245 / 4.636 | 0.172 / 0.196 |

- Deferred + 1:1 HDR TAA 的 25 个稳定样本均取得有效 GPU 值。12 个不透明表面中的 1 个扩展项由存活的辅助着色 Pass 交付，3 盏可见灯均入表。独立捕获运行以相同场景、包、画质和显示配置取得 `1264×643` 正常 View PNG，捕获发生在预热阶段。 [正式 Deferred 报告](../../../../build/artifacts/d17-t02/deferred-taa.json) · [捕获依据](../../../../build/d17-t02/capture-witness.json) · [View 像素](../../../../build/artifacts/d17-t02/deferred-taa-view-witness.png)
- Forward+ 正式程序的受控多灯场景生成 10,340 个溢出格并保有全部 83 盏灯。记录单次全表查询的 82 盏局部灯。请求在正交相机上启用物理景深的对照，以及要求扩展材质执行受限 BLEND 的对照，分别以实际生效差异和明确跳过原因退出 1。 [全灯表退路](../../../../build/artifacts/d17-t02/full-table-fallback.json) · [画质拒绝](../../../../build/artifacts/d17-t02/rejected-quality.json) · [扩展项拒绝](../../../../build/artifacts/d17-t02/dropped-extension.json)
- 冷启动会记录安全 UI 轮次。受控原生回放将旧场景快照及接受却缺交换回执的两笔图排除在预热之外，在测量段造成一次槽忙并恢复。单独的 GPU 配对探针覆盖迟到、多结果、旧预热票据、不同 View/栅格、合法零、查询失败及容量跳采。正式回放的最后 GPU 样本经结算取得真实读数，开发回放扣留末帧读数后命中有界等待，独立保留 1 项缺样。 [受控回执与结算](../../../../build/artifacts/d17-t02/capture-and-control.json) · [原查询配对探针](../../../../build/d17-t02/BenchmarkJoinProbe.cpp) · [宿主分类等待探针](../../../../build/d17-t02/controlled-waits.json) · [冷帧分配和上传](../../../../build/artifacts/d17-t02/cold.json)
- 将窗口移向 `2560×1600` 显示器时观察到内容缩放 `1.0→1.5`，以及最后观察的 `1408×720` 客户区/像素状态。运行在固定 View 上收集 87 个有效帧后退出 1。另一路在取得 47 个样本后关闭窗口，保留 `closed_pending` 的原票据，沿同一宿主关闭协议退出。暂停到 60 秒及关闭标准输出分别报告无进展和输出失败。 [显示变化](../../../../build/artifacts/d17-t02/changed-window.json) · [关闭与未收结果](../../../../build/artifacts/d17-t02/closed-window.json) · [无进展时限](../../../../build/artifacts/d17-t02/suspended-window.json) · [报告写入失败](../../../../build/artifacts/d17-t02/closed-stdout.stderr.txt)

本轮结果限于上述设备和本机驱动。GPU 查询失败/缺样及槽忙时序采用受控对照，真实呈现、在途关闭和完成查询采用正式 OpenGL 运行。物理显存量在当前报告标为不可用，按各 owner 使用逻辑/驻留估计口径。D17-T03 负责代表工作负载的画质与成本比较。 [D17-T03](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t03)

A 建议按 X 档使用 GPT-6.2 Astra `xhigh` 独立复核。重点核对接受与交换、跨轮 GPU 回执、效果失配或扩展/灯表减载，以及关闭时未就绪区间的结算。 [当前问题单](review-signed.md) · [档位映射](../../../../Docs/Developments/AgentModels.md#model-mapping)

<a id="a-correction-1"></a>
## A 首轮整改与本地复验

2026-12-11，A 核对 B 补注释后的 23 份输入，集合摘要为 `12d98ee35a1d2bbfb9a74feedfe898abf2a66c6c33e1e74dbda6a3749d165218`。整改候选为原基准 `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889` 加工作区的 27 份第一方源与构建输入，集合摘要 `7d23d97c4aff7a254fcb441cc5160acc5e57d4894c32542d1e2f6f369eeed8e3`。两种配置均重编 `PhysaraPlatform`、`PhysaraEditor`、`PhysaraRenderer` 与正式 `Physara`，逐项核对每种配置的 381 个 Shader 包、31 份生成头、21 个复用库和实跑场景。 [接手输入](../../../../build/d17-t02/a-correction-1/b-intake.json) · [整改候选及原始结果清单](../../../../build/d17-t02/a-correction-1/a-correction-handoff.json)

Windows x64 `10.0.26300.10251`，MSVC `19.44.35228`，SDK `10.0.26100.0`。原生回放使用 Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129`。共验证 34 个进程回放，其中 Release 正式程序 28 个、Debug 正式程序 2 个、受控副本 4 个。按报告逐行复算 CPU、GPU 和窗口交换样本数及分布。 [Release 构建](../../../../build/d17-t02/a-correction-1/release-runtime.log) · [Release 实跑](../../../../build/d17-t02/a-correction-1/native-release.log) · [Debug 构建](../../../../build/d17-t02/a-correction-1/debug-runtime.log) · [Debug 和受控回放](../../../../build/d17-t02/a-correction-1/native-control-and-debug.log)

| 风险 | 复验证据 |
|---|---|
| CR-001、CR-002，实际工作量 | 完整编辑器叠加的 5 个样本每帧 10 次 Draw。缺包零样本，中途撤下叠加的受控回放保留此前 2 帧。正常体积、无色散与薄壁成功，单项及混合体积退路均拒绝并留下源槽与原因。 [完整组](../../../../build/artifacts/d17-t02/a-correction-1/overlay-full.json) · [缺包](../../../../build/artifacts/d17-t02/a-correction-1/overlay-missing.json) · [混合体积退路](../../../../build/artifacts/d17-t02/a-correction-1/volume-mixed.json) |
| CR-003，环境适用性 | 天空、Unlit 和仅透明受光均可合法采样。扣除实际受光帧的 IBL 回执后退出 1，保留相同的场景请求和已观察的受光事实。 [无可见表面的天空](../../../../build/artifacts/d17-t02/a-correction-1/environment-skylit.json) · [仅 Unlit](../../../../build/artifacts/d17-t02/a-correction-1/environment-onlyunlit.json) · [受控缺 IBL](../../../../build/artifacts/d17-t02/a-correction-1/controlled-ibl-omitted.json) |
| CR-004、CR-005，原生路径 | 语法错误退出 2，合法帮助退出 0，合法但缺失或损坏的文件退出 1。中文和 ANSI 936 无法表示的文件名按报告参数回放，原始请求、实开路径和 SHA-256 对得上。 [错后缀](../../../../build/artifacts/d17-t02/a-correction-1/wrong-suffix.stderr.txt) · [目录越界](../../../../build/artifacts/d17-t02/a-correction-1/outside-help.stderr.txt) · [Unicode 重放](../../../../build/artifacts/d17-t02/a-correction-1/unicode-outside-acp-again.json) |
| CR-006、CR-007，失败留存 | 扩展项拒绝保留已观察的 3 盏灯，真实零灯与无法打开的文档分别输出 `[]` 和 `null`。真实窗口关闭保留 44 帧，其中一笔 GPU `closed_pending`。两种受控重试均保留 2 帧和同一运行首因，最终关闭结果有别。 [拒绝工作集](../../../../build/artifacts/d17-t02/a-correction-1/rejected-extension.json) · [零灯](../../../../build/artifacts/d17-t02/a-correction-1/zero-lights.json) · [在途关闭](../../../../build/artifacts/d17-t02/a-correction-1/window-closed.json) · [带清理错误](../../../../build/artifacts/d17-t02/a-correction-1/controlled-overlay-cleanup.json) |

Release 和 Debug 的无 IBL Deferred + TAA 分别得到 5/5 和 2/2 个有效 GPU 样本。用同一 Release 对象重链原配对探针，验证乱序、迟到、零值、失败、重复和容量跳采，并复核槽忙 7 ms 与节奏等待 3 ms 的归属。移至 `2560×1600` 屏幕的正式回放从宿主观察到 `1.0→1.5` 的内容缩放和 `1408×720` 的最终 framebuffer，保留 90 个样本后退出 1。 [Release Deferred](../../../../build/artifacts/d17-t02/a-correction-1/deferred-taa.json) · [Debug Deferred](../../../../build/artifacts/d17-t02/a-correction-1/debug-deferred-taa.json) · [GPU 配对](../../../../build/artifacts/d17-t02/a-correction-1/gpu-join.txt) · [独立等待](../../../../build/artifacts/d17-t02/a-correction-1/host-waits.json) · [跨屏变更](../../../../build/artifacts/d17-t02/a-correction-1/window-changed.json)

正式回放入口为 `python build/d17-t02/a-correction-1/RunCorrection.py stage release`。`PrepareControl.py` 以当前 `Main.cpp`、`Frame.cpp` 生成开发副本，`CompileControl.cmd` 使用同候选对象和库链接，随后执行 `RunCorrection.py controlled debug`。图准入、遗漏 IBL 回执和二次关闭错误的注入都限定在本地开发副本。真实采样、窗口交换、跨屏及在途关闭均走实际 OpenGL。两组 120/240 及图像捕获是上方首轮实施版本的证据。本轮为定向整改复验，B 签收后执行 6.1–6.3。 [回放脚本](../../../../build/d17-t02/a-correction-1/RunCorrection.py) · [受控副本生成](../../../../build/d17-t02/a-correction-1/PrepareControl.py) · [当前问题单](review-signed.md)

<a id="b-recheck-1"></a>
## B 首轮整改复核

2026-12-11，B 对照 A 的 27 份生产输入（集合摘要 `7d23d97c4aff7a254fcb441cc5160acc5e57d4894c32542d1e2f6f369eeed8e3`）复核 7 项。CR-001 至 CR-005、CR-007 通过。CR-006 在首次预热前拒绝时已保留灯和程序，但成功冻结后从窗口关闭或显示变化路径退出，最后观察票据仍缺两份清单。正式 Release 下，三灯票据 53 和零灯票据 52 的两项均为 `null`，首帧冻结清单仍在。保留原编号交 A 继续整改，5.3 待签收。 [原因与复验条件](review-signed.md#cr-006-recheck-1) · [有灯关闭](../../../../build/artifacts/d17-t02/b-recheck-1/close-lit.json) · [零灯关闭](../../../../build/artifacts/d17-t02/b-recheck-1/close-zero.json)

B 在同一 Intel OpenGL 设备上独立启动 28 次正式 Release 和 4 次受控副本，重跑配对及等待探针。复算 A、B 共 57 份报告的 378 行样本，三项分布均一致。Debug 和跨屏复用 A 的记录，未重跑长组和捕获。核对 27 份第一方输入，更新 11 份 C++ 文件的注释，代码行为未变。补注释后集合摘要 `8af9cbc16c01abefb1e22517c85133a35ede7e11a4d52305f424f86d69ad1417`，供 A 接手。 [B 检查范围及限制](review-signed.md#b-recheck-1) · [注释后输入与证据摘要](../../../../build/d17-t02/b-recheck-1/checks.json)

<a id="a-correction-2"></a>
## A 第二轮整改与自检

2026-12-11，A 核对 B 注释后的 27 份生产输入及两份实际关闭反例，再完成 CR-006 的留存修正。当前候选基准为 `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889`，29 份生产输入集合摘要 `b49bceb915309aed6149d51f019e4c5f2250c35c7535282b5430132894e75c92`。隔离重编两种配置的 Platform、Editor、Renderer 和正式 Runtime，分别核对 381 个 Shader 包、31 份生成头、21 个复用库与部署输入。 [B 接手输入](../../../../build/d17-t02/a-correction-2/b-intake.json) · [当前候选和结果明细](../../../../build/d17-t02/a-correction-2/a-correction-handoff.json)

原生回放使用同一 Windows x64 与 Intel RaptorLake-S Mobile OpenGL 4.6 Core，驱动 `32.0.101.6129`。以下票据取自各报告，同一行的最后交换 `ticket` 和清单来源 `inputsFromTicket` 可直接核对。各组 CPU、GPU 和 PresentWait 分布按样本复算。 [验证脚本](../../../../build/d17-t02/a-correction-2/ReplayCr006.py)

| 回放 | 最后交换 / 清单票据 | 灯 / 程序 | 保留样本 / 有效 GPU |
|---|---:|---:|---:|
| [有灯窗口关闭](../../../../build/artifacts/d17-t02/a-correction-2/close-lit.json) | 50 / 10 | 3 / 4 | 40 / 39 |
| [零灯窗口关闭](../../../../build/artifacts/d17-t02/a-correction-2/close-zero.json) | 24 / 10 | 0 / 4 | 14 / 13 |
| [跨屏变更](../../../../build/artifacts/d17-t02/a-correction-2/window-changed.json) | 99 / 12 | 3 / 4 | 87 / 86 |
| [同代补备后关闭](../../../../build/artifacts/d17-t02/a-correction-2/late-shader-close.json) | 49 / 12 | 3 / 6 | 39 / 38 |
| [冻结后撤下叠加](../../../../build/artifacts/d17-t02/a-correction-2/observed-rejection.json) | 13 / 13 | 3 / 4 | 2 / 2 |
| [Debug 零灯窗口关闭](../../../../build/artifacts/d17-t02/a-correction-2/debug-close-zero.json) | 169 / 70 | 0 / 4 | 99 / 98 |

跨屏回放实际移到 `2560×1600` 显示器，内容缩放从 `1.0` 变为 `1.5`，宿主最后观察的 framebuffer 为 `1408×720`。扩展材质提前拒绝的票据 15 保留 3 盏灯及 9 项程序，冻结清单尚无。损坏文档的 `view.lastObserved` 为 `null`，两组均未入样。 [显示器记录](../../../../build/d17-t02/a-correction-2/window-change.json) · [扩展材质拒绝](../../../../build/artifacts/d17-t02/a-correction-2/extension-rejected.json) · [损坏场景](../../../../build/artifacts/d17-t02/a-correction-2/broken-document.json)

用 `ReplayCr006.py stage release` 回放正式 Release。受控副本经 `PrepareProbe.py` 和 `CompileProbe.cmd` 生成，链接当前正式构建的对象及库，仅替换 `Frame.cpp` 的开发副本。补备组在首次合格交换后新增实际 Shader 准备需求，无拾取图或读回。报告中同一代的最后清单比首帧多出 `PickIcons`、`StaticViewportPick`。撤下叠加组进入既有重组分支。Debug 首次在准备期收到关闭，调整回放发送时机后在采样期复验。执行 `ReplayCr006.py controlled` 和 `ReplayCr006.py debug` 可分别重放。本次 8 项检查覆盖 CR-006 和相邻失败留存，完整原生验收由 6.1 在 B 签收后执行。 [开发副本生成](../../../../build/d17-t02/a-correction-2/PrepareProbe.py) · [Debug 准备期关闭记录](../../../../build/d17-t02/a-correction-2/debug-closed-in-preparing.json) · [审查问题单](review-signed.md#cr-006-correction-2)

<a id="b-recheck-2"></a>
## B 第二轮整改复核与签收

2026-12-11，**CR-001 至 CR-007 全部通过，B 签收 5.3。** 首轮已通过叠加、体积退路、环境用途、路径语法、Unicode 和宿主关闭。第二轮核对 CR-006 的最后交换与清单来源。已验证通过准入的交换可复用已确认一致的清单，同代补备后取得新清单，拒绝帧保留自身票据。首个合格预热的清单始终独立。A 建议 X 档、GPT-6.2 Astra `xhigh`，B 实际档位、模型与推理级别待维护者确认。 [问题单签收记录](review-signed.md#本轮验收与留存) · [复核明细](review-signed.md#b-recheck-2)

- **版本**　基准 `v2.0@d967f44edbb387575da0d215e3aa02d311eb9889`，A 第二轮生产输入集合 `b49bceb915309aed6149d51f019e4c5f2250c35c7535282b5430132894e75c92`，实际回放 Release 程序 `4c14bc5fb5b141cb73cafbf2beb921a491c9d283dc41c977ea2087b7ac5055f0`。复核覆盖 28 份 C++ 和 1 份 CMake。本轮补充 7 份 C++ 的程序准备、借用期、清单来源和拒绝流程注释，逐项还原后匹配全部候选摘要。**B 签收的 29 份生产输入集合 SHA-256 为 `342ac294d6112a45ff913f3e28a5a0c554fa35c6e8c07b85dedbfa6b8df0bb62`。** [签收清单](../../../../build/d17-t02/b-recheck-2/checks.json)
- **独立证据**　同一 Intel OpenGL 4.6 设备上运行正式 Release 7 组和受控副本 2 组。三灯关闭、零灯关闭、窗口改宽、预热关闭的最后票据分别为 58、56、59、57，均能追溯至各自的首帧票据 10。受控补备后，票据 40 使用票据 12 的 6 项程序，首帧保留 4 项。冻结前后拒绝都取自身清单，文档损坏无观察，正常组 5/5。复算 A、B 共 17 份报告的 461 行，453 项 GPU 就绪、8 项 `closed_pending`，三类分布一致。 [回放参数](../../../../build/d17-t02/b-recheck-2/replays.json) · [复算结果](../../../../build/d17-t02/b-recheck-2/verified.json)
- **范围**　B 独立调整隐藏窗口宽度，Debug 关闭与跨屏缩放复用 A 本轮记录。未重编注释版，未重复整套长组及图像捕获。6.1–6.3 仍由 A 按签收输入完成最终原生验证、规格同步和归档。

<a id="a-final-verify"></a>
## A 最终验证

2026-12-11，核对 B 签收的 29 份生产输入及 403 个登记的回放输入。签收集合 SHA-256 为 `342ac294d6112a45ff913f3e28a5a0c554fa35c6e8c07b85dedbfa6b8df0bb62`，问题单原件 SHA-256 为 `75ddaf4fa7ff69cf6f20ea1ea5e4e5ee43f55323a14f92da8cb8198202d0feae`。从含最终注释的签收源码重编 Debug、Release 的 Platform、Editor、Renderer 和正式 `Physara`。每个配置核对 24 个库、381 个包、31 份 Shader 生成头及 Runtime 路径头，实跑副本与构建产物逐项匹配。 [签收输入](../../../../build/d17-t02/final-verify/signed-intake.json) · [最终执行清单](../../../../build/d17-t02/final-verify/a-final-evidence.json) · [执行结果](../../../../build/d17-t02/final-verify/results.txt)

原生验证在 Windows x64 `10.0.26300.10251`、MSVC `19.44.35228`、SDK `10.0.26100.0`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core、驱动 `32.0.101.6129` 上完成。执行 17 个进程回放及 GPU 配对、宿主等待两项探针。复核两份增量的 5 项需求和 11 个场景，结果与 Runtime、Editor、Renderer、Platform 的现有所有权及交付票据一致。 [正常和失败回放入口](../../../../build/d17-t02/final-verify/FinalNative.py) · [需求与场景](specs/runtime-lifecycle/spec.md) · [统计与报告](specs/render-frame-statistics/spec.md)

| 需求 | 实现与当前证据 |
|---|---|
| 正式 Runtime 启动固定输入 | `wmain` 与 `RunProduct` 使用同一 `SceneDocumentPath` 和 Open 作业。合法帮助与普通启动退出 0，越界路径加帮助退出 2，损坏文档退出 1。预先改过的工作区文件在采样运行后逐字节匹配。 [启动入口](../../../../Runtime/Main.cpp) · [参数诊断](../../../../build/artifacts/d17-t02/final-verify/invalid-path.stderr.txt) · [文档损坏](../../../../build/artifacts/d17-t02/final-verify/broken-document.json) |
| 只计入匹配的当前呈现 | `ObserveFrame` 按主 View、票据和真实交换推进。两组正式 Forward 及 Deferred + TAA 都包含实际叠加，遮蔽或拒绝的工作独立结算。扩展 BLEND 在预热前拒绝并保留三灯。Forward+ 的 10,340 个溢出格保有 83 盏灯，逐次全表退路覆盖 82 盏局部灯。 [入样边界](../../../../Runtime/Benchmark.cpp) · [扩展拒绝](../../../../build/artifacts/d17-t02/final-verify/rejected-extension.json) · [全表退路](../../../../build/artifacts/d17-t02/final-verify/full-table-fallback.json) |
| 有界结算和宿主关闭 | 真实关闭保留 42 个测量样本。零灯组在第 15 个合格预热后关闭，保留空灯表和来源票据，测量分布为空。窗口移到 `2560×1600` 屏幕，缩放 `1.0→1.5`，最后 framebuffer `1408×720`，在保留 80 个样本后以显示变化退出。暂停约 `60.375 s` 达到无进展时限，关闭 stdout 的进程返回报告失败。 [在途关闭](../../../../build/artifacts/d17-t02/final-verify/close-lit.json) · [预热关闭](../../../../build/artifacts/d17-t02/final-verify/warmup-close-zero.json) · [跨屏变更](../../../../build/artifacts/d17-t02/final-verify/cross-display.json) · [无进展](../../../../build/artifacts/d17-t02/final-verify/suspended-window.json) · [输出失败](../../../../build/artifacts/d17-t02/final-verify/closed-output.stderr.txt) |
| 按原身份归属成本 | 重链原配对探针验证迟到、乱序、零值、失败、旧预热、错误 View 或栅格、容量跳采和重复回填。单次槽忙与节奏等待分别为 7 ms、3 ms。受控原生副本在采样内只注入一次槽忙，末笔查询因受控扣留跨过结算时限，原票据 250 记录 `settlement_timeout` 和空 GPU 值，8 个 CPU / 7 个 GPU 结果独立保留。 [GPU 配对](../../../../build/artifacts/d17-t02/final-verify/gpu-join.txt) · [宿主等待](../../../../build/artifacts/d17-t02/final-verify/host-waits.json) · [GPU 结算对照](../../../../build/artifacts/d17-t02/final-verify/capture-and-control.json) |
| 可重放的输入与可复算报告 | 实开场景字节、资产、实装 Shader、相机、有效显示与工作集均能核对。两组正式 Forward 用相同构建、设备、场景、VSync 0 和 `1280×720` framebuffer。实际 View `1264×643`，相机矩形 `857×643`。报表逐行复算 CPU 工作、整图 GPU、PresentWait 的有效数、median 及最近秩 p95。 [报告实现](../../../../Runtime/BenchmarkReport.cpp) · [Forward 1](../../../../build/artifacts/d17-t02/final-verify/forward-1.json) · [Forward 2](../../../../build/artifacts/d17-t02/final-verify/forward-2.json) |

| 相同 Forward 工作集 | 预热 / CPU / GPU | CPU median / p95（ms） | GPU median / p95（ms） | PresentWait median / p95（ms） |
|---|---:|---:|---:|---:|
| 第一组 | 120 / 240 / 240 | 1.729 / 2.026 | 1.704 / 4.589 | 0.131 / 0.180 |
| 第二组 | 120 / 240 / 240 | 1.682 / 2.008 | 1.841 / 4.747 | 0.128 / 0.177 |

Deferred + 1:1 HDR TAA 正式 Release 获得 25/25 个有效 GPU 样本，实际执行 12 个不透明表面中的 1 个辅助着色项及 3 灯。用签收版相同的相机、画质、设备和 Shader，在独立开发副本的预热阶段捕获 `1264×643` 正常 View PNG。Debug 普通启动和无 IBL Deferred + TAA 各自通过，后者获得 2/2 个原生 GPU 样本。 [正式 Deferred](../../../../build/artifacts/d17-t02/final-verify/deferred-taa.json) · [View 图像](../../../../build/artifacts/d17-t02/final-verify/deferred-taa-view-witness.png) · [捕获身份](../../../../build/d17-t02/final-verify/capture-witness.json) · [Debug 回放](../../../../build/artifacts/d17-t02/final-verify/debug-deferred-taa.json)

符号级查询失败、同代补备、Unicode 和最终清理错误沿本 change 已登记的匹配证据复用。捕获、单次槽忙和扣留 GPU 回执使用开发副本，实际图、交换、查询轮询及资源退休仍走 OpenGL。本次设备覆盖限于该 Intel 系统，带 IBL 的 Debug 时限沿首轮记录。两组 Forward 数值是同负载复测，代表场景画质门槛、策略成本比较和长时压力分别由 D17-T03、D17-T04 验收。 [B 签收证据](#b-recheck-2) · [首轮 Debug 验证](#a-local-evidence)

<a id="spec-sync"></a>
## 主规格同步

根据 OpenSpec 1.13.2 登记的两个增量，`runtime-lifecycle` 新增 3 项需求和 6 个场景，`render-frame-statistics` 新增 2 项需求和 5 个场景。两份主规格的 Purpose、共 27 项既有需求及全部既有场景保留原文。逐需求核对后，在归档前严格校验 53/53 通过，其中 52 份主规格和 1 个 change。 [Runtime 主规格](../../../specs/runtime-lifecycle/spec.md) · [统计主规格](../../../specs/render-frame-statistics/spec.md) · [同步核对记录](../../../../build/d17-t02/final-verify/spec-sync-verify.json) · [归档前校验](../../../../build/d17-t02/final-verify/pre-archive-validate.json)

<a id="archive-closeout"></a>
## 归档收尾

2026-12-11，OpenSpec 归档时已核对 17/18 项，最后一项覆盖归档检查、计划更新和问题单复原。6 份工件在移动前后逐字节匹配，B 签收问题单保存为原件和链接已调整的阅读副本。D17-T02 已验收归档，开发计划进入 D17-T03。 [归档回执](../../../../build/d17-t02/final-verify/openspec-archive.json) · [移动核对](../../../../build/d17-t02/final-verify/archive-move-check.json) · [签收问题单](review-signed.md) · [签收原件](../../../../build/d17-t02/final-verify/review-signed-original.md) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage)

核对归档与开发计划链接后，活动问题单已按模板逐字节复原。归档任务完成 18/18，OpenSpec 活动列表为空，归档后 52 份主规格严格校验全部通过。 [复原前链接检查](../../../../build/d17-t02/final-verify/archive-links-before-reset.json) · [模板复原核对](../../../../build/d17-t02/final-verify/ledger-reset.json) · [归档后严格校验](../../../../build/d17-t02/final-verify/post-archive-validate.json)
