# screen-space-ambient-occlusion Specification

## Purpose

规定静态场景如何从当前 View 的完整不透明表面估计屏幕空间环境可见性。界定世界半径、有限质量档、边界过滤和同一受光栅格中的输出，使三条不透明路径共享可检查的局部间接遮蔽。

## Requirements

### Requirement: Evaluate SAO from the current complete opaque surface

Forward、Forward+ 和 Deferred 的单样本 SAO SHALL 使用同一 View 同次冻结的实际采样相机、有效渲染矩形、覆盖、主 Reverse-Z 深度及基底着色法线。Forward 与 Forward+ SHALL 使用匹配主 D32 的完整紧凑表面。Deferred SHALL 在最终 SurfaceAux 交付配对深度、法线和覆盖后读取。可见的核心、扩展及 Unlit OPAQUE/MASK 表面均可遮挡，天空、折射和 BLEND 无该表面覆盖。SAO 依据真实覆盖选样，反射追踪资格与 SAO 需求独立。

SAO SHALL 按实际请求读取该 View 的共享深度前缀。粗层只表达区域代表信息，确定贡献的采样使用匹配的精确基础像素及其可重建位置。背景、越界、不可重建及无有效样本的接收点 SHALL 具有单位可见性。无效候选样本对遮蔽累加贡献为零。有效覆盖的有限远平面可包含 raw depth 为零的样点。

#### Scenario: Include auxiliary opaque occluders before lighting

- **WHEN** 接触场景同时具有核心接收面、前后的不透明材质扩展、薄的 Unlit MASK 遮挡物和活动透明表面，分别由三种策略生产当前 AO
- **THEN** 接触处的遮挡对应透明前的实际胜出表面。Unlit 和扩展的可见遮挡会体现在邻近受光片元上，孔洞仍能观察后表面。折射和 BLEND 不为 SAO 提供自己的遮挡深度，Deferred 的 AO 读取最终辅助补面后的输入。

### Requirement: Project a bounded metric SAO kernel for the current camera

SAO SHALL 以世界米为单位解释半径和自遮挡 bias，以无量纲值解释强度，并在有效渲染像素中进行有界 spiral 采样。透视相机 SHALL 按实际投影每轴尺度和接收点正向视深换算屏幕半径。正交相机 SHALL 根据有效矩形和固定投影尺度换算像素每米，独立于接收点深度。位置重建与采样位置 SHALL 使用同一个当前光栅相机，采样偏移应用一次。世界半径之外的样本和 bias 拒绝的自遮挡 SHALL 对累加贡献为零。可见性 SHALL 为有限 `[0,1]` 值，零强度对应单位可见性。

各有效档位 SHALL 有固定采样上限和工作分辨率。Low、Medium、High 分别以半分辨率最多 7 次、半分辨率最多 11 次、全分辨率最多 16 次 spiral 采样。半分辨率 SHALL 从有效矩形按轴折半向上取整。有效档位 SHALL 可从当前结果确定。

#### Scenario: Match the world-sized footprint in perspective and orthographic views

- **WHEN** 同一米制接触标样以不同深度进入同一尺度的透视与正交 View，并在非零矩形起点和改变后的 render scale 下取样
- **THEN** 透视 footprint 随正向视深反比变化，正交 footprint 在相同像素每米尺度下与深度无关。结果跟随实际渲染像素尺寸和当前采样位置。屏幕外与超出世界半径的表面不产生遮蔽。

#### Scenario: Bound quality work and preserve neutral open surfaces

- **WHEN** 固定 View 依次接受三个档位，在一块无遮挡平面、可见接触区域及零强度对照读取结果和实际工作范围
- **THEN** 各档位匹配其分辨率与采样上限。无遮挡平面和零强度对照交付单位可见性，可观察到的接触遮蔽随合法半径、bias 与强度作用。

### Requirement: Filter visible SAO without mixing unrelated surfaces

系统 SHALL 在本 View 同次有效渲染范围内交付与受光像素一一对应的过滤后屏幕可见性。过滤和低分辨率上采样 SHALL 按接收面与相邻样本的有效覆盖、米制深度差及着色法线相容性对样本加权，排除不相容的相邻表面。无有效相容权重时 SHALL 输出单位可见性。背景及有效矩形外仅有中性语义，附件复用不得暴露上一帧遮蔽。奇数尾行列与仅一个像素的轴 SHALL 受同一映射和采样范围约束。

#### Scenario: Preserve thin silhouettes and initialized background at odd extents

- **WHEN** 半分辨率下，一个奇数且有留边的有效渲染矩形跨过薄前景、深度跳变、法线突变、背景和有覆盖的有限远面，随后可复用目标的前景消失
- **THEN** 尾行列的有效像素都有对应结果。过滤不会把被边界排除的样本混入对应接收面，无相容样本处及新空白保持单位可见性。有覆盖的 raw zero 可按其相机参与采样和过滤。
