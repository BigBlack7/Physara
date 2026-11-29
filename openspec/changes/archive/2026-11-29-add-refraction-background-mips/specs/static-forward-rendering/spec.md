# Static Forward Rendering Delta

## ADDED Requirements

### Requirement: Supply a pre-exposed background for screen-space refraction

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 共用一个背景生产边界。输入 SHALL 是本 View 完成不透明着色、所需 ForwardExtension 和已启用天空后的工作色版本，早于任何折射、排序 Alpha Blend、显示映射和编辑叠加。几何覆盖、MASK 孔、有限远平面及无天空时的初始化底色 SHALL 沿用实际不透明和天空合成语义。仅天空可见时，背景 SHALL 以该次天空工作色建立同样的采样链。

背景 SHALL 使用独立的二维、单样本 RGBA16F 存储。mip 0 SHALL 一对一复制当帧渲染有效矩形内的工作色。背景图像的左上角对应源矩形的左上角，查询坐标 SHALL 由同次渲染矩形映射到背景 UV，滤波范围止于其边缘。可取样链 SHALL 从该矩形尺寸逐轴向下取整减半且每轴至少为 1，至 1×1 为止。各级 SHALL 以同一线性 Rec.709/D65 工作域逐级过滤，RGB 沿用生产该工作色的当轮曝光和超白值范围。背景 RGB 供辐亮度查询，几何覆盖 alpha 与配对 D32 仍由上游表面和场景色合同确定。

消费背景的 Pass SHALL 声明自己实际采样的该图版本及 mip 范围。可变 LOD 的声明范围 SHALL 覆盖其滤波可能读取的各级，包括相邻级。透明后段写入的场景工作色和该背景 SHALL 使用不同存储，显示及显示前 HDR 读回继续读取实际合成工作色。

#### Scenario: Capture the same opaque and sky composition across paths
- **WHEN** 以同一相机和曝光分别运行三条路径。一个静态场景同时包含核心受光面、辅助扩展或 Unlit、MASK 孔、背景天空及颜色可辨的 BLEND
- **THEN** 背景 mip 0 在对应区域取到透明前的核心色、辅助着色及孔中的天空。远平面上的有效几何保有自己的颜色，天空省略时未覆盖区域保有初始化底色，仅天空可见时依其工作色正确取样。具有 BLEND 覆盖的采样处背景与最终 HDR 可区分，各路径的最终 D32 和覆盖沿用上游合同

#### Scenario: Read ordered mip levels of an offset image rectangle
- **WHEN** 某 View 在不同大小的渲染和显示画布上使用非零偏移的奇数尺寸有效渲染矩形，矩形、留边及各取样位置有可辨颜色，存活 Pass 采样基础级和后续级
- **THEN** 背景各级的宽高来自渲染有效矩形。基础级的边缘和不对称图样与源矩形逐像素对应，采样可辨认所选级的过滤值且留边颜色无贡献。生产依赖建立在声明的有效版本上

#### Scenario: Deliver a single level for a one-pixel image
- **WHEN** 有效渲染矩形为 1×1 且存在采样消费者
- **THEN** 仅 mip 0 有效，基础复制和对应读取可执行，图不提交空的 mip 写入范围

#### Scenario: Follow current exposure through the sampled radiance chain
- **WHEN** 同一冻结场景只增加一档 View 曝光补偿，分别采样基础级和含已知环境或发射贡献的下级，所选值均在可表示范围内
- **THEN** 受曝光控制的背景贡献随本帧的工作色翻倍，包含可表示的超白值。背景版本和采样结果可追溯到生产它的视图及曝光，按各自合同显示和混合
