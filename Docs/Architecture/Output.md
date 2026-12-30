# 第六篇 · 成像与呈现

[全书目录](../Architecture.md) · 上篇 [表面与光照](Shading.md) · 下篇 [完成与测量](Lifetime.md)

**场景线性光如何变成能合成 UI 的图像并交给窗口？**

[历史](#temporal-contract) · [TAA](#taa) · [景深和 Bloom](#lens-effects) · [显示](#display-output) · [叠加](#editor-output) · [ImGui](#imgui-renderer) · [呈现](#present)

<a id="stage-9"></a>
## 9. 从合成 HDR 到显示颜色

[场景路径](../../Engine/Renderer/Paths/Forward.cpp)把天空、适用的折射和排序混合交给共享后段。下面按正常 Physical Lighting 的生产顺序阅读。每一步只对有需求且实际获准的 View 生效。

| 阶段 | 输出给下一步 | 可独立保留的结果 |
|---|---|---|
| 不透明与天空 | 透明前辐亮度 | SSR 的 `ReflectionHdr` 与不透明深度 |
| 透明合成 | 工作 HDR 和代表性深度 | [SceneHDR 截图](Lifetime.md#readbacks)的生产源，位于雾和时域之前 |
| 高度雾 | 时域前 HDR | 参与 TAA 的本次颜色 |
| TAA | 渲染分辨率下的稳定 HDR | `TaaHdr`、当前采样深度与有效性 |
| 景深与 Bloom | 待显示 HDR | 显示变换的输入，可作显示前比较 |
| 显示映射、FXAA、缩放 | 干净的视图颜色 | ViewOutput 截图的生产源 |
| 编辑叠加和 UI | 窗口颜色 | FrameOutput 截图的生产源 |

<a id="temporal-contract"></a>
### 9.1 历史属于一个生产阶段

历史的关键在于能否用一组数据解释上一幅图。颜色、深度、覆盖、光栅范围、生产相机、抖动、预曝光、实际配置和提交身份必须配对。主视口和离屏视图彼此独立。[View 的发布逻辑](../../Engine/Renderer/View.cpp)

- **连续移动相机** 可以利用同一静态场景的旧像素。逐帧 jitter 与帧槽轮换本身不使历史失效。
- **曝光变化** 要在混合前把历史 RGB 乘 `当前预曝光 / 历史预曝光`，且只做一次。曝光加一档时，同一物理亮度的历史工作值也要翻倍。
- **场景更换、渲染内容改变、相机切换或镜头跳转** 需要重新判断资格。布局、路径、有效效果和着色程序只影响依赖它们的生产阶段。
- **暂停或缺少合格新输出** 保留旧记录，恢复时再比较。实际接受关闭该功能的新方案后，才解除对应角色的取样资格。

例如改变 Bloom 只改变 TAA 之后的处理。它不应迫使上游重建反射历史。改变高度雾会影响 TAA 的输入，反射历史仍取透明前的图像。只有实际改变生产条件的配置才参与该角色的判断。[历史兼容规格](../../openspec/specs/view-preparation/spec.md)

#### 为什么在时域解析之前加入高度雾

[高度雾](../../Shaders/PostProcess/HeightFog.frag)用当前相机和合成深度恢复视线路程。消光随世界高度变化，沿视线积分得到光学厚度 τ，透射率 `T = exp(−τ)`。将表面工作色乘 T，加上 `(1 − T) × 当前预曝光 × 场景线性散射色`。近水平和短程需要稳定的极限值。这样雾随几何一同进入时间重建，界面保持清晰。

<a id="taa"></a>
### 9.2 1:1 HDR TAA

[解析阶段](../../Engine/Renderer/PostProcess/Taa.cpp)输出稳定的渲染栅格。即使显示画布更大，空间缩放仍在显示阶段完成。最容易出错的地方是**稳定颜色和采样深度的像素中心不同**。

1. [TAA 片元](../../Shaders/PostProcess/Taa.frag) 使用当前偏移，在稳定像素中心以 3 × 3 Lanczos-2 重建本帧颜色，对负瓣过冲和边缘取样加以限制。
2. 静态表面根据本次相机和深度重投影到历史。上一幅颜色使用稳定坐标双线性取样，原始 D32 依据采样偏移另算位置并点取样。抖动差只换算一次。
3. 核对前帧的预期深度与实际深度，区分有覆盖的远面、未覆盖背景和新显露的表面。[有效性标记](../../Shaders/PostProcess/TaaValidity.glsl)还描述当前与前次透明影响。
4. 合格历史先换算曝光，在可逆的 HDR 工作域内用邻域范围和方差限制离群值，再进行累积。无可靠前驱、越界、反遮挡或透明污染时使用当前重建，受影响的邻域按足迹减少历史权重。

初次有效提交可以建立历史。要证明 TAA 在累积，还需看到后续兼容提交读取了对应前驱。单幅静态截图无法确认这件事。

<a id="lens-effects"></a>
### 9.3 景深与 Bloom

#### 像素离焦多少

[景深](../../Engine/Renderer/PostProcess/DepthOfField.cpp)用当前透视镜头与代表深度估计弥散圈。设焦距 f、光圈数 N、对焦距离 S、正向视深 d。长度统一为米，S 必须大于 f。

```text
传感器弥散圈直径 = f² / (N × (S − f)) × (1 − S / d)
像素直径 = 传感器弥散圈直径 × 有效图像高度 / 传感器高度
```

近景取负，焦平面为零，远景取正。使用 [CoC](../../Shaders/PostProcess/DepthOfFieldCoc.frag) 时要把稳定 TAA 色的位置映射回本次采样栅格。背景按无穷远近似，有覆盖的有限远面仍用真实表面。分层过滤和[合成](../../Shaders/PostProcess/DepthOfFieldComposite.frag)允许近景向周围扩展，同时限制远景穿过较近的遮挡。

#### 哪些亮部产生泛光

[Bloom](../../Engine/Renderer/PostProcess/Bloom.cpp) 读取景深之后的工作 HDR。阈值按未预曝光的场景线性亮度定义，先乘本次预曝光，得到工作阈值 T。亮度 Y 大于 T 时，[提取](../../Shaders/PostProcess/BloomPrefilter.frag)保留 `RGB × (Y − T) / Y`。这样调整相机曝光时，阈值仍对应同一场景亮度。

从半分辨率开始逐级过滤，再由粗到细重建，最后加回原场景。每一级都受有效矩形约束。奇数尺寸的尾行、尾列也要参与，不能把画布留边当作图像内容。

<a id="display-output"></a>
### 9.4 调色、抗锯齿和输出

[显示链](../../Engine/Renderer/PostProcess/Display.cpp)选择真实送达的 HDR。Bloom 旁路时沿用上游输入，景深和 TAA 同理。每个有效输出都关联实际生产它的 Pass 和纹理版本。

- **物理受光**　从预曝光的线性 Rec.709 / D65 进入 Rec.2020，完成白平衡、LogC 对比度和线性饱和度，再应用 Filament ACES 色调映射，返回目标色域并做 SDR 色域映射。[调色 LUT](../../Engine/Renderer/PostProcess/ColorLut.cpp)与[直接求值](../../Shaders/PostProcess/FilamentSdrGrade.glsl)使用匹配变换。
- **直接光与诊断**　遵循各自的显示语义。直接光预览使用线性限幅，不能据此判断物理调色结果。
- **抗锯齿**　None、FXAA 与 TAA 互斥。[FXAA](../../Shaders/PostProcess/DisplayFxaa.frag)在色调映射之后用感知亮度找边，在显示线性域滤色。TAA 已在 HDR 阶段完成。
- **缩放**　需要时按目标像素中心映射到来源有效矩形，在[显示线性域](../../Shaders/PostProcess/DisplayScale.frag)重采样。无缩放需要时可直接交付上游结果。

`ViewOutput` 可用 sRGB 附件存储，写入编码，随后采样解码。编辑器合成使用显示线性 RGB。最终输出边界依据目标实际编码写入，避免重复 Gamma。[显示与后处理规格](../../openspec/specs/display-post-processing/spec.md)

<a id="stage-10"></a>
## 10. 让窗口显示这一帧

<a id="editor-output"></a>
### 10.1 先保留干净视图

普通受光图有可见读者且会话开启叠加时，[ViewportOverlay](../../Editor/Viewport/ViewportOverlay.hpp)使用同一场景、相机、布局和配对深度生成网格、图标及选择轮廓。叠加在物理显示处理之后合成，手柄由 UI 独立绘制。两者分别按实际交付授予命中，省略的标记没有热点。关闭叠加或进入诊断时，在程序需求和构图阶段就撤去专属工作。关闭叠加的受光图仍可独立拾取几何。

图中供编辑器读取的合成版本与 View 自己保留的颜色分开。图例、图标和操作手柄不会写入 HDR、配对深度、SSR、TAA 或干净视口截图。窗口截图反映实际合成。主视口图例读取所绑定颜色的模式和参绘范围。[绘制准备](../../Engine/Renderer/Draw/StaticDraw.cpp)按主视锥裁剪后的实体和源槽合并缺席原因，投射者、辅助重画和读回不重复计数。完整枚举后全部缺席的统计归该次拒绝，保留色沿用自己的来源。

深度、法线、GBuffer、历史有效性和影图等诊断输入具有不同类型。[资源预览](../../Engine/Renderer/Paths/SurfacePreview.cpp)按真实来源与所选层生成可显示颜色。失效、无权限或没有生产者时显示可解释的占位。归一化标量可在转换到诊断颜色前按黑白端点映射，原始范围为 0 至 1。放大和平移只改 UI 中的取样与裁剪。来源标签在图外随实际图像一起提交，历史票据单列。关闭面板后，无其它读者的工作可被图裁掉。

场景主图在声明、封存、编译或资源准入时失败，若仍未开录、基础 UI 可用且设备无致命错误，运行时可以用同一取得尝试一次独立安全 UI 图。新图重新建立绑定，只导入仍可读的旧结果。显示旧图不会确认新的场景配置。[视口规格](../../openspec/specs/editor-viewport-output/spec.md)

<a id="imgui-renderer"></a>
### 10.2 ImGui 如何引用一张尚未产生的图

CPU 布局时视图纹理可能还没有物理对象。界面持有稳定的逻辑标识。[UiTextures](../../Editor/ImGui/UiTextures.cpp)核对会话和代号，本轮再把标识对应到图中实际读取的版本。过期引用不能指向后来复用同一槽的新纹理。

[UiRenderer](../../Editor/ImGui/UiRenderer.cpp)保留本次所需的顶点、索引、纹理请求和绘制数据。裁剪从逻辑空间换算到实际帧缓冲像素，空区域跳过。重置状态命令与普通绘制分别处理。字体更新只有在所需上传和颜色交接成功后才获得确认。

编辑器使用 ImGui 内置的可缩放字体。字号按逻辑布局确定，像素密度由帧缓冲与客户区的比例提供。已有图集能容纳新字号时只更新所需区域。需要换代时，旧图集在已发工作完成前保持有效。封存后补写的视口提示只使用事先准备的字形。

[工作区图标](../../Editor/ImGui/EditorIcons.cpp)来自程序目录，独立于项目缩略图。原生窗口标志交给宿主，不进入客户区合成。控件以实际像素尺寸选择图块。缩小时按线性颜色和覆盖率加权，再还原为直通 alpha 的 sRGB 像素。会话共用一个有界的只读图集。UiRenderer 将其稳定地址直接交给上传规划，首次有可见采样时按普通托管纹理提交。ImGui 的用户纹理列表仍由动态缩略图使用。图集像素分配失败时保留文字控件。首次上传按必要资源、可见内容预览、装饰的顺序准入。额度不足时可推迟图标，后续有可见采样时再试。图集的确认、撤回和退休遵守同一提交合同。

[资产预览](../../Editor/ImGui/AssetThumbnails.cpp)随当前布局交付实际借用的托管图像。[上传规划](../../Editor/ImGui/UiTextures.cpp)显式区分这些可选请求。必要资源先取得额度，必要时回收预览的逻辑槽位。超出上传、驻留或身份额度的新预览单独顺延，保留当前来源文字和操作。准备、录制或提交失败仍执行原错误和撤回流程。只有本批实际执行且获有效提交及颜色交接的请求可确认，撤销逻辑身份不释放已发工作仍在使用的原生引用。

[UI 片元](../../Shaders/UI/EditorUi.frag)以线性颜色合成。顶点创作色按 sRGB 解码，字体 alpha 表示覆盖。场景颜色已经完成显示变换，不能再套一次场景色调映射。[UI 绘制规格](../../openspec/specs/editor-ui-rendering/spec.md)

<a id="present"></a>
### 10.3 一次取得，两条呈现路径

[DeviceHost](../../Platform/DeviceHost.hpp)把本次目标、尺寸、状态和单次凭据交给 Runtime。图只接受获准的目标。帧槽索引由宿主调度，Vulkan 交换链图像的下标由原生取得决定。

| 时点 | OpenGL | Vulkan |
|---|---|---|
| 取得 | 借用该槽与窗口像素匹配的 PresentColor | 从当前交换链取得图像，将这次取得授权给对应物理录制 |
| 图尾 | 交出可供末端复制采样的颜色 | 完成颜色和可选传输，交回 Present 状态 |
| 提交 | 列表关闭后复制到默认后缓冲，随后插入覆盖复制的 fence 并 flush | 首次访问等待取得信号，队列提交覆盖最终写入，使呈现可等待渲染完成信号 |
| 窗口 | 按实际编码和行序交接，调用交换 | FIFO 呈现，另行跟踪呈现引擎对图像和信号的使用 |
| 取消 | 不交换无效颜色，仍要保护已发的即时前缀 | 未使用的取得由宿主消费信号并释放图像。已提交的工作仍按真实完成处理 |

[GL 末端复制](../../RHI/OpenGL/WindowPresentation.cpp) · [GL 交换](../../Platform/Presentation.cpp) · [Vulkan 呈现](../../Platform/VulkanPresentation.cpp) · [交换链轮换](../../Platform/VulkanSwapchain.cpp)

窗口像素变化由取得边界合并处理。仅改变视口分辨率不会要求更换交换链。旧交换链一代要等设备访问结束，也要确认呈现引用已归还。下一篇将区分图像接受、窗口呈现和最终完成。

[OpenGL 窗口规格](../../openspec/specs/opengl-window-presentation/spec.md) · [Vulkan 窗口规格](../../openspec/specs/vulkan-window-presentation/spec.md)

---

[全书目录](../Architecture.md) · 上篇 [表面与光照](Shading.md) · 下篇 [完成与测量](Lifetime.md)
