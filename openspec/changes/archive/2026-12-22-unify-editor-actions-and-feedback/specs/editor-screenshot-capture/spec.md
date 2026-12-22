# Spec Delta

## ADDED Requirements

### Requirement: Follow screenshot requests outside the capture menu

关闭截图菜单后，工作区 SHALL 仍能从统一状态入口查看活动请求、拒绝原因和有界的最近结果。操作 SHALL 绑定原请求和来源，继续沿用各自的目标资格、取消时限、文件发布和退出规则。状态查看不得发起新截图。

#### Scenario: Cancel by request while entries change

- **WHEN** 两个请求并行，用户按下其中一个的取消入口时有请求完成或另一请求开始，随后用户松开
- **THEN** 只可能取消原来选中的仍可取消请求。已失效或已越过取消边界时不误报取消成功，不转向新请求。详情能区分各自的来源、编号、阶段、终态与已有路径或原因

#### Scenario: Distinguish refusal, old results and new captures

- **WHEN** 队列饱和或来源不可用，之后窗口或文档目标改变，用户关闭并重开详情，再从当前合格来源发起截图
- **THEN** 未受理原因和已受理请求分别可查，失败不冒充已发布文件。旧结果仍归原请求，不替代新任务或改变来源。合格的窗口截图不因主视口不可用被连带禁用，成功路径只来自实际文件发布
