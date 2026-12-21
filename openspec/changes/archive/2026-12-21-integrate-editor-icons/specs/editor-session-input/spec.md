# Spec Delta

## ADDED Requirements

### Requirement: Pair workspace icons with existing actions and targets

编辑器 SHALL 用 `translate`、`rotation`、`scale` 分别标识 Move、Rotate、Scale，用 `light` 标识层级中的灯光实体。`folder`、`file`、`scene` SHALL 分别提示已有资产目录、文件写入和场景打开入口，`panel`、`shortcut`、`info` 分别提示面板入口、快捷键与操作帮助。图标 SHALL 保留英文标签、实际键名、提示、焦点、禁用及选中状态。装饰图形 SHALL NOT 引入新的焦点停靠点、命令或选择身份。

#### Scenario: Switch transform modes on the selected entity

- **WHEN** 用户从层级选灯，依次切换三种变换工具及可用的坐标空间，再清空选择或开始手柄操作
- **THEN** 当前项和选项的图文匹配，空间设置和视口手柄对应原动作。无合格目标或操作锁定时不能经图标绕开启用条件。切换工具本身不编辑实体

#### Scenario: Read and activate a decorated command

- **WHEN** 用户打开资产区和 File、View 菜单，用键盘与鼠标操作带图标的行，并查看导航帮助
- **THEN** 目录、文件、场景、面板、快捷键及帮助可按图文辨认。Ctrl、F11 等仍按实际绑定显示。单次激活只触发原动作一次，勾选、禁用与弹层遮挡保持有效，图形不会伪装成独立操作

#### Scenario: Keep light rows selectable in a narrow hierarchy

- **WHEN** 用户收窄层级，在含同名或相近名称的灯与非灯行之间滚动，展开深层节点并选取末项
- **THEN** 灯标识与真实组件一致，展开箭头和行选择各自可用，文字可辨或可查看完整值，整行点击与详情仍指向同一实体。图标不可用时也保留原操作
