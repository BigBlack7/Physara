# Spec Delta

## MODIFIED Requirements

### Requirement: Deliver the shared scene composite and its representative reverse depth

正常单样本场景颜色 SHALL 在 Forward、Forward+ 和 Deferred 的不透明着色及适用的 ForwardExtension 之后，接续同一天空、按需背景、Refractive 和排序 Alpha Blend。合成输出 SHALL 交付透明后、雾前的线性 RGBA16F 与配对的代表性单样本 Reverse-Z D32。颜色及深度使用该 View 的同一实际渲染栅格、有效矩形和相机。Physical Lighting 的 HDR SHALL 保留同轮预曝光的 linear Rec.709/D65 及可表示的超白。

代表性深度 SHALL 使用普通 BLEND 遮挡所依据的版本。有 Refractive 绘制时，该版本 SHALL 从最终不透明 D32 初始化，按既有 Reverse-Z 比较和 OPAQUE/MASK 覆盖接收最近的折射表面。无 Refractive 绘制时，代表性深度 SHALL 直接使用最终不透明 D32。代表性深度描述已覆盖表面的光栅位置。折射出口、背景取样和 BRDF/BTDF 只决定对应的颜色贡献。普通 BLEND SHALL 以只读深度依稳定视深次序合成预乘 RGB，保留目的覆盖 alpha 和深度。天空、留边及 MASK 孔服从各自的上游覆盖合同，有限远平面与空背景的同值深度 SHALL 可按有效范围和几何覆盖区分。

背景消费者 SHALL 读取本轮不透明、扩展和天空之后的透明前颜色副本及实际需要的 mip。Refractive 与 BLEND 的目的色 SHALL 通过附件加载取得，Refractive 的背景取样使用独立存储。体积的屏幕深度采样 SHALL 读取透明前 D32，折射光栅写入独立的后段 D32。独立表面与类型化表面预览 SHALL 继续取得其对应的透明前表面版本。合成色 SHALL 取自本轮实际最后的透明合成生产者，缺少相应阶段时沿用最近的已定义上游颜色。启用高度雾时 SHALL 读取此合成对，产生独立的时域前颜色版本并传递同版深度和覆盖；折射背景和 `ReflectionHdr` 继续取各自的透明前输入。

供时域阶段消费的合成输入 SHALL 标明实际代表性深度来自不透明版本还是折射后的版本。几何有效性 SHALL 随同一像素的覆盖及有效矩形判定。对只有天空、留边或空孔的像素，深度不提供有效表面位置。存在活跃折射或 BLEND 生产时，有效的 TAA 计划 SHALL 取得与代表性深度同栅格的逐像素透明失效标记。可见折射片元和实际贡献非零覆盖的 BLEND 片元 SHALL 标记其通过覆盖和深度测试的位置。多次贡献 SHALL 保留其标记，几何覆盖、混合和 D32 的原合同同时成立。无透明生产 SHALL 提供无透明贡献的语义，缺少对应像素标记的透明计划 SHALL 表达图级未知。时域专用资源 SHALL 由实际读者的需求准入。

#### Scenario: Match the two depth roles and the actual color across three paths

- **WHEN** 三条路径以同一冻结的单样本 Physical Lighting 输入正常提交，混合场景含核心、辅助表面和天空、与 MASK 孔交叠的薄壁及活动体积、处在折射面前后的普通 BLEND，并有留边和有限远面标样
- **THEN** 三路背景取自同轮透明前标样。折射赢得覆盖处的代表性 D32 等于其光栅深度，MASK 孔内可见通过测试的后层或不透明背景。BLEND 只改变通过深度测试的 RGB，透明前 D32、表面预览和留边各按原生产者可读。覆盖及胜出身份匹配，稳定 HDR 在登记容差内符合独立的分层参考

#### Scenario: Update sorted overlap from the current camera

- **WHEN** 相机移动使颜色可区分的相交 BLEND Primitive 的中心视深次序交换，固定视角还有同深标样，随后各策略以相同的新相机正常提交
- **THEN** 重叠像素按本 View 当轮远到近次序和同深稳定身份进行 `over`，批次保持该顺序。没有 Refractive Draw 的配置以最终不透明 D32 作为代表性深度，仅含 BLEND 和背景的像素保持其原覆盖和深度

#### Scenario: Rebuild the current background with the current exposure

- **WHEN** 同一混合场景先改变参与屏幕折射的可辨背景，再于固定几何和布局下增加一档曝光补偿。用于倍率比较的辐亮度样点为受曝光控制且在工作格式可表示范围内
- **THEN** 新背景基础级、过滤结果和对应透射贡献采用本次背景。曝光对照样点符合一次预曝光的两倍关系，工作色覆盖和两种 D32 保持匹配。同一像素的折射背景可与后段 BLEND 后的最终 HDR 区分

#### Scenario: Identify the transparent uncertainty of the representative depth

- **WHEN** 普通色在同一渲染栅格含可见折射、不透明表面上的普通 BLEND、空 MASK 孔及有覆盖的远面零深度，且该图没有像素级透明标记的消费者，随后用无透明 Draw 的正常计划提交
- **THEN** 第一笔交付可辨别的折射后代表性深度、原有覆盖和同次曝光。BLEND 样点的 D32 表示其遮挡表面，透明重投影可靠性未知。远面覆盖与空孔可辨。后一笔直接使用最终不透明 D32 并报告无透明贡献。两笔均随实际普通颜色生产确认各自身份。

#### Scenario: Apply fog once to the actual transparent composite

- **WHEN** 单样本正常 Physical Lighting 在同一 View 输出颜色可区分的薄折射面、具有 MASK 孔的几何、压在背景或折射面前的 BLEND，以及无覆盖背景，且有效高度雾与 SSR 都有实际消费
- **THEN** 雾使用最终透明后 RGB 与实际代表性 D32；折射位置按入射表面距离取样，BLEND 保持所依附的代表性深度或背景雾程。雾后颜色可追溯到该合成对，覆盖、D32 及透明标记或图级解释沿同一输入传递。折射背景和配对反射历史仍取透明前颜色及各自深度。

#### Scenario: Mark only covered transparent samples of an admitted temporal view

- **WHEN** 可见折射和排序 BLEND 在一个 TAA View 交叠，另有被深度遮挡的 BLEND、零覆盖 BLEND、MASK 孔及未被透明触及的表面，同轮另一 View 没有 TAA 读者
- **THEN** 只有通过覆盖及遮挡测试且参与本次透明合成的位置被标记，重叠标记保留。两路的配对几何覆盖、代表性 D32 与排序混合符合各自生产者。另一 View 无 TAA 专用标记资源。
