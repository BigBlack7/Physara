# Spec Delta

## ADDED Requirements

### Requirement: Restore the local workspace docking layout between sessions

已建立工作区布局的编辑器 SHALL 在正常退出时通过本机当前用户的独立设置保存主窗口停靠配置。下一会话 SHALL 在首次绘制工作区前恢复可用的停靠位置、拆分与标签组。文件定位与项目资源根、当前文档和进程工作目录无关。新会话 SHALL 应用面板缺省显隐，使用空选择和空历史，并按产品入口建立空的未命名场景及主 View 缺省请求。当前会话切换、关闭或重新打开场景时 SHALL 保留当前工作区布局。

未取得可用本机布局时 SHALL 采用可继续操作的缺省工作区。失败的布局写入 SHALL 保留已有设置文件。布局读写失败 SHALL 仅影响本机布局恢复，场景文件、文件操作结果及文档的未保存判定按各自合同处理。

#### Scenario: Restore the docking layout while starting a new document session
- **WHEN** 用户改变主窗口内的停靠拆分和面板分组，编辑并保存场景后正常退出，然后从不同的工作目录重新启动编辑器
- **THEN** 同一用户的停靠配置恢复，场景从空的未命名状态启动，选择和历史为空。用户可手动打开保存的场景，重开只恢复文档数据并保留当前布局

#### Scenario: Keep the workspace usable without a local layout
- **WHEN** 编辑器启动时本机布局缺失或不可读取，或者退出时无法保存布局
- **THEN** 工作区仍能以可用的默认或当前布局运行。写入失败时已有设置文件保持原样，已保存场景可用，文档操作仍以实际结果确认
