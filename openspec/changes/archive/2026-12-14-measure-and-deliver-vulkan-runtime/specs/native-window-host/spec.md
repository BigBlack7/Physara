# Spec Delta

## ADDED Requirements

### Requirement: Prefer eligible high-performance hardware for every product window

创建产品窗口时，宿主 SHALL 在所选后端内优先使用满足完整窗口及渲染要求的高性能独立显卡。默认与显式 OpenGL、显式 Vulkan、可见与隐藏窗口、正常编辑与固定输入采样、开发树与安装副本 SHALL 遵循同一优先级。用户选择的后端和 GPU 选择分别生效。选择 OpenGL 不要求存在 Vulkan 运行时。

宿主 SHALL 优先选择独显组内可靠性能次序最高的合格候选，明确不可用后按优先级下降。相同优先级或无法取得可靠组内次序时使用稳定的原枚举顺序，不能只凭型号、厂商或显存大小推断性能。只有未发现独显，或该后端的独显均有明确的普通准入拒因，才 SHALL 允许满足同一准入合同的核显。宿主 SHALL 区分硬件与软件执行，不能把 CPU、软件光栅器、不可确认的适配器或一次错误路由当成核显退路。

就绪记录 SHALL 标出实际后端和设备、硬件类别、排序依据、优先候选与实际结果及适用的回退原因。无法确认选卡符合策略或无合格设备时，产品 SHALL 报告可定位的启动失败，回滚原生所有权并退出 1，不发布编辑器就绪、场景提交或性能样本，不自动更换后端。

#### Scenario: Honor the same preference across startup modes
- **WHEN** 系统同时提供合格独显和核显，用户分别启动默认编辑器、指定 OpenGL、指定 Vulkan 或隐藏窗口采样
- **THEN** 各次成功启动均可核实当前后端使用优先独显。无参数仍选择 OpenGL，显式选择不被改变。隐藏与采样不构成绕过设备选择的入口

#### Scenario: Start on verified integrated hardware only when eligible
- **WHEN** 当前后端只有核显可用，或所有独显均已因普通硬件条件不符被明确拒绝，且该核显满足全部条件
- **THEN** 可在这张核显上启动。记录说明独显缺席或各自拒因，核显的能力、窗口和渲染结果均来自本次实际设备

#### Scenario: Stop without eligible hardware
- **WHEN** 只发现软件实现，或所有硬件均未达到所选后端的要求
- **THEN** 产品未开始渲染，按失败阶段报告设备与首个实际原因。没有伪造的成功样本，释放资源后仍可重新启动

### Requirement: Verify the actual OpenGL adapter before accepting the host

OpenGL 宿主 SHALL 在窗口上下文创建前请求高性能 GPU，随后依据本次真实上下文及可核查的系统设备事实验证实际执行者，继续满足既有 OpenGL 上下文、默认帧缓冲和资源设备合同。请求标志、连接显示器的适配器及系统列表的第一项均不能单独证明实际选择。确认时不得永久修改系统或用户图形设置。

#### Scenario: Accept the rendering adapter behind a different display adapter
- **WHEN** 显示器连接核显，系统实际为编辑器创建了可核实的优先独显上下文
- **THEN** 宿主按渲染独显验证和报告，使用该上下文创建渲染设备，显示器归属不使其退回核显

#### Scenario: Detect an overridden high-performance preference
- **WHEN** 系统返回核显或较低优先级的上下文，仍有更高优先级硬件且无明确不合格证据，或现有身份信息无法消除误选风险
- **THEN** 未经纠正不得在该设备上进入编辑或采样。无法取得合规上下文时，诊断区分目标、实得和未确认项，指出当前程序及可执行的系统图形设置修正步骤，释放当前上下文与窗口后退出 1。修正后重新启动须重新核验实际设备
