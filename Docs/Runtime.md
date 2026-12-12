# Physara 2.0 · OpenGL 运行指南

## 打开编辑器

请使用 Windows x64、可用的桌面环境和支持 OpenGL 4.6 Core 的显卡驱动。各渲染路径还受设备格式、绑定及输出资源限制。请查看实际设备诊断和生效配置。系统图形组件和显卡驱动由本机提供，MSVC 运行库已静态链接。

把整个目录复制到个人可写的位置，保留 `bin`、`Shaders` 和 `Licenses` 的相对位置。用户版请双击 `bin/Release/Physara.exe`。本机开发验证版的入口是 `bin/Debug/Physara.exe`。每份目录只有一种配置。更新时另用新目录，备份自己的文档及其引用资源，按原相对路径迁移。

程序默认打开空场景和停靠式编辑器。从其他工作目录启动时也以 **Physara.exe 所在目录** 为项目根。正常运行无需源码、编译工具或旧 Shader 缓存。

## 打开参考场景，编辑并另存

1. 选择 `File > Open Scene` 或按 Ctrl+O。输入 `Assets/Scenes/ForwardReference.scene.json`，确认后等待模型和环境就绪。
2. 在 `View Settings` 中将 `Preview` 设为 `Physical Lighting`。视口应显示材质球、灰板、彩色标记和环境。可在 `Requested opaque path` 切换 Forward、Forward+ 或 Deferred，核对 `Effective opaque path`。单样本支持 None、FXAA 和 1:1 HDR TAA。
3. 在 `Hierarchy` 中选择 `Directional 96 lux`，将灯光的 `Intensity (lux)` 改成 48 并确认。
4. 用 `File > Save Scene As` 或 Ctrl+Shift+S 另存为 `Assets/Scenes/MyLighting.scene.json`。确认保存成功后退出，再次启动并打开这个新文件，检查灯光强度。保留原始参考文件可随时对照。

项目使用只读的静态 glTF/GLB 模型。模型及其外部文件放在 `Assets/Models`，环境放在 `Assets/Environments`，场景 JSON 只保存引用与编辑结果。不要拆散模型与它引用的文件。动画播放、蒙皮和形变不在支持范围内。主窗口布局在 `%LOCALAPPDATA%\Physara\imgui.ini`，截图在 `%LOCALAPPDATA%\Physara\Screenshots`。

## 遇到问题时

| 现象 | 处理方法 |
|---|---|
| 启动即退出 | 从 PowerShell 运行对应 exe 查看标准错误。检查显卡驱动及同一配置的 `Shaders/<配置>/EditorUi.pshader`。请恢复完整运行包，避免混用版本 |
| 视口报告资源缺失或准备失败 | 保持视口可见，在 `Frame status` 查看当前请求的准备错误，在 `Scene status` 查看文件错误。检查项目相对路径和模型依赖。缺少某个 Shader 时可改用资源齐全的路径，随后恢复同版本完整包并重启 |
| 无法保存 | 保持编辑器打开，在当前项目的 `Assets/Scenes` 中选择可写的新目标，解除文件占用后重试。确认新路径及保存状态再关闭 |
| 提示热重载失败 | 普通启动请省略开发选项 `--shader-source-root`。通过 `View > Resources` 查看原因，有效的随包 Shader 可继续使用 |

运行 `Physara.exe --help` 可查看参数。`--hidden --poll-limit=12` 会用同一图形及编辑器入口短暂运行并退出，仍需要真实图形环境。正常退出及有效帮助返回 0，启动、运行或关闭失败返回 1，参数语法错误返回 2。

随包来源、参考资产授权和第三方通知见 `Licenses/RuntimeNotices.md`，许可原文保存在同级各组件目录。
