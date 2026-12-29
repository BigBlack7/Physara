## ADDED Requirements

### Requirement: Provide distinct development and installed default projects

Debug 与 Release 的开发构建 SHALL 默认使用本次配置的 Physara 源码项目，直接读取其 `Assets`，无需复制项目内容、改变工作目录或把构建机绝对项目根编入程序。默认项目的定位信息 SHALL 与本次构建配置一致，不依赖上次构建的遗留文件。两种安装均 SHALL 保留同一配置的产品、完整程序资源和原有授权范围，仅以搬移后的随包项目作为安装默认值。安装不得带入指向开发项目的定位信息、个人素材或最近记录。离线说明 SHALL 给出两种默认值、显式重选、相对引用和写入位置。

#### Scenario: Start a developer build outside the source tree

- **WHEN** 从独立构建树生成两个配置，在含干扰文件的无关目录启动，开发 exe 旁也有同名场景
- **THEN** 两配置默认显示本次源码项目，用原位置的参考场景、模型和 EXR 完成打开。修改项目素材无需重新部署，按现有打开或刷新规则读取，仍可显式选择 exe 旁的原项目

#### Scenario: Move the installed configuration away from its build

- **WHEN** 分别安装 Debug 和 Release 到独立空前缀，将完整副本搬至含中文和空格的目录，隔离源码和构建树后运行
- **THEN** 不指定项目时可使用本副本四项参考输入、程序目录的 13 项图标及同配置 Shader 包。另选项目不改变这些程序资源的来源。安装内容不含开发定位或其他未授权素材
