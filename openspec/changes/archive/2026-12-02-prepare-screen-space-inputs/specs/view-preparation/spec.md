# Spec Delta

## ADDED Requirements

### Requirement: Scope screen surface work to the live consumers of each view

每个 View 的屏幕输入请求 SHALL 与其有效布局、实际选定的不透明策略和同次冻结的几何准备配对。真实颜色依赖和预览专属需求独立准入。当轮没有实际消费请求时，系统 SHALL 省去专属准备及原生角色请求。只有当前计划的存活读者能驱动前置表面、深度层级及其附加上传。可单独读取原主 D32 的后继继续以其实际写入者为依赖。提交一组候选之前 SHALL 按该组实际消费者核对格式、用途、尺寸、存活 mip 及预算。层级和预览只使用配对当前 View 的图资源。

准备、声明或资源准入无法满足预览专属需求时，SHALL 以具体原因撤掉其附加工作，保留已就绪且能独立完成的颜色及其它有效消费者。每次选择不同 View 组合重建图时 SHALL 重新核对该组合的预览准入。只有满足本轮实际消费和正常接受条件的 View 才可发布新输出。上一接受的场景结果及在途引用继续受原身份和实际完成保护。

#### Scenario: Cut unused screen input work and keep independent demands

- **WHEN** 主 View 请求可见法线或层级预览，另一个 View 有自己的不同输入需求，随后主预览关闭或被完全裁剪
- **THEN** 当轮主 View 专属读者、层级、额外附件和上传随其实际需求消失。独立 View 的有效需求使用自己的相机与矩形继续交付，主 View 仍能按实际策略提供普通颜色。

#### Scenario: Reevaluate screen preview admission when a view combination is retried

- **WHEN** 双 View 图的容量先拒绝包含预览的计划，再拒绝去掉预览的双 View 计划，而主 View 独立有足够空间
- **THEN** 实际主 View 单独试图时重新判断预览需求和容量。能准入时在新正常票据交付配对预览，只允许颜色时交付颜色及当前预览原因。未交付的 View 保留自己的结果和票据。若实际只交付离屏 View，主预览不驱动该离屏图。
