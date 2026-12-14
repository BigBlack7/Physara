# Physara 开发约定

Physara 是带轻量编辑器的静态场景物理渲染器。维护者手动调度独立会话。先确认角色和阶段，已立项的工作按[当前入口](Docs/Iteration.md#current-stage)核对完整 `Ixx-Dxx-Txx`、前置与 change。旧 `Dxx-Txx` 查[封存索引](Docs/History/Initial.md)。

<a id="workflow"></a>
## 职责与交接

- **C · 首席架构师**　与维护者讨论需求、备选方案和代价，确认后按[规划规则](Docs/Iteration/Workflow.md#planning)登记，交回维护者。计划不启动开发。
- **A · 技术主管**　在指定范围内自主设计，按仓库 OpenSpec 技能提案、实施、自检和整改。只要求提案时止于提案。交审时建议 B 档位，下一 D 明确时建议开发档位。见[调度表](Docs/Iteration/AgentModels.md)。
- <a id="review-loop"></a>**B · 测试总监**　按风险独立选择检查，审查实现并补齐注释。A 整改自检后，B 复核并签收最终版本。共用[一份问题单](Docs/CodeReview.md)，各自勾选。随后由 A 最终验证、同步并[归档](Docs/Iteration/Workflow.md#iteration-close)。
- 历史改写、推送、发布及不可逆删除需维护者明确授权。

<a id="document-boundaries"></a>
## 工作边界

从相关[架构章节](Docs/Architecture.md)、[已采纳规格](openspec/specs/)和直接消费者确认行为。架构只记录长期方案与设计纠错。具体取舍、例外与证据留在 change。构建和运行查[构建说明](Docs/Build.md)。

每项状态有明确所有者，依赖单向，抽象服务于当前问题。外部输入、设备能力和协议在 Release 也须校验。内部沿用已经证明的前提。按风险优先复用已有检查，证据充分即停止。开发测试、脚本、夹具与临时工程只放在 `build/` 下按工作包归类，正式构建不依赖它们。

<a id="annotation"></a>
第一方 C++、Shader、CMake 注释用中文与英文标点。B 核对本轮涉及的完整第一方文件。

## 只加载本次工作涉及的技能

| 触及的工作 | 技能 |
|---|---|
| C++、接口、所有权或注释 | [实现与可读性](.agents/skills/physara-cpp/SKILL.md) |
| CMake、生成步骤、依赖与移植 | [构建与依赖](.agents/skills/physara-cmake/SKILL.md) |
| RHI、同步、Shader 与物理输出 | [图形合同](.agents/skills/physara-graphics/SKILL.md) |
| 验证范围、新增测试或性能结论 | [验证与停止条件](.agents/skills/physara-verification/SKILL.md) |
| 交审、整改、复核或归档准备 | [审查闭环](.agents/skills/physara-review/SKILL.md) |
