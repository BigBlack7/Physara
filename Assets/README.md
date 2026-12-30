# 资产目录与来源

[运行参考场景](../Runtime/Runtime.md#example) · [导入模型](../Runtime/Runtime.md#import) · [资产发布](../Docs/Architecture/Scene.md#asset-types) · [场景持久化](../Docs/Architecture/Scene.md#asset-persistence)

以下路径相对于当前项目根。开发构建默认读取源码项目，安装版默认读取 exe 所在目录的项目。通过 [Open Project 或启动参数](../Docs/Build.md#run-options)可选择另一个项目或直接选中其 `Assets`，所有引用都从同一项目解析。普通编译不复制项目素材，安装版附带[已授权的参考输入](#forward-参考场景)。[工作区图标](#项目图标)由程序单独部署。

| 相对目录 | 内容与边界 |
|---|---|
| `Assets/Scenes` | 每份可编辑场景一个 UTF-8 `*.scene.json`。保存引用、实例覆盖与主视图请求 |
| `Assets/Models` | 只读 glTF 2.0 / GLB，保留外部 buffer 和贴图的相对位置。静态导入和扩展范围见[导入规格](../openspec/specs/static-gltf-import/spec.md) |
| `Assets/Textures` | 独立图像解码接受受支持的 PNG 和 JPEG，按用途解释颜色与 alpha |
| `Assets/Environments` | 环境输入。当前 [EXR 解码](../Engine/Asset/EnvironmentDecode.cpp)支持单 part、2:1、scanline RGB(A) HALF/FLOAT。未声明单位白时保留相对亮度 |

<a id="distribution"></a>
## 资产用途与交付范围

- **运行包**　[安装规则](../Runtime/CMakeLists.txt)将四项参考输入装入项目，13 张程序图标单独装入 exe 旁的 `Resources/Editor/`。[随包通知](../Runtime/RuntimeNotices.md)保留授权和内容摘要。
- **源码归档**　[Git 导出清单](.gitattributes)仅放行参考输入、下列 13 张图标和[静态导入验收](../openspec/changes/archive/2026-11-16-import-static-gltf-models/tasks.md)直接引用的 Camera、Gallinera Table 及其依赖。新增文件默认不导出。[打包方法](../Docs/Build.md#source-archive)
- **个人场景**　维护者保留自行下载的素材用于个人非商业渲染。原文件能否随项目分发按各自来源核对。上述导出规则不改变本地文件、Git 克隆或既有提交。

<a id="项目图标"></a>
### 项目图标

维护者确认有权授权下列 13 张由 ChatGPT 生成的图标，允许随 Physara 及其衍生版本使用、复制、修改和分发。文件位于 `Editor/`，按 `icon_<名称>.png` 命名。

`file`、`folder`、`info`、`light`、`mesh`、`panel`、[physara](Editor/icon_physara.png)、`rotation`、`scale`、`scene`、`shortcut`、`texture`、`translate`。

### 已核对的第三方素材

下列 Poly Haven 素材采用 [CC0](https://polyhaven.com/license)。已按[官方清单](https://polyhaven.com/our-api)逐文件核对 2K 版本的长度与 MD5，包括 glTF 引用的几何和贴图。环境文件的来源不提供本项目的物理亮度标定。

| 本地位置 | 上游资产 |
|---|---|
| `Models/camera`、`Models/gallinera_table` | [Camera 01](https://polyhaven.com/a/Camera_01) · [Gallinera Table](https://polyhaven.com/a/gallinera_table) |
| `Textures/tile` | [Slab Tiles](https://polyhaven.com/a/slab_tiles) |
| `Environments/cedar_bridge_sunset.exr`、`room.exr`、`suburban_garden.exr` | [Cedar Bridge Sunset 1](https://polyhaven.com/a/cedar_bridge_sunset_1) · [Empty Play Room](https://polyhaven.com/a/empty_play_room) · [Suburban Garden](https://polyhaven.com/a/suburban_garden) |

`Textures/wall` 的[颜色图](https://learnopengl.com/img/textures/brickwall.jpg)和[法线图](https://learnopengl.com/img/advanced-lighting/normal_mapping_normal_map.png)均仅改文件名，内容与原图的 SHA-256 相符。© Joey de Vries ([@JoeyDeVriez](https://twitter.com/JoeyDeVriez))，出自 [LearnOpenGL · Normal Mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping)，按[图像许可](https://learnopengl.com/About)采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。本地法线图是文章插图，绿色通道方向与文中另附的示例下载版相反。

### 保留在工作树、排除交付的素材

| 本地位置 | 来源与限制 |
|---|---|
| `Models/sponza` | 与 [Khronos Sponza](https://github.com/KhronosGroup/glTF-Sample-Assets/blob/4995a638c96dbc94376d3d6164e70fee3ac7f7a2/Models/Sponza/README.md#legal) 的 glTF 目录逐文件匹配。© 2016 Crytek，上游指向 [CRYENGINE 有限许可](https://www.cryengine.com/ce-terms)。未确认 Physara 可再分发原文件。 |
| `Models/small_lpg_tank` | [Poly Haven 同名模型](https://polyhaven.com/a/small_lpg_tank)的 glTF 与几何匹配，三张贴图与[当前清单](https://api.polyhaven.com/files/small_lpg_tank)不符，整组不导出。 |
| `Models/castle`、`Models/courtyard`、`Models/su7_ultra` | glTF 的 `asset.source` 分别指向 CG 美术之家 [104214](https://www.cgmszj.com/model/104214.html)、[106689](https://www.cgmszj.com/model/106689.html)、[108183](https://www.cgmszj.com/model/108183.html)。未取得覆盖原文件再分发的授权记录。 |
| `Textures/brain` | 两张贴图缺少可核对的原始发布页和授权记录。 |

<a id="forward-参考场景"></a>
## Forward 参考场景与授权

[参考场景规格](../openspec/specs/forward-reference-scene/spec.md)规定了可复测的几何、光照与相机输入。开发版可直接使用仓库里的四项输入。安装版默认项目已包含这四项。其他项目请保留下表的相对路径。在 [Assets 浏览器](../Runtime/Runtime.md#browse)打开 `Scenes`，双击 `ForwardReference.scene.json`，或用 `File > Open Scene` 选中同一场景并按 Enter。打开成功后自动请求 `Physical Lighting`，等待视口显示本场景的受光结果。需要切换时使用视口下拉框或 [`Render > Path & quality > Preview`](../Runtime/Runtime.md#view)。编辑演示用 `Save Scene As` 保存派生文档。

下表四项为 Physara 第一方原创资产。维护者允许在 Physara 及其衍生版本中使用、复制和修改这四项参考资产，并随项目分发原件及修改件。单独分发或在其他项目中使用须另行取得维护者授权。

| 资产 | SHA-256 |
|---|---|
| [场景文档](Scenes/ForwardReference.scene.json) | `da5a26a3e365d3e9c0f6ca4532099ac25f62cc94bbdc77cbbd2a9132521c22d0` |
| [核心材质及节点](Models/ForwardReference/Reference.gltf) | `f976c234a38aeb607be9f5ebc0647f826dedf4c6d0ac3bec0a898a3999d72f90` |
| [网格顶点和索引](Models/ForwardReference/Geometry.bin) | `ef2c9b2d386c9645b61c2bbfb3176af7b165ca55ced9fee5548c14bb31c5facb` |
| [相对辐亮度 EXR](Environments/ForwardReference.exr) | `8d5e5c29f59a35a5d14239829e7c434ebba01bdad065c88d8b98b76c260108cf` |

glTF scene 0 的固定 `sourceVersion` 为 `19bc38d466634badb6be69ccd70f5be73d79dfe9c0bda7f5c5a51d6ef1495700`。文本输入采用 LF 换行。SHA-256 按工作树中的实际文件字节计算。

- 场景相机位于 (0, 0, 8) m，朝 −Z，正交范围 8×6 m。固定 f/4、1/16 s、ISO 100、补偿 0 EV，预曝光为 1/307.2。主 View 初始请求 1.0 倍、None。数值基线使用 640×480 的有效栅格。
- 上排四个球显示介质与金属各两档粗糙度。左侧灰板中心 (-2.5, -1.2, 0) m，板宽和绿色刻度间距各为 1 m。右侧灰板是同一源 Primitive 的独立实例。右下红色斜边用于 FXAA，对应发光样片的中心为 (0, -1.65, 0) m。
- 基线使用 96 lux 方向灯、位于左板正前方 2 m 的 16 cd 点光和照向右板的 240 cd 聚光。隔离直接光时，用 4 lux 方向灯及 16 cd 点光分别对照 2 m 和 4 m。
- EXR 为 128×64 的线性相对辐亮度，按环境单位方向记录 `R=1+0.5d.x`、`G=1+0.25d.z`、`B=1`。基线环境倍率为 16，解析天空对照采用倍率 1。[初始验收](../Docs/History/Initial.md#d07-t06) · [复测配方](../Docs/Performance/OpenGLQualityCostBaseline.md#replay)
