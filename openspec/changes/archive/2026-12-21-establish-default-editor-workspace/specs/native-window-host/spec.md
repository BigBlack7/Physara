# Spec Delta

## ADDED Requirements

### Requirement: Honor initial maximization in a decorated application window

OpenGL 和 Vulkan 宿主 SHALL 支持在创建可见主窗口时请求初始最大化。请求生效时首次可见状态 SHALL 已是所在显示器可用工作区的系统最大化窗口，保留系统标题栏、任务栏的可用空间、还原、移动、调整大小及再次最大化能力。未请求时 SHALL 沿用原窗口化行为，隐藏窗口 SHALL 保持隐藏。尺寸校验仍适用于还原尺寸，原生创建错误 SHALL 按既有宿主失败及回滚合同报告。

首轮和后续输入发布 SHALL 分别提供当前实际客户区逻辑尺寸、帧缓冲像素尺寸与内容缩放。创建请求、桌面分辨率及上次停靠尺寸均不得替代实际观察。

#### Scenario: Observe the first visible state and restore the same window

- **WHEN** 宿主在带任务栏的显示器上以初始最大化请求创建可见窗口，用户还原、移动、缩放后再次最大化
- **THEN** 首显没有先出现普通尺寸窗口的过渡，窗口保持原生边框和系统操作，整个过程沿用同一窗口身份，各轮尺寸与缩放来自当时的窗口

#### Scenario: Start a windowed host after a maximized one

- **WHEN** 最大化宿主正常退出后，在同一进程创建未请求最大化的可见宿主，或创建隐藏宿主
- **THEN** 后继宿主按自己的可见性与窗口尺寸请求独立创建，初始最大化选择不会泄漏到下一次创建
