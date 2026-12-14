# Shader 接口与程序包

[构建与重载](../../../Docs/Build.md#shader-build) · [程序目录](../ProductVariants.cpp) · [RHI 绑定](../../../Docs/Architecture/RHI.md#rhi-objects) · [编译规格](../../../openspec/specs/shader-build/spec.md)

本目录的 JSON 是 CPU 与 Shader 之间布局、逻辑资源和阶段 IO 的共同来源。修改[静态表面](StaticForward.json)或[显示接口](DisplayPost.json)时，先查声明及其消费者，重新生成配套头和程序包。

## 声明

[解析器](../ShaderSchema.cpp)检查版本、字段、名称和生成冲突。接口包含 `version`、`name`、`blocks`、`resources`、`io`。可选 `uintConstants` 供两端共享整数常量。图形接口可通过 `ioVariants` 派生 IO，计算接口的 `io` 为空并声明 `localSize`。

| 对象 | 关键约束 |
|---|---|
| 名称 | ASCII 标识符。接口和块用 PascalCase，字段与资源用 camelCase。避免保留字和填充字段前缀 `physara` |
| 字段 | `float32`、`int32`、`uint32`，相应的二至四分量向量和二至四阶浮点方阵。矩阵列主序。固定数组的 `array=1` 仍表示数组 |
| 常量与结构化缓冲 | `constant-buffer` 用 std140，`structured-buffer` 用只读 std430。结构化记录声明固定 capacity。`structured-uav` 另声明读写方向 |
| 采样 | `texture2d`、`texture2d-array`、`texturecube` 和独立 `sampler`。`texture2d-uint` 用于片元无符号 texel 读取。数组纹理的层属于图像坐标 |
| 计算存储图像 | `image2d`、`image2d-array`，显式格式和 `read`、`write` 或 `read-write` 权限 |
| 阶段 IO | 声明阶段、方向、名称、类型、位置和适用的插值。整数跨阶段传递用 flat。派生项先验证基础声明，再验证展开结果 |

每个资源有 set、slot 和非空阶段集合。set 0–3 对应 PerView、PerRenderable、PerMaterial、PerPass。b、t、s、u 使用独立的逻辑空间。实际位置从 [VulkanBindingOffsets](../../../RHI/RHI.hpp) 推导。同一 set 的实际 binding 不可重复。

[接口生成](../Interface.cpp)区分字段实际占用、矩阵列步长、数组步长与块大小。例如标量数组在 std140 下步长 16 字节，在 std430 下为 4 字节。消费者使用生成的固定宽度类型、填充与静态检查。Manifest 在其它输出之后发布，混用不同代产物会被拒绝。

## 程序与声明的 profile

[程序请求](../Types.hpp)指定接口、阶段、源文件和有限的 defines。入口为 `main`。`GraphicsBaselineV1` 使用顶点和片元阶段，`ComputeBaselineV1` 使用固定工作组的单个计算阶段。统一编译为 Vulkan 1.1 目标的 SPIR-V 1.3，产品 Vulkan 设备另有运行条件。

[依赖扫描](../SourceGraph.cpp)识别 `<Source/...>`、`<Interface/...>` 和当前文件相对的引号引用。两个虚拟根不得重叠。绝对路径、越根、路径别名、重解析点、宏拼接的 include、用户 `#line` 和声明环均被拒绝。条件未激活的声明边也参与依赖检查。诊断使用实际展开的源映射。

编译器核对最终 IR 的字段、资源、活动接口与阶段兼容性。产品角色另按允许的程序组合和真实绑定检查。全屏程序复用网格资源时可仅在引入片元声明期间定义 `PHYSARA_FRAGMENT_NO_VARYINGS`，见[延迟光照](../../../Shaders/Passes/Deferred/Lighting.glsl)。

## CPU API、身份和文件

[Compiler](../Compiler.hpp) 持有进程级编译环境，串行处理请求。输入只在调用时借用，返回的包拥有字节码、反射和源映射。[ReadPackage](../Package.hpp) 要求消费者提供预期 ABI，读取时再核对完整性、声明、阶段范围和实际 IR。

| 身份 | 用途 |
|---|---|
| `abiHash` | 语义字段、布局、阶段 IO、绑定与规则是否匹配 |
| `contentHash` | 原始声明与请求、生成物、传递源依赖、固定选项和工具指纹是否匹配 |
| `compilerFingerprint` | 由 [CMake](../CMakeLists.txt) 根据实际编译链输入与构建环境派生 |
| `GraphicsCodeHash` | 比较图形阶段实际程序字节，供选择覆盖等消费者配对 |

[包格式](../Package.cpp)使用小端前缀、UTF-8 元数据和对齐的阶段字节。图形包包含 VS、FS，计算包包含 CS。图形包身份不能只凭程序名或文件时间判断。

## 直接调用构建驱动

```text
PhysaraShaderBuild generate <schema> <directory> <stamp> [io-variant]
PhysaraShaderBuild build <program> <source-root> <interface-root> <package> <depfile> <stamp> [product-role]
PhysaraShaderBuild check <package> <expected-abi>
```

[驱动](../BuildDriver.cpp)的完成标记由命令和显式角色决定。

| 调用 | 标记内容 |
|---|---|
| `generate` | `Interface.stamp` 只记录接口的 `abiHash` |
| `build` 不传角色，例如 [EditorUi](../../../Editor/CMakeLists.txt) | 只有包的 `contentHash` |
| `build` 显式传入产品图形角色，例如 [StaticForward](../../CMakeLists.txt) | 首行为 `contentHash`，第二行为 [GraphicsCodeHash](../RhiProgram.cpp)，按顶点、片元顺序拼接两段 SPIR-V 的 SHA-256 摘要 |

[选择覆盖表](../SelectionCoverage.cmake)要求登记角色具有两行标记，从第二行提取摘要，供[运行时](../../Renderer/Materials/StaticGpu.cpp)核对实际程序。`build` 先写 depfile 和标记，最后发布程序包。只有构建成功且包完整时才可使用这些结果。[发布规格](../../../openspec/specs/shader-build/spec.md#requirement-publish-and-consume-complete-compilation-packages)
