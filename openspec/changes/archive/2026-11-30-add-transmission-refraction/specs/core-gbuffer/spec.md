# Spec Delta

## MODIFIED Requirements

### Requirement: Resolve the nearest opaque surface across material routes

显式请求完整表面准备的 View SHALL 从当轮冻结的有效材质和可见 Draw 解析不透明路由。核心金属粗糙度材质进入核心写入。Unlit 和已受支持、超出核心模型的 lit 不透明 profile 进入各自的辅助路由。OPAQUE 和 MASK 在各自路由沿用相同的几何变换、面剔除、材质覆盖及 alpha 合同。BLEND 与活动 Refractive Draw 交给各自后段颜色。核心及辅助表面只记录采用不透明路由的 OPAQUE 和 MASK。独立表面准备与正常颜色中的不透明表面消费同一规则。折射后的 D32 供后段合成，配套 GBuffer 的 D32 继续描述实际写入核心或辅助表面的几何。

核心表面初始化后，辅助路由 SHALL 在通过覆盖和 Reverse-Z 深度测试的位置接续写该 View 的 D32、G1 法线及过滤后的感知粗糙度，以及清除 DeferredEligible 的 G3 分类。后继 SHALL 获得同一渲染矩形和最后的匹配图版本。D32 较近的表面获胜。同一像素的 D32 相等时，辅助表面在核心表面之后取得优先权，辅助路由内部按同一稳定 Draw 次序判定最后覆盖者。无辅助批次时，核心版本即为最终版本。所需的表面准备失败或等待期间 SHALL 交付相应原因并保留该 View 的既有退路。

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
