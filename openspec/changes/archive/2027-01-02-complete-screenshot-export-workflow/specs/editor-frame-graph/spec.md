# Spec Delta

## MODIFIED Requirements

### Requirement: Route screenshot copy to the live producer of the requested color

正常产品图 SHALL 只为已准入的截图，在对应实际生产版本上声明明确的 `CopySource` 读取及有根 Copy→Read staging Pass。`SceneHDR` 的来源是当前主 View 的场景合成色及其渲染矩形，`ViewOutput` 的来源是同图交付的干净显示色画布，`FrameOutput` 的来源是正常 UI 合成写入后的本次取得颜色。图 SHALL 在窗口交接时仍满足呈现源终态。每笔复制 SHALL 使用该版本的合法子资源、物理像素范围和同格式 staging。空闲帧 SHALL 缺席截图的 GPU 资源准备及图工作。

主 View 截图 SHALL 使用当前正常主 View 已有的存活生产者。诊断图、上次留存的画面、独立离屏 View 和应急安全 UI 的票据均无新主 View 截图资格。窗口截图 SHALL 只以当前正常图实际完成的 UI 合成作为来源。截图来源的选择 SHALL 随本次候选一起封存，录制前重建时重新匹配其资格。

对 `FrameOutput`，仍含触发截图的 File 下拉、截图子菜单或其附属提示的窗口合成 SHALL 暂无取源资格。同次取得的候选重建也须遵守该限制。暂缺合格合成时 SHALL 保留仍有效的请求，不为它发出复制，不阻塞其它可准入的读回或正常绘制。后续符合条件的正常窗口合成 SHALL 按原调度规则交付完整图像，禁止擦除已画的 UI 或以视口色代替。硬拒绝、目标失效、已发复制与文件提交仍按各自原有条件结算。

#### Scenario: Retain the exact copy and its producer on demand
- **WHEN** 同一固定场景先运行空闲帧，再分别请求 SceneHDR、ViewOutput 与 FrameOutput
- **THEN** 空闲帧没有截图复制，捕获帧只增加相应版本的复制，三次分别排在实际场景合成、干净显示色和 UI 合成的生产者之后，窗口颜色仍满足本次呈现交接

#### Scenario: Skip an obstructed window while keeping another producer eligible

- **WHEN** 最早的窗口请求遇到仍绘制触发菜单的正常图，同次取得重建候选，另有一笔来源合格且有额度的视口截图
- **THEN** 这些候选均不复制被遮挡的窗口。视口可独立从干净显示色复制。窗口请求保持原编号，直到后续无触发菜单的正常合成可准入，再按该合成自己的接受票据完成

#### Scenario: Separate a temporary menu wait from a hard window rejection

- **WHEN** 排队中的窗口截图先经历无呈现槽的一轮，随后仅有硬拒绝后的安全 UI，另一笔窗口截图已在更早的合格帧完成复制提交
- **THEN** 无呈现槽不产生可用颜色。仍待取源的一笔按硬拒绝报告原因并释放名额。已发复制继续依原票据和文件资格结算，安全 UI 不提供替代票据
