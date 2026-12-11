# core-gbuffer Specification

## Purpose

本能力规定静态场景中核心不透明与遮罩材质的可见表面如何编码到固定的单样本图附件，以及后续渲染消费者如何按像素恢复这些材质参数、判断照明资格并解释量化误差。

## Requirements

### Requirement: Produce a typed single-sample core surface

生产者 SHALL 为同一 View、同一栅格产生按 G0 至 G3 排列的四个同尺寸单样本附件和独立的 Reverse-Z D32，各附件作为匹配的图资源版本交付。G0 为 RGBA8_SRGB，RGB 存储 sRGB 编码基色，A 存储线性 AO。G1 为 RGBA16_FLOAT，依次存储世界空间单位着色法线的有符号八面体 XY、过滤后的感知粗糙度、金属度。G2 为 R11G11B10_FLOAT，存储预曝光自发光。G3 为 R16_UINT。低三位为路由，核心片元写 `0x0001`，Unlit 和不透明前向扩展片元分别写 `0x0002` 和 `0x0004`，背景为零。位 0 表示 DeferredEligible。当交付 SSR 基底资格时，核心路由即有基底资格，辅助前向扩展可用位 3 表示本片元具有各向同性基底资格，其余表面的位 3 为零。未请求时该扩展位为零，其余高位保留为零。消费者 SHALL 在同一像素取得各附件，以低三位路由判断覆盖和类型，以位 0 判定核心照明资格，并从配套 D32 读取几何深度。辅助像素仅交付 D32、G1 的法线及粗糙度和 G3 分类与所请求的资格作为表面数据。完整核心参数的解码 SHALL 仅用于核心资格有效的像素。

#### Scenario: Consume mixed attachments from one graph producer

- **WHEN** 同一图内的后继 Pass 按像素读取一个有已知通道值的核心三角形和旁边的背景
- **THEN** 三角形处可取得上述四种类型的匹配结果和几何深度，颜色附件的格式占用合计 18 B/像素，D32 占 4 B/像素。背景的深度与 G3 均为零。

#### Scenario: Distinguish a finite far-plane surface from cleared eligibility

- **WHEN** 有限正交相机的核心表面在 D32=0 通过深度测试，同帧包含未覆盖的背景和正深度的核心表面
- **THEN** 远平面与较近表面的 G3 位 0 均置位，二者均可解码用于核心照明。背景的资格为零。后继清除某像素的资格时，该像素跳过核心照明，即使其深度为正。

#### Scenario: Read the route and core lighting eligibility independently of the extension bit

- **WHEN** 同一 View 的辅助扩展片元分别有和没有 SSR 基底资格，且同图读取核心光照资格、路由诊断和基底资格
- **THEN** 前两种扩展片元的路由都为前向扩展，均无核心光照资格。位 3 可区分它们的追踪资格。核心片元的现有 G3 数值和光照资格均保持原义。

### Requirement: Preserve visible coverage and effective instance material

核心写入 SHALL 使用现有静态实例变换、顶点和槽覆盖、有效材质行、面剔除及遮罩合同。只有通过覆盖和深度测试的核心 OPAQUE/MASK 片元才可写入资格位及配套深度和字段。启动一次核心表面生产时 SHALL 明确初始化背景深度与资格，沿用池内存时亦满足此合同。Unlit 或超出核心模型的几何不参与本次核心写入。

#### Scenario: Resolve a masked instance over a distinct rear surface

- **WHEN** 前方 MASK 实例的 alpha 分别小于和等于 cutoff，后方是带不同材质覆盖的同网格实例，视野还包含未覆盖区域
- **THEN** 小于阈值处保留后方的深度和材质，等于阈值处写前方深度和材质；两处 G0.a 各为该表面的 AO。曾含有效像素的存储被复用后，当前背景仍不可解码为有效表面。

#### Scenario: Encode the back of a mirrored double-sided surface

