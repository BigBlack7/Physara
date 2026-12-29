# OpenGL 画质与成本基准

[画质](#quality-results) · [稳态成本](#稳态成本) · [Froxel 归因](#froxel-follow-up) · [复测](#replay) · [输入身份](OpenGLQualityCostBaseline.json) · [采样命令](../Build.md#runtime-benchmark)

本页使用 OpenGL 的历史签收输入。比较两个后端时另查[同卡实测与限制](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#a2-cost)，不跨设备计算相对收益。

D17-T03 的基准与复采基于 `v2.0@9cf9d4b1e3b87896def522c43dbb0a6e78d6cffe` 和核心 GBuffer 精度修正。正式 Release exe 的 SHA-256 为 `f2b17debba7f9f4a35546566b01cad197f46c17ab0d09ddcf57841baf8138e17`。修后计时使用的 `StaticCoreGBuffer.pshader` SHA-256 为 `4e3b07bb3a5e5271d49f9e3f74ae0e283134ec63ad8c3d9bf391abbc3207efe6`。补齐注释后的复核包为 `bd37403488edb1e1e357688bf65306f1345a16429b60a694a72811827e5b5fdd`，两阶段代码摘要和 ABI 与修后计时包一致，32、83 灯 Deferred 的同口径画质复验也逐字节一致。环境为 Windows x64 `10.0.26300.10251`、MSVC `19.44.35228`、SDK `10.0.26100.0`、Intel RaptorLake-S Mobile、OpenGL 4.6 Core 驱动 `32.0.101.6129`。以正常编辑器、主 View 和实际叠加合成采样，确认交换区间为 0。 [D17-T03 工作包](../History/Initial.md#d17-t03)

修正后的矩阵由 20 组正式运行和 2 组原有 Froxel 交错复测组成，5,280 个 CPU、窗口交换及就绪整图 GPU 样本全部匹配合格画质与工作量。其中 6 组为本轮复采，16 组按实际装载程序和输入身份复用。32 灯 Deferred 的修后追加复测另有 240 个合格样本。修正前 83 灯 Deferred 的原始报告供差异追溯。结论限定于本页的机器、输入和实际配置。 [统计合同](../../openspec/specs/render-frame-statistics/spec.md) · [基准复验](../../openspec/changes/archive/2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)

<a id="quality-results"></a>
## 画质与实际工作

- 小场景的预曝光自发光红通道为 `2.5`，接收面 D32 为 `0.6827309`。两枚米制标尺保持预期的绿色，天空曝光归一后的 RGB 约为 `(0.99961, 0.75000, 0.99961)`。 [参考资产与相机](../../Assets/README.md#forward-参考场景)
- 1/256 个同源实例分别实际覆盖 388,825/313,236 像素，格间深度与覆盖确认密集实例实际参与。静态起伏网格分别提交 2,048/131,072 个三角形，受测连续区 HDR 相同，最大深度差 `4.18e-7`，覆盖一致。两对均用于解释负载规模变化。
- 三路径核对同一色阶段的连续区 HDR、D32、覆盖和显示。HDR 逐通道使用 `2^-12 + 0.01 × abs(Forward)`，稳定解析深度用 `2e-6`，显示量化和几何边缘按预先登记的范围核对。32 灯组的代表接收片元在两条 Froxel 路有 3 条有限候选，溢出为零。83 灯组两条 Froxel 路均交付全部 83 盏灯，10,340/13,608 格溢出。代表接收片元的退路每次查询遍历 82 个局部灯。Forward/Forward+ 在 537,933 个连续区像素上 HDR、D32 和显示数值一致。 [三路径判据](PathComparisons.md#quality) · [多灯夹具来源](PathComparisons.md#many-lights-fixture)
- clearcoat 扩展组在三条路径都执行 4/12 个 lit `ForwardExtension`，另有 1 个 Unlit。透明组有 2 个有序 BLEND、1 个有效体积折射和 10 个背景 mip。双层混合色符合独立的 `over` 对照，最大通道误差约 `0.000315`。折射标样的透明前与代表性 D32 分别为 `0.6024096`、`0.6929092`，相同场景的薄壁控制显示可辨的吸收差。 [透明合成合同](../Architecture/Shading.md#transparency)
- 两档 FXAA 实测在同一 `2560×1600` 屏、144 DPI。客户区分别为 `1280×720`、`2240×1260`，View 画布为 `1264×643`、`2224×1183`，有效渲染区域为 `1143×643`、`2103×1183`。高档相对同栅格的 None 控制改变 6,355 个显示像素，最远距预登记几何边缘 1.345 像素，输出保持对应 HDR/D32。高低档平坦样点色码一致，并与原生滤波前线性色经一次 sRGB 编码的结果相符至 1 色码。 [显示消费合同](../../openspec/specs/display-post-processing/spec.md)

<a id="froxel-pixel-coverage"></a>
### Froxel 受光像素与实际退路

在有效矩形 `(203,0,857,643)` 内取最终可见、实际调用共享受光函数的像素。正向受光函数与 Deferred 核心照明都按原覆盖规则输出。独立 Shader 观测从有限列表和全表的实际控制流记录分支，覆盖阈值为 `alpha > 0.5`。背景和 Unlit 不进入分母。32 灯排除 32,516 个背景像素，Unlit 为零。83 灯排除 466,750 个背景像素和 7,222 个 Unlit 像素，分类与实际 G3 对账。四组的工作色 RGB、D32 和视口显示均与对应正常捕获逐字节一致。 [分支实现](../../Shaders/Lighting/FroxelLighting.glsl)

| 负载 | 受光像素 | 有限列表 | 溢出退路 | 无效格退路 | 全表比例 |
|---|---:|---:|---:|---:|---:|
| 32 灯 Forward+ | 518,535 | 518,535 | 0 | 0 | 0% |
| 32 灯 Deferred | 518,535 | 518,535 | 0 | 0 | 0% |
| 83 灯 Forward+ | 77,079 | 0 | 77,079 | 0 | 100% |
| 83 灯 Deferred | 77,079 | 0 | 77,079 | 0 | 100% |

83 灯的每次全表查询遍历 82 个局部灯，两条路径各有 6,320,478 次局部灯行访问。网格溢出的 10,340/13,608 格描述的是列表构建压力。像素比例为这两份固定场景的原生结果。整图计时取独立的正式 Runtime 运行。 [分支图与核对索引](OpenGLQualityCostBaseline.json)

<a id="deferred-gate"></a>
### 83 灯 Deferred 精度修复与复验

原始对照在相同相机、光照、场景及有效 `857×643` 栅格下获得相同覆盖和 D32。Deferred 有 5 个 HDR 超差像素，坐标为 `(854,228)`、`(854,229)`、`(856,229)`、`(853,230)`、`(854,230)`，以左上角为原点。原生重放复现这五点，逐字段对照将偏差定位到核心 G1 的八面体法线 XY 写入时向零舍入。核心 GBuffer 现在在写入前将两个坐标显式舍入到最近的 binary16 可表示值。 [误差定位和子 Change](../../openspec/changes/archive/2026-12-12-correct-deferred-hdr-precision/tasks.md#a-precision-evidence)

正式修后同候选的三路径复验中，原 537,933 个连续区像素和 5 个样点全部满足原 HDR 判据。D32 逐字节匹配，覆盖一致，稳定区最大显示差为 1 色码。以 `(854,229)` 红通道为例，Forward 为 `0.09844970703125`，修正前 Deferred 为 `0.10113525390625`，修正后为 `0.0982666015625`。绝对误差从 `0.002685546875` 降到 `0.00018310546875`，该点允许误差为 `0.0012286376953125`。 [Deferred 照明合同](../../openspec/specs/deferred-opaque-rendering/spec.md#requirement-evaluate-shared-lighting-from-the-frozen-view-inputs) · [基准复验](../../openspec/changes/archive/2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)

<a id="稳态成本"></a>
## 各负载的稳态成本

每次运行有 120 个合格预热帧和 240 个合格采样帧。时长为毫秒的 median / 最近秩 p95，按原始行的十进制数计算后四舍五入至 `0.001 ms`。整图 GPU 含编辑器 UI，只取 Ready 样本。CPU 工作含 UI、准备、图声明、编译及执行。Present 使用原始 `presentWaitMs`，帧槽背压与节奏等待按宿主轮次结算。表末列为整图原生 Draw／绑定／上传字节的各自中位数。 [口径](../Build.md#runtime-benchmark)

| 负载 | CPU | 整图 GPU | Present | Draw / 绑定 / 上传 B |
|---|---:|---:|---:|---:|
| 小场景 Forward 首次 | 1.660 / 2.001 | 3.247 / 10.634 | 0.128 / 0.170 | 11 / 59 / 17,954 |
| 小场景 Forward 复测 | 1.662 / 2.091 | 3.244 / 9.989 | 0.128 / 0.163 | 11 / 59 / 17,954 |
| 1 实例 Forward | 1.539 / 1.895 | 3.071 / 9.598 | 0.126 / 0.163 | 10 / 51 / 17,618 |
| 256 实例 Forward | 1.785 / 2.202 | 2.425 / 8.814 | 0.127 / 0.162 | 10 / 51 / 17,618 |
| 2,048 三角形 Forward | 1.572 / 1.882 | 2.841 / 10.126 | 0.126 / 0.159 | 10 / 51 / 17,618 |
| 131,072 三角形 Forward | 1.569 / 2.021 | 14.042 / 18.312 | 0.125 / 0.160 | 10 / 51 / 17,618 |
| 32 灯 Forward | 1.533 / 1.952 | 19.815 / 23.837 | 0.126 / 0.206 | 10 / 51 / 18,130 |
| 32 灯 Forward+ | 2.569 / 3.276 | 17.904 / 25.253 | 0.127 / 0.165 | 10 / 55 / 2,181,534 |
| 32 灯 Deferred | 3.395 / 4.592 | 19.362 / 22.136 | 0.147 / 0.267 | 11 / 67 / 2,181,534 |
| 83 灯 Forward | 2.223 / 3.765 | 15.747 / 23.933 | 0.148 / 0.215 | 10 / 51 / 18,930 |
| 83 灯 Forward+ | 66.382 / 70.267 | 42.904 / 46.542 | 0.158 / 0.286 | 10 / 55 / 2,182,334 |
| 83 灯 Deferred | 67.568 / 70.595 | 35.876 / 38.177 | 0.159 / 0.273 | 13 / 89 / 2,182,334 |
| 扩展 Forward | 1.653 / 2.023 | 2.649 / 9.152 | 0.127 / 0.178 | 12 / 67 / 17,618 |
| 扩展 Forward+ | 2.408 / 2.868 | 16.048 / 19.506 | 0.126 / 0.155 | 12 / 71 / 2,181,022 |
| 扩展 Deferred | 3.262 / 3.918 | 12.368 / 15.923 | 0.151 / 0.214 | 15 / 104 / 2,181,022 |
| 透明 Forward | 1.795 / 2.279 | 3.500 / 10.271 | 0.128 / 0.169 | 12 / 75 / 17,618 |
| 透明 Forward+ | 1.852 / 2.400 | 3.073 / 9.851 | 0.127 / 0.161 | 12 / 75 / 17,618 |
| 透明 Deferred | 2.722 / 3.577 | 3.018 / 6.259 | 0.149 / 0.219 | 13 / 78 / 17,618 |
| 低档 FXAA Forward | 1.615 / 2.049 | 2.410 / 4.906 | 0.127 / 0.187 | 11 / 56 / 17,618 |
| 高档 FXAA Forward | 1.605 / 2.013 | 10.717 / 18.316 | 0.126 / 0.170 | 11 / 56 / 17,618 |
| 83 灯 Forward+ 交错复测 | 67.287 / 69.564 | 40.766 / 45.043 | 0.132 / 0.207 | 10 / 55 / 2,182,334 |
| 83 灯 Forward 交错复测 | 1.641 / 2.343 | 20.725 / 24.788 | 0.127 / 0.194 | 10 / 51 / 18,930 |

各组测量段的槽忙等待为 0–2 次。高档 FXAA 曾在接受帧内新建最多 2 个原生纹理/缓冲存储，其余组为 0。低、高两档图池统计高水位为 `71,785,684` 和 `231,790,804` B。逻辑池字节、原生创建和上传是不同 owner 的观测量，设备物理显存占用为不可用。 [资源统计口径](../Architecture/Lifetime.md#diagnostics)

32 灯 Deferred 以原版、修正版、修正版、原版的顺序交错执行四次，四次均满足同画质要求。整图 GPU 中位数分别为 `19.319`、`19.362`、`17.083`、`19.016` ms，配对差方向不一致。四次的 Draw、绑定、上传和 GBuffer 字节一致，GBuffer 为 18 B/像素，另有 4 B/像素 D32。83 灯旧 Deferred 的 GPU 中位数和 p95 原始读数为 `36.064 / 39.264` ms，该组保留首轮画质资格记录。 [复采与成本证据](../../openspec/changes/archive/2026-12-12-establish-opengl-quality-cost-baseline/tasks.md#a-quality-gate)

<a id="froxel-follow-up"></a>
## 83 灯 Forward+ 的成本归因

首轮测量以相反顺序运行两次 Forward 与 Forward+，两路实际程序的身份与当前候选匹配。Forward 的场景准备中位数为 `0.917/0.917` ms，Forward+ 为 `65.393/66.265` ms，差 `64.476/65.348` ms。单组重复波动最大 `0.872` ms。同画质配对的整图 GPU 差为 `16.417/20.042` ms，保留约 `7.296` ms 的 Forward+ 两次中位数波动。额外开发观测在同一接受票据中定位 `BuildFroxelLightLists` 为 `63.9765` ms，该票据场景准备为 `65.3956` ms。分 Pass 原生计时在原采样之外执行，对应 Forward 与 Forward+ 不透明颜色分别为 `11.077`、`14.320` ms。高开销可追到 Renderer 的 Froxel 列表构建，实际全表退路和上传也已单独记录。 [准备与路径统计合同](../../openspec/specs/render-frame-statistics/spec.md#requirement-report-froxel-pressure-and-fallback-traversal-cost-per-view)

后续性能提案以同一设备和 83 灯 Forward+ 场景为主目标。按原 120 帧预热和 240 帧采样交错执行原版与候选，各两轮。两组配对的场景准备中位数均须降低至少 15 ms，以超过现有同组重复波动。32 灯 Forward+ 有限列表使用同口径控制。两场景保持完整灯表、实际列表和退路分类，沿用整个画质门槛。候选在两场景的整图 GPU 中位数及 p95 均不得超过各自同期两轮原版的相应最大值。32 灯的场景准备中位数及 p95 也按该方法限制。 [像素退路基线](#froxel-pixel-coverage) · [性能判据](../Architecture/Lifetime.md#benchmark)

允许在现有 View 所有权及容量内重排 CPU 工作、复用临时存储。先测原实现的 CPU 临时活跃字节峰值，候选峰值以同期同场景的原版最大值为上限。每场景的整图 Draw、Dispatch、绑定、逐帧上传、图池及上传池高水位、常驻和原生存储分配应持平或下降。下面记录该候选的资源上限，稳态原生新建存储和新增常驻缓存的额度均为 0。需要增加常驻状态、扩大容量或超出 GPU 波动区间的方案，须另给出量化收益和新增代价，由维护者决定。 [资源与诊断口径](../Architecture/Lifetime.md#diagnostics)

| Forward+ 负载 | Draw / Dispatch / 绑定 | 每帧上传 B | 图池高水位 B | 上传池高水位 B |
|---|---:|---:|---:|---:|
| 83 灯 | 10 / 0 / 55 | 2,182,334 | 36,026,772 | 12,483,392 |
| 32 灯 | 10 / 0 / 55 | 2,181,534 | 52,281,172 | 13,531,968 |

<a id="replay"></a>
## 复测输入与步骤

工作区还会读取[程序图标](../../Assets/README.md#项目图标)。复测时保留同一组资源，区分首次可见时的图集上传与后续采样。图标缺失或关闭控件绘制会改变 UI 工作量，即使画布相同也应单独说明。

下列步骤保留登记版本的目录约定。用当前开发版复测时，给普通编辑器和固定采样命令都加上 `--project=<夹具项目绝对目录>`。若夹具仍在 exe 旁，显式选择该目录。安装副本默认项目沿用原位置。先核对 `project.resolvedRoot`，再比较场景、资产及程序身份。机器路径不加入下述历史摘要。

下列窗口参数对应本页登记版本的布局。使用[当前默认分区](../Build.md#runtime-benchmark)复测时，先以同一场景、相机、比例、路径和画质做短程采样。按报告中 `view.fixed.render` 和 `view.fixed.display` 的 `pixels`、`imageRect` 对照原目标，必要时调整显式窗口宽高并再次确认。保留正式 UI 与叠加，复核有效工作、画质和同步条件。未对齐栅格或 UI 工作范围时单列新结果，不据此推断性能变化。

在 1280 × 720、100% 缩放的参考场景上，历史布局分别测得 612 × 624、有效矩形 `[0,82,612,459]` 和 602 × 601、有效矩形 `[0,75,602,451]`。两组只用于识别历史条件，保留原计时口径。现行分区的画布、有效矩形与工作量见[构建说明的短程对照](../Build.md#runtime-benchmark)，以本次实际报告为准。

1. 取本页注明的源码与工具链，按正式构建说明生成 Release exe 和同一源码的 Shader 包。把参考场景、授权模型、EXR 与编辑器资源按相对路径布置在 exe 同级的 `Assets`。把程序化 GLB 布置在 `Assets/Models/D17T03`，用普通导入、另存流程取得持久场景和实际 `sourceVersion`。核对相机、有效材料、灯表和实际接受的工作。 [构建与运行](../Build.md#runtime-benchmark) · [资产许可](../../Assets/README.md#forward-参考场景)
2. 相机默认正交半宽 4 m、半高 3 m，位于 `(0,0,8)` 朝 −Z，近平面 0.1 m、远平面 25 m。派生场景使用原参考的曝光参数，比例 1，None AA，普通质量档。32 灯组按表中的位置与近远面替换默认相机。每个三路径场景只派生 `opaquePath` 请求，分别使用默认 Forward、`forward-plus` 和 `deferred`。
3. 用 `--benchmark-scene=Assets/Scenes/<文件>.scene.json --benchmark-warmup=120 --benchmark-samples=240 --benchmark-vsync=0`，加 `--width=1280 --height=720` 从正式 exe 采样。高档请求 `2240×1260`，两档 FXAA 均于 `2560×1600` 屏稳定后采样。核对 JSON 的交换区间、实际栅格、灯与材质、无降档和合格样本数量。另行用匹配输入捕获实际颜色，按运行自己的接受票据和布局对账。 [截图与颜色源](../../openspec/specs/editor-screenshot-capture/spec.md)

| 负载文件 | 还原参数 |
|---|---|
| `ForwardReference` | 原版参考场景和依赖的路径、许可、SHA-256 及实际相机见资产说明。 |
| `Instances-1`、`Instances-256` | 共享单位四边形，顶点 `(-1,-1,0)`、`(1,-1,0)`、`(1,1,0)`、`(-1,1,0)`，+Z 法线，索引 `0,1,2,0,2,3`。核心基色 `(0.7,0.7,0.7,1)`、金属度 0、粗糙度 0.75，24 lux 方向灯。单面缩放 `(3.52,2.4,1)`。矩阵按行优先布置 `16×16`，中心 `((列-7.5)×0.44,(行-7.5)×0.3,0)`，缩放 `(0.198,0.135,1)`。 |
| `Lights32-*`、`Lights83-*` | 32 灯相机位于世界原点朝 −Z，正交半宽 4 m、半高 3 m、近平面 0、远平面 20 m。接收面使用 Panel，中心 `(0,0,-5.1)`、缩放 `(3.9,2.9,1)`，点光取 D10 序列前 32 项。83 灯从原版参考场景移除环境、保留原三灯，再按 `coverage-point-0` 至 `coverage-point-79` 添加同位白色点光 `(-2.5,-1.2,2)`，每盏 `0.01 cd`、范围 40 m。 [D10 配方](PathComparisons.md#many-lights-fixture) |
| `Geometry-32`、`Geometry-256` | 整体 X 范围 `[-3.52,3.52]`、Y 范围 `[-2.4,2.4]`。沿 X 四段等宽折面，五个节点高 `0,0.32,-0.20,0.40,0` m。每段保留自身单位法线，沿 X 均分 `N/4`、沿 Y 均分 `N`，按行列依次写二维格点、每格两个逆时针三角形，使用 32 位索引。使用同一核心材料和 24 lux 方向灯。 |
| `Extension-*` | 在 `x=0.8,2.0`、`y=-0.9,0.7` 的四个位置放 clearcoat 面，`x` 取反放同材质的核心对照。半宽 0.53 m、半高 0.55 m。clearcoat 强度 1、粗糙度 0.25。另在 `y=2.1` 的 `x=-2.9,-0.8,0.8` 放核心，`x=2.9` 放 Unlit `(0.1,0.7,0.8)`，半宽 0.53 m、半高 0.46 m。白点光位于 `(0,0,4)`，180 cd。 |
| `Transparency-*` | 在 `z=-2` 放 12 个高 5 m、宽 0.58 m 的不透明条纹，中心 X 为 `(i-5.5)×0.58`，`i=0..11`。偶数使用线性 Unlit 蓝 `(0.11,0.35,0.65)`，奇数使用橙 `(0.65,0.31,0.09)`。玻璃盒中心 `(-0.6,-0.25,0)`，半尺寸 `(0.95,1,0.18)`，绕 Y 旋转 16°，白底、粗糙度 0.09、IOR 1.5、透射 1、厚度 0.35、衰减距离 0.55 m、衰减色 `(0.46,0.76,0.94)`。两张 Unlit BLEND 面分别为中心 `(0,0,-0.9)`、半尺寸 `(1.85,0.52)`、色 `(0.1,0.23,0.79)`、alpha 0.25，以及中心 `(0.45,0.05,0.9)`、半尺寸 `(0.8,0.6)`、色 `(0.83,0.14,0.08)`、alpha 0.5。方向灯 2 lux，薄壁对照厚度为 0。 |
| `Display-fxaa` | 取同一核心背景板，半尺寸 `3.75×2` m，24 lux 方向灯。Unlit 斜三角顶点 `(-2.8,-1.4,1)`、`(2.65,-1.1,1)`、`(-1.9,1.6,1)`，色 `(0.94,0.12,0.038)`。相机正交半高 2.25 m，两档采样设 FXAA，同栅格保留 None 的单独画质对照。 |

GLB 使用三分量 FP32 位置与法线、32 位小端索引和四字节对齐的 BIN。场景 JSON 记录模型根、源节点、固定 TRS 和主 View 请求。基准索引逐组保留场景、源资产、原始计时报告与捕获回执的相对标识和 SHA-256，以及复用与复采关系。清理临时目录后，从版本化说明重建输入，并与索引比较字节摘要、规范化场景或 GLB 内容摘要和运行时有效设置。原始报告与像素仍随各自的开发证据留在 `build/artifacts/d17-t03/`。 [基准身份索引](OpenGLQualityCostBaseline.json) · [复测资源边界](../Architecture/Lifetime.md#project-docs)

### 基准身份的计算

- 文件 SHA-256 按原始字节计算。场景 JSON 和 GLB JSON 块规范化内容按 Unicode 字典序递归排序对象键、保留数组顺序、无空白、UTF-8，并把等于整数的有限浮点数写成整数。GLB 内容还比对独立的 BIN SHA-256，保留块的数据字节。原始 `sourceVersion` 随场景身份记录。字节格式改变时，可先比较 GLB 的规范化 JSON 和 BIN，再用实际导入的版本核对等价资产和运行回执。
- 报告标识以仓库为根。索引同时登记正式报告和配对开发捕获的票据及摘要。正式报告的冻结输入摘要按上述规范化方式计算，取顶层 `scene`、`device`、`window`、`view` 和 `loadedShaderContentHashes` 字段。原有用例按已测载入阶段、夹具、视图和工作匹配复用，新的短跑与旧的长窗口数据各有自己的包身份。

<a id="quality-oracles"></a>
### 画质选区与标样复算

- 三路径比较在实际有效矩形内计算，坐标以画布左上角为原点。覆盖定义为预曝光 RGBA16F 的 A 大于 0.5，整个矩形的覆盖都须匹配。连续区先去除一像素外圈，再用 Forward 检查中心与其四个邻点。中心与任一邻点的覆盖不同，或 D32 差大于 `0.001` 时，剔除该中心。其余像素含未覆盖的连续背景，须超过矩形面积的 80%。按匹配 RGBA16F、D32 与未经编辑器叠加的 sRGB 视口检查有限值、RGB 的原 `2^-12 + 0.01 × abs(Forward)` 界、D32 的 `2e-6` 界和逐 RGB 通道最多 3 个显示色码差。83 灯固定矩形共 551,051 像素，连续区 537,933，边带 13,118。 [原预登记标样](OpenGLQualityCostBaseline.json) · [三路径判据](PathComparisons.md#quality)
- 独立样点以冻结相机将世界坐标投影到实际矩形，取对应整数像素。32 灯代表接收点 `(-3.6,-2.625,-5.1)` 的正交视深为 5.1 m，Reverse-Z D32 为 `(20−5.1)/20 = 0.745`，容差 `2e-6`，两条 Froxel 路的 3889 格均含 3 条有限候选。83 灯代表点 `(-2.5,-1.2,0)` 的 4352 格为溢出，实际局部全表为 82 行。小场景、实例、几何、材质和 FXAA 的预登记坐标与边界也保留在索引。 [原预登记标样](OpenGLQualityCostBaseline.json)
- 透明前背景的条纹 0、1、7 分别为蓝、橙、橙。在三个条纹中心的 `y=0.10` 处核对线性 RGB，逐通道容差为 `0.00025`。双层 BLEND 标样 `(1.03,0.10)` 位于第 7 条，先取本帧透明前 RGBA16F 的实际底色，再执行 `far = 0.75 × background + 0.25 × farColor`，接着 `result = 0.5 × far + 0.5 × nearColor`。预登记的算术容差为 `0.000008`。后续校准为两次存入 RGBA16F 预留 `0.0006`，此标样用 `0.000608` 验收，反序对照在至少一个通道产生大于 `0.04` 的误差。实测橙底与合成的红通道约为 `0.64990` 和 `0.67090`。折射点 `(-0.83,0.3)` 另核对透明前与代表性 D32、厚度为零的控制。 [原判据及量化校准](OpenGLQualityCostBaseline.json) · [透明合成合同](../Architecture/Shading.md#transparency)
- 后续量化校准还包含按实际 binary32 表示核对预曝光 `1/307.2`，以及 Unlit 标样逐通道用其 binary16 间隔加 `0.000005` 复核。该校准应用于上述独立标样，三路径全图门槛沿用预登记数值。 [原预登记标样及校准](OpenGLQualityCostBaseline.json)

<a id="rebuild-instances"></a>
### 从版本化输入重建实例组

在空暂存目录的 `Assets/Models/D17T03/Panel.glb` 写入 GLB v2。按实例组表项顺序写四个位置、四个 `(0,0,1)` 法线和六个索引，每个顶点使用三个小端 binary32，索引使用小端 uint32。文件头依次为 `glTF`、版本 2、总字节数。其后每个块用小端 uint32 字节数与 4 字节块标识。JSON 块按以下键序写为紧凑 UTF-8，并用空格补齐到 4 字节。BIN 块标识为 `BIN` 加一个零字节。

```json
{"asset":{"version":"2.0","generator":"Physara D17-T03 procedural fixture"},"scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"name":"plane","mesh":0}],"meshes":[{"name":"plane","primitives":[{"attributes":{"POSITION":0,"NORMAL":1},"indices":2,"material":0}]}],"materials":[{"name":"Core grey","pbrMetallicRoughness":{"baseColorFactor":[0.7,0.7,0.7,1],"metallicFactor":0,"roughnessFactor":0.75}}],"buffers":[{"byteLength":120}],"bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":48,"target":34962},{"buffer":0,"byteOffset":48,"byteLength":48,"target":34962},{"buffer":0,"byteOffset":96,"byteLength":24,"target":34963}],"accessors":[{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3","min":[-1.0,-1.0,0.0],"max":[1.0,1.0,0.0]},{"bufferView":1,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":2,"componentType":5125,"count":6,"type":"SCALAR"}]}
```

场景 v1 的根键依次为 `version`、`entities`、`mainView`。实例按表中行优先顺序，以 `instance-000` 开头使用三位十进制序号。每个根用同名 ID、空父级和单位 TRS，`modelInstance` 指向该 GLB 的场景 0。根后紧跟子实体 `<根 ID>-plane`，父级为该根，设置表中平移和缩放以及单位旋转。子实体的 `sourceRef` 为 `instanceEntityId=<根 ID>, node=0`，`meshRenderer.castsShadow=false`。以普通导入得到的 `sourceVersion` 对照索引。该 GLB 无外部依赖，其版本摘要输入按序为 ASCII 标签 `Physara/glTF/sourceVersion/1`、GLB 文件 SHA-256 的 32 个原始字节和两个小端 uint64 零。 [导入源版本实现](../../Engine/Asset/GltfResources.cpp)

所有实体可见，公共键依次为 `id,name,parent,local,visible`，`local` 中依次为 `translation,rotation,scale`。实例后依次写同名根实体 `daylight` 与 `camera`。前者为单位 TRS 的白色 24 lux 方向灯，灯键为 `type,color,intensity`。后者的 TRS 取默认相机，相机键为 `type=orthographic,xmag=4,ymag=3,near=0.1,far=25`。主 View 依次写 `cameraEntityId=camera`、`cameraPose`（依次为 `translation,rotation`）和 `requested`（依次为 `renderScale=1,antiAliasing=none,physicalCamera`，曝光从已登记的原版参考场景复制）。使用 UTF-8、2 空格缩进、LF 和末尾换行可重建原始文档。格点的 X、Y 以表中的乘法顺序求 binary64，Z 及单位 TRS 的整数项按整数写入。 [场景持久化合同](../../openspec/specs/scene-document-persistence/spec.md)
