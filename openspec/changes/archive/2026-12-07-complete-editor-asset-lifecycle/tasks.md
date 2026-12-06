# Tasks

## 1. CPU 目录与资产载荷

- [x] 1.1 实施开始时登记 [D16-T01](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d16-t01) 与本 change 的引用。接通有界、可取消的项目资源目录快照，在不同进程工作目录用同一资源根观察模型、纹理和环境条目。用一个目录越界或不可完整枚举的对照检查权限与部分结果，确认列表过滤期间没有无关解码。 [目录合同](specs/editor-asset-browser/spec.md#requirement-browse-project-assets-from-a-bounded-directory-snapshot)
- [x] 1.2 在现有 glTF/GLB 导入发布中生成源描述的兼容证据，延续已采纳的 `sourceVersion` 算法。用 glTF 外部依赖改变、GLB JSON chunk 相同而载荷改变以及同字节刷新，核对描述身份、实际依赖指纹和固定 CPU 内容版本各自的变化。 [映射设计](design.md#source-mapping)
- [x] 1.3 实现显式卸载、容量归还和槽复用。用小登记预算锁定旧读者，让旧刷新完成跨越卸载与重载，检查新登记的 generation、旧读者内容、迟到状态和载荷额度。覆盖共享加载的真实消费者与浏览取消，确认业务取消保持其它消费者的资格。 [CPU 卸载合同](specs/cpu-asset-publication/spec.md)

## 2. Scene 候选映射与源版本事务

- [x] 2.1 形成按规范路径、实际源 scene 归组的只读候选，核对所属 Scene、组成员、固定来源、每个存活 SourceRef、Primitive 和材质槽及保留的覆盖。用两个同源实例覆盖源节点移出、删节点、独立覆盖和同名同数量重排。再以描述相同但新有效材质或几何无法承接覆盖的对照证明复验有效。 [采用合同](specs/static-scene/spec.md#requirement-adopt-an-explicitly-confirmed-model-version-as-one-scene-transaction)
- [x] 2.2 接入组级兼容采用与现有编辑历史。一次有效提交更新重新解析的节点、Primitive、有效材质、派生范围和相关版本，保留创作值与身份。检查同一事务前后及一次 Undo/Redo 的固定源、提取结构、覆盖与 bounds。用目标已变更或换场景的迟到确认核对拒绝和历史游标。普通导入、默认与显式 scene 选择走同组约束。 [采用设计](design.md#adoption-and-recovery)
- [x] 2.3 为结构冲突准备受控的组重新实例化，沿既有层级、删除和创建事务验证完整替换。用选择或活动相机指向将退役节点的案例，核对取消与不合法父引用保留旧组，有效确认一次性安装新组并按现有规则更新选择、相机引用和历史。 [重新实例化合同](specs/static-scene/spec.md#requirement-replace-a-conflicted-model-group-through-explicit-reinstantiation)

## 3. 候选驻留、图交接与真实退休

- [x] 3.1 为已导入的顶点页和索引页接通真实后继绘制出口。用同页两个独立写区间核对只有出口依赖存活，后继图读取对应物理范围。检查角色错误、跨未定义区间及无有效接受的拒绝。沿现有编译、执行和公开 RHI 消费链核对图尾状态。 [几何交接合同](specs/render-graph-contract/spec.md)
- [x] 3.2 把候选实际几何、材质及纹理需求接到既有 Renderer 缓存和图内上传准入。以一个可区分新旧几何和纹理的原生回放，先让准备不完整或只获前缀，再取得完整接受，核对 Ready 只归属于匹配的候选与完整生产者，旧版在明确激活前继续绘制。对照可由退休恢复的 Pending 与旧/新共存超过实际预算的拒绝。 [驻留合同](specs/static-gpu-residency/spec.md)
- [x] 3.3 接通候选取消、失配和目录退出后的资源交回。覆盖旧 Draw 仍在途、候选退役及卸载后重载。用成功抽取但无可绘 Primitive 的场景核对已无主的旧目录项退出，页区段和旧 UI 资源只在真实依赖退休后复用。对登记、固定载荷、在途和可复用容量保留观测。 [驻留设计](design.md#candidate-residency) · [D08-T02 验收](../2026-11-20-complete-versioned-gpu-residency/tasks.md#final-verification)

## 4. 正式工作区、缩略图和交付状态

- [x] 4.1 接入工作区面板、路径和类型过滤、加载与源诊断，沿既有 EditorSession 和动作路由提交导入、刷新、确认、冲突恢复和卸载。以正式面板切换及所选文件消失的场景，核对只清理失效的浏览选择与意图，存活场景实例继续可用，卸载行等待新的明确加载。 [资产面板合同](specs/editor-asset-browser/spec.md)
- [x] 4.2 接入有界、按需的缩略图缓存与 UI 纹理代。用可区分版本和用途的纹理/环境源、模型占位和一次显示→隐藏→再显示的原生回放，核对画面、容量、缓存复用、过期完成与 UI token 退休。按目标场景记录目录、作业、像素和 GPU 占用上限及超限表现。 [缩略图设计](design.md#catalog-and-thumbnails)
- [x] 4.3 串联候选 CPU 发布、映射结果、驻留接受、用户确认及最后的后台源复查。重放快速刷新、取消与再次修改源，检查冻结或已切换文档中的意图失效。用确实发生的 Pending、Failed、可采用和实际绘制回执确认面板各状态，检查正常输入在帧槽不足时仍可响应。 [采用入口合同](specs/editor-asset-browser/spec.md#requirement-control-model-refresh-and-observe-the-effective-binding)

## 5. 保存对照与本地集成验证

- [x] 5.1 接通可定位的源冲突和恢复入口，复用已有快照、真实依赖验证和安全替换。用同一份 v1 场景先在候选就绪而尚未采用时 Save/Save As，核对路径、原文件字节及未保存状态，再采用、保存、重开并核对 sourceVersion、稳定 ID、层级和覆盖。对发生于保存期间的采用，只接受对应快照的回执，验证后来编辑仍为未保存。 [持久化增量](specs/scene-document-persistence/spec.md) · [既有文档验证](../2026-11-16-add-static-scene-documents/tasks.md#final-verification)
- [x] 5.2 构建受影响目标及正式 Debug/Release Runtime，通过产品入口复核浏览→导入→重导入→保存→重开与缺源/容量下的保留行为。记录原生设备、输入、资源版本、完整接受与完成证据，以及实际运行、复用和未覆盖范围。开发检查只放入 `build/d16-t01/`，优先复用已登记且输入匹配的探针。当所有实际变更合同和独立风险有代表性证据时结束本地验证。核对受影响使用文档、Markdown 链接和严格 OpenSpec 校验。 [构建说明](../../../../Docs/Build.md) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md) · [D15 阶段基线](../2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification)

<a id="a-local-verification"></a>
## A 本地验证记录

- **目录、指纹及 CPU 额度（1.1–1.3）** 从不同于资源根的进程目录枚举三类资源。普通缺省分类目录视作空目录，非目录项产生部分结果。检验扫描取消与不触发解码。核对 GLB 同 JSON chunk 换载荷、glTF 外部依赖变化、同字节复用、跨卸载的迟到完成和槽位新 generation。单槽几何预算在旧读者存活时继续计费，最后一个旧读者释放后可重新加载。共享请求取消由原生回放覆盖，另一消费者仍取得原请求结果。 [CPU 回放](../../../../build/d16-t01/asset-replay.log) · [原生回放](../../../../build/d16-t01/native/replay.log)
- **模型组和编辑历史（2.1–2.3）** 实际默认和显式 scene 选项实例指向同一源组。依赖变化后保留移动节点、稳定 ID、运行期身份、独立覆盖与已删除节点。合成的同描述候选取消可用 UV，Scene 拒绝保留原覆盖的采用。重排描述触发显式替换，已退役父引用被拒绝。取消保留原组，确认替换后旧选择和活动源相机退役。回放核对 Undo/Redo 的两个固定端点、过期组确认和文档切换。 [用例与判据](../../../../build/d16-t01/LifecycleProbe.cpp)
- **驻留和图出口（3.1–3.3）** 原生顶点、索引页各有两个独立写区间。匹配的精确导出使一个生产者存活，另一写区间被裁剪。错误角色与跨未定义区间被拒绝。后继图经公共 RHI 将接受范围复制并读回。候选回放强制拒绝正常接受，实际前缀票据保留旧代，后续完整接受才使候选就绪。另用 4096 个驻留条目的定向压力探针区分归还后可恢复的 Pending 与同时保留活动和候选集合时的硬限制。成功提取的模型表含无可绘面版本，供核对旧目录退出和持有区间的独立退役。 [原生回放](../../../../build/d16-t01/native/replay.log)
- **工作区及保存（4.1–5.1）** 正式工作区和 EditorSession 的意图边界覆盖类型及路径过滤、浏览选择失效、撤销候选和新源复查。PNG 与 EXR 缩略图由实际 UI 图接受，隐藏时停止登记，重显复用，卸载重载取得新 token。原生视口读回区分采用前旧红色和采用后新绿色，兼容采用完成时保存 v1 源引用，重开保留实体与创作参数。Save 和 Save As 对旧捕获快照明确报冲突，失败保留路径和原文件，保存期间的较晚采用或编辑保持未保存状态。 [原生回放](../../../../build/d16-t01/native/replay.log) · [产品入口](../../../../Docs/Build.md#运行)
- **额度与覆盖口径** 目录最多保留 4096 条文件，扫描最多 16384 项、32 级和 1 Mi 个 UTF-16 单元的路径文本。越界或无法完整枚举会显示部分结果。缩略图缓存至多 32 项和 512 KiB RGBA 像素，4 个作业槽分享另至多 64 KiB 结果像素。图像使用同尺寸 UI 驻留额度，实际在途资源计入设备图池。队列暂满保留占位，缓存已满可淘汰不可见项。回放使用 Windows x64、Intel OpenGL 4.6 和 SDR sRGB，通过测试夹具在正式工作区收集意图的边界注入操作，并用暂缓提交覆盖无槽可用期间的 CPU 推进。驱动队列饱和、其他显卡、人工鼠标交互及完整材质组合矩阵留待对应覆盖。 [夹具](../../../../build/d16-t01/LifecycleFixtures.py) · [回放构建](../../../../build/d16-t01/BuildReplay.py)
- **正式构建、运行及规格（5.2）** Debug 与 Release 的 Physara 目标构建通过，两个正式可执行文件从工作包目录以隐藏窗口启动并退出 0。原生探针链接同批 Release 库并使用对应 Shader 包。核对改动文档和链接，通过严格 OpenSpec 校验。 [Debug 构建](../../../../build/d16-t01/product-Debug.log) · [Release 构建](../../../../build/d16-t01/product-Release.log) · [Debug 启动](../../../../build/d16-t01/debug-smoke.log) · [Release 启动](../../../../build/d16-t01/release-smoke.log) · [严格校验](../../../../build/d16-t01/openspec-validation.json)

<a id="independent-review"></a>
## 6. A/B 独立审查、注释与整改

- [x] 6.1 Agent A 完成本地检查后，在 [当前问题单](review-signed.md) 登记待审版本、工作树输入及生效产物、回放证据、覆盖与限制、建议的 B 审查档位及具体风险。维护者按现有流程调度独立审查。A 完成其交接项后，独立审查及最终验证项继续待办。 [模型档位](../../../../Docs/Developments/AgentModels.md#review-tier)
- [x] 6.2 Agent B 在维护者指定的独立会话核对需求、源码和证据，重点审查映射无法证明时的保留、迟到身份、真实上传资格和在途退休。补齐本轮涉及的第一方文件注释，在同一问题单登记 CR、实际审查配置、注释覆盖及结论。
- [x] 6.3 Agent A 按问题单修正各项并自检，记录与新提交输入对应的修复和最小回归证据。仅由 A 勾选所属整改项。
- [x] 6.4 Agent B 独立复核整改、最终版本及注释，关闭或说明撤回各项 CR，验收后登记签收身份和证据。仅由 B 勾选所属复核项。 [独立审查闭环](../../../../AGENTS.md#review-loop)

A 建议 B 用 X 档复核。重点是失败前缀不能授予采用资格、组变化和共享请求取消的身份边界、真实在途区间退休以及保存快照的固定源核对。 [当前问题单](review-signed.md) · [交接清单](../../../../build/d16-t01/handoff.json)

首轮 B 核对 v2.0 基准及交接哈希，在独立夹具上重跑 CPU 与 Intel OpenGL 4.6 回放，两个正式配置的隐藏窗口启动均退出 0。CR-001 由源码确认候选缺少阴影几何及覆盖材质。CR-002、CR-003 的定向回放分别复现同一轮丢失退休通知，以及按 Windows 文件名拼写拆分同源组。38 个第一方文件只补注释。B 首轮留下三项整改，正式验收待复核。锁定的 OpenSpec CLI 在 B 首轮会话不可用，严格校验采用已核对的 A 交接记录。 [问题单](review-signed.md) · [B CPU 回放](../../../../build/d16-t01/b-review/asset-replay.log) · [B 原生回放](../../../../build/d16-t01/b-review/native-replay.log) · [B 定向对照](../../../../build/d16-t01/b-review/boundary-replay.log) · [注释与源码比对](../../../../build/d16-t01/b-review/comment-audit.json)

<a id="a-first-correction"></a>
### A 首轮整改与自检

- CR-001 和 CR-002 使用实际参与阴影绘制的 OPAQUE UV0 夹具。裁剪新版 caster 生产者后旧组继续绘制。完整接受后，同轮重规划和取消归还原候选拥有权，420 字节待退休范围随帧槽安全复用归零。重新准备并采用后的首个正常阴影图复用已定义的原生顶点、索引范围和覆盖材质行。 [定向回放](../../../../build/d16-t01/a-fix-1/shadow-retirement.log)
- CR-003 使用大小写别名重放混合导入拒绝、组级采用、目录定位、错误摘要拒绝、旧 v1 摘要恢复和规范重存。另用实际启用大小写敏感的 NTFS 目录创建仅大小写有别的模型文件，验证独立登记、同文档保存以及卸载后独立冷开。 [生命周期回放](../../../../build/d16-t01/a-fix-1/lifecycle-replay.log) · [NTFS 对照](../../../../build/d16-t01/a-fix-1/case-sensitive.log)
- 用当前 Release 库重跑既有 CPU 资产探针和完整生命周期，包括图范围交接、失败前缀、缩略图、采用、撤销和持久化。正式 Debug 和 Release 构建及隐藏启动均成功。OpenSpec 1.13.2 严格校验和 Markdown 链接检查通过。原生运行使用 Intel RaptorLake-S OpenGL 4.6，未覆盖其他设备、完整材质矩阵和人工鼠标交互。当前进入 B 独立复核。 [CPU 回放](../../../../build/d16-t01/a-fix-1/asset-replay.log) · [严格校验](../../../../build/d16-t01/a-fix-1/openspec-validation.json) · [整改交接](../../../../build/d16-t01/a-fix-1/handoff.json)

<a id="b-first-correction-review"></a>
### B 首轮整改复核

- 独立复核 A 交接的基准、diff、60 个工作区文件、正式产品、Release 库、Shader 包、输入及证据哈希。用独立夹具运行匹配的 CPU 与三个原生回放。CR-001 的首个新版阴影图复用已接受的 caster 顶点、索引与覆盖行，CR-002 的同轮取消正确退休原候选，420 字节待退休范围随槽轮转归零。两项由 B 勾选。 [交接核对](../../../../build/d16-t01/b-recheck-1/handoff-check.log) · [CPU 回放](../../../../build/d16-t01/b-recheck-1/asset-replay.log) · [阴影与退休回放](../../../../build/d16-t01/b-recheck-1/shadow-replay.log)
- CR-003 在磁盘拼写稳定时通过别名、旧 v1 摘要、错误摘要和 NTFS 大小写敏感目录对照。B 以本轮 Release 库构建的定向探针发现，仅大小写改名后旧路径仍指向同一文件，目录却判为缺失。更新外部 buffer 后旧实例找不到换绑组，普通实例化仍可混入新指纹。保留 CR-003，等待再次整改。 [生命周期回放](../../../../build/d16-t01/b-recheck-1/lifecycle-replay.log) · [大小写敏感目录回放](../../../../build/d16-t01/b-recheck-1/case-sensitive-replay.log) · [仅大小写改名对照](../../../../build/d16-t01/b-recheck-1/case-rename-replay.log)
- 同步更新了 12 个第一方文件的注释，按哈希和非注释行核对改动。原生检查使用 Intel RaptorLake-S OpenGL 4.6。严格 OpenSpec 校验沿用本轮 A 的记录。6.4 仍待签收。 [注释与源码比对](../../../../build/d16-t01/b-recheck-1/comment-audit.json) · [问题单](review-signed.md)

<a id="a-second-correction"></a>
### A 再整改与自检

- 核对 B 本轮 12 个注释文件及其余交接源码。CR-003 将实际目录的大小写查找规则贯通目录和模型登记、固定来源比对、Scene 事务分组及 v1 旧别名核对。目录刷新仍能定位仅大小写改名的活动模型，源 scene 和固定版本继续约束组级采用。 [B 输入核对](../../../../build/d16-t01/a-fix-2/review-inputs.json) · [改名回放判据](../../../../build/d16-t01/a-fix-2/CaseRenameCase.hpp)
- 改名回放先改文件，再改父目录的大小写。原画面、选择和登记仍有效。修改依赖后普通实例化和旧版本保存被拒绝，两个原实例一次确认采用，并以实际拼写保存后卸载和冷重开。以当前 Release 重跑资产 CPU 探针和生命周期回放，验证旧 v1 摘要兼容、错误摘要拒绝、缩略图、上传前缀拒绝和文档交接。实际 NTFS 大小写敏感目录中的两个文件仍能独立登记、保存和冷重开。 [改名回放](../../../../build/d16-t01/a-fix-2/case-rename-replay.log) · [CPU 回放](../../../../build/d16-t01/a-fix-2/asset-replay.log) · [生命周期回放](../../../../build/d16-t01/a-fix-2/lifecycle-replay.log) · [NTFS 对照](../../../../build/d16-t01/a-fix-2/case-sensitive-replay.log)
- 正式 Debug、Release 构建与隐藏启动通过，OpenSpec 1.13.2 严格校验、Markdown 链接及 diff 检查通过。本轮原生验证设备为 Intel RaptorLake-S OpenGL 4.6，交互由回放驱动。CR-003 待 B 独立复核。 [严格校验](../../../../build/d16-t01/a-fix-2/openspec-validation.json) · [再整改交接](../../../../build/d16-t01/a-fix-2/handoff.json)

<a id="b-second-correction-review"></a>
### B 第二轮整改复核

- A 第二轮整改的基准、两份 diff、60 个工作区文件及登记产品和回放输入均与交接清单匹配。B 使用独立夹具重跑 CPU 资产、全生命周期、NTFS 大小写敏感目录、活动期间仅改叶子及父目录大小写、阴影与候选退休。原 CR-003 改名用例在票据 20 一次采用两个实例，冷重开后在票据 27 绘制。CR-001 的覆盖区间复用和 CR-002 的 420 字节退休也通过，保留两项通过结论。 [交接核对](../../../../build/d16-t01/b-recheck-2/handoff-check.log) · [改名回放](../../../../build/d16-t01/b-recheck-2/case-rename-replay.log) · [阴影及退休回放](../../../../build/d16-t01/b-recheck-2/shadow-replay.log)
- B 按本轮 Release 库独立编译的探针在同一目录切换大小写敏感标志，原模型和依赖移回后仍通过旧源字节核对。修改外部 buffer 后，新旧版本保持同一登记、精确路径和源 scene，Scene 却允许新旧指纹并存，采用无法定位原组。保留 CR-003，等待下一轮整改。 [目录规则变化回放](../../../../build/d16-t01/b-recheck-2/case-policy-replay.log) · [复现探针](../../../../build/d16-t01/b-recheck-2/CasePolicyProbe.cpp)
- 同步更新 8 个第一方文件的独立注释。原生回放设备为 Intel RaptorLake-S OpenGL 4.6。B 复用了交接中哈希匹配的正式产品及其 A 严格 OpenSpec 校验记录。6.4 仍待签收。 [注释与源码比对](../../../../build/d16-t01/b-recheck-2/comment-audit.json) · [严格校验](../../../../build/d16-t01/a-fix-2/openspec-validation.json) · [问题单](review-signed.md)

<a id="a-third-correction"></a>
### A 第三轮整改与自检

- 核对 B 的 8 个注释文件和其余交接源码。精确路径与源 scene 相同的记录继续按同组验证。不同大小写拼写按双方的实际目录规则核对。Scene 在可能同组的范围内逐个检查固定版本，目录和登记查询用实际观察到的条目核对新出现的不同拼写。 [B 输入核对](../../../../build/d16-t01/a-fix-3/review-inputs.json) · [回放判据](../../../../build/d16-t01/a-fix-3/CasePolicyCase.hpp)
- 使用同一 NTFS 目录切换为大小写敏感，确认固定模型和依赖移回后原字节可核对。改原 buffer 后刷新原登记，构造混合版本的场景、普通导入和保存旧版均被拒绝，两个原实例一次确认采用。切换后新增的不同大小写文件独立登记，随采用后的场景保存和卸载，再冷重开两个来源。 [目录规则变化回放](../../../../build/d16-t01/a-fix-3/case-policy-replay.log)
- 正式 Debug 和 Release 构建及隐藏启动通过。当前 Release 重跑既有资产 CPU、活动文件及父目录仅改变大小写、完整生命周期和 NTFS 大小写敏感文件独立冷重开。原生使用 Intel RaptorLake-S OpenGL 4.6，编辑操作由回放驱动。OpenSpec 1.13.2 严格校验与链接检查通过。CR-003 待 B 独立复核。 [CPU 回放](../../../../build/d16-t01/a-fix-3/asset-replay.log) · [改名回放](../../../../build/d16-t01/a-fix-3/case-rename-replay.log) · [生命周期回放](../../../../build/d16-t01/a-fix-3/lifecycle-replay.log) · [NTFS 对照](../../../../build/d16-t01/a-fix-3/case-sensitive-replay.log) · [严格校验](../../../../build/d16-t01/a-fix-3/openspec-validation.json) · [第三轮整改交接](../../../../build/d16-t01/a-fix-3/handoff.json)

<a id="b-third-correction-review"></a>
### B 第三轮整改复核

- 核对 A 第三轮基准、diff、60 个工作区文件、产品、库、Shader 包和登记证据的哈希。用独立夹具运行 CPU 和五项原生回放。上轮精确路径目录规则变化对照通过，旧组一次采用后和新增独立文件一起冷重开。原有仅改大小写、旧 v1 与错误摘要、大小写敏感的双文件对照也通过。CR-001 首个新版阴影图复用已接受的精确范围，CR-002 待退休几何随槽轮转归零，两项保留通过。 [交接核对](../../../../build/d16-t01/b-recheck-3/handoff-check.log) · [精确路径切换](../../../../build/d16-t01/b-recheck-3/case-policy-replay.log) · [阴影及退休回放](../../../../build/d16-t01/b-recheck-3/shadow-replay.log)
- B 以匹配的 Release 库编译探针，确认目录由敏感切换为不敏感后仅改文件名大小写，前后拼写仍指向同一文件，旧固定字节可核对，完整目录也识别旧拼写。更新实际依赖后，新拼写仍被拆出新登记，采用找不到旧组，普通实例化允许不同指纹并存。保留 CR-003 等待整改。 [反向切换并改名回放](../../../../build/d16-t01/b-recheck-3/case-policy-rename-replay.log) · [复现探针](../../../../build/d16-t01/b-recheck-3/CasePolicyRenameProbe.cpp)
- 同步更新 7 个第一方文件的独立注释。原生回放设备为 Intel RaptorLake-S OpenGL 4.6。严格 OpenSpec 校验沿用 A 第三轮匹配的记录。6.4 仍待签收。 [注释与源码比对](../../../../build/d16-t01/b-recheck-3/comment-audit.json) · [严格校验](../../../../build/d16-t01/a-fix-3/openspec-validation.json) · [问题单](review-signed.md)

<a id="a-fourth-correction"></a>
### A 第四轮整改与自检

- 核对 B 的 7 个注释文件及其余交接源码。显式冷入口及枚举到的模型用当前核实的查找规则定位旧登记，Scene 比较不同拼写时取较新的受控读取证据，v1 摘要复算前核对当前路径。路径精确比较及所选源 scene 继续限定来源组。 [B 输入核对](../../../../build/d16-t01/a-fix-4/review-inputs.json) · [反向切换回放判据](../../../../build/d16-t01/a-fix-4/PolicyRenameCase.hpp)
- 同一 NTFS 目录从敏感切到不敏感再改名。新旧拼写仍可打开同一文件，旧字节及指纹可核验。已有登记在目录刷新前后均可复用。更改外部 buffer 后，当前候选阻止混合构造、普通实例化及旧版保存。两个原实例一次采用，撤销与重做通过，按实际拼写保存并卸载后成功冷重开。 [反向切换并改名回放](../../../../build/d16-t01/a-fix-4/case-policy-rename-replay.log)
- 正式 Debug 与 Release 构建及隐藏启动通过。以当前 Release 库重跑 CPU 资产、同路径规则切换、活动模型及父目录仅改变大小写、生命周期和 NTFS 独立路径。原生使用 Intel RaptorLake-S OpenGL 4.6，编辑操作由回放驱动。OpenSpec 1.13.2 严格校验、Markdown 链接和 diff 检查通过。CR-003 待 B 独立复核。 [CPU 回放](../../../../build/d16-t01/a-fix-4/asset-replay.log) · [原规则切换回放](../../../../build/d16-t01/a-fix-4/case-policy-replay.log) · [改名回放](../../../../build/d16-t01/a-fix-4/case-rename-replay.log) · [生命周期回放](../../../../build/d16-t01/a-fix-4/lifecycle-replay.log) · [NTFS 对照](../../../../build/d16-t01/a-fix-4/case-sensitive-replay.log) · [严格校验](../../../../build/d16-t01/a-fix-4/openspec-validation.json) · [第四轮整改交接](../../../../build/d16-t01/a-fix-4/handoff.json)

<a id="b-fourth-correction-review"></a>
### B 第四轮整改复核与重新审查

- 核对 A 第四轮基准、两份 diff、60 个工作区输入和全部登记证据。独立夹具重跑 CPU 及六项原生回放。CR-001 首个正常新版阴影图复用同一顶点、索引和材质范围，4 个 caster 合成 1 个批次。CR-002 同轮取消正确退出原候选，待退休几何由 420 字节归零。CR-003 已通过双向目录规则切换、仅改文件或父目录大小写、旧 v1 摘要及独立双文件对照。原失败情形一次采用两个实例，在票据 18 绘制，撤销重做后可保存，票据 25 绘制冷重开的文档。 [交接核对](../../../../build/d16-t01/b-recheck-4/handoff-check.log) · [CPU 资产](../../../../build/d16-t01/b-recheck-4/asset-replay.log) · [阴影及退休](../../../../build/d16-t01/b-recheck-4/shadow-replay.log) · [改名与采用](../../../../build/d16-t01/b-recheck-4/case-policy-rename-replay.log) · [完整生命周期](../../../../build/d16-t01/b-recheck-4/lifecycle-replay.log)
- 重新按六项规格核对资产登记、Scene/历史和 v1、GPU 准备和图尾接受、UI 与 Runtime 消费。新增 CR-004，完整目录已确认选中模型缺失，待提交的浏览器实例化仍在字段手势结束后增加一个实例并写入历史。新增 CR-005，真实 PNG 和 EXR 的旧路径均可读回相同文件，仅改名大小写后选择仍被清除，当前条目另建登记。两项已用相同 Release 库从工作区意图入口复现。修正条件与正反对照在问题单。 [正式问题单](review-signed.md) · [工作区用例](../../../../build/d16-t01/b-recheck-4/ReviewCases.hpp) · [原生结果](../../../../build/d16-t01/b-recheck-4/browser-boundaries.log)
- 6 个第一方文件仅调整独立注释，已核对非注释行。原生设备为 Intel RaptorLake-S OpenGL 4.6，操作由回放驱动。正式两配置的构建、启动及严格 OpenSpec 校验复用哈希匹配的 A 第四轮证据。CR-004、CR-005 待 A 整改，6.4 与最终验证保持待办。 [注释比对](../../../../build/d16-t01/b-recheck-4/comment-audit.json) · [B 证据身份](../../../../build/d16-t01/b-recheck-4/review-inputs.json) · [严格校验](../../../../build/d16-t01/a-fix-4/openspec-validation.json)

<a id="a-fifth-correction"></a>
### A 第五轮整改与自检

- 按 A 第四轮交接和 B 的注释核对 58 个输入，其中 6 个采用 B 的注释版本。SceneImport 在提交前核对浏览器意图与本轮完整目录，移除匹配来源时取消待提交实例化。工作区原生回放中根数与文档版本保持 1，历史只含原实例，共享 CPU 请求和固定版本仍可读取。部分目录、无关来源缺失和手动指定路径均完成一次合法提交。 [B 输入核对](../../../../build/d16-t01/a-fix-5/review-inputs.json) · [工作区回放](../../../../build/d16-t01/a-fix-5/browser-boundaries.log)
- 目录枚举和受控加载都取得纹理与环境的路径查找规则。PNG、EXR 仅改名大小写后，旧选择定位到新行，刷新前后复用相同登记及请求，新行可以卸载原登记。完整目录确认源已移出时清除选择，固定版本仍可读取。真实 NTFS 大小写敏感子目录中的双文件分别登记、加载和卸载。 [定向用例](../../../../build/d16-t01/a-fix-5/BrowserCases.hpp) · [原生结果](../../../../build/d16-t01/a-fix-5/browser-boundaries.log)
- 正式 Debug 与 Release 构建及隐藏启动通过。以当前 Release 库回放 CPU 资产、生命周期、模型改名和双向目录规则切换、敏感目录独立模型、阴影及退休。OpenSpec 1.13.2 严格校验、Markdown 链接及 diff 检查通过。原生设备为 Intel RaptorLake-S OpenGL 4.6，工作区操作由回放驱动。CR-004、CR-005 与 6.4 待 B 复核。 [生命周期](../../../../build/d16-t01/a-fix-5/lifecycle-replay.log) · [阴影及退休](../../../../build/d16-t01/a-fix-5/shadow-replay.log) · [严格校验](../../../../build/d16-t01/a-fix-5/openspec-validation.json) · [本轮交接](../../../../build/d16-t01/a-fix-5/handoff.json)

<a id="b-fifth-correction-review"></a>
### B 第五轮整改复核

- 核对 A 第五轮基准、两份 diff、61 个工作区输入、两套正式产品、23 个 Release 库、748 个 Shader 包及登记的回放材料。独立夹具运行资产 CPU 与七项原生回放。CR-001 至 CR-003 原回归通过，包括新版首个阴影图复用 4 个 caster 的准备区间、420 字节待退休几何归零及模型换绑后冷重开。 [交接核对](../../../../build/d16-t01/b-recheck-5/handoff-check.log) · [CPU 回放](../../../../build/d16-t01/b-recheck-5/asset-replay.log) · [阴影与退休](../../../../build/d16-t01/b-recheck-5/shadow-replay.log) · [模型改名及冷重开](../../../../build/d16-t01/b-recheck-5/case-policy-rename-replay.log)
- CR-004 通过。完整目录确认匹配来源缺失后，等待手势的浏览器实例化取消，原根数和文档版本保持 1，撤销历史和共享请求正确。部分目录、无关来源消失及显式路径导入均可继续。CR-005 已通过直接改名、实际缺失、原登记卸载和敏感目录双文件对照。 [浏览器原生回放](../../../../build/d16-t01/b-recheck-5/browser-boundaries.log)
- CR-005 保留。B 用本轮 Release 库和已核对的观察代码编译独立用例。来源暂时缺失时，另一拼写产生失败登记。还原原文件再仅改名大小写后，目录可验证两个拼写仍指向同一文件，新行却命中失败登记。面板加载后两份登记同时就绪，一次卸载后原登记仍显示就绪。真实 PNG 与 EXR 均复现。 [问题单与验收条件](review-signed.md) · [定向用例](../../../../build/d16-t01/b-recheck-5/FailedAliasCase.hpp) · [定向结果](../../../../build/d16-t01/b-recheck-5/failed-alias.log)
- 5 个第一方文件只更新独立注释。原生回放使用 Intel RaptorLake-S OpenGL 4.6。正式构建、启动和严格规格校验复用 A 的匹配证据。6.4、7.1 和 7.2 保持待办。 [注释比对](../../../../build/d16-t01/b-recheck-5/comment-audit.json) · [B 证据身份](../../../../build/d16-t01/b-recheck-5/review-inputs.json)

<a id="a-sixth-correction"></a>
### A 第六轮整改与自检

- 核对 B 第五轮 61 个工作区输入、5 个注释文件及登记证据。AssetManager 在目录发布、显式冷请求准入或成功读取结果交回时使用当前查找规则，确认来源匹配后释放无文件证据且无发布记录的多余登记。 [B 输入核对](../../../../build/d16-t01/a-fix-6/review-inputs.json) · [来源恢复场景](specs/editor-asset-browser/spec.md#scenario-recover-a-registered-source-after-a-failed-alias-request)
- 原样重放 B 的 PNG、EXR 用例。两类资产在文件恢复并改名后均显示原槽 0，加载复用原请求，一次卸载后当前行变为未加载。暂停实际文件读取的 CPU 对照分别验证目录刷新前的显式重试和 worker 观察到文件恢复后发布，原请求保持可用，退役的票据无法占用后续登记，固定读者可在卸载再加载后核对原字节。原生回放继续验证大小写敏感目录中独立文件的卸载。 [失败登记回放](../../../../build/d16-t01/a-fix-6/failed-alias.log) · [在途对照](../../../../build/d16-t01/a-fix-6/alias-races.log) · [原生浏览器回归](../../../../build/d16-t01/a-fix-6/browser-boundaries.log)
- 重跑资产 CPU 和七项原生回放，包括模型目录规则切换、冷重开、完整生命周期、阴影和候选退休。原生使用 Intel RaptorLake-S OpenGL 4.6，工作区操作由回放驱动。 [CPU 回放](../../../../build/d16-t01/a-fix-6/asset-replay.log) · [生命周期](../../../../build/d16-t01/a-fix-6/lifecycle-replay.log) · [阴影及退休](../../../../build/d16-t01/a-fix-6/shadow-replay.log)
- 正式 Debug 与 Release 构建及隐藏启动通过。OpenSpec 1.13.2 严格校验、Markdown 链接和 diff 检查通过。CR-005 和 6.4 待 B 复核。 [Debug 构建](../../../../build/d16-t01/a-fix-6/product-Debug.log) · [Release 构建](../../../../build/d16-t01/a-fix-6/product-Release.log) · [严格校验](../../../../build/d16-t01/a-fix-6/openspec-validation.json) · [本轮交接](../../../../build/d16-t01/a-fix-6/handoff.json)

<a id="b-sixth-correction-review"></a>
### B 第六轮整改复核

- 实际工作树、暂存与未暂存 diff、61 个输入和 A 登记的产品、库、Shader 包、探针及日志均与第六轮清单匹配。B 使用独立夹具重跑资产 CPU 检查、八项原生回放及四项读取时序。CR-001 至 CR-004 保持通过。 [输入核对](../../../../build/d16-t01/b-recheck-6/handoff-check.log) · [阴影与退休](../../../../build/d16-t01/b-recheck-6/shadow-replay.log) · [工作区回归](../../../../build/d16-t01/b-recheck-6/browser-boundaries.log)
- 原 CR-005 反例通过。先有可用登记时，PNG 和 EXR 从当前行加载共用原请求，一次卸载后行状态已清除。显式重试、延迟读取、旧读者和重载后的登记代均通过对照。 [原用例回放](../../../../build/d16-t01/b-recheck-6/failed-alias.log) · [受控读取时序](../../../../build/d16-t01/b-recheck-6/alias-races.log)
- CR-005 保留。两个大小写拼写在首次加载成功前均曾失败。文件恢复后完整目录确认它们指向同一来源，从当前行成功加载并卸载一次，重选仍查到另一条 Failed 登记。PNG 与 EXR 均复现。固定读者的字节核验通过。验收要求为一次卸载后两种拼写均无有效登记，并保留敏感目录中的独立文件。 [当前问题单](review-signed.md) · [独立用例](../../../../build/d16-t01/b-recheck-6/ColdAliasUnload.hpp) · [原生结果](../../../../build/d16-t01/b-recheck-6/cold-alias-unload.log)
- 仅更新第一方 AssetManager.cpp 的独立注释，非注释行与 A 一致。原生回放使用 Intel RaptorLake-S OpenGL 4.6。正式两配置构建、启动及严格规格校验复用 A 的匹配记录。6.4、7.1、7.2 待办。 [注释比对](../../../../build/d16-t01/b-recheck-6/comment-audit.json) · [B 证据身份](../../../../build/d16-t01/b-recheck-6/review-inputs.json)

<a id="a-seventh-correction"></a>
### A 第七轮整改与自检

- 核对 B 第六轮 61 个工作区输入和 30 份登记证据，纳入 AssetManager.cpp 的独立注释。目录发布、显式冷请求和后台读取共用同源登记选择。首次取得文件证据时也保留一条登记并退出已证实同源的多余登记。后台读取的路径证据随完成包提交，同内容刷新和解码失败仍能交付已核实的路径。 [B 输入核对](../../../../build/d16-t01/a-fix-7/review-inputs.json) · [首次恢复场景](specs/editor-asset-browser/spec.md#scenario-recover-both-failed-spellings-before-the-first-successful-load)
- B 原用例的 PNG、EXR 均产生两条失败登记。文件恢复后成功加载，一次卸载即清除行状态，并核验固定字节。新增受控读取对照验证显式冷请求和后台读取各自先证实同源时，两种拼写都在一次卸载后清除。同内容刷新复用原 EXR 版本并退出期间新建的别名登记。原有先成功后失败、迟到结果、旧读者和敏感目录双文件对照均通过。 [首次加载回放](../../../../build/d16-t01/a-fix-7/cold-alias-unload.log) · [先有成功登记回放](../../../../build/d16-t01/a-fix-7/failed-alias.log) · [受控读取对照](../../../../build/d16-t01/a-fix-7/alias-races.log) · [大小写敏感目录对照](../../../../build/d16-t01/a-fix-7/browser-boundaries.log)
- 正式 Debug 和 Release 构建及隐藏启动通过。重跑资产 CPU、九项原生回放和七项受控读取对照。原生使用 Intel RaptorLake-S OpenGL 4.6，工作区操作由回放驱动。OpenSpec 1.13.2 严格校验、Markdown 链接和 diff 检查通过。CR-005 和 6.4 待 B 复核。 [CPU 回放](../../../../build/d16-t01/a-fix-7/asset-replay.log) · [严格校验](../../../../build/d16-t01/a-fix-7/openspec-validation.json) · [本轮交接](../../../../build/d16-t01/a-fix-7/handoff.json)

<a id="b-seventh-correction-review"></a>
### B 第七轮整改复核与签收

- B 已签收 D16-T01，CR-001 至 CR-005 全部关闭。基准 `e7e40da26a7a210a1ba87245fb8a997b4e06e86b`，分支 `v2.0`。已核对 A 第七轮暂存和未暂存 diff、61 个工作区输入、Debug/Release 正式程序、23 个 Release 库、748 个 Shader 包和登记证据。B 仅在 AssetManager.cpp 补充独立注释，并更新本任务记录和问题单。签收清单固定上述修改后的输入。A 建议 X 档，本会话无法核实实际模型与推理档位。 [版本核对](../../../../build/d16-t01/b-recheck-7/handoff-check.log) · [注释核对](../../../../build/d16-t01/b-recheck-7/comment-audit.json) · [签收清单](../../../../build/d16-t01/b-recheck-7/signed-inputs.json)
- CR-005 的 PNG、EXR 在首次加载前已有两条失败登记时，恢复后均可成功加载并一次卸载。重选当前行无登记，固定读者字节正确。先有可用登记、显式冷请求与后台读取分别先取得证据、同内容刷新、迟到回执与真实敏感目录双文件均通过。额外对照中，读取成功但 EXR 解码失败，原请求准确报告错误、旧版本保持可用，临时登记已退休。 [首次恢复](../../../../build/d16-t01/b-recheck-7/cold-alias-unload.log) · [已发布来源恢复](../../../../build/d16-t01/b-recheck-7/failed-alias.log) · [读取时序](../../../../build/d16-t01/b-recheck-7/alias-races.log) · [解码失败](../../../../build/d16-t01/b-recheck-7/decode-failure.log)
- 独立回放确认 CR-001 的新版阴影绘制复用候选已接受的几何和材质范围，CR-002 的 420 字节待退休几何在槽轮转后归零。CR-003 的模型组通过改名、规则切换、采用和冷重开，CR-004 的目录缺失不会追加实例或历史。资产 CPU、九项原生回放、七项受控读取对照和额外失败用例通过。验证使用 Intel RaptorLake-S OpenGL 4.6 和程序驱动的工作区输入。正式构建与启动沿用 A 的同版本证据。OpenSpec 1.13.2 严格校验通过。7.1、7.2 留给 A 核对签收输入、完成最终验证并归档。 [资产 CPU](../../../../build/d16-t01/b-recheck-7/asset-replay.log) · [阴影与退休](../../../../build/d16-t01/b-recheck-7/shadow-replay.log) · [模型冷重开](../../../../build/d16-t01/b-recheck-7/case-policy-rename-replay.log) · [目录及历史](../../../../build/d16-t01/b-recheck-7/browser-boundaries.log) · [严格校验](../../../../build/d16-t01/b-recheck-7/openspec-validation.json)

<a id="final-verification"></a>
## 7. 最终验证、规格同步与归档

- [x] 7.1 A 核对 B 签收的源码、工作树、正式产物及回放输入，按六份增量完成最终验证。 [最终验证](#a-final-verify)
- [x] 7.2 六份增量已同步并通过严格校验。归档保留签收问题单与最终验证记录，开发计划已指向 D16-T02，活页问题单已重置。 [规格同步与归档](#archive-closeout)

<a id="a-final-verify"></a>
### A 最终验证

2026-12-07，A 在回放前后核对 `v2.0` 的基准 `e7e40da26a7a210a1ba87245fb8a997b4e06e86b`、两份 diff、61 个工作区输入、2 个正式程序、23 个 Release 库、748 个 Shader 包及登记的 A／B 回放输入，均与 B 签收记录匹配。复用对应正式构建、Shader 包和探针，两次隐藏启动均退出 0。以独立夹具重跑资产 CPU、九项原生回放、七项受控读取对照与 EXR 解码失败对照，执行前的 98 份夹具与签收证据一致。 [签收输入核对](../../../../build/d16-t01/final-verify/signed-intake.json) · [运行回执](../../../../build/d16-t01/final-verify/run-receipts.json) · [最终证据汇总](../../../../build/d16-t01/final-verify/verification.json)

| 能力 | 实现及验收 |
| --- | --- |
| `cpu-asset-publication` | AssetManager 统一撤销登记及在途请求的发布资格，固定读者随自身寿命保有载荷。小容量和读取时序回放确认槽归还、重载取得新代、旧票据失效及旧像素仍可读。 [资产服务](../../../../Engine/Asset/AssetManager.cpp) · [CPU 回放](../../../../build/d16-t01/final-verify/asset-replay.log) · [读取时序](../../../../build/d16-t01/final-verify/alias-races.log) |
| `editor-asset-browser` | 有界目录与状态由 AssetManager 发布。工作区按实际路径查找并按需保留缩略图，存活实例的来源诊断沿固定版本读取。完整目录确认目标不存在时，等待编辑手势的实例化取消，场景及历史维持原值。两类图像的正常改名、两个失败拼写的首次恢复、旧成功版本、敏感目录双文件及解码报错后保留固定版本均通过。 [浏览会话](../../../../Editor/Session/AssetBrowser.cpp) · [缩略图](../../../../Editor/ImGui/AssetThumbnails.cpp) · [工作区回放](../../../../build/d16-t01/final-verify/browser-boundaries.log) · [首次恢复](../../../../build/d16-t01/final-verify/cold-alias-unload.log) · [解码失败](../../../../build/d16-t01/final-verify/decode-failure.log) |
| `render-graph-contract` | 顶点、索引页按角色和实际字节范围交接。真实编译裁剪未导出写入、拒绝错误角色及未定义范围，后继图读回接受页的确切物理字节。 [图出口](../../../../Engine/Renderer/RenderGraph/PassResources.cpp) · [原生读回](../../../../build/d16-t01/final-verify/lifecycle-replay.log) |
| `static-gpu-residency` | Forward 和 Runtime 按候选、完整接受票据及实际消费范围确认可采用资格。提交前缀保留旧画面，首个新版阴影图复用已接受的几何与覆盖材质。重新规划再取消仍退出上个实际驻留候选，420 字节待退休几何随槽轮转归零。 [候选驻留](../../../../Engine/Renderer/Paths/Forward.cpp) · [接受链](../../../../Runtime/Frame.cpp) · [阴影及退休](../../../../build/d16-t01/final-verify/shadow-replay.log) |
| `static-scene` | 同源模型采用沿 Scene 事务一次换绑，保留稳定身份及有效覆盖。回放复验组变更拒绝旧确认、固定端点 Undo／Redo 及显式重新实例化；已退役选择和活动相机按事务更新。 [场景事务](../../../../Engine/Scene/Scene.cpp) · [工作区生命周期](../../../../build/d16-t01/final-verify/lifecycle-replay.log) |
| `scene-document-persistence` | 文档继续以项目根和固定源快照恢复 v1。候选未采用时保存拒绝旧源，正常采用后按实际引用保存并重开。迟到保存只确认捕获的版本。验证旧摘要、仅改大小写、真实大小写敏感双文件及目录规则双向切换。 [文档资产读取](../../../../Editor/Session/SceneDocumentAssets.cpp) · [文档事务](../../../../Editor/Session/SceneDocuments.cpp) · [改名与冷重开](../../../../build/d16-t01/final-verify/case-policy-rename-replay.log) |

六份增量包含 9 条需求和 30 个场景。核对可观察行为、直接实现及匹配的回放记录，目录与版本由 AssetManager 持有，编辑与保存沿 Scene 和 EditorSession 的事务，GPU 准备沿现有 RenderGraph 和接受票据。原生验证范围为 Windows x64、Intel RaptorLake-S OpenGL 4.6.0 Build 32.0.101.6129 和程序驱动的工作区操作。人工鼠标交互、其他设备、完整材质矩阵及驱动队列饱和留在后续覆盖。A 建议 B 使用 X 档，实际档位、模型及推理级别未获确认。 [B 签收与配置记录](#b-seventh-correction-review) · [签收问题单原件](../../../../build/d16-t01/final-verify/CodeReview.signed.md)

<a id="archive-closeout"></a>
### 规格同步与归档

2026-12-07，同步 6 个能力的增量，包括新增资产浏览主规格、向 4 个能力追加需求和更新场景文档引用需求。8 条新增、1 条修改，保留已有场景及其他需求。OpenSpec 1.13.2 严格校验通过 50 份主规格及本 change。 [同步清单](../../../../build/d16-t01/final-verify/spec-sync-plan.json) · [主规格校验](../../../../build/d16-t01/final-verify/openspec-validate-specs.json) · [Change 校验](../../../../build/d16-t01/final-verify/openspec-validate-change.json)

归档保留 B 第七轮签收的问题单、工作区和实跑证据。归档副本沿用签收内容并修正相对链接，签收原件 SHA-256 为 `9f2ddb9ee3b0df5c99a34e31bfb5ed1ff529bd7059be4c15a8cd956cc1c75ad2`。签收与最终验证均留存后重置活页问题单，D16-T01 完成，D16-T02 的前置已满足。 [签收问题单](review-signed.md) · [签收原件](../../../../build/d16-t01/final-verify/CodeReview.signed.md) · [开发计划](../../../../Docs/Developments/Developments.md#current-stage)
