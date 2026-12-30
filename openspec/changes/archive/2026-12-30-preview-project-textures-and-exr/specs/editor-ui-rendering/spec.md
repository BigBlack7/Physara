# Spec Delta

## ADDED Requirements

### Requirement: Isolate optional asset previews from UI texture pressure

在 OpenGL 与 Vulkan 上，若其它必要界面资源可用，但新资产预览超出当次 UI 上传、驻留或可用纹理身份额度，工作区 SHALL 允许单独推迟未获准的预览，保留名称、可用操作和可辨认的退路。没有合格内容时沿用类型图标或文字。已满足条件的当前内容预览优先于可选装饰。仅在需求仍有效且额度允许时继续，不得将推迟解释为已成功上传或主场景资源拒绝。

已进入上传的工作 SHALL 保留逐请求执行、有效提交和颜色交接的确认条件。被撤销或替换的图像不能在新帧解析到其它版本，已发引用按实际完成退休。基础 UI 失败、非法输入与录制或提交错误仍沿用原有拒绝及恢复规则。

#### Scenario: Preserve controls under local preview pressure

- **WHEN** 字体或其它必要 UI 纹理与多张大图和小图争用当次额度，仅可选预览无法全部容纳，随后释放额度
- **THEN** 字体、文件名和操作仍可用，未获准的预览不发生上传或成功确认。可查受限原因，已隐藏项不补传，仍可见项能够继续显示正确版本

#### Scenario: Replace a preview with an upload or draw in flight

- **WHEN** 大图更换用途或曝光，同一来源的旧请求已准备、被取消或已有提交，期间出现裁剪、上传失败、槽位复用或退出
- **THEN** 只有实际执行并被完整接受的匹配请求可确认，取消或失败不冒充成功。仍有资格的请求可安全重试，已过期的图不能采样替代槽的新像素，旧图所需资源保留到真实完成或受控退出