- **WHEN** 核心绘制使用带法线贴图、负 determinant 及非均匀缩放的双面实例，视角看到其有效背面
- **THEN** 解码法线的方向符合共享切线框架和一次背面翻转，同一输入在单面剔除时保持对应覆盖结果。

### Requirement: Reconstruct the shared core response within format precision

系统 SHALL 在几何片元取得覆盖分歧前所需的梯度，并在编码前完成法线贴图和几何粗糙度过滤。解码 SHALL 返回线性基色、线性 AO、单位着色法线、过滤后感知粗糙度和金属度，按共享核心模型派生 diffuseColor、F0、F90 与微表面粗糙度。自发光 SHALL 仅施加一次当前预曝光，按通道饱和到 G2 的有限上界；解码返回工作域自发光。对固定输入的字段误差 SHALL 可由对应的 sRGB/UNORM8、binary16、八面体编解码或 R11G11B10 精度解释。

核心 GBuffer 生产者 SHALL 将已编码的两个八面体坐标各自舍入到最近的 binary16 可表示值再写入 G1。在两个值的中点采用尾数最低位为偶数的结果。消费方继续用 G1 的有符号八面体坐标还原单位法线。

#### Scenario: Decode a filtered material with independent color and data channels

- **WHEN** 已知线性基色、非单位 AO 与中间金属度的表面具有非零几何粗糙度核，编码后从原像素解码
- **THEN** RGB 仅经历一对 sRGB 存取转换，AO 按线性 8 位量化，粗糙度匹配一次过滤的结果，单位法线和核心波瓣参数落在各自登记的格式误差内。

#### Scenario: Decode very bright emission at non-unit exposure

- **WHEN** 分别写入零、可分辨的非单位预曝光值及超过某一通道上界的自发光
- **THEN** 零保持为零，可表示值匹配一次预曝光后的通道量化，越界值在 R/G 的 65024 或 B 的 64512 处饱和，其余可表示通道独立保留。

#### Scenario: Store the nearest signed octahedral coordinates

- **WHEN** 核心着色法线的有符号八面体分量落在两个相邻的普通 binary16 值之间，或恰好位于中点
- **THEN** G1 的 XY 分别等于最近的可表示值，中点取尾数最低位为偶数的值。解码继续以配套核心资格和当前 G1 还原单位法线，使用原通道取得过滤粗糙度及金属度。

### Requirement: Resolve the nearest opaque surface across material routes

显式请求完整表面准备的 View SHALL 从当轮冻结的有效材质和可见 Draw 解析不透明路由。核心金属粗糙度材质进入核心写入。Unlit 和已受支持、超出核心模型的 lit 不透明 profile 进入各自的辅助路由。OPAQUE 和 MASK 在各自路由沿用相同的几何变换、面剔除、材质覆盖及 alpha 合同。BLEND 与活动 Refractive Draw 交给各自后段颜色。核心及辅助表面只记录采用不透明路由的 OPAQUE 和 MASK。独立表面准备与正常颜色中的不透明表面消费同一规则。折射后的 D32 供后段合成，配套 GBuffer 的 D32 继续描述实际写入核心或辅助表面的几何。

核心表面初始化后，辅助路由 SHALL 在通过覆盖和 Reverse-Z 深度测试的位置接续写该 View 的 D32、G1 法线及过滤后的感知粗糙度，并以胜出片元的分类及资格替换 G3，清除 DeferredEligible。后继 SHALL 获得同一渲染矩形和最后的匹配图版本。D32 较近的表面获胜。同一像素的 D32 相等时，辅助表面在核心表面之后取得优先权，辅助路由内部按同一稳定 Draw 次序判定最后覆盖者。无辅助批次时，核心版本即为最终版本。所需的表面准备失败或等待期间 SHALL 交付相应原因并保留该 View 的既有退路。

#### Scenario: Resolve a masked auxiliary surface over a distinct core receiver

