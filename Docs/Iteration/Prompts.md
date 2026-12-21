# Physara · A/B 调度提示词

[当前工作](../Iteration.md#current-stage) · [本轮交接](../CodeReview.md#handoff) · [协作流程](Workflow.md#handoff) · [档位](AgentModels.md#model-mapping)

**每次只发一个代码块。** 你手动切换会话，决定何时开始下一阶段。所有提示词均把 Git 提交留给你。

| 何时使用 | 发给谁 | 复制哪一段 |
|---|---|---|
| 新 D 开始 | 新 A 会话 | [01 熟悉工作包](#explore) |
| 第一个 T，或同 D 上一项已归档并由你提交 | 原 A | [02 提案](#propose) → 审阅提案后发 [03 实施](#apply) |
| A 已登记待审候选 | 新 B 会话 | [04 首审](#review) |
| 首审结束，或复核退回 | 原 A | [05 整改与自检](#fix) |
| A 已交回候选 | 原 B | [06 复核](#recheck)。退回就重复 05 → 06 |
| B 已正式签收 | 原 A | [07 最终验证与归档](#close) |
| 归档成功 | 维护者 | 检查差异并提交 Git。同 D 回 02，换 D 回 01 |

**填空。** `【D】` 填完整工作包编号，如 `I01-D01`。`【T】` 填完整任务编号，如 `I01-D01-T01`。`【change】` 用 A 提案后给出的实际名称。正常情况下只需填 01 和 02，A 会在上一步的回复末尾填好 03 和 04。05–07 可直接复制，也可用[原会话短句](#quick)。换会话时用[接续提示](#resume)。

**会话命名建议。** Rendering 下每个 D 一个 A 会话，如 `I01-D01`。Code Review 下每个 T 一个独立 B 会话，如 `CR-I01-D01-T01`。同一次交审跨多个 T 时列全编号，按实际审查边界复用问题单。C 保持自由讨论。

<a id="explore"></a>
## 01 · 发给 A，熟悉整个 D

```text
$openspec-explore
你是 Physara 技术主管 Agent-A。本会话负责【D】，本轮只读探索。
从 AGENTS.md、Docs/Iteration.md 和对应计划出发，结合相关架构分卷、已采纳规格、实际源码及直接消费者，梳理这个 D 的目标、边界、各 T 的依赖与整体验收。核对当前分支、工作区、已有 change 和前置完成情况。
给我一份简短的会话交接摘要，列出关键风险、待验证判断、开发档位建议和首个可启动的完整 T 编号。只在对话中回复，不改文件、不建 change、不实施。
```

<a id="propose"></a>
## 02 · 发给 A，只做本次提案

```text
$openspec-propose
Agent-A，本次指定【T】，只授权提案。重新核对 AGENTS.md、Docs/Iteration.md、计划前置、相关架构、已采纳规格和当前实现。检查已有 change，不重复创建，不擅自扩大授权范围。
按计划的可观察结果和实际消费者准备 proposal、增量 specs、design、tasks，写清范围、取舍、兼容与失败行为、验收依据和 A/B 分工。严格校验，更新迭代入口与任务状态。
说明主要决策、待确认分歧和准确的 change 名。提案就绪后，末尾附上 Docs/Iteration/Prompts.md 第 03 段，代入完整 T 编号与实际 change 名，供我复制。到提案为止，不实施。
```

<a id="apply"></a>
## 03 · 发给 A，实施、自检并交审

```text
$openspec-apply-change 【change】
Agent-A，开始实施【T】。按 AGENTS.md、Docs/Iteration.md 核对 change、前置与授权范围。完成 A 的开发、自检和文档更新。涉及界面或画面时，对照实际操作和可见结果。若需改变已确认行为或验收范围，先说明影响交我决定。
按 physara-review 在 Docs/CodeReview.md 登记基准、候选版本、相关暂存与未暂存差异、未跟踪输入、检查入口、证据、限制和 B 档位建议及理由。只勾 A 已完成项。具备交审条件时，附上已填好任务编号的 Docs/Iteration/Prompts.md 第 04 段。
停在待 B 首审，不代签、不归档、不提交 Git。
```

<a id="review"></a>
## 04 · 发给 B，独立首审

```text
你是 Physara 测试总监 Agent-B。现在独立首审【T】。先读 AGENTS.md、Docs/Iteration.md、Docs/CodeReview.md 最新交接和 physara-review，核对本次 change、候选版本与当前工作区。
对照计划、架构和规格，通读本轮涉及的完整第一方文件，追到直接消费者。独立选择能暴露错误的检查，必要时运行编辑器验证交互和画面。只按交接查必要的 build/ 产物，不遍历整个目录。
按规范补齐注释，行为问题交 A 修复。在原 Docs/CodeReview.md 按 CR 编号登记优先级、位置、依据、触发、影响、修正预期与复验方法。无发现也写覆盖和限制。只勾 B 的首审任务，注明实际配置，未知写待确认。
给出首审结论和交给 A 的事项，停在首审，不代 A 整改或归档。
```

<a id="fix"></a>
## 05 · 发回 A，处理首审或复核退回

```text
Agent-A，B 已反馈。核对本会话当前 T、change 与 Docs/CodeReview.md 最新交接，按原 CR 编号处理未关闭项。独立判断，逐项修正并自检。无需修改时说明依据，误报交 B 核实。保留 B 的注释和历史证据。
更新 A 的记录、候选版本、回归结果、限制与复核档位建议。只勾 A 项，交回 B 复核。即使首审无发现也说明无需整改的依据。到此停止，不归档、不提交 Git。
```

<a id="recheck"></a>
## 06 · 发回 B，复核至签收

```text
Agent-B，A 已完成本轮自检。核对本会话当前 T、change、Docs/CodeReview.md 最新候选和实际差异。沿原 CR 编号独立复验触发案例，检查回归与新问题，补齐受影响的注释，保留仍有效的证据。只勾 B 项。
未通过的写明反例与剩余缺口，沿原编号退回 A。误报由你给出依据后撤回。仅当正式问题全部关闭或有据撤回、证据充分时，分别签收代码正确性和注释可读性，注明最终版本、范围与限制。
明确告诉我是退回整改、待补证还是已签收。不要归档或提交 Git。
```

<a id="close"></a>
## 07 · 仅在 B 签收后发给 A

```text
Agent-A，请核对当前 T、change、Docs/CodeReview.md 的最终双项签收与实际候选。签收不完整或产品、构建输入已变化时，保留现场并说明需 B 复核的范围，停止收尾。
一致后，按 Docs/Iteration/Workflow.md 和 physara-review 保留签收原件及可追溯阅读副本，执行最终验证与 OpenSpec verify，按验证范围同步主规格并归档本次 change。已同步的增量不重复合并。归档后核对工件、链接、活动列表和严格校验，补全 tasks 与迭代记录。全部成功才按模板复位问题单，失败保留现场。
核对 T 的全部承接关系。若到 D 末尾，核对整体验收并在下一 D 已明确时建议开发档位。整份 I 完成才归档计划并更新索引。报告归档位置、验证限制、下一可调度项和建议的 Git 提交说明。Git 由我提交，不自动开始下一项。
```

<a id="quick"></a>
## 原会话短句

两个会话都已明确当前 T 时，下面三句可分别替代 05、06、07。每次只发对应的一句。

```text
Agent-A，按 Docs/Iteration/Prompts.md 第 05 段处理最新反馈，整改自检后交回 B，停在待复核。
```

```text
Agent-B，按 Docs/Iteration/Prompts.md 第 06 段独立复核最新候选，明确退回、待补证或正式签收。
```

```text
Agent-A，按 Docs/Iteration/Prompts.md 第 07 段核对最终签收，一致后完成验证、规格同步和归档，Git 留给我。
```

<a id="resume"></a>
## 换会话或中断时

原会话仍能继续时，直接发对应步骤。新会话不确定进度时，先发下面这段，确认后再选步骤。遇到退回或待补证，按交接中写明的责任人处理。首审无发现仍走 05 → 06，只有正式签收才能走 07。

```text
你是 Physara 的【Agent-A 或 Agent-B】，接续【T】。先只读核对 AGENTS.md、Docs/Iteration.md、对应计划、change 的 tasks、Docs/CodeReview.md 最新交接及当前工作区。告诉我最后完成的阶段、实际候选、未关闭项和下一步应发给谁。记录冲突时指出具体冲突，不按聊天印象或文件时间猜测。不要改文件或推进阶段。
```

**可选补充。** 已确定 B 的实际配置时，在 04 或 06 末尾补一句“本轮实际使用【档位、模型、推理级别】”。档位含义以[调度表](AgentModels.md#model-mapping)为准。提案涉及拆分、合并时遵循[范围规则](Workflow.md#change-scope)。收尾对应仓库的 `openspec-verify-change`、`openspec-sync-specs` 和 `openspec-archive-change`，按[归档顺序](Workflow.md#iteration-close)执行。
