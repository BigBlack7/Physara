# Spec Delta

## ADDED Requirements

### Requirement: Keep the main viewport usable in the default workspace

单主窗口的默认工作区 SHALL 在常规尺寸同时显示左侧 Hierarchy、中央 Viewport 和右侧 Inspector。View Settings 与 Inspector 在右侧切换。底部 SHALL 提供清晰可见的 Assets 入口和可打开的日志与诊断面板，支持收起、拉高或保持展开。默认分区下切换这些页面 SHALL 保留可见且有内容面积的主视口。用户 SHALL 仍能自由拆分、组合、浮动、隐藏和重新打开面板。

空间不足时默认工作区 SHALL 优先收起底区，再让出左栏，保留视口、当前属性、选中对象名及重新打开各区的入口。小窗口 SHALL 仍能打开场景和恢复视口。临时收起 SHALL NOT 覆盖个人停靠或产生文档编辑。布局及命中 SHALL 使用本轮实际窗口度量，改变布局后只有匹配当前图像的有效区域可用于场景交互。

#### Scenario: Edit a light without arranging panels

- **WHEN** 新配置在 1280×720 或有足够空间的最大化窗口打开已有场景，用户切换受光预览、在层级选灯、回到属性改照度，再打开资产及诊断
- **THEN** 全程无需拖动面板，视口保持可见并可交付更新的画面，切换右侧或底部页面不会令主视口失去布局

#### Scenario: Recover space and interaction after a resize

- **WHEN** 选中实体后缩小默认工作区，打开收起的区域，再扩大窗口并在原图位置尝试拾取
- **THEN** 小窗口可辨认目标并找回面板，空间恢复后可继续并排编辑。旧图、留边和被覆盖区域不接受错误命中，匹配新图后点击位置与可见内容一致

### Requirement: Focus the viewport temporarily and reset docking explicitly

编辑器 SHALL 提供可发现的一键专注和退出专注操作，临时让同一主视口使用工作区，保留退出入口。退出专注 SHALL 恢复原停靠和面板显隐，专注期间正常退出程序也 SHALL 保留普通布局供下次启动。专注本身 SHALL NOT 修改主视口显隐历史或原生窗口状态。

显式重置 SHALL 退出专注并按当前可用空间恢复默认分区与缺省显隐，包含已关闭的主视口。主视口显隐的实际改变 SHALL 沿用现有可撤销编辑。单纯布局操作 SHALL 保持 Scene、当前选择、主 View 身份与持久化请求、文档路径和保存状态。布局动作 SHALL 遵守已有输入归属和交互取消规则。

#### Scenario: Toggle focus on a custom layout

- **WHEN** 用户重新停靠面板并关闭一个辅助面板，专注视口，调整窗口大小，再退出专注
- **THEN** 原分组与显隐在当前尺寸下恢复，同一主视口继续工作，专注切换未添加 Undo 记录。若在专注中退出程序，重启恢复普通停靠并按新会话缺省显隐显示

#### Scenario: Restore a hidden viewport without changing the document

- **WHEN** 用户关闭主视口并请求重置，随后对主视口显隐执行 Undo 和 Redo
- **THEN** 重置后主视口在默认中央区域可见，撤销和重做仅重放该显隐变化。场景、选择和未保存判定不变，原生窗口保持用户选择的尺寸和状态

## MODIFIED Requirements

### Requirement: Restore the local workspace docking layout between sessions

已建立工作区布局的交互会话 SHALL 在正常退出时通过本机当前用户的独立设置保存主窗口停靠配置。下一会话 SHALL 在首次绘制工作区前恢复可用的停靠位置、拆分与标签组，唯一的自动升级对象是能可靠识别为未经调整的旧版缺省全叠页布局。文件定位与项目资源根、当前文档和进程工作目录无关。新会话 SHALL 应用面板缺省显隐，使用空选择和空历史，并按产品入口建立空的未命名场景及主 View 缺省请求。当前会话切换、关闭或重新打开场景时 SHALL 保留当前工作区布局。

对仍可用但不能确认来源的布局，编辑器 SHALL 保留用户安排并提供显眼的重置入口。用户在新版主动重组的叠页 SHALL 保持原样。屏幕或客户区变化后，漂出可操作区域的面板 SHALL 可在主窗口内找回，保留其他有效分组。

未取得可用本机布局时 SHALL 采用可继续操作的缺省工作区。失败的布局写入 SHALL 保留已有设置文件。布局读写失败 SHALL 仅影响本机布局恢复，场景文件、文件操作结果及文档的未保存判定按各自合同处理。

#### Scenario: Restore the docking layout while starting a new document session
- **WHEN** 用户改变主窗口内的停靠拆分和面板分组，编辑并保存场景后正常退出，然后从不同的工作目录重新启动编辑器
- **THEN** 同一用户的停靠配置恢复，场景从空的未命名状态启动，选择和历史为空。用户可手动打开保存的场景，重开只恢复文档数据并保留当前布局

#### Scenario: Keep the workspace usable without a local layout
- **WHEN** 编辑器启动时本机布局缺失或不可读取，或者退出时无法保存布局
- **THEN** 工作区仍能以可用的默认或当前布局运行。写入失败时已有设置文件保持原样，已保存场景可用，文档操作仍以实际结果确认

#### Scenario: Upgrade only a recognizable original stacked layout

- **WHEN** 分别读取完整匹配旧缺省的四页叠放配置、保留用户调整痕迹的布局和新版用户主动保存的全叠页
- **THEN** 仅第一份升级为新默认。后两份保留可用的个人安排，无法可靠辨认的有效布局可由用户主动重置

#### Scenario: Recover malformed settings and unreachable panels

- **WHEN** 布局含损坏的停靠关系或缺失定位信息，或原有效浮窗因屏幕变化落在可操作区域外
- **THEN** 可独立恢复的面板继续可用，无有效位置的面板回到可达的默认位置，无法安全恢复的布局回到可操作的默认分区。漂出的面板可找回，无须手工删除配置或改动场景
