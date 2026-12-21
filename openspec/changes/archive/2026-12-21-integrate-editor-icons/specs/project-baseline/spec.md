# Spec Delta

## ADDED Requirements

### Requirement: Deliver the authorized editor icon set with the product

Physara 的源码归档、开发构建及每份 Debug 和 Release 安装 SHALL 覆盖已授权的 13 项图标。集合为 `physara`、`folder`、`file`、`scene`、`mesh`、`texture`、`light`、`translate`、`rotation`、`scale`、`panel`、`shortcut`、`info`。源码归档 SHALL 含对应原图。程序资源 SHALL 独立于可编辑项目，离线材料 SHALL 说明来源、使用授权与实际交付内容。其他素材的导出边界及四项参考输入保持不变。

#### Scenario: Build from a source archive and update one input

- **WHEN** 从本次源码归档在空目录离线构建，再替换一项图标输入并增量构建同一配置
- **THEN** 无需手工补文件即可使用全部图标，输出可核对到当前输入，单项更新后使用新内容。清单外的新增素材不因本次规则而被导出或部署

#### Scenario: Relocate a complete installation and reject missing inputs

- **WHEN** 分别搬移两种配置的独立安装，从无关目录启动，并另在隔离副本中以缺少必需图标输入的配置尝试交付
- **THEN** 完整副本使用自身资源，离线通知覆盖全部 13 项。缺项在构建或安装时可定位，不借用另一配置或历史文件完成交付，受损运行副本的文字退路不构成交付成功
