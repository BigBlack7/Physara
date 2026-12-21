# 第三方依赖

[模块构建](CMakeLists.txt) · [Shader 工具链](ShaderToolchain/CMakeLists.txt) · [RHI 移植](../RHI/README.md#sources) · [离线通知](../Runtime/RuntimeNotices.md) · [归档校验值](#源码归档校验值)

构建使用随仓库提供的源码、传递头和固定生成输入。以本表登记的来源、保留范围和许可为准。安装包的实际通知与组件清单见[安装规则](../Runtime/CMakeLists.txt)。

| 目录 | 固定版本 / 源码 commit | 许可 | 保留范围与用途 |
|---|---|---|---|
| entt | v4.0.0 / [85c6bba014049b5de8fad49d25424df2f1f6a8c1](https://github.com/skypjack/entt/tree/85c6bba014049b5de8fad49d25424df2f1f6a8c1) | MIT，见 LICENSE | single_include 头文件 |
| filament-display | 固定快照 / [b4dfdb073d5543d8569d37e0ee26f79cf794db14](https://github.com/google/filament/tree/b4dfdb073d5543d8569d37e0ee26f79cf794db14) | Apache-2.0，色域映射含嵌入 MIT 声明 | 标量 ACESToneMapper、白平衡与创作调整、颜色矩阵及 Rec.709 色域映射。Renderer 私有链接 |
| glad | v2.0.8 / [73db193f853e2ee079bf3ca8a64aa2eaf6459043](https://github.com/Dav1dde/glad/tree/73db193f853e2ee079bf3ca8a64aa2eaf6459043) | 生成器 MIT；生成代码见头部 SPDX 与 LICENSE | GL 4.6 Core loader 的 include/src，无可选扩展 |
| glfw | 3.5.1 / [d9d6f0f1f967807ffade6598ea9a631ebaf37a56](https://github.com/glfw/glfw/tree/d9d6f0f1f967807ffade6598ea9a631ebaf37a56) | Zlib，见 LICENSE.md | 公共头、Windows 后端及其公共/null 实现 |
| glslang | 16.6.0 / [e1b562a8bed273a02f30b59b66a5d499793cede5](https://github.com/KhronosGroup/glslang/tree/e1b562a8bed273a02f30b59b66a5d499793cede5) | 多许可, 见 LICENSE.txt、LICENSES 及各源文件声明 | GLSL/SPIR-V 编译、Windows 适配、默认资源限制及其传递头, 固定 build_info.h; 无 C 包装、StandAlone、上游工程、HLSL、测试或外部依赖副本 |
| glm | 1.0.3 / [8d1fd52e5ab5590e2c81768ace50c72bae28f2ed](https://github.com/g-truc/glm/tree/8d1fd52e5ab5590e2c81768ace50c72bae28f2ed) | MIT 或 Happy Bunny，见 copying.txt | glm 头文件树 |
| imgui | v1.93.0-docking / [b916186e66aa3c02b72c6ca17455516512ed8049](https://github.com/ocornut/imgui/tree/b916186e66aa3c02b72c6ca17455516512ed8049) | MIT，见 LICENSE.txt | 核心和官方 GLFW 平台适配，无 demo 或原生图形绘制适配 |
| imguizmo | 固定源码快照 / [105e4fde45e4e74aae8973d98750820ef7aca7e2](https://github.com/CedricGuillemet/ImGuizmo/tree/105e4fde45e4e74aae8973d98750820ef7aca7e2) | MIT，见 LICENSE | ImGuizmo.cpp/.h，不带 GraphEditor、Sequencer 等附属工具 |
| json | v3.12.0 / [55f93686c01528224f448c19128836e7df245f72](https://github.com/nlohmann/json/tree/55f93686c01528224f448c19128836e7df245f72) | MIT，见 LICENSE.MIT | nlohmann 单头及 forward 声明，用于编辑器场景 JSON |
| mikktspace | 固定源码快照 / [3e895b49d05ea07e4c2133156cfa94369e19e409](https://github.com/mmikk/MikkTSpace/tree/3e895b49d05ea07e4c2133156cfa94369e19e409) | Zlib，见源码头 | .c/.h；静态模型导入的逐角点切线生成 |
| nvrhi | 参考快照 / [6b96fb03e07539f08327aea76c56d55f1de9d906](https://github.com/NVIDIA-RTX/NVRHI/tree/6b96fb03e07539f08327aea76c56d55f1de9d906) | MIT，见 LICENSE.txt、ThirdPartyLicenses.txt | include/src/doc、README 和许可；只供源码参考，不加入 CMake |
| spdlog | v1.17.0 / [79524ddd08a4ec981b7fea76afd08ee05f83755d](https://github.com/gabime/spdlog/tree/79524ddd08a4ec981b7fea76afd08ee05f83755d) | MIT，含配套 fmt 许可 | include 头文件及内置 fmt |
| spirv-cross | vulkan-sdk-1.4.363.0 / [f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7](https://github.com/KhronosGroup/SPIRV-Cross/tree/f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7) | Apache-2.0 或 MIT 及所附第三方许可, 见 LICENSE、LICENSES | core 反射的 4 个实现、GLSL lowering 的 spirv_glsl.cpp/.hpp 及实际传递头/许可, 无上游工程、版本脚本、其他语言后端、CLI 或测试语料 |
| spirv-headers | 固定源码快照 / [496543121ce6419f23d6fa5d7194ba66c36212d2](https://github.com/KhronosGroup/SPIRV-Headers/tree/496543121ce6419f23d6fa5d7194ba66c36212d2) | MIT 及 LICENSE 列出的例外, 保留 REUSE 归属声明 | validator 实际包含的 unified1 头及许可; 语法 JSON 只在更新固定表快照时从同 commit 的完整归档取得 |
| spirv-tools | 固定源码快照 / [ef96ed763b43b59b33b31b362f09a02b729fa1c9](https://github.com/KhronosGroup/SPIRV-Tools/tree/ef96ed763b43b59b33b31b362f09a02b729fa1c9) | Apache-2.0, 见 LICENSE | 基础解析/validator、必要 util/val 头与六份固定表/版本快照, 无 optimizer/fuzz/reduce/link/lint/diff、未用 option 实现、上游工程、脚本、测试或示例 |
| stb | 固定源码快照 / [a7d4c2175630e1ea5b6f8dd00ab96fed0b97b96d](https://github.com/nothings/stb/tree/a7d4c2175630e1ea5b6f8dd00ab96fed0b97b96d) | MIT 或公有领域，见 LICENSE | stb_image.h、stb_image_write.h |
| tinyexr | v3.2.0 / [6f470c9ab24bf3992bc512ce07e8ecb00d9bf105](https://github.com/syoyo/tinyexr/tree/6f470c9ab24bf3992bc512ce07e8ecb00d9bf105) | BSD-3-Clause；miniz 为 MIT，见 LICENSE、NOTICE、源码头 | tinyexr.cc/.h、内部读取头、配套 miniz |
| tinygltf | v3.0.1 / [0d9ce1a9561688c6c6e7471430d15a50a0b15f1a](https://github.com/syoyo/tinygltf/tree/0d9ce1a9561688c6c6e7471430d15a50a0b15f1a) | MIT，见 LICENSE | 官方 C11 实现和配套 JSON C 头，用于 glTF/GLB 模型 |
| vulkan-headers | v1.4.357 / [e3b1eec08173d6b825cd3ac88c885a63b621504a](https://github.com/KhronosGroup/Vulkan-Headers/tree/e3b1eec08173d6b825cd3ac88c885a63b621504a) | 见 [LICENSE.md](vulkan-headers/LICENSE.md)、LICENSES 下的 Apache-2.0 和 MIT 及各头 SPDX | Vulkan C 核心头及传递头，原生目标按需使用 |

<a id="vulkan-头文件快照"></a>
## Vulkan 头文件的保留范围

从该提交的原始归档取得 Khronos XML registry 已生成的 `include/vulkan/vulkan_core.h`。沿引号 include 递归保留 `vk_platform.h` 和 `include/vk_video/` 的 12 份传递头，保持原目录和上游内容。保留三份许可文件。不含 C++ 绑定、registry、生成器、示例、上游工程或预编译库。根头 SHA-256 为 `a7ac0d7e35e77f642c175af5d36729cfdae2d626d2aaa9145c030a42bd44edc6`。

复核 17 个文件时仅将 CRLF 归一为 LF，按相对 vulkan-headers 的正斜线路径升序拼接每行的路径、一个空格、小写 SHA-256 和 LF。所得 UTF-8 字节的 SHA-256 为 `047d3f11d922219e192b78f1a813b2eb9e028656e03cdfef0e71d7d87e5f9cd5`。头文件版本与实际设备版本分别核对。

## 使用约定

- GLFW 的 [Win32 窗口过程](glfw/src/win32_window.c)保留一处 Physara 本地修改。普通光标重新进入客户区且坐标等于 GLFW 缓存时，仍在进入回调之后发布这条 `WM_MOUSEMOVE` 的位置。宿主与 ImGui 都在后续按钮消息前收到同一位置。其余移动的去重和相对光标路径保持上游行为。版本、原始归档校验值与 Zlib 许可沿用本页登记。

2026-11-06 为 D03-T02 从同一固定 commit 的 raw 源补入原样 `spirv_glsl.cpp` (SHA256 `7f211747e8e879700119baa7bdd05dc2103e70b5aec297bf751ecc5a3ba3e1c5`) 与 `spirv_glsl.hpp` (`c3580710895edfabda19e4e70efa818b42a71460451ca024b747ebfd335ca43b`). 其 Windows include 闭包完全使用已保留的 core、GLSL 枚举和标准库头; 无新的生成步骤或本地上游源码改动. GL 4.6 builtin 规则在第一方适配中实现.

- stb 的图像读取实现位于 [ImageDecode.cpp](../Engine/Asset/ImageDecode.cpp)，PNG 写出实现在 [ScreenshotEncoding.cpp](../Runtime/ScreenshotEncoding.cpp)。实现宏只在各自实现文件定义。
- D16-T05 沿用上表的 TinyEXR、stb 和配套 miniz。`tinyexr.h` 的 `SaveEXRNPartImageToMemory` 在成功组装后交付最终缓冲，分配失败返回零。`stb_image_write.h` 在 PNG 最终缓冲分配失败时释放已压缩数据。Runtime 使用 stb 的 `STBIW_ZLIB_COMPRESS` 接口接入 miniz 的 `mz_compress2`。两条编码路径共用同一个固定 miniz C 目标，版本和许可对应上表。 [Runtime 适配](../Runtime/ScreenshotEncoding.cpp) · [TinyEXR 快照](tinyexr/tinyexr.h) · [stb 快照](stb/stb_image_write.h)
- TinyGLTF 3 使用 C API。模型解析与编辑器场景 JSON 是两条独立的数据入口，不通过 TinyGLTF 保存编辑器场景。
- D06-T02 的固定 C11 适配增加 opt-in 元数据读取，保留原始 JSON 字段，推迟 URI buffer 载荷，检查 GLB 块顺序、对齐和 BIN 填充。该模式将 JSON 或 arena 分配失败返回给 Asset，并在验证前拒绝非对象条目。Asset 负责所选 scene 的依赖和范围验证。适配涉及 `tiny_gltf_v3.c`、`tiny_gltf_v3.h` 与 `tinygltf_json_c.h` 的可选分配结果输出，默认调用继续使用上游载荷解析，沿用 MIT 许可。
- D13-T05 在同一 `tinygltf_json_c.h` 的数值节点中保留非零尾数下溢为 `double` 零的标记。原解析值和语法沿用上游，色散字段借此报告准确位置。来源与 MIT 许可沿用上表。
- ImGuizmo 的头文件要求先包含 imgui.h；其公开依赖由 CMake 的 PUBLIC 链接关系传递。
- NVRHI 是纯参考快照。公共接口和 Vulkan 移植的文件映射、摘要与适配差异见 [RHI 来源](../RHI/README.md#sources)。项目不编译或链接该快照。
- `PhysaraAsset` 私有链接 `mikktspace` C11 静态目标，使用固定的 `mikktspace.c` 与 `mikktspace.h`。源算法和许可均沿用对应快照。适配器以所选法线纹理 UV 集提交局部几何并接收逐角点切线。
- Shader 工具链的 Tools/Headers 固定输入取自上述 glslang commit 的 known_good.json, [构建规则](ShaderToolchain/CMakeLists.txt)直接声明所需的静态目标，包括 glslang、默认资源限制、SPIRV-Tools-static、spirv-cross-core 和 spirv-cross-glsl, 不加载上游 CMake 或调用获取脚本. MSVC 对这些目标及 Shader 核心使用 /EHs, 允许 C ABI 桥接中的 C++ 分配异常正确展开, 保持 RTTI 与 Debug 迭代器检查; Tools 的 context 检查仅在 Debug 启用, PCH 为目标私有. SPIRV-Cross 编译 core 与当前 GL 准备消费的 GLSL backend, 不导出其它语言后端.
- 保留的上游实现与头文件不修改算法, build_info.h 与 Tools 六份生成源码的来源见下节. 普通配置/构建不需要 Python、语法 JSON、生成脚本、Git 或 Vulkan SDK. 上次上游 source/CMakeLists.txt 与 update_build_version.py 的构建适配已随未使用的上游构建流程移除.
- glslang 有两项 Physara 私有协议适配: Public/ShaderLang.h 声明 IsReservedIdentifier 并为 Includer 增加默认空操作 RecordInclude; MachineIndependent/Scan.cpp 只读查询原 KeywordMap/ReservedSet, preprocessor/Pp.cpp 在成功 include 处报告原文件/行. 第一方据此提前拒绝词法器关键字及准确记录展开边. 三处源码保留原版权, 不改变语法、搜索、条件处理或 IR 算法. 第一方将源文件的 CRLF/CR 统一为 LF 编译视图以保持行号, 原始字节仍参与身份; 具体合同见 [Interface 说明](../Engine/Shader/Interface/README.md). 该私有头/库须一起重建, 指纹包含实际适配字节.

升级时从对应 tag 或 commit 取得源码，保留许可与本地适配说明，更新本表及归档校验值，再核对实际消费者和安装通知。

### 显示与屏幕算法适配

`filament-display` 保留固定快照 `filament/src/ToneMapper.cpp` 的标量 ACESToneMapper 和 `ColorSpaceUtils.h/.cpp` 的必要矩阵、Oklab 变换和目标色域求交. `filament/src/details/ColorGrading.cpp` 提供 CAT16 白平衡、LogC 对比度与线性 Rec.2020 饱和度的计算与顺序. 适配器使用现有 GLM、单位亮度倍率和线性 Rec.709 输出. Renderer 烘焙固定尺寸的 RGBA16F 表, 根据限幅、色域边缘和单元内部插值比较标记需要复算的区域. 中性操作沿用 D07 响应. 零饱和度端点在标量和 GLSL 求值中均保留映射后的 Rec.709 亮度并统一通道. 同一快照的 GLSL 适配只用于已标记取样的直接求值, 使用表冻结的白平衡矩阵和创作参数, 保留 Apache-2.0 与嵌入的 MIT 声明. [ACESToneMapper](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/ToneMapper.cpp#L377) · [调色](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/details/ColorGrading.cpp#L1018) · [色域映射](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/ColorSpaceUtils.cpp#L263) · [GLSL 适配](../Shaders/PostProcess/FilamentSdrGrade.glsl)

色域边界附近的直接求值按标量路径的顺序执行固定算子。Physara 的 FP32 余量算法还原创作调整进入 ACES 时的舍入，并校正曲线和色度换算中的商及暗环绕幂。 [本地精度实现](../Shaders/PostProcess/DisplayGradePrecision.glsl) · [色域判定](../Shaders/PostProcess/FilamentSdrGrade.glsl)

屏幕反射采用该快照引用的 McGuire 与 Mara (2014) 齐次屏幕空间步进。Physara 按当前 Reverse-Z 深度求交，用前一张配对 D32 核对重投影，并对预乘反射图执行可分离 Gaussian 过滤。追踪 Shader 保留完整 BSD 二条款版权与许可声明。 [Physara 实现与许可](../Shaders/ScreenSpace/ReflectionTrace.glsl) · [固定的上游实现](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/shaders/src/surface_light_reflections.fs)

FXAA 取同一快照 `filament/src/materials/antiAliasing/fxaa/fxaa.fs` 的 opaque PC Console/G3D 分支及 `fxaa.mat` 的锐度和阈值. Physara Shader 用有效矩形限制取样, 线性 RGB 负责混合, A 通道传递感知亮度. 上游 G3D 和 NVIDIA 声明保留在移植文件内. [FXAA 适配](../Shaders/PostProcess/DisplayFxaa.frag) · [固定 FXAA 来源](https://github.com/google/filament/blob/b4dfdb073d5543d8569d37e0ee26f79cf794db14/filament/src/materials/antiAliasing/fxaa/fxaa.fs)

## GLAD 生成来源

当前保存的是 GLAD 2.0.8 在上述固定 commit 下生成的源码快照，生成环境使用 Jinja2 3.1.6、MarkupSafe 3.0.3：

```powershell
python -m glad --api gl:core=4.6 --extensions "" --out-path build/generated-glad --reproducible c --loader
```

生成头部的 SPDX 为 `(WTFPL OR CC0-1.0) AND Apache-2.0`。普通工程构建不重新运行 GLAD 生成器.

运行包另附 SPDX license-list-data v3.26.0 的原文 [WTFPL](https://github.com/spdx/license-list-data/blob/v3.26.0/text/WTFPL.txt) 和 [CC0-1.0](https://github.com/spdx/license-list-data/blob/v3.26.0/text/CC0-1.0.txt)，对应 `glad/LICENSES` 下的同名文件。下载原件的 SHA-256 分别为 `13d8825a59e5e546d41e8711405d0f335a9934362a47c04a3b4280fa7932dc4a`、`a2010f343487d3f7618affe54f789f5487602331c0a8d03f49e9a7c547cf0499`。Apache 2.0 正文复用 `filament-display/LICENSE`。生成代码和 Khronos 平台头的声明见[运行包通知](../Runtime/RuntimeNotices.md)。

## Shader 固定生成源码

glslang/glslang/build_info.h 来自固定 glslang 的 build_info.h.tmpl 与 CHANGES.md. spirv-tools/source/generated 中保留 core_tables_body.inc、core_tables_header.inc、DebugInfo.h、OpenCLDebugInfo100.h、generators.inc 和 build-version.inc, 分别来自固定 Tools 的表/语言头/registry/版本生成步骤及固定 Headers 的完整语法输入. 生成源码统一为 LF, 保留原版权说明; 版本描述固定为 Tools 的完整 commit, 不采用外层 Git、机器路径或生成日期. 语法表使用固定版本的完整规则, 不按个别测试用例裁剪枚举或改写算法.

只有获取/升级源码时需要 Python 3. 将上表固定归档完整解包到 build/dependency-update 下同名目录, 可使用该版本的上游生成步骤复现快照; 该临时完整源码不回填正式 ThirdParty:

```powershell
$dependencyRoot = (Resolve-Path build/dependency-update).Path
cmake -S "$dependencyRoot/spirv-tools" -B "$dependencyRoot/tools-out" -G "Visual Studio 17 2022" -A x64 "-DSPIRV-Headers_SOURCE_DIR=$dependencyRoot/spirv-headers" -DSPIRV_SKIP_TESTS=ON -DSPIRV_SKIP_EXECUTABLES=ON -DSPIRV_TOOLS_BUILD_STATIC=ON -DSKIP_SPIRV_TOOLS_INSTALL=ON
cmake -E env FORCED_BUILD_VERSION_DESCRIPTION=ef96ed763b43b59b33b31b362f09a02b729fa1c9 cmake --build "$dependencyRoot/tools-out" --config Release --target SPIRV-Tools-static
cmake -S "$dependencyRoot/glslang" -B "$dependencyRoot/glslang-out" -G "Visual Studio 17 2022" -A x64 -DBUILD_EXTERNAL=OFF -DENABLE_OPT=OFF -DENABLE_HLSL=OFF -DENABLE_GLSLANG_BINARIES=OFF -DGLSLANG_TESTS=OFF -DGLSLANG_ENABLE_INSTALL=OFF
```

从 tools-out 取上述六份文件, 从 glslang-out/include/glslang 取 build_info.h, 将 CRLF 规范为 LF 后与正式快照比较. 更新时同步固定来源和裁剪范围, 用实际 Shader 消费者构建并核对一个生成/编译/反射/包读取流程; 不恢复上游测试/工具目录或新增依赖维护框架.

<a id="源码归档校验值"></a>
## 源码归档的 SHA-256

以下 SHA256 对应 `https://codeload.github.com/<上表仓库>/zip/<固定 commit>` 的原始源码归档，用于核对获取来源，不参与每次 CMake 配置。

| 目录 | 源码归档 SHA256 |
|---|---|
| entt | `6f6518a2eefcc6264dfcbf5bbba5542411cc9bc3b1c3c03882a733a29e229ac8` |
| glad | `c6fe11176ef2dca44f0da370fabcd986e1d06320831950adc622d317d8a60e0a` |
| glfw | `0adf70be965af472c8b8d146d9c795c05510b6c1ef043df3451ac3e2656902e7` |
| glslang | `99c8dc8bafeeec24bc4629e92cf39c667208d0a01c336603759c4e042fbcbe3d` |
| glm | `3685779c341ed1c09a57ac038d119a735a63afb14f2365a24fbc3ffd31afe0db` |
| imgui | `bce023ef1cdd7af5217c76da5a54c9a1f30ea309f06a0cd113e1cefcb05587fa` |
| imguizmo | `754fca4e8c66c5a255f953239b5181385228923f646d1a39bdca5ba18acc7cfd` |
| json | `0746352e4e9532e7aeabbcbaa79079b6bc6008e9261e4d459c9486a9b48a172e` |
| mikktspace | `0fd3d51f10dd521cfb72195c6fc8112fe935a48f7ed86c511f3b2b9ffebea45d` |
| nvrhi | `375d7df03d40e3a458bb2c68ae26a27028f0944f4689b16c5bcea124d4605ed4` |
| spdlog | `2594162a28f06d12bf38ab4388c002156db9f8d5f7bcb0e1b4e60067dbad6c76` |
| spirv-cross | `a60bc3c8166d5c48f667af9a9f35ba9a332f2a33a115ed82ceee6a7398de45cf` |
| spirv-headers | `b33782a6ccd124e6e02634f6382456b0aba2242c6ec5b68d07be20ee77a5b6bc` |
| spirv-tools | `2a7666cfaec2818516019fccb8101a6e57c589417bef83a3c61d19ed63de1c1f` |
| stb | `fc6e7c840a0e025ee238fc09e136452614a4b765afa6ff4177d2e9e1b3493675` |
| tinyexr | `41017d74a7eb1848d6d3a1a031882773582050b2b50c367c353eaa0ed673e790` |
| tinygltf | `fe454348b521e0fdc9bce6e7c24d6a42572ecadcba3a507a217106b3b0cbef01` |
