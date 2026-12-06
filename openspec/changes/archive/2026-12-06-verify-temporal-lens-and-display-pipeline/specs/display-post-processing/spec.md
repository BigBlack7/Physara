# Spec Delta

## ADDED Requirements

### Requirement: Preserve a comparable physical display sequence across render paths

固定静态场景的正常单样本 Physical Lighting SHALL 在 Forward、Forward+ 和 Deferred 各自采用实际接受的 None、FXAA 或 TAA 时交付可比较的 HDR 到 SDR 序列。配对比较 SHALL 按同一场景输入、生产相机、预曝光、有效档位、布局、历史状态及适用的采样相位定位。比较 SHALL 分别使用时域前 HDR 与同栅格代表性 D32、适用的稳定 `TaaHdr` 和透明前 `ReflectionHdr`、显示变换实际读取的 HDR、ViewOutput 与成功呈现的窗口色。各角色 SHALL 具有正确的生产阶段、栅格和接受身份。匹配表面的覆盖和深度 SHALL 符合对应几何合同。颜色 SHALL 在预先登记且与该阶段精度相符的误差内等价，允许的差异须能由输入差异或声明的格式精度解释。

连续相机位姿和曝光变化 SHALL 保持兼容前驱的资格，通过各自有效性检查的样点 SHALL 继续取得历史辐亮度。显露、越界与透明不可靠处 SHALL 各按其时域生产合同使用当帧数据或环境退路。静态编辑、camera cut、实际路径或布局变化 SHALL 使受影响角色在下一笔正常输出从新输入建史。下游镜头与调色变化 SHALL 保留仍兼容的上游历史。成功呈现的窗口色 SHALL 对应这次窗口图实际消费的 ViewOutput。无新正常颜色时，被保留的图像和历史 SHALL 保有各自的原 View 与票据。

#### Scenario: Compare a matched normal output for each path and AA choice

- **WHEN** 三路径分别在同一冻结输入上接受 None、FXAA 与 TAA，具有可辨的场景表面、高频边缘、有效 HDR 超白、奇数渲染矩形和不同的显示布局
- **THEN** 同一 AA 的三路径在各角色的匹配样点交付等价的受光、覆盖、深度与显示颜色。None 和 FXAA 的时域前 HDR 对应同一零抖动输入。TAA 的合成深度仍来自采样栅格，稳定 HDR 与后续实际显示从各自生产者取得。配置和图像可由各自的接受票据核对。

#### Scenario: Follow valid reprojection and recover the current surface in a motion sequence

- **WHEN** 一组已积累的静态细节和可反射标记随相机平移、旋转而改变屏幕位置，前后表面发生显露，含折射和 BLEND 的覆盖进入并离开取样邻域，另有一次独立曝光提升一档
- **THEN** 同表面仍有可辨的正确历史贡献，固定细节积累降低闪烁。显露和不可靠透明位置符合当前重建，SSR 命中使用透明前的匹配前驱，未命中得到对应环境退路。未饱和的预曝光 HDR 与相应亮部增量符合一次曝光换算，输出端颜色符合当前 HDR 的 SDR 参考。

#### Scenario: Confirm transitions by each view's accepted color

- **WHEN** 已有两种历史的 View 依次遇到静态内容编辑、camera cut、实际路径和 AA 切换，以及暂停或隐藏恢复，期间另一路可继续接受正常颜色
- **THEN** 受影响的历史从匹配新配置的正常首帧建起，随后从本 View 的相容前驱接续。关闭 TAA 的已接受计划解除它的取样资格，SSR 依自身生产合同保持或建立前驱。暂停期间的旧图保有原票据，恢复后按本路的相容性判定，画面及可见 effective 配置归属于同次接受。

#### Scenario: Change only lens and display processing over the same upstream work

- **WHEN** 兼容的序列分别切换 DoF 和 Bloom、改变合法调色，观察灰阶、焦平面及两侧的超白亮点和超色域标样，并在实际视口上叠加已知颜色及覆盖率的 UI
- **THEN** 下游变化在其正确的 HDR 或显示阶段出现，兼容的 `TaaHdr` 和 `ReflectionHdr` 继续从各自上游生产点发布。灰阶、高亮和色域映射符合 SDR profile，视口采样为 display-linear，UI 按自身线性颜色及覆盖率合成，窗口色码与合成后的一次 sRGB 编码相符。
