# Spec Delta

## ADDED Requirements

### Requirement: Resolve a pick index from the covered static surface

正常主 View SHALL 为合格请求交付同一视口可选遮挡关系的 `R32_UINT` ID。`0` SHALL 表示背景，`1..N` SHALL 一一对应本请求捕获的带 generation 实体句柄。构表及编码前 SHALL 校验表与非零索引容量，解码前 SHALL 校验索引范围。天空、网格、轮廓及后处理颜色均无实体 ID。

Forward、Forward+ 和 Deferred SHALL 使用各自实际提交的静态几何、实例和材质覆盖确定 ID。可选几何包含不透明、MASK、Unlit、不透明 ForwardExtension 及通过本轮深度与覆盖的透射入口。MASK SHALL 保留使用实际纹理、实例覆盖和 cutoff 的孔洞。普通排序 alpha BLEND SHALL 让点击落到其后的可选表面或背景，透射 SHALL 选择入口表面。深度遮挡及同深度时的胜出 SHALL 遵循本轮实际写入代表深度的绘制规则。

#### Scenario: Select the visible instance through a real mask opening

- **WHEN** 使用同一模型的两个实例前后重叠，前景实例的实际 MASK 覆盖在一个位置留孔，另一个位置保有覆盖
- **THEN** 孔洞返回后方实例的索引，覆盖处返回前景实例的索引，表指向两个独立运行期实体

#### Scenario: Follow the active opaque and transmission routes

- **WHEN** 同一 View 显示核心与扩展表面、一个写入代表深度的透射入口，以及位于相邻屏幕位置的普通 BLEND
- **THEN** 各支持路径都能选择实际可见的核心、Unlit 或扩展实体，选择透射处的入口实体，普通 BLEND 处选择其后可见的可选实体或背景

#### Scenario: Keep background distinct from the identity capacity limits

- **WHEN** 读取背景、捕获表最后一个合法索引和紧邻表长的超限索引，或构表超过可编码范围
- **THEN** 背景、有效实体和失败各自可区分，容量超限在编码前拒绝

### Requirement: Prefer a visible viewport icon over the mesh under its hit region

合格点击 SHALL 从输入所依据的实际接受叠加取得灯和相机图标的 CPU 命中候选。候选采用同一稳定显示投影、裁剪及图标点击区域，并按匹配渲染的图标锚点遮挡规则确认可见性。图标 SHALL 优先于点击像素下的模型，重叠图标 SHALL 由叠加顺序中最后可见的候选胜出。没有通过条件的图标时，点击 SHALL 使用同一请求的几何 ID 或背景。

#### Scenario: Select a visible icon above geometry

- **WHEN** 有效点击同时命中绘制在可选模型上的两个重叠图标，且两图标的锚点通过配对深度测试
- **THEN** 叠加顺序中最后的图标实体胜出，图标的颜色或选中高亮状态不改变优先顺序

#### Scenario: Use the geometry when the icon cannot be selected

- **WHEN** 点击遮挡图标的屏幕位置，或输入依据的正常帧因叠加旁路未交付该图标
- **THEN** 隐藏或未交付的图标不能拦截该点击，结果为实际可选几何或背景