- **WHEN** 一个源材质为 Unlit 的前景实例经有效材质覆盖采用 MASK 并与核心实例重叠，前景 alpha 分别小于和恰好等于 cutoff，且另一块辅助几何位于核心实例之后
- **THEN** 遮罩孔及较远辅助几何处保留核心的深度、法线、粗糙度和核心资格。恰好等于 cutoff 处交付前景的深度、法线、粗糙度和 Unlit 分类，核心资格清除。

#### Scenario: Identify a far-plane auxiliary surface and initialized background

- **WHEN** 有限正交 View 中同时含有 D32=0 的辅助表面、正深度核心表面、图像内空白及有效矩形外留边，随后复用附件存储绘制表面移出后的图
- **THEN** 第一帧的远平面辅助表面拥有自己的 G1、G3 和几何深度。空白、留边及复用后不再覆盖处的 D32 与 G3 均为零。消费方可仅凭当前分类区分背景、远平面表面和核心照明资格。

#### Scenario: Preserve the opaque surface below supported blend

- **WHEN** 受支持的 BLEND 实例位于核心、辅助及未覆盖的位置前方，请求正常颜色并读取其配对表面
- **THEN** 正常颜色可见该实例的排序混合。表面消费者获得同一上游 D32、G1 和 G3，继续按核心、辅助或背景解释像素

#### Scenario: Preserve the transparent-free surface below a refractive draw

- **WHEN** 一个受支持的活动透射 MASK 实例在核心或辅助表面前合成，另有显式表面消费者读取本图的 D32、G1 和 G3
- **THEN** 显式读取消费同一透明前表面。通过覆盖的透射片元影响后段颜色及其配套遮挡，MASK 孔保留上游。只有改回普通不透明配方之后，相应几何才参与通常的表面路由

### Requirement: Compose auxiliary color at the depth of the final surface

核心照明 SHALL 只对最终 G3 同像素上 DeferredEligible 置位的表面产生贡献。ForwardUnlit/ForwardExtension SHALL 在其所属 View 的最后 D32 版本上进行只读等深测试，使用与 SurfaceAux 一致的辅助路由和覆盖，按同一胜出次序向加载后的不透明工作色写入。Unlit 颜色 SHALL 保持共享的线性基色语义，受支持的 lit 扩展 SHALL 使用其共享前向材质及当前工作色合同。存活片元 SHALL 以 alpha=1 标识几何覆盖。其余像素保留原有工作色及覆盖，最终深度保持为该表面的图版本。

同一 View 请求有效阴影诊断和核心颜色合成时，Renderer SHALL 在准备阶段拒绝组合并报告原因。普通阴影诊断可同时提供独立的最终表面。

#### Scenario: Compose distinct colors through the same mask and shared depth

- **WHEN** 上游核心颜色消费者按最终 G3 在有资格的像素写已知工作色，随后以前一场景的相同覆盖声明辅助前向颜色
- **THEN** 前景辅助表面显示自己的颜色和覆盖。孔内和较远辅助几何处保留核心工作色，无覆盖处保留上游底色及覆盖值。深度读取对应最后的表面版本，辅助像素的核心照明资格仍为零。

#### Scenario: Preserve the same winner across coplanar auxiliary draws

- **WHEN** 同一像素的核心表面先写入 D32，两项颜色与法线不同的可见辅助 Draw 以同一 D32 到达，且两项位于不同批次
- **THEN** 最后覆盖的辅助 Draw 同时决定 G1、G3 和最终颜色。该像素无核心照明贡献，结果遵循冻结批次的稳定顺序。

#### Scenario: Reject mixed scene color and shadow diagnostics

- **WHEN** 已选中有效阴影诊断的 View 同时请求核心颜色合成，随后以同一诊断请求独立表面，再关闭诊断请求合成
- **THEN** 首次准备带原因拒绝。独立表面请求保留普通诊断颜色。关闭诊断后恢复完整合成，Unlit 使用标准线性基色。
