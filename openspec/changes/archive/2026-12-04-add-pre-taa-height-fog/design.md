# Design

## Context

`Forward.cpp` 在三种不透明策略完成后共用天空、折射和排序 BLEND。它先在透明之前准备 `ReflectionHdr`，再以 `CompositeOutput` 的 HDR 调用 `DisplayFrame::Declare`。合成对已有实际 D32 来源、有效矩形、几何覆盖和图级透明不确定性。同一帧的 `CameraSnapshot` 提供实际渲染逆投影及预曝光。Runtime 已在正常图提交后按所属 View 确认颜色和历史。当前 Scene 的环境对象固定可选 HDR 资产版本，编辑与 v1 文档只处理该源及其用途。 [共享出图](../../../../Engine/Renderer/Paths/Forward.cpp) · [合成出口](../../../../Engine/Renderer/Paths/Forward.hpp) · [相机快照](../../../../Engine/Renderer/Prepare/CameraSnapshot.hpp) · [提交确认](../../../../Runtime/Frame.cpp)

## Goals / Non-Goals

**Goals**　给现有正常物理颜色链增加一个按需生产的时域前 HDR 阶段。相同合成输入在三路按同一近似出图，且按每个 View 的实际结果管理雾档位与时域资格。

**Non-Goals**　D15-T03 负责 jitter、逐像素 reactive、`TaaHdr` 和积累。D15-T04 至 T07 继续处理镜头、显示 profile 与整体时域序列验收。D15-T02 的雾模型采用沿视线的指数消光与常量散射。 [阶段安排](../../../../Docs/History/Initial.md#dev-d15)

## Decisions

### 1. Scene 介质和 View 选择各有一个 owner

采用可缺省的类型化介质值 `HeightFogMedium`，与固定资产版本的 `SceneEnvironment` 并列。一个 Scene 可以只配置介质。建立或清除环境贴图的原有命令仍只处理源相关字段，`SetHeightFog` 通过既有 Scene 事务携带介质前值和末值。事务推进文档与静态渲染内容 revision，帧提取把已提交的介质和同版内容一起按值复制给所有 View。为雾绑定一份天空资产会把后处理可用性耦合到无关的 IBL 与资产生命周期。 [Scene 事务](../../../../Engine/Scene/SceneTransactions.cpp) · [共享冻结输入](../../../../Engine/Renderer/Prepare/SceneFrame.hpp) · [静态内容合同](../../../../Docs/Architecture/Scene.md#static-content)

View 的 `ViewDocumentRequests` 保存独立的 Off／Analytic 选择。沿现有字段事务和 Undo/Redo 校验目标、冻结状态和数值。Inspector 显示并修改 Scene 介质，View Settings 显示请求、当前准备原因和最近正常物理帧接受的有效档位。离屏 View 通过同一 View 请求入口声明档位。介质编辑与档位请求可在新正常帧完成前独立保存。 [编辑合同](../../../../Docs/Architecture/Scene.md#edits) · [编辑器规格](specs/editor-domain-edits/spec.md) · [文档规格](specs/scene-document-persistence/spec.md)

Inspector 在确认时完整解析每个标量或散射通道，成功后才生成领域意图。v1 建树时跟踪下一个雾数值的字段位置与散射通道下标。浮点上溢由解析错误入口用该位置拒绝，非零下溢由类型解码定位并拒绝。显式零衰减表示均匀介质，随正常文档事务保存和恢复。

### 2. 按生产深度和实际视线积分<a id="fog-integral"></a>

从 `CompositeOutput` 读取同一像素的工作色和代表性 D32。复用 `Reconstruction.glsl` 的有效矩形判定，按同一像素中心和 Y 轴约定从实际 `viewFromRenderClip` 编码系数。渲染矩形偏移由采样坐标处理，jitter 已包含在逆投影的中心偏移中。透视用齐次视线分子 `v = (x, y, -1)`，其齐次分母 `w` 是由 D32 恢复的正向视深倒数。覆盖点的行程为 `length(v) / w`。正交使用相机平行方向及该像素的近面 XY，近面轴向分量取相机声明值，覆盖点行程为 `(1 - rawDepth) * (far - near)`。固定近面而拉远正交远面时，同一段天空雾仍从原高度开始。 [坐标与单位](../../../../Docs/Architecture/Runtime.md#conventions) · [屏幕坐标共用函数](../../../../Shaders/ScreenSpace/Reconstruction.glsl)

对距起点 `d` 处的有效表面使用 `L = min(d, maxDistanceMeters)`。背景或无限远透视的已覆盖不可表示位置用 `L = maxDistanceMeters`。对有限远面覆盖正常反投影，`raw=0` 由覆盖决定分支。用屏幕 Z 或透视除法后的正向视深代替视线长度会少算离轴距离，套用共同眼点会抹掉正交视线的高度差。 [高度雾规格](specs/display-post-processing/spec.md) · [合成深度](specs/static-forward-rendering/spec.md)

设 `ha`、`hb` 为截断后两端的世界高度，`q = k * abs(hb - ha)`。光学厚度可用下式求值。

```text
phi(q) = (1 - exp(-q)) / q
opticalDepth = L * sigma0 * exp(-k * (min(ha, hb) - h0)) * phi(q)
T = exp(-opticalDepth)
```

用密度较大端和非负 `q` 可同时处理上行和下行。CPU 用双精度取得相对介质基准面高度，透视取眼点，正交取带实际逆投影偏移的矩形中心近面。两类投影的步长按半像素编码。参考高度、世界竖直轴、投影和深度系数及最大雾程用 FP32 主值和余量传输。透视从像素中心求得视线分子，用二的幂对分子和深度倒数按相同因子缩放。平方根和除法用余量修正，因此视线垂直斜率与覆盖点行程在进入端点乘加前均保留两段精度。Shader 用补偿乘加求稠密端高度，再应用基准消光与衰减。对近零的 `q` 取 `phi(0)=1` 的连续极限，对薄雾在对数域求 `1−T`，并按透射对 RGBA16F 的贡献作饱和。Scene 校验创作值，帧准备检查本轮传输的派生值并报告超出表示范围的原因。固定背景雾程使上行、水平、下行天空雾可用有限积分区分。 [上游积分近似](../../../../Docs/Reference/Filament/CompositionAndDisplay.md#f12) · [介质规格](specs/static-scene/spec.md)

输入 RGB 已在当前曝光域。仅散射贡献按本轮相机倍率进入该域，合成前保持 linear Rec.709/D65。先求透射与散射权重，在最后写 RGBA16F 时处理超出该格式范围的结果。按工作域写值，避免对已预曝光的表面再次曝光或把散射当成显示色。散射常量是相对标定的创作量，既有天空和 IBL 仍由各自的输入决定。 [物理输入合同](../../../../Docs/Architecture/Scene.md#physical-inputs) · [显示合同](../../../../Docs/Architecture/Output.md#display-output)

### 3. 共用后处理 Pass 并保留实际生产出口<a id="fog-output"></a>

```mermaid
flowchart LR
    O["不透明 + 扩展 + 天空"] --> R["ReflectionHdr + 透明前 D32"]
    O --> B["本帧折射背景"]
    O --> T["折射 + 排序 BLEND"]
    B --> T
    T --> C["CompositeOutput"]
    C --> F["高度雾或直接传递"]
    F -->|"D15-T02"| D["ColorGrading / ToneMap → FXAA / 缩放"]
    F -.->|"D15-T03 输入"| A["TAA"]
```

在 Renderer/PostProcess 放置共享的全屏雾阶段，由当前 `DeclareView` 在 `AddRefractionAndSortedTransparency` 之后调用。保留 `CompositeOutput` 供透明后、雾前检查。以独立的时域前 HDR 图版本供显示和配对的显示前 HDR 比较读取，同时传递本轮合成 D32、覆盖、渲染矩形及透明不确定性。该深度在有折射的像素代表折射入口，其余沿用不透明胜出表面。普通 BLEND 无独立位置，沿用同一像素的代表面或有限背景距离。逐层雾合成需要拆分透射与各层覆盖，并取得当前合成隐藏或离屏的信息。现有单层数据支持明确、可复验的一次合成。 [透明阶段](../../../../Docs/Architecture/Shading.md#transparency) · [共享合成规格](specs/static-forward-rendering/spec.md)

启用时只为本 View 使用一个单样本 RGBA16F 瞬态目标及一份已准备参数。全屏 Pass 明确读合成色与深度子资源，完整写独立颜色。有效矩形外直接传递输入颜色，D32 在有效矩形内按覆盖读取。关雾、零密度、无介质或只有诊断时直接用原图颜色交给适用的消费者。程序与参数就绪时，普通与候选路径、AO/接触阴影组合及 SSR 建史准入均按完整渲染画布计入雾目标。普通雾色超限时沿现有单 View 容量拒绝结算，组合超限时沿用现有屏幕效果退路。图活性按真实读者裁掉无用的写、上传和存储。现有天空出口可独立驱动雾，无正常几何或天空出口的空文档继续走其当前诊断通路。 [图访问合同](../../../../Docs/Architecture/Frame.md#graph) · [图活性与池](../../../../Docs/Architecture/Frame.md#graph-resources)

雾 Shader 采用一个 Analytic 程序角色。通过现有生成式接口、正式 Shader 包清单、帧前 Pipeline 准备和热重载发布。核对常量、当前颜色及 Depth aspect 绑定的生成布局与反射。连续参数通过数据上传。程序尚不可用时，当前有效兼容代可继续生产；确实缺少可用程序或本轮参数无法表示时，报告当前原因并为普通色使用无雾计划。已声明的正常图若在编译、准入或提交阶段失败，沿原有可用计划重试、对端正常提交或安全 UI 回退。雾目标、程序及上传随实际图引用和票据退休。 [帧前准备](../../../../Docs/Architecture/Frame.md#plan-readiness) · [构建入口](../../../../Docs/Build.md#developer-build)

### 4. 按实际结果确认普通颜色与反射

从实际选中的图中取得同一 View 的雾颜色身份、有效介质、程序身份及原因，与当前路径和同次合成对关联。沿 Runtime 的 normal export／消费以及 View 的请求、Scene、布局、相机和提交检查确认。普通时域前生产兼容性比较实际有效雾输入。两端都是中性时使用相同的中性生产身份。雾常量中逐帧变化的相机与曝光、池轮转、未被实际使用的雾程序各沿已有兼容条件。按 Fog 的实际结果确认是必要的，因为合法请求仍可能在程序或资源准备期间交付旧结果或中性结果。 [View 规格](specs/view-preparation/spec.md) · [历史提交](../../../../Docs/Architecture/Lifetime.md#history-commit)

仅更改 View 雾档位使有效雾生产变化时，本路普通前驱失效；独立透明前反射仍由该角色的实际生产输入决定。Scene 介质修改推进静态内容代，继续采用架构对该 Scene 各 View 的保守失效。准备、失败、诊断与安全 UI 可以显示原因，已接受的正常物理回执由下一次匹配正常工作替换。保留已有 Scene/View、快照与票据核对，无需新增通用历史管理器。 [时域合同](../../../../Docs/Architecture/Output.md#temporal-contract)

## Risks / Trade-offs

- 稳定投影、显示范围或透明前深度被误当成雾的输入 → 用偏移、留边、异尺寸渲染布局和有辨别的折射前后 D32 样点检验实际出图。
- 斜上与斜下、近水平及密雾端出现数值突跳 → 以已知均匀透射和独立数值积分对照，同次 HDR 及 +1 EV 验证一次预曝光。按本格式精度确定比较误差。
- BLEND、屏幕折射与天空可能有不同真实行程 → 交付固定代表距离、几何 alpha 与原透明不确定性，面板展示该近似供创作和 T03 消费。
- 失败或跨 View 混用雾回执 → 用同一静态 Scene 的双 View 开关、一次可达失败及成功恢复核对各自产物和票据。

## Migration Plan

v1 `environment` 下的 HDR 资产字段继续成组读写，可同层加入 `heightFog`。主 View 增加可省略的 `requested.heightFog`。已有文件由缺省保持无雾。只含介质的环境对象和新增字段由更新后的读写器处理。功能回退可选 Off，保存时保留场景介质以供再次启用。随正式程序部署同配置的雾 Shader 包，先完成本工作包独立验收，再将雾后的时域前 HDR 接入 T03。 [v1 文档合同](../../../../Docs/Architecture/Scene.md#asset-persistence) · [持久化增量](specs/scene-document-persistence/spec.md)
