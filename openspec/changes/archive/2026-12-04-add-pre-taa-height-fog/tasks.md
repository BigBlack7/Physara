# Tasks

## 1. A 接入场景创作、View 质量及 v1 文档

- [x] 1.1 在 Scene 增加可缺省、独立于环境源的介质，复用事务及冻结提取。以一组添加、改值、Undo/Redo、非法距离和同值操作核对介质、文档与静态内容版本。核对同一冻结介质供不同 View 使用，撤销和退役命令沿原 owner 合同结算。 [介质规格](specs/static-scene/spec.md)
- [x] 1.2 接入 View 的 Off／Analytic 请求、Inspector 介质编辑、View Settings 请求与接受显示及 v1 保存恢复。沿实际编辑和文档入口做一次旧 v1 → 无贴图雾 → 待确认保存重开，并以图像环境加零消光和一份非法字段为对照。核对 Undo/Redo、版本捕获、错误时活动文档保留和界面单位／原因。 [文档规格](specs/scene-document-persistence/spec.md) · [编辑规格](specs/editor-domain-edits/spec.md)

## 2. A 实现 HDR 生产及逐 View 确认

- [x] 2.1 接入共享的高度雾参数、实际矩阵和 Analytic Shader。更新正式包构建、部署与帧前准备入口。用 Shader 接口反射核对常量、颜色输入和 D32 Depth aspect，确认包的片元程序身份及缺包时可观察原因。用均匀和斜向分段参考检查积分的常数、近水平极限与非有限值处理。 [积分设计](design.md#fog-integral) · [高度雾规格](specs/display-post-processing/spec.md)
- [x] 2.2 从实际共享合成版本连入高度雾及后处理读者。检查一张有效图中折射背景／`ReflectionHdr`、透明后色、雾后色、显示变换的依赖与 D32 子资源，在 Off、零密度和诊断图观察原色直接传递以及雾 Pass、目标和上传无需求。 [图设计](design.md#fog-output) · [合成规格](specs/static-forward-rendering/spec.md)
- [x] 2.3 将实际雾档位、匹配的时域前源和原因随本 View 成功正常颜色确认。用不同 View、失配候选和同一对照场景的雾档位切换核对生产身份，确认普通前驱按实际雾重建，`ReflectionHdr` 仍按透明前生产输入判断。 [准入与发布规格](specs/view-preparation/spec.md)

## 3. A 完成定向原生和产品验证

- [x] 3.1 在 OpenGL 4.6 上使用实际读回核对世界尺度和曝光。均匀密度选用 `sigma0 = (ln(2)/10) m⁻¹` 的 10 m 和 20 m 样点，使独立期待透射为 0.5 与 0.25。用不同起点高度的斜向和近水平视线与独立积分对照。检查 +1 EV 的可表示 RGB 翻倍且透射不变。用一个带偏移矩形的透视／倾斜正交对照区分两种起点、raw zero 的覆盖远面与背景、有限最大雾程和留边。以格式精度记录容差。 [深度与颜色合同](specs/display-post-processing/spec.md)
- [x] 3.2 复用 D13／D15-T01 的混合场景输入或相同可辨标样，在 Forward、Forward+ 和 Deferred 固定相机、曝光及质量比较有雾的实际预显示 HDR。取不透明、折射、BLEND、MASK 孔及天空样点，区分透明前背景、代表性 D32 及最终工作色，检查雾前后 alpha 与 D32 配对相同且透明仍标未知。用一次 None／FXAA 切换和缩放对照确认同一雾后 HDR 喂入显示变换。 [透明基线](../2026-12-01-integrate-static-transparency/tasks.md#final-verification) · [配对深度基线](../2026-12-03-prepare-hdr-temporal-history/tasks.md#final-verification)
- [x] 3.3 用双 View 的成功票据串联一次 SSR 已建史的雾切换、纯位姿和曝光变化、Scene 介质编辑。核对各路普通及反射前驱、实际配对、可见原因和自己的最近有效状态。用一项程序未就绪的中性计划与一次真实的普通候选未接受检查降级、保留和恢复，复用现有预算或失配入口。 [逐 View 规格](specs/view-preparation/spec.md)
- [x] 3.4 用正式 `Physara` 目标检查 Debug 与 Release 构建、同配置 Shader 包和隐藏启动。记录原生回放对应的正式库、可执行文件、包、环境、输入、命令、输出及未覆盖范围，临时材料归入 `build/d15-t02/`。已有检查覆盖相同输入和风险时引用其结果，新检查只补能区分错误的缺口。完成上述场景的有效证据后结束本地扩展。 [构建与运行](../../../../Docs/Build.md) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)

## 4. A 准备独立审查交接

- [x] 4.1 按实际完成的改动和本地证据填写 `Docs/CodeReview.md`，登记待审版本、直接消费者、复跑入口和未覆盖范围。依据同一 HDR／D32 配对、双 View 与角色历史边界、雾介质文档事务等实际风险建议 B 审查档位及对应模型，交维护者独立调度。 [当前问题单](review-signed.md) · [档位依据](../../../../Docs/Iteration/AgentModels.md#review-tier)

## 5. B 审查、A 整改、B 复核

- [x] 5.1 B 独立核对交接输入和匹配证据，重点复核深度／曝光域、透明近似、旧 v1 与错配拒绝、活性裁剪、热重载和先前输出的接受边界。按规范补齐本轮第一方注释，使用同一问题单记录发现及 B 实际配置。2026-12-04 首审发现 CR-001 至 CR-005，待 A 整改。 [本轮问题单与证据](review-signed.md) · [独立审查](../../../../AGENTS.md#review-loop)
- [x] 5.2 A 完成首轮 CR-001 至 CR-005、第二轮 CR-003 与 CR-006、第三轮 CR-003 的正交及第四轮 CR-003 的透视整改与本地回归，交 B 复核。 [首轮证据](#correction-one) · [第二轮证据](#correction-two) · [第三轮证据](#correction-three) · [第四轮证据](#correction-four) · [当前问题单](review-signed.md)
- [x] 5.3 B 针对修正后的实际版本及受影响消费者独立复核，补齐或修正文档所需注释。所有发现各有可核对结论、签收版本和 B 状态后确认独立验收。 [独立审查](../../../../AGENTS.md#review-loop)

2026-12-04，B 首次复核了 A 的整改清单并独立复跑四组回归。CR-001、CR-002、CR-004、CR-005 已关闭。非中心像素的雾端点仍丢失高度余量，CR-003 继续整改。v1 数字上溢缺少字段定位，新增 CR-006。整体签收待下轮复核。 [当前问题单](review-signed.md) · [B 补充回放](../../../../build/d15-t02/b-recheck-1/endpoint.log)

2026-12-04，B 第二次复核确认 CR-006 的字段与通道诊断，并关闭该项。CR-003 原有端点用例通过。两组补充原生读回表明，沿线与横向乘积在加法补偿前舍入，透射实测 0.311866、参考 0.367879。六项已关闭五项，CR-003 继续整改，5.3 待签收。 [登记用例独立复跑](../../../../build/d15-t02/a-fix-2/b2-endpoints.log) · [B 乘积对照](../../../../build/d15-t02/b-recheck-2/product.log) · [当前问题单](review-signed.md)

2026-12-04，B 第三次复核确认登记的十个正交端点样点通过。以同一中心天空射线切换为透视，实测透射 0.281008，参考 0.367879。透视离轴天空与使用实际 D32 的覆盖样点也超出原 HDR 容差。CR-003 保持开放，其余五项已关闭，5.3 待签收。 [原用例独立复跑](../../../../build/d15-t02/a-fix-3/b3-endpoints.log) · [B 透视读回](../../../../build/d15-t02/b-recheck-3/perspective.log) · [当前问题单](review-signed.md)

### B 第四次复核与签收

2026-12-04，B 签收 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490` 加第四轮整改与 B 的一行渲染矩形接口注释。签收输入包含工作区新增文件。A 建议 X 档，本轮为独立 Codex 会话，实际档位、型号及推理级别待维护者确认。 [签收问题单](review-signed.md) · [签收输入及回放身份](../../../../build/d15-t02/b-recheck-4/signed-inputs.json)

CR-001 单 View 容量、CR-002 正交近面、CR-004 文档下溢、CR-005 Inspector 非法草稿和 CR-006 文档上溢字段定位均已独立复核通过。CR-003 最终按同帧雾前 HDR、像素覆盖、实际投影和 D32 核对。透视中心与离轴天空实测透射均为 0.367621，覆盖表面为 0.367672，参考均为 0.367879，全部满足原 HDR 容差。离轴有限远面零深度、提前截断、十个正交端点及抖动数值回归均通过。代码和注释均已签收。 [B 透视读回](../../../../build/d15-t02/a-fix-4/b4-perspective.log) · [B 正交端点](../../../../build/d15-t02/a-fix-4/b4-endpoints.log) · [B 数值回放](../../../../build/d15-t02/a-fix-4/b4-numerics.log)

B 的原生回放限于 Windows x64、Intel RaptorLake-S OpenGL 4.6，驱动 32.0.101.6129。其余 GPU、后端及完整手工桌面交互未覆盖。维护者可交 A 按签收输入执行 6.1 和 6.2。

## 6. A 签收后最终验证及归档

- [x] 6.1 已核对 B 的签收输入、六项能力增量及实际消费者。从签收源码重建并执行针对性回放，登记匹配的复用证据、验证范围和签收原件。 [A 签收后最终验证](#final-verification) · [本包完成条件](../../../../Docs/History/Initial.md#d15-t02)
- [x] 6.2 已同步并校验六份主规格，归档 change 并更新开发计划。归档内的签收记录及其链接通过检查，当前问题单已按模板复位。 [规格同步与归档](#archive-closeout) · [交付流程](../../../../Docs/Iteration/Workflow.md#iteration-close)

## A 本地实施与交接证据

2026-12-04，基准 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490`。Windows x64、MSVC 19.44，原生回放使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。正式 Debug 与 Release 均构建成功，各配置的 `Physara.exe --hidden --poll-limit=3` 退出 0。同配置 `HeightFog.pshader` 通过两阶段包检查，两包的生成 ABI 相同。 [Debug 构建](../../../../build/d15-t02/build-debug.log) · [Release 构建](../../../../build/d15-t02/build-release.log) · [Debug 启动](../../../../build/d15-t02/local-hidden-Debug.json) · [Release 启动](../../../../build/d15-t02/local-hidden-Release.json) · [Debug ABI](../../../../build/d15-t02/abi-Debug.log) · [Release ABI](../../../../build/d15-t02/abi-Release.log)

| 任务 | 实际检查结果 |
|---|---|
| 1.1、1.2 | 通过 EditorSession 验证旧 v1 缺省、无贴图介质、带贴图的零消光、Off 省略和 pending 请求保存。保存后编辑保有未保存标记。介质与档位可各自撤销重做，非法距离、旧 Scene 和冻结编辑均保留原状态。双 View 从同版冻结 Scene 读取相同介质，拥有各自颜色资源。 [文档](../../../../build/d15-t02/local-documents.log) · [双 View](../../../../build/d15-t02/local-history.log) |
| 2.1、3.1 | GPU HDR 样点匹配独立米制积分。10 m、20 m 符合均匀介质 0.5、0.25 透射。raw zero 的 32 m 有覆盖面与 48 m 天空按自身距离出图。倾斜正交、带偏移的 jitter 透视、曝光翻倍、稠密极限、不可表示输入的中性回退和留边传递通过。RGB 逐通道以绝对误差 0.00008 加相对误差 0.0015 核对。 [数值及读回](../../../../build/d15-t02/local-numerics.log) |
| 2.2、3.2 | 三路径实际读取同一合成对，雾后 HDR 独占目标。折射、BLEND、MASK 孔、天空和不透明样点符合各自代表距离，原始覆盖与 D32 保持相同。Off、零密度和材质诊断直接传递原色，雾目标和上传均无需求。FXAA 与空间缩放沿实际雾色。 [三路径](../../../../build/d15-t02/local-paths.log) |
| 2.3、3.3 | 开雾票据 835 的主路普通前驱为 0，SSR 与对端普通前驱均为 834。连续曝光和位姿接续，主路缺少匹配反射深度出口时保留票据 836，对端继续接受。838 确认恢复，839 随 Scene 介质编辑使两路重新建史。缺失雾包在票据 16 接受中性输入，恢复包后在票据 17 接受实际雾色。 [历史序列](../../../../build/d15-t02/local-history.log) · [缺包恢复](../../../../build/d15-t02/local-cold.log) |

回放以本轮 Release 库重新链接。混合场景及观察入口复用 D15-T01 的可辨标样，当前 Runtime 保留实际阴影前驱输入。夹具仅增加读回、诊断观察和一处匹配出口拒绝，一套运行入口覆盖上述 5 个模式。已核对 Inspector 与 View Settings 的字段和状态显示，交互点击、其他 GPU 和后端留待相应验证。 [回放编译](../../../../build/d15-t02/Compile.ps1) · [运行与回执](../../../../build/d15-t02/Run.py) · [交接清单](../../../../build/d15-t02/handoff.json)

A 建议 Agent B 使用 X 档（GPT-6.2 Astra，`xhigh`）。要在同一提交中复核两个 View 的代表性 D32、雾后生产身份与透明前 `ReflectionHdr`，以及其中一路失去发布资格时仍可读取的上次输出。B 实际配置与独立结论待维护者调度后记录。 [当前问题单](review-signed.md) · [模型映射](../../../../Docs/Iteration/AgentModels.md#model-mapping)

## A 首轮整改与复验<a id="correction-one"></a>

2026-12-04，沿 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490` 完成 CR-001 至 CR-005。问题单保留 B 首审发现与注释覆盖，A 逐项登记修正与复跑证据。 [当前问题单](review-signed.md) · [B 首审问题单原文](../../../../build/d15-t02/a-fix-1/review-input.md)

| 复验 | 实际结果 |
|---|---|
| CR-001 附件准入 | 3072 × 2048 Forward None 关雾接受，开雾超限保留先前回执，对端正常提交。2304 × 1536 接受 Forward Analytic，并因雾目标导致 Deferred 候选超限。320 × 240 恢复 Deferred Analytic。另验证同一大尺寸的 AO 可独立接受，叠加雾后报告 AO 附件容量原因。 [容量回放](../../../../build/d15-t02/a-fix-1/review-budget.log) |
| CR-002、CR-003 积分与深度 | 两个远面设置的上行天空均为 0.792487，闭式参考 0.792515。覆盖的非零 D32 按实际近面行程合成。陡峭下行原用例为 0.367621，参考 0.367879，眼高增加 0.00001 m 的对照为 0.404592，参考 0.404608。按原 HDR 绝对加相对容差核对，保留 alpha。 [定向读回](../../../../build/d15-t02/a-fix-1/review-rays.log) |
| CR-004 文档边界 | EditorSession Open 拒绝非零下溢的衰减及散射通道，定位各自字段，并保留活动文档、请求及最近提交回执。显式零衰减可打开、保存并重开。 [文档回放](../../../../build/d15-t02/a-fix-1/review-document.log) |
| CR-005 控件确认与历史 | 用 ImGui 实际控件输入并确认非法尾缀，标量与散射通道均报告错误，Scene 值、版本及撤销状态保持。随后确认合法散射通道，恰好得到一条完整 RGB 的 Undo/Redo 历史。 [控件回放](../../../../build/d15-t02/a-fix-1/review-inspector.log) |

正式 Debug、Release 的 `Physara` 目标及隐藏启动通过。两配置雾包校验含顶点和片元两阶段，生成的 std140 控制块仍为 128 字节，新增参考高度高位与余量的偏移为 120、124。 [Debug 构建](../../../../build/d15-t02/a-fix-1/build-Debug.log) · [Release 构建](../../../../build/d15-t02/a-fix-1/build-Release.log) · [Debug ABI](../../../../build/d15-t02/a-fix-1/abi-Debug.log) · [Release ABI](../../../../build/d15-t02/a-fix-1/abi-Release.log) · [Debug 启动](../../../../build/d15-t02/a-fix-1/hidden-Debug.json) · [Release 启动](../../../../build/d15-t02/a-fix-1/hidden-Release.json)

使用当前 Release 库和雾包复跑原有均匀与薄雾数值、三路径与显示消费、双 View 时域资格、v1 文档及缺包恢复。容量回放补齐了 AO 所需的 IBL 输入，原夹具未具备该消费者时的结果保留在临时目录。GPU 样点来自 Intel RaptorLake-S、OpenGL 4.6.0、驱动 32.0.101.6129。完整桌面交互、其他 GPU 与后端留待后续验证。 [数值](../../../../build/d15-t02/a-fix-1/numerics.log) · [三路径](../../../../build/d15-t02/a-fix-1/paths.log) · [双 View](../../../../build/d15-t02/a-fix-1/history.log) · [文档](../../../../build/d15-t02/a-fix-1/documents.log) · [缺包恢复](../../../../build/d15-t02/a-fix-1/cold.log)

从仓库根目录用 `python build/d15-t02/a-fix-1/Handoff.py --check` 校验实际输入与产物。使用同目录 `Run.py <case>` 执行上表对应模式，每次运行有同名 JSON 回执。OpenSpec 严格校验、文档链接与差异空白检查通过。 [复验源码](../../../../build/d15-t02/a-fix-1/Recheck.cpp) · [启动入口](../../../../build/d15-t02/a-fix-1/Run.py) · [交接清单](../../../../build/d15-t02/a-fix-1/handoff.json) · [文档校验](../../../../build/d15-t02/a-fix-1/documentation.log)

## A 第二轮整改与复验<a id="correction-two"></a>

2026-12-04，基准 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490`。复用 B 首次复核的观测夹具，重新链接本轮 Release 库及同配置雾包。两个开放问题的最小复验共用 `endpoints`，逐帧核对实际相机、覆盖及接受票据。 [当前问题单](review-signed.md) · [B 定向回放](../../../../build/d15-t02/b-recheck-1/endpoint.log) · [A 定向回放](../../../../build/d15-t02/a-fix-2/endpoints.log)

| 复验 | 实际结果 |
|---|---|
| CR-003 端点高度 | 水平与斜向的非中心余量样点透射均为 0.404592，参考 0.404608，原精确端点对照均为 0.367621，参考 0.367879。短下降对照透射为 0.397436，参考 0.397623。红通道通过现有 0.00008 加 0.0015 相对项的 HDR 容差。 |
| CR-006 上溢路径与文档事务 | 散射数组的非零索引上溢和消光标量上溢均带完整路径。原衰减和散射负值的非零下溢仍定位字段。四次错误均保有活动 Scene、文档路径与版本、主 View 请求和最近接受票据 837。显式零衰减候选成功发布。 |

正式 Debug 与 Release 目标和隐藏启动通过。两配置的两阶段雾包通过原 128 字节生成布局的 ABI 校验。原生回归覆盖均匀与斜向的雾积分、三路径的透明后合成、双 View 正常与反射历史、v1 读写和缺包恢复。GPU 为 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、32.0.101.6129 驱动。其它 GPU、后端和完整桌面交互留待后续验证。 [Debug 构建](../../../../build/d15-t02/a-fix-2/build-Debug.log) · [Release 构建](../../../../build/d15-t02/a-fix-2/build-Release.log) · [Debug ABI](../../../../build/d15-t02/a-fix-2/abi-Debug.log) · [Release ABI](../../../../build/d15-t02/a-fix-2/abi-Release.log) · [数值](../../../../build/d15-t02/a-fix-2/numerics.log) · [三路径](../../../../build/d15-t02/a-fix-2/paths.log) · [双 View](../../../../build/d15-t02/a-fix-2/history.log) · [文档](../../../../build/d15-t02/a-fix-2/documents.log) · [缺包](../../../../build/d15-t02/a-fix-2/cold.log)

从仓库根目录运行 `python build/d15-t02/a-fix-2/Handoff.py --check`，按当前源码、已验证的产物及逐次回执核对。OpenSpec 1.13.2 严格校验、文档链接与差异空白检查通过。当前等待 B 对 CR-003、CR-006 及实际版本的独立复核。 [交接清单](../../../../build/d15-t02/a-fix-2/handoff.json) · [复跑命令](../../../../build/d15-t02/a-fix-2/Run.py) · [文档校验](../../../../build/d15-t02/a-fix-2/documentation.log)

## A 第三轮整改与复验<a id="correction-three"></a>

2026-12-04，基准 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490`。保留 B 第二次复核的问题单原文和产品身份，使用其原始沿线及横向乘积对照在本轮 Release 库与雾包上复跑。正交像素采用从实际逆投影派生的半像素高度系数，端点高度的乘积与累加保留余量。 [B 第二次复核记录](../../../../build/d15-t02/a-fix-3/review-input/Docs/CodeReview.md) · [B 乘积对照](../../../../build/d15-t02/b-recheck-2/Descent.inc) · [当前问题单](review-signed.md)

| 复验 | 实际结果 |
|---|---|
| CR-003 沿线与横向乘积 | B 的四个对照样点（票据 861 至 864）均测得透射 0.367621，闭式参考 0.367879。先前失败的两个雾后红通道从 B 记录的 0.063843 恢复至 0.075256，参考 0.075309，符合原 HDR 容差。 |
| CR-003 原端点与系数对照 | 原水平、斜向、短下降样点通过。新增双轴投影、非二进制精确的像素位置与最大雾程组合通过，透射 0.367621，参考 0.367879。同帧雾前 HDR、零覆盖与实际相机均匹配。 |
| 相关原生回归 | 均匀及薄雾数值、带代表性 D32 的斜向读回、三路透明后合成、双 View 历史、缺包恢复通过。定向回放内的 v1 上下溢及显式零对照继续通过。 |

Debug、Release 正式目标与隐藏启动通过。生成的 std140 雾参数块为 160 字节，两个配置的两阶段雾包匹配新 ABI。原生回放使用 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。其它 GPU、后端及完整桌面交互留待后续验证。 [端点回放](../../../../build/d15-t02/a-fix-3/endpoints.log) · [数值](../../../../build/d15-t02/a-fix-3/numerics.log) · [三路径](../../../../build/d15-t02/a-fix-3/paths.log) · [双 View](../../../../build/d15-t02/a-fix-3/history.log) · [缺包](../../../../build/d15-t02/a-fix-3/cold.log) · [Debug ABI](../../../../build/d15-t02/a-fix-3/abi-Debug.log) · [Release ABI](../../../../build/d15-t02/a-fix-3/abi-Release.log)

从仓库根目录运行 `python build/d15-t02/a-fix-3/Handoff.py --check` 核对本轮输入，使用同目录 `Run.py endpoints` 复跑。OpenSpec 1.13.2 严格校验、文档链接及差异空白检查通过。待 B 独立复核唯一开放项 CR-003。 [交接清单](../../../../build/d15-t02/a-fix-3/handoff.json) · [文档校验](../../../../build/d15-t02/a-fix-3/documentation.log)

## A 第四轮整改与复验<a id="correction-four"></a>

2026-12-04，基准 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490`。核对 B 第三次复核的输入与生产包，沿用原生透视样点及其闭式参考。透视齐次视线分子与 D32 反投影系数由同次生产相机提供，逐像素用补偿开方、除法求垂直斜率和覆盖行程。 [B 第三次复核记录](../../../../build/d15-t02/a-fix-4/review-input/Docs/CodeReview.md) · [B 原始读回](../../../../build/d15-t02/b-recheck-3/perspective.log) · [当前问题单](review-signed.md)

| 复验 | 实际结果 |
|---|---|
| CR-003 透视中心与离轴天空 | 同样的相机、采样位置及介质下，票据 4、5 实测均为 0.367621，闭式参考 0.367879。两处原先超差，当前按既有 HDR 容差通过。 |
| CR-003 覆盖行程与截断 | 中心覆盖点使用实际 D32 0.0010000000475，票据 834 实测 0.367672。离轴有限远面覆盖点的 D32 为零，完整行程及在最大雾程前截断的票据 836、837 均实测 0.367672。参考透射均为 0.367879，覆盖、D32 及雾前 HDR 均匹配。 |
| 原生回归 | 第三轮全部正交端点、均匀与薄雾、抖动透视、三路径合成、双 View 历史及缺包恢复通过。端点回放中的 v1 错误定位、活动回执及显式零对照通过。 |

Debug、Release 正式构建、隐藏启动与两阶段雾包校验通过。生成的 std140 参数块为 160 字节，前轮包校验得到预期的 ABI 不匹配。GPU 原生回放覆盖 Intel RaptorLake-S Mobile Graphics、OpenGL 4.6.0、驱动 32.0.101.6129。其他 GPU、后端和完整桌面交互留待后续验证。 [透视读回](../../../../build/d15-t02/a-fix-4/perspective.log) · [正交端点](../../../../build/d15-t02/a-fix-4/endpoints.log) · [数值回归](../../../../build/d15-t02/a-fix-4/numerics.log) · [三路径](../../../../build/d15-t02/a-fix-4/paths.log) · [双 View](../../../../build/d15-t02/a-fix-4/history.log) · [缺包恢复](../../../../build/d15-t02/a-fix-4/cold.log) · [Debug ABI](../../../../build/d15-t02/a-fix-4/abi-Debug.log) · [Release ABI](../../../../build/d15-t02/a-fix-4/abi-Release.log) · [旧包校验](../../../../build/d15-t02/a-fix-4/abi-prior-rejected.log)

从仓库根目录运行 `python build/d15-t02/a-fix-4/Handoff.py --check` 核对实际工作区、产物和回放。运行同目录 `Run.py perspective` 或 `Run.py endpoints` 取得匹配回执。OpenSpec 1.13.2 严格校验、文档链接及差异空白检查通过。CR-003 待 B 独立复核。 [交接清单](../../../../build/d15-t02/a-fix-4/handoff.json) · [文档校验](../../../../build/d15-t02/a-fix-4/documentation.log)

<a id="final-verification"></a>

## A 签收后最终验证

2026-12-04，A 在 `v2.0@be1db850e5e4ab96c261e67a6d5b4c50b5abc490` 核对 B 签收的 51 项工作区输入、9 项合同、729 项原产物、102 项夹具、30 项证据和 11 份回放回执，均匹配登记的 SHA-256。B 在 `HeightFog.hpp` 增加一行渲染矩形接口说明，移除该行后的字节与第四轮构建输入一致。CR-001 至 CR-006 的正确性结论和注释覆盖随签收原件留存。A 建议 X 档（GPT-6.2 Astra，`xhigh`），B 实际档位、型号和推理级别未登记。 [签收身份核对](../../../../build/d15-t02/final-verify/signed-verification.json) · [签收问题单原件](../../../../build/d15-t02/final-verify/review-signed.original.md)

正式 Debug、Release 从签收源码重建成功，分别以 `--hidden --poll-limit=3` 正常退出。两配置的雾包通过 160 字节生成 ABI 的两阶段校验，与签收包的 SHA-256 一致。使用重建的 Release 库重新编译签收回放夹具并运行 `perspective`、`endpoints`、`paths` 和 `history`，四组均通过。复用签收的薄雾、均匀积分和缺包恢复回放，以及前轮已复核的容量和控件证据。 [正式产品与回执](../../../../build/d15-t02/final-verify/final-products.json) · [回放编译](../../../../build/d15-t02/final-verify/Compile.ps1) · [运行入口](../../../../build/d15-t02/final-verify/Run.py)

| 规格与覆盖 | 实现与验收依据 |
|---|---|
| `display-post-processing`，2 项需求、4 个场景 | 雾从实际投影与合成 D32 还原米制行程，留边传递原色，散射应用一次预曝光。透视中心、离轴天空和正交精确端点透射均为 0.367621，透视覆盖端点为 0.367672，闭式参考均为 0.367879。有限远面覆盖的零 D32 与天空、雾程截断、均匀透射、+1 EV、偏移栅格和 FXAA 消费均有回放依据。 [图与积分入口](../../../../Engine/Renderer/PostProcess/HeightFog.cpp#L108) · [显示与只读 HDR](../../../../Engine/Renderer/Paths/Forward.cpp#L3328) · [透视读回](../../../../build/d15-t02/final-verify/perspective.log) · [正交端点](../../../../build/d15-t02/final-verify/endpoints.log) · [签收数值回放](../../../../build/d15-t02/a-fix-4/b4-numerics.log) |
| `static-forward-rendering`，4 项需求、14 个场景 | 折射背景与 `ReflectionHdr` 仍取透明前出口。三条路径各有一次雾 Pass 与上传，不透明、折射、BLEND、MASK 孔和天空的读回符合各自代表距离，保留 alpha、D32 与图级透明不确定性。既有透明排序、背景 mip、薄折射过滤和曝光场景沿用 D13-T06 签收基线。 [共享合成](../../../../Engine/Renderer/Paths/Forward.cpp#L3072) · [三路径读回](../../../../build/d15-t02/final-verify/paths.log) · [透明基线](../2026-12-01-integrate-static-transparency/tasks.md#final-verification) |
| `view-preparation`，1 项需求、4 个场景 | 按实际可用程序和附件容量准入并只在匹配图提交后确认。主路开雾票据 834 的普通前驱为零，SSR 与离屏普通前驱均为 833。失配时主路保有 835，恢复接受 837，介质编辑后的 838 使两路重新建史。中性计划、诊断和等待的退路由三路径、缺包及容量回放核对。 [规划入口](../../../../Engine/Renderer/Paths/Forward.cpp#L1304) · [发布入口](../../../../Runtime/Frame.cpp#L791) · [双 View 回放](../../../../build/d15-t02/final-verify/history.log) · [签收缺包回放](../../../../build/d15-t02/a-fix-4/cold.log) · [B 容量回放](../../../../build/d15-t02/a-fix-1/b1-review-budget.log) |
| `static-scene`，1 项需求、1 个场景 | Scene 事务拥有介质及重放端点，通过共同校验原子推进文档和静态内容代。无环境源的介质编辑、非法值和 Undo/Redo 按原生文档与控件证据核对。冻结 SceneFrame 将各 View 要读的介质按值交付。 [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp#L166) · [冻结提取](../../../../Engine/Renderer/Prepare/SceneFrame.cpp#L348) · [文档与领域回放](../../../../build/d15-t02/local-documents.log) |
| `scene-document-persistence`，2 项需求、4 个场景 | v1 保存捕获介质与主 View 的请求，旧文件缺省 Off，无贴图介质及贴图加零消光可往返。最终回放的四项上、下溢拒绝均定位到字段或散射通道，保留活动文档、请求及接受票据 849。显式零衰减正常打开。 [读取入口](../../../../Editor/Session/SceneDocumentRead.cpp#L896) · [保存捕获](../../../../Editor/Session/SceneDocuments.cpp#L350) · [最终 Open 回放](../../../../build/d15-t02/final-verify/endpoints.log) · [正常 v1 回放](../../../../build/d15-t02/local-documents.log) |
| `editor-domain-edits`，1 项需求、1 个场景 | Inspector 的完整数字确认沿 Scene 事务提交，View Settings 根据本轮准备与上次物理回执显示状态。B 的控件回放覆盖非法尾缀及有效 RGB 的一次离散编辑和整组 Undo/Redo。字段单位、有限雾程和透明近似与直接消费者一并核对。 [Inspector](../../../../Editor/Panels/PhysicalInspector.cpp#L858) · [View Settings](../../../../Editor/Panels/Workspace.cpp#L942) · [B 控件回放](../../../../build/d15-t02/a-fix-1/b1-review-inspector.log) |

11 项变更需求和 28 个场景均已按实现、直接消费者及登记的回放核对。OpenSpec 1.13.2 的活动 change 严格校验通过。最终原生回放为 Windows x64、MSVC 19.44 Release、Intel RaptorLake-S Mobile Graphics、单样本 OpenGL 4.6.0，驱动 32.0.101.6129。其他 GPU、后端及完整手工桌面交互未覆盖。临时回放夹具的既有 C4244 与 C4005 编译告警留存于日志。 [Change 严格校验](../../../../build/d15-t02/final-verify/verify-change.json) · [回放编译日志](../../../../build/d15-t02/final-verify/compile.log)

<a id="archive-closeout"></a>

## 规格同步与归档

- 六份主规格合并了 5 项新增需求、6 项修改需求和 11 个新增场景。原有 17 个场景全部保留，排序混合场景按增量将输出称为透明后合成 HDR。归档前 49 份主规格和活动 change 均通过严格校验。 [显示处理](../../../specs/display-post-processing/spec.md) · [共享渲染](../../../specs/static-forward-rendering/spec.md) · [View 准备](../../../specs/view-preparation/spec.md) · [静态 Scene](../../../specs/static-scene/spec.md) · [场景文档](../../../specs/scene-document-persistence/spec.md) · [领域编辑](../../../specs/editor-domain-edits/spec.md) · [合并核对](../../../../build/d15-t02/final-verify/sync-audit.json)
- OpenSpec 1.13.2 于 2026-12-04 归档本 change，归档后六份主规格与增量再次匹配，49 份主规格通过严格校验。B 签收记录随归档保留，原件以签收 SHA-256 单独核对。 [归档回执](../../../../build/d15-t02/final-verify/openspec-archive.json) · [主规格严格校验](../../../../build/d15-t02/final-verify/openspec-post-archive-validation.json) · [签收记录](review-signed.md) · [签收原件](../../../../build/d15-t02/final-verify/review-signed.original.md)
- D15-T02 已验收，开发计划已指向具备前置的 D15-T03。逐像素 reactive、jitter 和 TAA 累积由下一工作包实现。 [当前阶段](../../../../Docs/History/Initial.md#current-stage) · [D15-T03](../../../../Docs/History/Initial.md#d15-t03)
- 归档链接检查通过后，`Docs/CodeReview.md` 已按模板逐字节复位。归档内 15 项任务全部完成，OpenSpec 无活动 change。 [复位前归档核对](../../../../build/d15-t02/final-verify/archive-audit-before-reset.json) · [活动清单](../../../../build/d15-t02/final-verify/openspec-final-list.json)
