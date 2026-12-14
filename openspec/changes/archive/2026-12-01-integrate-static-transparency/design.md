# Design

## Context

`DeclareView` 已用 `OpaqueStrategies` 区分表面准备与不透明着色，再共享 `AddSky`、`AddRefractionBackground`、`AddRefraction` 和 `AddSortedAlphaBlend`。它单独选择 BLEND 的遮挡深度，并以 `ForwardOutput::workingColor` 交付最终颜色。原 `ForwardOutput::depth` 指向透明前 D32，`refractionDepth` 仅有折射时有效。Surface Preview 读取原 D32 或配对 GBuffer。显示准备消费工作色，View 接受记录已有实际路径、相机、内容、Shader 代、分层着色摘要和票据。 [提案](proposal.md) · [组图实现](../../../../Engine/Renderer/Paths/Forward.cpp) · [输出接口](../../../../Engine/Renderer/Paths/Forward.hpp) · [表面消费者](../../../../Engine/Renderer/Paths/SurfacePreview.cpp) · [View 记录](../../../../Engine/Renderer/View.hpp)

当前基线为 `v2.0@5c0b9b5`，T01 至 T05 已归档。T03 已验证透明前背景与后段深度分别读取，T04/T05 增加以透明前 D32 检查体积出口和色散波段。该交付把既有后段遮挡深度明确为后处理可用的代表性深度，并在组合输入上完成 D13 阶段验收。 [T03 设计](../2026-11-30-add-transmission-refraction/design.md) · [T05 最终验证](../2026-11-30-add-dispersion-profile/tasks.md#final-verification) · [工作包](../../../../Docs/History/Initial.md#d13-t06)

## Goals / Non-Goals

**Goals**　Renderer 持有统一的图内 HDR/D32 合成契约。Display、原生比较与表面诊断的读取来源可以从同一实际 View 计划追溯。变更限于组装、交付和受影响的消费者，沿用已验收的材质与 Shader 配方。 [路径合同](../../../../Docs/Architecture/Frame.md#paths)

**Non-Goals**　D14 首次接入屏幕表面需求和 SSR 的透明前 `ReflectionHdr`。D15 用代表性深度接入时域和镜头，届时按 TAA 的实际读取生产 reactive/invalidity。D16-T04 确定透明拾取策略。D13 的遮挡深度按本包的实际光栅合同解释，光学效果保留单次屏幕折射和逐 Primitive 排序的近似边界。 [D14-T04](../../../../Docs/History/Initial.md#d14-t04) · [D15-T03](../../../../Docs/History/Initial.md#d15-t03) · [D16-T04](../../../../Docs/History/Initial.md#d16-t04)

## Decisions

### 在共享后段形成合成对<a id="composite-pair"></a>

在 `Renderer/Paths` 用 `CompositeOutput` 交付同图最终 `hdrColor` 和 `depth`。在三条不透明策略汇合后组织一次共享后段，沿用原 Pass 构造函数及冻结的 Draw 数据。在颜色计划中以本轮工作色及透明前深度开始，接续当前需求对应的天空、背景、Refractive 与 BLEND。只读合成对随 `ForwardOutput` 已有的 `source` 关联至同一渲染栅格。仅表面的 `ForwardOutput` 交付深度和 GBuffer，合成对为空。材质与阴影诊断按各自既有语义解释颜色和回执。 [路径合同](../../../../Docs/Architecture/Frame.md#paths) · [合成规格](specs/static-forward-rendering/spec.md)

显式命名透明前 `opaqueDepth`，将折射后深度留在共享组装中选入合成对。当有 Refractive Draw 时，用原 D32 全画布复制初始化后段深度，折射按已有 Reverse-Z 和稳定次序在其上写有效几何覆盖。空孔、被挡片元和留边保留初值。当只有普通 BLEND 或不透明/天空时，直接把原 D32 交给同一合成接口。普通 BLEND 读取此代表性 D32 进行遮挡测试，按已有远到近次序及同深身份规则做 RGB 混合，目的 alpha 保留几何覆盖。选择后段遮挡版本使深度反映实际可见的折射表面，同时复用实有存储。透明前 D32 仍表达核心、扩展与 Unlit 构成的不透明表面，折射出口取样和 Surface Preview 继续使用该角色。 [透明合同](../../../../Docs/Architecture/Shading.md#transparency) · [表面合同](../../../../Docs/Architecture/Shading.md#geometry)

### 按访问角色维持图依赖<a id="graph-access"></a>

| 阶段 | 读取 | 交付 |
|---|---|---|
| 天空 | 环境、相机、作为附件加载的已定义工作色与覆盖 | 透明前工作色，沿用上游 D32 |
| 折射背景 | 透明前工作色有效矩形。生成 mip 时使用背景各自已定义的源级 | 独立 RGBA16F 背景，mip 0 逐像素复制，其余级在当前预曝光域生成 |
| 折射深度初始化 | 透明前 D32，含留边 | 独立后段 D32 的完整初值 |
| Refractive | 独立背景及实际 mip 范围，体积另读透明前 D32。加载当前工作色和后段 D32 附件 | 折射后的工作色和后段 D32 |
| 排序 Alpha Blend | 只读代表性 D32，加载前一版工作色供固定功能混合 | 下游工作色，沿用同一代表性 D32 |
| 显示及按需读回 | 最终合成 HDR。请求深度时读取配对的代表性 D32。原表面读者使用透明前 D32 | 同次渲染的显示及独立读取结果 |

沿用背景副本和原深度复制。附件加载是图中明确的旧内容依赖，目的颜色的混合走固定功能。背景采样和工作色写入的物理存储不同，体积深度采样与后段深度写入也具有各自的物理存储。渲染图按版本和精确范围确定 copy、mip 写入、动态 LOD 可达范围、只读深度及颜色附件的依赖和活性。仅显式背景消费者存在时可单独生成背景。资源准入按实际有效矩形的 mip 链、折射需要的全画布 D32 和真实存活阶段结算。将输出改为配对的数据合同本身无需纹理复制，保留天空之后的阶段边界供既有不透明统计使用。 [图合同](../../../../Docs/Architecture/Frame.md#graph) · [现有背景需求规格](../../../specs/view-preparation/spec.md#requirement-scope-the-refraction-background-to-the-live-view-graph)

### 复用现有显示和接受入口<a id="display-acceptance"></a>

PostProcess 直接消费 `composite.hdrColor`，只有实际请求深度的图消费才引入对应的读取或导出。读回用正常图的匹配导出和完成票据，当前产品只跨帧持有现有消费者实际保留的输出。Renderer 负责图内版本，Runtime 负责匹配图出口与正常提交，View 继续以 `PreparedViewOutput` 和 `RenderedScene` 确认实际来源及兼容性，Editor 消费现有 View 回执与表面预览。合成对里的图 ID 只在本图有效。已接受的路径、实际颜色角色、环境、相机、布局和票据已有归属，沿原事务增补确有缺口的合成来源信息。 [显示规格](specs/display-post-processing/spec.md) · [View 规格](specs/view-preparation/spec.md) · [正常提交入口](../../../../Runtime/Frame.cpp)

冻结资料后可同时准备其它资源代。准备等待或拒绝时仍兼容的实际计划可以正常提交，所得票据表示这次真实生产。候选没有匹配正常消费时沿既有旧结果或占位路径，安全 UI 读取沿用旧身份。图与提交包保留各自使用的存储及绑定，合法保留的旧输出按原票据读取。内容、布局和实际受光生产变化按接受记录结算。兼容的连续相机与曝光变化沿现有相容性处理。 [路径准备事务](../../../../Docs/Architecture/Frame.md#plan-readiness) · [时域合同](../../../../Docs/Architecture/Output.md#temporal-contract)

### 用一组混合场景区分合成错误<a id="mixed-scene"></a>

复用 T01 至 T05 和 D11 的原生范围、图读回与固定来源资产。以同一套几何、有效材质、灯、环境、相机、布局、预曝光、None/FXAA 请求和色散档比较三路。混合场景保有核心和辅助表面、天空、薄壁/体积、活动色散、MASK 孔、折射前后 BLEND 及留边。用可区分背景、通道颜色和解析 D32 的少量稳定样点区分拿错来源、深度和混合次序。在同一夹具追加两次相机姿态、背景变化及固定布光下的 +1 EV，分别使排序、源 HDR 和曝光变化可辨。只比较实际已接受的 Frame，核心 HDR 的格式误差用既有三路径口径。 [三路画质证据](../../../../Docs/Performance/PathComparisons.md#quality) · [验证入口](tasks.md)

资源重载复用已存在的 Shader SourceReload 回放，选择实际合成使用的角色，以合法新代与被拒候选检验匹配和恢复。背景变化走现有环境或材质输入请求。两路 View 的图资源和回执用一次定向拒绝或裁剪、恢复及旧输出在途读取检查。已证明的光学公式、导入字段和 Shader ABI 准入按相同输入证据复用。新增回放只补此前未覆盖的混合场景和消费合同。 [T05 重载与回执证据](../2026-11-30-add-dispersion-profile/tasks.md#final-verification) · [验证合同](../../../../Docs/Architecture/Lifetime.md#tests)

## Risks / Trade-offs

| 风险 | 验证或处理 |
|---|---|
| 折射背景取到已混合颜色，或采样与附件产生 feedback | 核对实际图读写版本、mip 和物理存储，取背景与最终 HDR 有不同通道值的样点。 |
| 最终颜色配到原 D32 或折射出口深度，或 BLEND 改写目的覆盖 | 读回成对深度、alpha 和孔内的代表性点。用折射前后两层及仅 BLEND 的标样验证读深度行为。 |
| 三条路径一致地读取错误帧或合成顺序 | 用已知渲染矩形、背景值、独立 `over` 计算、一次预曝光的倍率和解析 Reverse-Z 深度验证同轮实际产物。 |
| 路径候选、视口退路和资源池复用交错 | 用两路不同布局联动一次资源重载、拒绝或裁剪和恢复，核对接受出口、实际阶段、旧票据可读性及活跃资源。 |
| 单层深度与中心排序只能代表有限几何 | 在相交、同深与折射重叠标样登记当前规则、有效结果和近似限制。透明光学层的历史权重及对象选择由后续消费者处理。 |

## Migration Plan

同一次实现更新 `ForwardOutput` 生产者及其可见消费者，包括现有表面预览、显示组装、统计和读回说明。调用者以透明前表面、显示前合成对或已映射显示色的实际用途读取对应出口。Scene v1、材质和设置继续使用既有编码。按正常构建配置重建受影响目标，完成本次 A/B 验收后同步规格及归档，D13 阶段出口以实际证据确认。 [构建说明](../../../../Docs/Build.md) · [审查与归档流程](../../../../AGENTS.md#review-loop)
