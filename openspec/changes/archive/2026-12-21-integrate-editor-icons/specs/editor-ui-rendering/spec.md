# Spec Delta

## ADDED Requirements

### Requirement: Render bounded editor icons at the displayed size

OpenGL 与 Vulkan SHALL 在实际显示尺寸下绘制有透明边的彩色控件图标。图形 SHALL 随布局与像素尺度清晰呈现，与文字、裁剪区和交互位置对齐。UI 图标只进入包含该界面的合成结果。重复绘制和缩放 SHALL 复用有界资源，遵守已有 UI 上传、确认和退休合同。

#### Scenario: Compare both scales and screenshot sources

- **WHEN** 同一窗口在 100% 和 150% 间往返，在明暗及选中背景上查看小图和较大的资产占位，分别捕获窗口与视口
- **THEN** 图形方向和主要轮廓可辨，无明显黑白边、串色、错裁或累计漂移。`FrameOutput` 的客户区图文与对应画面一致，系统标题栏、工具图标均不写入 `ViewOutput` 或 `SceneHDR`，系统标题栏也不写入 `FrameOutput`

#### Scenario: Reuse icon pixels alongside text and previews

- **WHEN** 多行重复显示同一图标，同时产生新字号和缩略图，再反复切页、跨屏并最小化恢复
- **THEN** 不按行或每帧重新解码和缩放原图。稳定输入不重复上传已接受内容，累计驻留受限，字体和内容预览仍能正常工作

#### Scenario: Interrupt an icon upload

- **WHEN** 图标首次准备时没有可见消费者、可用额度不足、工作被取消或提交失败
- **THEN** 无实际消费的上传可被裁剪，未接受内容不获确认。额度不足保留可操作的文字或类型提示，不挤掉基础 UI。临时身份可撤回，已发引用受保护至真实完成或受控退出，后续有效尝试可恢复
