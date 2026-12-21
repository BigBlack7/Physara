# Spec Delta

## ADDED Requirements

### Requirement: Use the running product's icons independently of project assets

产品 SHALL 从当前程序副本取得工具图标，在正常运行的可见主窗口上用 `physara` 作为原生窗口图标。图标加载 SHALL 保持现有窗口身份、首显最大化或显式尺寸、隐藏运行和固定采样规则。项目资源、当前目录、开发源码及另一配置 SHALL NOT 作为隐式替代来源。

#### Scenario: Identify the same native window across workspace changes

- **WHEN** 在两后端分别按默认和显式尺寸启动，查看系统标题栏，改变标题、开关文档、还原窗口并跨屏，再单独隐藏运行
- **THEN** 可见窗口显示项目标志，原生边框、标题和窗口控制保留。文档和工作区变化不替换该标志，隐藏运行不为设置图标显示窗口

#### Scenario: Recover from an unavailable program icon

- **WHEN** 在已部署副本中单独移走或损坏窗口标志或某张控件图标，而用户项目和工作目录存在同名文件
- **THEN** 诊断可辨认受影响的角色和原因且不逐帧重复。窗口可沿用系统标识，受影响控件保留文字或类型提示，其他有效图标仍可用。产品不取同名替代品，不把图标写入文档，不放宽基础 UI 初始化失败的退出规则
