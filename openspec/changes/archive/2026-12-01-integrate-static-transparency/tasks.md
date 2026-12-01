# Tasks

## 1. 共享透明合成与图访问

- [x] 1.1 在三路不透明之后接通共享 `CompositeOutput`，将实际末版 HDR 与代表性 Reverse-Z D32 配对。沿用薄壁、体积及色散的后段 D32 和 BLEND 只读遮挡。构建直接受影响目标后，用既有原生夹具核对折射覆盖、孔内和未覆盖点的前后 D32。移除该夹具的折射消费者后，验证合成直接复用不透明 D32，仅表面请求的合成对为空。深度角色、无折射复用及真实消费者通过后停止。 [合成规格](specs/static-forward-rendering/spec.md) · [深度设计](design.md#在共享后段形成合成对)
- [x] 1.2 沿现有 Pass 声明固定背景 copy/mip、后段深度初始化、Refractive 与排序 BLEND 的依赖。以一个偏移矩形上实际消费 mip 的混合帧核对编译计划的版本、用途和范围。原生读取背景 mip 0、一个过滤级和最终 HDR，并确认背景采样与颜色附件、透明前深度采样与后段 D32 各用不同存储。确认图由活跃消费者驱动，保留显式背景请求及统计的不透明阶段边界。版本、存储和样点证据齐全后停止。 [图访问设计](design.md#按访问角色维持图依赖) · [图合同](../../../../Docs/Architecture.md#graph)

## 2. 显示消费、接受与资源换代

- [x] 2.1 让显示读取合成 HDR，按实际读回用途配对代表性深度，表面预览继续用匹配的透明前表面。复用上述夹具的偏移布局，分别查看显示输入、合成 HDR/D32 和原 Surface Preview。以不同渲染、显示尺寸及一次 FXAA 对照验证取样映射和配对。核对现有诊断语义和不透明附件统计，更新构建说明中的读回入口。实际生产身份与像素对齐后停止。 [显示规格](specs/display-post-processing/spec.md) · [构建说明](../../../../Docs/Build.md)
- [x] 2.2 只在本 View 的匹配正常图确认合成生产身份，复用现有 View 与 Runtime 的候选、出口和退路。让主 View 与离屏 View 使用可辨别的不同布局或折射需求，沿一个实际图准入失败或裁剪路径验证旧可读票据、另一 View 正常交付及恢复。同一次回放核对失去消费者的深度副本、背景、上传和正常图可读出口，以及对在途或显式保留旧资源的读取。记录实际提交与完成。一条定向回放覆盖失败及恢复后停止。 [View 规格](specs/view-preparation/spec.md) · [接受设计](design.md#复用现有显示和接受入口)
- [x] 2.3 复用已有 SourceReload 入口，针对实际合成使用的一个着色角色验证资源换代。以接受的旧代基线、一次不可用候选和合法恢复检查冻结绑定、实际代、显示与合成配对和在途结果。若旧计划仍正常绘制，按新票据及原实际代核对。若本轮只有旧色退路，按原票据核对。将恢复后的匹配结果用于三路比较。核对接受的连续位姿或曝光变化，以及静态内容或适用生产变化的兼容性结算。相同角色的完整冷包或 ABI 拒绝沿用匹配证据。 [T05 重载入口](../2026-11-30-add-dispersion-profile/tasks.md#final-verification) · [时域合同](../../../../Docs/Architecture.md#temporal-contract)

## 3. A 本地三路与 D13 阶段出口

- [x] 3.1 用正式 Windows x64/MSVC Debug、Release 构建并完成隐藏启动。用真实 OpenGL 单样本、相同场景及实际路径回执对比 Forward、Forward+、Deferred，记录设备、输入和 Shader 包身份。用一套获准或自制的混合场景覆盖核心及辅助着色、天空、薄壁和体积、活动色散、MASK 孔、折射前后 BLEND 与留边。采集透明前背景、最终 RGBA16F、透明前与代表性 D32、覆盖和分层角色。稳定 HDR 样点使用每通道 `2^-12 + 0.01 × |参考值|`，并按固定试验相机的解析深度用 `2e-6` 绝对误差核对 D32。有效覆盖和胜出身份逐标样符合预期。临界栅格边缘单独记录坐标及分类原因。 [三路画质口径](../../../../Docs/Performance/ThreePathReference.md#quality) · [测试合同](../../../../Docs/Architecture.md#tests)
- [x] 3.2 在同一夹具用少量配对帧覆盖相机移动造成的交叠换序、背景改变、固定几何下 +1 EV 及合法资源换代。用独立 `over`、可辨 mip 颜色、一次曝光倍率与实际代标记验证预期，并对三路的相同输入比较合成色、覆盖、D32 和回执。复用 1、2 节对按需资源和拒绝路径的证据，保留一次仅 BLEND 或无折射对照。核对现有创作入口可修改测试所用的有效场景参数。独立标样能够识别同错、合同均有证据且未覆盖项已说明时停止。 [场景回归设计](design.md#用一组混合场景区分合成错误) · [验收规格](specs/static-forward-rendering/spec.md)

## 4. 独立审查、整改与签收

- [x] 4.1 A 在前三节通过后，把开发夹具、脚本、命令和证据登记在 `build/d13-t06/` 与本 change 任务记录中。交接清单标识当前工作区输入、产品和回放身份，区分实际运行、匹配复用及未覆盖范围。按实际风险在当前问题单登记 B 的 X/Y/Z 建议与理由，交维护者安排独立审查。 [验证范围](../../../../.agents/skills/physara-verification/SKILL.md) · [问题单](../../../../build/d13-t06/final-verify/review-signed.md) · [审查档位](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 4.2 B 已核对交接版本、合成来源、图访问、正常回执及四份第一方源码的注释。首审记录 CR-001 至 CR-004，待 A 整改。真实上传压力下主路可独立接受；原合图退路使两路保留旧票据。另有 HDR 比较及两个像素标样的验收缺口。实际调度字段待维护者确认。 [本轮问题单](../../../../build/d13-t06/final-verify/review-signed.md) · [双 View 原生复现](../../../../build/d13-t06/b-review-1/native-upload.log) · [NaN 反例](../../../../build/d13-t06/b-review-1/nan.log)
- [x] 4.3 A 已整改 CR-001 至 CR-004 并完成对应自检，当前源码、产物和回放证据已登记交接，等待 B 复核。 [整改记录](#a-correction-1)
- [x] 4.4 B 独立复核整改、必要的原生读回和注释，按原问题 ID 记录复核及接受依据。B 签收全部适用要求及对应工作区与产物后确认本项。

## 5. 签收后最终验证与阶段关闭

- [x] 5.1 A 核对 B 签收输入与当前工作区、产品及回放身份，完成最终 OpenSpec verify 与必要原生复验。对变化输入或仍缺证据的合同运行受影响检查，确认交付范围、回执、三路比较与限制都对应最终版本。 [最终验证](#final-verification) · [开发流程](../../../../Docs/Developments/Developments.md#current-stage)
- [x] 5.2 将 A 的审查档位建议、B 实际配置及签收和最终验收证据留在 change，完成主规格同步、严格校验、归档和当前问题单复位。依据实际阶段出口更新 D13 完成状态、证据链接及当前阶段入口，按规范记录下一 D 阶段 A 的开发档位建议。核对归档清单、链接及开发计划状态后关闭。 [工作包与阶段出口](../../../../Docs/Developments/D12-D13-Materials.md#d13-t06) · [阶段开发档位](../../../../Docs/Developments/AgentModels.md#development-tier) · [归档记录](#archive-closeout)

<a id="a-local-verification"></a>
## A 本地验证与交接

基准为 `v2.0@5c0b9b515338e90589349e4f8b148cdd450bd1e9`。正式 Windows x64/MSVC Debug 和 Release 构建通过，两配置的 `Physara.exe --hidden --poll-limit=3` 均退出 0。原生回放使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本。 [Debug 构建](../../../../build/d13-t06/build-Debug.log) · [Release 构建](../../../../build/d13-t06/build-Release.log) · [Debug 启动](../../../../build/d13-t06/start-Debug.log) · [Release 启动](../../../../build/d13-t06/start-Release.log)

| 检查 | 实测结果 |
|---|---|
| 合成与覆盖 | 三条路径以同一场景和相机输出。中心 RGB 为 `(0.599609, 0.699707, 0.737305)`，透明前与代表性 D32 为 `0.527638 / 0.753769`。打开折射 MASK 孔，普通 BLEND 在孔内通过遮挡，代表性深度回到 `0.527638`。薄壁、体积色散、核心、扩展和 MASK 的场景读回符合分层参考。三路的远平面标样与空背景同为 D32=0，alpha 分别为 1 和 0。 [Release 混合](../../../../build/d13-t06/mix-Release.log) · [Debug 混合](../../../../build/d13-t06/core-Debug.log) · [远平面与需求](../../../../build/d13-t06/demand-Release.log) |
| 图版本和活性 | 在偏移 `(26,0)` 的 `683×427` 有效矩形核对背景 mip 0 和 mip 1、全链范围、独立物理槽和透明前/后段 D32。背景和合成中心读回可区分。BLEND 从后段只读深度并加载目标色。无折射时复用 D32。仅表面交付 GBuffer/D32。显式背景没有读取时裁掉复制与生成，只有 mip 0 读取时保留复制。 [混合图回放](../../../../build/d13-t06/mix-Release.log) · [独立图检查](../../../../build/d13-t06/demand-Debug.log) |
| 显示和预览 | 在 `735×427` 渲染、`1008×586` 显示的 View 核对 None/FXAA 消费相同合成 HDR。生产的深度预览从透明前 D32 取得编码值 `0.752941`。同票据不透明 D32/HDR 统计为 `1,255,380 / 2,510,760 B`。Base Color 诊断沿 LinearClamp/None 和原表面深度交付。 [显示回放](../../../../build/d13-t06/mix-Release.log) |
| 相机、背景和曝光 | 相机转动改变两个相交 BLEND 的中心视深次序，三路 RGB 分别符合独立 `over` 计算。等深样点按实体身份稳定合成。EditScene 改变受折射取样的绿色标板，最终绿通道从 `0.699707` 变为 `0.452148`。+1 EV 使薄壁后发射及天空样点随一次预曝光翻倍，沿相同生产合同推进兼容接受记录。 [跨路径序列](../../../../build/d13-t06/mix-Release.log) |
| 双 View 准入与保留 | 48 MiB 图池下，合图计划为 `85,916,412 B`，主路重试为 `13,001,016 B`。活跃私有写入从主/离屏 `8/8` 变为 `8/0`，离屏背景与后段资源离开正常图。主路取得新票据，离屏保留旧票据与可读显示。恢复较小布局后，离屏新 HDR/D32 与自身票据配对，旧输出仍可读。 [Debug 图池](../../../../build/d13-t06/pool-Debug.log) · [Release 图池](../../../../build/d13-t06/pool-Release.log) |
| 资源重载 | Release 的真实 SourceReload 拒绝实际使用的 ForwardSky 错误候选，活动代 1 继续接受正常图。合法改动发布代 2，三路天空样点从 `(0.000417, 0.000833, 0.001666)` 变为 `(0.000625, 0.001249, 0.002499)`，相应透明前背景和显示前合成确认新值，保留的旧 HDR 仍有原天空。 [重载回放](../../../../build/d13-t06/hot-Release.log) |

复跑时从仓库根执行 `python build/d13-t06/PrepareReplay.py --hot`，随后以 `CompileReplay.ps1 -Config Debug` 或 `-Config Release` 链接当前正式库，再运行同配置 `RunReplay.ps1`。夹具使用本项目 T05 的自制体积模型、程序生成的标板及天空。观察器从当前 Runtime 生成，按图出口和真实提交票据读取，正式源码与默认构建沿原入口。 [夹具和观察入口](../../../../build/d13-t06/PrepareReplay.py) · [链接入口](../../../../build/d13-t06/CompileReplay.ps1) · [回放脚本](../../../../build/d13-t06/RunReplay.ps1) · [Debug 结果](../../../../build/d13-t06/replay-Debug.json) · [Release 结果](../../../../build/d13-t06/replay-Release.json)

两配置的 250 个正式 Shader 包与 T05 签收身份一致。原光学及冷包 ABI 验收按对应输入引用。本次完整天空和源码热更使用 Release，Debug 覆盖无天空的混合、显示、需求与双 View 原生回归。 [T05 验收](../2026-11-30-add-dispersion-profile/tasks.md#final-verification) · [本轮严格校验](../../../../build/d13-t06/openspec-validation.json) · [交审源码、产物和证据 SHA-256](../../../../build/d13-t06/handoff.json)

A 建议 B 使用 **Y 档，GPT-6.2 Astra，high**。重点核对不同深度角色的直接消费者、图池重试后的 View 归属，以及重载前后实际显示出口与可读票据。B 配置和独立验收由维护者调度后登记。 [问题单](../../../../build/d13-t06/final-verify/review-signed.md) · [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier)

<a id="a-correction-1"></a>
## A 首轮整改与自检

| 问题 | 整改版结果 |
|---|---|
| CR-001 | 上传等待和硬上限沿用同一 Open 前分路流程。Release 的 64 MiB 占用对照中，离屏冷纹理使主路票据从 21 到 22，离屏保留 21。反向压力下主路保留 22，离屏从 22 到 23。两配置均复验双向等待、旧色可读和恢复，Release 另用两个 24 MiB 冷纹理核对真实 `ExceedsLimit` 与下一帧恢复。 [离屏等待](../../../../build/d13-t06/a-correction-1/upload-peer-Release.log) · [主路等待](../../../../build/d13-t06/a-correction-1/upload-main-Release.log) · [硬上限](../../../../build/d13-t06/a-correction-1/upload-limit-Release.log) |
| CR-002 | 原 NaN 反例在两配置均以预期的非零状态结束，报告红通道实际值、期望值和样点标签。所有原生 HDR 参考检查使用有限值比较。 [Debug 负例](../../../../build/d13-t06/a-correction-1/nan-Debug.log) · [Release 负例](../../../../build/d13-t06/a-correction-1/nan-Release.log) |
| CR-003 | 粗糙薄壁读取偏移矩形上同一屏幕点的 mip 4。三路红通道均为 `0.219238`，匹配过滤参考 `0.219106`。mip 0 的 `0.959961` 可识别错误基础级取样。 [粗糙薄壁和三路回归](../../../../build/d13-t06/a-correction-1/mix-Release.log) |
| CR-004 | 同票据读回缩放前线性色与最终显示，None 和 FXAA 分别验证色块边缘和留边。在 `(737,293)` 实测正确映射误差 `0.002258`，遗漏渲染矩形偏移的对照误差为 `0.724418`。 [显示读回](../../../../build/d13-t06/a-correction-1/mix-Release.log) |

正式 Windows x64/MSVC Debug、Release 构建及隐藏启动通过。Intel OpenGL 4.6 单样本设备上两配置合计 12 项原生回放通过，包括图池、表面和三路合成，Release 复跑 ForwardSky 拒绝与恢复。250 个正式 Shader 包与首轮 A 交接一致。 [Debug 构建](../../../../build/d13-t06/a-correction-1/build-Debug.log) · [Release 构建](../../../../build/d13-t06/a-correction-1/build-Release.log) · [Debug 结果](../../../../build/d13-t06/a-correction-1/replay-Debug.json) · [Release 结果](../../../../build/d13-t06/a-correction-1/replay-Release.json)

从仓库根执行 `python build/d13-t06/a-correction-1/PrepareReplay.py --hot`，用同目录 `CompileReplay.ps1 -Config Debug` 或 `-Config Release` 链接正式产物，再调用同配置 `RunReplay.ps1`。交接清单记录当前工作区、产物和证据身份。保留 B 的首审及注释，四项进入独立复核。 [问题单](../../../../build/d13-t06/final-verify/review-signed.md) · [准备入口](../../../../build/d13-t06/a-correction-1/PrepareReplay.py) · [整改版清单](../../../../build/d13-t06/a-correction-1/handoff.json) · [严格校验](../../../../build/d13-t06/a-correction-1/openspec-validation.json)

<a id="b-recheck-1"></a>
## B 整改复核与签收

B 签收基准 `v2.0@5c0b9b515338e90589349e4f8b148cdd450bd1e9` 上的整改工作区。CR-001 至 CR-004 全部关闭。A 的审查建议为 Y 档；B 由维护者指派独立执行，实际模型变体、推理级别和档位待维护者确认。 [问题单](../../../../build/d13-t06/final-verify/review-signed.md) · [签收输入及证据身份](../../../../build/d13-t06/b-recheck-1/signed-inputs.json)

| 问题 | B 的独立复核 |
|---|---|
| CR-001 | Release 双向上传等待中，可提交一路由票据 20 前进到 21，等待一路保留 20。上传硬上限下主路单独取得 21，离屏报告容量原因，下一帧恢复至 22。旧色保持可读，图池原有退路通过。 [离屏等待](../../../../build/d13-t06/b-recheck-1/upload-peer.log) · [主路等待](../../../../build/d13-t06/b-recheck-1/upload-main.log) · [硬上限](../../../../build/d13-t06/b-recheck-1/upload-limit.log) · [图池](../../../../build/d13-t06/b-recheck-1/pool.log) |
| CR-002 | 红通道 NaN 负例报告实际值与期望值 1，按预期退出 1。 [负例](../../../../build/d13-t06/b-recheck-1/nan.log) |
| CR-003 | 三路折射红通道均为 0.219238，匹配 mip 4 的 0.219106，与基础级 0.959961 明确分离。 [三路混合](../../../../build/d13-t06/b-recheck-1/mix.log) |
| CR-004 | None、FXAA 各自的同票据显示读回在 (737,293) 匹配源矩形映射，误差 0.002258；忽略偏移的对照误差 0.724418。 [显示边界与留边](../../../../build/d13-t06/b-recheck-1/mix.log) |

B 实跑 Intel OpenGL 4.6 单样本 Release 定向回放并核对图出口、重试控制流以及四份源码的注释。Debug、正式构建及启动、独立需求与源码热更复用 A 本轮匹配输入的记录。最终 verify、规格同步与归档归 A 执行。 [A 整改证据](#a-correction-1)

<a id="final-verification"></a>
## A 签收后最终验证

2026-12-01 对照 B 签收清单核对基准提交、分支、空暂存区及全部改动文件。13 项工作区、8 项直接合同、316 项产物（含 250 个正式 Shader 包）、40 项 A 证据、A 交接清单及 6 项 B 回放日志均匹配字节数和 SHA-256。A/B 清单中的工作区差异仅为 B 签收后更新的问题单和任务记录。已留存签收问题单、任务记录及同版工作区文件原件。 [签收核对](../../../../build/d13-t06/final-verify/signed-intake.json) · [签收问题单原件](../../../../build/d13-t06/final-verify/signed-source/Docs/CodeReview.md)

以已核对的 Windows x64/MSVC 产物复跑两配置的 `Physara.exe --hidden --poll-limit=3`。同一套已核对的原生夹具在 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6、驱动 32.0.101.6129、单样本上复跑 Debug `upload-peer`、Release `upload-main` 和 `mix`。五项均退出 0。正式构建、其余整改回放和 B 复核按签收清单复用。 [本次命令与退出码](../../../../build/d13-t06/final-verify/native-replay.json) · [A 整改证据](#a-correction-1) · [B 独立验收](#b-recheck-1)

| 规格 | 实现与验收依据 |
|---|---|
| `static-forward-rendering` | 三条不透明策略接续共享合成。Refractive 单独初始化并更新后段深度，BLEND 只读该深度，表面消费者继续读透明前 D32。三路 Release 实测折射覆盖处两种 D32 为 `0.527638 / 0.753769`。粗糙薄壁红通道均为 `0.219238`，匹配 mip 4 的 `0.219106`，可区分 mip 0 的 `0.959961`。MASK、留边、双层排序、视角换序、背景变更和 +1 EV 对照通过。有限远面深度与留空同为零，alpha 分别为 1 和 0。 [合成组装](../../../../Engine/Renderer/Paths/Forward.cpp) · [混合复验](../../../../build/d13-t06/final-verify/mix-Release.log) · [有限远面与独立需求](../../../../build/d13-t06/a-correction-1/demand-Release.log) |
| `display-post-processing` | 显示以 `composite.hdrColor` 组图，独立表面预览沿原深度生产者。None、FXAA 分别按同票据读取末级缩放输入和最终显示，边界最大通道误差 `0.002258`，遗漏矩形偏移的对照为 `0.724418`。保留原有自发光超白场景，沿用 D07-T05 的 2.5 到 5.0 回放，本轮另复验混合帧单次曝光和相同源 HDR 的显示映射。 [合成接口](../../../../Engine/Renderer/Paths/Forward.hpp) · [表面读取](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [缩放复验](../../../../build/d13-t06/final-verify/mix-Release.log) · [超白原验收](../2026-11-19-add-forward-display-profile/tasks.md#final-verification) |
| `view-preparation` | Runtime 按本图消费和出口发布正常 View 回执。两次复跑中，能提交的一路取得新票据，受上传限制的一路保留旧票据，解除后两路均恢复。依签收证据核对硬上限、图池退路、仅表面消费、无折射深度复用及 SourceReload。ForwardSky 候选被拒时活动代 1 仍可绘制，合法候选发布代 2 后三路匹配新合成，旧结果可读。 [图准入与发布](../../../../Runtime/Frame.cpp) · [离屏等待](../../../../build/d13-t06/final-verify/upload-peer-Debug.log) · [主路等待](../../../../build/d13-t06/final-verify/upload-main-Release.log) · [源重载](../../../../build/d13-t06/a-correction-1/hot-Release.log) |

核对通过的范围为 OpenGL 单样本静态场景、登记的原生标样和实际票据。完整天空及源重载沿用 Release 证据。最终复验采用隐藏启动及原生夹具。CR-001 至 CR-004 及四份第一方源码注释的验收仍引用 B 签收。 [活动 change 严格校验](../../../../build/d13-t06/final-verify/openspec-pre-sync-validation.json)

<a id="archive-closeout"></a>
## 规格同步与归档

- B 已签收 CR-001 至 CR-004，A 的审查建议为 Y 档（GPT-6.2 Astra，`high`）。B 由维护者指派独立执行，实际档位、模型变体及推理级别未登记。签收问题单原件和链接已重接的阅读版均已留存。 [独立签收](#b-recheck-1) · [签收问题单原件](../../../../build/d13-t06/final-verify/signed-source/Docs/CodeReview.md) · [签收问题单阅读版](../../../../build/d13-t06/final-verify/review-signed.md)
- 三份主规格同步了两项新增需求和一项修改需求，新增六个场景并保留原超白比较场景。45 份主规格严格校验通过。OpenSpec 1.13.2 已将 change 归档至本目录。 [合并核对](../../../../build/d13-t06/final-verify/spec-merge.json) · [主规格严格校验](../../../../build/d13-t06/final-verify/openspec-synced-specs-validation.json) · [归档结果](../../../../build/d13-t06/final-verify/openspec-archive.json)
- D13 阶段出口已通过。下一工作包 D14-T01 的前置已满足，D14 入口登记 A 开发档位建议 M。 [D13 阶段出口](../../../../Docs/Developments/D12-D13-Materials.md#d13-exit) · [当前阶段](../../../../Docs/Developments/Developments.md#current-stage) · [D14 开发档位](../../../../Docs/Developments/D14-D15-ImagePipeline.md#d14-development-tier)
