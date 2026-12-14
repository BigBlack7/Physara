# Design

## Context

当前基准 `e083a264876fcebd3853fef60599d0bfda691426` 已包含 D13-T04 及其主规格。Asset 登记 transmission 与 volume，Scene 合成有效实例材质，静态 Draw 再用该实例的尺度、几何朝向和光程范围决定是否使用体积。Shader 每片元准备一份光程，随后交给完整灯表和背景/环境透射。正常图接受时，View 封存实际颜色角色和票据。色散沿用这些所有者和交付边界。 [提案](proposal.md) · [D13-T04 验收](../2026-11-30-add-volume-absorption/tasks.md#final-verification) · [体积 Draw](../../../../Engine/Renderer/Draw/StaticDraw.cpp) · [View](../../../../Engine/Renderer/View.hpp)

## Goals / Non-Goals

- 在现有 `Volume` 颜色角色内共享一套波段光学。实例复用和 View 质量可以独立变更，颜色交付仍按实际图、内容、Shader 和接受票据关联。
- 质量范围是单 IOR 与有限 RGB 三波段的单界面近似。三路共同使用基底中心 IOR 的反射与配套能量预算。离线光谱积分、多层介质相交、焦散和光谱阴影属于更高质量的传输问题。D13-T06 负责统一透明链的阶段验收。 [材质架构](../../../../Docs/Architecture/Shading.md#materials) · [D13-T06](../../../../Docs/History/Initial.md#d13-t06)

## Decisions

<a id="source-and-authoring"></a>
### 1. 固定源与实例各自保留色散输入

`GltfData.cpp` 在同材质 volume 解析完成后验证 `KHR_materials_dispersion` 的对象和 `dispersion` 数值。沿 `ModelExtension`、`SourceExtensions` 与固定源支持报告传播声明、保留、无活动效果和可解释的省略。色散依赖同材质已保留的 volume，后者已核对 transmission。标准排斥在任何回退前校验，包含带默认值的声明。IOR 来源沿原合同，缺省为 1.5。 [Khronos 扩展](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_materials_dispersion) · [项目参考](../../../../Docs/Reference/Filament/CompositionAndDisplay.md) · [导入规格](specs/static-gltf-import/spec.md)

固定源和实例存储 `20/Abbe` 的有限非负可交付 FP32 值。字段缺省为 0，允许大于 1。对 glTF 数字、Scene v1 和 Inspector 数字草稿在窄化前检查类型、符号及范围，保留可表示的正值语义。实例 `MaterialOverride::dispersion` 沿既有提交、撤销重做和稀疏序列化。显式零关闭色散，清除字段恢复继承。覆盖可用于源已保留体积的实例或同一有效配方有合法体积覆盖的实例。依赖按最终配方的支持状态判断，暂时零透射或零厚度可留存供后续编辑。 [实例材质](../../../../Engine/Scene/SceneMaterial.cpp) · [持久化规格](specs/scene-document-persistence/spec.md) · [编辑规格](specs/editor-domain-edits/spec.md)

glTF 的 C11 元数据保留非零尾数在解析时下溢到 `double` 零的标记。Scene v1 从现有 JSON 建树回调所用的 SAX 数字事件取得同一事实。两条入口在色散字段处拒绝下溢，指数只缩放尾数，零尾数仍按显式零交付。 [模型元数据](../../../../Engine/Asset/GltfDocument.hpp) · [v1 解码](../../../../Editor/Session/SceneDocumentRead.cpp)

<a id="quality-and-identity"></a>
### 2. 按 View 请求质量并按提交确认

沿 `ViewDocumentRequests` 添加类型化 `DispersionQuality`，复用 View 文档更新和 EditorSession 表单入口。计划使用 `mainView.requested.dispersionQuality` 保存 `rgb` 或 `single-ior`，缺省 `rgb`。默认让标准资产直接采用已交付的 RGB 近似，低档保留原单 IOR 的画质和已知采样成本。两档使用各路 View 自己的冻结请求。共享的静态材质行可跨 View 复用，切换质量只需更新对应 View 常量及准备结果。 [View 文档请求](../../../../Engine/Renderer/View.hpp) · [View 规格](specs/view-preparation/spec.md)

Draw 完成配方、有效几何及体积变换准入后才能确认色散计划。合格 Draw 具有可能非零的介质透射和厚度、正色散及可区分的有效波段。正常 View 的接受记录根据实际参绘 Draw 发布 `RGB`、`Single IOR` 或无适用色散 Draw。每 Draw 回执关联实体代、源模型版本与 Primitive。片元仍按厚度 G、透射 R 和有效金属度判定是否展开波段，所以 Draw 回执表明这次提交使用的配方。既有剪切与路径范围限制沿薄壁退路说明。若匹配 Shader、布局、背景或图尚未就绪，继续报告该次准备状态和上次真实回执。 [现有 View 准备](../../../../Engine/Renderer/Prepare/ViewPreparation.cpp) · [View 接受规格](specs/view-preparation/spec.md)

材质变化沿 Scene 静态内容身份，View 质量的实际变化进入同 View 的颜色生产兼容性比较。将当前请求版本用于候选匹配，并用接受的实际档位判断历史兼容性。提交失败和占位图保持原历史身份。跨 View 复用只限身份匹配的静态输入。 [既有 View 发布](../../../../Engine/Renderer/View.cpp) · [时域合同](../../../../Docs/Architecture/Output.md#temporal-contract)

准备入口随文档代冻结质量，布局或相机未准备好时也保留本轮请求。两个面板经 View 匹配当前接受画面，使用视口交付状态、实体相机代及实体身份，显式相机跳转沿 View 跳转代识别。缺布局、缺帧槽或颜色待确认时以原票据展示历史，正常提交确认新画面。替代路径成功提交时，其颜色和档位成为当前结果，路径请求的准备原因仍由路径状态交付。

<a id="abi-and-bands"></a>
### 3. 复用体积接口及产品角色

由有效材质的中心 IOR `n` 和源参数 `s` 在 CPU 编码时以 FP64 计算 `h = (n - 1) * 0.025 * s`。波段取 `(max(1, n - h), n, n + h)`。常规范围用该结果，蓝端超过 FP32 最大有限值时仅将派生 IOR 饱和到该上界，保留原始场景值。该计算在缩窄前避免 FP32 中间积溢出。中心 IOR=0 或 1、s=0 以及窄化后三频相同的情况沿中心 IOR 路径。IOR=0 使用既有兼容分支。 [Khronos RGB 示例](https://github.com/KhronosGroup/glTF/tree/main/extensions/2.0/Khronos/KHR_materials_dispersion#implementation) · [Physara 近似](../../../../Docs/Architecture/Shading.md#materials)

在 `StaticForward.json` 的 `ForwardMaterial` 中以两个派生 IOR 填充厚度之后、`volumeAbsorption` 前的 8 B 对齐间隔，`ForwardView` 在 `refractionMaxMip` 后使用现有尾部对齐区的一字。目标是维持 752 B 材质步幅及各既有字段偏移，以生成结果与反射为准。对齐空间里的语义变化依然更新 ABI 身份，材质行比较及 View 常量上传比较均使用新增字段，以免槽复用带回先前值。 [接口源](../../../../Engine/Shader/Interface/StaticForward.json) · [静态编码和常量](../../../../Engine/Renderer/Draw/StaticDraw.cpp)

四个现有体积产品角色负责 Physical 及 IBL、有影和无影的实际绑定。质量和材质强度用 View 及材质数据选择，共用产品集合、纹理槽和预热需求。为两档分别复制角色会增加包集合与冷、热候选的驻留及切换工作。当前方案的代价是体积片元中的有界分支和活跃寄存器，等 Shader 实际编译与原生运行后评估。冷包和源码候选沿原准入验证全部相关角色及完整兼容代，预算从实际候选字节和准备统计核对。 [Shader 产品](../../../../Engine/Shader/ProductVariants.hpp) · [体积接口准入](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp) · [Shader 规格](specs/shader-generation-reload/spec.md)

两个色散字段通过参与片元输出的直接缓冲成员读取来准入。View 标志控制体积路径选择，材质端点在 RGB 准备时从当前记录取得。IR 反射沿可达块建立字段读取来源，字面常量条件和 switch 只走指定目标。四个体积角色使用现有 SPIRV-Tools 解析的操作数，从实际片元输出反向追踪值、控制依赖和读前到达的局部写入。函数返回及形参写回从调用点取对应输入。冷包在读取时重建该证据，源码候选在编译时生成，两条入口在候选就绪前定位角色和缺失字段。 [IR 反射](../../../../Engine/Shader/Spirv.cpp) · [输出依赖](../../../../Engine/Shader/SpirvUsage.cpp) · [角色验证](../../../../Engine/Renderer/Paths/ForwardShaderPreparation.cpp)

向量的逐分量运算沿输出使用的分量回溯，向量归约等跨分量运算追踪整个输入。`FrexpStruct` 和 `ModfStruct` 的两个结果成员按所取分量对应到同一个输入。部分写入或复合值插入遇到整对象需求时，按类型拆分向量、矩阵或结构体的需求，各子对象沿可达路径在最近覆盖写入处结束。向量和矩阵的动态读取分别追踪每个可选位置的最近定义，保留该位置的选择下标及其依赖。 [分量与内存依赖](../../../../Engine/Shader/SpirvUsage.cpp)

动态读写在同一次调用中证明下标值相同时，写入覆盖该下标选中的位置。直接读写的局部变量可以由各路径共同到达的存储值确定下标来源。遇到分支汇合前有多种存储值时，可从一次加载沿所有前驱回溯。如果每条路径都先抵达同一局部变量的另一次加载，且两次加载之间均无写入，两次访问就选择同一位置。可能在循环中重算的 SSA 值、间接修改的局部变量和跨调用的内部下标保守处理。数组位置沿原有访问路径回溯，未知下标按可能重叠的范围处理。 [下标来源与覆盖判定](../../../../Engine/Shader/SpirvUsage.cpp)

<a id="band-lighting"></a>
### 4. 各波段共享几何算法并独立查询辐亮度

将现有 `PrepareVolumePath` 的方向、分量尺度、稳定光程和吸收提取为由当前 IOR 驱动的共用求值。每个活动片元准备一次单 IOR 路径或一次 RGB 路径组，直接和间接透射共用。波段 `i` 以自身折射方向求世界位移和长度 `d_i`，用途为出口投影、实际朝灯方向和 `c_i^(d_i/D)` 的吸收。沿用几何法线退路、世界位置余量及吸收与曝光/光强的尾数指数加权。各波段粗糙度用现有 IOR 调制公式，单 IOR 兼容值使用原端点。零厚度采样、该片元无透射或没有介质份额时走原同点或无透射分支。 [体积光程](../../../../Shaders/Lighting/Volume.glsl) · [表面规格](specs/static-surface-evaluation/spec.md)

逐灯遍历同 View 的完整灯表一次。用波段出口求局部灯距离、范围、聚光锥及实际阴影查询，按该波段粗糙度求原 microfacet BTDF，并取对应颜色分量。入口处继续一次计算反射及剩余漫反射。中心 IOR 的 Fresnel/DFG 决定共享基底的能量预算，各波段在此预算内改变透射光路、过滤和介质吸收。体积的出口盒从厚度和各世界轴尺度构造，已经覆盖每个单位折射方向，能保留只到达部分波段的局部灯及影图接收需求。 [逐灯](../../../../Shaders/Lighting/Punctual.glsl) · [出口盒](../../../../Engine/Renderer/Prepare/VolumeGeometry.hpp) · [逐灯规格](specs/punctual-lighting/spec.md)

间接透射在同一 Refractive pass 内为每个波段投影到有效矩形，按透明前 D32 做中心遮挡判定并按本波段粗糙度选择 LOD、边缘份额。屏幕份额读取背景的预曝光通道，缺少份额由同代照明环境沿波段方向查询并乘当轮强度和预曝光。环境关闭时缺少份额贡献为零。按各自份额、同一基底预算和 Beer–Lambert 组合 RGB 通道。合法远平面仍遵循原复核过的裁剪容差。图里整份背景资源未能准入或生产时走既有失败合同。 [背景取样](../../../../Shaders/Lighting/Transmission.glsl) · [间接规格](specs/environment-lighting/spec.md) · [共享合成规格](specs/static-forward-rendering/spec.md)

<a id="quality-reference"></a>
### 5. 用可区分的样点约束质量与工作量

标准参考场景由项目自行构造闭合 glTF 体积、非对称 HDR 图案、有限局部灯与可关闭环境。以 Khronos RGB 示例作为模型参考，生成确定的通道预期。`ior=1.5`、`dispersion=20` 时 R/G/B 的 IOR 为 `1.25/1.5/1.75`。例中入射为 `(0.6,0,-0.8)`，法线 `(0,0,1)`，mesh 厚度 1，世界列长 `(2,1,0.5)`，独立计算的出口偏移 x 约为 `0.960000/0.800000/0.685714` m，路径长约为 `1.055462/0.921954/0.831154` m。有限距离 `D=1 m`、三通道衰减色均为 0.25 时，相对无限距离的线性透射比约为 `0.231499/0.278566/0.315933`。同视角的单 IOR 对照各通道使用中心光程。再以 `dispersion=80` 检查红端限制与蓝端分离。参考图的定性观察可对照 Khronos 的同类材质测试。 [DispersionTest](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/DispersionTest)

对强边缘固定取样点，用独立投影、遮挡和辐亮度预期比较显示前 HDR。RGB 各通道按参考容差验收，单 IOR 贴合中心射线，并在这组刻意区分中心与外侧波段的样点报告相对 RGB 参考的误差。三路比较固定请求、相机与同一帧输入，按合适的 HDR 容差比较，几何覆盖和深度身份另行核对。 [三路质量基线](../../../../Docs/Performance/PathComparisons.md#quality)

| 活动片元的逻辑工作 | Single IOR | RGB |
| --- | ---: | ---: |
| 体积光程 | 1 | 最多 3 |
| 透明前深度 / HDR mip 查询 | 各最多 1 | 各最多 3 |
| 照明环境查询 | 最多 1 | 最多 3 |
| 每个候选灯的透射求值 | 最多 1 | 最多 3 |

环境和背景在边缘混合时可同时取样。基底照明遍历、背景生产、后段 D32 及图访问范围仍由一个共享合成链交付。表中计的是逻辑查询，实际 GPU 计时或访存结论需有独立证据。 [验证约定](../../../../.agents/skills/physara-verification/SKILL.md)

## Risks / Trade-offs

- 源字段跨档位或编辑后被误写为派生值 → 在同一固定源的两个实例间验证显式零、继承及保存恢复，并在各档分别检查原值。
- 所有波段错误共用中心出口、遮挡或吸收 → 在同一像素让中心与至少一个外侧波段分别取得背景和环境，以有色吸收、非等比轴及有限灯的独立对照区分相应分量。
- 弱光程或强光乘子造成可表示的通道丢失 → 复用 D13-T04 的指数合同，以带吸收的单波段强贡献补充检查。
- 热代或跨 View 配对失效 → 检查新增字段的偏移、代际校验和匹配回执，使用两路不同请求与一次失败后恢复的对照定位。

## Migration Plan

旧 Scene v1 通过字段缺省恢复固定源和默认 View 请求，保存仍使用 v1 的稀疏字段。正式程序与 Shader 包一同生成、准入和交付。回切使用对应旧版本的程序与 Shader 包，已有文件事务可保留升级前的 Scene 副本。
