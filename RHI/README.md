# RHI 公共合同与来源

本模块按 [Architecture 7.1](../Docs/Architecture.md#rhi) 移植固定 NVRHI 的公共合同. PhysaraRHI 是无 native 依赖的 STATIC 消费入口, 提供公共头及 Common/Validation 定义. OpenGL 设备由 PhysaraRHIOpenGL 提供, [Vulkan 设备基础](#vulkan-profile) 由 PhysaraRHIVulkan 提供.

## OpenGL 原生消费边界

OpenGL.hpp 是不包含 GL/GLFW 类型的后端互操作入口. PhysaraRHIOpenGL PUBLIC 链接通用 PhysaraRHI, PRIVATE 使用固定 glad 与 spirv-cross-glsl; 根工程显式接入, 只 add_subdirectory(RHI) 的通用消费者不配置或链接 loader/Shader 工具链. 后端根据公共接口实现, 不存在可直接移植的 NVRHI GL backend; 新原生代码的签名与固定公开合同对应, 第三方参考仍不编译.

后端已实现实际工厂/caps/clip convention、四类基础分配、无分配退休及正式 Host 的 raw/Validation 装配, 验证结果和实际环境见 [归档任务](../openspec/changes/archive/2026-10-27-establish-opengl-device-resources/tasks.md). 固定公共来源和完整声明不随本后端裁剪.

| 当前入口 | 支持和边界 |
|---|---|
| Device | 68 项 override 保留; 仅 ConstantBufferRanges 随实际 BindingSet 范围消费返回 true, 其它 Feature 为 false/output 不变, 格式 flags 只说明已实现用途. clip 为 upper-left/zero-to-one, 有限离屏直接绘制不代表稳定图像/呈现阶段出口 |
| Buffer | 普通 immutable storage 保留 raw/structured、vertex/index/constant 和 indirect 参数用途. 普通 structured Buffer 可提供 UAV, 与兼容的 indexed indirect 参数角色共用存储, 并支持四字节对齐的全 Buffer UInt clear. volatile 常量使用有界 coherent backing, `GetDesc` 返回逻辑大小和版本数. 专用 Read/Write Buffer 通过 Map/Unmap 与 `CopyBuffer` 交接数据 |
| Texture | 按实际 target、format、usage、limits 和样本集合创建. 公共格式 flags 表示 2D 基线, ReadOnlyDepthSampling 及 2D/2DArray storage image 方向来自驱动查询. 非 MS 应用合法 component mapping, initial state/clear 仅存 metadata. 二维 `BC5_UNORM` 提供压缩存储与 staging |
| Sampler | 独立 filter/address/border/bias/anisotropy; finite 和实际范围预检, Comparison 使用固定 Vulkan 来源的 LESS, Minimum/Maximum 拒绝 |
| Framebuffer | 单 mip/单层或 cube face, color/depth/组合及实际 MS; 完整附件集先预检, typeless 解释还需实际 view class 兼容, COMPLETE 后发布. 必要 view 用 glGenTextures -> glTextureView, 不缓存. Draw 为单样本, 部分 MS 颜色附件可 clear/resolve. 只读深度在图形组合时拒绝潜在写入 |
| Shader | 自持 canonical Vulkan SPIR-V 1.3、main 入口和活动反射, 支持基线 VS/FS 和固定 local size 的单 CS, 创建阶段保留 canonical 字节码及反射. 原始输入存储可在返回后释放 |
| BindingLayout/Set | 常规逻辑布局保留 set/b/t/s/u, 支持顺序和 descriptor-set 策略. Set 强持有布局/资源并预解析普通及 volatile UBO、push 声明、只读定长 record SSBO、浮点二维视图、同格式深度采样视图及完整六面的颜色 cube 视图. Draw 消费独立 Sampler 并核对活动 IR 和视图维度, cube 线性采样按真实目标能力准备并支持跨面过滤. 整数格式可按实际能力用于存储、附件及传输. Compute set 支持定长 structured UAV 与同格式单 mip image, 按实际 Buffer 字节或 Texture 层范围绑定. descriptor 数组、typed/raw 绑定及图形 UAV 拒绝 |
| InputLayout/GraphicsPipeline | 有限 core 顶点格式和属性展开, 单样本普通图形准备. Pipeline 按跨 stage 活动 IR 紧凑分配 UBO/SSBO/pair 单元, 核对 per-stage/combined limits, lowering 为 GLSL 460 并真实 link. 同纹理不同 sampler 占不同 pair, texture-only fetch 使用设备自有 nearest/clamp sampler; 兼容性沿 FramebufferInfo 全部字段, 不含附件身份/尺寸 |
| ComputePipeline | 单 CS 与兼容布局经同一 GLSL 460 lowering 及真实链接. UBO、SSBO、image 和组合采样密集映射到各自命名空间, 预检实际 local size、活动资源量和设备限制 |
| CommandList | Graphics/immediate 支持上传、选层 typed clear、普通及 staging copy、等尺寸颜色 resolve、单 viewport/scissor、直接 Draw/DrawIndexed/实例、固定数量 indexed indirect/MDI 和直接 Dispatch. 活动 volatile 常量使用本 recording 最近的有效区间, push 由有效状态设置后的 `SetPushConstants` 写入 |
| 即时录制互操作 | `ImmediateGraphics.hpp` 提供 `GenerateMipmaps` 和 `GraphRecording`. GraphManaged 支持在同一阶段授权基础级 CopySource 及全部目的级 CopyDest 后生成单样本 RGBA16_FLOAT 二维颜色 mip. 各录制模式共用 tracker 与后端发射 |
| 附件分量 | RHI.hpp 的 FramebufferAttachment 增加可选 aspects, 默认使用视图格式的全部分量. OpenGL 按选中分量挂载 packed depth/stencil, 预检 FBO 完整性及 Pipeline 需要的分量 |
| 提交/完成 | Execute 整批预检, 非空成功才发布真实 fence/flush 票据, 按即时录制时已经发出的上传、clear/copy、Draw、Dispatch 或时间戳建立完成记录. GC 零超时轮询, WaitForIdle 显式 5 秒期限. CPU Release 与 GPU 完成分开, 图形/计时依赖沿同一包保活, orphan 由 owner 建内部 fence 退休 |
| Event/Timer | Event 捕获最后已接受的 Graphics ID, Poll 不阻塞, Wait 只等待该前缀, 单次 5 秒期限. Timer 使用可重叠的 timestamp 对, 录制被接受且双 available 后读取 GPU 秒数. 显式 Get 可在接受后有限等待, 包退休仍由提交完成权威处理 |
| 窗口末端复制 | OpenGL.hpp 的 PrepareWindowPresentation 消费同设备闭合 Graphics 包及单层单 mip 单样本 SRGBA8 FBO, 核对 ShaderResource 出口. 源 FBO/附件先登记到原包, 同尺寸复制至默认后缓冲, 按实测编码控制 sRGB 并在此处适配行序. 后续 Execute 才插 fence/flush, 窗口交换由 Platform 拥有 |
| 其余 Device 操作 | indirect Dispatch、专用 Compute/Copy 队列、Shader library/specialization、bindless 和额外 query/extensions 报告 Unsupported. 空 Execute 为 0, 引用型 crash helper 报告后 logic_error |

GetNativeObject/GetNativeView 不新增 GL 公共标识且对未支持导出返回空. Backend.hpp/CommandList.hpp 中的声明形状来自同一公共合同并保留 MIT 通知, GL 算法为本项目实现. Sampler LESS 的参考为固定 src/vulkan/vulkan-texture.cpp 的 compareOp=eLess, 未将 Vulkan 原生实现加入链接. 上传与完成的具体方法/证据见 [上传 change](../openspec/changes/archive/2026-10-28-establish-opengl-resource-uploads/design.md), 不从分配 flags 推导 Shader/Draw 或完整 readback 能力.

GL 4.6 Core 8.5 不允许 TEXTURE_3D 的深度/模板存储. 自有 `Formats.cpp` 在构建 target caps 时显式过滤 D16/D24S8/D32/D32S8 的此组合, 即使驱动 internal-format query 返回正向值也不发布支持, 创建在原生分配前拒绝. 这是保守能力交集的实现修正, 不修改固定 NVRHI 来源. 复现、来源依据与回归见 [资源一致性 design](../openspec/changes/archive/2026-10-29-establish-opengl-resource-conformance/design.md) 的局部修正; 其他合法 target 仍按实际用途和样本验证.

历史资源一致性 fixture 复用同一正式 Host/Validation/backend; 当时的辅助 native clear/resolve/readback 不等于公共执行能力. 本机 UPPER_LEFT 原生区域 clear 的历史观测见上述 design, 当前执行边界以本节为准, 历史本地检查与复现条件见 [Build](../Docs/Build.md#历史本地检查).

上传策略为设备总 mapped capacity 64 MiB、最多 64 物理包、每包最多 4096 非空写入/不同资源及 64 MiB 逻辑目标字节. 小于等于 256 KiB 的 Buffer 写入使用 DSA subdata, 更大写入使用包独有的 persistent/coherent chunk 和 GPU copy. 所有 Texture 上传使用同类 PBO chunk; 完成前不覆写或跨包复用, 完成即释放, 没有 idle cache. 耗尽报告 requested/retained/limit, 不隐式等待. 这些是初始有界策略, 不是设备显存或性能结论.

颜色上传沿唯一 FormatMapping 扩充 external format/type, 支持 R8_UNORM/R8_UINT/RG8_UNORM/RGBA8_UNORM/RGBA8_UINT/SRGBA8_UNORM、R16/RG16/RGBA16_FLOAT、R32_UINT/R32/RG32/RGBA32_FLOAT, 覆盖七种非 MS 维度. 每次写完整选定 mip/layer/face 或 3D volume; row/depth footprint 检查后逐行紧凑复制, 不读取 padding 为 texel, 不翻转或做 gamma 转换. 单行允许 rowPitch=0, 单 depth 忽略 depthPitch; caller 须保证源指针覆盖计算出的可读 footprint. Write 返回后源可释放. 深度/模板/MS 仍可按原分配 profile 创建, 上传拒绝; 已知有限 half/float 值的存储行为不扩展为任意 NaN 位模式保证.

staging 大写、PBO 与图形 push 共享 64 MiB 映射预算, 至多保留 64 个完成区段. 同容量的空闲 chunk 可重借, 受压时回收不匹配的空闲容量. volatile backing 按 UBO 与映射对齐计入独立的 16 MiB 预算. 版本与 chunk 由物理录制包持有, 仅在实际退休后复用. push 的 canonical 块由公开 `CreateShader` 接入 Graphics/Compute 计划, 按反射匹配大小、布局和可见性, 占用与普通/volatile UBO 独立的位置. `ComputeBaselineV1` 包通过生成接口提供普通常量及存储绑定. [上传与动态常量合同](../Docs/Architecture.md#uploads)

ContextState 统一拥有 pack/unpack、Program/FBO、ranges、image 单元、采样对、VAO 输入及固定/动态状态缓存, 共用一个辅助 VAO 与传输读写 FBO. 逻辑 Graphics/Compute 状态与 Common 用途 tracker 由同一物理包拥有. 外部原生互操作后在 recording 中 ClearState 并重新设置图形状态. Automatic 在每次实际消费建立用途, Explicit 由调用方请求并 Commit, Close 恢复 keepInitialState. 采样、indirect 和传输按实际范围与消费域取得 Shader 写的可见性, 后继 SSBO/image 写保持先前访问的顺序. fence/flush 接受后发布 tracker metadata, GPU 完成另行观察.

GL 的有效 Graphics/Compute 快照与本次执行范围检查统一由 owning recording 保存/消费; Validation 不把 void 设置委托当作候选生效, 其他 API 保留上游快照规则. 基线没有第二颜色输出, 准备阶段拒绝活动双源 blend 因子; inactive 因子按关闭 blend、附件类型/分量、Min/Max 和写 mask 判定, 原生使用无害值. 缓存包含颜色格式, 切换附件格式时重新应用实际使用的通路. 只读深度拒绝测试和写入均启用的组合, 不因关闭测试时未使用的 write flag 拒绝合法颜色 Pass; stencil 写入仍检查.

完整二维 clear 逐 mip/layer 使用 typed FBO 路径, 关闭残留 scissor 并恢复完整 mask, depth-only/stencil-only 保留另一 aspect. Copy 保留 byte/texel、编码及逻辑 row 0, 拒绝越界/重叠和格式转换. 图形消费依当前 Pipeline 的活动计划绑定 UBO/SSBO ranges 与跨集合采样对, 支持整数/归一化属性、R16/R32 索引及实例偏移. 公共目标空间绕序在后端适配, viewport/scissor 沿用目标逻辑坐标. Reverse-Z 由调用方 clear/深度/比较共同选择. sRGB 目标写入编码一次、采样解码一次. 固定数量 indirect 读取紧排的 20 字节参数, 索引绑定偏移须为 0.

`QueryTransferFormatSupport` 在 raw Device 上分别返回实际 clear 样本掩码、copy、staging 读写、mip、resolve 源样本及目标资格. 普通色 mip 支持可过滤并可挂载为颜色附件的 RGBA8_UNORM、SRGBA8_UNORM、RGBA16_FLOAT, 逐选层/面进行线性颜色 blit. Resolve 支持等尺寸同格式 RGBA8_UNORM 或 RGBA16_FLOAT 的 2DMS 到 2D 及 2DMSArray 到 2DArray, 源实际样本掩码的第 n 位表示 n 个样本. 这些能力独立于 MSAA Draw.

Texture staging 的单样本颜色格式为 R8_UNORM、R32_UINT、RGBA8_UNORM、SRGBA8_UNORM、RGBA16_FLOAT, 覆盖 2D、2DArray、Cube、CubeArray 的数组层或展平面. 二维 BC5_UNORM 以实际块行复制完整 mip, 普通 BC5 Texture 使用传输专用描述, 设置 `isShaderResource=false`. 每个逻辑 mip 由同一 wrapper 内对应的原生 level 0 保存, 避免本机驱动非零级别压缩尾块下载的重复行. 普通格式逐行四字节对齐, Map 只在成功时返回当前 mip/layer 起点和真实 pitch. Write 先 Map 填入实际源范围并 Unmap, Read 先复制、Close/Execute、捕获 Event, 再于后续 Poll 完成时 Map. 调用方只读取自己已定义的字节/texel, 持有句柄直至 Unmap. 同一 backing 的 CPU 映射与物理包使用互斥. GraphManaged Texture 复制核对 CopySource/CopyDest 宣告范围, 图尾 Buffer 读回导出由调用方在 Automatic 下接续复制. 失败图和未接受的孤包不会发表该次读回数据.

设备的公开 staging 额度为 128 MiB 和 128 个存储对象. 未退休的 lease 和待原生删除的分配仍计入额度, 耗尽返回诊断. 释放观察者或取消请求后, 已发工作继续由原录制包持有. GraphManaged 读回在图执行和录制归还都成功时取得发布资格. Unmap 报告存储损坏时, 同一 PBO 的全部旧内容失效. 成功重写或完成新复制只重新定义相应子资源. [传输合同](../Docs/Architecture.md#readbacks)

Compute storage 候选为 R32_FLOAT/R32_UINT/RGBA8_UNORM/RGBA16_FLOAT, 维度为单样本 Texture2D/Texture2DArray. `image2D` 可选择 2DArray 的单层, `image2DArray` 选择一个 mip 的连续层. 实际 image load/store 按设备、目标、原存储与视图格式以及活动 IR 方向核对. 整数 storage image 的原纹理与独立 view 都设置 nearest 过滤, 满足 image 单元的纹理完整性. GL 4.6 同步映射见 [访问同步合同](../Docs/Architecture.md#barriers).

默认保活的 Pipeline、集合、Framebuffer 及其实际子引用接入同一包 lease; 内部复合边只记一次, 真正外部 owner 继续阻止破坏性关闭. trackLiveness=false 时调用方负责集合及其依赖到完成前的寿命. 包/辅助缓存不形成增长的资源组合表, native 删除前解除旧绑定. worker 最终释放列表只交接 orphan, owner 完成收集或受控退出后才销毁. 有限绘制记录随 [D03-T03](../Docs/Developments/D03-D05-FramePipeline.md#d03-t03) 引用, 查询/完整在途检查见 [D03-T04 change](../openspec/changes/archive/2026-11-08-establish-opengl-submission-retirement/tasks.md); 各自状态不代替 T05 稳定图像或 Runtime Renderer.

Event 新建/Reset 的零快照 Poll 为 true、Wait 无工作返回, 只表示未捕获待等待提交, 不证明未提交即时前缀完成. 非零快照重新 Set 前先 Reset; Reset 可丢弃 Pending 观察, 不取消提交或撤销其引用. Timer Begin/End 必须在同一 recording, 同 query 同 recording 不重复使用. 未配对 Close 拒绝正常提交, 失败/放弃点仍保留到原包退休, 之后才可 Reset. 已解析结果保持稳定, 显式 Reset 或下一次合法 recording Begin 才消费旧结果; Pending 使用不得覆盖.

每 Device 最多 256 个 CPU Event 观察者, 最后 Release 归还对象额度. 计时存储预算为 512 个实际名字/256 对, 包引用和待删除名字仍占容量, owner 实际删除或最终失效退出才归还. 时间差依实际 counter bits 的模周期计算, 合法区间小于该周期. 正常帧先 Poll 后 Get, Poll 为 true 后的 0 秒也可能是有效测量. 已接受区间的显式 Get 到期有诊断. 客户端取值由唯一 ContextState 解绑 query buffer.

ContextAccess 的 user/isCurrent 和 MessageCallback 借用到所有 Device CPU 引用结束; 直接工厂调用方保留根 owner, 收拢资源和额外引用后在 owner 线程 ShutdownDevice. CPU final Release 只转移创建时预留的删除记录, 真正 glDelete 由 owning/current 线程收集. Normal 与 ContextUnavailable 明确区分当前 context 删除和外部 owner 随后销毁不可用 context 的退出; 后者不发布 GPU 完成. 普通缺少 current 不自动切换模式.

Host 的 GetDevice 只在 owner/Ready 返回 Validation 借用. 调用方先停止/join 使用者并释放外部资源及额外 Device owner; 纯 CPU 预检核对 validated==1、raw==已知根数+内部唯一 wrapper 数及每个资源的精确内部 holds. 不满足时 ResourceInUse 在 teardown 前拒绝且可重试. 通过后 drain -> Validation -> raw -> adapter -> input/context/window. RhiDrainPending 停止新工作并保留全部 owner/context 供重试; 析构仍有外部 owner 或未完成 drain 属于致命合同违例. 回调先保存有界主错再写 Diagnostics, 不从 severity 推断 context loss. 无可靠 fence 只在受控退出尝试一次 glFinish, 驱动调用无硬实时保证; 再次失败/确认不可用后只撤销 CPU 状态并由 owner 最终销毁 context, 不发布假完成.

## 固定输入

首次存量审查的 CR-001/002/003 修正属于项目局部正确性差异: Validation 在 descriptor-set registerSpace 超限时于映射访问前拒绝; Pipeline 汇总使用普通数组, Shader 工作 vector 使用可抛出的 count 构造, 保留普通 CPU 异常传播; 两处纹理子资源长度检查直接计算受支持默认分配器的可表示上界, TextureState 的空表以 count=0 构造使 Debug proxy 分配失败进入 tracker 的 sticky-error 边界. 这些修正不改变公开 StaticVector 的元素操作前提、固定来源或原生支持范围. 方法与独立复核状态见 [整改 design](../openspec/changes/archive/2026-11-03-fix-validation-cpu-boundaries/design.md) 和 [审查闭环留存](../openspec/changes/archive/2026-11-03-fix-validation-cpu-boundaries/tasks.md#review-loop-closeout).

同轮逐分配点检查还确认 MSVC Debug 的私有 hash 表在 noexcept 内分配 proxy: Validation 的逻辑位置/输入/提交去重集合改为 std::set, tracker 的两个状态索引改为 std::map. 比较仍基于完整语义字段或资源地址身份, 生命周期和错误边界不变; 删除仅供私有 BindingLocationSet 使用的 hash 特化, 公开 RHI hash 保留. 这是已实测的 CPU 故障路径修正, 不宣称更快或更低开销.

来源为 NVIDIA-RTX/NVRHI commit `6b96fb03e07539f08327aea76c56d55f1de9d906`, 原始 HeaderVersion 为 27. MIT 版权及许可保留在每份移植头开头; 完整来源许可见 [参考快照许可](../ThirdParty/nvrhi/LICENSE.txt). 下表路径相对 ThirdParty/nvrhi; SHA256 对 UTF-8 内容仅规范化 CRLF 为 LF, 保留 BOM、空白和注释, 不等于 Git blob 或整个源码 zip 的哈希.

| 来源 | 目标 | SHA256 (LF) |
|---|---|---|
| `include/nvrhi/nvrhi.h` | `RHI.hpp` | `6fe801bd3ea0d039798065c80fdefabbcfcc4d30ebf3941dab9696529ffadcf8` |
| `include/nvrhi/common/resource.h` | `Resource.hpp` | `479a9a61586b4ba460fc936e24a469901ab8731311b421109bb4747c2ed1be30` |
| `include/nvrhi/common/containers.h` | `Containers.hpp` | `6df5867f3755b3e6456fbdf4dba8c40bc35a0f643622d5cd720263a28f894db4` |
| `include/nvrhi/nvrhiHLSL.h` | `ShaderTypes.hpp` | `4ac8f5407131320645d2301bfa025b4a66fa5f72a517f1e89453bf107320ef8f` |
| `include/nvrhi/utils.h` | `Utils.hpp` | `929ddbafcd6d18601745980656b5acced38f3d7a3faf409c95997fdd65a08a93` |

来源输入改变时重新审查映射与全部差异, 不自动接受漂移. ThirdParty/nvrhi 始终仅作参考, 正式 target 不 include 或链接该目录. 复核方法及实施证据见 [本次 change](../openspec/changes/archive/2026-10-25-establish-rhi-public-contract/tasks.md); 不在 CMake 运行移植脚本或哈希门禁.


D02-T02 的十个实际输入如下. 本表登记固定来源, 当前定义归属见下方. MIT 通知逐文件完整保留, 来源许可同上.

| 来源 | 目标 | SHA256 (LF) |
|---|---|---|
| include/nvrhi/common/misc.h | Common/Misc.hpp | `15dc45aac6328db04ddcb8b1ed863a5441414192b6c81006dad6fcd91fdf4a49` |
| src/common/misc.cpp | Common/Misc.cpp | `b89291c78a31c13c61e02bb870b1dbcf19e333f717786c0ea959a2ea19924c99` |
| src/common/format-info.cpp | Common/FormatInfo.cpp | `e5a4240cf19c050c7ac3088ab4486fc4089e64634b6e9f6581cfe02ddb346908` |
| src/common/utils.cpp | Common/Utils.cpp | `92e0c334a6bc51b179f92e0c9cb2c701e8aae9c9095e54726ea8cc562eb1cb04` |
| src/common/state-tracking.h | Common/StateTracking.hpp | `01400f8bc5cbc5b0d52b546e45a35ed66c79d8a4c98cc8b17e6af05c9d325fff` |
| src/common/state-tracking.cpp | Common/StateTracking.cpp | `db3af0fd2e64f342908d04c7f1d10c8bbba003b209cff8ea3892a2f229d80759` |
| include/nvrhi/validation.h | Validation.hpp | `b224d5d4484554207261b864dcd0974845f104fffc1881952dd12a21ec16ebdc` |
| src/validation/validation-backend.h | Validation/ValidationBackend.hpp | `6c935cc88c44518734b06ceebdc9aea9941726308fc7592f9e3205d3a2b7efb9` |
| src/validation/validation-device.cpp | Validation/ValidationDevice.cpp | `b2fc3a065ffbae6f5b6401ba17c4aa602224fd2be6f8d22521cef68a10581264` |
| src/validation/validation-commandlist.cpp | Validation/ValidationCommandList.cpp | `3a07c1a0e9dc08725f2ad750ed99cddb6e235334a7af7f7d23dd4762278bd5e1` |

排除 dxgi-format.*、aftermath.* 的原生/可选 SDK 实现; versioning.h、resourcebindingmap.h 不在本闭包 include 链中, 随真实 backend/提交消费者接入. 完整 Validation/扩展声明继续保留. 实施方法与证据见 [Common/Validation change](../openspec/changes/archive/2026-10-26-establish-rhi-common-validation/tasks.md).

## 完整改名规则

- 项目根命名空间 `nvrhi` 映射为 `Physara::RHI`. 子域完整映射为 `utils→Utils`、`rt→RT`、`rt::cluster→RT::Cluster`、`coopvec→CoopVec`、`validation→Validation`; 私有共享子域 `input/profile→Input/Profile`. 项目域各段统一 PascalCase, 缩写 RHI/RT 保持项目拼写. 不提供旧域 alias; `std` 及其 hash 特化等外部协议保留规定名称.
- 只对源声明的接口类去掉 I: Resource、Heap、Texture、StagingTexture、SamplerFeedbackTexture、InputLayout、Buffer、Shader、ShaderLibrary、Sampler、Framebuffer、OpacityMicromap、AccelStruct、BindingLayout、BindingSet、DescriptorTable、GraphicsPipeline、ComputePipeline、MeshletPipeline、EventQuery、TimerQuery、Pipeline、ShaderTable、MessageCallback、Device、CommandListLifetimeTracker、CommandList. 构造/析构、继承、前置声明、Handle 和全部类型引用同步映射; 不对其他 I 开头标识符做猜测.
- 非标准协议的普通函数将首字母改为大写, snake_case 自由函数 `hash_combine` 改为 `HashCombine`; 包含 CommandList 的 `draw/dispatch/resolveTexture/commitBarriers` 到 `Draw/Dispatch/ResolveTexture/CommitBarriers`, 不限于动词前缀匹配. 来源已为 PascalCase 的名称保留. 根据函数声明/调用位置改名, 同名 `width/height` 数据字段和参数保持原样.
- `static_vector` 改为 `StaticVector`; 其模板参数 `_max_elements` 改为 `Capacity`, 容量常量 `max_elements` 改为 `MaxElements`, 内部别名 `base` 改为 `Base`.
- 标准容器操作 `at/front/back/data/begin/cbegin/end/cend/empty/size/max_size/fill/swap/push_back/pop_back/resize/emplace_back`、标准 aliases、`std::hash` 与运算符保留; 不提供另一套同义 API. 静态工厂如 `Texture_SRV` 保留与上游协议类型对应的拼写.
- `c_` 常量去掉前缀, cluster 的 `k` 前缀常量去掉 k; 枚举项和值保持上游拼写及数值. `NVRHI_*` 宏统一改为 `PHYSARA_RHI_*`, 导入导出条件不扩展为本轮 DLL 构建能力.
- 句柄/容器内部成员 `ptr_/m_refCount/current_size/m_commandList` 分别改为 `m_Pointer/m_RefCount/m_CurrentSize/m_CommandList`; RefCountPtr::Create 的局部 Ptr 改为 ptr. descriptor 字段和原有纯数据记录字段不改名.
- 通用/Validation 新增映射为 checked_cast→CheckedCast、hash_to_u32→HashToUInt32、align→Align、arraysAreDifferent→ArraysAreDifferent、arrayDifferenceMask→ArrayDifferenceMask、unwrapResource→UnwrapResource、calcSubresource→CalcSubresource. c_FormatInfo→FormatInfoTable 避免遮蔽类型, g_GraphicsShaderStages/g_MeshletShaderStages→GraphicsShaderStages/MeshletShaderStages, kOperationTypeStrings→OperationTypeStrings, m_type→m_QueueType, 私有列表枚举 INITIAL/OPEN/CLOSED→Initial/Open/Closed. Range/BindingSummary 的 Empty/Any/OverlapsWith 是领域方法, 不沿用标准容器命名例外. cpp 私有 helper/表放在所属具名模块域内, 以 static 表达内部链接; 跨文件声明在相应头和领域域中, 不用匿名域或仅用于收纳 helper 的新域.
- 只替换代码标识符及引用方法名的弃用诊断, 不在字符串/注释里盲替换普通英文词. 许可和来源注释保留, 新适配说明用中文. 格式采用项目的 4 空格、Allman、120 列与控制体大括号; 大主头保持单一来源合同, 规模评审见 design.

## 限定适配与行为前提

1. 五个头补齐直接标准库依赖、改写模块内 include; ShaderTypes 保留跨语言条件并补 C++ 整数头, 本轮只验证 C++20/MSVC profile.
2. `HeaderVersion` 保留 27, `OriginalHeaderVersion=27` 识别来源; GraphicsAPI 末尾追加 `OpenGL=3`, 既有 D3D11/D3D12/VULKAN 仍为 0/1/2. 不声明 NVRHI 二进制 ABI 兼容, 不新增 GL 对象类型或工厂占位.
3. 绑定项相等和哈希纳入 `arrayElement`, 公共字段及按 type 选择的有效 subresources/range 均按语义比较/组合. 不读取不同活动 union 成员、reserved 或 padding. None/Sampler/AccelStruct 无范围载荷参与 key.
4. 绑定集合相等和哈希纳入 `trackLiveness`, bindings 顺序有意义. 相同 key 的 hash 相同; 不同 key 可以碰撞, equality 必须正确区分.
5. 资源裸指针为借用. RefCountPtr 的 copy/retain 增加引用, move/Attach/Create/Detach 按源合同转移, Get/箭头不增引用. 引用仅保护 CPU wrapper, 不证明 GPU 完成, 原子计数不表示资源内容可以并发修改.
6. BindingSetItem 默认构造及 HeapDesc::type 等来源无默认值字段保持暂存前提, 须先通过工厂/赋值完成初始化. key 的 type/活动载荷匹配不等于已通过未来 Device/Validation 的资源、范围或能力验证. 进入窄字段的外部值须在 builder 之前受检.
7. StaticVector 保持合法容量/索引及元素操作前提, 包括原数组槽的保留/重置语义; 不静默扩容, Release 不允许越界调用. 标准协议和暂存构造的保留只限于本次移植边界. T01 归档时保留的小写源子域已由本次统一域映射取代, 历史记录保持原状.
8. 经维护者确认, initializer-list 构造补 Base() 初始化, 与默认/尺寸构造一致; 防止部分填充的标量/指针容器在整数组 swap 中读未初始化槽. 布局、逻辑内容和容量不变, 不作性能结论.

上述非机械差异的原因、范围、替代方案和验证见 [design](../openspec/changes/archive/2026-10-25-establish-rhi-public-contract/design.md). 不据此普遍允许重写来源算法.

D03-T02 对同一 Validation 增加三个 GL 准备适配: 顺序布局按 Pipeline 位置解释有效 set, 显式布局沿 registerSpace; Texture_SRV 允许受支持 array/cube storage 的显式二维单层 view, 仍检查范围/格式并由 backend 落实原生兼容性; 两种图形工厂共用描述校验, framebuffer 重载保留实际对象到 backend 归属检查. 其它 API 的寄存器空间与维度规则不变, 不增加对象 registry. 修正与复核状态见 [Shader/Pipeline change](../openspec/changes/archive/2026-11-06-establish-opengl-shader-pipelines/tasks.md#review-retention).

D02-T02 的当前有限差异及前提:

- Common 的 TextureSubresourceSet 用剩余计数计算交集, 不作 base+count; 越界 base 产生空交集, oversized count/whole sentinel 保留 clamp, 非数组仍为一层. BufferRange 保留 byteSize=0 的剩余区间含义.
- TextureSlice/FramebufferInfoEx 只消费已验证的描述和 mip<32, 头中写明前提; matrix stride 检查 size_t 乘法表示能力. 私有 Align 要求非负/二次幂/可表示加法, array mask 使用 uint32_t{1} 移位. 这些 helper 不代替外部输入校验.
- BitSetAllocator 在分配前以 length_error 拒绝 capacity>INT_MAX, 零容量有效且耗尽, 固定容量不增长. 循环索引用 size_t 后证明可窄化, 同步模式用 RAII 条件锁; 非法 Release 索引仍忽略. RangeChecks 的 Debug/Release 最大整数、拒绝前无大分配和并发活索引唯一性验证这些差异.
- StateTracking 保留来源的有效状态/UAV/用途合并算法, descRef/extension/callback 借用且单写者. 索引用 size_t 并检查所需描述/range/state 和存储表示能力; Unknown 前态、永久状态冲突和本地存储失败置 HasErrors. 错误 recording 不可发射, Reset 丢弃全部记录/存储且不发布 metadata. 待永久状态也约束后续请求并阻止 keepInitialState 回退, 包括来源遗漏的 buffer permanentTransition 标记. Submitted 要求依赖已消费且整体预检通过后一起发布 metadata, 随后释放工作集; 不表示 GPU 完成. TrackerChecks 同时覆盖有效输入、失败/取消和 clean reuse.
- Validation 工厂先拒绝 null Device/callback 和未知 API, 成功包装保留底层 Device 引用; 列表保留底层列表及父包装. 借用 callback 不抛出/不重入且寿命覆盖包装, 设备按底层线程合同、列表单写者. 工厂和列表包装自身 bad_alloc 返回空并以无分配诊断报告, 普通 CPU/string/container 异常可传播. 诊断包含原因、操作和 source_location; 底层空/false/0 原样传递. 析构释放 open immediate claim 并在父包装仍存活时先释放底层列表, 不隐式 Close/Execute/等待 GPU.
- 初始 OpenGL 策略在 Device/CommandList 共同的私有 profile 中判定, 无第二份 caps/cache. 27 个 Feature 仅 ConstantBufferRanges 可委托底层, 其余 false 且不改 output; 已知格式仅转发实际 flags, UNKNOWN 无支持. Graphics/immediate 以外、heap/virtual/sparse、bindless、RT/Mesh/feedback/CoopVec 及专属 Shader/raster/VRS/共享资源扩展拒绝. 当前仅有 D3D/Vulkan 原生对象标识, 对应 native-handle imports 拒绝. ShaderLibrary 可提取普通及扩展阶段, 来源 Validation 不包装其 GetShader; 初始 GL 关闭这一未受检入口, 普通 Shader 通过受检的 CreateShader, 库能力随真实消费者接入并验收. 创建/查询/mutation/void 及复用现有 pipeline/bindings 的状态入口共同检查, 不先读取专有 payload. IsAftermathEnabled=false, 引用 getter 报告后抛 logic_error. 现有 D3D11 忽略 registerSpace、Vulkan 要求 descriptor-set 标记等分支保留, GL 的 logical spaces 不被合并.
- 经维护者确认, 修正固定源 validation-device.cpp:309 的 sampler-feedback native-handle 工厂自递归, 仅在来源允许的 D3D12 分支改为底层一次委托并保留 handle/失败结果; GL 的 Unsupported 拒绝不变. CPU recording double 的调用/参数/空结果回归验证此局部差异, 不声称原生 D3D12 支持.
- Release 输入检查先于解析/转换/委托. 共用私有 Input 规则集中 Texture/Buffer 的维度、mip、格式、flags、范围与状态条件, 创建和命令消费同一事实; 绑定 validator 在创建和复用已有集合时共享, 不新增可变 registry/caps cache. Resource* 的 Texture/Buffer/Sampler/反馈/AS 类型检查在所有配置使用 dynamic_cast. 只读取 type 对应的 union 载荷, 校验 view、arrayElement、slot/type/layout 与 push constant size. 合法请求保留一次委托, 参数错误、缺少格式能力分别为 InvalidArgument/Unsupported, 一个失败操作只报告一次.
- buffer/heap 显式区间以 size<=capacity-offset 检查. Texture slice 先证明 mip<32 与范围, 按 block/row/depth pitch 检查最小可表示 footprint. Framebuffer 多附件检查 mip 尺寸、层级、sampleCount/quality, 状态检查 vertex/index/indirect range、固定枚举、viewport/scissor 和绑定对应. Validation 检查公共 staging 描述、方向和精确区域. 实际 Device 归属、样本集合、映射借用及录制完成由后端确认.
- 外部值进入 builder 的窄字段前仍须检查, 本层无法恢复已截断的原值. Utils 自动 layout 生成保留来源的每槽单元素前提, 数组由调用者提供现有匹配 layout. Vertex attribute 不臆造设备 stride/offset 上限, 允许可表示的零步长和较大相对偏移; viewport 深度端点分别受 [0,1] 限制, 不额外禁止反向范围. 资源描述与参数均须先初始化, 例如值初始化 GraphicsState, 再填充实际使用字段.
- 列表批次先检查数量/包装身份/queue/Closed/重复项并准备全部暂存, 再统一消耗状态并委托一次. 拒绝或自身预检分配失败保留全部 Closed, 后项失败不消耗前项; 委托后的 0/异常不恢复重放. MSVC Debug 的容器构造也纳入分配失败边界, 空 batch 按来源直接返回 0. immediate claim 以原子 CAS 获取, 关闭/析构只释放一次; 底层列表先于父包装释放, 不补执行. BitSetAllocator 的容量检查放在 vector 成员的构造参数求值中, 先于其 Debug bookkeeping/数据存储; 私有数组比较使用 size_t 遍历, 不截断逻辑序列长度.

完整理由与适配边界见 [通用层 design](../openspec/changes/archive/2026-10-26-establish-rhi-common-validation/design.md), 实际结果见其 tasks. 不将本表的 CPU/metadata 合同解释为原生支持或 GPU 完成.

Tracker 的两张 map 按需在 optional 中构造, Reset 销毁它们并清空/释放 vector 容量. 这避免 MSVC Debug 空容器 swap 的清理分配; 故障注入覆盖 Reset 和 Submitted 的无分配清理, 未推广到其他标准库.

Tracker 的四个空 vector 以 count=0 构造, 避免当前 MSVC Debug 默认 noexcept 构造在 proxy OOM 时终止, 使 native Open 的 owner 可捕获失败. 不改动通用状态算法或公共数据布局; 相关差异与验收见上传 change 的 design/tasks.

View 检查保留来源已有的 typeless stencil SRV 对: D24S8→X24G8_UINT 和 D32S8→X32G8_UINT, 依据为同快照的 common/dxgi-format.cpp 与 vulkan-texture.cpp. 不把 stencil-only metadata 误判成深度布局不兼容; 格式/采样能力仍查询底层, 错误对、非 typeless 和其他 view 用途不放宽. T03 已原生验证本包单层附件 view 的兼容性; stencil SRV 导出与内容访问未启用, 不由通用 metadata 检查推导为已支持.

## 外部定义归属

通用定义已链接交付如下; 后端方法不应用成功空操作补齐链接:

| 声明 | 当前定义/后续归属 |
|---|---|
| VerifyHeaderVersion、TextureSlice/TextureSubresourceSet/BufferRange 的 Resolve、IsEntireTexture | `Common/Misc.cpp`, 已实现 |
| BlendState/RenderTarget 的 UsesConstantColor、FramebufferInfo/Ex 的外部构造 | `Common/Misc.cpp`, 已实现 |
| CommandList::SetResourceStatesForFramebuffer、CoopVec::GetDataTypeSize/GetOptimalMatrixStride | `Common/Misc.cpp`, 已实现 |
| GetFormatInfo | `Common/FormatInfo.cpp`, 已实现, 仅 metadata |
| Utils 的自由函数、BitSetAllocator 构造/Allocate/Release | `Common/Utils.cpp`, 已实现 |
| Validation::CreateValidationLayer 及完整 Device/CommandList 包装 | `Validation/ValidationDevice.cpp` / `ValidationCommandList.cpp`, 仅通用层 |
| Device 纯虚方法 | OpenGL/Backend.hpp 及其 cpp 的完整 68 项闭包, 已实现资源与明确拒绝见上表 |
| 即时 CommandList | OpenGL/CommandList*.cpp 的 61 项闭包; 正向子集与明确拒绝见上表 |
| 其它未交付对象、AftermathCrashDumpHelper | 后续实际执行/可选能力工作包; 当前工厂拒绝, 不提供占位实例 |

ScopedMarker 和 descriptor 的头内转发仍需满足其调用对象/外部定义前提, 不因函数体在头里就保证所有使用方式可链接. 公共头不依赖 Core、Platform、Editor、GLFW、GLAD、ImGui 或 Vulkan SDK. 构建/运行说明集中在 [Build](../Docs/Build.md), 当前工作包状态见 [Developments](../Docs/Developments/D00-D02-Foundation.md#d02-t02).

<a id="vulkan-profile"></a>
## Vulkan 设备基础与来源

依据 [NVRHI 6b96fb03e07539f08327aea76c56d55f1de9d906](../Docs/Reference/NVRHI/SourceIndex.md#na) 与 [MIT 通知](../ThirdParty/nvrhi/LICENSE.txt)。表内来源相对 `ThirdParty/nvrhi`。沿用本文件的 SHA-256 口径，仅将 CRLF 还原为 LF，保留其它字节。摘要标识本地固定输入的内容，不含 Git blob 头。复核时先对照快照与记录，输入变化须重新审查。参考目录不进入生产编译。公共头、Common 和 Validation 的对应关系沿用上表。

| 来源 | 对应位置或移植边界 | SHA256 (LF) |
|---|---|---|
| `include/nvrhi/vulkan.h` | Vulkan.hpp 创建记录与 Vulkan/Queue.cpp 队列借用 | `77a550f9f414474f991175510f0ae8019668473ecbf8233dd1be4ae9e57958ea` |
| `src/common/versioning.h` | Vulkan/CommandBuffers.cpp 版本槽和物理录制身份 | `fe6fb46c5458893ef94a442a93fb8ac183c276ea6d4aabe7546a52679cef15f0` |
| `src/vulkan/vulkan-allocator.cpp` | Vulkan/Memory.cpp 内存选择和绑定 | `403c4533ee2594035402e33392e9baa0af09f812b04ffcbf14b98d85d2a7c5a4` |
| `src/vulkan/vulkan-backend.h` | Vulkan.hpp、Vulkan/Device.hpp 分发与资源设备，Vulkan 下 Shader、Bindings、Pipeline 私有头 | `6e91f94aa4156f1f7c8a230b32f4a8fb65318be07ebd03897398eac4aaaed1c0` |
| `src/vulkan/vulkan-buffer.cpp` | Vulkan/Buffer.cpp 映射和版本存储，Vulkan/CommandBuffers.cpp 写入、复制与版本 | `49b9a0614231961186ba53ba50372fd5ade92984c59a4b713cde09eec4e5d460` |
| `src/vulkan/vulkan-commandlist.cpp` | Vulkan/CommandList.cpp、CommandStates.cpp、CommandListExtra.cpp | `2538ac2159413c35bf9d1dc6a369d14cbef93db40ca8f26a0e770bb3da15d03a` |
| `src/vulkan/vulkan-compute.cpp` | Vulkan/Compute.cpp 计算管线，Vulkan/CommandBindings.cpp 调度 | `4cb17c59546f86084a7ff2227e0bf644559eb1335c6abaf088024744eebcebf0` |
| `src/vulkan/vulkan-constants.cpp` | Vulkan/Capabilities.cpp 格式子集，Vulkan/Synchronization.cpp 状态 | `674136e027e429ea37911eaf22ed757191843c754fc4670561a93c568585aa1a` |
| `src/vulkan/vulkan-device.cpp` | Vulkan/Profile.cpp 实际启用条件，Vulkan/Device.cpp 与 Unsupported.cpp 资源入口和拒绝边界 | `34340f97c327234a1dc6f02c0c1a7febb17243393640b26e8ffb2129a01c0ef7` |
| `src/vulkan/vulkan-graphics.cpp` | Vulkan/Framebuffer.cpp 附件，Vulkan/Graphics.cpp 图形管线，Vulkan/CommandGraphics.cpp 绘制 | `f684ea661ec469b5a7d8d60696d1ab2260a33d40b2ddedb3b8d0c0f01b25eb3c` |
| `src/vulkan/vulkan-meshlets.cpp` | 排除 Mesh | `4e988221b08c8df90a30ae1d02552c015ba066453c5b067fd7a54a052b4b797d` |
| `src/vulkan/vulkan-queries.cpp` | Vulkan/Queries.cpp 时间戳与事件 | `112881dbd2098502c07b4e069ae14da5f1638137a9899b90e9dfb27ba7f3765f` |
| `src/vulkan/vulkan-queue.cpp` | Vulkan/Queue.cpp 提交与退休 | `0cf4b49a0e97d5ae69d3fa43ef629200dfc18628db5b8d9aedd0a987d434cc1e` |
| `src/vulkan/vulkan-raytracing.cpp` | 排除 RT | `13ca1634a46f13ba676f3a4a5cdf71dece9ad3493a5488aca674a488287fd675` |
| `src/vulkan/vulkan-resource-bindings.cpp` | Vulkan/Capabilities.cpp 限额, Bindings.cpp 普通布局和集合, Pipeline.cpp 管线布局 | `2ddd6255cb0aa9dd7e8413a31283c77377f8c83719d77bba6e41c3fd3bd23fed` |
| `src/vulkan/vulkan-shader.cpp` | Vulkan/Shader.cpp 模块与顶点输入 | `eeae5421645c1391f057c5b1e0c25211673e961b8056075e7c430756ca59583c` |
| `src/vulkan/vulkan-staging-texture.cpp` | Vulkan/CommandTextures.cpp 双向 staging | `65b7377b07ec4b8f70d549b401435ff9b69b45193596e8fa2f1dd04f329d44a7` |
| `src/vulkan/vulkan-state-tracking.cpp` | Vulkan/Access.hpp、Synchronization.cpp 范围与同步 2 | `943cf750732b276566c34128e0f74ae9a4fe3e41dd7ab5aafdb5615af2459975` |
| `src/vulkan/vulkan-texture.cpp` | Vulkan/Texture.cpp、Sampler.cpp 图像与采样，Vulkan/CommandTextures.cpp 上传 | `d0b26600c760f3be330fcda091e17aa64f9ad3ab0c08d0f9071400523fb3035c` |
| `src/vulkan/vulkan-upload.cpp` | Vulkan/CommandBuffers.cpp 录制独占的上传块 | `e81ee50657b52bc75568b26aea9837bf0b22377597c744496b798b5222bf8b0e` |

沿用 `Physara::RHI`、去接口前缀和方法首字母大写规则。Vulkan 后端域为 `Physara::RHI::Vulkan`，原生函数指针、枚举及结构字段保留 Vulkan 拼写。T01 复用格式对应关系和设备接入条件，查询与拒因实现为本项目代码。窗口呈现与产品整帧接入分开验收。

| 来源与差异 | 责任和验证点 |
|---|---|
| device 的默认动态分发初始化受共享库宏保护。vulkan.h 的 graphicsQueueIndex 是队列族 | T01 静态库显式借用 loader，按实例与设备解析。核对族索引和族内下标 0，缺入口不发布结果 |
| resource-bindings 的普通布局与 bindless 分支独立 | T01 按可见阶段及全布局计数，有限集合不启用 indexing。T04 以真实管线及绑定核对 |
| constants 将 Common 映为 UNDEFINED，UI 与材质却要跨帧保留 Common 内容 | T03/T05 区分新存储和保留布局，以局部更新后的未改像素验收 |
| buffer 的普通 Map/Unmap 未覆盖缓存维护 | T03 记录内存 flags 与 atom、验证对齐范围，T05 核对主机依赖及条件 flush/invalidate 后的真实读回 |
| state-tracking 的空 barrier 路径会提前返回 | T05 在复制入口独立退出 rendering，以 Draw 后无需状态变化的 copy 验证 |
| queue 捕获 DeviceLost 仍能返回已分配的编号，device 随后通知 executed | T05 锁存 Fatal，失败 ID 不确认、不等待，核对历史与引用。T01 仅验证原生信号提交 |
| buffer 的 versionSearchStart 未由槽 CAS 保护 | 首发单线程录制。T05 核对槽复用与在途保护，并行前另审游标及共享状态 |

### 能力判定与消费

通过独立静态目标 `PhysaraRHIVulkan` 包含 [Vulkan.hpp](Vulkan.hpp)。[Platform 私有入口](../Platform/VulkanLoader.hpp)在 GLFW 有效时借入系统分发函数及窗口扩展，宿主创建实例并传入本次真实参数，按物理设备分别调用 `InspectAdapter`。保留设备、驱动和 UUID，枚举序号只在本轮有效。创建或更换窗口后按新 surface 查询。未传窗口只能判定设备侧条件，窗口查询失败保留其原始原因。

- `PlanDevice` 要求 loader、实例、设备满足 Vulkan 1.3 核心路径。同一族的一条队列承接 Graphics、Compute 与传输。窗口请求另需同族 present、实际窗口扩展、交换链扩展、R8G8B8A8_SRGB 与 SRGB_NONLINEAR 配对、颜色附件与双向传输。若所有族都不支持该 surface，立即结束窗口查询并保留设备侧结果。宿主按实际 extent 与混合需求继续核对图像条件。
- `InspectImage` 分开检查同格式最优平铺的用途、标志、形状及样本集合。普通附件不要求所有存储能力。二维数组按层、cube 按六面计算。产品为单样本。MS 维度仅核对资源限制，着色器可请求逐样本读取，不能请求线性过滤。线性 blit 只接受单样本颜色图像。
- `CheckLayout` 接收按角色筛选的显式集合或顺序集合，t/s/b/u 偏移 0/128/256/384，逻辑 set 3 至少需 4 个位置。按集合可见性、全布局和颜色输出检查限额。完整材质与体积折射组合需 19 个片元可见采样器，核心 GBuffer 需四个同时使用的颜色附件。活动 IR、缓冲实际范围、顶点与间接批次、工作组仍须分别核对。以具体消费者的全部检查为准，不能从一个 UI 布局判定完整渲染支持。
- `CreateProfileDevice` 复核所选请求，基础功能为 timelineSemaphore、dynamicRendering、synchronization2、multiDrawIndirect、drawIndirectFirstInstance、透明合成与 TAA 标记双附件所需的 independentBlend，以及按实际需要并确认支持后申请的 shaderStorageImageExtendedFormats 和 depthClamp。窗口请求启用 VK_KHR_swapchain，原生呈现宿主另需下述维护功能。成功后设备归调用宿主，先结束设备工作与子对象，再释放设备、实例和 loader。失败不返回部分设备。查询报告的可选扩展、内存 flags、计时位数和周期均不授予操作支持。

<a id="vulkan-resources"></a>
### Vulkan 资源和视图

[资源工厂](Vulkan/Device.cpp)从一次成功创建借入设备。宿主为同一逻辑设备串行装配一个直接 Device，持有原生环境和诊断到最后子对象释放之后。资源持有直接设备，Validation 另行保活它。实际原生对象只按 ObjectTypes 对应类型借用，不增引用。传入窗口以外的原生对象、虚拟堆、共享与稀疏资源、设备地址和未交付操作走[拒绝路径](Vulkan/Unsupported.cpp)。

| 入口 | 已接入的范围及与固定来源的差异 |
|---|---|
| [内存](Vulkan/Memory.cpp) | 每个自有 Buffer 或 Image 用一份分配，偏移零。核对内存类型掩码、实际大小与对齐、专用分配条件、单次及设备计数上限。分配仅在绑定成功后随资源交付。借入窗口图像不查询或释放其内存 |
| [缓冲](Vulkan/Buffer.cpp) | 保留顶点、索引、常量、结构化、raw 存储及间接参数角色，结构化写需显式 UAV。宽度以逻辑字节计，绑定子范围按元素和设备偏移独立检查。volatile 使用主机可见存储，按动态 UBO 偏移与缓存原子对齐版本，保留原 byteSize、cpuAccess 和 maxVersions。范围哨兵展开后必须覆盖整版逻辑字节，普通常量可按公共和设备对齐要求使用子区间。实际版本随录制占用至退休 |
| 主机访问 | 仅专用 Read 或 Write 缓冲，保持句柄至配对 Unmap，操作串行。映射覆盖全部自有分配，调用者仅访问逻辑区间。按实选类型，非 coherent 在写后解除前 flush、读指针交付前 invalidate，范围扩至所需原子或分配末尾。刷新失败封锁存储。设备已占用的分配不允许冲突映射。读回由命令关闭建立 HOST_READ 依赖，并等对应提交完成 |
| [纹理](Vulkan/Texture.cpp) | 最优平铺二维、数组、六面 cube 及受限 MS 存储按目标、样本和用途精确检查。可变解释限显式 typeless 的 RGBA8_UNORM 与 SRGBA8_UNORM。存储图像限单样本二维或数组的 R32_FLOAT、R32_UINT、RGBA8_UNORM、RGBA16_FLOAT，受原生能力限制。Common 保留已有内容时按 GENERAL 交接，新建存储和清除元数据不承诺内容有效 |
| 视图 | 先检查显式范围，按格式、维度、层级、分量和用途复用。GetNativeView 未给用途时优先采样，随后为存储或附件，显式只读深度使用深度附件。仅采样继承默认分量映射，存储与附件使用恒等映射，拒绝显式非恒等覆盖。每纹理最多保留 256 个不同的公开借用视图，用尽后拒绝新解释。视图先于父图像释放 |
| [采样器](Vulkan/Sampler.cpp) | 独立过滤与寻址，标准和比较 LESS。Border 限浮点透明黑、不透明黑或白。未启用各向异性、MirrorOnce 和 min/max 缩减，不近似替换 |
| [帧缓冲](Vulkan/Framebuffer.cpp) | Validation 保留附件的公共范围、格式解释、角色和组合检查。Vulkan 按实际图像用途和选定子资源检查单层单 mip 附件，格式重解释时另核对目标格式的附件能力。组装不重查整张二维格式能力表。动态渲染持有实际纹理与独立短期视图。兼容信息按格式顺序与样本表达。没有传统 VkFramebuffer 或 VkRenderPass |

[Validation 的纹理创建入口](Validation/ValidationDevice.cpp)检查公共描述。Vulkan 由创建入口在调用驱动分配前，按实际维度、格式、标志和全部用途执行 InspectImage，避免二维基线探查无关用途或掩盖原生失败。公开 QueryFormatSupport 逐项返回已核实的二维能力。正常缺项不发故障诊断，原生查询失败保留首次操作名与返回码。其它后端沿用原有校验。原生入口负责所属设备、组合能力、显式范围与设备限制。最后引用允许跨线程释放，使用方须先结束对对象的访问。CPU 引用不能证明 GPU 完成。资源创建不表示命令列表、StagingTexture 传输或设备可见性已交付。

<a id="vulkan-commands"></a>
### Vulkan 录制与队列

宿主保持逻辑设备和回调有效。在同一个 owner 线程上装配、录制、提交、推进完成并关闭。同族单 Graphics 队列承担图形、计算和传输。RHI 和窗口宿主分别维护时间线，同一原生队列由宿主串行使用。通用录制不取得窗口图像或呈现信号。

| 接口 | 实际行为及边界 |
|---|---|
| [逻辑列表](Vulkan/CommandList.cpp) | 默认即时列表独占打开资格，实际工作在 Execute 时送入 Vulkan。串行非即时列表可重开并放弃未提交的旧录制。每份物理录制独占池、主命令缓冲和入口衔接缓冲。每设备最多 128 份，禁止并行录制和外部 lifetime tracker。打开失败时退还本次申请的资格。错误线程的 Open 或 Close 不改变旧录制，嵌套 Validation 也须保留原来的阶段与占用。动态常量写入错误使本次录制失效，关闭后须重新打开并录制 |
| [状态接管](Vulkan/CommandStates.cpp) | Automatic 从操作推导，Explicit 在命令前提交用途。同组相容读取按缓冲合并，一个缓冲的状态转换不会提前提交其它资源。同一缓冲的不重叠自复制可一次请求 CopySource 和 CopyDest 的联合状态，仍逐端核对字节范围和权限。分两次请求表示顺序转换。GraphManaged 由执行器接管，核对阶段、子资源、精确字节和存储方向。阶段授权替换时重新核对附件。仅采样 D32 按图声明的 final 交付状态。永久约束和原生访问按实际采样用途核对，附加的 DepthRead 标记不授予附件访问。结构化 SRV 的整表绑定与实际读取行分别核对。退出必须撤权并恢复可用录制。跟踪失败不得作为有效工作提交 |
| [同步](Vulkan/Synchronization.cpp) | Common 跟踪状态与恢复要求。物理范围按字节或 mip/layer 保存访问，队列按提交顺序衔接首用。解析永久状态冲突和布局前态后才接受整批。BeginTracking 只声明前态，不产生内容。同一写入已满足的读域可以复用，关闭 UAV 自动排序仍保留传输依赖。所有复制独立结束动态渲染 |
| [绘制](Vulkan/CommandGraphics.cpp)与[调度](Vulkan/CommandBindings.cpp) | 同设备单样本动态渲染、单视口和裁剪、直接和固定数目间接命令、同队列计算。命令按活动接口与集合映射取实参，保留只读深度采样，拒绝写反馈。每次执行重新取得动态版本。顶点取址按分量或打包格式对齐。直接索引绘制按有符号顶点基址和索引宽度检查可达元素。各属性按自己的偏移、步长和宽度换算可读编号。逐顶点属性须有共同顶点。两种间接绘制的逐实例属性须另有共同实例，两组编号彼此独立。直接绘制按首实例和数量检查整段。实际索引内容由生产者保证。间接参数的字节范围由后端核对，图内按声明的页内切片同步，参数生产方须保证 GPU 记录选中的几何位于这些切片内。未接入计数缓冲绘制、MSAA resolve、独立 Compute/Copy 队列或扩展阶段 |
| [上传](Vulkan/CommandBuffers.cpp) | 源字节在调用内复制。四字节对齐且不超过 65536 字节的普通更新可内联，其它更新使用录制独占块，按请求的最小块长和实际字节取大，每设备上传块逻辑总额 256 MiB。volatile 只写零起点、非空且至多 65536 字节的合法前缀，活动块不能越过前缀。槽位记录物理录制身份，批次持有至完成或确定弃用。串行扫描空槽，未启用并行录制 |
| [纹理传输](Vulkan/CommandTextures.cpp) | 按角色清除、按选定层级上传、不同子资源的同格式矩形复制。单样本 RGBA16_FLOAT 二维颜色附件支持按实际线性过滤和 blit 能力逐级生成 mip。多行上传必须显式给出字节行距。staging 行距同时按 64 字节和完整纹素对齐，映射完整单层单级。仅当最新请求是该切片实际最后写入且已完成，才按返回的字节 pitch 读取本次已写矩形，失败不改 pitch。图内复制还须图执行和归还均成功 |
| [事件与计时](Vulkan/Queries.cpp) | 每设备最多 4096 个事件、256 对时间戳。事件捕获最近接受值，零快照无工作。计时须同一份录制配对，待该批完成且两端可用后按有效位数与周期提供秒数。Poll 非阻塞，显式等待单次上限一秒。计时能力不足时拒绝相应请求 |
| [队列](Vulkan/Queue.cpp) | 提交前预留在途存储。授权、集合与资源引用、上传块、版本和查询随物理批次保留。关闭集合自动保活时调用方须持有该集合至完成。定期调用 RunGarbageCollection，正常退出等待最后已接受批次并释放所有引用。提交失败不确认编号。设备丢失锁存 Fatal，可能在途的记录隔离到失效收拢，不能等待失败编号或发布正常完成 |

<a id="vulkan-pipelines"></a>
### D18-T04 绑定与管线

沿 [Vulkan 源映射](#vulkan-profile) 使用同一提交、MIT 通知、命名和 C 分发规则。`vulkan-backend.h` 的设备与子对象关系对应 Device.hpp、Shader.hpp、Bindings.hpp、Pipeline.hpp。沿 `vulkan-constants.cpp` 映射基础格式和固定状态。原生设备与回调仍由宿主保活。下列差异仅限准备路径。

- [Shader](Vulkan/Shader.cpp) 自持 Vulkan 1.1 目标的 SPIR-V 1.3 字节并验证后创建模块。两个后端共用 [canonical 反射](Spirv/Reflection.cpp)，GL 类型与组合单元只在 GL 消费处解释。Vulkan 按入口声明核对顶点属性、跨阶段接口和片元输出位置上限。只有活动片元输出要求对应颜色附件。GL 的 IO 和两端的描述符仍按静态使用筛选。支持 main 的顶点、片元与固定工作组计算阶段。输入按声明展开位置，检查实际顶点格式能力，保留归一化与整数流。未开放库、特化和扩展阶段。
- [绑定](Vulkan/Bindings.cpp) 使用普通集合、每集合独立池、按完整元素写入的固定数组。显式位置可稀疏，顺序位置按管线下标解释。volatile 保留单版范围，按 set、binding 排序，避免照搬上游收集顺序。push 只供直接 RHI，独立于池和产品包。Texture 与 Sampler 分开，精确视图由集合持有。仅供采样的 D32 使用常规采样布局，兼有深度附件用途时才指定深度只读布局。换资源创建新版本，关闭自动跟踪也不解除集合自身引用。
- [管线](Vulkan/Pipeline.cpp) 分开核对实际接口、每阶段可见布局和全布局限额。普通与动态 UBO 在阶段内合计，全布局分别受限。图形以动态渲染和单样本目标准备。现有消费者默认 depthClipEnable=false，按 GL 的目标空间语义显式请求 Requirements.depthClamp。上游可选 EXT_depth_clip_enable 分支不用于本 profile。未申请或未启用时拒绝该状态，默认设备请求保持不变。在负高度视口下，左上目标空间的公共绕序与 Vulkan 正面枚举相反，仅由光栅状态映射转换。纯斜率偏移也启用原生深度偏移。计算分别核对工作组尺寸、调用数及全部共享变量的 std430 字节预算，另查存储权限、图像解释和实际启用项。动态命令值与完成责任见[录制与队列](#vulkan-commands)。
- 同一个逻辑设备最多索引 256 个活跃管线的弱引用。以阶段字节及唯一入口、有效集合映射、输入、固定与动态状态声明和目标兼容字段比较，摘要相同仍核实完整语义。无活动持有即失效，下次准备清理索引，满额时新建独立管线。没有跨设备或磁盘复用。
- [布局诊断](Vulkan/Capabilities.cpp)分别记录布局下标、有效集合、逻辑槽及原生 binding。重复声明保留冲突双方，push 不分配原生 binding。预检和工厂均保留首个可定位原因。

### 原生窗口与呈现寿命

[Platform 宿主](../Platform/VulkanDeviceHost.cpp)复用进程独占、所属线程及输入规则，持有实例、surface、逻辑设备和交换链。队列与交换链图像仅借用。宿主按实际实例依赖和设备扩展选择 KHR 或 EXT maintenance1，再核实特性、创建请求和释放入口。省略维护需求的基础请求不会自动启用该特性。`RefreshSurface` 只在原实例、原设备与同一个已核实的 surface 上更新窗口事实。

[取得与提交](../Platform/VulkanPresentation.cpp)由宿主串行管理。槽号与图像下标独立。独立原生路径清色并交回 Present 布局，取消时只提交取得等待，在确认无设备访问后显式归还图像。时间线记录已接受的工作，整批提交 fence 还保护未被呈现消费的信号量。已入队的呈现另有独立 fence。只有相关责任全部结束，才能复用同步对象或回收[交换链代](../Platform/VulkanSwapchain.cpp)。正常帧和重建不调用全设备等待。

`InspectAdapter` 可选输出已读取的基本属性，便于保留版本不足候选的身份。宿主在切换候选前复制已知驱动、已选队列族及能力差值。关闭接管提交时，`ShutdownPresentation()` 的回执在停止后仍可读取。设备失效只停止正常工作，退出按各槽最后使用的原生证据收拢，不更新业务完成值。已结束设备访问的图像若因表面丢失无法显式归还，仍保留至整代可安全销毁。

在活动取得期间，Platform 私有 `BorrowTarget` 按本代实际图像下标复用[借入包装](Vulkan/Window.hpp)，仅允许颜色附件和传输。取消、提交和呈现仍由宿主处理。宿主终止故障同步关闭已借设备的新工作入口，普通拒绝保留合法取得。已有映射仍须解除，未丢失设备仍执行必要的缓存维护。外部视图使用者须持有纹理，重建前释放本代纹理及其附件，关闭前还须释放独立资源与设备。未收回时分别返回 Retry 或 RhiDrainPending。通用 RHI 不包含 Vulkan 头，产品启动选择见[运行参数](../Docs/Build.md#run-options)。

产品在取得前装配同一设备的 Validation 包装。窗口纹理仅在活动取得授权的物理录制上使用，原图像由图完整清除、合成并在可选读回后交回 Present。OpenGL 的采样复制不用于 Vulkan。按[固定来源的队列合同](../Docs/Reference/NVRHI/ExecutionAndLifetime.md#n9)，[队列提交](Vulkan/Queue.cpp)继续处理首用前缀和渲染时间线。为避免拒绝后同步对象被无关提交消费，窗口等待、完成信号和提交 fence 仅在对应验证列表调用期间借用。一次提交同时推进渲染和宿主时间线，取消仅使用宿主序列。图形票据与宿主序号可能不同，不能用任一数值推测呈现退休。

[窗口宿主](../Platform/VulkanPresentation.cpp)在同代已有呈现入队、随后显式归还未使用图像时，停止从该代再取得。此路径曾在再次取得后的信号等待处停滞。重建前仍须分别确认原提交、已入队呈现及外部借用已结束。正常呈现不触发这项重建。

[存活上传](../Engine/Renderer/FrameGraph.cpp)保留纹素字节数与缓冲源和目标的对齐事实，按图顺序交给[后端](Vulkan/CommandBuffers.cpp)预估实际暂存块需求。满足直接更新的普通缓冲不占暂存块。超过单包预算与在途占用分开报告，图池另按物理计划及保留引用准入。
