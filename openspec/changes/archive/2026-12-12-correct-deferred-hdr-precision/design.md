# Design

## Context

复现候选为 `v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe`，Windows x64 / Intel RaptorLake-S Mobile / OpenGL 4.6 Core 驱动 `32.0.101.6129`。原 83 灯场景使用一个方向灯、82 个局部灯、原版参考相机与物理曝光。客户区 `1280×720`、View 画布 `1264×643`、有效矩形 `(203,0,857,643)`，单样本 Physical Lighting、None AA，环境关闭。两次匹配读回已证明差异可以复现。5 个超差点聚集在光滑铜球的窄高光区域，当前证据可确认相同 D32、覆盖与灯表身份。具体误差来源需定向取证。 [提案](proposal.md) · [原始差值及复测配方](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#deferred-gate) · [原生记录](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)

Deferred 的 `Core.frag` 写入 G0 的基色/AO 与 G1 的八面体法线、过滤后粗糙度和金属度。`CoreGBuffer.glsl` 将存储值还原成共享受光参数。`Lighting.glsl` 从原 D32 和实际矩形恢复相机相对位置，再用该位置查询 Froxel 和共享受光。法线解码还用于屏幕 AO、SSR 和表面预览。GBuffer 四附件共 18 B/像素，D32 另计。 [表面生产](../../../../Shaders/Passes/GBuffer/Core.frag) · [编码消费](../../../../Shaders/Material/CoreGBuffer.glsl) · [实际 Deferred 着色](../../../../Shaders/Passes/Deferred/Lighting.glsl) · [架构 8.2](../../../../Docs/Architecture/Shading.md#geometry)

## Goals / Non-Goals

**Goals**　以一个区分精度环节的原生对照定位偏差，修正对应生产者或消费者，令原 83 灯夹具通过已锁定的 HDR 门槛。原生正常格、完整局部灯退路、基础表面附件、共享 BRDF 与曝光合同作为验证边界。 [规格增量](specs/deferred-opaque-rendering/spec.md)

**Non-Goals**　Froxel CPU 优化属于 D17-T03 测量结果指向的另一项工作。依赖基础附件格式或跨层 ABI 新设计的方案须取得单独的架构决定。 [测得的 Froxel 成本](../../../../Docs/Performance/OpenGLQualityCostBaseline.md#froxel-follow-up) · [架构文档归属](../../../../Docs/Architecture/Lifetime.md#project-docs)

## Decisions

<a id="precision-isolation"></a>
### 在准确的生产像素上定位误差

冻结场景、当前程序和真实 View 票据，保留原三个捕获以及后续受控捕获的输入身份。先复算 `(854,228)`、`(854,229)`、`(856,229)`、`(853,230)`、`(854,230)` 五点与一个通过的近邻，另用 32 灯接收面的当前原生见证作为有限列表控制。原样本为显示变换前的预曝光 RGBA16F。所有诊断导出在独立回放，按本次图的接受票据取同一表面版本。 [D17-T03 画质协议](../2026-12-12-establish-opengl-quality-cost-baseline/design.md#quality-gates)

| 判别环节 | 最小对照与可得结论 |
|---|---|
| 受光输入 | 先核对五点的核心路由、同一完整灯表、候选/退路和各贡献。既有接收面上两路观察到相同的溢出格，失败点各自的选格与实际灯遍历仍需单点见证。错行或差一盏灯应能解释不同通道的实际变化。 |
| 几何重建 | 对相同 D32 和实际像素中心，以独立双精度相机相对反投影核对米制位置及点/聚光方向，比较原前向输入。若该差异足以解释误差，沿现有高低位位置与逆投影协议修正使用精度。 |
| 表面存取 | 对同一核心片元捕获编码前的基色、着色法线、过滤后的粗糙度，再取实际 G0/G1 编码及解码值。对可疑字段逐项替换为同一高精度输入，检查残差是否跟随该字段变化。验证 sRGB 与半浮点存取及单位法线重建。钳制、重复过滤或超出当前存储舍入精度的响应均须用证据区分。 |

优先修正可以被单项对照复现的差异。例如，当取证显示半浮点存储舍入引入了主误差时，先比较显式舍入到当前编码格式的可表示值及原生存储结果，核对正常场景的误差和指令成本。位置或灯输入是主误差时，修正其实际 producer/consumer 边界。若确认现有字段语义下的表示精度仍无法达到门槛，记录最小反例、可能的带宽和兼容成本，提交维护者决定进一步的架构范围。原始场景、参考、连续区域和误差界持续用于验收。 [GBuffer 编码合同](../../../specs/core-gbuffer/spec.md) · [当前位置重建](../../../../Shaders/ScreenSpace/Reconstruction.glsl) · [灯列表消费](../../../../Shaders/Lighting/FroxelLighting.glsl)

### 核心 G1 写入前舍入八面体坐标

开发对照将主误差定位到原生 OpenGL 写入 G1 的八面体法线 XY 时的向零舍入。只对该两路施加最近偶数舍入即可消除冻结 83 灯组的全部超差，单独舍入粗糙度时仍有同五点超差。软件先按分量指数求 binary16 的间隔，在写入前选定一个可表示的有符号坐标。该设备上的 `packHalf2x16` 往返对照保留了原值与原超差。 [生产者实现](../../../../Shaders/Passes/GBuffer/Core.frag) · [G1 规格增量](specs/core-gbuffer/spec.md) · [原生误差定位](tasks.md#a-precision-evidence)

固定格式、布局、实际消费者和辅助路由沿用当前合同。法线编解码、深度重建、粗糙度过滤、共享受光与曝光继续使用原实现。额外计算发生于通过覆盖的核心片元，性能和纹理带宽按正式运行的实测数据记录。 [附件合同](../../../../Docs/Architecture/Shading.md#geometry)

<a id="native-gates"></a>
### 保留原结果域和图消费者

在同一修复后正式 Release 上重放 83 灯三路，核对实际请求、正常 UI、着色程序、灯表、退路及主 View 布局。沿用 `2^-12 + 0.01 × abs(Forward)`、稳定 D32 `2e-6`、覆盖及原显示编码检查。使用整个登记连续区及完整异常坐标清单，避免只复核一个像素。将 32 灯有限列表作为对照，证明紧凑候选合同保持有效。 [规格增量](specs/deferred-opaque-rendering/spec.md) · [三路径参考](../../../../Docs/Performance/PathComparisons.md#quality)

修正涉及共享编码或位置函数时，沿实际消费者验证 GBuffer 解码、表面预览、阴影、屏幕表面需求和相关 Shader 变体。优先复用匹配证据，挑最能区分错读、重复过滤或渲染角色变化的代表场景。保留扩展和透明的实际参绘证明，范围按受影响的生产角色决定。新增观测输入全放在 `build/` 的本 Change 目录，正式构建与性能入口沿用现有 Runtime。 [固定接口](../../../../Docs/Architecture/Shading.md#geometry) · [图和路径合同](../../../../Docs/Architecture/Frame.md#paths) · [Native 验证](../../../../Docs/Architecture/Lifetime.md#tests)

单列精度修复引入的图工作、绑定、上传、逻辑附件和 CPU/GPU 分布。沿用正式 Runtime、固定相机/曝光、已验证工作量、VSync 及样本窗口。83 灯 Deferred 的首轮成本记录供追溯。等画质成本比较取两边都通过门槛的对应控制或修复后同候选三路。 [运行时测量](../../../../Docs/Architecture/Lifetime.md#benchmark)

<a id="baseline-resume"></a>
### D17-T03 联合交审与归档

A 本地完成后登记受影响模块、原始和修复候选的输入、产品及 Shader 身份。83 灯三路径以修复后的同一候选复采，其余基准行按消费身份和受影响范围补验。维护者使用一份问题单提交两个 Change，B 对共同候选签收。A 随后核对签收输入，先同步并归档精度子 Change，再同步并归档基准。保留共同签收记录，两个 Change 均已归档后重置问题单。 [基准验收记录](../2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate) · [独立审查](../../../../AGENTS.md#review-loop)

## Risks / Trade-offs

| 风险 | 最小处置 |
|---|---|
| 把窄高光附近的格式误差当成某个环节的原因 | 核对一个实际失败像素的中间输入与高精度单项对照，再用完整连续区验收。 |
| 把颜色变换后的接近误作线性 HDR 通过 | 同票据读回工作色、D32 与覆盖，显示色只验证对应显示阶段。 |
| 精度修正影响共享表面消费者或增加附件压力 | 核对 A/B 的实际包、角色、格式和容量，针对直接消费者补验，登记实际资源和时长。 |
| 将未通过画质门槛的旧读数作为同等收益依据 | 同表保留原始观察资格和修后等质比较，分别核对用到的输入与有效样本。 |
