# NVRHI：顶层架构与 Vulkan 执行链技术分析

[架构全书](../Architecture.md) · [Physara 设备与命令](../Architecture/RHI.md) · [移植对照](../../RHI/README.md#sources) · [Filament](Filament.md)

从接口和设备开始，沿资源、绑定、命令、同步到队列与回收。上游的扩展能力不代表本项目已开放。

研究快照为 [NVIDIA-RTX/NVRHI @ 6b96fb03e07539f08327aea76c56d55f1de9d906](https://github.com/NVIDIA-RTX/NVRHI/tree/6b96fb03e07539f08327aea76c56d55f1de9d906)，许可为 MIT。文中的伪代码说明主要依赖，细节以所引源码为准。Filament 使用自己的后端，与 NVRHI 的对照仅说明职责关系。

## 按章节阅读

- <a id="n0"></a>[0. 整体架构：RHI 如何接住渲染管线的执行需求](NVRHI/InterfacesAndDevice.md#n0)
- <a id="n1"></a>[1. 顶层接口：对象、状态、命令和所有权](NVRHI/InterfacesAndDevice.md#n1)
- <a id="n2"></a>[2. Vulkan 入口：把外部原生设备接入公共架构](NVRHI/InterfacesAndDevice.md#n2)
- <a id="n3"></a>[3. 资源实现：从描述到内存、视图和状态元数据](NVRHI/ResourcesAndPipelines.md#n3)
- <a id="n4"></a>[4. Shader 与绑定：建立跨 API 的资源 ABI](NVRHI/ResourcesAndPipelines.md#n4)
- <a id="n5"></a>[5. Pipeline 与附件：将不可变状态和可变目标分开](NVRHI/ResourcesAndPipelines.md#n5)
- <a id="n6"></a>[6. 记录与上传：CommandList、UploadManager 和常量版本](NVRHI/RecordingAndBarriers.md#n6)
- <a id="n7"></a>[7. 资源状态：从用途推导到 Vulkan Barrier](NVRHI/RecordingAndBarriers.md#n7)
- <a id="n8"></a>[8. 执行状态：Graphics、Compute 与原生 Draw](NVRHI/ExecutionAndLifetime.md#n8)
- <a id="n9"></a>[9. 队列提交：完成值、跨队列等待和线程关系](NVRHI/ExecutionAndLifetime.md#n9)
- <a id="n10"></a>[10. 完成与回收：让 GPU 生存期闭环](NVRHI/ExecutionAndLifetime.md#n10)
- <a id="n11"></a>[11. 扩展路径：原生互操作、稀疏资源和光线追踪](NVRHI/ExtensionsAndWalkthrough.md#n11)
- <a id="n12"></a>[12. 完整例程：把一次上传、绘制和采样贯穿起来](NVRHI/ExtensionsAndWalkthrough.md#n12)
- <a id="na"></a>[A. 源码索引](NVRHI/SourceIndex.md#na)
