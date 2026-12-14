# Spec Delta

## ADDED Requirements

### Requirement: Qualify OpenGL and Vulkan costs on the same rendering hardware

双后端交付 SHALL 使用同一 Release 产品、相同实际渲染硬件和可复测的配置，分别记录 Forward、Forward+、Deferred 的同路径成本。计时 SHALL 来自正常主视图、编辑器合成与成功呈现的固定输入测量。每组 SHALL 满足已有匹配工作量与画质合同，登记候选、设备归属、输入、分辨率与有效矩形、同步及显示条件、预热、样本、缺样、误差依据和重测步骤。

结论 SHALL 分析 CPU 工作、主机提交、有效整图 GPU、呈现和其他等待的分布或对应轮次，列出渲染工作量、原生创建与上传、显存相关数据和不可用项。只有与实际证据相符的 API 和驱动差异才可归因。不同 GPU、不同质量、不同同步目标或无合格图像依据的数据 SHALL 单独说明，不得支持后端快慢结论，亦不得替代约定的同卡验收。

#### Scenario: Reproduce a qualified pair
- **WHEN** 同一显卡上的两个后端以相同路径、参考输入、有效质量、渲染和显示区域及匹配的同步目标完成稳态采样
- **THEN** 每端有独立的呈现和画质证据，能追溯实际灯集、扩展角色和退路，能从各自带票据的数据复算分布，辨明 API 工作落在图执行、提交还是呈现范围内

#### Scenario: Exclude a faster but unmatched run
- **WHEN** 一组数据取自核显而另一组取自独显，或一端关闭同步、降低画质、遗漏工作或缺少对应 GPU 计时
- **THEN** 保留可用原始结果、差异及缺口。失配组不进入等条件比较，缺失指标不产生相对收益。缺少本次必需的同卡对照时该项仍待验收

### Requirement: Deliver both selectable backends in each relocatable product

每份受支持的 Windows x64 Debug 和 Release 安装 SHALL 延续现有干净离线构建、独立前缀、单一产品入口、参考输入及授权范围，提供同一配置下两后端所用的全部正式 Shader 和基础 UI 资源。随包说明和许可 SHALL 覆盖实际链接、移植、生成、内嵌或分发的内容以及 Vulkan 接入来源，区分系统提供的运行时、驱动与开发工具。运行不依赖源码目录、开发工具、SDK、验证层、另一配置或历史缓存。默认及显式 OpenGL 启动 SHALL 保持独立于 Vulkan 运行时。

#### Scenario: Move a complete configuration out of the development workspace
- **WHEN** 用户只取得一个配置的安装目录，从无关工作目录启动默认、显式 OpenGL 和显式 Vulkan，并按需打开使用不同路径的场景
- **THEN** 在对应支持环境均由这一份程序和同一配置的资源完成初始化、实际渲染与关闭。能离线核对两端前提、选卡结果、使用步骤、软件和资产来源及许可。其它目录的同名文件不参与

#### Scenario: Detect an incomplete or contaminated delivery
- **WHEN** 本配置缺少一个仅按需装载的正式包，或随包缺少 Vulkan 接入所需通知、混入另一配置、测试材料或未获分发授权的资产
- **THEN** 缺包安装失败并可定位缺项，部分目录不得交付。其余不符合项阻止验收，不能以空编辑器启动或其它目录存在文件抵消

### Requirement: Verify installed workflows and publish the actual backend support matrix

交付验收 SHALL 在搬移后的各配置验证两个后端的实际启动、设备、呈现与退出，在可写 Release 副本中按后端验证打开参考场景、物理受光、编辑、另存、退出及重开。支持矩阵 SHALL 关联设备与窗口门槛、实测环境、有效配置、静态材质与编辑范围、明确拒绝和已知限制。每项证据 SHALL 区分本候选实跑、具备等价依据的复用、受控对照和未验证项。未满足的必需条件阻止交付验收。

#### Scenario: Reopen an edit using the installed renderer
- **WHEN** 用户在搬移后的 Release 副本分别用两个后端修改参考场景的可持久化灯光参数，另存新文件，退出后重新启动并打开各自保存的文档
- **THEN** 能核对选卡、实际呈现、修改值、模型及环境引用和重开的有效画面。四项原始参考输入不变，不依赖开发机工作区

#### Scenario: Separate loader failure from a supported default launch
- **WHEN** 当前系统没有可用的 Vulkan 加载入口，OpenGL 路径和相应硬件满足全部条件
- **THEN** 无参数和显式 OpenGL 可运行。显式 Vulkan 保留后端与失败阶段，退出 1 并释放已取得的资源，不切换后端。用户可按随包说明区分加载失败、驱动或选卡不符与资源缺失

#### Scenario: Bound a support claim by current evidence
- **WHEN** 旧报告只覆盖另一设备、程序、Shader 内容或配置，或仅有受控核显回退与故障输入
- **THEN** 矩阵说明哪些行为仍可按等价条件复用、哪些必须补测，未实测的机器和配置不增加支持承诺
