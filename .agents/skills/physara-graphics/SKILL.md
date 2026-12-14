---
name: physara-graphics
description: 修改 Physara 的 RHI、图依赖、Shader ABI、渲染算法或物理输出时使用。
---

# 图形合同

从[架构目录](../../../Docs/Architecture.md)定位生产者、消费者和数据单位。核对上游事实时查 [Filament](../../../Docs/Reference/Filament.md) 或 [NVRHI](../../../Docs/Reference/NVRHI.md)，当前支持范围查主规格。

## 资源、命令与寿命

- [图依赖](../../../Docs/Architecture/Frame.md#graph)明确版本、读写范围、子资源及进出状态。检查未初始化读、覆盖、RAW/WAR/WAW、非法反馈和环。池复用受格式、样本、用途、寿命和预算约束。
- [同步](../../../Docs/Architecture/RHI.md#barriers)按实际访问与范围发出。区分原生状态缓存、资源访问跟踪和 CPU 脏标记。互操作后更新或失效相应缓存。查询能力并拒绝不支持的队列、命令或重放。
- [在途引用](../../../Docs/Architecture/Lifetime.md#retirement)按真实完成退休，核对上传区段、描述符、线程与 context 寿命。正常绘制避免全设备等待。覆盖受影响的失效与关闭。
- [呈现](../../../Docs/Architecture/Output.md#present)区分提交、交换与呈现引擎归还资源。按实际改动检查 [Vulkan](../../../Docs/Architecture/RHI.md#vulkan) 取得、取消、重建、提交失败、非 coherent 映射或复制作用域。

## Shader 与物理输出

- [接口声明](../../../Engine/Shader/Interface/README.md)统一 CPU 与 Shader 布局。用生成、反射或独立消费者检查偏移、数组、矩阵、绑定和活动资源。编译身份覆盖传递依赖、选项、接口和工具。原生对象按设备隔离。
- [着色计划](../../../Docs/Architecture/Frame.md#plan-readiness)完整就绪后切换兼容代。失败保留上一有效代及源映射诊断。变体表达结构、布局或显著执行成本差异，连续参数走数据。
- 三路径共享[物理模型](../../../Docs/Architecture/Shading.md#materials)。核对坐标、深度、行序、颜色、曝光和编码，每个域转换一次。说明算法来源、适用范围、近似与精度。报告真实退路。
- 依赖原生行为的结论用真实设备验证。着色和时域对照固定输入、曝光、画质和容差，选择 HDR 数值、参考图或序列。纯 CPU 算法先用可区分错误结果的数值输入。
