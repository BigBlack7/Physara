# Spec Delta

## ADDED Requirements

### Requirement: Choose the initial editor window state from the invocation

产品 SHALL 在每次普通可见编辑器启动时请求主窗口首次显示即最大化，适用于默认或显式 OpenGL 和显式 Vulkan。仅当运行可见、未进入固定输入采样且没有显式指定任一维时启用。启动参数的合法性判定、设备选择、空文档、预览缺省及停止条件 SHALL 保持原有语义。

只要提供 `--width` 或 `--height` 中的任一项，产品 SHALL 按窗口化逻辑尺寸启动，缺省宽为 1280、高为 720。隐藏运行 SHALL 保持隐藏，按相同尺寸规则使用真实窗口。布局恢复、打开或关闭场景、面板操作及重置 SHALL NOT 重新触发启动时的最大化。

#### Scenario: Start again after exiting a restored editor

- **WHEN** 用户将普通可见编辑器还原为小窗口后正常退出，再无尺寸参数启动任一支持的后端
- **THEN** 主窗口首次显示即最大化。用户还原和缩放后，切换场景、专注视口和重置布局均保留当前原生窗口状态

#### Scenario: Respect an explicitly supplied default dimension

- **WHEN** 分别只指定 `--width=1280`、只指定 `--height=720`、指定两维非默认尺寸启动
- **THEN** 三次均按窗口化请求启动，前两次请求 1280×720，第三次使用给定的两维，不以数值是否等于缺省值判定应否最大化

#### Scenario: Keep hidden startup and invalid dimensions independent

- **WHEN** 隐藏运行未指定尺寸，随后另一次启动传入可解析的 `--width=0`
- **THEN** 前者使用 1280×720 逻辑请求且不显示或最大化窗口，后者仍在宿主校验失败并退出 1。语法错误或重复尺寸参数仍在原生初始化前退出 2

## MODIFIED Requirements

### Requirement: Start fixed-input sampling in the product Runtime

`Physara` SHALL 使用现有 Runtime 启动固定输入采样。调用者 SHALL 同时提供 `--benchmark-scene=<项目相对场景路径>`、`--benchmark-warmup=N`、`--benchmark-samples=N` 和 `--benchmark-vsync=0|1`。场景 SHALL 经同一场景文档打开流程恢复，取自产品资源根 `Assets/Scenes` 内的 `*.scene.json`。两个帧数均为 1–10,000 的十进制整数。采样 SHALL 使用窗口化尺寸规则，支持 `--width`、`--height` 和 `--hidden`，即使可见且未指定尺寸也不自动最大化。缺项、重复、选项值格式或数值越界，以及与 `--poll-limit`、`--screen-timing` 或 `--shader-source-root` 混用，SHALL 按启动参数错误处理，退出 2。

采样 SHALL 装配与产品相同的 Scene、主 View、Editor、Renderer、RenderGraph 和 DeviceHost，使用正常物理受光、与同等窗口条件下全新交互会话相同的默认分区及正常窗口合成。采样会话 SHALL 使用独立的内存布局，不读取或写入个人停靠设置，隔离会改变输入的交互请求，同时继续响应窗口事件及退出。场景及资产 SHALL 以只读输入使用。普通启动 SHALL 继续按用户工作区打开编辑器。

#### Scenario: Start a fixed native editor workload

- **WHEN** 从任意当前目录传入一组有效选项，资源根内存在可恢复的固定场景
- **THEN** 正式 Runtime 通过编辑器打开该场景，按已确认的交换区间或呈现模式和本次实际窗口与 View 尺寸合成并呈现，采样使用固定的内存工作区布局，普通启动仍恢复用户布局

#### Scenario: Reject an invalid sampling invocation

- **WHEN** 采样选项缺项、重复、场景路径语法非法、数值越界或与另一种停止/采集条件冲突
- **THEN** 程序在处理帮助或创建原生宿主前退出 2 并给出参数诊断，合法帮助请求继续退出 0，合法路径的文件缺失或损坏交由场景打开流程报告

#### Scenario: Measure the real default workspace independently of personal docking

- **WHEN** 用户保存了改变视口大小的自定义布局，随后用同一固定场景分别进行可见和隐藏采样
- **THEN** 两次都走默认分区和正常 UI 合成，个人布局不参与且文件保持原样。各自按实际窗口、显示画布、渲染栅格和有效矩形报告叠加及工作量，只有匹配的新受光输出与同票据成功呈现才能计样
