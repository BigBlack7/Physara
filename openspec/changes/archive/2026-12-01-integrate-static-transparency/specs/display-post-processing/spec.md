# Display Post-processing Delta

## MODIFIED Requirements

### Requirement: Preserve the matching pre-display HDR comparison source

正常场景结果 SHALL 提供显示前预曝光 HDR 的独立只读输入，包含该源的 linear Rec.709/D65 语义、当前预曝光、渲染矩形及对应场景和相机身份。显示变换与 HDR 比较 SHALL 消费同一 View 完成天空、适用的折射和排序混合后的最终合成色。比较或读回 SHALL 在同一已完成工作上取得该源，在附件可表示的范围内 SHALL 保留超白。请求配对深度时 SHALL 使用与合成 HDR 同一成功工作的代表性 D32 和渲染栅格。独立表面检查 SHALL 从同一工作所对应的透明前表面生产者取得其 D32。AA 和空间输出只消费所需的后续图像版本，显示颜色和窗口编码 SHALL 只从各自生产者取得。

#### Scenario: Compare emissive HDR independently of AA and final encoding

- **WHEN** 固定场景的可表示自发光产生超白工作色，随后提高一档曝光并比较带或不带 FXAA 的显示输出
- **THEN** 显示前测得的对应 HDR 样点随一档曝光翻倍，AA 选择不改变同一曝光下的 HDR，显示线性值由当前 HDR 经一次显示变换得到

#### Scenario: Compare the matching composite in a scaled viewport

- **WHEN** 一个具有实际折射和普通 BLEND 的 Physical Lighting View 正常接受带留边且渲染、显示大小不同的结果，同时在该图读取显示前合成色及深度与独立表面深度
- **THEN** HDR 标样为实际送入显示映射的混合结果，代表性 D32 与 HDR 在同一渲染像素配对，表面深度在折射覆盖处仍对应其上游几何。显示映射、FXAA 或缩放消费各自阶段的版本，深度读回坐标沿实际渲染栅格
