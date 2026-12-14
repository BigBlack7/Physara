# Tasks

## 1. A 冻结输入并定位原偏差

- [x] 1.1 从 D17-T03 登记的原始场景、正式候选、Shader 和原生回执还原 83 灯对照。以原五个像素复现超差、Forward/Forward+ 配对一致以及 D32、覆盖、栅格和实际工作量匹配为验收。已匹配的原捕获按身份复用。 [原始差值](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#deferred-gate) · [证据索引](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)
- [x] 1.2 在开发捕获中对照选格/灯行、相机相对重建、G0/G1 存取与共享受光求值，选原失败像素及一处邻近通过样点。用独立参考或单字段替换证明偏差来自哪一阶段，留存对照与影响范围。若当前架构合同不足以满足门槛，提交可复现反例与方案边界供维护者决定。 [误差定位](design.md#precision-isolation)

## 2. A 修正精度责任点

- [x] 2.1 在已定位的生产阶段按当前附件与实际资源布局实现最小修正。用原失败像素对照检查该阶段改变能消除归因到的误差，核对相同灯表、预曝光、材质响应、深度及覆盖。 [核心精度规格](specs/core-gbuffer/spec.md) · [基础附件合同](../../../../Docs/Architecture/Shading.md#geometry)
- [x] 2.2 重建正式受影响的 Shader 包，核对实际程序、反射接口、附件字节和图读取角色。沿相同 ABI 的既有消费者复验由本轮变更触发的生产与读取，编译与既有消费合同对账通过后结束。 [Shader 准入](../../../specs/shader-build/spec.md) · [验证范围](../../../../.agents/skills/physara-verification/SKILL.md)

## 3. A 原生验收与成本观察

- [x] 3.1 用同一修复后 Release 在目标 OpenGL 设备获得 83 灯三条路径的正常接受输出。保留全表退路见证与配对 HDR/D32、覆盖和显示。原五点及原连续区完整通过登记判据后才勾选。 [原生验收](design.md#native-gates)
- [x] 3.2 用 32 灯有限列表负载验证正常候选与图像。针对实际修改过的共享面数据或求值路径，复验对应的核心表面、扩展/透明、表面诊断或屏幕消费者。匹配的既有证据可复用，未覆盖风险加最小用例。 [消费者边界](design.md#native-gates) · [共享路径合同](../../../../Docs/Architecture/Frame.md#paths)
- [x] 3.3 以正式 Runtime 收集修复后的成本分布、实际工作和资源口径。原 83 灯 Deferred 的读数保留原比较资格，选择两边画质均通过的控制回答成本问题。记录取样及确认的局限，避免扩大硬件结论。 [测量合同](../../../../Docs/Architecture/Lifetime.md#benchmark)

## 4. A 本地交审

- [x] 4.1 与基准 Change 在当前问题单登记同一待审候选、修改范围、独立原生重放、误差与成本证据。按两个 Change 中最难复核的合同给出 B 档位建议。A 核对本地任务、证据与规格后由维护者统一提交。 [当前问题单](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md) · [档位规则](../../../../Docs/Iteration/AgentModels.md#review-tier)

## 5. B 独立审查、A 整改、B 复核

- [x] 5.1 B 独立核对误差归因与原生修复前后证据，检查受影响的实际消费者和 Shader 角色，补齐本轮涉及的第一方文件注释。记录缺陷的稳定 CR、审查范围与实际档位。 [审查合同](../../../../AGENTS.md#review-loop) [B 首审记录](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md#initial-review)
- [x] 5.2 A 按稳定 CR 修正并自检，核对实际修改与受影响负载的回放，登记对应手段和结果。 [整改记录](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md#a-correction-1)
- [x] 5.3 B 独立复验修正与相邻影响，核对注释、实际产物和最终版本，登记签收或待修边界。 [审查合同](../../../../AGENTS.md#review-loop) [B 第 1 轮复核签收](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md#b-recheck-1)

## 6. A 最终验收与基准交接

- [x] 6.1 B 签收后用匹配候选完成最终原生 verify，核对原生画质门槛和直接图消费者。对改变的输入和缺证部分补采，保留签收版本、原始问题单、复核配置及证据。 [最终验证](#a-final-verify)
- [x] 6.2 同步现行 `core-gbuffer` 与 `deferred-opaque-rendering` 规格，保留原需求及场景内容，执行严格校验并归档子 Change。登记共同候选、受影响的组和复采入口，更新基准 Change 的归档引用。基准 Change 完成归档后统一重置问题单。 [归档收尾](#archive-closeout)

<a id="a-precision-evidence"></a>
## A 原生精度定位

首轮私有重建的原始核心 GBuffer 包与冻结 Release 逐字节一致，原生捕获重现同 5 个 HDR 超差点。定向读回的五点和通过近邻 `(855,229)` 均命中溢出格 4178，每次查询消费 82 条局部灯完整表。用相同像素中心和 D32 反投影，与原栅格受光位置的抽样差逐轴在约 14 µm 内。开发回放单独还原后，五点 HDR 仍超差。单独还原原材质基色也保留 5 个超差点。 [原始重放](../../../../build/artifacts/d17-t03/precision-probe/default.json) · [实际灯格](../../../../build/artifacts/d17-t03/precision-probe/sample-cell.json) · [位置替换](../../../../build/artifacts/d17-t03/precision-probe/restore-position.json) · [基色替换](../../../../build/artifacts/d17-t03/precision-probe/hi-base.json)

在 `(854,229)`，核心生产者的八面体 X 为 `-0.3476164937019348`，Forward 对照为 `-0.3476164638996124`。原生 G1 取得向零舍入的 `-0.347412109375`，最近的 binary16 值为 `-0.34765625`。单独调整 XY 时完整连续区 537,933 个像素通过原判据，单独调整粗糙度时仍为 5 点超差。Shader 的 half 打包往返对照与原 HDR 逐字节一致。生产修正只对核心 G1 的 XY 执行显式舍入。 [FP32 中间值](../../../../build/artifacts/d17-t03/precision-probe/capture/raw-oct-x/witness.json) · [原 G1](../../../../build/artifacts/d17-t03/precision-probe/sample-g1.json) · [XY 对照](../../../../build/artifacts/d17-t03/precision-probe/round-xy.json) · [粗糙度对照](../../../../build/artifacts/d17-t03/precision-probe/round-z.json) · [half 打包对照](../../../../build/artifacts/d17-t03/precision-probe/nearest-xy.json)

<a id="a-release-replay"></a>
## A 正式候选与复验

正式 CMake Release 目标重建 `StaticCoreGBuffer`。用独立输出路径重建得到相同包字节，旧、新包的 2 个阶段均通过相同 StaticForward ABI 校验，顶点代码身份一致。正式 exe、夹具和其它 380 个 Shader 包按原清单校验后复用。 [独立构建回执](../../../../build/artifacts/d17-t03/precision-final/fresh-package/build.log) · [ABI 校验](../../../../build/artifacts/d17-t03/precision-final/package-check.log) · [候选及输入清单](../../../../build/artifacts/d17-t03/precision-final/candidate.json)

正式 83 灯三路径及 32 灯有限列表、扩展、透明配对通过整个登记区域及原样点。83 灯 Deferred 的配对深度逐字节相同，覆盖变化为 0，稳定区最大显示差为 1 色码。修后 83 灯 Deferred 的 240 个正式 GPU 样本中位数/p95 为 `35.876 / 38.177` ms。32 灯同画质交错对照的 GPU 中位数配对差方向不一致，Draw、绑定、上传、18 B/像素 GBuffer 和 4 B/像素 D32 一致。采样结果限定于当前 Intel OpenGL 4.6 设备。 [画质复算](../../../../build/artifacts/d17-t03/precision-final/quality-audit.json) · [成本与工作量](../../../../build/artifacts/d17-t03/precision-final/cost-audit.json) · [基准合并记录](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)

独立原生读回校验旧、新 G0、G1.zw、G2、G3、D32 逐字节相同。六个实际样点的 G1.xy 与独立 binary16 参考一致，另有六个开发样点覆盖正负舍入中点、次正规数、零和单位端点。正常透视输出的 SAO、SSR 使用同一最终核心表面。修后接受票据 275 读取前驱 274，生成 7 层反射并交付组合光照，配对 D32 和覆盖一致，1,376 个覆盖像素与关停对照存在可分辨的 HDR 差异。初次增加屏幕中间纹理出口的开发观测在旧候选进程退出，保留该回执。完成的屏幕验证使用正常颜色出口、实际程序与前驱票据。 [附件和屏幕消费者复算](../../../../build/artifacts/d17-t03/precision-final/surface-witness/audit.json) · [修后接受票据](../../../../build/artifacts/d17-t03/precision-final/surface-witness/screen-color/capture/screen-new/witness.json) · [初次开发观测回执](../../../../build/artifacts/d17-t03/precision-final/surface-witness/verified/capture/screen-old/run.json)

两个 Change 共用 A 候选、证据及审查范围。建议 B 档位 Y，GPT-6.2 Astra `high`，实际配置由维护者调度。 [共同问题单](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md) · [候选交接清单](../../../../build/artifacts/d17-t03/precision-final/handoff.json)

<a id="a-correction-1"></a>
## A 第 1 轮整改

保留 B 补齐的 `Core.frag` 注释，正式 CMake Release 重建的包与 B 复编字节一致。与首轮修后计时包对账后，顶点、片元阶段摘要和 ABI 均一致。修订候选对 32、83 灯 Deferred 各取得 12 个正常接受样本，原 HDR、D32、视口逐字节重现，83 灯的 537,933 个连续区像素零超差。实际退路和其余 CR-001 至 CR-005 结果由基准 Change 汇总，待 B 复核。 [包与源码身份](../../../../build/artifacts/d17-t03/a-correction-1/candidate.json) · [基准整改](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-correction-1)

<a id="a-final-verify"></a>
## A 最终验证

2026-12-12，核对 B 共同签收及 CR-001 至 CR-005 的结论，保留 SHA-256 为 `71d4efab73ba105480fa3ac7b094f097c004bbed979fde752dbe43aa182ce247` 的问题单原件。17 份工作区文件和 318 项已登记证据逐项核对。推荐档位为 Y，B 实际调度配置待维护者确认。正式 Release exe 复用先前签收构建，另在独立目录重编 `StaticCoreGBuffer.pshader`，包字节及两个阶段代码摘要、ABI 均匹配。 [共同签收](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md#b-recheck-1) · [签收输入](../../../../build/artifacts/d17-t03/final-verify/signed-intake.json) · [包 ABI](../../../../build/artifacts/d17-t03/final-verify/shader-check.log)

| 规格 | 实现与验收 |
|---|---|
| 核心 GBuffer 的格式精度 | 通过覆盖的核心片元调用 `EncodeG1Normal`，在 G1.xy 写入前量化到最近的 binary16 值，中点取偶。G0、G1.zw、G2、G3、D32 的输入和读出对应原合同，复用两阶段代码一致的原生受控读回、六个实际样点和六个边界输入。 [核心片元](../../../../Shaders/Passes/GBuffer/Core.frag) · [原生附件与舍入样点](../../../../build/artifacts/d17-t03/precision-final/surface-witness/audit.json) |
| 冻结 View 的 Deferred 共享受光 | 以签收包重放 83 灯三路。三份捕获的接受票据分别为 20、16、18。连续区 537,933 像素及原 5 点全部通过原 HDR 门槛，D32 逐字节一致，覆盖一致，最大显示差 1 色码。正常 32、83 灯 Deferred 短跑各取 12 个有效 GPU 样本，与独立图像对账。首次采样登记的有限列表、无有效格退路、曝光和材质 AO 证据按未变的受光阶段复用。实际有限、溢出分支及 82 个局部灯完整行数可查。 [当前受光入口](../../../../Shaders/Passes/Deferred/Lighting.glsl) · [原生回放与退路](../../../../build/artifacts/d17-t03/final-verify/native.json) · [既有 Deferred 验收](../2026-11-27-add-deferred-lighting-subgraph/tasks.md) |
| 直接表面消费者 | 相同透视场景的正常 Deferred 接受票据 355 交付匹配核心表面，SAO 和 SSR 生效。SSR 使用反射前驱 354，生成 7 层，D32 与原受控回放逐字节一致，连续区通过约定色深判据。 [屏幕消费回执](../../../../build/artifacts/d17-t03/final-verify/screen.json) |

最终原生验证覆盖验收记录中的 Windows x64 与 Intel OpenGL 4.6 设备。两份增量涉及 2 项需求和 7 个场景，关联到实际生产者、现有受光消费者及匹配回放。核心修正符合附件布局、代码责任和局部舍入方案。 [最终验证清单](../../../../build/artifacts/d17-t03/final-verify/final-verification.json) · [实际执行入口](../../../../build/d17-t03/final-verify/VerifySigned.py)

<a id="spec-sync"></a>
## 主规格同步

`core-gbuffer` 与 `deferred-opaque-rendering` 各更新一项需求，合计新增 3 个场景。保留两份主规格的 Purpose、既有场景及无关需求。归档前 52 份主规格和含两个活动 Change 的 54 项严格校验全部通过。 [核心附件主规格](../../../specs/core-gbuffer/spec.md) · [Deferred 主规格](../../../specs/deferred-opaque-rendering/spec.md) · [同步核对](../../../../build/artifacts/d17-t03/final-verify/spec-sync-precision.json) · [归档前校验](../../../../build/artifacts/d17-t03/final-verify/precision-pre-archive-validate.log)

<a id="archive-closeout"></a>
## 归档收尾

2026-12-12，OpenSpec 正式移动子 Change，移动前后六份工件逐字节匹配。随后归档基准，更新双方链接并保留共同签收记录。 [子 Change 归档回执](../../../../build/artifacts/d17-t03/final-verify/openspec-archive-precision.json) · [移动对账](../../../../build/artifacts/d17-t03/final-verify/archive-move-precision.json) · [共同签收](../2026-12-12-establish-opengl-quality-cost-baseline/review-signed.md#b-recheck-1) · [基准归档收尾](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#archive-closeout)

两者归档后，活动问题单已按模板逐字节恢复。子 Change 完成 13/13 项。 [模板对账](../../../../build/artifacts/d17-t03/final-verify/ledger-reset.json) · [归档后严格校验](../../../../build/artifacts/d17-t03/final-verify/post-archive-validate.log)
