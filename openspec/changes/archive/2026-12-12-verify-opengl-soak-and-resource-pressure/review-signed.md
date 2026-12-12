# Code Review

> 2026-12-12 B 第二次复核签收时的问题单。下方内容保留当时状态，已调整相对链接。原件 SHA-256 为 `7bbcb831df2f69faf1685456428a73040ce0079b38931675d9c5c36ae188be42`。[签收原件](../../../../build/artifacts/d17-t04/final-verify/signed/review-signed-original.md) · [随后完成的 A 最终验证](tasks.md#a-final-verify)

> 当前审查的问题单，按 [独立审查闭环](../../../../.agents/skills/physara-review/SKILL.md) 和 [注释标准](../../../../.agents/skills/physara-cpp/SKILL.md#annotation) 使用。验收与证据留存完成后按规范重置本文件；空模板不代表验收通过。
> 审查无需关注 build 目录内容，只审核 Spec 实际开发内容。

## 本轮交接

| 项目 | 内容 |
|---|---|
| 状态 / 轮次 | 2026-12-12，B 第二次独立复核完成。**CR-001 至 CR-003 全部关闭，代码与注释通过，交 A 最终验证。** |
| 模式 / 关联范围 | [D17-T04](../../../../Docs/Developments/D16-D17-EditorAndDelivery.md#d17-t04) · [verify-opengl-soak-and-resource-pressure](proposal.md) |
| Agent-A / Agent-B 会话 | A 为本次实施会话，B 为维护者调度的独立首审及复核会话。 |
| 首审版本 | `v2.0@696d7da7a5a086dee93db8a73b3d2d5cf5f97247`，交接时暂存区为空。未暂存的 StaticGpu.cpp、两份开发计划及本单，未跟踪的 Change 五个文件，另有 AgentModels.md 既有修改。B 编辑前逐项匹配[交接清单](../../../../build/artifacts/d17-t04/handoff.json)的 10 个工作区文件、129 项登记材料及 Debug / Release 各 423 项输入与产物。 |
| A 首轮整改交接版本 | 同一基准，暂存区为空。见[新交接清单](../../../../build/artifacts/d17-t04/a1-handoff.json)和[整改记录](tasks.md#a1-correction)。保留 B 注释，按修正更新说明。本轮复核 StaticGpu.cpp、StaticGpu.hpp、Forward.hpp 及新增涉及的 [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp)。Release 渲染库 `f27035011f1d`，正式 exe `0c0448bc6fde`。 |
| A 建议的审查档位 | X（GPT-6.2 Astra，xhigh）。需结合跨文档对象行与覆盖的命中资格、旧槽真实退休、两路历史提交、失败前缀及原生退出顺序核对多组回执。 [审查分级](../../../../Docs/Developments/AgentModels.md#review-tier) |
| B 实际审查配置 | 维护者确认 X 档，GPT-6.3 Astra，`xhigh`。按本轮指示更新[当前模型映射](../../../../Docs/Developments/AgentModels.md#model-mapping)，保留 A 交接时的原建议。 |
| 首审覆盖 / 排除项 | 通读 StaticGpu.cpp、StaticGpu.hpp、Forward.hpp。沿 Scene 提取、Draw 键、图上传、帧槽、View 发布、原生完成与退出核对[四项需求](specs/project-baseline/spec.md)。临时回放只用于取证。未改产品行为或构建入口。 |
| 首审检查入口、结果与限制 | [A 实施记录](tasks.md#a-intake) · [B 核验记录](#b-evidence) · [B 回放输入摘要](../../../../build/artifacts/d17-t04/b-first-checks.json)。B 复算 A 的长测并独立运行两组定向回放。原脚本检查点稳定，另两种正常编辑操作仍积累旧代。 |
| A 复测入口及边界 | [六组定向检查与正式程序](tasks.md#a1-replay) · [新候选连续运行](tasks.md#a1-soak)。Intel GL 4.6，2 轮热身后 19 轮共 1,255.64 秒。目录复用与旧代退休均按实际持有核对。建议维持 X 档，重点复核实体与图像的独立归属、候选撤回及帧槽保活。 |
| B 首次复核 | 沿用 X 档、GPT-6.3 Astra、`xhigh`。B 编辑前已匹配 13 个工作区文件、182 项交接件、两配置各 426 项候选输入和 729 项长测输入。用新 Release 库重新编译并运行首审反例，追加兼容换版对照。[复核记录](#b1-evidence) · [输入及产物摘要](../../../../build/artifacts/d17-t04/b1-recheck.json) |
| A 第二轮整改交接版本 | 同一基准、暂存区为空。[第二轮清单](../../../../build/artifacts/d17-t04/a2-handoff.json)含首审与首次复核留下的修改。相对 B 注释稿，产品只改 StaticGpu.hpp、StaticGpu.cpp 和 StaticDraw.cpp，依次为 `787e7062a616`、`a6707861df74`、`7beefab30f0e`。Release 渲染库 `85166e15d5bf`，正式程序 `ba8f1e519340`。 |
| A 第二轮复测 | [八组定向回放](tasks.md#a2-correction) · [连续运行与复用范围](tasks.md#a2-soak)。建议维持 X 档，重点核对两种精度的中心、同实体多个图元共用行、换版交接及原帧槽的最后使用。 |
| B 第二次复核与签收 | 维持 X 档、GPT-6.3 Astra、`xhigh`。签收 [A 第二轮清单](../../../../build/artifacts/d17-t04/a2-handoff.json)中的四份渲染器源码，清单 SHA-256 前缀 `815e5ee99733`。B 本轮未改源码或构建输入。[复核记录](#b2-evidence) · [签收输入与回放摘要](../../../../build/artifacts/d17-t04/b2-recheck.json) |

## 问题与整改

<a id="cr-001"></a>
### CR-001 [P1] 同一文档删除并撤销实体后，旧对象行与覆盖材质行逐轮累积

- **位置**　[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 的 `ForwardDevice::ObserveGeometry`、`EvictUnused`、`ModelResidencyFloor`，以及 [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的 `ObjectIdentity`、`PrepareDraw`。以下按 A 交接稿行号定位。
- **依据**　[资源检查点](design.md#resource-checkpoints)要求等工作集无持续累积的旧代。[实体合同](../../../../Engine/Scene/Scene.hpp)规定删除后原代永久失效。[驻留合同](../../../specs/static-gpu-residency/spec.md#requirement-bound-residency-and-retire-generations-after-real-completion)要求旧存储按真实完成回收。
- **问题**　结构代变化会越过 1804–1808 的快速返回，但 1819 只在 Scene 身份改变时撤销行。其他实例仍用同一模型时，1841 的版本表也不变。[撤销会给重建实体分配新代](../../../../Engine/Scene/SceneTransactions.cpp)，旧键再也无法命中。直到换场景或容量驱逐前，它们仍占据页区间和条目。准备模型候选时，旧覆盖还可能因其模型活跃而被算入不可驱逐的下限。
- **B 实测**　在 A 的 [Override 场景](../../../../build/d17-t04/bin/Row/Assets/Scenes/Override.scene.json)内清除并撤销一次覆盖作为对照，再对 `receiver` 执行四轮删除和撤销，每步等待 7 次匹配呈现。Scene 代始终为 2。票据 223、237、251、265、279 的实体代为 5、19、20、21、22，12 项绘制、103,292 字节几何及颜色摘要均相同，设备条目却为 **53、55、57、59、61**，材质目录为 **9、10、11、12、13**。末次已完成至 278，待退仍为零。换空场景后降至 16 项。[输入](../../../../build/d17-t04/BRows.py) · [操作](../../../../build/d17-t04/BRows.hpp) · [日志](../../../../build/artifacts/d17-t04/b-same-scene-2.log) · [退出](../../../../build/artifacts/d17-t04/b-same-scene-2.exit.json)
- **整改与验证要求**　按成功提取的完整身份识别已消失的实体代，撤销对应对象行及各用途的覆盖行，避免与模型退出重复登记。保留仍有效的隐藏、被剔除及共享记录。用上述序列复验，在旧槽未完成时确认原区间仍受保护，轮转后同工作集条目应回稳，颜色与共享材质复用不变。核对同文档重新实例化及原[跨文档对照](../../../../build/artifacts/d17-t04/row-owner.log)。
- [x] A 已整改并自检
- **A 修正与证据**　[取键](../../../../Engine/Renderer/Materials/StaticGpu.hpp)统一读取 EntityHandle 中的 Scene 和实体槽、分配代。结构变化时，[设备目录](../../../../Engine/Renderer/Materials/StaticGpu.cpp)按完整对象表先撤下消失的对象及各用途覆盖行，再处理模型退出。共享行、隐藏和被剔除的对象仍可命中。四轮[删除和撤销](../../../../build/artifacts/d17-t04/a1-rows.log)恢复至 53 项、9 行，颜色与 B 的原始对照相同。[延迟完成观察](../../../../build/artifacts/d17-t04/a1-shared.log)中删除前票据 231，232 时完成至 230，2 项共 1,008 页内字节仍在待退，234 时归零。隐藏同伴恢复时对象和材质都未重新编码。[重新实例化](../../../../build/artifacts/d17-t04/a1-replace.log)和[跨文档切换](../../../../build/artifacts/d17-t04/a1-cross.log)的待退区间均在第三个接受帧归零。 [逐项核对](tasks.md#a1-rows)
- [x] B 已复核通过
- **B 复核与证据**　已核对 `ObjectIdentity`、完整对象表和实体删除时的单次待退。B [独立复跑](../../../../build/artifacts/d17-t04/b1-rows.log)的 4 次删除各有 2 项、1,008 字节待退，稳定后为 51 项、8 行。撤销后的票据 237、251、265、279 均回到 53 项、9 行，与 223 同色。核过 A 的隐藏实例、跨文档、重新实例化回执及取键注释。实体代退出问题关闭，实体仍在而基点改变另见 CR-003。

<a id="cr-002"></a>
### CR-002 [P1] 外置覆盖图像卸载并重新登记后，旧纹理仍占设备预算

- **位置**　[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 的 `EraseModelStorage` 1791–1799、`ObserveGeometry` 1835–1849 与 `EvictUnused` 1941。[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 的 `PrepareSlot` 271–282 和 [StaticTextures.cpp](../../../../Engine/Renderer/Materials/StaticTextures.cpp) 的 `PrepareTexture` 146–172 决定查找键及替换范围。
- **依据**　[资源压力与真实退休](specs/project-baseline/spec.md#requirement-qualify-bounded-resource-pressure-and-real-retirement)要求旧代的实际持有可解释、释放条件满足后能退休。[驻留预算](../../../specs/static-gpu-residency/spec.md#requirement-bound-residency-and-retire-generations-after-real-completion)包含纹理的实际分配存储。
- **问题**　新逻辑撤销了跨文档的覆盖材质，但外置图像以自己的资产槽、分配代和内容版本取键。模型清理正确地跳过此类键，纹理目录却没有随图像持有结束而撤销旧键。[Unload](../../../../Engine/Asset/AssetManager.cpp) 后再打开同一文件会获得新代，无法命中旧值。目录强引用仍保有旧纹理，直到压力淘汰或设备退出。
- **B 实测**　在参考场景 A 和仅为 `receiver` 的 0 号槽指定外置基色图的副本间往返三轮。每次返回 A 后在首帧用 Asset Browser 卸载，第 9 个正常帧核对登记失效、原 CPU 弱引用到期和完成号。相同的 128×128 RGBA8 单层图依次取得代 3、4、5。A 的票据 208、231、254、277 所见材质目录恒为 8，颜色摘要相同，纹理数却为 **1、2、3、4**，`textureBytes` 从共享白图的 **4** 增至 **65,540、131,076、196,612**。末次已完成至 276。每轮多保留一张不可能再命中的 65,536 字节图像。[输入](../../../../build/d17-t04/BImage.py) · [操作](../../../../build/d17-t04/BImage.hpp) · [日志](../../../../build/artifacts/d17-t04/b-external.log) · [退出](../../../../build/artifacts/d17-t04/b-external.exit.json)
- **整改与验证要求**　按外置图像自身的版本和实际持有者回收失效目录项。保留活动覆盖、模型候选和在途工作所需的资源，不能仅凭登记卸载就释放仍被固定的版本。用上述序列核对旧代退出后纹理数与字节回到基线，再加载画面正确。保留仍有实例共享同一图像时的命中，并核对在途旧代只退休一次。
- [x] A 已整改并自检
- **A 修正与证据**　[外置图像回收](../../../../Engine/Renderer/Materials/StaticGpu.cpp)按覆盖固定的图像槽、分配代和内容版本，以及模型候选实际保有的存储判断。失效目录和关联的旧覆盖绑定一并撤下，帧槽保留在途资源。[复跑 B 的三轮操作](../../../../build/artifacts/d17-t04/a1-image.log)，每轮回到 A 后均为白图 1 张、4 字节，再加载均恢复相同颜色。[共享对照](../../../../build/artifacts/d17-t04/a1-shared.log)中卸载登记不影响现有实例。最后一个覆盖清除时，票据 245 尚未观察完成，只有一张 65,536 字节纹理与一行 752 字节材质待退，248 时归零。撤销能从历史保留的 CPU 图像重建原色。[兼容模型换版](../../../../build/artifacts/d17-t04/a1-candidate.log)中取消和采用均保留原图，绑定代不变。 [逐项核对](tasks.md#a1-images)
- [x] B 已复核通过
- **B 复核与证据**　已核对外置版本表、候选持有、撤回后重查、旧材质绑定及槽引用。B [独立复跑](../../../../build/artifacts/d17-t04/b1-image.log)中图像代 3、4、5 各自恢复原外置颜色，票据 239、262、285 均回到 1 张白图、4 字节，旧 CPU 弱引用到期。A 的共享回放中 246 仍保护 245 的行与图，248 归零。兼容候选取消和采用时绑定代保持 2，解释与注释一致。

<a id="cr-003"></a>
### CR-003 [P1] 兼容换版改变图元局部中心后，存活实体的旧对象行持续累积

- **位置**　按 A 首轮整改稿定位。[StaticGpu.hpp](../../../../Engine/Renderer/Materials/StaticGpu.hpp) 65–72 的 `ObjectKey` 和 `ObjectRowKey`，[StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) 1867–1892 的 `ObserveGeometry`，[StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) 141–150、1022–1032、1119–1124 的查找与替换。
- **依据**　[资源压力与真实退休](specs/project-baseline/spec.md#requirement-qualify-bounded-resource-pressure-and-real-retirement)和[资源检查点](design.md#resource-checkpoints)要求稳定轮次无持续累积的旧代，保留的缓存增长须能归因于可再次命中的存储。
- **问题**　兼容换绑保留实体代。[导入器](../../../../Engine/Asset/GltfGeometry.cpp)按实际三角形计算局部范围。对象行按实体和窄化后的局部中心取键，命中还须匹配变换代。观察时仅检查 `entry.first.first`，同一实体下已经没有图元使用的旧中心仍留在目录。写新行也只替换完全同键的旧值。恢复原模型再移动和撤销会[推进变换代](../../../../Engine/Scene/SceneTransactions.cpp)，即使再次出现旧中心，旧行也无法复用。每个新中心都会留下额外条目和页区间，直至压力驱逐或实体退出。
- **B 实测**　用首审 Ext 场景，保持 glTF 描述不变，三轮分别把 Geometry.bin 首顶点 X 改为 −0.25、0、0.25。变体将第二个三角形改为与第一个相同的索引 `0,1,2`，局部中心 X 依次为 0.125、0.25、0.375。每次用浏览器刷新并确认，随后恢复原文件再刷新确认。将 `receiver` 和 `receiver-copy` 各沿 X 移动 0.02 米并撤销两次，等 7 个匹配呈现帧。对照组只保留原第二组三角形索引 `0,2,3`，中心始终为 0。
- **结果**　[变中心组](../../../../build/artifacts/d17-t04/b1-anchor2.log)票据 240、271、302 的驻留条目为 **60、62、64**，[固定中心组](../../../../build/artifacts/d17-t04/b1-control.log)票据 237、268、299 恒为 **58**。对应检查点均为 12 项绘制、12 行材质、103,508 字节几何、65,540 字节纹理，显示摘要均为 `16052965549491197106`，待退均为 0。两组变换代依次同为 7/6、13/12、19/18。每个新中心首次绘制恰好编码两个对象，末次已完成至 301。未观察到超硬限或错误画面。
- **整改与验证要求**　以成功提取的完整场景判断哪些实体与基点组合仍能复用，和绘制端采用一致的基点计算。保留隐藏、被剔除及同实体其他图元仍使用的行，同一行只登记一次待退，在途引用继续受槽保护。复跑两组并对照各次 `SAME`，变中心组恢复后应与对照组一样稳定。保持原兼容换版的有效行复用，并复查 CR-001 的删除撤销。
- [x] A 已整改并自检
- **A 修正与证据**　[PrimitiveCenter](../../../../Engine/Renderer/Materials/StaticGpu.hpp)统一计算双精度排序中心与 FP32 光照基点。同文档结构变化时，[ReferencedObjectRows](../../../../Engine/Renderer/Materials/StaticGpu.cpp)按完整图元表保留仍命中的实体和基点组合，实例材质仍按实体代判断。三轮 [变中心组](../../../../build/artifacts/d17-t04/a2-anchor.log)和[固定中心组](../../../../build/artifacts/d17-t04/a2-control.log)在各自的票据 243、274、305 均回到 **58、58、58** 项，颜色与 B 的原始回放逐项相符。[双图元对照](../../../../build/artifacts/d17-t04/a2-multi.log)保留同实体仍使用的基点。两个实例恢复原中心时均无新对象编码。[在途对照](../../../../build/artifacts/d17-t04/a2-edge.log)的 216 仍使用原中心，217 时仅观察完成至 215，两条旧行共 512 字节仍在待退，219 时归零。另已复测删除撤销、兼容换绑、隐藏实例及跨文档复用。 [整改及复测](tasks.md#a2-correction)
- [x] B 已复核通过
- **B 复核与证据**　`PrimitiveCenter` 保留双精度局部中心供排序，绘制与目录查询取同一 FP32 基点。同文档结构变化按完整图元表检查实体与基点组合，独立于可见性。保留集合只包含旧目录中已有的键，大小相等时即可停止。B [变中心组](../../../../build/artifacts/d17-t04/b2-anchor.log)在票据 237、268、299 与[固定中心组](../../../../build/artifacts/d17-t04/b2-control.log)在票据 236、267、298 的三次恢复均为 **58 项、待退 0**。每次换入及恢复时变中心组各编码 2 个对象，固定组均为 0。两组各阶段画面摘要与首次复核的对应输入一致。已核对同实体多图元、在途保护和两项原回归，详见[本次记录](#b2-evidence)。

<a id="b2-evidence"></a>
### B 第二次复核记录

- **候选核对**　基准仍为 `v2.0@696d7da7a5a086dee93db8a73b3d2d5cf5f97247`，暂存区为空。B 落笔前核对 13 项工作区输入、214 项登记材料、Debug / Release 各 426 项构建清单、729 项长测输入及前两轮 B 的 26、78 项记录，全部匹配。正式 A、B 场景各取得 4 次 GPU ready，场景、设备及已用 Shader 摘要与首轮整改一致。Debug 启用分项计时，12 轮正常退出。
- **B 独立实跑**　[重新编译](../../../../build/d17-t04/B2Build.py)原探针并链接本次 Release 库及 Runtime 对象。隔离资源目录，隐藏窗口 880×600，Intel GL 4.6，驱动 32.0.101.6129。[变中心](../../../../build/artifacts/d17-t04/b2-anchor.exit.json)、[固定中心](../../../../build/artifacts/d17-t04/b2-control.exit.json)、[删除撤销](../../../../build/artifacts/d17-t04/b2-rows.exit.json)、[图像卸载](../../../../build/artifacts/d17-t04/b2-image.exit.json)均退出 0，stderr 为空。四组按匹配的接受帧核对计数与画面。变中心组原有 60、62、64 项增长消失，恢复时均为 12 项绘制、12 行材质、103,508 字节几何、65,540 字节纹理，颜色摘要 `16052965549491197106`。
- **原问题回归**　[CR-001](../../../../build/artifacts/d17-t04/b2-rows.log) 四次删除均从 2 项、1,008 页内字节待退回落至 51 项。撤销后 234、248、262、276 均为 53 项、9 行材质。[CR-002](../../../../build/artifacts/d17-t04/b2-image.log) 三次卸载后 232、255、278 均回到白图 1 张、4 字节，旧 CPU 引用到期。两个序列的输出摘要逐项匹配上轮。
- **多图元与最后使用**　核对 A 的[双图元对照](../../../../build/artifacts/d17-t04/a2-multi.log)。同一实体仍有图元使用旧中心时，三次恢复均无对象重编码，14 项绘制、59 项驻留。[在途对照](../../../../build/artifacts/d17-t04/a2-edge.log)中票据 216 仍用旧行，217 只完成至 215，较固定中心多保留 2 行共 512 字节，219 时待退归零。反向切换时 226 的使用也受保护，229 时归零。核过 A 的隐藏共享、兼容候选和跨文档回执。
- **复算与限制**　独立复算[第二轮长测](../../../../build/artifacts/d17-t04/a2-soak.log)的 420 个观察点。两轮热身后 18 轮共 1,214.384 秒，测量锚点均为 23,722,412 字节、55 项、待退 0，20 次暂停均有完成进展且无新提交。B 未重新执行长测或完整矩阵。按[交接边界](tasks.md#a2-soak)复用先前双路历史、图失败、模型与 Shader 恢复、独立容量和生命周期回执，已核对原程序和日志身份。未覆盖自然设备重置、其他设备完整矩阵、部署包或性能收益。

<a id="b1-evidence"></a>
### B 第一次复核记录

- **实际运行**　新交接清单 SHA-256 前缀为 `22fe475919f1`，Release 渲染库为 `f27035011f1d`。Intel GL 4.6，驱动 32.0.101.6129。原探针使用首审的 26 项匹配输入，编译输出、资源副本及运行名各自隔离。[实体](../../../../build/artifacts/d17-t04/b1-rows.exit.json)、[外置图像](../../../../build/artifacts/d17-t04/b1-image.exit.json)、[变中心](../../../../build/artifacts/d17-t04/b1-anchor2.exit.json)、[固定中心](../../../../build/artifacts/d17-t04/b1-control.exit.json)四次均退出 0，stderr 为空。前两组所有画面摘要逐项匹配首审。另一次[试跑](../../../../build/artifacts/d17-t04/b1-anchor.err)修改了初始 glTF 描述，在打开阶段停止，未计入结果。
- **CR-003 复测**　从仓库根用 `python -B` 分别执行[变中心构建](../../../../build/d17-t04/B1Anchor.py)与[固定中心构建](../../../../build/d17-t04/B1Control.py)，两份[操作](../../../../build/d17-t04/B1Anchor.hpp)仅[目录名](../../../../build/d17-t04/B1Control.hpp)不同。按下文复测入口复制相应 exe，用新运行名和各退出记录的参数执行。每轮两个组的变体文件仅第二组三角形索引有差异，末态模型均已和原输入逐字节比对。复测前保留已登记的输入和产物。
- **独立复算与复用**　[新长测](../../../../build/artifacts/d17-t04/a1-soak.log)共 441 个观察点，2 轮热身后 19 轮共 1,255.64 秒。测量锚点均为 55 项、23,722,412 字节，21 次暂停均有完成进展且提交号不变。[双路](../../../../build/artifacts/d17-t04/a1-views.log)在 227 只交付安全 UI，229 已发前缀无交换，230 两路均从 228 继续。核对了 A 的六组定向回执与正式程序身份，未重跑可见长测、双路或整套退出矩阵。原 query、上传、图池和退出结果的适用范围沿用 [A 的说明](tasks.md#a1-soak)。

<a id="b-evidence"></a>
### B 首审核验记录

首审两项均复现了**旧代在释放条件满足后仍占用预算**。源码中另有压力淘汰路径，本次回放未逼近设备硬上限，也未观察到在途区间提前复用。只看待退数为零会漏掉一直留在目录中的旧代。

- **独立实跑**　Windows x64，Intel RaptorLake-S Mobile，GL 4.6，32.0.101.6129。用交接 Release 库及 Runtime 对象，在 `EditorSession::Advance` 驱动正常编辑入口。沿用 [RowSubmission](../../../../build/d17-t04/RowSubmission.cpp) 暂缓最新提交的非阻塞完成观察，其余完成由实际 fence 给出。独立目录、隐藏窗口、880×600，读回只作同机判等。两份最终回放均退出 0，stderr 为空。首份同文档探针在编辑后直接请求关窗，未处理文档确认而[超时](../../../../build/artifacts/d17-t04/b-same-scene.err)，改为用匹配文档版本新建空场景后再关闭。
- **复测入口**　从仓库根运行 `python -B build/d17-t04/BRows.py` 或 `python -B build/d17-t04/BImage.py` 重新链接。将各自产物从 `build/d17-t04/bin/Release` 复制到同级对应的 BRows 或 BImage 资源目录，保留旧证据并使用新文件名。通过 [stage.py](../../../../build/d17-t04/stage.py) 传入新运行名、`../目录/程序名` 和各退出记录中的参数。按上文的计数和图像判定，程序退出码仅说明回放结束。
- **连续运行与双路历史**　独立复算 [441 个观察点](../../../../build/artifacts/d17-t04/isolated.log)。两轮热身后 19 轮共 1,261.2492 秒，前后四轮锚点均 23,722,412 字节、55 项，三槽可见。21 次暂停中提交号不变且完成推进。核过三路径、AA、效果启停、Shader 换代及恢复、96/144 DPI 和尺寸变化。[双路](../../../../build/artifacts/d17-t04/fixed-dual.log) 256、259、262 只推进主路，263 离屏调整尺寸后重建历史。
- **容量和失败恢复**　[原生压力](../../../../build/artifacts/d17-t04/uploadRing.log) 计时池第 4 笔跳采、第 5 笔重用首个查询，上传同块读回 53、171，图池区分在途、外部保留和空池超限。双路 264 只呈现安全 UI，266 实发 Draw 后失败且不交换，267 从 265 继续。[版本恢复](../../../../build/artifacts/d17-t04/replacement.log) 中坏模型、坏 Shader 保留旧画面，876、919、953 分别显示新模型、变色及还原结果。
- **关闭与回滚**　沿 [Runtime](../../../../Runtime/Main.cpp)、[宿主](../../../../Platform/GlfwWindow.cpp) 和 [OpenGL 收拢](../../../../RHI/OpenGL/Submission.cpp) 对照[逐笔日志](../../../../build/artifacts/d17-t04/life2.log)。27 组均有同进程合法对照。正常在途关闭中写入完成、文档作业合流、UI 回调恢复、fence 就绪及跟踪对象删除先于窗口销毁。轮询和等待故障各收拢一次，完成号保持 0，失去 context 时未对跟踪对象执行原生删除。
- **限制**　以上长测、双路、容量、版本恢复及退出采用 A 的登记回执，B 未重跑完整矩阵。未验证自然设备重置、其他设备完整覆盖、部署包或性能收益。整改后重新登记实际输入与产物，注明可匹配复用的证据和受影响项。

## B 的注释覆盖

| 文件或模块 | 文件/类型职责 | 接口合同与失败状态 | 实现阶段与关键原因 | 剩余缺口 |
|---|---|---|---|---|
| [StaticGpu.cpp](../../../../Engine/Renderer/Materials/StaticGpu.cpp) | 设备驻留、共享上传、程序和 Pipeline 表 | 核对容量拒绝、页占用与最后一次释放、图确认和程序准备失败 | 补充冷页预留、模型表建成后再撤销、场景与模型依次清理、候选保护及压力判断 | 已核对旧行键集合、外置图像及在途保活，无遗留 |
| [StaticGpu.hpp](../../../../Engine/Renderer/Materials/StaticGpu.hpp) | 目录、存储代和帧槽的责任边界 | 补充 PageSlice 登记一次、候选借用、空模型表与观察失败 | 说明准备代和完成号的区别、表面绑定及顶点流 | 已核对双精度中心、FP32 基点及候选持有，无遗留 |
| [Forward.hpp](../../../../Engine/Renderer/Paths/Forward.hpp) | 设备侧观察入口和统计快照 | 核对提取前提、失败保留和 Draw 保活 | 补充跨场景复用及目录行数、页容量、纹理字节的区别 | 已核对，当前说明与统计口径一致 |
| [StaticDraw.cpp](../../../../Engine/Renderer/Draw/StaticDraw.cpp) | 通读全文件，核对候选、普通及阴影 Draw、批次与程序选择 | 补充完整对象键、变换代、覆盖行、上传失败和帧槽持有 | 说明局部中心参与寻址及同键替换范围，完善辅助函数用途 | 已核对绘制与回收取键一致，排序保留双精度，无遗留 |

## 本轮验收与留存

- **B 验收版本与结论**　2026-12-12 第二次复核通过，3 项 P1 全部关闭。签收第二轮交接的 StaticDraw.cpp `7beefab30f0e`、StaticGpu.cpp `a6707861df74`、StaticGpu.hpp `787e7062a616`、Forward.hpp `3d0f7f07538f`（SHA-256 前缀）。Release 渲染库 `85166e15d5bf`，正式程序 `ba8f1e519340`，完整身份见[签收输入](../../../../build/artifacts/d17-t04/b2-recheck.json)。
- **B 第二次复核注释**　可读性通过。已核对四份完整文件及本轮差异。新说明准确区分局部中心、对象行基点与实例材质身份，保留完整图元查找、建表失败和帧槽寿命说明。沿用交接原文，签收源码与实际回放输入一致。
- **B 首审注释**　首审三份 C++ 文件去除独立注释行后与首审输入逐行相同，预处理指令与续行未变。B 注释稿的 SHA-256 前缀依上表顺序为 `c62ecdf0e980`、`178b57a2b522`、`aa9bc75fac8e`。
- **B 首次复核注释**　四份文件的当前注释可读性通过。补充 StaticDraw.cpp 和 StaticGpu.cpp，SHA-256 前缀分别为 `44ce4f286ee5` 和 `6d7dfd54859b`，两份头文件保持 A 首轮整改稿。与本次交接稿逐行比对，独立注释以外的文本、预处理指令和续行未变。
- **A 最终验证**　待 A 独立执行 7.1，确认签收输入及最终证据。
- A 在对应 change 的 tasks 留存档位建议、实际审查配置、验收结论和证据。开发计划在相关阶段或工作包记录完成状态并引用该 change。
- 仅在验收、最终验证、证据留存和归档成功后按[空模板](../../../../Docs/CodeReview.md.tpl)重置本单。
