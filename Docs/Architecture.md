# Physara 系统架构

[从第一篇开始](Architecture/Runtime.md) · [构建与运行](Build.md) · [编辑器操作](../Runtime/Runtime.md) · [当前迭代](Iteration.md) · [查阅依据](#sources)

Physara 是面向静态场景的物理渲染器。全书从一次灯光编辑出发，跟踪它如何变成一帧图像，直到窗口呈现、资源回收和性能测量。章号按数据流组织，开发进度另见[迭代计划](Iteration.md#current-stage)。

## 带着问题阅读

| 想了解 | 建议顺序 |
|---|---|
| 第一次读代码 | [对象归属](Architecture/Runtime.md#owners) → [主循环](Architecture/Runtime.md#frame-flow) → [帧的结束](Architecture/Lifetime.md#stage-11) |
| 编辑后为什么仍显示旧图 | [内容版本](Architecture/Scene.md#static-content) → [准备与切换](Architecture/Frame.md#plan-readiness) → [结果发布](Architecture/Lifetime.md#history-commit) |
| 三条路径为何有画质或成本差异 | [路径表](Architecture/Frame.md#paths) → [GBuffer](Architecture/Shading.md#geometry) → [光照](Architecture/Shading.md#lighting) → [对照方法](Architecture/Lifetime.md#benchmark) |
| OpenGL 和 Vulkan 在哪处分开 | [设备选择](Architecture/Runtime.md#platform-start) → [命令提交](Architecture/RHI.md#command-execution) → [窗口交接](Architecture/Output.md#present) |
| 反射、拖影或截图颜色异常 | [屏幕输入](Architecture/Shading.md#surface-effects) → [历史配对](Architecture/Output.md#temporal-contract) → [截图来源](Architecture/Lifetime.md#readbacks) |

## 全书目录

### [第一篇 · 系统与启动](Architecture/Runtime.md)

- **<a id="overview"></a>[0. 一帧的全貌](Architecture/Runtime.md#overview)**
  - <a id="data-flow"></a>[0.1 从输入到输出](Architecture/Runtime.md#data-flow)
  - <a id="owners"></a>[0.2 先看谁能修改状态](Architecture/Runtime.md#owners)
  - <a id="modules"></a>[0.3 工程边界](Architecture/Runtime.md#modules)
  - <a id="locate"></a>[0.4 从现象定位代码](Architecture/Runtime.md#locate)
  - <a id="conventions"></a>[0.5 全局约定](Architecture/Runtime.md#conventions)
  - <a id="frame-flow"></a>[0.6 主循环](Architecture/Runtime.md#frame-flow)
- **<a id="stage-1"></a>[1. 从构建到第一帧](Architecture/Runtime.md#stage-1)**
  - <a id="build"></a>[1.1 可重建的输入](Architecture/Runtime.md#build)
  - <a id="core"></a>[1.2 Core 中的 Identity、Jobs 与帧内存](Architecture/Runtime.md#core)
  - <a id="shader-build"></a>[1.3 同一份声明如何到达两端](Architecture/Runtime.md#shader-build)
  - <a id="runtime"></a>[1.4 Runtime 如何装配 Scene 和 View](Architecture/Runtime.md#runtime)
  - <a id="platform-start"></a>[1.5 一个宿主，两种设备路径](Architecture/Runtime.md#platform-start)

### [第二篇 · 编辑与场景](Architecture/Scene.md)

- **<a id="stage-2"></a>[2. 让一次输入只产生一次编辑](Architecture/Scene.md#stage-2)**
  - <a id="input"></a>[2.1 事件属于一次轮询](Architecture/Scene.md#input)
  - <a id="editor-input"></a>[2.2 会话与面板](Architecture/Scene.md#editor-input)
  - <a id="edits"></a>[2.3 事务和撤销](Architecture/Scene.md#edits)
  - <a id="viewport-input"></a>[2.4 屏幕上的点属于哪幅图](Architecture/Scene.md#viewport-input)
- **<a id="stage-3"></a>[3. 从只读模型到可编辑文档](Architecture/Scene.md#stage-3)**
  - <a id="asset-types"></a>[3.1 三个不同的就绪时刻](Architecture/Scene.md#asset-types)
  - <a id="asset-import"></a>[3.2 导入 glTF 与 GLB](Architecture/Scene.md#asset-import)
  - <a id="asset-images"></a>[3.3 图像的意义由用途决定](Architecture/Scene.md#asset-images)
  - <a id="asset-persistence"></a>[3.4 打开与保存的提交点](Architecture/Scene.md#asset-persistence)
- **<a id="stage-4"></a>[4. 准备可供渲染的状态](Architecture/Scene.md#stage-4)**
  - <a id="scene"></a>[4.1 实体、实例和变换](Architecture/Scene.md#scene)
  - <a id="static-content"></a>[4.2 为什么需要多个版本](Architecture/Scene.md#static-content)
  - <a id="camera"></a>[4.3 投影和曝光](Architecture/Scene.md#camera)
  - <a id="physical-inputs"></a>[4.4 物理量由谁解释](Architecture/Scene.md#physical-inputs)

### [第三篇 · 工作集与帧图](Architecture/Frame.md)

- **<a id="stage-5"></a>[5. 把一次编辑变成可绘制的工作](Architecture/Frame.md#stage-5)**
  - <a id="frame-state"></a>[5.1 三种寿命](Architecture/Frame.md#frame-state)
  - <a id="prepare"></a>[5.2 SceneFrame 如何追上场景](Architecture/Frame.md#prepare)
  - <a id="view-preparation"></a>[5.3 每个视图的空间](Architecture/Frame.md#view-preparation)
  - <a id="light-preparation"></a>[5.4 灯表、阴影与环境](Architecture/Frame.md#light-preparation)
  - <a id="gpu-residency"></a>[5.5 从 CPU 版本到 GPU 驻留](Architecture/Frame.md#gpu-residency)
  - <a id="draws"></a>[5.6 从 Primitive 到绘制批次](Architecture/Frame.md#draws)
  - <a id="plan-readiness"></a>[5.7 路径切换与 Shader 换代](Architecture/Frame.md#plan-readiness)
- **<a id="stage-6"></a>[6. 从视图需求到整帧执行计划](Architecture/Frame.md#stage-6)**
  - <a id="paths"></a>[6.1 三条路径的分歧与汇合](Architecture/Frame.md#paths)
  - <a id="graph"></a>[6.2 资源、版本与权限](Architecture/Frame.md#graph)
  - <a id="graph-compile"></a>[6.3 编译如何删掉无用工作](Architecture/Frame.md#graph-compile)
  - <a id="graph-resources"></a>[6.4 图内复用与跨帧复用](Architecture/Frame.md#graph-resources)

### [第四篇 · 设备与命令](Architecture/RHI.md)

- **<a id="stage-7"></a>[7. 同一个用途，两种执行方式](Architecture/RHI.md#stage-7)**
  - <a id="rhi"></a>[7.1 公共接口与来源](Architecture/RHI.md#rhi)
  - <a id="rhi-objects"></a>[7.2 一次绘制需要什么](Architecture/RHI.md#rhi-objects)
  - <a id="opengl"></a>[7.3 OpenGL 如何执行统一的 Shader](Architecture/RHI.md#opengl)
  - <a id="uploads"></a>[7.4 上传、动态常量与读回](Architecture/RHI.md#uploads)
  - <a id="barriers"></a>[7.5 一个同步决策入口](Architecture/RHI.md#barriers)
  - <a id="command-execution"></a>[7.6 录制、执行与提交](Architecture/RHI.md#command-execution)
  - <a id="capabilities"></a>[7.7 支持范围如何判断](Architecture/RHI.md#capabilities)
  - <a id="vulkan"></a>[7.8 Vulkan 的设备、队列与 Platform 分工](Architecture/RHI.md#vulkan)

### [第五篇 · 表面与光照](Architecture/Shading.md)

- **<a id="stage-8"></a>[8. 让相同表面得到一致的受光结果](Architecture/Shading.md#stage-8)**
  - <a id="shader-runtime"></a>[8.1 从 Pass 入口读 Shader](Architecture/Shading.md#shader-runtime)
  - <a id="geometry"></a>[8.2 同一个像素的几何、深度与覆盖](Architecture/Shading.md#geometry)
  - <a id="shadows"></a>[8.3 从遮挡物到一次可见性查询](Architecture/Shading.md#shadows)
  - <a id="surface-effects"></a>[8.4 屏幕信息能回答什么](Architecture/Shading.md#surface-effects)
  - <a id="materials"></a>[8.5 从 glTF 输入到表面响应](Architecture/Shading.md#materials)
  - <a id="lighting"></a>[8.6 直接光、环境和预曝光](Architecture/Shading.md#lighting)
  - <a id="opaque-shading"></a>[8.7 三条路径如何比较](Architecture/Shading.md#opaque-shading)
  - <a id="transparency"></a>[8.8 天空、折射与混合](Architecture/Shading.md#transparency)

### [第六篇 · 成像与呈现](Architecture/Output.md)

- **<a id="stage-9"></a>[9. 从合成 HDR 到显示颜色](Architecture/Output.md#stage-9)**
  - <a id="temporal-contract"></a>[9.1 历史属于一个生产阶段](Architecture/Output.md#temporal-contract)
  - <a id="taa"></a>[9.2 1:1 HDR TAA](Architecture/Output.md#taa)
  - <a id="lens-effects"></a>[9.3 景深与 Bloom](Architecture/Output.md#lens-effects)
  - <a id="display-output"></a>[9.4 调色、抗锯齿和输出](Architecture/Output.md#display-output)
- **<a id="stage-10"></a>[10. 让窗口显示这一帧](Architecture/Output.md#stage-10)**
  - <a id="editor-output"></a>[10.1 先保留干净视图](Architecture/Output.md#editor-output)
  - <a id="imgui-renderer"></a>[10.2 ImGui 如何引用一张尚未产生的图](Architecture/Output.md#imgui-renderer)
  - <a id="present"></a>[10.3 一次取得，两条呈现路径](Architecture/Output.md#present)

### [第七篇 · 完成与测量](Architecture/Lifetime.md)

- **<a id="stage-11"></a>[11. 一帧何时才算结束](Architecture/Lifetime.md#stage-11)**
  - <a id="retirement"></a>[11.1 在途引用与回收](Architecture/Lifetime.md#retirement)
  - <a id="history-commit"></a>[11.2 帧槽复用与历史发布](Architecture/Lifetime.md#history-commit)
  - <a id="readbacks"></a>[11.3 查询、拾取和截图](Architecture/Lifetime.md#readbacks)
  - <a id="diagnostics"></a>[11.4 先辨认统计的时间范围](Architecture/Lifetime.md#diagnostics)
  - <a id="shutdown"></a>[11.5 失败和退出](Architecture/Lifetime.md#shutdown)
- **<a id="stage-12"></a>[12. 从观察到下一次变更](Architecture/Lifetime.md#stage-12)**
  - <a id="tests"></a>[12.1 选择能区分问题的证据](Architecture/Lifetime.md#tests)
  - <a id="benchmark"></a>[12.2 怎样证明一次优化](Architecture/Lifetime.md#benchmark)
  - <a id="project-docs"></a>[12.3 下一步去哪里查](Architecture/Lifetime.md#project-docs)
  - <a id="feature-closure"></a>[12.4 沿消费链评估影响](Architecture/Lifetime.md#feature-closure)

<a id="sources"></a>
## 设计依据

本书说明 Physara 采用的技术与边界。原算法和实现背景按主题查下表，实际可观察行为查[已采纳规格](../openspec/specs/)。历史决定从[交付索引](History/Initial.md)进入各 change。

| 主题 | 一手资料与项目分析 |
|---|---|
| 渲染前端、材质与成像 | [Filament 分卷](Reference/Filament.md) · [源码索引](Reference/Filament/SourceIndex.md#fa) · [TAA 原实现](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/materials/antiAliasing/taa/taa.mat#L421) · [反射原实现](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_light_reflections.fs#L203) |
| 设备接口与执行 | [NVRHI 分卷](Reference/NVRHI.md) · [源码索引](Reference/NVRHI/SourceIndex.md#na) · [Physara 移植对照](../RHI/README.md) |
| 资产与灯光 | [glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html) · [Khronos 扩展](https://github.com/KhronosGroup/glTF/tree/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos) · [局部灯](https://github.com/KhronosGroup/glTF/blob/7cee0fcddd5730e90d488bfb5aa2e52171483dde/extensions/2.0/Khronos/KHR_lights_punctual/README.md) · [MikkTSpace](https://github.com/mmikk/MikkTSpace/blob/3e895b49d05ea07e4c2133156cfa94369e19e409/mikktspace.h#L80) |
| 颜色和 UI | [Filament 色调映射](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/ToneMapper.cpp#L379) · [ImGui 平台与渲染接口](https://github.com/ocornut/imgui/blob/d88f238d1d363ef387382b2e29ad12cf96f826ac/docs/BACKENDS.md#L16) · [Donut 适配](https://github.com/NVIDIA-RTX/Donut/blob/e50042f4bbd762971cc90431261e967404855b81/src/app/imgui_nvrhi.cpp#L311) |
| 原生同步与坐标 | [GL 4.6](https://registry.khronos.org/OpenGL/specs/gl/glspec46.core.pdf) · [裁剪控制](https://registry.khronos.org/OpenGL/extensions/ARB/ARB_clip_control.txt) · [Vulkan 映射](https://docs.vulkan.org/refpages/latest/refpages/source/vkInvalidateMappedMemoryRanges.html) · [缓冲复制](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdCopyBuffer.html) |

[回到项目](../README.md) · [进入第一篇](Architecture/Runtime.md#overview)
