# 初始开发 · 交付索引

[当前迭代](../Iteration.md#current-stage) · [架构目录](../Architecture.md) · [交付范围](../Build.md#backend-support) · [旧编号对照](#legacy)

<a id="current-stage"></a>
**2026-12-14 已封存。** D00–D18 共 19 个阶段、108 项工作包。M4 完成 OpenGL 基线，MV 在同一编辑器接入 Vulkan。封存不代表发布。下表的任务名链接到当时的设计，验收链接到对应 change 的任务与证据。最早的几个工作包共用一个 change。

<a id="coverage"></a>
## 从问题查交付

| 主题 | 初始阶段 | 当前入口 |
|---|---|---|
| 工程、宿主与设备 | [D00](#dev-d00) · [D01](#dev-d01) · [D02](#dev-d02) · [D03](#dev-d03) | [构建](../Build.md) · [RHI](../Architecture/RHI.md#rhi) |
| 编辑器与帧图 | [D04](#dev-d04) · [D05](#dev-d05) · [D06](#dev-d06) | [会话](../Architecture/Scene.md#editor-input) · [图编译](../Architecture/Frame.md#graph-compile) |
| 物理受光与三路径 | [D07](#dev-d07) · [D08](#dev-d08) · [D09](#dev-d09) · [D10](#dev-d10) · [D11](#dev-d11) | [路径差异](../Architecture/Frame.md#paths) · [光照](../Architecture/Shading.md#lighting) |
| 材质、透明和成像 | [D12](#dev-d12) · [D13](#dev-d13) · [D14](#dev-d14) · [D15](#dev-d15) | [材质](../Architecture/Shading.md#materials) · [时域与显示](../Architecture/Output.md#stage-9) |
| 创作、验收与交付 | [D16](#dev-d16) · [D17](#dev-d17) · [D18](#dev-d18) | [用户指南](../../Runtime/Runtime.md) · [测量](../Architecture/Lifetime.md#benchmark) |

<a id="architecture-map"></a>
### 初始覆盖范围

各 T 的“架构章节”指向现行设计。D17 的原始验证表保留当时的条目、判据和结果。其中的 D19 指后来的 [D18](#dev-d18)。

| 原索引 | 交付边界 |
|---|---|
| [5.1 架构单元](../../openspec/changes/archive/2026-12-11-verify-opengl-baseline-conformance/coverage.md#initial-architecture) | <a id="coverage-7-5"></a>按章节查实现。例如 [7.5 同步](../Architecture/RHI.md#barriers)由 [D05-T03](#d05-t03) 的图执行、[D08-T04](#d08-t04) 的 GL 计算与 [D18-T05](#d18-t05) 的 Vulkan 录制共同落实 |
| <a id="profile-map"></a>[5.2 glTF 与渲染范围](../../openspec/changes/archive/2026-12-11-verify-opengl-baseline-conformance/coverage.md#initial-gltf) | [导入](#d06-t02) → [不透明材质](#dev-d12) → [透明链](#dev-d13) → [双后端画质](#d18-t07) |
| <a id="module-map"></a>[5.3 工程位置](../../openspec/changes/archive/2026-12-11-verify-opengl-baseline-conformance/coverage.md#initial-modules) | 对照[当前模块](../Architecture/Runtime.md#modules)、[OpenGL 交付](#d17-t05)和[双后端安装](#d18-t08) |

[早期设计纠偏](../../openspec/changes/archive/2026-10-24-align-static-renderer-design/tasks.md)确定静态场景范围，模型只读，编辑结果写入独立场景。

<a id="dev-d00"></a>
## D00 · 工程起点

离线构建、依赖来源、模型与场景边界。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d00-t01"></a>D00-T01 | [确认重建边界与可用资源清单](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/design.md) | [1.1](../Architecture/Runtime.md#build) | [验收](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/tasks.md) |
| <a id="d00-t02"></a>D00-T02 | [建立 target 级构建与依赖锁定](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/design.md) | [1.1](../Architecture/Runtime.md#build) | [验收](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/tasks.md) |
| <a id="d00-t03"></a>D00-T03 | [确认构建入口与使用说明](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/design.md) | [1.1](../Architecture/Runtime.md#build) | [验收](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/tasks.md) |
| <a id="d00-t04"></a>D00-T04 | [初始化原生 OpenSpec 与文档关联](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/design.md) | [12.3](../Architecture/Lifetime.md#project-docs) | [验收](../../openspec/changes/archive/2026-10-22-establish-d00-baseline/tasks.md) |

<a id="dev-d01"></a>
## D01 · Core 与宿主

窗口、输入、计时和退出次序。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d01-t01"></a>D01-T01 | [落地最小身份、错误与计时机制](../../openspec/changes/archive/2026-10-25-establish-native-gl-host/design.md) | [1.2](../Architecture/Runtime.md#core) | [验收](../../openspec/changes/archive/2026-10-25-establish-native-gl-host/tasks.md) |
| <a id="d01-t02"></a>D01-T02 | [实现 DeviceHost 和原生 GL 启动边界](../../openspec/changes/archive/2026-10-25-establish-native-gl-host/design.md) | [1.5](../Architecture/Runtime.md#platform-start) | [验收](../../openspec/changes/archive/2026-10-25-establish-native-gl-host/tasks.md) |
| <a id="d01-t03"></a>D01-T03 | [实现窗口状态与有序输入快照](../../openspec/changes/archive/2026-11-02-establish-window-input-runtime/design.md) | [2.1](../Architecture/Scene.md#input) | [验收](../../openspec/changes/archive/2026-11-02-establish-window-input-runtime/tasks.md) |
| <a id="d01-t04"></a>D01-T04 | [建立单产品入口及分阶段退出](../../openspec/changes/archive/2026-11-02-establish-window-input-runtime/design.md) | [1.4](../Architecture/Runtime.md#runtime) · [11.5](../Architecture/Lifetime.md#shutdown) | [验收](../../openspec/changes/archive/2026-11-02-establish-window-input-runtime/tasks.md) |

<a id="dev-d02"></a>
## D02 · RHI 公共层

保留 NVRHI 的公共接口，按实际设备能力开放资源与上传。 D01 跨屏验收的[临时豁免](../../openspec/changes/archive/2026-11-02-establish-window-input-runtime/design.md#closeout)在补验后解除。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d02-t01"></a>D02-T01 | [机械移植完整公共接口与来源映射](../../openspec/changes/archive/2026-10-25-establish-rhi-public-contract/design.md) | [7.1](../Architecture/RHI.md#rhi) | [验收](../../openspec/changes/archive/2026-10-25-establish-rhi-public-contract/tasks.md) |
| <a id="d02-t02"></a>D02-T02 | [移植 Common 与 Validation 并定义初始 profile](../../openspec/changes/archive/2026-10-26-establish-rhi-common-validation/design.md) | [7.1](../Architecture/RHI.md#rhi) | [验收](../../openspec/changes/archive/2026-10-26-establish-rhi-common-validation/tasks.md) |
| <a id="d02-t03"></a>D02-T03 | [接入 GL Device、资源对象与基本格式](../../openspec/changes/archive/2026-10-27-establish-opengl-device-resources/design.md) | [1.5](../Architecture/Runtime.md#platform-start) · [7.2](../Architecture/RHI.md#rhi-objects) · [7.3](../Architecture/RHI.md#opengl) | [验收](../../openspec/changes/archive/2026-10-27-establish-opengl-device-resources/tasks.md) |
| <a id="d02-t04"></a>D02-T04 | [实现安全的初始上传与资源释放协议](../../openspec/changes/archive/2026-10-28-establish-opengl-resource-uploads/design.md) | [7.4](../Architecture/RHI.md#uploads) | [验收](../../openspec/changes/archive/2026-10-28-establish-opengl-resource-uploads/tasks.md) |
| <a id="d02-t05"></a>D02-T05 | [建立真实资源与设备能力一致性用例](../../openspec/changes/archive/2026-10-29-establish-opengl-resource-conformance/design.md) | [7.7](../Architecture/RHI.md#capabilities) · [12.1](../Architecture/Lifetime.md#tests) | [验收](../../openspec/changes/archive/2026-10-29-establish-opengl-resource-conformance/tasks.md) |

<a id="baseline-review"></a>[首次全仓审查与 CPU 边界整改](../../openspec/changes/archive/2026-11-03-fix-validation-cpu-boundaries/tasks.md#review-loop-closeout)在 D02 之后独立归档。

<a id="dev-d03"></a>
## D03 · Shader 与绘制

由统一接口生成程序包，完成原生 Draw、查询和读回。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d03-t01"></a>D03-T01 | [实现权威 Shader 接口与编译步骤](../../openspec/changes/archive/2026-11-05-establish-shader-interface-build/design.md) | [1.3](../Architecture/Runtime.md#shader-build) · [8.1](../Architecture/Shading.md#shader-runtime) | [验收](../../openspec/changes/archive/2026-11-05-establish-shader-interface-build/tasks.md#final-verification) |
| <a id="d03-t02"></a>D03-T02 | [实现 GL Shader、绑定与 Pipeline lowering](../../openspec/changes/archive/2026-11-06-establish-opengl-shader-pipelines/design.md) | [1.3](../Architecture/Runtime.md#shader-build) · [7.2](../Architecture/RHI.md#rhi-objects) · [7.3](../Architecture/RHI.md#opengl) | [验收](../../openspec/changes/archive/2026-11-06-establish-opengl-shader-pipelines/tasks.md#final-verification) · [绑定范围修正](../../openspec/changes/archive/2026-11-08-fix-opengl-binding-buffer-ranges/tasks.md#final-verification) |
| <a id="d03-t03"></a>D03-T03 | [实现单即时列表与基础 Draw 状态](../../openspec/changes/archive/2026-11-07-establish-opengl-immediate-draw/design.md) | [7.3](../Architecture/RHI.md#opengl) · [7.6](../Architecture/RHI.md#command-execution) | [验收](../../openspec/changes/archive/2026-11-07-establish-opengl-immediate-draw/tasks.md#final-verification) |
| <a id="d03-t04"></a>D03-T04 | [实现提交票据、在途引用与完成回收](../../openspec/changes/archive/2026-11-08-establish-opengl-submission-retirement/design.md) | [11.1](../Architecture/Lifetime.md#retirement) | [验收](../../openspec/changes/archive/2026-11-08-establish-opengl-submission-retirement/tasks.md#final-verification) |
| <a id="d03-t05"></a>D03-T05 | [形成首个稳定原生绘制门槛](../../openspec/changes/archive/2026-11-08-establish-opengl-native-draw-gate/design.md) | [12.1](../Architecture/Lifetime.md#tests) | [验收](../../openspec/changes/archive/2026-11-08-establish-opengl-native-draw-gate/tasks.md#final-verification) · [绑定范围修正](../../openspec/changes/archive/2026-11-08-fix-opengl-binding-buffer-ranges/tasks.md#final-verification) |

<a id="dev-d04"></a>
## D04 · 编辑器与呈现

输入、UI、帧槽和窗口提交共用同一 Runtime。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d04-t01"></a>D04-T01 | [建立 EditorSession、面板和输入路由](../../openspec/changes/archive/2026-11-10-establish-editor-session-input/design.md) | [1.4](../Architecture/Runtime.md#runtime) · [2.1](../Architecture/Scene.md#input) · [2.2](../Architecture/Scene.md#editor-input) | [验收](../../openspec/changes/archive/2026-11-10-establish-editor-session-input/tasks.md#final-verification) |
| <a id="d04-t02"></a>D04-T02 | [实现 ImGui 公共 RHI 绘制与纹理协议](../../openspec/changes/archive/2026-11-10-establish-imgui-rhi-renderer/design.md) | [10.2](../Architecture/Output.md#imgui-renderer) | [验收](../../openspec/changes/archive/2026-11-10-establish-imgui-rhi-renderer/tasks.md#final-verification) |
| <a id="d04-t03"></a>D04-T03 | [接入 PresentColor 和正确窗口提交](../../openspec/changes/archive/2026-11-11-establish-opengl-window-presentation/design.md) | [10.3](../Architecture/Output.md#present) | [验收](../../openspec/changes/archive/2026-11-11-establish-opengl-window-presentation/tasks.md#final-verification) |
| <a id="d04-t04"></a>D04-T04 | [接入有界 FrameSlot 与最小视口资源身份](../../openspec/changes/archive/2026-11-11-establish-frame-slots-and-viewport-output/design.md) | [1.2](../Architecture/Runtime.md#core) · [5.1](../Architecture/Frame.md#frame-state) | [验收](../../openspec/changes/archive/2026-11-11-establish-frame-slots-and-viewport-output/tasks.md#final-verification) |
| <a id="d04-t05"></a>D04-T05 | [建立领域编辑命令与渲染配置请求边界](../../openspec/changes/archive/2026-11-12-establish-editor-commands-and-render-requests/design.md) | [2.2](../Architecture/Scene.md#editor-input) · [2.3](../Architecture/Scene.md#edits) | [验收](../../openspec/changes/archive/2026-11-12-establish-editor-commands-and-render-requests/tasks.md#final-verification) |

<a id="dev-d05"></a>
## D05 · RenderGraph · M0

全帧经图执行。编译失败可保留安全 UI，失败的场景不推进历史。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d05-t01"></a>D05-T01 | [实现图资源、版本与 Pass 权限](../../openspec/changes/archive/2026-11-13-establish-render-graph-contract/design.md) | [6.2](../Architecture/Frame.md#graph) | [验收](../../openspec/changes/archive/2026-11-13-establish-render-graph-contract/tasks.md#final-verification) |
| <a id="d05-t02"></a>D05-T02 | [实现依赖编译、活性裁剪与确定顺序](../../openspec/changes/archive/2026-11-14-compile-render-graph-plan/design.md) | [6.3](../Architecture/Frame.md#graph-compile) | [验收](../../openspec/changes/archive/2026-11-14-compile-render-graph-plan/tasks.md#final-verification) |
| <a id="d05-t03"></a>D05-T03 | [实现图执行、首次使用分配与单一同步](../../openspec/changes/archive/2026-11-15-execute-render-graph-plan/design.md) | [6.4](../Architecture/Frame.md#graph-resources) · [7.5](../Architecture/RHI.md#barriers) | [验收](../../openspec/changes/archive/2026-11-15-execute-render-graph-plan/tasks.md#final-verification) |
| <a id="d05-t04"></a>D05-T04 | [将 UI、窗口和本帧纹理绑定接入图](../../openspec/changes/archive/2026-11-15-integrate-editor-frame-graph/design.md) | [6.2](../Architecture/Frame.md#graph) · [10.1](../Architecture/Output.md#editor-output) · [10.2](../Architecture/Output.md#imgui-renderer) | [验收](../../openspec/changes/archive/2026-11-15-integrate-editor-frame-graph/tasks.md#final-verification) |
| <a id="d05-t05"></a>D05-T05 | [实现图失败、UI fallback 与帧取消](../../openspec/changes/archive/2026-11-15-handle-frame-graph-failures/design.md) | [11.2](../Architecture/Lifetime.md#history-commit) · [11.5](../Architecture/Lifetime.md#shutdown) | [验收](../../openspec/changes/archive/2026-11-15-handle-frame-graph-failures/tasks.md#final-verification) |

<a id="dev-d06"></a>
## D06 · 资产与场景

只读模型、可编辑 JSON、场景准备和 GPU 驻留打通。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d06-t01"></a>D06-T01 | [建立不可变资产、请求与版本发布](../../openspec/changes/archive/2026-11-15-publish-versioned-cpu-assets/design.md) | [1.2](../Architecture/Runtime.md#core) · [3.1](../Architecture/Scene.md#asset-types) · [3.3](../Architecture/Scene.md#asset-images) | [验收](../../openspec/changes/archive/2026-11-15-publish-versioned-cpu-assets/tasks.md#final-verification) |
| <a id="d06-t02"></a>D06-T02 | [实现标准 glTF 模型解码与校验](../../openspec/changes/archive/2026-11-16-import-static-gltf-models/design.md) | [3.2](../Architecture/Scene.md#asset-import) · [3.3](../Architecture/Scene.md#asset-images) | [验收](../../openspec/changes/archive/2026-11-16-import-static-gltf-models/tasks.md#final-verification) |
| <a id="d06-t03"></a>D06-T03 | [实现 Scene 实例、变换与 JSON 场景读写](../../openspec/changes/archive/2026-11-16-add-static-scene-documents/design.md) | [3.4](../Architecture/Scene.md#asset-persistence) · [4.1](../Architecture/Scene.md#scene) · [4.2](../Architecture/Scene.md#static-content) | [验收](../../openspec/changes/archive/2026-11-16-add-static-scene-documents/tasks.md#final-verification) |
| <a id="d06-t04"></a>D06-T04 | [提取 SceneFrame 并准备相机与可见集](../../openspec/changes/archive/2026-11-16-prepare-static-scene-views/design.md) | [4.3](../Architecture/Scene.md#camera) · [5.1](../Architecture/Frame.md#frame-state) · [5.2](../Architecture/Frame.md#prepare) · [5.3](../Architecture/Frame.md#view-preparation) | [验收](../../openspec/changes/archive/2026-11-16-prepare-static-scene-views/tasks.md#final-verification) |
| <a id="d06-t05"></a>D06-T05 | [建立几何/纹理驻留和首个 Forward 子图](../../openspec/changes/archive/2026-11-16-render-static-scenes-forward/design.md) | [5.5](../Architecture/Frame.md#gpu-residency) · [6.1](../Architecture/Frame.md#paths) · [8.2](../Architecture/Shading.md#geometry) | [验收](../../openspec/changes/archive/2026-11-16-render-static-scenes-forward/tasks.md#final-verification) |
| <a id="d06-t06"></a>D06-T06 | [接入最小可用场景编辑与相机导航](../../openspec/changes/archive/2026-11-17-edit-static-scenes/design.md) | [2.1](../Architecture/Scene.md#input) · [2.2](../Architecture/Scene.md#editor-input) · [2.3](../Architecture/Scene.md#edits) · [2.4](../Architecture/Scene.md#viewport-input) · [4.1](../Architecture/Scene.md#scene) · [4.2](../Architecture/Scene.md#static-content) | [验收](../../openspec/changes/archive/2026-11-17-edit-static-scenes/tasks.md#final-verification) |
| <a id="d06-t07"></a>D06-T07 | [建立静态资产到窗口的集成门槛](../../openspec/changes/archive/2026-11-17-verify-static-asset-to-window/design.md) | [12.1](../Architecture/Lifetime.md#tests) · [12.4](../Architecture/Lifetime.md#feature-closure) | [验收](../../openspec/changes/archive/2026-11-17-verify-static-asset-to-window/tasks.md#final-verification) |

<a id="dev-d07"></a>
## D07 · 物理 Forward · M1

物理相机、直接光、环境和显示使用统一工作域。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d07-t01"></a>D07-T01 | [完成共享核心表面与 BRDF](../../openspec/changes/archive/2026-11-17-add-core-surface-brdf/design.md) | [4.4](../Architecture/Scene.md#physical-inputs) · [8.1](../Architecture/Shading.md#shader-runtime) · [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-17-add-core-surface-brdf/tasks.md#final-verification) |
| <a id="d07-t02"></a>D07-T02 | [实现物理相机与预曝光输入](../../openspec/changes/archive/2026-11-17-add-physical-camera-exposure/design.md) | [4.3](../Architecture/Scene.md#camera) · [4.4](../Architecture/Scene.md#physical-inputs) | [验收](../../openspec/changes/archive/2026-11-17-add-physical-camera-exposure/tasks.md#final-verification) |
| <a id="d07-t03"></a>D07-T03 | [实现统一物理灯列表与 Forward 直接光](../../openspec/changes/archive/2026-11-18-add-forward-direct-lighting/design.md) | [4.4](../Architecture/Scene.md#physical-inputs) · [5.4](../Architecture/Frame.md#light-preparation) · [8.6](../Architecture/Shading.md#lighting) · [8.7](../Architecture/Shading.md#opaque-shading) | [验收](../../openspec/changes/archive/2026-11-18-add-forward-direct-lighting/tasks.md#final-verification) |
| <a id="d07-t04"></a>D07-T04 | [完成环境准备、DFG 与 IBL](../../openspec/changes/archive/2026-11-18-add-forward-environment-lighting/design.md) | [3.3](../Architecture/Scene.md#asset-images) · [8.6](../Architecture/Shading.md#lighting) | [验收](../../openspec/changes/archive/2026-11-18-add-forward-environment-lighting/tasks.md#final-verification) |
| <a id="d07-t05"></a>D07-T05 | [接入固定显示 profile 与基础 FXAA](../../openspec/changes/archive/2026-11-19-add-forward-display-profile/design.md) | [9.4](../Architecture/Output.md#display-output) | [验收](../../openspec/changes/archive/2026-11-19-add-forward-display-profile/tasks.md#final-verification) |
| <a id="d07-t06"></a>D07-T06 | [开放核心物理编辑并建立参考场景](../../openspec/changes/archive/2026-11-19-add-physical-scene-authoring/design.md) | [12.2](../Architecture/Lifetime.md#benchmark) | [验收](../../openspec/changes/archive/2026-11-19-add-physical-scene-authoring/tasks.md#final-verification) |

<a id="dev-d08"></a>
## D08 · 执行与资源预算

增量准备、批处理、上传、池与热重载具有真实消费者。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d08-t01"></a>D08-T01 | [完成增量 SceneFrame 与多 View 工作集](../../openspec/changes/archive/2026-11-19-prepare-incremental-scene-views/design.md) | [5.1](../Architecture/Frame.md#frame-state) · [5.2](../Architecture/Frame.md#prepare) · [5.3](../Architecture/Frame.md#view-preparation) | [验收](../../openspec/changes/archive/2026-11-19-prepare-incremental-scene-views/tasks.md#final-verification) |
| <a id="d08-t02"></a>D08-T02 | [完成版本化驻留与安全高效上传](../../openspec/changes/archive/2026-11-20-complete-versioned-gpu-residency/design.md) | [5.5](../Architecture/Frame.md#gpu-residency) · [7.4](../Architecture/RHI.md#uploads) · [11.1](../Architecture/Lifetime.md#retirement) | [验收](../../openspec/changes/archive/2026-11-20-complete-versioned-gpu-residency/tasks.md#final-verification) |
| <a id="d08-t03"></a>D08-T03 | [完成 Draw 排序、实例与间接批次](../../openspec/changes/archive/2026-11-20-complete-draw-batching/design.md) | [5.6](../Architecture/Frame.md#draws) · [7.6](../Architecture/RHI.md#command-execution) | [验收](../../openspec/changes/archive/2026-11-20-complete-draw-batching/tasks.md#final-verification) |
| <a id="d08-t04"></a>D08-T04 | [实现 compute 与多消费域同步一致性](../../openspec/changes/archive/2026-11-21-enable-opengl-compute-synchronization/design.md) | [7.5](../Architecture/RHI.md#barriers) · [7.6](../Architecture/RHI.md#command-execution) · [7.7](../Architecture/RHI.md#capabilities) | [验收](../../openspec/changes/archive/2026-11-21-enable-opengl-compute-synchronization/tasks.md#final-verification) |
| <a id="d08-t05"></a>D08-T05 | [完成传输、staging 与非阻塞 queries](../../openspec/changes/archive/2026-11-22-complete-opengl-transfer-queries/design.md) | [11.3](../Architecture/Lifetime.md#readbacks) | [验收](../../openspec/changes/archive/2026-11-22-complete-opengl-transfer-queries/tasks.md#final-verification) |
| <a id="d08-t06"></a>D08-T06 | [完成图资源池、跨帧导入与预算](../../openspec/changes/archive/2026-11-23-complete-render-graph-resource-pooling/design.md) | [6.3](../Architecture/Frame.md#graph-compile) · [6.4](../Architecture/Frame.md#graph-resources) | [验收](../../openspec/changes/archive/2026-11-23-complete-render-graph-resource-pooling/tasks.md#final-verification) |
| <a id="d08-t07"></a>D08-T07 | [实现有限变体、完整代热重载与准备预算](../../openspec/changes/archive/2026-11-23-complete-shader-variant-hot-reload/design.md) | [1.2](../Architecture/Runtime.md#core) · [1.3](../Architecture/Runtime.md#shader-build) · [5.7](../Architecture/Frame.md#plan-readiness) · [8.1](../Architecture/Shading.md#shader-runtime) | [验收](../../openspec/changes/archive/2026-11-23-complete-shader-variant-hot-reload/tasks.md#final-verification) |
| <a id="d08-t08"></a>D08-T08 | [验证扩展执行链和空闲成本](../../openspec/changes/archive/2026-11-23-verify-execution-chain-and-idle-cost/design.md) | [11.4](../Architecture/Lifetime.md#diagnostics) | [验收](../../openspec/changes/archive/2026-11-23-verify-execution-chain-and-idle-cost/tasks.md#final-verification) |

<a id="dev-d09"></a>
## D09 · 阴影

方向光级联、聚光灯和点光源共用 Hard / PCF 可见性。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d09-t01"></a>D09-T01 | [实现阴影计划、分配与缓存失效](../../openspec/changes/archive/2026-11-24-prepare-shadow-plans/design.md) | [5.4](../Architecture/Frame.md#light-preparation) · [8.3](../Architecture/Shading.md#shadows) | [验收](../../openspec/changes/archive/2026-11-24-prepare-shadow-plans/tasks.md#final-verification) |
| <a id="d09-t02"></a>D09-T02 | [实现稳定方向光 CSM](../../openspec/changes/archive/2026-11-24-add-stable-directional-csm/design.md) | [8.3](../Architecture/Shading.md#shadows) | [验收](../../openspec/changes/archive/2026-11-24-add-stable-directional-csm/tasks.md#final-verification) |
| <a id="d09-t03"></a>D09-T03 | [实现 spot 与 point shadow](../../openspec/changes/archive/2026-11-24-add-spot-point-shadows/design.md) | [8.3](../Architecture/Shading.md#shadows) | [验收](../../openspec/changes/archive/2026-11-24-add-spot-point-shadows/tasks.md#final-verification) |
| <a id="d09-t04"></a>D09-T04 | [接入 Hard/PCF 与统一光照查询](../../openspec/changes/archive/2026-11-25-add-hard-pcf-shadow-visibility/design.md) | [8.3](../Architecture/Shading.md#shadows) | [验收](../../openspec/changes/archive/2026-11-25-add-hard-pcf-shadow-visibility/tasks.md#final-verification) |
| <a id="d09-t05"></a>D09-T05 | [建立阴影回归与资源压力门槛](../../openspec/changes/archive/2026-11-25-verify-shadow-regressions-and-resource-pressure/design.md) | [12.1](../Architecture/Lifetime.md#tests) | [验收](../../openspec/changes/archive/2026-11-25-verify-shadow-regressions-and-resource-pressure/tasks.md#final-verification) |

<a id="dev-d10"></a>
## D10 · Forward+

CPU Froxel 筛选有限局部灯，溢出时恢复完整查询。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d10-t01"></a>D10-T01 | [实现有限视域 Froxel 结构与 CPU 分箱](../../openspec/changes/archive/2026-11-25-prepare-cpu-froxel-light-lists/design.md) | [5.3](../Architecture/Frame.md#view-preparation) · [5.4](../Architecture/Frame.md#light-preparation) | [验收](../../openspec/changes/archive/2026-11-25-prepare-cpu-froxel-light-lists/tasks.md#final-verification) |
| <a id="d10-t02"></a>D10-T02 | [实现溢出退路与图内上传](../../openspec/changes/archive/2026-11-25-add-froxel-overflow-and-graph-uploads/design.md) | [7.4](../Architecture/RHI.md#uploads) | [验收](../../openspec/changes/archive/2026-11-25-add-froxel-overflow-and-graph-uploads/tasks.md#final-verification) |
| <a id="d10-t03"></a>D10-T03 | [实现 Forward+ 子图与计划准备](../../openspec/changes/archive/2026-11-26-add-forward-plus-opaque-path/design.md) | [6.1](../Architecture/Frame.md#paths) · [8.6](../Architecture/Shading.md#lighting) · [8.7](../Architecture/Shading.md#opaque-shading) | [验收](../../openspec/changes/archive/2026-11-26-add-forward-plus-opaque-path/tasks.md#final-verification) |
| <a id="d10-t04"></a>D10-T04 | [实现双路径原子切换与正确历史失效](../../openspec/changes/archive/2026-11-26-switch-opaque-paths-atomically/design.md) | [5.7](../Architecture/Frame.md#plan-readiness) | [验收](../../openspec/changes/archive/2026-11-26-switch-opaque-paths-atomically/tasks.md#final-verification) |
| <a id="d10-t05"></a>D10-T05 | [验证 HDR 等价与多灯成本](../../openspec/changes/archive/2026-11-26-verify-forward-plus-hdr-and-lighting-cost/design.md) | [12.2](../Architecture/Lifetime.md#benchmark) | [验收](../../openspec/changes/archive/2026-11-26-verify-forward-plus-hdr-and-lighting-cost/tasks.md#final-verification) |

<a id="dev-d11"></a>
## D11 · Deferred · M2

核心 GBuffer 与前向扩展共享深度，三路径可切换。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d11-t01"></a>D11-T01 | [实现固定核心 GBuffer 编解码](../../openspec/changes/archive/2026-11-26-implement-core-gbuffer-codec/design.md) | [8.2](../Architecture/Shading.md#geometry) | [验收](../../openspec/changes/archive/2026-11-26-implement-core-gbuffer-codec/tasks.md#final-verification) |
| <a id="d11-t02"></a>D11-T02 | [实现 SurfaceAux 与 ForwardExtension 路由](../../openspec/changes/archive/2026-11-26-add-deferred-surface-routing/design.md) | [5.6](../Architecture/Frame.md#draws) · [8.2](../Architecture/Shading.md#geometry) | [验收](../../openspec/changes/archive/2026-11-26-add-deferred-surface-routing/tasks.md#final-verification) |
| <a id="d11-t03"></a>D11-T03 | [实现共享 DeferredLighting 与子图](../../openspec/changes/archive/2026-11-27-add-deferred-lighting-subgraph/design.md) | [6.1](../Architecture/Frame.md#paths) · [8.6](../Architecture/Shading.md#lighting) · [8.7](../Architecture/Shading.md#opaque-shading) | [验收](../../openspec/changes/archive/2026-11-27-add-deferred-lighting-subgraph/tasks.md#final-verification) |
| <a id="d11-t04"></a>D11-T04 | [完成三路径配置兼容与事务切换](../../openspec/changes/archive/2026-11-27-enable-deferred-path-switching/design.md) | [5.7](../Architecture/Frame.md#plan-readiness) | [验收](../../openspec/changes/archive/2026-11-27-enable-deferred-path-switching/tasks.md#final-verification) |
| <a id="d11-t05"></a>D11-T05 | [建立三路径等价与可视化门槛](../../openspec/changes/archive/2026-11-27-establish-three-path-equivalence-and-previews/design.md) | [10.1](../Architecture/Output.md#editor-output) | [验收](../../openspec/changes/archive/2026-11-27-establish-three-path-equivalence-and-previews/tasks.md#final-verification) |

<a id="dev-d12"></a>
## D12 · 不透明扩展

静态 glTF 材质扩展贯通直接光、IBL 和表面路由。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d12-t01"></a>D12-T01 | [实现 IOR 与 specular profile](../../openspec/changes/archive/2026-11-28-add-ior-specular-material-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-28-add-ior-specular-material-profile/tasks.md#final-verification) |
| <a id="d12-t02"></a>D12-T02 | [实现 clearcoat 叠层 profile](../../openspec/changes/archive/2026-11-28-add-clearcoat-material-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-28-add-clearcoat-material-profile/tasks.md#final-verification) |
| <a id="d12-t03"></a>D12-T03 | [实现 sheen 与配套环境响应](../../openspec/changes/archive/2026-11-28-add-sheen-material-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-28-add-sheen-material-profile/tasks.md#final-verification) |
| <a id="d12-t04"></a>D12-T04 | [实现 anisotropy 与方向语义](../../openspec/changes/archive/2026-11-28-add-anisotropy-material-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-28-add-anisotropy-material-profile/tasks.md#final-verification) |
| <a id="d12-t05"></a>D12-T05 | [实现 iridescence 薄膜 profile](../../openspec/changes/archive/2026-11-29-add-iridescence-material-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-29-add-iridescence-material-profile/tasks.md#final-verification) |
| <a id="d12-t06"></a>D12-T06 | [完成扩展组合与能力回归](../../openspec/changes/archive/2026-11-29-verify-opaque-material-combinations/design.md) | [3.2](../Architecture/Scene.md#asset-import) · [8.5](../Architecture/Shading.md#materials) · [12.4](../Architecture/Lifetime.md#feature-closure) | [验收](../../openspec/changes/archive/2026-11-29-verify-opaque-material-combinations/tasks.md#final-verification) |

<a id="dev-d13"></a>
## D13 · 透明与透射

<a id="d13-exit"></a>三路径共用折射背景、介质吸收、色散与排序混合。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d13-t01"></a>D13-T01 | [实现稳定排序 alpha blend](../../openspec/changes/archive/2026-11-29-add-sorted-alpha-blend/design.md) | [5.6](../Architecture/Frame.md#draws) · [8.8](../Architecture/Shading.md#transparency) | [验收](../../openspec/changes/archive/2026-11-29-add-sorted-alpha-blend/tasks.md#final-verification) |
| <a id="d13-t02"></a>D13-T02 | [建立天空与折射背景 mip](../../openspec/changes/archive/2026-11-29-add-refraction-background-mips/design.md) | [8.8](../Architecture/Shading.md#transparency) | [验收](../../openspec/changes/archive/2026-11-29-add-refraction-background-mips/tasks.md#final-verification) |
| <a id="d13-t03"></a>D13-T03 | [实现 transmission 与折射路由](../../openspec/changes/archive/2026-11-30-add-transmission-refraction/design.md) | [8.8](../Architecture/Shading.md#transparency) | [验收](../../openspec/changes/archive/2026-11-30-add-transmission-refraction/tasks.md#final-verification) |
| <a id="d13-t04"></a>D13-T04 | [实现 volume 吸收与厚度](../../openspec/changes/archive/2026-11-30-add-volume-absorption/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-30-add-volume-absorption/tasks.md#final-verification) |
| <a id="d13-t05"></a>D13-T05 | [实现 dispersion 的有限质量 profile](../../openspec/changes/archive/2026-11-30-add-dispersion-profile/design.md) | [8.5](../Architecture/Shading.md#materials) | [验收](../../openspec/changes/archive/2026-11-30-add-dispersion-profile/tasks.md#final-verification) |
| <a id="d13-t06"></a>D13-T06 | [整合静态透明链与跨路径回归](../../openspec/changes/archive/2026-12-01-integrate-static-transparency/design.md) | [3.2](../Architecture/Scene.md#asset-import) · [8.5](../Architecture/Shading.md#materials) · [8.8](../Architecture/Shading.md#transparency) | [验收](../../openspec/changes/archive/2026-12-01-integrate-static-transparency/tasks.md#final-verification) |

<a id="dev-d14"></a>
## D14 · 屏幕效果

<a id="d14-exit"></a>SAO、接触阴影与 SSR 使用匹配表面，失效时有明确退路。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d14-t01"></a>D14-T01 | [建立深度层级和共同屏幕输入](../../openspec/changes/archive/2026-12-02-prepare-screen-space-inputs/design.md) | [8.4](../Architecture/Shading.md#surface-effects) | [验收](../../openspec/changes/archive/2026-12-02-prepare-screen-space-inputs/tasks.md#final-verification) |
| <a id="d14-t02"></a>D14-T02 | [实现 Filament 式 SAO 与过滤](../../openspec/changes/archive/2026-12-02-add-screen-space-ambient-occlusion/design.md) | [8.4](../Architecture/Shading.md#surface-effects) | [验收](../../openspec/changes/archive/2026-12-02-add-screen-space-ambient-occlusion/tasks.md#final-verification) |
| <a id="d14-t03"></a>D14-T03 | [实现屏幕接触阴影](../../openspec/changes/archive/2026-12-03-add-screen-space-contact-shadows/design.md) | [8.4](../Architecture/Shading.md#surface-effects) | [验收](../../openspec/changes/archive/2026-12-03-add-screen-space-contact-shadows/tasks.md#final-verification) |
| <a id="d14-t04"></a>D14-T04 | [实现前帧辐亮度 SSR 基线](../../openspec/changes/archive/2026-12-03-add-screen-space-reflections/design.md) | [4.2](../Architecture/Scene.md#static-content) · [6.4](../Architecture/Frame.md#graph-resources) · [8.4](../Architecture/Shading.md#surface-effects) · [9.1](../Architecture/Output.md#temporal-contract) · [11.2](../Architecture/Lifetime.md#history-commit) | [验收](../../openspec/changes/archive/2026-12-03-add-screen-space-reflections/tasks.md#final-verification) |
| <a id="d14-t05"></a>D14-T05 | [完成屏幕效果跨路径与压力验证](../../openspec/changes/archive/2026-12-03-verify-screen-space-effects-across-paths/design.md) | [12.1](../Architecture/Lifetime.md#tests) | [验收](../../openspec/changes/archive/2026-12-03-verify-screen-space-effects-across-paths/tasks.md#final-verification) |

<a id="dev-d15"></a>
## D15 · 时域与显示 · M3

<a id="d15-exit"></a>None、FXAA 和 1:1 HDR TAA 与镜头、显示链完成联合验收。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d15-t01"></a>D15-T01 | [完善 HDR 历史准入与失效协议](../../openspec/changes/archive/2026-12-03-prepare-hdr-temporal-history/design.md) | [9.1](../Architecture/Output.md#temporal-contract) · [11.2](../Architecture/Lifetime.md#history-commit) | [验收](../../openspec/changes/archive/2026-12-03-prepare-hdr-temporal-history/tasks.md#final-verification) |
| <a id="d15-t02"></a>D15-T02 | [实现 TAA 前高度雾合成](../../openspec/changes/archive/2026-12-04-add-pre-taa-height-fog/design.md) | [9.1](../Architecture/Output.md#temporal-contract) | [验收](../../openspec/changes/archive/2026-12-04-add-pre-taa-height-fog/tasks.md#final-verification) |
| <a id="d15-t03"></a>D15-T03 | [实现 HDR TAA 重投影与累积](../../openspec/changes/archive/2026-12-04-add-hdr-taa/design.md) | [9.1](../Architecture/Output.md#temporal-contract) · [9.2](../Architecture/Output.md#taa) | [验收](../../openspec/changes/archive/2026-12-04-add-hdr-taa/tasks.md#final-verification) |
| <a id="d15-t04"></a>D15-T04 | [实现物理景深 DoF](../../openspec/changes/archive/2026-12-06-add-physical-depth-of-field/design.md) | [4.3](../Architecture/Scene.md#camera) · [9.3](../Architecture/Output.md#lens-effects) | [验收](../../openspec/changes/archive/2026-12-06-add-physical-depth-of-field/tasks.md#final-verification) |
| <a id="d15-t05"></a>D15-T05 | [实现 HDR Bloom 与亮度语义](../../openspec/changes/archive/2026-12-06-add-hdr-bloom/design.md) | [9.3](../Architecture/Output.md#lens-effects) | [验收](../../openspec/changes/archive/2026-12-06-add-hdr-bloom/tasks.md#final-verification) |
| <a id="d15-t06"></a>D15-T06 | [完善 ColorGrading、输出与 AA 兼容](../../openspec/changes/archive/2026-12-06-complete-color-grading-and-display-output/design.md) | [5.7](../Architecture/Frame.md#plan-readiness) · [9.4](../Architecture/Output.md#display-output) | [验收](../../openspec/changes/archive/2026-12-06-complete-color-grading-and-display-output/tasks.md#final-verification) |
| <a id="d15-t07"></a>D15-T07 | [建立时域序列、镜头和颜色门槛](../../openspec/changes/archive/2026-12-06-verify-temporal-lens-and-display-pipeline/design.md) | [9.2](../Architecture/Output.md#taa) | [验收](../../openspec/changes/archive/2026-12-06-verify-temporal-lens-and-display-pipeline/tasks.md#final-verification) |

<a id="dev-d16"></a>
## D16 · 编辑闭环

<a id="d16-exit"></a>重导入、保存重开、拾取、截图及在途关闭通过验收。

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d16-t01"></a>D16-T01 | [完成资产浏览、重导入与卸载](../../openspec/changes/archive/2026-12-07-complete-editor-asset-lifecycle/design.md) | [3.1](../Architecture/Scene.md#asset-types) · [3.4](../Architecture/Scene.md#asset-persistence) · [5.5](../Architecture/Frame.md#gpu-residency) | [验收](../../openspec/changes/archive/2026-12-07-complete-editor-asset-lifecycle/tasks.md#final-verification) |
| <a id="d16-t02"></a>D16-T02 | [完善 JSON 场景持久化与工作区恢复](../../openspec/changes/archive/2026-12-07-complete-scene-persistence-and-workspace-restore/design.md) | [2.3](../Architecture/Scene.md#edits) · [3.4](../Architecture/Scene.md#asset-persistence) · [12.3](../Architecture/Lifetime.md#project-docs) | [验收](../../openspec/changes/archive/2026-12-07-complete-scene-persistence-and-workspace-restore/tasks.md) |
| <a id="d16-t03"></a>D16-T03 | [完成 Gizmo、编辑叠加和选择显示](../../openspec/changes/archive/2026-12-07-complete-viewport-gizmo-and-editor-overlays/design.md) | [2.4](../Architecture/Scene.md#viewport-input) · [4.1](../Architecture/Scene.md#scene) · [10.1](../Architecture/Output.md#editor-output) | [验收](../../openspec/changes/archive/2026-12-07-complete-viewport-gizmo-and-editor-overlays/tasks.md) |
| <a id="d16-t04"></a>D16-T04 | [完成异步 GPU 拾取与失效防护](../../openspec/changes/archive/2026-12-09-complete-async-gpu-picking/design.md) | [2.4](../Architecture/Scene.md#viewport-input) · [8.2](../Architecture/Shading.md#geometry) · [11.3](../Architecture/Lifetime.md#readbacks) | [验收](../../openspec/changes/archive/2026-12-09-complete-async-gpu-picking/tasks.md) |
| <a id="d16-t05"></a>D16-T05 | [完成截图、query 与非阻塞结果消费](../../openspec/changes/archive/2026-12-10-complete-screenshots-and-async-readbacks/design.md) | [11.3](../Architecture/Lifetime.md#readbacks) | [验收](../../openspec/changes/archive/2026-12-10-complete-screenshots-and-async-readbacks/tasks.md) |
| <a id="d16-t06"></a>D16-T06 | [完成模块化诊断与调试面板](../../openspec/changes/archive/2026-12-10-complete-editor-diagnostics-and-debug-panels/design.md) | [11.4](../Architecture/Lifetime.md#diagnostics) | [验收](../../openspec/changes/archive/2026-12-10-complete-editor-diagnostics-and-debug-panels/tasks.md) |
| <a id="d16-t07"></a>D16-T07 | [验证编辑全流程与关闭完整性](../../openspec/changes/archive/2026-12-11-verify-editor-workflow-and-shutdown/design.md) | [11.5](../Architecture/Lifetime.md#shutdown) · [12.4](../Architecture/Lifetime.md#feature-closure) | [验收](../../openspec/changes/archive/2026-12-11-verify-editor-workflow-and-shutdown/tasks.md) |

<a id="dev-d17"></a>
## D17 · OpenGL 交付 · M4

<a id="d17-exit"></a>2026-12-12 完成可重建运行包、画质基准与压力验证。 [M4 出口](../../openspec/changes/archive/2026-12-12-deliver-rebuildable-opengl-runtime/tasks.md#m4-exit) · [OpenGL 复测配方](../Performance/OpenGLQualityCostBaseline.md#replay)

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d17-t01"></a>D17-T01 | [审计全模块合同与 native conformance](../../openspec/changes/archive/2026-12-11-verify-opengl-baseline-conformance/design.md) | [7.7](../Architecture/RHI.md#capabilities) · [12.1](../Architecture/Lifetime.md#tests) · [12.4](../Architecture/Lifetime.md#feature-closure) | [验收](../../openspec/changes/archive/2026-12-11-verify-opengl-baseline-conformance/tasks.md) |
| <a id="d17-t02"></a>D17-T02 | [完成同一 Runtime 的性能采样流程](../../openspec/changes/archive/2026-12-11-complete-runtime-performance-sampling/design.md) | [11.4](../Architecture/Lifetime.md#diagnostics) · [12.2](../Architecture/Lifetime.md#benchmark) | [验收](../../openspec/changes/archive/2026-12-11-complete-runtime-performance-sampling/tasks.md) |
| <a id="d17-t03"></a>D17-T03 | [建立画质/成本基准和有依据优化](../../openspec/changes/archive/2026-12-12-establish-opengl-quality-cost-baseline/design.md) | [12.2](../Architecture/Lifetime.md#benchmark) | [验收](../../openspec/changes/archive/2026-12-12-establish-opengl-quality-cost-baseline/tasks.md) · [精度修正](../../openspec/changes/archive/2026-12-12-correct-deferred-hdr-precision/tasks.md#archive-closeout) |
| <a id="d17-t04"></a>D17-T04 | [完成连续运行与资源压力验收](../../openspec/changes/archive/2026-12-12-verify-opengl-soak-and-resource-pressure/design.md) | [11.1](../Architecture/Lifetime.md#retirement) | [验收](../../openspec/changes/archive/2026-12-12-verify-opengl-soak-and-resource-pressure/tasks.md) |
| <a id="d17-t05"></a>D17-T05 | [完成可重建运行包与用户入口](../../openspec/changes/archive/2026-12-12-deliver-rebuildable-opengl-runtime/design.md) | [1.1](../Architecture/Runtime.md#build) · [1.4](../Architecture/Runtime.md#runtime) · [12.3](../Architecture/Lifetime.md#project-docs) | [验收](../../openspec/changes/archive/2026-12-12-deliver-rebuildable-opengl-runtime/tasks.md) |

<a id="dev-d18"></a>
## D18 · Vulkan 交付 · MV

<a id="d18-exit"></a>2026-12-14 完成单 Graphics 队列、真实窗口、三路径对照和双后端安装验收。 [同卡测量](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#a2-cost) · [签收](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/review-signed.md#b3) · [封存](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#archive-close)

| 工作包 | 设计 | 架构章节 | 记录 |
|---|---|---|---|
| <a id="d18-t01"></a>D18-T01 | [确定 Vulkan 源映射与设备基础 profile](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/design.md) | [7.1](../Architecture/RHI.md#rhi) · [7.7](../Architecture/RHI.md#capabilities) · [7.8](../Architecture/RHI.md#vulkan) | [验收](../../openspec/changes/archive/2026-12-12-establish-vulkan-device-profile/tasks.md) |
| <a id="d18-t02"></a>D18-T02 | [实现 VulkanDeviceHost 与呈现生命周期](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/design.md) | [1.5](../Architecture/Runtime.md#platform-start) · [7.8](../Architecture/RHI.md#vulkan) · [10.3](../Architecture/Output.md#present) · [11.5](../Architecture/Lifetime.md#shutdown) | [验收](../../openspec/changes/archive/2026-12-13-implement-vulkan-window-presentation/tasks.md) |
| <a id="d18-t03"></a>D18-T03 | [迁移 Vulkan 资源与视图](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/design.md) | [7.2](../Architecture/RHI.md#rhi-objects) | [验收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-resources-and-views/tasks.md#final-verify) |
| <a id="d18-t04"></a>D18-T04 | [迁移 Vulkan 绑定、Shader 与 Pipeline](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/design.md) | [7.2](../Architecture/RHI.md#rhi-objects) | [验收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-bindings-shaders-and-pipelines/tasks.md#final-verify) |
| <a id="d18-t05"></a>D18-T05 | [迁移命令、上传、barrier 与完成退休](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/design.md) | [7.5](../Architecture/RHI.md#barriers) · [7.8](../Architecture/RHI.md#vulkan) · [11.1](../Architecture/Lifetime.md#retirement) · [11.3](../Architecture/Lifetime.md#readbacks) | [验收](../../openspec/changes/archive/2026-12-13-migrate-vulkan-commands-and-retirement/tasks.md#final-verify) |
| <a id="d18-t06"></a>D18-T06 | [接通整帧图、UI 与窗口呈现](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/design.md) | [1.4](../Architecture/Runtime.md#runtime) · [10.2](../Architecture/Output.md#imgui-renderer) · [10.3](../Architecture/Output.md#present) · [11.2](../Architecture/Lifetime.md#history-commit) | [验收](../../openspec/changes/archive/2026-12-13-integrate-vulkan-editor-frame-presentation/tasks.md#final-verify) |
| <a id="d18-t07"></a>D18-T07 | [核对 OpenGL 与 Vulkan 的渲染与能力一致性](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/design.md) | [7.8](../Architecture/RHI.md#vulkan) · [12.1](../Architecture/Lifetime.md#tests) | [验收](../../openspec/changes/archive/2026-12-14-verify-opengl-vulkan-rendering-parity/tasks.md#final-verify) |
| <a id="d18-t08"></a>D18-T08 | [完成 Vulkan 成本、部署与交付](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/design.md) | [1.1](../Architecture/Runtime.md#build) · [12.2](../Architecture/Lifetime.md#benchmark) · [12.3](../Architecture/Lifetime.md#project-docs) | [验收](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#final-verify) |

实机双端比较使用 RTX 4080 Laptop。仅 EXT 的窗口维护路径未实测，多独显与仅核显的回退使用受控对照。离屏验证不扩大窗口支持范围。

<a id="legacy"></a>
## 旧编号对照

<a id="legacy-dev-d18"></a>
旧 D18 属于未立项的可选特性。仅在阅读当时的提案时使用下表，封存后的 D18 指 [Vulkan](#dev-d18)。

| 原编号 | 方向 |
|---|---|
| <a id="legacy-d18-t01"></a>D18-T01 | [Forward / Forward+ MSAA](../Iteration.md#candidate-msaa) |
| <a id="legacy-d18-t02"></a>D18-T02 | [PCSS](../Iteration.md#candidate-pcss) |
| <a id="legacy-d18-t03"></a>D18-T03 | [Moments](../Iteration.md#candidate-moments) |
| <a id="legacy-d18-t04"></a>D18-T04 | [SSR Hi-Z](../Iteration.md#candidate-ssr-hi-z) |
| <a id="legacy-d18-t05"></a>D18-T05 | [Flare](../Iteration.md#candidate-flare) |

<a id="legacy-dev-d19"></a>
旧 D19 的 Vulkan 工作按原顺序移入 D18。

| 原编号 | 封存编号 |
|---|---|
| <a id="legacy-d19-t01"></a>D19-T01 | [D18-T01 · 确定 Vulkan 源映射与设备基础 profile](#d18-t01) |
| <a id="legacy-d19-t02"></a>D19-T02 | [D18-T02 · 实现 VulkanDeviceHost 与呈现生命周期](#d18-t02) |
| <a id="legacy-d19-t03"></a>D19-T03 | [D18-T03 · 迁移 Vulkan 资源与视图](#d18-t03) |
| <a id="legacy-d19-t04"></a>D19-T04 | [D18-T04 · 迁移 Vulkan 绑定、Shader 与 Pipeline](#d18-t04) |
| <a id="legacy-d19-t05"></a>D19-T05 | [D18-T05 · 迁移命令、上传、barrier 与完成退休](#d18-t05) |
| <a id="legacy-d19-t06"></a>D19-T06 | [D18-T06 · 接通整帧图、UI 与窗口呈现](#d18-t06) |
| <a id="legacy-d19-t07"></a>D19-T07 | [D18-T07 · 核对 OpenGL 与 Vulkan 的渲染与能力一致性](#d18-t07) |
| <a id="legacy-d19-t08"></a>D19-T08 | [D18-T08 · 完成 Vulkan 成本、部署与交付](#d18-t08) |

### 当时的开发建议

下表保留原建议。新工作使用[当前调度表](../Iteration/AgentModels.md#model-mapping)。

| 阶段 | 当时建议 | 主要依据 |
|---|---|---|
| <a id="d14-development-tier"></a>D14 | M · GPT-6.2 Astra / high | 成对反射历史与三路径的表面一致性 |
| <a id="d15-development-tier"></a>D15 | M · GPT-6.2 Astra / high | 历史准入、曝光和镜头顺序 |
| <a id="d16-development-tier"></a>D16 | M · GPT-6.2 Astra / high | 重导入、持久化、异步读回与退出 |
| <a id="d17-development-tier"></a>D17 | M · GPT-6.2 Astra / high | 运行包、能力矩阵和压力验收 |
| <a id="legacy-d18-development-tier"></a>旧 D18 | M · GPT-6.3 Astra / high | 按全部可选特性估算，多样本解析与历史兼容 |
| <a id="legacy-d19-development-tier"></a>旧 D19 / <a id="d18-development-tier"></a>封存 D18 | M · GPT-6.3 Astra / high | 设备准入、跨帧同步、呈现寿命与双端一致性 |

<a id="initial-close"></a>
## 封存说明

初始开发以工作包验收、D18 整体验收、规格同步和归档核对为结束条件。[当时的封存记录](../../openspec/changes/archive/2026-12-14-measure-and-deliver-vulkan-runtime/tasks.md#archive-close)保留切换入口的过程。后续工作使用[完整迭代编号](../Iteration/Workflow.md#planning)。

本索引合并了原计划分卷和覆盖索引。归档中的签收阅读副本仅调整内部链接与定位锚点，历史校验值对应留存时的文件。查迁移前的路径与文本可从 Git 的 `45fa23d` 树读取。

[返回阶段导航](#coverage) · [当前迭代](../Iteration.md#current-stage)
