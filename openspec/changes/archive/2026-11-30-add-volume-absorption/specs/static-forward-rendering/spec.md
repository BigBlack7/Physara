# Spec Delta

## ADDED Requirements

### Requirement: Composite volume from the same frozen refraction inputs

Forward、Forward+ 和 Deferred 的正常单样本 Physical Lighting SHALL 在共享 Refractive 阶段支持具有活动体积或薄壁的 Draw。体积查询 SHALL 将当前估计出口投影到透明前背景的有效矩形，使用同帧相机及逻辑栅格约定。正光程的有效中心 SHALL 从同一透明前版本读取匹配像素的 Reverse-Z 深度。该像素覆盖实际接近镜头且超过投影比较容差时，屏幕样本 SHALL 退至环境。越界、超出有效投影深度及不可投影时 SHALL 采用同一退路。远平面和天空不因值为零被当成失效，零位移沿薄壁的同点采样。有效背景读取及其粗糙 footprint SHALL 沿实际背景 mip、矩形和边缘权重。

投影与光程影响透射颜色。后段深度 SHALL 仍由通过覆盖和 Reverse-Z 测试的光栅片元写入，按几何覆盖 1 输出。混合薄壁和体积 Draw 时 SHALL 使用共享稳定次序及同一份独立的后段 D32，保留上游深度和表面供各自读者。普通 Alpha Blend 继续消费后段遮挡。透明前背景及深度的取样与当前工作色、后段深度的写入 SHALL 使用各自资源版本。

#### Scenario: Reproject a volume exit with an offset render rectangle

- **WHEN** 倾斜体积的出口移动至有辨别图案的偏移栅格，出口投影分别落在可用像素、近处前景、有效边缘和投影范围外
- **THEN** 有效中心取得对应背景而非入口像素，前景及域外中心交给照明环境，边缘过滤按有效范围过渡。未渲染的留边不会进入透射

#### Scenario: Sample the background at the reverse depth far boundary

- **WHEN** 同一正交出口位于有限远平面的内侧、平面上或在数值容差外的外侧，投影中心在矩形内，透明前深度为清除值
- **THEN** 内侧与平面上的出口保留背景，外侧出口走环境。深度范围比较计及投影舍入，近处前景继续阻挡有效域内的出口

#### Scenario: Preserve the matched coverage and depth of mixed refraction

- **WHEN** 三条路径使用匹配输入，同时包含薄壁和镜像体积、重叠和同深、MASK 孔、上下游不透明与排序 BLEND，透明前表面与后段分别读回
- **THEN** 三路按同一实际片元深度与稳定次序决定胜出，透明前 D32/G1/G3 各依自身定义，后段 D32 写几何位置，孔和 BLEND 遮挡服从既有合同。配对 HDR 内的受光差值符合实际体积或薄壁配方
